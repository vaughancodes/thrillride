#!/usr/bin/env python3
"""Build config/symbols.csv from address metadata written in the source (the one-shot transition
tool of December 2026: src/ and include/ no longer carry these comments; kept for the record and
for importing annotated code from elsewhere).

  .venv/bin/python tools/extract_symbols.py [--jobs N] [--out config/symbols.csv] [--check]

Reads
  // FUNCTION: <MODULE> 0xADDR (+ // SYMBOL:, // EQUIV-CHECKED:, // STATUS:) above definitions in src/
  `// 0xADDR` comments on global declarations, class-body statics and function declarations in
  src/ and include/ (the rules port/tools/gen_glue.py used to read them by)
and compiles every annotated file (verify.py's compiler and flags, objects in build/obj_sym/) to
take each function's decorated symbol from the .obj, exactly as verify.py picks it. Status: the
last build/verify result for that file. Then checks that tools/symbols.py finds every function at
the place its annotation marks (--check: only that check, against the existing CSV).
"""
import os
import re
import subprocess
import sys
from concurrent.futures import ProcessPoolExecutor
from pathlib import Path

os.environ.setdefault("THRILLRIDE_OUT", "_sym")   # compile into build/obj_sym, never clobber build/obj
ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT / "tools"))
import symbols  # noqa: E402
import verify   # noqa: E402

import json  # noqa: E402

ANNOT = re.compile(r"//\s*FUNCTION:\s*(\w+)\s+(0x[0-9a-fA-F]+)")
STAT = re.compile(r"//\s*STATUS:\s*(\w+)(.*)")
CHECKED = re.compile(r"//\s*EQUIV-CHECKED:\s*(.*)")
SYMBOL = re.compile(r"//\s*SYMBOL:\s*(\S+)")
UNDNAME = next((p for p in ("/home/linuxbrew/.linuxbrew/bin/llvm-undname", "/usr/bin/llvm-undname")
                if os.path.exists(p)), None)
DLL_UNITS = {"tbl6main": "TBL6MAIN", "tbl6a": "TBL6A", "tbl6b": "TBL6B"}


# ---------------------------------------------------------------- functions
def annotations(path):
    """[{module, address, symbol (from // SYMBOL:), def_line (index of the definition's first
    line, None if the annotation has no definition of its own), checked, status_note}]"""
    lines = path.read_text(errors="replace").split("\n")
    out = []
    for i, line in enumerate(lines):
        m = ANNOT.search(line)
        if not m:
            continue
        a = {"module": m.group(1).upper(), "address": int(m.group(2), 16), "symbol": None,
             "checked": None, "status": None, "line": i}
        j = i + 1
        while j < len(lines):
            t = lines[j].strip()
            if ANNOT.search(t):
                break
            if t and not t.startswith("//"):
                break
            sm, cm, st = SYMBOL.match(t), CHECKED.match(t), STAT.match(t)
            if sm:
                a["symbol"] = sm.group(1)
            if cm:
                a["checked"] = cm.group(1).strip()
            if st:
                a["status"] = (st.group(1).lower(), st.group(2).strip())
            j += 1
        a["next"] = j if j < len(lines) and not ANNOT.search(lines[j]) else None
        out.append(a)
    return out


def legacy_annotated(src):
    """verify.py's old pairing: [(module, addr, name)], name = the C++ name on the first code line
    after the annotation, or '=' + its // SYMBOL:."""
    lines = Path(src).read_text(errors="replace").splitlines()
    res = []
    for i, line in enumerate(lines):
        m = ANNOT.search(line)
        if not m:
            continue
        name = None
        for nxt in lines[i + 1:i + 10]:
            t = nxt.strip()
            sm = SYMBOL.match(t)
            if sm:
                name = "=" + sm.group(1)
                break
            if not t or t.startswith("//"):
                continue
            n = verify.NAME.search(t)
            name = n.group(1) if n else None
            break
        res.append((m.group(1).upper(), int(m.group(2), 16), name))
    return res


def _compile(src):
    obj = verify.compile_one(Path(src), verify.find_msvc())
    if not obj:
        return src, None
    return src, {k: len(v[0].rstrip(b"\x90\xcc")) or len(v[0]) for k, v in verify.coff_functions(obj).items()}


def undecorate(syms):
    if not syms:
        return {}
    if not UNDNAME:
        return {s: s for s in syms}
    r = subprocess.run([UNDNAME], input="\n".join(syms) + "\n", capture_output=True, text=True)
    out, cur = {}, None
    for line in r.stdout.split("\n"):
        if cur is None:
            cur = line.strip() if line.strip() else None
        else:
            out[cur] = line.strip()
            cur = None
    return out


def untemplate(name):
    """'List<A::B *>::~List<A::B *>' -> 'List::~List'"""
    out, depth = "", 0
    for c in name:
        if c == "<":
            depth += 1
        elif c == ">":
            depth -= 1
        elif depth == 0:
            out += c
    return out


def short_name(sym, und):
    """Qualified name without return type/params: TBRandom::`scalar deleting dtor', $E4, _fpmath."""
    if sym.startswith("_$E"):
        return sym[1:]
    if not sym.startswith("?"):   # C: _name, _name@8 (stdcall), @name@8 (fastcall)
        return re.sub(r"@\d+$", "", sym[1:] if sym[:1] in "_@" else sym)
    u = und.get(sym, sym)
    if u == sym or "(" not in u:
        return sym
    depth, cut = 0, None
    for i in range(len(u) - 1, -1, -1):
        c = u[i]
        if c == ")":
            depth += 1
        elif c == "(":
            depth -= 1
            if depth == 0:
                cut = i
                break
    head = u[:cut]
    # last token at template depth 0 (a `quoted name' counts as one token)
    depth, start, inq = 0, 0, False
    for i, c in enumerate(head):
        if c == "`":
            inq = True
        elif c == "'" and inq:
            inq = False
        elif inq:
            continue
        elif c == "<":
            depth += 1
        elif c == ">":
            depth -= 1
        elif c == " " and depth == 0:
            start = i + 1
    name = head[start:]
    return re.sub(r"\b(?:struct|class|union|enum) ", "", name)


def function_rows(files, jobs):
    verified = {}
    for src in files:
        vp = ROOT / "build" / "verify" / (os.path.relpath(src, ROOT / "src") + ".json")
        if vp.exists():
            try:
                verified[src] = json.loads(vp.read_text())
            except ValueError:
                verified[src] = {}
    with ProcessPoolExecutor(jobs) as pool:
        compiled = dict(pool.map(_compile, files))
    rows, problems, gen = [], [], []
    for src in files:
        rel = symbols.rel(src)
        text = src.read_text(errors="replace")
        lines = text.split("\n")
        defs = {d.line: d for d in symbols.definitions(text)}
        funcs = compiled.get(src)
        if funcs is None:
            problems.append(f"{rel}: does not compile")
            funcs = {}
        names = {(m, a): n for m, a, n in legacy_annotated(src)}
        for a in annotations(src):
            key = f"{a['module']}:{a['address']:#010x}"
            vr = verified.get(src, {}).get(key, {})
            nm = names.get((a["module"], a["address"]))
            hit = [k for k in funcs if verify.sym_matches(k, nm)]
            if len(hit) != 1:
                problems.append(f"{rel} {key}: symbol for {nm!r}: {hit or 'none'}")
                sym = vr.get("symbol") or (nm[1:] if nm and nm.startswith("=") else "")
            else:
                sym = hit[0]
            d = defs.get(a["next"]) if a["next"] is not None else None
            flags = set()
            if a["symbol"] and d is not None:
                # a // SYMBOL: row is written out only if the definition below is that function
                if untemplate(short_name(a["symbol"], undecorate([a["symbol"]]))).split("::")[-1] \
                        != untemplate(d.name).split("::")[-1]:
                    d = None
            if d is None:
                flags.add("generated")
                gen.append(sym)
            note = ""
            if a["checked"] is not None:
                flags.add("equiv-checked")
                note = a["checked"]
            st = vr.get("status") or (a["status"][0] if a["status"] else "wip")
            if a["status"] and a["status"][1]:
                note = (note + " " if note else "") + "STATUS " + a["status"][0].upper() + " " + a["status"][1]
            rows.append({"module": a["module"], "address": a["address"], "kind": "function",
                         "name": d.name if d else None, "file": rel, "symbol": sym,
                         "status": st if st in symbols.STATUSES else "wip",
                         "size": funcs.get(sym) or vr.get("size"), "flags": flags, "note": note,
                         "_line": a["next"] if d else None})
    und = undecorate(sorted(set(gen)))
    for r in rows:
        if r["name"] is None:
            r["name"] = short_name(r["symbol"], und)
    return rows, problems


# ---------------------------------------------------------------- data, statics, declarations
def raw_includes(path):
    out = []
    for m in re.finditer(r'^\s*#\s*include\s*"([^"]+)"', path.read_text(errors="replace"), re.M):
        for d in (path.parent, ROOT / "include", ROOT / "src"):
            p = (d / m.group(1)).resolve()
            if p.exists():
                out.append(p)
                break
    return out


def raw_closure(path):
    seen, order, stack = set(), [], [path.resolve()]
    while stack:
        p = stack.pop(0)
        if p in seen:
            continue
        seen.add(p)
        order.append(p)
        stack.extend(raw_includes(p))
    return order


def module_guess(rel, addr):
    if addr < 0x10000000:
        return "PINBALL"
    parts = rel.split("/")
    if parts[0] == "src" and parts[1] in DLL_UNITS:
        return DLL_UNITS[parts[1]]
    base = Path(rel).stem.lower()
    return DLL_UNITS.get(base, "TBL6MAIN")


def scan_statics(f):
    """Class-body statics with an address comment: [(qualified name, addr)] (gen_glue's rule)."""
    out = []
    cls_stack, pending, depth = [], None, 0
    for l in open(f, errors="replace"):
        code = re.sub(r"//.*", "", l)
        cm = re.match(r"\s*(?:class|struct)\s+(\w+)\b[^;()]*$", code)
        if cm:
            pending = cm.group(1)
        if cls_stack:
            m = re.match(r"\s*static\s+[^();{}=]*?\b(\w+)\s*(?:\[[^\]]*\])?\s*;\s*//\s*(?:0x)?(0?0?4[0-9a-fA-F]{5})\b", l)
            if m:
                out.append(("::".join([c for c, _ in cls_stack] + [m.group(1)]), int(m.group(2), 16)))
        for ch in code:
            if ch == "{":
                depth += 1
                if pending:
                    cls_stack.append((pending, depth))
                    pending = None
            elif ch == "}":
                if cls_stack and cls_stack[-1][1] == depth:
                    cls_stack.pop()
                depth = max(0, depth - 1)
        if ";" in code and pending and "{" not in code:
            pending = None
    return out


def scan_decls(f):
    """Function declarations with an address (same line, or a `// 0xADDR` line above): [(key, addr)],
    first per key (gen_glue's rule; key is class-qualified inside class bodies)."""
    out, seen = [], set()
    prev, depth, cls_stack, pending = "", 0, [], None
    for l in open(f, errors="replace"):
        code = re.sub(r"//.*", "", l)
        cm = re.match(r"\s*(?:class|struct)\s+(\w+)\b[^;()]*$", code)
        if cm:
            pending = cm.group(1)
        ctx = cls_stack[-1][0] + "::" if cls_stack else ""

        def key(n):
            return n if "::" in n else ctx + n
        m = re.search(r"([A-Za-z_][\w:]*)\s*\([^;{]*\)[^;{]*;\s*//[^\n]*?\b(?:0x)?(0?0?4[0-9a-fA-F]{5}|10[0-9a-fA-F]{6})\b", l)
        got = None
        if not m:
            pm = re.match(r"\s*//\s*(?:0x)?(0?0?4[0-9a-fA-F]{5}|10[0-9a-fA-F]{6})\b", prev)
            m2 = re.search(r"([A-Za-z_][\w:]*)\s*\([^;{]*\)[^;{]*;", l)
            if pm and m2 and not l.startswith((" ", "\t")):
                got = (key(m2.group(1)), int(pm.group(1), 16))
        if m:
            got = (key(m.group(1)), int(m.group(2), 16))
        if got and got[0] not in seen:
            seen.add(got[0])
            out.append(got)
        for ch in code:
            if ch == "{":
                depth += 1
                if pending:
                    cls_stack.append((pending, depth))
                    pending = None
            elif ch == "}":
                if cls_stack and cls_stack[-1][1] == depth:
                    cls_stack.pop()
                depth = max(0, depth - 1)
        if ";" in code and pending and "{" not in code:
            pending = None
        prev = l
    return out


def data_rows():
    os.environ["GLUE_ADDRS"] = "auto"
    os.environ["THRILLRIDE_SYMBOLS_CSV"] = str(ROOT / "build" / "no-such-symbols.csv")
    sys.path.insert(0, str(ROOT / "port" / "tools"))
    import importlib
    symbols.CSV = Path(os.environ["THRILLRIDE_SYMBOLS_CSV"])
    gg = importlib.import_module("gen_glue")
    gg.symbols.CSV = symbols.CSV
    tus = sorted((ROOT / "src").glob("*/*.cpp"))
    mods_of = {}
    for tu in tus:
        mod = DLL_UNITS.get(tu.parent.name, "PINBALL")
        for f in raw_closure(tu):
            mods_of.setdefault(f, set()).add(mod)
    allfiles = sorted(set(list((ROOT / "src").rglob("*.cpp")) + list((ROOT / "src").rglob("*.h"))
                          + list((ROOT / "include").rglob("*.h"))))
    rows = []
    for f in allfiles:
        f = f.resolve()
        rel = symbols.rel(f)
        mods = sorted(mods_of.get(f, ())) or None
        # globals: gen_glue.file_decls per module the file is compiled in (it checks the address
        # lies in that module's .rdata/.data); files nobody includes: by address
        found = {}
        for mod in (mods or ["PINBALL", "TBL6MAIN", "TBL6A", "TBL6B"]):
            for d in gg.file_decls(str(f), mod):
                if d["name"].startswith(("g_", "G_", "D_")) and gg.name_addr(d["name"].split("::")[-1], mod) is not None:
                    continue   # the address is in the name (old style): nothing to record
                found.setdefault((d["name"], d["addr"]), set()).add(mod)
        for (name, addr), ms in found.items():
            for mod in sorted(ms):
                if mods is None and mod != module_guess(rel, addr):
                    continue
                rows.append({"module": mod, "address": addr, "kind": "global", "name": name, "file": rel,
                             "symbol": "", "status": "", "size": None, "flags": set(), "note": ""})
        for name, addr in scan_statics(f):
            rows.append({"module": "PINBALL", "address": addr, "kind": "static", "name": name, "file": rel,
                         "symbol": "", "status": "", "size": None, "flags": set(), "note": ""})
        for key, addr in scan_decls(f):
            mod = (mods[0] if mods and len(mods) == 1 and addr >= 0x10000000 else module_guess(rel, addr))
            rows.append({"module": mod, "address": addr, "kind": "decl", "name": key, "file": rel,
                         "symbol": "", "status": "", "size": None, "flags": set(), "note": ""})
    return rows


# ---------------------------------------------------------------- check
def check(rows):
    """Every function row of a file is found by symbols.sites where its annotation puts it."""
    bad = []
    byfile = {}
    for r in rows:
        if r["kind"] == "function":
            byfile.setdefault(r["file"], []).append(r)
    for f, rs in sorted(byfile.items()):
        text = (ROOT / f).read_text(errors="replace")
        m = symbols.match_rows(rs, symbols.definitions(text))
        for r in rs:
            d = m.get(id(r))
            want = r.get("_line")
            got = d.line if d else None
            if want is not None and got != want:
                bad.append(f"{f} {r['address']:#x} {r['name']}: annotation at line {want + 1}, "
                           f"symbol file locates {got + 1 if got is not None else 'nothing'}")
    return bad


def main():
    args = sys.argv[1:]
    jobs = int(args[args.index("--jobs") + 1]) if "--jobs" in args else max(1, (os.cpu_count() or 4) // 2)
    out = Path(args[args.index("--out") + 1]) if "--out" in args else symbols.CSV
    files = sorted((ROOT / "src").glob("*/*.cpp"))
    files = [f for f in files if ANNOT.search(f.read_text(errors="replace"))]
    frows, problems = function_rows(files, jobs)
    drows = data_rows()
    rows = frows + drows
    # one row per (file, kind, name, address)
    seen, uniq = set(), []
    for r in rows:
        k = (r["file"], r["kind"], r["name"], r["address"], r["module"], r["symbol"])
        if k in seen:
            continue
        seen.add(k)
        uniq.append(r)
    bad = check(uniq)
    for p in problems + bad:
        print("problem:", p)
    for r in uniq:
        r.pop("_line", None)
    symbols.save(uniq, out)
    kinds = {}
    for r in uniq:
        kinds[r["kind"]] = kinds.get(r["kind"], 0) + 1
    print(f"{out}: {len(uniq)} rows " + ", ".join(f"{k} {v}" for k, v in sorted(kinds.items()))
          + f"; {len(problems)} symbol problems, {len(bad)} locate mismatches")


if __name__ == "__main__":
    main()
