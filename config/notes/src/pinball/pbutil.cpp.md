# Matching notes: src/pinball/pbutil.cpp

Moved out of the source (decompilation notes, not the original developers' comments).
Addresses: config/symbols.csv.

## PBFadePalette (PINBALL 0x0042dcc0)
- before `static volatile bool s_inAssert;`: volatile keeps the guard store ahead of the `fatal` test (0x42e390).

## PBFormatInt64 (PINBALL 0x0042e590)
- at `__int64 v = val;`: copied before the exit test (0x42e590)

## InvalidateWhole
- before `class TBWinBuffer : public TBBuffer {`: TBWinBuffer as this unit uses it (toolbox/tbwinbuf.h has the full class).
- before `class TBAvi {`: TBAvi (toolbox2/tbavi.h; vtable 0x004676e0) as this unit sees it: slot 0 is the virtual dtor, the ctor is inline and starts playback.
- before `static inline void InvalidateWhole(TBBuffer* b) { b->Invalidate(&TBRect(0, 0, b->width, b->height));`: whole-buffer invalidate as a helper: x/y stores before the w/h loads (0x42e700).

## (file scope)
- (compiler-generated 0x0042ebd0) TBAvi scalar deleting destructor, emitted here for the `delete avi` above.
