# Matching notes: src/toolbox2/tbedit.cpp

Moved out of the source (decompilation notes, not the original developers' comments).
Addresses: config/symbols.csv.

## TBEditNotify (PINBALL 0x0044f780)
- before `#define PAL_COPY_IDX(c, pal, field)                                     \`: the palette copy is spelled differently per use (PAL_COPY_IDX / PAL_COPY_PTR): a reference-bound index in the bg read and a reference-bound pointer in the fg read give the original's registers in both (0.904 -> 0.973); the same spelling in both is 0.932. Left: the original's dead `lea edx,[eax+ecx*4+0x400]` after the bg load.

## TBEditDlgProc (PINBALL 0x0044fda0)
- before `BOOL CALLBACK TBEditDlgProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp)`: the swatch FillRect rects are TBRect temporaries (each gets its own stack slot, built by the inline ctor: h loaded first); the 0x2778/default buffers are char[65] (GetDlgItemText 0x41), the others char[64], which decides how the case-local buffers share slots. The default case's `goto found` keeps the original's loop exit straight to `return 0`.
- address comment removed (0x00467844): `// Window buffer view (toolbox's TBWinBuffer, vtable 0x467844, size 0x7c) for the colour swatches.`
