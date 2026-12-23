// pbgrid.cpp - collision grid and the per-step physics driver.
// The table's polygons are bucketed into a grid of 1140-unit square cells (3 ball radii) in the
// x/y plane; each cell lists (object, polygon) pairs. Every physics step the balls are tested
// only against their own cell: faces they move into become PBCollision records, which are then
// resolved nearest first. Also finds the floor under a ball (for rolling and the shadow).
//
// Object types (PBWire::m_20): 3/4 = triggers (no bounce, fire Collide_<name> on entry), 7 =
// ignored here, anything else = solid. Objects without flag 0x1000000 are skipped; the low
// bits of m_flags record which balls (PBBall::m_mask) are currently inside a trigger.
#include <math.h>
#include <string.h>
#include "pinball/pbcore.h"

extern const float kGridCellSize;   // 0x004664cc (1140.0f)

// DECOMP: dynamic initializer of g_gridCellSize: $E2 (the CRT init-table entry) jumps to $E1.
// FUNCTION: PINBALL 0x00406750
// SYMBOL: _$E2
// FUNCTION: PINBALL 0x00406760
// SYMBOL: _$E1
float g_gridCellSize = kGridCellSize;   // 0x00476a00

// FUNCTION: PINBALL 0x00406770
PBGrid::PBGrid()
{
    memset(this, 0, sizeof(PBGrid));
}

// FUNCTION: PINBALL 0x00406790
void PBGrid::Free()
{
    for (int i = 0; i < m_numCells; i++) {
        if (m_cells[i].m_data)
            TBMemFree(m_cells[i].m_data);
    }
    m_numCells = 0;
    m_layers = 0;
    m_rows = 0;
    m_cols = 0;
    if (m_cells)
        TBMemFree(m_cells);
    m_cells = 0;
    if (m_unused38)
        TBMemFree(m_unused38);
    m_unused38 = 0;
    if (m_unused3c)
        TBMemFree(m_unused3c);
    m_unused3c = 0;
}

// FUNCTION: PINBALL 0x00406800
bool PBGrid::AddBall(PBBall* b)
{
    if (b && b->m_active) {
        b->m_gridCell = CellAt(b->m_pos);
        if (b->m_gridCell == -1)
            return false;
    }
    return true;
}

// Cell index for p, or -1 off the grid. The origin is the top-left corner: x grows to the right,
// y decreases down the rows.
// FUNCTION: PINBALL 0x00406850
int PBGrid::CellAt(Vec3 p)
{
    PBGridCell* last = &m_cells[m_numCells - 1];
    if (p.x <= last->m_max.x && p.x >= m_origin.x && p.y >= last->m_max.y && p.y <= m_origin.y)
        return (int)(fabs(p.y - m_origin.y) / kGridCellSize) * m_cols + (int)(fabs(p.x - m_origin.x) / kGridCellSize);
    return -1;
}

static inline int ReadInt(TBStream* s)
{
    int v;
    s->Read(&v, 4);
    return v;
}

// Last chunk of the .3dtable file: header, then per cell: count, count (obj, poly) shorts, bounds.
// FUNCTION: PINBALL 0x004068e0
void PBGrid::Load(TBStream* s)
{
    m_rows = ReadInt(s);
    m_cols = ReadInt(s);
    m_layers = ReadInt(s);
    m_numCells = ReadInt(s);
    s->Read(&m_origin, 12);
    m_cells = (PBGridCell*)TBMemAlloc(m_numCells * sizeof(PBGridCell), 1);
    PBAssert(m_cells != 0, true, "D:\\PB\\GAME\\Source\\pbgrid.cpp", 825, "Ran out of memory or disk space.");
    for (int i = 0; i < m_numCells; i++) {
        PBGridCell* c = &m_cells[i];
        c->m_count = ReadInt(s);
        c->m_data = TBMemAlloc(c->m_count * 4, 0);
        PBAssert(c->m_data != 0, true, "D:\\PB\\GAME\\Source\\pbgrid.cpp", 834, "Ran out of memory or disk space.");
        s->Read(c->m_data, c->m_count * 4);
        s->Read(&c->m_min, 12);
        s->Read(&c->m_max, 12);
        c->m_unused28 = ReadInt(s);
    }
}

// Intersects the ray p + t*dir with the plane dot(n, x) + d = 0; false if parallel.
// FUNCTION: PINBALL 0x00406a30
bool __fastcall RayPlane(const Vec3& n, const Vec3& dir, float d, const Vec3& p, Vec3& out)
{
    float denom = n.x * dir.x + n.y * dir.y + n.z * dir.z;
    if (denom == 0.0f)
        return false;
    float t = -(n.x * p.x + n.y * p.y + n.z * p.z + d);
    t /= denom;
    out = p + Scaled(dir, t);
    return true;
}

// m_hitPoint = where g_curBall's contact point (m_contact) meets the current polygon's plane along
// its velocity.
// FUNCTION: PINBALL 0x00406b10
bool BallPlaneHit()
{
    Vec3 n;
    n = g_curBall->m_hitNormal * (1.0f / g_curBall->m_normalLen);
    float len = Length(g_curBall->m_vel);
    if (len == 0.0f)
        return false;
    Vec3 dir;
    dir = g_curBall->m_vel * (1.0f / len);
    Vec3 hit;
    Vec3& v = g_curBall->m_hitVert;
    float d = -(n.x * v.x + n.y * v.y + n.z * v.z);
    if (!RayPlane(n, dir, d, g_curBall->m_contact, hit))
        return false;
    g_curBall->m_hitPoint = hit;
    return true;
}

// DECOMP: Vec3 addition that computes all three sums before building the result; ClosestPoints'
// DECOMP: two additions schedule like this (the header operator+ is right everywhere else).
static inline Vec3 AddPts(Vec3 a, Vec3 b)
{
    float x = a.x + b.x;
    float y = a.y + b.y;
    float z = a.z + b.z;
    Vec3 r;
    r.x = x;
    r.y = y;
    r.z = z;
    return r;
}

// Closest points o1/o2 between the infinite lines p1 + s*d1 and p2 + t*d2. Leaves the unit
// directions in g_curBall->m_lineDir1/2 for EdgeHit. False if a direction is zero or parallel.
// FUNCTION: PINBALL 0x00406c80
// EQUIV-CHECKED: same instructions; one independent fmul/int-store reorder (A1). Revisit at the end.
// STATUS: WIP 0.993. `Cross(u1, u2)` (not three float locals) gave the 0x48 frame and the
// DECOMP: operand order; the t1/t2 quotients written inline in the scale give `t * u.x`. Left: one
// DECOMP: store (o1.z) scheduled before the next fmul.
bool __fastcall ClosestPoints(const Vec3& p1, const Vec3& d1, const Vec3& p2, const Vec3& d2, Vec3& o1, Vec3& o2)
{
    float len = Length(d1);
    if (len == 0.0f)
        return false;
    Vec3 u1 = d1 * (1.0f / len);
    len = Length(d2);
    if (len == 0.0f)
        return false;
    Vec3 u2 = d2 * (1.0f / len);
    g_curBall->m_lineDir1 = u1;
    g_curBall->m_lineDir2 = u2;
    Vec3 c = Cross(u1, u2);
    float det = c.z * c.z + c.y * c.y + c.x * c.x;
    if (det == 0.0f)
        return false;
    Vec3 diff = p2 - p1;
    o1 = AddPts(p1, u1 * (((c.z * u2.y - c.y * u2.z) * diff.x - (c.z * u2.x - c.x * u2.z) * diff.y + (c.y * u2.x - c.x * u2.y) * diff.z) / det));
    o2 = AddPts(p2, u2 * (((c.z * u1.y - c.y * u1.z) * diff.x - (c.z * u1.x - c.x * u1.z) * diff.y + (c.y * u1.x - c.x * u1.y) * diff.z) / det));
    return true;
}

void UpdateBallTimers();
void CollideAllBalls();             // 0x00402050 (pb3d.cpp)
void FlippersFrame();               // 0x00404fb0 (pbflip.cpp)
void GridAllBalls();
PBCollision* __fastcall NextCollision();
bool ResolveCollision();
void __fastcall MoveBalls();                   // 0x00402a70 (pb3d.cpp)
extern unsigned g_curBallMask;           // 0x0047bb5c current ball mask
extern const Vec3 kZeroVec2;        // 0x004664d8
extern PBWire* g_objects;      // 0x00489414 (== g_table->m_wires)

// Runs n physics steps: timers, ball-ball, flippers, ball-table collisions (nearest first),
// then the moves.
// FUNCTION: PINBALL 0x00406ff0
void __fastcall PhysicsSteps(unsigned n)
{
    for (; n > 0; n--) {
        UpdateBallTimers();
        g_numCollisions = 0;
        g_curCollision = g_collisions;
        CollideAllBalls();
        FlippersFrame();
        GridAllBalls();
        for (g_curCollision = NextCollision(); g_curCollision; g_curCollision = NextCollision()) {
            g_curCollision->m_ball->m_hit = 1;
            if (g_curCollision->m_type == 4)
                g_curBall->m_hitPoint = g_curCollision->m_point;
            ResolveCollision();
            g_curCollision->m_time = 25000.0f;   // consumed
        }
        MoveBalls();
    }
}

// Expires the m_holdUntil hold (lifting the ball out of anything it now overlaps) and the m_parkUntil park
// timer; clears every ball's per-step hit flag.
// FUNCTION: PINBALL 0x004070b0
void UpdateBallTimers()
{
    int now = g_curTime;
    for (int i = 0; i < PB_MAX_BALLS; i++) {
        PBBall* b = &g_balls[i];
        if (b->m_active) {
            b->m_hit = 0;
            if (b->m_holdUntil && b->m_holdUntil < now) {
                while (b->CheckMove(kZeroVec2))
                    b->m_pos.z += 380.0f;
                b->m_holdUntil = 0;
            }
            if (b->m_parkUntil && b->m_parkUntil < now)
                b->m_parkUntil = 0;
        }
    }
}

void __fastcall GridCheckBall();
bool BallPlaneHit();

// FUNCTION: PINBALL 0x00407170
void GridAllBalls()
{
    for (int i = 0; i < PB_MAX_BALLS; i++) {
        g_curBall = &g_balls[i];
        if (g_curBall->m_active) {
            g_curBallMask = g_curBall->m_mask;
            GridCheckBall();
        }
    }
}

void __fastcall FollowWire(PBBall* b);                    // 0x00407fc0 (pbphys.cpp)
void __fastcall PlaneContact(Vec3* rel, Vec3* next);      // 0x00403610 (pb3d.cpp)
bool __fastcall PointInPolygon(unsigned short* poly, Vec3* verts);   // 0x00403820 (pb3d.cpp)
void __fastcall RecordHit(int obj, unsigned short* poly);        // 0x004039c0 (pb3d.cpp)
void __fastcall EdgeTest(unsigned short* poly, Vec3* verts, int obj, unsigned short* unused);
bool __fastcall EdgeHit(Vec3 a, Vec3 b);                  // 0x00403bb0 (pb3d.cpp)
PBCollision* NewCollision();                              // 0x00407e20 (pbphys.cpp)

struct PBGridEntry {
    short obj;
    short poly;
};

// Queues collisions for g_curBall against the polygons in its grid cell. A face counts only if
// the ball moves against its normal and the contact point crosses the plane this step; a miss
// inside the plane falls back to the polygon's edges.
// FUNCTION: PINBALL 0x004071b0
// DECOMP: matched with two dead `if (0) goto` edges (tools/edgegrid.py, pair phase); before them the
// DECOMP: original's own g_curBall reload in the &= arm and its latch placement were missing (0.92).
// DECOMP: Wave 8: da/db spelled y + z + x via g_curBall-> gives the original's x, z, y fld order (8447).
void __fastcall GridCheckBall()
{
    g_curBall->m_speedSq = g_curBall->m_vel.x * g_curBall->m_vel.x + g_curBall->m_vel.y * g_curBall->m_vel.y + g_curBall->m_vel.z * g_curBall->m_vel.z;
    if (g_curBall->m_state == 2) {   // riding a wire
        FollowWire(g_curBall);
        return;
    }
    if (g_curBall->m_holdUntil || g_curBall->m_speedSq == 0.0f || g_curBall->m_gridCell == -1)
        return;
    PBGridCell* cell = &g_table->m_grid->m_cells[g_curBall->m_gridCell];
    for (int i = 0; i < cell->m_count; i++) {
        PBWire* obj = &g_objects[((PBGridEntry*)cell->m_data)[i].obj];
        if (!(obj->m_flags & 0x1000000))   // object disabled
            continue;
        switch (obj->m_type) {
        case 3:
        case 4:
            if (!obj->Contains()) {   // trigger: fires once on entry, re-arms when the ball leaves
                obj->m_flags &= ~g_curBallMask;
            reset:
                // DECOMP: dead edges (no code), found by tools/edgegrid.py: a back edge from the end of the
                // DECOMP: BallPlaneHit block into this arm and one from here to the switch end give the &=
                // DECOMP: arm its own g_curBall reload and the original block layout (0.920 -> match).
                if (0) goto next;
            } else if (!(g_curBallMask & obj->m_flags)) {
                obj->m_flags |= g_curBallMask;
                g_curBall->m_lastObject = ((PBGridEntry*)cell->m_data)[i].obj;
                if (obj->m_onEnd)
                    obj->m_onEnd(g_curBall);
                if (!g_curBall->m_active || g_curBall->m_holdUntil)
                    return;
            }
            break;
        case 7:
            break;
        default: {
            unsigned short* poly = (unsigned short*)((char*)obj->m_polys + ((PBGridEntry*)cell->m_data)[i].poly * 12);
            Vec3* verts = g_table->m_verts;
            if (poly[5] == 0xffff)   // no normal
                break;
            g_curBall->m_hitNormal = verts[poly[5]];
            if (g_curBall->m_hitNormal.x * g_curBall->m_vel.x + g_curBall->m_hitNormal.y * g_curBall->m_vel.y + g_curBall->m_hitNormal.z * g_curBall->m_vel.z < 0.0f) {
                g_curBall->m_normalLen = Length(g_curBall->m_hitNormal);
                g_curBall->m_hitVert = verts[poly[0]];
                Vec3 a, b;
                PlaneContact(&a, &b);
                if (BallPlaneHit()) {
                    float da = a.y * g_curBall->m_hitNormal.y + a.z * g_curBall->m_hitNormal.z + a.x * g_curBall->m_hitNormal.x;
                    float db = b.y * g_curBall->m_hitNormal.y + b.z * g_curBall->m_hitNormal.z + b.x * g_curBall->m_hitNormal.x;
                    if (da <= 0.0f || db <= 0.0f) {
                        if (da >= 0.0f && db < 0.0f && PointInPolygon(poly, verts)) {   // in front now, behind after the step
                            RecordHit(((PBGridEntry*)cell->m_data)[i].obj, poly);
                            g_curCollision->m_ball = g_curBall;
                            g_curCollision = NewCollision();
                        } else if (db < 0.0f) {
                            EdgeTest(poly, verts, ((PBGridEntry*)cell->m_data)[i].obj, poly);
                        }
                    }
                    if (0) goto reset;   // DECOMP: dead edge (no code), found by tools/edgegrid.py
                }
            }
        }
        next:;   // DECOMP: dead edge target (no code), found by tools/edgegrid.py
        }
    }
}


// Polygon edges as capsules (EdgeHit); edges flat on the playfield (z == 0) are skipped.
// FUNCTION: PINBALL 0x004074f0
void __fastcall EdgeTest(unsigned short* poly, Vec3* verts, int obj, unsigned short* unused)
{
    Vec3 first = verts[*poly];
    Vec3 prev = first;
    do {
        poly++;
        Vec3 cur;
        if (*poly != 0xffff)
            cur = verts[*poly];
        else
            cur = first;
        if ((prev.z != 0.0f || cur.z != 0.0f) && EdgeHit(prev, cur)) {
            g_curCollision->m_obj = obj;
            g_curCollision->m_kick = g_table->m_wires[obj].m_kick;
            g_curCollision->m_kickMin = g_table->m_wires[obj].m_kickMin;
            g_curCollision->m_bounce = g_table->m_wires[obj].m_bounce;
            g_curCollision->m_ball = g_curBall;
            g_curCollision = NewCollision();
        }
        prev = cur;
    } while (*poly != 0xffff);
}

// Nearest (smallest m_time) pending collision whose ball hasn't been hit yet this step; sets
// g_curBall. NULL when none are left.
// DECOMP: the indexed `&g_collisions[i]` loops fix the init order and `best != o` the cmp operand
// DECOMP: order; the early `if (!g_numCollisions) { ...; return 0; }` (rather than one enclosing
// DECOMP: `if (g_numCollisions) {...}`) fixed the ebx/ebp register choice (wave 9: equiv -> match).
// FUNCTION: PINBALL 0x00407640
PBCollision* __fastcall NextCollision()
{
    if (!g_numCollisions) {
        g_curBall = 0;
        return 0;
    }
    int i;
    PBCollision* best;
    for (i = 0; i < g_numCollisions; i++) {
        best = &g_collisions[i];
        if (!best->m_ball->m_hit)
            break;
    }
    if (i < g_numCollisions) {
        for (int j = 0; j < g_numCollisions; j++) {
            PBCollision* o = &g_collisions[j];
            if (best != o && !o->m_ball->m_hit && best->m_time > o->m_time)
                best = o;
        }
        if (best->m_time != 25000.0f) {
            g_curBall = best->m_ball;
            return best;
        }
    }
    g_curBall = 0;
    return 0;
}

// Bounces g_curBall off g_curCollision and calls the table object's Collide_ proc. Flipper
// contacts have negative ids and object 0 never calls back.
// FUNCTION: PINBALL 0x004076c0
// DECOMP: The original has a dead load of g_curBall->m_active at the end of the m_obj block (volatile read).
bool ResolveCollision()
{
    if (g_curBall->m_state == 2)
        return false;
    if (!g_curCollision->Resolve()) {
        g_curCollision->m_time = 25000.0f;
        return false;
    }
    if (g_curCollision->m_obj > 0) {
        g_curBall->m_lastObject = g_curCollision->m_obj;
        if (g_objects[g_curCollision->m_obj].m_onEnd)
            g_objects[g_curCollision->m_obj].m_onEnd(g_curBall);
        *(volatile int*)&g_curBall->m_active;
    }
    return true;
}

// True if moving by d would hit table geometry (triggers ignored); used by CheckMove.
// FUNCTION: PINBALL 0x00407740
// DECOMP: logic right (note: the "no hit" exit really does not restore m_vel/g_curBall).
// DECOMP: Wave 26 (0.904 -> equiv 0.954): bool hit flag in the edge loop, the hit exit written at
// DECOMP: each site (no goto: fixes the saved/vel stack slots), the da/db early `continue`, cb dropped.
// DECOMP: Wave 36: match via the Vec3 edge[2] pair (frame homes follow element order).
bool PBBall::GridCheck(Vec3 d)
{
    // DECOMP: p declared and zeroed at the top: its web starts before verts, so the loop head reloads p first
    unsigned short* p = 0;
    PBBall* saved = g_curBall;
    g_curBall = this;
    Vec3 vel = m_vel;
    m_vel = d;
    g_curBall->m_speedSq = g_curBall->m_vel.x * g_curBall->m_vel.x + g_curBall->m_vel.y * g_curBall->m_vel.y + g_curBall->m_vel.z * g_curBall->m_vel.z;
    if (g_curBall->m_speedSq == 0.0f) {
        g_curBall->m_vel = vel;
        g_curBall = saved;
        return false;
    }
    g_curCollision = &g_collisions[g_numCollisions];
    PBGridCell* cell = &g_table->m_grid->m_cells[g_curBall->m_gridCell];
    for (int i = 0; i < cell->m_count; i++) {
        PBWire* obj = &g_objects[((PBGridEntry*)cell->m_data)[i].obj];
        if (!(obj->m_flags & 0x1000000))
            continue;
        if (obj->m_type >= 3 && obj->m_type <= 4)
            continue;
        unsigned short* poly = (unsigned short*)((char*)obj->m_polys + ((PBGridEntry*)cell->m_data)[i].poly * 12);
        Vec3* verts = g_table->m_verts;
        if (poly[5] == 0xffff)
            continue;
        g_curBall->m_hitNormal = verts[poly[5]];
        if (g_curBall->m_hitNormal.x * g_curBall->m_vel.x + g_curBall->m_hitNormal.y * g_curBall->m_vel.y + g_curBall->m_hitNormal.z * g_curBall->m_vel.z < 0.0f) {
            g_curBall->m_normalLen = Length(g_curBall->m_hitNormal);
            g_curBall->m_hitVert = verts[poly[0]];
            Vec3 a, b;
            PlaneContact(&a, &b);
            if (BallPlaneHit()) {
                float da = a.x * g_curBall->m_hitNormal.x + a.y * g_curBall->m_hitNormal.y + a.z * g_curBall->m_hitNormal.z;
                float db = b.x * g_curBall->m_hitNormal.x + b.y * g_curBall->m_hitNormal.y + b.z * g_curBall->m_hitNormal.z;
                if (da > 0.0f && db > 0.0f)   // DECOMP: early continue (not `if (da <= 0 || db <= 0) {..}`): fstp st(0) block before the latch
                    continue;
                if (da >= 0.0f && db < 0.0f && PointInPolygon(poly, verts)) {
                    g_curBall->m_vel = vel;
                    g_curBall = saved;
                    return true;
                }
                if (db < 0.0f) {
                    // DECOMP: first read via poly before `p = poly` (p then starts in poly's register)
                    Vec3 first = verts[*poly];
                    p = poly;
                    // DECOMP: wave 36: prev/cur as one Vec3[2] edge (edge[0] = prev, edge[1] = cur): the
                    // DECOMP: scalar-replaced elements keep the array order for their frame homes (prev.z
                    // DECOMP: lower, as in the original); separate prev/cur locals put cur lower.
                    Vec3 edge[2];
                    edge[0] = first;
                    do {
                        p++;
                        if (*p != 0xffff)
                            edge[1] = verts[*p];
                        else
                            edge[1] = first;
                        // DECOMP: the hit flag (join, then test) gives edge[0].z the register over p (C1)
                        bool h = false;
                        if (edge[0].z != 0.0f || edge[1].z != 0.0f)
                            h = EdgeHit(edge[0], edge[1]);
                        if (h) {
                            g_curBall->m_vel = vel;
                            g_curBall = saved;
                            return true;
                        }
                        edge[0] = edge[1];
                    } while (*p != 0xffff);
                }
            }
        }
    }
    return false;
}

// Highest floor point straight below the ball (ray 6000 units down through upward-facing
// polygons). Also stores the ball's height above it in m_floorZ.
// DECOMP: Matched by writing the downward ray as `m_vel.z = -best` (the source reference to best,
// DECOMP: not the dot's spelling, sets the z term's operand order).
// FUNCTION: PINBALL 0x00407b10
Vec3 PBBall::FloorPoint()
{
    float best = 6000.0f;
    Vec3 r;
    r.z = 0.0f;
    Vec3 vel = m_vel;
    g_curBall = this;
    r.x = m_pos.x;
    r.y = m_pos.y;
    m_vel.x = 0.0f;
    m_vel.y = 0.0f;
    m_vel.z = -best;    // DECOMP: `-best`, not -6000.0f: the extra reference to best fixes the z-term operand order
    m_speedSq = 36000000.0f;
    int c = g_table->m_grid->CellAt(m_pos);
    if (c == -1)
        return r;
    PBGridCell* cell = &g_table->m_grid->m_cells[c];
    for (int i = 0; i < cell->m_count; i++) {
        PBGridEntry* e = &((PBGridEntry*)cell->m_data)[i];
        PBWire* obj = &g_objects[e->obj];
        if (!(obj->m_flags & 0x1000000))
            continue;
        if (obj->m_type >= 3 && obj->m_type <= 4)
            continue;
        unsigned short* poly = (unsigned short*)((char*)obj->m_polys + e->poly * 12);
        Vec3* verts = g_table->m_verts;
        if (poly[5] == 0xffff)
            continue;
        m_hitNormal = verts[poly[5]];
        if (m_hitNormal.z != 0.0f && m_hitNormal.x * m_vel.x + m_hitNormal.y * m_vel.y + m_hitNormal.z * m_vel.z < 0.0f) {
            m_normalLen = Length(m_hitNormal);
            m_hitVert = verts[poly[0]];
            PlaneContact(0, 0);
            if (BallPlaneHit() && PointInPolygon(poly, verts) && m_hitPoint.z <= m_pos.z - 380.0f) {
                float d = Length(m_pos - m_hitPoint);
                if (d < best) {
                    r = m_hitPoint;
                    best = d;
                }
            }
        }
    }
    m_vel = vel;
    m_floorZ = m_pos.z - r.z;
    return r;
}
