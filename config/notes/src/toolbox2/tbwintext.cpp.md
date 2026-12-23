# Matching notes: src/toolbox2/tbwintext.cpp

Moved out of the source (decompilation notes, not the original developers' comments).
Addresses: config/symbols.csv.

## TBWinTextControl::GetTextWidth (PINBALL 0x0044a7f0)
- at `HGDIOBJ old;`: left uninitialised on purpose (the original reads the dead slot)
