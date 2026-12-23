// TBBuffer: Toolbox drawing buffer, implemented in the game range (0x00418a30-0x0041bc10,
// tbbuffer.cpp, built with /GX). RTTI name .?AVTBBuffer@@, vtable 0x00466a60, size 0x60.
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
    TBBuffer(int w, int h, int depth, int alloc);              // 0x00418a30
    TBBuffer(TBBuffer* src, int alloc);                        // 0x00418b30
    virtual ~TBBuffer();                                       // vtbl 0x00 (dtor 0x00418c40, sdd 0x00418b10)
    virtual void Invalidate(TBRect* r);                        // 0x04  0x00419010 (copy to linked buffer)
    virtual void Lock(int a);                                  // 0x08  0x00419de0 (folded `ret 4`)
    virtual void Unlock(int a) {}                              // 0x0c  0x00419de0
    virtual void RealizePalette(int a) {}                                 // 0x10  0x00419de0
    virtual void SetPalette(TBPalette* p);                     // 0x14  0x00419df0 (copies p into the buffer's palette)
    virtual void DrawBitmap(void* bmp, int x, int y, int flags); // 0x18 0x004191e0
    virtual void FillRect(TBRect* r);                          // 0x1c  0x0041a240
    virtual int GetDC();                                            // 0x20  0x00419e10 (folded `xor eax,eax; ret`)
    virtual void ReleaseDC(int dc) {}                                 // 0x24  0x00419de0
    virtual int GetWindow() { return 0; }                            // 0x28  0x00419e10
    virtual void Paint(int wnd, int dc) {}                          // 0x2c  0x0041ca80 (folded `ret 8`)
    virtual int GetPixelFormat();                                // 0x30  0x00419e20
    virtual void SetPixelFormat(int v);                          // 0x34  0x0041ae40
    virtual void Copy(TBRect* srcRect, TBBuffer* dst, TBRect* dstRect); // 0x38 0x00418df0 (this -> dst)
    virtual void RemoveDirty(TBRect* r, bool clip);            // 0x3c  0x0041b1e0
    virtual void AddDirtyRect(TBRect* r, bool clip);           // 0x40  0x0041b170
    virtual void AddDirty(int x, int y, int w, int h, bool clip); // 0x44 0x0041b100
    virtual void Present(bool clear);                          // 0x48  0x0041b250
    virtual void ClearDirty();                                        // 0x4c  0x0041a230

    void AllocateImage();                                      // 0x00418cf0
    TBBitmap* GetBitmap();                                     // 0x00419180
    void DrawScaled(void* bmp, int x, int y, int w, int h, int flags); // 0x00419900 Draw(Bitmap)
    static TBBuffer* __fastcall SetCurrent(TBBuffer* b);       // 0x00418db0
    void SetLinked(TBBuffer* b);                               // 0x00418de0
    void DrawPacked(void* img, int x, int y, float scale);    // 0x00447180 (Toolbox; image flags&3)
    void DrawRotated(TBBitmap* img, int x, int y, unsigned int fl); // 0x00419620 (fl&4/8: 90-degree turn)
    void DrawScaledRotated(TBBitmap* img, int x, int y, int w, int h, unsigned int fl); // 0x00419e30
    void DrawLine(TBRect* r);                                  // 0x0041a500 (x0,y0,x1,y1)
    void DrawEllipse(TBRect* r);                               // 0x0041a650 (cx,cy,rx,ry; flags&8 filled)
    void Plot(const TBPoint& p);                               // 0x0041a7e0
    void DrawText(const char* s, int x, int y);                // 0x0041a870 (font = TBFont*)
    void GetClipRect(TBRect* r);                               // 0x0041a920
    void GetClipEdges(TBRect* r);                              // 0x0041a950 (x0,y0,x1,y1)
    void SetClipEdges(TBRect* r);                              // 0x0041a980
    void SetClipRect(TBRect* r);                               // 0x0041aa90
    void SetClipRect(int x, int y, int w, int h);              // 0x0041abf0
    void ResetClip() { SetClipRect(0, 0, width, height); }
    unsigned int SetColor(unsigned int c);                     // 0x0041acc0
    unsigned int SetFlags(unsigned int f);                     // 0x0041ae50
    unsigned int ClearFlags(unsigned int f);                   // 0x0041aed0
    int SetF5c(int v);                                         // 0x0041af20
    void SetOrigin(int x, int y);                              // 0x0041af40
    unsigned int GetPixel(int x, int y);                       // 0x0041af60
    void Clear(unsigned int color);                            // 0x0041afc0
    void DrawImage(void* img);                                 // 0x0041b060
    void UpdateAll();                                          // 0x00408f80 (pbint)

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
extern TBBuffer* g_tbCurBuffer;    // 0x0047b120
extern short g_tbBufferZ;          // 0x0047b12c
extern int g_tbCurWidth;           // 0x0047b130
extern int g_tbCurHeight;          // 0x0047b134
extern unsigned int g_tbCurColor;  // 0x0047b138
extern unsigned int g_tbCurFlags;  // 0x0047b13c
extern TBBuffer* g_tbNullBuffer;   // 0x0046e28c = &g_tbNullBufferObj (0x0047a848, pbarle.cpp)

#endif
