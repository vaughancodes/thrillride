// TBBitmapTable format readers, packed reads, bitmap helpers.
#ifndef TBBMP2_H
#define TBBMP2_H

#include <windows.h>
#include <string.h>
#include <stdio.h>
#include "toolbox/tbresource.h"

void* __fastcall TBMemAlloc(unsigned int size, unsigned int flags);   // 2: no clear
void __fastcall TBMemFree(void* p);

// Same class as include/toolbox/tbfile.h (size 0x1c); re-declared here because
// that header lacks ReadPacked (implemented in toolbox2) and is not ours to edit.
// Keep in sync: do not include both headers in one TU.
class TBFile {
public:
    virtual unsigned int Read(void* buf, unsigned int n);        // 0
    virtual unsigned int Write(const void* buf, unsigned int n); // 1
    virtual bool FindChunk(const char* id, int n);               // 2
    virtual bool StartChunk(const char* id);                     // 3
    virtual bool EndChunk();                                     // 4

    TBFile();
    ~TBFile();
    bool Open(const char* name, const char* mode);
    int Close();
    long Seek(long off, int whence);
    long Tell();
    long GetSize();
    unsigned int WriteString(const char* s, unsigned int max);
    // Reads a 1-byte method header (bit7: no size word) + sizes, then the payload.
    // method 0 = stored, 3 = LZ (TBUnpackLZ). *pbuf allocated when null. Returns bytes.
    unsigned int ReadPacked(void** pbuf, unsigned int max, bool raw);

    long m_base;          // +0x04
    unsigned long m_size; // +0x08
    long m_pos;           // +0x0c
    int m_pad10;          // +0x10 (never used)
    int m_pad14;          // +0x14
    void* m_fp;           // +0x18
};

class TBBFile : public TBFile {
public:
    TBBFile();
    ~TBBFile();
    int m_depth;
    int m_chunk[10];
};

// size 0x14
struct TBBitmap {
    short width;          // +0x00
    short height;         // +0x02
    short depth;          // +0x04 bytes per pixel (TBBitmapTable +0x20)
    short pitch;          // +0x06
    unsigned char* bits;  // +0x08
    int pal;              // +0x0c palette handle (TBPalette +0x800)
    short flags;          // +0x10 image flags (&3: packed / RLE)
    short pad12;
};

class TBPalette {
public:
    TBPalette(const char* name, bool apply);
    TBPalette(RGBQUAD* rgb, int start, int count);
    void Update();
    char m_00[0x400];
    RGBQUAD m_rgb[256];  // +0x400
    int m_handle;  // +0x800
};

extern int g_tbBitmapError;

// Same class as include/toolbox/tbbitmap.h (size 0x40), re-declared because the
// reader return types there are wrong. Call order in GetBitmap gives the names
// ReadFormat0, ReadFormat1, ReadFormat2, ReadCached
// ReadBits (both return bool).
class TBBitmapTable : public TBResource {
public:
    virtual bool Remove();
    void Remap(TBBitmap* bmp, const unsigned char* table);

    void ReadFormat1(const char* path, int all);         // CPL:/CPA:/REL
    bool ReadBits(const char* path, int index);
    void ReadFormat2(const char* path, int all);
    bool ReadCached(const char* path, int index);
    void ReadFormat0(const char* path);

    TBBFile* m_file;      // +0x18
    int m_count;          // +0x1c
    int m_depth;          // +0x20
    unsigned int m_flags; // +0x24 load options, see tbbmpread.cpp
    TBBitmap* m_bitmaps;  // +0x28
    TBPalette* m_palette; // +0x2c
    unsigned char* m_remap; // +0x30 256-byte colour remap (MAP: chunk)
    unsigned int* m_offsets; // +0x34 file offset of each bitmap (on-demand loading)
    void* m_rel;          // +0x38 REL: chunk, 8 bytes per bitmap
    int m_version;        // +0x3c 1100 = compressed table, <= 1000 old, 1001 new
};

int __fastcall TBReadPackedBitmap(TBFile* f, TBBitmap* b);
int __fastcall TBReadRawBitmap(TBFile* f, TBBitmap* b, int version);

// TBBFile whose file is a temp copy of the clipboard contents.
class TBClipboard : public TBBFile {
public:
    bool Open(const char* format, const char* mode);
    int Close();
    bool m_write;           // +0x48
    char m_format[0x50];    // +0x49 clipboard format name ("Text" = CF_TEXT)
    void* m_textFile;             // +0x9c FILE* of a companion text file
};

extern "C" void TBFlipRows(void* bits, int rowBytes, int rows, int pitch);   // asm, cdecl

int __fastcall TBUnpackLZ(const unsigned char* src, unsigned char* dst, int size);

#endif
