# Matching notes: src/toolbox2/tbscroll.cpp

Moved out of the source (decompilation notes, not the original developers' comments).
Addresses: config/symbols.csv.

## TBIScrollBar::TBIScrollBar (PINBALL 0x00450a00)
- before `TBIScrollBar::TBIScrollBar(int itf, int type, TBBFile* f) : TBIButton(itf, type, f)`: `(char)(m_sbFlags >> 2) & 1` tests the horizontal bit; written that way for the original's shr/test sequence.
- address comment removed (0x00467ad4): `// TBIScrollBar: interface scroll bar with up/down buttons, thumb and track (vtable 0x00467ad4).`

## TBIScrollBar::HitPart (PINBALL 0x00451220)
- before `int TBIScrollBar::HitPart(int part)`: REPEAT casts to the base so the timer is read through its vtable, as in the original.

## TBIScrollBar::SetImage (PINBALL 0x004515c0)
- (compiler-generated 0x004515b0) atexit destructor of HitPart's s_repeat timer.
- before `void TBIScrollBar::SetImage(unsigned int frame, TBIRect* r)`: the chained zero inits (h first) give the original's register order for the sums.
