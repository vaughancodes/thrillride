// tbbuffer_draw.cpp: TBBuffer drawing methods, Pinball.exe 0x004191e0-0x0041a980.
// Part of the TBBuffer translation unit (0x00418a30-0x0041bc10, built with /GX); to be merged
// into tbbuffer.cpp by the pbdrawA lead.
//
// Every draw call clips to the clip rect, picks a blitter from a table indexed by the buffer's
// mode flags (see TBFillFn below), runs it between Lock/Unlock and, with buffer flag 0x10, adds
// the touched rect to the dirty list.  Buffer flags as the blitters use them: 0x04 50% blend
// with the destination, 0x80 z-test against g_zBuffer (800 shorts per row; drawn where
// g_tbBufferZ <= z).  Source pixel 0 is transparent.
// Per-call draw flags `fl`: 1 mirror left/right, 2 flip top/bottom, 4 rotate 90 degrees,
// 8 rotate 180 (folded into toggling both flips, so 4|8 = 270).
#include "pinball/pbdraw_tb.h"   // TBRect, TBBuffer + helper types, TBAlloc/TBAssert
#include "pinball/pbdraw.h"   // g_view, g_zBuffer

// ---- helpers / external declarations used only by the drawing methods (merge: keep) ----

// Font (Toolbox 0x436xxx); TBBuffer::font holds the current font.
class TBFont
{
public:
    void Draw(TBBuffer* buf, const char* text, int x, int y, int n);
};

// Toolbox text controls (base ctor 0x0043e620; GDI text control vtable 0x00466ab4).
class TBTextControl
{
public:
    TBTextControl(const char* text, int flags);                       // 0x0043e620
    virtual ~TBTextControl() {}
    virtual int GetTextWidth(const char* s, unsigned int len, int unused);
    virtual int GetTextHeight(const char* s, unsigned int len);
    virtual void Draw();
    virtual void DrawString(const char* s, int x, int y, unsigned int len);
    char pad04[0x14];
    unsigned int m_flags;   // +0x18
    int m_1c;
};

class TBWinTextControl : public TBTextControl
{
public:
    TBWinTextControl() : TBTextControl(0, 7) { m_hFont = 0; }
    virtual int GetTextWidth(const char* s, unsigned int len, int unused);
    virtual int GetTextHeight(const char* s, unsigned int len);
    virtual void DrawString(const char* s, int x, int y, unsigned int len);
    void* m_hFont;  // +0x20
};

// Plain point/edge structs (no destructor, so no EH state; Win32 POINT/RECT layout).
struct TBPt { int x, y; };
struct TBEdges { int left, top, right, bottom; };

// Span pool (pbpool.cpp, 0x0047b0e8): the polygon/line rasterizers write span lists here.
struct PBPool
{
    int firstRow, rowCount;     // 0x47b0e8, 0x47b0ec
    int capacity, remaining;    // 0x47b0f0 (0x800), 0x47b0f4
    int unused;                 // 0x47b0f8 zeroed by the ctor, never read
    char* cur;                  // 0x47b0fc
    char* base;                 // 0x47b100
};
extern PBPool g_pool;

// Clip a line (inclusive edges); 0 if fully outside. In this TU at 0x0041b280.
int __fastcall TBClipLine(TBPt* a, TBPt* b, TBEdges* e);
// Liang-Barsky step in 16.16 (0x0041b450).
int __fastcall TBClipT(int p, int q, int* tE, int* tL);

// Toolbox asm rasterizers (src/toolbox2/asm_blit2.cpp), cdecl.
extern "C" void __cdecl TBFillSpans8(char* pixels, int pitch, char* spans, int y, unsigned int color);
extern "C" void __cdecl TBFillSpans16(char* pixels, int pitch, char* spans, int y, unsigned int color);
extern "C" void __cdecl TBLineSpans(char* spans, TBPt* a, TBPt* b);
extern "C" void __cdecl TBFilledEllipseSpans(char* spans, TBEdges* e);     // filled ellipse spans
extern "C" void __cdecl TBEllipseSpans(char* spans, TBEdges* e);     // ellipse outline spans

// Span list entry in the pool (0x40 bytes); flags 0x20 = last span of a row.
struct TBSpan
{
    unsigned int flags;   // 4 hidden, 8 clipped left, 0x10 clipped right
    int x0, x1;           // 0x04, 0x08
    int x;                // 0x0c
    char pad10[0x38 - 0x10];
    int len;              // 0x38
    TBSpan* next;         // 0x3c
};

// Clip the span list in g_pool to a rectangle; true if nothing is left. In this TU at 0x0041b4b0.
bool __fastcall TBClipSpans(PBPool* pool, TBRect* clip);

// Solid fill / copy blitters indexed by mode bits (1: flags&1, 2: flags&0x100, 4: flags&0x80,
// 8: flags&4, 0x10: flags&0x200). fn(dst, rowSkip, w, h, color, parity).
typedef void (__cdecl* TBFillFn)(char* dst, int skip, int w, int h, unsigned int color, int parity);
extern TBFillFn g_tbFill16[];   // 0x00474560
extern TBFillFn g_tbFill8[];    // 0x004745e0

// Rotated 8-bit blitters (0x00474460), indexed like g_tbFill*.
// fn(dst, src, w, h, srcStepX, srcStepY, dstSkip, parity)
typedef void (__cdecl* TBRotBlitFn)(char* dst, char* src, int w, int h, int sx, int sy, int skip, int parity);
extern TBRotBlitFn g_tbRotBlit8[];  // 0x00474460

// TBImage with the fields DrawBitmap needs (0x14 bytes).
struct TBImageX
{
    short w, h;
    short xstep, ystep;
    char* bits;
    unsigned short* remap;      // 0x0c  8-bit -> 16-bit palette
    unsigned int imgFlags;      // 0x10  &3: RLE/packed (drawn by 0x00447180)
};

// Pinball hook in front of every bitmap draw (0x004181e0, other TU): true = handled.
// It is PBArle_Draw (pbarle.cpp), which accepts only RLE images (type 1..5, 0x1234 magic).
bool __fastcall PBArle_Draw(TBBuffer* buf, void* img, int x, int y, int a, int b);   // 0x004181e0
void __cdecl TBError(const char* fmt, ...);   // 0x00402040 (compiled out)

extern short* g_tbZPtr;         // 0x0047b124 z-buffer pointer for the z-tested blitters

// Bitmap blitters fn(dst, src, w, h, srcSkip, dstSkip, extra, parity); extra = mirror bit
// or remap table.
typedef void (__cdecl* TBBlitFn)(char* dst, char* src, int w, int h, int srcSkip, int dstSkip,
                                 int extra, int parity);
typedef void (__cdecl* TBRemapBlitFn)(char* dst, char* src, int w, int h, int srcSkip, int dstSkip,
                                      unsigned short* remap, int parity);
extern TBBlitFn g_tbBlit16[];           // 0x00473ed8 16 -> 16
extern TBRemapBlitFn g_tbBlit8to16[];   // 0x00473ff8
extern TBRemapBlitFn g_tbBlit8to16M[];  // 0x00474078 (mirrored)
extern TBBlitFn g_tbBlit8[];            // 0x00474318 8 -> 8
void __cdecl TBBlit8Z(char*, char*, int, int, int, int, int, int);      // 0x0041b600
void __cdecl TBBlit16Z(short*, short*, int, int, int, int, int, int);     // 0x0041b6e0
void __cdecl TBBlit16ZT(unsigned short*, unsigned short*, int, int, int, int, int, int); // 0x0041b7c0
extern unsigned char g_tbShade[32];    // 0x0046e290
void __cdecl TBBlit16T(unsigned short*, unsigned short*, int, int, int, int, int, int); // 0x0041bab0

// ---- end helpers ----

// DECOMP: stand-in. DrawBitmap is the first original function of this TU, but its shared
// epilogue (cost 10) is only kept un-duplicated when some other function body is emitted
// first (compiler_rules.md E1); the original TU probably compiled an inline/COMDAT first.
void __fastcall TBBufferDraw_FirstFunctionStandIn() {}

// Draw img (TBImage) with its top-left at (x, y).  8-bit images can go to 8- or 16-bit buffers
// (the latter through the image's remap table); 16-bit images only to 16-bit buffers.
// FUNCTION: PINBALL 0x004191e0
void TBBuffer::DrawBitmap(void* bmp, int x, int y, int fl)
{
    TBImageX* img = (TBImageX*)bmp;
    if (!img || this == g_tbNullBuffer)
        return;
    if (PBArle_Draw(this, img, x, y, 0, 0))
        return;
    if (fl & 8)
        fl ^= 0xb;
    if (fl & 0xc) {
        DrawRotated((TBImage*)img, x, y, fl);
        return;
    }
    if (img->imgFlags & 3) {
        DrawPacked(img, x, y, 1.0f);
        return;
    }
    TBEdges e;
    GetClipEdges((TBRect*)&e);
    int w = img->w;
    int h = img->h;
    if (w + x <= e.left || h + y <= e.top || x >= e.right || y >= e.bottom)
        return;
    int clipB = 0;
    int clipR = 0;
    int row = 0;
    int col = 0;
    if (x < e.left) {
        col = e.left - x;
        x += col;
        w -= col;
    }
    if (w + x > e.right) {
        clipR = w - e.right + x;
        w -= clipR;
    }
    if (y < e.top) {
        row = e.top - y;
        y += row;
        h -= row;
    }
    if (h + y > e.bottom) {
        clipB = h - e.bottom + y;
        h -= clipB;
    }
    if (w <= 0 || h <= 0)
        return;
    Lock(0);
    char* dst = pitch * y + bpp * x + pixels;
    int dstSkip = pitch - bpp * w;
    int srcSkip;
    switch (fl & 3) {           // start corner and row step for the mirror/flip combination
    case 0:
        srcSkip = img->ystep - img->xstep * w;
        break;
    case 1:
        srcSkip = img->xstep * w + img->ystep;
        col = clipR + w - 1;
        break;
    case 2:
        srcSkip = -(img->xstep * w + img->ystep);
        row = clipB + h - 1;
        break;
    case 3:
        srcSkip = img->xstep * w - img->ystep;
        col = clipR + w - 1;
        row = clipB + h - 1;
        break;
    }
    char* src = img->bits + img->ystep * row + img->xstep * col;
    int mode = 0;
    if (flags & 1)
        mode = 1;
    if (flags & 0x100)
        mode |= 2;
    if (flags & 0x80) {
        // z-buffer covers the playfield view rect only
        g_tbZPtr = g_zBuffer + ((y - g_view->rect.y) * g_view->rect.w - g_view->rect.x + x);
        mode |= 4;
    }
    unsigned int f = flags;
    int z = f & 4;
    if (z)
        mode |= 8;
    if (f & 0x200)
        mode |= 0x10;
    if (img->xstep == 1 && bpp == 1) {
        TBBlitFn fn = g_tbBlit8[mode];
        if (f & 0x80)
            fn = TBBlit8Z;
        if (fn && dst)
            fn(dst, src, w, h, srcSkip, dstSkip, fl & 1, (x + y) & 1);
    } else if (img->xstep == 1 && bpp == 2) {
        unsigned short* remap = img->remap;
        if (!remap) {
            TBError("TBBuffer::Draw(Bitmap) : Drawing to 16 bit buffer with a 8 bit bitmap that has no remap table.");
        } else {
            TBRemapBlitFn fn;
            if (fl & 1)
                fn = g_tbBlit8to16M[mode];
            else
                fn = g_tbBlit8to16[mode];
            if (fn && dst)
                fn(dst, src, w, h, srcSkip, dstSkip, remap, (x + y) & 1);
        }
    } else if (img->xstep == 2 && bpp == 2) {
        TBBlitFn fn;
        if (z && (f & 0x80))
            fn = (TBBlitFn)TBBlit16ZT;
        else if (f & 0x80)
            fn = (TBBlitFn)TBBlit16Z;
        else if (z)
            fn = (TBBlitFn)TBBlit16T;
        else
            fn = g_tbBlit16[mode];
        if (fn && dst)
            fn(dst, src, w, h, srcSkip, dstSkip, fl & 1, (x + y) & 1);
    }
    Unlock(0);
    if (surface && (flags & 0x10))
        surface->Add(x, y, w, h, &clip);
}

// 90-degree rotated draw: the image's w/h swap on screen.  Only 8-bit to 8-bit is implemented.
// FUNCTION: PINBALL 0x00419620
void TBBuffer::DrawRotated(TBImage* img, int x, int y, unsigned int fl)
{
    if (!img || this == g_tbNullBuffer)
        return;
    if (!(fl & 0xc))
        fl |= 4;
    TBEdges e;
    GetClipEdges((TBRect*)&e);
    int w = img->h;
    int h = img->w;
    if (w + x <= e.left || h + y <= e.top || x >= e.right || y >= e.bottom)
        return;
    int skipY = 0;
    int skipX = 0;
    if (x < e.left) {
        skipX = e.left - x;
        x += skipX;
        w -= skipX;
    }
    if (w + x > e.right)
        w = e.right - x;
    if (y < e.top) {
        skipY = e.top - y;
        y += skipY;
        h -= skipY;
    }
    if (h + y > e.bottom)
        h = e.bottom - y;
    if (w <= 0 || h <= 0)
        return;
    Lock(0);
    char* dst = pitch * y + bpp * x + pixels;
    int skip = pitch - bpp * w;
    int sx;
    int sy;
    int row;
    int col;
    switch (fl & 3) {
    case 0:
        sx = -img->ystep;
        sy = (img->ystep * w + 1) * img->xstep;
        col = skipY;
        row = img->h - skipX - 1;
        break;
    case 1:
        sx = -img->ystep;
        sy = (img->ystep * w - 1) * img->xstep;
        col = img->w - skipY - 1;
        row = img->h - skipX - 1;
        break;
    case 2:
        sx = img->ystep;
        sy = (1 - img->ystep * w) * img->xstep;
        col = skipY;
        row = skipX;
        break;
    case 3:
        sx = img->ystep;
        sy = (-1 - img->ystep * w) * img->xstep;
        col = img->w - skipY - 1;
        row = skipX;
        break;
    }
    short xs = img->xstep;
    char* src = img->bits + img->ystep * row + xs * col;
    unsigned int f = flags;
    int mode = 0;
    if (f & 1)
        mode = 1;
    if (f & 0x100)
        mode |= 2;
    if (f & 0x80)
        mode |= 4;
    if (f & 4)
        mode |= 8;
    if (f & 0x200)
        mode |= 0x10;
    if (xs == 1 && bpp == 1) {
        TBRotBlitFn fn = g_tbRotBlit8[mode];
        if (fn && dst)
            fn(dst, src, w, h, sx, sy, skip, (x + y) & 1);
    }
    Unlock(0);
    if (surface && (flags & 0x10))
        surface->Add(x, y, w, h, &clip);
}

// Scaling blitters (16 args): fn(src, srcYStep, srcW, srcH, fullSrcW, fullSrcH, dst, dstSkip,
// w, h, fullW, fullH, clipLeft, clipTop, extra, parity); extra = mirror bit or remap table.
typedef void (__cdecl* TBScaleFn)(char* src, int ys, int sw, int sh, int fsw, int fsh, char* dst,
                                  int dstSkip, int w, int h, int fw, int fh, int cx, int cy,
                                  int extra, int parity);
extern TBScaleFn g_tbScale16[];     // 0x00473f58 16 -> 16
extern TBScaleFn g_tbScale8to16[];  // 0x004740f8
extern TBScaleFn g_tbScale8to16M[]; // 0x00474178 (mirrored)
extern TBScaleFn g_tbScale8[];      // 0x00474398 8 -> 8

// Draw img stretched to w x h at (x, y); same format rules as DrawBitmap.
// FUNCTION: PINBALL 0x00419900
void TBBuffer::DrawScaled(void* bmp, int x, int y, int w, int h, int fl)
{
    TBImageX* img = (TBImageX*)bmp;
    int drawn = 0;
    if (!img || this == g_tbNullBuffer || w <= 0 || h <= 0)
        return;
    if (fl & 8)
        fl ^= 0xb;
    if (fl & 0xc) {
        DrawScaledRotated((TBImage*)img, x, y, w, h, fl);
        return;
    }
    TBEdges e;
    GetClipEdges((TBRect*)&e);
    int sx = 0;
    int sy = 0;
    int sw = img->w;
    int sh = img->h;
    int fh = h;
    int fsw = sw;
    int fsh = sh;
    int fw = w;
    int cy = 0;
    int cx = 0;
    if (x < e.left) {
        cx = e.left - x;
        x += cx;
        w -= cx;
        sx = cx * sw / fw;
    }
    if (x + w > e.right) {
        int c = x - e.right + w;
        w -= c;
        sw -= c * sw / fw;
    }
    if (y < e.top) {
        cy = e.top - y;
        y += cy;
        h -= cy;
        sy = cy * sh / fh;
    }
    if (h + y > e.bottom) {
        int c = y - e.bottom + h;
        h -= c;
        sh -= c * sh / fh;
    }
    if (w <= 0 || h <= 0 || sw <= 0 || sh <= 0)
        return;
    int x0 = x;
    Lock(0);
    int dstSkip;
    int ys;
    switch (fl & 3) {
    case 0:
        dstSkip = pitch - bpp * w;
        ys = img->ystep;
        break;
    case 1:
        dstSkip = bpp * w + pitch;
        x = x + w - 1;
        ys = img->ystep;
        sx = fsw - sw;
        break;
    case 2:
        dstSkip = pitch - bpp * w;
        ys = -img->ystep;
        sy = fsh - sy - 1;
        break;
    case 3:
        dstSkip = bpp * w + pitch;
        ys = -img->ystep;
        sx = fsw - sw;
        sy = fsh - sy - 1;
        x = x + w - 1;
        break;
    }
    short xs = img->xstep;
    char* src = img->bits + img->ystep * sy + xs * sx;
    char* dst = pitch * y + bpp * x + pixels;
    int mode = 0;
    unsigned int f = flags;
    if (f & 1)
        mode = 1;
    if (f & 0x100)
        mode |= 2;
    if (f & 0x80)
        mode |= 4;
    if (f & 4)
        mode |= 8;
    if (f & 0x200)
        mode |= 0x10;
    if (img->xstep == 1 && bpp == 1) {
        TBScaleFn fn = g_tbScale8[mode];
        if (!fn)
            goto done;
        fn(src, ys, sw, sh, fsw, fsh, dst, dstSkip, w, h, fw, fh, cx, cy, fl & 1, (x + y) & 1);
    } else if (xs == 1 && bpp == 2) {
        unsigned short* remap = img->remap;
        if (!remap) {
            TBError("TBBuffer::Draw(Bitmap) : Drawing to 16 bit buffer with a 8 bit bitmap that has no remap table.");
            goto done;
        }
        TBScaleFn fn;
        if (fl & 1)
            fn = g_tbScale8to16M[mode];
        else
            fn = g_tbScale8to16[mode];
        if (!fn)
            goto done;
        fn(src, ys, sw, sh, fsw, fsh, dst, dstSkip, w, h, fw, fh, cx, cy, (int)remap, (x + y) & 1);
    } else if (img->xstep == 2 && bpp == 2) {
        TBScaleFn fn = g_tbScale16[mode];
        if (!fn)
            goto done;
        fn(src, ys, sw, sh, fsw, fsh, dst, dstSkip, w, h, fw, fh, cx, cy, fl & 1, (x + y) & 1);
    } else
        goto done;
    drawn = 1;
done:
    Unlock(0);
    if (drawn && surface && (flags & 0x10))
        surface->Add(x0, y, w, h, &clip);
}

// Plain memory buffers need no locking (TBDDBuffer overrides Lock/Unlock).
// FUNCTION: PINBALL 0x00419de0
// SYMBOL: ?Lock@TBBuffer@@UAEXH@Z
void TBBuffer::Lock(int a)
{
}

// FUNCTION: PINBALL 0x00419df0
void TBBuffer::SetPalette(int a)
{
    if (palette)
        palette->Apply(a);
}

// FUNCTION: PINBALL 0x00419e10
// SYMBOL: ?GetDC@TBBuffer@@UAEHXZ
int TBBuffer::GetDC()
{
    return 0;
}

// FUNCTION: PINBALL 0x00419e20
// SYMBOL: ?GetPixelFormat@TBBuffer@@UAEHXZ
int TBBuffer::GetPixelFormat()
{
    return pixelFormat;
}

extern TBScaleFn g_tbScaleRot8[];   // 0x004744e0 8 -> 8, rotated

// Stretched + rotated; 8-bit to 8-bit only.
// FUNCTION: PINBALL 0x00419e30
void TBBuffer::DrawScaledRotated(TBImage* bmp, int x, int y, int w, int h, unsigned int fl)
{
    TBImageX* img = (TBImageX*)bmp;
    unsigned int drawn = 0;
    if (!img || this == g_tbNullBuffer || w <= 0 || 0 >= h)
        return;
    unsigned int m;
    m = ((~fl >> 1) & 1) | ((fl & 1) << 1) | (0xc & fl);
    TBEdges e;
    GetClipEdges((TBRect*)&e);
    int sx = 0;
    int sw = img->w;
    int sy = 0;
    int sh = img->h;
    int fsw = sw;
    int fsh = sh;
    int cx;
    cx = 0;
    int cy = 0;
    int fh = h;
    int fw = w;
    if (x < e.left) {
        { cx = e.left - x;
        x += cx;
        h -= cx; }
        sy = cx * sh / fh;
        sh -= sy;
    }
    if (x + h > e.right) {
        int c = x + h - e.right;
        h -= c;
        sh = sh - (c * fsh / fh);
    }
    if (y < e.top) {
        cy = e.top - y;
        y += cy;
        w -= cy;
        sx = cy * sw / fw;
        sw -= sx;
    }
    if (y + w > e.bottom) {
        int c;
        c = w + y + -e.bottom;
        w -= c;
        sw -= c * fsw / fw;
    }
    if (w <= 0 || h <= 0 || sw <= 0 || 0 >= sh)
        return;
    int y0;
    long x0 = x;
    y0 = y;
    int ys, dstSkip;
    Lock(0);
    switch (m & 3) {
    case 0:
        dstSkip = pitch + -bpp * h;
        ys = img->ystep;
        break;
    case 1:
        dstSkip = pitch + bpp * h;
        ys = img->ystep;
        x += h - 1;
        sy = (fsh + -sh) - sy;
        break;
    case 2:
        dstSkip = -(pitch + bpp * h);
        y += w - 1;
        ys = img->ystep;
        sx = -sx + (fsw - sw);
        break;
    case 3:
        dstSkip = bpp * h + -pitch;
        y = w + y - 1;
        x = h - 1 + x;
        ys = img->ystep;
        sx = (fsw - sw) + -sx;
        sy = (fsh - sh) - sy;
        break;
    }
    short xs = img->xstep;
    char* src = img->bits + img->ystep * sy + xs * sx;
    char* dst = pixels + bpp * x + pitch * y;
    int mode = 0;
    unsigned int f = flags;
    if (1 & f)
        mode = 1;
    if (f & 0x100)
        mode |= 2;
    if (f & 0x80)
        mode |= 4;
    if (f & 4)
        mode |= 8;
    if (f & 0x200)
        mode = mode | (0x10);
    if (xs == 1 && bpp == 1) {
        TBScaleFn fn = *(g_tbScaleRot8 + mode);
        if (fn != 0) {
            { fn(src, ys, sw, sh, fsw, fsh, dst, dstSkip, w, h, fw, fh, cy, cx, m & 1, (y + x) & 1);
            drawn = 1; }
        }
    }
    Unlock(0);
    if (drawn && surface && (0x10 & flags))
        surface->Add(x0, y0, h, w, &clip);
}

// Throw away the dirty rects without presenting them.
// FUNCTION: PINBALL 0x0041a230
void TBBuffer::ClearDirty()
{
    if (surface)
        surface->Clear();
}

// Filled rect in the current colour with flag 8, else a 1-pixel outline.
// FUNCTION: PINBALL 0x0041a240
void TBBuffer::FillRect(TBRect* r)
{
    int x = r->x;
    int y = r->y;
    int drew = 0;
    int w = r->w;
    int h = r->h;
    if (w <= 0 || h <= 0 || this == g_tbNullBuffer)
        return;
    if (!(flags & 8)) {
        int x1 = x + w - 1;
        DrawLine(&TBRect(x, y, x1, y));
        int y1 = h + y - 1;
        DrawLine(&TBRect(x1, y, x1, y1));
        DrawLine(&TBRect(x, y1, x1, y1));
        DrawLine(&TBRect(x, y, x, y1));
        return;
    }
    TBEdges e;
    GetClipEdges((TBRect*)&e);
    if (x < e.left) {
        w += x - e.left;
        x = e.left;
    }
    if (y < e.top) {
        h += y - e.top;
        y = e.top;
    }
    if (x + w > e.right)
        w = e.right - x;
    if (h + y > e.bottom)
        h = e.bottom - y;
    if (w <= 0 || h <= 0)
        return;
    if (w == 1 || h == 1) {
        DrawLine(&TBRect(x, y, x + w - 1, h + y - 1));
        return;
    }
    Lock(0);
    unsigned int f = flags;
    int mode = 0;
    if (f & 1)
        mode = 1;
    if (f & 0x100)
        mode |= 2;
    if (f & 0x80)
        mode |= 4;
    if (f & 4)
        mode |= 8;
    if (f & 0x200)
        mode |= 0x10;
    int n = bpp;
    int p = pitch;
    char* dst = pixels + bpp * x + p * y;
    TBFillFn fn;
    if (n == 1)
        fn = g_tbFill8[mode];
    else if (n == 2)
        fn = g_tbFill16[mode];
    else
        goto done;
    if (fn && pixels) {
        fn(dst, p - n * w, w, h, color, (x + y) & 1);
        drew = 1;
    }
done:
    Unlock(0);
    if (drew && surface && (flags & 0x10))
        surface->Add(x, y, w, h, &clip);
}

// Line from (r->x, r->y) to (r->w, r->h): the rect holds two end points here.  The line is
// rasterised into spans in g_pool, then filled.  Note it calls Remove, not Add, on the dirty list.
// FUNCTION: PINBALL 0x0041a500
void TBBuffer::DrawLine(TBRect* r)
{
    if (this == g_tbNullBuffer)
        return;
    TBEdges e;
    GetClipEdges((TBRect*)&e);
    e.right--;
    e.bottom--;
    TBPt p[2];
    p[0].x = r->x;
    p[0].y = r->y;
    p[1].x = r->w;
    p[1].y = r->h;
    if (!TBClipLine(&p[0], &p[1], &e))
        return;
    TBLineSpans(g_pool.base, &p[0], &p[1]);
    g_pool.firstRow = p[0].y;
    if (p[0].y >= p[1].y)
        g_pool.firstRow = p[1].y;
    g_pool.rowCount = (p[0].y - p[1].y < 0 ? p[1].y - p[0].y : p[0].y - p[1].y) + 1;
    g_pool.cur = g_pool.base;
    g_pool.remaining = g_pool.capacity - g_pool.rowCount - 1;
    Lock(0);
    if (bpp == 1)
        TBFillSpans8(pixels, pitch, g_pool.cur, g_pool.firstRow, color);
    else if (bpp == 2)
        TBFillSpans16(pixels, pitch, g_pool.cur, g_pool.firstRow, color);
    Unlock(0);
    if (surface && (flags & 0x10))
        surface->Remove(r, &clip);
}

// Ellipse centred on (r->x, r->y) with radii r->w, r->h; filled with flag 8.
// FUNCTION: PINBALL 0x0041a650
void TBBuffer::DrawEllipse(TBRect* r)
{
    if (this == 0 || this == g_tbNullBuffer)
        return;
    TBEdges e; // ell
    int x = r->x;
    int w = r->w;
    e.left = x - w;
    int y = r->y;
    int h = r->h;
    e.top = y - h;
    e.right = w + x - 1;
    e.bottom = h + y - 1;
    if (flags & 8)
        TBFilledEllipseSpans(g_pool.base, &e);
    else
        TBEllipseSpans(g_pool.base, &e);
    g_pool.firstRow = e.top;
    g_pool.rowCount = e.bottom - e.top + 1;
    g_pool.cur = g_pool.base;
    g_pool.remaining = g_pool.capacity - 1 - g_pool.rowCount;
    if (TBClipSpans(&g_pool, &clip))
        return;
    Lock(0);
    if (bpp == 1)
        TBFillSpans8(pixels, pitch, g_pool.cur, g_pool.firstRow, color);
    else if (bpp == 2)
        TBFillSpans16(pixels, pitch, g_pool.cur, g_pool.firstRow, color);
    Unlock(0);
    if (surface && (flags & 0x10)) {
        int left = e.left, top = e.top, right = e.right, bottom = e.bottom;
        TBRect d(left, top, right - left, bottom - top);
        surface->Add(d.x, d.y, d.w, d.h, &clip);
    }
}

// Single pixel in the current colour (dirty rect not clipped).
// FUNCTION: PINBALL 0x0041a7e0
void TBBuffer::Plot(const TBPoint& p)
{
    if (p.x >= clip.x && p.x < clip.x + clip.w && p.y >= clip.y && p.y < clip.y + clip.h) {
        Lock(0);
        int n = bpp;
        unsigned int c = color;
        char* dst = pixels + pitch * p.y + p.x * n;
        if (n == 1)
            *dst = (char)c;
        else if (n == 2)
            *(short*)dst = (short)c;
        Unlock(0);
        if (surface && (flags & 0x10))
            surface->Add(p.x, p.y, 1, 1, 0);
    }
}

// Draw with the buffer's TBFont when it has one, otherwise through a GDI text control.
// FUNCTION: PINBALL 0x0041a870
void TBBuffer::DrawText(const char* s, int x, int y)
{
    if (font) {
        ((TBFont*)font)->Draw(this, s, x, y, -1);
        return;
    }
    TBBuffer* old = SetCurrent(this);
    TBWinTextControl tc;
    tc.DrawString(s, x, y, (unsigned int)-1);
    SetCurrent(old);
}

// FUNCTION: PINBALL 0x0041a920
void TBBuffer::GetClipRect(TBRect* r)
{
    if (r)
        *r = clip;
}

// Clip as {left, top, right, bottom} (right/bottom exclusive), stored in a TBRect.
// FUNCTION: PINBALL 0x0041a950
void TBBuffer::GetClipEdges(TBRect* r)
{
    if (r) {
        r->x = clip.x;
        r->w = clip.w + clip.x;
        r->y = clip.y;
        r->h = clip.h + clip.y;
    }
}

// Liang-Barsky with t in 16.16 fixed point (0x10000 = whole line); end points rounded.
// FUNCTION: PINBALL 0x0041b280
int __fastcall TBClipLine(TBPt* a, TBPt* b, TBEdges* e)
{
    unsigned int left;
    int ok = 0;
    left = e->left;
    int right = e->right;
    unsigned int top = e->top;
    int x0 = a->x;
    unsigned int y0;
    int bottom = e->bottom;
    y0 = a->y;
    int y1 = b->y;
    int x1 = b->x;
    int tE;
    int tL;
    tE = 0;
    int dx;
    tL = 0x10000;
    dx = -x0 + x1;
    int rx = dx < 0 ? -0x8000 : 0x8000;
    if (TBClipT(-dx, x0 - left, &tE, &tL) && TBClipT(dx, right - x0, &tE, &tL)) {
        int dy = y1 - y0;
        int ry = dy < 0 ? -0x8000 : 0x8000;
        if (TBClipT(-dy, y0 - top, &tE, &tL) && TBClipT(dy, bottom - y0, &tE, &tL)) {
            if (tL < 0x10000) {
                x1 = (dx * tL + rx) / 65536 + x0;
                y1 = (dy * tL + ry) / 65536 + y0;
            }
            if (tE > 0) {
                x0 += (dx * tE + rx) / 65536;
                y0 += (dy * tE + ry) / 65536;
            }
            ok = 1;
        }
    }
    a->x = x0;
    a->y = y0;
    b->y = y1;
    b->x = x1;
    return ok;
}

// One edge test: p = direction component, q = distance to the edge.  0 = line rejected.
// FUNCTION: PINBALL 0x0041b450
int __fastcall TBClipT(int p, int q, int* tE, int* tL)
{
    int ok = 1;
    if (p < 0) {
        int t = (q << 16) / p;
        if (t > *tL)
            ok = 0;
        else if (t > *tE)
            *tE = t;
    } else if (p > 0) {
        int t = (q << 16) / p;
        if (t < *tE)
            ok = 0;
        else if (t < *tL)
            *tL = t;
    } else if (q < 0) {
        ok = 0;
    }
    return ok;
}

// Trims the span rows in pool to clip (rows above/below dropped, spans cut at left/right, fully
// outside spans flagged hidden).  Returns true when nothing is visible.
// FUNCTION: PINBALL 0x0041b4b0
bool __fastcall TBClipSpans(PBPool* pool, TBRect* clip)
{
    int skip = 0;
    bool vis = false;
    int left = clip->x;
    int right = clip->w + left - 1;
    int top = clip->y;
    int h = clip->h;
    int first = pool->firstRow;
    int bottom = h + top - 1;
    if (first > bottom)
        return true;
    if (pool->rowCount + first < top)
        return true;
    // The skip is not kept in a temp: a `d` local for it moves top/first to swapped registers.
    if (top - first > 0)
        skip = top - first;
    else
        vis = true;
    int row = first + skip;
    TBSpan* s = (TBSpan*)pool->cur + skip;
    TBSpan* prev = s;
    for (; s; s = s->next) {
        if (s->x > right || s->x + s->len < left) {
            s->flags |= 4;
        } else {
            if (!vis)
                vis = true;
            int d = s->x - left;
            if (d < 0) {
                s->x -= d;
                s->len += d;
                s->x0 = s->x;
                s->flags |= 8;
            }
            d = right - s->len - s->x;
            if (d < 0) {
                s->len += d;
                s->x1 = s->len + s->x;
                s->flags |= 0x10;
            }
        }
        if (s->flags & 0x20) {
            if (row > bottom) {
                prev->next = 0;
                break;
            }
            row++;
            if (!vis)
                skip++;
        }
        prev = s;
    }
    if (vis) {
        pool->cur = (char*)((TBSpan*)pool->cur + skip);
        skip += pool->firstRow;
        pool->rowCount = row - skip;
        pool->firstRow = skip;
        ((TBSpan*)pool->cur)->flags = 0;
    }
    return !vis;
}

// 8-bit z-tested copy (z rows are 800 wide); mirror walks the source right to left.
// FUNCTION: PINBALL 0x0041b600
void __cdecl TBBlit8Z(char* dst, char* src, int w, int h, int srcSkip, int dstSkip, int mirror, int parity)
{
    short* z = g_tbZPtr;
    if (!mirror) {
        for (; h; h--) {
            for (int n = w; n; n--) {
                char c = *src;
                if (c && g_tbBufferZ <= *z)
                    *dst = c;
                dst++;
                src++;
                z++;
            }
            src += srcSkip;
            dst += dstSkip;
            z += 800 - w;
        }
    } else {
        for (; h; h--) {
            for (int n = w; n; n--) {
                char c = *src;
                if (c && g_tbBufferZ <= *z)
                    *dst = c;
                dst++;
                src--;
                z++;
            }
            src += srcSkip;
            dst += dstSkip;
            z += 800 - w;
        }
    }
}

// 16-bit z-tested copy.
// FUNCTION: PINBALL 0x0041b6e0
void __cdecl TBBlit16Z(short* dst, short* src, int w, int h, int srcSkip, int dstSkip, int mirror, int parity)
{
    short* z = g_tbZPtr;
    if (!mirror) {
        for (; h; h--) {
            for (int n = w; n; n--) {
                short c = *src;
                if (c && g_tbBufferZ <= *z)
                    *dst = c;
                dst++;
                src++;
                z++;
            }
            src = (short*)((char*)src + srcSkip);
            dst = (short*)((char*)dst + dstSkip);
            z += 800 - w;
        }
    } else {
        for (; h; h--) {
            for (int n = w; n; n--) {
                short c = *src;
                if (c && g_tbBufferZ <= *z)
                    *dst = c;
                dst++;
                src--;
                z++;
            }
            src = (short*)((char*)src + srcSkip);
            dst = (short*)((char*)dst + dstSkip);
            z += 800 - w;
        }
    }
}

// 16-bit z-tested blend.  Small images (< 30x25) are treated as shade masks: the source
// blue channel scales the destination (through g_tbShade, or directly on the mirrored path).
// Larger images are averaged 50/50 with the destination.
// DECOMP: `short c` on the mirrored path scores closer (same results: every use masks to 5 bits)
// although the original shifts with shr; the exact type there is still open.
// FUNCTION: PINBALL 0x0041b7c0
void __cdecl TBBlit16ZT(unsigned short* dst, unsigned short* src, int w, int h, int srcSkip, int dstSkip, int mirror, int parity)
{
    short* z = g_tbZPtr;
    bool small = w < 30 && h < 25;
    unsigned short r, g, b, d;
    if (!mirror) {
        for (; h; h--) {
            for (int n = w; n; n--) {
                unsigned short c = *src;
                if (c && g_tbBufferZ <= *z) {
                    d = *dst;
                    if (small) {
                        unsigned short a = g_tbShade[c & 0x1f];
                        r = (((d >> 10) & 0x1f) * a) / 32;
                        g = (((d >> 5) & 0x1f) * a) / 32;
                        b = ((d & 0x1f) * a) / 32;
                    } else {
                        r = ((d >> 10) & 0x1f) + ((c >> 10) & 0x1f);
                        g = ((d >> 5) & 0x1f) + ((c >> 5) & 0x1f);
                        b = (d & 0x1f) + (c & 0x1f);
                        r >>= 1;
                        g >>= 1;
                        b >>= 1;
                    }
                    *dst = (((r << 5) + g) << 5) + b;
                }
                dst++;
                src++;
                z++;
            }
            src = (unsigned short*)((char*)src + srcSkip);
            dst = (unsigned short*)((char*)dst + dstSkip);
            z += 800 - w;
        }
    } else {
        for (; h; h--) {
            for (int n = w; n; n--) {
                short c = *src;
                if (c && g_tbBufferZ <= *z) {
                    d = *dst;
                    unsigned short a = c & 0x1f;
                    if ((unsigned short)c & ~0x1f)
                        small = false;
                    if (small) {
                        r = (((d >> 10) & 0x1f) * a) / 32;
                        g = (((d >> 5) & 0x1f) * a) / 32;
                        b = ((d & 0x1f) * a) / 32;
                    } else {
                        // DECOMP: short c with unsigned-cast shifts (shr). The two terms need DIFFERENT casts:
                        // one shared `(unsigned int)c` is CSE'd into a long-lived temp that moves c/d to other
                        // registers. d is one function-scope variable shared by both loops (with r, g, b):
                        // block-local d's put c and d in swapped registers here.
                        r = (((unsigned short)c >> 10) & 0x1f) + ((d >> 10) & 0x1f);
                        g = (((unsigned int)c >> 5) & 0x1f) + ((d >> 5) & 0x1f);
                        b = (d & 0x1f) + (c & 0x1f);
                        r >>= 1;
                        g >>= 1;
                        b >>= 1;
                    }
                    *dst = (((r << 5) + g) << 5) + b;
                }
                dst++;
                src--;
                z++;
            }
            src = (unsigned short*)((char*)src + srcSkip);
            dst = (unsigned short*)((char*)dst + dstSkip);
            z += 800 - w;
        }
    }
}

// 16-bit 50/50 blend with the destination, no z-test.
// FUNCTION: PINBALL 0x0041bab0
void __cdecl TBBlit16T(unsigned short* dst, unsigned short* src, int w, int h, int srcSkip, int dstSkip, int mirror, int parity)
{
    if (!mirror) {
        for (; h; h--) {
            for (int n = w; n; n--) {
                unsigned short c = *src;
                if (c) {
                    unsigned short d = *dst;
                    unsigned short r = ((d >> 10) & 0x1f) + ((c >> 10) & 0x1f);
                    unsigned short g = ((d >> 5) & 0x1f) + ((c >> 5) & 0x1f);
                    unsigned short b = (d & 0x1f) + (c & 0x1f);
                    r >>= 1;
                    g >>= 1;
                    b >>= 1;
                    *dst = (((r << 5) + g) << 5) + b;
                }
                dst++;
                src++;
            }
            src = (unsigned short*)((char*)src + srcSkip);
            dst = (unsigned short*)((char*)dst + dstSkip);
        }
    } else {
        for (; h; h--) {
            for (int n = w; n; n--) {
                unsigned short c = *src;
                if (c) {
                    unsigned short d = *dst;
                    unsigned short r = ((d >> 10) & 0x1f) + ((c >> 10) & 0x1f);
                    unsigned short g = ((d >> 5) & 0x1f) + ((c >> 5) & 0x1f);
                    unsigned short b = (d & 0x1f) + (c & 0x1f);
                    r >>= 1;
                    g >>= 1;
                    b >>= 1;
                    *dst = (((r << 5) + g) << 5) + b;
                }
                dst++;
                src--;
            }
            src = (unsigned short*)((char*)src + srcSkip);
            dst = (unsigned short*)((char*)dst + dstSkip);
        }
    }
}
