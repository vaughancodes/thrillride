# Matching notes: src/pinball/pbintmain.cpp

Moved out of the source (decompilation notes, not the original developers' comments).
Addresses: config/symbols.csv.

## NewGameKeyProc (PINBALL 0x0040e490)
- before `int __stdcall NewGameKeyProc(HWND hwnd, int msg, int id, int p4)`: the item cases `break` to ONE `return p4` (the compiler still copies the tail into each case); per-case `return p4` makes MSVC push ebx/esi at entry instead of in the 0x2400 case.
