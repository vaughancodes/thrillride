// TBBuffer: Toolbox drawing buffer, implemented in the game range
// (tbbuffer.cpp, built with /GX). RTTI name .?AVTBBuffer@@, size 0x60.
// Owned by package pbdrawA. Names are provisional unless taken from assert strings.
#ifndef TBBUFFER_H
#define TBBUFFER_H

// TBBuffer holds a TBRect by value (clip), so TBRect must be complete. Any TBRect with
// int x,y,w,h, a zeroing default ctor and an empty user dtor works: if you already have one
// (e.g. include/toolbox/tbbutton.h), #define TBRECT_DEFINED before including this header;
// otherwise the pinball one (pinball/tbrect.h) is used.
#ifndef TBRECT_DEFINED
#include "pinball/tbrect.h"
#endif

// Types used only through pointers/references here; pinball-side views of them are in
// pinball/tbbuffer_types.h (Toolbox code may use its own include/toolbox/* definitions).
class TBPalette;
struct TBDirtyList;
struct TBPoint;
struct TBBitmap;

class TBBuffer
{
public:
    TBBuffer(int w, int h, int depth, int alloc);
    TBBuffer(TBBuffer* src, int alloc);
    virtual ~TBBuffer();                                       // vtbl 0x00
    virtual void Invalidate(TBRect* r);                        // 0x04 (copy to linked buffer)
    virtual void Lock(int a);                                  // 0x08 (folded `ret 4`)
    virtual void Unlock(int a) {}                              // 0x0c
    virtual void RealizePalette(int a) {}                                 // 0x10
    virtual void SetPalette(TBPalette* p);                     // 0x14 (copies p into the buffer's palette)
    virtual void DrawBitmap(void* bmp, int x, int y, int flags); // 0x18
    virtual void FillRect(TBRect* r);                          // 0x1c
    virtual int GetDC();                                            // 0x20 (folded `xor eax,eax; ret`)
    virtual void ReleaseDC(int dc) {}                                 // 0x24
    virtual int GetWindow() { return 0; }                            // 0x28
    virtual void Paint(int wnd, int dc) {}                          // 0x2c (folded `ret 8`)
    virtual int GetPixelFormat();                                // 0x30
    virtual void SetPixelFormat(int v);                          // 0x34
    virtual void Copy(TBRect* srcRect, TBBuffer* dst, TBRect* dstRect); // 0x38 (this -> dst)
    virtual void RemoveDirty(TBRect* r, bool clip);            // 0x3c
    virtual void AddDirtyRect(TBRect* r, bool clip);           // 0x40
    virtual void AddDirty(int x, int y, int w, int h, bool clip); // 0x44
    virtual void Present(bool clear);                          // 0x48
    virtual void ClearDirty();                                        // 0x4c

    void AllocateImage();
    TBBitmap* GetBitmap();
    void DrawScaled(void* bmp, int x, int y, int w, int h, int flags); // Draw(Bitmap)
    static TBBuffer* __fastcall SetCurrent(TBBuffer* b);
    void SetLinked(TBBuffer* b);
    void DrawPacked(void* img, int x, int y, float scale);    // Toolbox; image flags&3
    void DrawRotated(TBBitmap* img, int x, int y, unsigned int fl); // fl&4/8: 90-degree turn
    void DrawScaledRotated(TBBitmap* img, int x, int y, int w, int h, unsigned int fl);
    void DrawLine(TBRect* r);                                  // x0,y0,x1,y1
    void DrawEllipse(TBRect* r);                               // cx,cy,rx,ry; flags&8 filled
    void Plot(const TBPoint& p);
    void DrawText(const char* s, int x, int y);                // font = TBFont*
    void GetClipRect(TBRect* r);
    void GetClipEdges(TBRect* r);                              // x0,y0,x1,y1
    void SetClipEdges(TBRect* r);
    void SetClipRect(TBRect* r);
    void SetClipRect(int x, int y, int w, int h);
    void ResetClip() { SetClipRect(0, 0, width, height); }
    unsigned int SetColor(unsigned int c);
    unsigned int SetFlags(unsigned int f);
    unsigned int ClearFlags(unsigned int f);
    int SetF5c(int v);
    void SetOrigin(int x, int y);
    unsigned int GetPixel(int x, int y);
    void Clear(unsigned int color);
    void DrawImage(void* img);
    void UpdateAll();                                          // pbint

    // fields (offsets from object start, vtbl at 0)
    int valid;                 // 0x04  1 after construction
    TBBuffer* next;            // 0x08  circular list of all buffers (head g_tbCurBuffer)
    char* pixels;              // 0x0c
    TBPalette* palette;        // 0x10  8-bit buffers only
    TBBuffer* linked;          // 0x14  Invalidate() copies to it
    TBDirtyList* surface;      // 0x18  dirty rectangles (created lazily)
    TBRect clip;               // 0x1c
    int pitch;                 // 0x2c
    int width;                 // 0x30
    int height;                // 0x34
    int bpp;                   // 0x38  bytes per pixel
    int originX, originY;      // 0x3c, 0x40
    unsigned int color;        // 0x44
    unsigned int flags;        // 0x48  1 on creation; 0x40 scaled, 0x80, 0x200 ...
    int rgbR, rgbG, rgbB;      // 0x4c-0x54  never touched here (toolbox2/tbspans.h: TBRGB)
    int pixelFormat;           // 0x58  0x22b (RGB555) on creation; Get/SetPixelFormat, blend select
    int font;                  // 0x5c  TBFont* used by DrawText (SetF5c)
};

// TBBuffer::SetCurrent caches these.
extern TBBuffer* g_tbCurBuffer;
extern short g_tbBufferZ;
extern int g_tbCurWidth;
extern int g_tbCurHeight;
extern unsigned int g_tbCurColor;
extern unsigned int g_tbCurFlags;
extern TBBuffer* g_tbNullBuffer;   // = &g_tbNullBufferObj (pbarle.cpp)

#endif
