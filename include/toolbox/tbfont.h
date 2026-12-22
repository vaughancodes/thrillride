// TBFont: bitmap font resource (256 glyphs).
#ifndef TOOLBOX_TBFONT_H
#define TOOLBOX_TBFONT_H

#include "toolbox/tbresource.h"

// 16 bytes
struct TBGlyph {
    unsigned int offset;    // +0x0 into m_bits (dwords for 1-bit fonts, bytes for coverage fonts)
    short x;                // +0x4 left bearing
    short y;                // +0x6
    unsigned short w;       // +0x8 bitmap width
    unsigned short h;       // +0xa bitmap height
    unsigned short advance; // +0xc
    unsigned short height;  // +0xe line height
};

// vtable 0x467774, size 0x1044
class TBFont : public TBResource {
public:
    TBFont();                                                // 0x435d60
    virtual bool Remove();                                   // 0 0x4360c0

    static TBFont* __fastcall Load(const char* name);        // 0x435d90
    int GetTextWidth(const unsigned char* s, int len, bool exact); // 0x436120
    int GetTextHeight(const unsigned char* s, int len);      // 0x4361b0
    void DrawString(class TBBuffer* buf, const unsigned char* s, int x, int y, int len); // 0x436200 (buf 0: current)
    bool Expand();                                           // 0x436cb0 (m_flags & 1)

    unsigned char* m_bits;   // +0x18
    int m_size;              // +0x1c bytes in m_bits
    TBGlyph m_glyphs[256];   // +0x20
    unsigned int m_flags;    // +0x1020 1: 8x supersampled 1-bit (Expand converts it), 2/4: 8-bit coverage
                             //         (anti-aliased); neither: plain 1-bit glyphs
    char m_name[32];         // +0x1024
};

#endif
