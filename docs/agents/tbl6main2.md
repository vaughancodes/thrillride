# tbl6main2 — Tbl6Main.dll 0x10007000-0x1000dbfc (game code before __ftol)

**Merged (wave 2):** include/tbl6main2.h was merged into include/tbl6main.h and deleted. The field and slot renames are listed in tbl6main1.md, "Wave 2".

Files: src/tbl6main/part2.cpp, include/tbl6main2.h (does NOT include tbl6main.h; own copies of shared types).

## Status (final verify: 82 match, 0 equiv, 8 wip)
Done: every function 0x10007060..0x1000a9f0 plus 0x1000aec0 and 0x1000b330, including the callbacks
Ghidra missed.
wip: 0x100070c0 (0.96), 0x100072d0 (0.99, esi/edi swapped), 0x10007620 / 0x10007a80 / 0x10007cd0 /
0x100080b0 (~0.97, see unsolved pattern), 0x100093f0 (0.99, register order of the slot index load),
0x1000a4d0 (0.67: orig does `xor eax,eax; cmp ecx,eax` and then stores eax as the 0. I tried a
local zero, reordering and early return; none of them produce it).

Not attempted: 0x1000b220 (gap, 272 bytes), 0x1000b370 (gap, 352 bytes), then 0x1000b4d0..0x1000dbfc
(see disasm gaps list: 0x1000bd70, 0x1000c179, 0x1000c574, 0x1000c7d0, 0x1000cbaa, 0x1000ce45, 0x1000d250,
0x1000da48 are code that Ghidra missed or jump tables, so check each one). FUN_1000baa0(int id) is called by aec0.

## Coordinator request: g_ts / tbl6main.h (NOT done, needs tbl6main1)
I already use ONE struct for 0x10018320..0x100187c0 (`TableState2 g_tbl`, size 0x4a0, in
include/tbl6main2.h, generated). Switching to g_ts is blocked because tbl6main.h's TableState has
padding where most of my fields live, and I can't edit that header. Also its TblApi/PBBall names differ
(e.g. my GetBall(+0x04) = their GetBallN, my StartTimer = CreateTimer, Rand(+0x94) = GetState,
f13c = PlaySound13c, f164 = Blink, display v.. = GameObj). The final merge would be: tbl6main1 adds the
fields below to TableState, then part2.cpp gets a mechanical rename. The fields (address, type, name, [n], note):

```
10018320	unsigned int	flags		table mode flags
10018324	unsigned int	flags2		second flags word
1001832c	char	v1832c		
10018338	int*	v18338		
1001837c	int	v1837c		
10018380	int	v18380		ramp2 level
10018384	int	v18384		ramp3 level
10018388	char	v18388		
10018389	char	v18389		
1001838c	int	v1838c		loaded ramp2 level
10018390	int	v18390		loaded ramp3 level
10018394	int	v18394		
10018398	int	v18398		
1001839c	int	v1839c		ramp2 sound
100183a0	int	v183a0		ramp3 sound
100183a4	int	v183a4		sound (Ramp4M.tba)
100183a8	int	v183a8		
100183ac	int	v183ac	[4]	
100183bc	PBBall*	v183bc	[4]	locked balls
100183d0	double	v183d0		
1001849c	int	v1849c		
100184a0	int	v184a0		
100184a4	int	v184a4		
100184a8	int	v184a8		
100184ac	int	v184ac		timer
100184b0	float	v184b0		
100184bc	int	v184bc		
100184c0	int	v184c0		sound (HideSeek.tba)
100184c4	int	v184c4		current hide spot (1..7)
100184c8	int	v184c8		
100184cc	int	v184cc		
100184d0	int	v184d0		timer
100184d4	int	v184d4		timer
100184d8	int	v184d8		
100184dc	char	v184dc		
100184e0	Box	v184e0		current hide box
100184f8	int	v184f8		
100184fc	int	v184fc		
10018500	int	v18500		timer
10018504	int	v18504		
10018508	int	v18508		
1001850c	char	v1850c	[59]	
10018548	int	v18548		
1001854c	int	v1854c		
10018558	int	v18558	[10]	
100186b0	int	v186b0		timer
100186b4	int	v186b4		
100186bc	int	v186bc		
100186c0	int	v186c0		
100186d0	int	v186d0		last target id
100186d4	int	v186d4		target value
100186d8	int	v186d8		timer
100186dc	int	v186dc		
100186e0	int	v186e0		
100186e4	int	v186e4		multiplier
100186e8	int	v186e8		last target idx
100186ec	int	v186ec		sound handle (TZ2Amb.tba)
100186f0	int	v186f0		playing sound
100186f4	int	v186f4		timer
100186f8	int	v186f8		score
100186fc	int	v186fc		
10018738	int	v18738		
1001873c	int	v1873c		
10018740	int	v18740		
10018744	int	v18744		
1001874c	int	v1874c		
10018750	int	v18750		
10018754	int	v18754		
1001875c	int	v1875c		
10018760	int	v18760		
```

## Key findings
- Flag tests are an inline `(flags >> bit) & 1` (shr/test al,1), not `flags & mask` (test byte) and
  not bitfields: `inline bool TestFlag(int bit) { return (g_tbl.flags >> bit) & 1; }`. Set/clear are
  `flags |= 1 << bit` / `flags &= ~(1 << bit)`. Same for the second word at 0x10018324.
- All globals 0x10018320..0x100187c0 must be ONE struct object (TableState2 g_tbl in my header,
  same idea as tbl6main1's TableState g_ts). With separate globals MSVC reorders loads/stores across
  different arrays (FUN_10009600 only matched once both arrays were members of one struct).
- TblApi (0x100187c0) entries are __fastcall; float args never go in ecx/edx, so e.g.
  SetVelocity(ball, x, y, z) is ecx=ball + 3 pushes. StartTimer at +0xa4 is (float secs, cb).
- Clamp is an inline `float Clamp(float v, float lo, float hi)` (ternary). Passing its result
  directly as an argument vs assigning to a local gives different (both observed) code.
- `(float)sqrt(x)` needed to get fmul dword with float constants.
- `for (int i = 0; tbl[i] != 0; i++)` (index loop) matches the 0-terminated id-list loops; the
  pointer-walk form does not (callee-saved push placement differs).
- switch with `default:` sharing a case body: write case 0 and default as separate identical
  blocks (FUN_10009310) so the jump table keeps entry 0.
- Ghidra missed several functions referenced only by address (callbacks); found by scanning gaps:
  0x10007a10, 0x100087d0, 0x100088a0, 0x10008eb0, 0x10008f00, ... (see gaps below).

## Unsolved pattern (5 functions ~0.97)
FUN_100070c0/10007620/10007a80/100080b0: orig tail-merges `call [edx+0x7c]` of
`if (f()) { v78(-1); v7c(0); } else { timer; v78(t); v7c(1); }` — in the else branch orig loads the
arg into eax and vtable into edx; ours swaps them so no merge. Tried int/bool temps, gotos, inline
helpers, reordering. FUN_10007cd0: orig loads param idx into esi before the flag test.

## Wave 10 (tables, round 6)
Matched: 0x10006410 (block-scoped `char buf[32]` per Fn110 path, see BRIEF wave 10). Tried this wave without a match:
- v78/v7c family: SetTimer prototype variants (int/void*/extern "C"/__stdcall), a separate extern for the timer,
  casts/volatile/pointer reads of timer6b0, inline wrappers (SetTimer, v78, whole if/else +/- v80), 60 join/threaded
  combinations (bool/int/char/uchar x if/else, if/if, ?:, direct). See BRIEF wave 10 for the threaded-form finding.
- 0x1000d370: block layout. Ours places the want==id arm before the shared tail, the original after it and after the
  wrong arm, with the n != 1 else chain at the very end. Tried score-phi forms (it hoists the constants into esi), `?:` in
  the v54 argument (neg/sbb), goto layouts (the compiler re-lays them out), inline tails/hit helpers, #pragma optimize
  s/t/y/g/p/a/w. No change.
- 0x1000c8f0: the strength-reduction base follows the per-array reference counts (probe in BRIEF). The else-branch store
  of case 7..11 still cross-jumps (constant store, `= fr = 0`, inverted if, break forms).
- 0x1000cbe0: `int&`, `int* const`, char*/byte-offset spellings and a function-scope frame pointer all fold back into
  `[esi*4+X]`.
- 0x1000b6c0 / TBL6A 0x10002240 IV increment order: decl permutations, `1 + j`/`100 + j`, `++j`, unsigned, `n - 1 < 10`
  loops, a ScrRect* temp, and the permuter (150 s each). No change.
- CheckAward: bool/unsigned char/signed char r, chained inits, early `return r`/`return false` in default. Only char/uchar
  keep r in bl, and they need the setne.
- 0x10007cd0 idx preload: unsigned idx, a pointer computed before the test, a bool flag local.

## Wave 16 (tables)
No change (7cd0 0.964, c8f0 0.929, cbe0 0.982).
- 0x1000c8f0: permuter found `g_ts.v18438[i] = fr; fr = 0;` in the case 7..11 else-arm: 0.936 (170 -> 102 differing
  insns), the else-arm keeps its own store as in the original; NOT applied because it stores the old fr (the original
  stores 0). Lead: a faithful else-arm whose last statement is not the v18438 store (so it is not cross-jumped).
  End-store permutations (6) x 3 else spellings: 0.912-0.929.
- 0x10007cd0: idx dead uses on the else path / after the if, a copy reassigned inside, a folded `|| idx < 0 && 0`, the
  body as a static inline helper (test outside or inside): all 0.964. Permuter 60 s: no gain.
- 0x1000c8f0 follow-up: a re-read after the else-arm store (`st = g_ts.v18408[i];` or `dg = g_ts.v18418[i];`) also gives
  0.936 and the un-merged else store, but emits an extra load (and relies on SetDigit not touching g_ts): not applied.
  Base IV stays v18428 in every variant this wave.

## Wave 18 (tables)
No change (7cd0 0.964, c8f0 0.929, cbe0 0.982). c8f0 permuter best (0.936) ablated: the gain is only the unfaithful
else-arm `v18438 = fr; fr = 0;`. cbe0: `st < 0 || !frame` (0.979, same extra test), frame[-12] reads (0.962), frame at
function scope (0.955), tail duplicated into both time-check arms (0.89).
