# Matching notes: src/toolbox/tbfont.cpp

Moved out of the source (decompilation notes, not the original developers' comments).
Addresses: config/symbols.csv.

## TBFont::DrawString (PINBALL 0x00436200)
- before `int gx = 0, gy = 0;`: gx/gy at function scope with dead initialisers (no code): their early first assignment flips the operand order of `gx + w` / `gy + h` in the dirty-rect block (C4).
- address comment removed (0x00466a60): `// Minimal view of the game's TBBuffer (include/pinball/tbbuffer.h, vtable 0x466a60) for DrawText.`

## TBBlitGlyphAA8 (PINBALL 0x004367b0)
- before `void __fastcall TBBlitGlyphAA8(unsigned char* dst, int dstSkip, int w, int h, unsigned char* src,`: the colour-map index is the RGB555 pack masked to 15 bits (the original's `and 0x1ff8` / `and 0x7fff` come from the mask distributed over the terms). `255 - a` is written out in each channel (no `inv` local): the int CSE lands in edi and the `c` entry pointer on the stack.

## TBBlitGlyphAA555 (PINBALL 0x00436980)
- before `void __fastcall TBBlitGlyphAA555(unsigned short* dst, int dstSkip, int w, int h, unsigned char* src,`: color is 32-bit at the call site (DrawString pushes the dword m_color) and used as 16 bits here, hence the (unsigned short) casts. The blended channels are written back into d[] and packed at the end (the original keeps all three ftol results live before packing); the destination channels are unpacked before f/g are computed.
