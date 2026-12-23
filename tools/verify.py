#!/usr/bin/env python3
"""Compile src/ files with MSVC 6 (under wibo) and score every function config/symbols.csv lists
for them (module, address, decorated symbol; tools/symbols.py) against the original binary.
Writes build/verify/<src path>.json (read by tools/progress.py) and refreshes the status/size
columns of those rows.

  .venv/bin/python tools/verify.py [src/file.cpp ...] [--show 0xADDR]

Matching rule: compiled function bytes == original bytes at the function's address, where
bytes covered by a relocation in the .obj (call/jmp targets, global addresses) are masked
on both sides. "equiv" = same length and instruction sequence (mnemonics) but differing
register allocation / operands; "wip" otherwise, with a similarity score.

Compiler: $THRILLRIDE_MSVC (a VC98 dir with Bin/CL.EXE) or tools/compilers/vc6*/ ;
flags per file from config/flags.json (glob -> flag string), default below.

Files outside src/ (scratch copies) are accepted: they compile with the flags of their origin file
(--flags-from src/<folder>/x.cpp, $THRILLRIDE_FLAGS_FROM, a `// FLAGS-FROM: src/...` line, or the one
src/ file with the same name; see origin_for; none of these is an error), print results, and write no
build/verify json.
"""
import difflib
import fnmatch
import json
import os
import re
import shutil
import struct
import subprocess
import sys
from pathlib import Path

import pefile
from capstone import CS_ARCH_X86, CS_MODE_32, Cs

ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT / "tools"))
import symbols  # noqa: E402  config/symbols.csv
OUTTAG = os.environ.get("THRILLRIDE_OUT", "")  # e.g. "_8447" -> build/obj_8447, build/verify_8447
BUILD = ROOT / "build" / ("obj" + OUTTAG)
DEFAULT_FLAGS = "/nologo /c /O2 /GX /W3 /MT /DWIN32 /D_WINDOWS"
WIBO = Path(os.environ.get("THRILLRIDE_WIBO", ROOT.parent / "thug2" / "tools" / "wibo"))
MODFILES = {"PINBALL": "Pinball.exe", "TBL6MAIN": "Tbl6Main.dll", "TBL6A": "Tbl6A.dll",
            "TBL6B": "Tbl6B.dll", "WONDLL": "WONDLL.dll"}
md = Cs(CS_ARCH_X86, CS_MODE_32)


def find_msvc():
    env = os.environ.get("THRILLRIDE_MSVC")
    # Default: the game's own compiler (c2.dll 12.00.8447, as recorded in the Rich headers).
    cands = [Path(env)] if env else [ROOT / "tools" / "compilers" / "toolchains" / "msvc-6.00-8447",
                                     ROOT / "tools" / "compilers" / "MSVC600" / "VC98"]
    for c in cands:
        for sub in ("Bin", "BIN", "bin"):
            if (c / sub / "CL.EXE").exists() or (c / sub / "cl.exe").exists():
                return c
    sys.exit("No MSVC 6 found: put a VC98 directory at tools/compilers/vc6/ or set THRILLRIDE_MSVC.")


FLAGS_FROM = re.compile(r"//\s*FLAGS-FROM:\s*(\S+)")
FLAGS_FROM_CLI = None  # set by --flags-from (verify.py, udiff.py, permute.py)
_warned = set()


def in_src(path):
    return Path(path).resolve().is_relative_to(ROOT / "src")


def origin_for(path, strict=True):
    """The src/ file a compile of `path` takes its flags (and quoted-include dir) from.
    A file under src/ is its own origin. A scratch copy elsewhere uses, in order: --flags-from,
    $THRILLRIDE_FLAGS_FROM, a `// FLAGS-FROM: src/<folder>/x.cpp` line in its first 40 lines, or the
    one src/ file with the same name. Nothing applies: an error (strict; the default /GX flags are
    wrong for toolbox files and silently give bad scores) unless $THRILLRIDE_FLAGS names the flags;
    None with strict=False."""
    path = Path(path).resolve()
    if in_src(path):
        return path
    for cand in (FLAGS_FROM_CLI, os.environ.get("THRILLRIDE_FLAGS_FROM")):
        if cand:
            return (ROOT / cand).resolve() if not Path(cand).is_absolute() else Path(cand)
    try:
        head = path.read_text(errors="replace").splitlines()[:40]
    except OSError:
        head = []
    for line in head:
        m = FLAGS_FROM.search(line)
        if m:
            return (ROOT / m.group(1)).resolve()
    same = [p for p in (ROOT / "src").rglob(path.name)]
    if len(same) == 1:
        return same[0]
    if not strict:
        return None
    msg = (f"{path} is outside src/ and names no flags origin "
           f"({'several' if same else 'no'} src/ files named {path.name}). "
           f"Pass --flags-from src/<folder>/x.cpp or add a `// FLAGS-FROM: src/<folder>/x.cpp` line.")
    if os.environ.get("THRILLRIDE_FLAGS"):
        if path not in _warned:
            _warned.add(path)
            print(f"note: {msg} Using $THRILLRIDE_FLAGS; quoted includes resolve from include/ only.",
                  file=sys.stderr)
        return None
    sys.exit(f"error: {msg}")


def flags_for(path):
    if os.environ.get("THRILLRIDE_FLAGS"):
        return os.environ["THRILLRIDE_FLAGS"]
    org = origin_for(path)
    fj = ROOT / "config" / "flags.json"
    if org is not None and fj.exists() and org.is_relative_to(ROOT):
        for pat, fl in json.loads(fj.read_text()).items():
            if fnmatch.fnmatch(str(org.relative_to(ROOT)), pat):
                return fl
    return DEFAULT_FLAGS


def obj_path(src):
    src = Path(src).resolve()
    if in_src(src):
        return BUILD / Path(os.path.relpath(src, ROOT / "src")).with_suffix(".obj")
    # Scratch copies: build/obj/_scratch/<path below ROOT, or the absolute path, flattened>.obj
    rel = os.path.relpath(src, ROOT) if src.is_relative_to(ROOT) else str(src).lstrip("/")
    return BUILD / "_scratch" / (rel.replace("/", "__").replace("..", "up") + ".obj")


def compile_one(src, msvc):
    BUILD.mkdir(parents=True, exist_ok=True)
    obj = obj_path(src)
    obj.parent.mkdir(parents=True, exist_ok=True)
    binname = next(n for n in ("Bin", "BIN", "bin") if (msvc / n).exists())
    cl = next(p for p in (msvc / binname).iterdir() if p.name.lower() == "cl.exe")
    # cl treats any argument starting with '/' as an option, so pass paths relative to ROOT.
    rel = lambda p: os.path.relpath(p, ROOT).replace("/", "\\")
    inc = next((p for p in msvc.iterdir() if p.name.lower() == "include"), msvc / "Include")
    # cl.exe keeps temp files in %TMP% and searches %PATH%, and wibo lists every directory it looks
    # in: with a busy /tmp (10k+ entries) that cost ~70 ms per compile. Private TMP, PATH = BIN only.
    tdir = BUILD / "_tmp" / str(os.getpid())
    tdir.mkdir(parents=True, exist_ok=True)
    env = dict(os.environ, INCLUDE=f"{rel(inc)};include", TMP=str(tdir), TEMP=str(tdir), PATH=str(msvc / binname))
    extra = []
    if not in_src(src):
        org = origin_for(src)
        if org is not None:  # the original's own folder, for its quoted local #includes
            extra = [f"/I{rel(org.parent)}"]
    cmd = [str(WIBO), str(cl), *flags_for(src).split(), "/Iinclude", *extra, f"/Fo{rel(obj)}", rel(src)]
    r = subprocess.run(cmd, capture_output=True, text=True, env=env, cwd=ROOT)
    shutil.rmtree(tdir, ignore_errors=True)
    if r.returncode:
        print(r.stdout + r.stderr)
        return None
    return obj


def take_flags_from(argv):
    """Strip `--flags-from X` / `--flags-from=X` from argv (in place) and remember X."""
    global FLAGS_FROM_CLI
    out, i = [], 0
    while i < len(argv):
        a = argv[i]
        if a == "--flags-from" and i + 1 < len(argv):
            FLAGS_FROM_CLI = argv[i + 1]
            i += 2
            continue
        if a.startswith("--flags-from="):
            FLAGS_FROM_CLI = a.split("=", 1)[1]
        else:
            out.append(a)
        i += 1
    argv[:] = out
    return FLAGS_FROM_CLI


def coff_functions(obj):
    """Return {symbol: (bytes, set(reloc_offsets))} for each function symbol in a COFF .obj."""
    data = obj.read_bytes()
    _, nsec, _, symptr, nsym, opt, _ = struct.unpack_from("<HHIIIHH", data, 0)
    secs = []
    for i in range(nsec):
        o = 20 + opt + 40 * i
        name = data[o:o + 8].rstrip(b"\0")
        _, _, rawsz, rawptr, relptr, _, nrel, _, chars = struct.unpack_from("<IIIIIIHHI", data, o + 8)
        relocs = set()
        for r in range(nrel):
            va, _, typ = struct.unpack_from("<IIH", data, relptr + 10 * r)
            relocs.update(range(va, va + 4))
        secs.append((name, data[rawptr:rawptr + rawsz], relocs, chars))
    strtab = symptr + 18 * nsym
    out, i = {}, 0
    syms = []
    while i < nsym:
        o = symptr + 18 * i
        raw = data[o:o + 8]
        if raw[:4] == b"\0\0\0\0":
            off = struct.unpack_from("<I", raw, 4)[0]
            name = data[strtab + off:data.index(b"\0", strtab + off)].decode()
        else:
            name = raw.rstrip(b"\0").decode(errors="replace")
        value, secnum, typ, cls, naux = struct.unpack_from("<IhHBB", data, o + 8)
        if secnum > 0 and (typ >> 4) == 2 and cls in (2, 3):  # function, external/static
            syms.append((secnum, value, name))
        i += 1 + naux
    for secnum, value, name in syms:
        sname, body, relocs, chars = secs[secnum - 1]
        if not chars & 0x20:
            continue
        ends = sorted(v for s, v, _ in syms if s == secnum and v > value) + [len(body)]
        end = ends[0]
        out[name] = (body[value:end], {r - value for r in relocs if value <= r < end})
    return out


def original_bytes(mod, addr, n):
    pe = pefile.PE(str(ROOT / "orig" / "game" / MODFILES[mod]), fast_load=True)
    return pe.get_data(addr - pe.OPTIONAL_HEADER.ImageBase, n)


def original_relocs(mod, addr, n):
    pe = pefile.PE(str(ROOT / "orig" / "game" / MODFILES[mod]))
    rva = addr - pe.OPTIONAL_HEADER.ImageBase
    out = set()
    for blk in getattr(pe, "DIRECTORY_ENTRY_BASERELOC", []):
        for e in blk.entries:
            if e.type and rva <= e.rva < rva + n:
                out.update(range(e.rva - rva, e.rva - rva + 4))
    return out


def mnemonics(b):
    return [i.mnemonic for i in md.disasm(b, 0)]


_STACK = re.compile(r"\[(esp|ebp)(?: [+-] 0x[0-9a-f]+)?\]")


def instructions(b):
    """Full instruction text (registers, stack offsets, immediates). Branch/call targets are dropped:
    they shift whenever any earlier instruction changes length, which is noise, not distance."""
    out = []
    for i in md.disasm(b, 0):
        m = i.mnemonic
        if m.startswith("j") or m in ("call", "loop", "loope", "loopne", "jecxz"):
            out.append(m)
        else:
            # Stack offsets are normalised: one extra local shifts every [esp+N], which would hide all
            # register progress. Which register addresses the frame still counts.
            out.append(m + " " + _STACK.sub(r"[\1+N]", i.op_str))
    return out


def closeness(a, b):
    """0..1 for a non-matching body a vs original b (both reloc-masked). Half instruction names, half
    full instructions, so getting registers and stack slots right counts as progress."""
    ma, mb = mnemonics(a), mnemonics(b)
    mn = 1.0 if ma == mb else difflib.SequenceMatcher(None, ma, mb, autojunk=False).ratio()
    fa, fb = instructions(a), instructions(b)
    full = difflib.SequenceMatcher(None, fa, fb, autojunk=False).ratio()
    return 0.5 * mn + 0.5 * full


def score(mod, addr, body, relocs):
    # Alignment padding differs (compiler emits nop, the image may have int3 or nothing):
    # compare only up to the last real instruction byte. No function ends in 0x90/0xcc.
    trimmed = body.rstrip(b"\x90\xcc")
    if trimmed:
        body = trimmed
    relocs = {r for r in relocs if r < len(body)}
    orig = original_bytes(mod, addr, len(body) + 16)
    mask = relocs | original_relocs(mod, addr, len(body))
    # rel32 call/jmp operands to other functions are relocations in the .obj; mask them on both.
    a = bytes(0 if i in mask else x for i, x in enumerate(body))
    b = bytes(0 if i in mask else x for i, x in enumerate(orig[:len(body)]))
    if a == b:
        return "match", 1.0
    ma, mb = mnemonics(body), mnemonics(orig[:len(body)])
    # For closeness each side masks only its OWN relocations: the cross mask above is right for the
    # exact-match test but zeroes opcode bytes once the two layouts differ.
    orl = original_relocs(mod, addr, len(body))
    a1 = bytes(0 if i in relocs else x for i, x in enumerate(body))
    b1 = bytes(0 if i in orl else x for i, x in enumerate(orig[:len(body)]))
    sc = round(min(closeness(a1, b1), 0.999), 3)
    return ("equiv" if ma == mb else "wip"), sc


NAME = re.compile(r"([A-Za-z_~][\w~]*(?:::[A-Za-z_~][\w~]*)*)\s*\(")


def symbol_file_of(src):
    """The repo-relative file whose config/symbols.csv rows describe src (scratch copies: their
    origin file, see origin_for)."""
    org = origin_for(src, strict=False) if not in_src(src) else Path(src).resolve()
    return symbols.rel(org) if org is not None else None


def annotated(src):
    """[(module, addr, '=<decorated symbol>')] for the functions config/symbols.csv puts in src
    (scratch copies: in their origin file), address order."""
    f = symbol_file_of(src)
    return [(r["module"], r["address"], "=" + r["symbol"] if r["symbol"] else None)
            for r in symbols.functions_in(f)] if f else []


def checked_equiv(src):
    """Addresses flagged equiv-checked in config/symbols.csv (reason in the note column): a
    human-verified functional equivalence (same instructions, only independent reorders / a
    consistent register swap) that the mnemonic test cannot see. Such a wip result is reported as
    equiv; the score is kept. `grep equiv-checked config/symbols.csv` lists them for the final revisit."""
    f = symbol_file_of(src)
    return {r["address"] for r in symbols.functions_in(f) if "equiv-checked" in r["flags"]} if f else set()


def sym_matches(sym, name):
    """Does COFF symbol `sym` (MSVC-decorated) name C++ function `name`?"""
    if not name:
        return False
    if name.startswith("="):
        return sym == name[1:]
    parts = name.split("::")
    if sym.lstrip("_").split("@")[0] == name:  # extern "C" (_f, _f@8)
        return True
    if not sym.startswith("?"):
        return False
    body = sym[1:].split("@@")[0]
    # template class segment "?$TBArray@D" -> "TBArray" (instantiation picked via // SYMBOL:)
    body = re.sub(r"\?\$(\w+)@[^@]*", r"\1", body)
    segs = body.split("@")
    last = parts[-1]
    if len(parts) >= 2 and last == parts[-2]:       # constructor  ??0Class@@
        return segs[0] == "?0" + parts[-2] and segs[1:] == parts[-3::-1][:len(segs) - 1]
    if last.startswith("~"):                         # destructor   ??1Class@@
        return segs[0] == "?1" + parts[-2]
    return segs[0] == last and segs[1:] == parts[-2::-1]


def record_status(src, results):
    """Refresh status/size of this file's function rows in config/symbols.csv (locked: verify runs
    in parallel). Rows are found by (module, address); nothing is added or removed here."""
    if os.environ.get("THRILLRIDE_NO_SYMBOL_UPDATE") or OUTTAG or not symbols.CSV.exists():
        return
    f = symbols.rel(src)
    want = {}
    for key, v in results.items():
        mod, a = key.split(":")
        want[(mod, int(a, 16))] = v
    if not any(r["file"] == f and (r["module"], r["address"]) in want and
               (r["status"] != want[(r["module"], r["address"])]["status"] or
                (want[(r["module"], r["address"])].get("size") and r["size"] != want[(r["module"], r["address"])]["size"]))
               for r in symbols.functions_in(f)):
        return
    with symbols.locked() as rows:
        for r in rows:
            if r["kind"] != "function" or r["file"] != f:
                continue
            v = want.get((r["module"], r["address"]))
            if not v or "error" in v:
                continue
            r["status"] = v["status"]
            if v.get("size"):
                r["size"] = v["size"]


def main():
    argv = sys.argv[1:]
    take_flags_from(argv)
    args = [a for a in argv if not a.startswith("--")]
    files = [Path(a).resolve() for a in args] or sorted((ROOT / "src").rglob("*.c*"))
    msvc = find_msvc()
    for src in files:
        results = {}
        ann = annotated(src)
        shown = {}  # print the source name, not the decorated symbol
        if symbol_file_of(src):
            shown = {(r["module"], r["address"], "=" + r["symbol"]): r["name"]
                     for r in symbols.functions_in(symbol_file_of(src))}
        if not ann:
            continue
        checked = checked_equiv(src)
        obj = compile_one(src, msvc)
        if not obj:
            for mod, addr, _ in ann:
                results[f"{mod}:{addr:#010x}"] = {"status": "wip", "score": 0.0, "error": "compile"}
        else:
            funcs = coff_functions(obj)
            for mod, addr, name in ann:
                hit = [k for k in funcs if sym_matches(k, name)]
                key = f"{mod}:{addr:#010x}"
                if len(hit) != 1:
                    results[key] = {"status": "wip", "score": 0.0,
                                    "error": f"symbol for {name!r}: {hit or 'none'}"}
                    print(f"nosym  0.000  {mod} {addr:#010x}  {shown.get((mod, addr, name), name)}  candidates={hit}"
                          + ("  (renamed? tools/sym.py resync " + symbols.rel(src) + ")" if shown else ""))
                    continue
                body, rel = funcs[hit[0]]
                st, sc = score(mod, addr, body, rel)
                note = ""
                if st == "wip" and addr in checked:
                    st, note = "equiv", "  [checked]"
                results[key] = {"status": st, "score": sc, "symbol": hit[0],
                                "size": len(body.rstrip(b"\x90\xcc")) or len(body)}
                if note:
                    results[key]["checked"] = True
                print(f"{st:6s} {sc:5.3f}  {mod} {addr:#010x}  {shown.get((mod, addr, name), name)}{note}")
        if not in_src(src):
            continue  # scratch copy: print only, never feed progress.py / the dashboard
        record_status(src, results)
        # One result file per source file, so parallel runs never clobber each other.
        out = ROOT / "build" / ("verify" + OUTTAG) / (os.path.relpath(src, ROOT / "src") + ".json")
        out.parent.mkdir(parents=True, exist_ok=True)
        out.write_text(json.dumps(results, indent=1))


if __name__ == "__main__":
    main()
