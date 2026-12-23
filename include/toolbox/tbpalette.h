// TBPalette: 256-entry palette plus a 16-bit (5:5:5, see UpdateHiColor) lookup table.
// Also declared (as an opaque 0x804-byte class) by the pinball package (pinball/tbbuffer.h).
#ifndef TOOLBOX_TBPALETTE_H
#define TOOLBOX_TBPALETTE_H

#include <windows.h>

// size 0x804, no vtable
class TBPalette {
public:
    TBPalette(const char* name, bool addSystem);
    TBPalette(const PALETTEENTRY* entries, int first, int count);
    TBPalette(const TBPalette& p);
    ~TBPalette() {}                                                  // empty: static instances get guard-bit atexit stubs
    TBPalette& operator=(const TBPalette& p);
    bool Load(const char* name);                                     // RIFF "PAL "
    void UpdateHiColor();
    int FindNearest(const unsigned char* rgb, int first, int count);
    bool operator==(const TBPalette& p);
    void AddSystemColors();

    unsigned char m_buf[0x400];   // +0x000 storage for m_hiColor (512-aligned inside)
    PALETTEENTRY m_entries[256];  // +0x400
    unsigned short* m_hiColor;    // +0x800 256 RGB555 values, or 0
};

// Builds a LOGPALETTE (TBMemAlloc'd) from `pal` with the 20 system colours added and the
// remaining entries made PC_NOCOLLAPSE and distinct from the top system colours.
LOGPALETTE* __fastcall TBMakeLogPalette(TBPalette* pal);

// is TBWinBuffer::s_palette (tbwinbuf.h), the palette realized in g_tbHPalette.
extern HPALETTE g_tbHPalette;

#endif
