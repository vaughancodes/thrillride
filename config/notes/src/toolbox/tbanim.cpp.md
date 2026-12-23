# Matching notes: src/toolbox/tbanim.cpp

Moved out of the source (decompilation notes, not the original developers' comments).
Addresses: config/symbols.csv.

## TBAnim::GetFrameRect (PINBALL 0x00431830)
- before `bool TBAnim::GetFrameRect(unsigned int frame, TBRect* rect)`: the loop reuses the frame parameter and a TBRect local (field-order zero stores); both branches fall to one `return true`.

## TBAnim::DrawFrame (PINBALL 0x00431af0)
- before `int rx0, ry0;`: rx/ry are reference locals bound to plain ints: with them (and `rx += x` first) the y load of the final sums takes ebx as in the original (plain ints: edx).
