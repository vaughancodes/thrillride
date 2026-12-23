# Matching notes: include/pinball/tbbuffer.h

Moved out of the source (decompilation notes, not the original developers' comments).
Addresses: config/symbols.csv.

## (file scope)
- address comment removed (0x0041bc10): `// TBBuffer: Toolbox drawing buffer, implemented in the game range (0x00418a30-0x0041bc10,`
- address comment removed (0x00466a60): `// tbbuffer.cpp, built with /GX). RTTI name .?AVTBBuffer@@, vtable 0x00466a60, size 0x60.`
- address comment removed (0x00418b30): `TBBuffer(TBBuffer* src, int alloc);                        // 0x00418b30`
- address comment removed (0x00418c40, 0x00418b10): `virtual ~TBBuffer();                                       // vtbl 0x00 (dtor 0x00418c40, sdd 0x00418b10)`
- address comment removed (0x0041ca80): `virtual void Paint(int wnd, int dc) {}                          // 0x2c  0x0041ca80 (folded `ret 8`)`
- address comment removed (0x0041abf0): `void SetClipRect(int x, int y, int w, int h);              // 0x0041abf0`
- address comment removed (0x0047a848): `extern TBBuffer* g_tbNullBuffer;   // 0x0046e28c = &g_tbNullBufferObj (0x0047a848, pbarle.cpp)`
