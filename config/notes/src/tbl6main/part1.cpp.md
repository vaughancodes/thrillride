# Matching notes: src/tbl6main/part1.cpp

Moved out of the source (decompilation notes, not the original developers' comments).
Addresses: config/symbols.csv.

## ScaleTo (TBL6MAIN 0x10001000)
- at `typedef bool (*InBoxBool)(Box* b, PBBall* ball);`: callers test al

## Check_Orbit_Award (TBL6MAIN 0x10002c50)
- before `bool Check_Orbit_Award(bool quiet, int add)`: `r = true;` in every case (not once after the switch) keeps r a bool in bl to the end.

## Mystery_Award (TBL6MAIN 0x10003620)
- at `if (!g_ts.rideLit)`: dead re-test of the store (no code); its edge lays balls out after bonusX1 (wave 38)

## Check_Ramp5_Award (TBL6MAIN 0x10004ac0)
- before `int msg = 0x4ec5;`: `ret = true;` in every case as in Check_Orbit_Award. The 1000000 award is ONE store (label big in case 22, the other paths goto it): fewer award refs put msg in ebp and award on the stack.

## InitTable (TBL6MAIN 0x10005e80)
- before `extern "C" void InitTable(TblApi* api, TableDesc** out)`: fields must be assigned in struct order to match.

## Select_Zone (TBL6MAIN 0x10006410)
- before `void Select_Zone(int zone, bool b)`: one block-scoped buf per StartAnimEx path (same frame slot): a function-scope buf lets the compiler cross-jump the two StartAnimEx tails.

## Start_Coaster (TBL6MAIN 0x10006bd0)
- before `bool done;`: a flag set in each arm and a second if on it (jump-threaded), SetTimerFrame in both arms.
