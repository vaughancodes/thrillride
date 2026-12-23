# Matching notes: src/toolbox2/asm_rowflip.cpp

Moved out of the source (decompilation notes, not the original developers' comments).
Addresses: config/symbols.csv.

## TBFlipRows (PINBALL 0x00458120)
- before `#define TB_NAKED __declspec(naked)`: hand-written MASM in the original (no C prologue patterns, no 16-byte alignment), reproduced as a naked function with MSVC inline asm; D_xxxxxxxx are absolute addresses.
