# Matching notes: src/tbl6main/part2.cpp

Moved out of the source (decompilation notes, not the original developers' comments).
Addresses: config/symbols.csv.

## Update_Coaster (TBL6MAIN 0x10007060)
- before `typedef bool (*InBoxBool)(Box* b, PBBall* ball);`: part 2 was built seeing InBox (0x100010c0) declared as returning bool (it tests al), while its definition returns int (mov eax,1).
- address comment removed (0x10007000, 0x1000dbfc): `// Tbl6Main.dll, second half (0x10007000-0x1000dbfc): the timed feature modes of the main table.`

## Start_Thr2 (TBL6MAIN 0x100070c0)
- before `bool done;`: a flag set in each arm and a second if on it (jump-threaded), SetTimerFrame in both arms.

## Start_Thr3 (TBL6MAIN 0x10007620)
- before `bool done;`: a flag set in each arm and a second if on it (jump-threaded), SetTimerFrame in both arms.

## Start_Thr4 (TBL6MAIN 0x10007a80)
- before `bool done;`: a flag set in each arm and a second if on it (jump-threaded), SetTimerFrame in both arms.

## Start_Thr5 (TBL6MAIN 0x100080b0)
- before `bool done;`: a flag set in each arm and a second if on it (jump-threaded), SetTimerFrame in both arms.

## Show_Lights_Out (TBL6MAIN 0x1000b330)
- before `extern const float g_lightRadius;`: static initializer of g_lightPos (0x10017248): $E2 (0x1000b220) jumps to $E1.
- at `extern const float g_lightRadius;`: extern so the multiply is not folded

## Hit_Bumper_Car (TBL6MAIN 0x1000cbe0)
- before `void Hit_Bumper_Car(int car)`: the original's switch default (state changed under GetTime) goes straight to the exit with no -1 ever stored: an `if (st < 0) return;` the compiler threads into the dispatch.

## Hit_Falcon_Target (TBL6MAIN 0x1000d370)
- before `void Hit_Falcon_Target(PBBall* ball)`: a `hit` flag set in each arm and tested after the chain (not a return in the wrong arm) makes the cross-jump keep the first arm's copy of the shared Message5 tail, as in the original.

## Update_Falcon (TBL6MAIN 0x1000d580)
- before `struct TblRect {`: user-declared empty dtor: the original keeps an EH state for it.
