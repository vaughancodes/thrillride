# Matching notes: src/toolbox/tbrandom.cpp

Moved out of the source (decompilation notes, not the original developers' comments).
Addresses: config/symbols.csv.

## TBRandom::Warmup (PINBALL 0x00433410)
- before `TBRandomAdditive g_random;`: dynamic initializer of g_random: $E4 calls $E1 (construct) and $E3 (atexit($E2)).

## (file scope)
- scalar deleting destructor (TBRandomAdditive's is identical and folded into it).
