# Matching notes: src/pinball/pbflip.cpp

Moved out of the source (decompilation notes, not the original developers' comments).
Addresses: config/symbols.csv.

## NewFlipper (PINBALL 0x00404830)
- before `void __fastcall NewFlipper(char left, Vec3 pos)`: Vec3 by-value param (frame size), chained `float ax = f->m_seg1.a.x = ...` locals fixed most of it. Pivot circle as direct field stores (only c.x goes through the CSE'd &m_pivotC, as in the original); the tip circle through a `PBCircle* tc` taken before the x ternary (wave 10: gives the original's early `lea eax,&m_tipC`; Set() did too but was 0.996 wip). Wave 11: the slot choice as one if / else-if / else chain fixed the g_flippers store registers. Wave 12: tip c.y stored direct (`f->m_tipC.c.y`), r still through tc (all direct loses the early lea: 0.976), equiv 0.990 -> wip 0.996. Left: r store and setne order, a.x/b.y fst field / fstp local order (not the declaration form; all 16 local/field-read combinations tried), px loaded before the m_baseFrame store. asin chosen by geometry (the _CI helper call is relocated, so asin/acos are indistinguishable). Wave 18 (--regs permuter): the tangent length as one inline expression (no dx/dy locals). Wave 33 (match): r stored through f right after c.y (as in the original) only keeps the early tc lea when the m_baseFrame choice is an if / else-if / else chain (not a ?: in the else arm) and the m_curTipC copy goes through tc; the r, px, py, tx read order gives the original's copy order (r's home before py's).

## UpdateFlippers (PINBALL 0x00404fb0)
- before `#pragma optimize("", off)`: the whole function was built without optimisation (frame pointer, every local in memory).
- before `void UpdateFlippers()`: Built with optimisation off (see pragma). /Od lays locals out in the order of the compiler's 16-bucket name hash (bucket 0 first, later declarations first within a bucket), so the local names were chosen to reproduce the original frame and are declared in reverse frame order. The temporaries (two per Vec3-returning call) need Vec3 to be a POD without constructors.

## FlipperNearest (PINBALL 0x00406240)
- before `Vec3 __fastcall FlipperNearest(PBFlipper* f, float px, float py)`: __fastcall free functions, not members: a fastcall caller loads ecx (the flipper) before the hidden return pointer, which is what the callers here do.

## SegmentNearest (PINBALL 0x00406350)
- before `Vec3 __fastcall SegmentNearest(PBSegment* s, float px, float py)`: The point-minus-start offset is a Vec3 (z unused): that is what keeps dx/dy on the FPU stack until t is formed.

## SegmentsCross (PINBALL 0x00406510)
- before `int __fastcall SegmentsCross(Vec3* a, Vec3* b, Vec3* c, Vec3* d)`: The side tests are dot products with the edge's 2D normal n = (dy, dx, 0): the z terms are folded away only after the z differences were kept, which is where the original's dead z stores come from (wave 24; plain `u.x * dy + u.y * dx` drops them).
