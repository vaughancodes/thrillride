#include "pinball/pbint_prefs.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// Options screen ("Prefs.TBI") main loop, plus the advanced-options item texts (ids 16004..16027,
// shown by the screen in pbintprefsadv.cpp) and the extra-ball score entry.
// The click handler and item ids are in pbintnewgame.cpp.

static TBInterface* g_prefsIface;      // 0x00478348
TBWinBuffer* g_prefsBuf;        // 0x0047834c
TBFont* g_prefsFont;            // 0x00478350
TBFont* g_prefsFont2;           // 0x00478354
TBFont* g_prefsFont3;           // 0x00478358
int g_keyItem;                  // 0x00478360 binding button waiting for a key (12001..12006), 0 = none
int g_keyPressed;               // 0x00478364 last WM_KEYDOWN virtual key, from PrefsKeyProc

// FUNCTION: PINBALL 0x0040fc60
// STATUS: WIP
// Runs the options screen. Returns true if ADVANCED was pressed (the caller then runs the
// advanced screen and comes back here).
bool __fastcall PrefsScreen()
{
    int lastKey = 0;
    g_prefsSave = *(PBPrefsData*)&g_prefs;      // for CANCEL
    PBUpdateMenu();
    TBLoadText(6000, "KEYS.TBT", 0);            // key/button names and binding prompts
    TBSetCursor(-5, -1);
    g_prefsIface = new TBInterface;
    TBError(g_prefsIface->Load("Prefs.TBI", 0) != 0, true, "D:\\PB\\GAME\\SOURCE\\pbintprefs.cpp", 0x2f4, 0);
    g_backBuf->SetWindow(0);
    ((TBInterfaceEx2*)g_prefsIface)->ReleaseAnim();
    g_prefsBuf = new TBWinBuffer(800, 600, g_bitDepth, 1);
    g_prefsBuf->SetWindow(g_hwnd);
    g_overlayBuf = g_prefsBuf;
    g_prefsIface->SetPos((800 - g_prefsIface->m_width) / 2, (600 - g_prefsIface->m_height) / 4);
    g_prefsIface->SetBuffer(g_prefsBuf);
    TBSetCurrentBuffer(g_prefsBuf);
    g_prefsBuf->SetPalette(g_shellPal);
    g_prefsBuf->V10(0);
    g_prefsBuf->SetFlags(0x10);
    DrawWallpaper(g_prefsIface);
    g_prefsFont = TBLoadFont("VerdanaB18.TBF");
    g_prefsFont2 = TBLoadFont("VerdanaB14.TBF");
    g_prefsFont3 = TBLoadFont("VerdanaB48.TBF");
    g_prefsWindowed = 0;
    TBFlushInput();
    TBHotspotDispatch(0);
    TBHotspotRedraw(0, 0);
    TBSetItemProcs(0x2ef8, 0, PrefsValueClick, 0);
    TBSetItemProcs(0x2f13, 0, PrefsValueClick, 0);
    TBSetItemProcs(0x2efa, 0, PrefsValueClick, 0);
    TBSetItemProcs(0x2efb, 0, PrefsValueClick, 0);
    TBSetItemProcs(0x2efc, 0, PrefsValueClick, 0);
    TBSetItemProcs(0x2efd, 0, PrefsValueClick, 0);
    TBSetItemProcs(0x2f12, 0, PrefsValueClick, 0);
    TBSetItemProcs(0x2f14, 0, PrefsValueClick, 0);
    TBSetItemProcs(0x2eeb, 0, PrefsSliderClick, 0);
    TBSetItemProcs(0x2eec, 0, PrefsSliderClick, 0);
    TBSetItemProcs(0x2eed, 0, PrefsSliderClick, 0);
    TBSetItemProcs(0x2eee, 0, PrefsSliderClick, 0);
    CreateButton(0x2f1a, "PREFERENCES", g_prefsFont3, 0, 0);
    CreateButton(0x2f1b, "MUSIC", g_prefsFont, 0, 2);
    CreateButton(0x2f1c, "SOUND FX", g_prefsFont, 0, 2);
    CreateButton(0x2f1d, "VOICES", g_prefsFont, 0, 2);
    CreateButton(0x2f0d, "CONTROLS:", g_font24, 0, 0);
    CreateButton(0x2f0e, "OTHER SETTINGS:", g_font24, 0, 0);
    CreateButton(0x2f0f, "PERFORMANCE:", g_font24, 0, 0);
    CreateButton(0x2f18, "AUDIO:", g_font24, 0, 0);
    CreateButton(0x2efe, "OK", g_font28, 0, 0);
    CreateButton(0x2eff, "CANCEL", g_font28, 0, 0);
    CreateButton(0x2f00, "DEFAULTS", g_font22, 0, 0);
    CreateButton(0x2f17, "ADVANCED", g_font22, 0, 0);
    CreateButton(0x2ee8, "DIFFICULTY:", g_prefsFont, 0, 2);
    CreateButton(0x2ef7, "DISPLAY MODE", g_prefsFont, 0, 2);
    CreateButton(0x2f11, "DETAIL LEVEL", g_prefsFont, 0, 2);
    CreateButton(0x2ee1, "LEFT FLIPPER:", g_prefsFont, 0, 2);
    CreateButton(0x2ee2, "RIGHT FLIPPER:", g_prefsFont, 0, 2);
    CreateButton(0x2ee3, "PLUNGER:", g_prefsFont, 0, 2);
    CreateButton(0x2ee4, "LEFT NUDGE:", g_prefsFont, 0, 2);
    CreateButton(0x2ee5, "CENTER NUDGE:", g_prefsFont, 0, 2);
    CreateButton(0x2ee6, "RIGHT NUDGE:", g_prefsFont, 0, 2);
    CreateButton(0x2ee7, "USE GAMEPAD", g_prefsFont, 12000, 2);
    CreateButton(0x2ef2, "KEYBOARD", g_font22, 12000, 0);
    CreateButton(0x2ef3, "GAMEPAD", g_font22, 12000, 0);
    SetButtonFrame(0x2ef2, 1);
    UpdateKeyPrefs();
    SetFocus(g_hwnd);
    g_prefsExit = 0;
    bool shown = false;
    int oldProc = SetScreenHook((int)PrefsKeyProc);
    TBSetCursor(0, -1);
    while (g_prefsExit == 0 && TBPumpMessages(-0x22, 1)) {
        if (g_exitCode == 1) {
            g_prefsExit = -1;
            break;
        }
        TBFlushInput();
        if (g_keyItem == 0) {           // keys go to the binding prompt while one is open
            HandleDialogKeys();
            TBHotspotDispatch(0);
        }
        TBHotspotRedraw(0, 0);
        // display mode toggle, done once the click is released. On NT it only takes effect on
        // the next run; on 9x the window is switched right away.
        if (g_prefsWindowed && !g_tbMouseLeft && !g_tbMouseRight && !g_tbKeyCode) {
            g_prefsWindowed = 0;
            if (IsWinNT()) {
                g_isFullScreen = g_isFullScreen == 0;
                GenericInterface("The Full-Screen / Windowed change will take effect the next time you run Pinball",
                                 "OK", 0, 0, "VerdanaB18.TBF", 0x27);
            } else {
                if (g_fullScreen)
                    ShowWindowed();
                else
                    HideMenuBar();
                g_isFullScreen = g_fullScreen;
            }
            UpdateKeyPrefs();
        }
        if (!shown) {
            shown = true;
            SetFadeImage(2, (TBResource*)g_prefsBuf);
            PBFadeScreen2(0.0f, g_prefsBuf, false);
        }
        g_prefsBuf->V48(1);
        if (g_keyItem && !lastKey)      // binding button just selected
            ShowKeyPrompt(g_keyItem - 0x2ee1);
        PBReadControls(false);
        PBInit_UpdateSound();
        if (g_fullScreen)
            UpdateMenuBar();
        if (g_keyItem)
            CheckKeyPrompt();
        lastKey = g_keyItem;
        TBSetCursor(-1, -1);
        TBSetCursor(0, 0);
    }
    g_backBuf->SetWindow(g_hwnd);
    SetScreenHook(oldProc);
    g_overlayBuf = 0;
    SetFadeImage(1, (TBResource*)g_prefsBuf);
    delete g_prefsIface;
    delete g_prefsBuf;
    if (g_prefsFont)
        g_prefsFont->Release();
    g_prefsFont = 0;
    if (g_prefsFont2)
        g_prefsFont2->Release();
    g_prefsFont2 = 0;
    if (g_prefsFont3)
        g_prefsFont3->Release();
    g_prefsFont3 = 0;
    g_prefsIface = 0;
    g_prefsBuf = 0;
    TBFreeText(6000);
    TBSetCursor(0, -1);
    if (g_prefsExit == -1)
        PBQuit();
    return g_prefsExit == 0x2f17;
}

// FUNCTION: PINBALL 0x00410420
bool IsWinNT()
{
    OSVERSIONINFO vi;
    memset(&vi, 0, sizeof(vi));
    vi.dwOSVersionInfoSize = sizeof(vi);
    if (!GetVersionEx(&vi))
        return false;
    return vi.dwPlatformId == VER_PLATFORM_WIN32_NT;
}

// Click proc for the advanced option items: frame 0 normal, 1 hover, 2 pressed, 3 disabled
// (style 0). Adds 0x300 to the flags on a click so the item fires.
// FUNCTION: PINBALL 0x00410470
UINT __fastcall PrefsButtonClick(TBItem* item, UINT flags)
{
    TBItem* b = TBGetButton(item->id);
    if (b->style && (flags & 1) && (g_tbMouseLeft & 6))
        flags |= 0x300;
    int old = b->state;
    b->state = 0;
    if (!b->style) {
        b->state = 3;
    } else if (flags & 1) {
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

int g_advKey;                    // 0x0047838c key held on the advanced prefs screen (0 = none)
extern int g_advResult;         // 0x00478388 (pbintprefsadv.cpp)
extern bool g_prefsChanged;     // 0x00478390
int __fastcall Wrap(int v, int lo, int hi);
const char* __fastcall SetPrefsItemText(int id, bool change, char* buf);
void __fastcall InitPrefsItems();
void __fastcall ApplyPreset(PBPrefs* p, int n);         // 0x004135f0

// Item hook of the advanced prefs screen (PrefsAdv.tbi, installed with SetScreenHook): remembers the
// key held (WM_KEYDOWN/UP); OK/CANCEL close the screen, the option items 0x3e84..0x3e9b step to
// their next value, 0x3ea4 (difficulty rating) cycles the easy/medium/hard presets.
// FUNCTION: PINBALL 0x00410500
int __stdcall PrefsAdvProc(HWND hwnd, int msg, int id, int p4)
{
    switch (msg) {
    case 0x2400:
        switch (id) {
        case 0x3e82:    // CANCEL
            g_advResult = 0x3e82;
            break;
        case 0x3e81:    // OK
            g_advResult = 0x3e81;
            break;
        case 0x3ea4:    // difficulty rating: next preset
            ApplyPreset(&g_prefs, Wrap(GetTableIndex() + 1, 0, 2));
            InitPrefsItems();
            g_prefsChanged = true;
            break;
        case 0x3e84: case 0x3e85: case 0x3e86: case 0x3e87: case 0x3e88: case 0x3e89:
        case 0x3e8a: case 0x3e8b: case 0x3e8c: case 0x3e8d: case 0x3e8e: case 0x3e8f:
        case 0x3e90: case 0x3e91: case 0x3e92: case 0x3e93: case 0x3e94: case 0x3e95:
        case 0x3e96: case 0x3e97: case 0x3e98: case 0x3e99: case 0x3e9a: case 0x3e9b:
            SetPrefsItemText(id, true, TBSprintf(g_emptyStr));
            InitPrefsItems();
            break;
        }
        return p4;
    case WM_KEYUP:
        g_advKey = 0;
        return 0;
    case WM_KEYDOWN:
        g_advKey = id;
        return 0;
    }
    return 0;
}

// Cycling helper: below lo wraps to hi, above hi wraps to lo.
// FUNCTION: PINBALL 0x00410620
int __fastcall Wrap(int v, int lo, int hi)
{
    if (v < lo)
        return hi;
    if (v <= hi)
        lo = v;
    return lo;
}

const char* g_difficultyNames[] = { "Very Easy", "Easy", "Medium", "Hard", "Extra Hard", 0 };   // 0x0046dc5c
const char* g_onOffNames[] = { "OFF", "ON", 0 };                // 0x0046dc74
const char* g_pctNames[] = { "Fixed", "Auto %", 0 };            // 0x0046dc80
const char* g_kickNames[] = { "OFF", "ON", "Always On", 0 };    // 0x0046dca4
bool g_prefsChanged;                                            // 0x00478390
extern int g_curBitDepth;       // 0x0047b760
extern int g_curAudioDepth;     // 0x0047b764
void __fastcall EditReplayValue(int n);
int __fastcall StepValue(int v, int lo, int hi, int def, int step);                         // 0x00410d70
bool __fastcall EntryDialog(const char* title, char* buf, int len);   // 0x004090f0

// Formats the value of advanced option id into buf and returns its label. With change set,
// first steps the option to its next value. Options that don't apply right now (style 0) read "n/a".
// FUNCTION: PINBALL 0x00410640
const char* __fastcall SetPrefsItemText(int id, bool change, char* buf)
{
    const char* label;
    __int64 v;
    TBItem* b = TBGetButton(id);
    b->style = 1;
    label = 0;
    switch (id) {
    case 16004:
        if (change)
            g_prefs.numBalls = Wrap(g_prefs.numBalls + 1, 1, 10);
        sprintf(buf, "%d", g_prefs.numBalls);
        label = "Balls per Game";
        break;
    case 16005:
        if (change)
            g_prefs.tiltWarning = Wrap(g_prefs.tiltWarning + 1, 1, 10);
        sprintf(buf, "%d", g_prefs.tiltWarning);
        label = "Tilt Warnings";
        break;
    case 16006:
        if (change)
            g_prefs.extraBalls = Wrap(g_prefs.extraBalls + 1, 0, 10);
        sprintf(buf, "%d", g_prefs.extraBalls);
        if (g_prefs.extraBalls == 0)
            sprintf(buf, "None");
        label = "Maximum Extra Balls";
        break;
    case 16007:
        if (change)
            g_prefs.extraPerBall = Wrap(g_prefs.extraPerBall + 1, 0, 10);
        sprintf(buf, "%d", g_prefs.extraPerBall);
        if (g_prefs.extraPerBall == 0)
            sprintf(buf, "OFF");
        label = "Maximum Extra Balls / Balls in Play";
        if (g_prefs.extraBalls == 0)
            b->style = 0;
        break;
    case 16008:
        if (change)
            EditReplayValue(0);
        label = "Extra Ball at (#1)";
        v = g_prefs.replayAt[0];
        sprintf(buf, "%s", FormatNumber(v));
        if (v == 0)
            sprintf(buf, "n/a");
        break;
    case 16009:
        if (change)
            EditReplayValue(1);
        label = "Extra Ball at (#2)";
        v = g_prefs.replayAt[1];
        sprintf(buf, "%s", FormatNumber(v));
        if (v == 0)
            sprintf(buf, "n/a");
        break;
    case 16010:
        if (change)
            EditReplayValue(2);
        label = "Extra Ball at (#3)";
        v = g_prefs.replayAt[2];
        sprintf(buf, "%s", FormatNumber(v));
        if (v == 0)
            sprintf(buf, "n/a");
        break;
    case 16011:
        if (change)
            EditReplayValue(3);
        label = "Extra Ball at (#4)";
        v = g_prefs.replayAt[3];
        sprintf(buf, "%s", FormatNumber(v));
        if (v == 0)
            sprintf(buf, "n/a");
        break;
    case 16012:
        if (change)
            EntryDialog("Enter Message", g_prefs.attractMsg, 0x27);
        sprintf(buf, "%s", g_prefs.attractMsg);
        label = "Custom Message";
        break;
    case 16013:
        if (change)
            g_prefs.euroFormat = Wrap(g_prefs.euroFormat + 1, 0, 1) != 0;
        sprintf(buf, "%s", g_onOffNames[g_prefs.euroFormat]);
        label = "Euro. Score Format";
        break;
    case 16014:
        if (change)
            g_prefs.tournament = Wrap(g_prefs.tournament + 1, 0, 1);
        sprintf(buf, "%s", g_onOffNames[g_prefs.tournament]);
        label = "Tournament Play";
        break;
    case 16015:
        if (change)
            g_prefs.timeLimit = Wrap(g_prefs.timeLimit + 1, 0, 5);
        sprintf(buf, "%d min.", g_prefs.timeLimit);
        if (g_prefs.timeLimit == 0)
            strcpy(buf, "OFF");
        label = "Multiplayer Timer Limit";
        break;
    case 16016:
        if (change)
            g_prefs.ballSaves = Wrap(g_prefs.ballSaves + 1, 0, 5);
        sprintf(buf, "%d", g_prefs.ballSaves);
        if (g_prefs.ballSaves == 0)
            sprintf(buf, "%s", "OFF");
        label = "Ball Saves";
        break;
    case 16017:
        if (change)
            // 3..15 in 1s steps, then 20, 25, 30
            g_prefs.ballSaveTime = Wrap(g_prefs.ballSaveTime + (g_prefs.ballSaveTime >= 15 ? 5 : 1), 3, 30);
        sprintf(buf, "%d sec.", g_prefs.ballSaveTime);
        if (g_prefs.ballSaves == 0)
            b->style = 0;
        label = "Ball Save Time";
        break;
    case 16018:
        if (change)
            g_prefs.extraBallPct = StepValue(g_prefs.extraBallPct, 15, 40, 0, 5);  // Default, 15..40
        sprintf(buf, "%d %%", g_prefs.extraBallPct);
        if (g_prefs.extraBallPct == 0)
            strcpy(buf, "Default");
        label = "Extra Ball Percentage";
        break;
    case 16019:
        if (change)
            g_prefs.kickback = Wrap(g_prefs.kickback + 1, 0, 2);
        sprintf(buf, "%s", g_kickNames[g_prefs.kickback]);
        label = "Kick Back";
        break;
    case 16020:
        if (change)
            g_prefs.kickbackMem = Wrap(g_prefs.kickbackMem + 1, 0, 1);
        sprintf(buf, "%s", g_onOffNames[g_prefs.kickbackMem]);
        if (g_prefs.kickback != 0)
            b->style = 0;
        label = "Kick Back Memory";
        break;
    case 16021:
        if (change)
            g_prefs.multiball = Wrap(g_prefs.multiball + 1, 0, 2);
        sprintf(buf, GetString(g_prefs.multiball + 20060));
        label = "Multiball Frequency";
        break;
    case 16022:
        if (change)
            g_prefs.difficulty = Wrap(g_prefs.difficulty + 1, 0, 4);
        sprintf(buf, "%s", g_difficultyNames[g_prefs.difficulty]);
        label = "Mode Difficulty";
        break;
    case 16023:
        if (change)
            g_prefs.bullseye ^= 1;
        sprintf(buf, "%s", g_onOffNames[g_prefs.bullseye]);
        label = "Bull's Eye Help";
        break;
    case 16024:
        if (change)
            g_prefs.ghostBall = Wrap(g_prefs.ghostBall + 1, 0, 10);
        sprintf(buf, "%d %%", g_prefs.ghostBall * 10);
        if (g_prefs.ghostBall == 0)
            strcpy(buf, "OFF");
        label = "'Ghost' ball outline brightness";
        break;
    case 16025:
        if (change)                     // used on the next start
            g_curBitDepth = g_curBitDepth != 16 ? 16 : 8;
        sprintf(buf, "%s", GetString((bool)(g_curBitDepth == 16) + 20054));
        label = "Graphics Quality";
        break;
    case 16026:
        if (change)
            g_curAudioDepth = g_curAudioDepth != 16 ? 16 : 8;
        sprintf(buf, "%s", GetString((bool)(g_curAudioDepth == 16) + 20056));
        label = "Sound Quality";
        break;
    case 16027:
        sprintf(buf, g_emptyStr);
        label = g_emptyStr;
        break;
    }
    if (change)
        g_prefsChanged = true;
    if (!b->style)
        sprintf(buf, "%s", "n/a");
    return label;
}

// Steps v by step within [lo, hi]; going past hi returns def, and def steps to lo. Used for
// options with a "default" value outside the normal range.
// FUNCTION: PINBALL 0x00410d70
int __fastcall StepValue(int v, int lo, int hi, int def, int step)
{
    if (v == def)
        return lo;
    v += step;
    if (v <= hi && v >= lo)
        def = v;
    return def;
}

void __fastcall DrawPrefsItem(TBItem* item);
UINT __fastcall TBGetItemFlags(int id, int group);     // 0x004382d0
void __fastcall SetButtonColor(int i);                  // 0x00413fc0
extern TBFont* g_advFont1;                              // 0x00478374

int __cdecl CompareReplay(const void* a, const void* b);    // 0x00411000
// DECOMP: The limits message lives in the original .data (0x0046ffb8); only its address is referenced.
extern const char g_replayLimitsFmt[];

// Asks for extra ball score n (0 = off). The four values are kept sorted (zeros last) and forced
// to 4,000,000..99,000,000, at least 1,000,000 apart, rounded up to a multiple of 250,000; a box
// explains the limits if anything had to be changed.
// FUNCTION: PINBALL 0x00410da0
void __fastcall EditReplayValue(int n)
{
    bool changed = false;
    char msg[0x200];
    char s250k[0x20];
    char sMin[0x20];
    char sMax[0x20];
    char s1M[0x20];
    char buf[0x18];
    sprintf(buf, "%s", FormatNumber(g_prefs.replayAt[n]));
    if (g_prefs.replayAt[n] == 0)
        sprintf(buf, "n/a");
    if (!EntryDialog("Enter value (or 0)", buf, 0x16))
        return;
    __int64 v = 0;
    for (int i = 0; buf[i]; i++) {      // digits only, so separators are ignored
        int d = buf[i] - '0';
        if (d >= 0 && d <= 9)
            v = v * 10 + d;
    }
    if (v != 0) {
        if (v < 4000000) {
            changed = true;
            v = 4000000;
        } else if (v > 99000000) {
            changed = true;
            v = 99000000;
        }
    }
    g_prefs.replayAt[n] = (int)v;
    for (int pass = 8; pass; pass--) {  // repeat until the adjustments settle
        qsort(g_prefs.replayAt, 4, 4, CompareReplay);
        int prev = 0;
        for (int i = 0; i < 4; i++) {
            if (g_prefs.replayAt[i]) {
                if (g_prefs.replayAt[i] < prev + 1000000) {
                    changed = true;
                    g_prefs.replayAt[i] = prev + 1000000;
                }
                if (g_prefs.replayAt[i] < 4000000) {
                    changed = true;
                    g_prefs.replayAt[i] = 4000000;
                }
                if (g_prefs.replayAt[i] > 99000000) {
                    changed = true;
                    g_prefs.replayAt[i] = 0;
                }
                if (g_prefs.replayAt[i] % 250000) {
                    changed = true;
                    int t = g_prefs.replayAt[i] + 249999;
                    g_prefs.replayAt[i] = t - t % 250000;
                }
            }
            prev = g_prefs.replayAt[i];
        }
    }
    if (changed) {
        sprintf(sMin, "%s", FormatNumber(4000000));
        sprintf(sMax, "%s", FormatNumber(99000000));
        sprintf(s1M, "%s", FormatNumber(1000000));
        sprintf(s250k, "%s", FormatNumber(250000));
        sprintf(msg, g_replayLimitsFmt,
                sMin, sMax, s1M, s250k);
        GenericInterface(msg, "OK", 0, 0, "VerdanaB18.TBF", 0x27);
    }
}

// qsort callback: ascending, with 0 (unused) entries last.
// FUNCTION: PINBALL 0x00411000
int __cdecl CompareReplay(const void* a, const void* b)
{
    int x = *(const int*)a;
    int y = *(const int*)b;
    if (x == y)
        return 0;
    if (x == 0)
        return 1;
    if (y == 0)
        return -1;
    return x > y;
}



// Hooks up the advanced option items 16004..16027 and sets their initial state.
// FUNCTION: PINBALL 0x00411030
void __fastcall InitPrefsItems()
{
    for (int id = 16004; id <= 16027; id++) {
        TBSetItemDirty(1, id, 0);
        TBSetItemProcs(id, DrawPrefsItem, PrefsButtonClick, 0);
        TBSetItemFlags(0x81, id, 0);
        SetPrefsItemText(id, false, TBSprintf(g_emptyStr));
        TBItem* item = TBFindItem(id, 0);
        item->cursor = 1;
        PrefsButtonClick(item, 0);
    }
}

// Draw proc of the advanced option items: label on the left, value on the right (both from
// SetPrefsItemText, value "n/a" by default) joined by a dotted leader, drawn twice (shadow pass
// 1px up-left in colour 5, then the item's state colour) over the panel background item 16000.
// FUNCTION: PINBALL 0x004110a0
void __fastcall DrawPrefsItem(TBItem* item)
{
    if (item) {
        int id = item->id;
        TBItem* b = TBGetButton(id);
        if (b && !(TBGetItemFlags(id, 0) & 4)) {
            TBRect r;
            TBRect old;
            TBGetItemRect(id, &r);
            TBBuffer* buf = b->buffer;
            buf->GetClipRect(&old);
            buf->SetClipRect(&r);
            {
                TBRect bg;
                TBGetItemRect(16000, &bg);
                TBImage* img = TBGetItemImage(16000);
                if (img)
                    img->Draw(0, bg.x, bg.y, 0);
            }
            char value[128];
            strcpy(value, "n/a");
            const char* label = SetPrefsItemText(id, false, value);
            int i = 0;
            do {
                int color;
                if (i)
                    color = b->state;
                else
                    color = 5;
                int off = i ? 0 : -1;       // shadow pass 1px up-left
                int dy = (i == 0);
                int lw = g_advFont1->TextWidth(label, -1, 1);
                int vw = g_advFont1->TextWidth(value, -1, 1);
                int x = lw + off + 4 + r.x;
                int end = r.w - vw + off - 4 + r.x;
                int y = r.y + 0x10 + dy;
                int vx = x + 4;
                for (; x < end; x += 3)
                    buf->Plot(TBPoint(x, y));
                SetButtonColor(color);
                TBRect vr(vx, r.y, r.w - vx + r.x, r.h);
                buf->SetClipRect(&vr);
                g_advFont1->DrawText(buf, value, r.w - vw + off + r.x, r.y + dy, -1);
                buf->SetClipRect(&r);
                g_advFont1->DrawText(buf, label, off + r.x, r.y + dy, -1);
                i++;
            } while (i < 2);
            g_tbCurBuffer->Present(&r, 1);
            buf->SetClipRect(&old);
        }
    }
}
