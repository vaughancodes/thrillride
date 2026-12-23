// Pinball-side views of the Toolbox helper types TBBuffer uses (owned by pbdrawA).
// They conflict with include/toolbox/tbpalette.h etc.; Toolbox code should not include this.
#ifndef TBBUFFER_TYPES_H
#define TBBUFFER_TYPES_H

#include <string.h>
#include "pinball/tbbuffer.h"

// Palette (Toolbox, 0x439xxx; 0x804 bytes). Also declared in pbint.h (owned by pbint).
class TBPalette
{
public:
    TBPalette(const char* name, bool apply);   // 0x00439ca0
    // Inline dtor: the guard-bit atexit stub 0x418120 comes from the instance being a static class
    // member (src/pinball/pbpalglobal.cpp), not from anything in the dtor.
    ~TBPalette() {}
    void Apply(int a);                          // 0x00439d80 (toolbox: operator=)
    int FindNearest(const unsigned char* rgb, int first, int count); // 0x00439f60
    char data[0x804];
};

// Dirty-rectangle list (Toolbox, 0x441xxx-0x4425xx; 0x1c bytes, flags = 9 on creation;
// same layout as toolbox/tbdirty.h's TBDirty: first rect, total area, flags, bounding box).
struct TBDirtyList
{
    int first, area, flags, left, top, right, bottom;   // +0x00..+0x18 (first = TBDirtyRect*)
    TBDirtyList() { memset(this, 0, sizeof(*this)); flags = 9; }
    void Blit(TBDirtyList* dst, TBRect* r);                       // 0x00441ea0
    void Add(int x, int y, int w, int h, TBRect* clip);           // 0x00441f70
    void Remove(TBRect* r, TBRect* clip);                         // 0x004422e0 (provisional)
    void Flush(class TBBuffer* buf);                              // 0x00442490
    void Clear();                                                 // 0x004425c0
};

// Toolbox point (same as pbint.h's TBPoint).
struct TBPoint
{
    int x, y;
    TBPoint(int ax, int ay) { x = ax; y = ay; }
    ~TBPoint() {}
};

// Plain bitmap descriptor; TBBuffer::GetBitmap fills a static one (0x0047b108).
struct TBBitmap
{
    short width;        // 0x00
    short height;       // 0x02
    short depth;        // 0x04 bytes per pixel
    short pitch;        // 0x06
    char* bits;         // 0x08
    int pal;            // 0x0c palette handle (TBPalette +0x800)
};

#endif
