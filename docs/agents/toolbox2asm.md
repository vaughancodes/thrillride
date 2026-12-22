# toolbox2asm notes (hand-written asm / inline-asm parts of the Toolbox, Pinball.exe)

## Status (verify.py): 138 annotated in my files, all `match`
(+ toolbox2's TBMulDiv 0x457f00 / TBMulDivU 0x457f0e now `match` too, since verify.py trims padding;
those stay in toolbox2's files, untouched.)

| file | range | kind | count |
|---|---|---|---|
| src/toolbox2/asm_blit1.cpp | 0x44507a-0x44717b | MASM blitters (naked) | 50 |
| src/toolbox2/asm_blend8.cpp | 0x447920-0x4486df | C + inline asm (__fastcall) | 12 |
| src/toolbox2/asm_blit2.cpp | 0x4486e0-0x44a540 | selector 0x4486e0 + MASM blitters (naked) | 62 |
| src/toolbox2/asm_adpcm.cpp | 0x456fb3 | MASM (naked), ADPCM encode block | 1 |
| src/toolbox2/asm_blend16.cpp | 0x457130-0x4574ef | C + inline asm (__fastcall) | 4 |
| src/toolbox2/asm_blend16b.cpp | 0x4574f0-0x457efa | C + inline asm (__fastcall) | 8 |
| src/toolbox2/asm_rowflip.cpp | 0x458120 | MASM (naked), cdecl row flip | 1 |

## Left / not mine
- 0x444016-0x445079: the blitter module starts before 0x445000 (0x444f9b straddles 0x445000).
  They are the same MASM style (ebp frame, `add esp,-N`, unaligned) and should be done the same
  way. They're outside my package range; the owner of 0x444xxx should know they're asm.
- 0x447180 (ends ~0x447920, `ret 0x10`, thiscall): ordinary compiled C++ (esp frame, vtable
  calls), NOT inline asm. Not attempted; it belongs with a C package.
- 0x44a541 onwards is not mine.

## Function boundaries
- Pinball.csv lists almost none of these. Starts = `55 8b ec` right after `c3`/`c2 nn nn`/padding;
  they match the pointer tables at 0x474178-0x474660 (blitter dispatch, 4 entries per mode) and the
  selector at 0x4486e0, which writes the 4 blend slots 0x48dac8/cc/d0/d4 by (edx = 0x235 / 0x22b,
  ch & 0x10 / 0x20) -> 0x4574f0.., 0x457a40.., 0x457130.. (16-bit) and 0x447cd0.., 0x448220..,
  0x447920.. (8-bit/other).
- Some data pointers point *into* blitter code (e.g. 0x445241, 0x4450e5): self-modifying patch
  sites (`mov ax, word ptr [ebx*2+0]` gets its disp32 patched at runtime). Not function starts.
- Pinball.exe has no base relocations: absolute addresses can't be found from the reloc table;
  I treated any disp32/imm32 inside the image as a symbol (D_xxxxxxxx extern), which the .obj
  relocation then masks.

## Method (generator kept in my scratch dir; describe here so it can be redone)
1. Pure asm: capstone-disassemble the original and emit `extern "C" __declspec(naked) void f()
   { __asm { ... } }`, with labels for in-function branches, `short` on 2-byte jumps, `D_addr`
   externs for absolute addresses, then compile + compare and replace any instruction whose
   encoding differs with `_emit` bytes, iterating until clean.
   Only encoding difference found: MSVC inline asm assembles `cmp ax, 0` as `66 3d 00 00`,
   the original MASM used `66 83 f8 00` -> `_emit`. Capstone prints shift/rotate-by-1 without
   the `, 1` (add it), and `fmul st(3)` / `fmulp st(2)` need MSVC's two-operand spelling
   (`fmul st, st(3)`, `fmulp st(2), st`). `loop` must be treated as a branch.
2. C + inline asm (the blenders): `void __fastcall f(p1 /*ecx*/, p2 /*edx*/, stack args...)`.
   - If the original starts with `fld alpha; fcomp [1.0f]; ... test ah,0x40; je`, the C is
     `if (alpha == D_00466400 /*1.0f*/) { __asm {...} return; } __asm {...}`; otherwise one block.
   - Register params get homed to [ebp-8]/[ebp-4]. Matching the store order/slots needed
     explicit locals copied from the params (`void* l1 = p1; void* l2 = p2;`), declared in
     ascending stack-slot order (first declared = lowest address).
   - Functions with sub esp,0x14 / 0x10 take a 12-byte struct by value:
     `struct TBRGB { int r, g, b; }` and copy it to a local (`TBRGB c = color;`) — plain int
     copies get optimised away, a struct copy doesn't. Decl order decides the layout:
     s, d, c  -> s=-8, d=-4, c=-0x14 (0x457400, 0x457920, 0x447be0, 0x448100);
     s, c, d  -> s=-4, c=-0x10, and d homed into the dead param slot [ebp+0x10] (0x457df0,
     0x4485d0).
   - Callee-saved regs: the compiler pushes every ebx/esi/edi it sees in __asm. Where the
     original only pushes esi inside the asm (0x457220, 0x447a00 style fill functions), the
     esi-touching instructions are written as `_emit` (with a comment) so the compiler doesn't
     save esi in the prologue.
   - Parameter names are placeholders (l1/l2/a0..); semantics: (src, dst, count, alpha) blends
     for 555/565 pixel formats, fills with an RGB color, 8-bit alpha-mask blends (factor
     0x474c94 = 257.0039f), 16.16 factor stored to 0x4918bc.

## Globals seen (shared with whoever owns the blit setup code)
- 0x473fe0/0x473fe4, 0x474300/0x474304: per-blit source row step table (set in each prologue).
- 0x474200: 256-byte remap/translucency table; 0x48dac8..0x48dad4: active blend function slots.
- 0x4918a0..0x4918bc: blender scratch (count, per-channel values, 16.16 alpha).
- 0x466400 = 1.0f, 0x474c90 = 65536.0f, 0x474c94 = 257.0039f, 0x474c98 (float), 0x474428..30
  (RGB ints used by 0x457df0).

## Flags
- Toolbox flags (no /GX) are fine for all of this; naked functions don't care.

## Comment pass (toolbox2_asm) findings
- Dispatch index bits: 1 = flags&1 (colour 0 transparent), 2 = flags&0x100 (remap via table at 0x474200,
  identity by default), 4 = flags&0x80 (write only onto dst==0), 8 = flags&4 (checkerboard, parity arg,
  flips each row), 0x10 = flags&0x200 (XOR). Entries with 4 or 0x10 always colour-key; 0x10 is a no-op
  when 4 is set. Fills ignore bit 1; g_tbFill16 also ignores bit 2.
- Tables: g_tbScale8to16M 0x474178 -> 0x44507a..0x445bf1; g_tbBlit8 0x474318 and g_tbScale8 0x474398
  interleaved over 0x445e35..0x4470b0; g_tbRotBlit8 0x474460; g_tbScaleRot8 0x4744e0;
  g_tbFill16 0x474560; g_tbFill8 0x4745e0.
- TBSelectBlend format arg is the pixel format as a decimal number: 0x235 = 565, 0x22b = 555.
  Buffer flag 0x1000 = additive blend set, 0x2000 = tinted set.
- asm_blend8.cpp is misnamed: it holds the 555-screen blenders.
- 0x474c98 / 0x474420 hold int 58982 (0.9 in 16.16), used by the additive blenders; asm_blend16b.cpp
  declares D_00474c98 as float (misleading, harmless). Tint colour 0x474428..30 = 255,255,255.
- TBBlendAlpha888To565 (0x457330) and the other 3-byte copy blenders read 555 + alpha byte, not 888.
- Original bug: 8-bit span fill 0x449e70 masks ecx with ~3 after the byte loop zeroed it, so the dword
  loop never runs; each span draws only length&3 pixels.
- Mirrored 8->16 scalers use ebx = remap>>1, bl = index, [ebx*2]: remap table must be 512-byte aligned.
- Unreferenced: 0x445cd0, 0x445d98, ADPCM encoder 0x456fb3. TBFlipRows only called from the BMP
  reader (0x44f1e2).
