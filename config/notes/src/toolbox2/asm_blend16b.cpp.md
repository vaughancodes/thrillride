# Matching notes: src/toolbox2/asm_blend16b.cpp

Moved out of the source (decompilation notes, not the original developers' comments).
Addresses: config/symbols.csv.

## TBBlendAdd555To565 (PINBALL 0x004574f0)
- before `struct TBRGB { int r, g, b; };`: C with inline __asm (__fastcall; MSVC homes ecx/edx into locals because the body uses __asm). Generated from the original instruction stream and checked with verify.py.
- address comment removed (0x004486e0): `// Span blenders for a 565 screen, additive and tinted sets (TBSelectBlend, 0x4486e0: buffer`
