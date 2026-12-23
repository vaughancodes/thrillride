// pbtimer.cpp: one-shot timer callbacks (100 slots) plus game-loop / shutdown code.
// Timers run on g_curTime (ms), which only advances while the game isn't paused. A timer id is
// (serial << 16) | slot, so an id kept after its timer fired or was killed won't hit the
// slot's next user. Also here: the front-end loop (PBMainLoop), the in-game frame loop
// (PBPlayGame), menu commands, quit, and per-frame flipper/button input.
#include <windows.h>
#include <stdlib.h>
#include "pinball/pbsys.h"

#include "pinball/tbbuffer.h"
#include "pinball/tbddbuffer.h"     // TBDDBuffer g_ddBuffer, ShutdownDirectDraw
#include "pinball/pbmap.h"           // PBMap g_map; pbcore.h: PBBall g_balls, PBFlipper g_flippers, PBTable g_table

extern TBBuffer* g_frontBuf;         // 0x00489424
extern TBBuffer* g_backBuf;          // 0x00489428

#define PBTIMER_FILE "D:\\PB\\GAME\\Source\\pbtimer.cpp"
#define MAX_TIMERS 100

typedef void (__cdecl* TimerFn0)();
typedef void (__cdecl* TimerFn1)(int);
typedef void (__cdecl* TimerFn2)(int, int);

struct PBTimer {
    int expire;        // +0x00 g_curTime at which it fires; 0 = free, -1 = firing
    TimerFn0 fn0;      // +0x04  only one of the three is set
    TimerFn1 fn1;      // +0x08
    TimerFn2 fn2;      // +0x0c
    int cbArg1;        // +0x10
    int cbArg2;        // +0x14
};

static int s_timerSerial[MAX_TIMERS];   // 0x0047b450  1..0x7fff per slot, bumped on each alloc
static PBTimer* s_timers;               // 0x0047b5e0
static bool s_badTimerIndex;            // 0x0047b5e4
static bool s_staleTimerId;             // 0x0047b5e5

// id -> slot, or 0 (and a debug flag set) if the id is bad or stale.
// FUNCTION: PINBALL 0x00428960
PBTimer* __fastcall PBTimer_Lookup(int id)
{
    int idx = id & 0xffff;
    if (idx > 0 && idx <= MAX_TIMERS) {  // note <=: slot 100 is past the end (never handed out)
        if (((id >> 16) & 0xffff) != s_timerSerial[idx]) {
            s_staleTimerId = true;
            return 0;
        }
        return &s_timers[idx];
    }
    s_badTimerIndex = true;
    return 0;
}

// FUNCTION: PINBALL 0x004289b0
PBTimer* __fastcall PBTimer_AllocSlot(int* id)
{
    for (int i = 1; i < MAX_TIMERS; i++) {   // slot 0 unused so a valid id is never 0
        if (s_timers[i].expire == 0) {
            s_timerSerial[i] = (s_timerSerial[i] + 1) & 0x7fff;
            if (s_timerSerial[i] == 0)
                s_timerSerial[i] = 1;
            *id = (s_timerSerial[i] << 16) | i;
            return &s_timers[i];
        }
    }
    *id = 0;
    return 0;
}

// FUNCTION: PINBALL 0x00428a20
void __fastcall PBTimer_Init()
{
    if (!s_timers) {
        s_timers = (PBTimer*)TBMemAlloc(MAX_TIMERS * sizeof(PBTimer), 1);
        PBAssert(s_timers != 0, true, PBTIMER_FILE, 0x8d, PB_OUT_OF_MEM);
    }
}

// FUNCTION: PINBALL 0x00428a60
void __fastcall PBTimer_Shutdown()
{
    if (s_timers) {
        TBMemFree(s_timers);
        s_timers = 0;
    }
}

// Push every pending timer back by delta ms (used after a pause).
// FUNCTION: PINBALL 0x00428a80
void __fastcall PBTimer_Adjust(int delta)
{
    for (int i = 0; i < MAX_TIMERS; i++) {
        if (s_timers[i].expire != 0 && s_timers[i].expire != -1)
            s_timers[i].expire += delta;
    }
}

// FUNCTION: PINBALL 0x00428ab0
void __fastcall PBTimer_Update()
{
    int now = g_curTime;
    for (int i = 0; i < MAX_TIMERS; i++) {
        PBTimer* t = &s_timers[i];
        if (t->expire != 0 && t->expire < now) {
            t->expire = -1;              // busy while the callback runs, so it can't be reallocated
            if (t->fn0)
                t->fn0();
            else if (t->fn1)
                t->fn1(t->cbArg1);
            else if (t->fn2)
                t->fn2(t->cbArg1, t->cbArg2);
            if (t->expire == -1)         // callback may have re-armed or killed it
                t->expire = 0;
        }
    }
}

// PBTimer_Set*: fire fn once, secs from now. Return the timer id (0 if all slots are busy).
// FUNCTION: PINBALL 0x00428b20
int __fastcall PBTimer_Set(TimerFn0 fn, float secs)
{
    int id;
    PBTimer* t = PBTimer_AllocSlot(&id);
    if (!t)
        return 0;
    memset(t, 0, sizeof(PBTimer));
    t->expire = g_curTime - (int)(secs * -1000.0f);   // = now + secs in ms
    t->fn0 = fn;
    return id;
}

// FUNCTION: PINBALL 0x00428b70
int __fastcall PBTimer_Set1(TimerFn1 fn, int arg, float secs)
{
    int id;
    PBTimer* t = PBTimer_AllocSlot(&id);
    if (!t)
        return 0;
    memset(t, 0, sizeof(PBTimer));
    t->expire = g_curTime - (int)(secs * -1000.0f);
    t->fn1 = fn;
    t->cbArg1 = arg;
    return id;
}

// FUNCTION: PINBALL 0x00428bd0
int __fastcall PBTimer_Set2(float secs, TimerFn2 fn, int cbArg1, int cbArg2)
{
    int id;
    PBTimer* t = PBTimer_AllocSlot(&id);
    if (!t)
        return 0;
    memset(t, 0, sizeof(PBTimer));
    t->expire = g_curTime - (int)(secs * -1000.0f);
    t->fn2 = fn;
    t->cbArg1 = cbArg1;
    t->cbArg2 = cbArg2;
    return id;
}

// FUNCTION: PINBALL 0x00428c30
int __fastcall PBTimer_SecondsLeft(int id)
{
    if (!id)
        return 0;
    PBTimer* t = PBTimer_Lookup(id);
    if (!t)
        return 0;
    if (t->expire - g_curTime <= 0)
        return 0;
    return (t->expire - g_curTime) / 1000;
}

// FUNCTION: PINBALL 0x00428c70
void __fastcall PBTimer_ClearAll()
{
    if (s_timers)
        memset(s_timers, 0, MAX_TIMERS * sizeof(PBTimer));
}

// FUNCTION: PINBALL 0x00428c90
void __fastcall PBTimer_Kill(int id)
{
    PBTimer* t = PBTimer_Lookup(id);
    if (t)
        memset(t, 0, sizeof(PBTimer));
}

int __fastcall PBPlayGame();
void __fastcall PBUpdateMenu();

// Front end: init, CD check, then loop on the main menu until it returns 0 (quit).
// Main menu results: 2 = preferences (1 from there = advanced prefs), 3 = high scores,
// 4 = vault (-2 = show the TBL6MAIN hints), anything else = play the selected table.
// FUNCTION: PINBALL 0x00428cb0
void __fastcall PBMainLoop()
{
    if (!PBInit())
        return;
    if (!PBCheckCD("THRILLRIDE", true)) {
        PBQuit();
        return;
    }
    PBUpdateMenu();
    IntroAnim1();
    for (;;) {
    top:
        int r = PBIntMain_Run();
        if (r == 0)
            break;
        switch (r) {
        case 2:
            while (PBIntPrefs_Run() == 1)
                PBIntPrefsAdv_Run();
            break;
        case 3:
            HighScores();
            g_exitCode = 0;
            continue;
        case 4:
            if (PBIntVault_Run() == -2) {
                do {
                    PBIntHint_Run("TBL6MAIN");
                } while (PBIntVault_Run() == -2);
                g_exitCode = 0;
                continue;
            }
            break;
        default:
            if (PBTableSelected()) {
              do {
                FreeShell();
                int g = PBPlayGame();    // returns the g_exitCode exit code (PBPause sets most of them)
                g_paused = false;
                InitShell();
                switch (g) {
                case 3:
                    g_exitCode = 0;
                case 5:
                    PBInit_FreeTable();
                    continue;
                case 7:                  // game ended (menu, Esc or auto-play stopped)
                    g_exitCode = 0;
                    PBInit_FreeTable();
                    if (g_newHighScore) {
                        if (!g_demoMode)
                            HighScores();
                        g_newHighScore = false;
                        g_exitCode = 0;
                        goto top;
                    }
                    break;
                }
                break;
              } while (PBTableSelected());
            }
            break;
        }
        g_exitCode = 0;
    }
    PBQuit();
}

// Deferred redraw request (g_needRedraw): repaint and resume the clocks unless still paused.
// FUNCTION: PINBALL 0x00428df0
void __fastcall PBCheckPendingRedraw()
{
    if (g_needRedraw) {
        g_needRedraw = false;
        if (!g_paused) {
            PBDraw_Message(-1);
            PBPauseClocks(false);
        }
    }
}

static bool s_perfInit;             // 0x0047b5ec
static DWORD s_perfFreq;            // 0x0047b5f0

// Returns timeGetTime() ms; secs (optional) gets a high-resolution time in seconds from the
// performance counter, if it exists and its frequency fits in 32 bits.
// FUNCTION: PINBALL 0x00428e20
DWORD __fastcall PBGetTime(double* secs)
{
    LARGE_INTEGER li;
    if (!s_perfInit) {
        s_perfInit = true;
        if (QueryPerformanceFrequency(&li) && li.LowPart && !li.HighPart)
            s_perfFreq = li.LowPart;
    }
    DWORD ms = timeGetTime();
    if (secs) {
        if (s_perfFreq && QueryPerformanceCounter(&li)) {
            *secs = (double)li.QuadPart / (double)s_perfFreq;
            return ms;
        }
        *secs = (double)ms * 0.001;
    }
    return ms;
}

// FUNCTION: PINBALL 0x00428ed0
double __fastcall PBGetSeconds()
{
    double secs = 0;
    PBGetTime(&secs);
    return secs;
}

void __fastcall PBPause(int msgId);             // 0x00429320
void __fastcall TBHotspotDispatch(int a);               // 0x004383c0
void __fastcall TBHotspotRedraw(int a, int b);        // 0x00438730
void __fastcall PBReadControls(bool a);         // 0x004296c0
void __fastcall PBCheatKey(int a, int b, int c, int d);   // 0x0042d400
void __fastcall PBPlunger_Update(bool a);     // 0x0042b300
void __fastcall PhysicsSteps(unsigned int ticks);   // 0x00406ff0
void __fastcall PBAutoPlay();
void __fastcall PlayAmbient();   // 0x00415100
void __fastcall PBLight_Update();   // 0x00417790
void __fastcall PBObj_UpdateAnims();   // 0x00417e90
void __fastcall DrawBalls();   // 0x00402e40
void __fastcall DrawFlippers();   // 0x004045f0
void __fastcall PBUpdateCursor();
void __fastcall PBAnim_UpdateAll();   // 0x00415220
void __fastcall PBSparkle_UpdateAll();   // 0x004158f0
void __fastcall PBInit_EndBall();   // 0x00426cf0
bool __fastcall PBApi_ReloadTable();   // 0x00425a20
void __fastcall PBNudgeUpdate();   // 0x0042ac90
void __fastcall PBDraw_Flush();   // 0x00415dc0
void __fastcall PBInit_UpdateSound();
void __fastcall RestoreSavedBall();   // 0x00402410

// In-game loop, until a non-zero g_exitCode (exit code) or WM_QUIT. Game logic runs in whole
// ticks of g_logicDivisor ms; PhysicsSteps (physics) gets the elapsed ticks, at most 5 per frame
// so a long stall doesn't explode the simulation. While paused (g_paused) only the screen
// is kept up.
// FUNCTION: PINBALL 0x00428f00
int __fastcall PBPlayGame()
{
    unsigned int lastTick = 0;
    DWORD start = PBGetTime(0);
    while (TBPumpMessages(0, 1)) {
        if (!g_paused && !g_needRedraw)
            g_curTime = PBGetTime(0);    // game clock freezes while paused
        if (g_demoMode && (g_tbMouseLeft || g_tbMouseRight)) {   // auto-play ("GO" cheat): a flipper key ends it
            g_demoMode = false;
            g_demoTime = 0;
            TBBuffer::SetCurrent(g_backBuf);
            g_tbCurBuffer->SetClipRect(0, 0, g_tbCurBuffer->width, g_tbCurBuffer->height);
            g_backBuf->Clear(0);
            g_frontBuf->Clear(0);
            g_backBuf->UpdateAll();
            g_exitCode = 7;
        }
        if (g_tbKeyCode == 0x1b && g_table)
            PBPause(0x9cc8);             // Esc = the end-game menu command
        if (g_exitCode)
            return g_exitCode;
        unsigned int tick = (g_curTime - start) / g_logicDivisor;
        unsigned int steps = tick - lastTick;
        if (steps > 5)
            steps = 5;
        if (tick != lastTick || g_paused || g_needRedraw) {
            lastTick = tick;
            TBSoundIdle();
            TBHotspotDispatch(0);
            TBHotspotRedraw(0, 0);
            if (g_table) {
                PBReadControls(true);
                PBCheatKey(g_tbKeyChar, g_tbKeyCode, 1, 1);
                if (g_paused) {
                    PBUpdateCursor();
                    PBDraw_Flush();
                    DrawFlippers();
                    start = 0;           // resync the tick count on resume
                    lastTick = 0;
                } else {
                    if (g_tableDLL->Update)
                        g_tableDLL->Update();
                    PBPlunger_Update(false);
                    PhysicsSteps(steps);
                    PBAutoPlay();
                    PlayAmbient();
                    PBLight_Update();
                    PBTimer_Update();
                    PBObj_UpdateAnims();
                    DrawBalls();
                    DrawFlippers();
                    PBUpdateCursor();
                    PBAnim_UpdateAll();
                    PBSparkle_UpdateAll();
                    PBInit_EndBall();
                    if (g_exitCode)
                        return g_exitCode;
                    if (!PBApi_ReloadTable()) {
                        PBNudgeUpdate();
                        g_map->Update();
                        PBDraw_Flush();
                        g_scoreBoard->Update();
                        g_scoreBoard->Draw();
                        PBInit_UpdateSound();
                        PBCheckPendingRedraw();
                        RestoreSavedBall();
                    }
                }
            }
        }
    }
    return 0;
}

class PBText {
public:
    ~PBText();                  // DECOMP: out of line (folds to the empty 0x00402040)
};
extern PBText* g_text;              // 0x00489440
extern TBReleasable* g_wallpaper;    // 0x00489444
extern void* g_shellPal;             // 0x00489448
struct TBColorMapEntry;
class TBColorMap { public: static TBColorMapEntry* s_map; };   // 0x0048a5bc (toolbox/tbfont.cpp)
extern void* g_poolBuffer; // 0x0047b100
extern HGDIOBJ g_tbHPalette;        // 0x00489b0c
static bool s_quitting;              // 0x0047b5f4

void __fastcall ShutdownInput();   // 0x00408350
void __fastcall TBSound_Stop(int id);        // 0x00441210 (-1: all)
void __fastcall PB_424ef0(int a, int b);
void __fastcall SetFadeImage(int which, TBBuffer* img);   // 0x0042ca50 (pbsupt.cpp)
void __fastcall TBSoundCloseAll();           // 0x00441170
void __fastcall TBWindowDestroy(HWND wnd);   // 0x004340d0
void __fastcall SaveSettings(bool a);   // 0x00412ed0
void __fastcall TBStrings_Remove(int id);    // 0x004373c0 TBStrings::Remove
void __fastcall PBDraw_Free();   // 0x00415c50
void __fastcall ShutdownFlippers();   // 0x00404c60
void __fastcall PB_424ef0b();
void __fastcall PBLight_Init();   // 0x00417680
void __fastcall PBAnim_Free();   // 0x004151d0
void __fastcall PBSparkle_Free();   // 0x00415b80
void __fastcall PBInit_FreeCommon();
void __fastcall PBGame_FreeBuffers();
void __fastcall TBAtomFreeAll();             // 0x0044d060
void __fastcall TBDirty_Reset();             // 0x00441e20 TBDirty::Reset

// Tear everything down in roughly reverse init order, then exit(0). Safe to call twice.
// FUNCTION: PINBALL 0x00429130
void __fastcall PBQuit()
{
    if (s_quitting)
        return;
    s_quitting = true;
    ShutdownInput();
    delete g_text;
    g_text = 0;
    FreeShell();
    if (g_wallpaper)
        g_wallpaper->Release();
    g_wallpaper = 0;
    TBSound_Stop(-1);                       // stop all sounds
    PB_424ef0(0, 0);
    delete g_scoreBoard;
    delete g_ddBuffer;
    g_ddBuffer = 0;
    TBDDBuffer::ShutdownDirectDraw();
    delete g_backBuf;
    delete g_frontBuf;
    g_scoreBoard = 0;
    g_backBuf = 0;
    g_frontBuf = 0;
    SetFadeImage(1, 0);
    SetFadeImage(2, 0);
    if (g_shellPal)
        delete g_shellPal;
    g_shellPal = 0;
    TBSoundCloseAll();
    if (g_tbHwnd) {
        TBWindowDestroy(g_tbHwnd);
        g_tbHwnd = 0;
    }
    SaveSettings(true);
    TBStrings_Remove(1000);
    TBStrings_Remove(2000);
    PBInit_FreeTable();
    PBDraw_Free();
    ShutdownFlippers();
    PBTimer_Shutdown();
    PB_424ef0b();
    PBLight_Init();
    PBLight_Init();
    PBAnim_Free();
    PBSparkle_Free();
    if (g_balls)
        TBMemFree(g_balls);
    g_balls = 0;
    PBInit_FreeCommon();
    PBGame_FreeBuffers();
    TBAtomFreeAll();
    if (TBColorMap::s_map)
        delete TBColorMap::s_map;
    TBColorMap::s_map = 0;
    if (g_poolBuffer)
        TBMemFree(g_poolBuffer);
    g_poolBuffer = 0;
    if (g_tbHPalette)
        DeleteObject(g_tbHPalette);
    g_tbHPalette = 0;
    TBDirty_Reset();
    exit(0);
}

// FUNCTION: PINBALL 0x00429300
void __fastcall PBFatalExit()
{
    TBSoundCloseAll();
    MessageBoxA(0, "A fatal internal error has occured.  The program has been terminated.", "Fatal Error:", MB_ICONHAND);
    abort();
}

extern bool g_musicOn; // 0x0047b610 ambient sound on
extern bool g_soundOn; // 0x0047b611 sound effects on
extern bool g_voiceOn; // 0x0047b612 music on
extern bool g_gameOver; // 0x0047bb93
extern int g_ambientSound; // 0x0047c058 current ambient sound
extern int g_overlayBuf;             // 0x00489430 (TBBuffer*; only tested here)
bool __fastcall ConfirmAbortGame();   // 0x00413d00
bool __fastcall ConfirmExit();   // 0x00413d30
void __fastcall PBInit_FlushMusic();
void __fastcall PBInit_ClearQueuedSounds();
void __fastcall PBInit_DefaultAmbient(bool a);
void __fastcall PBSaveGame();   // 0x00425df0
bool __fastcall PBLoadGame();   // 0x00425fc0
void __fastcall Credits();   // 0x00408d50

// Window menu command (WM_COMMAND ids 0x9cba..0x9cc9); most set g_exitCode to leave the game
// loop. ConfirmAbortGame/ConfirmExit are the "are you sure" confirm dialogs.
// FUNCTION: PINBALL 0x00429320
void __fastcall PBPause(int cmd)
{
    switch (cmd) {
    case 0x9cc5:
        if (ConfirmAbortGame()) {
            PBInit_FlushMusic();
            PBInit_ClearQueuedSounds();
            g_exitCode = 5;
        }
        break;
    case 0x9cc4:
        if (!g_table || g_gameOver || ConfirmAbortGame())
            g_exitCode = 3;
        break;
    case 0x9cc7:
        PBInit_FlushMusic();
        PBInit_ClearQueuedSounds();
        PBSaveGame();
        break;
    case 0x9cc6:
        PBInit_FlushMusic();
        PBInit_ClearQueuedSounds();
        if (!g_table) {
            g_exitCode = 6;
            break;
        }
        if (ConfirmAbortGame() && PBLoadGame())
            g_exitCode = 0;
        break;
    case 0x9cc8:                         // end the current game
        if (ConfirmAbortGame()) {
            TBBuffer::SetCurrent(g_backBuf);
            g_tbCurBuffer->SetClipRect(0, 0, g_tbCurBuffer->width, g_tbCurBuffer->height);
            g_backBuf->Clear(0);
            g_frontBuf->Clear(0);
            g_backBuf->UpdateAll();
            g_exitCode = 7;
            PBInit_FreeTable();
        }
        break;
    case 0x9cc9:                         // exit
        if (ConfirmExit()) {
            if (g_overlayBuf)
                g_exitCode = 1;
            else
                PBQuit();
        }
        break;
    case 0x9cba:                         // toggle ambient sound
        if (g_musicOn) {
            g_musicOn = false;
            TBSound_Stop(g_ambientSound);
        } else {
            g_musicOn = true;
            if (!g_table)
                PBInit_DefaultAmbient(false);
        }
        break;
    case 0x9cbc:                         // toggle music
        if (g_voiceOn) {
            g_voiceOn = false;
            PBInit_FlushMusic();
        } else {
            g_voiceOn = true;
        }
        break;
    case 0x9cbb:                         // toggle sound effects
        g_soundOn = !g_soundOn;
        break;
    case 0x9cbe:
        Credits();
        break;
    case 0x9cc1:
        PBShellOpen("ReadMe.txt", true, false, true);
        break;
    case 0x9cc2:
        PBLaunchBrowser("http://www.sierra.com/attractions/titles/thrillride/");
        break;
    default:
        PB_424ef0b();
        break;
    }
}

int s_cursorIdle;                    // 0x0047b5e8
extern bool g_fullScreen; // 0x0047b741
#include "pinball/pbplayer.h"        // PBPlayer, g_curPlayerRec
extern bool g_restoredGame; // 0x0047c051
extern bool g_endOfBall; // 0x0047bb90
extern bool g_inMainMenu;            // 0x00477fd0
extern bool g_ngActive;              // 0x00477ff4
void __fastcall TBInput_SetCursor(int id, int prio); // 0x00437980 TBInput::SetCursor
void __fastcall UpdateMenuBar();   // 0x00414fe0
int __fastcall CountBalls();   // 0x00402820
void __fastcall PBStub_424ef0(int a);

// Per-frame cursor upkeep: the mouse cursor is hidden after 40 idle frames while playing.
// FUNCTION: PINBALL 0x00429520
void __fastcall PBUpdateCursor()
{
    TBInput_SetCursor(-1, -1);
    TBInput_SetCursor(0, 0);
    if (!g_paused) {
        if (s_cursorIdle < 40)
            s_cursorIdle++;
        else
            SetCursor(0);
    }
    if (g_fullScreen)
        UpdateMenuBar();
}

// Sync the window menu's check marks and enabled items with the current state.
// FUNCTION: PINBALL 0x00429570
void __fastcall PBUpdateMenu()
{
    HMENU menu = GetMenu(g_tbHwnd);
    if (!menu)
        return;
    CheckMenuItem(menu, 0x9cba, g_musicOn ? MF_CHECKED : MF_UNCHECKED);
    CheckMenuItem(menu, 0x9cbb, g_soundOn ? MF_CHECKED : MF_UNCHECKED);
    CheckMenuItem(menu, 0x9cbc, g_voiceOn ? MF_CHECKED : MF_UNCHECKED);
    bool disable = false;
    if (!g_table || !g_curPlayerRec || CountBalls() || g_gameOver || g_restoredGame || g_endOfBall)
        disable = true;
    EnableMenuItem(menu, 0x9cc8, !g_table);
    BOOL en = g_table || g_inMainMenu || g_ngActive;
    EnableMenuItem(menu, 0x9cc6, !en);
    en = g_table || g_inMainMenu;
    EnableMenuItem(menu, 0x9cc4, !en);
    EnableMenuItem(menu, 0x9cc5, !g_table);
    EnableMenuItem(menu, 0x9cc7, disable ? MF_GRAYED : MF_ENABLED);
    PBStub_424ef0(-1);
}

// Key / joystick configuration (0x0047b6c4..)
extern int g_keyCenterNudge;              // 0x0047b6c4
extern int g_keyLeftNudge;                // 0x0047b6c8
extern int g_keyRightNudge;               // 0x0047b6cc
extern int g_keyLeft;                // 0x0047b6d0
extern int g_keyRight;               // 0x0047b6d4
extern int g_keyPlunger;                // 0x0047b6d8
extern int g_useJoystick;            // 0x0047b6dc
extern int g_joyButtons[2][6];       // 0x0047b6e0
extern bool g_useShiftKeys;              // 0x0047b740
extern int g_joyCount;               // 0x00476c1c

extern int g_curPlayer; // 0x0047bdc8 current player index
extern int g_btnPlunger;                // 0x0047bba8
extern int g_btnLeft;                // 0x0047bbac
extern int g_btnRight;               // 0x0047bbb0
extern int g_btnLeftNudge;                // 0x0047bbb4
extern int g_btnRightNudge;               // 0x0047bbb8
extern int g_btnCenterNudge;              // 0x0047bbbc
extern int g_tbMouseMiddle;          // 0x0048aa08 (third of the Toolbox mouse-button states)
extern char g_cheatBuf[];            // 0x0046f6a2 cheat code being typed (pbsupt.cpp s_cheatBuf)
void __fastcall PollJoysticks();   // 0x00408480
void __fastcall PollKeyboard();   // 0x004083c0
bool __fastcall LeftShiftDown();   // 0x00408440
bool __fastcall RightShiftDown();   // 0x00408450
bool __fastcall PBJoyButton(int joy, int button);   // 0x004085c0

static inline bool IsKeyDown(int vk)
{
    return (GetAsyncKeyState(vk) & 0x8000) || (GetKeyState(vk) & 0x8000);
}

// Read the player's controls into the g_btn* states: keyboard (or mouse buttons for the
// flippers), then the joystick buttons as a fallback. With two joysticks each player uses
// their own (alternating if the player count differs). demo = also accept the window-message
// flipper flags (g_tbMouseLeft/04). Nothing is read in auto-play; launch/tilt/nudge are blocked
// while a cheat code is being typed.
// FUNCTION: PINBALL 0x004296c0
void __fastcall PBReadControls(bool demo)
{
    if (g_demoMode)
        return;
    int joy = 0;
    bool haveJoy = false;
    if (g_useJoystick) {
        PollJoysticks();
        if (g_joyCount > 0) {
            haveJoy = true;
            if (g_joyCount > 1) {
                joy = g_curPlayer;
                if (g_joyCount != g_numPlayers)
                    joy %= 2;
            }
        }
    }
    if (g_useShiftKeys) {
        PollKeyboard();
        g_btnLeft = LeftShiftDown();
        g_btnRight = RightShiftDown();
    } else {
        g_btnLeft = IsKeyDown(g_keyLeft);
        g_btnRight = IsKeyDown(g_keyRight);
    }
    if (!g_btnLeft) {
        if (demo && g_tbMouseLeft) {
            g_btnLeft = 1;
        } else {
            g_btnLeft = 0;
            if (haveJoy)
                g_btnLeft = PBJoyButton(joy, g_joyButtons[joy][0]);
        }
    }
    if (!g_btnRight) {
        if (demo && g_tbMouseRight) {
            g_btnRight = 1;
        } else {
            g_btnRight = 0;
            if (haveJoy)
                g_btnRight = PBJoyButton(joy, g_joyButtons[joy][1]);
        }
    }
    g_btnPlunger = IsKeyDown(g_keyPlunger);
    if (!g_btnPlunger) {
        if (demo && g_tbMouseLeft && g_tbMouseRight && !CountBalls()) {
            g_btnPlunger = 1;
        } else {
            g_btnPlunger = 0;
            if (demo && g_tbMouseMiddle && !CountBalls()) {
                g_btnPlunger = 1;
            } else {
                g_btnPlunger = 0;
                if (haveJoy)
                    g_btnPlunger = PBJoyButton(joy, g_joyButtons[joy][2]);
            }
        }
    }
    g_btnLeftNudge = IsKeyDown(g_keyLeftNudge);
    if (!g_btnLeftNudge && haveJoy)
        g_btnLeftNudge = PBJoyButton(joy, g_joyButtons[joy][3]);
    g_btnCenterNudge = IsKeyDown(g_keyCenterNudge);
    if (!g_btnCenterNudge && haveJoy)
        g_btnCenterNudge = PBJoyButton(joy, g_joyButtons[joy][4]);
    g_btnRightNudge = IsKeyDown(g_keyRightNudge);
    if (!g_btnRightNudge && haveJoy)
        g_btnRightNudge = PBJoyButton(joy, g_joyButtons[joy][5]);
    if (strlen(g_cheatBuf)) {
        g_btnRightNudge = 0;
        g_btnCenterNudge = 0;
        g_btnLeftNudge = 0;
    }
}

extern bool g_tilted; // 0x0047bb95
static int s_rightFlipTime;          // 0x0047b5f8
static int s_leftFlipTime;           // 0x0047b5fc
static int s_launchTime;             // 0x0047b600

// Auto-play ("GO" cheat): fake the inputs. Flip a flipper when a ball's screen rect
// overlaps its zone (50% chance per frame), release after 200 ms; rare random
// launch/tilt/nudge; while CountBalls() is below the table DLL's +0x58 limit, pulse the
// both-flippers button every 500 ms.
// FUNCTION: PINBALL 0x00429a10
void __fastcall PBAutoPlay()
{
    if (!g_demoMode)
        return;
    if (CountBalls() < g_tableDLL->maxSavedBalls) {
        if (g_curTime > s_launchTime) {
            s_launchTime = g_curTime + 500;
            g_btnPlunger = 0;
        } else {
            g_btnPlunger = 1;
        }
    }
    g_btnCenterNudge = 0;
    g_btnLeftNudge = 0;
    g_btnRightNudge = 0;
    if (g_random.Rand(2000) == 0)
        g_btnCenterNudge = 1;
    else if (g_random.Rand(2000) == 0)
        g_btnLeftNudge = 1;
    else if (g_random.Rand(2000) == 0)
        g_btnRightNudge = 1;
    if (g_btnLeft && (unsigned)g_curTime > (unsigned)(s_leftFlipTime + 200))
        g_btnLeft = 0;
    if (g_btnRight && (unsigned)g_curTime > (unsigned)(s_rightFlipTime + 200))
        g_btnRight = 0;
    for (int i = 0; i < g_numFlippers; i++) {
        PBFlipper* z = g_flippers[i];
        for (int j = 0; j < 16; j++) {
            PBBall* b = &g_balls[j];
            if (b->m_active && b->m_rect.x + b->m_rect.w >= z->m_rect.x && b->m_rect.x <= z->m_rect.x + z->m_rect.w
                && b->m_rect.y + b->m_rect.h >= z->m_rect.y && b->m_rect.y <= z->m_rect.y + z->m_rect.h
                && g_random.Rand(2) == 0 && !g_tilted) {
                if (z->m_left) {             // +0x115 set: press the RIGHT button (pbcore.h: left/right may be swapped)
                    if (!g_btnRight) {
                        g_btnRight = 1;
                        s_rightFlipTime = g_curTime;
                    }
                } else {
                    if (!g_btnLeft) {
                        g_btnLeft = 1;
                        s_leftFlipTime = g_curTime;
                    }
                }
                break;
            }
        }
    }
}
