# Matching notes: src/toolbox2/tbatom.cpp

Moved out of the source (decompilation notes, not the original developers' comments).
Addresses: config/symbols.csv.

## TBAtomLoad (PINBALL 0x0044d400)
- before `int __fastcall TBAtomLoad(int table, TBFile* f, const char* chunk)`: the loop exits are `return count;`, not `break;`: with a single return after the loop the compiler shrink-wraps ebx/edi past the early returns, the original pushes them at entry.
