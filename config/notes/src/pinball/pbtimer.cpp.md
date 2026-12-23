# Matching notes: src/pinball/pbtimer.cpp

Moved out of the source (decompilation notes, not the original developers' comments).
Addresses: config/symbols.csv.

## PBQuit (PINBALL 0x00429130)
- at `~PBText();`: out of line (folds to the empty 0x00402040)
- address comment removed (0x0048a5bc): `class TBColorMap { public: static TBColorMapEntry* s_map; };   // 0x0048a5bc (toolbox/tbfont.cpp)`
