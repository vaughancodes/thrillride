// TBBitmapTable: a resource holding a table of 8-bit bitmaps loaded from one file.
#ifndef TOOLBOX_TBBITMAP_H
#define TOOLBOX_TBBITMAP_H

#include "toolbox/tbresource.h"

class TBBFile;

// size 0x14
struct TBBitmap {
    short width;          // +0x00
    short height;         // +0x02
    short depth;          // +0x04 bytes per pixel
    short pitch;          // +0x06 bytes per row
    unsigned char* bits;  // +0x08 0 until loaded
    int pal;              // +0x0c palette / 16-bit remap
    int flags;            // +0x10 image flags (&3: packed / RLE)
};

extern int g_tbBitmapError;  // 0x48da98: 1 = no file, 8 = stop trying formats

// vtable 0x467768, size 0x40
class TBBitmapTable : public TBResource {
public:
    TBBitmapTable();                          // 0x433600
    virtual bool Remove();                               // 0  0x433710
    virtual void Slot1(int) {}                           // 1  (folded 0x419de0)

    static TBBitmapTable* __fastcall Load(const char* name, unsigned int flags); // 0x433630
    TBBitmap* GetBitmap(unsigned int index);             // 0x433790 (-1: load all)
    void FreeBits(unsigned int index);                   // 0x4338b0 (-1: all)
    void Remap(TBBitmap* bmp, const unsigned char* table); // 0x433920
    int GetCount();                                      // 0x433990

    // Format readers, implemented in toolbox2's range.
    void ReadFormat0(const char* path, int all);         // 0x44e7f0
    void ReadFormat1(const char* path, int all);         // 0x44e420
    void ReadFormat2(const char* path);                  // 0x44ee10
    bool ReadCached(const char* path, int index);        // 0x44ebb0
    void ReadBits(const char* path, int index);          // 0x44e670

    TBBFile* m_file;      // +0x18
    int m_count;          // +0x1c
    int m_depth;          // +0x20 bytes per pixel
    unsigned int m_flags; // +0x24  1: ?, 2: load all now, 0x80: ?, 0x100: keep TBBFile open
    TBBitmap* m_bitmaps;  // +0x28
    void* m_palette;      // +0x2c TBPalette*
    void* m_remap;        // +0x30 256-byte colour remap (MAP: chunk)
    void* m_offsets;      // +0x34 file offset of each bitmap
    void* m_rel;          // +0x38 REL: chunk
    int m_version;        // +0x3c file version
};

int __fastcall TBSetBitmapOption(int value);  // 0x433970 (returns previous)
int TBGetBitmapOption();                      // 0x433980

#endif
