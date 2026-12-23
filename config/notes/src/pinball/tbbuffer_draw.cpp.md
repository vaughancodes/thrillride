# Matching notes: src/pinball/tbbuffer_draw.cpp

Moved out of the source (decompilation notes, not the original developers' comments).
Addresses: config/symbols.csv.

## TBBufferDraw_FirstFunctionStandIn
- before `void __fastcall TBBufferDraw_FirstFunctionStandIn() {}`: stand-in. DrawBitmap is the first original function of this TU, but its shared epilogue (cost 10) is only kept un-duplicated when some other function body is emitted first (compiler_rules.md E1); the original TU probably compiled an inline/COMDAT first.
- address comment removed (0x0041a980): `// tbbuffer_draw.cpp: TBBuffer drawing methods, Pinball.exe 0x004191e0-0x0041a980.`
- address comment removed (0x00418a30, 0x0041bc10): `// Part of the TBBuffer translation unit (0x00418a30-0x0041bc10, built with /GX); to be merged`
- address comment removed (0x00466ab4): `// Toolbox text controls (base ctor 0x0043e620; GDI text control vtable 0x00466ab4).`
- address comment removed (0x0047b0e8): `// Span pool (pbpool.cpp, 0x0047b0e8): the polygon/line rasterizers write span lists here.`
- address comment removed (0x0047b0e8, 0x0047b0ec): `int firstRow, rowCount;     // 0x47b0e8, 0x47b0ec`
- address comment removed (0x0047b0f0, 0x0047b0f4): `int capacity, remaining;    // 0x47b0f0 (0x800), 0x47b0f4`
- address comment removed (0x0047b0f8): `int unused;                 // 0x47b0f8 zeroed by the ctor, never read`
- address comment removed (0x0047b0fc): `char* cur;                  // 0x47b0fc`
- address comment removed (0x0047b100): `char* base;                 // 0x47b100`

## TBBlit16ZT (PINBALL 0x0041b7c0)
- before `void __cdecl TBBlit16ZT(unsigned short* dst, unsigned short* src, int w, int h, int srcSkip, int dst`: `short c` on the mirrored path scores closer (same results: every use masks to 5 bits) although the original shifts with shr; the exact type there is still open.
- before `r = (((unsigned short)c >> 10) & 0x1f) + ((d >> 10) & 0x1f);`: short c with unsigned-cast shifts (shr). The two terms need DIFFERENT casts: one shared `(unsigned int)c` is CSE'd into a long-lived temp that moves c/d to other registers. d is one function-scope variable shared by both loops (with r, g, b): block-local d's put c and d in swapped registers here.
