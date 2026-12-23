// pb3d.cpp - 3D table geometry and balls.
// Loads the ".3dtable" geometry file (camera, table objects/"wires", vertices, flipper
// placements, collision grid) and the Z buffer, projects world points to the screen, and
// runs the per-frame ball move: ball-ball collisions, gravity, floor contact, stuck-ball
// recovery, the saved-ball stack (balls held in locks), plus ball/flipper sprite drawing.
//
// World units: the ball radius is 380 (760 = diameter, 144400 = 380^2); z is height above
// the playfield, a ball resting on the floor has its centre at z = 380. Velocities are in
// world units per physics step and capped at 500.
#include <windows.h>
#include <ctype.h>
#include <string.h>
#include <stdlib.h>
#include "pinball/pbcore.h"
#include "toolbox/tbfile.h"

class TBAnim {
public:
    int FindSequence(int seq);      // 0x00431760
    int NumFrames(int seq);         // 0x004317b0
};
extern TBAnim* g_obstructionAnim;         // 0x0047bb74
extern PBWire* g_objects;      // 0x00489414
FARPROC __fastcall FindCollideProc(const char* name);
PBFlipper* __fastcall NewFlipper(char side, Vec3 pos);   // 0x00404830 (pbflip.cpp)

// Z buffer image (0x14 bytes), read from a "rb" file by LoadZBuffer.
// Per-pixel depth of the pre-rendered table artwork; sprites are depth-sorted against it.
struct PBZBuffer {
    int m_magic;        // +0x00 first 4 file bytes, read raw
    int m_reserved;     // +0x04 read from the file, never used
    int m_width;        // +0x08 samples per row (pbarle: pitch = m_width * 2)
    int m_height;       // +0x0c rows (16-bit samples: size = m_width * m_height * 2)
    void* m_data;       // +0x10
};

void NullStub();
// DECOMP: 0x402040 is an empty varargs function (release build of a debug printf); NullStub
// below is the same address.
void __cdecl PBDebugf(const char* fmt, ...);   // 0x00402040 (folded empty stub)

// DECOMP: inline wrapper so the int reads go through the TBFile vtable (see pbcore.md).
inline int ReadInt(TBFile* f)
{
    int v;
    f->Read(&v, 4);
    return v;
}

// Reads a .3dtable file. noHooks: geometry only (no flippers, no Collide_ procs, no anim
// lookups, g_objects left alone).
// FUNCTION: PINBALL 0x00401000
bool PBTable::Load(const char* name, bool noHooks)
{
    TBFile f;
    if (!f.Open(name, "rb"))
        return false;
    if (ReadInt(&f) != 1009) {   // file format version
        f.Close();
        PBDebugf("Invalid version for 3dtable file!");
        return false;
    }
    m_28 = ReadInt(&f);
    m_width = ReadInt(&f);
    m_height = ReadInt(&f);
    m_rect[0] = ReadInt(&f);   // screen rect x, y, w, h
    m_rect[1] = ReadInt(&f);
    m_rect[2] = ReadInt(&f);
    m_rect[3] = ReadInt(&f);
    m_camera = new PBCamera((TBStream*)&f);
    PBAssert(m_camera != 0, true, "D:\\PB\\GAME\\Source\\pb3d.cpp", 48, 0);
    m_numWires = ReadInt(&f);
    m_wires = (PBWire*)TBAlloc(m_numWires * sizeof(PBWire), 1);
    PBAssert(m_wires != 0, true, "D:\\PB\\GAME\\Source\\pb3d.cpp", 53, "Ran out of memory or disk space.");
    m_numVerts = ReadInt(&f);
    m_verts = (Vec3*)TBAlloc(m_numVerts * sizeof(Vec3), 1);
    PBAssert(m_verts != 0, true, "D:\\PB\\GAME\\Source\\pb3d.cpp", 57, "Ran out of memory or disk space.");
    f.Read(m_verts, m_numVerts * sizeof(Vec3));
    for (int i = 0; i < m_numWires; i++) {
        PBWire* w = &m_wires[i];
        f.Read(w, 0x20);   // name
        w->m_type = ReadInt(&f);
        w->m_numPts = ReadInt(&f);
        if (w->m_numPts) {
            w->m_polys = TBAlloc(w->m_numPts * sizeof(Vec3), 1);
            PBAssert(w->m_polys != 0, true, "D:\\PB\\GAME\\Source\\pb3d.cpp", 73, "Ran out of memory or disk space.");
            f.Read(w->m_polys, w->m_numPts * sizeof(Vec3));
        }
        w->m_numPoints = ReadInt(&f);
        w->m_firstPoint = ReadInt(&f);
        w->m_4c = ReadInt(&f);
        w->m_flags = ReadInt(&f);
        f.Read(&w->m_pos, 12);
        f.Read(&w->m_bounce, 12);   // bounce/kick/kickMin, then the last two are read again below
        f.Read(&w->m_kick, 4);
        f.Read(&w->m_kickMin, 4);
        Vec3 p = w->m_pos;
        if (m_camera->WorldToScreen(p))
            w->m_pos = p;
        w->m_flags |= 0x1000000;
        if (!noHooks) {
            w->m_onEnd = (void (*)(PBBall*))FindCollideProc(w->m_name);
            if (g_obstructionAnim) {
                w->m_baseFrame = g_obstructionAnim->FindSequence(i);
                w->m_numFrames = g_obstructionAnim->NumFrames(i);
            }
        }
    }
    m_numFlipperDefs = ReadInt(&f);
    m_flipperDefs = (PBFlipperDef*)TBAlloc(m_numFlipperDefs * sizeof(PBFlipperDef), 0);
    PBAssert(m_flipperDefs != 0, true, "D:\\PB\\GAME\\Source\\pb3d.cpp", 116, "Ran out of memory or disk space.");
    f.Read(m_flipperDefs, m_numFlipperDefs * sizeof(PBFlipperDef));
    for (int j = 0; j < m_numFlipperDefs; j++) {
        PBFlipperDef* d = &m_flipperDefs[j];
        if (!noHooks) {
            char side = d->side;
            NewFlipper(side, d->pos);
        }
    }
    f.Read(&m_ballStart, 12);
    f.Read(&m_ballDir, 12);
    m_grid = new PBGrid;   // the collision grid is the last chunk of the file
    m_grid->Load((TBStream*)&f);
    f.Close();
    if (!noHooks)
        g_objects = m_wires;
    return true;
}

// FUNCTION: PINBALL 0x00401540
void PBTable::Free()
{
    if (m_camera)
        delete m_camera;
    m_camera = 0;
    if (m_wires) {
        PBWire*& w = m_wires;   // DECOMP: a reference to the member (not m_wires[i]) gives [base+iv] addressing
        for (int i = 0; i < m_numWires; i++)
            TBFree(w[i].m_polys);
        TBFree(m_wires);
        TBFree(m_verts);
        m_verts = 0;
        m_wires = 0;
    }
    TBFree(m_flipperDefs);
    delete m_grid;
    m_grid = 0;
}

// File: 16-byte header (magic, unused int, width, height) followed by width * height 16-bit depth samples.
// FUNCTION: PINBALL 0x004015c0
PBZBuffer* __fastcall LoadZBuffer(const char* name)
{
    TBFile f;
    if (!f.Open(name, "rb"))
        return 0;
    PBZBuffer* b = (PBZBuffer*)TBAlloc(0x14, 1);
    PBAssert(b != 0, true, "D:\\PB\\GAME\\Source\\pb3d.cpp", 397, "Ran out of memory or disk space.");
    int size = f.GetSize();
    f.Read(b, 4);
    b->m_reserved = ReadInt(&f);
    b->m_width = ReadInt(&f);
    int height = ReadInt(&f);
    int n = b->m_width * height * 2;
    b->m_height = height;
    b->m_data = TBAlloc(n, 0);
    PBAssert(b->m_data != 0, true, "D:\\PB\\GAME\\Source\\pb3d.cpp", 407, "Ran out of memory or disk space.");
    if (b->m_data)
        f.Read(b->m_data, n);
    f.Close();
    if (size != n + 0x10)   // header + samples must account for the whole file
        PBDebugf("ZBuffer size invalid!");
    return b;
}

// FUNCTION: PINBALL 0x00401740
void __fastcall FreeZBuffer(PBZBuffer* b)
{
    if (b) {
        TBFree(b->m_data);
        TBFree(b);
    }
}

// FUNCTION: PINBALL 0x00401760
PBCamera::PBCamera(TBStream* s)
{
    Load(s);
}

// FUNCTION: PINBALL 0x00401780
void PBCamera::Load(TBStream* s)
{
    if (s) {
        s->Read(&m_pos, 12);
        s->Read(&m_fwd, 12);
        s->Read(&m_right, 12);
        s->Read(&m_up, 12);
        s->Read(&m_focal, 4);
        s->Read(&m_34, 4);
        s->Read(&m_cx, 12);
        s->Read(&m_upRef, 12);
        s->Read(&m_target, 12);
        m_targetOrig = m_target;
        m_posOrig = m_pos;
    }
}

// Rebuilds the camera basis from a forward vector (inlined into SetPos/SetTarget/Zoom).
// right = fwd x m_upRef, up = right x fwd, all normalised.
static inline void SetAxes(PBCamera* c, Vec3 f)
{
    c->m_fwd = f;
    c->m_right = f.CrossM(c->m_upRef);
    Vec3 fw;
    fw = ScaleTo(c->m_fwd, 1.0f);
    c->m_fwd = fw;
    Vec3 r;
    r = ScaleTo(c->m_right, 1.0f);
    c->m_right = r;
    c->m_up = Cross(r, c->m_fwd);
}

// FUNCTION: PINBALL 0x00401830
// EQUIV-CHECKED: same instructions; only independent int-store/fsubp and push/store reorders (A1 build difference). Revisit at the end.
void PBCamera::SetPos(Vec3 p)
{
    m_pos = p;
    SetAxes(this, m_target - p);
}

// FUNCTION: PINBALL 0x00401a10
// EQUIV-CHECKED: same instructions; only independent int-store/fsubp and push/store reorders (A1 build difference). Revisit at the end.
void PBCamera::SetTarget(Vec3 t)
{
    m_target = t;
    SetAxes(this, t - m_pos);
}

// FUNCTION: PINBALL 0x00401bf0
// EQUIV-CHECKED: same instructions; only independent int-store/fsubp, push/store and pop/fsubp reorders (A1 build difference). Revisit at the end.
void PBCamera::Zoom(float k)
{
    SetAxes(this, m_target - m_pos);
    m_focal = k * m_focal;
}

// Perspective divide of a camera-space point; screen y grows downwards. z passes through.
// FUNCTION: PINBALL 0x00401dd0
Vec3 PBCamera::Project(Vec3 v)
{
    Vec3 r;
    r.z = v.z;
    r.x = v.x * m_focal / v.z;
    r.y = v.y * m_focal / v.z;
    r.x += m_cx;
    r.y = m_cy - r.y;
    return r;
}

// World -> camera space (x right, y up, z = -depth along m_fwd).
// FUNCTION: PINBALL 0x00401e30
Vec3 PBCamera::ToCamera(Vec3 p)
{
    Vec3 d = p - m_pos;
    p.x = d.x * m_right.x + d.y * m_right.y + d.z * m_right.z;
    p.z = -(d.x * m_fwd.x + d.y * m_fwd.y + d.z * m_fwd.z);
    p.y = d.x * m_up.x + d.y * m_up.y + d.z * m_up.z;
    return p;
}

// World -> screen pixels in place; p.z becomes the depth value for sprite sorting.
// Returns 0 (p untouched) if the point is behind the camera.
// DECOMP: one Vec3 reused for both steps (`c = Project(c)`): a separate `s` shares c's slot with
// DECOMP: the Project return temp (frame 0xc); reusing c keeps the temp apart (0x18, as original).
// FUNCTION: PINBALL 0x00401ed0
int PBCamera::WorldToScreen(Vec3& p)
{
    Vec3 c;
    c = ToCamera(p);
    c.z = -c.z;
    if (c.z <= 0.0f)
        return 0;
    c = Project(c);
    c.z *= 1.0f / 48.0f;   // sprite depth units
    p = c;
    return 1;
}

char* __fastcall TBStrCpy(char* dst, const char* src);   // 0x00433110
char* __fastcall TBStrCat(char* dst, const char* src);   // 0x00433170
int __fastcall TBStrLen(const char* s);                  // 0x004330f0
HMODULE g_tableModule;     // 0x004893f0

// "Collide_" + name, with each word capitalised; retries with trailing digits stripped.
// FUNCTION: PINBALL 0x00401f80
FARPROC __fastcall FindCollideProc(const char* name)
{
    char buf[96];
    TBStrCpy(buf, "Collide_");
    TBStrCat(buf, name);
    bool first = true;
    if (buf[0]) {
        char* p = buf;
        do {
            char c = (char)tolower(*p);
            if (first)
                c = (char)toupper(c);
            *p = c;
            first = isalpha(c) == 0;
        } while (*++p);
    }
    FARPROC f = GetProcAddress(g_tableModule, buf);
    if (!f) {
        int i = TBStrLen(buf) - 1;
        while (i > 0 && isdigit(buf[i])) {   // strip trailing digits and retry
            buf[i] = 0;
            i--;
        }
        f = GetProcAddress(g_tableModule, buf);
    }
    return f;
}

PBBall* g_balls;            // 0x0047bb58
PBBall* g_curBall;          // 0x0047c3a0
int g_curTime;              // 0x004893f4
PBTable* g_table;           // 0x00489408
TableDesc* g_tableDLL;      // 0x0048940c

// Ball held off the table (locks / ball save); restored LIFO by RestoreSavedBall.
struct PBSavedBall {
    Vec3 pos;
    Vec3 vel;
    int time;
    int used;   // 1 = no position recorded: respawn via SpawnBallTimed instead
};
PBSavedBall g_savedBalls[16];   // stack, top index g_savedBallTop (-1 = empty)
int g_savedBallTop = -1;
bool g_restoringBall;

PBBall* __fastcall InitBall(int i);
int CountBalls();
void __fastcall CollideBalls(PBBall* a, PBBall* b);
Vec3 __stdcall SetLength(Vec3 v, float len);
bool __fastcall SpawnBallTimed(int t);
PBBall* NewBall();
extern const Vec3 kZeroVec;
extern const Vec3 kZeroVec2;
int g_curBallMask;   // 0x0047bb5c current ball mask bit
void __fastcall DrawBall();

// FUNCTION: PINBALL 0x00402040
void NullStub()
{
}

// Every pair of active, non-parked balls.
// FUNCTION: PINBALL 0x00402050
void CollideAllBalls()
{
    for (int i = 0; i < PB_MAX_BALLS - 1; i++) {
        PBBall* a = &g_balls[i];
        if (a->m_active && !a->m_parkUntil) {
            for (int j = i + 1; j < PB_MAX_BALLS; j++) {
                PBBall* b = &g_balls[j];
                if (b->m_active && !b->m_parkUntil)
                    CollideBalls(a, b);
            }
        }
    }
}

// FUNCTION: PINBALL 0x004020c0
void __fastcall CollideBalls(PBBall* a, PBBall* b)
{
    Vec3 d = b->m_pos - a->m_pos;
    if (Length(d) <= 836.0f) {   // 2.2 ball radii
        d = SetLength(d, 2048.0f);
        Vec3 rel = a->m_vel - b->m_vel;
        float imp = d.x * rel.x + d.y * rel.y + d.z * rel.z;   // closing speed along the centre line, scaled by 2048
        if (imp > 0.0f) {
            a->m_hit = 1;
            Vec3 dv;
            dv = SetLength(d, imp * (1.0f / 2048.0f));
            b->m_vel = b->m_vel + dv;
            a->m_vel = a->m_vel - dv;
            a->LimitSpeed();
            b->LimitSpeed();
            if (imp > 65000.0f)   // only hard hits make the clack
                PBPlaySound(0xbc2, 0, 100, false, false, -1);
        }
    }
}

// v rescaled to length len; a zero vector becomes (0, 0, len).
// FUNCTION: PINBALL 0x00402330
Vec3 __stdcall SetLength(Vec3 v, float len)
{
    float sq = v.x * v.x + v.y * v.y + v.z * v.z;
    if (sq == 0.0f) {
        v.x = 0.0f;
        v.y = 0.0f;
        v.z = len;
        return v;
    }
    float k = len / (float)sqrt(sq);
    Vec3 r;
    r.x = k * v.x;
    r.y = k * v.y;
    r.z = k * v.z;
    return r;
}

// FUNCTION: PINBALL 0x004023e0
PBBall* NewBall()
{
    for (int i = 0; i < PB_MAX_BALLS; i++) {
        if (!g_balls[i].m_active)
            return InitBall(i);
    }
    return 0;
}

// Pops the top saved ball back onto the table.
// FUNCTION: PINBALL 0x00402410
void RestoreSavedBall()
{
    g_restoringBall = true;   // keeps InitBall from firing OnNewBall
    if (g_savedBallTop >= 0) {
        PBSavedBall* s = &g_savedBalls[g_savedBallTop];
        if (s->used) {
            if (!SpawnBallTimed(s->time)) {
                g_restoringBall = false;
                return;
            }
            s->pos = kZeroVec;
            s->vel = kZeroVec;
        } else {
            PBBall* b = NewBall();
            if (!b) {
                g_restoringBall = false;
                return;
            }
            b->m_pos.x = s->pos.x;
            b->m_pos.y = s->pos.y;
            b->m_pos.z = s->pos.z;
            b->m_vel.x = s->vel.x;
            b->m_vel.y = s->vel.y;
            b->m_vel.z = s->vel.z;
            b->m_savedTime = s->time;
            s->pos = kZeroVec;
            s->vel = kZeroVec;
        }
        s->time = 0;
        s->used = 0;
        g_savedBallTop--;
    }
    g_restoringBall = false;
}

// Pushes a ball onto the saved stack (up to g_tableDLL->maxSavedBalls). pos/vel NULL: remember
// only the time, the ball is re-served later.
// FUNCTION: PINBALL 0x00402500
void __fastcall SaveBall(Vec3* pos, Vec3* vel, int time)
{
    if (g_savedBallTop < g_tableDLL->maxSavedBalls) {
        PBSavedBall* s = &g_savedBalls[++g_savedBallTop];
        memset(s, 0, sizeof(PBSavedBall));
        if (pos && vel) {
            s->pos = *pos;
            s->vel = *vel;
            s->time = time;
        } else {
            s->used = 1;
            s->time = time;
        }
    }
}

// Puts ball slot i at the table's ball start; OnNewBall fires only for the first ball in play.
// FUNCTION: PINBALL 0x00402580
PBBall* __fastcall InitBall(int i)
{
    PBBall* b = &g_balls[i];
    if (CountBalls() == 0 && !g_restoringBall && g_tableDLL->NewBall)
        g_tableDLL->NewBall(b);
    b->m_pos = g_table->m_ballStart;
    if (b->m_pos.z < 380.0f)   // keep it at least one radius above the floor
        b->m_pos.z += 380.0f;
    b->m_vel.x = 0;
    b->m_vel.y = 0;
    b->m_vel.z = 0;
    b->m_holdUntil = 1;
    b->m_parkUntil = 0;
    b->m_active = 1;
    b->m_rectX = 0;
    b->m_state = 0;
    b->m_cc = 0;
    b->m_stuckSteps = 0;
    b->m_moveResult = 0;
    b->m_savedTime = 0;
    g_table->m_grid->AddBall(b);
    return b;
}

// FUNCTION: PINBALL 0x00402640
void PBBall::SetPosition(float x, float y, float z)
{
    m_pos.x = x;
    m_pos.y = y;
    m_pos.z = z;
    if (z < 380.0f)
        m_pos.z = z + 380.0f;
    if (m_state == 2) {
        m_state = 0;
        m_wire = -1;
        m_wireSeg = -1;
        m_wireEnergy = -1.0f;
        m_wireDir = 0;
    }
    while (CheckMove(kZeroVec2))   // lift out of anything it overlaps
        m_pos.z += 380.0f;
    m_hit = 1;
}

// FUNCTION: PINBALL 0x00402710
void PBBall::SetVelocity(float x, float y, float z)
{
    m_vel.x = x;
    m_vel.y = y;
    m_vel.z = z;
}

// FUNCTION: PINBALL 0x00402730
void PBBall::Remove()
{
    m_active = 0;
}

// this == NULL: apply to every active ball.
// FUNCTION: PINBALL 0x00402740
void PBBall::SetHold(float secs)
{
    if (!this) {
        for (int i = 0; i < PB_MAX_BALLS; i++) {
            if (g_balls[i].m_active)
                g_balls[i].SetHold(secs);
        }
        return;
    }
    m_holdUntil = (int)(secs * 1000.0f + g_curTime);
}

// FUNCTION: PINBALL 0x004027a0
void PBBall::SetPark(float secs)
{
    if (!this) {
        for (int i = 0; i < PB_MAX_BALLS; i++) {
            if (g_balls[i].m_active)
                g_balls[i].SetPark(secs);
        }
        return;
    }
    m_parkUntil = (int)(secs * 1000.0f + g_curTime);
}

// FUNCTION: PINBALL 0x00402800
void ClearBalls()
{
    for (int i = 0; i < PB_MAX_BALLS; i++)
        g_balls[i].m_active = 0;
}

// FUNCTION: PINBALL 0x00402820
int CountBalls()
{
    int n = 0;
    for (int i = 0; i < PB_MAX_BALLS; i++) {
        if (g_balls[i].m_active)
            n++;
    }
    return n;
}

// FUNCTION: PINBALL 0x00402840
bool HasSavedBalls()
{
    return g_savedBallTop >= 0;
}

// FUNCTION: PINBALL 0x00402850
bool HasFreeSavedBall()
{
    for (int i = 0; i < 16; i++) {
        if (i > g_savedBallTop)
            break;
        if (!g_savedBalls[i].used)
            return true;
    }
    return false;
}

// Can the ball move by d? 0 = free, 1 = blocked by another ball, 3 = flipper area, 2 = table
// geometry (GridCheck also queues the collisions).
// FUNCTION: PINBALL 0x00402880
int PBBall::CheckMove(Vec3 d)
{
    for (int i = 0; i < PB_MAX_BALLS; i++) {
        PBBall* o = &g_balls[i];
        if (o->m_active && !o->m_holdUntil && this != o) {
            float nd = Length(d + m_pos - o->m_pos);
            if (nd < 760.0f && Length(m_pos - o->m_pos) > nd)   // touching and getting closer
                return 1;
        }
    }
    if (!FlipperAreaOk(d + m_pos))
        return 3;
    return GridCheck(d) ? 2 : 0;
}

class TBRand {
public:
    unsigned Rand(unsigned n);      // 0x00433440 (TBRandom::Rand, called non-virtually)
};
extern TBRand g_random;             // 0x00489a18
extern const Vec3 kGravity;         // 0x004663c8 {0, 1.8, 10}

// One physics step for all balls: move (shrinking the step on collision), stuck detection,
// floor contact, gravity, speed cap. Balls on a wire (state 2) are moved by FollowWire instead.
// FUNCTION: PINBALL 0x00402a70
void __fastcall MoveBalls()
{
    for (int i = 0; i < PB_MAX_BALLS; i++) {
        PBBall* b = &g_balls[i];
        Vec3 v;
        if (!b->m_active)
            continue;
        g_curBallMask = b->m_mask;
        if (b->m_state == 2)
            continue;
        if (!b->m_holdUntil) {
            v = b->m_vel;
            b->m_stuckSteps++;
            for (int n = 0; n < 13; n++) {   // try up to 13 times, 10% shorter each time
                b->m_moveResult = b->CheckMove(v);
                if (!b->m_moveResult) {
                    b->m_stuckSteps = 0;
                    b->m_pos = v + b->m_pos;
                    break;
                }
                v = v * 0.9f;
                g_numCollisions = 0;
            }
            if (b->m_stuckSteps >= 5) {   // m_stuckSteps = consecutive steps without a free move
                if (b->m_moveResult == 1) {   // stuck against another ball: random nudge, then hold it
                    b->m_vel.x += b->m_vel.x / (float)(g_random.Rand(100) + 1);
                    b->m_vel.y -= b->m_vel.y / (float)(g_random.Rand(100) + 1);
                    b->m_holdUntil = 1;
                } else {
                    b->m_vel.x = 0;
                    b->m_vel.y = 0;
                    b->m_vel.z = 0;
                }
                if (g_tableDLL->BallStuck)
                    g_tableDLL->BallStuck(b);
            }
            if (!g_table->m_grid->AddBall(b)) {
                b->m_active = 0;
                continue;
            }
        }
        v = b->m_pos;
        // DECOMP: a source reference to v.y (no code) gives v + m_pos the original's y-term operand order.
        (void)v.y;
        v.z -= 380.0f;
        Vec3 dd = v - b->FloorPoint();
        if (b->m_state == 1) {   // 1 = rolling on the floor, 0 = free
            if (dd.x == 0.0f && dd.y == 0.0f && dd.z <= 57.0)
                b->m_vel.z = 0;
            else
                b->m_state = 0;
        } else if (b->m_state == 0) {
            if (dd.x == 0.0f && dd.y == 0.0f && dd.z <= 57.0) {
                b->m_vel.z = -dd.z;
                b->m_state = 1;
            }
        }
        if (!b->m_holdUntil) {
            v = kGravity;
            v.x = 1.0f / (float)(g_random.Rand(100) + 10);   // tiny random sideways drift
            if (b->m_state == 1)
                v.z = 0.0f;
            b->m_vel = b->m_vel - v;
        }
        b->LimitSpeed();
        if (b->m_pos.z < 380.0f)   // below the floor: take it off the table
            b->m_active = 0;
    }
}

// qsort callback: draw order by world y.
// FUNCTION: PINBALL 0x00402e10
int __cdecl CompareBallY(const void* a, const void* b)
{
    return (int)(*(PBBall**)a)->m_pos.y - (int)(*(PBBall**)b)->m_pos.y;
}

// FUNCTION: PINBALL 0x00402e40
void DrawBalls()
{
    PBBall* list[PB_MAX_BALLS];
    int n = 0;
    for (int i = 0; i < PB_MAX_BALLS; i++) {
        g_curBall = &g_balls[i];
        if (g_curBall->m_active)
            list[n++] = g_curBall;
    }
    qsort(list, n, sizeof(PBBall*), CompareBallY);
    for (i = 0; i < n; i++) {
        g_curBall = list[i];
        g_curBallMask = g_curBall->m_mask;
        DrawBall();
    }
}

// The debug overhead map object (pbmap.cpp); only the "don't draw" flag is used here.
struct PBOptions {                  // g_map (0x0048974c)
    char pad[0xd];
    char noDraw;                    // +0x0d
};
extern PBOptions* g_map; // 0x0048974c
class TBFrames {
public:
    short* GetFrame(int n);         // 0x00433790: frame w/h header
};
extern TBFrames* g_ballImages;      // 0x0047bb84
extern int g_detailLevel;                 // 0x0047b75c (detail level)
void __fastcall PBDraw_AddAnim2(void* r, int z, TBFrames* a, int frame, unsigned flags);   // 0x00415c70
void __fastcall ClearBallFromFlippers(PBBall* b, int t);

// DECOMP: projections go through a helper taking the table (the original reloads g_table into eax
// DECOMP: and the camera into ecx at every call, as in pbmap.cpp).
static inline int ToScreen(PBTable* t, Vec3& v)
{
    return t->m_camera->WorldToScreen(v);
}

// DECOMP: cross product with all three components computed before the result is built
// DECOMP: (DrawBall's side vector; the header Cross gives the wrong fadd operand order after it).
static inline Vec3 CrossF(Vec3 a, Vec3 b)
{
    float x = a.y * b.z - a.z * b.y;
    float y = a.z * b.x - a.x * b.z;
    float z = a.x * b.y - a.y * b.x;
    Vec3 r;
    r.x = x;
    r.y = y;
    r.z = z;
    return r;
}

// Queues g_curBall's sprite (and its shadow on higher detail settings) for drawing.
// Sprite size follows the projected radius: 14..26 px.
// FUNCTION: PINBALL 0x00402eb0
// EQUIV-CHECKED: same instructions; independent reorders (A1) with consistent esp offsets, plus a consistent ebx/ebp swap of two call results. Revisit at the end.
void __fastcall DrawBall()
{
    if (g_map->noDraw)
        return;
    if (g_curBall->m_parkUntil)
        return;
    Vec3 p = g_curBall->m_pos;
    if (!ToScreen(g_table, p))
        return;
    Vec3 c = p;
    p = g_curBall->m_pos;
    // a point two radii off to the side, to measure the on-screen size
    PBCamera* cam = g_table->m_camera;
    Vec3 rel = g_curBall->m_pos - cam->m_pos;
    p = p + ScaleTo(CrossF(rel, cam->m_up), 760.0f);
    if (!ToScreen(g_table, p))
        return;
    int r = (int)(fabs(p.x - c.x) + 0.5);
    if (r < 26) {
        if (r < 14)
            r = 14;
    } else
        r = 26;
    int shadow = 26 - r;   // frames 0..12 = shadows, 30..42 = balls, largest first
    float h = (float)(r / 2);
    g_curBall->m_rectX = (int)(c.x - h);
    g_curBall->m_rectY = (int)(c.y - h);
    int frame = shadow + 30;
    short* img = g_ballImages->GetFrame(frame);
    if (img && g_detailLevel >= 50) {   // shadows only on the higher detail levels
        short* sh = g_ballImages->GetFrame(shadow);
        if (sh) {
            p = g_curBall->m_pos;
            p.z -= (g_curBall->m_floorZ - 380.0f) * 0.25f;   // shadow offset by the floor height under the ball
            if (ToScreen(g_table, p)) {
                g_curBall->m_shadowRect[0] = (int)(p.x - h);
                g_curBall->m_shadowRect[1] = (int)(p.y - r / 4);
                g_curBall->m_shadowRect[2] = sh[0];
                g_curBall->m_shadowRect[3] = sh[1];
                PBDraw_AddAnim2(g_curBall->m_shadowRect, (int)p.z, g_ballImages, shadow, 0x288);
            }
        }
    }
    g_curBall->m_rectW = img[0];
    g_curBall->m_rectH = img[1];
    PBDraw_AddAnim2(&g_curBall->m_rectX, (int)c.z, g_ballImages, frame, 0x208);
    ClearBallFromFlippers(g_curBall, (int)(c.z - 1.0f));   // so flippers it overlaps get redrawn
}

// Clamp |vel| to 500. this == NULL means g_curBall.
// FUNCTION: PINBALL 0x00403270
void PBBall::LimitSpeed()
{
    PBBall* b = this;
    if (!b)
        b = g_curBall;
    float len = Length(b->m_vel);
    if (len > 500.0f)
        b->m_vel = b->m_vel * (500.0f / len);
}

extern bool g_tilted;                 // 0x0047bb95 (kickers disabled)
#define PB_DOT(a, b) ((a).x * (b).x + (a).y * (b).y + (a).z * (b).z)
// DECOMP: PB_DOT is a macro so each use re-evaluates its args, matching the original's repeated
// DECOMP: ScaleTo temps. ScaleTo is called in the macro directly (no Unit() wrapper): the three
// DECOMP: return temps then live to the end of the expression, giving the original's 0x4c frame.

// Bounce g_curBall off this contact.
// Reflects the velocity about the contact normal with restitution m_bounce, then, if the
// ball hits the object hard enough, adds the object's kick along the face normal.
// FUNCTION: PINBALL 0x00403320
// EQUIV-CHECKED: same instructions; only independent sub esp/load and pop/mov al reorders (A1/A2). Revisit at the end.
bool PBCollision::Resolve()
{
    Vec3 v = g_curBall->m_vel;
    Vec3 n = m_point - m_centre;
    float k = ((m_bounce + 1.0f) * PB_DOT(v, n)) / PB_DOT(n, n);
    g_curBall->m_vel.x = v.x - n.x * k;
    g_curBall->m_vel.y = v.y - n.y * k;
    g_curBall->m_vel.z = v.z - n.z * k;
    g_curBall->m_kicked = 0;
    if (m_kick != 0.0f && !g_tilted) {
        if (PB_DOT(ScaleTo(m_normal, 1.0f), g_curBall->m_vel) > m_kickMin) {
            Vec3 d = m_normal;
            float l = PB_DOT(d, d);
            if (l > 0.0f) {
                g_curBall->m_vel = g_curBall->m_vel + Scaled(m_normal, (float)(m_kick / sqrt(l)));
                g_curBall->m_vel.z = 0;
                g_curBall->m_kicked = 1;
                ((PBBall*)0)->LimitSpeed();
                return true;
            }
        }
    }
    ((PBBall*)0)->LimitSpeed();
    return true;
}

// Contact point of g_curBall with the current polygon plane.
// m_contact = the point of the ball that touches the plane (centre minus one radius along the
// normal). rel = that point relative to the polygon's first vertex; next = same after this step.
// FUNCTION: PINBALL 0x00403610
void __fastcall PlaneContact(Vec3* rel, Vec3* next)
{
    g_curBall->m_hitOffset = g_curBall->m_hitNormal * (-380.0f / g_curBall->m_normalLen);
    g_curBall->m_contact = g_curBall->m_hitOffset + g_curBall->m_pos;
    if (rel)
        *rel = g_curBall->m_contact - g_curBall->m_hitVert;
    if (next) {
        *next = g_curBall->m_contact + g_curBall->m_vel;
        *next = *next - g_curBall->m_hitVert;
    }
}

// Is g_curBall's plane hit point inside the polygon (0xffff-terminated vertex index list)?
// The hit point must lie on the inner side of every edge. Edges lying flat at z == 0 (on the
// playfield) are skipped.
// FUNCTION: PINBALL 0x00403820
// EQUIV-CHECKED: same instructions; one independent fld/int-load reorder (A2). Revisit at the end.
bool __fastcall PointInPolygon(unsigned short* idx, Vec3* verts)
{
    Vec3 prev = verts[*idx];
    Vec3 first = verts[*idx];
    Vec3 hit = g_curBall->m_hitPoint;
    unsigned short i;
    do {
        i = *++idx;
        Vec3 cur;
        if (i != 0xffff)
            cur = verts[i];
        else
            cur = first;
        if (prev.z != 0.0f || cur.z != 0.0f) {
            Vec3 e = cur - prev;
            if ((hit - prev).Dot(Cross(g_curBall->m_hitNormal, e)) > 0.0f)
                return false;
        }
        prev = cur;
    } while (i != 0xffff);
    return true;
}

// Fill g_curCollision from g_curBall's polygon hit against table object obj.
// m_time = squared distance to the hit, clamped to this step's travel (m_speedSq); the
// nearest collision is resolved first.
// FUNCTION: PINBALL 0x004039c0
void __fastcall RecordHit(int obj, unsigned short* poly)
{
    Vec3 d = g_curBall->m_hitPoint - g_curBall->m_contact;
    g_curBall->m_distSq = d.x * d.x + d.y * d.y + d.z * d.z;
    if (g_curBall->m_speedSq < g_curBall->m_distSq)
        g_curBall->m_distSq = g_curBall->m_speedSq;
    Vec3 c = g_curBall->m_hitPoint - g_curBall->m_hitOffset;
    g_curCollision->m_point = g_curBall->m_hitPoint;
    g_curCollision->m_centre = c;
    g_curCollision->m_normal = g_curBall->m_hitNormal;
    g_curCollision->m_vert = g_curBall->m_hitVert;
    g_curCollision->m_offset = g_curBall->m_hitOffset;
    g_curCollision->m_time = g_curBall->m_distSq;
    g_curCollision->m_obj = obj;
    g_curCollision->m_type = 2;
    g_curCollision->m_kick = g_table->m_wires[obj].m_kick;
    g_curCollision->m_bounce = g_table->m_wires[obj].m_bounce;
    g_curCollision->m_kickMin = g_table->m_wires[obj].m_kickMin;
}

bool __fastcall ClosestPoints(const Vec3& p1, const Vec3& d1, const Vec3& p2, const Vec3& d2,
                              Vec3& o1, Vec3& o2);   // 0x00406c80 (pbgrid.cpp)

// Ball (swept along its velocity) against a wire segment a-b of radius 380.
// Edge = a capsule of the ball radius around a-b; finds where the sweep first touches it and
// queues a type 4 collision with fixed bounce 0.75.
// FUNCTION: PINBALL 0x00403bb0
bool __fastcall EdgeHit(Vec3 a, Vec3 b)
{
    int neg = 0;
    Vec3 dir;
    dir = a - b;
    Vec3 o1;
    Vec3 o2;
    if (!ClosestPoints(g_curBall->m_pos, g_curBall->m_vel, a, dir, o1, o2))
        return false;
    Vec3 d = o1 - o2;
    float t = d.x * d.x + d.y * d.y + d.z * d.z;
    if (t > 144400.0f)   // closest approach farther than one radius: miss
        return false;
    float c = g_curBall->m_lineDir1.x * g_curBall->m_lineDir2.x +
              (g_curBall->m_lineDir1.y * g_curBall->m_lineDir2.y +
               g_curBall->m_lineDir1.z * g_curBall->m_lineDir2.z);
    if (c < 0.0f) {
        neg = 1;
        c = -c;
    }
    if (c >= 1.0f)
        return false;
    t = (float)sqrt((144400.0f - t) / (1.0f - c * c));
    c *= t;
    if (neg)
        c = -c;
    Vec3 p;
    p = o2 + g_curBall->m_lineDir2 * -c;
    if (dir.x == 0.0f && dir.y == 0.0f) {   // reject hits beyond the segment's ends, testing the dominant axis
        if (g_curBall->m_state == 1 && p.z != g_curBall->m_pos.z)
            p.z = g_curBall->m_pos.z;
        if ((p.z < a.z && p.z < b.z) || (p.z > a.z && p.z > b.z))
            return false;
    } else if (dir.x == 0.0f && dir.z == 0.0f) {
        if ((p.y < a.y && p.y < b.y) || (p.y > a.y && p.y > b.y))
            return false;
    } else if (dir.y == 0.0f && dir.z == 0.0f) {
        if ((p.x < a.x && p.x < b.x) || (p.x > a.x && p.x > b.x))
            return false;
    } else if (fabs(dir.x) > fabs(dir.y)) {
        if ((p.x < a.x && p.x < b.x) || (p.x > a.x && p.x > b.x))
            return false;
    } else {
        if ((p.y < a.y && p.y < b.y) || (p.y > a.y && p.y > b.y))
            return false;
    }
    Vec3 q = o1 + g_curBall->m_lineDir1 * -(t * 1.015f);   // ball centre at contact, backed off 1.5%
    Vec3 dp = p - g_curBall->m_pos;
    if (dp.x * g_curBall->m_vel.x + dp.y * g_curBall->m_vel.y + dp.z * g_curBall->m_vel.z < 0.0f)
        return false;
    Vec3 e = q - g_curBall->m_pos;
    float dist = e.x * e.x + e.y * e.y + e.z * e.z;
    if (dist > g_curBall->m_speedSq)
        return false;
    g_curCollision->m_point = p;
    g_curCollision->m_centre = q;
    g_curBall->m_hitVert = a;
    g_curCollision->m_vert = g_curBall->m_hitVert;
    g_curBall->m_distSq = dist;
    g_curCollision->m_time = dist;
    g_curCollision->m_type = 4;
    g_curCollision->m_bounce = 0.75f;
    Vec3 off = p - q;
    g_curCollision->m_offset = off;
    g_curCollision->m_normal = off * -5.389474f;   // -2048 / 380: normal of length 2048
    return true;
}

// PointInPolygon without the z == 0 edge skip (used for flipper/gridless polygons).
// DECOMP: The original hoists three copies of m_hitPoint out of the loop, one per dot term:
// DECOMP: PB_DOT(g_curBall->m_hitPoint - prev, c) re-evaluates the operator- argument per component.
// FUNCTION: PINBALL 0x00404120
bool __fastcall PointInPolygon2(unsigned short* idx, Vec3* verts)
{
    Vec3 first = verts[*idx];
    Vec3 prev = verts[*idx];
    unsigned short i;
    do {
        i = *++idx;
        Vec3 cur;
        if (i != 0xffff)
            cur = verts[i];
        else
            cur = first;
        Vec3 c = Cross(g_curBall->m_hitNormal, cur - prev);
        if (PB_DOT(g_curBall->m_hitPoint - prev, c) > 0.0f)
            return false;
        prev = cur;
    } while (i != 0xffff);
    return true;
}

int __fastcall SegmentsCross(Vec3* a, Vec3* b, Vec3* c, Vec3* d);   // 0x00406510 (pbflip.cpp)

// Trigger objects (types 3/4): is g_curBall over the polygon, or does its path this step cross
// one of its edges? Type 3 skips the crossing test.
// FUNCTION: PINBALL 0x004042c0
bool PBWire::Contains()
{
    unsigned short* idx = (unsigned short*)m_polys;
    Vec3* verts = g_table->m_verts;
    Vec3* v = &verts[*idx];
    Vec3 prev = *v;
    Vec3 first = *v;
    g_curBall->m_hitNormal = verts[idx[5]];   // polygon slot 5 = normal index
    g_curBall->m_hitPoint = g_curBall->m_pos;
    g_curBall->m_hitPoint.z -= 380.0f;
    if (fabs(g_curBall->m_pos.z - first.z) > 760.0)   // more than a diameter above/below
        return false;
    if (PointInPolygon2(idx, verts))
        return true;
    if (m_type == 3)
        return false;
    Vec3 p = g_curBall->m_pos;
    Vec3 q = p;
    p.z -= 380.0f;
    q.z = p.z;
    q = q + g_curBall->m_vel;
    Vec3 cur;
    do {
        if (*++idx != 0xffff)
            cur = verts[*idx];
        else
            cur = first;
        if (SegmentsCross(&prev, &cur, &p, &q))
            return true;
        prev = cur;
    } while (*idx != 0xffff);
    return false;
}

PBFlipper** g_flippers;
int g_numFlippers; // 0x0047bb68
TBSprite* g_flipperAnim;
bool g_flippersHidden;

// FUNCTION: PINBALL 0x004044c0
void __fastcall SetFlippersVisible(bool on)
{
    g_flippersHidden = !on;
}

// FUNCTION: PINBALL 0x004044d0
bool FlippersVisible()
{
    return !g_flippersHidden;
}

// Pushes each flipper's frame to the sprite (current pose, or the rest frame).
// both: also the matching shadow frame (second half of the sprite, numFlippers * 7 later).
// FUNCTION: PINBALL 0x004044e0
void __fastcall ResetFlippers(bool both, bool current)
{
    int ofs = g_numFlippers * 7;
    for (int i = 0; i < g_numFlippers; i++) {
        PBFlipper* l = g_flippers[i];
        int f = l->Frame();
        if (!current)
            f = l->m_baseFrame;
        if (both)
            g_flipperAnim->SetFrame(ofs + f, 0, 0, 0);
        g_flipperAnim->SetFrame(f, 0, 0, 0);
        l->m_dirty = 1;
    }
}

// Sprite frame for the current swing: m_baseFrame + round(m_value), clamped to 0..m_numFrames.
// FUNCTION: PINBALL 0x00404570
int PBFlipper::Frame()
{
    int n = (int)m_numFrames;
    int i = (int)(m_value + 0.5f);
    int f;
    if (i < 0)
        f = 0;
    else
        f = (i > n) ? n : i;
    return m_baseFrame + f;
}

// FUNCTION: PINBALL 0x004045c0
void DirtyAllFlippers()
{
    for (int i = 0; i < g_numFlippers; i++)
        g_flippers[i]->m_dirty = 1;
}

// DECOMP: screen rect with a user-declared dtor (pinball/tbrect.h TBRect: every local gets an EH state).
struct PBRect3 {
    int x, y, w, h;
    PBRect3(int ax, int ay, int aw, int ah) { x = ax; y = ay; w = aw; h = ah; }
    ~PBRect3() {}
};
void __fastcall PBDraw_Restore(PBRect3* r, unsigned int flags);    // 0x00416810
void __fastcall PBDraw_Frame2(int frame, TBSprite* anim, unsigned int flags, int x, int y, int z); // 0x00416720
extern bool g_paused; // 0x0047bb91
extern bool g_needRedraw; // 0x0047bb92

// Redraws flippers whose frame changed (or that were dirtied). The flipper sprite holds 7
// frames per flipper, followed by the same count of shadow frames if it has 14 per flipper.
// FUNCTION: PINBALL 0x004045f0
void __fastcall DrawFlippers()
{
    int base = 0;
    bool shadows = false;
    if (((TBAnim*)g_flipperAnim)->NumFrames(-1) == g_numFlippers * 14) {
        shadows = true;
        base = g_numFlippers * 7;
    }
    for (int i = 0; i < g_numFlippers; i++) {
        PBFlipper* f = g_flippers[i];
        int frame = f->Frame();
        if (f->m_lastFrame == frame && !f->m_dirty && !g_needRedraw && !g_paused)
            continue;
        if (g_paused && (i == 2 || i == 3) && g_tableDLL->tableNum == 1)   // main table: auto serve
            continue;
        if (f->m_w && f->m_h && !g_map->noDraw) {
            int fx = f->m_x;   // DECOMP: x read first into its own local (load order)
            PBRect3 r(fx, f->m_y, f->m_w, f->m_h);
            PBDraw_Restore(&r, 4);
        }
        if (shadows)
            PBDraw_Frame2(base + frame, g_flipperAnim, 0x80, 0, 0, 0);
        if (!g_map->noDraw)
            PBDraw_Frame2(frame, g_flipperAnim, 0, 0, 0, f->m_depth);
        f->m_lastFrame = frame;
        f->m_dirty = 0;
    }
}

// Marks flippers overlapping screen rect r (x, y, w, h) for redraw.
// FUNCTION: PINBALL 0x00404770
void __fastcall DirtyFlippersInRect(int* r)
{
    for (int i = 0; i < g_numFlippers; i++) {
        PBFlipper* l = g_flippers[i];
        if (l->m_w && l->m_h && l->m_x != -1
            && l->m_w + l->m_x >= r[0] && l->m_x <= r[2] + r[0]
            && l->m_y + l->m_h >= r[1] && l->m_y <= r[3] + r[1])
            l->m_dirty = 1;
    }
}

// Drops ball b from each flipper's overlap mask (dirtying it) and pulls the flipper's draw
// depth m_depth down to t.
// FUNCTION: PINBALL 0x004047e0
void __fastcall ClearBallFromFlippers(PBBall* b, int t)
{
    for (int i = 0; i < g_numFlippers; i++) {
        PBFlipper* l = g_flippers[i];
        unsigned m = b->m_mask;
        if (m & l->m_ballMask) {
            l->m_dirty = 1;
            l->m_ballMask &= ~m;
            if (l->m_depth > t)
                l->m_depth = t;
        }
    }
}
