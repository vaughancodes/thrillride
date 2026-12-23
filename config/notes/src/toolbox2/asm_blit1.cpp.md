# Matching notes: src/toolbox2/asm_blit1.cpp

Moved out of the source (decompilation notes, not the original developers' comments).
Addresses: config/symbols.csv.

## TBScale8To16Mirror (PINBALL 0x0044507a)
- before `#define TB_NAKED __declspec(naked)`: hand-written MASM in the original (no C prologue patterns, no 16-byte alignment), reproduced as naked functions with MSVC inline asm; D_xxxxxxxx are absolute addresses.
- address comment removed (0x00474178, 0x00474318, 0x00474398): `// 0x474178) and the plain and scaled 8->8 blitters (g_tbBlit8 0x474318, g_tbScale8 0x474398).`
