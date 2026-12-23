# Matching notes: src/toolbox2/tbavi.cpp

Moved out of the source (decompilation notes, not the original developers' comments).
Addresses: config/symbols.csv.

## TBAvi::Play (PINBALL 0x0044dba0)
- before `bool TBAvi::Play(HWND parent, const char* file, int x, int y, int w, int h, unsigned int flags)`: rc is filled with a struct copy, not four field stores: field stores fix the operand order of the centring sums (the fields referenced first come last in the canonical order).
