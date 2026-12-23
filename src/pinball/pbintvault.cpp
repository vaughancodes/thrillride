#include "pinball/pbint.h"
#include <mmsystem.h>
#include <stdio.h>
#include "pinball/pbint_vault.h"
#include "pinball/pbint_screens.h"

// The vault screen ("Vault.TBI": web links, readme, park videos, table help) and a grab bag of
// shell support that lives in the same file: registry settings load/save, difficulty presets,
// shared shell resources, the text-button helpers every menu uses, window/full-screen handling
// and a few in-game hooks (pause key, ambient sounds).

extern int g_screenW;       // 0x004893fc
extern int g_screenH;       // 0x00489400
extern int g_screenBpp;     // 0x00489404

int __fastcall TBGetTotalMemory();              // 0x0042e370
void* __fastcall TBAlloc(UINT size, UINT flags);    // 0x004330c0
void __fastcall TBFree(void* p);                // 0x004330e0

static TBInterface* g_vaultIfc;    // 0x0047839c
static TBRegistry* g_registry;     // 0x004783b0
TBBuffer* g_vaultBuf;       // 0x00478398
TBFont* g_vaultFontHdr;     // 0x004783a0
TBFont* g_vaultFontBtn;     // 0x004783a4
TBFont* g_vaultFont;        // 0x004783a8
int g_vaultResult;          // 0x004783ac 0x5209 OK, -2 table help, -1 quit
int g_vaultMovie = -1;      // 0x0046dd30 last park video played (0/1), -1 = none yet
extern int g_demoTime;        // 0x0047c054
extern HWND g_tbHwnd;       // 0x00489b28
extern const char g_vaultHomeUrl[];     // 0x004701e8
extern const char g_vaultReadMe[];      // 0x00470220
extern const char g_vaultFile3[];       // 0x0047022c
extern const char g_vaultLblHome[];     // 0x0047018c
extern const char g_vaultLblHelp[];     // 0x0047019c
extern const char g_vaultLblReadMe[];   // 0x004701ac
extern const char g_vaultLblParkHome[]; // 0x004701c0
extern const char g_vaultLblParkVideo[]; // 0x004701d4
void __fastcall PBOpenDocument(const char* name);   // 0x0042e340
void __fastcall PBPlayMovie(const char* name);      // 0x0042e700

// Item proc for the vault buttons. Documents/URLs open in the shell; the park video button
// alternates between Hershey1 and Hershey2, starting with a random one.
// FUNCTION: PINBALL 0x00411f80
int __stdcall VaultProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp)
{
    if (msg != 0x100 && msg == 0x2400) {
    switch (wp) {
    case 0x5209:
        g_vaultResult = wp;
        return 1;
    case 0x520b:
        PBOpenDocument(g_vaultHomeUrl);
        return 1;
    case 0x520c:                // help: caller shows the table hint screen, then the vault again
        g_vaultResult = -2;
        return 1;
    case 0x520d:
        PBOpenDocument(g_vaultReadMe);
        return 1;
    case 0x520e:
        PBOpenDocument(g_vaultFile3);
        return 1;
    case 0x520f:
        if (g_vaultMovie < 0)
            g_vaultMovie = g_random.Rand(2);
        if (++g_vaultMovie >= 2)
            g_vaultMovie = 0;
        PBPlayMovie(TBSprintf("Hershey%d", g_vaultMovie + 1));
        return 1;
    default:
        return 1;
    }
    }
    return 0;
}

// Runs the vault screen; returns g_vaultResult.
// FUNCTION: PINBALL 0x00412070
int __fastcall VaultScreen()
{
    PBPauseTimers();
    TBSetCursor(-5, -1);
    g_vaultIfc = new TBInterface;
    if (!g_vaultIfc->Load("Vault.TBI", 0))
        TBError(false, true, "D:\\PB\\GAME\\SOURCE\\pbintvault.cpp", 147, 0);
    g_backBuf->SetWindow(0);
    g_vaultIfc->Show();
    g_vaultIfc->SetPos((800 - g_vaultIfc->m_width) / 2, (600 - g_vaultIfc->m_height) / 4);
    g_vaultBuf = new TBWinBuffer(800, 600, g_bitDepth, 1);
    ((TBWinBuffer*)g_vaultBuf)->SetWindow(g_hwnd);
    g_overlayBuf = g_vaultBuf;
    g_vaultIfc->SetBuffer(g_vaultBuf);
    TBSetCurrentBuffer(g_vaultBuf);
    g_vaultBuf->SetPalette(g_shellPal);
    g_vaultBuf->V10(0);
    g_vaultBuf->SetFlags(0x10);
    DrawWallpaper(g_vaultIfc);
    SetFocus(g_hwnd);
    g_vaultFontHdr = TBLoadFont("VerdanaB32.TBF");
    g_vaultFontBtn = TBLoadFont("VerdanaB24.TBF");
    g_vaultFont = TBLoadFont("VerdanaB18.TBF");
    TBAnimRes* banner = TBLoadAnim("bannerXX.tba", 0);
    UINT frame = 0;
    int dir = 1;
    int frames = 0;
    TBRect r;
    if (banner) {
        TBGetItemRect(21000, &r);
        frames = banner->NumFrames(-1);
        banner->Draw(0, r.x, r.y, 0);
    }
    CreateButton(0x5210, "VAULT", g_vaultFontBtn, 0, 0);
    CreateButton(0x520b, g_vaultLblHome, g_vaultFont, 0, 0);
    CreateButton(0x520c, g_vaultLblHelp, g_vaultFont, 0, 0);
    CreateButton(0x520d, g_vaultLblReadMe, g_vaultFont, 0, 0);
    CreateButton(0x520e, g_vaultLblParkHome, g_vaultFont, 0, 0);
    CreateButton(0x520f, g_vaultLblParkVideo, g_vaultFont, 0, 0);
    CreateButton(0x5209, "OK", g_vaultFontBtn, 21000, 0);
    SetFocus(g_hwnd);
    int oldProc = SetScreenHook((int)VaultProc);
    TBFlushInput();
    TBHotspotDispatch(0);
    TBHotspotRedraw(0, 0);
    g_demoTime = 0;
    g_vaultResult = 0;
    bool shown = false;
    while (g_vaultResult == 0 && TBEndDialog(-0x22, 1)) {
        if (g_exitCode == 1) {
            g_vaultResult = -1;
            break;
        }
        if (banner) {
            frame += dir;
            if ((int)frame >= frames) {
                frame = frames - 1;
                dir = -dir;
            }
            if ((int)frame < 0) {
                frame = 0;
                dir = -dir;
            }
            banner->Draw(frame, r.x, r.y, 0);
        }
        TBFlushInput();
        HandleDialogKeys();
        TBHotspotDispatch(0);
        TBHotspotRedraw(0, 0);
        if (!shown) {
            shown = true;
            SetFadeImage(2, (TBResource*)g_vaultBuf);
            PBFadeScreen(g_vaultBuf, false, 0.0f);
        }
        g_vaultBuf->V48(1);
        PBReadControls(false);
        PBInit_UpdateSound();
        if (g_fullScreen)
            UpdateMenuBar();
        TBSetCursor(-1, -1);
        TBSetCursor(0, 0);
    }
    SetFadeImage(1, (TBResource*)g_vaultBuf);
    g_backBuf->SetWindow(g_hwnd);
    g_overlayBuf = 0;
    g_vaultFontHdr->Release();
    g_vaultFontBtn->Release();
    g_vaultFont->Release();
    g_vaultFont = 0;
    g_vaultFontBtn = 0;
    g_vaultFontHdr = 0;
    delete g_vaultIfc;
    if (g_vaultBuf)
        delete g_vaultBuf;
    if (banner)
        banner->Release();
    SetScreenHook(oldProc);
    g_vaultBuf = 0;
    g_vaultIfc = 0;
    g_demoTime = 0;
    TBSetCursor(0, -1);
    SetFocus(g_tbHwnd);
    PBPauseTimers();
    if (g_vaultResult == -1)
        PBQuit();
    return g_vaultResult;
}

// First-run display depth guess: 16-bit only with at least 62MB of RAM and a memset speed over
// 125MB/s (384MB cleared through a 4MB block); otherwise 8-bit. Audio always starts at 8-bit.
// FUNCTION: PINBALL 0x00412550
void __fastcall DetectBitDepth()
{
    g_bitDepth = 8;
    g_audioDepth = 8;
    if (TBGetTotalMemory() / 0x100000 >= 62) {
        // DECOMP: the original keeps 0.0 in the slot and reloads it on the !p path (fld at the join);
        // DECOMP: a plain read lets the compiler fold that test away, so the !p arm of the compare
        // DECOMP: reads the slot through a volatile lvalue (stand-in; the p arm stays in st0).
        double speed = 0.0;
        void* p = TBAlloc(0x400000, 0);
        if (p) {
            double startTime = (double)timeGetTime();
            double total = 0.0;
            do {
                total += 4194304.0;
                memset(p, 0, 0x400000);
            } while (total < 402653184.0);
            TBFree(p);
            double mb = total / 1048576.0;
            speed = mb / (((double)timeGetTime() - startTime) / 1000.0);
        }
        if ((p ? speed : *(volatile double*)&speed) > 125.0)
            g_bitDepth = 16;
    }
}
// Reads all settings from the registry (with defaults set, from a "PBDEFAULTTST" key instead)
// and the WON server list / public key file from the ini file.
// FUNCTION: PINBALL 0x00412640
void __fastcall LoadSettings(bool defaults)
{
    if (defaults)
        g_registry = new TBRegistry("PBDEFAULTTST");
    else
        g_registry = new TBRegistry("HKEY_LOCAL_MACHINE\\Software\\Sierra On-Line\\3D Ultra Pinball ThrillRide\\Settings");
    TBStrCpy(g_gameDir, g_tbProgramDir);
    TBStrCpy(g_cdPath, g_tbProgramDir);
    TBStrCpy(g_defaultTable, g_registry->GetString(0, "DefaultTable", g_emptyStr));
    TBStrCpy(g_loginName, g_registry->GetString(0, "LoginName", g_emptyStr));
    TBStrCpy(g_password, g_registry->GetString(0, "Password", g_emptyStr));
    TBStrCpy(g_dirServer, TBGetIniString("WONNET", "DIRSERVER",
        "pinball.west.won.net:6001;pinball.east.won.net:6001;pinball.central.won.net:6001", 0));
    TBStrCpy(g_publicKey, TBGetIniString("WONNET", "PUBLICKEY", "kver.pub", 0));
    g_prefs.music = g_registry->GetInt(0, "Music", 1) != 0;
    g_prefs.sound = g_registry->GetInt(0, "Sounds", 1) != 0;
    g_prefs.voice = g_registry->GetInt(0, "Voice", 1) != 0;
    g_prefs.musicVol = g_registry->GetInt(0, "Music Volume", 85);
    g_prefs.soundVol = g_registry->GetInt(0, "Sound Volume", 90);
    g_prefs.voiceVol = g_registry->GetInt(0, "Voice Volume", 100);
    g_bitDepth = g_registry->GetInt(0, "Bit Depth", -1);
    g_audioDepth = g_registry->GetInt(0, "Audio Depth", -1);
    if (g_bitDepth <= 0 || g_audioDepth <= 0)
        DetectBitDepth();
    // holding Shift at start-up forces 8-bit video and audio
    if ((GetAsyncKeyState(VK_SHIFT) & 0x8000) || (GetKeyState(VK_SHIFT) & 0x8000)) {
        g_bitDepth = 8;
        g_audioDepth = 8;
    }
    g_detailLevel = g_registry->GetInt(0, "DetailLevel", g_bitDepth < 16 ? 95 : 100);
    g_prefs.numBalls = g_registry->GetInt(0, "Number of Balls", g_presets[0].numBalls);
    if (g_prefs.numBalls > 16)
        g_prefs.numBalls = g_presets[0].numBalls;
    g_prefs.bullseye = g_registry->GetInt(0, "Bullseye", 1) != 0;
    g_prefs.ghostBall = g_registry->GetInt(0, "GhostBall", 4);
    g_prefs.timeLimit = g_registry->GetInt(0, "Time Limit", 0);
    g_prefs.tiltWarning = g_registry->GetInt(0, "Tilt Warning", 3);
    g_prefs.extraBalls = g_registry->GetInt(0, "Extra Balls", g_presets[0].extraBalls);
    g_prefs.extraPerBall = g_registry->GetInt(0, "Extra Balls Per Ball", g_presets[0].extraPerBall);
    g_prefs.replayAt[0] = g_registry->GetInt(0, "ReplayAt1", g_presets[0].replayAt[0]);
    g_prefs.replayAt[1] = g_registry->GetInt(0, "ReplayAt2", g_presets[0].replayAt[1]);
    g_prefs.replayAt[2] = g_registry->GetInt(0, "ReplayAt3", g_presets[0].replayAt[2]);
    g_prefs.replayAt[3] = g_registry->GetInt(0, "ReplayAt4", g_presets[0].replayAt[3]);
    g_prefs.tournament = g_registry->GetInt(0, "Tournament Play", 0);
    g_prefs.euroFormat = g_registry->GetInt(0, "Euro Format", 0) != 0;
    g_prefs.ballSaves = g_registry->GetInt(0, "Ball Saves", g_presets[0].ballSaves);
    g_prefs.ballSaveTime = g_registry->GetInt(0, "Ball Save Time", g_presets[0].ballSaveTime);
    g_prefs.extraBallPct = g_registry->GetInt(0, "Extra Ball Percent", g_presets[0].extraBallPct);
    g_prefs.kickback = g_registry->GetInt(0, "Kickback Setting", g_presets[0].kickback);
    g_prefs.kickbackMem = g_registry->GetInt(0, "Kickback Memory", g_presets[0].kickbackMem);
    g_prefs.multiball = g_registry->GetInt(0, "Multiball Frequency", g_presets[0].multiball);
    g_prefs.difficulty = g_registry->GetInt(0, "Difficulty Mode", g_presets[0].difficulty);
    g_prefs.noviceTime = g_registry->GetInt(0, "Novice Mode Time", 0);
    TBStrCpy(g_prefs.attractMsg, g_registry->GetString(0, "Attract Message", g_emptyStr3));
    // default keys: space, Z, '/', Ctrl, Shift, down arrow
    g_prefs.nudgeCenterKey = g_registry->GetInt(0, "Center Nudge Key", 0x20);
    g_prefs.nudgeLeftKey = g_registry->GetInt(0, "Left Nudge Key", 0x5a);
    g_prefs.nudgeRightKey = g_registry->GetInt(0, "Right Nudge Key", 0xbf);
    g_prefs.flipLeftKey = g_registry->GetInt(0, "Left Flipper Key", 0x11);
    g_prefs.flipRightKey = g_registry->GetInt(0, "Right Flipper Key", 0x10);
    g_prefs.plungerKey = g_registry->GetInt(0, "Plunger Key", 0x28);
    g_prefs.gamepad = g_registry->GetInt(0, "Gamepad", 0);
    g_prefs.fullScreen = g_registry->GetInt(0, "Full Screen", 1) != 0;
    g_prefs.useShiftKeys = g_registry->GetInt(0, "Use Shift Keys", 1) != 0;
    char buf[48];
    // gamepad button map per controller, one button number per action
    TBStrCpy(buf, g_registry->GetString(0, "C1", "7,8,1,4,2,5"));
    sscanf(buf, "%d,%d,%d,%d,%d,%d", &g_prefs.padMap[0][0], &g_prefs.padMap[0][1], &g_prefs.padMap[0][2],
           &g_prefs.padMap[0][3], &g_prefs.padMap[0][4], &g_prefs.padMap[0][5]);
    TBStrCpy(buf, g_registry->GetString(0, "C2", "7,8,1,4,2,5"));
    sscanf(buf, "%d,%d,%d,%d,%d,%d", &g_prefs.padMap[1][0], &g_prefs.padMap[1][1], &g_prefs.padMap[1][2],
           &g_prefs.padMap[1][3], &g_prefs.padMap[1][4], &g_prefs.padMap[1][5]);
    TBStrCpy(buf, g_registry->GetString(0, "C3", "7,8,1,4,2,5"));
    sscanf(buf, "%d,%d,%d,%d,%d,%d", &g_prefs.padMap[2][0], &g_prefs.padMap[2][1], &g_prefs.padMap[2][2],
           &g_prefs.padMap[2][3], &g_prefs.padMap[2][4], &g_prefs.padMap[2][5]);
    TBStrCpy(buf, g_registry->GetString(0, "C4", "7,8,1,4,2,5"));
    sscanf(buf, "%d,%d,%d,%d,%d,%d", &g_prefs.padMap[3][0], &g_prefs.padMap[3][1], &g_prefs.padMap[3][2],
           &g_prefs.padMap[3][3], &g_prefs.padMap[3][4], &g_prefs.padMap[3][5]);
    TBStrCpy(g_playerNames[0], g_registry->GetString(0, "Player1Name", "Player #1"));
    TBStrCpy(g_playerNames[1], g_registry->GetString(0, "Player2Name", "Player #2"));
    TBStrCpy(g_playerNames[2], g_registry->GetString(0, "Player3Name", "Player #3"));
    TBStrCpy(g_playerNames[3], g_registry->GetString(0, "Player4Name", "Player #4"));
    g_winX = -7777;             // TB_CENTER
    g_winY = -7777;
    g_winW = 800;
    g_winH = 600;
    if (g_registry->GetInt(0, "Logic Divisor", 11) < 2)
        g_logicDivisor = 2;
    else
        g_logicDivisor = g_registry->GetInt(0, "Logic Divisor", 11);
    if (!CanRunWindowed(g_bitDepth))
        g_prefs.fullScreen = true;
    g_curAudioDepth = g_audioDepth;
    g_curBitDepth = g_bitDepth;
    g_isFullScreen = g_prefs.fullScreen;
}

// Writes the settings back to the registry; close also deletes the registry object.
// FUNCTION: PINBALL 0x00412ed0
void __fastcall SaveSettings(bool close)
{
    if (g_registry) {
        g_registry->SetInt(0, "Music", g_prefs.music);
        g_registry->SetInt(0, "Sounds", g_prefs.sound);
        g_registry->SetInt(0, "Voice", g_prefs.voice);
        g_registry->SetInt(0, "Music Volume", g_prefs.musicVol);
        g_registry->SetInt(0, "Sound Volume", g_prefs.soundVol);
        g_registry->SetInt(0, "Voice Volume", g_prefs.voiceVol);
        g_registry->SetInt(0, "DetailLevel", g_detailLevel);
        g_registry->SetInt(0, "Full Screen", g_isFullScreen);
        g_registry->SetInt(0, "Bit Depth", g_curBitDepth);
        g_registry->SetInt(0, "Audio Depth", g_curAudioDepth);
        g_registry->SetInt(0, "Number of Balls", g_prefs.numBalls);
        g_registry->SetInt(0, "Bullseye", g_prefs.bullseye);
        g_registry->SetInt(0, "GhostBall", g_prefs.ghostBall);
        g_registry->SetInt(0, "Time Limit", g_prefs.timeLimit);
        g_registry->SetInt(0, "Tilt Warning", g_prefs.tiltWarning);
        g_registry->SetInt(0, "Extra Balls", g_prefs.extraBalls);
        g_registry->SetInt(0, "Extra Balls Per Ball", g_prefs.extraPerBall);
        g_registry->SetInt(0, "ReplayAt1", g_prefs.replayAt[0]);
        g_registry->SetInt(0, "ReplayAt2", g_prefs.replayAt[1]);
        g_registry->SetInt(0, "ReplayAt3", g_prefs.replayAt[2]);
        g_registry->SetInt(0, "ReplayAt4", g_prefs.replayAt[3]);
        g_registry->SetInt(0, "ReplayAt1", g_prefs.replayAt[0]);  // written twice
        g_registry->SetInt(0, "Tournament Play", g_prefs.tournament);
        g_registry->SetInt(0, "Euro Format", g_prefs.euroFormat);
        g_registry->SetInt(0, "Ball Saves", g_prefs.ballSaves);
        g_registry->SetInt(0, "Ball Save Time", g_prefs.ballSaveTime);
        g_registry->SetInt(0, "Extra Ball Percent", g_prefs.extraBallPct);
        g_registry->SetInt(0, "Kickback Setting", g_prefs.kickback);
        g_registry->SetInt(0, "Kickback Memory", g_prefs.kickbackMem);
        g_registry->SetInt(0, "Multiball Frequency", g_prefs.multiball);
        g_registry->SetInt(0, "Difficulty Mode", g_prefs.difficulty);
        g_registry->SetInt(0, "Novice Mode Time", g_prefs.noviceTime);
        g_registry->SetString(0, "Attract Message", g_prefs.attractMsg);
        g_registry->SetInt(0, "Center Nudge Key", g_prefs.nudgeCenterKey);
        g_registry->SetInt(0, "Left Nudge Key", g_prefs.nudgeLeftKey);
        g_registry->SetInt(0, "Right Nudge Key", g_prefs.nudgeRightKey);
        g_registry->SetInt(0, "Left Flipper Key", g_prefs.flipLeftKey);
        g_registry->SetInt(0, "Right Flipper Key", g_prefs.flipRightKey);
        g_registry->SetInt(0, "Plunger Key", g_prefs.plungerKey);
        g_registry->SetInt(0, "Gamepad", g_prefs.gamepad);
        g_registry->SetString(0, "LoginName", g_loginName);
        g_registry->SetString(0, "Password", g_password);
        g_registry->SetString(0, "Player1Name", g_playerNames[0]);
        g_registry->SetString(0, "Player2Name", g_playerNames[1]);
        g_registry->SetString(0, "Player3Name", g_playerNames[2]);
        g_registry->SetString(0, "Player4Name", g_playerNames[3]);
        g_registry->SetInt(0, "Use Shift Keys", g_prefs.useShiftKeys);
        char fmt[] = "%d,%d,%d,%d,%d,%d";
        char buf[48];
        sprintf(buf, fmt, g_prefs.padMap[0][0], g_prefs.padMap[0][1], g_prefs.padMap[0][2],
                g_prefs.padMap[0][3], g_prefs.padMap[0][4], g_prefs.padMap[0][5]);
        g_registry->SetString(0, "C1", buf);
        sprintf(buf, fmt, g_prefs.padMap[1][0], g_prefs.padMap[1][1], g_prefs.padMap[1][2],
                g_prefs.padMap[1][3], g_prefs.padMap[1][4], g_prefs.padMap[1][5]);
        g_registry->SetString(0, "C2", buf);
        sprintf(buf, fmt, g_prefs.padMap[2][0], g_prefs.padMap[2][1], g_prefs.padMap[2][2],
                g_prefs.padMap[2][3], g_prefs.padMap[2][4], g_prefs.padMap[2][5]);
        g_registry->SetString(0, "C3", buf);
        sprintf(buf, fmt, g_prefs.padMap[3][0], g_prefs.padMap[3][1], g_prefs.padMap[3][2],
                g_prefs.padMap[3][3], g_prefs.padMap[3][4], g_prefs.padMap[3][5]);
        g_registry->SetString(0, "C4", buf);
        g_registry->SetInt(0, "Window X", g_winX);
        g_registry->SetInt(0, "Window Y", g_winY);
        if (close && g_registry) {
            delete g_registry;
            g_registry = 0;
        }
    }
}

// "Defaults" button: deletes the whole Settings key and reloads, so everything is default.
// FUNCTION: PINBALL 0x00413550
void __fastcall ResetSettings()
{
    if (g_registry) {
        delete g_registry;
        g_registry = 0;
    }
    HKEY key;
    if (RegOpenKeyEx(HKEY_LOCAL_MACHINE, "Software\\Sierra On-Line\\3D Ultra Pinball ThrillRide", 0,
                     KEY_ALL_ACCESS, &key) == ERROR_SUCCESS) {
        RegDeleteKey(key, "Settings");
        RegCloseKey(key);
    }
    LoadSettings(false);
}

// Windowed mode needs a desktop bigger than 800x600, and a hi-colour desktop for 16-bit play.
// FUNCTION: PINBALL 0x004135c0
bool __fastcall CanRunWindowed(int depth)
{
    if (g_screenW > 800 && g_screenH > 600 && (depth <= 8 || g_screenBpp >= 15))
        return true;
    return false;
}

// Copies difficulty preset n (0 easy, 1 medium, 2 hard) into the game rule fields of p.
// FUNCTION: PINBALL 0x004135f0
void __fastcall ApplyPreset(PBPrefs* p, int n)
{
    const PrefsPreset* s = &g_presets[n];
    p->numBalls = s->numBalls;
    p->ballSaves = s->ballSaves;
    p->ballSaveTime = s->ballSaveTime;
    p->extraBallPct = s->extraBallPct;
    p->kickback = s->kickback;
    p->kickbackMem = s->kickbackMem;
    p->multiball = s->multiball;
    p->difficulty = s->difficulty;
    p->extraBalls = s->extraBalls;
    p->extraPerBall = s->extraPerBall;
    for (int i = 0; i < 4; i++)
        p->replayAt[i] = s->replayAt[i];
}

// True if p's rule fields equal preset n (kickback memory is not compared).
// FUNCTION: PINBALL 0x00413660
bool __fastcall IsPreset(PBPrefs* p, int n)
{
    const PrefsPreset* s = &g_presets[n];
    if (p->numBalls != s->numBalls)
        return false;
    if (p->ballSaves != s->ballSaves)
        return false;
    if (p->ballSaveTime != s->ballSaveTime)
        return false;
    if (p->extraBallPct != s->extraBallPct)
        return false;
    if (p->kickback != s->kickback)
        return false;
    if (p->multiball != s->multiball)
        return false;
    if (p->extraBalls != s->extraBalls)
        return false;
    if (p->extraPerBall != s->extraPerBall)
        return false;
    if (p->difficulty != s->difficulty)
        return false;
    for (int i = 0; i < 4; i++)
        if (p->replayAt[i] != s->replayAt[i])
            return false;
    return true;
}

// Current difficulty: preset 0-2 if the rules match one exactly, else 3 (custom). Also picks
// the high score list.
// FUNCTION: PINBALL 0x00413720
int GetTableIndex()
{
    if (IsPreset(&g_prefs, 0))
        return 0;
    if (IsPreset(&g_prefs, 1))
        return 1;
    if (IsPreset(&g_prefs, 2))
        return 2;
    return 3;
}

extern TBResource* g_wallpaper;     // 0x00489444
extern TBPalette* g_shellPal;       // 0x00489448
extern PBText* g_text;              // 0x00489440
extern UINT g_tbBitmapOption;           // 0x00489b04
TBFont* g_font18;                   // 0x004783b4
TBFont* g_font20; // 0x004783b8
TBFont* g_font22; // 0x004783bc
TBFont* g_font24; // 0x004783c0
TBFont* g_font28; // 0x004783c4

// Loads the resources shared by all shell screens (wallpaper, palette, button text, fonts).
// FUNCTION: PINBALL 0x00413770
void InitShell()
{
    if (!g_wallpaper)
        g_wallpaper = TBLoadImage("wallpaper.tbb", g_tbBitmapOption);
    if (!g_shellPal)
        g_shellPal = new TBPalette("shell.pal", false);
    if (!g_text)
        g_text = new PBText;
    if (!g_font18)
        g_font18 = TBLoadFont("VerdanaB18.TBF");
    if (!g_font20)
        g_font20 = TBLoadFont("VerdanaB20.TBF");
    if (!g_font22)
        g_font22 = TBLoadFont("VerdanaB22.TBF");
    if (!g_font24)
        g_font24 = TBLoadFont("VerdanaB24.TBF");
    if (!g_font28)
        g_font28 = TBLoadFont("VerdanaB28.TBF");
    InitDescript();
}

// FUNCTION: PINBALL 0x004138d0
void FreeShell()
{
    if (g_font18)
        g_font18->Release();
    g_font18 = 0;
    if (g_font20)
        g_font20->Release();
    g_font20 = 0;
    if (g_font22)
        g_font22->Release();
    g_font22 = 0;
    if (g_font24)
        g_font24->Release();
    g_font24 = 0;
    if (g_font28)
        g_font28->Release();
    g_font28 = 0;
    FreeDescript();
    SetFadeImage(1, 0);
    SetFadeImage(2, 0);
}

// Per-frame keyboard handling for the shell screens: maps the key to an item (keyboard
// shortcut / default button) and highlights it; Enter or Esc on an item ends the dialog loop and
// fakes a mouse click so the item fires.
// FUNCTION: PINBALL 0x00413960
void __fastcall HandleDialogKeys()
{
    if (g_focusItem && (g_focusItem->flags & 0x80))
        TBHiliteItem(g_focusItem->id, false);
    int key = g_tbKeyCode;
    if (key == 13)
        key = 13;       // no-op kept by the original (empty `jne` after the compare)
    UINT id = TBKeyToItem(key, g_tbKeyMods | 0x400);
    TBItem* def = TBFindDefaultItem(g_itemList);
    if (key != 13 || !def || !(def->flags & 0x80))
        TBHiliteItem(id, true);
    if (id && (key == 13 || key == 27)) {
        TBEndDialog(0, 0);
        TBFlushInput();
        g_tbMouseLeft = 2;     // pretend click
    }
}

void __fastcall DrawFrame(TBBuffer* buf, TBRect* r);

// Wallpaper over the whole buffer, then a bevel round the interface (placed like SetPos does).
// FUNCTION: PINBALL 0x004139f0
void __fastcall DrawWallpaper(TBInterface* ifc)
{
    TBBuffer* buf = ifc->m_buffer;
    if (g_wallpaper)
        buf->DrawImage(g_wallpaper->GetFrame(0));
    int w = ifc->m_width;
    int h = ifc->m_height;
    TBRect r((800 - w) / 2, (600 - h) / 4, w, h);
    DrawFrame(buf, &r);
}

// Two-pixel bevel just outside r: white/light grey on top and left, grey/black on the bottom
// and right. 16-bit buffers only.
// FUNCTION: PINBALL 0x00413a80
void __fastcall DrawFrame(TBBuffer* buf, TBRect* r)
{
    if (buf->m_bpp == 2) {
        int x = r->x;
        int y = r->y;
        int rt = r->w - 1 + x;
        int b = r->h - 1 + y;
        buf->SetColor(0x17fff);
        buf->DrawLine(TBRect(x - 1, y - 1, rt + 1, y - 1));
        buf->SetColor(0x16318);
        buf->DrawLine(TBRect(x - 2, y - 2, rt + 2, y - 2));
        buf->SetColor(0x14210);
        buf->DrawLine(TBRect(x - 1, b + 1, rt + 1, b + 1));
        buf->SetColor(0x10000);
        buf->DrawLine(TBRect(x - 2, b + 2, rt + 2, b + 2));
        buf->SetColor(0x17fff);
        buf->DrawLine(TBRect(x - 1, y - 1, x - 1, b + 1));
        buf->SetColor(0x16318);
        buf->DrawLine(TBRect(x - 2, y - 2, x - 2, b + 2));
        buf->SetColor(0x14210);
        buf->DrawLine(TBRect(rt + 1, y - 1, rt + 1, b + 1));
        buf->SetColor(0x10000);
        buf->DrawLine(TBRect(rt + 2, y - 2, rt + 2, b + 2));
    }
}

// FUNCTION: PINBALL 0x00413d00
bool ConfirmAbortGame()
{
    return GenericInterface("Abort this game under progress?", "YES", "NO", 0, "VerdanaB18.TBF", 0x27) != 0;
}

// FUNCTION: PINBALL 0x00413d30
bool ConfirmExit()
{
    return GenericInterface("Exit Pinball Thrillride?", "YES", "NO", 0, "VerdanaB18.TBF", 0x27) != 0;
}

int g_buttonBg;            // 0x004783c8
extern const UINT g_buttonColors[];     // 0x004669e8
extern const UINT g_buttonColors2[];    // 0x00466a00

void __fastcall DrawRectText(TBRect* r, const char* text, TBFont* font, TBBuffer* buf, int bgId, int align, int shadow);

// Draws text into the rect of button id (if it exists), see DrawRectText.
// FUNCTION: PINBALL 0x00413d60
void __fastcall DrawItemText(const char* text, int id, TBFont* font, TBBuffer* buf, int align, int shadow)
{
    TBRect r;
    if (TBGetButton(id)) {
        TBGetItemRect(id, &r);
        DrawRectText(&r, text, font, buf, id, align, shadow);
    }
}

// Draws text in r with a black shadow: restores the background from the group item bgId
// (rounded down to a multiple of 100) if non-zero, then text in yellow (or the current colour
// if shadow != 0). align: 0 centre, 1 left, 2 right.
// FUNCTION: PINBALL 0x00413de0
void __fastcall DrawRectText(TBRect* r, const char* text, TBFont* font, TBBuffer* buf, int bgId, int align, int shadow)
{
    TBRect ts;
    TBRect clip;
    ts.w = font->TextWidth(text, -1, 1) + 3;
    ts.h = font->TextHeight(text, -1);
    buf->GetClipRect(&clip);
    buf->SetClipRect(r);
    if (bgId) {
        TBRect br;
        int grp = bgId - bgId % 100;
        TBGetItemRect(grp, &br);
        TBImage* img = TBGetItemImage(grp);
        if (img)
            img->Draw(0, br.x, br.y, 0);
    }
    int y = (r->h - ts.h) / 2 + r->y;
    int x;                      // DECOMP: unset for other align values, as in the original
    switch (align) {
    case 0:
        x = (r->w - ts.w) / 2 + r->x;
        break;
    case 1:
        x = r->x;
        break;
    case 2:
        x = r->w - ts.w + r->x;
        break;
    }
    UINT old = g_tbCurBuffer->m_color;
    TBSetColorRGB(g_tbCurBuffer, 0x1000000);
    font->DrawText(buf, text, x, y + 3, -1);
    if (!shadow)
        TBSetColorRGB(g_tbCurBuffer, 0x17fe0bd);
    else
        g_tbCurBuffer->SetColor(old);
    font->DrawText(buf, text, x + 3, y, -1);
    g_tbCurBuffer->Present(r, 1);
    buf->SetClipRect(&clip);
}

// Button text colour i (0 normal, 1 hover, 2 pressed, 4 disabled, 5 shadow); background
// group 2 uses its own colour table.
// FUNCTION: PINBALL 0x00413fc0
void __fastcall SetButtonColor(int i)
{
    switch (g_buttonBg) {
    case 2:
        TBSetColorRGB(g_tbCurBuffer, g_buttonColors2[i]);
        break;
    default:
        TBSetColorRGB(g_tbCurBuffer, g_buttonColors[i]);
        break;
    }
}

void __fastcall DrawButtonProc(TBItem* item);
UINT __fastcall ButtonClick(TBItem* item, UINT flags);
void __fastcall SetButtonText(int id, const char* text, TBFont* font, UINT align);
void __fastcall DrawButton(int id, int state);

// Turns item id into a text button: palette is the background item drawn behind the text
// (0 = none, also selects the colour table), x the text alignment (0 centre, 1 left, 2 right).
// FUNCTION: PINBALL 0x00413ff0
void __fastcall CreateButton(int id, const char* text, TBFont* font, int palette, UINT x)
{
    g_buttonBg = palette;
    TBSetItemProcs(id, DrawButtonProc, ButtonClick, 0);
    TBSetItemFlags(0x81, id, 0);
    SetButtonText(id, text, font, x);
    DrawButton(id, 0);
}

void __fastcall DrawButtonFace(const char* text, TBRect* r, UINT style, int state, TBFont* font);

// FUNCTION: PINBALL 0x00414040
void __fastcall DrawButton(int id, int state)
{
    TBItem* b = TBGetButton(id);
    if (b) {
        TBRect r;
        TBRect clip;
        TBGetItemRect(id, &r);
        b->buffer->GetClipRect(&clip);
        b->buffer->SetClipRect(&r);
        if (!(b->style & 8)) {          // frame >= 2: not drawn
            if (b->flags & 8)           // disabled
                state = 4;
            DrawButtonFace(b->text, &r, b->style, state, b->font);
        }
        b->buffer->SetClipRect(&clip);
    }
}

// FUNCTION: PINBALL 0x00414100
void __fastcall DrawButtonProc(TBItem* item)
{
    if (item)
        DrawButton(item->id, TBGetButton(item->id)->state);
}

// Default click proc for text buttons: state 0 normal, 1 hover, 2 pressed (with click sound).
// Adds 0x300 to the flags while pressed so the item fires.
// FUNCTION: PINBALL 0x00414120
UINT __fastcall ButtonClick(TBItem* item, UINT flags)
{
    if ((flags & 1) && (g_tbMouseLeft & 6))
        flags |= 0x300;
    TBItem* b = TBGetButton(item->id);
    int old = b->state;
    b->state = 0;
    if (flags & 1) {
        b->state = 1;
        if (g_tbMouseLeft & 6) {
            TBPlaySound(0xbcb, 0, 100, false, false, -1);
            b->state = 2;
        }
    }
    if (old != b->state)
        b->dirty = 1;
    return flags;
}

// Button "frame" lives in style bits 2+ (bits 0-1 are the alignment). Frame 1 marks the
// selected button of a group (drawn in the pressed colour).
// FUNCTION: PINBALL 0x00414190
void __fastcall SetButtonFrame(int id, int frame)
{
    TBItem* b = TBGetButton(id);
    if (b) {
        b->dirty = 1;
        b->style = (b->style & 3) + frame * 4;
    }
}

// FUNCTION: PINBALL 0x004141c0
UINT __fastcall GetButtonFrame(int id)
{
    TBItem* b = TBGetButton(id);
    if (b)
        return (UINT)b->style >> 2;
    return 0;
}

// FUNCTION: PINBALL 0x004141e0
void __fastcall SetButtonText(int id, const char* text, TBFont* font, UINT align)
{
    TBItem* b = TBGetButton(id);
    if (b) {
        b->text = text;
        b->font = font;
        b->style = ((b->style ^ align) & 3) ^ b->style;    // replace the alignment bits
        TBRect r;
        TBGetItemRect(id, &r);
        int m = r.w - font->TextWidth(text, -1, 1);
        switch (align) {
        case 1:
            b->SetTextRight(8 - m, 0, 0);
            break;
        case 2:
            b->SetTextLeft(m, 0, 0);
            b->SetTextRight(8 - m, 0, 0);
            break;
        }
    }
}

// Draws a button label: optional background item, three shadow copies, then the label in the
// colour for state.
// FUNCTION: PINBALL 0x004142d0
void __fastcall DrawButtonFace(const char* text, TBRect* r, UINT style, int state, TBFont* font)
{
    g_text->font = font;
    g_text->text = text;
    g_text->x = r->x;
    g_text->y = r->y;
    g_text->w = r->w;
    g_text->h = r->h;
    if (g_buttonBg) {
        TBRect br;
        TBGetItemRect(g_buttonBg, &br);
        TBItem* bg = TBGetButton(g_buttonBg);
        if (bg && bg->bg && bg->bg->image)
            bg->bg->image->Draw(0, bg->rect.x, bg->rect.y, 0);
    }
    if (style & 4)
        state = 2;
    switch (style & 3) {
    case 1:
        g_text->format = 0xd;
        break;
    case 2:
        g_text->format = 0x15;
        break;
    default:
        g_text->format = 0x27;
        break;
    }
    int x = g_text->x;
    int y = g_text->y;
    SetButtonColor(5);
    g_text->x = x;
    g_text->y = y - 1;
    g_text->Draw();
    g_text->x = x - 1;
    g_text->y = y + 2;
    g_text->Draw();
    g_text->x = x + 1;
    g_text->y = y + 2;
    g_text->Draw();
    SetButtonColor(state);
    g_text->x = x;
    g_text->y = y;
    g_text->Draw();
    g_tbCurBuffer->Present(r, 1);
}

extern HGDIOBJ g_bgBrush;       // 0x00489b08
extern HWND g_hwnd;             // 0x0048941c
extern HWND g_bufferHwnd;       // 0x00489420
extern TBBuffer* g_frontBuf; // 0x00489424
extern TBWinBuffer* g_backBuf; // 0x00489428
HWND __fastcall TBCreateWindow(const char* title, WNDPROC proc, DWORD style, int x, int y, int w, int h); // 0x00433a50
LRESULT CALLBACK MainWndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp);

// FUNCTION: PINBALL 0x00414490
void __fastcall CreateMainWindow()
{
    g_bgBrush = GetStockObject(BLACK_BRUSH);
    // 0xca0000 = WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX
    g_hwnd = TBCreateWindow("Pinball Thrillride", MainWndProc, 0xca0000, g_winX, g_winY, g_winW, g_winH);
    g_bgBrush = 0;
    ShowWindow(g_hwnd, SW_SHOW);
}

// FUNCTION: PINBALL 0x004144f0
void AttachWindowBuffer()
{
    if (!g_bufferHwnd) {
        g_bufferHwnd = g_hwnd;
        g_frontBuf->SetLinked(g_backBuf);
        g_backBuf->SetWindow(g_bufferHwnd);
        TBSetCurrentBuffer(g_backBuf);
    }
}

bool g_menuShown = true;        // 0x0046e1ac
DWORD g_menuTimer;              // 0x004783dc
extern HWND g_tbHwnd;         // 0x00489b28
extern TBBuffer* g_overlayBuf;  // 0x00489430
void __fastcall TBGetMousePos(int* x, int* y);  // 0x004378e0
void __fastcall HideMenuBar();             // 0x004146a0
extern int g_ddReleaseAll;             // 0x0047b168

// Recreates the window and back buffers at w x h (no-op if the size is unchanged) and redraws
// the wallpaper.
// FUNCTION: PINBALL 0x00414540
void __fastcall ResizeBuffers(int w, int h)
{
    if (g_backBuf) {
        if (g_backBuf->m_width == w && g_backBuf->m_height == h)
            return;
        delete g_backBuf;
    }
    delete g_frontBuf;
    g_backBuf = new TBWinBuffer(w, h, g_bitDepth, 1);
    g_frontBuf = new TBBuffer(w, h, g_bitDepth, 1);
    UINT frontFlags = g_frontBuf->m_flags;
    UINT winFlags = g_backBuf->m_flags;
    g_backBuf->SetFlags(0x10);
    g_frontBuf->SetFlags(0x10);
    if (!(winFlags & 0x10))
        g_backBuf->ClearFlags(0x10);
    if (!(frontFlags & 0x10))
        g_frontBuf->ClearFlags(0x10);
    TBResource* wp = g_wallpaper;
    TBWinBuffer* win = g_backBuf;
    if (wp)
        win->DrawImage(wp->GetFrame(0));
    if (g_bufferHwnd)
        g_backBuf->SetWindow(g_bufferHwnd);
    else
        g_backBuf->SetWindow(g_hwnd);
}

// Same as TBBuffer::UpdateAll (0x00408f80), inlined here.
static inline void UpdateWhole(TBBuffer* b)
{
    TBRect r(0, 0, b->m_width, b->m_height);
    b->Update(&r);
}

// Full-screen mode: switches the display to 800x600 through DirectDraw (once), then moves the
// window so its frame, caption and menu bar are off screen. Falls back to windowed on failure.
// FUNCTION: PINBALL 0x004146a0
void __fastcall HideMenuBar()
{
    g_menuShown = false;
    if (!g_ddBuffer) {
        g_ddBuffer = new TBDDBuffer(800, 600, g_bitDepth, 0);
        TBDDBuffer* dd = g_ddBuffer;
        if (!dd || !dd->SetDisplayMode(800, 600, g_bitDepth)) {
            if (dd) {
                delete g_ddBuffer;
                g_ddBuffer = 0;
            }
            TBMessage("Failed to set screen resolution.", false);
            g_isFullScreen = 0;
            g_prefs.fullScreen = false;
            return;
        }
    }
    g_isFullScreen = 1;
    g_prefs.fullScreen = true;
    int fx = GetSystemMetrics(SM_CXFRAME);
    int x = 1 - fx;
    int top = GetSystemMetrics(SM_CYFRAME) + GetSystemMetrics(SM_CYMENU) + GetSystemMetrics(SM_CYCAPTION);
    int y = 1 - top;
    int w = GetSystemMetrics(SM_CXSCREEN) + fx * 2;
    int h = GetSystemMetrics(SM_CYSCREEN);
    w -= 2;
    h = GetSystemMetrics(SM_CYFRAME) + h + top - 2;
    g_backBuf->SetOrigin(0, 0);
    MoveWindow(g_tbHwnd, x, y, w, h, FALSE);
    UpdateWhole(g_backBuf);
    if (g_overlayBuf) {
        g_overlayBuf->SetOrigin(0, 0);
        UpdateWhole(g_overlayBuf);
    }
    PBUpdateMenu();
}

// Back to windowed mode: drops the DirectDraw buffer and centres an 800x600 client area (the
// whole screen if the desktop is only 800 wide).
// FUNCTION: PINBALL 0x00414890
void __fastcall ShowWindowed()
{
    g_isFullScreen = 0;
    g_prefs.fullScreen = false;
    g_menuShown = true;
    g_ddReleaseAll = 1;
    delete g_ddBuffer;
    g_ddBuffer = 0;
    g_ddReleaseAll = 0;
    int x = (GetSystemMetrics(SM_CXSCREEN) - 800) / 2;
    int y = (GetSystemMetrics(SM_CYSCREEN) - 600) / 2;
    x -= GetSystemMetrics(SM_CXFRAME);
    y -= GetSystemMetrics(SM_CYFRAME);
    y -= (GetSystemMetrics(SM_CYCAPTION) - 1) / 2;
    y -= GetSystemMetrics(SM_CYMENU) / 2;
    int w = GetSystemMetrics(SM_CXFRAME) * 2 + 800;
    int h = GetSystemMetrics(SM_CYFRAME) * 2 + 600;
    h += GetSystemMetrics(SM_CYCAPTION);
    w -= 2;
    h += GetSystemMetrics(SM_CYMENU) - 2;
    if (g_backBuf)
        g_backBuf->SetOrigin(0, 0);
    if (GetSystemMetrics(SM_CXSCREEN) <= 800) {
        x = 0;
        y = 0;
        w = GetSystemMetrics(SM_CXSCREEN);
        h = GetSystemMetrics(SM_CYSCREEN);
    }
    MoveWindow(g_tbHwnd, x, y, w, h, TRUE);
    if (g_overlayBuf)
        g_overlayBuf->SetOrigin(0, 0);
    PBUpdateMenu();
}

int g_screenHook; // 0x004783d8
extern int g_table;       // 0x00489408

// Installs the current screen's message hook; returns the previous one for restoring.
// FUNCTION: PINBALL 0x004149c0
int __fastcall SetScreenHook(int v)
{
    int old = g_screenHook;
    g_screenHook = v;
    return old;
}


typedef int (__stdcall* ScreenHook)(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp);
int g_cancelMode;               // 0x004783cc set by WM_CANCELMODE, consumed by WM_SYNCPAINT
TBPalette* g_restorePal;        // 0x004783d0 shell palette rebuilt on SC_RESTORE
bool g_wasFullScreen;           // 0x004783d4 full screen was on when the app was deactivated
extern bool g_introRunning;     // 0x00478394
extern bool g_useShiftKeys;         // 0x0047b740
extern int s_cursorIdle;        // 0x0047b5e8 (pbtimer.cpp)
extern int g_btnLeft;           // 0x0047bbac
extern int g_btnRight;          // 0x0047bbb0
extern bool g_paused;           // 0x0047bb91
extern bool g_needRedraw;           // 0x0047bb92
extern void* g_tbDialogHwnd;          // 0x00489b38 modeless dialog, ended on deactivate
extern int g_tbError;           // 0x0048da98
class PBPal;
extern PBPal* g_tablePal;       // 0x00489418
void __fastcall PBPauseClocks(bool pause);      // 0x0042d340
LRESULT CALLBACK TBParentWndProc(HWND, UINT, WPARAM, LPARAM);  // 0x00434100
void __fastcall TBSoundCloseAll();              // 0x00441170
void __fastcall HandleGameKey(int key);         // 0x00415070
void __fastcall ShowMenuBar();                  // 0x00414f20
void __fastcall DrawFlippers();                 // 0x004045f0
void __fastcall PBDraw_Flush();                 // 0x00415dc0
void __fastcall PBDraw_Message(int id);         // 0x00416610
// Same declaration as toolbox/tbmsg.h (that header clashes with pbint.h); TBSetCursor in
// pbint_screens.h is this function with the result dropped.
class TBInput {
public:
    static int __fastcall SetCursor(unsigned int id, unsigned int prio);    // 0x00437980
};

// Main window procedure. The current screen's hook (SetScreenHook) sees every message first; if
// it returns non-zero the message goes straight to DefWindowProc. Handles saving the window
// position, deactivation (pause, end dialogs, drop the DirectDraw buffer via 0x8d2), the
// full-screen restore (palette rebuilt, 0x8d3 posted) and the full-screen menu bar.
// FUNCTION: PINBALL 0x004149d0
LRESULT CALLBACK MainWndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp)
{
    if (g_screenHook && ((ScreenHook)g_screenHook)(hwnd, msg, wp, lp))
        return DefWindowProcA(hwnd, msg, wp, lp);
    switch (msg) {
    case WM_CLOSE:
        PBQuit();
        break;
    case WM_DESTROY:
        if (!IsIconic(hwnd)) {
            RECT r;
            GetWindowRect(g_tbHwnd, &r);
            g_winX = r.left;
            g_winY = r.top;
            GetClientRect(g_tbHwnd, &r);
        }
        break;
    case WM_ACTIVATEAPP:
        if (g_useShiftKeys) {
            g_btnLeft = 0;
            g_btnRight = 0;
        }
        if (!wp) {
            PBPauseClocks(true);
            if (g_prefs.fullScreen)
                g_wasFullScreen = true;
            if (g_overlayBuf)
                g_overlayBuf->SetOrigin(0, 0);
            if (g_tbDialogHwnd)
                EndDialog((HWND)g_tbDialogHwnd, 0);
            HWND dlg = FindWindowA(0, "Pinball Games");
            if (dlg && g_wasFullScreen)
                EndDialog(dlg, 0);
            PostMessageA(g_tbHwnd, 0x8d2, 0, 0);
            g_introRunning = false;
            break;
        } else {
            if (g_prefs.fullScreen && g_wasFullScreen) {
                g_menuTimer = timeGetTime();
                g_wasFullScreen = false;
                g_menuShown = true;
            }
            PBPauseClocks(false);
            LRESULT r = TBParentWndProc(hwnd, msg, wp, lp);
            if (g_tbError == 14)
                TBSoundCloseAll();
            g_introRunning = false;
            return r;
        }
    case WM_SIZE:
        return 0;
    case WM_SETCURSOR:
        s_cursorIdle = 0;
        break;
    case WM_GETMINMAXINFO: {
        MINMAXINFO* mmi = (MINMAXINFO*)lp;
        mmi->ptMinTrackSize.x = 800;
        mmi->ptMinTrackSize.y = 600;
        mmi->ptMaxTrackSize.x = GetSystemMetrics(SM_CXFRAME) * 2 + GetSystemMetrics(SM_CXSCREEN);
        mmi->ptMaxTrackSize.y = GetSystemMetrics(SM_CYFRAME) * 2 + GetSystemMetrics(SM_CYMENU)
                              + GetSystemMetrics(SM_CYCAPTION) + GetSystemMetrics(SM_CYSCREEN);
        return DefWindowProcA(hwnd, msg, wp, lp);
    }
    case WM_KEYDOWN:
        HandleGameKey(wp);
        break;
    case WM_CANCELMODE:
    case WM_SYNCPAINT:
        if (msg == WM_CANCELMODE) {
            g_cancelMode = 1;
        } else if (g_cancelMode) {
            // refresh the cursor after a cancelled mode (menu, drag)
            g_cancelMode = 0;
            int old = TBInput::SetCursor((unsigned)-3, (unsigned)-1);
            TBInput::SetCursor(0, (unsigned)-1);
            TBInput::SetCursor(old, (unsigned)-1);
        }
        break;
    case WM_NCHITTEST:
        if (g_prefs.fullScreen) {
            // full screen: the caption can't be dragged
            LRESULT r = TBParentWndProc(hwnd, msg, wp, lp);
            return r == HTCAPTION ? 0 : r;
        }
        break;
    case WM_SYSCOMMAND:
        if (wp != SC_RESTORE)
            break;
        DefWindowProcA(hwnd, msg, wp, lp);
        if (g_prefs.fullScreen) {
            g_menuTimer = timeGetTime();
            HideMenuBar();
            g_menuShown = true;
            if (g_table && !g_overlayBuf) {
                if (g_restorePal)
                    delete g_restorePal;
                g_restorePal = 0;
                g_restorePal = new TBPalette("shell.pal", false);
                g_backBuf->SetPalette(g_restorePal);
                g_backBuf->V10(0);
                g_backBuf->SetPalette((TBPalette*)g_tablePal);
                g_backBuf->V10(0);
            } else if (g_overlayBuf) {
                if (g_restorePal)
                    delete g_restorePal;
                g_restorePal = new TBPalette("shell.pal", false);
                g_overlayBuf->SetPalette(g_restorePal);
                g_overlayBuf->V10(0);
                g_overlayBuf->SetPalette(g_shellPal);
                g_overlayBuf->V10(0);
            }
            PostMessageA(g_tbHwnd, 0x8d3, 0, 0);
        }
        return 1;
    case 0x8d2:     // posted on deactivate: drop the DirectDraw buffer
        if (g_ddBuffer) {
            g_ddReleaseAll = 1;
            delete g_ddBuffer;
            g_ddBuffer = 0;
            g_ddReleaseAll = 0;
        }
        break;
    case WM_INITMENU:
        ShowMenuBar();
        if (g_table && !g_overlayBuf) {
            g_needRedraw = true;
            if (!g_paused) {
                DrawFlippers();
                PBDraw_Flush();
                PBDraw_Message(20000);
            }
            PBPauseClocks(true);
        }
        PBUpdateMenu();
        break;
    }
    return TBParentWndProc(hwnd, msg, wp, lp);
}


// Full screen: slides the window down so the caption and menu bar are visible, and offsets
// the buffers to match.
// FUNCTION: PINBALL 0x00414f20
void __fastcall ShowMenuBar()
{
    if (!g_menuShown) {
        RECT r;
        GetWindowRect(g_tbHwnd, &r);
        int h = GetSystemMetrics(SM_CYMENU) + GetSystemMetrics(SM_CYCAPTION);
        g_backBuf->SetOrigin(0, h);
        if (g_overlayBuf)
            g_overlayBuf->SetOrigin(0, h);
        MoveWindow(g_tbHwnd, r.left, r.top + h, r.right - r.left, r.bottom - r.top, FALSE);
        g_backBuf->UpdateAll();
        if (g_overlayBuf)
            g_overlayBuf->UpdateAll();
        DrawMenuBar(g_tbHwnd);
        g_menuShown = true;
    }
}

// Full-screen menu bar: shown while the mouse is in the top 36 pixels, hidden again once it
// leaves (the timer is started already expired, so that is on the next call).
// FUNCTION: PINBALL 0x00414fe0
void UpdateMenuBar()
{
    int y;
    TBGetMousePos(0, &y);
    if (y < 36) {
        ShowMenuBar();
        g_menuTimer = 0;
        return;
    }
    if (g_menuShown) {
        if (!g_menuTimer) {
            g_menuTimer = timeGetTime() - 100;
            return;
        }
        if (timeGetTime() > g_menuTimer) {
            HideMenuBar();
            if (g_overlayBuf) {
                g_overlayBuf->SetOrigin(0, 0);
                g_overlayBuf->UpdateAll();
            }
            g_menuTimer = 0;
        }
    }
}

extern bool g_noPauseKey;       // 0x0046f6a2
bool g_paused;                  // 0x0047bb91
void __fastcall PauseGame(bool on);         // 0x0042d340
void __fastcall StopSounds(int id);         // 0x00441210
void ReleaseInput();                        // 0x00427e40
void __fastcall ShowStatusText(int id);     // 0x00416610
void __fastcall ShowReadMe(int id);         // 0x00429320
void __fastcall DefaultKey(int key);        // 0x00424ef0 (empty)

// In-game key hook: P / Pause toggles pause (unless disabled, or a shell screen is up),
// F1 calls 0x429320 (PBPause) with message 40128.
// FUNCTION: PINBALL 0x00415070
void __fastcall HandleGameKey(int key)
{
    if (key == 'P' && g_noPauseKey)
        key = 0;
    if (g_table && !g_overlayBuf && (key == 'P' || key == VK_PAUSE)) {
        g_paused = !g_paused;
        if (g_paused) {
            PauseGame(true);
            StopSounds(-1);
            ReleaseInput();
            ShowStatusText(20010);
            return;
        }
        ShowStatusText(-1);
        PauseGame(false);
        return;
    }
    if (key == VK_F1)
        ShowReadMe(40128);
    DefaultKey(key);
}

struct SoundSlot {
    void* sample;
    int active;
    UINT variant;
};
#include "pinball/pbtabledesc.h"   // TableDesc* g_tableDLL (0x0048940c)
extern int g_gameTime;          // 0x004893f4
extern void* g_ambientAnim;   // 0x0047bb78
int g_ambientNext;              // 0x004783e0
SoundSlot* __fastcall GetSoundSlot(int i);  // 0x004151f0
void __fastcall PlaySample(void* sample, UINT variant, int vol, int a, UINT b, UINT c, int d); // 0x004155a0

// Plays a random variant of the ambient sample at most every 2s of game time, at volume 20,
// if detail is at least 50 and that variant isn't already playing.
// FUNCTION: PINBALL 0x00415100
void PlayAmbient()
{
    int now = g_gameTime;
    if (g_tableDLL->numAmbients && g_detailLevel >= 50 && g_ambientAnim && g_ambientNext <= now) {
        g_ambientNext = now + 2000;
        UINT n = g_random.Next() % g_tableDLL->numAmbients + 1;
        for (int i = 1; i < 128; i++) {
            SoundSlot* s = GetSoundSlot(i);
            if (s->active && s->sample == g_ambientAnim && s->variant == n)
                return;
        }
        PlaySample(g_ambientAnim, n, 20, 0, 0, 0, -1);
    }
}
