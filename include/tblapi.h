// Interface the table DLLs use to call back into Pinball.exe (reconstructed).
// The game hands InitTable() a pointer to a table of function pointers (TblApi); almost every
// entry is __fastcall (first two int args in ecx/edx, floats always on the stack).
// Slot names are "f<offset>" until the purpose is known.
#ifndef TBLAPI_H
#define TBLAPI_H

#include <math.h>

struct Vec3 {
    float x, y, z;
    Vec3() {}
    Vec3(float ax, float ay, float az) : x(ax), y(ay), z(az) {}
};
struct Box3 {
    Vec3 lo, hi;
};
inline float Length(Vec3 v) { return (float)sqrt(v.x * v.x + v.y * v.y + v.z * v.z); }
inline Vec3 operator-(Vec3 a, Vec3 b) { Vec3 r; r.x = a.x - b.x; r.y = a.y - b.y; r.z = a.z - b.z; return r; }
inline Vec3 operator+(Vec3 a, Vec3 b) { Vec3 r; r.x = a.x + b.x; r.y = a.y + b.y; r.z = a.z + b.z; return r; }
inline Vec3 operator*(Vec3 a, float s) { Vec3 r; r.x = a.x * s; r.y = a.y * s; r.z = a.z * s; return r; }

// Ball as seen by the table DLL (owned by Pinball.exe).
class __single_inheritance PBBall;
class PBBall {
public:
    Vec3 vel;            // +0x00

    Vec3 pos;            // +0x0c
    char pad18[0x6c - 0x18];
    int hitObj;          // +0x6c object id of the last collision
    char pad70[0x78 - 0x70];
    int active;          // +0x78
    char pad7c[0xac - 0x7c];
    int scrX, scrY;      // +0xac screen bounding box
    int scrW, scrH;      // +0xb4
};
typedef void (PBBall::*BallFn3f)(float, float, float);

// Game state block returned by TblApi::f14.
struct TblGame {
    char pad00[0x28];
    char flag28;         // +0x28
    char pad29[0x58 - 0x29];
    char cheatsOn;       // +0x58
};

// Per-table options returned by TblApi::GetOptions (0x64).
struct TblOptions {
    char pad00[0x3c];
    int lockLimit;       // +0x3c
    int timeScale;       // +0x40
    char pad44[0x54 - 0x44];
    int difficulty;      // +0x54 (0..4)
    char pad58[0x144 - 0x58];
    int table;           // +0x144
    char pad148[0x14c - 0x148];
    int level;           // +0x14c
};

struct TblPair { int a, b; };

// Display/sound object returned by TblApi::GetDisplay (0x1b0); C++ object, thiscall virtuals.
class TblDisplay {
public:
    virtual void v00(); virtual void v04(); virtual void v08(); virtual void v0c();
    virtual void v10(); virtual void v14(); virtual void v18(); virtual void v1c();
    virtual void v20(); virtual void v24(); virtual void v28(); virtual void v2c();
    virtual void v30(); virtual void v34();
    virtual void v38(int, int, int, int, int, int, int, int);
    virtual void v3c(); virtual void v40();
    virtual void v44(int, int, int, int);
    virtual void v48(int, int, int, int, int, int, int, int, int, int, int);
    virtual void v4c(int, int, int, int, int, int, int, int);
    virtual void v50();
    virtual void v54(int, int, int, int, int);
    virtual void v58(int, int, int, int);
    virtual void v5c(int);
    virtual void v60();
    virtual void v64(); virtual void v68(); virtual void v6c(); virtual void v70();
    virtual void v74();
    virtual void v78(int);
    virtual void v7c(int);
    virtual void v80(int);
    virtual void v84(); virtual void v88();
    virtual void v8c();
};

typedef void (__cdecl *TblTimerFn)(int);
typedef void (__cdecl *TblVoidFn)();
// Animation/sequence record passed to sequence callbacks.
struct TblAnim {
    int pad00[2];
    int id;          // +0x08
    int pad0c[3];
    int frame;       // +0x18
    int nframes;     // +0x1c
    int pad20[5];
    int obj;         // +0x34
};

// Player input block returned by TblApi::GetInput (0x80).
struct TblInput {
    char pad00[0xfc];
    unsigned char button;   // +0xfc
};
typedef char (__cdecl *TblHitFn)(int, TblAnim*);

// A few entries return a struct and are called thiscall-style with the object id in ecx;
// modelled as pointer-to-member on a dummy class (use TBL_OBJ(id)).
class __single_inheritance TblObjRef;
class TblObjRef {};
typedef Vec3 (TblObjRef::*TblObjPosFn)();
#define TBL_OBJ(id) ((TblObjRef*)(id))

struct TblApi {
    void* f00;
    PBBall* (__fastcall *GetBall)(int i);                                   // +0x04
    void* f08;
    PBBall* (__fastcall *GetPlungerBall)();                                  // +0x0c
    void* f10;
    TblGame* (__fastcall *GetGame)();                                        // +0x14
    void* f18;
    TblObjPosFn GetObjectPos;                                                // +0x1c
    void (__fastcall *AddScore)(int pts);                                    // +0x20
    void* f24;
    void (__fastcall *f28)(int, char);                                       // +0x28
    void* f2c;
    void* f30;
    void* f34;
    void (__fastcall *ShowObject)(int obj, int);                             // +0x38
    void (__fastcall *HideObject)(int obj, int);                             // +0x3c
    void (__fastcall *SetBallPos)(PBBall* b, float x, float y, float z);    // +0x40
    void (__fastcall *SetBallVel)(PBBall* b, float x, float y, float z);    // +0x44
    void* f48[(0x5c - 0x48) / 4];
    void (__fastcall *f5c)(PBBall* b, float);                                // +0x5c
    void (__fastcall *f60)(PBBall* b, float);                                // +0x60
    TblOptions* (__fastcall *GetOptions)();                                  // +0x64
    void* f68;
    void* f6c;
    void (__fastcall *f70)(void* p, int size);                               // +0x70
    void* f74;
    void* f78;
    TblPair* (__fastcall *f7c)();                                            // +0x7c
    TblInput* (__fastcall *GetInput)(int player);                            // +0x80
    void* f84[(0x8c - 0x84) / 4];
    void (__fastcall *f8c)(void* obj, int, float, float);                    // +0x8c
    void* f90;
    unsigned int (__fastcall *Random)(int n);                                // +0x94
    void* f98;
    void (__fastcall *f9c)(const char* s, int, int);                         // +0x9c
    void* fa0;
    int (__fastcall *SetTimer)(float secs, TblVoidFn fn);                    // +0xa4
    int (__fastcall *SetTimerArg)(float secs, TblTimerFn fn, int arg);       // +0xa8
    int (__fastcall *TimerLeft)(int h);                                      // +0xac
    void (__fastcall *KillTimer)(int h);                                     // +0xb0
    float (__fastcall *GetTime)();                                           // +0xb4
    void (__fastcall *fb8)(int, int, int, int);                              // +0xb8
    void* fbc;
    void (__fastcall *fc0)();                                                // +0xc0
    void (__fastcall *fc4)();                                                // +0xc4
    void (__fastcall *fc8)();                                                // +0xc8
    void (__fastcall *fcc)(char);                                            // +0xcc
    void* fd0[(0xd8 - 0xd0) / 4];
    void (__fastcall *fd8)(int, void*);                                      // +0xd8
    void* fdc[(0xec - 0xdc) / 4];
    void (__fastcall *fec)(int obj, int, int, int, int, int, int, TblHitFn fn,
                           int, int, int, int, int);                         // +0xec
    void* ff0;
    void (__fastcall *ff4)(int obj);                                         // +0xf4
    void* ff8;
    void (__cdecl *ffc)(int obj);                                            // +0xfc
    void* f100;
    void (__fastcall *StopAnim)(int h);                                      // +0x104
    void* f108;
    void (__fastcall *f10c)(int, int, int, int, int, int, int);              // +0x10c
    int (__fastcall *Animate)(int, int, int, int, int, int, int, TblHitFn fn,
                              int, int, int, int, int);                      // +0x110
    void* f114[(0x120 - 0x114) / 4];
    void (__fastcall *f120)(int, int, int, int, int, int, int);              // +0x120
    void* f124[(0x130 - 0x124) / 4];
    void (__fastcall *PlaySound)(int id, int, int, int, int, int);           // +0x130
    void (__fastcall *f134)(int id);                                         // +0x134
    int (__fastcall *f138)(int id);                                          // +0x138
    void (__fastcall *f13c)(int, int, int);                                  // +0x13c
    char (__fastcall *f140)();                                               // +0x140
    void* f144[(0x154 - 0x144) / 4];
    void (__fastcall *f154)(const int* list, int);                           // +0x154
    void* f158[(0x164 - 0x158) / 4];
    void (__fastcall *f164)(int, int, int, int, int (__cdecl *fn)());        // +0x164
    void (__fastcall *f168)(int);                                            // +0x168
    void* f16c[(0x1b0 - 0x16c) / 4];
    TblDisplay* (__fastcall *GetDisplay)();                                  // +0x1b0
    void* f1b4[(0x1bc - 0x1b4) / 4];
    void (__fastcall *f1bc)(int);                                            // +0x1bc
};

// Table descriptor the DLL hands back from InitTable (0x6c bytes).
struct TblDesc {
    int f00, f04, f08, f0c, f10;
    int f14, f18;                       // sound ids
    float f1c, f20;
    TblVoidFn Start;                    // +0x24
    TblVoidFn f28;                      // +0x28
    TblVoidFn f2c;                      // +0x2c
    TblVoidFn Tilt;                     // +0x30
    TblVoidFn Update;                   // +0x34 per frame
    TblVoidFn End;                      // +0x38
    int (__cdecl *Cheat)(const char* s, int, int, char** msg);  // +0x3c
    TblTimerFn Sounds;                  // +0x40
    void* f44;
    int (__cdecl *Query)();             // +0x48
    void* f4c;
    void* f50;
    int f54, f58, f5c, f60, f64, f68;
};

// Old names used by the first match.
typedef TblApi TblBallApi;

extern TblApi* g_api;

#endif
