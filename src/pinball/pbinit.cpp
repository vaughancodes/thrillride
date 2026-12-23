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

extern TBBitmapTable* g_ballImages; // 0x0047bb84 COMMON.TBB
extern TBAnim* g_bullseyeAnim; // 0x0047bb88 BULLSEYE.TBA
extern TBAnim* g_obstructionAnim;    // 0x0047bb74 <table>1.TBA  table objects ("obstructions")
extern TBAnim* g_ambientAnim; // 0x0047bb78 <table>4.TBA  ambient animations (optional)
extern TBAnim* g_lightAnim; // 0x0047bb7c <table>3.TBA  lights
extern TBAnim* g_flipperAnim;        // 0x0047bb80 <table>2.TBA  flippers
void __fastcall PBDraw_FreeBallMask();
void __fastcall PBDraw_LoadBallMask();

extern bool g_musicOn; // 0x0047b610 ambient sound on
extern bool g_soundOn; // 0x0047b611 sound effects on
extern bool g_voiceOn; // 0x0047b612 music on
extern int g_voiceVolume; // 0x0047b61c music volume
extern int g_ambientSound; // 0x0047c058 current ambient sound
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
extern int g_musicVolume; // 0x0047b614 ambient volume
extern int g_soundVolume; // 0x0047b618 effects volume
void __fastcall TBSound_Idle();              // 0x00441270
extern bool g_tableMusicOn; // 0x004893ec

// ---- PBInit (0x00426720) ----
BOOL __fastcall TBIsAlreadyRunning(const char* className);   // 0x004339b0
int __fastcall TBAtomAlloc(int nTables, int nShort, int nLong);   // 0x0044cf70
class PBMap {                        // pinball/pbmap.h
public:
    PBMap();                         // 0x0042ebf0
    char pad[0xe];
    char m_dirty;                    // +0x0e full redraw needed
    char pad0f;
};
#include "pinball/pbrandom.h"        // TBRandom g_random
extern PBMap* g_map;                 // 0x0048974c
extern int g_curPlayer; // 0x0047bdc8
void __fastcall PBInit_MountVolume(const char* name, int variant, int priority);
extern int g_screenW;                // 0x004893fc
extern int g_screenH;                // 0x00489400
extern int g_screenBpp;              // 0x00489404
struct PBBallL {                     // PBBall (pinball/pbcore.h), 0xf0 bytes
    char pad[0x78];
    int active;                      // +0x78 in play
    int savedTime;                   // +0x7c
    int mask;                        // +0x80 lamp mask bit
    int index;                       // +0x84
    char pad88[0xf0 - 0x88];
};
extern PBBallL* g_balls;             // 0x0047bb58
extern char** g_argv;                // 0x004900ac
extern const char* g_language;       // 0x004734fc
extern bool g_noInput;               // 0x0046f69a
extern bool g_useShiftKeys; // 0x0047b740 use input device
extern bool g_fullScreen; // 0x0047b741 hide menu bar
extern int g_bitDepth; // 0x0047b754 video bit depth
extern int g_audioDepth; // 0x0047b758 sound bit depth
extern int g_tbSoundKeep; // 0x004900a0
extern int g_tbSoundCtrlPan; // 0x00474680
class PBBufL;                        // TBBuffer view, below
extern PBBufL* g_backBuf;            // 0x00489428
extern PBBufL* g_frontBuf;           // 0x00489424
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
void __fastcall PlayTimer(int a);
void __fastcall PBTimer_Init();
void __fastcall InitFlippers();
void __fastcall PBStub();
void __fastcall PBLight_Init();
void __fastcall PBAnim_Init();
void __fastcall PBSparkle_Init();
void LoadHighScores();
void __fastcall InitShell();
int EnableJoysticks();
#include "pinball/pbplayer.h"        // PBPlayer, g_players, g_curPlayerRec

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
    g_balls = (PBBallL*)TBMalloc(0xf00, 1);
#line 81
    PBAssert(g_balls != 0, true, PBINIT_FILE, __LINE__, "Ran out of memory or disk space.");
    g_map = new PBMap;
    LoadSettings(false);
    for (int i = 0; g_argv && g_argv[i]; i++) {   // accept /switch as well as -switch
        if (*g_argv[i] == '/')
            *g_argv[i] = '-';
    }
    PBInit_MountVolume("Text", -1, 0);
    TBLoadText(1000, "TEXT.TBT", 0);
    TBLoadText(2000, "SHELL.TBT", 0);
    PBInit_MountVolume("Common", -1, 0);
    PBInit_MountVolume("Common", g_bitDepth, 0);    // variant = video bit depth
    PBInit_MountVolume("Sfx", g_audioDepth, 0);       // variant = sound bit depth
    PBInit_MountVolume("Music", g_audioDepth, 0);
    PBInit_MountVolume("Voice", -1, 0);
    PBInit_MountVolume("Menus", g_bitDepth, 0);
    g_language = "ENGLISH";
    CreateMainWindow();
    bool input = !g_noInput && InitInput();
    if (g_useShiftKeys)
        g_useShiftKeys = input;
    TBSetCursor(-5, -1);
    ResizeBuffers(800, 600);
    if (!g_backBuf || !g_frontBuf)
        return false;
    if (!TBSoundOpenDirect(2999, 999, 0, 0))     // effects: ids 3000..
        PBError("Unable to initialize sound system.", false);
    TBSoundOpenStream(3999, 999, 0);             // ambient loops: 4000..
    TBSoundOpenStream(4999, 999, 0);             // music: 5000..
    TBSoundSetFormat(2, 0x5622, g_audioDepth == 16 ? 16 : 8);   // stereo 22050 Hz
    g_tbSoundKeep = 1;
    g_tbSoundCtrlPan = 1;
    PBDraw_Init();
    PBInit_LoadCommon();
    g_ambientSound = 4000;                              // default ambient loop
    g_demoTime = 0;
    for (int j = 0; j < 4; j++)
        TBStrCpy(g_players[j].table, "TBL6MAIN");   // every player starts on the main table
    TBSetCursor(0, -1);
    if (g_fullScreen)
        HideMenuBar();
    PlayTimer(1);
    PBTimer_Init();
    InitFlippers();
    PBStub();
    PBLight_Init();
    PBAnim_Init();
    PBSparkle_Init();
    LoadHighScores();
    InitShell();
    g_random.Warmup(timeGetTime() % 1000);          // seed by time
    g_scoreBoard = new ScoreBoardContainer;
    g_scoreBoard->Layout();
    EnableJoysticks();
    g_curPlayerRec = &g_players[g_curPlayer];
    return true;
}

// FUNCTION: PINBALL 0x00426ad0
void __fastcall PBInit_LoadCommon()
{
    char name[80];
    TBStrCpy(name, "BULLSEYE.TBA");
    g_bullseyeAnim = TBAnim_Load(name, 0);
    if (!g_bullseyeAnim)
        PBError("Failed to load bullseye anim!", false);
    else
        g_bullseyeAnim->SetId(0x1e61);    // same tag that 0x431a30 gets before every Release
    TBStrCpy(name, "COMMON.TBB");
    g_ballImages = TBBitmapTable_Load(name, g_tbBitmapOption);
    if (!g_ballImages)
        PBError("Failed to find 'common' bitmap table!", false);
    else
        g_ballImages->Select(-1);
    PBDraw_LoadBallMask();
    for (int i = 3001; i < 3030; i++)     // shared effects kept loaded
        TBSound_Load(i);
}
// Frees what PBInit_LoadCommon loaded.
// FUNCTION: PINBALL 0x00426b70
void __fastcall PBInit_FreeCommon()
{
    if (g_bullseyeAnim)
        g_bullseyeAnim->Release();
    g_bullseyeAnim = 0;
    if (g_ballImages)
        g_ballImages->Release();
    g_ballImages = 0;
    PBDraw_FreeBallMask();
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

void __fastcall PBInit_FlushMusic();

extern int g_curPlayer; // 0x0047bdc8 current player index
extern int g_numBalls; // 0x0047b620 balls per game
extern bool g_endOfBall; // 0x0047bb90 ball drained, end-of-ball pending
extern bool g_gameOver; // 0x0047bb93 game over
extern bool g_newBall; // 0x0047bb94
void __fastcall PBInit_CheckTurnTime();
void __fastcall PBInit_Congratulate();
int __fastcall PBInit_BonusCountDown();
int __fastcall PBInit_AskContinue();
void __fastcall PBInit_AskPlayAgain();
void __fastcall PBAnim_Shutdown();
void __fastcall PBObj_StopAll();
bool __fastcall CheckHighScore(PBPlayer* p);
void __fastcall PBStub();
void __fastcall PBUpdateMenu();
void __fastcall PBInit_UpdateSound();
void __fastcall PBQueueMusic(int track, int mode, int slot);
void __fastcall PBApi_SetTable(const char* name, int mode, int b);   // 0x004259e0
// Called every frame: once a drained ball's bonus has been counted, gives the next player the
// table (multiplayer), awards an extra ball, or offers a continue / ends the game.
// FUNCTION: PINBALL 0x00426cf0
void __fastcall PBInit_EndBall()
{
    PBInit_CheckTurnTime();
    if (!g_endOfBall || PBInit_BonusCountDown())
        return;
    g_endOfBall = false;
    g_newBall = true;
    if (g_numPlayers > 1 && !g_curPlayerRec->extraBalls) {      // g_numPlayers = number of players
        PBAnim_Shutdown();
        PBObj_StopAll();
        if (g_tableDLL && g_tableDLL->Save)      // keep this player's table state
            g_tableDLL->Save();
        if (!g_curPlayerRec->ballsLeft && !CheckHighScore(g_curPlayerRec))
            PBStub();
        // DECOMP: volatile read = stand-in. The original's load of g_curPlayer here did not take a step of
        // the scratch-register cursor (compiler_rules.md H1); a volatile read is split late into the
        // lowest free register like that, a plain read takes the cursor's eax and every later temp lags.
        g_curPlayer = (*(volatile int*)&g_curPlayer + 1) % g_numPlayers;    // next player's turn
        g_curPlayerRec = &g_players[g_curPlayer];
        if (!g_curPlayerRec->ballsLeft) {               // everyone is out of balls
            g_gameOver = true;
            PBUpdateMenu();
            PBInit_Congratulate();
            PBInit_AskPlayAgain();
        } else
            PBApi_SetTable(g_curPlayerRec->table, g_curPlayerRec->loadMode, 0);
    } else if (g_curPlayerRec->extraBalls) {
        if (g_numPlayers > 1)
            PBQueueMusic(0x5a, 1, -1);
        g_scoreBoard->Message3T(5, 0x4e3d, 0, 0, 0x4f6b, 0, 3, 0);
    } else if (!g_curPlayerRec->ballsLeft) {
        CheckHighScore(g_curPlayerRec);
        if (g_curPlayerRec->continues && PBInit_AskContinue()) {
            g_curPlayerRec->continues--;
            g_curPlayerRec->bonus = 0;
            g_curPlayerRec->score = 0;
            g_curPlayerRec->negScore = 0;
            g_curPlayerRec->ballsLeft = g_numBalls;
        } else {
            g_gameOver = true;
            PBUpdateMenu();
            PBInit_UpdateSound();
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
extern int g_btnLeft; // 0x0047bbac buttons held
extern int g_btnRight; // 0x0047bbb0
extern int g_btnPlunger; // 0x0047bba8
extern int g_tbMouseLeft; // 0x0048aa00
extern bool g_tilted; // 0x0047bb95
void __fastcall PBResetBonusMultiplier();     // 0x0042d0b0
void __fastcall PBReleaseBonusMultiplier();     // 0x0042d0e0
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
    if (!g_curPlayerRec->bonus && !s_bcState) {
        PBResetBonusMultiplier();
        return 0;
    }
    if (TBSound_IsPlaying(0xbc4))
        return 1;
    if (g_tilted) {
        g_tilted = false;
        PBLight_Resume();
        return 0;
    }
    if (g_bcSkip == -1) {
        if (!g_btnLeft && !g_btnRight && !g_btnPlunger && !g_tbMouseLeft)
            g_bcSkip = 0;
    } else if (g_bcSkip == 0) {
        if (g_btnLeft || g_btnRight || g_btnPlunger || g_tbMouseLeft) {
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
            s_bcTotal = (int)g_curPlayerRec->bonus;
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
        n = g_curPlayerRec->thrillPoints;
        plural = n != 1;
        if (!n) {
            s_bcState = 2;
            return 1;
        }
        if (s_bcTotal + n * 5000 > s_bcShown) {
            if (!TBSound_IsPlaying(0xd46)) {
                BCLoopSound(0xd46);
                g_scoreBoard->Interrupt(4, plural + 0x4e33, g_curPlayerRec->thrillPoints, 0x4e23, s_bcShown, 0, 0,
                                        3, 0, 0, 0x5a);
                s_bcNext = g_curTime + 30;
                s_bcShown += g_bcStep;
            }
        } else {
            TBSound_Stop(s_bcSound);
            s_bcSound = 0;
            s_bcShown = s_bcTotal += g_curPlayerRec->thrillPoints * 5000;
            g_scoreBoard->Interrupt(4, plural + 0x4e33, g_curPlayerRec->thrillPoints, 0x4e23, s_bcTotal, 0, 0, 3,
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
        n = g_curPlayerRec->brassRings;
        plural = n != 1;
        if (!n) {
            s_bcState = 3;
            return 1;
        }
        if (s_bcTotal + n * 10000 > s_bcShown) {
            if (!TBSound_IsPlaying(0xd36)) {
                BCLoopSound(0xd36);
                g_scoreBoard->Interrupt(4, plural + 0x4e35, g_curPlayerRec->brassRings, 0x4e23, s_bcShown, 0, 0,
                                        3, 0, 0, 0x5a);
                s_bcNext = g_curTime + 30;
                s_bcShown += g_bcStep;
            }
        } else {
            TBSound_Stop(s_bcSound);
            s_bcSound = 0;
            s_bcShown = s_bcTotal += g_curPlayerRec->brassRings * 10000;
            g_scoreBoard->Interrupt(4, plural + 0x4e35, g_curPlayerRec->brassRings, 0x4e23, s_bcTotal, 0, 0, 3,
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
        n = g_curPlayerRec->ridePhotos;
        plural = n != 1;
        if (!n) {
            s_bcState = 4;
            return 1;
        }
        if (s_bcTotal + n * 15000 > s_bcShown) {
            if (!TBSound_IsPlaying(0xced)) {
                BCLoopSound(0xced);
                g_scoreBoard->Interrupt(4, plural + 0x4e37, g_curPlayerRec->ridePhotos, 0x4e23, s_bcShown, 0, 0,
                                        3, 0, 0, 0x5a);
                s_bcNext = g_curTime + 30;
                s_bcShown += g_bcStep;
            }
        } else {
            TBSound_Stop(s_bcSound);
            s_bcSound = 0;
            s_bcShown = s_bcTotal += g_curPlayerRec->ridePhotos * 15000;
            // DECOMP: the original shows the bonus1 string here (0x4e33, tail-merged with case 1)
            g_scoreBoard->Interrupt(4, plural + 0x4e33, g_curPlayerRec->ridePhotos, 0x4e23, s_bcTotal, 0, 0, 3,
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
        if (g_curPlayerRec->bonusMult < 2) {
            s_bcState = 5;
            return 1;
        }
        if (g_curPlayerRec->bonusMult * s_bcTotal > s_bcShown) {
            if (!TBSound_IsPlaying(0xd04)) {
                BCLoopSound(0xd04);
                g_scoreBoard->Interrupt(4, 0x4e32, g_curPlayerRec->bonusMult, 0x4e23, s_bcShown, 0, 0, 3, 0, 0,
                                        0x5a);
                s_bcNext = g_curTime + 1000;
                s_bcShown += s_bcTotal;
            }
        } else {
            TBSound_Stop(s_bcSound);
            s_bcSound = 0;
            PBPlayer* cp = g_curPlayerRec;   // DECOMP: named local: s_bcTotal loaded first (imul eax,[mult])
            s_bcShown = s_bcTotal = s_bcTotal * cp->bonusMult;
            g_scoreBoard->Interrupt(4, 0x4e32, cp->bonusMult, 0x4e23, s_bcShown, 0, 0, 3, 0, 0, 0x5a);
            s_bcState++;
            s_bcNext = g_curTime + 1000;
            return 1;
        }
        return 1;
    case 5:
        s_bcTotal = (int)g_curPlayerRec->bonus +
                    (g_curPlayerRec->ridePhotos * 3 + g_curPlayerRec->brassRings * 2 + g_curPlayerRec->thrillPoints) * 5000;
        s_bcTotal *= g_curPlayerRec->bonusMult > 0 ? g_curPlayerRec->bonusMult : 1;   // DECOMP: ternary: imul eax,ecx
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
        g_curPlayerRec->bonus +=
            (g_curPlayerRec->ridePhotos * 3 + g_curPlayerRec->brassRings * 2 + g_curPlayerRec->thrillPoints) * 5000;
        n = g_curPlayerRec->bonusMult;
        if (n <= 0)
            n = 1;
        g_curPlayerRec->bonus *= n;
        PBAddScore((unsigned int)g_curPlayerRec->bonus);
        g_curPlayerRec->bonus = 0;
        PBResetBonusMultiplier();
        PBReleaseBonusMultiplier();
        s_bcState = 0;
        g_bcStep = 100;
        s_bcNext = 0;
        s_bcShown = 0;
        g_bcSkip = -1;
        g_endOfBall = false;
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
    PBInit_FlushMusic();
    return PBMessageBox("Your game is over. Would you like to continue this game?", "YES", "NO", 0,
                 "VerdanaB18.TBF", 0x27);
}

// FUNCTION: PINBALL 0x004277e0
void __fastcall PBInit_AskPlayAgain()
{
    PBInit_FlushMusic();
    if (!g_demoMode && PBMessageBox("Game Over. Would you like to play again?", "YES", "NO", 0,
                                  "VerdanaB18.TBF", 0x27) == 1) {
        g_exitCode = 5;               // game-loop exit code: play again
        return;
    }
    g_exitCode = 7;                   // game-loop exit code: game over
}

static double s_turnEnd;             // 0x0047b258  PBGetSeconds() when the current turn runs out
static double s_turnLeft;            // 0x0047b260  seconds left at the last check
extern int g_timeLimit; // 0x0047b624 turn time limit (minutes, 0 = none)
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
    for (int i = 0; i < g_numPlayers; i++) {
        if (g_players[i].score > bestScore || best == -1) {
            best = i;
            bestScore = g_players[i].score;
        }
    }
    sprintf(buf, "Congratulations, %s, you won!", g_players[best].name);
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
    if (g_numPlayers > 1 && !g_endOfBall && g_timeLimit && s_turnEnd > 0.0) {
        double now = PBGetSeconds();
        double left = s_turnEnd - now;
        int warn = 0;
        if (s_turnLeft > 16.0 && left <= 16.0)
            warn = 15;
        else if (s_turnLeft > 31.0 && left <= 31.0)
            warn = 30;
        else if (s_turnLeft > 61.0 && left <= 61.0 && g_timeLimit > 1)
            warn = 60;
        else if (s_turnLeft > 121.0 && left <= 121.0 && g_timeLimit > 2)
            warn = 120;
        s_turnLeft = left;
        if (warn)
            g_scoreBoard->Interrupt(5, 0x4e44, warn, 0, 0, 0, 0, 1, (int)PBInit_TurnWarning, 0, 0x12);
        if (now > s_turnEnd && FlippersVisible()) {
            SetFlippersVisible(false);
            PBPlaySound(0xbc4, 0, 100, false, false, -1);
            g_scoreBoard->Interrupt(4, 0x4e45, 0, 0x4e46, g_timeLimit, 0, 0, 4, 0, 0, 0x48);
        }
    }
}

// FUNCTION: PINBALL 0x00427a90
void __fastcall PBInit_YourTurn()
{
    char buf[280];
    PBQueueMusic(g_curPlayer + 0x56, 2, -1);      // per-player jingle, tracks 0x56..0x59
    sprintf(buf, "%s, it is your turn. Click OK to resume.", g_players[g_curPlayer].name);
    PBMessageBox(buf, "OK", 0, 0, "VerdanaB18.TBF", 0x27);
    if (g_timeLimit)
        s_turnEnd = PBGetSeconds() + g_timeLimit * 60 + 5.0;     // limit plus 5 s grace
}

bool __fastcall PBInit_PlayMusic(int id);
// Per-frame sound service: keeps the ambient loop going, starts delayed effects when due and
// moves the music queue along when the current track has finished.
// FUNCTION: PINBALL 0x00427b20
void __fastcall PBInit_UpdateSound()
{
    TBSound_Idle();
    if (g_paused)
        return;
    if (g_musicOn && g_musicVolume > 0 && !TBSound_IsPlaying(g_ambientSound))
        TBSound_Play(g_ambientSound, 0, 3, 0, g_musicVolume, 0);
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
    if (g_voiceOn) {
        if (s_music && TBSound_IsPlaying(s_music))
            return false;
        TBSound_Unload(s_music);
        s_music = id;
        TBSound_Play(id, 1, 4, 0, g_voiceVolume, 0);
    }
    return true;
}

// FUNCTION: PINBALL 0x00427c80
void __fastcall PBInit_SetAmbient(int id)
{
    if (g_musicOn) {
        if (id && TBSound_IsPlaying(id))
            return;
        TBSound_Stop(g_ambientSound);
    }
    g_ambientSound = id;
}
// volPct = percent of the effects volume (results below 20 are dropped); b1/b2 become play
// flags 2/4; delay > 0 queues the sound for `delay` ms later (16 slots).
// FUNCTION: PINBALL 0x00427cb0
void __fastcall PBPlaySound(int id, int pan, int volPct, bool b1, bool b2, int delay)
{
    if (!g_soundOn)
        return;
    int vol = g_soundVolume * volPct / 100;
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
void __fastcall PBInit_ClearQueuedSounds()
{
    memset(s_queued, 0, sizeof(s_queued));
}
// false: switch the ambient loop to the default (4000), remembering the old one; true: restore it.
// FUNCTION: PINBALL 0x00427d90
void __fastcall PBInit_DefaultAmbient(bool restore)
{
    if (!g_musicOn || g_musicVolume <= 0)
        return;
    if (!restore) {
        if (g_ambientSound == 4000 && TBSound_IsPlaying(4000))
            return;
        TBSound_Stop(g_ambientSound);
        s_prevAmbient = g_ambientSound;
        g_ambientSound = 4000;
        TBSound_Play(4000, 0, 3, 0, g_musicVolume, 0);
        return;
    }
    if (s_prevAmbient) {
        TBSound_Stop(g_ambientSound);
        g_ambientSound = s_prevAmbient;
        TBSound_Play(s_prevAmbient, 0, 3, 0, g_musicVolume, 0);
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
void __fastcall PBInit_FlushMusic()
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
    if (!g_voiceOn)
        return;
    if (track <= 0)
        return;
    if (track < 0x5e) {
        unsigned int mask = g_musicVariants[track];
        if (!mask)
            return;
        int v = slot;
        if (v < 0) {
            v = g_random.Rand(3);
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
        PBInit_FlushMusic();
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
// Tells the table DLL to start (true) / stop its music; g_tableMusicOn tracks the current state.
// FUNCTION: PINBALL 0x00427fd0
void __fastcall PBInit_SetTableMusic(bool on)
{
    if (!on) {
        if (g_tableMusicOn) {
X:          g_tableMusicOn = false;
            if (g_tableDLL->Sounds)
                g_tableDLL->Sounds(0);
        }
    } else if (!g_tableMusicOn && g_soundOn) {
        if (g_tableDLL->Sounds)
            g_tableDLL->Sounds(1);
        g_tableMusicOn = true;
        // DECOMP: dead re-test (g_tableMusicOn was just set) + goto into the OFF arm: no code, but it lays the
        // exit out after the OFF arm (pop ecx; ret) with ON's failing tests jumping back to it, as in the orig.
        if (!g_tableMusicOn)
            goto X;
    }
}

// ---- LoadTable (0x00428020) ----
class PBTable {                      // 0x54 bytes (pb3d)
public:
    PBTable() { memset(this, 0, sizeof(*this)); revision = 1; }
    ~PBTable();                                          // 0x00401540
    bool Load(const char* name, bool noHooks);           // 0x00401000
    int numWires;                    // +0x00 table objects (pbcore.h PBWire)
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
    virtual void Destroy();                              // +0x00 (virtual dtor)
    virtual void Invalidate(PBRectL* r);                 // +0x04
    virtual void Lock(int a);                            // +0x08
    virtual void Unlock(int a);                          // +0x0c
    virtual void RealizePalette(int a);                  // +0x10
    virtual void SetPalette(PBPalL* pal);                // +0x14
    virtual void DrawBitmap(PBBitmapL* src, int x, int y, int flags);   // +0x18
    void SetClipRect(int x, int y, int w, int h);        // 0x0041abf0
    unsigned int SetFlags(unsigned int f);               // 0x0041ae50
    unsigned int ClearFlags(unsigned int f);             // 0x0041aed0
    void SetMode(unsigned int c);                        // 0x0041afc0
    PBBitmapL* GetBitmap();                              // 0x00419180
    void UpdateAll() { PBRectL r(0, 0, w, h); Invalidate(&r); }  // TBBuffer::UpdateAll 0x00408f80, inlined here
    char pad04[0x30 - 4];
    int w;                           // +0x30
    int h;                           // +0x34
};
extern PBBufL* g_tbCurBuffer;        // 0x0047b120
struct PBZBuffer { char pad[0x10]; void* data; };   // pb3d LoadZBuffer
extern PBZBuffer* g_zbuf;               // 0x00489410
extern void* g_zBuffer;              // 0x0047b128
extern HMODULE g_tableModule;           // 0x004893f0
typedef void (__cdecl* PBInitTableFn)(void* api, TableDesc** out);
extern char g_tableApi[];            // 0x004673d0
struct PBZoneObj { PBRectL rect; char pad10[0x110 - 0x10]; int frame; };
extern PBZoneObj** g_flippers;          // 0x004769f8
extern int g_numFlippers;               // 0x0047bb68
extern bool g_paused; // 0x0047bb91
extern bool g_newBall; // 0x0047bb94
extern bool g_tilted; // 0x0047bb95
extern int g_tiltWarnings; // 0x0047bb9c
extern int g_tiltTime; // 0x0047bba0
extern int g_lastTurnPlayer; // 0x0047bba4
extern int g_tableLoadMode; // 0x0047bb6c
extern int g_tableStartParam; // 0x0047bb70
void __fastcall PBGetTableFilename(char* out, const char* suffix);
PBZBuffer* __fastcall LoadZBuffer(const char* name);       // 0x004015c0
void __cdecl NullStub(const char* fmt, ...);            // 0x00402040
void __fastcall PBDraw_SetPalette(PBPalL* pal);         // 0x004169a0
void AttachWindowBuffer();                              // 0x004144f0
PBBufL* __fastcall TBSetCurrentBufferL(PBBufL* b);       // 0x00418db0
unsigned int __fastcall PBMapColor(PBBufL* s, unsigned int c);   // 0x0042e1d0
void __fastcall SetFadeImage(int which, PBBufL* img);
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
void __fastcall PBPlunger_Update(bool a);             // 0x0042b300
void __fastcall PBSupt_SetLightFlag(int first, int last);
void __fastcall PBLight_Reset(int n);
void __fastcall PBLight_CalcPositions();
void __fastcall PBInit_YourTurn();
int __fastcall TBFile_RemoveVolumes(int priority);
void __fastcall PBStub();
// Loads the current player's table (g_curPlayerRec->table) and starts it; load failures are fatal.
// FUNCTION: PINBALL 0x00428020
void __fastcall PBInit_LoadTable()
{
    char path[260];
    g_paused = false;
    TBSetCursor(-5, -1);
    TBSetCurrentBufferL(g_backBuf);
    g_tbCurBuffer->SetClipRect(0, 0, g_tbCurBuffer->w, g_tbCurBuffer->h);
    g_newBall = false;
    g_map->m_dirty = true;
    PBInit_FreeTable();
    g_tiltWarnings = 0;
    g_tilted = false;
    g_tiltTime = 0;
    g_numFlippers = 0;
    for (int i = 0; i < 16; i++) {
        g_balls[i].active = 0;
        g_balls[i].mask = 1 << i;
        g_balls[i].index = i;
    }
    PBGetTableFilename(path, ".DLL");
    PBInitTableFn init;
    g_tableModule = LoadLibraryA(path);
    if (g_tableModule && (init = (PBInitTableFn)GetProcAddress(g_tableModule, "InitTable")) != 0)
        init(g_tableApi, &g_tableDLL);
    else
        PBError("Invalid game DLL. Please re-install Pinball.", true);
    TBFile_RemoveVolumes(0x7b);                                // drop the previous table's volume
    PBInit_MountVolume(g_curPlayerRec->table, g_bitDepth, 0x7b);
    PBGetTableFilename(path, ".PIN");
    g_table = new PBTable;
    if (!g_table || !g_table->Load(path, false))
        PBError("Invalid game resource file. Please re-install Pinball.", true);
    if (g_table->revision != g_tableDLL->revision)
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
    TBSetCurrentBufferL(g_backBuf);
    g_backBuf->SetMode(PBMapColor(g_backBuf, 0x1000000));
    SetFadeImage(1, g_backBuf);
    {
        g_backBuf->UpdateAll();
    }
    g_tbCurBuffer->SetPalette(g_tablePal);
    g_tbCurBuffer->RealizePalette(0);
    PBInit_LoadAnim2();
    TBSetCurrentBufferL(g_frontBuf);
    PBGetTableFilename(path, ".TBB");
    PBDraw_LoadBackground(path);
    ResetFlippers(true, false);
    TBSetCurrentBufferL(g_backBuf);
    g_backBuf->SetFlags(4);
    g_backBuf->SetClipRect(0, 0, g_tbCurBuffer->w, g_tbCurBuffer->h);
    g_backBuf->DrawBitmap(g_frontBuf->GetBitmap(), 0, 0, 0);     // background into the back buffer
    g_backBuf->ClearFlags(4);
    g_tbCurBuffer->SetClipRect(0, 0, g_tbCurBuffer->w, g_tbCurBuffer->h);
    {
        PBRectL full(0, 0, g_tbCurBuffer->w, g_tbCurBuffer->h);
        PBDraw_Restore(&full, 8);
        SetFadeImage(2, g_tbCurBuffer);
        PBFadeScreen(g_tbCurBuffer, false, 0.0f);
        if (!TBStrICmp(g_curPlayerRec->table, "TBL6MAIN"))
            PBDraw_Message(0x4e47);
        else if (!TBStrICmp(g_curPlayerRec->table, "TBL6A"))
            PBDraw_Message(0x4e48);
        else if (!TBStrICmp(g_curPlayerRec->table, "TBL6B"))
            PBDraw_Message(0x4e49);
        else
            PBDraw_Message(0x4e40);     // per-table loading caption; 0x4e40 for any other table
        SetFadeImage(1, g_tbCurBuffer);
        g_scoreBoard->Interrupt1(5, 0x4e2c, 2, 0);
        PBInit_LoadTableAnims();
        PBTimer_ClearAll();
        g_scoreBoard->Interrupt1(5, 0x4e30, 2, 0);
        PBInit_SetTableMusic(true);
        PBGetTableFilename(path, ".TBB");
        TBSetCurrentBufferL(g_frontBuf);
        PBDraw_LoadBackground(path);
        TBSetCurrentBufferL(g_backBuf);
        g_tbCurBuffer->SetClipRect(0, 0, g_tbCurBuffer->w, g_tbCurBuffer->h);
        PBDraw_Restore(&full, 4);
        ResetFlippers(true, false);
        for (int z = 0; z < g_numFlippers; z++) {    // cache each flipper's sprite rect
            PBZoneObj* o = g_flippers[z];
            PBRectL fr;
            g_flipperAnim->GetFrameRect(o->frame, (int*)&fr);
            o->rect = fr;
        }
        SetFadeImage(2, g_backBuf);
        PBFadeScreen(g_backBuf, false, 0.0f);
    }
    PBInit_SetAmbient(g_tableDLL->music);
    PBDraw_Reset();
    PBStub();
    PBPlunger_Update(true);
    PBSupt_SetLightFlag(0, g_table->numWires - 1);
    if (g_numPlayers > 1 && g_lastTurnPlayer != g_curPlayer) {
        PBInit_YourTurn();
        g_lastTurnPlayer = g_curPlayer;
    }
    PBLight_Reset(g_tableDLL->numLights);
    PBLight_CalcPositions();
    if (g_tableDLL->Start)
        g_tableDLL->Start(g_curPlayerRec->loadMode, g_tableStartParam);
    PBLight_CalcPositions();
    if (g_tableLoadMode == 2)              // table load mode 2 = new game
        g_curPlayerRec->loadMode = 1;
    g_tableLoadMode = 0;
    g_tableStartParam = 0;
    g_newBall = true;
    g_scoreBoard->ClearTimer();
    TBSetCursor(0, -1);
}

class PBRes {                        // TBAnim viewed as a TBResource
public:
    virtual bool Release();
    void Unload(unsigned int frame);     // 0x00431a30
};
void __fastcall FreeZBuffer(PBZBuffer* b);   // 0x00401740
void FreeFlippers();                     // 0x00404c20
void __fastcall PBLight_Reset(int n);    // 0x00417c60
void __fastcall PBStub();            // 0x00424ef0 (empty)
int __fastcall TBFile_RemoveVolumes(int priority);   // 0x004326b0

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
    PBInit_FlushMusic();
    PBInit_ClearQueuedSounds();
    TBSound_Stop(-1);
    PBStub();
    PBAnim_Shutdown();
    PBObj_StopAll();
    PBLight_Reset(0x50);
    PBInit_SetTableMusic(false);
    FreeAnim(g_obstructionAnim, "Failed to free obstructions");
    FreeAnim(g_lightAnim, "Failed to free lights");
    FreeAnim(g_flipperAnim, "Failed to free flippers");
    FreeAnim(g_ambientAnim, "Failed to free ambients");
    g_obstructionAnim = 0;
    g_lightAnim = 0;
    g_flipperAnim = 0;
    g_ambientAnim = 0;
    delete g_table;
    if (g_zbuf)                       // z-buffer (LoadZBuffer)
        FreeZBuffer(g_zbuf);
    g_table = 0;
    g_zbuf = 0;
    if (g_tableDLL && g_tableDLL->End)
        g_tableDLL->End();
    g_tableDLL = 0;
    if (g_tableModule)
        FreeLibrary(g_tableModule);
    g_tableModule = 0;
    FreeFlippers();
    if (g_tablePal)
        delete g_tablePal;
    g_tablePal = 0;
    TBFile_RemoveVolumes(0x7b);
    g_ambientSound = 4000;
}

void __fastcall PBInit_LoadAnim4(bool play);
// Table objects (1.TBA) and lights (3.TBA) are required; ambients (4.TBA) are optional.
// FUNCTION: PINBALL 0x00428820
void __fastcall PBInit_LoadTableAnims()
{
    char name[80];
    PBGetTableFilename(name, "1.TBA");
    g_obstructionAnim = TBAnim_Load(name, 0);
    if (!g_obstructionAnim)
        PBError("Invalid game resource file. Please re-install Pinball.", true);
    else
        g_obstructionAnim->SetId(0x1e61);
    PBGetTableFilename(name, "3.TBA");
    g_lightAnim = TBAnim_Load(name, 0);
    if (!g_lightAnim)
        PBError("Invalid game resource file. Please re-install Pinball.", true);
    else
        g_lightAnim->SetId(0x1e61);
    PBInit_LoadAnim4(true);
}

// FUNCTION: PINBALL 0x004288b0
void __fastcall PBInit_LoadAnim4(bool play)
{
    char name[80];
    PBGetTableFilename(name, "4.TBA");
    g_ambientAnim = TBAnim_Load(name, 0);
    if (g_ambientAnim) {
        if (play)
            g_scoreBoard->Interrupt1(5, 0x4e2f, 2, 0);
        g_ambientAnim->SetId(0x1e61);
    }
}

// FUNCTION: PINBALL 0x00428910
void __fastcall PBInit_LoadAnim2()
{
    char name[80];
    PBGetTableFilename(name, "2.TBA");
    g_flipperAnim = TBAnim_Load(name, 0);
    if (!g_flipperAnim) {
        PBError("Invalid game resource file. Please re-install Pinball.", true);
        return;
    }
    g_flipperAnim->SetId(0x1e61);
}
