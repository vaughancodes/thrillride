# Matching notes: src/pinball/pbsave.cpp

Moved out of the source (decompilation notes, not the original developers' comments).
Addresses: config/symbols.csv.

## PBTableSelected (PINBALL 0x00425bb0)
- address comment removed (0x00426420, 0x00426420): `// 0x00425bb0-0x00426420. Followed by pbgame.cpp (0x00426420).`

## PBSaveGame (PINBALL 0x00425df0)
- at `int magic;`: function scope: its store lands before the vtable load

## PBLoadGame (PINBALL 0x00425fc0)
- before `{`: one block-scoped `v` per read, and the scoped `end`, give the original stack slots
