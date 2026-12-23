// pbtblapi.h: game-side services used by the table code (0x00424fa0-0x00425bb0) and the
// saved-game / file-dialog code (pbsave.cpp, 0x00425bb0-0x00426420). Names provisional.
#ifndef PBTBLAPI_H
#define PBTBLAPI_H

#include <stddef.h>
#include <string.h>

// ---- globals ----
struct PBBallObj;
extern PBBallObj* g_curBall;      // 0x0047c3a0
extern char* g_balls;             // 0x0047bb58 (0xf0 each)
extern int g_numFlippers;              // 0x0047bb68 flipper count
extern char* g_objects; // 0x00489414 light array (100 each)
extern int g_bitDepth; // 0x0047b754 display depth/mode
extern int g_audioDepth; // 0x0047b758
extern int g_gameBitDepth; // 0x0047c1a0
extern int g_gameAudioDepth; // 0x0047c1a4

#include "pinball/pbrandom.h"         // TBRandom g_random (0x00489a18)
class PBRng { public: virtual void Destroy(); virtual void Seed(); virtual void Warmup(unsigned int s);
    virtual void Range(); virtual int Rand(int range); int m_state; };   // TBRandom subclass (toolbox/tbrandom.h): per-player per-channel generators
// PBRng objects are 8 bytes (vptr + state), stored inline. Declared as raw storage here: with
// the complete type MSVC devirtualizes the call, the original goes through the vtable.
struct PBRngStore { int vptr, state; };
extern PBRngStore g_playerRng[4][16];  // 0x0047bbc4
extern int g_gameTournament; // 0x0047c090 networked/synced random flag
extern int g_numPlayers;              // 0x0047bdc4
extern int g_curPlayer;               // 0x0047bdc8
struct PBZone { char pad[0xe4]; float angle; char pad2[0x114 - 0xe8]; char dirty; };   // = PBFlipper (pbcore.h)
extern PBZone** g_flippers;              // 0x004769f8
void __fastcall PBQueueMusic(int a, int b, int c);   // 0x00427ec0
int __fastcall PBAnim_Find(int id);   // 0x00415820

struct PBVec3 {
    float x, y, z;
    PBVec3() {}
    PBVec3(float ax, float ay, float az) { x = ax; y = ay; z = az; }
    PBVec3 operator+(PBVec3 o) const { PBVec3 r; r.x = o.x + x; r.y = o.y + y; r.z = o.z + z; return r; }
    PBVec3 operator*(double s) const { return PBVec3(x * s, y * s, z * s); }
    PBVec3 operator*(float s) const { return PBVec3(x * s, y * s, z * s); }
};
class PBCamera { public: int WorldToScreen(PBVec3* p); };   // 0x00401ed0 (pbcore.h, takes Vec3&)
struct PBTable {                         // pinball/pbcore.h, 0x54 bytes
    int numWires, numVerts;             // +0x00, +0x04
    PBVec3* verts;                      // +0x08
    char pad0c[0x50 - 0x0c];
    PBCamera* camera;                   // +0x50
};
extern PBTable* g_table;                // 0x00489408
struct PBPoly { unsigned short idx[6]; };              // 0xffff-terminated vertex list
// 0x004254f0 is called with the light index in ecx and a hidden return pointer on the stack,
// i.e. like a thiscall member returning a struct; modelled as a member of a dummy class.
class PBLightIndex { public: PBVec3 Center(); };
struct PBLightObj { char pad[0x24]; int numPolys; PBPoly* polys; };

// ---- other packages (provisional names) ----
int __fastcall TBPumpMessages(int a, int b);     // 0x00435ae0
void __fastcall PBQuit();                        // 0x00429130
void __fastcall TBSoundIdle();                   // 0x004375d0
void __fastcall TBHotspotDispatch(int a);                // 0x004383c0
void __fastcall TBHotspotRedraw(int a, int b);         // 0x00438730
extern bool g_paused; // 0x0047bb91 paused / in menu
void __fastcall PBUpdateCursor();                     // 0x00429520
void __fastcall PBDraw_Flush();                     // 0x00415dc0
void __fastcall PBPlunger_Update(bool a);      // 0x0042b300
void __fastcall PhysicsSteps(unsigned int t);   // 0x00406ff0
void __fastcall PBAutoPlay();                     // 0x00429a10
void __fastcall PlayAmbient();                     // 0x00415100
void __fastcall PBLight_Update();                // 0x00417790
void __fastcall PBTimer_Update();                     // 0x00428ab0
void __fastcall PBObjAnim_Update();              // 0x00417e90
void __fastcall DrawBalls();                     // 0x00402e40
void __fastcall DrawFlippers();                     // 0x004045f0
void __fastcall PBAnim_UpdateAll();              // 0x00415220
void __fastcall PBSparkle_UpdateAll();           // 0x004158f0
void __fastcall PBInit_EndBall();                     // 0x00426cf0
bool __fastcall PBApi_ReloadTable();             // 0x00425a20
void __fastcall PBNudgeUpdate();                     // 0x0042ac90
class PBMap { public: void Update(); };              // 0x0042f4c0 (pinball/pbmap.h)
extern PBMap* g_map;                     // 0x0048974c
void __fastcall PBInit_UpdateSound();                 // 0x00427b20
void __fastcall RestoreSavedBall();                     // 0x00402410
void __fastcall TBSound_Load(int id);            // 0x00441290
void __fastcall TBSound_Unload(int id);          // 0x004412b0
class TBAnim2 {
public:
    int FindSequence(int seq);                   // 0x00431760
    int NumFrames(int seq);                      // 0x004317b0
    void SetId(int id);                          // 0x00431970
};
TBAnim2* __fastcall TBLoadAnim2(const char* name, void* x);   // 0x00431100
void __fastcall PBAnim_DeferRelease2(TBAnim2* a, int count);  // 0x004158b0
void __fastcall PBDraw_Frame2(int frame, TBAnim2* anim, unsigned int flags, int x, int y, int z); // 0x00416720
extern TBAnim2* g_obstructionAnim;
extern TBAnim2* g_ambientAnim; // 0x0047bb78
extern TBAnim2* g_lightAnim; // 0x0047bb7c
extern TBAnim2* g_flipperAnim;
struct PBAnimSlot2 { TBAnim2* anim; int id; int seq; int nextTime, delay; int baseFrame; int frame;   // PBAnimSlot (pbanim.h)
    int numFrames, step, flags, loops, margin, cb, user; int x, y, z; unsigned int drawFlags; };
PBAnimSlot2* __fastcall PBAnim_GetSlot2(int id);  // 0x004151f0
void __fastcall PBAnim_Stop2(int id);             // 0x00415790
void __fastcall PBDraw_AddAnim2(void* r, int z, TBAnim2* a, int frame, unsigned int flags); // 0x00415c70
class ScoreBoardContainer;                           // pinball/pbscore.h
extern ScoreBoardContainer* g_scoreBoard;           // 0x00489438

// ---- game / player state (0x0047bb58.. block, owner pbsys) ----
#include "pinball/pbplayer.h"        // PBPlayer, g_players, g_curPlayerRec
struct PBSettings { char pad[0x2a0]; char names[4][0x28]; char pad2[0x340 - 0x340]; };
extern PBSettings g_settings;           // 0x0047b610 (pbint.h PBPrefs, 0x340 bytes)
extern PBSettings g_gameSettings;       // 0x0047c05c (copy used by the running game)
extern int g_gameNumBalls; // 0x0047c06c = g_gameSettings + 0x10 (numBalls)
extern int g_tableLoadMode;             // 0x0047bb6c (-1 none, 1 saved game, 2 new)
extern int g_tableStartParam; // 0x0047bb70
extern int g_gameStartMode; // 0x0047bb8c
extern int g_tiltWarnTimer; // 0x0047bb98
extern int g_lastTurnPlayer; // 0x0047bba4
extern int g_ambientSound; // 0x0047c058
extern bool g_endOfBall; // 0x0047bb90
extern bool g_gameOver; // 0x0047bb93
extern bool g_newBall; // 0x0047bb94
extern bool g_cheated; // 0x0047bbc0
extern bool g_noHighScores; // 0x0047bbc2
extern bool g_newHighScore; // 0x0047bbc3
extern bool g_forceLaunch; // 0x0047c050
char* __fastcall TBStrCpy(char* dst, const char* src);   // 0x00433110
void __fastcall ClearBalls();            // 0x00402800
void __fastcall PBInit_FlushMusic();            // 0x00427ea0
void __fastcall PBInit_ClearQueuedSounds();            // 0x00427d70
void __fastcall PBAnim_Shutdown();            // 0x00415ba0
void __fastcall PBObj_StopAll();            // 0x00418000
bool __fastcall PBInit_LoadTable();     // 0x00428020

// ---- 0x004258b0 ----
class TBFontRes { public: virtual void Release(); };       // TBFont (pbint.h)
TBFontRes* __fastcall TBLoadFont(const char* name);         // 0x00435d90
class TBDrawBuf {                                            // TBBuffer (tbbuffer.h)
public:
    virtual void Destroy(); virtual void Invalidate(); virtual void Lock(); virtual void Unlock();
    virtual void RealizePalette(); virtual void SetPalette(); virtual void DrawBitmap(); virtual void FillRect();
    virtual void GetDC(); virtual void ReleaseDC(); virtual void GetWindow(); virtual void Paint();
    virtual void GetPixelFormat(); virtual void SetPixelFormat(); virtual void Copy(); virtual void RemoveDirty();
    virtual void AddDirtyRect();
    virtual void AddDirty(int x, int y, int w, int h, int a);   // +0x44
    static TBDrawBuf* __fastcall SetCurrent(TBDrawBuf* b);      // 0x00418db0
    unsigned int SetColor(unsigned int c);                       // 0x0041acc0
};
extern TBDrawBuf* g_backBuf;                                    // 0x00489428
unsigned int __fastcall TBMapColor2(TBDrawBuf* b, unsigned int rgb);   // 0x0042e1d0
const char* __fastcall PBGetString(int id);                      // 0x00429c80
extern TBFontRes* g_msgFont;                                     // 0x0047b1c4

// ---- 0x00424fa0 (Tbl6aRaft.h) ----
class RaftBuffer {                       // TBBuffer (tbbuffer.h), 0x60 bytes
public:
    RaftBuffer(int w, int h, int depth, int alloc);   // 0x00418a30
    virtual ~RaftBuffer();
    char pad[0x5c];
};
struct RaftImage { short w, h; short xs, ys; char* bits; int remap, flags; };   // TBImage (pbdraw_tb.h), 0x14
struct RaftPoint { int x, y; RaftPoint() {} ~RaftPoint() {} };
class RaftImages {                       // TBImageList
public:
    virtual void Release();
    int next, refCount, locked, name, dir, file;   // +0x04..+0x18 TBResource (pbdraw_tb.h TBImageList)
    int count;          // +0x1c
    char pad20[0x28 - 0x20];
    RaftImage* images;  // +0x28
    char pad2c[0x38 - 0x2c];
    RaftPoint* hot;     // +0x38
};
RaftImages* __fastcall TBLoadImages2(const char* name, int a);   // 0x00433630
struct RaftRect { int x, y, w, h; RaftRect(int ax, int ay, int aw, int ah) { x = ax; y = ay; w = aw; h = ah; } ~RaftRect() {} };
void __fastcall PBDraw_AddImage2(RaftRect* r, int z, RaftImages* images, int frame, unsigned int flags); // 0x00415c70
struct RaftObj { char pad[8]; float frame; char pad2[0x28 - 0xc]; PBVec3 pos; };
extern RaftImages* g_raftImg;            // 0x0047b1b8
extern RaftImages* g_raftImgA;           // 0x0047b1bc
extern RaftBuffer* g_raftBuf;            // 0x0047b1c0
extern RaftBuffer* g_raftCurBuf; // 0x0047b148
extern int g_detail;                     // 0x0047c1a8
struct RaftOffset { int x, y; };
extern RaftOffset g_raftOffset[12];       // 0x00467370
bool __fastcall PBAssert(bool cond, bool fatal, const char* file, int line, const char* msg);  // 0x0042e390

#endif
