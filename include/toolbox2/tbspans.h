// Span-encoded sprite drawing for TBBuffer (TBBuffer::DrawSpans). Minimal local view of TBBuffer
// (full declaration: include/pinball/tbbuffer.h, owned by pbdrawA; same layout).
#ifndef TBSPANS_H
#define TBSPANS_H

struct TBRGB { int r, g, b; };

// One span: row, first and last column; type-3 shapes are followed by pixel data.
struct TBSpan {
    unsigned short y;
    unsigned short x0;
    unsigned short x1;
};

struct TBSpanData {
    char pad00[0x0c];
    unsigned int w;        // +0x0c
    unsigned int h;        // +0x10
    int pad14;
    int type;              // +0x18 3: 16-bit pixels + 24-bit pixels, 2: solid + 8-bit alpha
    int offA;              // +0x1c offset to first span list (count, spans)
    int offB;              // +0x20 offset to second span list
};

struct TBSpanImage {
    short w, h;            // +0x00
    short type;            // +0x04 (2 = span data)
    short pad06;
    TBSpanData* data;      // +0x08
};

struct TBSpanRect { int left, top, right, bottom; };

struct TBSpanDirty {   // dirty-rectangle list of the display surface
    void Add(int x, int y, int w, int h, TBSpanRect* clip);
};

// Blend slots (set by TBSelectBlend). The colour comes first in the fill/mask prototypes: same
typedef void (__fastcall* TBBlendCopy)(void* src, void* dst, int n, float alpha);
typedef void (__fastcall* TBBlendFill)(TBRGB c, void* dst, int n, float alpha);
typedef void (__fastcall* TBBlendMask)(TBRGB c, void* src, void* dst, int n, float alpha);

extern TBBlendCopy g_tbBlend16;
extern TBBlendCopy g_tbBlend24;
extern TBBlendFill g_tbBlendFill;
extern TBBlendMask g_tbBlendMask;

void __fastcall TBSelectBlend(unsigned int flags, int mode);  // asm

class TBBuffer {
public:
    virtual ~TBBuffer();
    virtual void Invalidate();
    virtual void Lock(int a);        // +0x08
    virtual void Unlock(int a);      // +0x0c
    virtual void RealizePalette();
    virtual void SetPalette();
    virtual void DrawBitmap();
    virtual void FillRect();
    virtual void GetDC();
    virtual void ReleaseDC();
    virtual void GetWindow();
    virtual void Paint();
    virtual int GetPixelFormat();            // +0x30

    void GetClipEdges(TBSpanRect* r);
    void DrawSpans(TBSpanImage* img, int x, int y, float alpha);

    int valid;                 // 0x04
    TBBuffer* next;            // 0x08
    unsigned char* pixels;     // 0x0c
    void* palette;             // 0x10
    TBBuffer* linked;          // 0x14
    TBSpanDirty* surface;      // 0x18
    TBSpanRect clip;           // 0x1c
    int pitch;                 // 0x2c
    int width;                 // 0x30
    int height;                // 0x34
    int bpp;                   // 0x38
    int originX, originY;      // 0x3c
    unsigned int color;        // 0x44
    unsigned int flags;        // 0x48
    TBRGB rgb;                 // 0x4c
    int pixelFormat;           // 0x58
    int font;                  // 0x5c
};

#endif
