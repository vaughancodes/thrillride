# tbl6ab: Tbl6A.dll + Tbl6B.dll

Status (tools/verify.py on src/tbl6a/*.cpp src/tbl6b/*.cpp): 78 annotated, 71 match, 3 equiv, 4 wip.
- Tbl6B: everything matches (tbl6b.cpp 34 functions, crt.cpp 5).
- Tbl6A: tbl6a.cpp 35 annotated, crt.cpp 4 (all match).

## Files
- src/tbl6a/tbl6a.cpp, src/tbl6b/tbl6b.cpp: game code.
- src/tbl6a/crt.cpp, src/tbl6b/crt.cpp: statically linked CRT pieces, matched with the
  default flags (`__fpmath`, `__cfltcvt_init`, `toupper`, `__toupper_lk`, and in B `__CRT_INIT@12`).
  They use `// SYMBOL:` because they're `_`-prefixed C names. In `_toupper_lk`, the
  `(unsigned char)` cast on the `_pctype[...]` index is needed (it gives movzx).
- include/tblapi.h: shared TblApi function table, PBBall, Vec3, TblDesc, TblDisplay and others (owned here).
- include/tbl6a.h (PathPt/PathDef/Target/Car), include/tbl6b.h (TblStateB).

## Still open (Tbl6A)
- InitCars 0x100013e0 (wip 0.94): the original keeps ebx=0 for byte stores and stores 380.0f as an imm32.
- Car::Advance 0x10001770 (wip 0.984): only the pop/fsub scheduling differs.
- Car::Blocked 0x10001a10 (equiv): the lo/hi stack slots are swapped. A Box3 struct made it worse.
- Car::Update 0x10001b60 (wip 0.889): the original loop jumps back to one Advance call site.
  MSVC duplicates the call/test at the loop bottom with every for/while/goto form tried.
- UpdateLamps 0x10002240 (wip 0.993): the rect-pointer induction variable is initialised/incremented in a different order.
- TableUpdate 0x100025d0 (equiv): the original stores lastHit lo, then t, then lastHit hi.
- Collide_Wall_ 0x10002850 (equiv): the original does `fadd dword [2.0f]` on a double; we emit a qword const.
- `g_paths[8]` (PathDef at 0x10009428) is declared extern and never defined.

## Idioms learned
- TblApi entries are __fastcall: int args go in ecx/edx and floats on the stack. Put the float param
  first for SetTimer/SetTimerArg (`SetTimer(float, fn)`), otherwise the evaluation order is wrong.
- Struct-returning GetObjectPos is thiscall with a hidden return pointer: model it as a PMF on a dummy class.
- Vec3: use free by-value operators that build the result member by member, plus a free Length().
- Index loops over global arrays become pointer loops with `jl`. Write int-index loops.
- A unsigned Random() converted to float shows up as fild qword with a zero high dword.
- A switch jump table whose bound is `cmp eax,4` while cases are only 0..3 needs an explicit
  empty `case 4: return;`. The cases should `return` so the epilogue is duplicated per case
  (Tbl6B TableUpdate).
- Use `if (idx >= count) { switch } else { play }` ordering to get the same block layout.
- Float constant -55.7f was off by one ulp. The original is 0xc25ecccc, so write -55.699997f.
- Cheat strings: every other char, compared with toupper. A uses "TITANIC"/"IMABOZO"; B has one code.
- A function-static array of a class with a dtor emits the atexit helper and the empty dtor
  (A 0x100025a0/0x100025c0, not annotated as separate functions).

## Struct layouts
- Tbl6B state block: 0x3ef4 bytes at 0x10008db0, registered via f70. Fields are in include/tbl6b.h
  (buf[4000] at +0x74).
- Tbl6A state block: 0x34 bytes at 0x1000a538. Car is 0x40 bytes, Target 0x28, PathPt 0x14.
- TblDesc is 0x6c bytes (see tblapi.h).

## Flags
No per-file flag changes needed. Everything, CRT included, matches the default /O2 /GX build.

## Wave 2 (Tbl6A)
Status: tbl6a.cpp 30 match, 1 equiv, 4 wip (was 28/3/4); crt.cpp 4 match; Tbl6B unchanged, all match.
tblapi.h and tbl6a.h were not changed.

Newly matched
- Collide_Wall_ 0x10002850: `now > (float)g_lastWallTime + 2.0f`. /O2 without /Op drops the
  float cast, so you get `fld qword [double]` then `fadd dword [2.0f]`. Use this whenever the original
  adds a dword constant to a double.
- TableUpdate 0x100025d0: write the restore through a pointer:
  `g_cars[k] = save; Car* c = &g_cars[k]; c->t = now.t; c->lastHit = now.lastHit;`.
  This gives the lo/t/hi store interleave. Assigning through `g_cars[k].` directly or into `save` first does not.

Still open (each has 3+ variants tried; suspected compiler version unless noted)
- InitCars 0x100013e0 (wip 0.949): the original holds 0 in ebx for the whole function (first loop uses
  ebp, re-zeroes ebx at the target-loop head, stores 380.0f as an imm32). We keep 380.0f in ebx. Tried:
  chained `busy = pending = 0` both ways, a Vec3* temp for pos, `TBL_OBJ(t->obj)`. This is a register-allocation preference.
- Car::Advance 0x10001770 (wip 0.984): only the epilogue pops are scheduled differently (pops are placed
  before the d.y fsub). Tried: inline d expression (0.927), reorder f/d (0.827), index loop (0.803).
- Car::Blocked 0x10001a10 (equiv): the lo/hi slots are swapped. Changing the order of the Vec3 declarations,
  using four separate floats (all orders), an anonymous {Vec3 lo, hi} struct, or float arrays did not change the slot assignment.
- Car::Update 0x10001b60 (wip 0.917): the original loop is not rotated: both back-edges jump to the single
  Advance call. We duplicate the call. Also tried a `while (!Advance(..))` form with moving=0/return inside (same 0.917).
- UpdateLamps 0x10002240 (wip 0.992): the induction updates at the end of the outer loop are ordered
  differently (inc ebx before add ecx,0x10). Tried a ScrRect* inside and outside the ball loop (worse or equal) and ++j.
- g_paths[8] (0x10009428): this is initialised .data. There are 8 PathDef entries {type 0..7, pts, count}, with counts
  6,9,5,6,7,6,5,6, pointing at 50 PathPt (0x10009030-0x10009418). The len fields are 0 in the file and
  computed by InitCars. It is not defined in the source: no function's match depends on it, and the brief
  keeps game data out of the hand-written source. If the build ever links a DLL, have a build step extract the table from orig/.
- Gap scan of 0x10001000-0x10002bfc: Ghidra missed no code. The only non-padding gaps are already
  annotated functions, the Car::Update jump table at 0x10001e50, and the atexit helper and empty dtor
  at 0x100025a0/0x100025c0.

Flags: no flag change found that would help. None of the remaining diffs look flag-related.

## Wave 8 (Tbl6A)
Matched: InitCars 0x100013e0. `Vec3 p = (TBL_OBJ(i + 4)->*g_api->GetObjectPos)(); t->pos = p;` gives
the original's load-load-load/store-store-store copy through ebx, and the ebx=0 / 380.0f imm32 pattern follows.
Still open: Car::Blocked (equiv; lo/hi slot sharing with the operator- argument copies; it does not
depend on declaration order, names, floats vs Vec3 or `Vec3 d; d = ...`), Car::Advance (pop scheduling;
named temps for `d * f`, the sum, prevPos do not change it), UpdateLamps (IV order; `int id = j + 100`
worse, ScrRect* the same, moving the static rects to function scope breaks its init).

## Wave 14 (tables)
Matched: Car::Blocked 0x10001a10 (three-way `if / else if / else` per axis with lo written in each arm; see BRIEF wave 14).
Still open, tried this wave:
- UpdateLamps 0x10002240: the latch temp for the rects IV is esi in ours, ecx in the original (that decides the add/inc
  order). Not changed by: ScrRect* inside/outside the ball loop, w+x operand order, cx/cy order, int hit, tick/want
  comparison spellings, extra merged f120 uses. Permuter 60 s: no match.
- Car::Advance 0x10001770: pop ebp/ebx scheduling. Not changed by: d*f/sum temps, prevPos first, p+1, loop forms.
  Permuter 60 s: no match.

## Wave 15 (agent A)
- UpdateLamps 0x10002240 (0.990, unchanged): `int id = j + 100;` + calls via id + lamp/want/tick `[id - 100]` (rects, flag `[j]`)
  gives the original latch order (add edi,4; inc ctr; add ecx,0x10 with ecx as the rects temp) but adds a second IV
  (`mov ebx,0x190; sub ebx,edi`, `[ebx+edi-..]` for want/tick after the ball loop) and spills id: 0.838. All 16/32
  combinations of which arrays use id - 100, id as the loop variable (`id < 102`, `id - 100 < 2`), and a separate
  `id++` in the for header were tried (0.80-0.99, none better). Next lead: a shape where want/lamp/tick share ONE
  IV derived from the counter (e.g. a pointer to a per-lamp struct, if lamp/want/tick are really one struct array).
- Car::Advance 0x10001770 (0.984, unchanged): ++i/++p, `-=`, `p[0]`, `q = p + 1`: no change; *rem first 0.833,
  Vec3 temp for the new pos 0.793.

## Wave 16 (tables)
No change (UpdateLamps 0.990, Car::Advance 0.984). Tried: separate `id` IV in the for header or incremented at the
body end (same code as j + 100), rects[id - 100] (0.986), split tick increment, function-scope j, ScrRect* in the hit
block; permuter 60 s seeded with the id variants. Car::Advance: field-wise/float-local d (0.57-0.58), Vec3 copies of
the ends, pts[i] indexing, commuted/named pos sums: 0.984 or worse. Variant runner: scratchpad/w16t/run.py
(SRC "MOD 0xADDR" variant.txt...; each variant is the function text after the annotation; 0.5 s per verify).
Remaining lead (UpdateLamps): the rects-IV latch temp is esi in ours vs ecx in the original; with ecx the WAR on the
following `lea ecx,[ebx-0x64]` would explain the inc-before-add order, so look for what makes esi unattractive there.

## Wave 18 (tables)
No change (UpdateLamps 0.992, Car::Advance 0.984). UpdateLamps: function-scope hit, `int* const` want ptr, const cur,
split GetBall decl, `hit != false`: all 0.992; `--regs` 300 s (6041 variants): no gain.
