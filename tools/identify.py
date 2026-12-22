#!/usr/bin/env python3
"""Identify every PE file under orig/: hashes, sections, imports, and the Rich header
(which names the exact MSVC compiler/linker builds that produced the binary).

Writes config/binaries.json and prints a summary. Run:  .venv/bin/python tools/identify.py
"""
import hashlib
import json
import sys
from pathlib import Path

import pefile

ROOT = Path(__file__).resolve().parent.parent
ORIG = ROOT / "orig" / "game"
OUT = ROOT / "config" / "binaries.json"

# Rich header product ids -> toolchain (subset that matters for 1997-2001 builds).
# Source: public Rich header research (e.g. "Microsoft's Rich Signature", 2008) .
PRODID = {
    0x0001: "Import (old)", 0x0002: "Linker 5.10", 0x0004: "Linker 6.00",
    0x0006: "CVTRES 5.00", 0x0007: "Utc11 C (VC5)", 0x0008: "Utc11 C++ (VC5)",
    0x0009: "Utc12 Basic", 0x000a: "Utc12 C (VC6)", 0x000b: "Utc12 C++ (VC6)",
    0x000c: "Utc12 Basic", 0x000d: "Masm 6.13", 0x000e: "Masm 6.14 (VC6 SP)",
    0x000f: "Linker 5.11", 0x0010: "Linker 6.10", 0x0012: "Linker 5.12",
    0x0013: "Linker 6.12", 0x0015: "Utc12 C (VC6 SP)", 0x0016: "Utc12 C++ (VC6 SP)",
    0x0019: "Import (VC6)", 0x001c: "Utc12 C (VC6 SP5+)", 0x001d: "Utc12 C++ (VC6 SP5+)",
    0x005d: "Utc13 C (VC7.0)", 0x005e: "Utc13 C++ (VC7.0)", 0x005f: "Linker 7.00",
}

PE_EXT = {".exe", ".dll", ".ocx", ".drv", ".bnd", ".aud", ".cpl", ".ax"}


def sha1(p):
    return hashlib.sha1(p.read_bytes()).hexdigest()


def rich(pe):
    r = pe.parse_rich_header()
    if not r:
        return []
    vals = r["values"]
    out = []
    for i in range(0, len(vals), 2):
        comp, count = vals[i], vals[i + 1]
        prod, build = comp >> 16, comp & 0xFFFF
        out.append({"prodid": prod, "build": build, "count": count,
                    "tool": PRODID.get(prod, f"prodid {prod:#x}")})
    return out


def describe(path):
    pe = pefile.PE(str(path), fast_load=True)
    pe.parse_data_directories(directories=[pefile.DIRECTORY_ENTRY["IMAGE_DIRECTORY_ENTRY_IMPORT"],
                                           pefile.DIRECTORY_ENTRY["IMAGE_DIRECTORY_ENTRY_EXPORT"]])
    oh = pe.OPTIONAL_HEADER
    secs = [{"name": s.Name.rstrip(b"\0").decode(errors="replace"), "va": oh.ImageBase + s.VirtualAddress,
             "vsize": s.Misc_VirtualSize, "rawsize": s.SizeOfRawData,
             "exec": bool(s.Characteristics & 0x20000000)} for s in pe.sections]
    imports = {}
    for e in getattr(pe, "DIRECTORY_ENTRY_IMPORT", []):
        imports[e.dll.decode(errors="replace")] = len(e.imports)
    exports = len(pe.DIRECTORY_ENTRY_EXPORT.symbols) if hasattr(pe, "DIRECTORY_ENTRY_EXPORT") else 0
    return {
        "path": str(path.relative_to(ORIG)), "size": path.stat().st_size, "sha1": sha1(path),
        "machine": hex(pe.FILE_HEADER.Machine), "timestamp": pe.FILE_HEADER.TimeDateStamp,
        "linker": f"{oh.MajorLinkerVersion}.{oh.MinorLinkerVersion:02d}",
        "image_base": oh.ImageBase, "entry": oh.ImageBase + oh.AddressOfEntryPoint,
        "dll": bool(pe.FILE_HEADER.Characteristics & 0x2000),
        "code_bytes": sum(s["vsize"] for s in secs if s["exec"]),
        "sections": secs, "imports": imports, "n_exports": exports, "rich": rich(pe),
    }


def main():
    files = [p for p in sorted(ORIG.rglob("*")) if p.is_file() and p.suffix.lower() in PE_EXT]
    if not files:
        sys.exit("No PE files in orig/ yet.")
    res = []
    for p in files:
        try:
            d = describe(p)
        except pefile.PEFormatError:
            continue
        res.append(d)
        import time
        ts = time.strftime("%Y-%m-%d", time.gmtime(d["timestamp"]))
        print(f"{d['path']:40s} {d['size']:>9d}  code={d['code_bytes']:>8d}  linker {d['linker']}  built {ts}  sha1 {d['sha1'][:12]}")
        for r in d["rich"]:
            print(f"    {r['tool']:28s} build {r['build']:>5d}  x{r['count']}")
    OUT.parent.mkdir(exist_ok=True)
    OUT.write_text(json.dumps(res, indent=1))
    print(f"wrote {OUT.relative_to(ROOT)}")


if __name__ == "__main__":
    main()
