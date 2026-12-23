// AVI playback through MCI string commands ("open ... alias TBAviN", "play", "status ... mode").
// Each TBAvi owns a child window the video is drawn into; players are kept on a list so the
// window proc and palette code can find them by HWND. On 8-bit displays the video's palette
// replaces the game palette while it plays.
#include "toolbox2/tb2common.h"
#include "toolbox2/tbavi.h"
#include <mmsystem.h>
#include <stdio.h>
#include <stdlib.h>

static HPALETTE s_aviPalette;   // 0x004900c8 palette last realized for a video
static int s_aviCount;          // 0x004900cc counter for unique MCI aliases
static TBAvi* s_aviList;        // 0x004900d0

// FUNCTION: PINBALL 0x0044db60
TBAvi::~TBAvi()
{
    Stop();
    if (this == s_aviList) {
        s_aviList = m_next;
        return;
    }
    TBAvi* p;
    for (p = s_aviList; p; p = p->m_next)
        if (p->m_next == this)
            break;
    if (p)
        p->m_next = m_next;
}

// Opens and plays file in a child window of parent (default: main window). w/h 0 = the
// video's own size. flags: low byte is options, the rest is the window style.
//   1 = centre in parent (x/y ignored), 2 = play asynchronously (MCI notify goes to parent,
//   returns at once), 4 / 8 = cursor changes. Otherwise it blocks until the clip ends or
//   Esc/Space/Enter/a mouse button is pressed. Returns false if MCI or the window fails.
// DECOMP: rc is filled with a struct copy, not four field stores: field stores fix the operand
// DECOMP: order of the centring sums (the fields referenced first come last in the canonical order).
// FUNCTION: PINBALL 0x0044dba0
bool TBAvi::Play(HWND parent, const char* file, int x, int y, int w, int h, unsigned int flags)
{
    int r[4];
    POINT pt;
    RECT wr;
    HWND saved;
    RECT rc;
    char cmd[300];
    char res[300];
    r[0] = 0;
    r[1] = 0;
    r[2] = 320;   // default source rect if "where ... source" fails
    r[3] = 240;
    if (!file)
        return false;
    if (!parent && !(parent = g_tbHwnd))
        return false;
    TBAvi::Stop();
    s_aviCount++;
    wsprintfA(m_alias, "TBAvi%d", s_aviCount);
    mciSendStringA("open AVIVideo", 0, 0, 0);   // preload the driver
    wsprintfA(cmd, "open %s alias %s parent %d", file, m_alias, parent);
    if (mciSendStringA(cmd, 0, 0, 0))
        return false;
    wsprintfA(cmd, "where %s source", m_alias);
    if (mciSendStringA(cmd, res, 300, 0) == 0)
        sscanf(res, "%d %d %d %d", &r[0], &r[1], &r[2], &r[3]);
    if (w)
        r[2] = w;
    if (h)
        r[3] = h;
    flags |= WS_VISIBLE;
    if (flags & 1) {
        rc = *(RECT*)r;   // window rect for the video's client size
        AdjustWindowRect(&rc, flags & 0xffffff00, FALSE);
        GetWindowRect(parent, &wr);
        r[0] = (wr.right - wr.left - (rc.right - rc.left)) / 2;
        r[1] = (wr.bottom - wr.top - (rc.bottom - rc.top)) / 2;
    } else {
        r[0] = x;
        r[1] = y;
    }
    pt.x = r[0];
    pt.y = r[1];
    ClientToScreen(parent, &pt);
    r[0] -= pt.x % 4;   // align the video to 4 screen pixels
    r[1] -= pt.y % 4;
    saved = g_tbHwnd;   // TBCreateWindow uses g_tbHwnd as the parent
    g_tbHwnd = parent;
    m_hWnd = TBCreateWindow(file, WndProc, flags & 0xffffff00, r[0], r[1], r[2], r[3]);
    g_tbHwnd = saved;
    if (!m_hWnd) {
        TBAvi::Stop();
        return false;
    }
    wsprintfA(cmd, "window %s handle %d", m_alias, m_hWnd);
    if (mciSendStringA(cmd, 0, 0, 0)) {
        TBAvi::Stop();
        return false;
    }
    wsprintfA(cmd, "put %s destination", m_alias);
    mciSendStringA(cmd, 0, 0, 0);
    wsprintfA(cmd, "status %s palette handle", m_alias);
    if (mciSendStringA(cmd, res, 300, 0) == 0)
        m_hPal = (HPALETTE)atol(res);
    RealizeVideoPalette(m_hWnd);
    if (flags & 2) {
        wsprintfA(cmd, "play %s notify", m_alias);
        mciSendStringA(cmd, 0, 0, parent);
        return true;
    }
    if (flags & 4)
        TBSetCursor(-2, -1);
    if (flags & 8)
        TBSetCursor(-5, -1);
    wsprintfA(cmd, "play %s window", m_alias);
    mciSendStringA(cmd, 0, 0, 0);
    while (m_hWnd && TBPumpMessages(0, 0)) {
        TBIdle();
        wsprintfA(cmd, "status %s mode", m_alias);
        mciSendStringA(cmd, res, 300, 0);
        if (TBStrCmp(res, "playing") && TBStrCmp(res, "seeking"))
            break;
        if (g_tbMouseLeft || g_tbMouseRight || g_tbKeyChar || g_tbKeyCode || g_tbKeyMods)
            break;
    }
    TBAvi::Stop();
    return true;
}

// Destroys the window (unless it is already being destroyed) and closes the MCI device.
// FUNCTION: PINBALL 0x0044e020
void TBAvi::Stop()
{
    char cmd[80];
    if (m_hWnd && IsWindow(m_hWnd) && !m_closed)
        DestroyWindow(m_hWnd);
    if (m_hWnd) {
        if (g_tbPalette == m_hPal)
            g_tbPalette = 0;
        wsprintfA(cmd, "stop %s", m_alias);
        mciSendStringA(cmd, 0, 0, 0);
        wsprintfA(cmd, "close %s", m_alias);
        mciSendStringA(cmd, 0, 0, 0);
        m_hWnd = 0;
        m_hPal = 0;
        m_closed = 0;
    }
}

// FUNCTION: PINBALL 0x0044e0d0
bool TBAvi::IsPlaying()
{
    char cmd[80];
    char res[300];
    if (m_hWnd) {
        if (!IsWindow(m_hWnd)) {
            Stop();
        } else {
            wsprintfA(cmd, "status %s mode", m_alias);
            mciSendStringA(cmd, res, 300, 0);
            if (TBStrCmp(res, "playing") == 0 || TBStrCmp(res, "seeking") == 0)
                return true;
        }
    }
    return false;
}

// Selects the palette of the video playing in hwnd into the main window and repaints every
// display. Any game palette in g_tbPalette is deleted first.
// FUNCTION: PINBALL 0x0044e160
void __fastcall TBAvi::RealizeVideoPalette(HWND hwnd)
{
    TBAvi* avi = FindByHwnd(hwnd);
    if (avi) {
        if (!g_tbPalette) {
            if (s_aviPalette == avi->m_hPal)
                return;
        } else {
            DeleteObject(g_tbPalette);
            g_tbPalette = 0;
        }
        s_aviPalette = avi->m_hPal;
        HDC hdc = GetDC(g_tbHwnd);
        SelectPalette(hdc, s_aviPalette, FALSE);
        RealizePalette(hdc);
        ReleaseDC(g_tbHwnd, hdc);
        TBDisplay* d = g_tbCurBuffer;
        while (d) {   // displays form a circular list
            if (d->GetHwnd())
                InvalidateRect(d->GetHwnd(), 0, FALSE);
            d = d->m_next;
            if (d == g_tbCurBuffer)
                break;
        }
    }
}

// FUNCTION: PINBALL 0x0044e220
TBAvi* __fastcall TBAvi::FindByHwnd(HWND hwnd)
{
    TBAvi* p;
    for (p = s_aviList; p && p->m_hWnd != hwnd; p = p->m_next)
        ;
    return p;
}

// FUNCTION: PINBALL 0x0044e240
LRESULT CALLBACK TBAvi::WndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp)
{
    char cmd[300];
    switch (msg) {
    case WM_DESTROY: {   // window closed under us: mark it so Stop doesn't destroy it again
        TBAvi* avi = FindByHwnd(hwnd);
        if (avi) {
            avi->m_closed = 1;
            avi->Stop();
        }
        break;
    }
    case WM_SIZE:   // resize the video to the new client area once the size settles
        PostMessageA(hwnd, WM_USER, 0, 0);
        break;
    case WM_USER: {
        TBAvi* avi = FindByHwnd(hwnd);
        if (avi) {
            wsprintfA(cmd, "put %s destination", avi->m_alias);
            mciSendStringA(cmd, 0, 0, 0);
        }
        break;
    }
    }
    return TBDefWindowProc(hwnd, msg, wp, lp);
}

// FUNCTION: PINBALL 0x0044e2f0
void TBAvi::StopAll()
{
    for (TBAvi* p = s_aviList; p; p = p->m_next)
        p->Stop();
}
