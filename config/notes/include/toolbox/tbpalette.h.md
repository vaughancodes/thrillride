# Matching notes: include/toolbox/tbpalette.h

Moved out of the source (decompilation notes, not the original developers' comments).
Addresses: config/symbols.csv.

## (file scope)
- address comment removed (0x0043a350): `// TBPalette: 256-entry palette plus a 16-bit (5:5:5, see UpdateHiColor) lookup table (0x439ba0-0x43a350).`
- address comment removed (0x00439cf0): `TBPalette(const PALETTEENTRY* entries, int first, int count);    // 0x439cf0`
- address comment removed (0x00439d50): `TBPalette(const TBPalette& p);                                   // 0x439d50`
- address comment removed (0x00439d80): `TBPalette& operator=(const TBPalette& p);                        // 0x439d80`
- address comment removed (0x0043a070): `bool operator==(const TBPalette& p);                             // 0x43a070`
- address comment removed (0x0048aaa0): `// 0x48aaa0 is TBWinBuffer::s_palette (tbwinbuf.h), the palette realized in g_tbHPalette.`
