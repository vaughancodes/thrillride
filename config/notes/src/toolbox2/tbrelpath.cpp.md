# Matching notes: src/toolbox2/tbrelpath.cpp

Moved out of the source (decompilation notes, not the original developers' comments).
Addresses: config/symbols.csv.

## TBRelativePath (PINBALL 0x004568b0)
- before `char* __fastcall TBRelativePath(const char* base, const char* path)`: one `return s_relPath;` at the end (if/else, the copy written in both else arms): with a return in each branch the compiler pushes esi at entry instead of shrink-wrapping it.
