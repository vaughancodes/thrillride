# Matching notes: include/toolbox/tbfileread.h

Moved out of the source (decompilation notes, not the original developers' comments).
Addresses: config/symbols.csv.

## TBReadChar
- before `static inline char TBReadChar(TBFile& f) { char c; f.Get(&c, 1); return c; }`: the originals read every field through inline helpers like these. Code that keeps `int n = TBReadShort(f)` then reloads `movsx reg, word [temp]` from the inlined helper's stack temp instead of spilling n, which is what the retail code does; `short s; f.Get(&s, 2);` doesn't.
