#include "pinball/pbint_entry.h"
#include <string.h>
#include <mbstring.h>

#define MBSCMP(a, b) _mbscmp((const unsigned char*)(a), (const unsigned char*)(b))

// Credits screen ("about.tbi"). The credits text comes from Credits.tbt (text ids 10001..) and
// scrolls up inside item 0x61a9. Text lines can be control tags: <FONT0>..<FONT3> pick the font,
// <PRODUCT>/<VERSION> are substituted, "//" lines are skipped, <END> wraps back to the start.
// A leading '_' or '-' draws the line in the highlight colour set.
// DECOMP: the hidden CTRL-key messages are in the original's .data; placeholders are used here (the
// DECOMP: strings are only referenced through relocations).

bool g_credDone;                // 0x00476c20
int g_credScroll;               // 0x00476c24
static TBInterface* g_credIface;       // 0x00476c28
TBItem* g_credItem;             // 0x00476c2c
TBFont* g_credFont0;            // 0x00476c30
TBFont* g_credFont1;            // 0x00476c34
TBFont* g_credFont2;            // 0x00476c38
TBFont* g_credFont3;            // 0x00476c3c

extern UINT g_credShadow[8];        // 0x004667f8
extern UINT g_credColors[2][8];     // 0x004667b8
extern char g_productName[];        // 0x0046f6f8
extern char g_verKey[];             // 0x0046f718 "Version"
extern char g_verLang[];            // 0x0046f720 "English"
extern char g_verNum[];             // 0x0046763c

inline bool KEYDOWN(int k)
{
    return (GetAsyncKeyState(k) & 0x8000) || (GetKeyState(k) & 0x8000);
}

// FUNCTION: PINBALL 0x00408600
// Note: `line` declared before the font pair and hfont initialised first (font = hfont) plus
// `cx - w` written at both DrawText calls (no x local) give the original register map.
// Draw proc for the credits item, called every frame. Up/Down scroll manually (Shift = faster),
// holding CTRL slows it down and swaps some names for alternate lines.
UINT __fastcall CreditsScroll(TBItem* item, UINT flags)
{
    PBInit_UpdateSound();
    g_credScroll += 2;                       // pixels per frame
    char fast = (char)(g_tbKeyMods >> 2) & 1;  // shift held
    if (KEYDOWN(VK_UP))
        g_credScroll -= fast ? 20 : 10;
    else if (KEYDOWN(VK_DOWN))
        g_credScroll += fast ? 18 : 8;
    else if (KEYDOWN(VK_CONTROL))
        g_credScroll--;

    int line = 1;
    TBFont* hfont = g_credFont1;
    TBFont* font = hfont;
    int cx = g_credItem->rect.w / 2 + g_credItem->rect.x;
    int y = g_credItem->rect.h + g_credItem->rect.y - g_credScroll;
    g_tbCurBuffer->SetFont(font);
    g_tbCurBuffer->SetClipRect(g_credItem->rect.x, g_credItem->rect.y, g_credItem->rect.w - 1,
                             g_credItem->rect.h - 1);
    ((TBImage*)g_credIface->m_10)->Draw(0, 0, 0, 0);
    for (; y < g_credItem->rect.h + g_credItem->rect.y; line++) {
        const char* text = TBGetText(line + 10000);
        if (!text || !MBSCMP(text, "<END>")) {
            g_credScroll = 0;
            line = -1;                       // ++ in the loop makes it 0 again
            continue;
        }
        if (!strncmp(text, "//", 2))
            continue;
        if (!MBSCMP(text, "<FONT0>")) {
            hfont = font = g_credFont0;
            continue;
        }
        if (!MBSCMP(text, "<FONT1>")) {
            hfont = font = g_credFont1;
            continue;
        }
        if (!MBSCMP(text, "<FONT2>")) {
            hfont = font = g_credFont2;
            continue;
        }
        if (!MBSCMP(text, "<FONT3>")) {
            hfont = font = g_credFont3;
            continue;
        }
        if (!MBSCMP(text, "<PRODUCT>")) {
            text = g_productName;
        } else if (!MBSCMP(text, "<VERSION>")) {
            text = TBSprintf("%s: %s (%s)", g_verKey, g_verNum, g_verLang);
        } else if (KEYDOWN(VK_CONTROL)) {
            if (!MBSCMP(text, " (or holding CTRL)")) { font = g_credFont0; text = "(msg 0x46d6e4)"; }
            if (!MBSCMP(text, "(name 0x46d6d4)")) { font = g_credFont0; text = "(msg 0x46d6b8)"; }
            if (!MBSCMP(text, "(name 0x46d6a8)")) { font = g_credFont0; text = "(msg 0x46d66c)"; }
            if (!MBSCMP(text, "(name 0x46d65c)")) { font = g_credFont0; text = "(msg 0x46d62c)"; }
            if (!MBSCMP(text, "(name 0x46d61c)")) { font = g_credFont0; text = "(msg 0x46d5f0)"; }
            if (!MBSCMP(text, "(name 0x46d5dc)")) { font = g_credFont0; text = "(msg 0x46d598)"; }
            if (!MBSCMP(text, "(name 0x46d584)")) { font = g_credFont0; text = "(msg 0x46d558)"; }
            if (!MBSCMP(text, "(name 0x46d54c)")) { font = g_credFont1; text = "(msg 0x46d544)"; }
            if (!MBSCMP(text, "(name 0x46d534)")) { font = g_credFont0; text = "(msg 0x46d508)"; }
            if (!MBSCMP(text, "(name 0x46d4fc)")) { font = g_credFont1; text = "(msg 0x46d4f0)"; }
            if (!MBSCMP(text, "(name 0x46d4dc)")) { font = g_credFont1; text = "(msg 0x46d4bc)"; }
            if (!MBSCMP(text, "(name 0x46d4b0)")) { font = g_credFont0; text = "(msg 0x46d464)"; }
            if (!MBSCMP(text, "(name 0x46d458)")) { font = g_credFont0; text = "(msg 0x46d414)"; }
            if (!MBSCMP(text, "(name 0x46d408)")) { font = g_credFont0; text = "(msg 0x46d3f4)"; }
            if (!MBSCMP(text, "(name 0x46d3e4)")) { font = g_credFont1; text = "(msg 0x46d3c8)"; }
            if (!MBSCMP(text, "(name 0x46d3b8)")) { font = g_credFont0; text = "(msg 0x46d374)"; }
            if (!MBSCMP(text, "(name 0x46d35c)")) { font = g_credFont1; text = "(msg 0x46d334)"; }
            if (!MBSCMP(text, "(name 0x46d328)")) { font = g_credFont0; text = "(msg 0x46d2e0)"; }
            if (!MBSCMP(text, "(name 0x46d2d4)")) { font = g_credFont0; text = "(msg 0x46d284)"; }
            if (!MBSCMP(text, "(name 0x46d274)")) { font = g_credFont0; text = "(msg 0x46d224)"; }
            if (!MBSCMP(text, "(name 0x46d218)")) { font = g_credFont0; text = "(msg 0x46d200)"; }
            if (!MBSCMP(text, "(name 0x46d1f0)")) { font = g_credFont0; text = "(msg 0x46d1b4)"; }
        }
        // fade the text out near the top and bottom edges: shade 0 = full colour, 7 = darkest,
        // 8+ = not drawn
        int shade = 0;
        int top = g_credItem->rect.y + 20;
        int bot = g_credItem->rect.h + g_credItem->rect.y - 40;
        if (y < top)
            shade = (top - y) / 4;
        if (y > bot)
            shade = (y - bot) / 5;
        int hl;
        if (*text == '_' || (hl = 0, *text == '-'))
            hl = 1;
        if (shade >= 0 && shade < 8) {
            if (hl)
                text++;
            g_tbCurBuffer->SetFont(font);
            int w = (font->TextWidth(text, -1, true) + 1) / 2;
            TBSetColorRGB(g_tbCurBuffer, g_credShadow[shade]);
            g_tbCurBuffer->DrawText(text, cx - w - 1, y + 1);   // drop shadow
            TBSetColorRGB(g_tbCurBuffer, g_credColors[hl][shade]);
            g_tbCurBuffer->DrawText(text, cx - w, y);
        }
        y += hfont->TextHeight("#", -1);
        font = hfont;
    }
    g_tbCurBuffer->SetClipRect(0, 0, g_tbCurBuffer->m_width - 1, g_tbCurBuffer->m_height - 1);
    g_tbCurBuffer->UpdateAll();
    return 0;
}

// Dialog proc: closes on any mouse button, Enter, or g_credDone.
// FUNCTION: PINBALL 0x00408c60
LRESULT CALLBACK CreditsDlgProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp)
{
    switch (msg) {
    case WM_CLOSE:
        EndDialog(hwnd, 0);
        break;
    case WM_INITDIALOG:
        TBDefDlgProc(hwnd, msg, wp, lp);
        TBSetItemProcs(0x61a9, 0, CreditsScroll, 0);
        g_credScroll = 250;      // first line starts 250px above the bottom of the item
        g_credDone = false;
        g_credItem = TBFindItem(0x61a9, 0);
        return 0;
    case WM_ENTERIDLE:
        TBDefDlgProc(hwnd, msg, wp, lp);
        if (g_tbMouseLeft || g_tbKeyChar || g_credDone)
            SendMessageA(hwnd, WM_CLOSE, 0, 0);
        return 1;
    }
    return TBDefDlgProc(hwnd, msg, wp, lp);
}

// Runs the credits dialog modally; loads and frees its own interface, buffer, fonts and text.
// FUNCTION: PINBALL 0x00408d50
void __fastcall Credits()
{
    g_credIface = new TBInterface;
    TBError(g_credIface->Load("about.tbi", 0) != 0, true, "D:\\PB\\GAME\\SOURCE\\pbintcred.cpp", 0x152, 0);
    TBPalette* pal = new TBPalette("shell.pal", false);
    TBBuffer* old = g_tbCurBuffer;
    TBWinBuffer* buf = new TBWinBuffer(g_credIface->m_width, g_credIface->m_height, g_bitDepth, 1);
    g_credIface->SetBuffer(buf);
    buf->SetPalette(pal);
    buf->V10(0);
    TBSetCurrentBuffer(buf);
    g_credFont0 = TBLoadFont("VerdanaB12.tbf");
    g_credFont1 = TBLoadFont("VerdanaB18.tbf");
    g_credFont2 = TBLoadFont("VerdanaB22.tbf");
    g_credFont3 = TBLoadFont("VerdanaB28.tbf");
    TBLoadText(10000, "Credits.tbt", 0);
    TBDoDialog(g_credIface, CreditsDlgProc, 0, -7777, -7777);
    TBSetCurrentBuffer(old);
    delete g_credIface;
    if (pal)
        delete pal;
    if (buf)
        delete buf;
    g_credFont0->Release();
    g_credFont1->Release();
    g_credFont2->Release();
    g_credFont3->Release();
    g_credFont0 = 0;
    g_credFont1 = 0;
    g_credFont2 = 0;
    g_credFont3 = 0;
    TBFreeText(10000);
}

// FUNCTION: PINBALL 0x00408f80
void TBBuffer::UpdateAll()
{
    TBRect r(0, 0, m_width, m_height);
    Update(&r);
}
