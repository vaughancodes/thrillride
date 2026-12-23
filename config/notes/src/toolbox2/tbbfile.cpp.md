# Matching notes: src/toolbox2/tbbfile.cpp

Moved out of the source (decompilation notes, not the original developers' comments).
Addresses: config/symbols.csv.

## TBBFile::FindChunk (PINBALL 0x0044d8b0)
- at `if (0)`: code-free stand-in; without it the inner loop's break path is rotated
