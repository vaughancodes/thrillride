# Matching notes: src/toolbox/tbrect.cpp

Moved out of the source (decompilation notes, not the original developers' comments).
Addresses: config/symbols.csv.

## MouseOver
- before `class TBBuffer {`: minimal view of TBBuffer (full class: include/pinball/tbbuffer.h).
- before `static inline bool MouseOver(TBHotspot* h)`: through TBInput::s_mouse (0x48a9d0), not two int globals: the struct members are hoisted out of TBHotspotAtMouse's loop in the original's order (y first).
