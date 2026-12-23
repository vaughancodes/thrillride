// Interface the table DLLs use to call back into Pinball.exe (reconstructed).
// The game hands InitTable() a pointer to a table of function pointers (TblApi); almost every
// entry is __fastcall (first two int args in ecx/edx, floats always on the stack).
// Slot names follow the Pinball.exe functions in g_tableApi (0x004673d0).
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

// Game state block returned by TblApi::GetGame (+0x14).
struct TblGame {
    char pad00[0x28];
    char flag28;         // +0x28
    char pad29[0x58 - 0x29];
    char cheatsOn;       // +0x58
};

// Per-table options returned by TblApi::GetSettings (0x64).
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

// Display/sound object returned by TblApi::GetScoreBoard (0x1b0); C++ object, thiscall virtuals.
class TblDisplay {                      // = ScoreBoardContainer (pinball/pbscore.h), same slot names
public:
    virtual void Destroy(); virtual void Layout(); virtual void Update(); virtual void Draw();
    virtual void Unused10(); virtual void TimerDone(); virtual void Select(); virtual void SetMode();
    virtual void SetRect(); virtual void SetRectFrom(); virtual void GetRect(); virtual void GetRectInto();
    virtual void GetDirtyRects(); virtual void Interrupt();
    virtual void Interrupt3T(int, int, int, int, int, int, int, int);
    virtual void Interrupt3(); virtual void Interrupt2();
    virtual void Interrupt1(int, int, int, int);
    virtual void Message(int, int, int, int, int, int, int, int, int, int, int);
    virtual void Message3T(int, int, int, int, int, int, int, int);
    virtual void Message3();
    virtual void Message5(int, int, int, int, int);
    virtual void Message4(int, int, int, int);
    virtual void StopMessage(int);
    virtual void StopMode();
    virtual void TotalTime(); virtual void SetPendingTime(); virtual void SetPendingText(); virtual void SetPendingLines();
    virtual void SetTimerValue();
    virtual void SetTimerId(int);
    virtual void SetTimerVisible(int);
    virtual void SetTimerFrame(int);
    virtual void HideTimer(); virtual void MoveTimer();
    virtual void ResetTimer();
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

// Player input block returned by TblApi::GetFlipper (0x80).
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
    void* GetCurBall;
    PBBall* (__fastcall *GetBall)(int i);                                   // +0x04
    void* SetCurBall;
    PBBall* (__fastcall *GetPlungerBall)();                                  // +0x0c
    void* GetObject;
    TblGame* (__fastcall *GetGame)();                                        // +0x14
    void* GetObjectRect;
    TblObjPosFn GetObjectPos;                                                // +0x1c
    void (__fastcall *AddScore)(int pts);                                    // +0x20
    void* AddBonus;
    void (__fastcall *AwardExtraBall)(int, char);                                       // +0x28
    void* AwardContinue;
    void* AddStats;
    void* CanAwardExtraBall;
    void (__fastcall *ShowObject)(int obj, int);                             // +0x38
    void (__fastcall *HideObject)(int obj, int);                             // +0x3c
    void (__fastcall *SetPosition)(PBBall* b, float x, float y, float z);    // +0x40
    void (__fastcall *SetVelocity)(PBBall* b, float x, float y, float z);    // +0x44
    void* pad48[(0x5c - 0x48) / 4];
    void (__fastcall *SetBallTimer)(PBBall* b, float);                                // +0x5c
    void (__fastcall *SetBallTimer2)(PBBall* b, float);                                // +0x60
    TblOptions* (__fastcall *GetSettings)();                                  // +0x64
    void* Sprintf;                                                           // +0x68 (CRT sprintf)
    void* DrawLight;                                                         // +0x6c
    void (__fastcall *Zero)(void* p, int size);                               // +0x70
    void* SaveState;
    void* LoadState;
    TblPair* (__fastcall *GetCurPlayer)();                                            // +0x7c
    TblInput* (__fastcall *GetFlipper)(int player);                            // +0x80
    void* pad84[(0x8c - 0x84) / 4];
    void (__fastcall *PutOnWire)(void* obj, int, float, float);                    // +0x8c
    void* Assert;
    unsigned int (__fastcall *RandUnsigned)(int n);                                // +0x94
    void* RandomRange;
    void (__fastcall *SetTable)(const char* s, int, int);                         // +0x9c
    void* unusedA0;                                                          // +0xa0 (empty stub)
    int (__fastcall *SetTimer)(float secs, TblVoidFn fn);                    // +0xa4
    int (__fastcall *SetTimerArg)(float secs, TblTimerFn fn, int arg);       // +0xa8
    int (__fastcall *TimerLeft)(int h);                                      // +0xac
    void (__fastcall *KillTimer)(int h);                                     // +0xb0
    float (__fastcall *GetTime)();                                           // +0xb4
    void (__fastcall *StartSparkle)(int, int, int, int);                              // +0xb8
    void* KillSparkle;
    void (__fastcall *KillAllSparkles)();                                                // +0xc0
    void (__fastcall *DisableServe)();                                                // +0xc4
    void (__fastcall *EnableServe)();                                                // +0xc8
    void (__fastcall *SetFlippersVisible)(char);                                            // +0xcc
    void* padd0[(0xd8 - 0xd0) / 4];
    void (__fastcall *RaftEvent)(int, void*);                                      // +0xd8
    void* paddc[(0xec - 0xdc) / 4];
    void (__fastcall *ObjStartAnim)(int obj, int, int, int, int, int, int, TblHitFn fn,
                           int, int, int, int, int);                         // +0xec
    void* ObjStartAnimSimple;
    void (__fastcall *ObjStopAnim)(int obj);                                         // +0xf4
    void* ObjSetSequence;
    void (__cdecl *ObjShowLast)(int obj);                                            // +0xfc
    void* GetAnim;
    void (__fastcall *StopAnim)(int h);                                      // +0x104
    void* ClearAnimLoops;
    void (__fastcall *StartAnim)(int, int, int, int, int, int, int);              // +0x10c
    int (__fastcall *StartAnimEx)(int, int, int, int, int, int, int, TblHitFn fn,
                              int, int, int, int, int);                      // +0x110
    void* pad114[(0x120 - 0x114) / 4];
    void (__fastcall *DrawFrame)(int, int, int, int, int, int, int);              // +0x120
    void* pad124[(0x130 - 0x124) / 4];
    void (__fastcall *PlaySound)(int id, int, int, int, int, int);           // +0x130
    void (__fastcall *StopSound)(int id);                                         // +0x134
    int (__fastcall *IsSoundPlaying)(int id);                                          // +0x138
    void (__fastcall *QueueMusic)(int, int, int);                                  // +0x13c
    char (__fastcall *MusicBusy)();                                               // +0x140
    void* pad144[(0x154 - 0x144) / 4];
    void (__fastcall *LoadSounds)(const int* list, int);                           // +0x154
    void* pad158[(0x164 - 0x158) / 4];
    void (__fastcall *Blink)(int, int, int, int, int (__cdecl *fn)());        // +0x164
    void (__fastcall *LampStop)(int);                                            // +0x168
    void* pad16c[(0x1b0 - 0x16c) / 4];
    TblDisplay* (__fastcall *GetScoreBoard)();                                  // +0x1b0
    void* pad1b4[(0x1bc - 0x1b4) / 4];
    void (__fastcall *ShowPaused)(int);                                            // +0x1bc
};

// Table descriptor the DLL hands back from InitTable (0x6c bytes).
struct TblDesc {                        // = TableDesc (include/pinball/pbtabledesc.h, the exe's view)
    int tableNum;                       // +0x00 1 main table, 2 Tbl6A, 3 Tbl6B
    int animCycle;                      // +0x04
    int numLights;                      // +0x08
    int numAmbients;                    // +0x0c
    int reserved10;                     // +0x10 not read by Pinball.exe
    int launchSound;                    // +0x14
    int plungerSound;                   // +0x18
    float launchMin, launchMax;         // +0x1c, +0x20
    TblVoidFn Start;                    // +0x24
    TblVoidFn NewBall;                  // +0x28
    TblVoidFn Save;                     // +0x2c
    TblVoidFn Tilt;                     // +0x30
    TblVoidFn Update;                   // +0x34 per frame
    TblVoidFn End;                      // +0x38
    int (__cdecl *Cheat)(const char* s, int, int, char** msg);  // +0x3c
    TblTimerFn Sounds;                  // +0x40
    void* FlipperKey;                   // +0x44
    int (__cdecl *Query)();             // +0x48
    void* BallStuck;                    // +0x4c
    void* reserved50;                   // +0x50 not read by Pinball.exe
    int music;                          // +0x54
    int maxSavedBalls;                  // +0x58
    int extraBallSound;                 // +0x5c
    int extraBallLamp;                  // +0x60
    int extraBallMusic;                 // +0x64
    int revision;                       // +0x68
};

// Old names used by the first match.
typedef TblApi TblBallApi;

extern TblApi* g_api;

#endif
