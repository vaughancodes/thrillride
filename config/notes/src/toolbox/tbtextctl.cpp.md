# Matching notes: src/toolbox/tbtextctl.cpp

Moved out of the source (decompilation notes, not the original developers' comments).
Addresses: config/symbols.csv.

## TBFontTextControl::GetTextWidth (PINBALL 0x0043e2f0)
- address comment removed (0x0043ed90): `// TBTextControl / TBFontTextControl (0x43e2f0-0x43ed90). A text control lays its text out in`

## TBFontTextControl::DrawString (PINBALL 0x0043e400)
- before `void TBFontTextControl::DrawString(const char* s, int x, int y, unsigned int len)`: the underline block reads p[1] and s = p + 1 is assigned only after it (assigning s before the block kept s in esi and x in memory).
