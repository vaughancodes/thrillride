#!/usr/bin/env python3
"""Side-by-side disassembly: compiled function vs original.
  .venv/bin/python tools/diff.py src/pinball/pb3d.cpp 0x00401000      (compiles first)
  .venv/bin/python tools/diff.py --orig PINBALL 0x00401000 [n_bytes]  (original only)"""
import sys
from capstone import CS_ARCH_X86, CS_MODE_32, Cs
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parent))
import verify  # noqa: E402

md = Cs(CS_ARCH_X86, CS_MODE_32)


def dis(b, base, mask=()):
    out = []
    for i in md.disasm(b, 0):
        hexs = "".join("??" if i.address + k in mask else f"{x:02x}" for k, x in enumerate(i.bytes))
        out.append(f"{base + i.address:08x} {hexs:<16s} {i.mnemonic} {i.op_str}")
    return out


def main():
    a = sys.argv[1:]
    if a[0] == "--orig":
        mod, addr = a[1].upper(), int(a[2], 16)
        n = int(a[3]) if len(a) > 3 else 256
        print("\n".join(dis(verify.original_bytes(mod, addr, n), addr)))
        return
    src, addr = Path(a[0]).resolve(), int(a[1], 16)
    ann = {ad: (m, nm) for m, ad, nm in verify.annotated(src)}
    mod, name = ann[addr]
    obj = verify.compile_one(src, verify.find_msvc())
    if not obj:
        sys.exit(1)
    funcs = verify.coff_functions(obj)
    sym = [k for k in funcs if verify.sym_matches(k, name)]
    if len(sym) != 1:
        sys.exit(f"symbol for {name}: {sym} (all: {list(funcs)})")
    body, rel = funcs[sym[0]]
    orig = verify.original_bytes(mod, addr, len(body))
    omask = verify.original_relocs(mod, addr, len(body))
    L, R = dis(body, addr, rel), dis(orig, addr, omask)
    print(f"{'COMPILED ' + sym[0]:<62s} | ORIGINAL {mod} {addr:#010x}")
    for i in range(max(len(L), len(R))):
        l = L[i] if i < len(L) else ""
        r = R[i] if i < len(R) else ""
        flag = " " if l[9:].split(" ", 1)[-1] == r[9:].split(" ", 1)[-1] else "*"
        print(f"{l[:60]:<60s} {flag}| {r[:60]}")
    print(verify.score(mod, addr, body, rel))


if __name__ == "__main__":
    main()
