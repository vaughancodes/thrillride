# Matching notes: src/pinball/pbintnewgame.cpp

Moved out of the source (decompilation notes, not the original developers' comments).
Addresses: config/symbols.csv.

## PrefsCommand (PINBALL 0x0040f3c0)
- before `TBRect g_promptRect;`: its static init stubs are 0x0040eda0..0x0040ede0.
- before `int depth = g_prefs.bitDepth;`: depth/audio are read through the settings block (g_prefs+0x144/+0x148, the same storage as g_bitDepth/g_audioDepth); the separate globals schedule the loads differently.
