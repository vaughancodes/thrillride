# Matching notes: src/pinball/pbdraw.cpp

Moved out of the source (decompilation notes, not the original developers' comments).
Addresses: config/symbols.csv.

## PBDraw_Message (PINBALL 0x00416610)
- address comment removed (0x004769f8): `// id <= 0: erase the last message and mark every 0x4769f8 object for redraw.`

## PBDraw_Frame (PINBALL 0x00416720)
- (compiler-generated 0x00416710) atexit destructor of PBDraw_Message's static s_rect (compiler-generated)
