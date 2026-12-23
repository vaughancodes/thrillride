#include "pinball/pbint.h"
#include "pinball/pbint_screens.h"
#include <string.h>

// High score screens: local scores (BestScores.TBI) and world/net scores (inetscores.TBI).
// Both run their own message loop on an 800x600 overlay buffer with the animated banner and the
// dot-matrix marquee; the category buttons switch between the easy/medium/hard/custom lists.

int g_hsCat;            // 0x00477f30 list shown: 0-3 = easy/medium/hard/custom
TBFont* g_hsFont1;      // 0x00477f4c
TBFont* g_hsFont2;      // 0x00477f50
TBFont* g_hsFont3;      // 0x00477f54
static TBInterface* g_hsIfc;   // 0x00477f34
TBFont* g_hsFontBtn;    // 0x00477f3c
TBFont* g_hsFontHdr;    // 0x00477f40
TBFont* g_hsFontCol;    // 0x00477f44
TBFont* g_hsFontCol2;   // 0x00477f48
TBFont* g_hsFontCat;    // 0x00477f58
int g_hsResult;         // 0x00477f5c button id that closed the screen, -1 = quit
void __fastcall DrawHighScores();
void __fastcall UpdateScoreMarquee();
int __stdcall HighScoreProc(HWND hwnd, int msg, int id, int p4);   // 0x0040bee0
int __stdcall NetScoreProc(HWND hwnd, int msg, int id, int p4);    // 0x0040c790
struct PBWonTable;
bool __fastcall PBInet_Connect(PBWonTable* in, PBWonTable* out);    // 0x00429d10
bool __fastcall PBLaunchBrowser(const char* url);                   // 0x0042e340
void __fastcall DrawNetScores();

// Local high score screen. Returns 1 to switch to the world scores screen, 0 to leave.
// FUNCTION: PINBALL 0x0040b590
int __fastcall HighScoreScreen()
{
    PBPauseTimers();
    TBSetCursor(-5, -1);
    LoadHighScores();
    g_hsIfc = new TBInterface;
    if (!g_hsIfc->Load("BestScores.TBI", 0))
        TBError(false, true, "D:\\PB\\GAME\\SOURCE\\pbinthigh.cpp", 810, 0);
    g_backBuf->SetWindow(0);
    g_hsIfc->Show();
    // centred horizontally, a quarter of the spare height from the top
    g_hsIfc->SetPos((800 - g_hsIfc->m_width) / 2, (600 - g_hsIfc->m_height) / 4);
    g_hsBuffer = new TBWinBuffer(800, 600, g_bitDepth, 1);
    g_overlayBuf = g_hsBuffer;
    g_hsIfc->SetBuffer(g_hsBuffer);
    TBSetCurrentBuffer(g_backBuf);
    TBSetCurrentBuffer(g_hsBuffer);
    g_hsBuffer->SetPalette(g_shellPal);
    g_hsBuffer->V10(0);
    g_hsBuffer->SetFlags(0x10);
    ((TBWinBuffer*)g_hsBuffer)->SetWindow(g_hwnd);
    DrawWallpaper(g_hsIfc);
    TBFlushInput();
    TBHotspotDispatch(0);
    TBHotspotRedraw(0, 0);
    TBAnimRes* banner = TBLoadAnim("banner02.tba", 0);
    TBRect r;
    UINT frame = 0;
    if (banner) {
        TBGetItemRect(17000, &r);   // 17000 = screen background item
        banner->Draw(0, r.x, r.y, 0);
    }
    BuildMarquee(0);
    SetFocus(g_hwnd);
    CreateButton(0x4269, "OK", g_hsFontBtn, 17000, 0);
    CreateButton(0x426a, "RESET", g_hsFontBtn, 0, 0);
    CreateButton(0x428d, "WORLD SCORES", g_hsFontBtn, 0, 0);
    CreateButton(0x428e, "EASY", g_hsFontCat, 0, 0);
    CreateButton(0x428f, "MEDIUM", g_hsFontCat, 0, 0);
    CreateButton(0x4290, "HARD", g_hsFontCat, 0, 0);
    CreateButton(0x4291, "CUSTOM", g_hsFontCat, 0, 0);
    // column headers: 0x426b.. for the champion row, 0x4273.. for ranks 2-5
    CreateButton(0x426b, "LOCAL CHAMPION", g_hsFontHdr, 0, 0);
    CreateButton(0x426d, "SCORE", g_hsFontCol, 0, 0);
    CreateButton(0x426f, "BALLS", g_hsFontCol, 0, 0);
    CreateButton(0x4270, "LIGHTS OUT", g_hsFontCol2, 0, 0);
    CreateButton(0x4297, "RANK", g_hsFontCol, 0, 0);
    CreateButton(0x4273, "NAME", g_hsFontCol2, 0, 0);
    CreateButton(0x4274, "SCORE", g_hsFontCol2, 0, 0);
    CreateButton(0x4275, "BALLS", g_hsFontCol2, 0, 0);
    CreateButton(0x4276, "LIGHTS OUT", g_hsFontCol2, 0, 0);
    CreateButton(0x4292, "RANK", g_hsFontCol2, 0, 0);
    g_hsCat = GetTableIndex();
    DrawHighScores();
    g_hsResult = 0;
    bool shown = false;
    int oldProc = SetScreenHook((int)HighScoreProc);
    TBSetCursor(0, -1);
    // screen loop: runs until a button proc sets g_hsResult
    while (!g_hsResult && TBEndDialog(-0x22, 1)) {
        if (g_exitCode == 1) {
            g_hsResult = -1;
            break;
        }
        TBFlushInput();
        HandleDialogKeys();
        TBHotspotDispatch(0);
        TBHotspotRedraw(0, 0);
        UpdateScoreMarquee();
        if (!shown) {               // fade in after the first frame is drawn
            shown = true;
            SetFadeImage(2, (TBResource*)g_hsBuffer);
            PBFadeScreen(g_hsBuffer, false, 0.0f);
        }
        g_hsBuffer->V48(1);
        PBReadControls(false);
        if (banner) {
            frame++;
            if (frame == (UINT)banner->NumFrames(-1))
                frame = 0;
            banner->Draw(frame, r.x, r.y, 0);
        }
        PBInit_UpdateSound();
        if (g_fullScreen)
            UpdateMenuBar();
        TBSetCursor(-1, -1);
        TBSetCursor(0, 0);
    }
    SetScreenHook(oldProc);
    g_backBuf->SetWindow(g_hwnd);
    g_overlayBuf = 0;
    SetFadeImage(1, (TBResource*)g_hsBuffer);
    delete g_hsIfc;
    g_hsIfc = 0;
    if (g_hsBuffer)
        delete g_hsBuffer;
    g_hsBuffer = 0;
    if (banner)
        banner->Release();
    SetMarquee(0, 0);
    TBSetCursor(0, -1);
    if (g_hsResult == -1)
        PBQuit();
    else if (g_hsResult == 0x428d)  // WORLD SCORES
        return 1;
    return 0;
}


// Draws the marquee strip as a dot-matrix display: each source pixel becomes one dot on a 2px
// grid in the 0x13a-dot window at (0x1c9,0x1b); unlit dots in dark grey, lit ones in green.
// Scrolls 2 source pixels per call; after the end it restarts at -188 (blank lead-in).
// FUNCTION: PINBALL 0x0040bb10
void __fastcall UpdateScoreMarquee()
{
    if (g_marqueeBuf) {
        int w = g_marqueeBuf->m_width;
        int h = g_marqueeBuf->m_height;
        int h2 = h * 2;
        TBRect old;
        TBRect clip(0x1c9, 0x1b, 0x13a, h2);
        g_hsBuffer->GetClipRect(&old);
        g_hsBuffer->SetClipRect(&clip);
        g_hsBuffer->Clear(TBMapColor(g_hsBuffer, 0x1000000));
        g_hsBuffer->PresentXY(0x1c9, 0x1b, 0x13a, h2, 1);
        TBSetColorRGB(g_hsBuffer, 0x118c661);
        int x, y, i, j;
        for (i = 0, y = 0x1b; i < h; i++, y += 2)
            for (j = 0, x = 0x1c9; j < 0x13a; j++, x += 2)
                g_hsBuffer->Plot(TBPoint(x, y));
        int row = 0;
        TBSetColorRGB(g_hsBuffer, 0x103e022);
        g_marqueePos += 2;
        if (g_marqueePos > w)
            g_marqueePos = -0xbc;
        for (int py = 0x1b; row < h; row++, py += 2) {
            for (int px = 0x1c9, col = 0; col < 0x13a; col++, px += 2) {
                int sx = g_marqueePos + col;
                if (sx >= 0 && sx < w && g_marqueeBuf->GetPixel(sx, row))
                    g_hsBuffer->Plot(TBPoint(px, py));
            }
        }
        g_hsBuffer->SetClipRect(&old);
    }
}

// Redraws the local score rows for g_hsCat and highlights its category button.
// FUNCTION: PINBALL 0x0040bcf0
void __fastcall DrawHighScores()
{
    TBRedrawItem(17000);
    TBSetColorRGB(g_hsBuffer, 0x17c0084);
    SetButtonFrame(0x428e, 0);
    SetButtonFrame(0x428f, 0);
    SetButtonFrame(0x4290, 0);
    SetButtonFrame(0x4291, 0);
    SetButtonFrame(g_hsCat + 0x428e, 1);
    HighScore* e = &g_highScores.cat[g_hsCat][0];
    DrawBoxText(e->name, 0x426c, g_hsFont1, g_hsBuffer, 0, 0);
    bool blank = strlen(e->name) == 0;
    DrawScoreText(0x426e, e->score, g_hsFont1, blank, 0);
    DrawScoreText(0x4271, (UINT)e->level, g_hsFont2, blank, 0);
    DrawScoreText(0x4272, (WORD)e->lightsOut, g_hsFont2, blank, 0);
    DrawScoreText(0x4298, (WORD)e->rank, g_hsFont2, true, 0);
    for (int i = 0; i < 4; i++) {
        e = &g_highScores.cat[g_hsCat][i + 1];
        blank = strlen(e->name) == 0;
        DrawBoxText(e->name, 0x4277 + i, g_hsFont3, g_hsBuffer, 1, 0);
        DrawScoreText(0x427b + i, e->score, g_hsFont3, blank, 2);
        DrawScoreText(0x427f + i, (UINT)e->level, g_hsFont3, blank, 0);
        DrawScoreText(0x4283 + i, (WORD)e->lightsOut, g_hsFont3, blank, 0);
        DrawScoreText(0x4293 + i, (WORD)e->rank, g_hsFont3, true, 0);
    }}

// Item hook of the local high score screen (installed with SetScreenHook). On item notifications
// (0x2400): OK / WORLD SCORES close the screen, RESET asks and clears the table, the category
// buttons switch lists. Returns p4 for item notifications, 0 for anything else.
// FUNCTION: PINBALL 0x0040bee0
int __stdcall HighScoreProc(HWND hwnd, int msg, int id, int p4)
{
    if (msg != 0x2400)
        return 0;
    switch (id) {
    case 0x4269:    // OK
        g_hsResult = 0x4269;
        return p4;
    case 0x426a:    // RESET
        if (GenericInterface("Are you sure you want to clear all high scores?", "YES", "NO", 0,
                             "VerdanaB18.TBF", 0x27)) {
            ClearHighScores();
            SaveHighScores();
            DrawHighScores();
            return p4;
        }
        DrawHighScores();
        return p4;
    case 0x428d:    // WORLD SCORES
        g_hsResult = 0x428d;
        return p4;
    case 0x428e:
        g_hsCat = 0;
        DrawHighScores();
        return p4;
    case 0x428f:
        g_hsCat = 1;
        DrawHighScores();
        return p4;
    case 0x4290:
        g_hsCat = 2;
        DrawHighScores();
        return p4;
    case 0x4291:
        g_hsCat = 3;
        DrawHighScores();
        return p4;
    }
    return p4;
}

// World scores screen (scores fetched from the server, kept in g_highScores2). Always returns 2
// (back to the local screen) unless the app is quitting.
// FUNCTION: PINBALL 0x0040c010
int __fastcall NetScoreScreen()
{
    PBPauseTimers();
    TBSetCursor(-5, -1);
    g_hsIfc = new TBInterface;
    if (!g_hsIfc->Load("inetscores.TBI", 0))
        TBError(false, true, "D:\\PB\\GAME\\SOURCE\\pbinthigh.cpp", 1086, 0);
    g_backBuf->SetWindow(0);
    g_hsIfc->Show();
    g_hsIfc->SetPos((800 - g_hsIfc->m_width) / 2, (600 - g_hsIfc->m_height) / 4);
    g_hsBuffer = new TBWinBuffer(800, 600, g_bitDepth, 1);
    g_overlayBuf = g_hsBuffer;
    g_hsIfc->SetBuffer(g_hsBuffer);
    TBSetCurrentBuffer(g_backBuf);
    TBSetCurrentBuffer(g_hsBuffer);
    g_hsBuffer->SetPalette(g_shellPal);
    g_hsBuffer->V10(0);
    g_hsBuffer->SetFlags(0x10);
    ((TBWinBuffer*)g_hsBuffer)->SetWindow(g_hwnd);
    DrawWallpaper(g_hsIfc);
    TBFlushInput();
    TBHotspotDispatch(0);
    TBHotspotRedraw(0, 0);
    TBAnimRes* banner = TBLoadAnim("banner02.tba", 0);
    TBRect r;
    UINT frame = 0;
    if (banner) {
        TBGetItemRect(18000, &r);
        banner->Draw(0, r.x, r.y, 0);
    }
    BuildMarquee(1);
    SetFocus(g_hwnd);
    CreateButton(0x4651, "OK", g_hsFontBtn, 18000, 0);
    CreateButton(0x4652, "UPDATE", g_hsFontBtn, 0, 0);
    CreateButton(0x467a, "TOP 100", g_hsFontBtn, 0, 0);
    CreateButton(0x466f, "EASY", g_hsFontCat, 0, 0);
    CreateButton(0x4670, "MEDIUM", g_hsFontCat, 0, 0);
    CreateButton(0x4671, "HARD", g_hsFontCat, 0, 0);
    CreateButton(0x4672, "CUSTOM", g_hsFontCat, 0, 0);
    CreateButton(0x4653, "WORLD CHAMPION", g_hsFontHdr, 0, 0);
    CreateButton(0x4655, "SCORE", g_hsFontCol, 0, 0);
    CreateButton(0x4678, "RANK", g_hsFontCol, 0, 0);
    CreateButton(0x4658, "LIGHTS OUT", g_hsFontCol, 0, 0);
    CreateButton(0x4673, "RANK", g_hsFontCol2, 0, 0);
    CreateButton(0x465b, "NAME", g_hsFontCol2, 0, 0);
    CreateButton(0x465c, "SCORE", g_hsFontCol2, 0, 0);
    CreateButton(0x465e, "LIGHTS OUT", g_hsFontCol2, 0, 0);
    // the world table has no BALLS column: flag its header/value boxes off
    TBSetItemFlags(0xc, 0x4657, 0);
    TBSetItemFlags(0xc, 0x4659, 0);
    TBSetItemFlags(0xc, 0x465d, 0);
    TBSetItemFlags(0xc, 0x4667, 0);
    TBSetItemFlags(0xc, 0x4668, 0);
    TBSetItemFlags(0xc, 0x4669, 0);
    TBSetItemFlags(0xc, 0x466a, 0);
    g_hsCat = GetTableIndex();
    DrawNetScores();
    g_hsResult = 0;
    bool shown = false;
    int oldProc = SetScreenHook((int)NetScoreProc);
    TBSetCursor(0, -1);
    while (!g_hsResult && TBEndDialog(-0x22, 1)) {
        if (g_exitCode == 1) {
            g_hsResult = -1;
            break;
        }
        TBFlushInput();
        HandleDialogKeys();
        TBHotspotDispatch(0);
        TBHotspotRedraw(0, 0);
        UpdateScoreMarquee();
        if (!shown) {
            shown = true;
            SetFadeImage(2, (TBResource*)g_hsBuffer);
            PBFadeScreen(g_hsBuffer, false, 0.0f);
        }
        g_hsBuffer->V48(1);
        PBReadControls(false);
        if (banner) {
            frame++;
            if (frame == (UINT)banner->NumFrames(-1))
                frame = 0;
            banner->Draw(frame, r.x, r.y, 0);
        }
        PBInit_UpdateSound();
        if (g_fullScreen)
            UpdateMenuBar();
        TBSetCursor(-1, -1);
        TBSetCursor(0, 0);
    }
    SetScreenHook(oldProc);
    g_backBuf->SetWindow(g_hwnd);
    g_overlayBuf = 0;
    SetFadeImage(1, (TBResource*)g_hsBuffer);
    delete g_hsIfc;
    g_hsIfc = 0;
    if (g_hsBuffer)
        delete g_hsBuffer;
    g_hsBuffer = 0;
    if (banner)
        banner->Release();
    SetMarquee(0, 0);
    TBSetCursor(0, -1);
    if (g_hsResult == -1) {
        PBQuit();
        return 0;
    }
    return 2;
}


// Redraws the world score rows for g_hsCat; ranks are just 1..5.
// FUNCTION: PINBALL 0x0040c5d0
void __fastcall DrawNetScores()
{
    TBSetColorRGB(g_hsBuffer, 0x17c0084);
    TBRedrawItem(18000);
    SetButtonFrame(0x466f, 0);
    SetButtonFrame(0x4670, 0);
    SetButtonFrame(0x4671, 0);
    SetButtonFrame(0x4672, 0);
    SetButtonFrame(g_hsCat + 0x466f, 1);
    HighScore* e = &g_highScores2.cat[g_hsCat][0];
    bool blank = strlen(e->name) == 0;
    DrawBoxText(e->name, 0x4654, g_hsFont1, g_hsBuffer, 0, 0);
    DrawScoreText(0x4656, e->score, g_hsFont2, blank, 0);
    DrawScoreText(0x465a, (WORD)e->lightsOut, g_hsFont2, blank, 0);
    DrawScoreText(0x4679, 1, g_hsFont2, true, 0);

    for (int i = 0; i < 4; i++) {
        e = &g_highScores2.cat[g_hsCat][i + 1];
        blank = strlen(e->name) == 0;
        DrawBoxText(e->name, 0x465f + i, g_hsFont3, g_hsBuffer, 1, 0);
        DrawScoreText(0x4663 + i, e->score, g_hsFont3, blank, 2);
        DrawScoreText(0x466b + i, (WORD)e->lightsOut, g_hsFont3, blank, 0);
        DrawScoreText(0x4674 + i, i + 2, g_hsFont3, true, 0);
    }

}

// Item hook of the world score screen: OK / LOCAL SCORES close it, SUBMIT asks and then
// exchanges the tables with the WON server, the category buttons switch lists, 0x467a opens the
// web score page.
// FUNCTION: PINBALL 0x0040c790
int __stdcall NetScoreProc(HWND hwnd, int msg, int id, int p4)
{
    if (msg != 0x2400)
        return 0;
    switch (id) {
    case 0x4651:
        g_hsResult = 0x4651;
        return p4;
    case 0x4652:    // SUBMIT
        if (GenericInterface("You are about to submit your scores and account nickname to our High Score server.   "
                             "This will also download the top scores for you to compare against.\n\n"
                             "Do you want to proceed?", "YES", "NO", 0, "VerdanaB18.TBF", 0x27)) {
            if (PBInet_Connect((PBWonTable*)&g_highScores, (PBWonTable*)&g_highScores2) == true)
                SaveHighScores();
            DrawNetScores();
            BuildMarquee(1);
            return p4;
        }
        break;
    case 0x467a:
        PBLaunchBrowser("http://www.won.net/re/pinballscores.html");
        return p4;
    case 0x466f:
        g_hsCat = 0;
        DrawNetScores();
        return p4;
    case 0x4670:
        g_hsCat = 1;
        DrawNetScores();
        return p4;
    case 0x4671:
        g_hsCat = 2;
        DrawNetScores();
        return p4;
    case 0x4672:
        g_hsCat = 3;
        DrawNetScores();
        break;
    }
    return p4;
}

// Formats score with thousands separators into box id; blankZero leaves zero entries empty.
// DECOMP: id comes first (same __fastcall ABI as (score, id, ...)): callers then load both score
// DECOMP: halves before the font/blank args, as in the original.
// FUNCTION: PINBALL 0x0040c8e0
void __fastcall DrawScoreText(int id, __int64 score, TBFont* font, bool blankZero, int align)
{
    const char* s = g_emptyStr;
    if (score != 0 || !blankZero)
        s = FormatNumber(score);
    DrawBoxText(s, id, font, g_hsBuffer, align, 0);
}
