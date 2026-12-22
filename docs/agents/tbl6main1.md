# tbl6main1 notes (Tbl6Main.dll 0x10001000-0x10007000)

Files: src/tbl6main/part1.cpp, include/tbl6main.h. Default flags (/O2 /GX) are right; no flags.json change needed.
Status: 101 match, 2 wip (0x10002940 Collide_Dropa 0.958, 0x10002c50 CheckAward 0.874).

Scratch helpers (not durable, may vanish): /tmp/claude-1000/s/175663998388/scratchpad/tbl6main1/
(gen.py regenerates the `TableState` block in tbl6main.h from an address list; d.sh dumps an original
function by csv size; bd.py prints the unmasked differing bytes of an "equiv" function).
Without gen.py, edit the struct by hand; the TBL_ASSERT_OFS lines catch offset mistakes.

## Key findings (read these, tbl6main2!)
- **The game state is ONE struct**: `TableState g_ts` at 0x10018320, size 0x4a0. Proof: 0x100020c0 calls
  api+0x74 (SaveState) with ecx=0x10018320, edx=0x4a0. With separate globals the code does not match:
  MSVC moves stores past char-array reads when the globals are distinct objects, and only folds
  `arr[i-9]` into `[esi+sym-9]` for struct members. With the struct these functions match first try.
  Known fields are in include/tbl6main.h; the offset comments give the absolute address. Please use
  `g_ts.<field>` (and ask, or note in your own header, for new fields) instead of separate globals in
  0x10018320..0x100187c0. Separate globals: 0x100187c0 g_api, 0x100187c4 g_obj, 0x100187c8 counter,
  0x100187d0 TableDesc g_desc (size 0x6c, returned by InitTable).
- `TblApi` (g_api, 0x100187c0) is a table of **__fastcall** function pointers: ecx/edx hold the first two
  int/pointer args, and floats go on the stack. +0xfc is cdecl (the caller pops). Known slots are in
  tbl6main.h. GetState (+0x94) returns **unsigned** (switches use ja/jbe).
- `GameObj* g_obj` (0x100187c4) = api->Fn1b0(): a C++ object with thiscall virtuals v38/v48/v4c/v58/v5c/v60/v78/v7c.
- tbl6main2.h also defines `Vec3`, `PBBall`, `TblApi`, so the two headers cannot both be included in one
  TU. Field and slot offsets agree; names differ (their StartTimer = my CreateTimer, f8c = Fn8c, ...).
- `PBBall`: +0 velocity (vx,vy,vz), +0xc position (px,py,pz), +0x60, +0x6c id, +0x78, +0x7c, +0x90 char,
  +0xd4, +0xd8, +0xe8 spline dir, +0xec.

## Idioms that made things match
- Flag bits: `inline bool TestFlag(int n) { return (g_ts.flags >> n) & 1; }` gives the `shr; test cl,1`
  code. Writing `(x>>13)&1 || (x>>15)&1` directly gets merged into `test ah,0xa0`.
- `if (A || B) x(); else y();` came out with the blocks in the wrong order; `bool b = A || B; if (b)` fixed it.
- To return a bit as bool with `and al,1`, use `bool r = TestFlag(16); return r;`. A direct return gives `and eax,1`.
- Field bools that are returned without normalization are `bool` (flag767). Most others are char.
- Float compares: the operand order matters. `last + 5.0 <= now` matched; `now >= last + 5.0` did not.
  The same goes for `t < a || a + 10.0 <= t`.
- Clamps: the inline `ClampInt` (if/return) and `ClampF` (ternary) helpers. With ClampF the result stays in
  st0, while an in-place `if (t<lo) t=lo; else if...` stores first. Both forms occur.
- Pass a Vec3 by value (`ScaleTo(Vec3 v, float len)`, `Length(*(Vec3*)ball)`) to get the z*z-first load order.
- `int v = 0; if (t) v = f(); v *= 50;` (multiply after the branch) matched 0x10001210 and 0x10001340.
- `cond ? -70 : 70` gives `neg/sbb/and al,0x74/add 0x46`. `and al` means negative constants.
- The order of plain struct stores follows the source. InitTable only matched when the fields were
  assigned in struct order.
- Float literals must be the exact decimal of the original bit pattern (6689.2802734375f, not 6689.28f).

## Left to do (addresses)
- WIP: 0x10002940 Collide_Dropa (esi is pushed late or shrink-wrapped, and `cmp [mem],5` loads into a
  register), 0x10002c50 CheckAward (the return value should sit in bl and the two flags on the stack;
  declaration order did not help).
- Not attempted (csv): 0x10003620 (1354 B), 0x10003c60 Collide_Trap1, 0x10004020 Collide_Trap2,
  0x10004430 Ramp2_Target, 0x10004600 Ramp3_Target, 0x100048b0 Ramp4_Target, 0x10004ac0,
  0x10004d00 Ramp5Target, 0x10004f30 Rollovr, 0x10006410 (TZ%d.TBA loader), 0x10006810, 0x10006a90, 0x10006bd0.
- Not attempted (functions Ghidra missed, i.e. callbacks reached only through pointers): 0x10002190,
  0x100021b0, 0x10002370, 0x10002910 (all in the 0x10002190..0x10002940 run), 0x10003f70, 0x10004cc8?,
  0x10005110?, 0x10005390, 0x10005460, 0x10005650, 0x10005660 (+ more in 0x10005650..0x10005e80),
  0x10006739, 0x10006e80 (callback; runs to 0x1000705d).
  Jump tables (not code): 0x100014f0, 0x10002e38, 0x100035f8, 0x10004868, 0x100069b0, 0x10006a64.

## Wave 2 (package tbl6)
Header consolidation done: include/tbl6main2.h is deleted. include/tbl6main.h is the only header for
src/tbl6main/part1.cpp and part2.cpp. Verified before and after the merge: part1 101 match / 2 wip,
part2 82 match / 8 wip. Every function that matched before still matches.
- TableState g_ts (0x10018320, 0x4a0) has all fields from both halves. Where the two halves named one
  address differently, part1's name wins: v1832c=flag32c, v18338=obj338 (now `int*`, so write
  `obj338[0x54 / 4]`), v183d0=t3d0, v1849c=score49c, v184a0=score4a0, v184b0=val4b0,
  v186b0=timer6b0, v186b4=blink6b4, v186bc=v6bc, v186c0=v6c0. Fields named vXXXXX are named by absolute address.
  The field list is saved in scratchpad/tbl6/fields.py (it may vanish). From now on, edit the struct by
  hand: split a pad member and add a TBL_ASSERT_OFS line.
- TblApi: there is one set of names (part1's, plus part2's extra slots). Two slots need different types
  in the two halves, so they are anonymous unions: +0x94 is `unsigned GetState(int)` in part1 and
  `int Rand(int)` in part2; +0x110 is `Fn110` with an AnimCb in part1 and `PlaySound` with a SoundCb in part2.
  +0x11c is now FreeSound (formerly Fn11c). +0xb4 GetTime returns float (part2 used double; it still matches).
- PBBall: the vx/vy/vz floats share an anonymous union with Vec3 vel, and px/py/pz with Vec3 pos.
  part2's field names were renamed to part1's (active78→v78, idD4→vd4, idD8→vd8, lastEC→vec, state60→v60).
- Display object: GameObj g_obj (formerly TblDisplay g_display). It has all the virtuals with arguments.
- Box is {Vec3 lo, hi}. InBox(Box*, PBBall*) returns int, which matches its definition. part2's caller
  tests al, so in the original that file saw a bool prototype. part2 calls it through
  `((InBoxBool)InBox)(...)`. This is a known case of the original's headers disagreeing.
- Functions: part2's own functions are named Fn1000xxxx. Calls from part2 into part1 use part1's names
  (ScaleTo, InBox, SetTimer, StartTimer340, ...). The header has prototypes for every defined function,
  plus a list of functions not decompiled yet.
- Next for 0x1000b220 (not written yet): `jmp` thunk + static initializer for a global
  `Vec3 g_17248[10]` (.data 0x10017248; Fn1000b6c0 loops over it). Each element's z is 1.75f*768.0f;
  the compiler did not fold this (fld [0x100158f4] / fmul [0x10015d30]). x/y are constants. element0.x/y
  are statically initialised (-16512.0, 16742.398...), and the other values are stored dynamically.
  Defined in part2.cpp between Fn1000aec0 and Fn1000b330 (same TU). Needs a // SYMBOL: line ($E-style name).
- Still left: everything in tbl6main1.md's "Left to do". The wave-2 part1 helper stopped at the usage limit
  without doing any work. Its leads: 0x10005650 is `xor eax,eax; ret`; likely function starts are 0x10005660,
  0x10005750, 0x100058e0, 0x10005a20, 0x10005b70, 0x10005bb0, 0x10005d60. Disassembly is in scratchpad/tbl6p1/gap.txt.
  Also left: part2 0x1000b220, 0x1000b370 (gap), 0x1000b4d0..0x1000db2f (26 csv functions; 0x1000da70+ may be CRT/DllMain), and the part2 wips.
- tools/diff.py --orig takes the byte count in decimal.

### Wave 2, part2 progress (package tbl6)
part2.cpp went from 82 match / 8 wip to 104 match / 11 wip. The new wips are 0x1000ba70 (0.88, sete
without the xor eax), 0x1000bd70 (0.96, ret not shared) and 0x1000d250 (0.98).
New src/tbl6main/crt.cpp: 0x1000da70 __fpmath, 0x1000da88 __cfltcvt_init, 0x1000dac0 toupper,
0x1000db2f __toupper_lk all match. The file is a copy of src/tbl6a/crt.cpp because the code is identical.
Matched: 0x1000b220/b230 ($E2/$E1 static init of Vec3 g_17248[10]); 0x1000b370 / b4d0 / b5c0
(LightsOut start/stop/hit); 0x1000bd00 Collide_Kissing_Tower, 0x1000bd10, bdf0, bf20, bff0, c050 (kiss tower);
0x1000c590 Collide_Kickbcar, c5d0, c5f0, c7d0 (gap callback), c810, ce60 (bumper cars); 0x1000cee0,
cef0, d0c0, d1e0, d2f0 (falcon).
Left in part2's range: 0x1000b6c0 (944 B), baa0 (593), c1a0 (980), c8f0 (698), cbe0 (613, bumper car hit),
d370 (522, falcon rollover), d580 (1223), plus the 8 wave-1 wips.
Idioms:
- Static initializer: make the multiplier an `extern const float` defined elsewhere (it lives in
  .rdata, so `1.75f * 768.0f` would be folded). The annotation uses `// SYMBOL: _$E1` (the init itself)
  and `_$E2` (the jmp thunk).
- `n += a[i] == 0;` gives the sete/add count loop, and `(bool)(n != 1)` gives setne + `and edx,0xff`.
- When the original copies an int to a stack slot before fild, use a local: `int secs = tbl[i]; (float)secs`.
- A pointer loop `for (int* p = arr; p < arr + 3; p++)` got 0x1000d250 closer than an index loop.
New API slots: +0x10 GetObj10, +0x54 Fn54, +0x58 Fn58(const float* pos, const float* col, int idx)
(light), +0xc4 Fnc4, +0x17c Fn17c(int id, bool on), and +0xe4 is now Fne4(const char* fmt, int).
GameObj gained v84..v90 (v90 takes 4 ints). New TableState fields: kiss tower 0x100183dc..fc,
bumper cars 0x10018404..64, falcon 0x1001846c..98, LightsOut 0x10018550..85dc, and the counters
v18720/v18724/v18730.

## Wave 2 (part1 helper)
Status: 101 match + 2 wip -> 112 match + 6 wip.
New matches: 0x10002190 Fn10002190(int) (cb40, tail-calls Fn154), 0x100021b0 (cb28), 0x10002910,
0x10003f70 (switch on blink34c), 0x10004430 Collide_Ramp2_Target, 0x10004600 Collide_Ramp3_Target,
0x100048b0 Collide_Ramp4_Target, 0x10004d00 Collide_Ramp5Target, 0x10005390 (cb38, frees 11 sounds),
0x10005650 (cb48, returns 0), 0x10005e60 (sound callback).
New WIPs:
- 0x10004ac0 Fn10004ac0(bool quiet, int add) 0.748: switch on v350+add. In the original, award and
  flag stay on the stack and every case joins one label that tests `quiet` again; MSVC threads my
  version's jumps. A goto version scored worse.
- 0x10004f30 Collide_Rollovr 0.952: the original computes `lea esi,[id-4]` before the flag33c early return.
- 0x10005460 (cb4c, ball callback) 0.981: the original does `fild vd0` before the v78/v74 tests (fstp st0
  on the fail path). Three placements of the float temp did not reproduce it.
- 0x10006e80 (AnimCb, really (type, TblHit*, PBBall*)) 0.971: only epilogue tail-merging differs on the
  range-check `return true` paths.
Left (not attempted): 0x10002370 (cb24, 1440 B init: zeroes many fields in struct order), 0x10003620,
0x10003c60 Collide_Trap1, 0x10004020 Collide_Trap2, 0x10005660 (cb3c, ~2 KB cheat-code handler using
StrEqWide; Ghidra treats 0x10005660..0x10005e5f as one function, and 0x10005750/0x10005a00/0x10005bb0/
0x10005d60 lie inside it), 0x10006410, 0x10006810, 0x10006a90, 0x10006bd0.
0x10004cc8/0x10004ce0 are the jump table and byte index table of 0x10004ac0, and 0x10005110 is the
jump table of Collide_Rollovr (data, not code). 0x10006739 is inside 0x10006410.
Pseudocode for the missed callbacks: /tmp/claude-1000/s/175663998388/scratchpad/tbl6p1/c/<addr>.c (scratch).
Header additions: TableState v350 (+0x30), v358 (+0x38), v378 (+0x58), snd3d8 (+0xb8), snd400 (+0xe0),
snd468 (+0x148); PBBall v74, vd0; TblApi Fn1ac (bool), +0xa8 union with CreateTimerArg2(secs, cb, arg).
Idioms: a Vec3 local `v.x = ...; v.y = c; v.z = c;` passed as SetVelocity(v.x, v.y, v.z) gives the
float spill through a 12-byte frame. `bool first = x == 0; x++;` gives sete into a stack byte.
2-D speed is written `v.y*v.y + v.x*v.x` (MSVC loads the right operand first). Put a call result
in a temp before `g_api->X(...)` when the original calls it before loading g_api.
InBox is called as bool through `typedef bool (*InBoxBool)(Box*, PBBall*)`, as in part2.

## Wave 3 (tbl6main, wave3/todo_tbl6main.txt)
part1.cpp 112 -> 119 match (10 wip); part2.cpp 104 -> 105 match (17 wip). No regressions.
New matches: 0x10003c40 (timer344 cb), 0x10003c60 Collide_Trap1, 0x10004020 Collide_Trap2,
0x10005660 (cb3c cheat codes, one long StrEqWide if-chain; `char show = GetPlayer14()[0x58]`, a bool
variable gives setne), 0x10006770 (TZ anim cb), 0x10006810, 0x10006a90, 0x1000d580 (falcon display; has
an EH frame: a local rect class with a user-declared empty dtor, TblRect in part2.cpp).
New wips (reason):
- 0x10002370 (cb24 init) 0.989: only the 0x54-byte struct copies into Fn84(n)+0x118 (orig `lea edi,[eax+0x118]`).
- 0x10003620 MysteryAward 0.783, 0x1000cbe0 0.806, 0x1000d370 0.782, 0x1000baa0 0.899: all the same
  pattern. Where the compiler tail-merges (cross-jumps) identical block tails, the ORIGINAL keeps the
  FIRST copy and later copies jump back to it; our cl keeps the LAST copy. The block order then differs.
  Goto/inline/reordering variants did not help. Suspected compiler version.
- 0x1000c1a0 0.749, (0x1000cbe0): the original keeps a small constant (3 or 4) in a callee-saved register
  and uses it for stores, compares and `and`; ours uses immediates. Suspected compiler version.
- 0x10006410 0.843: our cl merges the two identical Fn110 call tails; the original keeps both and evaluates
  ecx/edx before the pushes. 0x10006bd0 0.972: the v7c call tail merge again.
- 0x1000c8f0 0.915: the original strength-reduces the four per-car arrays off &v18438[i]; ours picks another
  base. 0x1000b6c0 0.993: inc order in the second loop.
Header changes (include/tbl6main.h): TblApi Fn28, Fn70, Fn78, Fn84, Fn88, Fncc, Fne8, Fn12c, Fn134, Fn170,
Fn18c, Fn198, Fn19c; Fne0 is (int, const char*, bool, bool) and Fn100062f0 matches it. GameObj::v64 returns int.
TableState: v18330/v18334, v374, v185d0, used77d[50] (0x1001877d, trap awards), flag703, and v18460/64 are now
`double t18460`.
Not touched in the near list: 0x100072d0, 0x10002240 (TBL6A), 0x10001770 (TBL6A), 0x10004f30. Earlier waves
noted them as register/scheduling residue. 0x100093f0: a temp for the timer did not help (0.978).

## Wave 5 (tables near-miss sweep)
Matched: TBL6MAIN 0x1000d250, 0x1000bd70 (behaviour fix: Fn1000bd10 is tail-called on every path), 0x1000ba70,
0x10004f30 Collide_Rollovr; TBL6A 0x10001b60 Car::Update. Gains: 0x1000c1a0 0.749->0.815, 0x1000cbe0 0.806->0.941
(no `default:`; `int st = -1`), 0x10004ac0 0.748->0.912, 0x10002c50 0.874->0.910, 0x100070c0 0.964->0.994.
Still open, all residue: the v78/v7c family (0x10006bd0, 0x100070c0, 0x10007620, 0x10007a80, 0x100080b0): the original
merges the two `g_obj->v7c(0/1)` calls into one `call [edx+0x7c]` and loads timer6b0 into eax; no source shape tried
(direct calls, `on` local, `bool b; v7c(!b)`, inverted if, temp) reproduces it. 0x1000d370/0x1000baa0: the original
cross-jump keeps the FIRST copy of a duplicated tail, ours the last. 0x10006410: ours merges the two Fn110 calls.
0x1000a4d0 wants `xor eax,eax; cmp ecx,eax` (5 shapes tried). Tried 8447 compiler and /Ox, /Gy: identical output.

## Wave 6 (tables near-miss sweep, round 2)
Matched: TBL6MAIN 0x100093f0 (behaviour fix: CreateTimerArg2 with slot), 0x1000c1a0 (Span* pointer locals; g_15928/g_158f8
no longer const), 0x100072d0, 0x10005460, 0x10006e80, 0x1000baa0, 0x10002940. See BRIEF "Wave 6 idioms".
Still open (tried this wave, no change): v78/v7c family (6bd0/70c0/7620/7a80/80b0: int* temp, permuter 90 s);
0x10003620 a8..a10 blocks placed before the loop by ours (all-inline copies const-propagate, helper/while(1) worse);
0x1000d370 (else-if nesting variants 0.54, full tail duplication 0.73); 0x10006410 (inline helper, literal args);
0x1000b6c0/TBL6A 0x10002240 IV increment order (n/j forms, ScrRect&); 0x1000c8f0 base IV (frame pointer, locals);
0x1000cbe0 (orig keeps `lea ebp,&v18438[car]` live; pointer spellings fold); 0x10007cd0 idx preload (early return,
local copy, bool on); 0x1000a4d0; CheckAward/0x10004ac0 (chained bool init, goto forms); TBL6A InitCars.

## Wave 7 (tables near-miss sweep, round 3)
Matched: TBL6MAIN 0x1000a4d0 — a behaviour bug, not residue: the original's `jne` lands on the
`v18500 = 0` store, so the clear is unconditional (`if (v184fc == 0) v184fc = 3; v18500 = 0;`).
Gains: 0x10004ac0 0.912 -> 0.924 (`int i = 0;` at function scope + `for (; i < 1000; i++)`: the original
keeps the loop counter's 0 in edi from entry and initialises award from it); CheckAward 0.910 -> 0.913
(`char r` instead of `bool r` keeps r in bl through the switch; only the final bool conversion
`test bl,bl; setne` vs `mov al,bl` is left. char return type brings the split back).
Still open (tried this wave):
- 0x1000cbe0: the original's switch default goes straight to the return (`cmp eax,ebx(4); ja ret`), and
  `int st = -1` has no store, so the source had `default: return;`. With it, our cl puts the shared
  GetTime/sound tail after the last case (0.743); without it the tail sits after case 7 (0.941). Goto-into-case-7
  and fully written-out tails did not change the layout. Kept the HEAD version (behaviour is the same).
- 0x10003620 a7/balls layout: independent of source order (moving the a8..a10 labels before a7 gives identical
  code); an inline AwardBalls(n) helper const-propagates n. Original keeps 1 in ebx and does `mov esi,ebx; test esi,esi`.
- 0x10006410: literal -1/1 args, an inline PlayTZ(name, state) helper: the original still loads eax/edx/ecx before
  the pushes and schedules the g_ts stores after them, so its two Fn110 tails differ and are not merged.
- 0x10004ac0: award (stack) / msg (ebp) swap is not declaration order, init order or signedness.
- 0x1000c8f0: else-branch of case 7..11 keeps its own `mov [esi],edi` in the original (ours merges it);
  `int&`/`int*` counter locals do not move the strength-reduction base off v18428.
- TBL6A InitCars: the original zeroes ebx at entry (inside the memset sequence) and re-zeroes it at the
  target-loop head with the first iteration jumping over it; a `bool/char off = false` local is const-propagated.
- Permuter (90-120 s each, no match): TBL6A 0x10002240/0x10001770/0x10001a10, TBL6MAIN 0x10004ac0/0x10002c50,
  and part2's b6c0/70c0/7cd0/7a80/7620/80b0.

## Wave 8 (tables, round 4)
No new matches in tbl6main (all 14 list entries unchanged, part1/part2 untouched). Findings:
- 0x10003620 MysteryAward: 0.783 is mostly the jump/index tables at the end; the real diff is only the
  a8..a10 `mov esi,n; jmp balls` blocks (ours before the balls loop, orig after its `ret`) plus three
  register picks. for/while/do/if-guarded loop forms give identical code.
- 0x10006410: a minimal repro (one path) gives the original's hoisted `mov eax,[g_api]; mov edx,1;
  lea ecx,[esp]` before the pushes and the g_ts stores sunk after them. With both paths, our cl
  cross-jumps the two Fn110 tails first, which blocks that scheduling. So the original source had
  something that kept the tails apart; a block-scoped second buffer separates them but doubles the frame.
  Not found: literal args, stores inside the arg list, `if (v6a8) {..}` nesting.
- v78/v7c family (6bd0, 70c0, 7620, 7a80, 80b0): a minimal repro (SetTimer; v78(timer); v7c(1)) gives
  ours (edx for the timer). Not changed by: int-returning SetTimer, inline helper for the arm, a store
  before SetTimer, int temp, comma expression, an Obj* local.
- 0x10004ac0 award/msg: decl/init order permutations and a post-switch copy do not move award off ebp.
- Permuter 120-150 s (8447): 6410, 70c0, b6c0, c8f0, cbe0, d370, no match. Its best variants reorder
  calls (not faithful).

## Wave 9 (tables, round 5)
No new matches (17 list entries). Gain: 0x10004ac0 0.924 -> 0.925 (`unsigned short msg`; differing bytes 356 -> 120, award
is on the stack as in the original; left: i/msg/r in ebp/esi/edi vs the original's edi/ebp/esi, not moved by decl order,
types of ret/flag/r, loop forms). Findings, all tried with 8447 and scored by the scratch scorer:
- v78/v7c family: see BRIEF wave 9 (join form = right allocation, but no per-arm constant push; threaded two-if = 0.981
  but else-arm vtable reg differs). Not applied (the threaded form is no closer in bytes: 43 -> 46 differing).
- 0x1000d370: if/else-if nestings, early-return chains, full tail duplication into both catch arms, inline helpers for the
  catch/score blocks: ours always keeps the LAST copy of the shared `push 0x4e3e; push 4; call v54` tail.
- 0x1000cbe0: `int* frame` spelled as `+ car`, `int&`, volatile, const, byte arithmetic: ours always folds it into
  `[esi*4+addr]`; the original keeps `lea ebp,&v18438[car]` live from before the 7..11 range test.
- TBL6A Car::Blocked (equiv): hi/lo share the frame slots of operator-'s by-value copies (lo = prevPos copy, hi = pos copy
  in the original, swapped in ours). Names, decl order, Vec3 box[2], block scopes, test spellings, branch statement
  order: no change. Car::Advance: only `pop ebp/pop ebx` scheduled before the d.z fstp; statement permutations worse.
- 0x1000b6c0 / TBL6A UpdateLamps: IV increment order unchanged by n/j forms (`n = 1 + j`, `j, n` in the for, n-from-1).
- 0x10007cd0: idx preload at entry unchanged by local copies, table loads into locals, open-coded TestFlag.
- CheckAward: return conversion; bool/char/uchar/schar r x return spellings: only char-family r gives the bl form, and
  then `setne` stays.
- Permuter 90-120 s (8447): TBL6A 0x10001a10, 0x10001770, 0x10002240, TBL6MAIN 0x10007cd0, 0x1000b6c0, 0x10007620
  (threaded variant): no match.

## Wave 13 (tables)
Matched: 0x10004ac0 (one `award = 1000000` store under label `big:` in case 22, `goto big` from cases 7, 12/27
and default; see BRIEF wave 13). Tried without a match (8447, all behaviour-preserving):
- 0x10003620 MysteryAward: a8..a10 placement. Minimal repros show 8447 always moves the `balls` join after the
  LAST jump-table-target block that reaches it (case order of the goto cases decides, label/source order does not);
  balls inside case 36, all-goto, balls before a0/after a10, `int n = 1` init: identical or worse.
- 0x1000c8f0: else-arm store spellings (8 forms), int*/int& counter and frame pointers: base stays v18428. Removing
  almost all v18428 refs moves the base to v18418, not v18438, so it is not a plain reference count.
- 0x1000cbe0: a second use of `frame` (`st >= 0 && frame`) gives the original's `lea ebp` + all registers but adds a
  test; dead reads/writes, an empty inline taking frame, volatile/static frame: folded again.
- 0x10007cd0: locals loaded before the flag test (score/snd/same) worse; permuter 60 s no match.
- 0x1000b6c0 / TBL6A UpdateLamps: latch increment order (BRIEF wave 13 lead); `i` reuse, statement order, RMW
  spellings, ScrRect::Contains inline (worse). Permuter 60 s each, no match.
- TBL6A Car::Blocked: if/else instead of ?: for hi, reversed/negated final test, dead stores: no slot change.
  Car::Advance: permuter 60 s, no match.

## Wave 14 (tables)
Gain: 0x1000cbe0 0.962 -> 0.982 (`if (st >= 0 && frame)`: frame kept in ebp as in the original; one extra test left).
Tried without a match (all behaviour-preserving):
- 0x1000b6c0: latch order unchanged by continue/do-while/`j, n` for forms, decl order, `register`/const locals, renaming the
  ball-loop counter, an early-loop index copy. Minimal repro reproduces ours for every shape (see BRIEF wave 14 lead).
- 0x1000c8f0: ablation in a repro (delete each statement / each case): base moves to v18418 only when two of the three
  v18428 cases go, and to v18438 only when the final SetDigit `if` also goes. Not moved by: decl permutations, `int* pf`
  for v18438 (worse), inline Tick(int&) helpers for the v18428 counters, end stores copied into every case, a 2-D array.
- 0x1000cbe0: `*frame = 0` twice, `frame == frame`, `frame[car - car]`, uses in `if (st < 0)`, `default: return;`: folded.
- 0x10007cd0: the original loads idx (esi) at entry before the flag test, unique in Tbl6Main. Not changed by early return,
  flags spellings, idx copy, self-assign, duplicated uses, an inline body, `while`/break. Permuter 60 s: no match.
- 0x10003620: moving `case 36..42: goto a7;` after the a8..a10 cases in the switch: identical code.

## Wave 15 (agent A)
- 0x1000b6c0 match: case-1 second loop indexes every array by `n - 1` (n = j + 1). See BRIEF wave 15 idiom.
