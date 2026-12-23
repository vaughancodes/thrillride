// tbbuffer.cpp: TBBuffer (Toolbox drawing buffer), Pinball.exe 0x00418a30-0x0041bc10.
// Inside the game range, so built with the default flags (/GX). The drawing methods
// 0x004191e0-0x0041a980 are in tbbuffer_draw.cpp (written in parallel; same TU originally).
//
// A TBBuffer is a block of 8- or 16-bit pixels (8-bit buffers own a TBPalette) with a clip rect,
// current colour, flags and an optional dirty-rect list.  All buffers sit on a circular list
// through `next`; g_tbCurBuffer is the one the drawing helpers use (SetCurrent caches its size,
// colour and flags in globals).  A buffer can be linked to another (e.g. the DirectDraw surface
// it is shown on): Invalidate copies a rect across to the linked buffer.
// Colour values (SetColor): 0..255 = palette index, 0x0001xxxx = RGB555, 0x01BBGGRR = 24-bit RGB;
// they are converted to the buffer's own pixel format when set.
// Flags seen here: 0x08 filled shapes (else FillRect/DrawEllipse draw outlines), 0x10 keep a dirty list, 0x40 linked buffer is a
// different size (scale on Invalidate); any bit in 0xffff0000 locks the flags.
#include "pinball/pbdraw_tb.h"   // TBRect, TBBuffer + helper types, TBMemAlloc/TBAssert

// Toolbox message/view registry (0x4377d0): forgets a buffer that is being destroyed.
class TBMsg
{
public:
    static void __fastcall Forget(TBBuffer* buf);   // 0x004377d0
};

void __cdecl TBError(const char* fmt, ...);   // 0x00402040 (compiled out)

TBBuffer* g_tbCurBuffer;        // 0x0047b120
int g_tbCurWidth;               // 0x0047b130
int g_tbCurHeight;              // 0x0047b134
unsigned int g_tbCurColor;      // 0x0047b138
unsigned int g_tbCurFlags;      // 0x0047b13c
TBBitmap g_tbBitmap;            // 0x0047b108  shared result of GetBitmap (one at a time)

// depth is in bits (8/16); rows are padded to 4 bytes.  alloc: allocate pixels now.
// FUNCTION: PINBALL 0x00418a30
// SYMBOL: ??0TBBuffer@@QAE@HHHH@Z
TBBuffer::TBBuffer(int w, int h, int depth, int alloc)
{
    memset(&valid, 0, 0x5c);
    width = w;
    height = h;
    bpp = depth / 8;
    clip.x = 0;
    pitch = (bpp * w + 3) & ~3;
    clip.y = 0;
    clip.w = w;
    clip.h = h;
    flags = 1;
    valid = 1;
    pixelFormat = 0x22b;
    if (!g_tbCurBuffer)
        g_tbCurBuffer = this;
    next = g_tbCurBuffer->next;
    g_tbCurBuffer->next = this;
    if (alloc)
        AllocateImage();
}

// FUNCTION: PINBALL 0x00418b10
// SYMBOL: ??_GTBBuffer@@UAEPAXI@Z

// Same size/format/colour/flags as src, linked to it.
// FUNCTION: PINBALL 0x00418b30
// SYMBOL: ??0TBBuffer@@QAE@PAV0@H@Z
TBBuffer::TBBuffer(TBBuffer* src, int alloc)
{
    if (!src) {                 // no source: object destroys itself
        memset(this, 0, 0x60);
        delete this;
        return;
    }
    memset(&valid, 0, 0x5c);
    width = src->width;
    height = src->height;
    int b = src->bpp;
    { pitch = (width * b + 3) & ~3;
    clip.w = width;
    bpp = b;
    clip.x = 0;
    clip.y = 0;
    clip.h = height; }
    color = src->color;
    flags = src->flags;
    font = src->font;
    valid = 1;
    pixelFormat = src->pixelFormat;
    if (!g_tbCurBuffer)
        g_tbCurBuffer = this;
    next = g_tbCurBuffer->next;
    g_tbCurBuffer->next = this;
    SetLinked(src);
    if (alloc)
        AllocateImage();
}

// FUNCTION: PINBALL 0x00418c40
TBBuffer::~TBBuffer()
{
    if (this == g_tbNullBuffer)   // the static null buffer is never torn down
        return;
    TBMsg::Forget(this);
    TBBuffer* p = this;
    while (p->next != this)     // unlink from the circular buffer list
        p = p->next;
    p->next = next;
    if (this == g_tbCurBuffer)
        SetCurrent(g_tbNullBuffer);
    TBMemFree(pixels);
    if (palette)
        delete palette;
    TBDirtyList* d = surface;
    if (d) {
        d->Clear();
        delete d;
    }
}

// FUNCTION: PINBALL 0x00418cf0
void TBBuffer::AllocateImage()
{
    if (pixels || !width || !height || !pitch)
        return;
    pixels = (char*)TBMemAlloc(pitch * height, 0);
    if (!pixels)
        TBError("TBBuffer::AllocateImage : Unable to allocate image for buffer!\n"
                "Width = %d,  Height = %d,  Stride = %d", width, height, pitch);
    if (bpp == 1)               // 8-bit buffers get their own palette
        palette = new TBPalette(0, false);
}

// Make b the target of the drawing helpers; returns the previous current buffer.
// FUNCTION: PINBALL 0x00418db0
TBBuffer* __fastcall TBBuffer::SetCurrent(TBBuffer* b)
{
    TBBuffer* old = g_tbCurBuffer;
    g_tbCurBuffer = b;
    g_tbCurWidth = b->width;
    g_tbCurHeight = b->height;
    g_tbCurColor = b->color;
    g_tbCurFlags = b->flags;
    return old;
}

// FUNCTION: PINBALL 0x00418de0
void TBBuffer::SetLinked(TBBuffer* b)
{
    linked = b;
}

// FUNCTION: PINBALL 0x00418df0
// Copies srcRect of this buffer to dstRect of dst (scaling when the sizes differ).
void TBBuffer::Copy(TBRect* srcRect, TBBuffer* dst, TBRect* dstRect)
{
    TBRect r;
    TBRect saved;
    if (!srcRect || !dst || !dstRect || dstRect->w <= 0 || dstRect->h <= 0 || srcRect->w <= 0 ||
        srcRect->h <= 0)
        return;
    TBBitmap* bmp = GetBitmap();
    if (!bmp)
        return;
    r = *dstRect;
    if (r.x < 0) {
        r.w += r.x;
        r.x = 0;
    }
    if (r.w + r.x > dst->width)
        r.w = dst->width - r.x;
    if (r.y < 0) {
        r.h += r.y;
        r.y = 0;
    }
    if (r.h + r.y > dst->height)
        r.h = dst->height - r.y;
    if (r.w <= 0 || r.h <= 0)
        return;
    unsigned int old = dst->ClearFlags(0xffef);   // plain copy: everything off but dirty tracking
    dst->GetClipRect(&saved);
    dst->SetClipRect(&r);
    Lock(0);
    bmp->bits = pixels;         // after Lock: a TBDDBuffer only has pixels while locked
    if (dstRect->w == srcRect->w && dstRect->h == srcRect->h)
        dst->DrawBitmap(bmp, dstRect->x - srcRect->x, dstRect->y - srcRect->y, 0);
    else
        dst->DrawScaled(bmp, dstRect->x - srcRect->x * dstRect->w / srcRect->w,
                        dstRect->y - srcRect->y * dstRect->h / srcRect->h,
                        bmp->width * dstRect->w / srcRect->w,
                        bmp->height * dstRect->h / srcRect->h, 0);
    Unlock(0);
    dst->SetClipRect(&saved);
    dst->SetFlags(old);
}

// Push rect (clipped to this buffer) to the linked buffer, scaled when flag 0x40 is set and
// shifted by the origin.
// FUNCTION: PINBALL 0x00419010
void TBBuffer::Invalidate(TBRect* rect)
{
    TBRect r = *rect;
    TBRect s;
    TBBuffer* l = linked;
    if (!l || !pixels)
        return;
    if (r.x < 0) {
        r.w += r.x;
        r.x = 0;
    }
    if (r.w + r.x > width)
        r.w = width - r.x;
    if (r.y < 0) {
        r.h += r.y;
        r.y = 0;
    }
    if (r.h + r.y > height)
        r.h = height - r.y;
    if (r.w <= 0 || r.h <= 0)
        return;
    if (!(flags & 0x40)) {
        s.y = r.y;
        s.w = r.w;
        s.h = r.h;
        s.x = r.x;
    } else {
        s.x = l->width * r.x / width;
        s.y = l->height * r.y / height;
        s.w = l->width * r.w / width;
        s.h = l->height * r.h / height;
    }
    s.x -= originX;
    s.y -= originY;
    Lock(1);
    Copy(&r, l, &s);
    Unlock(1);
}

// Describe this buffer as a TBBitmap so it can be drawn into another buffer.
// FUNCTION: PINBALL 0x00419180
TBBitmap* TBBuffer::GetBitmap()
{
    g_tbBitmap.width = (short)width;
    g_tbBitmap.height = (short)height;
    g_tbBitmap.depth = (short)bpp;
    g_tbBitmap.pitch = (short)pitch;
    g_tbBitmap.bits = pixels;
    if (palette) {
        g_tbBitmap.remap = *(unsigned short**)(palette->data + 0x800);   // TBPalette's remap table after the entries
        return &g_tbBitmap;
    }
    g_tbBitmap.remap = 0;
    return &g_tbBitmap;
}

struct TBRectPod { int x, y, w, h; };   // TBRect without its dtor (no EH state)

// ---- 0x0041a980-0x0041bc10 (0x004191e0-0x0041a980 are in tbbuffer_draw.cpp) ----
// Diagnostic format strings are relocated (masked), so they are abbreviated here.

// FUNCTION: PINBALL 0x0041a980
// Clip from edges: e is {left, top, right, bottom}, not x/y/w/h.  Clamps to the buffer and
// complains (debug only) when it had to.
// Note: the right-edge clamp stores x0 - width (a bug in the original, reproduced).
void TBBuffer::SetClipEdges(TBRect* e)
{
    int changed = 0;
    if (!e)
        return;
    TBRectPod o = *(TBRectPod*)e;
    int ox = o.x, oy = o.y, ow = o.w, oh = o.h;
    if (e->x < 0) {
        e->x = 0;
        changed = 1;
    }
    if (e->w < e->x) {
        TBError("SetClipRect; right < left (%d, %d)", ow, ox);
        return;
    }
    if (e->w - e->x > width) {
        changed = 1;
        e->w = e->x - width;
    }
    if (e->y < 0) {
        e->y = 0;
        changed = 1;
    }
    if (e->h < e->y) {
        TBError("SetClipRect; bottom < top (%d, %d)", oh, oy);
        return;
    }
    if (e->h - e->y > height) {
        e->h = height;
        changed = 1;
    }
    if (changed)
        TBError("SetClipRect; rect bigger than buffer (%d %d %d %d)", ox, oy, ow, oh);
    clip.x = e->x;
    clip.w = e->w - e->x;
    clip.y = e->y;
    clip.h = e->h - e->y;
}

// Clamps *r to the buffer in place and makes it the clip rect.
// FUNCTION: PINBALL 0x0041aa90
// SYMBOL: ?SetClipRect@TBBuffer@@QAEXPAVTBRect@@@Z
void TBBuffer::SetClipRect(TBRect* r)
{
    int changed = 0;
    if (!r)
        return;
    TBRectPod o = *(TBRectPod*)r;
    int ox = o.x, oy = o.y, ow = o.w, oh = o.h;
    if (r->x < 0) {
        r->w += r->x;
        r->x = 0;
        changed = 1;
    }
    // Reference locals bound here (not at the top, not just one of them) give the original's
    // `mov ebp,ecx; add ebp,[r+8]` operand order for the x + w sum below.
    int& rx = r->x;
    int& rw = r->w;
    if (rx > width) {
        TBError("SetClipRect; x > buffer width (%d)", rx);
        return;
    }
    if (rx + rw > width) {
        rw = width - rx;
        changed = 1;
    }
    if (rw < 0) {
        TBError("SetClipRect; width < 0 (%d, %d)", ox, ow);
        return;
    }
    if (r->y < 0) {
        r->h += r->y;
        r->y = 0;
        changed = 1;
    }
    if (r->y > height) {
        TBError("SetClipRect; y > buffer height (%d)", r->y);
        return;
    }
    if (r->h + r->y > height) {
        r->h = height - r->y;
        changed = 1;
    }
    if (r->h < 0) {
        TBError("SetClipRect; height < 0 (%d, %d)", oy, oh);
        return;
    }
    if (changed)
        TBError("SetClipRect; rect bigger than buffer (%d %d %d %d)", ox, oy, ow, oh);
    clip.x = rx;
    clip.w = rw;
    clip.y = r->y;
    clip.h = r->h;
}

// FUNCTION: PINBALL 0x0041abf0
// SYMBOL: ?SetClipRect@TBBuffer@@QAEXHHHH@Z
void TBBuffer::SetClipRect(int x, int y, int w, int h)
{
    int changed = 0;
    if (x < 0) {
        w += x;
        x = 0;
        changed = 1;
    }
    if (w + x > width) {
        w = width - x;
        changed = 1;
    }
    if (w < 0) {
        TBError("SetClipRect; net width < 0 (%d)", w);
        return;
    }
    if (y < 0) {
        h += y;
        y = 0;
        changed = 1;
    }
    if (y + h > height) {
        h = height - y;
        changed = 1;
    }
    if (h < 0) {
        TBError("SetClipRect; net height < 0 (%d)", h);
        return;
    }
    if (changed)
        TBError("SetClipRect; rect bigger than buffer (%d %d %d %d)", x, y, w, h);
    clip.h = h;
    clip.y = y;
    clip.x = x;
    clip.w = w;
}

extern unsigned char g_tbPalRGB[256][4];   // 0x0047acb0 current palette (r, g, b, flags)

// Set the drawing colour (see the colour formats at the top); returns the previous colour.
// FUNCTION: PINBALL 0x0041acc0
unsigned int TBBuffer::SetColor(unsigned int c)
{
    if (this == g_tbNullBuffer)
        return 0;
    if (bpp == 2 && !(c & 0xffffff00)) {        // palette index -> 555 via the current palette
        c = (((((g_tbPalRGB[c][0] & ~7) | 0x200) << 5) | (g_tbPalRGB[c][1] & ~7)) << 2) |
            (g_tbPalRGB[c][2] >> 3);
    } else if (bpp == 2 && (c & 0xff000000) == 0x1000000) {   // 0x01BBGGRR -> 555
        c = (((c & 0xf8) | 0x200) * 128) | (((((int)c >> 13) & 0x7c0) | (int)(c & 0xf800)) >> 6);
    } else if (bpp == 1 && (c & 0xffff0000) == 0x10000 && palette) {   // 555 -> nearest index
        unsigned char q[4];
        q[0] = (unsigned char)((unsigned short)c >> 10) << 3;
        q[1] = (unsigned char)(c >> 5) << 3;
        q[2] = (unsigned char)c << 3;
        q[3] = 0;
        c = palette->FindNearest(q, 0, 0x100);
    } else if (bpp == 1 && (c & 0xff000000) == 0x1000000 && palette) {
        unsigned char b[4];
        if ((c & 0xffff0000) == 0x10000) {
            b[0] = (unsigned char)((unsigned short)c >> 10) << 3;
            b[1] = (unsigned char)(c >> 5) << 3;
            b[2] = (unsigned char)c << 3;
        } else {
            b[0] = (unsigned char)c;
            b[1] = (unsigned char)((int)c >> 8);
            b[2] = (unsigned char)((int)c >> 16);
        }
        b[3] = 0;
        c = palette->FindNearest(b, 0, 0x100);
    }
    unsigned int old = color;
    color = c;
    if (this == g_tbCurBuffer)
        g_tbCurColor = c;
    return old;
}

// FUNCTION: PINBALL 0x0041ae40
void TBBuffer::SetPixelFormat(int v)
{
    pixelFormat = v;
}

// OR flags in; returns which of f were already set.  Turning on 0x10 creates the dirty list.
// FUNCTION: PINBALL 0x0041ae50
unsigned int TBBuffer::SetFlags(unsigned int f)
{
    unsigned int old = flags;
    if (old & 0xffff0000)
        return old;
    if (this == g_tbNullBuffer)
        return 0;
    unsigned int ret = old & f;
    flags = old | f;
    if (!surface && (flags & 0x10))
        surface = new TBDirtyList();
    if (this == g_tbCurBuffer)
        g_tbCurFlags = flags;
    return ret;
}

// Clear flags f; returns which of them were set (pass back to SetFlags to restore).
// FUNCTION: PINBALL 0x0041aed0
unsigned int TBBuffer::ClearFlags(unsigned int f)
{
    if (f & 0xffff0000)
        return flags;
    if (this == g_tbNullBuffer)
        return 0;
    unsigned int old = flags;
    unsigned int ret = old & f;
    unsigned int n = ~f & old;
    flags = n;
    if (this == g_tbCurBuffer)
        g_tbCurFlags = n;
    return ret;
}

// FUNCTION: PINBALL 0x0041af20
int TBBuffer::SetF5c(int v)
{
    if (this == g_tbNullBuffer)
        return 0;
    int old = font;
    font = v;
    return old;
}

// Offset subtracted from rects copied to the linked buffer (Invalidate).
// FUNCTION: PINBALL 0x0041af40
void TBBuffer::SetOrigin(int x, int y)
{
    if (this != g_tbNullBuffer) {
        originX = x;
        originY = y;
    }
}

// Palette index for 8-bit buffers, 0x10000 | 555 for 16-bit (the SetColor format); 0 off-buffer.
// FUNCTION: PINBALL 0x0041af60
unsigned int TBBuffer::GetPixel(int x, int y)
{
    unsigned int v = 0;
    if (x >= 0 && y >= 0 && x < width && y < height) {
        if (bpp == 1)
            return (unsigned char)pixels[pitch * y + x];
        v = *(unsigned short*)(pixels + pitch * y + bpp * x) | 0x10000;
    }
    return v;
}

// Fill the whole buffer (as far as the clip rect allows) with colour c.
// FUNCTION: PINBALL 0x0041afc0
void TBBuffer::Clear(unsigned int c)
{
    if (this == g_tbNullBuffer)
        return;
    unsigned int wasFilled = SetFlags(8);
    unsigned int old = SetColor(c);
    FillRect(&TBRect(0, 0, width, height));
    SetColor(old);
    if (!wasFilled)
        ClearFlags(8);
}

// FUNCTION: PINBALL 0x0041b060
// Tiles an image over the whole buffer, starting half an image up/left.
void TBBuffer::DrawImage(void* img)
{
    short* im = (short*)img;
    if (!im || this == g_tbNullBuffer)
        return;
    TBBuffer* prev = SetCurrent(this);
    unsigned int old = ClearFlags(1);
    for (int y = -(im[1] / 2); y < height; y += im[1])
        for (int x = -(im[0] / 2); x < width; x += im[0])
            DrawBitmap(im, x, y, 0);
    SetFlags(old);
    SetCurrent(prev);
}

// Dirty rects collect in the TBDirtyList until Present; useClip clips them to the clip rect.
// FUNCTION: PINBALL 0x0041b100
void TBBuffer::AddDirty(int x, int y, int w, int h, bool useClip)
{
    if (!surface)
        surface = new TBDirtyList();
    if (surface)
        surface->Add(x, y, w, h, useClip ? &clip : 0);
}

// FUNCTION: PINBALL 0x0041b170
void TBBuffer::AddDirtyRect(TBRect* r, bool useClip)
{
    if (!surface)
        surface = new TBDirtyList();
    if (surface)
        surface->Add(r->x, r->y, r->w, r->h, useClip ? &clip : 0);
}

// FUNCTION: PINBALL 0x0041b1e0
void TBBuffer::RemoveDirty(TBRect* r, bool useClip)
{
    if (!surface)
        surface = new TBDirtyList();
    TBDirtyList* d = surface;
    if (d) {
        d->Remove(r, useClip ? &clip : 0);
    }
}

// Hand the dirty rects to TBDirtyList::Flush; clear = empty the list afterwards.
// FUNCTION: PINBALL 0x0041b250
void TBBuffer::Present(bool clear)
{
    if (surface) {
        surface->Flush(this);
        if (clear)
            surface->Clear();
    }
}
