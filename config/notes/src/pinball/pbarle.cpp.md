# Matching notes: src/pinball/pbarle.cpp

Moved out of the source (decompilation notes, not the original developers' comments).
Addresses: config/symbols.csv.

## PBArle_Draw (PINBALL 0x004181e0)
- before `TBBuffer* b = buf;`: two named pointer copies (b == rb == buf) only rank the operands of the two products as in the original: pixels/pitch through a copy of buf, bpp and the g_rlePitch copy through a copy of the just-stored g_rleBuf (y * pitch loads y first, x * bpp loads x first, x kept in eax for DrawShade). 16 of 512 spellings swept in wave 24 match.
- address comment removed (0x00418a30): `// 0x00418a30. The TU also defines the static null TBBuffer (0x0047a848) that TBBuffer code`

## ArleRGB16
- before `static inline int ArleRGB16(int r, int g, int b)`: `<< 5` then `* 4` (and PBArle_Shade returning this int directly, not through an unsigned short local) keeps the original's full-width `and -8`/`or 0x200` masks.
