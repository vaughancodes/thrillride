# Matching notes: src/toolbox2/tbbmpread.cpp

Moved out of the source (decompilation notes, not the original developers' comments).
Addresses: config/symbols.csv.

## TBBitmapTable::ReadFormat1 (PINBALL 0x0044e420)
- before `void TBBitmapTable::ReadFormat1(const char* path, int all)`: failed allocation returns early (pushes at entry as in the original). n is declared in the CPA: block, the `all` arm stores a literal 0 and k is a `for (k; k; k--)` counter: then n shares ebx with the zero constant and k goes to the dead `path` slot, as in the original.
- address comment removed (0x00433790): `// TBBitmapTable format readers (called from TBBitmapTable::GetBitmap 0x433790).`

## TBBitmapTable::ReadFormat2 (PINBALL 0x0044e7f0)
- before `void TBBitmapTable::ReadFormat2(const char* path, int all)`: the failed allocation closes and returns on its own (not `goto done`): an early return inside the body stops the compiler from shrink-wrapping esi/edi past the failed open.
- at `goto out;`: failed open: skip file.Close(), straight to the destructor (as the original)

## TBReadRawBitmap (PINBALL 0x0044ed20)
- before `unsigned char* src0 = b->bits + got;`: reference-bound locals keep each pointer in one web: src's `- 1` stays a separate dec and dst's sum is computed in place (compiler_rules.md C1 wave 24 note).

## TBBitmapTable::ReadFormat0 (PINBALL 0x0044ee10)
- before `void TBBitmapTable::ReadFormat0(const char* path)`: the file header is a 16-byte char buffer in the outer block, not a block-scoped BITMAPFILEHEADER (that one shares the core-header slot and the frame is 0xc too small).
