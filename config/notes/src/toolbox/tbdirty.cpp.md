# Matching notes: src/toolbox/tbdirty.cpp

Moved out of the source (decompilation notes, not the original developers' comments).
Addresses: config/symbols.csv.

## TBDirty::Add (PINBALL 0x00441f70)
- before `void TBDirty::Add(int x, int y, int w, int h, int* clip)`: the scan is a `while (cur != end)` with end = 0 at entry (MSVC rotates it; a do-while inside `if (cur)` puts the free-and-return blocks before the bounds update instead of after).

## TBDirty::AddLine (PINBALL 0x004422e0)
- before `struct Pt { int x, y; } lo, hi;`: the box is two point structs (lo.x stays in a stack slot, the rest go to registers).
- before `Pt a, e;`: the end points are struct locals (slot order) and the third box is computed in place into a and the midpoint before the stores.
- before `int mx0 = (e.x - a.x) / 2 + a.x;`: the midpoint is read through reference locals: with them the quarter points `mx += ..` / `my += ..` are computed in place in mx/my's registers as in the original (plain ints give the sums fresh scratch registers, 0.957 -> 0.988).
