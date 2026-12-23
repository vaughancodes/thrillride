#include "pinball/pbint.h"
#include "pinball/pbint_prefsadv.h"

// Advanced options screen ("PrefsAdv.tbi": game rules such as balls, tilt, extra balls, ball
// saves; item texts are in pbintprefs.cpp), and the two start-up intro animations.

static TBInterface* g_advIfc;      // 0x0047836c
TBBuffer* g_advBuf;         // 0x00478370
TBFont* g_advFont1;         // 0x00478374
TBFont* g_advFontHdr;       // 0x00478378
TBFont* g_advFont2;         // 0x0047837c
TBFont* g_advFontBtn;       // 0x00478380
TBFont* g_advFontRate;      // 0x00478384
int g_advResult;            // 0x00478388 0x3e81 OK, 0x3e82 CANCEL, -1 quit
extern const char g_advRestartMsg[];    // 0x0046fee8 (pooled literal)

// DECOMP: stand-in. MSVC 6 (8447) tail-duplicates the EH epilogue into jmp-ending switch cases
// more eagerly in the FIRST function compiled in a translation unit (compiler_rules.md, wave 27 E);
// the original's single shared epilogue needs some function compiled before PrefsAdvScreen in this
// file (in the original most likely an inline/COMDAT function the linker dropped or folded).
void __fastcall PrefsAdv_FirstFunctionStandIn() {}

// Runs the advanced options screen. CANCEL restores the whole prefs block; OK saves it and
// warns that a graphics/sound quality change needs a restart.
// FUNCTION: PINBALL 0x00411390
void __fastcall PrefsAdvScreen()
{
    PrefsBlock saved = *(PrefsBlock*)&g_prefs;
    PBPauseTimers();
    TBSetCursor(-5, -1);
    g_advIfc = new TBInterface;
    TBError(g_advIfc->Load("PrefsAdv.tbi", 0) != 0, true, "D:\\PB\\GAME\\SOURCE\\pbintprefsadv.cpp", 713, 0);
    g_backBuf->SetWindow(0);
    g_advIfc->Show();
    g_advBuf = new TBWinBuffer(800, 600, g_bitDepth, 1);
    ((TBWinBuffer*)g_advBuf)->SetWindow(g_hwnd);
    g_overlayBuf = g_advBuf;
    g_advIfc->SetPos((800 - g_advIfc->m_width) / 2, (600 - g_advIfc->m_height) / 4);
    g_advIfc->SetBuffer(g_advBuf);
    TBSetCurrentBuffer(g_advBuf);
    g_advBuf->SetPalette(g_shellPal);
    g_advBuf->V10(0);
    g_advBuf->SetFlags(0x10);
    DrawWallpaper(g_advIfc);
    SetFocus(g_hwnd);
    g_advFont1 = TBLoadFont("VerdanaB18.TBF");
    g_advFontHdr = TBLoadFont("VerdanaB44.TBF");
    g_advFont2 = TBLoadFont("VerdanaB18.TBF");
    g_advFontBtn = TBLoadFont("VerdanaB24.TBF");
    g_advFontRate = TBLoadFont("VerdanaB24.TBF");
    TBFlushInput();
    TBHotspotDispatch(0);
    TBHotspotRedraw(0, 0);
    CreateButton(0x3ea5, "ADVANCED PREFS.", g_advFontHdr, 16000, 0);
    CreateButton(0x3e81, "OK", g_advFontBtn, 16000, 0);
    CreateButton(0x3e82, "CANCEL", g_advFontBtn, 16000, 0);
    CreateButton(0x3ea3, "Current Difficulty Rating:", g_advFont2, 16000, 0);
    TBSetItemFlags(0xc, 0x3e9b, 0);
    InitPrefsItems();
    g_advResult = 0;
    int oldProc;
    TBRect r;
    TBGetItemRect(0x3ea4, &r);
    g_prefsChanged = true;
    bool shown = false;
    oldProc = SetScreenHook((int)PrefsAdvProc);
    TBSetCursor(0, -1);
    while (!g_advResult && TBEndDialog(-0x22, 1)) {
        if (g_exitCode == 1) {
            g_advResult = -1;
            break;
        }
        if (g_prefsChanged) {           // redraw "Current Difficulty Rating" (easy/medium/hard/custom)
            const char* s = GetString(GetTableIndex() + 0x4e4a);
            DrawRectText(&r, g_emptyStr, g_advFontRate, g_advBuf, 16000, 1, 0);
            CreateButton(0x3ea4, s, g_advFontRate, 16000, 0);
            g_prefsChanged = false;
        }
        TBFlushInput();
        HandleDialogKeys();
        TBHotspotDispatch(0);
        TBHotspotRedraw(0, 0);
        if (!shown) {
            shown = true;
            SetFadeImage(2, (TBResource*)g_advBuf);
            PBFadeScreen(g_advBuf, false, 0.0f);
        }
        g_advBuf->V48(1);
        PBReadControls(false);
        PBInit_UpdateSound();
        if (g_fullScreen)
            UpdateMenuBar();
        TBSetCursor(-1, -1);
        TBSetCursor(0, 0);
    }
    g_backBuf->SetWindow(g_hwnd);
    SetFadeImage(1, (TBResource*)g_advBuf);
    SetScreenHook(oldProc);
    g_overlayBuf = 0;
    { TBInterface* n = 0; delete n; }   // DECOMP: no-code stand-in for the original's EH state 3 (NULL action, parent r's state 2)
    delete g_advIfc;
    if (g_advBuf)
        delete g_advBuf;
    g_advFont1->Release();
    g_advFontHdr->Release();
    g_advFont2->Release();
    g_advFontBtn->Release();
    g_advFontRate->Release();
    g_advIfc = 0;
    g_advBuf = 0;
    TBSetCursor(0, -1);
    switch (g_advResult) {
    case 0x3e82:
        *(PrefsBlock*)&g_prefs = saved;
        break;
    case 0x3e81:
        GetTableIndex();
        SaveSettings(false);
        // saved.d[0x150/4], [0x154/4] = g_curBitDepth, g_curAudioDepth on entry
        if (g_curBitDepth != (int)saved.d[0x150 / 4] || g_curAudioDepth != (int)saved.d[0x154 / 4])
            GenericInterface(g_advRestartMsg, "OK", 0, 0, "VerdanaB18.TBF", 0x27);
        break;
    case -1:
        PBQuit();
        break;
    }
}

bool g_introRunning;        // 0x00478394
void __fastcall IntroAnim2();

// First intro animation (introsa.tba, with sound 0xed8), then IntroAnim2. A mouse button or key
// skips the current one.
// FUNCTION: PINBALL 0x004118d0
void __fastcall IntroAnim1()
{
    TBPauseInput();
    PBWaitForSounds();
    TBWinBuffer* buf = new TBWinBuffer(800, 600, g_bitDepth, 1);
    buf->SetWindow(g_hwnd);
    buf->Clear(0);
    TBSetCurrentBuffer(buf);
    TBPalette* pal = new TBPalette("introsa.pal", false);
    buf->SetPalette(pal);
    buf->V10(0);
    buf->SetFlags(0x10);
    g_overlayBuf = buf;
    TBAnimSeq* anim = (TBAnimSeq*)TBLoadAnim("introsa.tba", 0);
    anim->Load(0x1e61);
    int frames = anim->NumFrames(1);
    buf->Clear(TBMapColor(buf, 0x1000000));
    SetFadeImage(1, (TBResource*)buf);
    anim->Draw(0, 0, 0, 0);
    SetFadeImage(2, (TBResource*)buf);
    PBFadeScreen(buf, false, 0.0f);
    TBPlaySound(0xed8, 0, 100, false, false, -1);
    bool skip = false;
    float t = 0.0f;
    g_introRunning = true;
    int last = -1;
    while (TBEndDialog(-0x22, 1)) {
        if (g_tbMouseLeft || g_tbKeyCode)
            skip = true;
        if (!g_introRunning || skip)
            break;
        TBFlushInput();
        TBHotspotDispatch(0);
        int frame = (int)t;
        if (frame < frames && frame != last)
            anim->Draw(frame, 0, 0, 0);
        t += 0.5f;                      // each frame is held for two loop passes
        last = frame;
        if (frame > frames + 10)        // hold the last frame a little before fading out
            break;
        TBHotspotRedraw(0, 0);
        buf->V48(1);
    }
    TBSound_Stop(0xed8);
    SetFadeImage(1, (TBResource*)buf);
    buf->Clear(0);
    SetFadeImage(2, (TBResource*)buf);
    PBFadeScreen(buf, false, 0.0f);
    anim->Unload(0x1e61);
    anim->Release();
    if (buf)
        delete buf;
    if (pal)
        delete pal;
    g_overlayBuf = 0;
    IntroAnim2();
    PBWaitForSounds();
    TBPauseInput();
    g_introRunning = false;
}

// Second intro animation (tp_anm.tba) with sound effects cued on specific frames, followed by
// the "intro" movie.
// FUNCTION: PINBALL 0x00411b90
void __fastcall IntroAnim2()
{
    TBPauseInput();
    PBWaitForSounds();
    TBBuffer* buf = new TBWinBuffer(800, 600, g_bitDepth, 1);
    ((TBWinBuffer*)buf)->SetWindow(g_hwnd);
    buf->Clear(0);
    TBSetCurrentBuffer(buf);
    TBPalette* pal = new TBPalette("tp_anm.pal", false);
    buf->SetPalette(pal);
    buf->V10(0);
    buf->SetFlags(0x10);
    g_overlayBuf = buf;
    TBAnimSeq* anim = (TBAnimSeq*)TBLoadAnim("tp_anm.tba", 0);
    anim->Load(0x1e61);
    int frames = anim->NumFrames(1);
    TBSound_Load(0xeec);
    TBSound_Load(0xeef);
    TBSound_Load(0xef0);
    TBSound_Load(0xef1);
    TBSound_Load(0xef2);
    TBSound_Load(0xef3);
    buf->Clear(TBMapColor(buf, 0x1000000));
    SetFadeImage(1, (TBResource*)buf);
    anim->Draw(0, 0, 0, 0);
    SetFadeImage(2, (TBResource*)buf);
    PBFadeScreen(buf, false, 0.0f);
    bool skip = false;
    float t = 0.0f;
    int last = -1;
    g_introRunning = true;
    while (TBEndDialog(-0x22, 1)) {
        if (g_tbMouseLeft || g_tbKeyCode)
            skip = true;
        if (!g_introRunning || skip)
            break;
        TBFlushInput();
        TBHotspotDispatch(0);
        int frame = (int)t;
        if (frame < frames && frame != last)
            anim->Draw(frame, 0, 0, 0);
        if (frame > frames + 25)
            break;
        if (frame != last) {
            switch (frame) {
            case 1: case 2: case 6: case 7: case 10: case 12: case 15: case 18:
                TBPlaySound(0xef3, 0, 100, false, false, -1);
                break;
            case 3: case 9: case 11: case 14:
                TBPlaySound(0xef0, 0, 100, false, false, -1);
                break;
            case 5: case 8: case 13:
                TBPlaySound(0xeef, 0, 100, false, false, -1);
                break;
            case 4: case 16: case 17: case 19:
                TBPlaySound(0xef1, 0, 100, false, false, -1);
                break;
            case 21:
                TBPlaySound(0xeec, 0, 100, false, false, -1);
                break;
            }
        }
        t += 0.5;
        last = frame;
        TBHotspotRedraw(0, 0);
        buf->V48(1);
    }
    TBSound_Unload(0xeec);
    TBSound_Unload(0xeef);
    TBSound_Unload(0xef0);
    TBSound_Unload(0xef1);
    TBSound_Unload(0xef2);
    TBSound_Unload(0xef3);
    SetFadeImage(1, (TBResource*)buf);
    buf->Clear(0);
    SetFadeImage(2, (TBResource*)buf);
    PBFadeScreen(buf, false, 0.0f);
    anim->Unload(0x1e61);
    anim->Release();
    if (buf)
        delete buf;
    if (pal)
        delete pal;
    g_overlayBuf = 0;
    PBPlayMovie("intro");
    PBWaitForSounds();
    TBPauseInput();
    g_introRunning = false;
}
