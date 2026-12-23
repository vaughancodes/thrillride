// TBWinBuffer: TBBuffer drawn into a window through a WinG/DIB section (0x439250-0x439ba0).
#ifndef TOOLBOX_TBWINBUF_H
#define TOOLBOX_TBWINBUF_H

#include <windows.h>
#include "toolbox/tbpalette.h"
#include "toolbox/tbdirty.h"

// Minimal view of TBBuffer (pinball/tbbuffer.h: game range 0x418a30.., vtable 0x466a60,
// size 0x60). Kept separate because pinball's header declares its own opaque TBPalette.
class TBBuffer {
public:
    TBBuffer(int w, int h, int depth, int alloc);          // 0x418a30
    virtual ~TBBuffer();                                   // 0  (dtor 0x418c40)
    virtual void Invalidate(RECT* r);                      // 1  0x419010 (r = {x, y, w, h})
    virtual void Lock(int wantDC);                         // 2
    virtual void Unlock(int wantDC);                       // 3
    virtual void RealizePalette(int how);                      // 4  (TBWinBuffer: realize; 1 arg)
    virtual void SetPalette(TBPalette* p);                 // 5  0x419df0
    virtual void DrawBitmap(void* bmp, int x, int y, int flags); // 6
    virtual void FillRect(RECT* r);                        // 7
    virtual HDC GetDC();                                   // 8  0x419e10
    virtual void ReleaseDC(int dc);                            // 9
    virtual HWND GetWindow();                              // 10 0x419e10
    virtual void Paint(HWND wnd, HDC dc);                  // 11 0x41ca80

    void GetClipRect(int* r);                              // 0x41a920 {x, y, w, h}
    void SetClipRect(int* r);                              // 0x41aa90
    void SetClipRect(int x, int y, int w, int h);          // 0x41abf0
    unsigned int SetFlags(unsigned int f);                 // 0x41ae50
    unsigned int ClearFlags(unsigned int f);               // 0x41aed0
    void Clear(unsigned int color);                        // 0x41afc0

    int m_type;           // +0x04 1 = TBBuffer, 2 = TBWinBuffer, 3 = DirectDraw
    TBBuffer* m_next;     // +0x08 circular list, head g_tbCurBuffer
    char* m_pixels;       // +0x0c
    TBPalette* m_palette; // +0x10
    TBBuffer* m_linked;   // +0x14
    TBDirty* m_dirty;     // +0x18
    int m_clipX, m_clipY, m_clipW, m_clipH; // +0x1c
    int m_pitch;          // +0x2c
    int m_width;          // +0x30
    int m_height;         // +0x34
    int m_bpp;            // +0x38 bytes per pixel
    int m_originX;        // +0x3c
    int m_originY;        // +0x40
    unsigned int m_color; // +0x44
    unsigned int m_flags; // +0x48 0x40: stretch to window
    int m_rgbR, m_rgbG, m_rgbB; // +0x4c
    int m_pixelFormat;    // +0x58 0x22b = 555, 0x235 = 565
    int m_font;           // +0x5c TBFont* for DrawText
};

// vtable 0x467844, size 0x7c
class TBWinBuffer : public TBBuffer {
public:
    TBWinBuffer(int w, int h, int depth, int alloc);       // 0x439250
    TBWinBuffer(HWND wnd, int bits, int alloc);            // 0x4392c0
    virtual ~TBWinBuffer();                                // 0  0x4393b0 (sdd 0x4392a0)
    virtual void Invalidate(RECT* r);                      // 1  0x439630
    virtual void Lock(int wantDC);                         // 2  0x439790 (nonzero: get the window DC)
    virtual void Unlock(int wantDC);                       // 3  0x4397d0
    virtual void RealizePalette(int how);                      // 4  0x4398e0
    virtual void SetPalette(TBPalette* p);                 // 5  0x439b10
    virtual HDC GetDC();                                   // 8  0x439b90
    virtual HWND GetWindow();                              // 10 (folded 0x43de80)
    virtual void Paint(HWND wnd, HDC dc);                  // 11 0x439850

    void AllocateImage();                                  // 0x439400
    void SetWindow(HWND wnd);                              // 0x439620
    static TBWinBuffer* __fastcall Find(HWND wnd);         // 0x439820

    static TBPalette s_palette;  // 0x48aaa0 palette realized in g_tbHPalette

    HWND m_wnd;           // +0x60
    HDC m_memDC;          // +0x64 WinG DC
    HBITMAP m_bitmap;     // +0x68
    HGDIOBJ m_oldBitmap;  // +0x6c
    HDC m_dc;             // +0x70 window DC while locked
    HPALETTE m_oldPal;    // +0x74
    int m_lock;           // +0x78
};

// Realizes `pal` as g_tbHPalette and refreshes the windows; how: 1 blank, 2 realize,
// 4 redraw, 8 UpdateColors (0 = 7; only 1/8 without a palette device).
void __fastcall TBRealizePalette(TBPalette* pal, unsigned int how); // 0x4398f0

extern TBBuffer* g_tbCurBuffer;  // 0x47b120

#endif
