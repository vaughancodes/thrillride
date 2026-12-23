# Matching notes: src/pinball/pbinthigh.cpp

Moved out of the source (decompilation notes, not the original developers' comments).
Addresses: config/symbols.csv.

## DrawScoreText (PINBALL 0x0040c8e0)
- before `void __fastcall DrawScoreText(int id, __int64 score, TBFont* font, bool blankZero, int align)`: id comes first (same __fastcall ABI as (score, id, ...)): callers then load both score halves before the font/blank args, as in the original.
