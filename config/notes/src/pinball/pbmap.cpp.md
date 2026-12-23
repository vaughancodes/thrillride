# Matching notes: src/pinball/pbmap.cpp

Moved out of the source (decompilation notes, not the original developers' comments).
Addresses: config/symbols.csv.

## ToScreen
- before `static inline int ToScreen(PBTable* t, Vec3& v)`: a helper taking the table, not m_table->m_camera->WorldToScreen() inline: the original loads m_table into eax and the camera into ecx at every call (DrawWire/DrawFlippers/DrawLine).

## PBMap::DrawCircle (PINBALL 0x0042f1e0)
- before `struct MapRect {`: DrawCircle's rect: a ctor that converts the floats itself and NO dtor (the original has no EH frame, so not TBRect). Built as a temporary and copied (`r = MapRect(...)`): the copy keeps the three _ftol results in edi/ebx/eax until after the push, as in the original; direct init or plain stores write each result at once. The member copy ctor's h-before-w order is the original's store order.
- before `Vec3 s0;`: the original copies s.x as an int dword (kept in a register for the final *screen copy) after y/z; this bit copy is the closest spelling found. Remaining residue (0.958): three fsubp one slot late in the cross product and the s.z store of `c + ...`
