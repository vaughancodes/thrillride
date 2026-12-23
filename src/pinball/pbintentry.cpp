#include "pinball/pbint_entry.h"
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <mmsystem.h>
#include <ctype.h>

// Small modal dialogs shared by all screens, plus the local high-score table:
//  - EntryDialog: one-line text entry box (DlgEntry.tbi / DlgEntry2.tbi for long fields).
//  - GenericInterface / GenericBox: message box with up to three buttons, built at run time from
//    the GENERIC%d.TBB art (no .tbi), used for every "OK"/"Yes/No" style prompt.
//  - High scores: ThrillRideScores.dat (encrypted), sort/reset, marquee text built from them.
// Colours passed to TBSetColorRGB are packed as 0x01RRGGBB-style TB colours: bits 8-22 hold an
// RGB555 value for hi-colour buffers and the low byte is the palette index used in 8-bit mode
// (0x1000000 black, 0x1108441 dark grey shadow, 0x17fe0bd yellow, 0x103e022 green, 0x17fffff white).
// Toolbox message 0x2400 is an item notification (wp = item id), 0x2403 the idle tick.

TBWinBuffer* g_entryBuf;        // 0x00476c40
TBPalette* g_entryPal;          // 0x00476c44

// Dialog proc for EntryDialog: Enter/OK ends with 1, Esc/Cancel with 0.
// FUNCTION: PINBALL 0x00408fe0
LRESULT CALLBACK EntryDlgProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp)
{
    switch (msg) {
    case WM_INITDIALOG:
        TBDefDlgProc(hwnd, msg, wp, lp);
        g_entryBuf->SetWindow(hwnd);
        TBFlushInput();
        return 0;
    case WM_ENTERIDLE:
        TBDefDlgProc(hwnd, msg, wp, lp);
        switch (g_tbKeyCode) {
        case 13:
            EndDialog(hwnd, 1);
            break;
        case 27:
            EndDialog(hwnd, 0);
            break;
        }
        PBInit_UpdateSound();
        return 1;
    case 0x2400:                // item notification, wp = item id
        switch (wp) {
        case 0x55f3:            // OK button
            TBPlaySound(0xbcb, 0, 100, 0, 0, -1);
            EndDialog(hwnd, 1);
            break;
        case 0x55f4:            // Cancel button
            TBPlaySound(0xbcb, 0, 100, 0, 0, -1);
            EndDialog(hwnd, 0);
            return lp;
        }
        return lp;
    }
    return TBDefDlgProc(hwnd, msg, wp, lp);
}

// Modal text entry. Edits buf in place (len includes the terminator); returns true on OK.
// Pauses the game and saves/restores the current interface and focus around the dialog.
// FUNCTION: PINBALL 0x004090f0
bool __fastcall EntryDialog(const char* title, char* buf, int len)
{
    PauseGame(true);
    TBItem* focus = g_focusItem;
    TBInterface* savedUI = g_curInterface;
    void* saved38 = g_tbDialogHwnd;
    TBInterface* ui = 0;
    g_focusItem = 0;
    ui = new TBInterface;
    if (!ui->Load(len > 24 ? "DlgEntry2.tbi" : "DlgEntry.tbi", 0))
        TBError(false, true, "D:\\PB\\GAME\\SOURCE\\pbintentry.cpp", 0x61, 0);
    TBI(ui)->ReleaseAnim();
    g_entryBuf = new TBWinBuffer(ui->m_width, ui->m_height, g_bitDepth, 1);
    TBBuffer* prevBuf = TBSetCurrentBuffer(g_entryBuf);
    g_entryBuf->SetFlags(0x10);
    g_entryPal = new TBPalette("COMMON.PAL", false);
    g_entryBuf->SetPalette(g_entryPal);
    ui->SetBuffer(g_entryBuf);
    g_curInterface = ui;
    CreateButton(0x55f2, title, g_font20, 0, 0);   // 0x55f2 title, 0x55f1 edit field
    CreateButton(0x55f3, "OK", g_font20, 0, 0);
    CreateButton(0x55f4, "Cancel", g_font20, 0, 0);
    TBSetEditText(0x55f1, buf, len - 1);
    TBHotspotCapture(0x55f1, 0);
    PBStub(0x55f1);
    PBWaitForSounds();
    int r = TBDoDialog(ui, EntryDlgProc, 0, -7777, -7777);
    if (r == 1)
        strcpy(buf, TBGetEditText(0x55f1));
    g_curInterface = savedUI;
    g_tbDialogHwnd = saved38;
    g_focusItem = focus;
    TBSetCurrentBuffer(prevBuf);
    if (ui)
        delete ui;
    if (g_entryBuf)
        delete g_entryBuf;
    if (g_entryPal)
        delete g_entryPal;
    g_entryPal = 0;
    PauseGame(false);
    g_demoTime = 0;
    return r != 0;
}

// Generic interface buttons (TBHotspot list: g_genHot -> g_genBtn[0..2]).
// DECOMP: each global's ctor/dtor $E stubs are annotated right after its definition.
TBHotspot g_genHot;             // 0x00476d88
// FUNCTION: PINBALL 0x004093c0
// SYMBOL: _$E4
// FUNCTION: PINBALL 0x004093d0
// SYMBOL: _$E1
// FUNCTION: PINBALL 0x004093e0
// SYMBOL: _$E3
// FUNCTION: PINBALL 0x004093f0
// SYMBOL: _$E2
TBHotspot g_genBtn1;            // 0x00476d38
// FUNCTION: PINBALL 0x00409400
// SYMBOL: _$E9
// FUNCTION: PINBALL 0x00409410
// SYMBOL: _$E6
// FUNCTION: PINBALL 0x00409420
// SYMBOL: _$E8
// FUNCTION: PINBALL 0x00409430
// SYMBOL: _$E7
TBHotspot g_genBtn2;            // 0x00476ce0
// FUNCTION: PINBALL 0x00409440
// SYMBOL: _$E14
// FUNCTION: PINBALL 0x00409450
// SYMBOL: _$E11
// FUNCTION: PINBALL 0x00409460
// SYMBOL: _$E13
// FUNCTION: PINBALL 0x00409470
// SYMBOL: _$E12
TBHotspot g_genBtn3;            // 0x00476c58
// FUNCTION: PINBALL 0x00409480
// SYMBOL: _$E19
// FUNCTION: PINBALL 0x00409490
// SYMBOL: _$E16
// FUNCTION: PINBALL 0x004094a0
// SYMBOL: _$E18
// FUNCTION: PINBALL 0x004094b0
// SYMBOL: _$E17

TBPalette* g_genericPal;        // 0x00476ca8
TBWinBuffer* g_genericBuf;      // 0x00476cb0
TBResource* g_genericImg;       // 0x00476cd0
TBFont* g_genericFont;          // 0x00476e5c
TBFont* g_genericFont20;        // 0x00476e60

// Generic box layouts (0x00466828, 0x40 each): [0] small box, [1] large box for long text.
struct GenBoxDef {
    int w, h;           // +0x00
    int tx, ty, tw;     // +0x08 text rect
    int m_14;
    int th;             // +0x18
    int m_1c[9];
};
extern const GenBoxDef g_genBoxDefs[];

// Generic interface state (defined below, next to the draw/click procs).
extern TBHotspot* g_genButtons[];
extern int g_genCount;
extern GenArea* g_genArea;
extern int g_genFormat;
extern const char* g_genText;
extern const char* g_genBtnText1;
extern const char* g_genBtnText2;
extern const char* g_genBtnText3;
int g_genIds[4];                // 0x00476c48 (button ids for the dialog proc, 0-terminated)
int* g_genBtnX;                 // 0x00476e64
int __fastcall TBSetCursorR(int id, int prio);                  // 0x00437980 (returns previous)
int __fastcall TBHotspotAdd(TBHotspot* h);                      // 0x00438080
void* __fastcall TBHotspotRemove(unsigned int id, unsigned int group); // 0x004381b0
void __cdecl PBDebugf(const char* fmt, ...);                    // 0x00402040 (empty)
LRESULT CALLBACK GenericProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp); // 0x00409d20
void __fastcall GenericDrawBg(TBItem* item);
UINT __fastcall GenericNoClick(TBItem* item, UINT flags);
void __fastcall GenericDrawButton(TBItem* item);
UINT __fastcall GenericButtonClick(TBItem* item, UINT flags);
#define HI(p) ((TBItem*)(p))

// Modal message box with up to three buttons (button2/button3 only count if the ones before
// them are set). Returns 1 for button 1, 0 for button 2, 2 for button 3, -1 if there are no
// buttons and it was dismissed. format is the text box alignment/format flags.
// Returns 1 immediately if a generic box (item 99) is already up.
// FUNCTION: PINBALL 0x004094c0
int __fastcall GenericInterface(const char* text, const char* button, const char* button2,
                                const char* button3, const char* font, int format)
{
    PBText box;
    int w, h;
    g_demoTime = 0;
    g_genFormat = format;
    int cursor = TBSetCursorR(-3, 0);
    TBSetCursorR(-5, -1);
    if (!g_genericPal)
        g_genericPal = new TBPalette("COMMON.PAL", false);
    if (!text)
        return -1;
    if (TBFindItem(99, 0))
        return 1;
    PauseGame(true);
    LoadGenericRes(font, -1);
    g_genText = text;
    g_genBtnText1 = button;
    g_genBtnText2 = button ? button2 : 0;
    g_genBtnText3 = button && button2 ? button3 : 0;
    box.font = g_genericFont;
    box.text = text;
    box.format = 1;
    int n = 1;                  // box layout: use the small one if the text fits
    if (!g_genBtnText3) {
        box.w = ((GenArea*)g_genBoxDefs)->w;
        box.h = 99999;          // unbounded, just measuring
        box.GetExtent(&w, &h);
        if (h < ((GenArea*)g_genBoxDefs)->h)
            n = 0;
    }
    g_genArea = (GenArea*)&g_genBoxDefs[n];
    LoadGenericRes(font, n);
    HI(&g_genHot)->prev = 0;
    HI(&g_genHot)->next = 0;
    HI(&g_genHot)->rect.w = g_genArea->m_00;
    HI(&g_genHot)->rect.h = g_genArea->m_04;
    g_genBtnX = g_genArea->bx1;
    HI(&g_genHot)->draw = (void*)GenericDrawBg;
    HI(&g_genHot)->click = GenericNoClick;
    HI(&g_genHot)->group = 99;
    HI(&g_genHot)->id = 99;
    HI(&g_genHot)->dirty = 1;
    g_genCount = 1;
    if (g_genBtnText3) {
        g_genBtnX = g_genArea->bx3;
        g_genCount = 3;
    } else if (g_genBtnText2) {
        g_genBtnX = g_genArea->bx2;
        g_genCount = 2;
    }
    for (int i = 0; i < g_genCount; i++) {
        TBItem* b = HI(g_genButtons[i]);
        b->prev = 0;
        b->next = HI(&g_genHot)->next;
        HI(&g_genHot)->next = b;
        b->rect.x = g_genBtnX[i];
        b->rect.y = g_genArea->by;
        b->rect.w = g_genArea->bw;
        b->rect.h = g_genArea->bh;
        b->draw = (void*)GenericDrawButton;
        b->click = GenericButtonClick;
        b->group = 99;
        b->id = i + 100;        // buttons are ids 100..102, the box itself is 99
        b->cursor = 0;
        b->dirty = 1;
        b->flags = 1;
        b->type = 0;
    }
    g_genericBuf = new TBWinBuffer(HI(&g_genHot)->rect.w, HI(&g_genHot)->rect.h, g_bitDepth, 1);
    if (!g_genericBuf)
        PBDebugf("generic_interface()\nUnable to create buffer for generic interfce.");
    TBBuffer* prev = TBSetCurrentBuffer(g_genericBuf);
    g_genericBuf->SetFlags(0x10);
    g_genericBuf->SetPalette(g_genericPal);
    for (TBItem* it = HI(&g_genHot); it; it = it->next)
        it->buffer = g_genericBuf;
    w = HI(&g_genHot)->rect.w;
    h = HI(&g_genHot)->rect.h;
    TBItem* capture = g_focusItem;
    g_focusItem = 0;
    TBHotspotAdd(&g_genHot);
    TBInterface* ui = new TBInterface;
    ui->SetBuffer(g_genericBuf);
    ui->m_04 = 99;
    void* saved38 = g_tbDialogHwnd;
    TBInterface* savedUI = g_curInterface;
    memset(g_genIds, 0, sizeof(g_genIds));
    g_curInterface = ui;
    // keyboard/joystick order: button 1, then 3, then 2
    int k = 0;
    if (g_genBtnText1)
        g_genIds[k++] = HI(&g_genBtn1)->id;
    if (g_genBtnText3)
        g_genIds[k++] = HI(&g_genBtn3)->id;
    if (g_genBtnText2)
        g_genIds[k++] = HI(&g_genBtn2)->id;
    PBWaitForSounds();
    TBSetCursorR(0, -1);
    int r = TBDoDialog(ui, GenericProc, 0, -7777, -7777);
    TBSetCursorR(-5, -1);
    g_tbDialogHwnd = saved38;
    g_curInterface = savedUI;
    TBHotspotRemove(0, 99);
    g_focusItem = capture;
    // restore the cursor unless it was one of the hidden/busy ones set above
    if (cursor == 0 || cursor == -5 || cursor == -3) {
        TBSetCursorR(0, -1);
    } else {
        TBSetCursorR(cursor, -1);
        TBSetCursorR(cursor, 0);
    }
    TBSetCurrentBuffer(prev);
    delete ui;
    FreeGenericRes();
    PauseGame(false);
    return r;
}

// Draws a non-modal generic box (layout n) centred on cx,cy straight into buf; returns its rect.
// FUNCTION: PINBALL 0x004099d0
TBRect* __fastcall GenericBox(TBBuffer* buf, int n, int cx, int cy, const char* text,
                              const char* font, int format)
{
    TBRect old;
    const GenBoxDef* d = &g_genBoxDefs[n];
    static TBRect s_rect;
    s_rect.w = d->w;
    int h = d->h;
    s_rect.x = cx - s_rect.w / 2;
    s_rect.h = h;
    s_rect.y = cy - h / 2;
    TBSetCurrentBuffer(buf);
    LoadGenericRes(font, n);
    buf->GetClipRect(&old);
    buf->SetClipRect(&s_rect);
    void* img = g_genericImg->GetFrame(0);
    buf->Blit(img, s_rect.x, s_rect.y, 0);
    static PBText s_text;
    s_text.font = g_genericFont;
    s_text.x = s_rect.x + d->tx;
    s_text.y = d->ty + s_rect.y;
    s_text.w = d->tw;
    s_text.h = d->th;
    s_text.text = text;
    s_text.format = format;
    TBSetColorRGB(buf, 0x1108441);   // shadow first, then the text 2px up-left
    s_text.Draw();
    s_text.y -= 2;
    s_text.x -= 2;
    TBSetColorRGB(buf, 0x17fe0bd);
    s_text.Draw();
    buf->SetClipRect(&old);
    FreeGenericRes();
    return &s_rect;
}

// FUNCTION: PINBALL 0x00409be0
// SYMBOL: _$E23

// FUNCTION: PINBALL 0x00409bf0
// SYMBOL: _$E22

// Loads the generic box art for layout n (n < 0: fonts only) and the box/button fonts.
// Already-loaded resources are kept.
// FUNCTION: PINBALL 0x00409c00
void __fastcall LoadGenericRes(const char* font, int n)
{
    if (!g_genericImg && n >= 0)
        g_genericImg = TBLoadImage(TBSprintf("GENERIC%d.TBB", n + 1), 2);
    if (!g_genericFont)
        g_genericFont = TBLoadFont(font);
    if (!g_genericFont20)
        g_genericFont20 = TBLoadFont("VerdanaB20.TBF");
    if (!g_genericFont)
        TBMessage("Couldn't load generic font", false);
}

// FUNCTION: PINBALL 0x00409c80
void __fastcall FreeGenericRes()
{
    if (g_genericImg)
        g_genericImg->Release();
    g_genericImg = 0;
    if (g_genericFont && !g_genericFont->AddRef(-1))
        g_genericFont->Release();
    g_genericFont = 0;
    if (g_genericFont20 && !g_genericFont20->AddRef(-1))
        g_genericFont20->Release();
    g_genericFont20 = 0;
    if (g_genericPal)
        delete g_genericPal;
    g_genericPal = 0;
    if (g_genericBuf)
        delete g_genericBuf;
    g_genericBuf = 0;
}

int __fastcall PollJoysticks();                                            // 0x00408480
bool __fastcall JoyButton(int stick, int button);               // 0x004085c0
extern int g_useJoystick;               // 0x0047b6dc
extern int g_joyButtons[2][6];          // 0x0047b6e0
void __fastcall TBButtonMoveMouse(unsigned int id, int x, int y); // 0x0043f280
void __fastcall TBHotspotRedraw(int a, int b);                        // 0x00438730
extern TBPoint g_mouse;                 // 0x0048a9d0
extern bool g_demoMode;                   // 0x0047c052
DWORD g_genTimeout;                     // 0x00476e6c

// Dialog proc for GenericInterface. Keys: the first letter of a button's text picks it (if no
// other button starts with the same letter), Enter = 1, Esc = 0. Joystick buttons move the mouse
// onto a button or press the default one. If g_demoMode is set the box closes itself with 1 after 5s.
// FUNCTION: PINBALL 0x00409d20
LRESULT CALLBACK GenericProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp)
{
    switch (msg) {
    case WM_ENTERIDLE:
        TBDefDlgProc(hwnd, msg, wp, lp);
        if (g_tbKeyChar) {
            int key = toupper(g_tbKeyChar);
            int k1 = g_genBtnText1 ? toupper(*g_genBtnText1) : 0;
            int k2 = g_genBtnText2 ? toupper(*g_genBtnText2) : 0;
            int k3 = g_genBtnText3 ? toupper(*g_genBtnText3) : 0;
            if (key == k1 && key != k2 && key != k3) {
                TBPlaySound(0xbcb, 0, 100, 0, 0, -1);
                EndDialog(hwnd, 1);
            }
            if (key != k1 && key == k2 && key != k3) {
                TBPlaySound(0xbcb, 0, 100, 0, 0, -1);
                EndDialog(hwnd, 0);
            }
            if (key != k1 && key != k2 && key == k3) {
                TBPlaySound(0xbcb, 0, 100, 0, 0, -1);
                EndDialog(hwnd, 2);
            }
        }
        if (g_useJoystick) {
            PollJoysticks();
            if (JoyButton(0, 0x21) && g_genBtnText1)
                TBButtonMoveMouse(HI(&g_genBtn1)->id, 0x309, 0x309);
            if (JoyButton(0, 0x22)) {
                if (g_genBtnText2)
                    TBButtonMoveMouse(HI(&g_genBtn2)->id, 0x309, 0x309);
                else if (g_genBtnText1)
                    TBButtonMoveMouse(HI(&g_genBtn1)->id, 0x309, 0x309);
            }
            if (JoyButton(0, g_joyButtons[0][0]) || JoyButton(0, g_joyButtons[0][1])
                || JoyButton(0, g_joyButtons[0][2])) {
                TBItem* def = TBFindDefaultItem(g_itemList);
                if (def == HI(&g_genBtn1)) {
                    TBPlaySound(0xbcb, 0, 100, 0, 0, -1);
                    EndDialog(hwnd, 1);
                }
                if (def == HI(&g_genBtn2)) {
                    TBPlaySound(0xbcb, 0, 100, 0, 0, -1);
                    EndDialog(hwnd, 0);
                }
            }
        }
        PBInit_UpdateSound();
        switch (g_tbKeyCode) {
        case 13:
            EndDialog(hwnd, 1);
            break;
        case 27:
            EndDialog(hwnd, 0);
            return 1;
        }
        return 1;
    case WM_INITDIALOG: {
        TBDefDlgProc(hwnd, msg, wp, lp);
        g_genericBuf->SetWindow(hwnd);
        TBHotspotRedraw(99, 0);       // TBHotspotRedraw(id, group)
        for (int i = 0; g_genIds[i]; i++) {
            TBSetItemFlags(0x80, g_genIds[i], 0);
            TBItem* it = TBFindItem(g_genIds[i], 0);
            if (it)
                it->tabOrder = i;
        }
        TBItem* it = TBFindItem(0x65, 0);   // button id 101
        if (it)
            it->flags |= 0x20;
        TBFlushInput();
        if (g_demoMode)
            g_genTimeout = timeGetTime() + 5000;
        else
            g_genTimeout = 0;
        return 0;
    }
    case 0x2400:
        switch (wp) {
        case 99:
            if (!g_genBtnText1 && !g_genBtnText2) {
            m1:
                EndDialog(hwnd, -1);
            }
            break;
        case 102:
            EndDialog(hwnd, 2);
            break;
        case 1: {               // IDOK: route to the button under the mouse, else the first
            TBPlaySound(0xbcb, 0, 100, 0, 0, -1);
            int i;
            for (i = 0; g_genIds[i]; i++) {
                TBItem* it = TBFindItem(g_genIds[i], 0);
                if (it && !(it->flags & 8) && g_mouse.x >= it->rect.x
                    && g_mouse.x <= it->rect.x + it->rect.w && g_mouse.y >= it->rect.y
                    && g_mouse.y <= it->rect.y + it->rect.h) {
                    PostMessage(hwnd, 0x2400, g_genIds[i], 0);
                    return lp;
                }
            }
            if (i == 999)       // never true
                break;
            if (!g_genBtnText1) {
                if (!g_genBtnText2) {
                    goto m1;
                }
                goto no;
            }
        }
        case 100:
            EndDialog(hwnd, 1);
            break;
        case 101:
        no:
            EndDialog(hwnd, 0);
            break;
        case 2:                 // IDCANCEL
            TBPlaySound(0xbcb, 0, 100, 0, 0, -1);
            if (!g_genBtnText1 && !g_genBtnText2)
                EndDialog(hwnd, -1);
            else if (g_genBtnText2)
                EndDialog(hwnd, 0);
            else
                EndDialog(hwnd, 1);
            break;
        }
        return lp;
    case 0x2403:                // idle tick
        if (g_genTimeout && timeGetTime() > g_genTimeout) {
            g_demoMode = true;
            EndDialog(hwnd, 1);
        }
        break;
    }
    return TBDefDlgProc(hwnd, msg, wp, lp);
}

// Generic interface draw/click procs (Ghidra missed these; reached via TBSetItemProcs).
TBHotspot* g_genButtons[];      // 0x0046d868
int g_genCount;                 // 0x00476cd4
int g_genClicked;               // 0x00476cd8
int g_genArmed;                 // 0x00476d30
GenArea* g_genArea;             // 0x00476e68
int g_genFormat;                // 0x00476e58
const char* g_genText;          // 0x00476ccc
const char* g_genBtnText1;      // 0x00476cc8
const char* g_genBtnText2;      // 0x00476cac
const char* g_genBtnText3;      // 0x00476dfc

#pragma inline_depth(0)  // DECOMP: the original calls PBText::PBText out of line here
// Draw proc for the box: background frame, button plates (frame 2 for the first, 1 for the rest),
// then the message text with a shadow.
// FUNCTION: PINBALL 0x0040a300
void __fastcall GenericDrawBg(TBItem* item)
{
    g_genericBuf->Blit(g_genericImg->GetFrame(0), 0, 0, 0);
    for (int i = 0; i < g_genCount; i++) {
        TBHotspot* h = g_genButtons[i];
        short* f = g_genericImg->GetFrame((i == 0) + 1);
        g_genericBuf->Blit(f, h->rect.x, h->rect.y, 0);
    }
    static PBText s_text;
    s_text.font = g_genericFont;
    s_text.x = g_genArea->x + item->rect.x;
    s_text.y = g_genArea->y + item->rect.y;
    s_text.w = g_genArea->w;
    s_text.h = g_genArea->h;
    s_text.format = g_genFormat;
    s_text.text = g_genText;
    TBSetColorRGB(g_genericBuf, 0x1108441);
    s_text.Draw();
    s_text.x -= 2;
    s_text.y -= 2;
    TBSetColorRGB(g_genericBuf, 0x17fe0bd);
    s_text.Draw();
}

// FUNCTION: PINBALL 0x0040a460
// SYMBOL: _$E25

// FUNCTION: PINBALL 0x0040a470
UINT __fastcall GenericNoClick(TBItem* item, UINT flags)
{
    return 0x200;
}

// FUNCTION: PINBALL 0x0040a480
void __fastcall GenericDrawButton(TBItem* item)
{
    UINT color;
    static PBText s_btn;
    switch (item->type) {       // button state: 0 normal, 1 hover, 2 pressed
    case 0:
        color = 0x17fffff;
        break;
    case 1:
        color = 0x17fe0bd;
        break;
    case 2:
        color = 0x103e022;
        break;
    }
    g_genericBuf->PresentXY(item->rect.x, item->rect.y, item->rect.w, item->rect.h, 1);
    s_btn.font = g_genericFont20;
    s_btn.x = item->rect.x;
    s_btn.y = item->rect.y;
    s_btn.w = item->rect.w;
    s_btn.h = item->rect.h;
    s_btn.format = 0x26;
    if (item == (TBItem*)&g_genBtn1)
        s_btn.text = g_genBtnText1;
    if (item == (TBItem*)&g_genBtn2)
        s_btn.text = g_genBtnText2;
    if (item == (TBItem*)&g_genBtn3)
        s_btn.text = g_genBtnText3;
    TBBuffer* prev = TBSetCurrentBuffer(g_genericBuf);
    int x = s_btn.x;
    int y = s_btn.y - 2;
    // three shadow copies around the label, then the label in the state colour
    TBSetColorRGB(g_genericBuf, 0x1108441);
    s_btn.x = x;
    s_btn.y = y - 1;
    s_btn.Draw();
    s_btn.x = x - 1;
    s_btn.y = y + 2;
    s_btn.Draw();
    s_btn.x = x + 1;
    s_btn.y = y + 2;
    s_btn.Draw();
    TBSetColorRGB(g_genericBuf, color);
    s_btn.x = x;
    s_btn.y = y;
    s_btn.Draw();
    TBSetCurrentBuffer(prev);
}

#pragma inline_depth()
// FUNCTION: PINBALL 0x0040a620
// SYMBOL: _$E27

// Click proc for the box buttons: tracks hover/pressed state in m_24 and returns 0x200 when the
// button is released over itself (the click), 0x100 while it holds the focus.
// FUNCTION: PINBALL 0x0040a630
UINT __fastcall GenericButtonClick(TBItem* item, UINT flags)
{
    int buttons = g_tbMouseLeft;
    if (!g_genClicked && buttons)
        return 0;
    g_genClicked = 1;
    int old = item->type;
    // DECOMP: the original reuses the flags parameter as the "mouse inside" flag (edx); when
    // !g_mouseValid the incoming flags value stands in for it.
    if (g_mouseValid) {
        if (g_mouseBuffer == item->buffer && g_mouseX >= item->rect.x
            && g_mouseX < item->rect.x + item->rect.w && g_mouseY >= item->rect.y
            && g_mouseY < item->rect.y + item->rect.h)
            flags = 1;
        else
            flags = 0;
    }
    TBItem* focus = g_focusItem;
    if (buttons)
        g_genArmed = 0;
    else if (flags) {
        if (item == focus)
            g_genArmed = 1;
    } else if (item == focus)
        flags = g_genArmed;     // hover = inside, or the focused button still armed
    if (!flags) {
        item->type = 0;
        if (item == g_focusItem && !g_tbMouseLeft)
            g_focusItem = 0;
    } else {
        if (item == focus) {
            item->type = 2;
            if (!g_tbMouseLeft) {
                item->type = 0;
                item->dirty = 1;
                g_focusItem = 0;
                return 0x200;
            }
        } else if (!buttons) {
            item->type = 1;
        } else if (buttons & 2) {   // pressed on it: take the focus
            TBPlaySound(0xbcb, 0, 100, 0, 0, -1);
            g_focusItem = item;
        }
    }
    if (old != item->type)
        item->dirty = 1;
    return item == g_focusItem ? 0x100 : 0;
}

// FUNCTION: PINBALL 0x0040a780
// SYMBOL: ??0PBText@@QAE@PAVTBFont@@@Z
// DECOMP: out-of-line copy of the inline PBText ctor, emitted by the inline_depth(0) block above.

// FUNCTION: PINBALL 0x0040a7a0
TBHotspot::TBHotspot()
{
    for (int i = 0; i < 15; i++)
        m_14[i] = 0;
}

HighScoreTable g_highScores;
// FUNCTION: PINBALL 0x0040a7d0
// SYMBOL: _$E29
// FUNCTION: PINBALL 0x0040a7e0
// SYMBOL: _$E28
HighScoreTable g_highScores2;
// FUNCTION: PINBALL 0x0040a800
// SYMBOL: _$E32
// FUNCTION: PINBALL 0x0040a810
// SYMBOL: _$E31
PlayTimes g_playTimes;
// FUNCTION: PINBALL 0x0040a830
// SYMBOL: _$E35
// FUNCTION: PINBALL 0x0040a840
// SYMBOL: _$E34

// Play-time bookkeeping stored with a high score: 1 = start, 2/3 = accumulate the current time
// into a/b, 4 = store a random value.
// FUNCTION: PINBALL 0x0040a860
void __fastcall PlayTimer(int op)
{
    DWORD now = timeGetTime();
    switch (op) {
    case 1:
        g_playTimes.start = now;
        break;
    case 2:
        g_playTimes.a += now;
        break;
    case 3:
        g_playTimes.b += now;
        break;
    case 4:
        g_playTimes.rnd = g_random.Next();
        break;
    }
}

// End-of-game check for player pl: score (against the 5th entry of the list for the current
// settings preset; GetTableIndex gives 0-2 for the presets, 3 for custom settings),
// most brass rings, ride photos and thrill points. Shows a box per record, saves the file if any
// were set. Skipped for invalid players and when g_restoredGame/g_cheated/g_noHighScores are set.
// FUNCTION: PINBALL 0x0040a8b0
bool __fastcall CheckHighScore(PBPlayer* pl)
{
    char buf[512];
    PlayTimer(3);
    PlayTimer(4);
    if (g_restoredGame)
        return false;
    if (g_cheated)
        return false;
    if (g_noHighScores)
        return false;
    if (!pl->IsValid())
        return false;
    bool got = false;
    LoadHighScores();
    SortHighScores();
    HighScore* e = &g_highScores.cat[GetTableIndex()][4];
    if (pl->score > e->score) {
        sprintf(buf, "%s:\n%s\n%s", pl->name, "You got a high score!", FormatNumber(pl->score));
        GenericInterface(buf, "OK", 0, 0, "VerdanaB18.TBF", 0x27);
        e->score = pl->score;
        e->level = g_gameNumBalls;
        e->lightsOut = (short)pl->lightsOut;
        e->times = g_playTimes;
        strncpy(e->name, pl->name, sizeof(e->name));
        SortHighScores();
        got = true;
    }
    if (g_highScores.ext[0].count < pl->brassRings) {
        sprintf(buf, "%s:\n%s\n(%s)", pl->name, "You got the most Brass Rings!", FormatNumber(pl->brassRings));
        GenericInterface(buf, "OK", 0, 0, "VerdanaB18.TBF", 0x27);
        g_highScores.ext[0].count = pl->brassRings;
        strncpy(g_highScores.ext[0].name, pl->name, sizeof(g_highScores.ext[0].name));
        got = true;
    }
    if (g_highScores.ext[1].count < pl->ridePhotos) {
        sprintf(buf, "%s:\n%s\n(%s)", pl->name, "You got the most Ride Photos!", FormatNumber(pl->ridePhotos));
        GenericInterface(buf, "OK", 0, 0, "VerdanaB18.TBF", 0x27);
        g_highScores.ext[1].count = pl->ridePhotos;
        strncpy(g_highScores.ext[1].name, pl->name, sizeof(g_highScores.ext[1].name));
        got = true;
    }
    if (g_highScores.ext[2].count < pl->thrillPoints) {
        sprintf(buf, "%s:\n%s\n(%s)", pl->name, "You got the most Thrill Points!", FormatNumber(pl->thrillPoints));
        GenericInterface(buf, "OK", 0, 0, "VerdanaB18.TBF", 0x27);
        g_highScores.ext[2].count = pl->thrillPoints;
        strncpy(g_highScores.ext[2].name, pl->name, sizeof(g_highScores.ext[2].name));
        got = true;
    }
    if (got) {
        SaveHighScores();
        g_newHighScore = true;
    }
    ClearHighScores();
    return got;
}

// Reads both tables from ThrillRideScores.dat; a missing or bad file is replaced with defaults.
// FUNCTION: PINBALL 0x0040ab50
void LoadHighScores()
{
    TBFile f;
    if (f.Open("ThrillRideScores.dat", "rb")) {
        if (CryptRead(&f, &g_highScores, sizeof(g_highScores), true)
            && CryptRead(&f, &g_highScores2, sizeof(g_highScores2), true))
            return;
        f.Close();
    }
    ResetHighScores();
    SaveHighScores();
}

// FUNCTION: PINBALL 0x0040ac00
void SaveHighScores()
{
    TBFile f;
    if (!f.Open("ThrillRideScores.dat", "wb"))
        TBMessage("Unable to save high scores", false);
    else if (!CryptWrite(&f, &g_highScores, sizeof(g_highScores), true))
        TBMessage("Unable to save high scores", false);
    else if (!CryptWrite(&f, &g_highScores2, sizeof(g_highScores2), true))
        TBMessage("Unable to save high scores", false);
    else
        f.Close();
}

// Wipes the in-memory tables (they are only loaded while a high-score screen or check needs them).
// FUNCTION: PINBALL 0x0040acd0
void __fastcall ClearHighScores()
{
    memset(&g_highScores, 0, sizeof(g_highScores));
    memset(&g_highScores2, 0, sizeof(g_highScores2));
}

int __cdecl CompareHighScores(const void* a, const void* b);

// FUNCTION: PINBALL 0x0040acf0
void SortHighScores()
{
    for (int c = 0; c < 4; c++)
        qsort(g_highScores.cat[c], 5, sizeof(HighScore), CompareHighScores);
}

// qsort callback: descending by score.
// FUNCTION: PINBALL 0x0040ad20
int __cdecl CompareHighScores(const void* a, const void* b)
{
    __int64 d = ((HighScore*)b)->score - ((HighScore*)a)->score;
    if (d < 0)
        return -1;
    if (d > 0)
        return 1;
    return 0;
}

// Default tables: each preset's list gets five canned names (strings 20063..20067) with descending
// scores; g_highScores2 (the net table) is filled with placeholder name/extra strings 20068/20069.
// FUNCTION: PINBALL 0x0040ad60
void ResetHighScores()
{
    int c, i;
    memset(&g_highScores, 0, sizeof(g_highScores));
    for (c = 0; c < 4; c++) {
        for (i = 0; i < 5; i++) {
            HighScore* e = &g_highScores.cat[c][i];
            e->score = 74070 + c * 11111 - i * 12345;   // 74070, 61725, ... for preset 0
            e->level = 5;
            strncpy(e->name, GetString(20063 + i), sizeof(e->name));
        }
    }
    g_highScores.ext[0].count = 1;
    g_highScores.ext[1].count = 1;
    g_highScores.ext[2].count = 1;
    strncpy(g_highScores.ext[0].name, GetString(20063), sizeof(g_highScores.ext[0].name));
    strncpy(g_highScores.ext[1].name, GetString(20063), sizeof(g_highScores.ext[1].name));
    strncpy(g_highScores.ext[2].name, GetString(20063), sizeof(g_highScores.ext[2].name));
    memset(&g_highScores2, 0, sizeof(g_highScores2));
    char* name = GetString(20068);
    char* extra = GetString(20069);
    for (c = 0; c < 4; c++) {
        for (i = 0; i < 5; i++) {
            strncpy(g_highScores2.cat[c][i].name, name, sizeof(g_highScores2.cat[c][i].name));
            strncpy(g_highScores2.cat[c][i].extra, extra, sizeof(g_highScores2.cat[c][i].extra));
        }
    }
    strncpy(g_highScores2.ext[0].name, name, sizeof(g_highScores2.ext[0].name));
    strncpy(g_highScores2.ext[0].extra, extra, sizeof(g_highScores2.ext[0].extra));
    strncpy(g_highScores2.ext[1].name, name, sizeof(g_highScores2.ext[1].name));
    strncpy(g_highScores2.ext[1].extra, extra, sizeof(g_highScores2.ext[1].extra));
    strncpy(g_highScores2.ext[2].name, name, sizeof(g_highScores2.ext[2].name));
    strncpy(g_highScores2.ext[2].extra, extra, sizeof(g_highScores2.ext[2].extra));
}

TBFont* g_hsFont24;
TBFont* g_hsFont44;
TBFont* g_hsFont22a;
TBFont* g_hsFont22b;
TBFont* g_hsFont28;
TBFont* g_hsFont18a;
TBFont* g_hsFont18b;
TBFont* g_hsFont18c;

// High-score screens entry point: loads fonts and scores, then flips between the local screen
// and the net screen (return 1 = show the other one) until one returns 0.
// FUNCTION: PINBALL 0x0040aee0
void HighScores()
{
    if (!g_hsFont24)
        g_hsFont24 = TBLoadFont("VerdanaB24.TBF");
    if (!g_hsFont44)
        g_hsFont44 = TBLoadFont("VerdanaB44.TBF");
    if (!g_hsFont22a)
        g_hsFont22a = TBLoadFont("VerdanaB22.TBF");
    if (!g_hsFont22b)
        g_hsFont22b = TBLoadFont("VerdanaB22.TBF");
    if (!g_hsFont28)
        g_hsFont28 = TBLoadFont("VerdanaB28.TBF");
    if (!g_hsFont18a)
        g_hsFont18a = TBLoadFont("VerdanaB18.TBF");
    if (!g_hsFont18b)
        g_hsFont18b = TBLoadFont("VerdanaB18.TBF");
    if (!g_hsFont18c)
        g_hsFont18c = TBLoadFont("VerdanaB18.TBF");
    LoadHighScores();
    int r = HighScoreScreen();
    while (r != 0) {
        if (r == 1)
            r = NetScoreScreen();
        else
            r = HighScoreScreen();
    }
    ClearHighScores();
    if (g_hsFont24)
        g_hsFont24->Release();
    if (g_hsFont44)
        g_hsFont44->Release();
    if (g_hsFont22a)
        g_hsFont22a->Release();
    if (g_hsFont22b)
        g_hsFont22b->Release();
    if (g_hsFont28)
        g_hsFont28->Release();
    if (g_hsFont18a)
        g_hsFont18a->Release();
    if (g_hsFont18b)
        g_hsFont18b->Release();
    if (g_hsFont18c)
        g_hsFont18c->Release();
    g_hsFont24 = 0;
    g_hsFont44 = 0;
    g_hsFont22a = 0;
    g_hsFont22b = 0;
    g_hsFont28 = 0;
    g_hsFont18a = 0;
    g_hsFont18b = 0;
    g_hsFont18c = 0;
}

// Marquee line idx (0-3 = top score of each preset's list, 4-6 = rings/photos/thrills record) from the
// local or net table. Appends it to out if out is non-null; returns false if the entry is empty.
// FUNCTION: PINBALL 0x0040b070
bool __fastcall GetScoreLine(char* out, int net, int idx)
{
    HighScoreTable* t = net ? &g_highScores2 : &g_highScores;
    switch (idx) {
    case 0:
    case 1:
    case 2:
    case 3: {
        HighScore* e = t->cat[idx];
        if (e->score == 0)
            return false;
        if (out)
            strcat(out, TBSprintf("  %s  %s", e->name, FormatNumber(e->score)));
        break;
    }
    case 4:
        if (!t->ext[0].count)
            return false;
        if (out)
            strcat(out, TBSprintf("  %s  %d", t->ext[0].name, t->ext[0].count));
        break;
    case 5:
        if (!t->ext[1].count)
            return false;
        if (out)
            strcat(out, TBSprintf("  %s  %d", t->ext[1].name, t->ext[1].count));
        break;
    case 6:
        if (!t->ext[2].count)
            return false;
        if (out)
            strcat(out, TBSprintf("  %s  %d", t->ext[2].name, t->ext[2].count));
        break;
    }
    return true;
}

char* g_marqueeSep = "                    ";  // 0x0046d980
TBBuffer* g_marqueeBuf;     // 0x00477f60
int g_marqueePos;           // 0x00477f64
void __fastcall SetMarquee(const char* text, const char* font);

// Builds the scrolling dot-matrix marquee from the score records, each prefixed with one of
// three random captions from MARQUEE.TBT (ids 12012 + 3*line).
// FUNCTION: PINBALL 0x0040b190
void __fastcall BuildMarquee(int net)
{
    char buf[1024];
    memset(buf, 0, sizeof(buf));
    TBLoadText(12000, "MARQUEE.TBT", 0);
    for (int i = 0; i < 7; i++) {
        if (GetScoreLine(0, net, i)) {
            strcat(buf, TBGetText(12012 + i * 3 + g_random.Rand(3)));
            GetScoreLine(buf, net, i);
            strcat(buf, g_marqueeSep);
        }
    }
    TBFreeText(12000);
    SetMarquee(buf, "DotMatrix.tbf");
}

// Renders text into an 8-bit, 20-pixel-high strip (at least 500 wide) that the menu scrolls.
// text == 0 just frees it.
// FUNCTION: PINBALL 0x0040b290
void __fastcall SetMarquee(const char* text, const char* font)
{
    if (g_marqueeBuf)
        delete g_marqueeBuf;
    g_marqueeBuf = 0;
    if (text) {
        TBFont* f = TBLoadFont(font);
        int w = f->TextWidth(text, -1, 1);
        if (w < 500)
            w = 500;
        g_marqueeBuf = new TBBuffer(w, 20, 8, 1);
        g_marqueeBuf->Clear(0);
        g_marqueeBuf->SetColor(1);
        f->DrawText(g_marqueeBuf, text, 0, 2, -1);
        f->Release();
        g_marqueePos = 999999;  // restart the scroll
    }
}

TBBuffer* g_hsBuffer;   // 0x00477f38

// Draws text into button id on the high-score buffer: redraws the background of the parent
// group item (id rounded down to a multiple of 100), then a shadow and the text.
// align: 0 centre, 1 left, 2 right. shadow != 0 keeps the current colour instead of green.
// FUNCTION: PINBALL 0x0040b380
void __fastcall DrawBoxText(const char* text, int id, TBFont* font, TBBuffer* unused, int align, int shadow)
{
    TBGetButton(id);
    TBRect r;
    TBRect ts;
    TBRect clip;
    TBGetItemRect(id, &r);
    ts.w = font->TextWidth(text, -1, 1) + 3;
    ts.h = font->TextHeight(text, -1);
    g_hsBuffer->GetClipRect(&clip);
    g_hsBuffer->SetClipRect(&r);
    {
        TBRect br;
        int grp = id - id % 100;
        TBGetItemRect(grp, &br);
        TBImage* img = TBGetItemImage(grp);
        if (img)
            img->Draw(0, br.x, br.y, 0);
    }
    int y = (r.h - ts.h) / 2 + r.y;
    int x;                      // DECOMP: unset for other align values, as in the original
    switch (align) {
    case 0:
        x = (r.w - ts.w) / 2 + r.x;
        break;
    case 1:
        x = r.x;
        break;
    case 2:
        x = r.w - ts.w + r.x;
        break;
    }
    UINT old = g_tbCurBuffer->m_color;
    TBSetColorRGB(g_tbCurBuffer, 0x1000000);
    font->DrawText(g_hsBuffer, text, x + 1, y + 2, -1);
    if (!shadow)
        TBSetColorRGB(g_tbCurBuffer, 0x103e022);
    else
        g_tbCurBuffer->SetColor(old);
    font->DrawText(g_hsBuffer, text, x, y, -1);
    g_tbCurBuffer->Present(&r, 1);
    g_hsBuffer->SetClipRect(&clip);
}
