# Matching notes: src/pinball/pbintentry.cpp

Moved out of the source (decompilation notes, not the original developers' comments).
Addresses: config/symbols.csv.

## GenericInterface (PINBALL 0x004094c0)
- before `TBHotspot g_genHot;`: each global's ctor/dtor $E stubs are annotated right after its definition.
- address comment removed (0x00466828): `// Generic box layouts (0x00466828, 0x40 each): [0] small box, [1] large box for long text.`

## GenericDrawBg (PINBALL 0x0040a300)
- at `#pragma inline_depth(0)`: the original calls PBText::PBText out of line here

## GenericButtonClick (PINBALL 0x0040a630)
- before `if (g_mouseValid) {`: the original reuses the flags parameter as the "mouse inside" flag (edx); when !g_mouseValid the incoming flags value stands in for it.

## TBHotspot::TBHotspot (PINBALL 0x0040a7a0)
- before `TBHotspot::TBHotspot()`: out-of-line copy of the inline PBText ctor, emitted by the inline_depth(0) block above.

## DrawBoxText (PINBALL 0x0040b380)
- at `int x;`: unset for other align values, as in the original
