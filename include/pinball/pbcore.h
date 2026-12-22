// Core pinball engine types shared by pb3d / pbflip / pbgrid / pbphys (and pbmap): table
// geometry, balls, flippers, the collision grid and collision records.
// World units: ball radius 380; z is height (a ball on the floor has z = 380).
#ifndef PBCORE_H
#define PBCORE_H

// ---- Toolbox / CRT helpers living elsewhere in Pinball.exe ----
// 0x0042e390 (pbutil.cpp): if (!cond) report msg; fatal -> terminate. Same declaration as pbsys.h.
bool __fastcall PBAssert(bool cond, bool fatal, const char* file, int line, const char* msg);
// 0x004330c0: allocate from the Toolbox heap.
void* __fastcall TBAlloc(unsigned size, int zero);
// 0x004330e0: free a Toolbox heap block (NULL ok).
void __fastcall TBFree(void* p);

#include <math.h>

struct Vec3 {
    float x, y, z;
    float Dot(Vec3 o) const { return x * o.x + y * o.y + z * o.z; }
    float Length() const { return (float)sqrt(x * x + y * y + z * z); }
    // a x b as a member (this = a); the camera basis code uses this form.
    Vec3 CrossM(Vec3 b) const { float rx = y * b.z - z * b.y; float ry = z * b.x - x * b.z; float rz = x * b.y - y * b.x; Vec3 r; r.x = rx; r.y = ry; r.z = rz; return r; }
};

inline Vec3 MakeVec3(float x, float y, float z) { Vec3 r; r.x = x; r.y = y; r.z = z; return r; }
inline Vec3 operator-(Vec3 a, Vec3 b) { Vec3 r = { a.x - b.x, a.y - b.y, a.z - b.z }; return r; }
inline Vec3 operator+(Vec3 a, Vec3 b) { Vec3 r = { a.x + b.x, a.y + b.y, a.z + b.z }; return r; }
inline Vec3 operator*(Vec3 v, float k) { Vec3 r = { v.x * k, v.y * k, v.z * k }; return r; }
// DECOMP: v * k built in a named local: the caller's `a + Scaled(b, k)` keeps the temp in memory and loads
// DECOMP: a's y/z first (RayPlane 0x406a30, PBCollision::Resolve 0x403320); `a + b * k` folds differently.
inline Vec3 Scaled(Vec3 v, float k) { Vec3 r; r.x = v.x * k; r.y = v.y * k; r.z = v.z * k; return r; }
inline float Dot(Vec3 a, Vec3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline Vec3 Cross(Vec3 a, Vec3 b) { Vec3 r; r.x = a.y * b.z - a.z * b.y; r.y = a.z * b.x - a.x * b.z; r.z = a.x * b.y - a.y * b.x; return r; }
Vec3 __stdcall ScaleTo(Vec3 v, float len);   // 0x00406470 (pbflip.cpp)
inline float Length(Vec3 v) { return (float)sqrt(v.x * v.x + v.y * v.y + v.z * v.z); }

// Abstract input stream; slot 0 reads raw bytes.
class TBStream {
public:
    virtual void Read(void* buf, int size) = 0;
};

// 3D camera / view (0x74 bytes?).
class PBCamera {
public:
    PBCamera(TBStream* s);
    void Load(TBStream* s);
    Vec3 Project(Vec3 v);
    Vec3 ToCamera(Vec3 p);
    int WorldToScreen(Vec3& p);
    void SetPos(Vec3 p);            // 0x00401830
    void SetTarget(Vec3 t);         // 0x00401a10
    void Zoom(float k);             // 0x00401bf0

    Vec3 m_pos;      // +0x00
    Vec3 m_fwd;      // +0x0c
    Vec3 m_right;    // +0x18
    Vec3 m_up;       // +0x24
    float m_focal;   // +0x30 perspective scale (Zoom multiplies it)
    float m_34;      // +0x34
    float m_cx;      // +0x38 screen centre
    float m_cy;      // +0x3c
    float m_40;      // +0x40
    Vec3 m_44;       // +0x44 reference axis for SetAxes (right = fwd x m_44)
    Vec3 m_50;       // +0x50 look-at target
    Vec3 m_50Orig;   // +0x5c target as loaded
    Vec3 m_posOrig;  // +0x68 position as loaded
};

// Ball (0xf0 bytes); g_balls points at an array of PB_MAX_BALLS.
#define PB_MAX_BALLS 16
class PBBall {
public:
    void SetTimer70(float secs);
    void SetTimer74(float secs);
    void LimitSpeed();
    void SetPosition(float x, float y, float z);
    void SetVelocity(float x, float y, float z);
    void Remove();
    int CheckMove(Vec3 d);
    bool FlipperAreaOk(Vec3 p);     // 0x00404d90
    bool GridCheck(Vec3 d);         // 0x00407740
    Vec3 FloorPoint();              // 0x00407b10 (pbgrid.cpp): grid floor below the ball

    Vec3 m_vel;         // +0x00
    Vec3 m_pos;         // +0x0c
    Vec3 m_18;          // +0x18 hit normal scaled to -ball radius
    Vec3 m_24;          // +0x24 point used for plane hits (pbgrid)
    Vec3 m_hitNormal;   // +0x30 face normal of the polygon being tested (unnormalised)
    Vec3 m_hitPoint;    // +0x3c
    Vec3 m_hitVert;     // +0x48 first vertex of the polygon
    float m_speedSq;    // +0x54 |vel|^2
    float m_normalLen;  // +0x58 |m_hitNormal|
    float m_distSq;     // +0x5c min(|m_hitPoint - m_24|^2, m_speedSq)
    int m_state;        // +0x60 0 free, 1 on the floor, 2 riding a wire
    int m_hit;          // +0x64 touched this step: no more collisions resolved for it
    int m_68;           // +0x68 last CheckMove result (0 free, 1 ball, 2 table, 3 flipper)
    int m_6c;           // +0x6c last table object hit / trigger entered
    int m_70;           // +0x70 hold: g_frameTime deadline; while non-zero the ball isn't moved
    int m_74;           // +0x74 (non-zero: ball parked / not colliding)
    int m_active;       // +0x78 in play
    int m_7c;           // +0x7c
    unsigned m_80;      // +0x80 lamp mask bit
    int m_index;        // +0x84 index in g_balls (row of g_flipBallDist)
    int m_gridCell;     // +0x88
    float m_8c;         // +0x8c floor height under the ball (shadow offset)
    char m_kicked;      // +0x90 set by PBCollision::Resolve when a kicker fired
    char pad91[3];
    Vec3 m_lineDir1;    // +0x94 (pbgrid ClosestPoints: unit dir of line 1)
    Vec3 m_lineDir2;    // +0xa0 (unit dir of line 2)
    int m_ac;           // +0xac ball sprite rect: x
    int m_b0;           // +0xb0 y
    int m_b4;           // +0xb4 w
    int m_b8;           // +0xb8 h
    int m_shadowRect[4];  // +0xbc shadow sprite rect x, y, w, h
    int m_cc;           // +0xcc
    int m_d0;           // +0xd0 steps in a row without a free move (stuck after 5)
    int m_wire;         // +0xd4 wire being ridden, -1 none
    int m_wireSeg;      // +0xd8 current segment of it
    float m_dc;         // +0xdc wire energy: g * height + speed^2 / 2
    float m_e0;         // +0xe0 wire gravity factor g
    char m_wireDir;     // +0xe4 1 = forward along the wire, 0 = rolling back
    char pade5[3];
    int m_e8;           // +0xe8 wire end side (+1 / -1, 0 = callback mid-wire)
    int m_ec;           // +0xec
};

extern PBBall* g_balls;     // 0x0047bb58
extern PBBall* g_curBall;   // 0x0047c3a0
extern int g_frameTime;     // 0x004893f4 (ms)

class PBGrid;
// Loaded table geometry (g_table, 0x00489408).
struct PBWire {          // 100 bytes: table object (pbdraw's PBObject; g_489414 = m_wires)
    char m_name[0x20];  // +0x00 ("Collide_" + name is looked up in the table DLL)
    int m_20;           // +0x20 object type: 3/4 = trigger, 7 = ignored by the grid, else solid
    int m_numPts;       // +0x24
    void* m_28;         // +0x28 m_numPts * 12 bytes: polygons, 6 ushorts each, vertex indices 0xffff-terminated, [5] = normal index
    Vec3 m_pos;         // +0x2c (converted to screen coords at load)
    float m_bounce;     // +0x38 (the loader reads 12 bytes here, then +0x3c/+0x40 again)
    float m_kick;       // +0x3c
    float m_kickMin;    // +0x40
    int m_numPoints;    // +0x44
    int m_firstPoint;   // +0x48 index into PBTable::m_verts
    int m_4c;           // +0x4c
    unsigned m_flags;   // +0x50 0x1000000 = collidable (set at load); low bits = balls (PBBall::m_80) inside a trigger
    int m_animId;       // +0x54
    int m_baseFrame;    // +0x58 TBAnim::FindSequence(index)
    int m_numFrames;    // +0x5c TBAnim::NumFrames(index)
    void (*m_onEnd)(PBBall* b);   // +0x60 Collide_<name> from the table DLL

    bool Contains();    // 0x004042c0 (pb3d.cpp range; thiscall): g_curBall inside trigger types 3/4
};

struct PBFlipperDef {    // 0x10 bytes, PBTable::m_flipperDefs
    Vec3 pos;
    char side;
    char pad[3];
};

struct PBTable {
    bool Load(const char* name, bool noHooks);   // 0x00401000
    void Free();

    int m_numWires;     // +0x00
    int m_04;   // number of vertices
    Vec3* m_verts;      // +0x08
    PBWire* m_wires;    // +0x0c
    Vec3 m_ballStart;   // +0x10 where new balls appear
    Vec3 m_1c;          // +0x1c
    int m_28;           // +0x28
    int m_width;        // +0x2c
    int m_height;       // +0x30
    int m_rect[4];      // +0x34
    PBFlipperDef* m_flipperDefs;  // +0x44
    int m_numFlipperDefs;         // +0x48
    PBGrid* m_grid;     // +0x4c
    PBCamera* m_camera; // +0x50
};
extern PBTable* g_table;

// Table DLL callbacks (g_tableHooks, 0x0048940c).
struct PBTableHooks {
    char pad0[0x28];
    void (*OnNewBall)(PBBall* b);   // +0x28
    char pad2c[0x44 - 0x2c];
    void (*OnFlipperKey)(int side); // +0x44 (-1 left / 1 right pressed; pbflip 0x00404fb0)
    char pad48[0x4c - 0x48];
    void (*OnBallStuck)(PBBall* b); // +0x4c (ball could not move for 5 frames)
    char pad50[0x58 - 0x50];
    int m_maxSaved;                 // +0x58
};
extern PBTableHooks* g_tableHooks;

struct PBGridCell {      // 0x2c bytes
    int m_count;        // +0x00
    void* m_data;       // +0x04 m_count (short obj, short poly) pairs
    char pad08[0x10 - 0x08];
    Vec3 m_min;         // +0x10
    Vec3 m_max;         // +0x1c
    int m_28;           // +0x28
};

class PBGrid {          // 0x40 bytes
public:
    PBGrid();
    ~PBGrid() { Free(); }
    void Free();
    void Load(TBStream* s);
    bool AddBall(PBBall* b);
    int CellAt(Vec3 p);

    Vec3 m_origin;          // +0x00 top-left corner; rows run towards -y
    char pad0c[0x18 - 0x0c];
    PBGridCell* m_cells;    // +0x18
    int m_rows;             // +0x1c
    int m_cols;             // +0x20
    int m_24;               // +0x24
    int m_numCells;         // +0x28
    char pad2c[0x38 - 0x2c];
    void* m_38;             // +0x38
    void* m_3c;             // +0x3c
};

// 0x00427cb0: play a sound effect.
void __fastcall PlaySound(int id, int a2, int vol, bool a4, bool a5, int a6);

// Toolbox sprite / frame set (0x00431680 = SetFrame).
class TBSprite {
public:
    int SetFrame(int frame, int a, int b, int c);
};

struct PBCircle {
    Vec3 c;   // centre (z unused)
    float r;   // radius
    float r2;                           // r * r
    void Set(float x, float y, float rad) { c.x = x; c.y = y; r = rad; }
    float DistSq(float px, float py);
};

struct PBSegment {
    Vec3 a;
    Vec3 b;
    float lenSq;   // |b - a|^2
    float DistSq(float px, float py);
};
// Nearest point of a circle / segment to (px, py), z left undefined (pbflip.cpp).
Vec3 __fastcall CircleNearest(PBCircle* c, float px, float py);    // 0x00406410
Vec3 __fastcall SegmentNearest(PBSegment* s, float px, float py);  // 0x00406350


// Flipper (0x16c bytes); g_flippers holds g_numFlippers pointers.
class PBFlipper {
public:
    int Frame();
    void SetAngle(float a);

    int m_x, m_y, m_w, m_h;     // +0x00 dirty rect on screen
    unsigned m_ballMask;        // +0x10 balls overlapping it (cleared with a redraw in ClearBallFromFlippers)
    int m_14;                   // +0x14 draw depth
    PBCircle m_pivotC;          // +0x18 (local shape)
    PBCircle m_tipC;            // +0x2c
    PBSegment m_seg1;           // +0x40
    PBSegment m_seg2;           // +0x5c
    PBCircle m_curPivotC;       // +0x78 (rotated shape)
    PBCircle m_curTipC;         // +0x8c
    PBSegment m_curSeg1;        // +0xa0
    PBSegment m_curSeg2;        // +0xbc
    Vec3 m_pivot;               // +0xd8 z = ball-centre height
    float m_angle;              // +0xe4 current angle, 1/256 turns
    float m_e8;                 // +0xe8 shot power (20)
    float m_restAngle;          // +0xec angle at m_value 0
    float m_upAngle;            // +0xf0 angle at m_value m_numFrames
    float m_numFrames;          // +0xf4 swing positions (6)
    float m_value;              // +0xf8 swing position 0 (rest) .. m_numFrames (up)
    unsigned char m_fc;         // +0xfc flipper key held
    char padfd[3];
    float m_extent;             // +0x100 reach from the pivot (tip distance + tip radius)
    float m_104;                // +0x104
    int m_isLeft;               // +0x108 passed to FlipperKey, where 1 reads the RIGHT key: left/right naming here may be swapped
    int m_lastFrame;            // +0x10c frame last drawn
    int m_baseFrame;            // +0x110 first sprite frame (slot * 7)
    char m_dirty;               // +0x114 needs redraw
    unsigned char m_left;       // +0x115
    unsigned char m_116;        // +0x116 enabled
    char pad117;
    struct Timing { int v[21]; } m_timing;  // +0x118, copied from a const table at 0x00466440
};
// 0x00406240: nearest point of a flipper's rotated outline to (px, py) (z left undefined).
Vec3 __fastcall FlipperNearest(PBFlipper* f, float px, float py);

extern PBFlipper** g_flippers;        // 0x004769f8
extern int g_numFlippers;          // 0x0047bb68
extern TBSprite* g_flipperSprite;  // 0x0047bb80

// Pending collision record (0x58 bytes). g_collisions (0x0047c4a8) holds 600,
// g_numCollisions (0x0047bb60), g_curCollision (0x0048943c).
struct PBCollision {
    Vec3 m_point;       // +0x00 contact point
    Vec3 m_centre;      // +0x0c contact point minus PBBall::m_18 (ball centre at contact)
    Vec3 m_normal;      // +0x18 PBBall::m_hitNormal
    Vec3 m_vert;        // +0x24 PBBall::m_hitVert
    Vec3 m_offset;      // +0x30 PBBall::m_18
    int m_obj;          // +0x3c table object index
    float m_kick;       // +0x40 copied from PBWire +0x3c: push along the normal (0 = none)
    float m_kickMin;    // +0x44 copied from PBWire +0x40: min approach speed for the kick
    float m_bounce;     // +0x48 copied from PBWire +0x38: restitution
    float m_time;       // +0x4c sort key; 25000.0 = none/consumed
    int m_type;         // +0x50 2 = face/flipper contact, 4 = edge (PhysicsSteps copies m_point into the ball's m_hitPoint)
    PBBall* m_ball;     // +0x54

    bool Resolve();     // 0x00403320 (pb3d.cpp range; thiscall)
};
extern PBCollision* g_curCollision;   // 0x0048943c
extern int g_numCollisions;           // 0x0047bb60
extern PBCollision g_collisions[600]; // 0x0047c4a8

#endif
