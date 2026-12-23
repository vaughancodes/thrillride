# Matching notes: src/pinball/pbgrid.cpp

Moved out of the source (decompilation notes, not the original developers' comments).
Addresses: config/symbols.csv.

## PBGrid::PBGrid (PINBALL 0x00406770)
- before `float g_gridCellSize = kGridCellSize;`: dynamic initializer of g_gridCellSize: $E2 (the CRT init-table entry) jumps to $E1.

## AddPts
- before `static inline Vec3 AddPts(Vec3 a, Vec3 b)`: Vec3 addition that computes all three sums before building the result; ClosestPoints' two additions schedule like this (the header operator+ is right everywhere else).

## ClosestPoints (PINBALL 0x00406c80)
- STATUS: WIP 0.993. `Cross(u1, u2)` (not three float locals) gave the 0x48 frame and the
- before `bool __fastcall ClosestPoints(const Vec3& p1, const Vec3& d1, const Vec3& p2, const Vec3& d2, Vec3& `: operand order; the t1/t2 quotients written inline in the scale give `t * u.x`. Left: one store (o1.z) scheduled before the next fmul.

## GridCheckBall (PINBALL 0x004071b0)
- before `void __fastcall GridCheckBall()`: matched with two dead `if (0) goto` edges (tools/edgegrid.py, pair phase); before them the original's own g_curBall reload in the &= arm and its latch placement were missing (0.92). Wave 8: da/db spelled y + z + x via g_curBall-> gives the original's x, z, y fld order (8447).
- before `if (0) goto next;`: dead edges (no code), found by tools/edgegrid.py: a back edge from the end of the BallPlaneHit block into this arm and one from here to the switch end give the &= arm its own g_curBall reload and the original block layout (0.920 -> match).
- at `if (0) goto reset;`: dead edge (no code), found by tools/edgegrid.py
- at `next:;`: dead edge target (no code), found by tools/edgegrid.py

## NextCollision (PINBALL 0x00407640)
- before `PBCollision* __fastcall NextCollision()`: the indexed `&g_collisions[i]` loops fix the init order and `best != o` the cmp operand order; the early `if (!g_numCollisions) { ...; return 0; }` (rather than one enclosing `if (g_numCollisions) {...}`) fixed the ebx/ebp register choice (wave 9: equiv -> match).

## ResolveCollision (PINBALL 0x004076c0)
- before `bool ResolveCollision()`: The original has a dead load of g_curBall->m_active at the end of the m_obj block (volatile read).

## PBBall::GridCheck (PINBALL 0x00407740)
- before `bool PBBall::GridCheck(Vec3 d)`: logic right (note: the "no hit" exit really does not restore m_vel/g_curBall). Wave 26 (0.904 -> equiv 0.954): bool hit flag in the edge loop, the hit exit written at each site (no goto: fixes the saved/vel stack slots), the da/db early `continue`, cb dropped. Wave 36: match via the Vec3 edge[2] pair (frame homes follow element order).
- before `unsigned short* p = 0;`: p declared and zeroed at the top: its web starts before verts, so the loop head reloads p first
- at `if (da > 0.0f && db > 0.0f)`: early continue (not `if (da <= 0 || db <= 0) {..}`): fstp st(0) block before the latch
- before `Vec3 first = verts[*poly];`: first read via poly before `p = poly` (p then starts in poly's register)
- before `Vec3 edge[2];`: wave 36: prev/cur as one Vec3[2] edge (edge[0] = prev, edge[1] = cur): the scalar-replaced elements keep the array order for their frame homes (prev.z lower, as in the original); separate prev/cur locals put cur lower.
- before `bool h = false;`: the hit flag (join, then test) gives edge[0].z the register over p (C1)

## PBBall::FloorPoint (PINBALL 0x00407b10)
- before `Vec3 PBBall::FloorPoint()`: Matched by writing the downward ray as `m_vel.z = -best` (the source reference to best, not the dot's spelling, sets the z term's operand order).
- at `m_vel.z = -best;`: `-best`, not -6000.0f: the extra reference to best fixes the z-term operand order
