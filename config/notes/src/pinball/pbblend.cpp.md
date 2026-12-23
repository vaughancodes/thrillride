# Matching notes: src/pinball/pbblend.cpp

Moved out of the source (decompilation notes, not the original developers' comments).
Addresses: config/symbols.csv.

## BlendAlpha (PINBALL 0x0042c8a0)
- before `void __fastcall BlendAlpha(const void* a, const void* b, void* dst, int n, int alpha)`: one statement per channel with plain int temps c/t; a macro expression per channel let the scheduler interleave the channels (0.73).
