# Wave 19 toolbox2_ui report (no source changes) – leads for later waves
- DrawItem 0x4535b0: original loads -1 into ebx at entry (`or ebx,-1`) and compares i / m_colorX fields
  against ebx until the switch reuses ebx; ours uses immediates (and edi since it knows i == -1), then
  caches fg loads. Tried (no change): `none = -1` local (also `register`), hoisted `int fg = -1` with
  compares against fg, /O1 /Os. Open question: a shape keeping -1 live in a register.
- TBEditNotify 0x44f780: palette arm keeps a dead `lea edx,[eax+ecx*4+0x400]` (entry address) beside
  the load -> entry reached through a pointer/reference. Tried: TBIColor* / & local, *&, dword copy,
  memcpy (0.904), per-field via pointer (0.863).
- DrawString 0x456280: original re-reads *s from memory (`cmp byte [ebp],0x26` / `,0`); ours keeps al.
  unsigned-char casts, s[0]: identical; do/while, while(len), for(;;): 0.823.
- Compute 0x4564c0: residue = lea ecx,[edx+eax] for ctl->h + extra and add edx,eax for h + newY. All
  operand orders / decl orders identical or worse; `int limit` local required. --regs 60 s: nothing.
- Handle 0x450b60: original loads m_page into edx before setge/dec/and/inc then imul edx,eax; ours
  imul eax,[m_page]. Other residue: edx/ecx for m_sbFlags >> 2 test in case-3 else arm.
- vDraw 0x4548b0: original zeroes clip before r; swapping decls fixes stores, breaks regs (0.965).
- Tool nit: tools/diff.py --orig byte count accepts decimal only.
