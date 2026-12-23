# Matching notes: src/pinball/pbanim.cpp

Moved out of the source (decompilation notes, not the original developers' comments).
Addresses: config/symbols.csv.

## PBAnim_Init (PINBALL 0x00415190)
- address comment removed (0x00415bc0): `// Original: D:\PB\GAME\SOURCE\pbanim.cpp, 0x00415190-0x00415bc0.`
- address comment removed (0x00400000): `//   0x400000  `anim` is a file name: load it, and own it (sets 0x6000000)`

## PBAnim_Update (PINBALL 0x00415250)
- at `bool keep = false;`: a flag, not `!cb || !cb()`: gives `cmp al,bl`

## PBAnim_StartEx (PINBALL 0x004155d0)
- at `{ s->numFrames = s->anim->SequenceLength(seq);`: braces only for codegen
- address comment removed (0x00400000): `// shared table anims, or a file name with flag 0x400000. fps sets the per-frame delay`
