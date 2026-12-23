# Matching notes: include/toolbox2/tbspans.h

Moved out of the source (decompilation notes, not the original developers' comments).
Addresses: config/symbols.csv.

## (file scope)
- before `typedef void (__fastcall* TBBlendCopy)(void* src, void* dst, int n, float alpha);`: ABI as (dst, n, c, alpha), but MSVC evaluates the arguments right to left, so the original's "compute dst/n, then copy the colour to the stack" order needs c as the leftmost parameter.
- address comment removed (0x00447180): `// Span-encoded sprite drawing for TBBuffer (0x447180). Minimal local view of TBBuffer`
