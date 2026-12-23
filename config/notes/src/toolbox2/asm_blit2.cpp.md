# Matching notes: src/toolbox2/asm_blit2.cpp

Moved out of the source (decompilation notes, not the original developers' comments).
Addresses: config/symbols.csv.

## TBSelectBlend (PINBALL 0x004486e0)
- before `#define TB_NAKED __declspec(naked)`: hand-written MASM in the original (no C prologue patterns, no 16-byte alignment), reproduced as naked functions with MSVC inline asm; D_xxxxxxxx are absolute addresses.
- address comment removed (0x00474460, 0x004744e0, 0x00474560): `// (g_tbRotBlit8 0x474460, g_tbScaleRot8 0x4744e0), the rectangle fills (g_tbFill16 0x474560,`
- address comment removed (0x004745e0): `// g_tbFill8 0x4745e0) and the span rasterizers behind TBBuffer::DrawLine / DrawEllipse.`
- address comment removed (0x0048dac8, 0x0048dacc): `// numbers = 0x235 / 0x22b). Points the four span-blend slots (0x48dac8 16-bit copy, 0x48dacc`
- address comment removed (0x0048dad4, 0x0048dad0): `// 16-bit + alpha byte copy, 0x48dad4 8-bit mask, 0x48dad0 solid fill) at the 565 blenders`
