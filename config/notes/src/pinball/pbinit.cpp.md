# Matching notes: src/pinball/pbinit.cpp

Moved out of the source (decompilation notes, not the original developers' comments).
Addresses: config/symbols.csv.

## PBInit_EndBall (PINBALL 0x00426cf0)
- before `g_curPlayer = (*(volatile int*)&g_curPlayer + 1) % g_numPlayers;`: volatile read = stand-in. The original's load of g_curPlayer here did not take a step of the scratch-register cursor (compiler_rules.md H1); a volatile read is split late into the lowest free register like that, a plain read takes the cursor's eax and every later temp lags.

## PBInit_BonusCountDown (PINBALL 0x00426e90)
- before `int __fastcall PBInit_BonusCountDown()`: the counter cases' shape (`if (more) { if (!busy) {...} } else { ...; return 1; } return 1;`, and case 3 ending in `break` to the one `return 1` after the switch) decides which copy the compiler's tail merging keeps: the original keeps case 3's.
- before `ret1:`: case 5 and the default arm `goto ret1` (one IR return block shared with the early returns; a plain `return 1` there shares the constant 1 in eax instead)
- before `g_scoreBoard->Interrupt(4, plural + 0x4e33, g_curPlayerRec->ridePhotos, 0x4e23, s_bcTotal, 0, 0, 3,`: the original shows the bonus1 string here (0x4e33, tail-merged with case 1)
- at `PBPlayer* cp = g_curPlayerRec;`: named local: s_bcTotal loaded first (imul eax,[mult])
- at `s_bcTotal *= g_curPlayerRec->bonusMult > 0 ? g_curPlayerRec->bonusMult : 1;`: ternary: imul eax,ecx
- at `s_bcNext = g_curTime + 3000;`: before s_bcState++ (g_curTime loaded first)

## PBInit_SetTableMusic (PINBALL 0x00427fd0)
- before `if (!g_tableMusicOn)`: dead re-test (g_tableMusicOn was just set) + goto into the OFF arm: no code, but it lays the exit out after the OFF arm (pop ecx; ret) with ON's failing tests jumping back to it, as in the orig.

## UpdateWhole
- address comment removed (0x00408f80): `// TBBuffer::UpdateAll (0x00408f80), inlined here.`
