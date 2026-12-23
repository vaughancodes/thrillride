// pbtblapi.h: game-side services used by the table code (0x00424fa0-0x00425bb0) and the
// saved-game / file-dialog code (pbsave.cpp, 0x00425bb0-0x00426420). Names provisional.
#ifndef PBTBLAPI_H
#define PBTBLAPI_H

#include <stddef.h>
#include <string.h>

#include "pinball/tbrect.h"
#include "pinball/pbmap.h"           // PBMap g_map; pbcore.h: PBBall g_balls/g_curBall, PBFlipper g_flippers, PBTable g_table, TBAnim
#include "pinball/pbanim.h"          // PBAnimSlot, PBAnim_GetSlot/Stop/DeferRelease
#include "pinball/pbdraw.h"          // PBDraw_Frame, PBDraw_AddAnim/AddImage

// ---- globals ----
extern PBWire* g_objects; // 0x00489414 table objects (pb3d.cpp)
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
void __fastcall PBQueueMusic(int a, int b, int c);   // 0x00427ec0
int __fastcall PBAnim_Find(int id);   // 0x00415820

struct PBPoly { unsigned short idx[6]; };              // 0xffff-terminated vertex list
// 0x004254f0 is called with the light index in ecx and a hidden return pointer on the stack,
// i.e. like a thiscall member returning a struct; modelled as a member of a dummy class.
class PBLightIndex { public: Vec3 Center(); };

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
void __fastcall PBInit_UpdateSound();                 // 0x00427b20
void __fastcall RestoreSavedBall();                     // 0x00402410
void __fastcall TBSound_Load(int id);            // 0x00441290
void __fastcall TBSound_Unload(int id);          // 0x004412b0
extern TBAnim* g_obstructionAnim;   // 0x0047bb74
extern TBAnim* g_ambientAnim; // 0x0047bb78
extern TBAnim* g_lightAnim; // 0x0047bb7c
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
extern TBBuffer* g_backBuf;                                     // 0x00489428
const char* __fastcall PBGetString(int id);                      // 0x00429c80
extern TBFontRes* g_msgFont;                                     // 0x0047b1c4

// ---- 0x00424fa0 (Tbl6aRaft.h) ----
struct RaftObj { char pad[8]; float frame; char pad2[0x28 - 0xc]; Vec3 pos; };
extern TBBitmapTable* g_raftImg;          // 0x0047b1b8
extern TBBitmapTable* g_raftImgA;          // 0x0047b1bc
extern TBBuffer* g_raftBuf;              // 0x0047b1c0
extern TBBuffer* g_raftCurBuf; // 0x0047b148
extern int g_detail;                     // 0x0047c1a8
struct RaftOffset { int x, y; };
extern RaftOffset g_raftOffset[12];       // 0x00467370
bool __fastcall PBAssert(bool cond, bool fatal, const char* file, int line, const char* msg);  // 0x0042e390

#endif
