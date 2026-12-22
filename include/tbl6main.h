// Tbl6Main.dll (main table): shared declarations for src/tbl6main/part1.cpp and part2.cpp.
// DECOMP: merged from the wave-1 headers tbl6main.h and tbl6main2.h.
#ifndef TBL6MAIN_H
#define TBL6MAIN_H

#include <stdio.h>
#include <string.h>
#include <stddef.h>
#include <math.h>

#define TBL_ASSERT_OFS(T, m, o) typedef char T##_##m##_ofs[(offsetof(T, m) == (o)) ? 1 : -1]

struct Vec3 {
    float x, y, z;
};

struct Vec2 {
    float x, y;
};

struct Box {
    Vec3 lo, hi;
};

class PBBall;
class GameObj;

// Collision hit record handed to sound/collision callbacks.
struct TblHit {
    char pad00[0x18];
    int angle18;            // +0x18
};

typedef void (*TimerCb)();
typedef int (*BlinkCb)();
typedef bool (*AnimCb)(int a, char* obj);
typedef bool (*SoundCb)(int type, TblHit* hit, PBBall* ball);

// The game (Pinball.exe) hands the table DLL a table of __fastcall callbacks in
// InitTable(api, &desc). Offsets are byte offsets into that table. ecx/edx hold
// the first two int/pointer args; float args always go on the stack.
// Where the two halves of the DLL need different types for one slot (the
// original code presumably cast), the slot is an anonymous union.
struct TblApi {
    void* pad000;
    PBBall* (__fastcall* GetBallN)(int i);                 // +0x004
    void* pad008;
    PBBall* (__fastcall* GetBall)();                       // +0x00c
    char* (__fastcall* GetObj10)(int id);                  // +0x010 (object: +0x38/+0x3c floats)
    char* (__fastcall* GetPlayer14)();                     // +0x014
    void* pad018[(0x20 - 0x18) / 4];
    void (__fastcall* AddScore)(int points);               // +0x020
    void (__fastcall* Fn24)(int a);                        // +0x024
    void (__fastcall* Fn28)(int msg, bool b);              // +0x028
    void* pad02c;
    void (__fastcall* Fn30)(int a, int b, int c, int d);   // +0x030
    bool (__fastcall* IsBallInPlay)();                     // +0x034
    void (__fastcall* Fn38)(int lamp, int b);              // +0x038
    void (__fastcall* Fn3c)(int lamp, int b);              // +0x03c
    void (__fastcall* SetPosition)(PBBall* ball, float x, float y, float z); // +0x040
    void (__fastcall* SetVelocity)(PBBall* ball, float x, float y, float z); // +0x044
    void (__fastcall* Fn48)(PBBall* ball);                 // +0x048
    int (__fastcall* NumBalls)();                          // +0x04c
    bool (__fastcall* Fn50)();                             // +0x050
    void (__fastcall* Fn54)();                             // +0x054
    void (__fastcall* Fn58)(const float* pos, const float* col, int idx); // +0x058 light
    void (__fastcall* Fn5c)(PBBall* b, float f);           // +0x05c
    void (__fastcall* Fn60)(PBBall* b, float f);           // +0x060
    char* (__fastcall* GetPlayer)();                       // +0x064 (returns struct, +0x144 read)
    void* pad068[(0x70 - 0x68) / 4];
    void (__fastcall* Fn70)(void* p, int size);            // +0x070 (zero/reset block)
    void (__fastcall* SaveState)(void* p, int size, int key); // +0x074
    void (__fastcall* Fn78)(void* p, int size, int key);   // +0x078 (load state)
    void* pad07c;
    char* (__fastcall* GetFlipper)(int id);                // +0x080 (returns object, +0x116 char)
    char* (__fastcall* Fn84)(int id);                      // +0x084 (flipper object)
    void (__fastcall* Fn88)(int id);                       // +0x088
    void (__fastcall* Fn8c)(PBBall* ball, int id, float a, float b); // +0x08c
    void* pad090;
    union {                                                // +0x094
        unsigned int (__fastcall* GetState)(int id);       //   part1 view (unsigned arithmetic)
        int (__fastcall* Rand)(int n);                     //   part2 view (random 0..n-1, signed)
    };
    int (__fastcall* Random)(int lo, int hi, int c);       // +0x098
    void (__fastcall* SwitchTable)(const char* name, int b, int c); // +0x09c
    void* pad0a0;
    int (__fastcall* CreateTimer)(float secs, TimerCb cb); // +0x0a4
    union {                                                // +0x0a8 timer calling cb(arg)
        int (__fastcall* CreateTimerArg)(float secs, void (*cb)(int));
        int (__fastcall* CreateTimerArg2)(float secs, void (*cb)(int), int arg); // part1 view
    };
    int (__fastcall* TimerLeft)(int timer);                // +0x0ac
    void (__fastcall* KillTimer)(int timer);               // +0x0b0
    float (__fastcall* GetTime)();                         // +0x0b4
    int (__fastcall* Fnb8)(int a, int b, int c, int d);    // +0x0b8
    void* pad0bc;
    void (__fastcall* Fnc0)();                             // +0x0c0
    void (__fastcall* Fnc4)();                             // +0x0c4
    void (__fastcall* Fnc8)();                             // +0x0c8
    void (__fastcall* Fncc)(bool b);                       // +0x0cc
    void* pad0d0[(0xdc - 0xd0) / 4];
    void (__fastcall* Fndc)(const char* name);             // +0x0dc
    void (__fastcall* Fne0)(int a, const char* b, bool c, bool d);  // +0x0e0
    void (__fastcall* Fne4)(const char* fmt, int b);               // +0x0e4
    void (__fastcall* Fne8)();                             // +0x0e8
    void (__fastcall* Anim)(int obj, int mode, int c, int d, int e, int f, int g,
                            AnimCb cb, int i, int j, int k, int l, int m); // +0x0ec
    void (__fastcall* Fnf0)(int obj, int a, int b, int c, int d); // +0x0f0
    void* pad0f4[(0xfc - 0xf4) / 4];
    void (*Fnfc)(int a);                                   // +0x0fc (cdecl)
    char* (__fastcall* GetObj)(int h);                     // +0x100
    void (__fastcall* Fn104)(int h);                       // +0x104
    void (__fastcall* Fn108)(int h);                       // +0x108
    int (__fastcall* Fn10c)(int a, int b, int c, int d, int e, int f, int g); // +0x10c
    union {                                                // +0x110 play sound/anim on an object
        int (__fastcall* Fn110)(int obj, int mode, int c, int d, int e, int f, int g,
                                AnimCb cb, int i, int j, int k, int l, int m);
        int (__fastcall* PlaySound)(int snd, int a, int b, int c, int d, int e, int f,
                                    SoundCb cb, int h, int i, int j, int k, int l);
    };
    void* pad114;
    int (__fastcall* LoadSound)(const char* name);         // +0x118
    void (__fastcall* FreeSound)(int* snd, int a);         // +0x11c
    void (__fastcall* SetDigit)(int a, int b, int v, int d, int e, int f, int g); // +0x120
    void (__fastcall* Fn124)(int h, int a, int b, int c);  // +0x124
    void (__fastcall* Fn128)(int h);                       // +0x128
    void (__fastcall* Fn12c)(void* rect);                  // +0x12c
    void (__fastcall* Fn130)(int a, int b, int c, int d, int e, int f); // +0x130
    void (__fastcall* Fn134)(int id);                      // +0x134
    int (__fastcall* Fn138)(int id);                       // +0x138
    void (__fastcall* PlaySound13c)(int id, int b, int c); // +0x13c
    bool (__fastcall* Fn140)();                            // +0x140
    void* pad144;
    void (__fastcall* Fn148)(int id);                      // +0x148
    void* pad14c[(0x154 - 0x14c) / 4];
    void (__fastcall* Fn154)(const void* p, int a);        // +0x154
    void* pad158;
    void (__fastcall* LampOff)(int a, int b);              // +0x15c
    void (__fastcall* LampOn)(int a, int b);               // +0x160
    void (__fastcall* Blink)(int lamp, int period, int dur, int d, BlinkCb cb); // +0x164
    void (__fastcall* Fn168)(int id);                      // +0x168
    bool (__fastcall* Fn16c)(int id);                      // +0x16c
    void (__fastcall* Fn170)(int id, int b);               // +0x170
    void (__fastcall* Fn174)(int id, int b);               // +0x174
    int (__fastcall* Fn178)(int id);                       // +0x178
    void (__fastcall* Fn17c)(int id, bool on);             // +0x17c
    void* pad180[(0x18c - 0x180) / 4];
    void (__fastcall* Fn18c)(int a, int b, int c);         // +0x18c
    void (__fastcall* Fn190)(int a);                       // +0x190
    void (__fastcall* Fn194)();                            // +0x194
    void (__fastcall* Fn198)();                            // +0x198
    bool (__fastcall* Fn19c)();                            // +0x19c
    void* pad1a0[(0x1a8 - 0x1a0) / 4];
    int (__fastcall* Fn1a8)();                             // +0x1a8
    bool (__fastcall* Fn1ac)();                            // +0x1ac
    GameObj* (__fastcall* Fn1b0)();                        // +0x1b0
    void* pad1b4;
    void (__fastcall* Fn1b8)(bool b);                      // +0x1b8
};
TBL_ASSERT_OFS(TblApi, GetBallN, 0x4);
TBL_ASSERT_OFS(TblApi, GetBall, 0xc);
TBL_ASSERT_OFS(TblApi, AddScore, 0x20);
TBL_ASSERT_OFS(TblApi, IsBallInPlay, 0x34);
TBL_ASSERT_OFS(TblApi, Fn48, 0x48);
TBL_ASSERT_OFS(TblApi, Fn50, 0x50);
TBL_ASSERT_OFS(TblApi, Fn58, 0x58);
TBL_ASSERT_OFS(TblApi, GetPlayer, 0x64);
TBL_ASSERT_OFS(TblApi, SaveState, 0x74);
TBL_ASSERT_OFS(TblApi, GetFlipper, 0x80);
TBL_ASSERT_OFS(TblApi, Fn8c, 0x8c);
TBL_ASSERT_OFS(TblApi, GetState, 0x94);
TBL_ASSERT_OFS(TblApi, Rand, 0x94);
TBL_ASSERT_OFS(TblApi, SwitchTable, 0x9c);
TBL_ASSERT_OFS(TblApi, CreateTimer, 0xa4);
TBL_ASSERT_OFS(TblApi, GetTime, 0xb4);
TBL_ASSERT_OFS(TblApi, Fnc0, 0xc0);
TBL_ASSERT_OFS(TblApi, Fnc8, 0xc8);
TBL_ASSERT_OFS(TblApi, Fne4, 0xe4);
TBL_ASSERT_OFS(TblApi, Fnf0, 0xf0);
TBL_ASSERT_OFS(TblApi, Fnfc, 0xfc);
TBL_ASSERT_OFS(TblApi, GetObj, 0x100);
TBL_ASSERT_OFS(TblApi, Fn10c, 0x10c);
TBL_ASSERT_OFS(TblApi, Fn110, 0x110);
TBL_ASSERT_OFS(TblApi, PlaySound, 0x110);
TBL_ASSERT_OFS(TblApi, LoadSound, 0x118);
TBL_ASSERT_OFS(TblApi, SetDigit, 0x120);
TBL_ASSERT_OFS(TblApi, Fn130, 0x130);
TBL_ASSERT_OFS(TblApi, Fn138, 0x138);
TBL_ASSERT_OFS(TblApi, Fn148, 0x148);
TBL_ASSERT_OFS(TblApi, Fn154, 0x154);
TBL_ASSERT_OFS(TblApi, LampOff, 0x15c);
TBL_ASSERT_OFS(TblApi, Blink, 0x164);
TBL_ASSERT_OFS(TblApi, Fn174, 0x174);
TBL_ASSERT_OFS(TblApi, Fn190, 0x190);
TBL_ASSERT_OFS(TblApi, Fn18c, 0x18c);
TBL_ASSERT_OFS(TblApi, Fn70, 0x70);
TBL_ASSERT_OFS(TblApi, Fn84, 0x84);
TBL_ASSERT_OFS(TblApi, Fncc, 0xcc);
TBL_ASSERT_OFS(TblApi, Fn170, 0x170);
TBL_ASSERT_OFS(TblApi, Fn1a8, 0x1a8);
TBL_ASSERT_OFS(TblApi, Fn1b0, 0x1b0);
TBL_ASSERT_OFS(TblApi, Fn1b8, 0x1b8);

// Ball / collision record passed to the Collide_* exports.
class PBBall {
public:
    union { struct { float vx, vy, vz; }; Vec3 vel; };   // +0x00 velocity
    union { struct { float px, py, pz; }; Vec3 pos; };   // +0x0c position
    char pad18[0x60 - 0x18];
    int v60;                // +0x60 state
    char pad64[0x6c - 0x64];
    int id6c;               // +0x6c collision object id
    char pad70[0x74 - 0x70];
    int v74;                // +0x74
    int v78;                // +0x78 active
    int v7c;                // +0x7c
    char pad80[0x90 - 0x80];
    char b90;               // +0x90
    char pad91[0xd0 - 0x91];
    int vd0;                // +0xd0 frames on target
    int vd4;                // +0xd4
    int vd8;                // +0xd8
    char paddc[0xe8 - 0xdc];
    int dirE8;              // +0xe8 spline direction (+1 / -1)
    int vec;                // +0xec last hit
};
TBL_ASSERT_OFS(PBBall, pos, 0xc);
TBL_ASSERT_OFS(PBBall, v60, 0x60);
TBL_ASSERT_OFS(PBBall, b90, 0x90);
TBL_ASSERT_OFS(PBBall, vec, 0xec);

// Display / message object returned by TblApi::Fn1b0 (pointer at 0x100187c4); thiscall virtuals.
class GameObj {
public:
    virtual void v00(); virtual void v04(); virtual void v08(); virtual void v0c();
    virtual void v10(); virtual void v14(); virtual void v18(); virtual void v1c();
    virtual void v20(); virtual void v24(); virtual void v28(); virtual void v2c();
    virtual void v30();
    virtual void v34(int a, int b, int c, int d, int e, int f, int g, int h, int i, int j, int k); // +0x34
    virtual void v38(int a, int b, int c, int d, int e, int f, int g, int h); // +0x38
    virtual void v3c();
    virtual void v40(); virtual void v44();
    virtual void v48(int a, int b, int c, int d, int e, int f, int g, int h, int i, int j, int k); // +0x48
    virtual void v4c(int a, int b, int c, int d, int e, int f, int g, int h); // +0x4c
    virtual void v50();
    virtual void v54(int a, int b, int c, int d, int e);  // +0x54
    virtual void v58(int a, int b, int c, int d);   // +0x58
    virtual void v5c(int a);                        // +0x5c
    virtual void v60();                             // +0x60
    virtual int v64(); virtual void v68(); virtual void v6c(); virtual void v70();
    virtual void v74(int a);                        // +0x74
    virtual void v78(int a);                        // +0x78 show timer (-1 = off)
    virtual void v7c(int a);                        // +0x7c
    virtual void v80(int a);                        // +0x80
    virtual void v84(); virtual void v88(); virtual void v8c();
    virtual void v90(int a, int b, int c, int d);   // +0x90
};

// Table descriptor returned to the game by InitTable (0x100187d0, size 0x6c).
struct TableDesc {
    int v00, v04, v08, v0c, v10, v14, v18; // +0x00..0x18
    float f1c, f20;                         // +0x1c, +0x20 (1200.0)
    void* cb24;  // +0x24 0x10002370
    void* cb28;  // +0x28 0x100021b0
    void* cb2c;  // +0x2c SaveTableState
    void* cb30;  // +0x30 0x10002050
    void* cb34;  // +0x34 TableUpdate (per frame)
    void* cb38;  // +0x38 0x10005390
    void* cb3c;  // +0x3c 0x10005660
    void* cb40;  // +0x40 0x10002190
    void* cb44;  // +0x44 RotateLanes
    void* cb48;  // +0x48 0x10005650
    void* cb4c;  // +0x4c 0x10005460
    int v50, v54, v58, v5c, v60, v64, v68;  // +0x50..0x68
};

// BEGIN TableState (DECOMP: generated by scratchpad gen.py; edit by hand if it is gone)
// Game state of the main table: one global object at 0x10018320 (size 0x4a0).
// Fields named vXXXXX are named by absolute address (low 5 hex digits).
struct TableState {
    unsigned int flags;       // +0x000 (0x10018320) mode bits: 6..10 zone rides, 11 light zone ride, 12..17 modes (see Fn10006000)
    unsigned int flags2;      // +0x004 (0x10018324) bits 13/14 set by awards (AFTERDARK/OXENFREE codes)
    char pad008[0x4];
    char flag32c;             // +0x00c (0x1001832c) set while a ride / sub-table switch is starting
    char pad00d[0x3];
    int v18330;               // +0x010 (0x10018330)
    int v18334;               // +0x014 (0x10018334)
    int* obj338;              // +0x018 (0x10018338) = GetPlayer(): settings block, read as obj338[ofs/4]
    char flag33c;             // +0x01c (0x1001833c) set by cb30: no ball save, slingshot rides or gate opening
    char pad01d[0x3];
    int timer340;             // +0x020 (0x10018340) ball-save timer
    int timer344;             // +0x024 (0x10018344) 30 s Fn1b8 mode timer
    int val348;               // +0x028 (0x10018348) ball saves used
    int blink34c;             // +0x02c (0x1001834c) trap ride selector 0..4 (lamps 0x1c..0x20)
    int v350;                 // +0x030 (0x10018350) award counter (ramp 5 shots)
    int v354;                 // +0x034 (0x10018354) orbit count (CheckAward)
    int v358;                 // +0x038 (0x10018358) start count
    int v35c;                 // +0x03c (0x1001835c) v35c..v36c: combo window timers
    int v360;                 // +0x040 (0x10018360)
    int v364;                 // +0x044 (0x10018364)
    int v368;                 // +0x048 (0x10018368)
    int v36c;                 // +0x04c (0x1001836c)
    int val370;               // +0x050 (0x10018370) jackpot window timer (5 s)
    int v374;                 // +0x054 (0x10018374) jackpot counter
    int v378;                 // +0x058 (0x10018378) jackpot count
    int v1837c;               // +0x05c (0x1001837c) bonus value (25000 at start)
    int v18380;               // +0x060 (0x10018380)
    int v18384;               // +0x064 (0x10018384)
    char v18388;              // +0x068 (0x10018388)
    char v18389;              // +0x069 (0x10018389)
    char pad06a[0x2];
    int v1838c;               // +0x06c (0x1001838c)
    int v18390;               // +0x070 (0x10018390)
    int v18394;               // +0x074 (0x10018394)
    int v18398;               // +0x078 (0x10018398)
    int v1839c;               // +0x07c (0x1001839c)
    int v183a0;               // +0x080 (0x100183a0)
    int v183a4;               // +0x084 (0x100183a4)
    int v183a8;               // +0x088 (0x100183a8)
    int v183ac[4];               // +0x08c (0x100183ac)
    PBBall* v183bc[4];           // +0x09c (0x100183bc)
    char pad0ac[0x4];
    double t3d0;              // +0x0b0 (0x100183d0)
    int snd3d8;               // +0x0b8 (0x100183d8) sound handle
    char v183dc;              // +0x0bc (0x100183dc) kiss tower
    char pad0bd[0x3];
    int v183e0;               // +0x0c0 (0x100183e0) kiss tower state
    int v183e4;               // +0x0c4 (0x100183e4) hits
    int v183e8;               // +0x0c8 (0x100183e8) level (-1..6)
    int v183ec;               // +0x0cc (0x100183ec)
    int v183f0;               // +0x0d0 (0x100183f0)
    int v183f4;               // +0x0d4 (0x100183f4)
    int v183f8;               // +0x0d8 (0x100183f8) timer
    int v183fc;               // +0x0dc (0x100183fc)
    int snd400;               // +0x0e0 (0x10018400) sound handle
    int v18404;               // +0x0e4 (0x10018404) bumper cars state
    int v18408[4];            // +0x0e8 (0x10018408)
    int v18418[4];            // +0x0f8 (0x10018418)
    int v18428[4];            // +0x108 (0x10018428)
    int v18438[4];            // +0x118 (0x10018438)
    int v18448[4];            // +0x128 (0x10018448)
    int v18458;               // +0x138 (0x10018458) timer
    int v1845c;               // +0x13c (0x1001845c)
    double t18460;            // +0x140 (0x10018460) last bumper car hit sound time
    int snd468;               // +0x148 (0x10018468) sound handle
    int v1846c;               // +0x14c (0x1001846c) falcon
    int v18470;               // +0x150 (0x10018470)
    int v18474;               // +0x154 (0x10018474)
    int v18478;               // +0x158 (0x10018478)
    int v1847c;               // +0x15c (0x1001847c)
    int v18480[6];            // +0x160 (0x10018480)
    int v18498;               // +0x178 (0x10018498)
    int score49c;            // +0x17c (0x1001849c)
    int score4a0;             // +0x180 (0x100184a0)
    int v184a4;               // +0x184 (0x100184a4)
    int v184a8;               // +0x188 (0x100184a8)
    int v184ac;               // +0x18c (0x100184ac)
    float val4b0;             // +0x190 (0x100184b0)
    int disp4b4;              // +0x194 (0x100184b4) shown gauge values (UpdateDisplay)
    int disp4b8;              // +0x198 (0x100184b8)
    int v184bc;               // +0x19c (0x100184bc)
    int v184c0;               // +0x1a0 (0x100184c0)
    int v184c4;               // +0x1a4 (0x100184c4)
    int v184c8;               // +0x1a8 (0x100184c8)
    int v184cc;               // +0x1ac (0x100184cc)
    int v184d0;               // +0x1b0 (0x100184d0)
    int v184d4;               // +0x1b4 (0x100184d4)
    int v184d8;               // +0x1b8 (0x100184d8)
    char v184dc;              // +0x1bc (0x100184dc)
    char pad1bd[0x3];
    Box v184e0;               // +0x1c0 (0x100184e0)
    int v184f8;               // +0x1d8 (0x100184f8)
    int v184fc;               // +0x1dc (0x100184fc)
    int v18500;               // +0x1e0 (0x10018500)
    int v18504;               // +0x1e4 (0x10018504)
    int v18508;               // +0x1e8 (0x10018508)
    char v1850c[59];              // +0x1ec (0x1001850c)
    char pad227[0x1];
    int v18548;               // +0x228 (0x10018548)
    int v1854c;               // +0x22c (0x1001854c)
    int v18550;               // +0x230 (0x10018550) sound (LightsOut.tba)
    int v18554;               // +0x234 (0x10018554)
    int v18558[10];               // +0x238 (0x10018558)
    int v18580[10];               // +0x260 (0x10018580)
    int v185a8[10];               // +0x288 (0x100185a8)
    int v185d0;               // +0x2b0 (0x100185d0) trap awards
    int v185d4;               // +0x2b4 (0x100185d4) trap 1 count (10 lights letter 3)
    char pad2b8[0x4];
    int v185dc[0x30];             // +0x2bc (0x100185dc)
    int v69c;                 // +0x37c (0x1001869c) zone ride state: 0 idle, 1 running, 2 done, 3 intro pending
    int v6a0;                 // +0x380 (0x100186a0) zone anim playing (1 on, -1 off anim, 0 none)
    int v6a4;                 // +0x384 (0x100186a4) id of the last orbit sensor hit
    int v6a8;                 // +0x388 (0x100186a8) TZ<n>.TBA number of the current zone (0 none)
    int v6ac;                 // +0x38c (0x100186ac) zone rides started
    int timer6b0;             // +0x390 (0x100186b0) zone ride timer
    int blink6b4;             // +0x394 (0x100186b4) current zone 10..14 (-1 none)
    int cur6b8;               // +0x398 (0x100186b8) wanted zone 10..14
    int v6bc;                 // +0x39c (0x100186bc) InvertedCoaster.tba
    int v6c0;                 // +0x3a0 (0x100186c0) coaster anim handle
    int v6c4;                 // +0x3a4 (0x100186c4) coaster direction 1/2
    int v6c8;                 // +0x3a8 (0x100186c8) coaster hit value (50000, doubles, max 400000)
    char flag6cc;             // +0x3ac (0x100186cc) coaster hit this loop
    char pad3ad[0x3];
    int v186d0;               // +0x3b0 (0x100186d0)
    int v186d4;               // +0x3b4 (0x100186d4)
    int v186d8;               // +0x3b8 (0x100186d8)
    int v186dc;               // +0x3bc (0x100186dc)
    int v186e0;               // +0x3c0 (0x100186e0)
    int v186e4;               // +0x3c4 (0x100186e4)
    int v186e8;               // +0x3c8 (0x100186e8)
    int v186ec;               // +0x3cc (0x100186ec)
    int v186f0;               // +0x3d0 (0x100186f0)
    int v186f4;               // +0x3d4 (0x100186f4)
    int v186f8;               // +0x3d8 (0x100186f8)
    int v186fc;               // +0x3dc (0x100186fc)
    char pad3e0[0x1];
    char flag701;             // +0x3e1 (0x10018701) bank B done: next trap 1 also gives MysteryAward
    char flag702;             // +0x3e2 (0x10018702) set by Ramp1Target, cleared by Orbit05
    char flag703;             // +0x3e3 (0x10018703) intro shown
    int v704;                 // +0x3e4 (0x10018704) left gate (object 10): last Anim mode used, 0 = mode 1, 1 = mode 2, -1 unknown
    int v708;                 // +0x3e8 (0x10018708) right gate (object 11), same encoding
    char pad3ec[0x4];
    double lastOrbit;         // +0x3f0 (0x10018710) GetTime() of the last scored orbit
    int v718;                 // +0x3f8 (0x10018718) CFall.tba (GOTMILK code)
    char pad3fc[0x4];
    int v18720;               // +0x400 (0x10018720) kiss count
    int v18724;               // +0x404 (0x10018724) bumper car count
    char pad408[0x8];
    int v18730;               // +0x410 (0x10018730) falcon count
    int v734;                 // +0x414 (0x10018734) coaster hits
    int v18738;               // +0x418 (0x10018738)
    int v1873c;               // +0x41c (0x1001873c)
    int v18740;               // +0x420 (0x10018740)
    int v18744;               // +0x424 (0x10018744)
    int v748;                 // +0x428 (0x10018748)
    int v1874c;               // +0x42c (0x1001874c)
    int v18750;               // +0x430 (0x10018750)
    int v18754;               // +0x434 (0x10018754)
    int v18758;               // +0x438 (0x10018758)
    int v1875c;               // +0x43c (0x1001875c)
    int v18760;               // +0x440 (0x10018760)
    char pad444[0x1];
    char flag765;             // +0x445 (0x10018765)
    char flag766;             // +0x446 (0x10018766) trap ride lit
    bool flag767;             // +0x447 (0x10018767) zone ride lit
    char letters[6];             // +0x448 (0x10018768) letter lamps 9..14
    char lamps76e[15];            // +0x44e (0x1001876e) target lamps 0x17..0x25 ([5..9] = trap rides)
    char used77d[50];         // +0x45d (0x1001877d) trap award used flags
    char drops[6];               // +0x48f (0x100187af) drop bank A (lamps 3..8)
    char dropsB[3];              // +0x495 (0x100187b5) drop bank B (ids 15..17)
    char lamps7b8[8];            // +0x498 (0x100187b8) [0..3] gate lamps 0x13..0x16, [4..7] lanes 0xf..0x12
};
extern TableState g_ts;
TBL_ASSERT_OFS(TableState, flags, 0x0);
TBL_ASSERT_OFS(TableState, flags2, 0x4);
TBL_ASSERT_OFS(TableState, flag32c, 0xc);
TBL_ASSERT_OFS(TableState, obj338, 0x18);
TBL_ASSERT_OFS(TableState, flag33c, 0x1c);
TBL_ASSERT_OFS(TableState, timer340, 0x20);
TBL_ASSERT_OFS(TableState, timer344, 0x24);
TBL_ASSERT_OFS(TableState, val348, 0x28);
TBL_ASSERT_OFS(TableState, blink34c, 0x2c);
TBL_ASSERT_OFS(TableState, v350, 0x30);
TBL_ASSERT_OFS(TableState, v354, 0x34);
TBL_ASSERT_OFS(TableState, v358, 0x38);
TBL_ASSERT_OFS(TableState, v35c, 0x3c);
TBL_ASSERT_OFS(TableState, v360, 0x40);
TBL_ASSERT_OFS(TableState, v364, 0x44);
TBL_ASSERT_OFS(TableState, v368, 0x48);
TBL_ASSERT_OFS(TableState, v36c, 0x4c);
TBL_ASSERT_OFS(TableState, val370, 0x50);
TBL_ASSERT_OFS(TableState, v378, 0x58);
TBL_ASSERT_OFS(TableState, v1837c, 0x5c);
TBL_ASSERT_OFS(TableState, v18380, 0x60);
TBL_ASSERT_OFS(TableState, v18384, 0x64);
TBL_ASSERT_OFS(TableState, v18388, 0x68);
TBL_ASSERT_OFS(TableState, v18389, 0x69);
TBL_ASSERT_OFS(TableState, v1838c, 0x6c);
TBL_ASSERT_OFS(TableState, v18390, 0x70);
TBL_ASSERT_OFS(TableState, v18394, 0x74);
TBL_ASSERT_OFS(TableState, v18398, 0x78);
TBL_ASSERT_OFS(TableState, v1839c, 0x7c);
TBL_ASSERT_OFS(TableState, v183a0, 0x80);
TBL_ASSERT_OFS(TableState, v183a4, 0x84);
TBL_ASSERT_OFS(TableState, v183a8, 0x88);
TBL_ASSERT_OFS(TableState, v183ac, 0x8c);
TBL_ASSERT_OFS(TableState, v183bc, 0x9c);
TBL_ASSERT_OFS(TableState, t3d0, 0xb0);
TBL_ASSERT_OFS(TableState, snd3d8, 0xb8);
TBL_ASSERT_OFS(TableState, snd400, 0xe0);
TBL_ASSERT_OFS(TableState, snd468, 0x148);
TBL_ASSERT_OFS(TableState, score49c, 0x17c);
TBL_ASSERT_OFS(TableState, score4a0, 0x180);
TBL_ASSERT_OFS(TableState, v184a4, 0x184);
TBL_ASSERT_OFS(TableState, v184a8, 0x188);
TBL_ASSERT_OFS(TableState, v184ac, 0x18c);
TBL_ASSERT_OFS(TableState, val4b0, 0x190);
TBL_ASSERT_OFS(TableState, disp4b4, 0x194);
TBL_ASSERT_OFS(TableState, disp4b8, 0x198);
TBL_ASSERT_OFS(TableState, v184bc, 0x19c);
TBL_ASSERT_OFS(TableState, v184c0, 0x1a0);
TBL_ASSERT_OFS(TableState, v184c4, 0x1a4);
TBL_ASSERT_OFS(TableState, v184c8, 0x1a8);
TBL_ASSERT_OFS(TableState, v184cc, 0x1ac);
TBL_ASSERT_OFS(TableState, v184d0, 0x1b0);
TBL_ASSERT_OFS(TableState, v184d4, 0x1b4);
TBL_ASSERT_OFS(TableState, v184d8, 0x1b8);
TBL_ASSERT_OFS(TableState, v184dc, 0x1bc);
TBL_ASSERT_OFS(TableState, v184e0, 0x1c0);
TBL_ASSERT_OFS(TableState, v184f8, 0x1d8);
TBL_ASSERT_OFS(TableState, v184fc, 0x1dc);
TBL_ASSERT_OFS(TableState, v18500, 0x1e0);
TBL_ASSERT_OFS(TableState, v18504, 0x1e4);
TBL_ASSERT_OFS(TableState, v18508, 0x1e8);
TBL_ASSERT_OFS(TableState, v1850c, 0x1ec);
TBL_ASSERT_OFS(TableState, v18548, 0x228);
TBL_ASSERT_OFS(TableState, v1854c, 0x22c);
TBL_ASSERT_OFS(TableState, v18558, 0x238);
TBL_ASSERT_OFS(TableState, v18550, 0x230);
TBL_ASSERT_OFS(TableState, v185dc, 0x2bc);
TBL_ASSERT_OFS(TableState, v185d4, 0x2b4);
TBL_ASSERT_OFS(TableState, v183fc, 0xdc);
TBL_ASSERT_OFS(TableState, v18720, 0x400);
TBL_ASSERT_OFS(TableState, t18460, 0x140);
TBL_ASSERT_OFS(TableState, v18498, 0x178);
TBL_ASSERT_OFS(TableState, v18730, 0x410);
TBL_ASSERT_OFS(TableState, v18758, 0x438);
TBL_ASSERT_OFS(TableState, v69c, 0x37c);
TBL_ASSERT_OFS(TableState, v6a0, 0x380);
TBL_ASSERT_OFS(TableState, v6a4, 0x384);
TBL_ASSERT_OFS(TableState, v6a8, 0x388);
TBL_ASSERT_OFS(TableState, v6ac, 0x38c);
TBL_ASSERT_OFS(TableState, timer6b0, 0x390);
TBL_ASSERT_OFS(TableState, blink6b4, 0x394);
TBL_ASSERT_OFS(TableState, cur6b8, 0x398);
TBL_ASSERT_OFS(TableState, v6bc, 0x39c);
TBL_ASSERT_OFS(TableState, v6c0, 0x3a0);
TBL_ASSERT_OFS(TableState, v6c4, 0x3a4);
TBL_ASSERT_OFS(TableState, v6c8, 0x3a8);
TBL_ASSERT_OFS(TableState, flag6cc, 0x3ac);
TBL_ASSERT_OFS(TableState, v186d0, 0x3b0);
TBL_ASSERT_OFS(TableState, v186d4, 0x3b4);
TBL_ASSERT_OFS(TableState, v186d8, 0x3b8);
TBL_ASSERT_OFS(TableState, v186dc, 0x3bc);
TBL_ASSERT_OFS(TableState, v186e0, 0x3c0);
TBL_ASSERT_OFS(TableState, v186e4, 0x3c4);
TBL_ASSERT_OFS(TableState, v186e8, 0x3c8);
TBL_ASSERT_OFS(TableState, v186ec, 0x3cc);
TBL_ASSERT_OFS(TableState, v186f0, 0x3d0);
TBL_ASSERT_OFS(TableState, v186f4, 0x3d4);
TBL_ASSERT_OFS(TableState, v186f8, 0x3d8);
TBL_ASSERT_OFS(TableState, v186fc, 0x3dc);
TBL_ASSERT_OFS(TableState, flag701, 0x3e1);
TBL_ASSERT_OFS(TableState, flag703, 0x3e3);
TBL_ASSERT_OFS(TableState, v18334, 0x14);
TBL_ASSERT_OFS(TableState, flag702, 0x3e2);
TBL_ASSERT_OFS(TableState, v704, 0x3e4);
TBL_ASSERT_OFS(TableState, v708, 0x3e8);
TBL_ASSERT_OFS(TableState, lastOrbit, 0x3f0);
TBL_ASSERT_OFS(TableState, v718, 0x3f8);
TBL_ASSERT_OFS(TableState, v734, 0x414);
TBL_ASSERT_OFS(TableState, v18738, 0x418);
TBL_ASSERT_OFS(TableState, v1873c, 0x41c);
TBL_ASSERT_OFS(TableState, v18740, 0x420);
TBL_ASSERT_OFS(TableState, v18744, 0x424);
TBL_ASSERT_OFS(TableState, v748, 0x428);
TBL_ASSERT_OFS(TableState, v1874c, 0x42c);
TBL_ASSERT_OFS(TableState, v18750, 0x430);
TBL_ASSERT_OFS(TableState, v18754, 0x434);
TBL_ASSERT_OFS(TableState, v1875c, 0x43c);
TBL_ASSERT_OFS(TableState, v18760, 0x440);
TBL_ASSERT_OFS(TableState, flag765, 0x445);
TBL_ASSERT_OFS(TableState, flag766, 0x446);
TBL_ASSERT_OFS(TableState, flag767, 0x447);
TBL_ASSERT_OFS(TableState, letters, 0x448);
TBL_ASSERT_OFS(TableState, lamps76e, 0x44e);
TBL_ASSERT_OFS(TableState, drops, 0x48f);
TBL_ASSERT_OFS(TableState, used77d, 0x45d);
TBL_ASSERT_OFS(TableState, v374, 0x54);
TBL_ASSERT_OFS(TableState, v185d0, 0x2b0);
TBL_ASSERT_OFS(TableState, dropsB, 0x495);
TBL_ASSERT_OFS(TableState, lamps7b8, 0x498);
typedef char TableState_size[(sizeof(TableState) == 0x4a0) ? 1 : -1];
// END TableState

extern TblApi* g_api;      // 0x100187c0
extern GameObj* g_obj;     // 0x100187c4

// Flag helpers. DECOMP: the shr/test-al,1 form is what the original emits (not `flags & mask`).
inline bool TestFlag(int n) { return (g_ts.flags >> n) & 1; }
inline void SetFlag(int n) { g_ts.flags |= 1 << n; }
inline void ClearFlag(int n) { g_ts.flags &= ~(1 << n); }
inline bool TestFlag2(int n) { return (g_ts.flags2 >> n) & 1; }

inline float Length(Vec3 v)
{
    return (float)sqrt(v.x * v.x + v.y * v.y + v.z * v.z);
}
// DECOMP: ternary clamp (result stays in st0) and the if/return int clamp: both shapes occur.
inline float ClampF(float v, float lo, float hi) { return v < lo ? lo : (v > hi ? hi : v); }
inline int ClampI(int v, int lo, int hi) { return v < lo ? lo : (v > hi ? hi : v); }
inline int ClampInt(int v, int lo, int hi)
{
    if (v < lo)
        return lo;
    if (v > hi)
        return hi;
    return v;
}

// Data tables (part 2)
extern char g_187cc[];          // 0x100187cc saved sub-table name
extern int g_1585c[];           // 0x1001585c id list
extern int g_1583c[];           // 0x1001583c 0-terminated lamp list
extern int g_15804[];           // 0x10015804 message by hide spot
extern int g_15824[];           // 0x10015824 id list
extern Box g_hideBox[];         // 0x10015718 [7], indexed by spot-1
extern unsigned short g_hideSnd[]; // 0x100157c0 [7], indexed by spot-1
extern Vec2 g_hideLamp[];       // 0x100157d0 [7], indexed by spot-1
extern int g_15644[];           // 0x10015644
extern char g_187cc[];          // 0x100187cc saved sub-table name
extern int g_1585c[];           // 0x1001585c id list
extern int g_1583c[];           // 0x1001583c 0-terminated lamp list
extern int g_15804[];           // 0x10015804 message by hide spot
extern int g_15824[];           // 0x10015824 id list
extern Box g_hideBox[];         // 0x10015718 [7], indexed by spot-1
extern unsigned short g_hideSnd[]; // 0x100157c0 [7], indexed by spot-1
extern Vec2 g_hideLamp[];       // 0x100157d0 [7], indexed by spot-1
extern int g_156dc[];           // 0x100156dc 0-terminated {51,52,53,54,..}
extern int g_156ec[];           // 0x100156ec message ids by count 1..10
extern int g_1883c;             // 0x1001883c
extern int g_156c4[];           // 0x100156c4 id list {0xd47,0xd48,0}
extern int g_15638[];           // 0x10015638 id list {0xd5d,0xd5e,0}
extern int g_15658[];           // 0x10015658 id list {0xe13,0}
extern int g_15660[];           // 0x10015660 0-terminated {51,54,0}
extern int g_1566c[];           // 0x1001566c
extern int g_15680[];           // 0x10015680 {1500,500,2}
extern int g_1568c[];           // 0x1001568c id list {0xe13,0xce4,0}
extern int g_15698[];           // 0x10015698 0-terminated {52,53,0}
extern int g_156a4[];           // 0x100156a4
extern int g_156b8[];           // 0x100156b8
extern int g_155bc[];           // 0x100155bc id list {0xd5f,0xd60,0xd61,0xd74?..}
extern int g_155d0[];           // 0x100155d0
// Thr4 target tables, indexed by target id (reloc displacement has the base id folded in)
extern int g_thr4Flag[];        // 0x100154c0 + 4*id
extern int g_thr4Score[];       // 0x100154cc + 4*id
extern float g_thr4A[];         // 0x100154d8
extern float g_thr4B[];         // 0x100154e4
extern int g_thr4Id[];          // 0x100154f0
extern int g_thr4Snd[];         // 0x100154fc
extern int g_thr4SndArg[];      // 0x10015508
extern int g_155a0[];           // 0x100155a0 id list {0xd62,0}
extern int g_155a8[];           // 0x100155a8
extern int g_15580[];           // 0x10015580 0-terminated id list {0xd5b,0xd5c}
extern int g_1558c[];           // 0x1001558c

// ---- Functions defined in part1.cpp / part2.cpp (address order)
Vec3 ScaleTo(Vec3 v, float len); // 0x10001000
bool AllEqual(const char* p, int n, char c); // 0x100010a0
int InBox(Box* b, PBBall* ball); // 0x100010c0
bool StrEqWide(const char* a, const char* w); // 0x10001120
void SetTimer(int* timer, float secs, TimerCb cb); // 0x10001190
int GetPlayer144(); // 0x100011e0
void Timer340Done(); // 0x100011f0
int Blink340Period(); // 0x10001210
void StartTimer340(float secs); // 0x10001250
void Stop370(); // 0x100012e0
int Blink370Period(); // 0x10001340
void Clear35c(); // 0x10001380
void Clear360(); // 0x10001390
void Clear364(); // 0x100013a0
void Clear368(); // 0x100013b0
void Clear36c(); // 0x100013c0
bool FewBalls(); // 0x100013d0
bool GateAnimDone(int a, char* obj); // 0x100013f0
bool CheckInPlay(); // 0x10001420
bool CheckValue(); // 0x10001440
void PlayStateSound(); // 0x10001480
void Do148(); // 0x10001500
void GoTableA(); // 0x10001540
void GoTableB(); // 0x100015e0
void UpdateDisplay(bool force); // 0x10001680
void Fn100017f0(); // 0x100017f0
void SetLamp(int id, char on); // 0x10001840
void Fn10001870(); // 0x10001870
void Fn10001890(); // 0x10001890
void LightLetter(int i, int, bool); // 0x10001960
void HitTarget(int i); // 0x10001a10
void CycleBlink34c(int d); // 0x10001ab0
void NextTarget6b8(); // 0x10001af0
void BlinkLamps3to8(); // 0x10001b50
void SetMode(int m); // 0x10001b90
void Fn10001ce0(); // 0x10001ce0
void LoadSub(const char* name); // 0x10001d30
void StartTable(const char* name); // 0x10001da0
void InitSub(const char* name); // 0x10001ea0
void UpdateGates(int which); // 0x10001ed0
void Fn10002050(); // 0x10002050
void TableUpdate(); // 0x10002060
void SaveTableState(); // 0x100020c0
void RotateLanes(int d); // 0x100020f0
extern "C" void Collide_Dropa(PBBall* ball); // 0x10002940
void Fn10002ad0(int n, bool b); // 0x10002ad0
extern "C" void Collide_Dropb(PBBall* ball); // 0x10002b20
bool CheckAward(bool quiet, int add); // 0x10002c50
extern "C" void Collide_Orbit1(PBBall* ball); // 0x10002ea0
extern "C" void Collide_Orbit02(PBBall* ball); // 0x10003110
extern "C" void Collide_Orbit03(PBBall* ball); // 0x10003120
extern "C" void Collide_Orbit04(PBBall* ball); // 0x10003150
extern "C" void Collide_Orbit05(PBBall* ball); // 0x100031b0
extern "C" void Collide_Balltrap(PBBall* ball); // 0x100031c0
extern "C" void Collide_Ballout(PBBall* ball); // 0x10003200
extern "C" void Collide_Ballout01(PBBall* ball); // 0x10003350
extern "C" void Collide_Slingshotl(PBBall* ball); // 0x100033a0
extern "C" void Collide_Slingshotr(PBBall* ball); // 0x10003420
void PlayEvent(int ev); // 0x100034a0
void AwardJackpot(int score); // 0x10003ee0
extern "C" void Collide_Watersplash(PBBall* ball); // 0x10004230
extern "C" void Collide_Ramp1Target(PBBall* ball); // 0x10004290
extern "C" void Collide_Spline_Ball_Launch(PBBall* ball); // 0x10004330
void Fn10004350(int v, float t, bool snd); // 0x10004350
extern "C" void Collide_Ramp2(PBBall* ball); // 0x100043e0
extern "C" void Collide_Ramp2_Target(PBBall* ball); // 0x10004430
extern "C" void Collide_Ramp2_Spline(PBBall* ball); // 0x100045c0
extern "C" void Collide_Ramp3_Target(PBBall* ball); // 0x10004600
extern "C" void Collide_Ramp3_Spline(PBBall* ball); // 0x10004780
extern "C" void Collide_Ramp4_Target(PBBall* ball); // 0x100048b0
extern "C" void Collide_Ramp4_Spline(PBBall* ball); // 0x10004aa0
bool Fn10004ac0(bool quiet, int add); // 0x10004ac0
extern "C" void Collide_Ramp5Target(PBBall* ball); // 0x10004d00
extern "C" void Collide_Rollovr(PBBall* ball); // 0x10004f30
extern "C" void Collide_Kickback(PBBall* ball); // 0x10005120
extern "C" void Collide_Line01(PBBall* ball); // 0x100051b0
extern "C" void Collide_Detect_01(PBBall* ball); // 0x10005210
extern "C" void Collide_Detect_02(PBBall* ball); // 0x10005230
extern "C" void Collide_Detect_03(PBBall* ball); // 0x10005270
extern "C" void Collide_Detect_04(PBBall* ball); // 0x100052b0
extern "C" void Collide_Flipper_Right_Floor_Target(PBBall* ball); // 0x100052f0
extern "C" void Collide_Flipper_Left_Floor_Target(PBBall* ball); // 0x10005340
void Fn100055c0(float* out, unsigned int n); // 0x100055c0
extern "C" void Collide_Falcon_Wall(PBBall* ball); // 0x10005640
extern "C" void InitTable(TblApi* api, TableDesc** out); // 0x10005e80
void Fn10005fa0(); // 0x10005fa0
bool Fn10006000(); // 0x10006000
bool Fn10006110(); // 0x10006110
bool Fn10006130(); // 0x10006130
bool Fn10006140(); // 0x10006140
void Fn10006150(); // 0x10006150
void SetCur6b8(int v); // 0x10006170
void Fn10006180(); // 0x10006180
void Fn100061c0(); // 0x100061c0
bool Fn100061f0(); // 0x100061f0
void Fn10006200(); // 0x10006200
void Fn10006230(); // 0x10006230
void Fn10006250(int b); // 0x10006250
void Fn10006290(); // 0x10006290
void Fn100062f0(int a, const char* b, bool c, bool d); // 0x100062f0
void Fn10006340(int ev); // 0x10006340
bool AnyBallInZone(); // 0x100063a0
void Fn100069d0(); // 0x100069d0
void Fn10006a80(); // 0x10006a80
bool Fn10006bc0(); // 0x10006bc0
void Fn10006d00(); // 0x10006d00
void Fn10006d10(); // 0x10006d10
bool Fn10006dc0(); // 0x10006dc0
void Fn10006e00(); // 0x10006e00
void Fn10007060(); // 0x10007060
void Fn100070c0(); // 0x100070c0
void Fn10007230(); // 0x10007230
void Fn100072d0(PBBall* ball); // 0x100072d0
void Fn10007510(); // 0x10007510
extern "C" void Collide_Thr2_Targ(PBBall* ball); // 0x10007550
extern "C" void Collide_Thr2_Spline1(PBBall* ball); // 0x10007560
extern "C" void Collide_Thr2_Spline2(PBBall* ball); // 0x100075c0
void Fn10007620(); // 0x10007620
void Fn10007760(); // 0x10007760
void Fn10007800(PBBall* ball); // 0x10007800
void Fn10007980(); // 0x10007980
void Fn10007a10(); // 0x10007a10
void Fn10007a30(); // 0x10007a30
extern "C" void Collide_Thr3_Targ(PBBall* ball); // 0x10007a50
extern "C" void Collide_Thr3_Spline(PBBall* ball); // 0x10007a60
void Fn10007a80(); // 0x10007a80
void Fn10007c10(); // 0x10007c10
void Fn10007cb0(); // 0x10007cb0
void Fn10007cd0(int idx, PBBall* ball); // 0x10007cd0
extern "C" void Collide_Thr4_Targ(PBBall* ball); // 0x10007e30
extern "C" void Collide_Thr4_Spline1_Start(PBBall* ball); // 0x10007e50
extern "C" void Collide_Thr4_Spline2_Start(PBBall* ball); // 0x10007e80
extern "C" void Collide_Thr4_Spline3_Start(PBBall* ball); // 0x10007eb0
extern "C" void Collide_Thr4_Spline1_End(PBBall* ball); // 0x10007ee0
void Fn10007fb0(PBBall* ball, int a, int b, int c, int d); // 0x10007fb0
extern "C" void Collide_Thr4_Spline2_End(PBBall* ball); // 0x10008040
extern "C" void Collide_Thr4_Spline3_End(PBBall* ball); // 0x10008070
void Fn100080b0(); // 0x100080b0
void Fn10008200(); // 0x10008200
void Fn10008220(); // 0x10008220
void Fn100082e0(bool on); // 0x100082e0
void Fn10008390(PBBall* ball); // 0x10008390
void Fn10008480(); // 0x10008480
extern "C" void Collide_Thr5_Targ(PBBall* ball); // 0x100084a0
extern "C" void Collide_Thr5_Spline_Start(PBBall* ball); // 0x100084b0
extern "C" void Collide_Thr5_Spline_End(PBBall* ball); // 0x100084e0
void Fn10008600(bool force); // 0x10008600
void Fn10008760(int id); // 0x10008760
bool Fn100087d0(int type, TblHit* hit, PBBall* ball); // 0x100087d0
void Fn100088a0(); // 0x100088a0
void Fn100089a0(); // 0x100089a0
void Fn10008a00(); // 0x10008a00
void Fn10008ac0(); // 0x10008ac0
void Fn10008af0(); // 0x10008af0
bool Fn10008c80(); // 0x10008c80
void Fn10008d70(); // 0x10008d70
void Fn10008dd0(int id); // 0x10008dd0
bool Fn10008eb0(int type, TblHit* hit, PBBall* ball); // 0x10008eb0
void Fn10008f00(); // 0x10008f00
void Fn10009000(); // 0x10009000
void Fn100090d0(); // 0x100090d0
void Fn10009260(); // 0x10009260
int Fn100092c0(int* firstFree); // 0x100092c0
void Fn10009310(); // 0x10009310
void Fn100093f0(PBBall* ball); // 0x100093f0
void Fn10009600(int slot); // 0x10009600
void Fn10009680(); // 0x10009680
void Fn10009770(); // 0x10009770
bool Fn10009860(); // 0x10009860
void Fn10009950(); // 0x10009950
void Fn10009a30(); // 0x10009a30
void Fn10009ab0(bool show); // 0x10009ab0
void Fn10009b90(); // 0x10009b90
void Fn10009bd0(Vec3 v, float scale); // 0x10009bd0
void Fn10009cc0(); // 0x10009cc0
void Fn10009d00(); // 0x10009d00
void Fn10009d10(); // 0x10009d10
int Fn10009d70(); // 0x10009d70
bool Fn10009db0(int type, TblHit* hit, PBBall* ball); // 0x10009db0
bool Fn10009dd0(int type, TblHit* hit, PBBall* ball); // 0x10009dd0
void Fn10009df0(); // 0x10009df0
void Fn10009ec0(); // 0x10009ec0
void Fn10009f00(); // 0x10009f00
void Fn10009f10(); // 0x10009f10
void Fn10009fe0(); // 0x10009fe0
void Fn1000a200(PBBall* ball); // 0x1000a200
void Fn1000a350(PBBall* ball); // 0x1000a350
bool Fn1000a4b0(); // 0x1000a4b0
void Fn1000a4d0(); // 0x1000a4d0
void Fn1000a4f0(); // 0x1000a4f0
int Fn1000a500(); // 0x1000a500
void Fn1000a540(); // 0x1000a540
void Fn1000a560(); // 0x1000a560
void Fn1000a5e0(); // 0x1000a5e0
void Fn1000a740(); // 0x1000a740
void Fn1000a820(); // 0x1000a820
void Fn1000a9f0(); // 0x1000a9f0
void Fn1000aec0(int id); // 0x1000aec0
void Fn1000b330(); // 0x1000b330
// ---- Functions not decompiled yet (callbacks Ghidra missed, 0x1000b000+)
void Fn10003f70(PBBall* ball); // 0x10003f70 (part1)
void MysteryAward(); // 0x10003620
void Fn10003c40(); // 0x10003c40 (timer344 callback)
void Fn1000bdf0(); // part3
void Fn1000c5f0(); // part3
void Fn1000cef0(); // part3
bool Fn1000ba70();
void Fn1000c1a0();
void Fn1000c8f0();
void Fn1000d580();
void Fn1000b6c0();
void Fn10006a90();
void Fn10006410(int zone, bool b); // 0x10006410 TZ%d.TBA loader
bool Fn10006770(int a, char* obj); // 0x10006770 (AnimCb)
void Fn10005640();
void Fn10006810(PBBall* ball);
void Fn10002370(int mode, int sub); // 0x10002370 (cb24, table init)
void Fn100021b0(); // 0x100021b0 (cb28)
void Fn10005390();
int Fn10005660(const char* cmd, int* snd, int unused, const char** msg); // 0x10005660 (cb3c, cheat codes)
void Fn10002190(int a); // 0x10002190 (cb40)
int Fn10005650(); // 0x10005650 (cb48)
bool Fn10005e60(int type, TblHit* hit, PBBall* ball); // 0x10005e60
void Fn10005460(PBBall* ball); // 0x10005460 (cb4c)
void Fn1000bff0();
void Fn1000c5d0();
void Fn1000d2f0();
void Fn1000b4d0();
void Fn10002910();
void Fn10006bd0();
bool Fn10006e80(int type, TblHit* hit, PBBall* ball); // 0x10006e80 (passed to Fn110 as AnimCb)
void Fn1000baa0(int id);
void Fn1000c050(); // kiss tower hit
void Fn1000bd10();
void Fn1000bd70();
void Fn1000c7d0();
void Fn1000cbe0(int car);
void Fn1000ce60();
void Fn1000d370(PBBall* ball);
void Fn1000d1e0();
void Fn1000d250();

#endif
