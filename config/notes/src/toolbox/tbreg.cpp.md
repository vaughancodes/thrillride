# Matching notes: src/toolbox/tbreg.cpp

Moved out of the source (decompilation notes, not the original developers' comments).
Addresses: config/symbols.csv.

## TBRegistry::TBRegistry (PINBALL 0x00441640)
- before `TBRegistry::TBRegistry(const char* key)`: dynamic initializer for g_tbRegistry (defined at the end of this file): $E4 calls the constructor thunk $E1 and registers the destructor thunk $E2 with atexit ($E3).
