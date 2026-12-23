# Matching notes: src/pinball/pbintprefsadv.cpp

Moved out of the source (decompilation notes, not the original developers' comments).
Addresses: config/symbols.csv.

## PrefsAdv_FirstFunctionStandIn
- before `void __fastcall PrefsAdv_FirstFunctionStandIn() {}`: stand-in. MSVC 6 (8447) tail-duplicates the EH epilogue into jmp-ending switch cases more eagerly in the FIRST function compiled in a translation unit (compiler_rules.md, wave 27 E); the original's single shared epilogue needs some function compiled before PrefsAdvScreen in this file (in the original most likely an inline/COMDAT function the linker dropped or folded).

## PrefsAdvScreen (PINBALL 0x00411390)
- at `{ TBInterface* n = 0; delete n; }`: no-code stand-in for the original's EH state 3 (NULL action, parent r's state 2)
