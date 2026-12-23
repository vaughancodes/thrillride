# Matching notes: src/pinball/pbfx.cpp

Moved out of the source (decompilation notes, not the original developers' comments).
Addresses: config/symbols.csv.

## Get
- before `template <class T> inline T LinkedList<T>::Get(int i)`: List<TextEffect*> members this unit sees inline (0x004248e0-0x00424ae0).
- address comment removed (0x00424fa0): `// Pinball.exe 0x00422440-0x00424fa0. Class names from RTTI.`

## FXRGB16
- before `static inline unsigned int FXRGB16(int r, int g, int b)`: Written with multiplies: with `<< 5`/`<< 2` MSVC folds the `| 0x200` into the last term, the original keeps `or dh,2` where it is.

## ShadowEffect::Update (PINBALL 0x00422f60)
- (compiler-generated 0x00422f50) Out-of-line copy of the inline TBRect() constructor, emitted for the `new TBRect[n]` arrays (passed to the vector constructor iterator).

## SlideEffect::Start (PINBALL 0x00423980)
- before `void SlideEffect::Start()`: matched with `+= c ? -w : w` deltas, h/w zeroed before the GetTextWidth call, sw/sh locals for the rect ctors and the rects at function scope (no EH state store after them).
