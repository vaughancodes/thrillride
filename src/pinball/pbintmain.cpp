#include "pinball/pbint.h"
#include "pinball/pbint_screens.h"
#include <string.h>
#include <mmsystem.h>

// Main menu ("MainMenu.TBI"): four hotspot buttons with hover animations (interface anim
// sequences 7-10), a ping-pong banner animation, and a dot-matrix marquee of greetings, high
// scores and random lines from MARQUEE.TBT. Also the shared player-count button helper.
// Button ids: 0x2711 play, 0x2712 options, 0x2713 high scores, 0x2714 vault, 0x2716 exit.

bool ConfirmExit();             // 0x00413d30
int g_mainChoice;               // 0x00477fcc id of the chosen button, -1 = quit
int __stdcall MainMenuProc(HWND hwnd, int msg, int id, int p4);

extern TBBuffer* g_mainBuffer;  // 0x00477fb8
TBInterface* g_mainIfc;         // 0x00477fb4
TBFont* g_mainFont32;           // 0x00477fc0
TBFont* g_mainFont24;           // 0x00477fc4
TBFont* g_mainFont18;           // 0x00477fc8
int g_mainHover;                // 0x00477f9c last button hovered (for the hover sound)
int g_mainAnim[4];              // 0x00477fa4 hover anim frame per button, -1 = idle
bool g_inMainMenu;              // 0x00477fd0
bool g_mainMenuShown;                  // 0x00477fd1
bool g_firstMainMenu = true;    // 0x0046db2c

// Runs the main menu. Returns 0 quit, 1 play, 2 options, 3 high scores, 4 vault.
// FUNCTION: PINBALL 0x0040d4f0
int __fastcall MainMenu()
{
    int nframes;
    int frame = 0;
    nframes = 0;
    int dir = 1;
    TBRect r;
    if (!g_tbHwnd)
        return 0;
    g_inMainMenu = true;
    PBPauseTimers();
    InitShell();
    TBSetCursor(-5, -1);
    g_mainIfc = new TBInterface;
    if (!g_mainIfc->Load("MainMenu.TBI", 0))
        TBError(false, true, "D:\\PB\\GAME\\SOURCE\\pbintmain.cpp", 367, 0);
    g_backBuf->SetWindow(0);
    g_mainIfc->Show();
    g_mainIfc->SetPos((800 - g_mainIfc->m_width) / 2, (600 - g_mainIfc->m_height) / 4);
    TBGetItemRect(10000, &r);           // banner position = background item 10000
    g_mainBuffer = new TBWinBuffer(800, 600, g_bitDepth, 1);
    ((TBWinBuffer*)g_mainBuffer)->SetWindow(g_hwnd);
    g_overlayBuf = g_mainBuffer;
    g_mainIfc->SetBuffer(g_mainBuffer);
    TBSetCurrentBuffer(g_mainBuffer);
    g_mainBuffer->SetPalette(g_shellPal);
    g_mainBuffer->V10(0);
    g_mainBuffer->SetFlags(0x10);
    DrawWallpaper(g_mainIfc);
    g_mainFont32 = TBLoadFont("VerdanaB32.TBF");
    g_mainFont24 = TBLoadFont("VerdanaB24.TBF");
    g_mainFont18 = TBLoadFont("VerdanaB18.TBF");
    CreateButton(0x2716, "EXIT", g_mainFont24, 10000, 0);
    CreateButton(0x2717, "WELCOME TO", g_font24, 10000, 0);
    CreateButton(0x2718, "ENJOY YOUR STAY", g_font20, 10000, 0);
    BuildMainMarquee();
    if (g_firstMainMenu) {              // first time: fade in from black
        g_firstMainMenu = false;
        g_mainBuffer->Clear(TBMapColor(g_mainBuffer, 0x1000000));
        SetFadeImage(1, (TBResource*)g_mainBuffer);
    }
    TBAnimRes* banner = TBLoadAnim("bannerXX.tba", 0);
    if (banner)
        nframes = banner->NumFrames(-1);
    SetFocus(g_hwnd);
    TBFlushInput();
    TBHotspotDispatch(0);
    TBHotspotRedraw(0, 0);
    TBAnimRes* a = (TBAnimRes*)g_mainIfc->m_10;
    // rest frames of the four button anims, and the first frame of the start-game anim (seq 6)
    a->Draw(a->FindSequence(7), 0, 0, 0);
    a->Draw(a->FindSequence(8), 0, 0, 0);
    a->Draw(a->FindSequence(9), 0, 0, 0);
    a->Draw(a->FindSequence(10), 0, 0, 0);
    a->Draw(a->FindSequence(6) + 1, 0, 0, 0);
    int oldProc = SetScreenHook((int)MainMenuProc);
    g_demoTime = 0;
    g_mainChoice = 0;
    bool shown = false;
    TBPoint last = g_mouse;
    while (!g_mainChoice) {
        if (!TBEndDialog(-0x22, 1))
            break;
        if (g_exitCode == 1) {
            g_mainChoice = -1;
            break;
        }
        // exit codes left by the last game: 3 = go straight back into a game, 6 = load a saved game
        if (g_exitCode == 3) {
            g_mainChoice = 0x2711;
            g_exitCode = 0;
        } else if (g_exitCode == 6) {
            if (PBLoadGame())
                g_mainChoice = 0x2711;
            else
                g_exitCode = 0;
        }
        // left alone for 55s without the mouse moving: start a game with g_demoMode set (the
        // generic message boxes auto-close in that mode)
        if (g_demoTime && last.x == g_mouse.x && last.y == g_mouse.y) {
            if (g_demoTime < timeGetTime() && !g_noAttract) {
                g_demoMode = true;
                g_mainChoice = 0x2711;
                break;
            }
        } else {
            g_demoTime = timeGetTime() + 55000;
            last.x = g_mouse.x;
            last.y = g_mouse.y;
        }
        if (banner) {                   // ping-pong through the banner frames
            banner->Draw(frame, r.x, r.y, 0);
            frame += dir;
            if (frame >= nframes) {
                frame = nframes - 1;
                dir = -dir;
            }
            if (frame < 0) {
                frame = 0;
                dir = -dir;
            }
        }
        if (!shown)
            g_mainHover = g_mainAnim[0] = g_mainAnim[1] = g_mainAnim[2] = g_mainAnim[3] = -1;
        TBAnimRes* anim = (TBAnimRes*)g_mainIfc->m_10;
        for (int i = 0; i < 4; i++) {
            int seq = i + 7;
            int first = anim->FindSequence(seq);
            int n = anim->NumFrames(seq);
            if (g_mainAnim[i] >= 0) {
                if (++g_mainAnim[i] >= n) {
                    g_mainAnim[i] = -1;
                    anim->Draw(first, 0, 0, 0);
                } else {
                    anim->Draw(g_mainAnim[i] + first, 0, 0, 0);
                }
            } else {
                // start the hover anim when the mouse enters the button
                TBItem* it = TBFindItem(i + 0x2711, 0);
                if (g_mouse.x > it->rect.x && g_mouse.y > it->rect.y
                    && g_mouse.x < it->rect.x + it->rect.w && g_mouse.y < it->rect.y + it->rect.h) {
                    anim->Draw(first, 0, 0, 0);
                    g_mainAnim[i] = 0;
                    if (i != g_mainHover)
                        TBPlaySound(0xbca, 0, 100, false, false, -1);
                    g_mainHover = i;
                }
            }
        }
        TBFlushInput();
        HandleDialogKeys();
        TBHotspotDispatch(0);
        TBHotspotRedraw(0, 0);
        UpdateMainMarquee();
        if (!shown) {
            shown = true;
            SetFadeImage(2, (TBResource*)g_mainBuffer);
            PBFadeScreen(g_mainBuffer, false, 0.0f);
        }
        g_mainBuffer->V48(1);
        PBReadControls(false);
        PBInit_UpdateSound();
        g_mainMenuShown = true;
        if (!PBCheckCD("THRILLRIDE", true))     // game CD missing: exit
            g_mainChoice = 0x2716;
        if (g_fullScreen)
            UpdateMenuBar();
        TBSetCursor(-1, -1);
        TBSetCursor(0, 0);
    }
    g_demoTime = 0;
    if (g_mainChoice == 0x2711) {       // play the start-game anim (seq 6) once
        TBAnimRes* anim = (TBAnimRes*)g_mainIfc->m_10;
        float t = 0;
        int lastf = -1;
        int first = anim->FindSequence(6) + 1;
        int n = anim->NumFrames(6) - 1;
        while (TBEndDialog(-0x22, 1)) {
            TBFlushInput();
            UpdateMainMarquee();
            int f = (int)t;
            if (f < n && f != lastf)
                anim->Draw((int)(first + t), 0, 0, 0);
            t += 1.0f;
            lastf = f;
            if (f > n + 1)
                break;
            g_mainBuffer->V48(1);
            PBInit_UpdateSound();
            TBSetCursor(-1, -1);
            TBSetCursor(0, 0);
        }
    }
    g_backBuf->SetWindow(g_hwnd);
    g_overlayBuf = 0;
    SetFadeImage(1, (TBResource*)g_mainBuffer);
    if (g_mainChoice == 0x2716) {       // exit: fade to black
        g_mainBuffer->Clear(TBMapColor(g_mainBuffer, 0x1000000));
        SetFadeImage(2, (TBResource*)g_mainBuffer);
        PBFadeScreen(g_mainBuffer, false, 0.0f);
        g_mainChoice = -1;
    }
    g_mainFont32->Release();
    g_mainFont24->Release();
    g_mainFont18->Release();
    g_mainFont32 = g_mainFont24 = g_mainFont18 = 0;
    if (banner)
        banner->Release();
    delete g_mainIfc;
    if (g_mainBuffer)
        delete g_mainBuffer;
    g_mainBuffer = 0;
    g_mainIfc = 0;
    SetMainMarquee(0, 0);
    SetScreenHook(oldProc);
    TBSetCursor(0, -1);
    SetFocus(g_tbHwnd);
    g_inMainMenu = false;
    PBPauseTimers();
    switch (g_mainChoice) {
    case -1:
        return 0;
    case 0x2711:
        return 1;
    case 0x2712:
        return 2;
    case 0x2713:
        return 3;
    case 0x2714:
        return 4;
    }
    return 0;
}

// Item proc for the main menu buttons; Exit asks for confirmation first.
// FUNCTION: PINBALL 0x0040de10
int __stdcall MainMenuProc(HWND hwnd, int msg, int id, int p4)
{
    TBRect r;
    if (msg == WM_KEYDOWN) {
    } else if (msg == 0x2400) {
        switch (id) {
        case 0x2713:
            SetFocus(hwnd);
            g_mainChoice = id;
            TBPlaySound(0xbcb, 0, 100, false, false, -1);
            break;
        case 0x2712:
            SetFocus(hwnd);
        case 0x2711:
        case 0x2714:
            g_mainChoice = id;
            TBPlaySound(0xbcb, 0, 100, false, false, -1);
            break;
        case 0x2716:
            TBPlaySound(0xbcb, 0, 100, false, false, -1);
            if (ConfirmExit())
                g_mainChoice = id;
            break;
        }
        return 1;
    }
    return 0;
}

TBBuffer* g_mainMarqueeBuf;     // 0x00477fbc
int g_mainMarqueePos;           // 0x00477fa0

// Same as SetMarquee but for the main menu strip (22 pixels high, starts 250 dots off the left).
// FUNCTION: PINBALL 0x0040df50
void __fastcall SetMainMarquee(const char* text, const char* font)
{
    if (g_mainMarqueeBuf)
        delete g_mainMarqueeBuf;
    g_mainMarqueeBuf = 0;
    if (text) {
        TBFont* f = TBLoadFont(font);
        int w = f->TextWidth(text, -1, 1);
        if (w < 500)
            w = 500;
        g_mainMarqueeBuf = new TBBuffer(w, 22, 8, 1);
        g_mainMarqueeBuf->Clear(0);
        g_mainMarqueeBuf->SetColor(1);
        f->DrawText(g_mainMarqueeBuf, text, 0, 2, -1);
        f->Release();
        g_mainMarqueePos = -250;
    }
}

bool g_playerButtonsDirty;                  // 0x0046db80
int g_menuNumPlayers;           // 0x00477fec 1-4 players picked on the main menu
TBItemBg* g_playerImg;          // 0x00477fd4

TBBuffer* g_mainBuffer;         // 0x00477fb8 (declared above)
extern char g_loginName[];      // 0x0047b671
char* g_mainMarqueeSep = "                     ";  // 0x0046db28

// Builds ~2750 characters of marquee text: the login name, one of ten greetings (12001..12010),
// then random entries: either a high score record with one of its three captions (12012 + 3n)
// or a random filler line from 12034 on. Rebuilt each time the text has scrolled past.
// FUNCTION: PINBALL 0x0040e040
void __fastcall BuildMainMarquee()
{
    char* buf = new char[3000];
    memset(buf, 0, 3000);
    TBLoadText(12000, "MARQUEE.TBT", 0);
    int last = -1;
    char* s = TBGetText(g_random.Rand(10) + 12001);
    if (strlen(g_loginName)) {
        strcat(buf, g_loginName);
        strcat(buf, g_mainMarqueeSep);
    }
    strcat(buf, s);
    strcat(buf, g_mainMarqueeSep);
    while (strlen(buf) < 0xab8) {
        int r = g_random.Rand(15);
        while (r == last)
            r = g_random.Rand(15);
        last = r;
        int n = g_random.Rand(18);
        if (n >= 0 && n <= 6) {         // 7 in 18: a score line (GetScoreLine index)
            if (GetScoreLine(0, 0, n)) {
                s = TBGetText(g_random.Rand(3) + n * 3 + 0x2eec);
                strcat(buf, s);
                GetScoreLine(buf, 0, n);
                strcat(buf, g_mainMarqueeSep);
            }
        } else {
            s = TBGetText(g_random.Rand(TBTextCount(12000) - 0x22) + 0x2f02);
            strcat(buf, s);
            strcat(buf, g_mainMarqueeSep);
        }
    }
    TBFreeText(12000);
    SetMainMarquee(buf, "DotMatrix.tbf");
    delete buf;
}

// Main menu version of UpdateScoreMarquee: 0x194 dots at (0x17e,0x5c), rebuilds the text at the end.
// FUNCTION: PINBALL 0x0040e2b0
void __fastcall UpdateMainMarquee()
{
    if (g_mainMarqueeBuf) {
        int w = g_mainMarqueeBuf->m_width;
        int h = g_mainMarqueeBuf->m_height;
        int h2 = h * 2;
        TBRect old;
        TBRect clip(0x17e, 0x5c, 0x194, h2);
        g_mainBuffer->GetClipRect(&old);
        g_mainBuffer->SetClipRect(&clip);
        g_mainBuffer->Clear(TBMapColor(g_mainBuffer, 0x1000000));
        g_mainBuffer->PresentXY(0x17e, 0x5c, 0x194, h2, 1);
        TBSetColorRGB(g_mainBuffer, 0x118c661);
        int x, y, i, j;
        for (i = 0, y = 0x5c; i < h; i++, y += 2)
            for (j = 0, x = 0x17e; j < 0x194; j++, x += 2)
                g_mainBuffer->Plot(TBPoint(x, y));
        int row = 0;
        TBSetColorRGB(g_mainBuffer, 0x103e022);
        g_mainMarqueePos += 2;
        if (g_mainMarqueePos > w)
            BuildMainMarquee();
        for (int py = 0x5c; row < h; row++, py += 2) {
            for (int px = 0x17e, col = 0; col < 0x194; col++, px += 2) {
                int sx = g_mainMarqueePos + col;
                if (sx >= 0 && sx < w && g_mainMarqueeBuf->GetPixel(sx, row))
                    g_mainBuffer->Plot(TBPoint(px, py));
            }
        }//@@B
        g_mainBuffer->SetClipRect(&old);
    }
}

extern int g_tableLoadMode;      // 0x0047bb6c (-1 none, 1 saved game, 2 new)
extern int g_tableStartParam;            // 0x0047bb70
extern int g_ngResult;          // 0x00477ff0 0x2af9 PLAY, 0x2afa CANCEL, -1 quit
void __fastcall PBInit_StopMusic();     // 0x00427e50
void UpdatePlayerButtons();             // 0x0040e630

// Item hook of the new game / player sign-in screen (installed with SetScreenHook by NewGame).
// Enter/Escape (WM_COMMAND IDOK/IDCANCEL) become PLAY/CANCEL item notifications; PLAY starts a
// new table load, CANCEL stops the music and leaves attract mode; the 1-4 player buttons are
// radio buttons that set the player count; the name boxes click when activated (p4 bit 2).
// DECOMP: the item cases `break` to ONE `return p4` (the compiler still copies the tail into
// each case); per-case `return p4` makes MSVC push ebx/esi at entry instead of in the 0x2400 case.
// FUNCTION: PINBALL 0x0040e490
int __stdcall NewGameKeyProc(HWND hwnd, int msg, int id, int p4)
{
    switch (msg) {
    case 0x2400:
        switch (id) {
        case 0x2b0b:    // player name boxes
        case 0x2b0c:
        case 0x2b0d:
        case 0x2b0e:
            if (p4 & 4)
                TBPlaySound(0xbcb, 0, 100, false, false, -1);
            break;
        case 0x2afc:    // 1..4 players
        case 0x2afd:
        case 0x2afe:
        case 0x2aff:
            TBSetItemOn(0x2afc, 0);
            TBSetItemOn(0x2afd, 0);
            TBSetItemOn(0x2afe, 0);
            TBSetItemOn(0x2aff, 0);
            TBSetItemOn(id, 1);
            g_menuNumPlayers = id - 0x2afb;
            UpdatePlayerButtons();
            TBPlaySound(0xbcb, 0, 100, false, false, -1);
            break;
        case 0x2afa:    // CANCEL
            g_demoMode = false;
            g_demoTime = 0;
            PBInit_StopMusic();
            g_ngResult = 0x2afa;
            g_tableLoadMode = -1;
            break;
        case 0x2af9:    // PLAY
            g_tableLoadMode = 2;
            g_tableStartParam = 0;
            g_ngResult = 0x2af9;
            break;
        }
        return p4;
    case WM_COMMAND:
        if ((short)id == IDOK) {
            SendMessageA(hwnd, 0x2400, 0x2af9, 0);
            return 0;
        }
        if ((short)id == IDCANCEL)
            SendMessageA(hwnd, 0x2400, 0x2afa, 0);
        break;
    }
    return 0;
}

// Syncs the 1-4 player buttons (0x2afc..0x2aff) with g_menuNumPlayers, draws a player image frame
// per player and turns off (flags 0xc) the name boxes 0x2b0c..0x2b0e of absent players.
// FUNCTION: PINBALL 0x0040e630
void UpdatePlayerButtons()
{
    g_playerButtonsDirty = true;
    TBSetItemOn(0x2afc, g_menuNumPlayers == 1);
    TBSetItemOn(0x2afd, g_menuNumPlayers == 2);
    TBSetItemOn(0x2afe, g_menuNumPlayers == 3);
    TBSetItemOn(0x2aff, g_menuNumPlayers == 4);
    for (int i = 0; i < g_menuNumPlayers; i++)
        g_playerImg->image->Draw(i + 1, 0, 0, 0);
    int id;
    for (id = 0x2af9; id <= 0x2b0e; id++)
        TBSetItemDirty(1, id, 0);
    for (id = 0x2b0b; id <= 0x2b0e; id++)
        TBClearItemFlags(0xc, id, 0);
    switch (g_menuNumPlayers) {             // falls through on purpose
    case 1:
        TBSetItemFlags(0xc, 0x2b0c, 0);
    case 2:
        TBSetItemFlags(0xc, 0x2b0d, 0);
    case 3:
        TBSetItemFlags(0xc, 0x2b0e, 0);
    }
}
