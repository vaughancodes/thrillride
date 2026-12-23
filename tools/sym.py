#!/usr/bin/env python3
"""Edit and check config/symbols.csv (the address of every decompiled name; see tools/symbols.py).

  .venv/bin/python tools/sym.py add <file.cpp> <Name> <0xADDR> [--module M] [--symbol SYM]
        register a function you just wrote: compiles the file, takes the decorated symbol of
        <Name> from the .obj (pass --symbol when several overloads/instantiations match;
        compiler-generated functions with no definition of their own: --symbol ... --generated)
  .venv/bin/python tools/sym.py add <file> <name> <0xADDR> --kind global|static|decl|vtable [--module M]
  .venv/bin/python tools/sym.py rename <file.cpp> <0xADDR> <NewName>     after renaming a function
  .venv/bin/python tools/sym.py resync <file.cpp> [--write]   re-find the symbols of a file's functions
        after renames / signature changes (by name, then by definition order); prints what it would change
  .venv/bin/python tools/sym.py rm <file> <0xADDR> [--kind K] [--name N]
  .venv/bin/python tools/sym.py flag <file.cpp> <0xADDR> equiv-checked "<reason>"   (--clear to drop)
  .venv/bin/python tools/sym.py show <0xADDR | name | file>
  .venv/bin/python tools/sym.py check [file.cpp ...]   rows vs source: symbols present in the .obj,
        definitions found, functions of a file in address order, duplicate rows
Module defaults from the file: src/tbl6main|tbl6a|tbl6b -> that DLL, else PINBALL.
"""
import os
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT / "tools"))
import symbols  # noqa: E402

DLL_UNITS = {"tbl6main": "TBL6MAIN", "tbl6a": "TBL6A", "tbl6b": "TBL6B"}


def opt(args, name, default=None, flag=False):
    if name in args:
        i = args.index(name)
        if flag:
            args.pop(i)
            return True
        v = args[i + 1]
        del args[i:i + 2]
        return v
    return False if flag else default


def relfile(f):
    p = Path(f)
    if not p.is_absolute():
        p = (Path.cwd() / p)
    r = symbols.rel(p)
    if not (ROOT / r).exists():
        sys.exit(f"no such file: {r}")
    return r


def module_for(rel):
    parts = rel.split("/")
    return DLL_UNITS.get(parts[1], "PINBALL") if parts[0] == "src" and len(parts) > 2 else "PINBALL"


def compiled(rel):
    """{symbol: bytes} of the file's functions (verify.py's compiler, objects in build/obj_sym)."""
    os.environ.setdefault("THRILLRIDE_OUT", "_sym")
    import verify
    obj = verify.compile_one(ROOT / rel, verify.find_msvc())
    if not obj:
        sys.exit(f"{rel} does not compile")
    return verify, verify.coff_functions(obj), obj


def obj_order(obj):
    """Function symbols in .obj symbol-table order (= definition order)."""
    import struct
    data = Path(obj).read_bytes()
    _, nsec, _, symptr, nsym, _, _ = struct.unpack_from("<HHIIIHH", data, 0)
    strtab = symptr + 18 * nsym
    out, i = [], 0
    while i < nsym:
        o = symptr + 18 * i
        raw = data[o:o + 8]
        if raw[:4] == b"\0\0\0\0":
            off = struct.unpack_from("<I", raw, 4)[0]
            name = data[strtab + off:data.index(b"\0", strtab + off)].decode()
        else:
            name = raw.rstrip(b"\0").decode(errors="replace")
        _, secnum, typ, cls, naux = struct.unpack_from("<IhHBB", data, o + 8)
        if secnum > 0 and (typ >> 4) == 2 and cls in (2, 3) and name not in out:
            out.append(name)
        i += 1 + naux
    return out


def resolve(verify, funcs, name):
    return [k for k in funcs if verify.sym_matches(k, name)]


def cmd_add(args):
    kind = opt(args, "--kind", "function")
    mod = opt(args, "--module")
    sym = opt(args, "--symbol")
    gen = opt(args, "--generated", flag=True)
    if len(args) != 3:
        sys.exit(__doc__)
    f, name, a = args
    rel, addr = relfile(f), int(a, 16)
    mod = (mod or module_for(rel)).upper()
    row = {"module": mod, "address": addr, "kind": kind, "name": name, "file": rel, "symbol": "",
           "status": "", "size": None, "flags": set(), "note": ""}
    if kind == "function":
        verify, funcs, _ = compiled(rel)
        hit = [sym] if sym else resolve(verify, funcs, name)
        if sym and sym not in funcs:
            sys.exit(f"{sym} is not in the compiled {rel}")
        if len(hit) != 1:
            sys.exit(f"{name}: {len(hit)} symbols in the .obj {hit or ''}; pass --symbol <one of them>")
        row.update(symbol=hit[0], status="wip", size=len(funcs[hit[0]][0].rstrip(b'\x90\xcc')) or None)
        if gen:
            row["flags"].add("generated")
        elif not any(d.name == name for d in symbols.definitions((ROOT / rel).read_text(errors="replace"))):
            print(f"warning: no definition of {name} found in {rel} (compiler-generated? add --generated)")
    with symbols.locked() as rows:
        for r in rows:
            if kind == "function" and r["kind"] == "function" and r["file"] == rel and r["symbol"] == row["symbol"]:
                sys.exit(f"{row['symbol']} is already registered at {r['address']:#010x} (tools/sym.py rm first)")
            if (r["file"], r["kind"], r["address"], r["module"]) == (rel, kind, addr, mod) and \
                    (kind != "function" or r["symbol"] == row["symbol"]) and (kind == "function" or r["name"] == name):
                sys.exit(f"already registered: {r['name']} {r['symbol']}")
        rows.append(row)
    print(f"added {kind} {mod} {addr:#010x} {name} {row['symbol']} ({rel}); now run tools/verify.py {rel}")


def cmd_rename(args):
    if len(args) != 3:
        sys.exit(__doc__)
    rel, addr, new = relfile(args[0]), int(args[1], 16), args[2]
    verify, funcs, _ = compiled(rel)
    hit = resolve(verify, funcs, new)
    if len(hit) != 1:
        sys.exit(f"{new}: {len(hit)} symbols in the .obj {hit or ''}")
    with symbols.locked() as rows:
        rs = [r for r in rows if r["kind"] == "function" and r["file"] == rel and r["address"] == addr]
        if len(rs) != 1:
            sys.exit(f"{len(rs)} function rows for {addr:#x} in {rel}")
        rs[0]["name"], rs[0]["symbol"] = new, hit[0]
    print(f"{addr:#010x} -> {new} {hit[0]}")


def cmd_resync(args):
    write = opt(args, "--write", flag=True)
    if len(args) != 1:
        sys.exit(__doc__)
    rel = relfile(args[0])
    verify, funcs, obj = compiled(rel)
    order = obj_order(obj)
    rows = symbols.functions_in(rel)
    text = (ROOT / rel).read_text(errors="replace")
    located = symbols.match_rows(rows, symbols.definitions(text))
    changes = {}
    claimed = {r["symbol"] for r in rows if r["symbol"] in funcs}
    # 1. by name: the row's (possibly hand-edited) name still resolves to one unclaimed symbol
    for r in rows:
        if r["symbol"] in funcs:
            continue
        hit = [h for h in resolve(verify, funcs, r["name"]) if h not in claimed]
        if len(hit) == 1:
            changes[id(r)] = (r, r["name"], hit[0])
            claimed.add(hit[0])
    # 2. by order: between two rows that still resolve, pair the unresolved rows with the unclaimed
    # symbols of the .obj when the counts agree (definition order = address order)
    pos = {s: i for i, s in enumerate(order)}
    anchors = [(-1, -1)]
    seq = sorted(rows, key=lambda r: (r["address"], r["symbol"]))
    for i, r in enumerate(seq):
        s = changes[id(r)][2] if id(r) in changes else r["symbol"]
        if s in pos:
            anchors.append((i, pos[s]))
    anchors.append((len(seq), len(order)))
    for (i0, p0), (i1, p1) in zip(anchors, anchors[1:]):
        gap_rows = [r for r in seq[i0 + 1:i1] if id(r) not in changes and r["symbol"] not in funcs]
        gap_syms = [s for s in order[p0 + 1:p1] if s not in claimed and s in funcs]
        if gap_rows and len(gap_rows) == len(gap_syms):
            for r, s in zip(gap_rows, gap_syms):
                d = located.get(id(r))
                changes[id(r)] = (r, d.name if d else r["name"], s)
    missing = [r for r in rows if r["symbol"] not in funcs and id(r) not in changes]
    for r, nm, s in changes.values():
        print(f"{r['address']:#010x} {r['name']} {r['symbol']}  ->  {nm} {s}")
    for r in missing:
        print(f"{r['address']:#010x} {r['name']} {r['symbol']}: not found; fix by hand (sym.py rename/rm/add)")
    if not changes:
        print("nothing to change" if not missing else "")
        return
    if not write:
        print("(dry run: --write applies)")
        return
    with symbols.locked() as all_rows:
        idx = {(r["file"], r["kind"], r["address"], r["symbol"]): r for r in all_rows}
        for r, nm, s in changes.values():
            t = idx.get((rel, "function", r["address"], r["symbol"]))
            if t:
                t["name"], t["symbol"] = nm, s
    print(f"{len(changes)} rows updated")


def cmd_rm(args):
    kind = opt(args, "--kind")
    name = opt(args, "--name")
    if len(args) != 2:
        sys.exit(__doc__)
    rel, addr = relfile(args[0]), int(args[1], 16)
    with symbols.locked() as rows:
        keep = [r for r in rows if not (r["file"] == rel and r["address"] == addr and
                                         (not kind or r["kind"] == kind) and (not name or r["name"] == name))]
        n = len(rows) - len(keep)
        rows[:] = keep
    print(f"removed {n} rows")


def cmd_flag(args):
    clear = opt(args, "--clear", flag=True)
    if len(args) < 3:
        sys.exit(__doc__)
    rel, addr, flag = relfile(args[0]), int(args[1], 16), args[2]
    note = " ".join(args[3:])
    with symbols.locked() as rows:
        rs = [r for r in rows if r["kind"] == "function" and r["file"] == rel and r["address"] == addr]
        if len(rs) != 1:
            sys.exit(f"{len(rs)} function rows for {addr:#x} in {rel}")
        if clear:
            rs[0]["flags"].discard(flag)
            rs[0]["note"] = ""
        else:
            rs[0]["flags"].add(flag)
            if note:
                rs[0]["note"] = note
    print("ok")


def cmd_show(args):
    q = args[0] if args else ""
    try:
        a = int(q, 16) if q.lower().startswith("0x") else None
    except ValueError:
        a = None
    for r in symbols.load():
        if (a is not None and r["address"] == a) or (a is None and (q == r["name"] or q in r["file"]
                                                                       or r["name"].endswith("::" + q))):
            print(symbols.dumps([r]).split("\n")[1])


def cmd_check(args):
    rows = symbols.load()
    files = [relfile(f) for f in args] or sorted({r["file"] for r in rows if r["kind"] == "function"})
    bad = 0
    seen = {}
    for r in rows:
        k = (r["file"], r["kind"], r["name"], r["address"], r["module"], r["symbol"])
        if k in seen:
            print(f"duplicate row: {k}")
            bad += 1
        seen[k] = 1
        if not (ROOT / r["file"]).exists():
            print(f"{r['file']}: file does not exist ({r['kind']} {r['name']})")
            bad += 1
    for rel in files:
        frows = symbols.functions_in(rel)
        if not frows or not (ROOT / rel).exists():
            continue
        verify, funcs, _ = compiled(rel)
        for r in frows:
            if r["symbol"] not in funcs:
                print(f"{rel}: {r['address']:#010x} {r['name']}: {r['symbol']} not in the .obj "
                      f"(renamed? tools/sym.py resync {rel})")
                bad += 1
        text = (ROOT / rel).read_text(errors="replace")
        m = symbols.match_rows(frows, symbols.definitions(text))
        last = None
        for r in frows:
            d = m.get(id(r))
            if d is None:
                if "generated" not in r["flags"]:
                    print(f"{rel}: {r['address']:#010x} {r['name']}: no definition found (flag generated?)")
                    bad += 1
                continue
            if last and d.line < last[0]:
                print(f"{rel}: {r['address']:#010x} {r['name']} (line {d.line + 1}) is defined before "
                      f"{last[1]['address']:#010x} {last[1]['name']} (line {last[0] + 1}): not in address order")
            last = (d.line, r)
    print(f"{bad} problems")
    sys.exit(1 if bad else 0)


def main():
    if len(sys.argv) < 2 or sys.argv[1] in ("-h", "--help"):
        sys.exit(__doc__)
    cmd, args = sys.argv[1], sys.argv[2:]
    fn = {"add": cmd_add, "rename": cmd_rename, "resync": cmd_resync, "rm": cmd_rm, "flag": cmd_flag,
          "show": cmd_show, "check": cmd_check}.get(cmd)
    if not fn:
        sys.exit(__doc__)
    fn(args)


if __name__ == "__main__":
    main()
