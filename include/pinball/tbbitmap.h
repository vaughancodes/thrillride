// TBBitmap / TBBitmapTable as the game code sees them: the classes of include/toolbox/tbbitmap.h
// (RTTI .?AVTBBitmapTable@@, vtable 0x467768, size 0x40) on the game-side TBResource
// (pinball/tbresource.h). Field types are the ones the game code uses (8-bit pixels as char,
// the 8 -> 16-bit remap table as unsigned short*).
#ifndef PINBALL_TBBITMAP_H
#define PINBALL_TBBITMAP_H

#include "pinball/tbresource.h"

class TBBFile;
struct TBPoint;

struct TBBitmap {               // 0x14 bytes
    short width;                // +0x00
    short height;               // +0x02
    short depth;                // +0x04 bytes per pixel
    short pitch;                // +0x06 bytes per row
    char* bits;                 // +0x08 0 until loaded
    unsigned short* remap;      // +0x0c 8 -> 16-bit palette remap (TBPalette +0x800)
    unsigned int flags;         // +0x10 &3: packed / RLE (drawn by 0x00447180)
};

class TBBitmapTable : public TBResource {
public:
    TBBitmapTable();                                     // 0x00433600
    virtual bool Remove();                               // 0  0x00433710

    static TBBitmapTable* __fastcall Load(const char* name, unsigned int flags); // 0x00433630
    TBBitmap* GetBitmap(unsigned int index);             // 0x00433790 (-1: load all)
    void FreeBits(unsigned int index);                   // 0x004338b0 (-1: all)
    void Remap(TBBitmap* bmp, const unsigned char* table); // 0x00433920
    int GetCount();                                      // 0x00433990

    TBBFile* m_file;      // +0x18
    int m_count;          // +0x1c
    int m_depth;          // +0x20 bytes per pixel
    unsigned int m_flags; // +0x24
    TBBitmap* m_bitmaps;  // +0x28
    void* m_palette;      // +0x2c TBPalette*
    void* m_remap;        // +0x30 256-byte colour remap (MAP: chunk)
    void* m_offsets;      // +0x34 file offset of each bitmap
    TBPoint* m_rel;       // +0x38 REL: chunk, per-bitmap hot spot
    int m_version;        // +0x3c file version
};

#endif
