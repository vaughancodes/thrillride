#!/usr/bin/env python3
"""Unified (difflib) compiled-vs-original instruction diff; easier to read than diff.py for long functions.
  .venv/bin/python tools/udiff.py src/x.cpp 0xADDR [extra_orig_bytes]   (CUT=<hexaddr> env trims trailing tables)
  .venv/bin/python tools/udiff.py scratch/x.cpp 0xADDR --flags-from src/<folder>/x.cpp   (scratch copies)
"""
import sys, re, difflib
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parent))
import verify
from capstone import CS_ARCH_X86, CS_MODE_32, Cs
md = Cs(CS_ARCH_X86, CS_MODE_32)
md.detail = True
def dis(b, base, mask):
    """[(addr, text)] with relocated operands shown as R. Only the operand whose bytes the relocation
    covers is masked (displacement or immediate, from capstone's operand offsets), so a store of a
    relocated immediate keeps its stack offset: `mov [esp+0x24], R` is not `mov [esp], R`."""
    out=[]
    for i in md.disasm(b,0):
        s=f"{i.mnemonic} {i.op_str}"
        if i.mnemonic.startswith('j') or i.mnemonic=='call':
            s=re.sub(r'0x[0-9a-f]+|\b\d+\b','T',s) if '[' not in s or 'call' in s else s
            if i.mnemonic=='call' and '[' not in s: s='call T'
        hit=lambda off,sz: sz>0 and any(i.address+off+k in mask for k in range(sz))
        if hit(i.disp_offset,i.disp_size):
            s=re.sub(r'\[([^\]]*)\]',lambda g:'['+re.sub(r'(^|\s*[+-]\s*)-?(0x[0-9a-f]+|\d+)$',lambda d:' + R' if d.group(1) else 'R',g.group(1))+']',s)
        if hit(i.imm_offset,i.imm_size) and not s.endswith(']'):
            s=re.sub(r'(0x[0-9a-f]+|\b\d+\b)$','R',s)
        s=re.sub(r'0x4[0-9a-f]{5}\b','R',s)
        s=re.sub(r' \+ R\]',']',s); s=s.replace('[R]','[]')
        s=s.replace('fs:[0]','fs:[]')  # the .obj relocates __except_list (value 0); the image has no fixup
        out.append((base+i.address,s))
    return out
verify.take_flags_from(sys.argv)
src=Path(sys.argv[1]).resolve(); addr=int(sys.argv[2],16)
ann={ad:(m,nm) for m,ad,nm in verify.annotated(src)}
mod,name=ann[addr]
obj=verify.compile_one(src,verify.find_msvc())
funcs=verify.coff_functions(obj)
sym=[k for k in funcs if verify.sym_matches(k,name)][0]
body,rel=funcs[sym]
dbody=body.rstrip(b"\x90\xcc") or body  # alignment padding is not code (verify.py ignores it too)
orig=verify.original_bytes(mod,addr,len(dbody)+int(sys.argv[3]) if len(sys.argv)>3 else len(dbody))
om=verify.original_relocs(mod,addr,len(orig))
L=dis(dbody,addr,rel); R=dis(orig,addr,om)
import os
if os.environ.get('CUT'):
    c=int(os.environ['CUT'],16); L=[x for x in L if x[0]<c]; R=[x for x in R if x[0]<c]
a=[s for _,s in L]; b=[s for _,s in R]
for op,i1,i2,j1,j2 in difflib.SequenceMatcher(None,a,b,autojunk=False).get_opcodes():
    if op=='equal':
        continue
    print(f"--- {op} ours@{L[i1][0] if i1<len(L) else 0:x} orig@{R[j1][0] if j1<len(R) else 0:x}")
    for k in range(i1,i2): print("  - "+a[k])
    for k in range(j1,j2): print("  + "+b[k])
print(verify.score(mod,addr,body,rel))
