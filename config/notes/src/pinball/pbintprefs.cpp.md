# Matching notes: src/pinball/pbintprefs.cpp

Moved out of the source (decompilation notes, not the original developers' comments).
Addresses: config/symbols.csv.

## EditReplayValue (PINBALL 0x00410da0)
- before `extern const char g_replayLimitsFmt[];`: The limits message lives in the original .data (0x0046ffb8); only its address is referenced.
