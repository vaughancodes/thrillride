// pbtimer.cpp: one-shot timer callbacks (100 slots) plus game-loop / shutdown code.
// Timers run on g_curTime (ms), which only advances while the game isn't paused. A timer id is
// (serial << 16) | slot, so an id kept after its timer fired or was killed won't hit the
// slot's next user. Also here: the front-end loop (PBMainLoop), the in-game frame loop
// (PBPlayGame), menu commands, quit, and per-frame flipper/button input.
#include <windows.h>
#include <stdlib.h>
#include "pinball/pbsys.h"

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
    int arg1;          // +0x10
    int arg2;          // +0x14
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
        s_timers = (PBTimer*)TBMalloc(MAX_TIMERS * sizeof(PBTimer), 1);
        PBAssert(s_timers != 0, true, PBTIMER_FILE, 0x8d, PB_OUT_OF_MEM);
    }
}

// FUNCTION: PINBALL 0x00428a60
void __fastcall PBTimer_Shutdown()
{
    if (s_timers) {
        TBFree(s_timers);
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
                t->fn1(t->arg1);
            else if (t->fn2)
                t->fn2(t->arg1, t->arg2);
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
    t->arg1 = arg;
    return id;
}

// FUNCTION: PINBALL 0x00428bd0
int __fastcall PBTimer_Set2(float secs, TimerFn2 fn, int arg1, int arg2)
{
    int id;
    PBTimer* t = PBTimer_AllocSlot(&id);
    if (!t)
        return 0;
    memset(t, 0, sizeof(PBTimer));
    t->expire = g_curTime - (int)(secs * -1000.0f);
    t->fn2 = fn;
    t->arg1 = arg1;
    t->arg2 = arg2;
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
void __fastcall PBTimer_429570();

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
    PBTimer_429570();
    PBInt_4118d0();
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
            PBInt_40aee0();
            g_4893f8 = 0;
            continue;
        case 4:
            if (PBIntVault_Run() == -2) {
                do {
                    PBIntHint_Run("TBL6MAIN");
                } while (PBIntVault_Run() == -2);
                g_4893f8 = 0;
                continue;
            }
            break;
        default:
            if (PBTableSelected()) {
              do {
                PBInt_4138d0();
                int g = PBPlayGame();    // returns the g_4893f8 exit code (PBPause sets most of them)
                g_47bb91 = false;
                PBInt_413770();
                switch (g) {
                case 3:
                    g_4893f8 = 0;
                case 5:
                    PBInit_FreeTable();
                    continue;
                case 7:                  // game ended (menu, Esc or auto-play stopped)
                    g_4893f8 = 0;
                    PBInit_FreeTable();
                    if (g_47bbc3) {
                        if (!g_47c052)
                            PBInt_40aee0();
                        g_47bbc3 = false;
                        g_4893f8 = 0;
                        goto top;
                    }
                    break;
                }
                break;
              } while (PBTableSelected());
            }
            break;
        }
        g_4893f8 = 0;
    }
    PBQuit();
}

// Deferred redraw request (g_47bb92): repaint and resume the clocks unless still paused.
// FUNCTION: PINBALL 0x00428df0
void __fastcall PBCheckPendingRedraw()
{
    if (g_47bb92) {
        g_47bb92 = false;
        if (!g_47bb91) {
            PBDraw_416610(-1);
            PBSupt_42d340(false);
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

void __fastcall PBDraw_418db0(PBView* v);       // 0x00418db0
void __fastcall PBDraw_408f80(PBView* v);       // 0x00408f80
void __fastcall PBPause(int msgId);             // 0x00429320
void __fastcall TB_4383c0(int a);               // 0x004383c0
void __fastcall TB_438730(int a, int b);        // 0x00438730
void __fastcall PBTimer_4296c0(bool a);         // 0x004296c0
void __fastcall PBSupt_42d400(int a, int b, int c, int d);   // 0x0042d400
void __fastcall PBInetScore_42b300(bool a);     // 0x0042b300
void __fastcall PBFlip_406ff0(unsigned int ticks);   // 0x00406ff0
void __fastcall PBTimer_429a10();
void __fastcall PB_415100();
void __fastcall PB_417790();
void __fastcall PB_417e90();
void __fastcall PB_402e40();
void __fastcall PB_4045f0();
void __fastcall PBTimer_429520();
void __fastcall PB_415220();
void __fastcall PB_4158f0();
void __fastcall PBInit_426cf0();
bool __fastcall PB_425a20();
void __fastcall PBInetScore_42ac90();
void __fastcall PB_42f4c0(int a);
void __fastcall PB_415dc0();
void __fastcall PBInit_427b20();
void __fastcall PB_402410();

// In-game loop, until a non-zero g_4893f8 (exit code) or WM_QUIT. Game logic runs in whole
// ticks of g_47b76c ms; PBFlip_406ff0 (physics) gets the elapsed ticks, at most 5 per frame
// so a long stall doesn't explode the simulation. While paused (g_47bb91) only the screen
// is kept up.
// FUNCTION: PINBALL 0x00428f00
int __fastcall PBPlayGame()
{
    unsigned int lastTick = 0;
    DWORD start = PBGetTime(0);
    while (TBPumpMessages(0, 1)) {
        if (!g_47bb91 && !g_47bb92)
            g_curTime = PBGetTime(0);    // game clock freezes while paused
        if (g_47c052 && (g_48aa00 || g_48aa04)) {   // auto-play ("GO" cheat): a flipper key ends it
            g_47c052 = false;
            g_47c054 = 0;
            PBDraw_418db0(g_489428);
            g_47b120->Fill(0, 0, g_47b120->m_width, g_47b120->m_height);
            g_489428->SetMode(0);
            g_489424->SetMode(0);
            PBDraw_408f80(g_489428);
            g_4893f8 = 7;
        }
        if (g_48aa14 == 0x1b && g_489408)
            PBPause(0x9cc8);             // Esc = the end-game menu command
        if (g_4893f8)
            return g_4893f8;
        unsigned int tick = (g_curTime - start) / g_47b76c;
        unsigned int steps = tick - lastTick;
        if (steps > 5)
            steps = 5;
        if (tick != lastTick || g_47bb91 || g_47bb92) {
            lastTick = tick;
            TBSoundIdle();
            TB_4383c0(0);
            TB_438730(0, 0);
            if (g_489408) {
                PBTimer_4296c0(true);
                PBSupt_42d400(g_48aa24, g_48aa14, 1, 1);
                if (g_47bb91) {
                    PBTimer_429520();
                    PB_415dc0();
                    PB_4045f0();
                    start = 0;           // resync the tick count on resume
                    lastTick = 0;
                } else {
                    if (g_48940c->OnFrame)
                        g_48940c->OnFrame();
                    PBInetScore_42b300(false);
                    PBFlip_406ff0(steps);
                    PBTimer_429a10();
                    PB_415100();
                    PB_417790();
                    PBTimer_Update();
                    PB_417e90();
                    PB_402e40();
                    PB_4045f0();
                    PBTimer_429520();
                    PB_415220();
                    PB_4158f0();
                    PBInit_426cf0();
                    if (g_4893f8)
                        return g_4893f8;
                    if (!PB_425a20()) {
                        PBInetScore_42ac90();
                        PB_42f4c0(g_48974c);
                        PB_415dc0();
                        g_scoreBoard->Update();
                        g_scoreBoard->Draw();
                        PBInit_427b20();
                        PBCheckPendingRedraw();
                        PB_402410();
                    }
                }
            }
        }
    }
    return 0;
}

class PBObj489440 {
public:
    ~PBObj489440();                  // DECOMP: out of line (folds to the empty 0x00402040)
};
extern PBObj489440* g_489440;
extern TBReleasable* g_489444;
extern void* g_489448;
extern void* g_48a5bc;
extern void* g_47bb58;
extern void* g_47b100;
extern HGDIOBJ g_489b0c;
static bool s_quitting;              // 0x0047b5f4

void __fastcall PB_408350();
void __fastcall PB_441210(int a);
void __fastcall PB_424ef0(int a, int b);
void __fastcall PB_41be30();
void __fastcall PBSupt_42ca50(int a, int* b);
void __fastcall TB_441170();
void __fastcall TB_4340d0(HWND h);
void __fastcall PB_412ed0(bool a);
void __fastcall TB_4373c0(int id);
void __fastcall PB_415c50();
void __fastcall PB_404c60();
void __fastcall PB_424ef0b();
void __fastcall PB_417680();
void __fastcall PB_4151d0();
void __fastcall PB_415b80();
void __fastcall PBInit_426b70();
void __fastcall PBGame_FreeBuffers();
void __fastcall TB_44d060();
void __fastcall TB_441e20();

// Tear everything down in roughly reverse init order, then exit(0). Safe to call twice.
// FUNCTION: PINBALL 0x00429130
void __fastcall PBQuit()
{
    if (s_quitting)
        return;
    s_quitting = true;
    PB_408350();
    delete g_489440;
    g_489440 = 0;
    PBInt_4138d0();
    if (g_489444)
        g_489444->Release();
    g_489444 = 0;
    PB_441210(-1);                       // stop all sounds
    PB_424ef0(0, 0);
    delete g_scoreBoard;
    delete g_48942c;
    g_48942c = 0;
    PB_41be30();
    delete g_489428;
    delete g_489424;
    g_scoreBoard = 0;
    g_489428 = 0;
    g_489424 = 0;
    PBSupt_42ca50(1, 0);
    PBSupt_42ca50(2, 0);
    if (g_489448)
        delete g_489448;
    g_489448 = 0;
    TB_441170();
    if (g_hMainWnd) {
        TB_4340d0(g_hMainWnd);
        g_hMainWnd = 0;
    }
    PB_412ed0(true);
    TB_4373c0(1000);
    TB_4373c0(2000);
    PBInit_FreeTable();
    PB_415c50();
    PB_404c60();
    PBTimer_Shutdown();
    PB_424ef0b();
    PB_417680();
    PB_417680();
    PB_4151d0();
    PB_415b80();
    if (g_47bb58)
        TBFree(g_47bb58);
    g_47bb58 = 0;
    PBInit_426b70();
    PBGame_FreeBuffers();
    TB_44d060();
    if (g_48a5bc)
        delete g_48a5bc;
    g_48a5bc = 0;
    if (g_47b100)
        TBFree(g_47b100);
    g_47b100 = 0;
    if (g_489b0c)
        DeleteObject(g_489b0c);
    g_489b0c = 0;
    TB_441e20();
    exit(0);
}

// FUNCTION: PINBALL 0x00429300
void __fastcall PBFatalExit()
{
    TB_441170();
    MessageBoxA(0, "A fatal internal error has occured.  The program has been terminated.", "Fatal Error:", MB_ICONHAND);
    abort();
}

extern bool g_47b610;                // ambient sound on
extern bool g_47b611;                // sound effects on
extern bool g_47b612;                // music on
extern bool g_47bb93;
extern int g_47c058;                 // current ambient sound
extern int g_489430;
bool __fastcall PB_413d00();
bool __fastcall PB_413d30();
void __fastcall PBInit_427ea0();
void __fastcall PBInit_427d70();
void __fastcall PBInit_427d90(bool a);
void __fastcall PB_425df0();
bool __fastcall PB_425fc0();
void __fastcall PB_408d50();

// Window menu command (WM_COMMAND ids 0x9cba..0x9cc9); most set g_4893f8 to leave the game
// loop. PB_413d00/PB_413d30 are the "are you sure" confirm dialogs.
// FUNCTION: PINBALL 0x00429320
void __fastcall PBPause(int cmd)
{
    switch (cmd) {
    case 0x9cc5:
        if (PB_413d00()) {
            PBInit_427ea0();
            PBInit_427d70();
            g_4893f8 = 5;
        }
        break;
    case 0x9cc4:
        if (!g_489408 || g_47bb93 || PB_413d00())
            g_4893f8 = 3;
        break;
    case 0x9cc7:
        PBInit_427ea0();
        PBInit_427d70();
        PB_425df0();
        break;
    case 0x9cc6:
        PBInit_427ea0();
        PBInit_427d70();
        if (!g_489408) {
            g_4893f8 = 6;
            break;
        }
        if (PB_413d00() && PB_425fc0())
            g_4893f8 = 0;
        break;
    case 0x9cc8:                         // end the current game
        if (PB_413d00()) {
            PBDraw_418db0(g_489428);
            g_47b120->Fill(0, 0, g_47b120->m_width, g_47b120->m_height);
            g_489428->SetMode(0);
            g_489424->SetMode(0);
            PBDraw_408f80(g_489428);
            g_4893f8 = 7;
            PBInit_FreeTable();
        }
        break;
    case 0x9cc9:                         // exit
        if (PB_413d30()) {
            if (g_489430)
                g_4893f8 = 1;
            else
                PBQuit();
        }
        break;
    case 0x9cba:                         // toggle ambient sound
        if (g_47b610) {
            g_47b610 = false;
            PB_441210(g_47c058);
        } else {
            g_47b610 = true;
            if (!g_489408)
                PBInit_427d90(false);
        }
        break;
    case 0x9cbc:                         // toggle music
        if (g_47b612) {
            g_47b612 = false;
            PBInit_427ea0();
        } else {
            g_47b612 = true;
        }
        break;
    case 0x9cbb:                         // toggle sound effects
        g_47b611 = !g_47b611;
        break;
    case 0x9cbe:
        PB_408d50();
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
extern bool g_47b741;
extern int g_489434;
extern bool g_47c051;
extern bool g_47bb90;
extern bool g_477fd0;
extern bool g_477ff4;
void __fastcall TB_437980(int a, int b);
void __fastcall PB_414fe0();
int __fastcall PB_402820();
void __fastcall PBStub_424ef0(int a);

// Per-frame cursor upkeep: the mouse cursor is hidden after 40 idle frames while playing.
// FUNCTION: PINBALL 0x00429520
void __fastcall PBTimer_429520()
{
    TB_437980(-1, -1);
    TB_437980(0, 0);
    if (!g_47bb91) {
        if (s_cursorIdle < 40)
            s_cursorIdle++;
        else
            SetCursor(0);
    }
    if (g_47b741)
        PB_414fe0();
}

// Sync the window menu's check marks and enabled items with the current state.
// FUNCTION: PINBALL 0x00429570
void __fastcall PBTimer_429570()
{
    HMENU menu = GetMenu(g_hMainWnd);
    if (!menu)
        return;
    CheckMenuItem(menu, 0x9cba, g_47b610 ? MF_CHECKED : MF_UNCHECKED);
    CheckMenuItem(menu, 0x9cbb, g_47b611 ? MF_CHECKED : MF_UNCHECKED);
    CheckMenuItem(menu, 0x9cbc, g_47b612 ? MF_CHECKED : MF_UNCHECKED);
    bool disable = false;
    if (!g_489408 || !g_489434 || PB_402820() || g_47bb93 || g_47c051 || g_47bb90)
        disable = true;
    EnableMenuItem(menu, 0x9cc8, !g_489408);
    BOOL en = g_489408 || g_477fd0 || g_477ff4;
    EnableMenuItem(menu, 0x9cc6, !en);
    en = g_489408 || g_477fd0;
    EnableMenuItem(menu, 0x9cc4, !en);
    EnableMenuItem(menu, 0x9cc5, !g_489408);
    EnableMenuItem(menu, 0x9cc7, disable ? MF_GRAYED : MF_ENABLED);
    PBStub_424ef0(-1);
}

// Key / joystick configuration (0x0047b6c4..)
extern int g_keyLaunch;              // 0x0047b6c4
extern int g_keyTilt;                // 0x0047b6c8
extern int g_keyNudge;               // 0x0047b6cc
extern int g_keyLeft;                // 0x0047b6d0
extern int g_keyRight;               // 0x0047b6d4
extern int g_keyBoth;                // 0x0047b6d8
extern int g_useJoystick;            // 0x0047b6dc
extern int g_joyButtons[2][6];       // 0x0047b6e0
extern bool g_useMouse;              // 0x0047b740
extern int g_joyCount;               // 0x00476c1c

extern int g_47bdc8;                 // current player index
extern int g_btnBoth;                // 0x0047bba8
extern int g_btnLeft;                // 0x0047bbac
extern int g_btnRight;               // 0x0047bbb0
extern int g_btnTilt;                // 0x0047bbb4
extern int g_btnNudge;               // 0x0047bbb8
extern int g_btnLaunch;              // 0x0047bbbc
extern int g_48aa08;
extern char g_46f6a2[];
void __fastcall PB_408480();
void __fastcall PB_4083c0();
bool __fastcall PB_408440();
bool __fastcall PB_408450();
bool __fastcall PBJoyButton(int joy, int button);   // 0x004085c0

static inline bool IsKeyDown(int vk)
{
    return (GetAsyncKeyState(vk) & 0x8000) || (GetKeyState(vk) & 0x8000);
}

// Read the player's controls into the g_btn* states: keyboard (or mouse buttons for the
// flippers), then the joystick buttons as a fallback. With two joysticks each player uses
// their own (alternating if the player count differs). demo = also accept the window-message
// flipper flags (g_48aa00/04). Nothing is read in auto-play; launch/tilt/nudge are blocked
// while a cheat code is being typed.
// FUNCTION: PINBALL 0x004296c0
void __fastcall PBTimer_4296c0(bool demo)
{
    if (g_47c052)
        return;
    int joy = 0;
    bool haveJoy = false;
    if (g_useJoystick) {
        PB_408480();
        if (g_joyCount > 0) {
            haveJoy = true;
            if (g_joyCount > 1) {
                joy = g_47bdc8;
                if (g_joyCount != g_47bdc4)
                    joy %= 2;
            }
        }
    }
    if (g_useMouse) {
        PB_4083c0();
        g_btnLeft = PB_408440();
        g_btnRight = PB_408450();
    } else {
        g_btnLeft = IsKeyDown(g_keyLeft);
        g_btnRight = IsKeyDown(g_keyRight);
    }
    if (!g_btnLeft) {
        if (demo && g_48aa00) {
            g_btnLeft = 1;
        } else {
            g_btnLeft = 0;
            if (haveJoy)
                g_btnLeft = PBJoyButton(joy, g_joyButtons[joy][0]);
        }
    }
    if (!g_btnRight) {
        if (demo && g_48aa04) {
            g_btnRight = 1;
        } else {
            g_btnRight = 0;
            if (haveJoy)
                g_btnRight = PBJoyButton(joy, g_joyButtons[joy][1]);
        }
    }
    g_btnBoth = IsKeyDown(g_keyBoth);
    if (!g_btnBoth) {
        if (demo && g_48aa00 && g_48aa04 && !PB_402820()) {
            g_btnBoth = 1;
        } else {
            g_btnBoth = 0;
            if (demo && g_48aa08 && !PB_402820()) {
                g_btnBoth = 1;
            } else {
                g_btnBoth = 0;
                if (haveJoy)
                    g_btnBoth = PBJoyButton(joy, g_joyButtons[joy][2]);
            }
        }
    }
    g_btnTilt = IsKeyDown(g_keyTilt);
    if (!g_btnTilt && haveJoy)
        g_btnTilt = PBJoyButton(joy, g_joyButtons[joy][3]);
    g_btnLaunch = IsKeyDown(g_keyLaunch);
    if (!g_btnLaunch && haveJoy)
        g_btnLaunch = PBJoyButton(joy, g_joyButtons[joy][4]);
    g_btnNudge = IsKeyDown(g_keyNudge);
    if (!g_btnNudge && haveJoy)
        g_btnNudge = PBJoyButton(joy, g_joyButtons[joy][5]);
    if (strlen(g_46f6a2)) {
        g_btnNudge = 0;
        g_btnLaunch = 0;
        g_btnTilt = 0;
    }
}

struct PBBallObj {                   // 0xf0 bytes, 16 of them at g_balls
    char pad00[0x78];
    int active;                      // +0x78
    char pad7c[0xac - 0x7c];
    int x;                           // +0xac
    int y;                           // +0xb0
    int w;                           // +0xb4
    int h;                           // +0xb8
    char padbc[0xf0 - 0xbc];
};
struct PBFlipZone {                  // the flipper (g_flippers); screen bounding rect at +0
    int x, y, w, h;
    char pad10[0x115 - 0x10];
    bool right;                      // +0x115
};
extern PBBallObj* g_balls;           // 0x0047bb58
extern int g_numZones;               // 0x0047bb68
extern PBFlipZone** g_zones;         // 0x004769f8
extern bool g_47bb95;
static int s_rightFlipTime;          // 0x0047b5f8
static int s_leftFlipTime;           // 0x0047b5fc
static int s_launchTime;             // 0x0047b600

// Auto-play ("GO" cheat): fake the inputs. Flip a flipper when a ball's screen rect
// overlaps its zone (50% chance per frame), release after 200 ms; rare random
// launch/tilt/nudge; while PB_402820() is below the table DLL's +0x58 limit, pulse the
// both-flippers button every 500 ms.
// FUNCTION: PINBALL 0x00429a10
void __fastcall PBTimer_429a10()
{
    if (!g_47c052)
        return;
    if (PB_402820() < g_48940c->m_58) {
        if (g_curTime > s_launchTime) {
            s_launchTime = g_curTime + 500;
            g_btnBoth = 0;
        } else {
            g_btnBoth = 1;
        }
    }
    g_btnLaunch = 0;
    g_btnTilt = 0;
    g_btnNudge = 0;
    if (g_random.Next(2000) == 0)
        g_btnLaunch = 1;
    else if (g_random.Next(2000) == 0)
        g_btnTilt = 1;
    else if (g_random.Next(2000) == 0)
        g_btnNudge = 1;
    if (g_btnLeft && (unsigned)g_curTime > (unsigned)(s_leftFlipTime + 200))
        g_btnLeft = 0;
    if (g_btnRight && (unsigned)g_curTime > (unsigned)(s_rightFlipTime + 200))
        g_btnRight = 0;
    for (int i = 0; i < g_numZones; i++) {
        PBFlipZone* z = g_zones[i];
        for (int j = 0; j < 16; j++) {
            PBBallObj* b = &g_balls[j];
            if (b->active && b->x + b->w >= z->x && b->x <= z->x + z->w
                && b->y + b->h >= z->y && b->y <= z->y + z->h
                && g_random.Next(2) == 0 && !g_47bb95) {
                if (z->right) {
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
