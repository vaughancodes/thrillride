#!/usr/bin/env python3
"""Compute decomp progress and write build/progress.json (+ append docs/history.jsonl).

Inputs
  config/binaries.json        from tools/identify.py (the targets and their code sizes)
  config/functions/<mod>.csv  from tools/ghidra.sh (every function: address,size,name,...)
  config/library.txt          optional; "<MODULE> 0xADDR name" lines for statically linked
                              CRT/SDK functions, counted separately (not game code)
  src/**/*.c|cpp              annotations directly above each decompiled function:
                                  // FUNCTION: THRILLRIDE 0x00401000
                                  // STATUS: WIP            (optional, default WIP)
  build/verify/**.json        optional; {"MODULE:0xADDR": {"status": "match"|"equiv"|"wip",
                              "score": 0..1}} from the diff tool, overrides // STATUS

Statuses: match (byte-identical), equiv (logic-equivalent, regalloc/ordering diffs),
wip (C written, not yet matching), todo (untouched).

  .venv/bin/python tools/progress.py [--no-history] [--quiet]
"""
import csv
import json
import re
import sys
import time
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
FUNCS = ROOT / "config" / "functions"
OUT = ROOT / "build" / "progress.json"
HIST = ROOT / "docs" / "history.jsonl"
ANNOT = re.compile(r"//\s*FUNCTION:\s*(\w+)\s+(0x[0-9a-fA-F]+)")
STAT = re.compile(r"//\s*STATUS:\s*(\w+)")
NAME = re.compile(r"^[\w\s\*&:<>,~]*?([A-Za-z_~][\w:~]*)\s*\(")
STATUSES = ("match", "equiv", "wip", "todo")


def mod_name(stem):
    return re.sub(r"\W", "_", stem).upper()


def load_segments():
    p = ROOT / "config" / "segments.json"
    if not p.exists():
        return {}
    return {k: [(int(a, 16), int(b, 16), u, kind) for a, b, u, kind in v]
            for k, v in json.loads(p.read_text()).items() if not k.startswith("_")}


def load_functions():
    """{binary_module: {addr: func}} with each func tagged with its tracking unit and kind."""
    segs = load_segments()
    mods = {}
    for f in sorted(FUNCS.glob("*.csv")) if FUNCS.exists() else []:
        rows = {}
        with f.open(newline="") as fh:
            for r in csv.DictReader(fh):
                a = int(r["address"], 16)
                if r["name"].startswith(("thunk_", "Ordinal_")) or int(r["size"]) == 0:
                    continue
                unit, kind = mod_name(f.stem), "game"
                for lo, hi, u, k in segs.get(f.stem, []):
                    if lo <= a < hi:
                        unit, kind = u, k
                        break
                if r["name"].startswith("Unwind@"):
                    kind = "library"  # compiler-generated EH funclets, emitted with their parent
                rows[a] = {"addr": a, "size": int(r["size"]), "name": r["name"], "unit": unit, "kind": kind}
        mods[mod_name(f.stem)] = rows
    return mods


def load_library():
    lib = set()
    p = ROOT / "config" / "library.txt"
    if p.exists():
        for line in p.read_text().splitlines():
            parts = line.split("#")[0].split()
            if len(parts) >= 2:
                lib.add((parts[0].upper(), int(parts[1], 16)))
    return lib


def scan_sources():
    found = {}
    for p in sorted((ROOT / "src").rglob("*")):
        if p.suffix not in (".c", ".cpp", ".h", ".hpp"):
            continue
        lines = p.read_text(errors="replace").splitlines()
        for i, line in enumerate(lines):
            m = ANNOT.search(line)
            if not m:
                continue
            status, fname = "wip", None
            for nxt in lines[i + 1:i + 8]:
                s = STAT.search(nxt)
                if s:
                    status = s.group(1).lower()
                    continue
                if nxt.strip().startswith("//") or not nxt.strip():
                    continue
                n = NAME.match(nxt)
                fname = n.group(1) if n else None
                break
            key = (m.group(1).upper(), int(m.group(2), 16))
            found[key] = {"file": str(p.relative_to(ROOT)), "line": i + 1,
                          "status": status if status in STATUSES else "wip", "src_name": fname,
                          "mtime": p.stat().st_mtime}
    return found


def source_file_names():
    """Original source file names recovered from assert/error strings, per unit."""
    p = ROOT / "config" / "source_files.json"
    return json.loads(p.read_text()) if p.exists() else {}


def add_discovered(mods, src, verify):
    """Functions agents found in gaps of Ghidra's analysis: add them (size from verify.py) and
    truncate any Ghidra function that had swallowed them."""
    segs = load_segments()
    names = {mod_name(k): k for k in segs}
    for (mod, a), s in src.items():
        funcs = mods.get(mod)
        if funcs is None or a in funcs:
            continue
        size = (verify.get(f"{mod}:{a:#010x}") or {}).get("size")
        parent = max((x for x in funcs if x < a), default=None)
        if parent is not None and parent + funcs[parent]["size"] > a:
            end = parent + funcs[parent]["size"]
            funcs[parent]["size"] = a - parent
            size = size or end - a
        if not size:
            continue  # not yet compiled; picked up after the next verify run
        unit, kind = mod, "game"
        for lo, hi, u, k in segs.get(names.get(mod, ""), []):
            if lo <= a < hi:
                unit, kind = u, k
        funcs[a] = {"addr": a, "size": size, "name": s["src_name"] or f"FUN_{a:08x}",
                    "unit": unit, "kind": kind, "discovered": True}


def compute():
    mods = load_functions()
    lib = load_library()
    src = scan_sources()
    verify = {}
    vroot = ROOT / "build" / "verify"
    for vp in sorted(vroot.rglob("*.json")):
        if not (ROOT / "src" / str(vp.relative_to(vroot))[:-5]).exists():
            continue  # stale result of a deleted/temporary source file
        try:
            verify.update(json.loads(vp.read_text()))
        except (OSError, ValueError):
            pass  # being written by a parallel verify run

    add_discovered(mods, src, verify)

    def blank():
        return {s: {"funcs": 0, "bytes": 0} for s in STATUSES} | {"total": {"funcs": 0, "bytes": 0}}

    overall, middleware = blank(), blank()
    library, per_mod, per_file, recent = {"funcs": 0, "bytes": 0}, {}, {}, []
    for mod, funcs in mods.items():
        for a, f in funcs.items():
            if (mod, a) in lib or f["kind"] == "library":
                library["funcs"] += 1
                library["bytes"] += f["size"]
                continue
            pm = per_mod.setdefault(f["unit"], blank() | {"kind": f["kind"], "binary": mod})
            s = src.get((mod, a))
            v = verify.get(f"{mod}:{a:#010x}")
            st = (v or {}).get("status") or (s["status"] if s else "todo")
            for bucket in ((overall if f["kind"] == "game" else middleware), pm):
                bucket[st]["funcs"] += 1
                bucket[st]["bytes"] += f["size"]
                bucket["total"]["funcs"] += 1
                bucket["total"]["bytes"] += f["size"]
            if s:
                pf = per_file.setdefault(s["file"], blank())
                pf[st]["funcs"] += 1
                pf[st]["bytes"] += f["size"]
                pf["total"]["funcs"] += 1
                pf["total"]["bytes"] += f["size"]
                recent.append({"module": mod, "addr": f"{a:#010x}", "name": s["src_name"] or f["name"],
                               "size": f["size"], "status": st, "file": s["file"],
                               "score": (v or {}).get("score"), "t": s["mtime"]})

    def pct(b, keys=("match",)):
        t = b["total"]["bytes"]
        return round(100 * sum(b[k]["bytes"] for k in keys) / t, 3) if t else 0.0

    binaries = []
    bj = ROOT / "config" / "binaries.json"
    if bj.exists():
        binaries = [{"path": b["path"], "sha1": b["sha1"], "size": b["size"], "linker": b["linker"],
                     "timestamp": b["timestamp"], "code_bytes": b["code_bytes"],
                     "rich": sorted({r["tool"] for r in b["rich"]})} for b in json.loads(bj.read_text())]
    recent.sort(key=lambda r: -r["t"])
    for r in recent:
        r["t"] = time.strftime("%Y-%m-%d %H:%M", time.localtime(r["t"]))
    return {
        "generated": time.strftime("%Y-%m-%d %H:%M:%S"),
        "phase": "decompiling" if mods else ("analysis" if binaries else "setup"),
        "binaries": binaries,
        "overall": overall | {"pct_match": pct(overall), "pct_done": pct(overall, ("match", "equiv"))},
        "library": library,
        "middleware": middleware | {"pct_match": pct(middleware)},
        "modules": {m: b | {"pct_match": pct(b), "pct_done": pct(b, ("match", "equiv"))}
                    for m, b in per_mod.items()},
        "source_files": source_file_names(),
        "files": {f: b | {"pct_match": pct(b)} for f, b in sorted(per_file.items())},
        "recent": recent[:40],
    }


def record_history(d):
    o = d["overall"]
    snap = {"t": d["generated"], "match": o["match"]["bytes"], "equiv": o["equiv"]["bytes"],
            "wip": o["wip"]["bytes"], "total": o["total"]["bytes"],
            "funcs_match": o["match"]["funcs"], "funcs_total": o["total"]["funcs"]}
    HIST.parent.mkdir(exist_ok=True)
    last = None
    if HIST.exists():
        lines = HIST.read_text().splitlines()
        last = json.loads(lines[-1]) if lines else None
    if not last or any(last.get(k) != snap[k] for k in snap if k != "t"):
        with HIST.open("a") as fh:
            fh.write(json.dumps(snap) + "\n")


def history():
    if not HIST.exists():
        return []
    return [json.loads(l) for l in HIST.read_text().splitlines() if l.strip()]


def main():
    d = compute()
    OUT.parent.mkdir(exist_ok=True)
    OUT.write_text(json.dumps(d, indent=1))
    if "--no-history" not in sys.argv:
        record_history(d)
    if "--quiet" not in sys.argv:
        o = d["overall"]
        print(f"[{d['phase']}] {o['match']['funcs']}/{o['total']['funcs']} functions matching, "
              f"{o['pct_match']:.2f}% of game code bytes ({o['pct_done']:.2f}% incl. equivalent); "
              f"{d['library']['funcs']} library functions excluded")


if __name__ == "__main__":
    main()
