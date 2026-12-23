# Matching notes: src/toolbox/tbpalette.cpp

Moved out of the source (decompilation notes, not the original developers' comments).
Addresses: config/symbols.csv.

## CopyBytes
- before `class TBTimerV {`: view of toolbox2's TBTimer/TBCountDownTimer (include/toolbox2/tbtimer.h) with the inline empty destructor and countdown constructor the static initializer below implies.
- before `static inline void CopyBytes(void* d, const void* s, unsigned int n) { memcpy(d, s, n); }`: an inline copy wrapper: its arguments are evaluated (count, source, destination) before the inlined memcpy, which is the register setup order the original has.

## TBPalette::operator== (PINBALL 0x0043a070)
- before `if (m_entries[i].peRed != b->peRed || a->peGreen != b->peGreen || a->peBlue != b->peBlue)`: the red test reads m_entries[i] directly (a->peRed gives the other IV latch order).

## SameRGB
- before `static inline bool SameRGB(const PALETTEENTRY* a, const PALETTEENTRY& b)`: the colours are PALETTEENTRY locals (bl/bh compares, blue byte from the stack copy).

## TBPalette::AddSystemColors (PINBALL 0x0043a0d0)
- at `int start = 246;`: initialised before the call (stored to its slot early in the original)
- before `PALETTEENTRY light, highlight, shadow;`: three separate locals, not an array: `start` above shares shadow's stack slot.
- before `if (!SameRGB(&m_entries[246], light) && !SameRGB(&m_entries[246], highlight) && !SameRGB(&m_entries[`: entry 246 is written as m_entries[246] like 8 and 9 (not through `hi`): with `hi` the compare block CSEs hi->peRed and the colour locals get other slots/registers.
