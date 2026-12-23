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
class ScoreBoardContainer;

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
    char* (__fastcall* GetObject)(int id);                  // +0x010 (object: +0x38/+0x3c floats)
    char* (__fastcall* GetGame)();                     // +0x014
    void* pad018[(0x20 - 0x18) / 4];
    void (__fastcall* AddScore)(int points);               // +0x020
    void (__fastcall* AddBonus)(int a);                        // +0x024
    void (__fastcall* AwardExtraBall)(int msg, bool b);              // +0x028
    void* pad02c;
    void (__fastcall* AddStats)(int a, int b, int c, int d);   // +0x030
    bool (__fastcall* CanAwardExtraBall)();                     // +0x034
    void (__fastcall* ShowObject)(int lamp, int b);              // +0x038
    void (__fastcall* HideObject)(int lamp, int b);              // +0x03c
    void (__fastcall* SetPosition)(PBBall* ball, float x, float y, float z); // +0x040
    void (__fastcall* SetVelocity)(PBBall* ball, float x, float y, float z); // +0x044
    void (__fastcall* RemoveBall)(PBBall* ball);                 // +0x048
    int (__fastcall* NumBalls)();                          // +0x04c
    bool (__fastcall* HasSavedBalls)();                             // +0x050
    void (__fastcall* ClearBalls)();                             // +0x054
    void (__fastcall* SaveBall)(const float* pos, const float* col, int idx); // +0x058 light
    void (__fastcall* SetBallTimer)(PBBall* b, float f);           // +0x05c
    void (__fastcall* SetBallTimer2)(PBBall* b, float f);           // +0x060
    char* (__fastcall* GetSettings)();                       // +0x064 (returns struct, +0x144 read)
    void* pad068[(0x70 - 0x68) / 4];
    void (__fastcall* Zero)(void* p, int size);            // +0x070 (zero/reset block)
    void (__fastcall* SaveState)(void* p, int size, int key); // +0x074
    void (__fastcall* LoadState)(void* p, int size, int key);   // +0x078 (load state)
    void* pad07c;
    char* (__fastcall* GetFlipper)(int id);                // +0x080 (returns object, +0x116 char)
    char* (__fastcall* GetFlipperShape)(int id);                      // +0x084 (flipper object)
    void (__fastcall* DirtyFlipper)(int id);                       // +0x088
    void (__fastcall* PutOnWire)(PBBall* ball, int id, float a, float b); // +0x08c
    void* pad090;
    union {                                                // +0x094
        unsigned int (__fastcall* RandUnsigned)(int id);       //   part1 view (unsigned arithmetic)
        int (__fastcall* Rand)(int n);                     //   part2 view (random 0..n-1, signed)
    };
    int (__fastcall* RandomRange)(int lo, int hi, int c);       // +0x098
    void (__fastcall* SetTable)(const char* name, int b, int c); // +0x09c
    void* pad0a0;
    int (__fastcall* CreateTimer)(float secs, TimerCb cb); // +0x0a4
    union {                                                // +0x0a8 timer calling cb(arg)
        int (__fastcall* CreateTimerArg)(float secs, void (*cb)(int));
        int (__fastcall* CreateTimerArg2)(float secs, void (*cb)(int), int arg); // part1 view
    };
    int (__fastcall* TimerLeft)(int timer);                // +0x0ac
    void (__fastcall* KillTimer)(int timer);               // +0x0b0
    float (__fastcall* GetTime)();                         // +0x0b4
    int (__fastcall* StartSparkle)(int a, int b, int c, int d);    // +0x0b8
    void* pad0bc;
    void (__fastcall* KillAllSparkles)();                             // +0x0c0
    void (__fastcall* DisableServe)();                             // +0x0c4
    void (__fastcall* EnableServe)();                             // +0x0c8
    void (__fastcall* SetFlippersVisible)(bool b);                       // +0x0cc
    void* pad0d0[(0xdc - 0xd0) / 4];
    void (__fastcall* SwitchTable)(const char* name);             // +0x0dc
    void (__fastcall* LoadArt)(int a, const char* b, bool c, bool d);  // +0x0e0
    void (__fastcall* ShadeMask)(const char* fmt, int b);               // +0x0e4
    void (__fastcall* ResetScreen)();                             // +0x0e8
    void (__fastcall* ObjStartAnim)(int obj, int mode, int c, int d, int e, int f, int g,
                            AnimCb cb, int i, int j, int k, int l, int m); // +0x0ec
    void (__fastcall* ObjStartAnimSimple)(int obj, int a, int b, int c, int d); // +0x0f0
    void* pad0f4[(0xfc - 0xf4) / 4];
    void (*ObjShowLast)(int a);                                   // +0x0fc (cdecl)
    char* (__fastcall* GetAnim)(int h);                     // +0x100
    void (__fastcall* StopAnim)(int h);                       // +0x104
    void (__fastcall* ClearAnimLoops)(int h);                       // +0x108
    int (__fastcall* StartAnim)(int a, int b, int c, int d, int e, int f, int g); // +0x10c
    union {                                                // +0x110 play sound/anim on an object
        int (__fastcall* StartAnimEx)(int obj, int mode, int c, int d, int e, int f, int g,
                                AnimCb cb, int i, int j, int k, int l, int m);
        int (__fastcall* StartSoundAnim)(int snd, int a, int b, int c, int d, int e, int f,
                                    SoundCb cb, int h, int i, int j, int k, int l);
    };
    void* pad114;
    int (__fastcall* LoadAnim)(const char* name);         // +0x118
    void (__fastcall* FreeAnim)(int* snd, int a);         // +0x11c
    void (__fastcall* DrawFrame)(int a, int b, int v, int d, int e, int f, int g); // +0x120
    void (__fastcall* ReplaceAnim)(int h, int a, int b, int c);  // +0x124
    void (__fastcall* RedrawAnim)(int h);                       // +0x128
    void (__fastcall* AddDraw)(void* rect);                  // +0x12c
    void (__fastcall* PlaySound)(int a, int b, int c, int d, int e, int f); // +0x130
    void (__fastcall* StopSound)(int id);                      // +0x134
    int (__fastcall* IsSoundPlaying)(int id);                       // +0x138
    void (__fastcall* QueueMusic)(int id, int b, int c); // +0x13c
    bool (__fastcall* MusicBusy)();                            // +0x140
    void* pad144;
    void (__fastcall* SetAmbient)(int id);                      // +0x148
    void* pad14c[(0x154 - 0x14c) / 4];
    void (__fastcall* LoadSounds)(const void* p, int a);        // +0x154
    void* pad158;
    void (__fastcall* LampOff)(int a, int b);              // +0x15c
    void (__fastcall* LampOn)(int a, int b);               // +0x160
    void (__fastcall* Blink)(int lamp, int period, int dur, int d, BlinkCb cb); // +0x164
    void (__fastcall* LampStop)(int id);                      // +0x168
    bool (__fastcall* IsLampBlinking)(int id);                      // +0x16c
    void (__fastcall* SetLampFrames)(int id, int b);               // +0x170
    void (__fastcall* SetLampBank)(int id, int b);               // +0x174
    int (__fastcall* GetLampBank)(int id);                       // +0x178
    void (__fastcall* SetLampVisible)(int id, bool on);             // +0x17c
    void* pad180[(0x18c - 0x180) / 4];
    void (__fastcall* DrawLampRange)(int a, int b, int c);         // +0x18c
    void (__fastcall* StartLampAttract)(int a);                       // +0x190
    void (__fastcall* AddBonusMultiplier)();                            // +0x194
    void (__fastcall* HoldBonusMultiplier)();                            // +0x198
    bool (__fastcall* IsBonusMultiplierHeld)();                            // +0x19c
    void* pad1a0[(0x1a8 - 0x1a0) / 4];
    int (__fastcall* GetBonusMultiplier)();                             // +0x1a8
    bool (__fastcall* HasExtraBall)();                            // +0x1ac
    ScoreBoardContainer* (__fastcall* GetScoreBoard)();                        // +0x1b0
    void* pad1b4;
    void (__fastcall* SetDoubleScoring)(bool b);                      // +0x1b8
};
TBL_ASSERT_OFS(TblApi, GetBallN, 0x4);
TBL_ASSERT_OFS(TblApi, GetBall, 0xc);
TBL_ASSERT_OFS(TblApi, AddScore, 0x20);
TBL_ASSERT_OFS(TblApi, CanAwardExtraBall, 0x34);
TBL_ASSERT_OFS(TblApi, RemoveBall, 0x48);
TBL_ASSERT_OFS(TblApi, HasSavedBalls, 0x50);
TBL_ASSERT_OFS(TblApi, SaveBall, 0x58);
TBL_ASSERT_OFS(TblApi, GetSettings, 0x64);
TBL_ASSERT_OFS(TblApi, SaveState, 0x74);
TBL_ASSERT_OFS(TblApi, GetFlipper, 0x80);
TBL_ASSERT_OFS(TblApi, PutOnWire, 0x8c);
TBL_ASSERT_OFS(TblApi, RandUnsigned, 0x94);
TBL_ASSERT_OFS(TblApi, Rand, 0x94);
TBL_ASSERT_OFS(TblApi, SetTable, 0x9c);
TBL_ASSERT_OFS(TblApi, CreateTimer, 0xa4);
TBL_ASSERT_OFS(TblApi, GetTime, 0xb4);
TBL_ASSERT_OFS(TblApi, KillAllSparkles, 0xc0);
TBL_ASSERT_OFS(TblApi, EnableServe, 0xc8);
TBL_ASSERT_OFS(TblApi, ShadeMask, 0xe4);
TBL_ASSERT_OFS(TblApi, ObjStartAnimSimple, 0xf0);
TBL_ASSERT_OFS(TblApi, ObjShowLast, 0xfc);
TBL_ASSERT_OFS(TblApi, GetAnim, 0x100);
TBL_ASSERT_OFS(TblApi, StartAnim, 0x10c);
TBL_ASSERT_OFS(TblApi, StartAnimEx, 0x110);
TBL_ASSERT_OFS(TblApi, StartSoundAnim, 0x110);
TBL_ASSERT_OFS(TblApi, LoadAnim, 0x118);
TBL_ASSERT_OFS(TblApi, DrawFrame, 0x120);
TBL_ASSERT_OFS(TblApi, PlaySound, 0x130);
TBL_ASSERT_OFS(TblApi, IsSoundPlaying, 0x138);
TBL_ASSERT_OFS(TblApi, SetAmbient, 0x148);
TBL_ASSERT_OFS(TblApi, LoadSounds, 0x154);
TBL_ASSERT_OFS(TblApi, LampOff, 0x15c);
TBL_ASSERT_OFS(TblApi, Blink, 0x164);
TBL_ASSERT_OFS(TblApi, SetLampBank, 0x174);
TBL_ASSERT_OFS(TblApi, StartLampAttract, 0x190);
TBL_ASSERT_OFS(TblApi, DrawLampRange, 0x18c);
TBL_ASSERT_OFS(TblApi, Zero, 0x70);
TBL_ASSERT_OFS(TblApi, GetFlipperShape, 0x84);
TBL_ASSERT_OFS(TblApi, SetFlippersVisible, 0xcc);
TBL_ASSERT_OFS(TblApi, SetLampFrames, 0x170);
TBL_ASSERT_OFS(TblApi, GetBonusMultiplier, 0x1a8);
TBL_ASSERT_OFS(TblApi, GetScoreBoard, 0x1b0);
TBL_ASSERT_OFS(TblApi, SetDoubleScoring, 0x1b8);

// Ball / collision record passed to the Collide_* exports.
class PBBall {
public:
    union { struct { float vx, vy, vz; }; Vec3 vel; };   // +0x00 velocity
    union { struct { float px, py, pz; }; Vec3 pos; };   // +0x0c position
    char pad18[0x60 - 0x18];
    int m_state;            // +0x60 0 free, 1 on the floor, 2 riding a wire (spline)
    char pad64[0x6c - 0x64];
    int m_hitObj;           // +0x6c collision object id
    char pad70[0x74 - 0x70];
    int m_parked;           // +0x74 non-zero: ball parked / not colliding
    int m_active;           // +0x78 in play
    int m_tag;              // +0x7c table value: relaunch tag, falcon rollover number
    char pad80[0x90 - 0x80];
    char m_kicked;          // +0x90 set when a kicker fired
    char pad91[0xd0 - 0x91];
    int m_stuck;            // +0xd0 frames without a free move
    int m_wire;             // +0xd4 wire (spline) being ridden
    int m_wireSeg;          // +0xd8 current segment of it
    char paddc[0xe8 - 0xdc];
    int m_wireEnd;          // +0xe8 spline end reached (+1 / -1, 0 = mid-wire)
    int m_lastWireSeg;      // +0xec last wire segment handled
};
TBL_ASSERT_OFS(PBBall, pos, 0xc);
TBL_ASSERT_OFS(PBBall, m_state, 0x60);
TBL_ASSERT_OFS(PBBall, m_kicked, 0x90);
TBL_ASSERT_OFS(PBBall, m_lastWireSeg, 0xec);

// The game's ScoreBoardContainer (Pinball.exe RTTI; vtable 0x00466bd0), returned by TblApi::GetScoreBoard
// and kept in g_scoreBoard (0x100187c4); thiscall virtuals, names as in include/pinball/pbscore.h.
// Distinct names stand in for its overloads (SetRect/GetRect) so the slots stay in vtable order.
class ScoreBoardContainer {
public:
    virtual void Delete(); virtual void Layout(); virtual void Update(); virtual void Draw();
    virtual void Unused10(); virtual void TimerDone(); virtual void Select(); virtual void SetMode();
    virtual void SetRect(); virtual void SetRectPtr(); virtual void GetRectPtr(); virtual void GetRect();
    virtual void GetDirtyRects();
    virtual void Interrupt(int type, int s1, int s2, int s3, int s4, int anim, int text, int time, int cb, int cbArg, int flags); // +0x34
    virtual void Interrupt3T(int type, int s1, int s2, int s3, int anim, int text, int time, int flags); // +0x38
    virtual void Interrupt3();
    virtual void Interrupt2(); virtual void Interrupt1();
    virtual void Message(int type, int s1, int s2, int s3, int s4, int anim, int text, int time, int cb, int cbArg, int flags); // +0x48
    virtual void Message3T(int type, int s1, int s2, int s3, int anim, int text, int time, int flags); // +0x4c
    virtual void Message3();
    virtual void Message5(int type, int s1, int s2, int time, int flags); // +0x54
    virtual void Message4(int type, int s1, int time, int flags); // +0x58
    virtual void StopMessage(int id);               // +0x5c
    virtual void StopMode();                        // +0x60
    virtual int TotalTime(); virtual void SetPendingTime(); virtual void SetPendingText(); virtual void SetPendingLines();
    virtual void SetTimerValue(int v);              // +0x74
    virtual void SetTimerId(int timer);             // +0x78 show timer (-1 = off)
    virtual void SetTimerVisible(int on);           // +0x7c
    virtual void SetTimerFrame(int frame);          // +0x80
    virtual void HideTimer(); virtual void MoveTimer(); virtual void ResetTimer();
    virtual void SetPendingBumps(int a, int b, int c, int d); // +0x90
};

// Table descriptor returned to the game by InitTable (0x100187d0, size 0x6c).
struct TableDesc {
    int tableNum;           // +0x00 1 = main table (Tbl6A 2, Tbl6B 3); 1 enables snack messages
    int animCycle;          // +0x04 frame modulus the game uses for one table animation
    int numLights;          // +0x08 lamps (0x3b here, 1 in the sub-tables); Pinball.exe PBLight_Reset
    int numAmbients;        // +0x0c random ambient variants in <table>4.TBA (PlayAmbient)
    int reserved10;         // +0x10 not read by Pinball.exe
    int launchSound;        // +0x14 plunger launch sound (0xceb)
    int plungerSound;       // +0x18 plays while the plunger is pulled (0 here, 0xc1c in the sub-tables)
    float launchMin, launchMax; // +0x1c, +0x20 plunger launch power range (1200.0)
    void* Start;      // +0x24 TableStart
    void* NewBall;    // +0x28 TableNewBall
    void* Save;       // +0x2c SaveTableState
    void* Tilt;       // +0x30 TableTilt
    void* Update;     // +0x34 TableUpdate (per frame)
    void* End;        // +0x38 TableEnd
    void* Cheat;      // +0x3c TableCheat
    void* Sounds;     // +0x40 TableSounds
    void* FlipperKey; // +0x44 RotateLanes
    void* Query;      // +0x48 TableQuery
    void* BallStuck;  // +0x4c TableBallStuck
    int reserved50;         // +0x50 not read by Pinball.exe
    int music;              // +0x54 default table music (0xfa1)
    int maxSavedBalls;      // +0x58
    int extraBallSound;     // +0x5c
    int extraBallLamp;      // +0x60 (-1 none)
    int extraBallMusic;     // +0x64
    int revision;           // +0x68 logic revision, checked against the .PIN file
};

// BEGIN TableState (DECOMP: generated by scratchpad gen.py; edit by hand if it is gone)
// Game state of the main table: one global object at 0x10018320 (size 0x4a0).
// Comments give the offset and the absolute address of each field.
struct TableState {
    unsigned int flags;       // +0x000 (0x10018320) mode bits: 6..10 zone rides, 11 light zone ride, 12..17 modes (see Is_Mode_Running)
    unsigned int flags2;      // +0x004 (0x10018324) bits 13/14 set by awards (AFTERDARK/OXENFREE codes)
    char pad008[0x4];
    char modeStarting;        // +0x00c (0x1001832c) set while a ride / sub-table switch is starting
    char pad00d[0x3];
    int spareTimer1;          // +0x010 (0x10018330) only cleared, with the stale timers, in TableStart
    int spareTimer2;          // +0x014 (0x10018334) only cleared, as spareTimer1
    int* options;             // +0x018 (0x10018338) = GetPlayer(): settings block, read as options[ofs/4]
    char tilted;              // +0x01c (0x1001833c) set by TableDesc::Tilt: no ball save, slingshot rides or gate opening
    char pad01d[0x3];
    int ballSaveTimer;        // +0x020 (0x10018340) ball-save timer
    int timer1942;            // +0x024 (0x10018344) 30 s SetDoubleScoring(true) mode started by the 1942 code / Mystery_Award
    int ballSavesUsed;        // +0x028 (0x10018348) ball saves used
    int rideSel;              // +0x02c (0x1001834c) trap ride selector 0..4 (lamps 0x1c..0x20)
    int ramp5Count;           // +0x030 (0x10018350) award counter (ramp 5 shots)
    int orbitCount;           // +0x034 (0x10018354) orbit count (Check_Orbit_Award)
    int ballCount;            // +0x038 (0x10018358) balls started (TableNewBall calls)
    int ramp2Combo;           // +0x03c (0x1001835c) ramp2Combo..ramp5Combo: combo window timers
    int trap1Combo;           // +0x040 (0x10018360)
    int ramp3Combo;           // +0x044 (0x10018364)
    int trap2Combo;           // +0x048 (0x10018368)
    int ramp5Combo;           // +0x04c (0x1001836c)
    int jackpotTimer;         // +0x050 (0x10018370) jackpot window timer (5 s)
    int trap1Jackpots;        // +0x054 (0x10018374) trap 1 jackpots taken (raises the next one)
    int ramp5Jackpots;        // +0x058 (0x10018378) ramp 5 jackpots taken (raises the next one)
    int jackpotValue;         // +0x05c (0x1001837c) jackpot value (25000 at start; multiball jackpots pay a multiple)
    int ramp2Level;           // +0x060 (0x10018380) ramp 2 level (shots towards its multiball, LOCKRC code)
    int ramp3Level;           // +0x064 (0x10018384) ramp 3 level (LOCKLF code)
    char ramp2Done;           // +0x068 (0x10018388) ramp 2 multiball goal reached
    char ramp3Done;           // +0x069 (0x10018389) ramp 3 multiball goal reached
    char pad06a[0x2];
    int ramp2SoundLevel;      // +0x06c (0x1001838c)
    int ramp3SoundLevel;      // +0x070 (0x10018390)
    int ramp2SoundPlay;       // +0x074 (0x10018394)
    int ramp3SoundPlay;       // +0x078 (0x10018398)
    int ramp2Sound;           // +0x07c (0x1001839c) Ramp2a..c.tba handle
    int ramp3Sound;           // +0x080 (0x100183a0) Ramp3a..c.tba handle
    int lockAnim;             // +0x084 (0x100183a4) Ramp4M.tba handle (ball lock)
    int lockAnimPlay;         // +0x088 (0x100183a8)
    int lockTimer[4];         // +0x08c (0x100183ac)
    PBBall* lockBall[4];      // +0x09c (0x100183bc)
    char pad0ac[0x4];
    double ramp2EndTime;      // +0x0b0 (0x100183d0)
    int kissTowerAnim;        // +0x0b8 (0x100183d8) KissTower.tba handle
    char kissTowerTop;        // +0x0bc (0x100183dc) tower reached the top
    char pad0bd[0x3];
    int kissTowerState;       // +0x0c0 (0x100183e0) kiss tower state
    int kissTowerTouches;     // +0x0c4 (0x100183e4) hits (any)
    int kissTowerTarget;      // +0x0c8 (0x100183e8) level (-1..6)
    int kissTowerLevel;       // +0x0cc (0x100183ec)
    int kissTowerStep;        // +0x0d0 (0x100183f0)
    int kissTowerFrame;       // +0x0d4 (0x100183f4)
    int kissTowerTimer;       // +0x0d8 (0x100183f8) timer
    int kissTowerDelay;       // +0x0dc (0x100183fc)
    int bumperCarsAnim;       // +0x0e0 (0x10018400) BumperCars.tba handle
    int bumperCarsState;      // +0x0e4 (0x10018404) bumper cars state
    int carState[4];          // +0x0e8 (0x10018408)
    int carSeq[4];            // +0x0f8 (0x10018418)
    int carDelay[4];          // +0x108 (0x10018428)
    int carFrame[4];          // +0x118 (0x10018438)
    int carColor[4];          // +0x128 (0x10018448)
    int bumperCarsTimer;      // +0x138 (0x10018458) timer
    int bumperCarsCleared;    // +0x13c (0x1001845c)
    double lastCarSpeech;     // +0x140 (0x10018460) last bumper car hit sound time
    int falconAnim;           // +0x148 (0x10018468) Falcon.tba handle
    int falconStage;          // +0x14c (0x1001846c) 0 intro, 1 outro, 2 wind-up, 3 live
    int falconTimer;          // +0x150 (0x10018470)
    int falconFrame;          // +0x154 (0x10018474)
    int falconDelay;          // +0x158 (0x10018478)
    int falconRedraw;         // +0x15c (0x1001847c)
    int falconCaught[6];      // +0x160 (0x10018480)
    int falconDrain;          // +0x178 (0x10018498)
    int speedCountdown;       // +0x17c (0x1001849c)
    int speedShots;           // +0x180 (0x100184a0)
    int meterFills;           // +0x184 (0x100184a4)
    int totalMeterFills;      // +0x188 (0x100184a8)
    int meterDrainTimer;      // +0x18c (0x100184ac)
    float speedMeter;         // +0x190 (0x100184b0)
    int shownCountdown;       // +0x194 (0x100184b4) shown gauge values (Update_Gauges)
    int shownMeter;           // +0x198 (0x100184b8)
    int shownShots;           // +0x19c (0x100184bc)
    int hideSeekAnim;         // +0x1a0 (0x100184c0)
    int hideSpot;             // +0x1a4 (0x100184c4)
    int hideSpotPlay;         // +0x1a8 (0x100184c8)
    int hideValue;            // +0x1ac (0x100184cc)
    int hideFindTimer;        // +0x1b0 (0x100184d0)
    int hideSpotTimer;        // +0x1b4 (0x100184d4)
    int hideCamera;           // +0x1b8 (0x100184d8)
    char hideIntroPlaying;    // +0x1bc (0x100184dc)
    char pad1bd[0x3];
    Box hideBox;              // +0x1c0 (0x100184e0)
    int lampHuntsPlayed;      // +0x1d8 (0x100184f8)
    int lampHuntState;        // +0x1dc (0x100184fc)
    int lampHuntTimer;        // +0x1e0 (0x10018500)
    int effectsLeft;          // +0x1e4 (0x10018504)
    int effectChance;         // +0x1e8 (0x10018508)
    char lampHit[59];         // +0x1ec (0x1001850c)
    char pad227[0x1];
    int autoLampHunt;         // +0x228 (0x10018548)
    int lampHuntHold;         // +0x22c (0x1001854c)
    int lightsOutAnim;        // +0x230 (0x10018550) LightsOut.tba handle
    int lightsOutState;       // +0x234 (0x10018554)
    int lightFade[10];        // +0x238 (0x10018558)
    int lightRedraw[10];      // +0x260 (0x10018580)
    int lightFadeDelay[10];   // +0x288 (0x100185a8)
    int trapAwardCount;       // +0x2b0 (0x100185d0) trap 1 awards given
    int trap1Count;           // +0x2b4 (0x100185d4) trap 1 hits (10 light letter 3)
    char pad2b8[0x4];
    int lightsOutSpare[0x30]; // +0x2bc (0x100185dc)
    int zoneRideState;        // +0x37c (0x1001869c) zone ride state: 0 idle, 1 running, 2 done, 3 intro pending
    int zoneAnimState;        // +0x380 (0x100186a0) zone anim playing (1 on, -1 off anim, 0 none)
    int lastOrbitSensor;      // +0x384 (0x100186a4) id of the last orbit sensor hit
    int zoneAnimNum;          // +0x388 (0x100186a8) TZ<n>.TBA number of the current zone (0 none)
    int zoneRidesStarted;     // +0x38c (0x100186ac) zone rides started
    int zoneRideTimer;        // +0x390 (0x100186b0) zone ride timer
    int curZone;              // +0x394 (0x100186b4) current zone 10..14 (-1 none)
    int nextZone;             // +0x398 (0x100186b8) wanted zone 10..14
    int coasterAnim;          // +0x39c (0x100186bc) InvertedCoaster.tba handle
    int coasterPlay;          // +0x3a0 (0x100186c0) coaster anim handle
    int coasterDir;           // +0x3a4 (0x100186c4) coaster direction 1/2
    int coasterValue;         // +0x3a8 (0x100186c8) coaster hit value (50000, doubles, max 400000)
    char coasterHit;          // +0x3ac (0x100186cc) coaster hit this loop
    char pad3ad[0x3];
    int thr2LastTarg;         // +0x3b0 (0x100186d0)
    int thr2Value;            // +0x3b4 (0x100186d4)
    int thr3ResetTimer;       // +0x3b8 (0x100186d8)
    int thr3Value;            // +0x3bc (0x100186dc)
    int thr3Spoken;           // +0x3c0 (0x100186e0)
    int thr4Mult;             // +0x3c4 (0x100186e4)
    int thr4LastTarg;         // +0x3c8 (0x100186e8)
    int thr5Ambience;         // +0x3cc (0x100186ec)
    int thr5AmbiencePlay;     // +0x3d0 (0x100186f0)
    int thr5ResetTimer;       // +0x3d4 (0x100186f4)
    int thr5Value;            // +0x3d8 (0x100186f8)
    int thr5Spoken;           // +0x3dc (0x100186fc)
    char pad3e0[0x1];
    char dropbDone;           // +0x3e1 (0x10018701) bank B done: next trap 1 also gives Mystery_Award
    char ramp1Launched;       // +0x3e2 (0x10018702) set by Ramp1Target, cleared by Orbit05
    char introShown;          // +0x3e3 (0x10018703) intro shown
    int leftGate;             // +0x3e4 (0x10018704) left gate (object 10): last Anim mode used, 0 = mode 1, 1 = mode 2, -1 unknown
    int rightGate;            // +0x3e8 (0x10018708) right gate (object 11), same encoding
    char pad3ec[0x4];
    double lastOrbit;         // +0x3f0 (0x10018710) GetTime() of the last scored orbit
    int cfallAnim;            // +0x3f8 (0x10018718) CFall.tba (GOTMILK code)
    char pad3fc[0x4];
    int kissHits;             // +0x400 (0x10018720) kiss tower hits (goal: g_kissGoal)
    int bumperCarHits;        // +0x404 (0x10018724) bumper car hits
    char pad408[0x8];
    int falconHits;           // +0x410 (0x10018730) falcon hits
    int coasterHits;          // +0x414 (0x10018734) coaster hits
    int thr2Hits;             // +0x418 (0x10018738)
    int thr3Hits;             // +0x41c (0x1001873c)
    int thr4Hits;             // +0x420 (0x10018740)
    int thr5Hits;             // +0x424 (0x10018744)
    int zoneLightHits;        // +0x428 (0x10018748)
    int speedMeterHits;       // +0x42c (0x1001874c)
    int lampHuntHits;         // +0x430 (0x10018750)
    int hideSeekHits;         // +0x434 (0x10018754)
    int lightsOutHits;        // +0x438 (0x10018758)
    int ramp2Jackpots;        // +0x43c (0x1001875c)
    int ramp3Jackpots;        // +0x440 (0x10018760)
    char pad444[0x1];
    char extraBallLit;        // +0x445 (0x10018765) extra ball lit (lamp 2)
    char rideLit;             // +0x446 (0x10018766) trap ride lit
    bool zoneRideLit;         // +0x447 (0x10018767) zone ride lit
    char letters[6];          // +0x448 (0x10018768) letter lamps 9..14
    char targetLamps[15];     // +0x44e (0x1001876e) target lamps 0x17..0x25 ([5..9] = trap rides)
    char trapAwardUsed[50];   // +0x45d (0x1001877d) trap award used flags
    char dropaDown[6];        // +0x48f (0x100187af) drop bank A (lamps 3..8)
    char dropbDown[3];        // +0x495 (0x100187b5) drop bank B (ids 15..17)
    char laneLamps[8];        // +0x498 (0x100187b8) [0..3] gate lamps 0x13..0x16, [4..7] lanes 0xf..0x12
};
extern TableState g_ts;
TBL_ASSERT_OFS(TableState, flags, 0x0);
TBL_ASSERT_OFS(TableState, flags2, 0x4);
TBL_ASSERT_OFS(TableState, modeStarting, 0xc);
TBL_ASSERT_OFS(TableState, options, 0x18);
TBL_ASSERT_OFS(TableState, tilted, 0x1c);
TBL_ASSERT_OFS(TableState, ballSaveTimer, 0x20);
TBL_ASSERT_OFS(TableState, timer1942, 0x24);
TBL_ASSERT_OFS(TableState, ballSavesUsed, 0x28);
TBL_ASSERT_OFS(TableState, rideSel, 0x2c);
TBL_ASSERT_OFS(TableState, ramp5Count, 0x30);
TBL_ASSERT_OFS(TableState, orbitCount, 0x34);
TBL_ASSERT_OFS(TableState, ballCount, 0x38);
TBL_ASSERT_OFS(TableState, ramp2Combo, 0x3c);
TBL_ASSERT_OFS(TableState, trap1Combo, 0x40);
TBL_ASSERT_OFS(TableState, ramp3Combo, 0x44);
TBL_ASSERT_OFS(TableState, trap2Combo, 0x48);
TBL_ASSERT_OFS(TableState, ramp5Combo, 0x4c);
TBL_ASSERT_OFS(TableState, jackpotTimer, 0x50);
TBL_ASSERT_OFS(TableState, ramp5Jackpots, 0x58);
TBL_ASSERT_OFS(TableState, jackpotValue, 0x5c);
TBL_ASSERT_OFS(TableState, ramp2Level, 0x60);
TBL_ASSERT_OFS(TableState, ramp3Level, 0x64);
TBL_ASSERT_OFS(TableState, ramp2Done, 0x68);
TBL_ASSERT_OFS(TableState, ramp3Done, 0x69);
TBL_ASSERT_OFS(TableState, ramp2SoundLevel, 0x6c);
TBL_ASSERT_OFS(TableState, ramp3SoundLevel, 0x70);
TBL_ASSERT_OFS(TableState, ramp2SoundPlay, 0x74);
TBL_ASSERT_OFS(TableState, ramp3SoundPlay, 0x78);
TBL_ASSERT_OFS(TableState, ramp2Sound, 0x7c);
TBL_ASSERT_OFS(TableState, ramp3Sound, 0x80);
TBL_ASSERT_OFS(TableState, lockAnim, 0x84);
TBL_ASSERT_OFS(TableState, lockAnimPlay, 0x88);
TBL_ASSERT_OFS(TableState, lockTimer, 0x8c);
TBL_ASSERT_OFS(TableState, lockBall, 0x9c);
TBL_ASSERT_OFS(TableState, ramp2EndTime, 0xb0);
TBL_ASSERT_OFS(TableState, kissTowerAnim, 0xb8);
TBL_ASSERT_OFS(TableState, bumperCarsAnim, 0xe0);
TBL_ASSERT_OFS(TableState, falconAnim, 0x148);
TBL_ASSERT_OFS(TableState, speedCountdown, 0x17c);
TBL_ASSERT_OFS(TableState, speedShots, 0x180);
TBL_ASSERT_OFS(TableState, meterFills, 0x184);
TBL_ASSERT_OFS(TableState, totalMeterFills, 0x188);
TBL_ASSERT_OFS(TableState, meterDrainTimer, 0x18c);
TBL_ASSERT_OFS(TableState, speedMeter, 0x190);
TBL_ASSERT_OFS(TableState, shownCountdown, 0x194);
TBL_ASSERT_OFS(TableState, shownMeter, 0x198);
TBL_ASSERT_OFS(TableState, shownShots, 0x19c);
TBL_ASSERT_OFS(TableState, hideSeekAnim, 0x1a0);
TBL_ASSERT_OFS(TableState, hideSpot, 0x1a4);
TBL_ASSERT_OFS(TableState, hideSpotPlay, 0x1a8);
TBL_ASSERT_OFS(TableState, hideValue, 0x1ac);
TBL_ASSERT_OFS(TableState, hideFindTimer, 0x1b0);
TBL_ASSERT_OFS(TableState, hideSpotTimer, 0x1b4);
TBL_ASSERT_OFS(TableState, hideCamera, 0x1b8);
TBL_ASSERT_OFS(TableState, hideIntroPlaying, 0x1bc);
TBL_ASSERT_OFS(TableState, hideBox, 0x1c0);
TBL_ASSERT_OFS(TableState, lampHuntsPlayed, 0x1d8);
TBL_ASSERT_OFS(TableState, lampHuntState, 0x1dc);
TBL_ASSERT_OFS(TableState, lampHuntTimer, 0x1e0);
TBL_ASSERT_OFS(TableState, effectsLeft, 0x1e4);
TBL_ASSERT_OFS(TableState, effectChance, 0x1e8);
TBL_ASSERT_OFS(TableState, lampHit, 0x1ec);
TBL_ASSERT_OFS(TableState, autoLampHunt, 0x228);
TBL_ASSERT_OFS(TableState, lampHuntHold, 0x22c);
TBL_ASSERT_OFS(TableState, lightFade, 0x238);
TBL_ASSERT_OFS(TableState, lightsOutAnim, 0x230);
TBL_ASSERT_OFS(TableState, lightsOutSpare, 0x2bc);
TBL_ASSERT_OFS(TableState, trap1Count, 0x2b4);
TBL_ASSERT_OFS(TableState, kissTowerDelay, 0xdc);
TBL_ASSERT_OFS(TableState, kissHits, 0x400);
TBL_ASSERT_OFS(TableState, lastCarSpeech, 0x140);
TBL_ASSERT_OFS(TableState, falconDrain, 0x178);
TBL_ASSERT_OFS(TableState, falconHits, 0x410);
TBL_ASSERT_OFS(TableState, lightsOutHits, 0x438);
TBL_ASSERT_OFS(TableState, zoneRideState, 0x37c);
TBL_ASSERT_OFS(TableState, zoneAnimState, 0x380);
TBL_ASSERT_OFS(TableState, lastOrbitSensor, 0x384);
TBL_ASSERT_OFS(TableState, zoneAnimNum, 0x388);
TBL_ASSERT_OFS(TableState, zoneRidesStarted, 0x38c);
TBL_ASSERT_OFS(TableState, zoneRideTimer, 0x390);
TBL_ASSERT_OFS(TableState, curZone, 0x394);
TBL_ASSERT_OFS(TableState, nextZone, 0x398);
TBL_ASSERT_OFS(TableState, coasterAnim, 0x39c);
TBL_ASSERT_OFS(TableState, coasterPlay, 0x3a0);
TBL_ASSERT_OFS(TableState, coasterDir, 0x3a4);
TBL_ASSERT_OFS(TableState, coasterValue, 0x3a8);
TBL_ASSERT_OFS(TableState, coasterHit, 0x3ac);
TBL_ASSERT_OFS(TableState, thr2LastTarg, 0x3b0);
TBL_ASSERT_OFS(TableState, thr2Value, 0x3b4);
TBL_ASSERT_OFS(TableState, thr3ResetTimer, 0x3b8);
TBL_ASSERT_OFS(TableState, thr3Value, 0x3bc);
TBL_ASSERT_OFS(TableState, thr3Spoken, 0x3c0);
TBL_ASSERT_OFS(TableState, thr4Mult, 0x3c4);
TBL_ASSERT_OFS(TableState, thr4LastTarg, 0x3c8);
TBL_ASSERT_OFS(TableState, thr5Ambience, 0x3cc);
TBL_ASSERT_OFS(TableState, thr5AmbiencePlay, 0x3d0);
TBL_ASSERT_OFS(TableState, thr5ResetTimer, 0x3d4);
TBL_ASSERT_OFS(TableState, thr5Value, 0x3d8);
TBL_ASSERT_OFS(TableState, thr5Spoken, 0x3dc);
TBL_ASSERT_OFS(TableState, dropbDone, 0x3e1);
TBL_ASSERT_OFS(TableState, introShown, 0x3e3);
TBL_ASSERT_OFS(TableState, spareTimer2, 0x14);
TBL_ASSERT_OFS(TableState, ramp1Launched, 0x3e2);
TBL_ASSERT_OFS(TableState, leftGate, 0x3e4);
TBL_ASSERT_OFS(TableState, rightGate, 0x3e8);
TBL_ASSERT_OFS(TableState, lastOrbit, 0x3f0);
TBL_ASSERT_OFS(TableState, cfallAnim, 0x3f8);
TBL_ASSERT_OFS(TableState, coasterHits, 0x414);
TBL_ASSERT_OFS(TableState, thr2Hits, 0x418);
TBL_ASSERT_OFS(TableState, thr3Hits, 0x41c);
TBL_ASSERT_OFS(TableState, thr4Hits, 0x420);
TBL_ASSERT_OFS(TableState, thr5Hits, 0x424);
TBL_ASSERT_OFS(TableState, zoneLightHits, 0x428);
TBL_ASSERT_OFS(TableState, speedMeterHits, 0x42c);
TBL_ASSERT_OFS(TableState, lampHuntHits, 0x430);
TBL_ASSERT_OFS(TableState, hideSeekHits, 0x434);
TBL_ASSERT_OFS(TableState, ramp2Jackpots, 0x43c);
TBL_ASSERT_OFS(TableState, ramp3Jackpots, 0x440);
TBL_ASSERT_OFS(TableState, extraBallLit, 0x445);
TBL_ASSERT_OFS(TableState, rideLit, 0x446);
TBL_ASSERT_OFS(TableState, zoneRideLit, 0x447);
TBL_ASSERT_OFS(TableState, letters, 0x448);
TBL_ASSERT_OFS(TableState, targetLamps, 0x44e);
TBL_ASSERT_OFS(TableState, dropaDown, 0x48f);
TBL_ASSERT_OFS(TableState, trapAwardUsed, 0x45d);
TBL_ASSERT_OFS(TableState, trap1Jackpots, 0x54);
TBL_ASSERT_OFS(TableState, trapAwardCount, 0x2b0);
TBL_ASSERT_OFS(TableState, dropbDown, 0x495);
TBL_ASSERT_OFS(TableState, laneLamps, 0x498);
typedef char TableState_size[(sizeof(TableState) == 0x4a0) ? 1 : -1];
// END TableState

extern TblApi* g_api;      // 0x100187c0
extern ScoreBoardContainer* g_scoreBoard;     // 0x100187c4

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
extern char g_emptyStr[];          // 0x100187cc "" (never written): the default table variant, the empty cheat message
extern int g_lampHuntSounds[];           // 0x1001585c id list
extern int g_lampHuntLamps[];           // 0x1001583c 0-terminated lamp list
extern int g_hideSpotMsg[];           // 0x10015804 message by hide spot
extern int g_hideSeekSounds[];           // 0x10015824 id list
extern Box g_hideBox[];         // 0x10015718 [7], indexed by spot-1
extern unsigned short g_hideSnd[]; // 0x100157c0 [7], indexed by spot-1
extern Vec2 g_hideLamp[];       // 0x100157d0 [7], indexed by spot-1
extern int g_thr5Goal[];           // 0x10015644
extern char g_emptyStr[];          // 0x100187cc "" (never written): the default table variant, the empty cheat message
extern int g_lampHuntSounds[];           // 0x1001585c id list
extern int g_lampHuntLamps[];           // 0x1001583c 0-terminated lamp list
extern int g_hideSpotMsg[];           // 0x10015804 message by hide spot
extern int g_hideSeekSounds[];           // 0x10015824 id list
extern Box g_hideBox[];         // 0x10015718 [7], indexed by spot-1
extern unsigned short g_hideSnd[]; // 0x100157c0 [7], indexed by spot-1
extern Vec2 g_hideLamp[];       // 0x100157d0 [7], indexed by spot-1
extern int g_speedMeterLamps[];           // 0x100156dc 0-terminated {51,52,53,54,..}
extern int g_meterFillMsg[];           // 0x100156ec message ids by count 1..10
extern int g_noLockSlot;             // 0x1001883c
extern int g_speedMeterSounds[];           // 0x100156c4 id list {0xd47,0xd48,0}
extern int g_thr5Sounds[];           // 0x10015638 id list {0xd5d,0xd5e,0}
extern int g_ramp2Sounds[];           // 0x10015658 id list {0xe13,0}
extern int g_ramp2Lamps[];           // 0x10015660 0-terminated {51,54,0}
extern int g_ramp2Goal[];           // 0x1001566c
extern int g_ramp2SoundChance[];           // 0x10015680 {1500,500,2}
extern int g_ramp3Sounds[];           // 0x1001568c id list {0xe13,0xce4,0}
extern int g_ramp3Lamps[];           // 0x10015698 0-terminated {52,53,0}
extern int g_ramp3Goal[];           // 0x100156a4
extern int g_ramp3SoundChance[];           // 0x100156b8
extern int g_thr4Sounds[];           // 0x100155bc id list {0xd5f,0xd60,0xd61,0xd74?..}
extern int g_thr4Goal[];           // 0x100155d0
// Thr4 target tables, indexed by target id (reloc displacement has the base id folded in)
extern int g_thr4Flag[];        // 0x100154c0 + 4*id
extern int g_thr4Score[];       // 0x100154cc + 4*id
extern float g_thr4Speed[];         // 0x100154d8
extern float g_thr4Time[];         // 0x100154e4
extern int g_thr4Id[];          // 0x100154f0
extern int g_thr4Snd[];         // 0x100154fc
extern int g_thr4SndArg[];      // 0x10015508
extern int g_thr3Sounds[];           // 0x100155a0 id list {0xd62,0}
extern int g_thr3Goal[];           // 0x100155a8
extern int g_thr2Sounds[];           // 0x10015580 0-terminated id list {0xd5b,0xd5c}
extern int g_thr2Goal[];           // 0x1001558c

// ---- Functions defined in part1.cpp / part2.cpp (address order)
Vec3 ScaleTo(Vec3 v, float len); // 0x10001000
bool AllEqual(const char* p, int n, char c); // 0x100010a0
int InBox(Box* b, PBBall* ball); // 0x100010c0
bool StrEqWide(const char* a, const char* w); // 0x10001120
void SetTimer(int* timer, float secs, TimerCb cb); // 0x10001190
int Get_Bit_Depth(); // 0x100011e0
void Timer_Ball_Save(); // 0x100011f0
int Blink_Ball_Save(); // 0x10001210
void Start_Ball_Save(float secs); // 0x10001250
void End_Jackpot_Window(); // 0x100012e0
int Blink_Jackpot_Window(); // 0x10001340
void Timer_Ramp2_Combo(); // 0x10001380
void Timer_Trap1_Combo(); // 0x10001390
void Timer_Ramp3_Combo(); // 0x100013a0
void Timer_Trap2_Combo(); // 0x100013b0
void Timer_Ramp5_Combo(); // 0x100013c0
bool Is_Single_Ball(); // 0x100013d0
bool Anim_Gate(int a, char* obj); // 0x100013f0
bool Check_Extra_Ball(); // 0x10001420
bool Roll_Extra_Ball(); // 0x10001440
void Play_Hit_Speech(); // 0x10001480
void Play_Table_Music(); // 0x10001500
void Go_Tbl6A(); // 0x10001540
void Go_Tbl6B(); // 0x100015e0
void Update_Gauges(bool force); // 0x10001680
void Light_Extra_Ball(); // 0x100017f0
void Set_Lamp(int id, char on); // 0x10001840
void Update_Trap2_Lamp(); // 0x10001870
void Update_Lamps(); // 0x10001890
void Light_Letter(int i, int, bool); // 0x10001960
void Light_Target(int i); // 0x10001a10
void Cycle_Ride(int d); // 0x10001ab0
void Next_Zone(); // 0x10001af0
void Reset_Dropa_Lamps(); // 0x10001b50
void Set_Zone_Ride(int m); // 0x10001b90
void Start_Effects(); // 0x10001ce0
void Init_Table_Reset(const char* name); // 0x10001d30
void Init_Table_Objects(const char* name); // 0x10001da0
void Init_Table_Variant(const char* name); // 0x10001ea0
void Update_Gates(int which); // 0x10001ed0
void TableTilt(); // 0x10002050
void TableUpdate(); // 0x10002060
void SaveTableState(); // 0x100020c0
void RotateLanes(int d); // 0x100020f0
extern "C" void Collide_Dropa(PBBall* ball); // 0x10002940
void Add_Bonus_X(int n, bool b); // 0x10002ad0
extern "C" void Collide_Dropb(PBBall* ball); // 0x10002b20
bool Check_Orbit_Award(bool quiet, int add); // 0x10002c50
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
void Message_Event(int ev); // 0x100034a0
void Award_Jackpot(int score); // 0x10003ee0
extern "C" void Collide_Watersplash(PBBall* ball); // 0x10004230
extern "C" void Collide_Ramp1Target(PBBall* ball); // 0x10004290
extern "C" void Collide_Spline_Ball_Launch(PBBall* ball); // 0x10004330
void Launch_Ball(int v, float t, bool snd); // 0x10004350
extern "C" void Collide_Ramp2(PBBall* ball); // 0x100043e0
extern "C" void Collide_Ramp2_Target(PBBall* ball); // 0x10004430
extern "C" void Collide_Ramp2_Spline(PBBall* ball); // 0x100045c0
extern "C" void Collide_Ramp3_Target(PBBall* ball); // 0x10004600
extern "C" void Collide_Ramp3_Spline(PBBall* ball); // 0x10004780
extern "C" void Collide_Ramp4_Target(PBBall* ball); // 0x100048b0
extern "C" void Collide_Ramp4_Spline(PBBall* ball); // 0x10004aa0
bool Check_Ramp5_Award(bool quiet, int add); // 0x10004ac0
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
void Nudge_Ball(float* out, unsigned int n); // 0x100055c0
extern "C" void Collide_Falcon_Wall(PBBall* ball); // 0x10005640
extern "C" void InitTable(TblApi* api, TableDesc** out); // 0x10005e80
void End_Modes(); // 0x10005fa0
bool Is_Mode_Running(); // 0x10006000
bool Is_Ride_Ready(); // 0x10006110
bool Is_Zone_Ride_Lit(); // 0x10006130
bool Is_Zone_Ride_Done(); // 0x10006140
void Reset_Zone_Ride(); // 0x10006150
void Set_Next_Zone(int v); // 0x10006170
void End_Zone_Ride(); // 0x10006180
void Unlight_Zone_Ride(); // 0x100061c0
bool Is_Ramp2_Multiball(); // 0x100061f0
void Open_Zone_Ride(); // 0x10006200
void Close_Zone_Ride(); // 0x10006230
void Set_Zone_Flippers(int b); // 0x10006250
void Zone_Ride_Time_Up(); // 0x10006290
void Set_Zone_Overlay(int a, const char* b, bool c, bool d); // 0x100062f0
void Event_Zone_Intro(int ev); // 0x10006340
bool Any_Ball_In_Zone(); // 0x100063a0
void Start_Zone_Ride(); // 0x100069d0
void Stop_Zone_Ride(); // 0x10006a80
bool Can_Start_Mode(); // 0x10006bc0
void Timer_Zone_Ride(); // 0x10006d00
void End_Coaster(); // 0x10006d10
bool Is_Ramp2_Cooled(); // 0x10006dc0
void Run_Coaster(); // 0x10006e00
void Update_Coaster(); // 0x10007060
void Start_Thr2(); // 0x100070c0
void End_Thr2(); // 0x10007230
void Hit_Thr2_Targ(PBBall* ball); // 0x100072d0
void Update_Thr2(); // 0x10007510
extern "C" void Collide_Thr2_Targ(PBBall* ball); // 0x10007550
extern "C" void Collide_Thr2_Spline1(PBBall* ball); // 0x10007560
extern "C" void Collide_Thr2_Spline2(PBBall* ball); // 0x100075c0
void Start_Thr3(); // 0x10007620
void End_Thr3(); // 0x10007760
void Hit_Thr3_Targ(PBBall* ball); // 0x10007800
void Pass_Thr3_Spline(); // 0x10007980
void Timer_Thr3_Value(); // 0x10007a10
void Update_Thr3(); // 0x10007a30
extern "C" void Collide_Thr3_Targ(PBBall* ball); // 0x10007a50
extern "C" void Collide_Thr3_Spline(PBBall* ball); // 0x10007a60
void Start_Thr4(); // 0x10007a80
void End_Thr4(); // 0x10007c10
void Update_Thr4(); // 0x10007cb0
void Hit_Thr4_Targ(int idx, PBBall* ball); // 0x10007cd0
extern "C" void Collide_Thr4_Targ(PBBall* ball); // 0x10007e30
extern "C" void Collide_Thr4_Spline1_Start(PBBall* ball); // 0x10007e50
extern "C" void Collide_Thr4_Spline2_Start(PBBall* ball); // 0x10007e80
extern "C" void Collide_Thr4_Spline3_Start(PBBall* ball); // 0x10007eb0
extern "C" void Collide_Thr4_Spline1_End(PBBall* ball); // 0x10007ee0
void Kick_Ball(PBBall* ball, int a, int b, int c, int d); // 0x10007fb0
extern "C" void Collide_Thr4_Spline2_End(PBBall* ball); // 0x10008040
extern "C" void Collide_Thr4_Spline3_End(PBBall* ball); // 0x10008070
void Start_Thr5(); // 0x100080b0
void Timer_Thr5_Value(); // 0x10008200
void End_Thr5(); // 0x10008220
void Play_Thr5_Ambience(bool on); // 0x100082e0
void Hit_Thr5_Targ(PBBall* ball); // 0x10008390
void Update_Thr5(); // 0x10008480
extern "C" void Collide_Thr5_Targ(PBBall* ball); // 0x100084a0
extern "C" void Collide_Thr5_Spline_Start(PBBall* ball); // 0x100084b0
extern "C" void Collide_Thr5_Spline_End(PBBall* ball); // 0x100084e0
void Load_Ramp_Sounds(bool force); // 0x10008600
void Build_Jackpot(int id); // 0x10008760
bool Sound_Ramp2(int type, TblHit* hit, PBBall* ball); // 0x100087d0
void Start_Ramp2_Multiball(); // 0x100088a0
void Start_Multiball_Save(); // 0x100089a0
void End_Ramp2_Multiball(); // 0x10008a00
void Check_Multiballs_Done(); // 0x10008ac0
void Update_Ramp2(); // 0x10008af0
bool Can_Start_Multiball(); // 0x10008c80
void Advance_Ramp2(); // 0x10008d70
void Ramp2_Jackpot(int id); // 0x10008dd0
bool Sound_Ramp3(int type, TblHit* hit, PBBall* ball); // 0x10008eb0
void Start_Ramp3_Multiball(); // 0x10008f00
void End_Ramp3_Multiball(); // 0x10009000
void Update_Ramp3(); // 0x100090d0
void Advance_Ramp3(); // 0x10009260
int Count_Locks(int* firstFree); // 0x100092c0
void Ramp3_Jackpot(); // 0x10009310
void Lock_Ball(PBBall* ball); // 0x100093f0
void Timer_Release_Lock(int slot); // 0x10009600
void Start_Speed_Meter(); // 0x10009680
void End_Speed_Meter(); // 0x10009770
bool Can_Start_Speed_Meter(); // 0x10009860
void Update_Speed_Meter(); // 0x10009950
void Complete_Speed_Meter(); // 0x10009a30
void Add_Meter_Fill(bool show); // 0x10009ab0
void Update_Fill_Lamps(); // 0x10009b90
void Add_Speed(Vec3 v, float scale); // 0x10009bd0
void Start_Meter_Drain(); // 0x10009cc0
void Timer_Meter_Drain(); // 0x10009d00
void Show_Hide_Seek(); // 0x10009d10
int Blink_Hide_Seek(); // 0x10009d70
bool Sound_Hide_Seek_Intro(int type, TblHit* hit, PBBall* ball); // 0x10009db0
bool Sound_Hide_Spot(int type, TblHit* hit, PBBall* ball); // 0x10009dd0
void Start_Hide_Seek(); // 0x10009df0
void Timer_Hide_Find(); // 0x10009ec0
void Timer_Hide_Spot(); // 0x10009f00
void End_Hide_Seek(); // 0x10009f10
void Update_Hide_Seek(); // 0x10009fe0
void Find_Hide_Spot(PBBall* ball); // 0x1000a200
void Hit_Hide_Seek_Trap(PBBall* ball); // 0x1000a350
bool Can_Award_Mode(); // 0x1000a4b0
void Timer_Lamp_Hunt(); // 0x1000a4d0
void Timer_Lamp_Hunt_Effects(); // 0x1000a4f0
int Blink_Lamp_Hunt(); // 0x1000a500
void Hold_Balls(); // 0x1000a540
void Park_Balls(); // 0x1000a560
void Start_Lamp_Hunt(); // 0x1000a5e0
void End_Lamp_Hunt(); // 0x1000a740
void Update_Lamp_Hunt(); // 0x1000a820
void Play_Random_Effect(); // 0x1000a9f0
void Hit_Lamp(int id); // 0x1000aec0
void Show_Lights_Out(); // 0x1000b330
// ---- Functions not decompiled yet (callbacks Ghidra missed, 0x1000b000+)
void Start_Ride(PBBall* ball); // 0x10003f70 (part1)
void Mystery_Award(); // 0x10003620
void Timer_1942(); // 0x10003c40 (timer1942 callback)
void Start_Kissing_Tower(); // part3
void Start_Bumper_Cars(); // part3
void Start_Falcon(); // part3
bool Lights_Out_Holds_Zone();
void Update_Kissing_Tower();
void Update_Bumper_Cars();
void Update_Falcon();
void Update_Lights_Out();
void Update_Zones();
void Select_Zone(int zone, bool b); // 0x10006410 TZ%d.TBA loader
bool Anim_Zone(int a, char* obj); // 0x10006770 (AnimCb)
void Update_Unused();
void Intro_Zone_Ride(PBBall* ball);
void TableStart(int mode, int sub); // 0x10002370 (TableDesc::Start, table init)
void TableNewBall(); // 0x100021b0 (TableDesc::NewBall)
void TableEnd();
int TableCheat(const char* cmd, int* snd, int unused, const char** msg); // 0x10005660 (TableDesc::Cheat, cheat codes)
void TableSounds(int a); // 0x10002190 (TableDesc::Sounds)
int TableQuery(); // 0x10005650 (TableDesc::Query)
bool Sound_CFall(int type, TblHit* hit, PBBall* ball); // 0x10005e60
void TableBallStuck(PBBall* ball); // 0x10005460 (TableDesc::BallStuck)
void Drop_Kissing_Tower();
void Stop_Bumper_Cars();
void Stop_Falcon();
void End_Lights_Out();
void Event_Jackpot();
void Start_Coaster();
bool Anim_Coaster(int type, TblHit* hit, PBBall* ball); // 0x10006e80 (passed to StartAnimEx as AnimCb)
void Hit_Lights_Out_Lamp(int id);
void Hit_Kissing_Tower(); // kiss tower hit
void Start_Kiss_Timer();
void Timer_Kissing_Tower();
void Timer_Bumper_Cars();
void Hit_Bumper_Car(int car);
void Update_Bumper_Car_Lamps();
void Hit_Falcon_Target(PBBall* ball);
void Start_Falcon_Timer();
void Timer_Falcon();

#endif
