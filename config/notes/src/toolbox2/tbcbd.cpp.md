# Matching notes: src/toolbox2/tbcbd.cpp

Moved out of the source (decompilation notes, not the original developers' comments).
Addresses: config/symbols.csv.

## TBClipboard::Close (PINBALL 0x00456c20)
- at `goto fail;`: no CloseClipboard on this path (as the original)
