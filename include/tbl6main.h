// Tbl6Main.dll (main table): shared declarations for src/tbl6main/part1.cpp and part2.cpp.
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

// The game's ScoreBoardContainer (Pinball.exe RTTI), returned by TblApi::GetScoreBoard
// and kept in g_scoreBoard; thiscall virtuals, names as in include/pinball/pbscore.h.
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

// Table descriptor returned to the game by InitTable (g_desc, size 0x6c).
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

// BEGIN TableState
// Comments give the offset and the absolute address of each field.
struct TableState {
    unsigned int flags;       // +0x000 mode bits: 6..10 zone rides, 11 light zone ride, 12..17 modes (see Is_Mode_Running)
    unsigned int flags2;      // +0x004 bits 13/14 set by awards (AFTERDARK/OXENFREE codes)
    char pad008[0x4];
    char modeStarting;        // +0x00c set while a ride / sub-table switch is starting
    char pad00d[0x3];
    int spareTimer1;          // +0x010 only cleared, with the stale timers, in TableStart
    int spareTimer2;          // +0x014 only cleared, as spareTimer1
    int* options;             // +0x018 = GetPlayer: settings block, read as options[ofs/4]
    char tilted;              // +0x01c set by TableDesc::Tilt: no ball save, slingshot rides or gate opening
    char pad01d[0x3];
    int ballSaveTimer;        // +0x020 ball-save timer
    int timer1942;            // +0x024 30 s SetDoubleScoring(true) mode started by the 1942 code / Mystery_Award
    int ballSavesUsed;        // +0x028 ball saves used
    int rideSel;              // +0x02c trap ride selector 0..4 (lamps 0x1c..0x20)
    int ramp5Count;           // +0x030 award counter (ramp 5 shots)
    int orbitCount;           // +0x034 orbit count (Check_Orbit_Award)
    int ballCount;            // +0x038 balls started (TableNewBall calls)
    int ramp2Combo;           // +0x03c ramp2Combo..ramp5Combo: combo window timers
    int trap1Combo;           // +0x040
    int ramp3Combo;           // +0x044
    int trap2Combo;           // +0x048
    int ramp5Combo;           // +0x04c
    int jackpotTimer;         // +0x050 jackpot window timer (5 s)
    int trap1Jackpots;        // +0x054 trap 1 jackpots taken (raises the next one)
    int ramp5Jackpots;        // +0x058 ramp 5 jackpots taken (raises the next one)
    int jackpotValue;         // +0x05c jackpot value (25000 at start; multiball jackpots pay a multiple)
    int ramp2Level;           // +0x060 ramp 2 level (shots towards its multiball, LOCKRC code)
    int ramp3Level;           // +0x064 ramp 3 level (LOCKLF code)
    char ramp2Done;           // +0x068 ramp 2 multiball goal reached
    char ramp3Done;           // +0x069 ramp 3 multiball goal reached
    char pad06a[0x2];
    int ramp2SoundLevel;      // +0x06c
    int ramp3SoundLevel;      // +0x070
    int ramp2SoundPlay;       // +0x074
    int ramp3SoundPlay;       // +0x078
    int ramp2Sound;           // +0x07c Ramp2a..c.tba handle
    int ramp3Sound;           // +0x080 Ramp3a..c.tba handle
    int lockAnim;             // +0x084 Ramp4M.tba handle (ball lock)
    int lockAnimPlay;         // +0x088
    int lockTimer[4];         // +0x08c
    PBBall* lockBall[4];      // +0x09c
    char pad0ac[0x4];
    double ramp2EndTime;      // +0x0b0
    int kissTowerAnim;        // +0x0b8 KissTower.tba handle
    char kissTowerTop;        // +0x0bc tower reached the top
    char pad0bd[0x3];
    int kissTowerState;       // +0x0c0 kiss tower state
    int kissTowerTouches;     // +0x0c4 hits (any)
    int kissTowerTarget;      // +0x0c8 level (-1..6)
    int kissTowerLevel;       // +0x0cc
    int kissTowerStep;        // +0x0d0
    int kissTowerFrame;       // +0x0d4
    int kissTowerTimer;       // +0x0d8 timer
    int kissTowerDelay;       // +0x0dc
    int bumperCarsAnim;       // +0x0e0 BumperCars.tba handle
    int bumperCarsState;      // +0x0e4 bumper cars state
    int carState[4];          // +0x0e8
    int carSeq[4];            // +0x0f8
    int carDelay[4];          // +0x108
    int carFrame[4];          // +0x118
    int carColor[4];          // +0x128
    int bumperCarsTimer;      // +0x138 timer
    int bumperCarsCleared;    // +0x13c
    double lastCarSpeech;     // +0x140 last bumper car hit sound time
    int falconAnim;           // +0x148 Falcon.tba handle
    int falconStage;          // +0x14c 0 intro, 1 outro, 2 wind-up, 3 live
    int falconTimer;          // +0x150
    int falconFrame;          // +0x154
    int falconDelay;          // +0x158
    int falconRedraw;         // +0x15c
    int falconCaught[6];      // +0x160
    int falconDrain;          // +0x178
    int speedCountdown;       // +0x17c
    int speedShots;           // +0x180
    int meterFills;           // +0x184
    int totalMeterFills;      // +0x188
    int meterDrainTimer;      // +0x18c
    float speedMeter;         // +0x190
    int shownCountdown;       // +0x194 shown gauge values (Update_Gauges)
    int shownMeter;           // +0x198
    int shownShots;           // +0x19c
    int hideSeekAnim;         // +0x1a0
    int hideSpot;             // +0x1a4
    int hideSpotPlay;         // +0x1a8
    int hideValue;            // +0x1ac
    int hideFindTimer;        // +0x1b0
    int hideSpotTimer;        // +0x1b4
    int hideCamera;           // +0x1b8
    char hideIntroPlaying;    // +0x1bc
    char pad1bd[0x3];
    Box hideBox;              // +0x1c0
    int lampHuntsPlayed;      // +0x1d8
    int lampHuntState;        // +0x1dc
    int lampHuntTimer;        // +0x1e0
    int effectsLeft;          // +0x1e4
    int effectChance;         // +0x1e8
    char lampHit[59];         // +0x1ec
    char pad227[0x1];
    int autoLampHunt;         // +0x228
    int lampHuntHold;         // +0x22c
    int lightsOutAnim;        // +0x230 LightsOut.tba handle
    int lightsOutState;       // +0x234
    int lightFade[10];        // +0x238
    int lightRedraw[10];      // +0x260
    int lightFadeDelay[10];   // +0x288
    int trapAwardCount;       // +0x2b0 trap 1 awards given
    int trap1Count;           // +0x2b4 trap 1 hits (10 light letter 3)
    char pad2b8[0x4];
    int lightsOutSpare[0x30]; // +0x2bc
    int zoneRideState;        // +0x37c zone ride state: 0 idle, 1 running, 2 done, 3 intro pending
    int zoneAnimState;        // +0x380 zone anim playing (1 on, -1 off anim, 0 none)
    int lastOrbitSensor;      // +0x384 id of the last orbit sensor hit
    int zoneAnimNum;          // +0x388 TZ<n>.TBA number of the current zone (0 none)
    int zoneRidesStarted;     // +0x38c zone rides started
    int zoneRideTimer;        // +0x390 zone ride timer
    int curZone;              // +0x394 current zone 10..14 (-1 none)
    int nextZone;             // +0x398 wanted zone 10..14
    int coasterAnim;          // +0x39c InvertedCoaster.tba handle
    int coasterPlay;          // +0x3a0 coaster anim handle
    int coasterDir;           // +0x3a4 coaster direction 1/2
    int coasterValue;         // +0x3a8 coaster hit value (50000, doubles, max 400000)
    char coasterHit;          // +0x3ac coaster hit this loop
    char pad3ad[0x3];
    int thr2LastTarg;         // +0x3b0
    int thr2Value;            // +0x3b4
    int thr3ResetTimer;       // +0x3b8
    int thr3Value;            // +0x3bc
    int thr3Spoken;           // +0x3c0
    int thr4Mult;             // +0x3c4
    int thr4LastTarg;         // +0x3c8
    int thr5Ambience;         // +0x3cc
    int thr5AmbiencePlay;     // +0x3d0
    int thr5ResetTimer;       // +0x3d4
    int thr5Value;            // +0x3d8
    int thr5Spoken;           // +0x3dc
    char pad3e0[0x1];
    char dropbDone;           // +0x3e1 bank B done: next trap 1 also gives Mystery_Award
    char ramp1Launched;       // +0x3e2 set by Ramp1Target, cleared by Orbit05
    char introShown;          // +0x3e3 intro shown
    int leftGate;             // +0x3e4 left gate (object 10): last Anim mode used, 0 = mode 1, 1 = mode 2, -1 unknown
    int rightGate;            // +0x3e8 right gate (object 11), same encoding
    char pad3ec[0x4];
    double lastOrbit;         // +0x3f0 GetTime of the last scored orbit
    int cfallAnim;            // +0x3f8 CFall.tba (GOTMILK code)
    char pad3fc[0x4];
    int kissHits;             // +0x400 kiss tower hits (goal: g_kissGoal)
    int bumperCarHits;        // +0x404 bumper car hits
    char pad408[0x8];
    int falconHits;           // +0x410 falcon hits
    int coasterHits;          // +0x414 coaster hits
    int thr2Hits;             // +0x418
    int thr3Hits;             // +0x41c
    int thr4Hits;             // +0x420
    int thr5Hits;             // +0x424
    int zoneLightHits;        // +0x428
    int speedMeterHits;       // +0x42c
    int lampHuntHits;         // +0x430
    int hideSeekHits;         // +0x434
    int lightsOutHits;        // +0x438
    int ramp2Jackpots;        // +0x43c
    int ramp3Jackpots;        // +0x440
    char pad444[0x1];
    char extraBallLit;        // +0x445 extra ball lit (lamp 2)
    char rideLit;             // +0x446 trap ride lit
    bool zoneRideLit;         // +0x447 zone ride lit
    char letters[6];          // +0x448 letter lamps 9..14
    char targetLamps[15];     // +0x44e target lamps 0x17..0x25 ([5..9] = trap rides)
    char trapAwardUsed[50];   // +0x45d trap award used flags
    char dropaDown[6];        // +0x48f drop bank A (lamps 3..8)
    char dropbDown[3];        // +0x495 drop bank B (ids 15..17)
    char laneLamps[8];        // +0x498 [0..3] gate lamps 0x13..0x16, [4..7] lanes 0xf..0x12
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

extern TblApi* g_api;
extern ScoreBoardContainer* g_scoreBoard;

// Flag helpers.
inline bool TestFlag(int n) { return (g_ts.flags >> n) & 1; }
inline void SetFlag(int n) { g_ts.flags |= 1 << n; }
inline void ClearFlag(int n) { g_ts.flags &= ~(1 << n); }
inline bool TestFlag2(int n) { return (g_ts.flags2 >> n) & 1; }

inline float Length(Vec3 v)
{
    return (float)sqrt(v.x * v.x + v.y * v.y + v.z * v.z);
}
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
extern char g_emptyStr[];          // "" (never written): the default table variant, the empty cheat message
extern int g_lampHuntSounds[];           // id list
extern int g_lampHuntLamps[];           // 0-terminated lamp list
extern int g_hideSpotMsg[];           // message by hide spot
extern int g_hideSeekSounds[];           // id list
extern Box g_hideBox[];         // [7], indexed by spot-1
extern unsigned short g_hideSnd[]; // [7], indexed by spot-1
extern Vec2 g_hideLamp[];       // [7], indexed by spot-1
extern int g_thr5Goal[];
extern char g_emptyStr[];          // "" (never written): the default table variant, the empty cheat message
extern int g_lampHuntSounds[];           // id list
extern int g_lampHuntLamps[];           // 0-terminated lamp list
extern int g_hideSpotMsg[];           // message by hide spot
extern int g_hideSeekSounds[];           // id list
extern Box g_hideBox[];         // [7], indexed by spot-1
extern unsigned short g_hideSnd[]; // [7], indexed by spot-1
extern Vec2 g_hideLamp[];       // [7], indexed by spot-1
extern int g_speedMeterLamps[];           // 0-terminated {51,52,53,54..}
extern int g_meterFillMsg[];           // message ids by count 1..10
extern int g_noLockSlot;
extern int g_speedMeterSounds[];           // id list {0xd47,0xd48,0}
extern int g_thr5Sounds[];           // id list {0xd5d,0xd5e,0}
extern int g_ramp2Sounds[];           // id list {0xe13,0}
extern int g_ramp2Lamps[];           // 0-terminated {51,54,0}
extern int g_ramp2Goal[];
extern int g_ramp2SoundChance[];           // {1500,500,2}
extern int g_ramp3Sounds[];           // id list {0xe13,0xce4,0}
extern int g_ramp3Lamps[];           // 0-terminated {52,53,0}
extern int g_ramp3Goal[];
extern int g_ramp3SoundChance[];
extern int g_thr4Sounds[];           // id list {0xd5f,0xd60,0xd61,0xd74?..}
extern int g_thr4Goal[];
// Thr4 target tables, indexed by target id (reloc displacement has the base id folded in)
extern int g_thr4Flag[];        // + 4*id
extern int g_thr4Score[];       // + 4*id
extern float g_thr4Speed[];
extern float g_thr4Time[];
extern int g_thr4Id[];
extern int g_thr4Snd[];
extern int g_thr4SndArg[];
extern int g_thr3Sounds[];           // id list {0xd62,0}
extern int g_thr3Goal[];
extern int g_thr2Sounds[];           // 0-terminated id list {0xd5b,0xd5c}
extern int g_thr2Goal[];

// ---- Functions defined in part1.cpp / part2.cpp (address order)
Vec3 ScaleTo(Vec3 v, float len);
bool AllEqual(const char* p, int n, char c);
int InBox(Box* b, PBBall* ball);
bool StrEqWide(const char* a, const char* w);
void SetTimer(int* timer, float secs, TimerCb cb);
int Get_Bit_Depth();
void Timer_Ball_Save();
int Blink_Ball_Save();
void Start_Ball_Save(float secs);
void End_Jackpot_Window();
int Blink_Jackpot_Window();
void Timer_Ramp2_Combo();
void Timer_Trap1_Combo();
void Timer_Ramp3_Combo();
void Timer_Trap2_Combo();
void Timer_Ramp5_Combo();
bool Is_Single_Ball();
bool Anim_Gate(int a, char* obj);
bool Check_Extra_Ball();
bool Roll_Extra_Ball();
void Play_Hit_Speech();
void Play_Table_Music();
void Go_Tbl6A();
void Go_Tbl6B();
void Update_Gauges(bool force);
void Light_Extra_Ball();
void Set_Lamp(int id, char on);
void Update_Trap2_Lamp();
void Update_Lamps();
void Light_Letter(int i, int, bool);
void Light_Target(int i);
void Cycle_Ride(int d);
void Next_Zone();
void Reset_Dropa_Lamps();
void Set_Zone_Ride(int m);
void Start_Effects();
void Init_Table_Reset(const char* name);
void Init_Table_Objects(const char* name);
void Init_Table_Variant(const char* name);
void Update_Gates(int which);
void TableTilt();
void TableUpdate();
void SaveTableState();
void RotateLanes(int d);
extern "C" void Collide_Dropa(PBBall* ball);
void Add_Bonus_X(int n, bool b);
extern "C" void Collide_Dropb(PBBall* ball);
bool Check_Orbit_Award(bool quiet, int add);
extern "C" void Collide_Orbit1(PBBall* ball);
extern "C" void Collide_Orbit02(PBBall* ball);
extern "C" void Collide_Orbit03(PBBall* ball);
extern "C" void Collide_Orbit04(PBBall* ball);
extern "C" void Collide_Orbit05(PBBall* ball);
extern "C" void Collide_Balltrap(PBBall* ball);
extern "C" void Collide_Ballout(PBBall* ball);
extern "C" void Collide_Ballout01(PBBall* ball);
extern "C" void Collide_Slingshotl(PBBall* ball);
extern "C" void Collide_Slingshotr(PBBall* ball);
void Message_Event(int ev);
void Award_Jackpot(int score);
extern "C" void Collide_Watersplash(PBBall* ball);
extern "C" void Collide_Ramp1Target(PBBall* ball);
extern "C" void Collide_Spline_Ball_Launch(PBBall* ball);
void Launch_Ball(int v, float t, bool snd);
extern "C" void Collide_Ramp2(PBBall* ball);
extern "C" void Collide_Ramp2_Target(PBBall* ball);
extern "C" void Collide_Ramp2_Spline(PBBall* ball);
extern "C" void Collide_Ramp3_Target(PBBall* ball);
extern "C" void Collide_Ramp3_Spline(PBBall* ball);
extern "C" void Collide_Ramp4_Target(PBBall* ball);
extern "C" void Collide_Ramp4_Spline(PBBall* ball);
bool Check_Ramp5_Award(bool quiet, int add);
extern "C" void Collide_Ramp5Target(PBBall* ball);
extern "C" void Collide_Rollovr(PBBall* ball);
extern "C" void Collide_Kickback(PBBall* ball);
extern "C" void Collide_Line01(PBBall* ball);
extern "C" void Collide_Detect_01(PBBall* ball);
extern "C" void Collide_Detect_02(PBBall* ball);
extern "C" void Collide_Detect_03(PBBall* ball);
extern "C" void Collide_Detect_04(PBBall* ball);
extern "C" void Collide_Flipper_Right_Floor_Target(PBBall* ball);
extern "C" void Collide_Flipper_Left_Floor_Target(PBBall* ball);
void Nudge_Ball(float* out, unsigned int n);
extern "C" void Collide_Falcon_Wall(PBBall* ball);
extern "C" void InitTable(TblApi* api, TableDesc** out);
void End_Modes();
bool Is_Mode_Running();
bool Is_Ride_Ready();
bool Is_Zone_Ride_Lit();
bool Is_Zone_Ride_Done();
void Reset_Zone_Ride();
void Set_Next_Zone(int v);
void End_Zone_Ride();
void Unlight_Zone_Ride();
bool Is_Ramp2_Multiball();
void Open_Zone_Ride();
void Close_Zone_Ride();
void Set_Zone_Flippers(int b);
void Zone_Ride_Time_Up();
void Set_Zone_Overlay(int a, const char* b, bool c, bool d);
void Event_Zone_Intro(int ev);
bool Any_Ball_In_Zone();
void Start_Zone_Ride();
void Stop_Zone_Ride();
bool Can_Start_Mode();
void Timer_Zone_Ride();
void End_Coaster();
bool Is_Ramp2_Cooled();
void Run_Coaster();
void Update_Coaster();
void Start_Thr2();
void End_Thr2();
void Hit_Thr2_Targ(PBBall* ball);
void Update_Thr2();
extern "C" void Collide_Thr2_Targ(PBBall* ball);
extern "C" void Collide_Thr2_Spline1(PBBall* ball);
extern "C" void Collide_Thr2_Spline2(PBBall* ball);
void Start_Thr3();
void End_Thr3();
void Hit_Thr3_Targ(PBBall* ball);
void Pass_Thr3_Spline();
void Timer_Thr3_Value();
void Update_Thr3();
extern "C" void Collide_Thr3_Targ(PBBall* ball);
extern "C" void Collide_Thr3_Spline(PBBall* ball);
void Start_Thr4();
void End_Thr4();
void Update_Thr4();
void Hit_Thr4_Targ(int idx, PBBall* ball);
extern "C" void Collide_Thr4_Targ(PBBall* ball);
extern "C" void Collide_Thr4_Spline1_Start(PBBall* ball);
extern "C" void Collide_Thr4_Spline2_Start(PBBall* ball);
extern "C" void Collide_Thr4_Spline3_Start(PBBall* ball);
extern "C" void Collide_Thr4_Spline1_End(PBBall* ball);
void Kick_Ball(PBBall* ball, int a, int b, int c, int d);
extern "C" void Collide_Thr4_Spline2_End(PBBall* ball);
extern "C" void Collide_Thr4_Spline3_End(PBBall* ball);
void Start_Thr5();
void Timer_Thr5_Value();
void End_Thr5();
void Play_Thr5_Ambience(bool on);
void Hit_Thr5_Targ(PBBall* ball);
void Update_Thr5();
extern "C" void Collide_Thr5_Targ(PBBall* ball);
extern "C" void Collide_Thr5_Spline_Start(PBBall* ball);
extern "C" void Collide_Thr5_Spline_End(PBBall* ball);
void Load_Ramp_Sounds(bool force);
void Build_Jackpot(int id);
bool Sound_Ramp2(int type, TblHit* hit, PBBall* ball);
void Start_Ramp2_Multiball();
void Start_Multiball_Save();
void End_Ramp2_Multiball();
void Check_Multiballs_Done();
void Update_Ramp2();
bool Can_Start_Multiball();
void Advance_Ramp2();
void Ramp2_Jackpot(int id);
bool Sound_Ramp3(int type, TblHit* hit, PBBall* ball);
void Start_Ramp3_Multiball();
void End_Ramp3_Multiball();
void Update_Ramp3();
void Advance_Ramp3();
int Count_Locks(int* firstFree);
void Ramp3_Jackpot();
void Lock_Ball(PBBall* ball);
void Timer_Release_Lock(int slot);
void Start_Speed_Meter();
void End_Speed_Meter();
bool Can_Start_Speed_Meter();
void Update_Speed_Meter();
void Complete_Speed_Meter();
void Add_Meter_Fill(bool show);
void Update_Fill_Lamps();
void Add_Speed(Vec3 v, float scale);
void Start_Meter_Drain();
void Timer_Meter_Drain();
void Show_Hide_Seek();
int Blink_Hide_Seek();
bool Sound_Hide_Seek_Intro(int type, TblHit* hit, PBBall* ball);
bool Sound_Hide_Spot(int type, TblHit* hit, PBBall* ball);
void Start_Hide_Seek();
void Timer_Hide_Find();
void Timer_Hide_Spot();
void End_Hide_Seek();
void Update_Hide_Seek();
void Find_Hide_Spot(PBBall* ball);
void Hit_Hide_Seek_Trap(PBBall* ball);
bool Can_Award_Mode();
void Timer_Lamp_Hunt();
void Timer_Lamp_Hunt_Effects();
int Blink_Lamp_Hunt();
void Hold_Balls();
void Park_Balls();
void Start_Lamp_Hunt();
void End_Lamp_Hunt();
void Update_Lamp_Hunt();
void Play_Random_Effect();
void Hit_Lamp(int id);
void Show_Lights_Out();
// ---- Functions not decompiled yet (callbacks Ghidra missed)
void Start_Ride(PBBall* ball); // part1
void Mystery_Award();
void Timer_1942(); // timer1942 callback
void Start_Kissing_Tower(); // part3
void Start_Bumper_Cars(); // part3
void Start_Falcon(); // part3
bool Lights_Out_Holds_Zone();
void Update_Kissing_Tower();
void Update_Bumper_Cars();
void Update_Falcon();
void Update_Lights_Out();
void Update_Zones();
void Select_Zone(int zone, bool b); // TZ%d.TBA loader
bool Anim_Zone(int a, char* obj); // AnimCb
void Update_Unused();
void Intro_Zone_Ride(PBBall* ball);
void TableStart(int mode, int sub); // TableDesc::Start, table init
void TableNewBall(); // TableDesc::NewBall
void TableEnd();
int TableCheat(const char* cmd, int* snd, int unused, const char** msg); // TableDesc::Cheat, cheat codes
void TableSounds(int a); // TableDesc::Sounds
int TableQuery(); // TableDesc::Query
bool Sound_CFall(int type, TblHit* hit, PBBall* ball);
void TableBallStuck(PBBall* ball); // TableDesc::BallStuck
void Drop_Kissing_Tower();
void Stop_Bumper_Cars();
void Stop_Falcon();
void End_Lights_Out();
void Event_Jackpot();
void Start_Coaster();
bool Anim_Coaster(int type, TblHit* hit, PBBall* ball); // passed to StartAnimEx as AnimCb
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
