# Matching notes: src/pinball/pbsupt.cpp

Moved out of the source (decompilation notes, not the original developers' comments).
Addresses: config/symbols.csv.

## SetFadeImage (PINBALL 0x0042ca50)
- at `TBRect toRect(0, 0, img->width, img->height);`: case scope, not a block: own frame slot

## PBPauseClocks (PINBALL 0x0042d340)
- at `void __fastcall PBStub(int a);`: empty, ICF-folded
