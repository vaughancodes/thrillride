// pbinit.cpp: game / table initialisation, sound helpers, end-of-game prompts.
//
// PBInit brings the whole program up (window, buffers, sound, data volumes, subsystems);
// PBInit_LoadTable / PBInit_FreeTable swap a table in and out: the table DLL
// (<table>.DLL, entry point InitTable), its 3D data (.PIN), z-buffer (.ZBX), palette (.PAL),
// background (.TBB) and the four sprite anims <table>1..4.TBA, all from the table's own data
// volume (mounted at priority 0x7b so it can be dropped as one).
// Also here: end-of-ball / end-of-turn flow (bonus count-down, continue / play again prompts,
// multiplayer turn timer), and the sound layer on top of TBSound:
//   sound ids 3000.. effects, 4000.. ambient loops (4000 = default ambient),
//   5000.. music (track t, variant v -> 5000 + 200*v + t), queued 5 deep in s_channels.
#include <windows.h>
#include <stdio.h>
#include "pinball/pbsys.h"

#define PBINIT_FILE "D:\\PB\\GAME\\Source\\pbinit.cpp"

extern TBBitmapTable* g_47bb84;     // COMMON.TBB
extern TBAnim* g_47bb88;            // BULLSEYE.TBA
extern TBAnim* g_47bb74;            // <table>1.TBA  table objects ("obstructions")
extern TBAnim* g_47bb78;            // <table>4.TBA  ambient animations (optional)
extern TBAnim* g_47bb7c;            // <table>3.TBA  lights
extern TBAnim* g_47bb80;            // <table>2.TBA  flippers
void __fastcall PB_416d70();
void __fastcall PB_416c10();

extern bool g_47b610;                // ambient sound on
extern bool g_47b611;                // sound effects on
extern bool g_47b612;                // music on
extern int g_47b61c;                 // music volume
extern int g_47c058;                 // current ambient sound
static int s_channels[5];            // 0x0047b268  music queue, [0] plays next
static int s_music;                  // 0x0047b444  music id now playing
static int s_lastMusic;              // 0x0047b448  music to resume (PBInit_SaveMusic)
struct PBQueuedSound {               // 0x1c bytes
    unsigned int time;               // +0x00 g_curTime at which to start
    int id;                          // +0x04
    int loop;                        // +0x08
    int flags;                       // +0x0c  TBSound_Play flags (PBPlaySound: 2, 4)
    int pan;                         // +0x10
    int vol;                         // +0x14
    int x18;                         // +0x18
};
static PBQueuedSound s_queued[16];   // 0x0047b280
static int s_prevAmbient;            // 0x0047b440
static int s_numQueued;              // 0x0047b44c  delayed sounds still pending
extern int g_47b614;                 // ambient volume
extern int g_47b618;                 // effects volume
void __fastcall TB_441270();
extern bool g_4893ec;

// ---- PBInit (0x00426720) ----
BOOL __fastcall TBIsAlreadyRunning(const char* className);   // 0x004339b0
int __fastcall TBAtomAlloc(int nTables, int nShort, int nLong);   // 0x0044cf70
class PBMap { public: PBMap(); char pad[0x10]; };              // 0x0042ebf0
class PBRandom { public: void Warmup(unsigned int n); };      // TBRandom 0x00433410
extern PBRandom g_rand;              // 0x00489a18
extern PBMap* g_mapObj;              // 0x0048974c
extern char g_playerNames[];         // 0x0047bde4 (g_players[0].name)
extern char g_playerBase[];          // 0x0047bdd0
extern int g_47bdc8;
void __fastcall PBInit_MountVolume(const char* name, int variant, int priority);
extern int g_screenW;                // 0x004893fc
extern int g_screenH;                // 0x00489400
extern int g_screenBpp;              // 0x00489404
extern void* g_ballArray;            // 0x0047bb58
extern char** g_argv;                // 0x004900ac
extern const char* g_language;       // 0x004734fc
extern bool g_noInput;               // 0x0046f69a
extern bool g_47b740;                // use input device
extern bool g_47b741;                // hide menu bar
extern int g_47b754;                 // video bit depth
extern int g_47b758;                 // sound bit depth
extern int g_4900a0;
extern int g_474680;
extern void* g_backBufP;             // 0x00489428
extern void* g_frontBufP;            // 0x00489424
void __fastcall LoadSettings(bool defaults);
void* __fastcall TBLoadText(UINT base, const char* file, UINT flags);
void CreateMainWindow();
bool InitInput();
void __fastcall TBSetCursor(int a, int b);
void __fastcall ResizeBuffers(int w, int h);
int __fastcall TBSoundOpenDirect(unsigned int base, unsigned int range, const char* dll, int stream);
void __fastcall TBSoundOpenStream(unsigned int base, unsigned int range, const char* dll);   // 0x0044c940
void __fastcall TBSoundSetFormat(unsigned int channels, unsigned int rate, unsigned int bits);
void __fastcall PBDraw_Init();
void __fastcall PBInit_LoadCommon();
void HideMenuBar();
void __fastcall PB_40a860(int a);
void __fastcall PBTimer_Init();
void __fastcall InitFlippers();
void __fastcall PB_424ef0n();
void __fastcall PBLight_Init();
void __fastcall PBAnim_Init();
void __fastcall PBSparkle_Init();
void LoadHighScores();
void __fastcall PBInt_413770();
int EnableJoysticks();
struct PBPlayer;
extern PBPlayer* g_curPlayer;

#define PBINIT_FILE2 "D:\\PB\\GAME\\Source\\pbinit.cpp"

// One-time program start-up. Returns false if another copy is running ("Pinball6" window
// class) or the display buffers could not be created.
// FUNCTION: PINBALL 0x00426720
bool __fastcall PBInit()
{
    if (TBIsAlreadyRunning("Pinball6"))
        return false;
    g_screenW = GetSystemMetrics(SM_CXSCREEN);
    g_screenH = GetSystemMetrics(SM_CYSCREEN);
    HDC dc = GetDC(0);
    g_screenBpp = GetDeviceCaps(dc, PLANES) * GetDeviceCaps(dc, BITSPIXEL);
    ReleaseDC(0, dc);
    TBAtomAlloc(10, 0x100, 0x10);
    g_ballArray = TBMalloc(0xf00, 1);
#line 81
    PBAssert(g_ballArray != 0, true, PBINIT_FILE, __LINE__, "Ran out of memory or disk space.");
    g_mapObj = new PBMap;
    LoadSettings(false);
    for (int i = 0; g_argv && g_argv[i]; i++) {   // accept /switch as well as -switch
        if (*g_argv[i] == '/')
            *g_argv[i] = '-';
    }
    PBInit_MountVolume("Text", -1, 0);
    TBLoadText(1000, "TEXT.TBT", 0);
    TBLoadText(2000, "SHELL.TBT", 0);
    PBInit_MountVolume("Common", -1, 0);
    PBInit_MountVolume("Common", g_47b754, 0);    // variant = video bit depth
    PBInit_MountVolume("Sfx", g_47b758, 0);       // variant = sound bit depth
    PBInit_MountVolume("Music", g_47b758, 0);
    PBInit_MountVolume("Voice", -1, 0);
    PBInit_MountVolume("Menus", g_47b754, 0);
    g_language = "ENGLISH";
    CreateMainWindow();
    bool input = !g_noInput && InitInput();
    if (g_47b740)
        g_47b740 = input;
    TBSetCursor(-5, -1);
    ResizeBuffers(800, 600);
    if (!g_backBufP || !g_frontBufP)
        return false;
    if (!TBSoundOpenDirect(2999, 999, 0, 0))     // effects: ids 3000..
        PBError("Unable to initialize sound system.", false);
    TBSoundOpenStream(3999, 999, 0);             // ambient loops: 4000..
    TBSoundOpenStream(4999, 999, 0);             // music: 5000..
    TBSoundSetFormat(2, 0x5622, g_47b758 == 16 ? 16 : 8);   // stereo 22050 Hz
    g_4900a0 = 1;
    g_474680 = 1;
    PBDraw_Init();
    PBInit_LoadCommon();
    g_47c058 = 4000;                              // default ambient loop
    g_47c054 = 0;
    for (int j = 0; j < 4; j++)
        TBStrCpy(g_playerNames + j * 0xa0, "TBL6MAIN");   // every player starts on the main table
    TBSetCursor(0, -1);
    if (g_47b741)
        HideMenuBar();
    PB_40a860(1);
    PBTimer_Init();
    InitFlippers();
    PB_424ef0n();
    PBLight_Init();
    PBAnim_Init();
    PBSparkle_Init();
    LoadHighScores();
    PBInt_413770();
    g_rand.Warmup(timeGetTime() % 1000);          // seed by time
    g_scoreBoard = new ScoreBoardContainer;
    g_scoreBoard->Layout();
    EnableJoysticks();
    g_curPlayer = (PBPlayer*)(g_playerBase + g_47bdc8 * 0xa0);
    return true;
}

// FUNCTION: PINBALL 0x00426ad0
void __fastcall PBInit_LoadCommon()
{
    char name[80];
    TBStrCpy(name, "BULLSEYE.TBA");
    g_47bb88 = TBAnim_Load(name, 0);
    if (!g_47bb88)
        PBError("Failed to load bullseye anim!", false);
    else
        g_47bb88->SetId(0x1e61);    // same tag that 0x431a30 gets before every Release
    TBStrCpy(name, "COMMON.TBB");
    g_47bb84 = TBBitmapTable_Load(name, g_489b04);
    if (!g_47bb84)
        PBError("Failed to find 'common' bitmap table!", false);
    else
        g_47bb84->Select(-1);
    PB_416c10();
    for (int i = 3001; i < 3030; i++)     // shared effects kept loaded
        TBSound_Load(i);
}
// Frees what PBInit_LoadCommon loaded.
// FUNCTION: PINBALL 0x00426b70
void __fastcall PBInit_426b70()
{
    if (g_47bb88)
        g_47bb88->Release();
    g_47bb88 = 0;
    if (g_47bb84)
        g_47bb84->Release();
    g_47bb84 = 0;
    PB_416d70();
    for (int i = 3001; i < 3030; i++)
        TBSound_Unload(i);
}

extern char* g_dataDir;              // 0x0046f454 -> "\\data\\"
bool __fastcall TBFile_AddVolume(const char* name, int priority);   // 0x00432690
bool __fastcall PBCheckCD(const char* volume, bool unused);         // 0x0042ea90
// Mounts "<gamedir>\\data\\<name><variant>.tbv" (no number if variant <= 0); falls back to the CD.
// FUNCTION: PINBALL 0x00426bc0
void __fastcall PBInit_MountVolume(const char* name, int variant, int priority)
{
    char num[16];
    char path[260];
    char base[260];
    TBStrCpy(base, name);
    sprintf(num, "%d", variant);
    TBStrCpy(path, g_gameDir);
    TBStrCat(path, g_dataDir);
    TBStrCat(path, base);
    if (variant > 0)
        TBStrCat(path, num);
    TBStrCat(path, ".tbv");
    if (TBFile_AddVolume(path, priority))
        return;
    if (!PBCheckCD("THRILLRIDE", false)) {    // volume label of the game CD
        PBQuit();
        return;
    }
    TBStrCpy(path, g_cdPath);
    TBStrCat(path, g_dataDir);
    TBStrCat(path, name);
    if (variant > 0)
        TBStrCat(path, num);
    TBStrCat(path, ".tbv");
    if (!TBFile_AddVolume(path, priority))
        PBError("Unable to open data file.  Please insert Pinball CD and try again.", true);
}

void __fastcall PBInit_427ea0();

struct PBPlayer {                    // 0xa0 bytes, 4 at 0x0047bdd0; g_489434 -> current
    int balls;                       // +0x00
    int extraBalls;                  // +0x04  pending extra balls (same player shoots again)
    int continues;                   // +0x08  continues left after the last ball
    char pad0c[0x14 - 0x0c];
    char name[0x20];                 // +0x14 table
    char playerName[0x20];           // +0x34
    int mult;                        // +0x54 bonus multiplier
    char pad58[0x60 - 0x58];
    __int64 bonus;                   // +0x60
    __int64 score;                   // +0x68
    int bonus2;                      // +0x70 (10000 each)
    int bonus3;                      // +0x74 (15000 each)
    int bonus1;                      // +0x78 (5000 each)
    char pad7c[0x80 - 0x7c];
    int x80;                         // +0x80  table start mode, passed to the DLL's OnStart
    char pad84[0x88 - 0x84];
    __int64 negScore;                // +0x88  -score, tamper check (pbsupt.cpp)
    char pad90[0xa0 - 0x90];
};
extern PBPlayer* g_curPlayer;        // 0x00489434
extern PBPlayer g_players[];         // 0x0047bdd0
extern int g_47bdc8;                 // current player index
extern int g_47b620;                 // balls per game
extern bool g_47bb90;                // ball drained, end-of-ball pending
extern bool g_47bb93;                // game over
extern bool g_47bb94;
void __fastcall PBInit_CheckTurnTime();
void __fastcall PBInit_Congratulate();
int __fastcall PBInit_BonusCountDown();
int __fastcall PBInit_AskContinue();
void __fastcall PBInit_AskPlayAgain();
void __fastcall PB_415ba0();
void __fastcall PB_418000();
bool __fastcall PB_40a8b0(PBPlayer* p);
void __fastcall PB_424ef0v();
void __fastcall PB_429570();
void __fastcall PBInit_427b20();
void __fastcall PBQueueMusic(int track, int mode, int slot);
void __fastcall PBApi_SetTable(const char* name, int mode, int b);   // 0x004259e0
struct PBTableDLLx { char pad[0x2c]; void (__cdecl* OnPlayerChange)(); };
// Called every frame: once a drained ball's bonus has been counted, gives the next player the
// table (multiplayer), awards an extra ball, or offers a continue / ends the game.
// FUNCTION: PINBALL 0x00426cf0
void __fastcall PBInit_EndBall()
{
    PBInit_CheckTurnTime();
    if (!g_47bb90 || PBInit_BonusCountDown())
        return;
    g_47bb90 = false;
    g_47bb94 = true;
    if (g_47bdc4 > 1 && !g_curPlayer->extraBalls) {      // g_47bdc4 = number of players
        PB_415ba0();
        PB_418000();
        if (g_48940c && ((PBTableDLLx*)g_48940c)->OnPlayerChange)
            ((PBTableDLLx*)g_48940c)->OnPlayerChange();
        if (!g_curPlayer->balls && !PB_40a8b0(g_curPlayer))
            PB_424ef0v();
        // DECOMP: volatile read = stand-in. The original's load of g_47bdc8 here did not take a step of
        // the scratch-register cursor (compiler_rules.md H1); a volatile read is split late into the
        // lowest free register like that, a plain read takes the cursor's eax and every later temp lags.
        g_47bdc8 = (*(volatile int*)&g_47bdc8 + 1) % g_47bdc4;    // next player's turn
        g_curPlayer = &g_players[g_47bdc8];
        if (!g_curPlayer->balls) {               // everyone is out of balls
            g_47bb93 = true;
            PB_429570();
            PBInit_Congratulate();
            PBInit_AskPlayAgain();
        } else
            PBApi_SetTable(g_curPlayer->name, g_curPlayer->x80, 0);
    } else if (g_curPlayer->extraBalls) {
        if (g_47bdc4 > 1)
            PBQueueMusic(0x5a, 1, -1);
        g_scoreBoard->Message3T(5, 0x4e3d, 0, 0, 0x4f6b, 0, 3, 0);
    } else if (!g_curPlayer->balls) {
        PB_40a8b0(g_curPlayer);
        if (g_curPlayer->continues && PBInit_AskContinue()) {
            g_curPlayer->continues--;
            g_curPlayer->bonus = 0;
            g_curPlayer->score = 0;
            g_curPlayer->negScore = 0;
            g_curPlayer->balls = g_47b620;
        } else {
            g_47bb93 = true;
            PB_429570();
            PBInit_427b20();
            PBInit_AskPlayAgain();
        }
    }
}

// ---- PBInit_BonusCountDown (0x00426e90) ----
static int s_bcState;                // 0x0047b244  0 intro, 1-3 the three counters, 4 multiplier, 5 total, 6 award
static int s_bcShown;                // 0x0047b240  value currently on the display
static int s_bcNext;                 // 0x0047b248  g_curTime of the next step
static int s_bcSound;                // 0x0047b24c  sound id of the running count loop
static int s_bcTotal;                // 0x0047b250  bonus counted so far
static int s_bcDone;                 // 0x0047b254  total shown; a skip no longer jumps ahead
extern int g_bcSkip;                 // 0x0046f52c (-1 = undecided, 1 = skip counting)
extern int g_bcStep;                 // 0x0046f530 (100) points added to the display per 30 ms tick
extern bool g_bcFirst;               // 0x0046f534 (true)
extern int g_47bbac, g_47bbb0, g_47bba8, g_48aa00;   // buttons held
extern bool g_47bb95;
void __fastcall PBSupt_42d0b0();     // 0x0042d0b0
void __fastcall PBSupt_42d0e0();     // 0x0042d0e0
unsigned int __fastcall PBAddScore(unsigned int pts);   // 0x0042cf00
void __fastcall PBLight_Resume();    // 0x00417c10
bool __fastcall PBInit_SoundBusyB(); // = PBInit_SoundBusy 0x00427e70 (caller tests al)
void __fastcall PBPlaySound(int id, int pan, int volPct, bool b1, bool b2, int delay);
void __cdecl NullStub(const char* fmt, ...);            // 0x00402040
// Plays the counter's own sound once, then keeps the 0xd05 count sound going.
static inline void BCLoopSound(int id)
{
    if (!s_bcSound) {
        s_bcSound = id;
        PBPlaySound(id, 0, 100, false, false, -1);
    } else if (s_bcSound == id) {
        s_bcSound = 0xd05;
        PBPlaySound(0xd05, 0, 100, false, false, -1);
    } else if (s_bcSound == 0xd05 && !TBSound_IsPlaying(s_bcSound)) {
        PBPlaySound(0xd05, 0, 100, false, false, -1);
    }
}
// End-of-ball bonus tally, one step per call. Returns 1 while counting (the caller waits),
// 0 when done. Pressing a button skips to the total; g_bcSkip -1 first waits for all buttons
// to be released so a button still held from play doesn't skip it.
// DECOMP: the counter cases' shape (`if (more) { if (!busy) {...} } else { ...; return 1; }
// return 1;`, and case 3 ending in `break` to the one `return 1` after the switch) decides
// which copy the compiler's tail merging keeps: the original keeps case 3's.
// FUNCTION: PINBALL 0x00426e90
int __fastcall PBInit_BonusCountDown()
{
    if (!g_curPlayer->bonus && !s_bcState) {
        PBSupt_42d0b0();
        return 0;
    }
    if (TBSound_IsPlaying(0xbc4))
        return 1;
    if (g_47bb95) {
        g_47bb95 = false;
        PBLight_Resume();
        return 0;
    }
    if (g_bcSkip == -1) {
        if (!g_47bbac && !g_47bbb0 && !g_47bba8 && !g_48aa00)
            g_bcSkip = 0;
    } else if (g_bcSkip == 0) {
        if (g_47bbac || g_47bbb0 || g_47bba8 || g_48aa00) {
            g_bcSkip = 1;
            goto chk;
        }
    } else if (g_bcSkip == 1) {
    chk:
        if (!s_bcDone)
            goto go;
    }
    if (g_curTime <= s_bcNext) {
        // DECOMP: case 5 and the default arm `goto ret1` (one IR return block shared with the
        // early returns; a plain `return 1` there shares the constant 1 in eax instead)
    ret1:
        return 1;
    }
go:
    int n;
    int plural;
    switch (s_bcState) {
    case 0:
        if (g_bcSkip == 1) {
            s_bcState = 1;
            return 1;
        }
        g_scoreBoard->StopMessage(-1);
        if (g_bcFirst) {
            g_bcFirst = false;
            s_bcTotal = (int)g_curPlayer->bonus;
            s_bcSound = 0xd07;
            PBPlaySound(0xd07, 0, 100, false, false, -1);
            g_scoreBoard->Interrupt(4, 0, 0, 0x4e23, s_bcTotal, 0, 0, 3, 0, 0, 0x48);
            s_bcNext = g_curTime + 1500;
            s_bcShown = s_bcTotal;
            return 1;
        }
        s_bcSound = 0;
        s_bcState++;
        g_bcFirst = true;
        return 1;
    case 1:
        if (g_bcSkip == 1) {
            s_bcState = 2;
            return 1;
        }
        n = g_curPlayer->bonus1;
        plural = n != 1;
        if (!n) {
            s_bcState = 2;
            return 1;
        }
        if (s_bcTotal + n * 5000 > s_bcShown) {
            if (!TBSound_IsPlaying(0xd46)) {
                BCLoopSound(0xd46);
                g_scoreBoard->Interrupt(4, plural + 0x4e33, g_curPlayer->bonus1, 0x4e23, s_bcShown, 0, 0,
                                        3, 0, 0, 0x5a);
                s_bcNext = g_curTime + 30;
                s_bcShown += g_bcStep;
            }
        } else {
            TBSound_Stop(s_bcSound);
            s_bcSound = 0;
            s_bcShown = s_bcTotal += g_curPlayer->bonus1 * 5000;
            g_scoreBoard->Interrupt(4, plural + 0x4e33, g_curPlayer->bonus1, 0x4e23, s_bcTotal, 0, 0, 3,
                                    0, 0, 0x5a);
            s_bcState++;
            return 1;
        }
        return 1;
    case 2:
        if (g_bcSkip == 1) {
            s_bcState = 3;
            return 1;
        }
        n = g_curPlayer->bonus2;
        plural = n != 1;
        if (!n) {
            s_bcState = 3;
            return 1;
        }
        if (s_bcTotal + n * 10000 > s_bcShown) {
            if (!TBSound_IsPlaying(0xd36)) {
                BCLoopSound(0xd36);
                g_scoreBoard->Interrupt(4, plural + 0x4e35, g_curPlayer->bonus2, 0x4e23, s_bcShown, 0, 0,
                                        3, 0, 0, 0x5a);
                s_bcNext = g_curTime + 30;
                s_bcShown += g_bcStep;
            }
        } else {
            TBSound_Stop(s_bcSound);
            s_bcSound = 0;
            s_bcShown = s_bcTotal += g_curPlayer->bonus2 * 10000;
            g_scoreBoard->Interrupt(4, plural + 0x4e35, g_curPlayer->bonus2, 0x4e23, s_bcTotal, 0, 0, 3,
                                    0, 0, 0x5a);
            s_bcState++;
            return 1;
        }
        return 1;
    case 3:
        if (g_bcSkip == 1) {
            s_bcState = 4;
            return 1;
        }
        n = g_curPlayer->bonus3;
        plural = n != 1;
        if (!n) {
            s_bcState = 4;
            return 1;
        }
        if (s_bcTotal + n * 15000 > s_bcShown) {
            if (!TBSound_IsPlaying(0xced)) {
                BCLoopSound(0xced);
                g_scoreBoard->Interrupt(4, plural + 0x4e37, g_curPlayer->bonus3, 0x4e23, s_bcShown, 0, 0,
                                        3, 0, 0, 0x5a);
                s_bcNext = g_curTime + 30;
                s_bcShown += g_bcStep;
            }
        } else {
            TBSound_Stop(s_bcSound);
            s_bcSound = 0;
            s_bcShown = s_bcTotal += g_curPlayer->bonus3 * 15000;
            // DECOMP: the original shows the bonus1 string here (0x4e33, tail-merged with case 1)
            g_scoreBoard->Interrupt(4, plural + 0x4e33, g_curPlayer->bonus3, 0x4e23, s_bcTotal, 0, 0, 3,
                                    0, 0, 0x5a);
            s_bcState++;
            return 1;
        }
        break;
    case 4:
        if (g_bcSkip == 1) {
            s_bcState = 5;
            return 1;
        }
        if (g_curPlayer->mult < 2) {
            s_bcState = 5;
            return 1;
        }
        if (g_curPlayer->mult * s_bcTotal > s_bcShown) {
            if (!TBSound_IsPlaying(0xd04)) {
                BCLoopSound(0xd04);
                g_scoreBoard->Interrupt(4, 0x4e32, g_curPlayer->mult, 0x4e23, s_bcShown, 0, 0, 3, 0, 0,
                                        0x5a);
                s_bcNext = g_curTime + 1000;
                s_bcShown += s_bcTotal;
            }
        } else {
            TBSound_Stop(s_bcSound);
            s_bcSound = 0;
            PBPlayer* cp = g_curPlayer;   // DECOMP: named local: s_bcTotal loaded first (imul eax,[mult])
            s_bcShown = s_bcTotal = s_bcTotal * cp->mult;
            g_scoreBoard->Interrupt(4, 0x4e32, cp->mult, 0x4e23, s_bcShown, 0, 0, 3, 0, 0, 0x5a);
            s_bcState++;
            s_bcNext = g_curTime + 1000;
            return 1;
        }
        return 1;
    case 5:
        s_bcTotal = (int)g_curPlayer->bonus +
                    (g_curPlayer->bonus3 * 3 + g_curPlayer->bonus2 * 2 + g_curPlayer->bonus1) * 5000;
        s_bcTotal *= g_curPlayer->mult > 0 ? g_curPlayer->mult : 1;   // DECOMP: ternary: imul eax,ecx
        g_scoreBoard->Interrupt2(5, 0x4e39, s_bcTotal, 5, 0x12);
        s_bcNext = g_curTime + 3000;   // DECOMP: before s_bcState++ (g_curTime loaded first)
        s_bcState++;
        s_bcDone = 1;
        goto ret1;
    default:
        if (s_bcState != 6)
            NullStub("Problem with BonusCountDown( void )");   // debug printf, empty in release
        if (PBInit_SoundBusyB() && g_bcSkip != 1)   // let the music finish first
            goto ret1;
        g_curPlayer->bonus +=
            (g_curPlayer->bonus3 * 3 + g_curPlayer->bonus2 * 2 + g_curPlayer->bonus1) * 5000;
        n = g_curPlayer->mult;
        if (n <= 0)
            n = 1;
        g_curPlayer->bonus *= n;
        PBAddScore((unsigned int)g_curPlayer->bonus);
        g_curPlayer->bonus = 0;
        PBSupt_42d0b0();
        PBSupt_42d0e0();
        s_bcState = 0;
        g_bcStep = 100;
        s_bcNext = 0;
        s_bcShown = 0;
        g_bcSkip = -1;
        g_47bb90 = false;
        s_bcDone = 0;
        g_bcFirst = true;
        g_scoreBoard->StopMessage(-1);
        return 0;
    }
    return 1;
}
// Returns the button pressed (1 = YES).
// FUNCTION: PINBALL 0x004277b0
int __fastcall PBInit_AskContinue()
{
    PBInit_427ea0();
    return PBMessageBox("Your game is over. Would you like to continue this game?", "YES", "NO", 0,
                 "VerdanaB18.TBF", 0x27);
}

// FUNCTION: PINBALL 0x004277e0
void __fastcall PBInit_AskPlayAgain()
{
    PBInit_427ea0();
    if (!g_47c052 && PBMessageBox("Game Over. Would you like to play again?", "YES", "NO", 0,
                                  "VerdanaB18.TBF", 0x27) == 1) {
        g_4893f8 = 5;               // game-loop exit code: play again
        return;
    }
    g_4893f8 = 7;                   // game-loop exit code: game over
}

static double s_turnEnd;             // 0x0047b258  PBGetSeconds() when the current turn runs out
static double s_turnLeft;            // 0x0047b260  seconds left at the last check
extern int g_47b624;                 // turn time limit (minutes, 0 = none)
double __fastcall PBGetSeconds();    // 0x00428ed0
void __fastcall SetFlippersVisible(bool on);   // 0x004044c0
bool FlippersVisible();              // 0x004044d0
void __fastcall PBPlaySound(int id, int pan, int volPct, bool b1, bool b2, int delay);
// Multiplayer game over: announce the player with the highest score.
// FUNCTION: PINBALL 0x00427830
void __fastcall PBInit_Congratulate()
{
    char buf[280];
    if (g_scoreBoard)
        g_scoreBoard->StopMessage(-1);
    int best = -1;
    __int64 bestScore = 0;
    for (int i = 0; i < g_47bdc4; i++) {
        if (g_players[i].score > bestScore || best == -1) {
            best = i;
            bestScore = g_players[i].score;
        }
    }
    sprintf(buf, "Congratulations, %s, you won!", g_players[best].playerName);
    PBMessageBox(buf, "OK", 0, 0, "VerdanaB18.TBF", 0x27);
}

// FUNCTION: PINBALL 0x004278e0
void __fastcall PBInit_TurnWarning()
{
    PBQueueMusic(0x41, 0, -1);
}
// Multiplayer turn time limit: warns at 120/60/30/15 s left (the 120/60 s ones only for limits
// of 3+/2+ minutes); when time is up the flippers are locked out (FlipperKey returns 0).
// FUNCTION: PINBALL 0x004278f0
void __fastcall PBInit_CheckTurnTime()
{
    if (g_47bdc4 > 1 && !g_47bb90 && g_47b624 && s_turnEnd > 0.0) {
        double now = PBGetSeconds();
        double left = s_turnEnd - now;
        int warn = 0;
        if (s_turnLeft > 16.0 && left <= 16.0)
            warn = 15;
        else if (s_turnLeft > 31.0 && left <= 31.0)
            warn = 30;
        else if (s_turnLeft > 61.0 && left <= 61.0 && g_47b624 > 1)
            warn = 60;
        else if (s_turnLeft > 121.0 && left <= 121.0 && g_47b624 > 2)
            warn = 120;
        s_turnLeft = left;
        if (warn)
            g_scoreBoard->Interrupt(5, 0x4e44, warn, 0, 0, 0, 0, 1, (int)PBInit_TurnWarning, 0, 0x12);
        if (now > s_turnEnd && FlippersVisible()) {
            SetFlippersVisible(false);
            PBPlaySound(0xbc4, 0, 100, false, false, -1);
            g_scoreBoard->Interrupt(4, 0x4e45, 0, 0x4e46, g_47b624, 0, 0, 4, 0, 0, 0x48);
        }
    }
}

// FUNCTION: PINBALL 0x00427a90
void __fastcall PBInit_YourTurn()
{
    char buf[280];
    PBQueueMusic(g_47bdc8 + 0x56, 2, -1);      // per-player jingle, tracks 0x56..0x59
    sprintf(buf, "%s, it is your turn. Click OK to resume.", g_players[g_47bdc8].playerName);
    PBMessageBox(buf, "OK", 0, 0, "VerdanaB18.TBF", 0x27);
    if (g_47b624)
        s_turnEnd = PBGetSeconds() + g_47b624 * 60 + 5.0;     // limit plus 5 s grace
}

bool __fastcall PBInit_PlayMusic(int id);
// Per-frame sound service: keeps the ambient loop going, starts delayed effects when due and
// moves the music queue along when the current track has finished.
// FUNCTION: PINBALL 0x00427b20
void __fastcall PBInit_427b20()
{
    TB_441270();
    if (g_47bb91)
        return;
    if (g_47b610 && g_47b614 > 0 && !TBSound_IsPlaying(g_47c058))
        TBSound_Play(g_47c058, 0, 3, 0, g_47b614, 0);
    if (s_numQueued) {
        s_numQueued = 0;
        for (int i = 0; i < 16; i++) {
            PBQueuedSound* q = &s_queued[i];
            if (q->id) {
                if (g_curTime >= q->time) {
                    TBSound_Play(q->id, q->loop, q->flags, q->pan, q->vol, q->x18);
                    q->id = 0;
                }
                s_numQueued++;
            }
        }
    }
    if (s_lastMusic) {
        PBInit_PlayMusic(s_lastMusic);
        s_lastMusic = 0;
        return;
    }
    if (s_channels[0]) {
        if (PBInit_PlayMusic(s_channels[0])) {
            s_channels[0] = 0;
            for (int i = 1; i < 5 && s_channels[i]; i++) {
                s_channels[i - 1] = s_channels[i];
                s_channels[i] = 0;
            }
        }
    } else if (s_music && !TBSound_IsPlaying(s_music)) {
        s_music = 0;
    }
}
// Returns false (and does nothing) while other music is still playing.
// FUNCTION: PINBALL 0x00427c30
bool __fastcall PBInit_PlayMusic(int id)
{
    if (g_47b612) {
        if (s_music && TBSound_IsPlaying(s_music))
            return false;
        TBSound_Unload(s_music);
        s_music = id;
        TBSound_Play(id, 1, 4, 0, g_47b61c, 0);
    }
    return true;
}

// FUNCTION: PINBALL 0x00427c80
void __fastcall PBInit_SetAmbient(int id)
{
    if (g_47b610) {
        if (id && TBSound_IsPlaying(id))
            return;
        TBSound_Stop(g_47c058);
    }
    g_47c058 = id;
}
// volPct = percent of the effects volume (results below 20 are dropped); b1/b2 become play
// flags 2/4; delay > 0 queues the sound for `delay` ms later (16 slots).
// FUNCTION: PINBALL 0x00427cb0
void __fastcall PBPlaySound(int id, int pan, int volPct, bool b1, bool b2, int delay)
{
    if (!g_47b611)
        return;
    int vol = g_47b618 * volPct / 100;
    if (vol < 20)
        return;
    int flags = 0;
    if (b1)
        flags = 2;
    if (b2)
        flags |= 4;
    if (delay <= 0) {
        TBSound_Play(id, 0, flags, pan, vol, 0);
        return;
    }
    for (int i = 0; i < 16; i++) {
        PBQueuedSound* q = &s_queued[i];
        if (!q->id) {
            s_numQueued++;
            q->id = id;
            q->loop = 0;
            q->x18 = 0;
            q->flags = flags;
            q->pan = pan;
            q->vol = vol;
            q->time = g_curTime + delay;
            return;
        }
    }
}

// FUNCTION: PINBALL 0x00427d70
void __fastcall PBInit_427d70()
{
    memset(s_queued, 0, sizeof(s_queued));
}
// false: switch the ambient loop to the default (4000), remembering the old one; true: restore it.
// FUNCTION: PINBALL 0x00427d90
void __fastcall PBInit_427d90(bool restore)
{
    if (!g_47b610 || g_47b614 <= 0)
        return;
    if (!restore) {
        if (g_47c058 == 4000 && TBSound_IsPlaying(4000))
            return;
        TBSound_Stop(g_47c058);
        s_prevAmbient = g_47c058;
        g_47c058 = 4000;
        TBSound_Play(4000, 0, 3, 0, g_47b614, 0);
        return;
    }
    if (s_prevAmbient) {
        TBSound_Stop(g_47c058);
        g_47c058 = s_prevAmbient;
        TBSound_Play(s_prevAmbient, 0, 3, 0, g_47b614, 0);
    }
}

// FUNCTION: PINBALL 0x00427e40
void __fastcall PBInit_SaveMusic()
{
    if (s_music)
        s_lastMusic = s_music;
}

// FUNCTION: PINBALL 0x00427e50
void __fastcall PBInit_StopMusic()
{
    if (s_music) {
        TBSound_Stop(s_music);
        s_music = 0;
    }
}
// Non-zero while music is playing or queued.
// FUNCTION: PINBALL 0x00427e70
int __fastcall PBInit_SoundBusy()
{
    if (s_channels[0] || (s_music && TBSound_IsPlaying(s_music)))
        return 1;
    return 0;
}
// Stops the music and empties the queue.
// FUNCTION: PINBALL 0x00427ea0
void __fastcall PBInit_427ea0()
{
    PBInit_StopMusic();
    for (int i = 0; i < 5; i++)
        if (s_channels[i])
            s_channels[i] = 0;
}

extern const unsigned char g_musicVariants[0x5e];   // 0x004675c0: bit n = variant n exists
// Queues music. Tracks below 0x5e are logical: a variant 0..2 (`slot`, or random among those
// set in g_musicVariants) maps them to sound 5000 + 200*v + track. mode 2 = play next, clearing
// the queue; 1 = only if nothing is playing or queued; 0 = append unless already queued.
// FUNCTION: PINBALL 0x00427ec0
void __fastcall PBQueueMusic(int track, int mode, int slot)
{
    if (!g_47b612)
        return;
    if (track <= 0)
        return;
    if (track < 0x5e) {
        unsigned int mask = g_musicVariants[track];
        if (!mask)
            return;
        int v = slot;
        if (v < 0) {
            v = g_random.Next(3);
            while (!(mask & (1 << v))) {
                if (++v >= 3)
                    v = 0;
            }
        }
        PBQueueMusic(track + (v * 5 + 125) * 40, mode, -1);
        return;
    }
    int idx;
    switch (mode) {
    case 2:
        PBInit_427ea0();
        idx = 0;
        break;
    case 1:
        if (s_channels[0])
            return;
        if (s_music && TBSound_IsPlaying(s_music))
            return;
    case 0: {                       // (case 1 falls through)
        int i = 0;
        idx = -1;
        for (; i < 5 && idx == -1; i++) {
            if (s_channels[i] && s_channels[i] == track)
                return;
            if (!s_channels[i])
                idx = i;
        }
        if (idx == -1)
            return;
        break;
    }
    }
    s_channels[idx] = track;
}
// Tells the table DLL to start (true) / stop its music; g_4893ec tracks the current state.
// FUNCTION: PINBALL 0x00427fd0
void __fastcall PBInit_SetTableMusic(bool on)
{
    if (!on) {
        if (g_4893ec) {
X:          g_4893ec = false;
            if (g_48940c->OnMusic)
                g_48940c->OnMusic(0);
        }
    } else if (!g_4893ec && g_47b611) {
        if (g_48940c->OnMusic)
            g_48940c->OnMusic(1);
        g_4893ec = true;
        // DECOMP: dead re-test (g_4893ec was just set) + goto into the OFF arm: no code, but it lays the
        // exit out after the OFF arm (pop ecx; ret) with ON's failing tests jumping back to it, as in the orig.
        if (!g_4893ec)
            goto X;
    }
}

// ---- LoadTable (0x00428020) ----
class PBTable {                      // 0x54 bytes (pb3d)
public:
    PBTable() { memset(this, 0, sizeof(*this)); revision = 1; }
    ~PBTable();                                          // 0x00401540
    bool Load(const char* name, bool noHooks);           // 0x00401000
    int numObjects;                  // +0x00
    char pad04[0x28 - 4];
    int revision;                    // +0x28  must equal the DLL's logic revision
    int width;                       // +0x2c
    int height;                      // +0x30
    char pad34[0x54 - 0x34];
};
extern PBTable* g_table;             // 0x00489408
class PBPalL {                       // TBPalette
public:
    PBPalL(const char* name, bool apply);                // 0x00439ca0
    ~PBPalL() {}
    char data[0x804];
};
extern PBPalL* g_tablePal;           // 0x00489418
struct PBRectL {
    int x, y, w, h;
    PBRectL() { x = 0; y = 0; w = 0; h = 0; }
    PBRectL(int ax, int ay, int aw, int ah) { x = ax; y = ay; w = aw; h = ah; }
    ~PBRectL() {}
};
class PBBitmapL;
class PBBufL {                       // TBBuffer
public:
    virtual void v00();
    virtual void Update(PBRectL* r);                     // +0x04
    virtual void v08(); virtual void v0c();
    virtual void v10(int a);                             // +0x10
    virtual void SetPalette(PBPalL* pal);                // +0x14
    virtual void Blit(PBBitmapL* src, int a, int b, int c);   // +0x18
    void SetClipRect(int x, int y, int w, int h);        // 0x0041abf0
    unsigned int SetFlags(unsigned int f);               // 0x0041ae50
    unsigned int ClearFlags(unsigned int f);             // 0x0041aed0
    void SetMode(unsigned int c);                        // 0x0041afc0
    PBBitmapL* GetBitmap();                              // 0x00419180
    void UpdateAll() { PBRectL r(0, 0, w, h); Update(&r); }  // TBBuffer::UpdateAll 0x00408f80, inlined here
    char pad04[0x30 - 4];
    int w;                           // +0x30
    int h;                           // +0x34
};
extern PBBufL* g_backBufL;           // 0x00489428
extern PBBufL* g_frontBufL;          // 0x00489424
extern PBBufL* g_screenL;            // 0x0047b120
struct PBZBuf { char pad[0x10]; void* data; };
extern PBZBuf* g_zbuf;               // 0x00489410
extern void* g_zBuffer;              // 0x0047b128
extern HMODULE g_tableDll;           // 0x004893f0
struct PBTableDLLz {
    char pad00[8];
    int numLights;                   // +0x08
    char pad0c[0x24 - 0x0c];
    void (__cdecl* OnStart)(int a, int b);   // +0x24
    char pad28[0x54 - 0x28];
    int ambient;                     // +0x54  ambient loop sound id
    char pad58[0x68 - 0x58];
    int revision;                    // +0x68
};
extern PBTableDLLz* g_dll;           // 0x0048940c
typedef void (__cdecl* PBInitTableFn)(void* api, PBTableDLLz** out);
extern char g_tableApi[];            // 0x004673d0
struct PBOpts { char pad[0xe]; bool x0e; };
extern PBOpts* g_opts;               // 0x0048974c
struct PBBallL { char pad[0x78]; int active; int x7c; int mask; int index; char pad88[0xf0 - 0x88]; };
extern PBBallL* g_balls;             // 0x0047bb58
struct PBZoneObj { PBRectL rect; char pad10[0x110 - 0x10]; int frame; };
extern PBZoneObj** g_zones;          // 0x004769f8
extern int g_numZones;               // 0x0047bb68
class PBAnimL { public: bool GetFrameRect(unsigned int frame, int* rect); };   // 0x00431830
extern PBAnimL* g_flipAnim;          // 0x0047bb80
struct PBPlayerL { char pad[0x14]; char name[0x6c]; int x80; };
extern PBPlayerL* g_curPlayerL;      // 0x00489434
extern bool g_47bb91, g_47bb94, g_47bb95;
extern int g_47bb9c, g_47bba0, g_47bba4, g_47bb6c, g_47bb70;
void __fastcall PBGetTableFilename(char* out, const char* suffix);
PBZBuf* __fastcall LoadZBuffer(const char* name);       // 0x004015c0
void __cdecl NullStub(const char* fmt, ...);            // 0x00402040
void __fastcall PBDraw_SetPalette(PBPalL* pal);         // 0x004169a0
void AttachWindowBuffer();                              // 0x004144f0
PBBufL* __fastcall TBSetCurrentBufferL(PBBufL* b);       // 0x00418db0
unsigned int __fastcall PBMapColor(PBBufL* s, unsigned int c);   // 0x0042e1d0
void __fastcall SetCursorImage(int which, PBBufL* img);
void __fastcall PBFadeScreen(PBBufL* surf, bool unused, float speed);
void __fastcall PBInit_LoadAnim2();
void __fastcall PBInit_LoadTableAnims();
void __fastcall PBDraw_LoadBackground(const char* name);
void __fastcall ResetFlippers(bool both, bool current);
void __fastcall PBDraw_Restore(PBRectL* r, unsigned int flags);
int __fastcall TBStrICmp(const char* a, const char* b); // 0x00433210
void __fastcall PBDraw_Message(int id);                 // 0x00416610
void __fastcall PBTimer_ClearAll();                     // 0x00428c70
void __fastcall PBDraw_Reset();                         // 0x00415d90
void __fastcall PBInetScore_42b300(bool a);             // 0x0042b300
void __fastcall PBSupt_SetLightFlag(int first, int last);
void __fastcall PBLight_Reset(int n);
void __fastcall PBLight_CalcPositions();
void __fastcall PBInit_YourTurn();
int __fastcall TBFile_RemoveVolumes(int priority);
void __fastcall PB_424ef0n();
// Loads the current player's table (g_curPlayerL->name) and starts it; load failures are fatal.
// FUNCTION: PINBALL 0x00428020
void __fastcall PBInit_LoadTable()
{
    char path[260];
    g_47bb91 = false;
    TBSetCursor(-5, -1);
    TBSetCurrentBufferL(g_backBufL);
    g_screenL->SetClipRect(0, 0, g_screenL->w, g_screenL->h);
    g_47bb94 = false;
    g_opts->x0e = true;
    PBInit_FreeTable();
    g_47bb9c = 0;
    g_47bb95 = false;
    g_47bba0 = 0;
    g_numZones = 0;
    for (int i = 0; i < 16; i++) {
        g_balls[i].active = 0;
        g_balls[i].mask = 1 << i;
        g_balls[i].index = i;
    }
    PBGetTableFilename(path, ".DLL");
    PBInitTableFn init;
    g_tableDll = LoadLibraryA(path);
    if (g_tableDll && (init = (PBInitTableFn)GetProcAddress(g_tableDll, "InitTable")) != 0)
        init(g_tableApi, &g_dll);
    else
        PBError("Invalid game DLL. Please re-install Pinball.", true);
    TBFile_RemoveVolumes(0x7b);                                // drop the previous table's volume
    PBInit_MountVolume(g_curPlayerL->name, g_47b754, 0x7b);
    PBGetTableFilename(path, ".PIN");
    g_table = new PBTable;
    if (!g_table || !g_table->Load(path, false))
        PBError("Invalid game resource file. Please re-install Pinball.", true);
    if (g_table->revision != g_dll->revision)
        NullStub("Logic revision number doesn't match 3DTable, recompile dll!");
    ResizeBuffers(g_table->width, g_table->height);
    PBGetTableFilename(path, ".ZBX");
    g_zbuf = LoadZBuffer(path);
    if (!g_zbuf)
        PBError("Invalid game resource file. Please re-install Pinball.", true);
    else
        g_zBuffer = g_zbuf->data;
    PBGetTableFilename(path, ".PAL");
    if (g_tablePal)
        delete g_tablePal;
    g_tablePal = new PBPalL(path, false);
    PBDraw_SetPalette(g_tablePal);
    AttachWindowBuffer();
    TBSetCurrentBufferL(g_backBufL);
    g_backBufL->SetMode(PBMapColor(g_backBufL, 0x1000000));
    SetCursorImage(1, g_backBufL);
    {
        g_backBufL->UpdateAll();
    }
    g_screenL->SetPalette(g_tablePal);
    g_screenL->v10(0);
    PBInit_LoadAnim2();
    TBSetCurrentBufferL(g_frontBufL);
    PBGetTableFilename(path, ".TBB");
    PBDraw_LoadBackground(path);
    ResetFlippers(true, false);
    TBSetCurrentBufferL(g_backBufL);
    g_backBufL->SetFlags(4);
    g_backBufL->SetClipRect(0, 0, g_screenL->w, g_screenL->h);
    g_backBufL->Blit(g_frontBufL->GetBitmap(), 0, 0, 0);     // background into the back buffer
    g_backBufL->ClearFlags(4);
    g_screenL->SetClipRect(0, 0, g_screenL->w, g_screenL->h);
    {
        PBRectL full(0, 0, g_screenL->w, g_screenL->h);
        PBDraw_Restore(&full, 8);
        SetCursorImage(2, g_screenL);
        PBFadeScreen(g_screenL, false, 0.0f);
        if (!TBStrICmp(g_curPlayerL->name, "TBL6MAIN"))
            PBDraw_Message(0x4e47);
        else if (!TBStrICmp(g_curPlayerL->name, "TBL6A"))
            PBDraw_Message(0x4e48);
        else if (!TBStrICmp(g_curPlayerL->name, "TBL6B"))
            PBDraw_Message(0x4e49);
        else
            PBDraw_Message(0x4e40);     // per-table loading caption; 0x4e40 for any other table
        SetCursorImage(1, g_screenL);
        g_scoreBoard->Interrupt1(5, 0x4e2c, 2, 0);
        PBInit_LoadTableAnims();
        PBTimer_ClearAll();
        g_scoreBoard->Interrupt1(5, 0x4e30, 2, 0);
        PBInit_SetTableMusic(true);
        PBGetTableFilename(path, ".TBB");
        TBSetCurrentBufferL(g_frontBufL);
        PBDraw_LoadBackground(path);
        TBSetCurrentBufferL(g_backBufL);
        g_screenL->SetClipRect(0, 0, g_screenL->w, g_screenL->h);
        PBDraw_Restore(&full, 4);
        ResetFlippers(true, false);
        for (int z = 0; z < g_numZones; z++) {    // cache each flipper's sprite rect
            PBZoneObj* o = g_zones[z];
            PBRectL fr;
            g_flipAnim->GetFrameRect(o->frame, (int*)&fr);
            o->rect = fr;
        }
        SetCursorImage(2, g_backBufL);
        PBFadeScreen(g_backBufL, false, 0.0f);
    }
    PBInit_SetAmbient(g_dll->ambient);
    PBDraw_Reset();
    PB_424ef0n();
    PBInetScore_42b300(true);
    PBSupt_SetLightFlag(0, g_table->numObjects - 1);
    if (g_47bdc4 > 1 && g_47bba4 != g_47bdc8) {
        PBInit_YourTurn();
        g_47bba4 = g_47bdc8;
    }
    PBLight_Reset(g_dll->numLights);
    PBLight_CalcPositions();
    if (g_dll->OnStart)
        g_dll->OnStart(g_curPlayerL->x80, g_47bb70);
    PBLight_CalcPositions();
    if (g_47bb6c == 2)              // table load mode 2 = new game
        g_curPlayerL->x80 = 1;
    g_47bb6c = 0;
    g_47bb70 = 0;
    g_47bb94 = true;
    g_scoreBoard->ResetTimer104();
    TBSetCursor(0, -1);
}

class PBRes {                        // TBAnim viewed as a TBResource
public:
    virtual bool Release();
    void Unload(unsigned int frame);     // 0x00431a30
};
struct PB3DBlock10;
void __fastcall FreeBlock10(PB3DBlock10* b);   // 0x00401740
void FreeFlippers();                     // 0x00404c20
void __fastcall PBLight_Reset(int n);    // 0x00417c60
void __fastcall PB_424ef0n();            // 0x00424ef0 (empty)
int __fastcall TBFile_RemoveVolumes(int priority);   // 0x004326b0
extern PB3DBlock10* g_489410;
extern HMODULE g_tableDll;               // 0x004893f0
struct PBTableDLLy { char pad[0x38]; void (__cdecl* OnUnload)(); };

static inline void FreeAnim(TBAnim*& a, const char* msg)
{
    if (a) {
        ((PBRes*)a)->Unload(0x1e61);
        if (!((PBRes*)a)->Release())
            PBError(msg, false);
    }
}
// Undoes PBInit_LoadTable: stops sound/anims/lights, frees the anims, 3D data, DLL and palette.
// FUNCTION: PINBALL 0x00428680
void __fastcall PBInit_FreeTable()
{
    PBInit_427ea0();
    PBInit_427d70();
    TBSound_Stop(-1);
    PB_424ef0n();
    PB_415ba0();
    PB_418000();
    PBLight_Reset(0x50);
    PBInit_SetTableMusic(false);
    FreeAnim(g_47bb74, "Failed to free obstructions");
    FreeAnim(g_47bb7c, "Failed to free lights");
    FreeAnim(g_47bb80, "Failed to free flippers");
    FreeAnim(g_47bb78, "Failed to free ambients");
    g_47bb74 = 0;
    g_47bb7c = 0;
    g_47bb80 = 0;
    g_47bb78 = 0;
    delete g_table;
    if (g_489410)                       // z-buffer (LoadZBuffer)
        FreeBlock10(g_489410);
    g_table = 0;
    g_489410 = 0;
    if (g_48940c && ((PBTableDLLy*)g_48940c)->OnUnload)
        ((PBTableDLLy*)g_48940c)->OnUnload();
    g_48940c = 0;
    if (g_tableDll)
        FreeLibrary(g_tableDll);
    g_tableDll = 0;
    FreeFlippers();
    if (g_tablePal)
        delete g_tablePal;
    g_tablePal = 0;
    TBFile_RemoveVolumes(0x7b);
    g_47c058 = 4000;
}

void __fastcall PBInit_LoadAnim4(bool play);
// Table objects (1.TBA) and lights (3.TBA) are required; ambients (4.TBA) are optional.
// FUNCTION: PINBALL 0x00428820
void __fastcall PBInit_LoadTableAnims()
{
    char name[80];
    PBGetTableFilename(name, "1.TBA");
    g_47bb74 = TBAnim_Load(name, 0);
    if (!g_47bb74)
        PBError("Invalid game resource file. Please re-install Pinball.", true);
    else
        g_47bb74->SetId(0x1e61);
    PBGetTableFilename(name, "3.TBA");
    g_47bb7c = TBAnim_Load(name, 0);
    if (!g_47bb7c)
        PBError("Invalid game resource file. Please re-install Pinball.", true);
    else
        g_47bb7c->SetId(0x1e61);
    PBInit_LoadAnim4(true);
}

// FUNCTION: PINBALL 0x004288b0
void __fastcall PBInit_LoadAnim4(bool play)
{
    char name[80];
    PBGetTableFilename(name, "4.TBA");
    g_47bb78 = TBAnim_Load(name, 0);
    if (g_47bb78) {
        if (play)
            g_scoreBoard->Interrupt1(5, 0x4e2f, 2, 0);
        g_47bb78->SetId(0x1e61);
    }
}

// FUNCTION: PINBALL 0x00428910
void __fastcall PBInit_LoadAnim2()
{
    char name[80];
    PBGetTableFilename(name, "2.TBA");
    g_47bb80 = TBAnim_Load(name, 0);
    if (!g_47bb80) {
        PBError("Invalid game resource file. Please re-install Pinball.", true);
        return;
    }
    g_47bb80->SetId(0x1e61);
}
