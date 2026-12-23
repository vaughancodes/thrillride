# Matching notes: src/pinball/pb3d.cpp

Moved out of the source (decompilation notes, not the original developers' comments).
Addresses: config/symbols.csv.

## ReadInt
- before `void __cdecl PBDebugf(const char* fmt, ...);`: 0x402040 is an empty varargs function (release build of a debug printf); NullStub below is the same address.
- before `inline int ReadInt(TBFile* f)`: inline wrapper so the int reads go through the TBFile vtable (see pbcore.md).

## PBTable::~PBTable (PINBALL 0x00401540)
- at `PBWire*& w = m_wires;`: a reference to the member (not m_wires[i]) gives [base+iv] addressing

## PBCamera::WorldToScreen (PINBALL 0x00401ed0)
- before `int PBCamera::WorldToScreen(Vec3& p)`: one Vec3 reused for both steps (`c = Project(c)`): a separate `s` shares c's slot with the Project return temp (frame 0xc); reusing c keeps the temp apart (0x18, as original).

## MoveBalls (PINBALL 0x00402a70)
- before `(void)v.y;`: a source reference to v.y (no code) gives v + m_pos the original's y-term operand order.

## ToScreen
- before `static inline int ToScreen(PBTable* t, Vec3& v)`: projections go through a helper taking the table (the original reloads g_table into eax and the camera into ecx at every call, as in pbmap.cpp).

## CrossF
- before `static inline Vec3 CrossF(Vec3 a, Vec3 b)`: cross product with all three components computed before the result is built (DrawBall's side vector; the header Cross gives the wrong fadd operand order after it).

## PBCollision::Resolve (PINBALL 0x00403320)
- before `bool PBCollision::Resolve()`: PB_DOT is a macro so each use re-evaluates its args, matching the original's repeated ScaleTo temps. ScaleTo is called in the macro directly (no Unit() wrapper): the three return temps then live to the end of the expression, giving the original's 0x4c frame.

## EdgeHit (PINBALL 0x00403bb0)
- address comment removed (0x00406c80): `Vec3& o1, Vec3& o2);   // 0x00406c80 (pbgrid.cpp)`

## PointInPolygon2 (PINBALL 0x00404120)
- before `bool __fastcall PointInPolygon2(unsigned short* idx, Vec3* verts)`: The original hoists three copies of m_hitPoint out of the loop, one per dot term: PB_DOT(g_curBall->m_hitPoint - prev, c) re-evaluates the operator- argument per component.

## DrawFlippers (PINBALL 0x004045f0)
- before `extern bool g_paused;`: screen rect with a user-declared dtor (pinball/tbrect.h TBRect: every local gets an EH state).
- at `int fx = f->m_rect.x;`: x read first into its own local (load order)
