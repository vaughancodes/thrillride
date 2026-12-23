#include "pinball/pbint_prefs.h"
#include <string.h>
#include <mmsystem.h>

// New game screen ("NewGame.tbi": number of players and their sign-in names), followed by the
// first half of the options screen code: syncing the option items with g_prefs, the button
// command handler and the key/joystick binding prompt.
// Options item ids: 12001-12006 binding buttons (labelled left flipper, right flipper, plunger,
// left/centre/right nudge), 12007 "use gamepad", 12011-12014 music/sound/voice/joystick toggles,
// 12015-12017 volume sliders and 12053 detail level slider (g_detailLevel, registry "DetailLevel"),
// all 0-20 = value/5, 12018/12019 keyboard/joystick tab, 12030 OK, 12031 cancel, 12032 defaults,
// 12008/12034 difficulty, 12023 display mode, 12055 advanced options.

int __fastcall Clamp(int v, int lo, int hi);
void __fastcall SetVolumeSliders();
void __fastcall TBSetItemCheck(int id, UINT on);        // 0x00441110

UINT __fastcall TBGetItemFlags(int id, int group);     // 0x004382d0

TBInterface* g_ngIface;     // 0x00477fd4
TBWinBuffer* g_ngBuf;       // 0x00477fd8
TBFont* g_ngFont0;          // 0x00477fdc
TBFont* g_ngFont1;          // 0x00477fe0
TBFont* g_ngFont2;          // 0x00477fe4
TBFont* g_ngFont3;          // 0x00477fe8
extern int g_menuNumPlayers;     // 0x00477fec 1-4 players picked on the main menu (pbintmain.cpp)
int g_ngResult;             // 0x00477ff0 0x2af9 PLAY, 0x2afa CANCEL, -1 quit
bool g_ngActive;            // 0x00477ff4
int __stdcall NewGameKeyProc(HWND hwnd, int msg, int id, int p4);   // 0x0040e490 (pbintmain.cpp)

static inline bool SamePos(const TBPoint& a, const TBPoint& b)
{
    return a.x == b.x && a.y == b.y;
}

// FUNCTION: PINBALL 0x0040e750
// STATUS: WIP
// Runs the new game screen; on exit copies the sign-in names (edit boxes 0x2b0b..0x2b0e) into
// g_playerNames and sets g_numPlayers.
void __fastcall NewGame()
{
    g_restoredGame = 0;
    g_menuNumPlayers = g_numPlayers;
    if (g_numPlayers < 1 || g_numPlayers > 4)
        g_menuNumPlayers = 1;
    TBSetCursor(-5, -1);
    g_ngIface = new TBInterface;
    TBError(g_ngIface->Load("NewGame.tbi", 0) != 0, true, "D:\\PB\\GAME\\SOURCE\\pbintnewgame.cpp", 0xc2, 0);
    g_backBuf->SetWindow(0);
    ((TBInterfaceEx2*)g_ngIface)->ReleaseAnim();
    g_ngBuf = new TBWinBuffer(800, 600, g_bitDepth, 1);
    g_ngBuf->SetWindow(g_hwnd);
    g_overlayBuf = g_ngBuf;
    g_ngIface->SetPos((800 - g_ngIface->m_width) / 2, (600 - g_ngIface->m_height) / 4);
    g_ngIface->SetBuffer(g_ngBuf);
    TBSetCurrentBuffer(g_ngBuf);
    g_ngBuf->SetPalette(g_shellPal);
    g_ngBuf->V10(0);
    g_ngBuf->SetFlags(0x10);
    DrawWallpaper(g_ngIface);
    SetFocus(g_hwnd);
    g_ngFont0 = TBLoadFont("VerdanaB32.TBF");
    g_ngFont1 = TBLoadFont("VerdanaB24.TBF");
    g_ngFont2 = TBLoadFont("VerdanaB16.TBF");
    g_ngFont3 = TBLoadFont("VerdanaB13.TBF");
    TBRect r;
    TBGetItemRect(11000, &r);
    CreateButton(0x2af9, "PLAY", g_font22, 11000, 0);
    CreateButton(0x2afa, "CANCEL", g_font22, 11000, 0);
    CreateButton(0x2b08, "CHOOSE NUMBER OF PLAYERS", g_ngFont3, 11000, 0);
    CreateButton(0x2b09, "EACH PLAYER SIGN IN", g_ngFont2, 11000, 0);
    for (int i = 0; i < 4; i++) {
        TBSetEditText(i + 0x2b0b, g_playerNames[i], 15);
        PBStub(i + 0x2b0b);
    }
    TBHotspotCapture(0x2b0b, 0);
    UpdatePlayerButtons();
    TBFlushInput();
    TBHotspotDispatch(0);
    TBHotspotRedraw(0, 0);
    UpdatePlayerButtons();
    SetFocus(g_hwnd);
    g_ngResult = 0;
    int oldProc = SetScreenHook((int)NewGameKeyProc);
    g_ngActive = true;
    bool shown = false;
    TBSetCursor(0, -1);
    TBPoint pos = g_mouse;
    while (g_ngResult == 0 && TBPumpMessages(-0x22, 1)) {
        if (g_exitCode == 1) {
            g_ngResult = -1;
            goto quit;
        }
        if (g_exitCode == 6 && PBLoadGame()) {
            g_ngResult = 0x2af9;
            break;
        }
        TBFlushInput();
        HandleDialogKeys();
        TBHotspotDispatch(0);
        TBHotspotRedraw(0, 0);
        if (g_playerButtonsDirty)
            g_playerButtonsDirty = 0;
        if (!shown) {
            shown = true;
            SetFadeImage(2, (TBResource*)g_ngBuf);
            PBFadeScreen2(0.0f, g_ngBuf, false);
        }
        g_ngBuf->V48(1);
        PBReadControls(false);
        PBInit_UpdateSound();
        // self-started game (see MainMenu): press PLAY after 5s unless the mouse moves
        if (g_demoMode) {
            if (g_demoTime == 0) {
                g_demoTime = timeGetTime() + 5000;
                pos = g_mouse;
            } else if (!SamePos(pos, g_mouse)) {
                g_demoMode = 0;
                g_demoTime = 0;
            } else if (g_demoTime < timeGetTime()) {
                g_demoTime = 0;
                SendMessageA(g_tbHwnd, 0x2400, 0x2af9, 0);
            }
        }
        if (g_fullScreen)
            UpdateMenuBar();
        TBSetCursor(-1, -1);
        TBSetCursor(0, 0);
    }
    if (g_exitCode != 6) {
quit:
        g_numPlayers = g_menuNumPlayers;
        for (int i = 0; i < g_menuNumPlayers; i++) {
            strcpy(g_playerNames[i], TBGetEditText(i + 0x2b0b));
            strcpy(g_playerName[i], g_playerNames[i]);
        }
    }
    g_ngActive = false;
    TBSetCursor(0, -1);
    SetScreenHook(oldProc);
    SetFocus(g_tbHwnd);
    PBUpdateMenu();
    SetFadeImage(1, (TBResource*)g_ngBuf);
    if (g_ngResult == 0x2af9) {
        g_ngBuf->Clear(TBMapColor(g_ngBuf, 0x1000000));
        SetFadeImage(2, (TBResource*)g_ngBuf);
        PBFadeScreen2(0.0f, g_ngBuf, false);
    }
    g_backBuf->SetWindow(g_hwnd);
    g_overlayBuf = 0;
    delete g_ngBuf;
    delete g_ngIface;
    g_ngFont0->Release();
    g_ngFont1->Release();
    g_ngFont2->Release();
    g_ngFont3->Release();
    g_ngFont3 = 0;
    g_ngFont2 = 0;
    g_ngFont1 = 0;
    g_ngFont0 = 0;
    g_ngBuf = 0;
    g_ngIface = 0;
    if (g_ngResult == -1)
        PBQuit();
}

// Redraws every options item from g_prefs: toggles, sliders, difficulty and the binding names
// for whichever tab (keyboard or joystick) is selected.
// FUNCTION: PINBALL 0x0040edf0
void __fastcall UpdateKeyPrefs()
{
    for (int id = 12001; id < 12100; id++) {
        if (!(TBGetItemFlags(id, 0) & 4))
            TBSetItemDirty(1, id, 0);
    }
    TBSetItemCheck(12011, g_prefs.music);
    TBSetItemValue(12011, g_prefs.music ? 2 : 0);
    TBSetItemCheck(12012, g_prefs.sound);
    TBSetItemValue(12012, g_prefs.sound ? 2 : 0);
    TBSetItemCheck(12013, g_prefs.voice);
    TBSetItemValue(12013, g_prefs.voice ? 2 : 0);
    TBSetItemCheck(12014, g_useJoystick);
    TBSetItemValue(12014, g_useJoystick != 0);
    g_prefs.musicVol = Clamp(g_prefs.musicVol, 0, 100);
    g_prefs.soundVol = Clamp(g_prefs.soundVol, 0, 100);
    g_prefs.voiceVol = Clamp(g_prefs.voiceVol, 0, 100);
    g_detailLevel = Clamp(g_detailLevel, 0, 100);
    int t = GetTableIndex();            // difficulty preset; name and two description lines
    DrawItemText(GetString(t + 20042), 12034, g_prefsFont, g_prefsBuf, 1, 0);
    DrawItemText(GetString(t * 2 + 20046), 12054, g_prefsFont2, g_prefsBuf, 0, 0);
    DrawItemText(GetString(t * 2 + 20047), 12057, g_prefsFont2, g_prefsBuf, 0, 0);
    DrawItemText(GetString(g_isFullScreen + 20058), 12037, g_prefsFont, g_prefsBuf, 1, 0);
    TBSetItemDirty(1, 12045, 0);
    TBSetItemDirty(1, 12046, 0);
    TBSetItemDirty(1, 12047, 0);
    TBSetItemDirty(1, 12049, 0);
    TBSetItemDirty(1, 12056, 0);
    TBSetItemDirty(1, 12058, 0);
    TBSetItemDirty(1, 12059, 0);
    TBSetItemDirty(1, 12060, 0);
    TBSetItemDirty(1, 12061, 0);
    if (GetButtonFrame(12018)) {
        if (g_useShiftKeys) {               // flippers on the shift keys
            // key names are text ids 6000 + virtual key code
            DrawItemText("LEFT SHIFT", 12038, g_prefsFont, g_prefsBuf, 1, 0);
            DrawItemText("RIGHT SHIFT", 12039, g_prefsFont, g_prefsBuf, 1, 0);
        } else {
            DrawItemText(TBGetText(g_keyLeft + 6000), 12038, g_prefsFont, g_prefsBuf, 1, 0);
            DrawItemText(TBGetText(g_keyRight + 6000), 12039, g_prefsFont, g_prefsBuf, 1, 0);
        }
        DrawItemText(TBGetText(g_keyPlunger + 6000), 12040, g_prefsFont, g_prefsBuf, 1, 0);
        DrawItemText(TBGetText(g_keyLeftNudge + 6000), 12041, g_prefsFont, g_prefsBuf, 1, 0);
        DrawItemText(TBGetText(g_keyCenterNudge + 6000), 12042, g_prefsFont, g_prefsBuf, 1, 0);
        DrawItemText(TBGetText(g_keyRightNudge + 6000), 12043, g_prefsFont, g_prefsBuf, 1, 0);
    } else if (GetButtonFrame(12019)) { // joystick button names: 6256 + button number
        DrawItemText(TBGetText(g_joyButtons[0][0] + 6256), 12038, g_prefsFont, g_prefsBuf, 1, 0);
        DrawItemText(TBGetText(g_joyButtons[0][1] + 6256), 12039, g_prefsFont, g_prefsBuf, 1, 0);
        DrawItemText(TBGetText(g_joyButtons[0][2] + 6256), 12040, g_prefsFont, g_prefsBuf, 1, 0);
        DrawItemText(TBGetText(g_joyButtons[0][3] + 6256), 12041, g_prefsFont, g_prefsBuf, 1, 0);
        DrawItemText(TBGetText(g_joyButtons[0][4] + 6256), 12042, g_prefsFont, g_prefsBuf, 1, 0);
        DrawItemText(TBGetText(g_joyButtons[0][5] + 6256), 12043, g_prefsFont, g_prefsBuf, 1, 0);
    }
    SetVolumeSliders();
}

// Note it clamps to hi first: returns v within [lo, hi].
// FUNCTION: PINBALL 0x0040f2f0
int __fastcall Clamp(int v, int lo, int hi)
{
    if (v < lo)
        v = lo;
    if (v <= hi)
        hi = v;
    return hi;
}

// Volume sliders have 21 steps: 0-100 in steps of 5. A disabled channel shows 0.
// FUNCTION: PINBALL 0x0040f310
void __fastcall SetVolumeSliders()
{
    TBSetItemValue(12015, g_prefs.music ? g_prefs.musicVol / 5 : 0);
    TBSetItemValue(12016, g_prefs.sound ? g_prefs.soundVol / 5 : 0);
    TBSetItemValue(12017, g_prefs.voice ? g_prefs.voiceVol / 5 : 0);
    TBSetItemValue(12053, g_detailLevel / 5);
}

// Prompt rectangle of the "press a key" box.
// DECOMP: its static init stubs are 0x0040eda0..0x0040ede0.
// FUNCTION: PINBALL 0x0040eda0
// SYMBOL: _$E4
// FUNCTION: PINBALL 0x0040edb0
// SYMBOL: _$E1
// FUNCTION: PINBALL 0x0040edd0
// SYMBOL: _$E3
// FUNCTION: PINBALL 0x0040ede0
// SYMBOL: _$E2
TBRect g_promptRect;

// bindings edited by buttons 12001..12006
int* g_keyPtrs[6] = { &g_keyLeft, &g_keyRight, &g_keyPlunger, &g_keyLeftNudge, &g_keyCenterNudge, &g_keyRightNudge };

PBPrefsData g_prefsSave;                     // 0x00478008 copy restored by Cancel
int g_prefsExit;                             // 0x0047835c
int g_prefsWindowed;                         // 0x00478368
extern int g_ambientSound; // 0x0047c058
extern int g_audioDepth; // 0x0047b758
extern int g_isFullScreen; // 0x0047b768
void __fastcall TBSound_Stop(int id);                   // 0x00441210
int __fastcall TBSound_IsPlaying(int id);               // 0x00441250
void __fastcall TBSound_SetVolume(int id, int vol);     // 0x00441300
void __fastcall PBPlayVoice(int id, int a, int b);      // 0x00427ec0
bool __fastcall CanRunWindowed(int depth);              // 0x004135c0
void __fastcall ApplyPreset(PBPrefs* p, int n);         // 0x004135f0
void __fastcall SaveSettings(bool a);                   // 0x00412ed0
void __fastcall ResetSettings();                                   // 0x00413550
void __fastcall TBSetCursor(int a, int b);              // 0x00437980
void PBStub();                                   // 0x00424ef0

// Handles a click on options item id (see the id list at the top of the file).
// FUNCTION: PINBALL 0x0040f3c0
void __fastcall PrefsCommand(int id)
{
    switch (id) {
    case 12011:
        {
            bool m = g_prefs.music;
            g_prefs.music = false;
            if (!m)
                g_prefs.music = true;
        }
        TBSound_Stop(g_ambientSound);
        TBSetItemCheck(12011, g_prefs.music);
        SetVolumeSliders();
        return;
    case 12012:
        g_prefs.sound = !g_prefs.sound;
        TBSetItemCheck(12012, g_prefs.sound);
        SetVolumeSliders();
        TBPlaySound(0xbc4, 0, 100, false, false, -1);
        return;
    case 12013:
        g_prefs.voice = !g_prefs.voice;
        TBSetItemCheck(12013, g_prefs.voice);
        SetVolumeSliders();
        PBPlayVoice(0x3d, 0, -1);
        return;
    case 12024:                         // music volume -/+
    case 12051:
        g_prefs.musicVol = Clamp(g_prefs.musicVol + (id == 12051 ? 5 : -5), 0, 100);
        TBSound_SetVolume(g_ambientSound, g_prefs.musicVol);
        if (g_prefs.musicVol == 0)
            TBSound_Stop(g_ambientSound);
    case 12015:                         // the slider itself just redraws
        SetVolumeSliders();
        return;
    case 12026:                         // sound volume -/+ (plays a sample at the new volume)
    case 12027:
        g_prefs.soundVol = Clamp(g_prefs.soundVol + (id == 12027 ? 5 : -5), 0, 100);
        if (TBSound_IsPlaying(0xbc4))
            TBSound_Stop(0xbc4);
        TBPlaySound(0xbc4, 0, 100, false, false, -1);
    case 12016:
        SetVolumeSliders();
        return;
    case 12028:                         // voice volume -/+
    case 12029:
        g_prefs.voiceVol = Clamp(g_prefs.voiceVol + (id == 12029 ? 5 : -5), 0, 100);
        PBPlayVoice(0x3d, 0, -1);
    case 12017:
        SetVolumeSliders();
        return;
    case 12050:                         // detail level -/+
    case 12052:
        g_detailLevel = Clamp(g_detailLevel + (id == 12052 ? 5 : -5), 0, 100);
    case 12053:
        SetVolumeSliders();
        return;
    case 12007:
    case 12014:
        g_useJoystick = !g_useJoystick;
        TBSetItemCheck(12014, g_useJoystick);
        TBSetItemValue(12014, g_useJoystick * 2);
        return;
    case 12023:                         // windowed mode
        if (!CanRunWindowed(g_bitDepth)) {
            GenericInterface("Your Desktop will not support 'Windowed' mode, so this setting cannot be changed.",
                             "OK", 0, 0, "VerdanaB18.TBF", 0x27);
            return;
        }
        g_prefsWindowed = 1;
        return;
    case 12008:
    case 12034: {
        TBPlaySound(0xbcb, 0, 100, false, false, -1);
        int t = (GetTableIndex() + 1) % 3;  // cycle easy/medium/hard (custom goes to easy)
        ApplyPreset(&g_prefs, t);
        DrawItemText(GetString(t + 20042), 12034, g_prefsFont, g_prefsBuf, 1, 0);
        UpdateKeyPrefs();
        return;
    }
    case 12019:                         // joystick tab (turns the joystick on)
        g_useJoystick = 1;
    case 12018:                         // keyboard tab
        SetButtonFrame(12018, 0);
        SetButtonFrame(12019, 0);
        SetButtonFrame(id, 1);
        UpdateKeyPrefs();
        return;
    case 12001:
    case 12002:
    case 12003:
    case 12004:
    case 12005:
    case 12006:
        if (GetButtonFrame(12019))
            g_useJoystick = 1;
        SetButtonFrame(12001, 0);
        SetButtonFrame(12002, 0);
        SetButtonFrame(12003, 0);
        SetButtonFrame(12004, 0);
        SetButtonFrame(12005, 0);
        SetButtonFrame(12006, 0);
        SetButtonFrame(id, 1);
        g_keyItem = id;                 // CheckKeyPrompt waits for the new key/button
        return;
    case 12031: {                       // cancel: restore the copy taken on entry
        bool music = ((PBPrefs*)&g_prefsSave)->music;
        *(PBPrefsData*)&g_prefs = g_prefsSave;
        if (!music)
            TBSound_Stop(g_ambientSound);
        g_prefsExit = 12031;
        return;
    }
    case 12030:                         // OK
        SaveSettings(false);
        g_prefsExit = 12030;
        return;
    case 12032:
        if (GenericInterface("Reset all preferences settings to their default state?", "YES", "NO", 0,
                             "VerdanaB18.TBF", 0x27) == 1) {
            TBSetCursor(-5, -1);
            // keep the current display settings across the reset
            // DECOMP: depth/audio are read through the settings block (g_prefs+0x144/+0x148, the same
            // storage as g_bitDepth/g_audioDepth); the separate globals schedule the loads differently.
            int depth = g_prefs.bitDepth;
            int audio = g_prefs.audioDepth;
            int full = g_prefs.fullScreen;
            int fs = g_isFullScreen;
            memset(&g_prefs, 0, sizeof(PBPrefsData));
            ResetSettings();
            g_bitDepth = depth;
            g_audioDepth = audio;
            g_prefs.fullScreen = full != 0;
            g_isFullScreen = fs;
            GetTableIndex();
            PBStub();
            UpdateKeyPrefs();
        }
        return;
    case 12055:                         // save and go to the advanced options
        SaveSettings(false);
        g_prefsExit = 12055;
        return;

    }
}

// Key hook for the prefs screen (installed with SetScreenHook).
// FUNCTION: PINBALL 0x0040f8d0
LRESULT CALLBACK PrefsKeyProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp)
{
    switch (msg) {
    case WM_KEYDOWN:
        g_keyPressed = wp;
        return 0;
    case WM_KEYUP:
        g_keyPressed = 0;
        return 0;
    case 0x2400:
        PrefsCommand(wp);
        return lp;
    }
    return 0;
}

// Waits for Enter, mouse buttons and keys to be released, then shows the "press a key" box
// for binding which (prompt text 6294 + which).
// FUNCTION: PINBALL 0x0040f920
void __fastcall ShowKeyPrompt(int which)
{
    char text[1024];
    do {
        TBPumpMessages(0, 0);
        TBFlushInput();
    } while ((GetAsyncKeyState(VK_RETURN) & 0x8000) || (GetKeyState(VK_RETURN) & 0x8000)
             || (GetAsyncKeyState(VK_RETURN) & 0x8000) || (GetKeyState(VK_RETURN) & 0x8000)
             || g_tbMouseLeft || g_tbMouseRight || g_tbKeyCode);
    strcpy(text, TBGetText(which + 6294));
    strcat(text, "\n\n");
    strcat(text, "(Press ESCAPE to cancel.)");
    g_promptRect = *PBPrompt(g_prefsBuf, 1, 400, 300, text, "VerdanaB24.tbf", 15);
}

// Prefs buttons: +0x58 base frame, +0x64 frame, +0x70 toggle state.
struct PBPrefsBtn {
    char m_00[0x34];
    int dirty;          // +0x34
    char m_38[0x58 - 0x38];
    int base;           // +0x58
    char m_5c[0x64 - 0x5c];
    int state;          // +0x64
    char m_68[0x70 - 0x68];
    int toggle;         // +0x70
};

// Click proc for -/+ value buttons: frame base+1 while pressed, base+2 for mouse button bit 8.
// FUNCTION: PINBALL 0x0040fa60
UINT __fastcall PrefsValueClick(TBItem* item, UINT flags)
{
    PBPrefsBtn* b = (PBPrefsBtn*)item;
    char btn = (char)g_tbMouseLeft;
    UINT on = flags & 1;
    if (on && (btn & 8))
        flags |= 0x300;
    else if ((btn & 6) && on)
        flags |= 0x200;
    int old = b->state;
    if (flags & 1) {
        if (btn & 8)
            b->state = b->base + 2;
        else
            b->state = b->base + 1;
    } else
        b->state = b->base;
    if (old != b->state)
        b->dirty = 1;
    return flags;
}

// Click proc for on/off buttons: flips toggle on a click; frame = base + 2*toggle (+1 pressed).
// FUNCTION: PINBALL 0x0040fab0
UINT __fastcall PrefsSliderClick(TBItem* item, UINT flags)
{
    PBPrefsBtn* b = (PBPrefsBtn*)item;
    int old = b->state;
    if (((char)g_tbMouseLeft & 6) && (flags & 1)) {
        flags |= 0x200;
        b->toggle = b->toggle == 0;
        TBPlaySound(0xbcb, 0, 100, false, false, -1);
    }
    b->state = (b->toggle ? 2 : 0) + b->base;
    if (flags & 1)
        b->state++;
    if (old != b->state)
        b->dirty = 1;
    return flags;
}

// Polled while a binding button is selected: Esc cancels, any other key (keyboard tab) or
// joystick button 1-36 (joystick tab) becomes the new binding. Binding Shift to a flipper turns
// on the shift-key mode (g_useShiftKeys) if KeyboardOk allows it.
// FUNCTION: PINBALL 0x0040fb20
void CheckKeyPrompt()
{
    int n = g_keyItem - 12001;
    if (g_keyPressed == VK_ESCAPE) {
        SetButtonFrame(g_keyItem, 0);
        g_keyItem = 0;
    }
    if (g_keyPressed && GetButtonFrame(12018) && g_keyPressed != VK_ESCAPE) {
        if (g_keyItem == 12001) {
            if (*g_keyPtrs[0] == VK_SHIFT)
                goto shift;
        } else if (g_keyItem == 12002) {
            if (*g_keyPtrs[1] == VK_SHIFT) {
            shift:
                if (g_keyPressed == VK_SHIFT)
                    g_useShiftKeys = KeyboardOk();
                else
                    g_useShiftKeys = false;
            }
        }
        *g_keyPtrs[n] = g_keyPressed;
        SetButtonFrame(g_keyItem, 0);
        g_keyItem = 0;
        g_keyPressed = 0;
    }
    if (GetButtonFrame(12019)) {
        for (int i = 1; i < 37; i++) {
            if (JoyButton(0, i)) {
                g_joyButtons[0][n] = i;
                SetButtonFrame(g_keyItem, 0);
                g_keyItem = 0;
                goto found;
            }
        }
    }
    if (g_keyItem == 0) {
    found:
        g_keyPressed = 0;
        DrawRectText(&g_promptRect, g_emptyStr, g_font24, g_prefsBuf, 12000, 1, 0);
        UpdateKeyPrefs();
    }
}
