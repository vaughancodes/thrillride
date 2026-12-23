#include "pinball/pbint.h"
#include "pinball/pbint_screens.h"
#include <stdio.h>
#include <string.h>

// Table hint screen ("TblHelp.TBI"): a picture of the table where hovering over a feature
// highlights it and pops up a caption. Per-table files: <table>HintBG.tbb (background),
// <table>Hint.tbb (one highlight image per feature), <table>Hint.bmp (24-bit 800x600 hit map:
// each feature is painted in its own key colour), <table>Hint.tbt (texts, see HintParseLine).

// Item proc for the hint screen: only consumes item notifications.
// FUNCTION: PINBALL 0x0040c930
int __stdcall HintProc(HWND hwnd, int msg, int id, int p4)
{
    return msg == 0x2400;
}

// Runs the hint screen for table (file prefix) until a mouse button or key is pressed.
// FUNCTION: PINBALL 0x0040c950
void __fastcall HintScreen(const char* table)
{
    int last = -999;            // feature drawn last time (-1 = none), forces the first draw
    TBSetCursor(-5, -1);
    TBInterface* ifc = new TBInterface;
    if (!ifc->Load("TblHelp.TBI", 0))
        TBError(false, true, "D:\\PB\\GAME\\SOURCE\\pbinthint.cpp", 166, 0);
    PBInit_MountVolume("TBLHINT", g_bitDepth, 0x98c53e);   // 0x98c53e: volume tag, removed at the end
    TBLoadText(9000, TBSprintf("%sHint.tbt", table), 0);
    TBImageRes* bg = (TBImageRes*)TBLoadImage(TBSprintf("%sHintBG.tbb", table), 0x5a);
    TBImageRes* img = (TBImageRes*)TBLoadImage(TBSprintf("%sHint.tbb", table), 0x5a);
    TBFont* font18 = TBLoadFont("VerdanaB18.tbf");
    TBFont* font28 = TBLoadFont("VerdanaB28.tbf");
    TBPalette* pal = new TBPalette(TBSprintf("%sHint.pal", table), false);
    BYTE* bmp = (BYTE*)ResLoad(TBSprintf("%sHint.bmp", table), true);
    PBPauseTimers();
    g_backBuf->SetWindow(0);
    ifc->Show();
    ifc->SetPos((800 - ifc->m_width) / 2, (600 - ifc->m_height) / 4);
    TBWinBuffer* buf = new TBWinBuffer(800, 600, g_bitDepth, 1);
    buf->SetWindow(g_hwnd);
    g_overlayBuf = buf;
    ifc->SetBuffer(buf);
    TBSetCurrentBuffer(buf);
    buf->SetPalette(pal);
    buf->V10(0);
    buf->SetFlags(0x10);
    DrawWallpaper(ifc);
    SetFocus(g_hwnd);
    SetFocus(g_hwnd);
    int oldProc = SetScreenHook((int)HintProc);
    TBFlushInput();
    TBHotspotDispatch(0);
    TBHotspotRedraw(0, 0);
    g_demoTime = 0;
    int result = 0;
    bool shown = false;
    PBWaitForSounds();
    while (true) {
        if (!TBEndDialog(-0x22, 1) || g_tbMouseLeft || g_tbKeyCode)
            break;
        if (g_exitCode == 1) {
            result = -1;
            break;
        }
        TBFlushInput();
        HandleDialogKeys();
        TBHotspotDispatch(0);
        TBHotspotRedraw(0, 0);
        PBReadControls(false);
        PBInit_UpdateSound();
        int mx;
        UINT r, g, b;
        int my;
        TBBuffer* over = TBGetLiveMouse(&mx, &my);
        int hit = -1;
        if (over == buf) {
            HintGetPixel(bmp, mx, my, &r, &g, &b);
            // find the feature whose key colour is under the mouse; texts for feature i are
            // 9014+3i (parameters), 9015+3i (title), 9016+3i (caption)
            for (int i = 0; i < img->count; i++) {
                char* line = TBGetText(i * 3 + 0x2336);
                if (line) {
                    int cv[10];
                    HintParseLine(line, cv);
                    if (cv[7] == r && cv[8] == g && cv[9] == b) {
                        hit = i;
                        break;
                    }
                }
            }
        }
        TBSetCursor(hit >= 0, 0);   // hand cursor over a feature
        if (hit != last) {
            last = hit;
            buf->Clear(TBMapColor(buf, 0x1000000));
            buf->Blit(bg->frames, 0, 0, 0);
            if (hit >= 0) {
                TBPoint p = img->pos[hit];
                buf->Blit(&img->frames[hit], p.x, p.y, 0);
                TBPlaySound(0xbca, 0, 100, false, false, -1);
            }
            char* params = TBGetText(hit * 3 + 0x2336);
            char* title = TBGetText(hit * 3 + 0x2337);
            char* caption = TBGetText(hit * 3 + 0x2338);
            if (params && caption && *caption) {
                int v[10];
                HintParseLine(params, v);
                if (v[6] > 0) {     // feature has its own music cue
                    PBInit_FlushMusic();
                    PBQueueMusic(v[6], 0, -1);
                }
                static PBText s_text;
                if (title && strlen(title)) {     // title along the bottom of the screen
                    s_text.font = font28;
                    s_text.w = 0x28a;
                    s_text.h = 0x30;
                    s_text.text = title;
                    s_text.format = 0x26;
                    s_text.x = 0x98;
                    s_text.y = 0x229;
                    buf->SetColor(TBMapColor(buf, 0x1000000));
                    s_text.Draw();
                    s_text.x -= 2;
                    s_text.y -= 3;
                    buf->SetColor(TBMapColor(buf, 0x17fe0bd));
                    s_text.Draw();
                }
                PBFixDecimalPoint(caption);
                s_text.font = font18;
                s_text.x = v[0];
                s_text.y = v[1];
                s_text.w = v[2];
                s_text.h = v[3];
                s_text.text = caption;
                s_text.format = 0x27;
                // grow the caption box from min (v[2],v[3]) towards max (v[4],v[5]) in 1/20
                // steps until the text fits, then centre it on (v[0],v[1]) and keep it on screen
                for (;;) {
                    int ew = 0, eh = 0;
                    s_text.GetExtent(&ew, &eh);
                    if (eh < s_text.h && ew < s_text.w)
                        break;
                    s_text.w += (v[4] - v[2]) / 20 + 1;
                    s_text.h += (v[5] - v[3]) / 20 + 1;
                    if (s_text.w > v[4])
                        s_text.w = v[4];
                    if (s_text.h > v[5])
                        s_text.h = v[5];
                }
                s_text.x -= s_text.w / 2;
                s_text.y -= s_text.h / 2;
                if (s_text.x < 20)
                    s_text.x = 20;
                if (s_text.y < 10)
                    s_text.y = 10;
                if (s_text.x > buf->m_width - s_text.w - 20)
                    s_text.x = buf->m_width - s_text.w - 20;
                if (s_text.y > buf->m_height - s_text.h - 10)
                    s_text.y = buf->m_height - s_text.h - 10;
                HintDarken(buf, s_text.x - 10, s_text.y - 5, s_text.w + 20, s_text.h + 10);
                buf->SetClipRect(0, 0, 800, 600);
                s_text.x += 2;
                s_text.y += 2;
                buf->SetColor(TBMapColor(buf, 0x1000000));
                s_text.Draw();
                s_text.y -= 2;
                s_text.x -= 2;
                buf->SetColor(TBMapColor(buf, 0x17fffff));
                s_text.Draw();
            }
        }
        if (!shown) {
            shown = true;
            SetFadeImage(2, (TBResource*)buf);
            PBFadeScreen(buf, false, 0.0f);
            TBPlaySound(0xbc6, 0, 100, false, false, -1);
        }
        buf->V48(1);
        if (g_fullScreen)
            UpdateMenuBar();
        TBSetCursor(-1, -1);
        TBSetCursor(0, 0);
    }
    TBPlaySound(0xbc6, 0, 100, false, false, -1);
    SetFadeImage(1, (TBResource*)buf);
    g_backBuf->SetWindow(g_hwnd);
    g_overlayBuf = 0;
    delete ifc;
    if (buf)
        delete buf;
    font18->Release();
    font28->Release();
    img->Release();
    bg->Release();
    if (pal)
        delete pal;
    ResFree(bmp);
    TBFreeText(9000);
    TBRemoveVolumes(0x98c53e);
    SetScreenHook(oldProc);
    g_demoTime = 0;
    TBSetCursor(0, -1);
    SetFocus(g_tbHwnd);
    PBPauseTimers();
    PBWaitForSounds();
    if (result == -1)
        PBQuit();
}

// Parses a hint parameter line "x;y; minW;minH; maxW;maxH; music; r;g;b" into v[0..9].
// Missing fields stay -1.
// FUNCTION: PINBALL 0x0040d2a0
void __fastcall HintParseLine(const char* line, int* v)
{
    int extra = 12345678;
    for (int i = 0; i < 10; i++)
        v[i] = -1;
    sscanf(line, "%d;%d; %d;%d; %d;%d; %d; %d;%d;%d %d", &v[0], &v[1], &v[2], &v[3], &v[4], &v[5],
           &v[6], &v[7], &v[8], &v[9], &extra);
}

// Reads pixel (x,y) of the hit-map .bmp image in memory (24-bit, bottom-up, assumed 800x600).
// Returns 0x100 in each channel when outside the image, which no key colour can match.
// FUNCTION: PINBALL 0x0040d300
void __fastcall HintGetPixel(BYTE* bmp, int x, int y, UINT* r, UINT* g, UINT* b)
{
    bmp += sizeof(BITMAPFILEHEADER);
    BITMAPINFOHEADER* bih = (BITMAPINFOHEADER*)bmp;
    bmp += sizeof(BITMAPINFOHEADER);
    *b = 0x100;
    *g = 0x100;
    *r = 0x100;
    if (x >= 0 && x < bih->biWidth && y >= 0 && y < bih->biHeight) {
        int i = (599 - y) * 800 + x;
        *r = bmp[i * 3 + 2];
        *g = bmp[i * 3 + 1];
        *b = bmp[i * 3];
    }
}

struct PixRGB {
    BYTE r, g, b;
};

// Darkens a rectangle behind the caption. 16-bit: each RGB555 pixel scaled to 1/4 brightness.
// 8-bit: fill with black using buffer flag 4 instead.
// FUNCTION: PINBALL 0x0040d380
void __fastcall HintDarken(TBBuffer* buf, int x, int y, int w, int h)
{
    if (g_bitDepth == 8) {
        buf->SetClipRect(x, y, w, h);
        buf->SetFlags(4);
        buf->Clear(TBMapColor(buf, 0x1000000));
        buf->ClearFlags(4);
        buf->SetClipRect(0, 0, 800, 600);
        return;
    }
    for (int j = 0; j < h; j++) {
        WORD* p = (WORD*)((y + j) * buf->m_pitch + buf->m_bpp * x + buf->m_bits);
        for (int i = w; i > 0; i--) {
            WORD v = *p;
            PixRGB c;
            c.r = (BYTE)(v >> 10) << 3;
            c.g = (BYTE)(v >> 5) << 3;
            c.b = (BYTE)v << 3;
            c.r = (c.r * 4) / 16;
            c.g = (c.g * 4) / 16;
            c.b = (c.b * 4) / 16;
            *p++ = (WORD)((((WORD)c.r & ~7) << 5 | ((WORD)c.g & ~7)) << 2 | (c.b >> 3));
        }
    }
}

// atexit stub for HintScreen's function-local `static PBText s_text` (empty dtor, jmp 0x402040).
// FUNCTION: PINBALL 0x0040d4e0
// SYMBOL: _$E2
