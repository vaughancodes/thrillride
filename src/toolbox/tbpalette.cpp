// TBPalette: a 256-colour palette as PALETTEENTRYs plus a matching 15-bit hi-colour table
// (X1R5G5B5) so 8-bit art can be drawn to 16-bit surfaces. Loads Microsoft RIFF "PAL " files,
// and can merge in the Windows static system colours (entries 0-9 and 246-255) so the
// palette can be realized on an 8-bit desktop without the game's colours being remapped.
#include <string.h>
#include "toolbox/tbpalette.h"
#include "toolbox/tbfile.h"
#include "toolbox/tbstring.h"
#include "toolbox/tbextern.h"
#include "toolbox/tbbitmap.h"

// DECOMP: view of toolbox2's TBTimer/TBCountDownTimer (include/toolbox2/tbtimer.h) with the inline
// empty destructor and countdown constructor the static initializer below implies.
class TBTimerV {
public:
    TBTimerV(unsigned int max, unsigned char autoReset);     // 0x456040
    ~TBTimerV() {}
    virtual unsigned int Get(int reset);
    virtual unsigned int Adjust(int ms);
    unsigned int m_start, m_max, m_autoReset;
};
class TBCountDownTimerV : public TBTimerV {
public:
    TBCountDownTimerV(unsigned int max) : TBTimerV(max, 0) { m_autoReset = (unsigned int)-1; }
    virtual unsigned int Get(int reset);
    virtual unsigned int Adjust(int ms);
};

// DECOMP: an inline copy wrapper: its arguments are evaluated (count, source, destination) before the
// inlined memcpy, which is the register setup order the original has.
static inline void CopyBytes(void* d, const void* s, unsigned int n) { memcpy(d, s, n); }

// FUNCTION: PINBALL 0x00439ba0
LOGPALETTE* __fastcall TBMakeLogPalette(TBPalette* pal)
{
    if (!pal)
        return 0;
    LOGPALETTE* log = (LOGPALETTE*)TBMemAlloc(sizeof(LOGPALETTE) + 256 * sizeof(PALETTEENTRY), 0);
    if (!log)
        return 0;
    TBPalette tmp(*pal);
    tmp.AddSystemColors();
    HDC dc = GetDC(0);
    CopyBytes(log->palPalEntry, tmp.m_entries, sizeof(tmp.m_entries));
    log->palVersion = 0x300;            // Windows 3.0 LOGPALETTE version
    log->palNumEntries = 256;
    ReleaseDC(0, dc);
    // Free entries get PC_NOCOLLAPSE; any that equal one of the top system colours are nudged
    // by one step so GDI keeps them as separate entries.
    for (int i = 10; i < 246; i++) {
        log->palPalEntry[i].peFlags = PC_NOCOLLAPSE;
        for (int j = 246; j < 256; j++) {
            if (log->palPalEntry[i].peRed == log->palPalEntry[j].peRed &&
                log->palPalEntry[i].peGreen == log->palPalEntry[j].peGreen &&
                log->palPalEntry[i].peBlue == log->palPalEntry[j].peBlue) {
                if (log->palPalEntry[i].peRed)
                    log->palPalEntry[i].peRed--;
                else if (log->palPalEntry[i].peGreen)
                    log->palPalEntry[i].peGreen--;
                else if (log->palPalEntry[i].peBlue)
                    log->palPalEntry[i].peBlue--;
            }
        }
    }
    return log;
}

// FUNCTION: PINBALL 0x00439ca0
// SYMBOL: ??0TBPalette@@QAE@PBD_N@Z
TBPalette::TBPalette(const char* name, bool addSystem)
{
    memset(this, 0, sizeof(*this));
    m_hiColor = (unsigned short*)(((unsigned int)this + 0x1ff) & ~0x1ff);  // 512-aligned, inside m_buf
    if (name)
        Load(name);
    if (addSystem)
        AddSystemColors();
}

// FUNCTION: PINBALL 0x00439cf0
// SYMBOL: ??0TBPalette@@QAE@PBUtagPALETTEENTRY@@HH@Z
TBPalette::TBPalette(const PALETTEENTRY* entries, int first, int count)
{
    memset(this, 0, sizeof(*this));
    m_hiColor = (unsigned short*)(((unsigned int)this + 0x1ff) & ~0x1ff);
    if (entries) {
        for (int i = first; i < first + count; i++)
            m_entries[i] = *entries++;
        UpdateHiColor();
    }
}

// FUNCTION: PINBALL 0x00439d50
// SYMBOL: ??0TBPalette@@QAE@ABV0@@Z
TBPalette::TBPalette(const TBPalette& p)
{
    memset(this, 0, sizeof(*this));
    *this = p;
}

// FUNCTION: PINBALL 0x00439d80
// SYMBOL: ??4TBPalette@@QAEAAV0@ABV0@@Z
TBPalette& TBPalette::operator=(const TBPalette& p)
{
    memcpy(m_entries, p.m_entries, sizeof(m_entries));
    UpdateHiColor();
    return *this;
}

// RIFF palette: "RIFF" size "PAL " "data" size, then a LOGPALETTE (version 0x300, count,
// count PALETTEENTRYs).
// FUNCTION: PINBALL 0x00439db0
bool TBPalette::Load(const char* name)
{
    TBFile f;
    if (f.Open(name, "rb")) {
        unsigned int v;
        f.Get(&v, 4);
        if (v == 0x46464952) {          // "RIFF"
            f.Get(&v, 4);
            if (v) {
                f.Get(&v, 4);
                if (v == 0x204c4150) {  // "PAL "
                    f.Get(&v, 4);
                    if (v == 0x61746164) { // "data"
                        f.Get(&v, 4);
                        if (v) {
                            f.Get(&v, 2);
                            if ((unsigned short)v == 0x300) {
                                f.Get(&v, 2);
                                f.Read(m_entries, (v & 0xffff) * 4);
                                UpdateHiColor();
                                return true;
                            }
                        }
                    }
                }
            }
        }
        g_tbBitmapError = 2;            // bad file format
        TBError("'%s' is not a Microsoft palette file", name);
    }
    return false;
}

// Rebuilds the 16-bit table: 5 bits each of red (bits 10-14), green (5-9), blue (0-4).
// FUNCTION: PINBALL 0x00439f00
void TBPalette::UpdateHiColor()
{
    if (m_hiColor) {
        for (int i = 0; i < 256; i++)
            m_hiColor[i] = (((WORD)m_entries[i].peRed & ~7) << 5 | ((WORD)m_entries[i].peGreen & ~7)) << 2 |
                           (WORD)(m_entries[i].peBlue >> 3);
    }
}

// Index in [first, first+count) closest to rgb[3]; distance weights red 1.18, green/blue 0.75.
// FUNCTION: PINBALL 0x00439f60
int TBPalette::FindNearest(const unsigned char* rgb, int first, int count)
{
    int bestIdx = 0;
    unsigned int best = 0xffffffff;
    { int i = first; while (i < first + count) {
        int r = (int)((rgb[0] - m_entries[i].peRed) * 118) / 100;
        int g = (int)((rgb[1] - m_entries[i].peGreen) * 75) / 100;
        int b = (int)((rgb[2] - m_entries[i].peBlue) * 75) / 100;
        unsigned int d = b * b + g * g + r * r;
        if (d < best) {
            best = d;
            bestIdx = i;
        }
        i++;
} }
    return bestIdx;
}

// Compares the RGB of all 256 entries (flags ignored).
// FUNCTION: PINBALL 0x0043a070
// SYMBOL: ??8TBPalette@@QAE_NABV0@@Z
bool TBPalette::operator==(const TBPalette& p)
{
    int i = 0;
    while (1) {
        const PALETTEENTRY* a = &m_entries[i];
        const PALETTEENTRY* b = &p.m_entries[i];
        // DECOMP: the red test reads m_entries[i] directly (a->peRed gives the other IV latch order).
        if (m_entries[i].peRed != b->peRed || a->peGreen != b->peGreen || a->peBlue != b->peBlue)
            return false;
        i++;
        if (i >= 256)
            break;
    }
    return true;
}

// Fetches the 20 static system colours into entries 0-9 / 246-255 (stock palette when the
// screen is not palettized) and patches the 3D-shading slots with the current button colours.
// DECOMP: the colours are PALETTEENTRY locals (bl/bh compares, blue byte from the stack copy).
static inline bool SameRGB(const PALETTEENTRY* a, const PALETTEENTRY& b)
{
    return a->peRed == b.peRed && a->peGreen == b.peGreen && a->peBlue == b.peBlue;
}

// FUNCTION: PINBALL 0x0043a0d0
void TBPalette::AddSystemColors()
{
    PALETTEENTRY* lo = &m_entries[0];
    memset(lo, 0, 10 * sizeof(PALETTEENTRY));
    PALETTEENTRY* hi = &m_entries[246];
    memset(hi, 0, 10 * sizeof(PALETTEENTRY));
    HDC dc = GetDC(0);
    GetSystemPaletteEntries(dc, 0, 10, lo);
    GetSystemPaletteEntries(dc, 246, 10, hi);
    ReleaseDC(0, dc);
    if (!m_entries[1].peRed && !m_entries[1].peGreen && !m_entries[1].peBlue) {
        PALETTEENTRY stock[256];
        int start = 246;    // DECOMP: initialised before the call (stored to its slot early in the original)
        GetPaletteEntries((HPALETTE)GetStockObject(DEFAULT_PALETTE), 0, 256, stock);
        if ((stock[255].peRed & stock[255].peGreen & stock[255].peBlue) != 0xff)
            start = 10;     // stock palette is only the 20 colours packed together
        memcpy(lo, stock, 10 * sizeof(PALETTEENTRY));
        memcpy(hi, &stock[start], 10 * sizeof(PALETTEENTRY));
    }
    // DECOMP: three separate locals, not an array: `start` above shares shadow's stack slot.
    PALETTEENTRY light, highlight, shadow;
    *(COLORREF*)&light = GetSysColor(COLOR_3DLIGHT);
    *(COLORREF*)&highlight = GetSysColor(COLOR_BTNHIGHLIGHT);
    *(COLORREF*)&shadow = GetSysColor(COLOR_BTNSHADOW);
    // Slots 8, 9 and 246 must hold one of the current 3D button colours; replace them with
    // shadow, light and highlight respectively when they don't.
    if (!SameRGB(&m_entries[8], light) && !SameRGB(&m_entries[8], highlight) && !SameRGB(&m_entries[8], shadow))
        m_entries[8] = shadow;
    if (!SameRGB(&m_entries[9], light) && !SameRGB(&m_entries[9], highlight) && !SameRGB(&m_entries[9], shadow))
        m_entries[9] = light;
    // DECOMP: entry 246 is written as m_entries[246] like 8 and 9 (not through `hi`): with `hi` the
    // compare block CSEs hi->peRed and the colour locals get other slots/registers.
    if (!SameRGB(&m_entries[246], light) && !SameRGB(&m_entries[246], highlight) && !SameRGB(&m_entries[246], shadow))
        m_entries[246] = highlight;
}

// FUNCTION: PINBALL 0x0043a2f0
// SYMBOL: _$E6
// FUNCTION: PINBALL 0x0043a300
// SYMBOL: _$E3
// FUNCTION: PINBALL 0x0043a330
// SYMBOL: _$E5
// FUNCTION: PINBALL 0x0043a340
// SYMBOL: _$E4
TBCountDownTimerV g_tbFrameTimer(500);   // 0x48b2a8, 500 ms; restarted by TBIEditButton on each edit
