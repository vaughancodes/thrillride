# Matching notes: src/pinball/pbinetscore.cpp

Moved out of the source (decompilation notes, not the original developers' comments).
Addresses: config/symbols.csv.

## GetString (PINBALL 0x00429c80)
- before `PBGameState g_gameState;`: Static initializer for g_gameState (compiler-generated).
- address comment removed (0x0042c080): `// Original: D:\PB\GAME\SOURCE\pbinetscore.cpp, 0x00429c00-0x0042c080.`
- address comment removed (0x0045d1f0): `extern char* g_strings[];               // 0x0045d1f0`

## PBInet_NewAccountDialog (PINBALL 0x0042a680)
- at `r = 1;`: redundant store (known value): one more ref gives r ebp over pass

## PBInet_HandleDialogKeys (PINBALL 0x0042aba0)
- address comment removed (0x00413960): `key = 13;       // no-op kept by the original (empty `jne` after the compare), as in 0x413960`

## PBPlunger_Update (PINBALL 0x0042b300)
- at `goto np;`: stand-in; places the !pressed re-test block before the held/release chain
