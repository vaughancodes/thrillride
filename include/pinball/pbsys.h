// pbsys package: pbgame / pbinit / pbtimer / pbinetscore / pbsupt / Supt\ResOpen / Supt\Crypt.
// The whole game appears to be built with /Gr (fastcall default): free functions take
// their first two int args in ECX/EDX.  We spell __fastcall out explicitly.
#ifndef PBSYS_H
#define PBSYS_H

#include <stddef.h>
#include <string.h>
#include "pinball/pbscore.h"

// ---- helpers living elsewhere in Pinball.exe ----
// 0x00402040: debug printf, compiled out in release (empty body, cdecl varargs).
void __cdecl PBDebugf(const char* fmt, ...);
// 0x004330c0: Toolbox heap alloc; flags bit0 = zero-fill (calloc).
void* __fastcall TBMalloc(size_t size, int flags);
// 0x004330e0: free a Toolbox heap block (NULL ok).
void __fastcall TBFree(void* p);

// ---- globals (owner unknown yet) ----
// Polymorphic object with a virtual destructor in slot 0.
class TBObject {
public:
    virtual ~TBObject();
};
extern TBObject* g_ddBuffer;         // 0x0048942c: display object; non-zero -> minimise on fatal error
extern struct HWND__* g_tbHwnd;      // 0x00489b28

extern char g_gameDir[];            // 0x004892e8
extern bool g_europeanNumbers;       // 0x0047b648: use '.' as thousands separator

extern int g_curTime;               // 0x004893f4: game clock in ms
extern char g_cdPath[];             // 0x0047b950
extern int g_tbMouseLeft;            // 0x0048aa00: left mouse button state bits
extern int g_tbMouseRight;           // 0x0048aa04: right mouse button state bits
extern int g_tbKeyCode;              // 0x0048aa14: virtual-key code pressed this frame

extern bool g_paused;                // 0x0047bb91
extern bool g_needRedraw;            // 0x0047bb92: repaint and resume the clocks on the next tick

extern bool g_newHighScore;          // 0x0047bbc3: show the high-score screen after the game
extern bool g_demoMode;              // 0x0047c052: attract-mode demo game is running
extern int g_exitCode;               // 0x004893f8: game-loop exit code (3,5,6,7 ...)
extern int g_numPlayers;             // 0x0047bdc4

// g_scoreBoard (0x00489438): ScoreBoardContainer, pinball/pbscore.h
#include "pinball/pbtabledesc.h"   // TableDesc* g_tableDLL (0x0048940c)
// TBRandom g_random (0x00489a18): pinball/pbrandom.h
// TBBuffer* g_frontBuf / g_backBuf / g_tbCurBuffer: pinball/tbbuffer.h, pinball/pbdraw.h;
// PBTable* g_table: pinball/pbcore.h; PBMap* g_map: pinball/pbmap.h.
extern int g_demoTime;               // 0x0047c054: timeGetTime() when the idle main menu starts the demo
extern unsigned int g_logicDivisor;  // 0x0047b76c: ms per physics tick ("Logic Divisor")
extern int g_tbKeyChar;              // 0x0048aa24: character of the key pressed this frame

// ---- pbinit.cpp ----
bool __fastcall PBInit();                        // 0x00426720
void __fastcall PBInit_FreeTable();              // 0x00428680

// ---- pbint package (interface screens) ----
int __fastcall PBIntMain_Run();                  // 0x0040d4f0
int __fastcall PBIntPrefs_Run();                 // 0x0040fc60 (returns bool)
void __fastcall PBIntPrefsAdv_Run();             // 0x00411390
void __fastcall HighScores();                  // 0x0040aee0
int __fastcall PBIntVault_Run();                 // 0x00412070
void __fastcall PBIntHint_Run(const char* name); // 0x0040c950
void __fastcall IntroAnim1();                  // 0x004118d0
void __fastcall FreeShell();                  // 0x004138d0
void __fastcall InitShell();                  // 0x00413770
bool __fastcall PBTableSelected();               // 0x00425bb0

// ---- other packages ----
void __fastcall PBDraw_Message(int a);            // 0x00416610
void __fastcall PBPauseClocks(bool a);           // 0x0042d340

// ---- Toolbox ----
class TBReleasable {
public:
    virtual void Release();
};
class TBAnim {
public:
    virtual void Release();
    void SetId(int id);              // 0x00431970
    bool GetFrameRect(unsigned int frame, int* rect);   // 0x00431830
};
TBAnim* __fastcall TBAnim_Load(const char* name, void* x);        // 0x00431100
class TBBitmapTable {
public:
    virtual void Release();
    void Select(int i);              // 0x00433790
};
TBBitmapTable* __fastcall TBBitmapTable_Load(const char* name, void* pal);   // 0x00433630
extern void* g_tbBitmapOption;       // 0x00489b04: TBSetBitmapOption value (image load flags / palette)
char* __fastcall TBStrCpy(char* dst, const char* src);   // 0x00433110
void __fastcall TBSound_Load(int id);            // 0x00441290
void __fastcall TBSound_Play(int id, int a, int b, int c, int vol, int d);  // 0x004411d0
void __fastcall TBSound_Stop(int id);            // 0x00441210
int __fastcall TBSound_IsPlaying(int id);        // 0x00441250
void __fastcall TBSound_Unload(int id);          // 0x004412b0
void __fastcall TBSoundIdle();                    // 0x004375d0
int __cdecl TBMsgBox(int type, const char* caption, const char* fmt, ...);   // 0x0044e310
int __fastcall TBPumpMessages(int a, int b);   // 0x00435ae0
char* __fastcall TBStrCat(char* dst, const char* src);   // 0x00433170
// 0x004094c0 (pbint package): modal message box; returns button id.
int __fastcall PBMessageBox(const char* text, const char* btn1, const char* btn2, const char* btn3, const char* font, int flags);

// ---- pbtimer.cpp range ----
void __fastcall PBQuit();            // 0x00429130

// ---- pbutil.cpp ----
// 0x0042e390: if (!cond) show "Internal error." box; fatal -> terminate.  Always returns false.
bool __fastcall PBAssert(bool cond, bool fatal, const char* file, int line, const char* msg);
// 0x0042e4b0: vsprintf into a static 512-byte buffer.
char* __cdecl PBFormat(const char* fmt, ...);
// 0x0042e4d0
void __fastcall PBError(const char* msg, bool fatal);
// 0x0042d2d0 (pbsupt.cpp)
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
