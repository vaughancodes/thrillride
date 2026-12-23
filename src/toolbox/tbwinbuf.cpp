// TBWinBuffer: a TBBuffer whose image is a WinG bitmap selected into a memory DC, shown in a
// window by blitting to the window DC (WinG from WING32.DLL on Win32s, GDI emulation
// elsewhere; see toolbox2/tbwing.cpp). 8-bit buffers carry a DIB colour table that tracks
// the game palette; 16-bit ones are 5:5:5. Also the palette realization used by all windows.
#include "toolbox/tbwinbuf.h"
#include "toolbox/tbwindow.h"
#include "toolbox/tbstring.h"
#include "toolbox/tbextern.h"

void __fastcall TBInputForget(TBBuffer* buf);  // 0x4377d0 (TBInput::Forget, tbmsg.h)

typedef BOOL (WINAPI* TBWinGStretchBltFn)(HDC, int, int, int, int, HDC, int, int, int, int);
typedef UINT (WINAPI* TBWinGSetColorsFn)(HDC, UINT, UINT, const RGBQUAD*);
extern TBWinGSetColorsFn g_tbWinGSetDIBColorTable;  // 0x490e20
extern TBWinGStretchBltFn g_tbWinGStretchBlt;       // 0x490e2c

// DECOMP: TU statics: TBWinBuffer::s_palette (0x48aaa0) and the exit-time cleanup object (0x48aa99).
// FUNCTION: PINBALL 0x00439170
// SYMBOL: _$E21
// FUNCTION: PINBALL 0x00439180
// SYMBOL: _$E17
// FUNCTION: PINBALL 0x00439190
// SYMBOL: _$E20
// FUNCTION: PINBALL 0x004391a0
// SYMBOL: _$E18
TBPalette TBWinBuffer::s_palette(0, false);     // colours of the realized g_tbHPalette

class TBWinBufferManager {
public:
    TBWinBufferManager() {}
    ~TBWinBufferManager();
};

// FUNCTION: PINBALL 0x004391c0
// SYMBOL: _$E26
// FUNCTION: PINBALL 0x004391d0
// SYMBOL: _$E23
// FUNCTION: PINBALL 0x004391e0
// SYMBOL: _$E25
// FUNCTION: PINBALL 0x004391f0
// SYMBOL: _$E24
static TBWinBufferManager s_manager;

// At exit, deletes any window buffers the game didn't free (and complains about each).
// FUNCTION: PINBALL 0x00439200
TBWinBufferManager::~TBWinBufferManager()
{
    TBBuffer* b = g_tbCurBuffer;
    while (b) {
        TBBuffer* next = b->m_next;
        if (b->m_type == 2) {
            TBError("TBWinBufferManager : Cleaning up a window buffer (%p) at exit.", b);
            delete b;
        }
        b = next;
        if (b == g_tbCurBuffer)
            break;
    }
}

// FUNCTION: PINBALL 0x00439250
// SYMBOL: ??0TBWinBuffer@@QAE@HHHH@Z
TBWinBuffer::TBWinBuffer(int w, int h, int depth, int alloc) : TBBuffer(w, h, depth, 0)
{
    memset(&m_wnd, 0, 7 * sizeof(int));
    m_type = 2;
    if (alloc)
        AllocateImage();
}

// FUNCTION: PINBALL 0x004392a0
// SYMBOL: ??_GTBWinBuffer@@UAEPAXI@Z

// Buffer the size of wnd's client area; bits 0 = use the desktop's depth.
// FUNCTION: PINBALL 0x004392c0
// SYMBOL: ??0TBWinBuffer@@QAE@PAUHWND__@@HH@Z
TBWinBuffer::TBWinBuffer(HWND wnd, int bits, int alloc) : TBBuffer(0, 0, 0, 0)
{
    memset(&m_wnd, 0, 7 * sizeof(int));
    m_type = 2;
    m_bpp = bits / 8;
    if (!m_bpp) {
        HDC dc = ::GetDC(wnd);
        if (!dc) {
            TBError("TBWinBuffer : Invalid window handle specified! - %p", wnd);
        } else {
            m_bpp = GetDeviceCaps(dc, BITSPIXEL) / 8;
            ::ReleaseDC(wnd, dc);
        }
    }
    RECT rc;
    GetClientRect(wnd, &rc);
    int w = rc.right - rc.left;
    int h = rc.bottom - rc.top;
    m_width = w;
    m_pitch = (m_bpp * w + 3) & ~3;     // DIB rows are DWORD aligned
    m_clipH = m_height = h;
    m_clipX = 0;
    m_clipY = 0;
    m_clipW = w;
    SetWindow(wnd);
    if (alloc)
        AllocateImage();
}

// FUNCTION: PINBALL 0x004393b0
TBWinBuffer::~TBWinBuffer()
{
    TBInputForget(this);
    if (m_oldBitmap)
        SelectObject(m_memDC, m_oldBitmap);
    if (m_memDC)
        DeleteDC(m_memDC);
    if (m_bitmap)
        DeleteObject(m_bitmap);
    m_pixels = 0;
}

struct TBWinBitmapInfo {
    BITMAPINFOHEADER h;
    union {
        RGBQUAD colors[256];
        DWORD masks[3];
    };
};
typedef HDC (WINAPI* TBWinGCreateDCFn)();
typedef HBITMAP (WINAPI* TBWinGCreateBitmapFn)(HDC, TBWinBitmapInfo*, void**);
extern TBWinGCreateDCFn g_tbWinGCreateDC;          // 0x490e18
extern TBWinGCreateBitmapFn g_tbWinGCreateBitmap;  // 0x490e1c

// FUNCTION: PINBALL 0x00439400
void TBWinBuffer::AllocateImage()
{
    if (m_pixels || !m_width || !m_height || !m_pitch)
        return;
    m_memDC = g_tbWinGCreateDC();
    if (!m_memDC) {
        TBError("TBWinBuffer::AllocateImage - Unable to allocate WinG device context");
        return;
    }
    PALETTEENTRY pe[256];
    TBWinBitmapInfo bmi;
    HDC dc = ::GetDC(0);
    memset(pe, 0, sizeof(pe));
    GetSystemPaletteEntries(dc, 0, 256, pe);
    ::ReleaseDC(0, dc);
    bmi.h.biSize = sizeof(BITMAPINFOHEADER);
    bmi.h.biWidth = m_width;
    bmi.h.biHeight = -m_height;         // top-down DIB
    bmi.h.biPlanes = 1;
    bmi.h.biBitCount = (WORD)(m_bpp << 3);
    bmi.h.biSizeImage = 0;
    bmi.h.biXPelsPerMeter = 0;
    bmi.h.biYPelsPerMeter = 0;
    bmi.h.biClrUsed = 0;
    bmi.h.biClrImportant = 0;
    switch (m_bpp) {
    case 1: {
        m_palette = new TBPalette(pe, 0, 256);  // starts as the current system palette
        m_palette->AddSystemColors();
        bmi.h.biCompression = BI_RGB;
        bmi.h.biClrUsed = 256;
        for (int i = 0; i < 256; i++) {
            bmi.colors[i].rgbRed = pe[i].peRed;
            bmi.colors[i].rgbGreen = pe[i].peGreen;
            bmi.colors[i].rgbBlue = pe[i].peBlue;
            bmi.colors[i].rgbReserved = 0;
        }
        break;
    }
    case 2:
        bmi.h.biCompression = BI_BITFIELDS;
        bmi.masks[0] = 0x7c00;          // 5:5:5, same layout as TBPalette's hi-colour table
        bmi.masks[1] = 0x3e0;
        bmi.masks[2] = 0x1f;
        break;
    case 3:
        bmi.h.biCompression = BI_RGB;
        break;
    default:
        TBError("TBWinBuffer::AllocateImage : %d bit depth mode not support.", m_bpp * 8);
        break;
    }
    // DECOMP: the DC through a local (moves the register choice of the later m_memDC loads).
    HDC mdc = m_memDC;
    m_bitmap = g_tbWinGCreateBitmap(mdc, &bmi, (void**)&m_pixels);
    if (!m_bitmap) {
        TBError("TBWinBuffer::AllocateImage - Unable to allocate WinG bitmap");
        DeleteDC(m_memDC);
        m_memDC = 0;
        return;
    }
    m_oldBitmap = SelectObject(m_memDC, m_bitmap);
    if (m_bpp == 1)
        g_tbWinGSetDIBColorTable(m_memDC, 0, 256, bmi.colors);
    if (!m_pixels)
        TBError("TBBuffer::AllocateImage : Unable to allocate image for buffer!");
}

// FUNCTION: PINBALL 0x00439620
void TBWinBuffer::SetWindow(HWND wnd)
{
    m_wnd = wnd;
}

// Copies rect r = {x, y, w, h} of the buffer to its window (stretched to the client area with
// flag 0x40) through WinGStretchBlt; without a window or pixels falls back to the TBBuffer copy.
// FUNCTION: PINBALL 0x00439630
void TBWinBuffer::Invalidate(RECT* r)
{
    RECT s = *r;                    // {x, y, w, h}
    if (!m_wnd || !m_pixels) {
        TBBuffer::Invalidate(r);
        return;
    }
    if (s.left < 0) {
        s.right += s.left;
        s.left = 0;
    }
    if (s.left + s.right > m_width)
        s.right = m_width - s.left;
    if (s.top < 0) {
        s.bottom += s.top;
        s.top = 0;
    }
    if (s.top + s.bottom > m_height)
        s.bottom = m_height - s.top;
    if (s.right <= 0 || s.bottom <= 0)
        return;
    RECT d;
    if (!(m_flags & 0x40)) {
        d = s;
    } else {
        RECT cr;
        GetClientRect(m_wnd, &cr);
        d.left = cr.right * s.left / m_width;
        d.top = cr.bottom * s.top / m_height;
        d.right = cr.right * s.right / m_width;
        d.bottom = cr.bottom * s.bottom / m_height;
    }
    d.left -= m_originX;
    d.top -= m_originY;
    Lock(1);
    g_tbWinGStretchBlt(m_dc, d.left, d.top, d.right, d.bottom, m_memDC, s.left, s.top, s.right, s.bottom);
    Unlock(1);
}

// Lock/Unlock nest; the outermost pair gets/releases the window DC with the game palette
// selected (used while blitting to the window).
// FUNCTION: PINBALL 0x00439790
void TBWinBuffer::Lock(int wantDC)
{
    if (wantDC && m_lock++ == 0 && m_wnd) {
        m_dc = ::GetDC(m_wnd);
        m_oldPal = SelectPalette(m_dc, g_tbHPalette, FALSE);
    }
}

// FUNCTION: PINBALL 0x004397d0
void TBWinBuffer::Unlock(int wantDC)
{
    if (wantDC && --m_lock == 0 && m_wnd) {
        SelectPalette(m_dc, m_oldPal, FALSE);
        ::ReleaseDC(m_wnd, m_dc);
        m_dc = 0;
    }
}

// Window buffer attached to wnd, or NULL.
// FUNCTION: PINBALL 0x00439820
TBWinBuffer* __fastcall TBWinBuffer::Find(HWND wnd)
{
    TBWinBuffer* b = (TBWinBuffer*)(wnd ? g_tbCurBuffer : 0);
    if (b) {
        do {
            if (b->m_type == 2 && b->m_wnd == wnd)
                return b;
            b = (TBWinBuffer*)b->m_next;
            if (b == g_tbCurBuffer)
                return 0;
        } while (b);
    }
    return b;
}

// WM_PAINT handler: re-blits the whole buffer into the DC from BeginPaint.
// FUNCTION: PINBALL 0x00439850
void TBWinBuffer::Paint(HWND wnd, HDC dc)
{
    if (wnd && dc && m_wnd == wnd) {
        HDC old = m_dc;
        m_dc = dc;
        m_lock++;
        HPALETTE oldPal = SelectPalette(dc, g_tbHPalette, FALSE);
        RECT rc;
        rc.left = 0;
        rc.top = 0;
        rc.right = m_width;
        rc.bottom = m_height;
        Invalidate(&rc);
        m_lock--;
        m_dc = old;
        SelectPalette(dc, oldPal, FALSE);
    }
}

// FUNCTION: PINBALL 0x004398e0
void TBWinBuffer::RealizePalette(int how)
{
    TBRealizePalette(m_palette, how);
}

// Makes pal the realized palette (g_tbHPalette is only rebuilt when the colours changed),
// then updates every window of the app: parent, its children and its owned windows. how is a
// set of passes, run in this order: 1 black the windows out, 2 select + realize the palette,
// 4 redraw, 8 UpdateColors. 0 = 1|2|4, and nothing to do if the palette is unchanged. On a
// non-palettized display only pass 2 is done.
// FUNCTION: PINBALL 0x004398f0
void __fastcall TBRealizePalette(TBPalette* pal, unsigned int how)
{
    if (!pal)
        return;
    // Rebuild the HPALETTE only when the palette changed.
    bool same = g_tbHPalette && *pal == TBWinBuffer::s_palette;
    if (!same) {
        LOGPALETTE* lp = TBMakeLogPalette(pal);
        if (lp) {
            if (g_tbHPalette)
                DeleteObject(g_tbHPalette);
            g_tbHPalette = CreatePalette(lp);
            TBMemFree(lp);
            TBWinBuffer::s_palette = *pal;
        }
    } else if (how == 0) {
        return;
    }
    if (!g_tbHPalette)
        return;
    if (!how)
        how = 7;
    HDC sdc = ::GetDC(0);
    if (GetDeviceCaps(sdc, SIZEPALETTE) != 256)
        how &= ~0xd;
    ReleaseDC(0, sdc);
    while (how) {
        int wrapped = 0;
        HWND w = GetWindow(TBWindow::s_parent, GW_HWNDLAST);
        while (w) {
            if (w == TBWindow::s_parent || GetParent(w) == TBWindow::s_parent
                || IsChild(TBWindow::s_parent, w)) {
                HDC dc = ::GetDC(w);
                if (how & 1) {
                    RECT rc;
                    GetClientRect(w, &rc);
                    BitBlt(dc, 0, 0, rc.right, rc.bottom, 0, 0, 0, BLACKNESS);
                } else if ((how & 2) && g_tbHPalette) {
                    SelectPalette(dc, g_tbHPalette, FALSE);
                    RealizePalette(dc);
                } else if (how & 4) {
                    RedrawWindow(w, 0, 0, RDW_INVALIDATE | RDW_ERASE | RDW_UPDATENOW | RDW_FRAME);
                } else if (how & 8) {
                    UpdateColors(dc);
                }
                ReleaseDC(w, dc);
            }
            if (w == TBWindow::s_parent) {
                w = GetWindow(w, GW_CHILD);
                if (w)
                    w = GetWindow(w, GW_HWNDLAST);
                wrapped = 1;
            } else {
                w = GetWindow(w, GW_HWNDPREV);
            }
            if (!w && wrapped) {
                w = GetWindow(TBWindow::s_parent, GW_HWNDPREV);
                wrapped = 0;
            }
        }
        if (how & 1)
            how &= ~1;
        else if (how & 2)
            how &= ~2;
        else if (how & 4)
            how &= ~4;
        else if (how & 8)
            how &= ~8;
        else
            return;
    }
}

// Copies p into the buffer's palette; an 8-bit buffer also gets its DIB colour table updated.
// FUNCTION: PINBALL 0x00439b10
void TBWinBuffer::SetPalette(TBPalette* p)
{
    if (m_palette && p && !(*m_palette == *p)) {
        *m_palette = *p;
        if (m_bpp == 1) {
            LOGPALETTE* lp = TBMakeLogPalette(m_palette);
            if (lp) {
                for (int i = 0; i < 256; i++) {     // PALETTEENTRY (RGB) -> RGBQUAD (BGR)
                    BYTE t = lp->palPalEntry[i].peRed;
                    lp->palPalEntry[i].peRed = lp->palPalEntry[i].peBlue;
                    lp->palPalEntry[i].peBlue = t;
                    lp->palPalEntry[i].peFlags = 0;
                }
                g_tbWinGSetDIBColorTable(m_memDC, 0, 256, (RGBQUAD*)lp->palPalEntry);
                TBMemFree(lp);
            }
        }
    }
}

// FUNCTION: PINBALL 0x00439b90
HDC TBWinBuffer::GetDC()
{
    return m_memDC;
}
