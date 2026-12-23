# Matching notes: src/toolbox2/asm_blend8.cpp

Moved out of the source (decompilation notes, not the original developers' comments).
Addresses: config/symbols.csv.

## TBBlend555To555 (PINBALL 0x00447920)
- before `struct TBRGB { int r, g, b; };`: C with inline __asm (__fastcall; MSVC homes ecx/edx into locals because the body uses __asm). Generated from the original instruction stream and checked with verify.py.
- address comment removed (0x004486e0): `// (0x447cd0..0x448100) and tinted (0x448220..0x4485d0) sets, picked by TBSelectBlend (0x4486e0)`

## TBBlendFill555 (PINBALL 0x00447a00)
- before `void* c = count;`: esi used only inside __asm and not saved by the original prologue: emitted as raw bytes
