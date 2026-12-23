// Window/app glue (buffer window scrolling and sizing, dialog templates, WinMain, the message
// pump) followed by TBFont: bitmap fonts ("TBF:" chunk files) and their glyph blitters.
#include "toolbox/tbfileread.h"
#include <windows.h>
#include <mmsystem.h>
#include "toolbox/tbwindow.h"
#include "toolbox/tbstring.h"
#include "toolbox/tbfont.h"
#include "toolbox/tbbfile.h"

// Minimal view of the game's TBBuffer ring (include/pinball/tbbuffer.h).
class TBBufferView {
public:
    virtual ~TBBufferView();
    int SetFont(TBFont* f);   // 0x0041af20 (+0x5c font)
    int m_valid;              // +0x04
    TBBufferView* m_next;     // +0x08
    char pad0c[0x50];
    TBFont* m_font;           // +0x5c
};
extern TBBufferView* g_tbCurBuffer;  // 0x0047b120

// Minimal view of TBWinBuffer (F2 / include/pinball/pbint.h): a TBBuffer bound to a window.
class TBWinBuffer {
public:
    virtual ~TBWinBuffer();
    virtual void Invalidate(int* rect);                       // 1
    static TBWinBuffer* __fastcall FromWindow(HWND hwnd);     // 0x00439820
    void SetOrigin(int x, int y);                             // 0x0041af40 (TBBuffer)
    char pad04[0x2c];
    int m_width;          // +0x30
    int m_height;         // +0x34
    int m_bpp;            // +0x38
    int m_originX;        // +0x3c
    int m_originY;        // +0x40
    unsigned int m_color; // +0x44
    unsigned int m_flags; // +0x48 (0x40: scaled to the window)
};

static int s_clientH;     // 0x489b18
static int s_clientW;     // 0x489b20
static int s_inSize;      // 0x489b40

// Scrolls a buffer window. flags: 1/2 = set x/y, 4/8 = absolute x/y, 0x10 = keep scroll ranges.
// FUNCTION: PINBALL 0x00435310
void __fastcall TBWindowScroll(HWND hwnd, unsigned int flags, int dx, int dy)
{
    TBWinBuffer* buf = TBWinBuffer::FromWindow(hwnd);
    if (!buf)
        return;
    int x = buf->m_originX;
    int y = buf->m_originY;
    int maxX, maxY;
    RECT r;
    if (flags & 0x10) {
        int minPos;
        GetScrollRange(hwnd, SB_HORZ, &minPos, &maxX);
        GetScrollRange(hwnd, SB_VERT, &minPos, &maxY);
    } else {
        RECT rc;
        GetClientRect(hwnd, &rc);
        maxX = buf->m_width - rc.right;
        maxY = buf->m_height - rc.bottom;
    }
    if (flags & 4)
        dx -= x;
    else if (!(flags & 1))
        dx = 0;
    if (flags & 8)
        dy -= y;
    else if (!(flags & 2))
        dy = 0;
    SetScrollRange(hwnd, SB_HORZ, 0, maxX < 0 ? 0 : maxX, FALSE);
    x += dx;
    if (x > maxX) {
        dx += maxX - x;
        x = maxX;
    }
    if (x < 0) {
        dx -= x;
        x = 0;
    }
    SetScrollRange(hwnd, SB_VERT, 0, maxY < 0 ? 0 : maxY, FALSE);
    y += dy;
    if (y > maxY) {
        dy += maxY - y;
        y = maxY;
    }
    if (y < 0) {
        dy -= y;
        y = 0;
    }
    buf->SetOrigin(x, y);
    SetScrollPos(hwnd, SB_HORZ, x, dx != 0);
    SetScrollPos(hwnd, SB_VERT, y, dy != 0);
    if (dx || dy) {
        for (HWND child = GetWindow(hwnd, GW_CHILD); child; child = GetWindow(child, GW_HWNDNEXT)) {
            GetWindowRect(child, &r);
            ScreenToClient(hwnd, (POINT*)&r.left);
            ScreenToClient(hwnd, (POINT*)&r.right);
            MoveWindow(child, r.left - dx, r.top - dy, r.right - r.left, r.bottom - r.top, TRUE);
        }
        InvalidateRect(hwnd, 0, FALSE);
        UpdateWindow(hwnd);
    }
}

// WM_SIZE handler for buffer windows.
// FUNCTION: PINBALL 0x00435500
BOOL __fastcall TBWindowOnSize(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    if (msg != WM_SIZE)
        return FALSE;
    if (wParam != SIZE_MAXIMIZED && wParam != SIZE_RESTORED)
        return FALSE;
    WINDOWPLACEMENT wp;
    RECT rc;
    TBWinBuffer* buf = TBWinBuffer::FromWindow(hwnd);
    if (!buf)
        return FALSE;
    if (buf->m_flags & 0x40) {
        int r[4];
        r[2] = buf->m_width;
        r[3] = buf->m_height;
        r[0] = 0;
        r[1] = 0;
        buf->Invalidate(r);
        return FALSE;
    }
    s_clientW = LOWORD(lParam);
    s_clientH = HIWORD(lParam);
    if (s_inSize) {
        SetScrollRange(hwnd, SB_HORZ, 0, buf->m_width - s_clientW, FALSE);
        SetScrollRange(hwnd, SB_VERT, 0, buf->m_height - s_clientH, FALSE);
        return TRUE;
    }
    int minPos, maxPos;
    int cx = GetSystemMetrics(SM_CXVSCROLL);
    GetScrollRange(hwnd, SB_VERT, &minPos, &maxPos);
    if (maxPos && s_clientW + cx >= buf->m_width)
        s_clientW = buf->m_width;
    s_inSize++;
    SetScrollRange(hwnd, SB_HORZ, 0, buf->m_width - s_clientW, FALSE);
    s_inSize--;
    int cy = GetSystemMetrics(SM_CYHSCROLL);
    GetScrollRange(hwnd, SB_HORZ, &minPos, &maxPos);
    if (maxPos && s_clientH + cy >= buf->m_height)
        s_clientH = buf->m_height;
    s_inSize++;
    SetScrollRange(hwnd, SB_VERT, 0, buf->m_height - s_clientH, FALSE);
    TBWindowScroll(hwnd, 0x1c, buf->m_originX, buf->m_originY);
    s_inSize--;
    if (wParam == SIZE_MAXIMIZED && IsChild(TBWindow::s_parent, hwnd)) {
        if (GetWindowPlacement(hwnd, &wp)) {
            GetWindowRect(hwnd, &rc);
            wp.showCmd = SW_SHOWNORMAL;
            wp.rcNormalPosition.right = wp.rcNormalPosition.left + (rc.right - rc.left);
            wp.rcNormalPosition.bottom = wp.rcNormalPosition.top + (rc.bottom - rc.top);
            SetWindowPlacement(hwnd, &wp);
        }
    }
    return TRUE;
}

// WM_GETMINMAXINFO handler: limits the window to the buffer size.
// FUNCTION: PINBALL 0x00435740
BOOL __fastcall TBWindowOnMinMax(HWND hwnd, UINT msg, WPARAM wParam, MINMAXINFO* mmi)
{
    if (!hwnd || msg != WM_GETMINMAXINFO || !mmi)
        return FALSE;
    TBWinBuffer* buf = TBWinBuffer::FromWindow(hwnd);
    if (!buf || (buf->m_flags & 0x40))
        return FALSE;
    int w = buf->m_width;
    int h = buf->m_height;
    w += GetSystemMetrics(SM_CXFRAME) * 2;
    h += GetSystemMetrics(SM_CYFRAME) * 2;
    if (GetWindowLongA(hwnd, GWL_STYLE) & WS_CAPTION)
        h += GetSystemMetrics(SM_CYCAPTION);
    if (!GetParent(hwnd) && GetMenu(hwnd))
        h += GetSystemMetrics(SM_CYMENU) + GetSystemMetrics(SM_CYBORDER);
    mmi->ptMaxTrackSize.x = w;
    mmi->ptMaxTrackSize.y = h - 1;
    if (IsChild(TBWindow::s_parent, hwnd)) {
        WINDOWPLACEMENT wp;
        if (GetWindowPlacement(hwnd, &wp)) {
            mmi->ptMaxPosition.x = wp.rcNormalPosition.left;
            mmi->ptMaxPosition.y = wp.rcNormalPosition.top;
        }
    }
    return TRUE;
}

// Builds an in-memory DLGTEMPLATE (pixel coordinates converted to dialog units).
// FUNCTION: PINBALL 0x00435830
DLGTEMPLATE* __fastcall TBMakeDialogTemplate(const char* title, DWORD style, int x, int y, int w,
                                             int h)
{
    short* t = (short*)TBMemAlloc(0x200, 1);
    if (!t)
        return 0;
    style |= 0x92000001;
    LONG units = GetDialogBaseUnits();
    w = (w * 4 + LOWORD(units) - 1) / LOWORD(units);
    x = x * 4 / LOWORD(units);
    short* p = t;
    *p++ = LOWORD(style);
    *p++ = HIWORD(style);
    units = HIWORD(units);
    *p++ = 0;
    *p++ = 0;
    *p++ = 0;
    *p++ = (short)x;
    *p++ = (short)(y * 8 / units);
    *p++ = (short)w;
    *p++ = (short)((h * 8 + units - 1) / units);
    *p++ = 0;
    *p++ = 0;
    if (title)
        while (*title)
            *p++ = *title++;
    *p = 0;
    return (DLGTEMPLATE*)t;
}

void __fastcall TBInputOnMessage(HWND wnd, UINT msg, WPARAM wp, LPARAM lp);  // 0x437af0 (TBInput::OnMessage)

// Subclass proc for Toolbox dialogs: forwards keys to the Toolbox key handler.
// FUNCTION: PINBALL 0x00435930
LRESULT CALLBACK TBStubDialogProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    switch (msg) {
    case WM_GETDLGCODE:
        return DLGC_WANTALLKEYS | DLGC_WANTCHARS;
    case WM_ACTIVATE: {
        ATOM a = FindAtomA("StubWnd");
        HWND focus = (HWND)GetPropA(hwnd, (LPCSTR)a);
        if (focus)
            SetFocus(focus);
        break;
    }
    case WM_SETFOCUS:
        if (!wParam)
            return 0;
        break;
    case WM_ACTIVATEAPP:
        TBParentWndProc(hwnd, WM_ACTIVATEAPP, wParam, lParam);
        break;
    case WM_KEYDOWN:
    case WM_KEYUP:
    case WM_CHAR:
    case WM_SYSKEYDOWN:
    case WM_SYSKEYUP:
    case WM_SYSCHAR:
        TBInputOnMessage(hwnd, msg, wParam, lParam);
        return 0;
    }
    ATOM atom = FindAtomA("ToolboxDefaultDialogProc");
    return CallWindowProcA((WNDPROC)GetPropA(hwnd, (LPCSTR)atom), hwnd, msg, wParam, lParam);
}

// Application entry: records the instance and show command, changes to the program's
// directory, parses the command line and runs the game.
int __fastcall TBGetDriveDir(int drive, char* out);          // 0x450940
BOOL __fastcall TBSetCurrentDir(const char* path);           // 0x4508d0
int __fastcall TBParseArgs(const char* cmdline);             // 0x44ce60
void __fastcall PBMainLoop();                                // 0x428cb0 (game)
void __fastcall PBQuit();                                    // 0x429130 (game)
void __fastcall PBFatalExit();                               // 0x429300 (game)
extern HINSTANCE g_tbInstance;    // 0x489da0
char g_tbProgramDir[300];         // 0x489b48
char g_tbStartDir[300];           // 0x489c74
int g_tbExitCode;                 // 0x489da4

// FUNCTION: PINBALL 0x00435a30
int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrev, LPSTR cmdLine, int showCmd)
{
    if (hInstance) {
        g_tbInstance = hInstance;
    STARTUPINFOA si;
    GetStartupInfoA(&si);
    TBWindow::s_showCmd = si.wShowWindow;
    GetModuleFileNameA(g_tbInstance, g_tbProgramDir, sizeof(g_tbProgramDir));
    TBStrCpy(TBStrRChr(g_tbProgramDir, '\\'), 0);
    TBGetDriveDir(0, g_tbStartDir);
    TBSetCurrentDir(g_tbProgramDir);
    TBParseArgs(cmdLine);
    PBMainLoop();
    if (TBWindow::s_parent)
        DestroyWindow(TBWindow::s_parent);
    PBQuit();
    return g_tbExitCode;
    }
    PBFatalExit();
    return g_tbExitCode;
}

void __fastcall TBAviStopAll();                                          // 0x44e2f0
void __fastcall TBSound_Stop(unsigned int id);                           // 0x441210
int __fastcall TBSound_Suspend(unsigned int id, int on);                 // 0x441320
unsigned int __fastcall TBSetCursor(unsigned int cursor, unsigned int group); // 0x437980
extern HWND g_tbActiveChild;      // 0x489b38
unsigned int g_tbPendingCursor;   // 0x489b24
static DWORD s_pollUntil;         // 0x489da8

// Pumps messages for `ms` milliseconds (negative: relative to the last deadline). With
// `pauseInactive`, blocks (sound/video suspended) while the app is inactive or minimised.
// Returns 0 once WM_QUIT arrives or the main window is gone.
// FUNCTION: PINBALL 0x00435ae0
int __fastcall TBPollMessages(int ms, int pauseInactive)
{
    if (ms >= 0)
        s_pollUntil = timeGetTime() + ms;
    else
    {
        // Extend the previous deadline; restart from now if it would wrap below zero.
        if (s_pollUntil > (DWORD)-ms)
            s_pollUntil -= ms;
        else
            s_pollUntil = timeGetTime() - ms;
    }
    MSG msg;
    msg.message = 0;
    BOOL suspended = FALSE;
    do {
        if (PeekMessageA(&msg, 0, 0, 0, PM_REMOVE)) {
            if ((!g_tbActiveChild || !IsDialogMessageA(g_tbActiveChild, &msg)) &&
                (!TBWindow::s_accel || !TBWindow::s_parent ||
                 !TranslateAcceleratorA(TBWindow::s_parent, TBWindow::s_accel, &msg))) {
                TranslateMessage(&msg);
                DispatchMessageA(&msg);
            }
        } else if (pauseInactive && TBWindow::s_parent &&
                   (!GetActiveWindow() || IsIconic(TBWindow::s_parent))) {
            TBAviStopAll();
            TBSound_Stop((unsigned int)-1);
            TBSound_Suspend((unsigned int)-1, 1);
            suspended = TRUE;
            if (GetMessageA(&msg, 0, 0, 0) &&
                (!g_tbActiveChild || !IsDialogMessageA(g_tbActiveChild, &msg)) &&
                (!TBWindow::s_accel || !TBWindow::s_parent ||
                 !TranslateAcceleratorA(TBWindow::s_parent, TBWindow::s_accel, &msg))) {
                TranslateMessage(&msg);
                DispatchMessageA(&msg);
            }
        } else {
            if (suspended) {
                unsigned int cursor = TBSetCursor((unsigned int)-3, (unsigned int)-1);
                TBSetCursor((unsigned int)-5, (unsigned int)-1);
                TBSound_Suspend((unsigned int)-1, 0);
                suspended = FALSE;
                TBSetCursor(cursor, (unsigned int)-1);
            }
            if (timeGetTime() < s_pollUntil)
                continue;
            break;
        }
    } while (msg.message != WM_QUIT);
    if (msg.message == WM_QUIT)
        g_tbExitCode = msg.wParam;
    if (g_tbPendingCursor) {
        TBSetCursor(g_tbPendingCursor, (unsigned int)-1);
        g_tbPendingCursor = 0;
    }
    s_pollUntil = timeGetTime();
    return TBWindow::s_parent && msg.message != WM_QUIT;
}

// Palette the 15-bit -> 8-bit colour map (0x436e90) was last built for. Static member of a
// class (guard-bit atexit stub); the class name is a guess.
#include "toolbox/tbpalette.h"
struct TBColorMapEntry {
    TBColorMapEntry() { valid = 0; }
    unsigned char valid;
    unsigned char index;
};
class TBColorMap {
public:
    static void __fastcall Update(TBPalette* pal, bool build);   // 0x436e90
    static TBPalette s_palette;       // 0x489db8
    static int s_mode;                // 0x473600 (-1: map not allocated yet)
    static TBColorMapEntry* s_map;    // 0x48a5bc [0x8000] indexed by RGB555
    static bool s_built;              // 0x48a5c0
};
int TBColorMap::s_mode = -1;
TBColorMapEntry* TBColorMap::s_map;
bool TBColorMap::s_built;
// FUNCTION: PINBALL 0x00435d10
// SYMBOL: _$E23
// FUNCTION: PINBALL 0x00435d20
// SYMBOL: _$E19
// FUNCTION: PINBALL 0x00435d30
// SYMBOL: _$E22
// FUNCTION: PINBALL 0x00435d40
// SYMBOL: _$E20
TBPalette TBColorMap::s_palette(0, false);

// FUNCTION: PINBALL 0x00435d60
TBFont::TBFont()
{
    memset(&m_bits, 0, 0x40b * sizeof(int));
}

// Find a loaded font by name (AddRef) or read it: "TBF:" chunk, short version (<= 1002),
// name (>= 1001), flags (>= 1002), 256 glyph records (byte fields before 1002, shorts from 1002),
// then the bit data size and the bits.
// FUNCTION: PINBALL 0x00435d90
TBFont* __fastcall TBFont::Load(const char* name)
{
    TBBFile f;
    TBFont* font = dynamic_cast<TBFont*>(TBResource::Find(name));
    if (font) {
        font->AddRef(1);
        return font;
    }
    if (f.Open(name, "rb") && f.FindChunk("TBF:", 0)) {
        int ver = TBReadUShort(f);
        if (ver <= 1002 && (font = new TBFont) != 0) {
            if (ver >= 1001)
                f.ReadString(font->m_name, 31);
            if (ver >= 1002)
                font->m_flags = TBReadLong(f);
            for (int i = 0; i < 256; i++) {
                if (ver < 1002) {
                    font->m_glyphs[i].offset = TBReadUShort(f);
                    font->m_glyphs[i].x = TBReadChar(f);
                    font->m_glyphs[i].y = TBReadChar(f);
                    font->m_glyphs[i].w = TBReadUChar(f);
                    font->m_glyphs[i].h = TBReadUChar(f);
                    font->m_glyphs[i].advance = TBReadUChar(f);
                    font->m_glyphs[i].height = TBReadUChar(f);
                } else {
                    font->m_glyphs[i].offset = TBReadLong(f);
                    font->m_glyphs[i].x = TBReadShort(f);
                    font->m_glyphs[i].y = TBReadShort(f);
                    font->m_glyphs[i].w = TBReadUShort(f);
                    font->m_glyphs[i].h = TBReadUShort(f);
                    font->m_glyphs[i].advance = TBReadUShort(f);
                    font->m_glyphs[i].height = TBReadUShort(f);
                }
            }
            font->m_size = TBReadLong(f);
            font->m_bits = (unsigned char*)TBMemAlloc(font->m_size, 0);
            if (!font->m_bits) {
                delete font;
                return 0;
            }
            f.Read(font->m_bits, font->m_size);
            if (font->m_flags & 1)
                font->Expand();
            font->Add(name);
            return font;
        }
    }
    return 0;
}

// FUNCTION: PINBALL 0x004360c0
bool TBFont::Remove()
{
    if (!TBResource::Remove())
        return false;
    TBMemFree(m_bits);
    TBBufferView* b = g_tbCurBuffer;
    while (b) {
        if (b->m_font == this)
            b->SetFont(0);
        b = b->m_next;
        if (b == g_tbCurBuffer)
            break;
    }
    delete this;
    return true;
}

// Width of up to len characters: sum of advances; with exact, the last character counts only to
// the right edge of its bitmap.
// FUNCTION: PINBALL 0x00436120
int TBFont::GetTextWidth(const unsigned char* s, int len, bool exact)
{
    if (!s || !*s || !len)
        return 0;
    int w = 0;
    while (s[1] && len - 1) {
        w += m_glyphs[*s].advance;
        s++;
        len--;
    }
    if (exact && m_glyphs[*s].w)
        w += m_glyphs[*s].w + m_glyphs[*s].x;
    else
        w += m_glyphs[*s].advance;
    return w;
}

// Tallest line height among the first len characters.
// FUNCTION: PINBALL 0x004361b0
int TBFont::GetTextHeight(const unsigned char* s, int len)
{
    int h = 0;
    if (s) {
        while (len--) {
            if (!*s)
                break;
            if (m_glyphs[*s].height > h)
                h = m_glyphs[*s].height;
            s++;
        }
    }
    return h;
}

// Minimal view of the game's TBBuffer (include/pinball/tbbuffer.h, vtable 0x466a60) for DrawText.
#include "toolbox/tbdirty.h"
#include "toolbox/tbbutton.h"   // TBRect
class TBBuffer {
public:
    virtual ~TBBuffer();
    virtual void Invalidate();
    virtual void Lock(int a);                   // 2
    virtual void Unlock(int a);                 // 3
    virtual void RealizePalette(); virtual void SetPalette(); virtual void DrawBitmap(); virtual void FillRect();
    virtual void GetDC(); virtual void ReleaseDC(); virtual void GetWindow(); virtual void Paint();
    virtual int GetFormat();                    // 12 (0x22b: 15-bit 555)
    void GetClipRect(TBRect* r);                // 0x41a920
    int m_type;            // +0x04
    TBBuffer* m_next;      // +0x08
    unsigned char* m_pixels; // +0x0c
    TBPalette* m_palette;  // +0x10
    TBBuffer* m_linked;    // +0x14
    TBDirty* m_dirty;      // +0x18
    int m_clip[4];         // +0x1c
    int m_pitch;           // +0x2c
    int m_width;           // +0x30
    int m_height;          // +0x34
    int m_bpp;             // +0x38
    int m_originX;         // +0x3c
    int m_originY;         // +0x40
    unsigned int m_color;  // +0x44
    unsigned int m_flags;  // +0x48 (0x10: track dirty rects)
};

void __fastcall TBBlitGlyph8(unsigned char* dst, int dstSkip, int w, int h, int* src, int srcSkip,
                             int shift, unsigned char color);
void __fastcall TBBlitGlyph16(unsigned short* dst, int dstSkip, int w, int h, int* src, int srcSkip,
                              int shift, unsigned short color);
void __fastcall TBBlitGlyphAA8(unsigned char* dst, int dstSkip, int w, int h, unsigned char* src,
                               int srcSkip, int srcOff, unsigned char color, TBPalette* pal);
void __fastcall TBBlitGlyphAA555(unsigned short* dst, int dstSkip, int w, int h, unsigned char* src,
                                 int srcSkip, int srcOff, unsigned int color);
void __fastcall TBBlitGlyphAA565(unsigned short* dst, int dstSkip, int w, int h, unsigned char* src,
                                 int srcSkip, int srcOff, unsigned int color);

// Draw str with the buffer's current colour, clipped to the buffer clip rect; glyphs left of the
// clip are skipped by advance. Coverage fonts need the colour map (8-bit) or blend per format.
// With buffer flag 0x10 the drawn area is added to the buffer's dirty list.
// FUNCTION: PINBALL 0x00436200
void TBFont::DrawString(TBBuffer* buf, const unsigned char* str, int x, int y, int len)
{
    // DECOMP: gx/gy at function scope with dead initialisers (no code): their early first
    // assignment flips the operand order of `gx + w` / `gy + h` in the dirty-rect block (C4).
    int gx = 0, gy = 0;
    TBRect clip;
    if (!buf)
        buf = (TBBuffer*)g_tbCurBuffer;
    buf->GetClipRect(&clip);
    if (y >= clip.y + clip.h || y + m_glyphs[0].height < clip.y || x >= clip.x + clip.w)
        return;
    const unsigned char* s = str;
    for (; len && *s && x + m_glyphs[*s].w + m_glyphs[*s].x < clip.x; len--) {
        x += m_glyphs[*s].advance;
        s++;
    }
    if (!*s)
        return;
    if ((m_flags & 6) && buf->m_palette)
        TBColorMap::Update(buf->m_palette, TBColorMap::s_mode != 0);
    buf->Lock(0);
    TBRect d;
    d.x = 99999;
    d.y = 99999;
    d.w = 0;
    d.h = 0;
    while (len--) {
        if (!*s)
            break;
        TBGlyph* g = &m_glyphs[*s];
        unsigned int sx = 0;
        int sy = 0;
        gx = g->x + x;
        gy = g->y + y;
        int h = g->h;
        int w = g->w;
        if (gx >= clip.x + clip.w)
            break;
        if (gx + w > clip.x + clip.w)
            w = clip.w - gx + clip.x;
        if (gx < clip.x) {
            sx = clip.x - gx;
            w += gx - clip.x;
            gx = clip.x;
        }
        if (gy + h > clip.y + clip.h)
            h = clip.h - gy + clip.y;
        if (gy < clip.y) {
            int oy = gy;            // gy is stored before sy/h are computed (gy's slot order)
            gy = clip.y;
            sy = clip.y - oy;
            h += oy - clip.y;
        }
        if (w > 0 && h > 0) {
            int bpp = buf->m_bpp;
            unsigned char* dst = buf->m_pixels + bpp * gx + buf->m_pitch * gy;
            int dstSkip = buf->m_pitch / bpp - w;
            if (m_flags & 6) {
                unsigned char* src = m_bits + g->w * sy + g->offset;
                int srcSkip = g->w - w - sx;
                if (bpp == 1)
                    TBBlitGlyphAA8(dst, dstSkip, w, h, src, srcSkip, sx, (unsigned char)buf->m_color,
                                   buf->m_palette);
                else if (buf->GetFormat() == 0x22b)   // RGB555; anything else is treated as 565
                    TBBlitGlyphAA555((unsigned short*)dst, dstSkip, w, h, src, srcSkip, sx,
                                     buf->m_color);
                else
                    TBBlitGlyphAA565((unsigned short*)dst, dstSkip, w, h, src, srcSkip, sx,
                                     buf->m_color);
            } else {
                int* src = (int*)m_bits + ((g->w + 31) / 32) * sy + (sx >> 5) + g->offset;
                sx &= 31;
                int srcSkip = ((unsigned int)(g->w + 31) >> 5) - ((w + sx + 31) >> 5);
                if (bpp == 1)
                    TBBlitGlyph8(dst, dstSkip, w, h, src, srcSkip, sx, (unsigned char)buf->m_color);
                else
                    TBBlitGlyph16((unsigned short*)dst, dstSkip, w, h, src, srcSkip, sx,
                                  (unsigned short)buf->m_color);
            }
            if (buf->m_flags & 0x10) {
                if (gx < d.x) {
                    if (d.w)
                        d.w += d.x - gx;
                    d.x = gx;
                }
                if (gx + w > d.x + d.w)
                    d.w = w - d.x + gx;
                if (gy < d.y) {
                    if (d.h)
                        d.h += d.y - gy;
                    d.y = gy;
                }
                if (gy + h > d.y + d.h)
                    d.h = h - d.y + gy;
            }
        }
        s++;
        x += g->advance;
    }
    if ((buf->m_flags & 0x10) && buf->m_dirty)
        buf->m_dirty->Add(d.x, d.y, d.w, d.h, 0);
    buf->Unlock(0);
}

// 1-bit glyph blitters: `src` rows of 32-bit words (MSB first, first word shifted by
// `shift`), every set bit writes `color`.
// FUNCTION: PINBALL 0x00436630
void __fastcall TBBlitGlyph8(unsigned char* dst, int dstSkip, int w, int h, int* src, int srcSkip,
                             int shift, unsigned char color)
{
    while (h--) {
        int bits = *src++ << shift;
        int n = 32 - shift;
        int left = w;
        if (n > w)
            n = w;
        if (left > 0) {
            for (;;) {
                left -= n;
                while (n-- && bits) {
                    if (bits < 0)
                        *dst = color;
                    dst++;
                    bits <<= 1;
                }
                dst += n + 1;
                if (left <= 0)
                    break;
                n = left;
                if (left >= 32)
                    n = 32;
                bits = *src++;
            }
        }
        dst += dstSkip;
        src += srcSkip;
    }
}

// FUNCTION: PINBALL 0x004366f0
void __fastcall TBBlitGlyph16(unsigned short* dst, int dstSkip, int w, int h, int* src, int srcSkip,
                              int shift, unsigned short color)
{
    while (h--) {
        int bits = *src++ << shift;
        int n = 32 - shift;
        int left = w;
        if (n > w)
            n = w;
        if (left > 0) {
            for (;;) {
                left -= n;
                while (n-- && bits) {
                    if (bits < 0)
                        *dst = color;
                    dst++;
                    bits <<= 1;
                }
                dst += n + 1;
                if (left <= 0)
                    break;
                n = left;
                if (left >= 32)
                    n = 32;
                bits = *src++;
            }
        }
        src += srcSkip;
        dst += dstSkip;
    }
}

// Anti-aliased (8-bit coverage) glyph blitters for 15/16-bit buffers: coverage 0xff writes
// `color`, other non-zero values blend it with the destination pixel.
// DECOMP: the colour-map index is the RGB555 pack masked to 15 bits (the original's `and 0x1ff8` /
// `and 0x7fff` come from the mask distributed over the terms). `255 - a` is written out in each
// channel (no `inv` local): the int CSE lands in edi and the `c` entry pointer on the stack.
// FUNCTION: PINBALL 0x004367b0
void __fastcall TBBlitGlyphAA8(unsigned char* dst, int dstSkip, int w, int h, unsigned char* src,
                               int srcSkip, int srcOff, unsigned char color, TBPalette* pal)
{
    PALETTEENTRY* c = &pal->m_entries[color];
    while (h--) {
        src += srcOff;
        for (int n = w; n; n--) {
            unsigned char a = *src++;
            if (a == 0xff) {
                *dst = color;
            } else if (a) {
                PALETTEENTRY* d = &pal->m_entries[*dst];
                unsigned char rgb[4];
                rgb[2] = d->peBlue * (255 - a) >> 8;
                rgb[1] = d->peGreen * (255 - a) >> 8;
                rgb[0] = d->peRed * (255 - a) >> 8;
                rgb[2] += c->peBlue * a >> 8;
                rgb[1] += c->peGreen * a >> 8;
                rgb[0] += c->peRed * a >> 8;
                if (TBColorMap::s_map) {
                    TBColorMapEntry* e =
                        &TBColorMap::s_map[((((rgb[0] & ~7) << 5) | (rgb[1] & ~7)) << 2 | (rgb[2] >> 3)) & 0x7fff];
                    if (!e->valid) {
                        e->index = pal->FindNearest(rgb, 10, 236);
                        e->valid = 1;
                    }
                    *dst = e->index;
                } else {
                    *dst = pal->FindNearest(rgb, 10, 236);
                }
            }
            dst++;
        }
        src += srcSkip;
        dst += dstSkip;
    }
}

// DECOMP: color is 32-bit at the call site (DrawString pushes the dword m_color) and used as
// 16 bits here, hence the (unsigned short) casts. The blended channels are written back into d[]
// and packed at the end (the original keeps all three ftol results live before packing); the
// destination channels are unpacked before f/g are computed.
// FUNCTION: PINBALL 0x00436980
void __fastcall TBBlitGlyphAA555(unsigned short* dst, int dstSkip, int w, int h, unsigned char* src,
                                 int srcSkip, int srcOff, unsigned int color)
{
    int c[3];
    c[0] = ((unsigned short)color >> 10) << 3;
    c[1] = (((unsigned short)color >> 5) & 0x1f) << 3;
    c[2] = ((unsigned short)color & 0x1f) << 3;
    while (h--) {
        src += srcOff;
        for (int n = w; n; n--) {
            unsigned char a = *src++;
            if (a == 0xff) {
                *dst = (unsigned short)color;
            } else if (a) {
                unsigned short p = *dst;
                int d[3];
                d[0] = (p >> 10) << 3;
                d[1] = ((p >> 5) & 0x1f) << 3;
                d[2] = (p & 0x1f) << 3;
                float g;
                g = 256.0f - (a * 1.0039216f);
                d[0] = (int)((c[0] * (a * 1.0039216f) + d[0] * g) * 0.00390625f);
                d[1] = (int)((c[1] * (a * 1.0039216f) + d[1] * g) * 0.00390625f);
                d[2] = (int)((c[2] * (a * 1.0039216f) + d[2] * g) * 0.00390625f);
                *dst = (unsigned short)(((((unsigned short)d[0] & ~7) << 5) | ((unsigned short)d[1] & ~7)) << 2 | (d[2] >> 3));
            }
            dst++;
        }
        src += srcSkip;
        dst += dstSkip;
    }
}

// FUNCTION: PINBALL 0x00436b00
void __fastcall TBBlitGlyphAA565(unsigned short* dst, int dstSkip, int w, int h, unsigned char* src,
                                 int srcSkip, int srcOff, unsigned int color)
{
    int c[3];
    c[0] = ((unsigned short)color >> 10) << 3;
    c[1] = (((unsigned short)color >> 5) & 0x1f) << 3;
    c[2] = ((unsigned short)color & 0x1f) << 3;
    color = (unsigned short)((((unsigned short)c[0] & ~7) << 5 | ((unsigned short)c[1] & ~3)) << 3) |
            (unsigned short)(c[2] >> 3);
    while (h--) {
        src += srcOff;
        for (int n = w; n; n--) {
            unsigned char a = *src++;
            if (a == 0xff) {
                *dst = (unsigned short)color;
            } else if (a) {
                unsigned short p = *dst;
                int d[3];
                d[0] = (p >> 11) << 3;
                d[1] = ((p >> 5) & 0x3f) << 2;
                d[2] = (p & 0x1f) << 3;
                float f = a * 1.0039216f;
                float g = 256.0f - f;
                d[0] = (int)((c[0] * f + d[0] * g) * 0.00390625f);
                d[1] = (int)((c[1] * f + d[1] * g) * 0.00390625f);
                d[2] = (int)((c[2] * f + d[2] * g) * 0.00390625f);
                *dst = (unsigned short)(((((unsigned short)d[0] & ~7) << 5) | ((unsigned short)d[1] & ~3)) << 3 | (d[2] >> 3));
            }
            dst++;
        }
        src += srcSkip;
        dst += dstSkip;
    }
}

void __fastcall TBSwapLongs(unsigned int* p, int n);   // 0x4509b0

// Converts an 8x-supersampled 1-bit font into 8-bit coverage (flags 1 -> 4).
// FUNCTION: PINBALL 0x00436cb0
bool TBFont::Expand()
{
    if (m_flags & 6)
        return true;
    TBSwapLongs((unsigned int*)m_bits, m_size / 4);
    int i;
    for (i = 0; i < 256; i++) {
        m_glyphs[i].x = (m_glyphs[i].x + 7) >> 3;
        m_glyphs[i].y = (m_glyphs[i].y + 7) >> 3;
        m_glyphs[i].w = (m_glyphs[i].w + 7) >> 3;
        m_glyphs[i].advance = (m_glyphs[i].advance + 7) >> 3;
        m_glyphs[i].height = (m_glyphs[i].height + 7) >> 3;
    }
    unsigned char* out = (unsigned char*)TBMemAlloc(m_size / 8, 0);
    unsigned char* p = out;
    TBGlyph* g = m_glyphs;
    for (i = 256; i; i--, g++) {
        unsigned char* bits = m_bits + g->offset * 4;
        int rows = g->h;
        g->offset = p - out;
        int stride = (g->w + 3) & ~3;
        while (rows) {
            int n = rows >= 8 ? 8 : rows;
            rows -= n;
            n--;
            for (int x = 0; x < g->w; x++) {
                int count = 0;
                for (int k = n * stride; k >= 0; k -= stride)
                    for (unsigned char b = bits[x + k]; b; b &= b - 1)
                        count++;
                unsigned int v = count * 4;
                *p++ = v > 255 ? 255 : (unsigned char)v;
            }
            bits += stride * 8;
        }
        g->h = (g->h + 7) >> 3;
    }
    TBMemFree(m_bits);
    m_bits = out;
    m_size /= 8;
    m_flags = (m_flags & ~3) | 4;
    return true;
}

// Keep the RGB -> palette index cache in step with `pal`: entries whose palette slot changed are
// invalidated; with build, every invalid entry is recomputed with FindNearest(rgb, 10, 236).
// FUNCTION: PINBALL 0x00436e90
void __fastcall TBColorMap::Update(TBPalette* pal, bool build)
{
    if (s_mode == -1) {
        s_map = new TBColorMapEntry[0x8000];
        build = false;
    }
    s_mode = build;
    if (!s_map)
        return;
    if (pal && !(*pal == s_palette)) {
        char same[256];
        memset(same, 0, sizeof(same));
        for (int i = 0; i < 256; i++) {
            PALETTEENTRY* b = &s_palette.m_entries[i];
            PALETTEENTRY* a = &pal->m_entries[i];
            same[i] = a->peRed == b->peRed && a->peGreen == b->peGreen && a->peBlue == b->peBlue;
        }
        s_built = false;
        TBColorMapEntry* e = s_map;
        for (int n = 0x8000; n; n--, e++)
            if (e->valid)
                e->valid = same[e->index];
        s_palette = *pal;
    }
    if (s_mode && !s_built) {
        for (int c = 0; c < 0x8000; c++) {
            if (!s_map[c].valid) {
                unsigned char rgb[4];
                if ((c & 0xffff0000) == 0x10000) {   // never true for c < 0x8000: the else branch is the one that runs
                    rgb[0] = (unsigned char)((unsigned short)c >> 10) << 3;
                    rgb[1] = (unsigned char)((unsigned int)c >> 5) << 3;
                    rgb[2] = (unsigned char)c << 3;
                } else {
                    rgb[0] = c;
                    rgb[1] = c >> 8;
                    rgb[2] = c >> 16;
                }
                rgb[3] = 0;
                s_map[c].index = s_palette.FindNearest(rgb, 10, 236);
                s_map[c].valid = 1;
            }
        }
        s_built = s_mode != 0;
    }
}
