# Matching notes: src/toolbox2/asm_blend16.cpp

Moved out of the source (decompilation notes, not the original developers' comments).
Addresses: config/symbols.csv.

## TBBlend555To565 (PINBALL 0x00457130)
- before `typedef unsigned short TBPix16;`: C with inline __asm; __fastcall, register params homed to locals.
- address comment removed (0x004486e0): `// Span blenders for a 565 screen, plain alpha set (TBSelectBlend, 0x4486e0, puts these in the`
- address comment removed (0x0048dac8): `// slots at 0x48dac8.. when the format is 565 and neither 0x1000 nor 0x2000 is set). Source art`

## TBBlendFill565 (PINBALL 0x00457220)
- at `_emit 0x56`: hidden from the compiler, the original saves esi only here
