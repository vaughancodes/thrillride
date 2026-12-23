# Matching notes: include/pinball/pbcore.h

Moved out of the source (decompilation notes, not the original developers' comments).
Addresses: config/symbols.csv.

## MakeVec3
- address comment removed (0x004330c0, 0x004330e0): `#include "toolbox/tbstring.h"   // TBMemAlloc (0x004330c0, flags&1 = zeroed), TBMemFree (0x004330e0)`

## Scaled
- before `inline Vec3 Scaled(Vec3 v, float k) { Vec3 r; r.x = v.x * k; r.y = v.y * k; r.z = v.z * k; return r;`: v * k built in a named local: the caller's `a + Scaled(b, k)` keeps the temp in memory and loads a's y/z first (RayPlane 0x406a30, PBCollision::Resolve 0x403320); `a + b * k` folds differently.

## (file scope)
- address comment removed (0x0048940c): `#include "pinball/pbtabledesc.h"   // TableDesc* g_tableDLL (0x0048940c): the table DLL callbacks`
- address comment removed (0x00466440): `struct Timing { int v[21]; } m_timing;  // +0x118, copied from a const table at 0x00466440`
