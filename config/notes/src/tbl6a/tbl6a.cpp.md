# Matching notes: src/tbl6a/tbl6a.cpp

Moved out of the source (decompilation notes, not the original developers' comments).
Addresses: config/symbols.csv.

## InitCars (TBL6A 0x100013e0)
- before `void InitCars()`: the position goes through a named Vec3 (all three loads before the stores).

## Car::Blocked (TBL6A 0x10001a10)
- before `bool Car::Blocked(int rock)`: the three-way chain per axis (lo written in every arm) is what puts lo/hi in the original's stack slots; a `?:` for hi with one shared lo store swaps them.

## TableUpdate (TBL6A 0x100025d0)
- before `void TableUpdate()`: compiler-generated for UpdateLamps' function-static rects[2]: $E8 is the atexit destructor (eh vector destructor iterator over the 2 rects), followed by ~ScrRect.
