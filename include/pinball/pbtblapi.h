// pbtblapi.h: game-side services used by the table code and the
// saved-game / file-dialog code (pbsave.cpp). Names provisional.
#ifndef PBTBLAPI_H
#define PBTBLAPI_H

#include <stddef.h>
#include <string.h>

#include "pinball/tbrect.h"
#include "pinball/pbmap.h"           // PBMap g_map; pbcore.h: PBBall g_balls/g_curBall, PBFlipper g_flippers, PBTable g_table, TBAnim
#include "pinball/pbanim.h"          // PBAnimSlot, PBAnim_GetSlot/Stop/DeferRelease
#include "pinball/pbdraw.h"          // PBDraw_Frame, PBDraw_AddAnim/AddImage

// ---- globals ----
extern PBWire* g_objects; // table objects (pb3d.cpp)
extern int g_bitDepth; // display depth/mode
extern int g_audioDepth;
extern int g_gameBitDepth;
extern int g_gameAudioDepth;

#include "pinball/pbrandom.h"         // TBRandom g_random
class PBRng { public: virtual void Destroy(); virtual void Seed(); virtual void Warmup(unsigned int s);
    virtual void Range(); virtual int Rand(int range); int m_state; };   // TBRandom subclass (toolbox/tbrandom.h): per-player per-channel generators
// PBRng objects are 8 bytes (vptr + state), stored inline. Declared as raw storage here: with
// the complete type MSVC devirtualizes the call, the original goes through the vtable.
struct PBRngStore { int vptr, state; };
extern PBRngStore g_playerRng[4][16];
extern int g_gameTournament; // networked/synced random flag
extern int g_numPlayers;
extern int g_curPlayer;
void __fastcall PBQueueMusic(int a, int b, int c);
int __fastcall PBAnim_Find(int id);

struct PBPoly { unsigned short idx[6]; };              // 0xffff-terminated vertex list
// PBLightIndex::Center is called with the light index in ecx and a hidden return pointer on the stack,
// i.e. like a thiscall member returning a struct; modelled as a member of a dummy class.
class PBLightIndex { public: Vec3 Center(); };

// ---- other packages (provisional names) ----
int __fastcall TBPumpMessages(int a, int b);
void __fastcall PBQuit();
void __fastcall TBSoundIdle();
void __fastcall TBHotspotDispatch(int a);
void __fastcall TBHotspotRedraw(int a, int b);
extern bool g_paused; // paused / in menu
void __fastcall PBUpdateCursor();
void __fastcall PBDraw_Flush();
void __fastcall PBPlunger_Update(bool a);
void __fastcall PhysicsSteps(unsigned int t);
void __fastcall PBAutoPlay();
void __fastcall PlayAmbient();
void __fastcall PBLight_Update();
void __fastcall PBTimer_Update();
void __fastcall PBObjAnim_Update();
void __fastcall DrawBalls();
void __fastcall DrawFlippers();
void __fastcall PBAnim_UpdateAll();
void __fastcall PBSparkle_UpdateAll();
void __fastcall PBInit_EndBall();
bool __fastcall PBApi_ReloadTable();
void __fastcall PBNudgeUpdate();
void __fastcall PBInit_UpdateSound();
void __fastcall RestoreSavedBall();
void __fastcall TBSound_Load(int id);
void __fastcall TBSound_Unload(int id);
extern TBAnim* g_obstructionAnim;
extern TBAnim* g_ambientAnim;
extern TBAnim* g_lightAnim;
class ScoreBoardContainer;                           // pinball/pbscore.h
extern ScoreBoardContainer* g_scoreBoard;

// ---- game / player state ( block, owner pbsys) ----
#include "pinball/pbplayer.h"        // PBPlayer, g_players, g_curPlayerRec
struct PBSettings { char pad[0x2a0]; char names[4][0x28]; char pad2[0x340 - 0x340]; };
extern PBSettings g_settings;           // pbint.h PBPrefs, 0x340 bytes
extern PBSettings g_gameSettings;       // copy used by the running game
extern int g_gameNumBalls; // = g_gameSettings + 0x10 (numBalls)
extern int g_tableLoadMode;             // -1 none, 1 saved game, 2 new
extern int g_tableStartParam;
extern int g_gameStartMode;
extern int g_tiltWarnTimer;
extern int g_lastTurnPlayer;
extern int g_ambientSound;
extern bool g_endOfBall;
extern bool g_gameOver;
extern bool g_newBall;
extern bool g_cheated;
extern bool g_noHighScores;
extern bool g_newHighScore;
extern bool g_forceLaunch;
char* __fastcall TBStrCpy(char* dst, const char* src);
void __fastcall ClearBalls();
void __fastcall PBInit_FlushMusic();
void __fastcall PBInit_ClearQueuedSounds();
void __fastcall PBAnim_Shutdown();
void __fastcall PBObj_StopAll();
bool __fastcall PBInit_LoadTable();

// ---- PBApi_ShowPaused ----
class TBFontRes { public: virtual void Release(); };       // TBFont (pbint.h)
TBFontRes* __fastcall TBLoadFont(const char* name);
extern TBBuffer* g_backBuf;
const char* __fastcall PBGetString(int id);
extern TBFontRes* g_msgFont;

// ---- PBRaft_Event (Tbl6aRaft.h) ----
struct RaftObj { char pad[8]; float frame; char pad2[0x28 - 0xc]; Vec3 pos; };
extern TBBitmapTable* g_raftImg;
extern TBBitmapTable* g_raftImgA;
extern TBBuffer* g_raftBuf;
extern TBBuffer* g_raftCurBuf;
extern int g_detail;
struct RaftOffset { int x, y; };
extern RaftOffset g_raftOffset[12];
bool __fastcall PBAssert(bool cond, bool fatal, const char* file, int line, const char* msg);

#endif
