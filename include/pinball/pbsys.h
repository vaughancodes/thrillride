// pbsys package: pbgame / pbinit / pbtimer / pbinetscore / pbsupt / Supt\ResOpen / Supt\Crypt.
// The whole game appears to be built with /Gr (fastcall default): free functions take
// their first two int args in ECX/EDX.  We spell __fastcall out explicitly.
#ifndef PBSYS_H
#define PBSYS_H

#include <stddef.h>
#include <string.h>
#include "pinball/pbscore.h"

// ---- helpers living elsewhere in Pinball.exe ----
// PBDebugf: debug printf, compiled out in release (empty body, cdecl varargs).
void __cdecl PBDebugf(const char* fmt, ...);
#include "toolbox/tbstring.h"   // TBMemAlloc (flags&1 = zeroed), TBMemFree

// ---- globals (owner unknown yet) ----
class TBDDBuffer;                    // pinball/tbddbuffer.h
extern TBDDBuffer* g_ddBuffer;         // display object; non-zero -> minimise on fatal error
extern struct HWND__* g_tbHwnd;

extern char g_gameDir[];
extern bool g_europeanNumbers;       // use '.' as thousands separator

extern int g_curTime;               // game clock in ms
extern char g_cdPath[];
extern int g_tbMouseLeft;            // left mouse button state bits
extern int g_tbMouseRight;           // right mouse button state bits
extern int g_tbKeyCode;              // virtual-key code pressed this frame

extern bool g_paused;
extern bool g_needRedraw;            // repaint and resume the clocks on the next tick

extern bool g_newHighScore;          // show the high-score screen after the game
extern bool g_demoMode;              // attract-mode demo game is running
extern int g_exitCode;               // game-loop exit code (3,5,6,7 ...)
extern int g_numPlayers;

// g_scoreBoard: ScoreBoardContainer, pinball/pbscore.h
#include "pinball/pbtabledesc.h"   // TableDesc* g_tableDLL
// TBRandom g_random: pinball/pbrandom.h
// TBBuffer* g_frontBuf / g_backBuf / g_tbCurBuffer: pinball/tbbuffer.h, pinball/pbdraw.h;
// PBTable* g_table: pinball/pbcore.h; PBMap* g_map: pinball/pbmap.h.
extern int g_demoTime;               // timeGetTime when the idle main menu starts the demo
extern unsigned int g_logicDivisor;  // ms per physics tick ("Logic Divisor")
extern int g_tbKeyChar;              // character of the key pressed this frame

// ---- pbinit.cpp ----
bool __fastcall PBInit();
void __fastcall PBInit_FreeTable();

// ---- pbint package (interface screens) ----
int __fastcall PBIntMain_Run();
int __fastcall PBIntPrefs_Run();                 // returns bool
void __fastcall PBIntPrefsAdv_Run();
void __fastcall HighScores();
int __fastcall PBIntVault_Run();
void __fastcall PBIntHint_Run(const char* name);
void __fastcall IntroAnim1();
void __fastcall FreeShell();
void __fastcall InitShell();
bool __fastcall PBTableSelected();

// ---- other packages ----
void __fastcall PBDraw_Message(int a);
void __fastcall PBPauseClocks(bool a);

// ---- Toolbox ----
class TBReleasable {
public:
    virtual void Release();
};
// TBAnim, TBLoadAnim: pinball/tbanim.h (via pbscore.h)
#include "pinball/tbbitmap.h"   // TBBitmapTable
extern unsigned int g_tbBitmapOption; // TBSetBitmapOption value (TBBitmapTable::Load flags)
char* __fastcall TBStrCpy(char* dst, const char* src);
void __fastcall TBSound_Load(int id);
void __fastcall TBSound_Play(int id, int a, int b, int c, int vol, int d);
void __fastcall TBSound_Stop(int id);
int __fastcall TBSound_IsPlaying(int id);
void __fastcall TBSound_Unload(int id);
void __fastcall TBSoundIdle();
int __cdecl TBMsgBox(int type, const char* caption, const char* fmt, ...);
int __fastcall TBPumpMessages(int a, int b);
char* __fastcall TBStrCat(char* dst, const char* src);
// PBMessageBox (pbint package): modal message box; returns button id.
int __fastcall PBMessageBox(const char* text, const char* btn1, const char* btn2, const char* btn3, const char* font, int flags);

// ---- pbtimer.cpp range ----
void __fastcall PBQuit();

// ---- pbutil.cpp ----
// PBAssert: if (!cond) show "Internal error." box; fatal -> terminate.  Always returns false.
bool __fastcall PBAssert(bool cond, bool fatal, const char* file, int line, const char* msg);
// PBFormat: vsprintf into a static 512-byte buffer.
char* __cdecl PBFormat(const char* fmt, ...);
// PBError
void __fastcall PBError(const char* msg, bool fatal);
// PBGetTableFilename (pbsupt.cpp)
void __fastcall PBGetTableFilename(char* out, const char* suffix);
bool __fastcall PBShellOpen(const char* target, bool inGameDir, bool minimizeFirst, bool minimizeAfter);
bool __fastcall PBLaunchBrowser(const char* url);
unsigned long __fastcall PBTotalPhysMem();
int __fastcall PBAddCommas(const char* digits, char* out);
char* __fastcall PBFormatInt64(char* buf, int size, __int64 val);
bool __fastcall PBCheckCD(const char* volume, bool unused);

#define PB_OUT_OF_MEM "Ran out of memory or disk space."

#include "pinball/tbstream.h"     // TBStream

#endif
