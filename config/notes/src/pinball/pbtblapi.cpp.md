# Matching notes: src/pinball/pbtblapi.cpp

Moved out of the source (decompilation notes, not the original developers' comments).
Addresses: config/symbols.csv.

## PBRaft_Event (PINBALL 0x00424fa0)
- before `#include <windows.h>`: the #line below pins __LINE__ for the raft assert: between it and the assert, only end-of-line comments.
- at `PBTable* td = g_table;`: named local: the load waits for the p copy (eax)
- at `int w = im->width;`: w/h locals + im before hot: original register use
- at `if (g_detail >= 99) {`: nested (img loaded after the detail test)
- before `TBBitmap* im2 = &g_raftImgA->m_bitmaps[frame];`: im2 read through g_raftImgA (== img): the original reloads m_bitmaps for it instead of reusing the test's load; im2 bound before hot2 and w named after it (load order).
- address comment removed (0x00425bb0): `// pbtblapi.cpp (name unknown): game services called by the table code, 0x00424fa0-0x00425bb0.`

## PBApi_GetSettings (PINBALL 0x004253a0)
- address comment removed (0x0047b754, 0x0047b758): `// Refreshes two display fields (bpp at 0x47b754 and 0x47b758) in the shared block before`

## PBLightIndex::Center (PINBALL 0x004254f0)
- before `Vec3 PBLightIndex::Center()`: field-by-field zero init of c (not the ctor) fixes the fadd operand order; the scale is a float operator* (MSVC keeps 1/count unrounded on the x87 stack, as the original does).

## PBApi_NewGame (PINBALL 0x00425a40)
- before `struct PBGameBlock {`: the RNG loop walks one pointer through all players' sets (the original's back edge skips the pointer init); earlier source reseeded player 0's set every time. the original reaches these globals as members of ONE object (the game-state block 0x0047bb58..0x0047c39c): MSVC's alias analysis then treats the settings copy, the player-record stores and the numPlayers/numBalls loads as may-alias, which is what fixes the load order of g_numPlayers (after the copy) and g_gameNumBalls (after the first four record stores). The separate externs in pbtblapi.h name the same addresses; this view starts at g_gameStartMode.
- before `struct PBGameBlock {`: the numBalls load sits after the first four record stores but before the negScore low-half store, and that store goes between the two sprintf pushes. Reproduced by (1) reading numBalls through the separate g_gameSettings symbol (p-> stores, which point into g_gameBlock, do not block it), (2) a volatile store to bonus's high half as a barrier that pins the load after the first four stores, (3) negScore's low half written by name (g_gameBlock.players[i]) so it may-aliases the later p-> stores and is scheduled ahead of push ecx and the ballsLeft store.
- at `((int*)&p->score)[0] = 0;`: 64-bit fields cleared a half at a time
- at `*(volatile int*)&((int*)&p->bonus)[1] = 0;`: stand-in scheduling barrier (see above)
- at `sprintf(p->name, g_settings.names[i]);`: 0x0045a06e = sprintf
- address comment removed (0x0047bb8c): `struct PBGameBlock {                 // 0x0047bb8c`
- address comment removed (0x0047bb8c): `int gameStartMode;               // g_gameStartMode 0x0047bb8c`
- address comment removed (0x0047bbc0): `bool cheated; char padC1; bool noHighScores; bool newHighScore;   // g_cheated 0x0047bbc0..`
- address comment removed (0x0047bbc4): `PBRngStore rng[4][16];           // g_playerRng 0x0047bbc4`
- address comment removed (0x0047bdc4): `int numPlayers;                  // g_numPlayers 0x0047bdc4`
- address comment removed (0x0047bdc8): `int curPlayer;                   // g_curPlayer 0x0047bdc8`
- address comment removed (0x0047bdd0): `PBPlayer players[4];             // g_players 0x0047bdd0`
- address comment removed (0x0047c05c): `PBSettings settings;             // g_gameSettings 0x0047c05c (+0x10 = g_gameNumBalls)`
