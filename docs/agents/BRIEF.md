# Brief for decomp agents (read fully before starting)

Project: matching decompilation of 3D Ultra Pinball: Thrillride (PC, 2000), the user's own copy, at
/home/sdvaughan/side_projects/decomp/thrillride. Read CLAUDE.md there first. Goal: hand-written C++ that
MSVC 6.0 compiles to byte-identical code for each function in your work package.

Rules
- Work only on the files listed as yours. Never edit another package's src/ or include/ files. Never edit
  tools/, config/, orig/ (if a tool is broken, describe it in your notes and work around it).
- Keep everything local. Do not publish, upload or paste source or pseudocode anywhere; no web access needed.
- Use .venv/bin/python with -I is not required for project tools; run them from the project root.

Tools
- Pseudocode to start from: build/ghidra_c/<Binary>/<addr>.c (Binary = Pinball, Tbl6Main, Tbl6A, Tbl6B).
  Function list with sizes/strings: config/functions/<Binary>.csv.
- Original disassembly: .venv/bin/python tools/diff.py --orig <MODULE> 0xADDR [nbytes]
- Compile + side-by-side diff: .venv/bin/python tools/diff.py src/<yourfile>.cpp 0xADDR
- Score every registered function in a file: .venv/bin/python tools/verify.py src/<yourfile>.cpp
  Statuses: match (byte-identical, relocations masked) / equiv (same instruction sequence) / wip.
- Compiler: MSVC 6.0 SP6 (cl 12.00.8804) under wibo; default flags /nologo /c /O2 /GX /W3 /MT.
  The original used 12.00.8447 (an earlier SP); almost all codegen should be identical. Flags per file
  can only be changed in config/flags.json (not yours) — if you find a file needs different flags (e.g.
  /O1, /Ox, no /GX), write it in your notes and try them by running CL directly in a scratch copy.

Addresses live in config/symbols.csv, never in the source (no `// FUNCTION:`, `// 0xADDR`, `// DECOMP:`
comments: since Dec 2026 the source must read like the developers' own). Register a function you wrote
(MODULE PINBALL, TBL6MAIN, TBL6A or TBL6B, defaulting from the folder; Toolbox lives in Pinball.exe):
    .venv/bin/python tools/sym.py add src/pinball/pb3d.cpp PBTable::Load 0x00401000
It compiles the file and stores the decorated symbol (verify.py scores exactly that symbol). Template
members, compiler-generated functions (??_G deleting dtors, $E initializers) or overloads: pass
`--symbol <decorated>` (+ `--generated` when there is no definition of its own). After renaming or
changing a signature: `tools/sym.py rename <file> 0xADDR NewName` or `tools/sym.py resync <file> --write`.
Globals: `tools/sym.py add <file> g_name 0xADDR --kind global`. Notes on why code has a shape
(stand-ins, dead edges, matching tricks) go in config/notes/<file>.md (symbols.add_note), not comments.
Per-folder compiler flags live in config/flags.json (Toolbox: no /GX).
Keep functions in each .cpp in original address order (tools/sym.py check). Register even non-matching
attempts (they count as in progress); leave a function out entirely only if you have not attempted it.
Older notes below mention `// DECOMP:` / `// SYMBOL:` lines: those now live in config/notes and symbols.csv.

Known idioms (from the first match)
- Pointer-to-member calls through a global table: declare the class `class __single_inheritance X;`
  before the PMF typedef or MSVC emits the 16-byte general representation. See include/tblapi.h.
- extern "C" exports appear undecorated (Collide_*, InitTable).
- Floats show up as 32-bit immediates (0x45a8c000 = 5400.0f); decode them, don't hardcode ints.
- Functions are padded to 16 bytes with nop (0x90) or int3 (0xcc); ignore the padding.
- Recovered original filenames: D:\PB\GAME\Source\pb*.cpp; Supt\Crypt.cpp, Supt\ResOpen.cpp. Error
  strings often name the class/method (e.g. "TBArray::SetSize - ...") — use those names.

Strategy
- Go roughly in address order, but skip a function after ~3 serious attempts and come back later.
  Small leaf functions first if a file is big. Reconstruct structs/classes in your headers as you learn
  field offsets; consistency of types across functions is what makes later functions match.
- Getting to match: compare instruction order, register choice, and stack layout. Common levers: local
  variable declaration order, signed vs unsigned, int vs char/short types, if/else order, early returns,
  for vs while, pre/post increment, temporaries, inline helpers, const, passing by reference.
- Budget: work until you have attempted about 40-60 functions or your context is getting large,
  whichever first. Quality over quantity: a wrong struct layout hurts every later function.

Before you finish
- Run tools/verify.py on all your files so build/verify/ reflects your final state.
- Write docs/agents/<package>.md: what matched, what's left (addresses), struct/class layouts you
  inferred, flags/idioms you discovered, and anything other packages should know (shared types).
- Final reply: counts (match/equiv/wip attempted), the 3-5 most useful lessons, and blockers. Keep it short.

Coordinator decisions (wave 1)
- Flags follow the address range, not the class prefix: TB* classes inside 0x401000-0x4310c0 (e.g.
  TBBuffer at ~0x418190 in the pbdraw range) were built with /GX and live in src/pinball/ with default
  flags. Only the Toolbox library proper (0x431200-0x4592a0, src/toolbox*/) is built without /GX.
- Pinball.exe free functions are __fastcall (as if /Gr); write the convention explicitly.
- A few diffs look like SP6-vs-original compiler differences (sub;jns vs sub;test;jge, byte narrowing).
  After ~3 attempts, leave those as equiv/wip with a note "suspected compiler version"; don't sink time.
- 0x42e390 is PBAssert(cond, fatal, file, line, msg) (pbsys.h); pbcore.h's TBError(fatal, ...) for the
  same address is to be reconciled to PBAssert in wave 2.
- Empty/identical tiny functions are linker-folded (e.g. 0x402040, 0x424ef0): declare one stub per
  call shape; annotate the folded address once.

Wave 2 notes
- You continue a wave-1 package: read its docs/agents/<pkg>.md first; it lists what matched, what's left,
  layouts and idioms. Keep everything that already matches matching (re-run verify.py before you finish).
- Ghidra misses functions reached only via vtables/callbacks: scan gaps between known functions for
  16-byte-aligned code. Pseudocode for such addresses: copy ghidra/ to a scratch dir, delete *.lock*,
  run DecompileFunctions.java there (see tools/ghidra_decompile.sh); never open ghidra/ itself.
- Use your own scratch subfolder (scratchpad/<pkg>/) — other agents share the scratchpad.
- Append to your package's notes file (keep the wave-1 content; add a "Wave 2" section).

Wave 3 carry-overs (from wave 2 reports)
- include/toolbox/tbbitmap.h bitmap-reader names are wrong: correct mapping in docs/agents/toolbox2.md (Wave 2).
- toolbox2's tbiui.h TBIButton should be replaced by include/toolbox/tbbutton.h (member renames needed).
- 0x4580e0 (named TBMakeDir) is probably a delete-file helper.
- Unsolved idiom: original `shr reg,2; test al,1` where MSVC emits `test byte` — suspected compiler version.
- 0x404fb0 was compiled unoptimised: use #pragma optimize("", off) around it.
- pbint: 0x411f80 VaultProc starts pbintvault.cpp; 0x4094c0 GenericInterface is (text,btn1,btn2,btn3,font,format);
  0x40a280-0x40a2fd is 0x409d20's switch table; unattempted 0x4094c0, 0x409d20, 0x410500, 0x40e490.
- PBText idiom: empty base with user-declared dtor; #pragma inline_depth(0) for out-of-line ctor sites.
- Scoreboard header merge (one owner, one pass): fold include/pinball/pbdrawB.h's full message classes, full
  ScoreBoardContainer (+0x64..+0x94 virtuals), TextBoard/TimerBoard into include/pinball/pbscore.h under
  one naming; reduce pbdrawB.h to an include; drop pbfx.h's duplicate ScoreBoard/List; replace pbdraw.h's
  PBScoreBoard and pbsys.h's PBLayerMgr with ScoreBoardContainer (0x489438); re-verify every includer.
- RTTI vtable dump script: scratchpad/pbdrawB/vtmap.py (move into tools/ if useful for all).
- Overloaded virtuals are laid out in reverse declaration order (MSVC).
- 0x42ebd0 = ??_GTBAvi@@UAEPAXI@Z closes pbutil.cpp; needs a virtual dtor in include/toolbox2/tbavi.h.
- 0x47bb68 = game-state object (64 random generators at +0x5c); 0x48974c = PBMap (debug overhead map).
- Unattempted large: 0x426e90 BonusCountDown (2307 B).

Wave 3 rules (optimise matched bytes per token)
- Your work list is a file in docs/agents/wave3/ (largest first). Work only those addresses.
- Do NOT start sub-agents or forks. Do everything yourself.
- Read only the parts of other notes files you need (grep for the class/address) — don't read them whole.
- Per function: at most 2-3 compile/diff iterations for a wip; if the remaining diff is register/scheduling
  residue or one of the suspected compiler-version patterns, mark it and move on.
- For new functions: write it once carefully from the pseudocode + disassembly, then iterate.
- Stop when your list is done or your context is getting large. Re-run verify.py on files you touched,
  append a short "Wave 3" section (matched / left, with reasons) to your package's notes, reply briefly.
- src/toolbox2/tbarray2.cpp 0x452460 is TBIStringListBox::Init (tblistbox.h), not TBArray<TBListString>::Clear: move the annotation.
- More suspected compiler-version patterns (wave 3, tbl6main): tail-merge keeps the FIRST duplicate in the
  original vs the LAST in ours (changes block order); original keeps small constants (3, 4) in a saved
  register where ours uses immediates.
- NEVER run git stash / checkout / reset / restore (or anything that rewrites the worktree): all agents
  share one worktree. For a baseline use `git show HEAD:path > scratchpad/<pkg>/file` copies.

Wave 4 idioms
- (game_b) Original reuses a dead *parameter* stack slot for a later local (e.g. int `step` stored into float
  `speed`'s arg slot), giving a smaller frame. If ours allocates a new local instead, the two live ranges
  overlap in our source: move the final assignment past the join (`else if (c) v = 64; else v = 128;`
  instead of `v = 64; if (!c) v = 128;`). Fixed 0x42cb90.
- (game_b) Caller does `test al,al` on an int-returning (mov eax,1 / xor eax,eax) function: the caller saw a
  bool/char prototype. `(char)F()` in the condition reproduces it without touching the definition.
- (game_b) "fst field; fstp local; mov reg,local; mov field2,reg" (float copied via integer regs) comes from
  writing all seg1 fields first, then `seg2.x = seg1.x` copies after them (CSE temp spilled), not from
  interleaved per-field copies.
- (game_b) Several statements writing globals in the wrong store order: reorder the source statements
  (`a = 0; b = 0; c &= ~0x10;`) — the scheduler keeps source order for independent stores.
- (game_b) tools/diff.py aligns line-by-line; a difflib view with relocations normalised is far easier to
  read: `tools/udiff.py src/x.cpp 0xADDR` (`CUT=<hexaddr>` trims tables).
- (game_c) Two near-identical branches that end in the same call usually come from one `||` condition: the
  original `if (a != 4) X(); else if (i == 1 && t < f()) X();` matched as `if (a != 4 || (i == 1 && (t = ..., f() > t))) X();`
  (the comma expression puts the load before the call, and writing `f() > t` gives `cmp eax, t`).
- (game_c) In a __fastcall call where a float goes on the stack and an int field goes in edx, MSVC evaluates in
  parameter order. If the original loads the edx value before the `fild`, try swapping the parameter order
  (`f(ScoreBoardContainer*, float, int)` rather than `(…, int, float)`). SBC_StartTimer 0x41cff0 now has that order.
- (game_c) Stack slot order for small locals follows their scope: putting a trailing `int end = 0; …` block
  in its own `{}` moved it to the slot the original used (PBLoadGame 0x425fc0, wip → equiv). Declaration order on its own did nothing.
- (tables) Struct copy into `call() + off`: `T* p = (Outer*)call(); p->member = g;` (typed pointer local, member
  access) gives `lea edi,[eax+off]`. `*(T*)(call() + off) = g`, a `T*` local, or memcpy give `add`/`mov edi,eax`
  instead (TBL6MAIN 0x10002370 flipped to match).
- (tables) Strength reduction over parallel arrays of one global struct: MSVC bases the pointer IV on the most-used
  array in the loop, and a read-modify-write (`a[i]++`) weighs more than plain loads. To move the base to another
  array, cache the other arrays' loads in locals (`int fr = a[i];`) so they are referenced fewer times (0x1000c8f0 loop 1).
- (tables) tools/permute.py's .best.cpp can be semantically wrong (it reorders dependent stores). Use it only for hints.
- (toolbox) MSVC6 /O2 inlining is budget-driven per caller: callees are inlined until a budget runs out, and
  the budget grows with the caller's own (pre-inline) size, so the same inline (TBArray::Decrement inside
  SetSize) is open-coded in one function and called in another. `#pragma auto_inline`/`inline_depth(1..3)` and
  moving the definition out of class did not change it. What works: change the IL size of the callee
  (a nested `if (!assert) { if (count > 0) {...} }` Decrement is "bigger" than the `&&` form, so it stops
  being inlined) or move a block of the caller into a `static inline` helper (smaller caller, more budget
  used: Insert 0x43c660 stopped inlining Decrement once its delete-selection block became a helper).
  To test the theory, add dummy `TBMin(x, x);` statements: more of them make more callees inline.
- (toolbox) `bool ok = false; ... ok = true; } if (!ok) Reset(); return ok;` inside an
  `if (!assert1 && !assert2 && !assert3) { ... } return false;` gives the "ok in a stack byte, reloaded at
  return" pattern (TBArray::Resize 0x43df10 matched).
- (toolbox) A direct (non-virtual) call to a virtual method of a local object is `f.Read(...)` (devirtualised);
  the inline wrapper `f.Get(...)` keeps the call virtual. Both can appear in one function (TBFont::Load).
- (toolbox) Strength-reduced pointer over a struct array starts at the field the loop touches most/first;
  indexing `font->m_glyphs[i].x` directly instead of a `TBGlyph* g` local moved the base from +6 to +4.
- (toolbox2) The "unsolved" `shr reg,2; test dl,1` flag test is `(char)(flags >> 2) & 1` (a char cast of
  the shifted value). Used as a ternary operand twice, it gives `shr eax,2; and al,1; ... test al,al`
  (TBIScrollBar::UpdateBuddy 0x4517e0 matched, HitPart 0x451220 -> equiv).
- (toolbox2) MSVC6 frame layout ignores declaration order of locals, but scope matters: giving a reused
  read temp (`unsigned short v` read twice, then `w`/`h` later) its own `{}` block per use lets it share a
  slot with later temps and freed a register (ReadFormat2 0x44e7f0: 0.904 -> 0.990).
- (toolbox2) A struct with a trailing `bytes[1]` is 4 bytes bigger than the file header it describes; a
  local of it pads the frame. Declare an exact-size header struct for stack copies (TBWaveFileHeader).
- (toolbox2) `if (c) f->Seek(a, 1); else f->Seek(b, 1);` (two calls, tail-merged by the compiler) gives
  the original's push-in-each-arm; `f->Seek(c ? a : b, 1)` computes first and pushes once.
- (toolbox2) `for (int k = n; k; k--)` gives `test; je` + `dec; jne` with the counter in memory;
  `while (k--)` gives the `mov ecx,eax; dec eax; test ecx,ecx` form.
- (toolbox2) Clamp chains: the original's `cmp -0x7f; jg` / `cmp 0x7f; jl` order is
  `if (x <= -127) lo; else if (x >= 127) hi; else formula;` (formula last).
- (toolbox2) Store order inside a run of member stores follows source order of the *loads*: if the
  original loads w->x before storing an unrelated field, move that assignment up (Play 0x44c950).
- (game_a) A local rect built from a buffer's own w/h and passed to Update (`TBRect r(0,0,b->w,b->h);
  b->Update(&r);`) schedules differently from the inlined member `b->UpdateAll()` (0x408f80 inlined):
  the original stores the zero x/y first, then loads w/h. Use an inline member (PBInit_LoadTable 0x428020).
- (game_a) Dot products: the x87 term order depends on how the operand is spelled. Writing
  `a.x * g_curBall->m_hitNormal.x + ...` gives z,y,x; going through a local `Vec3& n = g_curBall->m_hitNormal`
  gives x,z,y. Try both when only the fld/fmul order differs (GridCheck 0x407740 wants the first,
  GridCheckBall 0x4071b0 the second).
- (game_a) A temporary for a halved width used across a call (`int w = (TextWidth()+1)/2; SetColor();
  int x = cx - w;`) rather than `x = cx - (w+1)/2` before the call fixed the stack frame size and the
  register allocation of CreditsScroll 0x408600 (wip 0.94 -> equiv).

## Rule: never change behaviour for score
The source must do what the original does. Do not add/remove calls, reorder dependent side effects or
alter control flow to push a wip/equiv score up (equiv does not count as a match anyway). If only a
behaviour-changing variant matches, leave the faithful version and note it. The decomp is also the base
of a port, so a non-faithful "near match" is worse than a faithful wip. Permuter .best.cpp files can be
non-faithful; treat them as hints only (the permuter itself writes back only exact byte matches).

## Wave 5 idioms
- (menus_b) Parameterless free functions in Pinball.exe are __fastcall too (`void __fastcall NewGame()`). The callee code differs: as a fastcall caller, MSVC hoists the ecx/edx argument loads of its own fastcall calls above the stack pushes ("mov edx,str; push..; push; mov ecx,id; call"). If the original loads ecx/edx before the pushes and the function is a `void f()`/`int f()`, add __fastcall: NewGame 0x40e750, UpdateKeyPrefs 0x40edf0, IntroAnim1 0x4118d0 matched outright, HighScoreScreen 0.68 -> 0.997.
- (menus_a) A main loop the original does NOT rotate (test at the top, `jmp top` at the bottom, registers re-loaded before the jmp) is `while (1) { if (!a() || b || c) break; ... }`. `while (a() && !b && !c)` and even `for (;;) { if (...) break; }` get rotated/partially rotated by MSVC6; `while (1)`/`while (true)` does not. HintScreen 0x40c950: 0.766 -> match.
- (menus_a) Switch cases with identical tails (e.g. 4 "Extra Ball at #n" cases): write each case out in full. The original's tail-merge keeps the FIRST copy and the later cases `jmp` into it (and a shared cdq/int64 conversion lands in the merged tail); a hand-written `goto` label instead moves the block and changes register allocation. SetPrefsItemText 0x410640: 0.34 -> match (with `(bool)(x == 16) + k` for sete/and 0xff and `x >= 15 ? 5 : 1` for setl/dec/and 4/inc).
- (menus_a) A load placed after a call but before the compare of its result (`call f; or edi,-1; cmp eax,esi`) is a local initialised between them: `T* r = f(&a, &b); int hit = -1; if (r == buf)`.
- (menus_a) Unsolved: `delete g_global` of an inline-dtor class compiles to `mov eax,[g]; mov esi,eax; cmp eax,0; mov [eax],vtbl` in some originals (PrefsScreen, Credits, MainMenu) but `mov esi,[g]` in others (NewGame); local-copy / if-guard / explicit dtor call did not reproduce it.
- (physics) Original loops whose back edge jumps to the top test (no duplicated condition at the bottom) are not `while`/`for(;;)`/goto loops (MSVC rotates those) but a do-while whose condition the compiler threads: `do { p = strstr(s, x); if (p) *p = '.'; } while (p);` (PBFixDecimalPoint 0x42e6a0 matched), or with a flag: `bool more; do { more = !(exit cond); if (more) { ...; if (x) goto done; advance; } } while (more);` (FollowWire 0x407fc0 0.66 -> 0.82, PBCheckCD 0.82 -> 0.89). Hoisted loop invariants (e.g. `mov edi,[Sleep]` before the first call) are a hint.
- (physics) A parameter modified in place (`x -= r.w / 2`) and a fresh local (`int sx = x - r.w / 2`) allocate registers differently; the new local freed a register and removed a stack spill (PBSparkle_Start 0x4159a0 matched).
- (physics) A destructible local (rect) whose SEH state byte is reset before a following call lives in its own `{}` block ending before that call (PBFadePalette 0x42dcc0 matched, with per-iteration `PALETTEENTRY* e = &pal[first+i]` pointers so both IVs start at the peBlue field).
- (physics) An `unsigned char` returning clamp `v > 255 ? 255 : v` compiled `or al,0xff`/`mov al,cl`; the original's `mov eax,0xff`/`and ecx,0xff` is an `unsigned int` return with a ternary `v > 255 ? 255 : (unsigned char)v` (if/return form did not work). PBLerpByte 0x42de40.
- (physics) `int neg = 0;` hoisted to the very top (`xor esi,esi` before the first FP op) means the original declared/initialised it at function start; `Dot(a, vel)` vs inline `d.x*vel.x+...` decides whether `vel` is copied to the stack (EdgeHit 0x403bb0 0.49 -> 0.66).
- (menus_b) A compound position test whose else-branch the original lays out *between* the two compares (`cmp x; jne RESET; cmp y; je TIMER; RESET:`) came from an inline bool helper: `else if (!SamePos(pos, g_mouse)) reset; else if (...)`. Spelling it inline (`pos.x != m.x || ...`) gives the plain layout (NewGame 0x40e750).
- (menus_b) Switch cases ending in the same `EndDialog(h, 0); break;` that the original shares with a later case (one block, ours two): `goto` the later case's label. In case 2, `if (!a && !b) X(-1); else if (b) X(0); else X(1);` gave the original's 3 blocks instead of 4 (GenericProc 0x409d20 0.795 -> 0.809, only one register left).
- (menus_b) Screen loops: `while (!g_result && TBEndDialog(-0x22, 1)) {...}` (condition at the top, no rotated copy at the bottom), not `do { if (!TBEndDialog()) break; ... } while (!g_result)` (VaultScreen 0x412070).
- (menus_b) Open questions: the original saves esi/ebp late around `delete g_reg` and around mid-function regions (ResetSettings, SaveSettings, IntroAnim2), and `delete g_ifc` loads into eax and then copies to esi. No flag (/O1 does shrink-wrap but breaks the rest), compiler (8168/8447 give the same output) or source form tried so far reproduces either.
- (toolbox2) `#pragma inline_depth(n)` takes effect at the END of the translation unit (MSVC compiles the functions after parsing the whole file): a pragma pair around one function changes nothing, `#pragma inline_depth(1)` at the end of tblistbox.cpp changed every function (TBIListBox ctor 0x453f90 matched, Reset/dtor broke). Not usable per function; budget idioms are the only per-function lever.
- (toolbox2) A failure block the original places inline after the last test (`jne ok; <fail>; ok:`) instead of at the end: `p = 0; if (h) p = Lock(h); if (!p) { fail }` rather than `if (!h || !(p = Lock(h))) { fail }`. An earlier failure that skips part of the cleanup jumps into the block: `if (!Open()) goto fail; ... if (!p) { Close(); fail: return -1; }` (TBClipboard::Open/Close 0x456a70/0x456c20 matched).
- (toolbox2) An empty user-written `virtual ~X() {}` makes MSVC store X's vptrs at the top of the dtor; if the original's ??_G has no such stores, X has an implicit dtor: drop the declaration (??_GTBIListBox 0x455a00 and ~TBIStringListBox 0x452250 matched).
- (toolbox2) `mov eax,1 / xor eax,eax` then a byte store (no setne) is the condition written inline as `(a == 0 && (f & 0x10)) ? 1 : 0`; a bool inline `IsEmpty()` gives setne (SetBuddy 0x451d70 matched; `(unsigned char)(... ? 1 : 0)` for the `and eax,0xff` form in SetRange).
- (toolbox2) A result kept in a callee-saved register and returned with `mov eax,ebp` is a variable assigned in the branches with one `return r` at the end, not early returns (ThumbOffset 0x451e40). A max written `if (a > i) last = a; else last = i;` kept `i` in a register where `last = a; if (last <= i) last = i;` did not (GetItemRect 0x4550b0).
- (toolbox2) The "unsolved" non-rotated loop of the old notes is the menus_a idiom: `while (1) { if (!len) break; ...; if (!*s) break; }` matched GetTextWidth 0x4561a0 and FindPrefix/FindExact 0x454f60/0x454fe0 (which also wanted `int i = start; ...; start = i; i++;` to keep start in a register).
- (tables) Case-value propagation: `switch (i)` lets MSVC fold `arr[4 + i]` to an absolute address in each case. If the original keeps `[esi+arr+4]` inside the cases, switch on the expression instead (`switch (ball->id6c - 4)` with `int i = ball->id6c - 4` used in the bodies). Collide_Rollovr 0x10004f30 matched.
- (tables) `return r;` from an early exit (r still false) gets constant-folded into its own `xor al,al; ret` epilogue. If the original jumps to one shared `mov al,bl` at the end, use `goto done; ... done: return r;` (CheckAward 0x10002c50 0.874 -> 0.910, 0x10004ac0 0.748 -> 0.912).
- (tables) `return !x;` gives `xor eax,eax; test; sete al`; `if (x) return false; return true;` (or `bool r = !x; return r;`) gives the bare `test; sete al` (0x1000ba70 matched).
- (tables) setcc ternaries: `c ? A : B` compiles to setcc(c); dec; and (B-A); add A. If ours has the inverted setcc and swapped constants, write the inverted condition with the arms swapped (`ec <= 0 ? 2 : 5` instead of `ec > 0 ? 5 : 2`). 0x1000c1a0 0.749 -> 0.815.
- (tables) A strength-reduced pointer loop that the original compares with signed `jl` comes from an int-index loop whose body only uses a pointer to the element: `for (int i = 0; i < 3; i++) { int* p = &arr[i]; ... }` (a pointer loop gives `jb`). 0x1000d250 matched.
- (tables) A "ret not shared" wip can be a real bug: 0x1000bd70's early paths jumped to a tail call we had put inside one branch. Check where every jump of the original lands before calling it scheduling residue.
- (tables) The menus_a `while (1)` idiom also fixed loop-head duplication (a goto/`for (;;)` loop whose head is a small call+test got cloned into one back edge): Car::Update TBL6A 0x10001b60 matched.
- (draw) Six values computed eagerly before a run of calls, plus a `sub esp,N` frame the code never uses: the original kept them in local arrays (`int a[3], b[3];`) that MSVC promoted to registers but still reserved stack for. Scalar locals get rematerialised next to each call instead (GlowEffect::SetColors 0x422dd0 0.52 -> match).
- (draw) `lea reg,[this+off]` followed by indexed stores `[reg],[reg+4],..` of one value is a small constant loop MSVC unrolled (`for (i = 0; i < 4; i++) q.v[i] = -1;`); an inline `Set(a,b,c,d)` gives direct `[ecx+off]` stores (ClearPending 0x41e980 matched).
- (draw) Rect union code that reloads fields after each store (no CSE across stores) came from pointer locals: `TBRect* d = &g_drawRect; TBRect* p = &ball->prevRect; if (p->w + p->x > d->w + d->x) d->w = ...` (PBDraw_ClipToBall 0x416450 matched; SnackAnimation::Update 0.98 -> 0.99).
- (draw) A pixel-count loop the original re-tests against `img->h` each row and recomputes `bits + ystep*y + xstep*x` is the plain index expression; a hand strength-reduced `char* p = bits + ystep*y; p += xstep` lets MSVC turn the loop into a down-counter (PBDraw_LoadBallAnti/LoadBallMask 0x416a70/0x416c10 matched).
- (draw) `f(x, c ? &a : 0)` can compile to two full call sequences (one per arm, the 0 in a register); if/else with two calls gave one shared tail instead (TBBuffer::RemoveDirty 0x41b1e0 matched). Also `return a - b < 0 ? b - a : a - b;` written out (not via a `d` temp) for an abs (SetColorRange 0x422d40).
- (draw) `if (g) f(g->x(), g)` reading a global twice matched where a `T* a = g` local did not (PBDraw_Light 0x416960). `ret 8` on a 1-arg method with no callers: add the unused second parameter (SetPendingText 0x41e800).
- (draw) Unsolved: `switch (mode) { case 1: ... }` gives `dec eax; jne`, the original `mov eax,[esi+4]; cmp eax,1` (AnimationBoard/SnackAnimation::Update); `if (mode == 1)` gives `cmp [mem],1` and changes the register allocation of the rest. Also TBPalette's inline-dtor guard bit (_$E2 0x418120): an empty-ctor function static adds an atexit call, so that's not it.
- (toolbox) A load the original does *after* a run of member stores (ours hoists it above them) comes from an inline accessor: `m_text.GetCount()` (new in tbarray.h) instead of `m_text.m_count` fixed TBIEditButton::Reset 0x43a770 and SetText 0x43c070. Then move the `|=` RMW statement to where its store sits.
- (toolbox) memcpy register setup `mov ecx,n; lea esi,src; lea edi,dst` (ours sets edi first) = memcpy inside a small inline wrapper (args evaluated right to left): `CopyBytes(d, s, n)` in tbpalette.cpp (TBMakeLogPalette 0x439ba0).
- (toolbox) Field-swap loop over PALETTEENTRY[256] whose pointer starts at +2 (peBlue) is the indexed form `lp->palPalEntry[i].peRed ...`, not a `PALETTEENTRY* e` walk (SetColors 0x439b10, AddSystemColors-style inner loops too).
- (toolbox) An address-taken local (POINT pt) declared inside an `if` block lets MSVC keep a member pointer in a register across stores to it; declared at function scope, the original's reload-after-each-store appears (TBButtonMoveMouse 0x43f280).
- (toolbox) `w += GetSystemMetrics(..) * 2` accumulated into the variable, not `int fx = ...; ... w + fx * 2` later (TBWindowOnMinMax 0x435740). Several clamps want the clip operand first: `if (clip.x > c.x)`.
- (toolbox) TBFile reads: `f.Get(&v, n)` (virtual) for header fields and `f.Read(buf, n)` (direct) for the payload, one `unsigned int v` reused for all fields (lands in a dead param slot), and no explicit Close (the dtor does it): TBPalette::Load 0x439db0.
- (toolbox) Suspected compiler-version residue (do not chase): the original keeps `jcc exit; jmp top` at loop bottoms and shares one `ret` where ours inverts to `jne top` and duplicates the return (TBWinBuffer::Find 0x439820, TBPalette::operator== 0x43a070, TBDirty::Copy 0x441ea0, GetBitmap 0x433790, TBDirty::Add's early-return blocks).

## Wave 6 idioms
- (tables) A fastcall TblApi call whose edx is loaded from a local/param right before the call (orig `mov edx,[slot]; mov ecx,cb; push ..`, ours pushes first) can be a missing third register argument: `CreateTimerArg2(15.0f, Fn10009600, slot)` instead of `CreateTimerArg(15.0f, Fn10009600)` (behaviour fix, 0x100093f0 matched). Check edx before blaming scheduling.
- (tables) Original reloads an extern table entry after stores to g_ts (ours keeps it in a register / compares before storing): the table was read through a pointer local, `Span* s = &g_15928[g_ts.v183ec]; ... s->count` (pointer derefs may alias, direct global indexing does not). Fixing that freed registers, and the "small constant kept in esi" residue of 0x1000c1a0 disappeared with it (0.815 -> match, plus `g_ts.v183f0++ + start` operand order and source store order per case).
- (tables) `score = g_ts.v186d4 += 50000;` gives `mov edi,[g]; add edi,imm; mov [g],edi` and swapped the esi/edi assignment of the whole function; `score = g; score += k; g = score;` gives `lea` (0x100072d0 matched).
- (tables) An FP value the original computes before early-return tests (`fild; ...; je ret_with_fstp_st0`) while ours sinks it: put the test in a bool local first, `float t = ...; bool act = a && !b; if (!act) return;` (0x10005460 matched).
- (tables) Two nested early `return true`s the original sends to one shared epilogue (ours duplicates `mov al,1; ret` for one): fold them into one `if ((x == 1 && (a < lo1 || a > hi1)) || (x == 2 && (...))) return true;` (0x10006e80 matched).
- (tables) Cross-jump "original keeps the FIRST copy": a chain of `if (a) {..; return;} if (b) {..; return;} rest` gives ours-keeps-last; the same blocks as `if (a) {..} else if (b) {..} else {rest}` falling to one end matched (0x1000baa0, 597 B).
- (tables) Callee-saved register shrink-wrapped by ours (push esi in the middle of the function) but saved at entry in the original: the original duplicated the code using it into separate branches; writing `if (..) {} else if (c) { int lamp = ..; A; B } else { int lamp = ..; B }` instead of a shared tail after a nested if matched Collide_Dropa 0x10002940.
- (draw) Guard-bit atexit stub (`mov al,[guard]; test al,1; jne; or al,1; ... push dtor; call atexit`) for a global with a trivial inline dtor: make the object a static class member (`class PBPalGlobal { static TBPalette s_defaultPal; }; TBPalette PBPalGlobal::s_defaultPal(0, 0);`); the $E1/$E2/... stub order follows (pbpalglobal 0x4180f0..0x418120 matched).
- (draw) RGB555/565 packing where the original ORs the 0x200 high bit into the high byte (`or dh,2`/`or ah,2`) and ours folds it into the last OR: write the shifts as multiplies, `((((r & ~7) | 0x200) * 32) | (g & ~7)) * 4 | b >> 3` (GlowEffect::Draw 0x422c20 matched; PBArle_Shade, SetColor up).
- (draw) memcpy whose expansion starts `mov ecx,n` in the original but ours loads esi/edi first: wrap it in `static inline void CopyBytes(void* d, const void* s, unsigned n) { memcpy(d, s, n); }` (TBDDRealizePalette 0x41c160 matched).
- (draw) `setne; and eax,0xff; lea ..` for a blink offset: `(bool)(blink != 0) + n*2` (TimerBoard::Draw equiv).
- (draw) Two calls that differ in one arg, tail-merged in the original with the pushes duplicated: `if (c) { A(); B(dx + w); } else B(dx);` (TimerBoard::Draw).
- (draw) `while (1)` instead of `for (;;)` rotated an RLE decode loop differently and matched PBArle_DrawShade/ShadeMask; also `unsigned char d = *dst;` gives the original's byte temp.
- (draw) A cross-jump into `add esi,eax` in an RLE transparent run revealed the original also advances the shade pointer there (`dst += n; shade += n;`) - behaviour fix in PBArle_DrawShade 0x418440.
- (draw) List iterator copies: `m_cur = m_next = m_next->prev;` (Prev 0x41ee40) and `T& d = m_cur->data; m_next = m_cur->next; ...; return d;` (Next 0x41ee80) matched.
- (draw) Byte array filled in two branches and passed to one call: the original's per-branch scheduling (push 0x100 hoisted, only `push eax; call` merged) came from a separate block-scoped array per branch, `{ unsigned char q[4]; ...; FindNearest(q, 0, 0x100); }` (TBBuffer::SetColor 0x41acc0 matched).
- (draw) Order of `int skip = pitch - bpp*w;` vs `char* dst = pitch*y + bpp*x + pixels;` (operand order too) moved DrawRotated 0.550 -> 0.968; an addend order/statement order before a switch can reshuffle the whole register allocation.
- (draw) Ball-reflection blend: load both offsets into locals first (`int px = p[0], py = p[1];`), split the 555 blend into `unsigned short r,g,b` sums then `>>= 1` each, and put `p += 2` after the store (PBDraw_Reflect16 0x416f60 matched).
- (toolbox) Loop bottom `test; je exit; jmp top` (non-inverted exit test then back-jump): `if (b) { do { ... } while (b); }` (TBWinBuffer::Find 0x439820 matched).
- (toolbox) Loop with an exit test at the top AND a different one at the bottom: `while (1) { if (!d) return; ...; if (!s) break; }` (TBDirty::Copy 0x441ea0 matched); separate `g_err = 0; int fmt = 0; while (1) { if (g_err == 1) break; ... }` (GetBitmap 0x433790 matched).
- (toolbox) A `break` that falls to a restore-globals + return tail, where the original repeats that tail at the break site: write the restores + `return` there instead of `break` (TBHotspotDispatch 0x4383c0 matched).
- (toolbox) Temps the original keeps in a dead parameter's stack slot: declare each one in its own `{ DWORD v = ..; Call(&v); }` block (TBRegistry::Read 0x441850, TBIButton::Save 0x43ffb0 matched) instead of reusing the param.
- (toolbox) Keyboard-dispatch switch: case bodies in original code order (not case-value order), `bool vis = IsWindowVisible(w) != 0`, `if (h) g = h->m_group; else g = 0;` before the loop, non-rotated window loops as `while (1)` (TBButtonKey 0x43f360 0.185 -> match).
- (toolbox) cmp operand order follows source spelling: `h->w + h->x >= c.x` vs `h->x + h->w >= c.x` (TBButtonRedrawRect, TBButtonNearest up).
- (toolbox) COLORREF byte compares the original does as `cmp [mem], bh` / `cmp cl,[esp+k+2]` (value kept in a register/stack, bytes picked out): `e->peGreen == (BYTE)(c >> 8)` beats `((unsigned char*)&c)[1]` (AddSystemColors 0.677 -> 0.729).
- (toolbox) Loop with an entry test, a body that sets a constant flag, and `jne top` at the bottom (no duplicated test): `while (*p) { handled = 2; ...; if (..) break; }` with the constant store inside (LICM hoists it), not `if (!*p) break; handled = 2;` (TBIEditButton::OnKey 0x43d420 matched; also `m_topLine += ...; if (m_topLine > ..)` with no temp).
- (toolbox) `if (!s) s = "";` before a call vs the original's inline select: write `Call(s ? s : "")` (CreateParent 0x433a50, CreateChild 0x433d90 matched).
- (toolbox) Window rect args the original copies back into dead params after AdjustWindowRect: `x = rc.left; y = rc.top; w = rc.right - rc.left; h = rc.bottom - rc.top;` then pass x,y,w,h (CreateChild 0x433d90 0.89 -> match).
- (toolbox) Frame-size branches: write each branch in full (`frame = GetSystemMetrics(..); extraW = frame*2; if (x != C) x -= frame; ...`) with no goto, `int extraH;` left uninitialised and set in the else (CreateParent 0.435 -> 0.981).
- (toolbox) Reuse one variable for "origin then origin+delta" (`int x = buf->m_originX; dx -= x; ...; x += dx;`) instead of ox + a new x: it moves the register assignment (TBWindowScroll 0x435310 matched).
- (toolbox) Local initialised before a ctor'd local gives the original's `xor reg,reg` ahead of the ctor call: `HMODULE module = 0; TBBFile f;`; a named memset count `unsigned n = s - d; memset(d, 0, n); size -= n;` (TBText::Load 0x437100 matched).
- (toolbox) Counted string loop with `lea esi,[ecx-1]` computed lazily after the char test: `while (s[1] && len - 1) { ...; s++; len--; }` (not `int n = len - 1; ... n--` or `--len`) (TBFont::GetTextWidth 0x436120 matched).
- (toolbox) Two `call ebx/ebp` cached imports swapped (FindAtomA/GetPropA): split the nested call, `ATOM a = FindAtomA(".."); GetPropA(hwnd, (LPCSTR)a)`; and a wrong callee prototype shows as push/register diffs: TBInput::OnMessage 0x437af0 is __fastcall (TBStubDialogProc 0x435930 matched).
- (toolbox) Loop bottom `cmp; jne top; jmp exit` after a time check: `do { ... else { if (t < until) continue; break; } } while (msg.message != WM_QUIT);` (TBPollMessages 0.985 -> 0.991).
- (toolbox) A 1-bit glyph source pointer the original computes from `sx >> 5` and then masks in place: `src = .. + (sx >> 5) ..; sx &= 31;`, not a separate `shift` local; `(char)(c >> 15) & 1` on unsigned short gives `shr` rather than `sar` (DrawString 0.756 -> 0.928).
- (menus) Two locals swapped between ebx/ebp: register priority follows declaration order, store order follows initialisation order. To get both, declare in one order and initialise in the other: `int nframes; int frame = 0; nframes = 0;` (MainMenu 0x40d4f0 matched, with `int n = NumFrames(6) - 1;` + `f > n + 1` for the original's `mov edi,eax; dec edi` and `if (i != g_mainHover)` for `cmp esi,eax`).
- (menus) `lea eax,[eax+edx-0x427b]` with the IV starting at 0x427b means a 0-based loop over entries 1..4: `for (i = 0; i < 4; i++) { e = &cat[c][i + 1]; id 0x4277 + i ... }`, not `for (i = 1; i < 5; i++)` (DrawHighScores/DrawNetScores loop constants and `cmp 4` now match).
- (menus) An FP compare the original keeps at a join (`jmp cmp` from the computed path, `fld [slot]` from the other) where ours constant-folds the default path: one variable is both accumulator and result (`double speed = 0; do speed += 4M; ...; speed = mb / secs;`). DetectBitDepth 0x412550 0.87 -> 0.92.
- (menus) MSVC6 does shrink-wrap callee-saved pushes: a register first written in a non-entry block is pushed there (and popped early). The open "delete g_x" pattern (`mov eax,[g]; mov esi,eax; cmp eax,0; mov [eax],vtbl`, or `mov ecx,[g]; test; je; push esi; mov esi,ecx`) is the same thing: the original tests the pointer in a scratch reg and copies it into esi inside the block. Reproduced by none of: if-guard, local copy, reference, inline/static/template helper, `delete this` member, explicit dtor + operator delete, cast from void*, extra destructible member, any of the 7 toolchains in tools/compilers/toolchains (all give `mov esi,[g]` for the minimal case). Affects PrefsScreen, HighScore/NetScoreScreen, VaultScreen, Credits, PrefsAdvScreen, SaveSettings, ResetSettings.
- (menus) PrefsAdvScreen's delete gets EH state 4 where ours gives 3: one state number in the original was allocated with no visible code (not a TBRect/TBDtorBase local, not a dtor on PrefsBlock; a second TBRect member in TBInterface fixes this function but breaks HighScoreScreen's numbering).
- (toolbox2) A by-value struct arg (TBRGB on the stack) that the original copies *after* computing the register args (`imul.. add ecx; sub esp,0xc; copy; call`) means the struct is the leftmost parameter: MSVC evaluates right to left and copies a struct arg when it reaches it. `(TBRGB c, void* dst, int n, float a)` has the same __fastcall ABI as `(dst, n, c, a)` (struct never takes ecx/edx) but puts the copy last. DrawSpans 0x447180: two whole loops went from register-shifted to identical; also check pass-through "int arg" params against the callee (here a float alpha).
- (game_core) Per-axis range rejects `if (p.x < a.x && p.x < b.x) return false; if (p.x > a.x && p.x > b.x) return false;` repeated in several branches: the original wrote each as ONE `if ((p.x < a.x && p.x < b.x) || (p.x > a.x && p.x > b.x)) return false;` (the return-false epilogues then cross-jump into two shared copies). Also a value used twice (`m_offset = p - q; m_normal = (p - q) * k`) was a named `Vec3 off = p - q;` in the original. EdgeHit 0x403bb0 0.66 -> match (with `Vec3 dir; dir = a - b; Vec3 o1; Vec3 o2;` for the frame slots).
- (game_core) `a + b * k` whose y/z adds the original does as `fld a.y; fadd tmp.y` / `fld a.z; fadd st(1)` (temp kept in memory, ours folds `fadd [a]`): the scale was a named-local helper, `Scaled(v, k) { Vec3 r; r.x = v.x*k; ...; return r; }` (new in pbcore.h). RayPlane 0x406a30 matched, PBCollision::Resolve 0.66 -> 0.90 (with `PB_DOT(Unit(n), v)` where `Unit(v) { Vec3 r; r = ScaleTo(v, 1); return r; }` gives the original's full copy-out of each of the three ScaleTo temps, and `(float)(m_kick / sqrt(l))` for the load-before-fsqrt).
- (game_core) A struct-pointer lea the original computes once early and uses only for the field at offset 0 (`lea esi,[ebp+0x18]; ... mov [esi],ecx` but `[ebp+0x1c]` for the next field) plus a later struct copy from it: an inline member setter on that sub-struct, `f->m_pivotC.Set(x, y, r)` (NewFlipper 0x404830 0.92 -> 0.996). A float/float/float param triple whose stack slots the original never reuses is one by-value `Vec3 pos` param (same mangled-irrelevant layout; check the caller's declaration).
- (game_core) An object built by its ctor and then given a pointer member from a global: the original loads the global AFTER the ctor call (`call ctor; mov ecx,[g]; mov [esp+..],ecx`) -> construct with 0 and assign afterwards, `TBFontTextControl t(0, 7, 0); t.m_font = g_font;` (PBApi_ShowPaused 0x4258b0 matched).
- (game_core) Camera basis (SetPos/SetTarget/Zoom): `m_right = f.CrossM(m_44)` (member cross, this = a) and `Vec3 fw; fw = ScaleTo(..); m_fwd = fw; Vec3 r; r = ScaleTo(m_right, 1); m_right = r; m_up = Cross(r, m_fwd);` 0.90 -> 0.956; the remaining fmul operand order (b loaded first) is still open.

## Wave 7 idioms
- (menus_delete) SOLVED "delete g_x" (`mov eax,[g]; mov esi,eax; cmp eax,0; mov [eax],vtbl` or test-in-scratch then copy to esi): the global is file-`static` in the original. `static TBInterface* g_prefsIface;` makes MSVC keep the load and the inlined dtor's `this` apart (PrefsScreen 0x40fc60 matched). Globals that compile `mov esi,[g]` (NewGame, MainMenu) are non-static.
- (tables) "Residue" that is a bug: Fn1000a4d0's `xor eax,eax; cmp ecx,eax` (0 CSE'd into a register) came from the 0 being stored on BOTH paths: the `jne` lands on the second store, `if (a == 0) a = 3; b = 0;`. Before trying shapes on a short wip, check each jump target in `diff.py --orig`.
- (tables) A loop counter whose `xor reg,reg` is missing in the original (the register is already 0 from entry and also seeds another local's 0 store) is a function-scope `int i = 0;` with `for (; i < n; i++)` (0x10004ac0 0.912 -> 0.924).
- (tables) A bool result the original keeps in bl through a switch (ours threads the constant false/true into separate `xor al,al`/`mov al,1` returns): declaring the local `char r` stops the split (only the final setne remains, CheckAward 0x10002c50).
- (toolbox2) `$E<n>` numbers are this compiler's, not the original's: a static class member (guard-bit atexit stub) shifts them, so after changing static-init shape re-read the obj's `_$E` symbols and remap the `// SYMBOL:` lines (tblayout 0x456440..0x456470 matched as _$E9/_$E5/_$E8/_$E6).
- (toolbox2) `x = s & ~3; if (c) x &= ~4;` - an `and reg,~4` applied to the already-masked value is a `&=` in the source, not `x = s & ~7` in the branch (SetItemState 0x453190 matched).
- (toolbox2) An inline assert whose bool arg compiles `xor eax,eax; cmp; setge al` (int materialised) where ours gives a bare `setge cl` was an `||` whose first half the caller had already decided: `TBAssert(i < 0 || i >= m_count, ..)` in TBArray::Remove (v15 0x452f30 matched, with the clamp written without a temp: `m_top = n - m_visible < 0 ? 0 : n - m_visible`).
- (toolbox2) A frame 4 bytes too big plus a counter the original keeps in a dead param slot: `if (k) do { ..; } while (--k);` instead of `while (k--)` (ReadFormat1 0x44e420 0.685 -> 0.746, with `goto out` past file.Close() for the failed Open as in ReadFormat2).
- (toolbox2) A CreateWindowExA argument the original loads early (before the pushes of later args) was a local: `int cw = w; ...(px, py, cw, h, ...)`; and `style = m_style & M | F` in one statement between px and py (Create 0x44f350 -> equiv).
- (toolbox2) Unsolved: `mov dx,word [m]; mov dword [v],edx` (low word replaced in a register that still holds v, dword store); `*(short*)&v = (short)m` gets the instruction count right but stores a word (Scroll Save 0x451110 -> equiv). Also `a - b - c + d` / `a - b + c` sums whose terms ours reorders whatever the source spelling (TBAvi::Play, Create's `(r.top - r.bottom + h) / 2`).
- (toolbox) Window placement fix-up: write `wp.showCmd = SW_SHOWNORMAL;` first, then `right = left + (rc.right - rc.left)` (left operand first); with WINDOWPLACEMENT/RECT declared at function scope this matched TBWindowOnSize (was 0.66).
- (toolbox) `w = LOWORD(lp); h = HIWORD(lp);` vs the reverse statement order swaps which register gets the and/shr pair; try both.
- (toolbox) Stores in switch cases (DrawFrame) came out in reverse of the original order: if the original stores r[0] then r[1], try writing r[1] first, or the other way round. Locals shared across cases (oldColor) at function scope fix slot sharing.
- (toolbox) `jge exit; jmp top` loop bottom with IVs on two parallel arrays: `while (1) { const T* a = &x[i]; const T* b = &y[i]; ...; i++; if (i >= N) break; }` (operator== 0.83 -> 0.99).
- (toolbox) A large WndProc whose scroll cases reload hwnd into esi and repeat uncrossjumped calls looks like inlined helpers; static inline helpers gave the right call count but a 0x10-bigger frame and worse regs (unsolved, TBParentWndProc).
- (menus_delete) Applied: g_credIface, g_hsIfc, g_vaultIfc, g_advIfc and g_registry (extern removed from pbint.h; all 0x4783b0 refs are inside pbintvault.cpp) made static -> Credits, HighScoreScreen, NetScoreScreen, VaultScreen, SaveSettings, ResetSettings matched. Flipping every other file-local global to static changed nothing else. To check if a global can be static, scan .text for its absolute address and map hits to files.
- (menus_delete) EH unwind-map entries with a null action (read the original funcinfo: handler stub `mov eax, funcinfo; jmp __CxxFrameHandler`) come from a destructible object whose code was optimised away, e.g. a `delete` of a pointer known to be null (`TBInterface* n = 0; delete n;`); it still takes a state number. PrefsAdvScreen 0x411390 has one (state 3, parent 2) between `TBRect r` and `delete g_advIfc`; the original source construct is unknown. Its switch-at-the-end also shares one epilogue (ours duplicates it per case); any real code after the switch fixes that, so the original has something there too.
- (menus_delete) PBWonScores::Exchange 0x430550: behaviour fix, the original writes `m_pw[0x27] = 0` (record +0x6f) after strncpy(m_pw, q, 0x18), not m_pw[0x17]. Indexing `in->m_scores[g][k].field` instead of a `sc++` pointer moved the input loop's IV (0.789 -> 0.863).
- (draw) Unthreaded re-tests in an else-if chain (`cmp word [xs],1; jne; cmp [this+0x38],1; jne` then the next arm tests `xs == 1` AGAIN and reloads bpp from memory): the original spelled the test on the member, `img->xstep == 1 && bpp == 1`, not a cached `short xs` local (a local lets MSVC thread the jumps and CSE bpp into a register). TBBuffer::DrawScaled 0x419900 0.87 -> match (+ case-body statement order), DrawBitmap 0x4191e0 0.654 -> 0.941.
- (draw) A tail the original duplicates into both arms (each arm `...; mov eax,[esi]; call [eax+0x1c]`, ours picks edx in one) came from ONE shared call after an if/else, not `{ ...; SetMode(1); return; } ...; SetMode(1);` (AnimationBoard::Load 0x41c860 matched).
- (draw) `rep stosd` whose setup is `lea edi; mov ecx,n; xor eax,eax` (ours: mov ecx; xor; lea edi) is a plain `for (i = 0; i < n; i++) a[i] = 0;` loop, not memset (ScoreBoardContainer ctor 0x41d090 matched).
- (draw) A rect built from a local struct's fields (`TBRect d(e.left, e.top, e.right - e.left, e.bottom - e.top)`) whose loads the original does in field order: read them into named locals first, `int left = e.left, top = e.top, right = e.right, bottom = e.bottom;` (DrawEllipse 0x41a650 matched, with the permuter's `e.top` before `e.right` and `cur` before `f0c` store order).
- (draw) `s_rect = *F(...)` vs `TBRect* t = F(...); s_rect = *t;`: the named pointer moves the following fastcall's `mov ecx,imm` after the struct copy (PBDraw_Message 0x416610 matched). A min/max union written with inline ternaries `(r->w + r->x > p->x + p->w ? r->w + r->x : p->x + p->w)` instead of int temps matched PBDraw_4175b0.
- (draw) A frame 16 bytes too big because two block-scoped rects the original does NOT overlap: the later block was not a block in the original; `if (v >= 0) { TBRect dr; ... }` -> `if (v < 0) return; TBRect dr; ...` (TimerBoard::Draw 0x424ce0 matched).
- (draw) Fastcall callee param order again: `PBTimer_Set2(float secs, fn, arg1, arg2)` (float first, same ABI) put the original's `mov ecx,fn` between the two pushes (SBC_StartTimer 0x41cff0 matched; pbtimer.cpp definition reordered, still matching).
- (draw) Confirmed compiler residue: 12.00.8447 (tools/compilers/toolchains/msvc-6.00-8447) merges the stack pops of consecutive cdecl calls (`sprintf(buf,..); PBDebugf(buf);` -> one `add esp,0x14`), the SP6 compiler verify.py uses never does (minimal repro). SlideEffect::Start 0x423980's merged pop cannot be matched from source.
- (game_core) The game's Vec3 (pbcore.h) is a POD with no constructors: under /Od each Vec3-returning call or operator makes a pair of front-end temps (outer and inner) only for a POD, and the operators build a named local (`Vec3 r = {...}; return r;`). Use MakeVec3(x,y,z) where a ctor was used. This alone took UpdateFlippers 0x404fb0 (/Od) to full structure; CollideBalls then needs `Vec3 rel = a - b;` plus a written-out dot.
- (game_core) A caller that loads `mov ecx,obj` BEFORE `lea reg,[ret]; push reg` is calling a `__fastcall` free function with obj as the first arg, not a thiscall member returning a struct: PBFlipper/PBSegment/PBCircle::Nearest are really FlipperNearest/SegmentNearest/CircleNearest (0x406240 matched).
- (game_core) /Od (pragma optimize off) lays named locals out in 16 hash buckets of the name, bucket 0 first from ebp-4 and the later-declared name first inside a bucket; compiler temps follow. To reproduce an /Od frame, rename the locals into the right buckets and declare them in reverse frame order. 1-char names: bucket = c mod 16; 2-3 chars: (4^k-weighted sum + 6) mod 16; for longer names, measure by compiling one-local probes with /FAs.
- (game_core) /Od: an extra `jmp` to the loop increment at the end of a for body is a `continue;`. A `jmp` straight to the increment out of an if/else inside a loop body is `if (..) { ...; continue; } <else part>` with no `else` (UpdateFlippers' last two diffs).
- (game_core) A segment projection that keeps px-a.x and py-a.y on the FPU stack and pops them (`fstp st(0)` x2) after t is formed: the offset is a `Vec3 d; d.x = ..; d.y = ..;` local with z unused, not two floats (SegmentNearest 0x406350 matched).
- (game_core) Float sum operand grouping shows in fld order: EdgeHit's dot is `x1*x2 + (y1*y2 + z1*z2)` (match under the POD Vec3). A member CrossM that computes the three components into float locals before building r gave the camera basis +0.01 (SetPos/SetTarget/Zoom).
- (game_core) A loop where the original keeps a count-down copy of the trip count on the stack and the index in a callee-saved register is a plain `for (int i = 0; i < 4; i++)` over int, not `UINT id` (PollJoysticks 0.924 -> 0.990).

## Wave 8 idioms
- (draw) Masks narrowed to 16 bits in ours (`and eax,0xfff8`, `or ah,2`) where the original keeps full-width `and reg,-8`/`or reg,0x200` before a final `mov ax,di`: return the int pack expression directly (`if (a > 0xfa) return c; ...; return Pack(r, g, b);`) instead of assigning it into the `unsigned short` result local; `<< 5` vs `* 32` inside the pack also moves it (PBArle_Shade 0x418550 matched).
- (draw) `&member` CSE'd into a callee-saved register for the whole function (ours `lea edi,[esi+8]`, `[edi]` loads, extra push/pop) where the original does `add esi,8; push esi` in every arm: the arms ended in early returns each with their own `AddDirty(&rect); return;`. One shared call after an if / else if / else chain (the compiler duplicates it per arm) matched TextBoard::Draw 0x422590.
- (draw) Block-scoping two destructible rects (`{ FXRect r(..), r2(..); ...; }`) stopped a scalar local sharing their slots and moved SlideEffect::Start 0x423980 0.705 -> 0.82; its remaining diff is a scalar slot order (x0,bx,x1,by,y1,y0,text in the original) and `add [mem],reg` RMW updates in the offset loop.
- (menus) A return value the original loads BEFORE the epilogue pops (`call F; mov eax,R; pop edi; ...`) where ours puts it after the first pop: F, the last call, is a parameterless function declared without `__fastcall`. Declaring it `void __fastcall F()` (callee bytes unchanged) matched GenericBox 0x4099d0 and CheckHighScore 0x40a8b0 (FreeGenericRes/ClearHighScores).
- (menus) An empty `cmp esi,0xd; jne +0` with the following load after it: a no-op statement on the compared variable, `if (key == 13) key = 13;` (HandleDialogKeys 0x413960, PBInet_42aba0 matched). `mods |= 0x400` variants never give the empty branch.
- (menus) __fastcall callee with an __int64 stack arg: if the original loads both halves (`mov ecx,[e+4]; mov eax,[e]`) before the edx/blank args and pushes them together, the int register arg is declared FIRST: `DrawScoreText(int id, __int64 score, TBFont*, bool, int)` (same ABI; DrawHighScores 0x40bcf0 and DrawNetScores 0x40c5d0 matched).
- (menus) A `TBRect r(0, 0, b->w, b->h); b->Update(&r);` block where the original stores the zero x/y before loading w/h: use a `static inline void UpdateWhole(TBBuffer* b)` wrapper (TBBuffer::UpdateAll's body) when the member is out-of-line in another file (HideMenuBar 0x4146a0 matched).
- (menus) A `for (char* p = buf; *p; p++)` digit loop whose `push esi` the original schedules after the setup (`xor eax; xor ecx; push esi; test dl; push edi`) was an index loop, `for (int i = 0; buf[i]; i++)` (EditReplayValue 0x410da0 matched).
- (game_core) Switch cases with near-identical tails: which copy the compiler's tail merging keeps follows the source shape of each case, not its position. BonusCountDown 0x426e90 0.469 -> 0.969: counter cases as `if (more) { if (!Busy()) { step } } else { finish; return 1; } return 1;` and case 3 (the original's keeper) ending in `break;` to a single `return 1;` after the switch. A batch script that rewrites each case into several shapes and scores every combination finds this in minutes; one-at-a-time edits do not.
- (game_core) A `const void* p = data; ... buf = new ..; p = buf;` second pointer (assigned right after `new`, before the memcpy that still reads `data`) explains a stack spill of buf in the original (CryptWrite 0x42c350: `mov [esp+..],ebp` right after new); reassigning the parameter after the copy does not.
- (game_core) A stack temp whose constant store the original places at a join (straight after an `if (fn) fn();`): declare it at function scope before the object's `new` and assign it later (`int magic; PBSaveFile* f = new ..; ... magic = MAGIC; f->Write(&magic, 4);`); PBSaveGame 0x425df0 matched.
- (game_core) Retry loop whose success test is at the top, with `return true` laid out before `return false` at the end: `while (1) { if (Found()) return true; if (Ask() != IDOK) return false; ...; }`, not `do { ... } while (!found)` (PBCheckCD 0x42ea90 matched).
- (game_core) Two float subtractions whose int->float conversion the original computes lazily and stores into a dead slot (`fild off.x; fstp [slot of off.x]` between two ftol calls): spell `hot.x + p.x - off.x` with the int field directly in both uses (CSE'd by the compiler), not `float ox = (float)off.x` locals (PBRaft_Event 0x424fa0 0.856 -> 0.953).
- (tables) A struct assigned from a hidden-return-pointer call that the original copies as three loads then three stores (`mov edx,eax; lea ebx,[dst]; mov eax,[edx]; mov ecx,[edx+4]; mov edx,[edx+8]; mov [ebx],eax ...`) where ours interleaves load/store: go through a named local, `Vec3 p = (obj->*GetObjectPos)(); t->pos = p;`. It also freed the register the original keeps a 0 in (InitCars TBL6A 0x100013e0 matched; the "ebx = 0 / 380.0f imm32" residue was this).
- (physics) A cross product written as three float locals gave a frame 8 bytes too small and swapped fmul operands; `Vec3 c = Cross(u1, u2);` (by-value inline) fixed both (ClosestPoints 0x406c80 0.81 -> 0.993). Writing a quotient inline into the scale, `u1 * ((...) / det)` instead of a named `t1`, gave the original's `fld st(0); fmul [u.x]` (t * u.x) order.
- (physics) Struct-returning calls whose return temps the original keeps in distinct stack slots (bigger frame) are called directly in the expression, not through an inline wrapper: `PB_DOT(ScaleTo(n, 1.0f), v)` instead of `PB_DOT(Unit(n), v)` (Resolve frame 0x34 -> 0x4c). Likewise N hoisted copies of one global vector before a loop = a macro re-evaluating `g_curBall->m_hitPoint - prev` per term (PointInPolygon2 0x404120 matched, with `first` declared before `prev`).
- (physics) A float multiply the original sinks past the last member stores (`fld k; fmul k; mov [..]; ...; fmul 0.5; faddp`): put the call result it is added to in a local first, `float e = p->Drop(g); b->m_dc = e + speed * speed * 0.5f;`; and an independent `float len = Length(d);` moved above a run of stores turned `fstp/fld` into `fst` (PutOnWire 0x407e60 matched).
- (physics) A self tail call (`if (ok) PollKeyboard();` at the end) compiles to a rotated loop; the original's plain `jmp` to the entry is the non-rotating `while (1) { ...; if (retry) continue; ...; return; }` (PollKeyboard 0.805 -> 0.914; its edi push is still at entry, the original shrink-wraps it around the memset).
- (toolbox_b) In-loop "free and return" blocks laid out BEFORE the after-loop code in ours (`je T; jmp T` at the loop bottom) but after it in the original: the loop was `while (cur != end)` with `end = 0` at entry (MSVC rotates it, the entry test folds to `cmp cur,0`), not `if (cur) do {..} while (cur != end);`; then a merge's 4 member stores matched in `left, right, top, bottom` order (TBDirty::Add 0x441f70 0.847 -> match).
- (toolbox_b) Rect from a list node copied field by field (`rect[0] = r->left; rect[2] = r->right - r->left; ...`) where the original does all 5 loads first (next, left, top, right, bottom) and keeps `this`/`0` in other registers: read the fields into named locals first (`int left = r->left, top = .., right = .., bottom = ..;`) (TBDirty::Flush 0x442490 0.938 -> match; same as the DrawEllipse idiom).
- (toolbox_b) Colour compares `cmp [e],bl; cmp [e+1],bh; mov dl,[esp+0x1a]` (byte 0/1 from the low registers, byte 2 from a stack copy of the dword) are byte-struct locals (`PALETTEENTRY c; *(COLORREF*)&c = GetSysColor(..)`), not COLORREF with `>> 8`/`>> 16` (those give shr or `xor; mov dl,bh`); three of them that the original keeps at descending addresses are an array (AddSystemColors 0x43a0d0: frame now right).
- (toolbox_b) A member subobject whose inlined ctor zeroes it through a copied `this` (`lea esi,[edi+off]; mov edx,esi; mov [edx],0; [edx+4]; [edx+8]`, the outer code then uses esi for the member) is a `memset(this, 0, sizeof(*this))` ctor, not field stores (TBIPushState, TBIPushButton ctor 0x440500 0.757 -> 0.864).
- (toolbox_a) A loop counter that the original keeps in a dead parameter's stack slot, with no new frame slot: the loop reuses the parameter (`for (frame = 0; frame < n; frame++)`); a zeroed `int r[4]` whose stores come out in the wrong order and swap the later load registers: use a struct local with an inline zeroing ctor (`TBRect r;`, fields in order); a callee-saved push the original does at entry while ours shrink-wraps it into one branch: make both branches fall to one shared `return` (`if (all) {...} else {...} return true;`). TBAnim::GetFrameRect 0x431830 matched.
- (toolbox_a) An inner `if (!*p) { if (a) .. else if (b) .. }` where the original re-tests `*p` in the else arm (`test al,al; jne` twice): it is `if (!*p && a) .. else if (!*p && b) ..`. Fixing that structure also fixed the ebx/ebp swap of the whole function; then the last two member stores went in the other source order (TBTextControl::GetCaret 0x43e860 0.761 -> match, with `const char* p = pos;` declared before `int sw = CharWidth(' ');` for the frame size).
- (toolbox_a) Caller-side widths tell the callee's parameter type: a caller that pushes `movsx ecx, byte` for both CharWidth and CharHeight means both take `int`, not `char`; a caller loading a dword `m_color` for a callee that masks it with `and eax,0xffff` means the parameter is 32-bit and the body casts to `unsigned short` (TBBlitGlyphAA555/565).
- (toolbox_a) TBParentWndProc: the V-scroll cases SB_TOP/SB_BOTTOM/THUMB the original writes as `push imm; jmp tail` are a `pos` variable set in each case with one `TBWindowScroll(hwnd, 8, 0, pos)` after the switch, and the case blocks are in TOP, BOTTOM, LINE.., PAGE.., THUMB source order (H-scroll too); 0.43 -> 0.45. Still open: global register choice (original msg=ebx, wParam=ebp, hwnd=edi, lParam never in a register; ours msg=edi, lParam=ebp, hwnd split per case), unchanged by inline helpers for paint/scroll, local scoping or removing lParam uses.
- (toolbox2) Address-taken locals (structs/scalars passed by pointer to calls) declared at FUNCTION scope instead of the inner block keep source-order stores and a "dead" store the block-scoped version drops (TBSound LoadBuffer 0x44c180: DSBUFFERDESC/WAVEFORMATEX at the top; Stream 0x44c2f0: the Lock out-params at the top; both matched).
- (toolbox2) A call argument the original reloads from a field just stored (`mov [esi+x],eax; ...; push [esi+x]`) is written as the field, not the global it came from: `d->src = g_buf; fread(d->src, ..)`; together with storing `d->dst` after the computed length, TBSoundReadStream 0x44c7e0 matched.
- (toolbox2) A second load of a member the original does (`mov eax,[esi+0xc4]` twice) instead of a register copy: initialise the local from the member again (`int hi = m_count;`, not `int hi = pos;` where pos = m_count) (TBIStringListBox::v13 0x452af0 matched).
- (toolbox2) `cmp eax,ebx` after a decrement where ours re-tests with `test`: the source was `if (n > 0) { refs--; n--; } if (n > 0) return 0;` (jump threading merges the two tests), not a nested `if (--n > 0) return 0;`; and `total -= p->size;` written before the zeroing stores (TBSound Unload 0x44b670 matched).
- (toolbox2) Address-taken Read() temps the original puts in dead parameter slots: one block-scoped `{ unsigned int v; Read(&v, 4); x = v; }` per read rather than one shared temp; a failure path laid out as fall-through with success after it is `if (fail) {...} else { success; return }` (TBFile::ReadPacked 0x457f30 0.822 -> equiv 0.99; TBSound Play 0.869 -> 0.937).

## Wave 9 idioms
- (physics) Whole-function register choice (orig ebx/ebp, ours edi/ebx) with identical block structure: the body was not wrapped in `if (n) { ... }` but guarded by an early `if (!n) { g = 0; return 0; }` before it (NextCollision 0x407640 equiv -> match). Worth trying on any equiv with a big enclosing if.
- (physics) A by-value `Vec3 - Vec3` written as an in-place update of the parameter copy (`static inline Vec3 SubV(Vec3 a, Vec3 b) { a.x -= b.x; a.y -= b.y; a.z -= b.z; return a; }`) moved SegmentsCross 0x406510 0.78 -> 0.84; the original's dead z stores (and its 12-byte bigger frame) are still unexplained: no Vec3 spelling (named r, MakeVec3, arrays, one reused temp, by-ref/ptr helpers) keeps them.
- (physics) The compiler canonicalises statement shape heavily in GridCheck/GridCheckBall/FloorPoint: goto vs inline return, continue vs nested if, || merges, switch case order and declaration scope all compile to identical bytes there, so their remaining diffs (register allocation, block placement of the loop increment, one fmul operand order) need a different lever (types / expression trees), not shape.
- (game_core) A guard flag store the original keeps ahead of an unrelated register test (`mov byte [g],1; test bl,bl`, ours sinks the store below the test): the flag is `static volatile bool` (PBAssert 0x42e390 matched).
- (game_core) A loop-carried copy whose register moves (`__int64 v = val;` kept in edi/stack, buf in ebx in the original, ours the reverse) can depend on where the copy sits: taking the copy BEFORE the loop's exit test (`v = val; if (val == 0 && digits) break; val = v / 10;`) matched PBFormatInt64 0x42e590 (0.835 -> match).
- (game_core) `cmp al,bl` (bool result vs the zero register) instead of `test al,al`: the bool came through a flag, `bool keep = false; if (cb) keep = cb(..); if (!keep) {..}`, not `!cb || !cb(..)` (PBAnim_Update 0x415250 matched; also fixed the ebx/ebp swap of the whole function).
- (game_core) Two sibling-case rects in a switch that the original gives separate frame slots (frame 0x10 too small in ours): the LAST case's rect is at case scope (no `{}` block), the earlier one stays block-scoped (SetCursorImage 0x42ca50 matched, with `(char)PBSupt_HighColor()`).
- (game_core) Read-into-temp sequences (`f->Read(&v, 4); g = v;` x4): one block-scoped `int v` per read put v/magic/end in the original slots (PBLoadGame 0x425fc0 equiv -> match; a 3-variable scope/declaration-order combination script found it in 60 compiles).
- (game_core) `x * s` where the original keeps s on the x87 stack unrounded (`fild; fdivr qword; fld st(0); fmul [x]`): the scale parameter is `double`, not `float` (`operator*(double)`), and `for (int k..; p->idx[k] ..)` index loop instead of a pointer walk fixed the loop-head scheduling (Center 0x4254f0 0.935 -> 0.989).
- (toolbox_a) A WndProc whose cases each end in `return DefWindowProcA(hwnd, msg, wParam, lParam);`: write `break;` to ONE DefWindowProcA after the switch (the compiler still duplicates the tail per case). The per-case returns changed which params got global registers (ours msg=edi/lParam=ebp, original msg=ebx/wParam=ebp/hwnd=edi). TBParentWndProc 0x434100: 561 -> 21 differing bytes (verify still says 0.658); scroll sub-switch cases each `TBWindowScroll(..); break;` to one `return 0`.
- (toolbox_a) verify.py's wip score for long functions is difflib with autojunk on mnemonics and jumps around with no real change (0.45 / 0.59 / 0.66 for near-identical code). For combination scripts, count masked differing bytes and diff instructions instead (scratchpad w9_toolbox_a/vt.py does both through verify's own functions).
- (toolbox_a) `T v = g; if (v <= k) v = f(); g = v - ms;` (ours loads g into eax) vs the original's `mov ecx,[g]; ...; mov eax,ecx`: write it as `if (g > k) g -= ms; else g = f() - ms;` (TBPollMessages 0x435ae0 matched).
- (toolbox_a) Blend that the original keeps all three ftol results live (esi/edi/eax) before packing them: write the results back into the source array (`d[0] = (int)(..); d[1] = ..; d[2] = ..; *dst = pack(d[0], d[1], d[2])`), not into named locals; and the statement order unpack d0,d1,d2 THEN compute f/g. A 32-bit colour param used as 16 bits is cast at each use and the packed colour assigned back into the param (`color = (unsigned short)(..) | (unsigned short)(..)`, giving the `and 0xffff` pair). TBBlitGlyphAA565 0x436b00 matched, AA555 -> equiv.
- (toolbox_a) Odd masks like `and edx,0x1ff8` / `and edx,0x7fff` on byte terms of an OR-pack: a final `& 0x7fff` on the whole pack that the compiler distributed over the terms (`(((r & ~7) << 5 | (g & ~7)) << 2 | b >> 3) & 0x7fff`); AA8 0.76 -> 0.89.
- (tables) A constant-only local's width moves register priority: `unsigned short msg` (message ids 0x4ecX, pushed as int) instead of `int msg` put award back on the stack like the original (0x10004ac0: differing bytes 356 -> 120, now only an i/msg/r register permutation). Try narrower types for locals that only ever hold small constants.
- (tables) v78/v7c family (6bd0/70c0/7620/7a80/80b0) diagnosis: any join form (`int on; ...; g_obj->v7c(on ^ 1)`, `v7c(on & 1)`) gives the original's register allocation in BOTH arms and after the join; the original then has the constant pushed per arm and only the `call` shared, ours materialises the phi in eax. `bool on` set per arm + `if (!on) v7c(0); else v7c(1);` gets jump-threaded (0.975 -> 0.981) but its else-arm vtable register alternates to eax, so the calls do not cross-jump. Still unsolved; start from these two shapes.
- (tables) Scratch scoring without touching src/: compile a copy with cl from the repo root (`/Iinclude /Isrc/<dir>`, obj next to the copy) and score it with verify.score(); ~0.15 s per variant, so 100+ combinations a minute (scratchpad/w9_tables/sc.py + tv.py: old/new replacement blocks per variant).
- (draw) `mov eax,[this+4]; ...; mov ecx,[eax+0x50]` at every `m_table->m_camera->WorldToScreen(v)` (table in eax, not ecx reused) is a static inline helper taking the table, `ToScreen(PBTable* t, Vec3& v) { return t->m_camera->WorldToScreen(v); }`; applied to all of pbmap.cpp it matched DrawWire 0x42ed50 (0.717), DrawFlippers 0x42f980 and DrawLine 0x42f3d0 at once.
- (draw) `mov eax,[esi+4]; cmp eax,1; jne` for a one-case test of a member (switch gives `dec eax`, a plain if `cmp dword [esi+4],1`): copy the member into a local first, `int m = mode; if (m == 1)`. With the rect union written through pointers (`TBRect* d = &rect;` declared BEFORE `TBRect r;`, `TBRect* p = &r;`) AnimationBoard::Update 0x41c5a0 and SnackAnimation::Update 0x41cbb0 matched.
- (draw) Register swap when passing a member struct and an expression of it (`DrawLine(t->m_ballStart, t->m_ballStart + d * k)`): go through a named pointer, `Vec3* s = &t->m_ballStart; DrawLine(*s, *s + ...)` (PBMap::Redraw 0x42ec10 equiv -> match).
- (draw) Two locals whose stack slots come out swapped: declaration order DOES matter in combination with the order of first use in each switch case; neither alone moved them, `int skipY, skipX` (reversed) plus `col =` before `row =` in all four cases matched DrawRotated 0x419620. Score the cross product with a script, not one change at a time.
- (toolbox2) Ctor that zeroes its fields and then calls a member: if the original stores through ecx (`mov [ecx],eax; mov [ecx+4],eax`, this still in ecx for the call, esi only kept for the return value), the body is `memset(this, 0, sizeof(*this)); Compute(..);`, not field stores (TBTextLayout ctor 0x456490 matched).
- (toolbox2) Frame 0xc too small and a header buffer at a low slot shared with a sibling block's struct: the original read the 14-byte BITMAPFILEHEADER into a `char fh[16]` in the outer block (`Read(fh, 14)`, `*(unsigned short*)fh`), which lands after the file object and shares nothing (ReadFormat0 0x44ee10 matched). Renaming or reordering declarations did nothing.
- (toolbox2) 8447 packs two function-scope struct locals with disjoint lifetimes into ONE slot (declaration order, block scope, address-taken memcpy and a distinct struct type all still pack). When the original keeps them apart, `struct { TBSpan t; short pad; TBSpan s; } sp;` gives the original layout (DrawSpans 0x447180: frame 0x2c -> 0x34, udiff lines 735 -> 527).
- (toolbox2) verify.py's wip score is difflib with autojunk over mnemonics: for big functions (>200 insns) it hardly moves (DrawSpans stayed 0.21 while the udiff shrank by 30%). Score combination runs by the count of `-`/`+` lines from tools/udiff.py instead.
- (toolbox2) Inline budget, unsolved: TBIListBox ctor 0x453f90 matches when TBArray<TBListColumn>::Increment/Decrement are NOT inlinable in tblistbox.cpp (bodies hidden behind a macro), but TBIStringListBox Reset/dtor need TBArray<TBListString>::Decrement inlined. MSVC6 ignores `template <> void TBArray<TBListColumn>::Increment();` declarations (it still inlines the primary template), and `#pragma inline_depth` around the ctor changes the template instantiations at the end of the TU instead.
- (toolbox2) Callee-saved push placement, unsolved: TBAtomLoad, ReadFormat1/2 push everything at entry where ours sinks ebx/edi past the early exit; TBRelativePath and TBSound Stop sink a push where ours does not. A /O2 probe (cc of small test files) always sinks; only /O1, /Os or /Oy- stop it. Early returns vs goto, merged conditions, if-wrapping the body, `count = 0` at the top and inline helpers changed nothing.
- (toolbox_b) Block order of `if (a && b) { if (!c) return; } else { big }` where the original puts `big` first (fallthrough after the `b` test) and the else-test after it with a shared epilogue: name the condition, `bool same = a && b; if (!same) { big } else if (!c) return;`. Writing `if (!a || !b) {big} else if (!c) return;` gave the right order but duplicated the epilogue (TBRealizePalette 0x4398f0 matched).
- (toolbox_b) Two int globals that are really fields of one struct (TBInput::s_mouse at 0x48a9d0): use the struct member. Hoisted loop-invariant loads come out in a different order (y before x) for struct fields than for two separate externs (TBHotspotAtMouse 0x4388d0 equiv -> match).
- (toolbox_b) Original loads `pt.x` once at the join and both arms reuse it: the source adjusted the local in place, `if (buf) { pt.x += ox; pt.y += oy; } *x = pt.x; *y = pt.y;`, not `if (buf) { *x = pt.x + ox; ...; return; }` (TBInput::GetMouse 0x4376e0 matched).
- (toolbox_b) Early `return 0`s that keep their own `add esp; ret` before the (shrink-wrapped) callee-saved pushes, while ours jumps to the shared `pop; xor eax,eax; ret` tail: end the function with `return best ? best->m_id : 0;` instead of `if (best) return best->m_id; return 0;`. A global the original loads before an if/else that both reach a call is a local read first (`unsigned int focus = g_tbFocus;`) (TBButtonNearest 0x43f9b0 wip -> equiv).
- (toolbox_b) A frame 4 bytes too big where a block-scoped int should share a slot with one of three colour structs: the structs are three separate locals, not an array (arrays never share slots with scalars). Also pass `&m_entries[8]` to the inline compare directly rather than through a reused `PALETTEENTRY* e` (AddSystemColors 0x43a0d0 0.73 -> 0.94).
- (toolbox_b) Vptr store before the zeroing of a member struct (`mov [this],vtbl` then `mov [edx],0...`): the zeroing is a `memset(&m_push, 0, sizeof(m_push))` in the ctor BODY; a memset ctor on the member type runs before the vptr store (TBIPushButton ctor 0x440500 0.864 -> 0.889, now an esi/edi swap only).
- (toolbox_b) Loop with `continue`s whose head ours duplicates at the rotated bottom: `for (;;)` -> `while (1)`; then tests on a value cached in a local at entry (`int caret = m_selEnd; ... || caret < 0`) that the original reloads: test the member (`m_selEnd < 0`) and keep the local only for the final compare (TBIEditButton::Select 0.886 -> 0.91). Unsolved there: the original keeps the constant 1 in ebx (`mov ebx,1; and al,bl; push ebx; mov [m],bl`).
- (toolbox_b) Unsolved: TBButtonNextTab 0x43f7a0 tests `back = flags & 4` (stack slot 0x1c) at the bottom of BOTH loops where 8447 threads the test away for every source form tried (while/for/do-in-if, int/unsigned, the expression or a local); TBVolume::Hash 0x432450 strength-reduces `buf[i]`/`m_weights[i]` to one pointer IV (`ebx = this+0x140-buf`) where ours keeps the index (int/unsigned, for/while, pointer forms all fail).
- (menus) Loads of separate globals that the original schedules in a different order (ours hoists one load above the others) can be fields of a struct global: g_bitDepth/g_audioDepth are g_prefs+0x144/+0x148 (new PBPrefs members bitDepth/audioDepth); reading `g_prefs.bitDepth` instead of `g_bitDepth` matched PrefsCommand 0x40f3c0. Relocations are masked, so a wrong offset still "matches": check the absolute address.
- (menus) Epilogue tail duplication (ours copies `pop..; ret` into every switch case, the original jumps to one shared epilogue) disappears under `#pragma optimize("s", on)` in a minimal repro, but that also changes the rest of PrefsAdvScreen (0.898 -> 0.31): the original is /O2, so the shared epilogue is a source shape still unknown.
- (menus) "One callee-saved register short" (original never uses ebx, spills a loop local that ours keeps in ebx, IntroAnim2 0x411b90): `#pragma optimize("y", off)` reproduces the same allocation with ebx/ebp renamed (0.49 -> 0.58 despite the wrong ebp prologue); declaration order, scopes, inline helpers and (int)t CSE do not move it. Lead only.

## Wave 10 idioms
- (toolbox_a) An int copy of a file-read short that the original keeps in a register early but later *reloads with `movsx reg, word [temp]`* (no spill slot) means the read went through an inline helper (`static inline short ReadShort(TBFile& f) { short v; f.Get(&v, 2); return v; }` then `int n = ReadShort(f);`): MSVC rematerialises from the inlined helper's temp, whereas `short s; f.Get(&s,2); int n = s;` spills n. Same for later compares: `movsx eax,[t]; cmp eax,imm` instead of `cmp word [s],imm`. TBLoadAnim 0x431100 0.95 -> match, TBFont::Load 0x435d90 equiv -> match; helpers now in toolbox/tbfile.h (TBReadChar/UChar/Short/UShort/Long). Other TB loaders (TBPalette, TBText, toolbox2 bitmap readers) are likely candidates.
- (toolbox_a) A pointer parameter the original spills at entry and only loads at its first use (`mov [esp+x], edx` ... `mov esi, [esp+x]`) while ours keeps it in a callee-saved reg the whole function: copy it into a new local right before first use (`TBAnim* anim = into; if (!anim) anim = new ...`). Then `int prev = 0; int hi = 0;` declared before (not after) `f = anim->m_frames` turned `cmp ebx, ebp` (ebp==0) into `test ebx, ebx` (TBLoadAnim).
- (game_core) Two `if (buf) delete buf;` cleanup copies with the FAIL block laid out first (`je success` after the last test): compute an ok flag, then `if (!ok) { cleanup; return false; } cleanup; return true;`. Every early-return / goto / nested two-return spelling lays the fail block last (CryptWrite 0x42c350 0.956 -> match).
- (game_core) Struct fields loaded in the "wrong" register (ctor args `im->w, im->h`, original loads h first into the spare register): read them into `int w = im->w; int h = im->h;` locals before the ctor; and a `x = g; if (c && x ...)` whose global load the original places after the `c` test is nested, `if (c) { x = g; if (x ...) }` (PBRaft_Event 0x424fa0 0.965 -> 0.988, 56 -> 19 differing insns).
- (physics) Frame one Vec3 too small after two struct-returning calls (`Vec3 s = Project(c)` packed into c's slot together with the call's return temp): reuse the first local, `c = ToCamera(p); ...; c = Project(c); p = c;` keeps the return temp in its own slot (WorldToScreen 0x401ed0 equiv -> match).
- (physics) Original takes `&member_struct` into a register before evaluating a ternary that is stored into its first field (`lea eax,[ebp+0x2c]` ahead of `test bl,bl`): take the pointer first, `PBCircle* tc = &f->m_tipC; tc->c.x = left ? a : b;` (NewFlipper 0x404830 wip -> equiv); direct field stores and the inline Set() both lose it.
- (physics) A struct copy whose first two loads come out in swapped registers in a ctor call (`PBRect3 r(f->m_x, f->m_y, ...)`): read the first argument into a local, `int fx = f->m_x; PBRect3 r(fx, ...)` (DrawFlippers 0x4045f0 equiv -> match; same lever as game_core's w/h locals).
- (physics) A `goto done` exit out of a do-while whose done block the original computes with the same temp slots as the loop body: put the done block inside the loop as `if (len > left) { ...; return; }` (FollowWire 0x407fc0 0.874 -> 0.978, together with the `m_pos = m_pos + MakeVec3(...)` vector add).
- (tables) Two paths ending in the same long call (`sprintf(buf..); ...; Fn110(buf, <12 identical args>, g_x)`) that ours cross-jumps into one tail while the original keeps both (its arg loads hoisted above the pushes, global stores sunk below them): give each path its own block-scoped `char buf[32]` instead of one function-scope buffer. Both land in the same frame slot, and the separate scopes stop the cross-jump (0x10006410 0.896 -> match).
- (tables) Which array 8447 picks as the strength-reduction base for `g_ts.a[i]`, `g_ts.b[i]` ... (one IV, other arrays as [esi±k]) follows the reference counts: moving refs of one array to another moves the base (0x1000c8f0 probe). Redundant loads that get CSE'd and `x++` vs `++x` vs `+= 1` spellings do not count. The original's base (v18438, 5 refs) is not its most-referenced array (v18428, 9), so the source shape there is still unknown.
- (tables) v78/v7c family: the threaded form `bool on; ... if (on) v7c(1); else v7c(0);` gives the timer arm exactly the original's registers (timer eax, both vtables edx), but the -1 arm then alternates to eax and the tail is duplicated. The original allocated as if there were one v7c call at the join. Join forms (`v7c(on)`, `on ? 1 : 0`, comma/?: inside the argument) materialise the phi in eax and never push the constant per arm.
- (toolbox2) Template-member inlining that the original does differently for two parts of one .cpp: check whether the original had two translation units (each unit's template instantiations follow its last function: TBIListBox ctor..Scroll is followed by TBArray<TBListColumn> Increment/Decrement at 0x455b10/0x455d40). Moving TBIListBox into its own file (src/toolbox2/tbilistbox.cpp) with `#define TBARRAY_OUTLINE_INCDEC` (tbarray2.h then only declares Increment/Decrement) matched the ctor 0x453f90 and kept the other 45 functions matching. Also: the `#pragma inline_depth` in effect at the END of the TU is what governs inlining inside template-member instantiations (a pragma around one caller does nothing).
- (toolbox2) `if (y == 0) y = lineH; g.h = y;` (one store of a phi) vs the original's two stores with the else block laid out after the cold blocks: write `if (y) g.h = y; else g.h = lineH;`, and statement order around it matters (TBTextLayout::Compute 0x4564c0 72 -> 8 differing insns with that, `*line++ = start;` first in its block, `g.lines = lines + 1;` before the if).
- (toolbox2) fild temp in the wrong dead-param slot (`(float)(hi - lo)` stored into hi's slot, original lo's): order of the member stores before it decides; `m_min = lo; m_max = hi;` matched TBIScrollBar::SetRange 0x451af0.
- (menus) FP constant threading: a `double speed = 0.0;` that the original reloads on a skip path (`fld [slot]; fcomp` at a join) gets folded away by ours (the `speed > k` test is threaded into a jump); `double speed; memset(&speed, 0, 8);` keeps the slot store and the reload (DetectBitDepth 0x412550 0.918 -> 0.952; left: memset stores through `xor eax` instead of two immediate stores). Struct/array/pointer/volatile/pragma (`p`,`g`,`a`,`w`) spellings and the 8168/8799/8966 compilers all fold.
- (draw) Whole-function esi/edi swap of `this` vs a later `new` result in a member with an early `if (member == k) { ...; return; }`: copy the member first, `int m = mode; if (m == 0x10)` (ModeMessage::Layout 0x4211f0 equiv -> match). The wave-9 `int m = mode` lever works on register choice, not only cmp-vs-dec.
- (draw) Original's register allocation is that of a `short` pixel but its ops are unsigned (`and ecx,0xffff; test ecx,~0x1f`, `shr` on extracts): keep `short c` and cast per use, `(unsigned short)c & ~0x1f`, `((unsigned)c >> 10) & 0x1f`; `unsigned short c` moves c/d to other registers. Two `(unsigned)c` uses get CSE'd into a movsx and shift the registers again, so only one extract could use it (TBBlit16ZT 0x41b7c0 0.983 -> 0.996, one `sar` left).
- (draw) `TBSpan* s = base + k; TBSpan* prev = s; for (; s; s = s->next)` instead of `prev = base + k; for (s = prev; ...)` moved a loop counter into the register the original uses (prev on the stack); and `s->x -= d; s->len += d; s->x0 = s->x;` (in-place update first) gave the original's load/RMW/store order (TBClipSpans 0x41b4b0 0.901 -> 0.954, udiff 61 -> 24 weighted).
- (toolbox_b) A value the original keeps in a callee-saved register up to a shared `return n;` (ours spills it and reloads at the end; `lea ebx,[edi+esi]` vs ours `add ebx,esi` earlier): give the last block its own redundant `return n;` before the shared one (TBIEditButton::Insert 0x43c660 matched).
- (toolbox_b) Member reloads in the wrong scratch register after a call (`mov ecx,[esi+0x64]` vs orig eax, all later uses rotated): pass the member to the FIRST call through a local copy, `HDC mdc = m_memDC; Create(mdc, ..)`, later uses stay member reads (TBWinBuffer::AllocateImage 0x439400 equiv -> match).
- (toolbox_b) Store order fixed but a computation the original hoists above unrelated stores (pitch imul before the height stores): a 720-way permutation script of the member stores plus `int h` local found `m_width = w; m_pitch = ..; m_clipH = m_height = h;` (TBWinBuffer ctor 0x4392c0 matched). Scratch copies of a src/toolbox file must be compiled with flags_for() of the real path (no /GX there), else every score is wrong.
- (toolbox_b) Original strength-reduces two parallel arrays to ONE pointer IV plus a constant difference (`ebx = &m_weights[0] - buf; [ebx+eax]`, loop test `cmp eax, buf+23`): write two pointers walked together (`unsigned char* b = buf; const unsigned char* w = m_weights; ... if (b >= buf + 23) break; ... w++; b++;`); an index loop never strength-reduces a stack array (base+index addressing is free). TBVolume::Hash 0x432450 0.914 -> 0.956 (statement order from the permuter; left: a 2-register swap).

## Wave 11 idioms
- (menus) Callee-saved push at entry where the original pushes it only inside one switch case (shrink-wrapped, `cmp msg; jne ret0; push esi; mov esi,id`): the inner cases `break;` to ONE `return p4;` after the inner switch instead of each `return p4;` (the compiler still copies the tail into every case). NewGameKeyProc 0x40e490, PrefsAdvProc 0x410500 and MainMenuProc 0x40de10 matched; a 10-line probe reproduces both forms.
- (menus) EH prologue order (`mov eax,fs:[0]` before `push -1` in the original, ours after) and a loop counter spilled where the original keeps it in ebx: declare the counter right before its loop (`int i = 0; do {...} while (i < 2);`) instead of at function top; with all EH locals inside `if (item) {..}`, that matched DrawPrefsItem 0x4110a0 (then a per-use spelling of a CSE temp, `r.y + dy` in both DrawText calls, finished it).
- (game_core) Gap-pass 3-byte "functions" that are `8d 49 00` (`lea ecx,[ecx]`) right after a `ret` are the alignment pad before the preceding function's switch jump table, not code (0x417e41, 0x4294d1, 0x42d635): nothing to decompile; they come out of the owning function.
- (toolbox_a) Two `int bx = LOWORD(units), by = HIWORD(units)` locals cost two callee-saved registers; the original's `mov ecx,edi; and ecx,0xffff` / in-place `shr edi,16` is `LOWORD(units)`/`HIWORD(units)` written at each use (TBMakeDialogTemplate 0x435830: register map and frame then match, 54 -> 39 differing insns, but verify's score fell 0.848 -> 0.835 because the idiv order is still x,y,w,h vs the original's w,x,y,h, so it is not applied; every statement/temp/type spelling of the w term compiles identically).
- (tables) SOLVED v78/v7c family: MSVC picks scratch registers round-robin in block GENERATION order, so which arm's code is generated before a block decides its eax/edx choice (`mov ecx,[g]; mov eax,[t]; mov edx,[ecx]; push eax` needs the previous vtable load to be eax). The original was `bool done; if (f()) { done = true; A(-1); } else { done = false; SetTimer(..); A(t); } if (done) { B(0); C(0); } else { B(1); C(0); }` (flag set in each arm, a second if on it that gets jump-threaded, the trailing call written in both arms). 0x10006bd0/0x100070c0/0x10007620/0x10007a80/0x100080b0 all matched. `bool done = f();` matched four; the fifth wanted the per-arm stores (`cmp al,bl` -> `test al,al`). Minimal 10-line repro files compiled with cl and read with llvm-objdump are a fast way to test this kind of theory.
- (tables) A `switch` whose out-of-range `ja` goes straight to the exit while the code after the switch still tests `st >= 0` (and no `or reg,-1` anywhere): `int st = -1; switch {..} if (st < 0) return; ...` jump-threads the -1 default edge into the dispatch and leaves the -1 store dead. `default: return;` instead moves the post-switch block to the end (0x1000cbe0, a behaviour fix too).
- (tables) Ghidra-gap "functions" of 2-3 bytes (`mov edi,edi` / `lea ecx,[ecx]`) and byte runs right after a switch function are alignment padding and jump/index tables of the function before them, already covered by its body size. Not code; leave them unannotated. A 1-byte `ret` after `_fpmath` in the table DLLs is the CRT's empty `_fpclear`; a 20-byte `push dtor; push n; push size; push arr; call; ret` is the atexit `$E` for a function-static array (`??_M` eh vector destructor iterator) followed by the out-of-line empty dtor.
- (draw) Packed-channel math whose original runs strictly one channel after another (one pixel register copied per channel, `mov ebx,edi; shr; and; sub; imul; sar; add; shl; or esi`) while ours hoists all the shifted copies up front and spills: write one statement per channel through plain `int c, t;` temps (`t = (pb >> 5) & 0x1f; c = (pa >> 5) & 0x1f; r |= (((c - t) * alpha >> 8) + t) << 5;`) instead of one big macro expression per channel. BlendAlpha 0x42c8a0 0.73 -> match.
- (draw) Gap-pass 16-byte `mov eax,ecx; xor ecx,ecx; mov [eax..+0xc],ecx; ret` referenced only by `push ctor` before the eh vector constructor iterator is the out-of-line inline `TBRect()` (`new TBRect[n]`); a folded `ret 8` sitting between a ctor and its `??_G` is that class's empty inline two-arg virtual. Annotate both with `// SYMBOL:` only (0x422f50 ??0TBRect@@QAE@XZ, 0x41ca80 ?Load@SnackAnimation@@UAEXPBD_N@Z), no body needed.
- (menus) `delete p` of a type with no dtor (TBPalette) compiles to a bare `push p; call delete` merged with the next cdecl pop (`add esp,8`); the original's `cmp; je; push; call delete; add esp,4` is an explicit `if (p) delete p;` (MainWndProc 0x4149d0 matched).
- (toolbox2) Loop over a struct array where the original keeps `lea edi,[esi+ecx*4]` (base without the field offset) and folds `+0xb8/+0xc0` into each access: index the member directly (`m_parts[part].m_image`), not through a `TBIScrollPart* p = &m_parts[part]` local (TBIScrollBar::Draw 0x450f80 matched).
- (toolbox2) Frame 12 bytes bigger than the scalars need, with only one of four union-rect values on the stack: the four were a struct local (`TBIRect u; u.x = 0; ...`), three fields promoted to registers; then the fallback's `u.y = fr.y; u.x = fr.x; m_imageY = ..; m_imageX = ..` order (y first) fixed the loads (SetImage 0x4515c0 0.86 -> 0.994).
- (toolbox2) A difference the original computes with both operands loaded per arm and ONE `sub` after the join is `m = horiz ? mx - x : my - y` (identical arm tails cross-jumped), not `m = ..; pos = ..; m - pos` (that sinks the sub past a later call); `int dir = c ? -1 : 1; Scroll(m_page * dir);` for setge/dec/and/inc (TBIScrollBar::Handle 0.958 -> 0.981).
- (toolbox2) Stack zero stores of a by-value element the original keeps before an inlined TBArray::Insert copy (ours DSE'd them): aggregate-init the local, `TBListString e = { 0 }; e.text = ..; e.data = ..;` (field-by-field zeroing, memset, a zeroing ctor and volatile all lose the stores; v14 0x452b90 0.972 -> 0.995).
- (toolbox_b) A frame with slots for all four fields of a RECT argument plus register-cached copies is a struct-copy local `RECT s = *r;` that is clamped and passed field by field, with the dest rect `RECT d; if (!scaled) d = s; else {..}` (TBWinBuffer::Invalidate 0x439630 matched).
- (toolbox_b) `switch (g_tbKey)` on the global instead of an `int key = g_tbKey` local frees a callee-saved register; two adjacent `return -1` tests merged with `||` fixed the block order (TBIEditButton::OnFocus 0x43b660 matched).
- (toolbox_b) A call result used as the first argument, where the original makes the inner call BEFORE the outer call's pushes, is `int snd = GetColor(2); TBSound_Play(snd, ..);` with a named temp (pushbtn OnEvent 0.887 -> 0.913).
- (toolbox_b) `cmp eax,1; jb skip` at a loop entry is `for (unsigned int i = 1; i <= (unsigned int)n; i++)`; an `int x = g;` initialised up front (not inside the arms) keeps a nested if/else-if from duplicating the global load in each arm.
- (toolbox_b) An escape loop whose `'\n'` arm jumps past the source `inc` (`mov [ecx],0xa; inc ecx; jmp test`) does not skip the escape letter: `if (*s=='\\') { s++; if (r||n) { *d++='\n'; continue; } } *d++ = *s++;` (TBStrings::Get 0.957 -> 0.982, and the behaviour of the original).
- (physics) A retry that the original compiles as `jmp rel32` to its OWN entry (5-byte jmp where a short one would fit = a relocated tail call, no loop, callee-saved pushes shrink-wrapped to their block): a direct self call becomes a rotated loop, but `void (__fastcall* retry)() = PollKeyboard; retry();` is constant-folded only after tail-recursion elimination and stays a tail jump (PollKeyboard 0x4083c0 matched; same behaviour).
- (physics) Four constant stores to consecutive global array entries that the original follows with `mov eax,[g]; cmp eax,ebx` (ours `cmp [g],ebx`): the stores were a `for (m = 0; m < 4; m++) a[m] = -1;` loop the compiler unrolled (PollJoysticks 0x408480, 209 -> 170 differing bytes).
- (physics) `g_table->m_camera->WorldToScreen(p)` on a global table wants the same `ToScreen(PBTable*, Vec3&)` helper as pbmap (g_table reloaded into eax at each call), and the camera fields read for a cross product through a `PBCamera* cam = g_table->m_camera;` local plus a named `Vec3 rel = pos - cam->m_pos;` (DrawBall 0x402eb0 0.937 -> 0.977).
- (physics) A slot-choice `if (l) { if (!(n&1)) A; else C; } else { if (n&1) B; else C; }` whose two C copies come out in swapped scratch registers: write it as one chain, `if (l && !(n&1)) A; else if (!l && (n&1)) B; else C;` (NewFlipper 0x404830 slot stores fixed).

## Wave 12 idioms
- (toolbox2_ui) Stack rects that each get their OWN slot (not shared across sibling switch cases) and whose fields are loaded h-first (`mov eax,[b+0x34]; mov ecx,[b+0x30]; xor edx,edx`) are by-address temporaries of a ctor struct, `b->FillRect(&TBRect(0, 0, b->m_width, b->m_height));`; a named ctor local keeps sharing (TBEditDlgProc 0x44fda0).
- (toolbox2_ui) Case-local char buffers that share slots in the "wrong" pair of regions: the buffer SIZES decide the packing; one `char buf[65]` (matching a GetDlgItemText 0x41) among `[64]`s reproduced the original's 0x44-byte region, and moving a later-read struct copy (`rgb = *(TBIColor*)&cc.rgbResult;` with field reads) put the remaining arrays in place (0x44fda0).
- (toolbox2_ui) A search loop whose exit falls straight into `return 0` and whose hit block sits after it, with the strength-reduced pointer compared signed (`jl`): `for (i = 0; i < 8; i++) if (id == tbl[i].id) goto found; return 0; found: ...` (a `break` + `if (i >= 8) return 0;` keeps an extra `cmp esi,8`; returning from inside the loop un-merges the shared tail).
- (toolbox2_ui) Byte fields of a 4-byte struct copy read as `mov ecx,[esp+x+1]; and ecx,0xff` (and the first field from the register that held the dword): write the conversion from the struct's fields after the copy, not with GetRValue/shifts on the COLORREF.
- (toolbox2_io) SOLVED callee-saved push placement (both directions): MSVC6 shrink-wraps a callee-saved register only when its region has ONE exit; a `return` inside the region (besides the final one) makes it push at function entry. Original pushes at entry where ours shrink-wraps -> turn a `break`/`goto done` inside the body into its own `return` (TBAtomLoad 0x44d400: loop `break`s -> `return count;`; ReadFormat2 0x44e7f0: `if (!b) { file.Close(); return; }`). Original shrink-wraps where ours pushes at entry -> merge the exits: `break;` to the shared tail instead of `Leave..; return;` in the loop (Stop 0x44b410), if/else with the fallback call written in both else arms and one `return` at the end (TBRelativePath 0x4568b0). All four matched; a 25-line repro with cl + llvm-objdump found it in one try.
- (toolbox2_io) Operand order of a canonicalised commutative sum of struct fields (`a.l - a.r - b.l + b.r` coming out with b first) follows which fields were referenced EARLIER in the function: four field stores `rc.left = r[0]; ...` before AdjustWindowRect fixed rc's fields first; a struct copy `rc = *(RECT*)r;` leaves them unreferenced and the written order wins (TBAvi::Play 0x44dba0 equiv -> match). Worth trying on other "every spelling canonicalises the same" residues (e.g. TBIWinEditButton::Create).
- (tables) A bool result kept in bl through a switch to a final `mov al,bl` (ours, with `bool r = false; switch {..} r = true;`, threads the constants into split returns; a `char r` gives `test; setne`): set `r = true;` at the end of EVERY case (before each `break;`), with the no-award paths still `goto done` past it. CheckAward 0x10002c50 0.913 -> match; same shape in 0x10004ac0 removed its i/msg/r permutation (only award/msg stack-vs-ebp left).
- (toolbox_a) A param slot that is stored UNCONDITIONALLY after `if (!w) w = f();` (`mov eax,[w]; cmp eax,0; jne L; call; L: mov [w],eax`) and later holds a derived value is a NEW local that MSVC puts in the dead param's slot: `int cx = w ? w : GetSystemMetrics(..);` then reuse the param for the result (`w = cx + extraW;`). A `const` init `extraH = 0;` hoisted to before the branches let edi serve as both zero register and extraH (TBWindow::CreateParent matched).
- (toolbox_a) A shared int subexpression held in a callee-saved reg (`mov edi,0xff; sub edi,esi`) where ours narrows to a byte temp: write `255 - a` out at each use instead of an `unsigned char inv` local (TBBlitGlyphAA8 matched). Byte HIWORD done in place (`shr edi,16` on the units reg) = `units = HIWORD(units);`, with LOWORD() written inline at each use (temp in ecx).
- (draw) Sign-select deltas the original computes with `mov ecx,w; cmp; jge; neg ecx; add [mem],ecx` and w/h living in memory/edi (ours: a callee-saved reg each, `d = w; if (c) d = -d; x += d;`): write `x += c ? -w : w;`. Then zero-init both locals before the first call (`int w = 0; int h = 0; if (..) w = f();`), take `int sw = r.w, sh = r.h;` locals for two ctor arg lists that load h first, and drop a block scope that only added an EH state store (SlideEffect::Start 0x423980 0.960 -> match).
- (tables) "Original keeps the FIRST copy of a cross-jumped tail" (if / else if / else whose last arm ends in `return;`, the shared tail after the chain): set a `bool hit` in every arm (true in the two scoring arms, false in the returning one) and put `if (!hit) return;` after the chain. Fn1000d370 0.782 -> match; the long-standing tables cross-jump residue (wave 4-10) was this shape.

## Rule (wave 12): build on higher-scoring variants
A behaviour-identical change that raises the score is KEPT, even if it introduces some new local difference
(e.g. an odd register reuse). Do not discard it as "accidental": it becomes the base for further attempts.
Save other promising variants under build/w<N>_<group>/ and run the permuter from them (apply the variant,
verify, permute), not only from HEAD's text. Only an actual score drop or a behaviour change is reverted.
Permuter now does beam search: `tools/permute.py MOD:0xADDR --time 120 --jobs 2 --beam 8 --seed-from build/w12_<group>/v1.cpp build/w12_<group>/v2.cpp`
keeps the 8 best distinct variants and branches from all of them; --seed-from adds your saved variants (full
copies of the src file with the function edited) as extra starting branches.
- (menus) Epilogue tail duplication after a final switch (each case gets its own pop/fs/ret copy) went away when a local with a dtor (TBRect, empty ~) had its scope closed before the cleanup code; PrefsAdvScreen 0x411390 0.955 -> 0.979. Side effect: the extra end-of-scope state -1 store gets CSE'd into an ebp constant. Not the original's exact shape (there r lives to the end and the state is still 2 at the delete), so treat it as a lead, not the answer.
- (toolbox_b) Rect clipping (`if (clip.x > r.x) {..} if (clip.w + clip.x < r.w + r.x) r.w = ..` x4) whose original loads clip.w before r.w and puts the sums in swapped registers: the code was a `static inline void TBClipTo(TBRect* c, TBRect* clip)` helper; operand order in the caller is canonicalised and changes nothing (TBIEditButton::Draw 0x43aeb0 0.975 -> match; same helper in TBButtonRedrawRect).
- (toolbox_b) A global the original reads back from a register at a join and reloads only on the paths that did not store it (`xor edi,edi; mov [g],edi` / `mov edi,[g]` at the join) is the global used directly, not a local copy `int r = g;` (pushbtn OnEvent: g_tbPushRepeat). Then the order of the snapshot locals (`bool isPush = ..; T* oldCapture = g; bool over = ..`) picks the register/stack map: a random search over declaration orders (0.5 s per verify) took it from 0.968 to match.
- (toolbox_b) A word-scan loop whose original keeps `1 - s` in a stack slot and builds `j` as `lea ecx,[edx+edi]`: the source indexes `s[i]` with an int (strength-reduced to a pointer, `j = i + 1` rewritten as c + (1 - s)), not a `const char* c` walker; a TBPoint passed by address shares its slot with that temp only if it is in its own `{ }` scope; and a member read twice (`m_scrollX`) instead of a local copy freed ebp (TBIEditButton::OnEvent 0.971 -> 0.999).
- (toolbox_b) A frame with one 4-int box's first field in a stack slot and the other three in registers (min/max then `x0 -= wide; ...; w = x1 - x0 + 1` NOT algebraically folded): the box was a struct local `struct { int x0, y0, x1, y1; } b;` (TBDirty::AddLine 0.866 -> 0.925).
- (physics) A struct filled through a pointer local (`PBCircle* tc = &f->m_tipC`) where the original stores only some fields through the pointer register and others f-relative (`[ebp+0x30]`): write those fields through the owner (`f->m_tipC.c.y = ..`) but keep at least one access through the pointer, or the early `lea` dies and everything shifts (NewFlipper 0x404830 equiv -> 0.996).
- (physics) Statement order of an independent counter update moves register choice: `g_joyMap[g_numJoys++] = i;` written before the struct stores gave g_numJoys the original's eax (PollJoysticks 26 -> 12 differing insns); FP dot-product term/operand order is fully canonicalised by 8447 (all 24 spellings byte-identical), so an operand-order residue there comes from elsewhere.
- (toolbox_b) Statement order inside a loop body or before a call drives scheduling and slot order; moving an independent statement (e.g. `x ^= *b;` above the pointer bumps in TBVolume::Hash, or `int start = 246;` below GetPaletteEntries in AddSystemColors) can raise the score without changing behaviour. Try every legal position for each independent statement.

## Wave 13 idioms
- (draw) A sum that takes a register the original does not use (`add edx,edi` where the original overwrites the dead local: `add edi,edx`): re-derive the operand from its source instead of using the local, e.g. `r.y + r.h / 2` for `h + r.y` (CSE'd back to h, but the allocator treats it as a new temp); ModeMessage::ModeMessage 0x420d30 matched with both SetRect sums written this way.
- (draw) A pointer local kept for a later store through it (`T* n = base + k; ...; pool->cur = n; n->f = 0;`) where the original copies the stored member to another register (`mov ecx,ebx; mov [ecx],0`): assign the member first and store through the member (`pool->cur = base + k; ...; ((T*)pool->cur)->f = 0;`); also moved a bool out of al/dl in the final `return !vis;` (TBClipSpans 0.954 -> 0.977).
- (physics) "All N orders tried" of a store run can still miss the answer if the tried set left out one statement: PollJoysticks 0x408480 matched only when the constant `present = 1` store moved too (id, present, rawX, rawY, x, y); a script that permutes EVERY independent statement of the block (720 compiles, ~6 min) found it. Constant stores in the run count, not just the loaded values.
- (menus) A local the original keeps in a stack slot (and whose slot sits below the other spills) where ours gives it a register for its first stretch and a high slot later: initialise it EARLY, live across the calls before its real use (`int size = 4;` before the two `new`s instead of just before the loop); the slot layout and the allocation of the loop that follows then match (PBWonScores::Exchange 0.984 -> 0.997; the early store itself is left over). Also: MSVC6 duplicates an EH epilogue into `jmp end` cases when it is small (3 pops) and not when it has 4 pops (25-line repro); PrefsAdvScreen's original has 3 pops and no duplicate, so it is still open.
- (toolbox2_ui) Four separate zero stores of a rect (`u.x = 0; u.y = 0; ...`) and a chained `u.h = u.w = u.y = u.x = 0;` compile to the same stores in the same order, but the chain (reverse field order) changes the register/operand order of later sums over those fields: TBIScrollBar::SetImage 0x4515c0 matched with chained inits of both rects (plus `!u.w || !u.h` test order), vDraw 0x4548b0 wip -> equiv with a chained clip init. Try the chain in all 24 orders when a rect's sums come out with swapped registers.
- (toolbox2_ui) The original keeping 0 in a callee-saved register (`xor edi,edi; mov [esp+x],edi` x4, `cmp eax,edi`, `push edi`) where ours uses immediates: `RECT r = { 0 };` -> four separate `r.left = 0; ...` stores, and an early `return n;` (n known 0) -> `return 0;`. Together they made v03 0x454d80 push edi at entry and use it as the zero register in both halves (match).
- (toolbox2_ui) A temp that holds a just-stored member (`int f = expr; p->m_frame = f; if (f != old ...)`) put the operands in swapped registers; storing the member and re-reading it (`p->m_frame = expr; if (p->m_frame != old ...)`) matched HitPart 0x451220 (equiv -> match).
- (toolbox2_ui) In an aggregate init, MSVC6 drops the dead stores of EXPLICIT initializers but keeps the implicit zero-fill stores of later-overwritten fields (`TBListString e = { 0 }`: flags store gone, text/data kept; `{ 0, 0 }`: only data kept). v14 0x452b90 needs flags/text/data kept: an all-implicit init, which C++ (no `= {}` in VC6) did not give; still 1 store off.
- (toolbox_b) Stack slots of an optimised function come out in a fixed order that declaration order and names do NOT change; a pair of int locals the original puts in the LAST slots (ours first) was a 2-int struct local (`struct { int x, y; } c;`): struct fields are created later. TBButtonNearest 0x43f9b0 equiv -> match (plus `h->x` read directly instead of an `hx` local, which flipped `add ebx,ebp`); TBDirty::AddLine end points as `struct { int x, y; } a, e;` fixed their slots too.
- (toolbox_b) Values the original computes into registers and stores late (`ecx`/`ebx` for two of four array stores, the other two updated in place in the midpoint registers) were assignments back into the existing variables (`a.x = (a.x - mx) / 4 + mx; mx += (e.x - mx) / 4; ... r[0] = a.x; r[2] = mx; ...`): a new web of an existing variable can take a fresh register (AddLine 0.925 -> 0.981).
- (toolbox_b) `if (A && B)` test order is kept: the original testing the cheap `t > 0` first, then recomputing `m_textCtl->m_text + m_selEnd` at each later use (no `c` local), matched TBIEditButton::Select 0x43c9c0. A call argument that the original loads into ecx (`mov ecx,[g+0xc]; push ecx; mov ecx,g`) instead of eax was read inside the inline wrapper (`TimerGetAuto(t) { return t->Get(t->m_autoReset); }`), TBIEditButton::OnEvent 0x43aa30 matched.
- (io_core) Search loop with a free-slot `break` and a best-so-far fallback (`idx = i; break;` / `bestIdx = i;` ... `idx = bestIdx;`): if the original spills nothing where ours spills `this`, try ONE index variable assigned in both arms (no bestIdx); behaviour is the same. Then a by-address local (`DWORD status`) that ours drops into a dead param slot gets its own slot when declared at an outer scope (TBSoundDeviceDirect::Play 0x44b0b0 0.954 -> 0.991).
- (io_core) `n = m; if (n <= 0) n = 1; t = n * t;` gives `imul sum,n`; the original's `imul n,sum` (product in eax, `this` loaded straight into ecx) is `t *= m > 0 ? m : 1;` (BonusCountDown case 5).
- (io_core) Strength-reduced IV over a struct array: the pointer is based on the field of the SECOND distinct field reference in the loop body, not the first (sample test then priority read -> base +priority; reading priority before the test -> base +sample but the load is then scheduled above the branch). Lead only; StreamPlay/Play still open.
- (tables) Two locals whose register/stack assignment is swapped (orig: msg in ebp, award on the stack): the allocator weighs SOURCE references, before cross-jumping merges duplicates. Four identical `award = 1000000;` arms that the compiler tail-merges anyway still count four times; writing the store ONCE (label in one case, `goto big;` from the other three paths) dropped award's weight and gave the original's allocation; which copy keeps the label also sets the branch polarity of the others (0x10004ac0 0.928 -> match).
- (tables) IV increment order at a loop latch (`inc edi; add esi,4` vs the original's reverse) follows the last statement of the body: a store through the array IV register right before the latch puts the other IV's increment first; a call last gives array-IV-first. Lead only (0x1000b6c0, TBL6A UpdateLamps still open).

## Scoring change (after wave 13)
verify.py's wip/equiv score is now half instruction names, half full instructions (registers, immediates;
stack offsets normalised, branch targets ignored). Register and stack-register progress now raises the
score; the old names-only score could not see it (GridCheck's register-faithful variant scored lower before,
higher now). equiv no longer means a fixed 0.99: it is "all names right", scored by how many operands are.
Scores from earlier waves' notes are on the old scale; re-verify before comparing. permute.py uses the same.

## Wave 14 idioms
- (toolbox_a) A loop-carried variable the original spills to a NEW stack slot across a block (and whose register goes to another value there) is assigned AFTER the block, with the block reading through the other pointer: `if (p[1] != '&') { ch[0] = p[1]; ... } s = p + 1;` instead of `s = p + 1; if (*s != '&') ...` (TBFontTextControl::DrawString 0x43e400 0.834 -> match; `s = ++p` before the block and `++p; ...; s = p;` both missed).
- (toolbox_a) Divisions the original issues before a run of `*p++ =` header stores (results kept in a dead param slot / a register across the stores) are params reassigned in place before the stores: `w = (w*4 + LOWORD(u) - 1) / LOWORD(u); x = x*4 / LOWORD(u);`, then the stores, with `u = HIWORD(u);` placed after the first two stores (its position picks which register keeps u vs LOWORD(u)) (TBMakeDialogTemplate 0x435830 0.853 -> match).
- (io_core) x87 operand order of `o.x + x` in an inlined vector operator+ can differ PER COMPONENT (x right, y/z swapped) when the accumulator was built by an inline ctor `PBVec3 c(0, 0, 0)`; zero-initialising it field by field (`PBVec3 c; c.x = 0; c.y = 0; c.z = 0;`) made all three follow the original. A scale the original does as `fld st(0); fmul [mem]` (scalar first) is a FLOAT parameter (`operator*(float)`), not double: MSVC passes the unrounded x87 value into the inline, so no fstp appears (Center 0x4254f0 matched).
- (io_core) An outer loop whose back edge jumps past the inner pointer's init (`jl` to `mov edi,16`, not to `mov esi,base`) means the pointer walks on through ALL outer iterations: `g_a[n][j]` indexed by both loop variables (MSVC merges the contiguous IVs). Our source had reset it per iteration — a behaviour bug (NewGame 0x425a40 reseeded only player 0's RNGs).
- (physics) x87 operand order of a per-component sum over a scalar-replaced Vec3 LOCAL follows the source reference weight of its fields: in `m_pos = v + m_pos` only the y term had v loaded first (x/z of v were referenced elsewhere, `v.x = ..`, `v.z -= ..`; v.y never); any extra source reference to v.y, even a no-code `(void)v.y;`, flipped it (MoveBalls 0x402a70 equiv -> match). Member fields (this->m_vel.z) do not respond this way; there the order of earlier member stores moves it.
- (physics) Vector helpers that compute all components into float locals before building the result (`float x = ..; float y = ..; float z = ..; Vec3 r; r.x = x; ...`) schedule differently from `r.x = a.x - b.x;` and from the in-place by-value form: SegmentsCross 0x406510 0.649 -> 0.780 (SubF), DrawBall 0x402eb0 0.904 -> 0.915 (CrossF). Try this shape whenever a Vec3 op's fadd/fsub/store order is off.
- (draw) Two terms that use the same cast (`(unsigned int)c >> 10`, `(unsigned int)c >> 5`) are CSE'd into one long-lived converted temp, which moves other values to different registers. Giving the terms different casts that still produce `shr` (`(unsigned short)c >> 10`, `(unsigned int)c >> 5`) removes the shared temp. TBBlit16ZT went from wip to equiv (sar -> shr fixed).
- (draw) If the original copies a float field as an int dword (`mov ebp,[s.x]; mov [s0.x],ebp`) after the other fields, and later reuses that register for `*out = s0`, write that one field as a bit copy, `*(int*)&s0.x = *(int*)&s.x;`, after the y/z copies. `float sx = s.x` goes through the FPU, and a struct copy keeps all three fields in registers. A `fcom` scheduled before the `fst [p]` it depends on is `float v = expr; *p = v; if (*p >= k)`. Both together: PBMap::DrawCircle 0.864 -> 0.911.
- (toolbox2_ui) Dead zero stores of a stack struct that survive for SOME fields only (orig zeroes flags/text/data, not height, and the copy later stores constant 0 for flags/height): `memset(&e, 0, sizeof(e)); e.flags = 0;` then the real field sets. memset stores survive only for fields that are written again afterwards (text, data, and the redundant flags); never-rewritten fields are constant-propagated and their stores dropped (TBIStringListBox::v14 0x452b90 match).
- (toolbox2_ui) `mov dx, word [field]; mov dword [slot], edx` (word load, DWORD store) is a `short` local in its own `{}` block sharing the slot of an int temp in an earlier block: `{ int v = ..; Write(&v, 4); ... } { short s = (short)m_repeat; Write(&s, 2); s = ..; } { for (..) { int v = ..; } }` (TBIScrollBar::Save 0x451110 match; one function-scope int with `*(short*)&v` gives the word store).
- (toolbox2_ui) Wave 12's "field referenced earlier wins the canonical sum order" applies to members too: `(r.top - r.bottom + h)` came out `h - r.bottom + r.top` because h was read earlier as a CreateWindowEx argument; reading it there through a local (`int ch = h;`, as the code already did for w) fixed it (TBIWinEditButton::Create 0x44f350 match).
- (tables) Two struct locals whose stack slots are swapped (each sharing the slot of a dead by-value operator argument copy): slot preference follows the source reference count, and stores that the compiler tail-merges still count. `hi.x = d.x > 0 ? a : b; lo.x = c;` -> the three-way chain `if (d.x < 0) {hi; lo} else if (d.x > 0) {hi; lo} else {hi; lo}` (lo written in every arm, code identical after cross-jumping) gave lo the original's slot; Car::Blocked 0x10001a10 equiv -> match. A 30-line harness (struct deriving from the real class, variants as extra methods, cl + llvm-objdump) tests a variant in 0.1 s.
- (tables) A pointer local the original keeps in a callee-saved register (`lea ebp,&arr[car]`, one use after many calls) that ours folds into `[esi*4+arr]`: it needs a second use; `if (st >= 0 && frame)` (always true) reproduces every register and leaves one extra test (Fn1000cbe0 0.962 -> 0.982). The real second use is still unknown.
- (tables) Latch increment order of two IVs: in a 10-line repro, a fixed-address store or a __fastcall pointer call as the last instruction before the latch gives array-IV-first, a store through the array IV gives counter-first (SetLights 0x100010b0 shape). Does not carry over to Fn1000b6c0/UpdateLamps (their predecessors are identical in both builds). Lead only.
- (toolbox_b) Lead, unsolved: TBButtonRedrawRect 0x440180's original tests `cmp [eax+0x3c],ecx` and reloads `b->m_buffer` after the `TBRect clip` zero stores, where ours CSEs it into ecx (and the zero register becomes edx). A `*(TBBuffer* volatile*)&b->m_buffer` test on the wave-13 text (`h->m_buffer == b->m_buffer`) gives 0.910 -> 0.982 with every later register right (wave 14 kept `b->m_buffer == h->m_buffer`, 0.913, which is 0.975 with volatile: revert it once the reload is solved); still needed: a non-volatile shape that blocks the CSE (tried: early returns, nested ifs, bool temp, ternary buffer local, casts to TBHotspot*, struct/array/memset clip, decl order).
- (toolbox_b) TBButtonNextTab 0x43f7a0: `int back = flags & 4; while (!back) {..} ... while (flags & 4) {..}` (local in loop 1, expression in loop 2) is the first form that scores above the two-expression version (0.732 -> 0.736); the original's bottom-of-loop `test ebx,ebx` re-tests are still threaded away.

## Wave 15 idioms
- (tables A) Latch order of a strength-reduced array IV vs a kept `n = j + 1` counter (orig `add esi,4; inc edi; lea ecx,[edi-1]; cmp ecx,10`, ours `inc edi; add esi,4`): the arrays were indexed through the derived counter, `a[n - 1]`, not `a[j]`. An IV derived from n is emitted before n's increment; IVs derived from j come after it. Compiler version (8168/8447/8799/5.0) is irrelevant. Fn1000b6c0 0x1000b6c0 0.996 -> match. TBL6A UpdateLamps: `int id = j + 100;` with lamp/want/tick as `[id - 100]` gives the original's latch order (want IV, counter, rects IV), but then MSVC builds a second 4*id IV and spills id (0.84): the right shape for that one is still open.
- (toolbox_b / wave 15 B) TBButtonRedrawRect 0x440180: the reload the original needs is on the CALL side, not the test: `(*(TBBuffer* volatile*)&b->m_buffer)->GetClipRect(&clip);` with a plain `if (b && b->m_buffer)` test and the wave-13 loop order `h->m_buffer == b->m_buffer` is a byte MATCH (volatile on the test only: 0.982). Kept with a DECOMP note (behaviour-identical read; revert if a natural shape turns up). Non-volatile shapes that all compile identically to HEAD (0.910 with h-first): inline free/member helpers for the test or the GetClipRect call (incl. a cpp-local derived class), `TBHotspot*`/reference/`int*`/`void**` views of the field on either side, `TBBuffer* buf` local after clip, clip at function top (MSVC sinks the zero stores past the test anyway), `TBRect clip = TBRect()`, zeroing via pointer/inline helper, clip in a wrapper struct, a FindDrawn(id) inline, `b && b->m_buffer && b`. MSVC6 CSEs the field load across inlining and direct/indirect stores to address-taken locals.
- (menus / wave 15 B) UpdateMain/ScoreMarquee: ours' `xor ebp,ebp` after loop 1 restores the function-wide zero CSE register (the h<=0 jump lands past it in both builds); the original coalesces row with it (row in ebp, py in ebx), ours copies it into ebx (`xor ebx,ebx`) and gives py ebp. No effect from 72 combinations of row decl/init position x py decl x latch order/position x inner init order x for/while, nor reusing loop 1's i/y/j/x, `row = col = 0`, `row = j`; 60 s permuter: no gain. Still open.
- (core / wave 15 C) `[iv + base]` where the original has `[base + iv]` in a strength-reduced loop over a member array (`TBFree(m_wires[i].m_28)`, `mov ecx,[eax+ebx+0x28]`): read the array through a reference local, `PBWire*& w = m_wires; ... w[i].m_28` (still reloaded each iteration). In a 5-line repro the operand order flips with the struct layout (IV first whenever the count or the array pointer sits at offset 0), and index/pointer/cast/unsigned/helper spellings are all canonicalised; the reference (or a `PBWire* w = m_wires;` copy inside the loop body) is what gives base first. PBTable::Free 0x401540 equiv -> match. Repro harness: scratchpad/w15c/cc.sh (cl + llvm-objdump of a scratch .cpp).
- (core / wave 15 C) A constant whose value equals a live variable can stand for that variable in the source: FloorPoint 0x407b10's x87 operand order in a later dot product (`fld vel.z; fmul n.z` vs the original's `fld n.z; fmul vel.z`) flipped when `m_vel.z = -6000.0f` was written `m_vel.z = -best` (best = 6000.0f at that point; same code, one more source reference to best). equiv -> match. When a weight/symbol-order residue survives every spelling of the expression itself, look for constants in earlier statements that the original may have written as a variable.
- (core / wave 15 C) Tried, no gain: FindChunk 0x44d8b0 `first:` block: `if (false/sizeof/!1)` wrappers (same as `if (0)`, block goes to the loop's end), a never-set local `if (never)` (0.901), bare label / `{}` block / label inside `if (lv == 0)` (block is pulled up behind the `jle`, frame 0x2c, 0.768-0.913), goto-based inner loop (block lands in the right spot, but the level-up becomes its own rotated loop and the register map changes, 0.768). ClosestPoints 0x406c80: o1 via a temp / reference / swapped AddPts args / named scale, (void) refs after o1; permuter 60 s (2232 variants): no gain.

## Wave 16 idioms
- (toolbox_b) Tried, no gain (all canonicalised to identical code): TBIButton ctor 0x43fb90 `m_frame = m_firstFrame + (m_70 ? n-1 : 0)` as operand-swapped, `off` local, `: 0u`, `: m_70` (equal-variable idiom), static-inline helpers (whole sum / offset / setter); colour loop as pointer IV, countdown, unsigned i, scoped int/unsigned read temp (a scoped `short` adds a slot: worse). TBIPushButton ctor 0x440500 this/&m_push esi-edi swap: `T& p = m_push`, `T* p = &m_push`, `unsigned int& style` all identical. UpdateFrame 0x440c70: orig spills `a` (target frame) to a 6th stack slot; `a +=` forms, switch on m_70, `(void)&a` all no change. NextTab: `while (back)` in loop 2 is worse (0.675).

## Wave 16 idioms
- (toolbox2_ui) tools/udiff.py can show a fake `mov [esp], R` vs `mov [esp+0x24], R` diff when a
  relocated immediate store's bytes overlap the mask regex (the slot is the same). Before chasing a
  slot difference, dump both disassemblies (scratchpad/w16_tb2ui/dump.py) and `diff` them.
- (toolbox2_ui) Dead zero stores of two stack rects: their relative order (one field of r before the
  other rect's chained init) still moves the register allocation slightly (vDraw 0.941 -> 0.943);
  score all interleavings with a script, not just each rect's own order.
- (toolbox_a) A constant the original stores to a stack slot BEFORE an unrelated call and reloads after a conditional overwrite (`mov [esp+x],0xf6; ...call...; mov [esp+x],0xa; mov eax,[esp+x]`) is a local initialised before the call (`PALETTEENTRY stock[256]; int start = 246; GetPaletteEntries(..);`); written after the call, MSVC keeps it in a register as `mov eax,0xf6 / mov eax,0xa`. Aligns AddSystemColors 0x43a0d0 instruction-for-instruction (slots still swapped, so not kept).
- (io_core) A loop counter the original keeps in a DEAD PARAM SLOT (`mov [esp+path],eax` / `dec eax` /
  store back) while ours gives it a register and spills another local to a new slot (frame +4): look for
  an address-taken read temp (`unsigned short v; Read(&v, 2)` x3) that already sits in that param slot.
  Giving each read its own `{ unsigned short v; ... }` block frees the slot for the later counter; the frame
  then matches (ReadFormat1 0x44e420 0x4c -> 0x48, 0.925 -> 0.930). Wave 4's per-use block idiom, applied to
  a temp whose slot a LATER local needs.
- (io_core) Scratch copies under scratchpad/ do NOT get config/flags.json's per-folder flags: toolbox
  files compile with /GX there and score differently. Set THRILLRIDE_FLAGS to the folder's flags
  (e.g. `/nologo /c /O2 /W3 /MT /DWIN32 /D_WINDOWS` for src/toolbox2) when diffing a scratch copy.

## Wave 16 idioms
- (physics) Negative result worth knowing: pb3d's one-slot "int store before/after fsubp" residues do not move with
  /Oa, /Ow, /Ob2, /Op (all worse) or toolchains 9044/5.0 (worse). Don't spend time on flags for that shape.
- (physics, lead) A local with a ctor that takes precomputed int locals (`TBRect r(x, y, rr, rr)`) keeps the three
  `_ftol` results in callee-saved registers and stores them after the last ftol (original DrawCircle shape);
  plain stores, POD structs and aggregate inits let the scheduler store each result immediately. If the original
  has no EH frame, look for a dtor-less type with a ctor.

## Wave 16 idioms
- (tables) Permuter hint, NOT applied (not faithful): Fn1000c8f0 0x1000c8f0's case 7..11 else-arm keeps its own
  v18438 store (the original's un-merged `xor edi,edi; mov [esi],edi; jmp end`) only when the store is not the arm's
  last statement: `g_ts.v18438[i] = fr; fr = 0;` (stores the OLD fr, then zeroes) gives 0.929 -> 0.936 (differing
  insns 170 -> 102), but the stored value differs from the original's 0. So cross-jumping of that tail is what
  blocks the original's layout; a faithful form that also ends the else-arm with a non-store statement is the lead.
- (tables) Tried, no change (identical code or worse): UpdateLamps 0x10002240 `for (j = 0, id = 100; ..; j++, id++)`
  and a separate `id++` at the end of the body (j + 100 replaced by id; 0.990, same code), with rects[id - 100] (0.986),
  `tick[j]++;` split from the test, `int j` at function scope, `ScrRect* r` in the hit block; permuter 60 s seeded
  with those: no gain. Car::Advance 0x10001770: d as field-by-field stores (0.58), float locals (0.57), Vec3 copies of
  both ends, `d = ...` assign, pts[i] indexing (0.67-0.74), pos as `d * f + p->pos`, named scaled temp, `Vec3 q = p->pos`:
  0.984 or worse (pop scheduling unmoved). Fn10007cd0 0x10007cd0 idx preload: `else { idx = 0; }`, `else idx = idx;`,
  `idx = 0;` after the if, `int i = idx` + reassign inside, `|| idx < 0 && 0` in the test, the body as a static inline
  helper called under the test (or with the test inside it): all 0.964; permuter 60 s: no gain.
- (draw) A difference stored in a named local that is reused later (`int d = top - first; if (d > 0) skip = d;` with `d` reassigned in the loop below) put top/first in swapped registers (esi/eax); writing the difference twice with no temp, `if (top - first > 0) skip = top - first; else vis = true;` (loop keeps its own `int d`), gave the original's allocation. After that the only residue was store order of the zero inits: moving `int skip = 0; bool vis = false;` above the clip loads matched (TBClipSpans 0x41b4b0 wip 0.944 -> match). An earlier 840-order sweep with the `d` local had found nothing: re-run order sweeps after a register fix, and print results as you go (a 550 s sweep killed by timeout printed nothing).
- (draw) An else arm that ends in the same call as the code after the if/else chain (`else { m_queue.Append(mp); return; } m_queue.Append(mp);`) gives both copies but with the vtable temps in swapped registers; dropping the else arm so that the plain case falls through to the one shared call (`else if (f & 0x400) { ...; if (inserted) return; } m_queue.Append(mp);`, same behaviour) is 0.972 -> 0.996: everything matches except that the original also has a second copy of that tail block. AddMessage 0x41d6c0, still equiv.

## Wave 17 idioms
- (palette, 2 matches) When stack slots or registers are wrong, check each ACCESS: pointer local vs
  direct member-array index (`hi->peRed` vs `m_entries[246].peRed`) can be chosen per access, even per
  field. Pointer locals let MSVC reuse a load (changing register pressure and slot order); direct
  indexing forces a re-read. AddSystemColors' slot swap and operator=='s latch order both came from this.
- (pbmap, 0.911 -> 0.958) Values the original keeps in registers past a push, in a function with no EH
  frame: `T r = T(args);` with a destructor-less type whose ctor does the conversions (and a hand-written
  copy ctor for store order). TBRect's empty dtor adds an EH frame.
- (draw, negative) ~EffectSequence is not fixed by the ListIter ctor; FillRect's lea operand order is set
  by MSVC's variable order, not by expression spelling (see docs/agents/pbdraw.md).

## Tools (wave 17)
- Scratch copies compile like the real file now. verify.py, udiff.py, permute.py (and diff.py, through
  verify.compile_one) take a file outside src/ and pick its flags + quoted-include folder from its
  origin src/ file, first match wins: `--flags-from src/<folder>/x.cpp`, `$THRILLRIDE_FLAGS_FROM`, a
  `// FLAGS-FROM: src/<folder>/x.cpp` line in the first 40 lines, or the ONE src/ file with the same
  name (so `scratchpad/me/tbpalette.cpp` just works). No origin found: default /GX flags plus a note
  on stderr. `$THRILLRIDE_FLAGS` still overrides everything. Scratch runs only print: they write no
  build/verify json (progress/dashboard never see them); objs go to build/obj/_scratch/.
    .venv/bin/python tools/verify.py scratchpad/me/x.cpp --flags-from src/toolbox2/tbbfile.cpp
- udiff.py masks only the operand a relocation covers (displacement or immediate), so
  `mov [esp+0x24], R` no longer shows up as `mov [esp], R`. It also drops alignment padding and the
  fs:[0] EH-prologue reloc. On the 2040 matching functions false alarms went 387 -> 55; the 55 left
  are switch jump tables after the code (trim them with CUT=<hexaddr>).
- `permute.py --regs`: mutations that move register/slot allocation and keep behaviour
  (tools/permute_regs.py): add/remove `(void)x;` (locals, params, fields); split a reused temp (write
  its expression at each use; a later reassignment becomes a fresh block-local declaration);
  introduce a temp for an expression written twice; move constant inits / bare declarations among
  the statements around them (zero-init order sweeps); `a = b = 0` <-> separate inits; hoist a block
  local to function scope or sink a function-scope declaration into the innermost block that uses it;
  `T*& r = m_arr` reference locals (the type comes from the member's declaration in include/);
  `int n_i = i + 1; a[n_i - 1]` index rewrites. Ranked by verify.py's register-aware score, like the
  default mode. Use it when the instructions line up and only registers/slots/store order are wrong.
  `--file scratch.cpp` permutes a scratch copy (flags as above; a match is written into the scratch
  file, never into src/):
    .venv/bin/python tools/permute.py --regs PINBALL:0x0041b4b0 --time 60 --jobs 2
    .venv/bin/python tools/permute.py --regs --file scratchpad/me/x.cpp PINBALL:0x0041b4b0 --time 60 --jobs 2
  Tested on two cases already solved by hand, starting from the pre-fix text: TBClipSpans 0x41b4b0
  (wave 16, wip 0.944) matched in 40 / 42 / 118 variants (3 seeds, a few seconds each); the default
  mutations got nothing in 4333 variants / 120 s. PBTable::Free 0x401540 (wave 15, equiv 0.990)
  matched in 6 variants through `PBWire*& r_wires = m_wires;`. As always, read a permuter match before
  keeping it: the rewrites are checked by regex, not by a C++ parser.

## Tools (wave 18)
- permute.py is ~4-6x faster per worker. With 2 workers, --regs on the three benchmark targets:
  tbbutton 0x43f7a0 18 -> 73 variants/s, FollowWire 0x407fc0 19 -> 83, part2 0x1000c8f0 14 -> 70.
  Where it came from: (1) cl.exe runs with a private empty TMP and PATH = its BIN dir. wibo lists every
  directory cl looks in, and /tmp has 10k+ entries: a trivial compile went from 77 ms to 8 ms. verify.py
  got the same fix; a full-tree verify is unchanged, 2045 match. (2) A function-isolated TU: every
  other annotated body is removed, with line numbers kept. Free functions keep their declaration;
  inline/template/naked functions and callees the target names keep their bodies. Compile time drops
  ~2-5x on big files (part2: 69 -> 14 ms). Tested on all 69 non-matching and 400 random matching
  functions: 432 give identical bytes + relocs. Two do not (a destructor's EH state, a jmp into an
  identical function) and one does not compile. Each run compiles its base both ways and silently
  uses the whole file if they differ. A match is always re-checked in the full file before it is
  written. (3) Mutation and scoring run in the workers, and scoring is 2.5x faster with the same values.
  (4) Variants are deduplicated after whitespace normalisation, within a run and across runs
  (build/permute/cache.sqlite; `--no-cache` turns this off). A re-run of the same target skips the
  ones it already knows. (5) Scratch files go in /dev/shm (no measurable gain, kept).
  Batching several variants into one cl run (`--batch N`) works, but the default is 1. After a
  compile error, cl (with /Yu) mis-parses the following files and usually crashes, so the batch must
  be rerun. With the 10-40% of variants that do not compile, that cancels the gain.
- `--jobs` defaults to the free cores (cores minus load average). With several targets they run side
  by side, `--per-target` workers each (default 2), instead of one at a time:
    .venv/bin/python tools/permute.py --regs PINBALL:0x... PINBALL:0x... TBL6MAIN:0x... --time 120
- Behaviour fixes. Every variant passes permute_regs.guard:
  - nothing is inserted under, or moved into or out of, a brace-less if/else/for/while;
  - with --regs, the call sequence (order, count, nesting) is the same;
  - with --regs, no store to a member, global or memory location is dropped or added, and no
    `x;` or `x = x;` statement is left behind.
  Statement swaps and moves (both modes) need permute_regs.independent: no calls, no data dependence,
  no write that may alias the other statement's memory. Named fields that differ never alias;
  anything through [] or * may. Pointer arithmetic like `p += 8` and reference locals count.
  Declarations are detected strictly, so `m_dirty = 1;` is no longer split into `m_dirty; y = 1;`.
  Temps are inlined only when side-effect free and never into a loop. A split temp is never carried
  into a loop or across case labels. `(void)x` stays in x's block. A declaration is sunk into a block
  only before an unconditional assignment there. Validated as in wave 17: TBClipSpans 0x41b4b0
  matched in 85/264/93 variants (seeds 1-3, 1-2 s each), PBTable::Free 0x401540 in 17/18/19.
  Still: read a match before keeping it.
- A scratch file whose flags origin cannot be found is now an ERROR in verify.py, udiff.py, diff.py
  and permute.py; before, it silently used the /GX default. Fix it with `--flags-from src/<dir>/x.cpp`,
  `// FLAGS-FROM:`, or $THRILLRIDE_FLAGS.
- Best variants go to build/permute/<MOD>_<addr>.<file stem>.<pid>.best.cpp, so two runs on the same
  function no longer overwrite each other. <MOD>_<addr>.best.cpp is a symlink to the latest one.
  results.jsonl rows also give `best_file`, `cached`, `isolated` and the elapsed `seconds`.

## Wave 18 idioms
- (physics) Check every --regs best variant for reads before writes: GridCheck 0x407740's 0.852 -> 0.862
  came from `Vec3 first = verts[*p]; p = poly;` with p hoisted to function scope (reads a stale p). The
  faithful spellings (`verts[*poly]`, `poly[0]`, p hoisted and assigned first) all stay at 0.852.
- (physics, negative) Don't repeat: ClosestPoints 0x406c80's o1.z store / fmul swap is unmoved by a
  precomputed t2 or numerator, a copied p2, or `c.z * u1.y` as a temp. FollowWire 0x407fc0: all 36 orders of the
  two `left -= len` / m_wireSeg / m_pos arms are <= 0.910 (ours hoists the common fsub and keeps &b->m_pos
  in edx across the loop; the original rebuilds the lea in each arm and keeps p1.y in ebx); const-ref /
  float-local / field-wise `d = t - b->m_pos` are worse. GridCheckBall 0x4071b0: default-first switch,
  poly code after the switch with continues, if-chain: all worse (0.885 / 0.713).
- (io_core, negative) Read every permuter .best.cpp line by line. In wave 18, 4 of the 6 "improved" bodies
  changed behaviour: an `else (void)x;` put in front of a statement turned it unconditional
  (ReadFormat1 0x44e420), `yy; y = sp.s.y + y;` overwrote a parameter (DrawSpans), `s_bcShown;` dropped a
  store (BonusCountDown), and `(void)ch->lock` added a volatile read (Direct::Play).
  .best.cpp is just the function body: diff it against the body, not against the whole file.
- (io_core) A score gain from reordering plain stores can come from how the diff lines up, not from
  being closer. EndBall 0x426cf0 went 0.851 -> 0.868 with `bonus = 0` moved after score/negScore, but
  the original stores +0x60 (bonus) first, as HEAD does. The real residue is the register rotation
  across repeated `g_curPlayer->` reloads (orig edx,eax,ecx; ours one step behind). Kept HEAD.
- (io_core) TBSoundDeviceDirect::Play 0x44b0b0 / Stream::Play 0x44c950: the original's voice-steal
  loop walks a pointer based on `.sample` (+0x48) and reads priority as [p+4]. Ours bases it on
  `.priority` (+0x4c). Direct::Play also has a separate bestIdx register (`idx = bestIdx` in the
  steal path). Adding bestIdx alone grows the frame by one slot (0.919 -> 0.807). Pointer local,
  assignment inside the condition and statement order inside the if all leave it unchanged.
- (io_core) The permuter needs a scratch file with the src file's name (or --flags-from).
  `--file scratchpad/x/d2.cpp` quietly used the default /GX flags for a toolbox2 (no /GX) function.
- (io_core, negative) Don't repeat these. CryptRead 0x42c480: the original keeps a separate
  `test ebp; je` for the checksum failure and jumps into the shared delete. A success-inside checksum
  if, a success-inside tail if and a goto fail label all compile the same as HEAD or worse (goto 0.913).
  FindChunk 0x44d8b0: the `first:` block belongs right after the level-up `continue`. It stays at the
  end whether the label goes inside that if, in an if(0) after it, or after the plain-chunk block.
  ReadPacked 0x457f30 (edx vs ecx for pbuf in case 3): a cast store or a break into the shared tail don't fix it.
  NewGame 0x425a40: the loads of g_numPlayers and g_47c06c are scheduled late in the original. memcpy for the
  struct copy and g_gameSettings+0x10 for g_47c06c change nothing.
- (tables, negative) Permuter `.best.cpp` for TBL6MAIN 0x1000c8f0 (0.929 -> 0.936) only gains through
  `g_ts.v18438[i] = fr; fr = 0;` in the case 7..11 else-arm (the wave-16 unfaithful store); its n_i / (void)
  rewrites are score-neutral. Not applied. Check a `.best.cpp` by ablation (drop one rewrite at a time)
  before trusting it: most rewrites in a winning variant are passengers.
- (tables, negative) 0x1000cbe0's kept `lea ebp,&v18438[car]`: frame used in a second null test
  (`st < 0 || !frame` -> same extra test), frame[-12] for the v18408 reads (0.962), frame hoisted to function
  scope (0.955), and the final store duplicated into both arms of the time check so a cross-jump could
  merge them (0.89, not merged). UpdateLamps: 5 more spellings (function-scope hit, `int* const` want ptr,
  const cur, split GetBall decl, `hit != false`) all 0.992; `--regs` 300 s / 6041 variants: no gain.
- (toolbox_b) Permuter bug pattern, 3 of 4 toolbox_b bodies: a plain member assignment `x = y;` gets
  rewritten as `x; <other> = y;` (`m_dirty; y = 1;` in TBIButton 0x43fb90, `stop; p = p;` in NextTab
  0x43f7a0), and TBIPushButton 0x440500's best simply dropped `m_type = 0xc` from case 1. Rejected all.
  The bug is still a lead by ablation: for 0x43fb90, any store of 1 to a field the file branch later
  overwrites (x, y, m_tabOrder) instead of to m_dirty makes the rest identical (equiv 0.982). So the
  edx/eax/ecx choices at the end depend on that early never-killed store. No faithful spelling found
  (ptr/ref/inline helper/volatile/true/moved 4 places/`(TBHotspot*)this->`, ternary in 9 shapes).
- (toolbox_b) UpdateFrame 0x440c70 0.715 -> 0.794 via the --regs best (m_firstFrame re-read instead of a
  `first` local, b declared before span, a `t_style90 = style & 2` temp). Without t_style90 it is 0.706.
  The temp is a stand-in (extra stack slot, the original tests dl,2 directly); kept with // DECOMP.
- (toolbox_b, negative) TBIPushButton ctor 0x440500 is only a this/&m_push esi<->edi swap: a
  `TBIPushState* p` / `TBIPushState&` local or an `unsigned int* ps = &m_push.style` don't move it.
- (toolbox2_ui, vDraw 0.943 -> 0.989 equiv) Zeroed local rects: aggregate init `T r = {0, 0, 0, 0};`
  allocates registers differently from per-field or chained `a = b = c = d = 0` stores, even though
  the stores look the same. Try it before sweeping store orders.
- (toolbox2_ui, DrawItem 0.774 -> 0.944) When the original keeps a loop value in a *parameter's*
  stack slot (`[esp+0x78]` = x's slot) and ours in a register, write the loop variable as the dead
  parameter itself (`x = m_text->m_x; ... x += cw;`). That alone changed nothing, but it let a
  later --regs run take the score from 0.79 to 0.94. Masking a saved value right where the original
  does (`tf &= 0x81;` next to the store, not at the use) is also visible in the code.
- (toolbox2_ui, negative) Permuter .best.cpp for DrawItem / DrawString had rewrites that change
  behaviour: `x = ...` in place of `tx = ...`, two `m_flags` updates swapped, two GetBitmap calls
  swapped (the original calls them in source order). Read every hunk before applying one.
- (draw, 2 matches) Stack-slot order of int temps spilled for `fild`/`fiadd` follows the expression
  TREE, not the emitted code: `r * t + from[i]` and `from[i] + r * t` compile to the same instructions,
  but only the second gave the original's slots for range/from/to (GlowEffect::Update 0x422b00, the
  --regs best (0.989, odd `n_i - 1` index mix) -> match with plain `from[i] + range[i] * t` /
  `to[i] - range[i] * t`, no locals). When only slots of conversion temps differ, try operand order of
  every `int OP double` term.
- (draw) Two copies (c, d) landing in swapped registers inside one loop of a two-loop function: the
  shared variable was declared ONCE at function scope next to the others (`unsigned short r, g, b, d;`,
  assigned `d = *dst;` in both loops); block-local `unsigned short d = *dst;` in each loop gave the swap
  (TBBlit16ZT 0x41b7c0 equiv -> match; the --regs permuter found it as `unsigned short d;` + a `(void)d;`,
  the `(void)` is not needed). Hoisting only the second loop's d does not do it.
- (toolbox_a) TBFont::DrawString 0x436200 0.948 -> 0.950: applied the --regs best's one real change, which is
  faithful: in the y-clip arm `h += gy - clip.y;` before `sy = clip.y - gy;` (independent stores). Its other
  rewrites were a split `dst` declaration and extra braces, both score-neutral. The residue is unchanged:
  gy/dst slots are swapped (orig gy 0x10, dst 0x14). The original's y-clip arm compiles to exactly the
  x-clip arm's shape, so the source order of that arm is not the cause.
  Don't repeat: `h -= sy` (0.951, different code, not the original's shape), gy declared before gx (0.931),
  `clip.y + clip.h - gy`, `h + gy >`, dst operand orders / parenthesised, dst declared at function
  scope, `pitch` local, `(void)gy`, m_glyphs[*s] instead of g-> for x/y/h/w/src fields (0.67-0.88),
  dst/dstSkip inlined into the blit calls (0.52-0.61), and 90 s of --regs on top.
- (toolbox_a, negative) No gain this wave from --regs 120-150 s (2000-3400 variants each, new seeds) on
  DrawFrame 0x431af0, AddLine 0x4422e0, Hash 0x432450, FindFile 0x433010, TBStrings::Get 0x437440.
  Hand tries, don't repeat. AddLine: a/e as separate structs, e declared first, r[4] at block top or
  function scope, `(void)&b`, every order of the quarter-point statements (identical code: the scheduler
  canonicalises them). Hash: all 24 declaration orders of sum/b/w/x (best = HEAD 0.945), `x = x ^ *b`,
  x^= before sum+=, a constant `w` indexed by `w[b - buf]` (0.805). FindFile: `(void)&name`, a
  `const char**` view of name, a name copy, path declared in the loop, while / do-while (0.786), i at
  function scope. Get: d as an index into g_tbStringBuf, s as an index into buf, both as indices
  (0.767-0.786), split `*d = c; d++`. DrawFrame: `ry = y + ry`, rx/ry declaration orders, `!(==&&)`,
  `(void)y`, `int yy`.
- (menus) Strength-reduced IV base over a record array fit "the THIRD distinct field reference in the
  loop body" in both loops here (address-of `m_name` passed to strncpy not counted; a fit, not a rule). Two adjacent int
  fields copied separately count twice; copied as ONE 64-bit value (`*(__int64*)p = *(__int64*)&s.m_score;`,
  m_score/m_id are halves of a 64-bit score) they count once, which moved both loop IVs of
  PBWonScores::Exchange 0x430550 to the original's bases (+0x1c / +0x47; 0.975 -> 0.996). Look for this
  whenever an IV is based one field too early.
- (menus, negative) Permuter --regs "best" variants for 0x430550, 0x42a680, 0x411b90, 0x40a630 were all
  behaviour changes (store moved past `p += 8`, terminator before strncpy, a `(void)x;` landing as an
  unbraced if-body, `last = frame` dropped, a nested call duplicated). Read every one.
- (menus, lead) GenericButtonClick 0x40a630: the original keeps g_mouseButtons in ebx (callee-saved)
  and constant 1 in ebp; dropping the `buttons` local and reading g_mouseButtons directly (loads CSE'd
  between pointer stores) gives buttons ebx but the zero/one/inside/focus registers then shift
  (0.757 -> 0.696, not kept). DetectBitDepth 0x412550: the original's `mov [esp+4],0; mov [esp+8],0`
  for `speed` is a double-constant store, but every `= 0.0` spelling (array, struct, int halves,
  __int64) either folds speed into the FPU or CSEs zero into a register; memset stays best (0.871).

## Wave 19 idioms
- (draw) ~EffectSequence 0x424260 (equiv 0.927) MATCHES with a one-line change to the inline ListIter
  ctor in include/pinball/pbscore.h (not owned by draw, so not applied; patch in
  scratchpad/draw19/listiter_ctor.patch): `m_list = l; m_cur = l->m_head; ListNode<T>* h = l->m_head;
  m_next = h->next; m_index = 0;`. The node temp makes the last load land in ecx (orig) instead of edx,
  and that single register choice was what rotated every eax/edx vtable temp in the loop. Checked:
  pbscoreb.cpp and pbscore.cpp (GetIterator 0x41eba0 / 0x41ed60 and the inlined uses) are unchanged.
  `m_next` before `m_cur` already gives the loop's registers (0.940), which is how this was found:
  when a whole loop's registers are rotated, look for the LAST register choice in an inlined ctor
  just before it. Worse: mem-initialiser list (0.891, vptr store moves), `m_cur->next` (0.932),
  `m_list->m_head->next` (0.927), m_index first (0.913).
- (draw, negative) AddMessage 0x41d6c0: `else goto plain; if (!inserted) Append; return; plain: Append;`
  gives both tail copies but in the wrong layout order and still eax/edx swapped (0.972); --regs 60 s on it
  nothing. The register goes with the copy reached from `test ch,4`, not with lexical order.
- (draw, how-to) To test a header change without touching include/: put a modified copy at
  scratchpad/<me>/pinball/<hdr>.h — quoted includes search the scratch source's own folder first, so
  the copy wins for every file compiled from scratchpad/<me>/. Remove it after, or it silently applies
  to all later scratch runs there.
- (menus, negative) Don't repeat, wave 19 (all scratch, none kept). Exchange 0x430550: `size = 4`
  just before the request loop (where the original stores it) at 6 declaration positions x 4 init
  positions: 0.905-0.913 (size gets edi). `(void)&size` / `int* ps = &size` don't keep it in memory
  (the optimiser drops the escape). GenericProc 0x409d20 (only residue: case 102 loads hwnd into ecx,
  the original eax): `return lp;` in 102 or 99, case 99 as early-break / else / nested if, 102 before
  99 (0.935), `switch ((int)wp)`: all <= 0.945. PBInet_NewAccountDialog 0x42a680 (ours keeps `pass`
  in ebp from TBSetEditText to the inlined strcpy, the original reloads it and keeps r in ebp with
  ebp pushed right after the age check): r declared at use, a `t` temp for the TBGetEditText
  results: unchanged; `--passLen` 0.855. PBPlunger_Update 0x42b300 (the original lays the
  `!pressed` test inline after the g_47c050 arm and only the `!g_48947c` return far): nested
  if / separate if / `!(a || b)` / goto past / goto end label: all identical 0.857; inverted 0.832.
  CreditsScroll 0x408600: SetFont(hfont), y operand order: unchanged; cx after y 0.839; font as a
  per-iteration loop local (`TBFont* font = hfont;` at the top) 0.841; 60 s --regs: no gain.
  DetectBitDepth 0x412550: the only residue is HEAD's memset `xor eax; mov [s],eax x2` where the
  original has two immediate stores (the double-constant store form). `= 0.0` at block or function
  scope, `else speed = 0.0`, an early-return guard, a `double*` alias: all 0.795 (folded);
  `volatile double` 0.836; `*(volatile double*)&` 0.811; volatile int halves / __int64 0.825.
- (tables, negative) No change this wave; all six unchanged (src untouched). Don't repeat:
  MysteryAward 0x10003620: the balls join ends up after a10 for every spelling: all-goto with balls
  after a10 or at the function end, a8..a10 before a7, balls body inside `case 36..42` (needs `r` at
  function scope), while/do/if loop forms, even with the loop replaced by a plain `if` (so the loop
  is not what moves it). Fn1000c8f0: else-arm `v18438[i] = 0` (constant, either order with `fr = 0`)
  or `= fr = 0`, a renamed / unsigned second-loop counter, and removing g_15a38 or the second
  v18438 read from the final SetDigit: the base stays v18428. Note: the original's else-arm store is
  2 bytes (`mov [esi],edi`, no disp) because the base is v18438, so the missing cross-jump is likely
  a result of the base, not a separate cause. Fn1000cbe0: the shared GetTime tail written inside
  case 7 (`tail:` + `goto tail` from 8..11, `default: return;`) compiles like a plain
  `default: return;` (0.745 / 0.768 with `&& frame`); HEAD's form stays best.
  UpdateLamps 0x10002240 lead: the spilled rects IV is reloaded round-robin in the hit test
  (esi, ecx, edx); the latch reload is the 4th (orig ecx, ours esi). One extra or missing reload
  earlier in generation order would explain it; not found.
- (io_core, lead) PBInit_SetTableMusic 0x427fd0 (0.839): the original's off-arm (`mov ecx,[g_48940c];
  mov byte [g],0` immediate; `pop ecx` cleanup) is exactly what MSVC emits when that arm is the LAST
  block, falling into the real epilogue: `if (on) {..on..} else if (g_4893ec) {..off..}` gives the
  off-arm byte-identical, but laid out after the on-arm (0.5). The original lays it FIRST and still
  makes it the exit (every failed test jumps back to its ret; the on-arm gets a duplicated ret).
  Not found: `!on` first (0.807), switch(on) (0.45), `!on && cur` / `on && ...` chains, early
  returns in either arm, `on != g`. Look for whatever puts the exit block mid-function.
- (io_core, negative) Don't repeat, wave 19. ReadPacked 0x457f30 (case-3 tail pbuf in edx, orig ecx):
  case order, if-chain (0.982), dst as void*, `*(unsigned char**)pbuf`, `(void)TBUnpackLZ`, 60 s --regs.
  TBReadRawBitmap 0x44ed20 (orig `lea ebx,[bits+got]` ... separate `dec ebx`, src in ebx / width
  counter in ebp): every spelling of `bits + got - 1` (parenthesised, &bits[got-1], int cast, a
  `bits` local, unsigned got, src-- statement) folds to one lea; `*--src` gives [ebp-1] (0.938); an
  index `src` (b->bits[s--]) is not strength-reduced (0.87-0.91). ReadFormat1 0x44e420 (orig keeps
  the sum n in ebx and spills the count k into path's dead slot; ours the reverse): for/while/do
  counter forms, up-counting i, unsigned k, n block-local, `= 0` const in the `all` arm: <= 0.93;
  60 s --regs nothing. PBRaft_Event 0x424fa0 (second layer reloads images [ebx+0x28] after the
  count test, w before h): im2 before hot2, w/h locals, `if (..) return;` form, `img->images + frame`,
  separate `p` copies / camera local: all <= 0.922; a shared inline DrawLayer helper 0.875 (EH states).
- (toolbox_b, TBIButton::TBIButton 0x43fb90 0.963 -> match) Wrong registers at the END of a function whose
  body sits in one big `if (p) { ... } tail;` (orig `mov edx,[x]; add edx,eax`, loop regs eax/ecx/edx; ours
  `add eax,[x]`, edx/eax/ecx): write it as an early return that duplicates the tail,
  `if (!p) { tail; return; } ... tail;`. Same behaviour; the code layout is unchanged, only the register
  choice moves. The `goto done` form and an `else tail;` copy did not do it. Wave 18's "store 1 to another
  field" lead was a side effect of this.
- (toolbox_b, negative) TBIPushButton ctor 0x440500 this/&m_push esi<->edi swap: no change from early
  `break` in default, default case first/last, `(void)m_push.style`, a `TBIPushState*` for memset/test/all,
  memset of `&m_push.style`, m_type before style in the cases, `this->m_flags`, `m_flags = m_flags | 1`;
  field / chained / aggregate zero inits are worse (0.55-0.67).
- (toolbox_b, UpdateFrame 0x440c70 lead) The original keeps m_firstFrame in ebp (`first` local: `lea
  eax,[edi+ebp]` for b, `inc ebp` for first+1, `add ebp,edx` for first+hot), step in edi, style in edx, and
  `a` on the stack (slots 0:a 4:hot 8:s8 0xc:b 0x10:cur 0x14:orig, isPush in the `over` slot). A `first`
  local without the t_style90 temp gives the original's first 20 instructions but scores 0.685 (a lands in
  esi, style in ebx); splitting `a` into three arms (`else a = first;`) 0.710. HEAD (0.794) kept.
- (toolbox_b, NextTab 0x43f7a0, negative) The original re-tests `back` (ebx, spilled to [esp+0x1c]) at the
  bottom of loop 1 and before/after loop 2; ours threads both away. No change from `group` (dead param)
  as back, unsigned back, `while (back)` for loop 2 (0.675), `if (!back) do {} while (!back)` for either
  loop, `goto next1` instead of continue.
- (toolbox_a, FindFile 0x433010 match) A local that the code always assigns before reading had a dead
  initialiser in our source (`const char* dir = name;`). With it, MSVC put the parameter in a register and
  split its live range (`mov edi,ecx; mov [slot],edi; ... mov edi,[slot]` at the loop top). The original
  spills the parameter straight from ecx (`mov [esp+8],ecx` at entry) and reads it from memory: drop
  the initialiser. If the original spills a register parameter at entry and ours copies it to a register
  first, look for a dead `= param` initialiser.
- (toolbox_a, TBFont::DrawString 0x436200 0.950 -> 0.953) `int oy = gy; gy = clip.y; sy = clip.y - oy;
  h += oy - clip.y;` gives the original's early `mov [gy],clip.y` store and gy's slot (0x10, not 0x14).
  Left: orig loads clip.h->ebx, clip.y->eax before `gy + h` (computed in place in edx). Ours loads clip.y
  into ebx. No change from any of the 12 condition/assignment operand orders, a cy local or `sy = gy - oy`.
- (toolbox_a, negative) TBStrings::Get 0x437440 (s/d/char registers rotated): do-while, split `*d = ; d++`,
  index forms (0.767-0.786), for, goto continue, char local with `c = *++s`, a separate return pointer: none.
  AddLine 0x4422e0: `e, a` declaration order, r[] first/last, typedef'd struct, scalar e (0.948), reusing b
  for a and/or e (0.948-0.957), 5 quarter-point spellings: none. TBParentWndProc 0x434100 gives the same
  0.923 under the 8168/8447/8799/8966 compilers (9044 0.918), so the rotation is not a compiler version.
  `permute.py --regs` 70-90 s on DrawFrame, Get, AddLine, Hash, DrawString (ParentWndProc only 423 variants): no gain.
- (physics) SegmentsCross 0x406510 0.806 -> 0.826: the header `operator-` (aggregate init) instead of the
  float-locals SubF, `u` reused for the second `*c - *a`, a fresh `Vec3 v2` for `*c - *b`. The original's
  dead z differences (all four into one slot) still never survive in ours: no Vec3 spelling, ctor-only temp
  type (`SCV(a.x-b.x, ..)`, `SCW(Vec3, Vec3)`), shared temp `t`, `const Vec3&` / by-value 2D side() helper,
  or comma expression for dx keeps them; with dx before u (orig FPU order) z is always dropped.
- (physics, negative) The 1-instruction residues in SetPos/SetTarget/Zoom, PointInPolygon 0x403820,
  ClosestPoints 0x406c80, Resolve 0x403320 and DrawCircle 0x42f1e0 are all the same family: one integer
  load/store of a Vec3 copy sits one FP op earlier/later than the original. Not a compiler or flag issue:
  identical with c2 8168/8447/8799/8966 and with /G3 /G4 /G5 /Gs /Ox (/G6, /Op are much worse). A
  `Vec3::operator=` in pbcore.h breaks the camera (0.97 -> 0.47). Camera: CrossM on r / a copied m_44 /
  const-ref Cross change nothing or lose 0.2. PointInPolygon: named n, named c, Dot(), inline e: all 0.974.
- (physics, negative) NewFlipper 0x404830: `f->m_tipC.r = 140.0f` written through f (orig `[ebp+0x38]`) in
  any position kills the early `lea eax,&m_tipC` even with `tx = tc->c.x` / `m_curTipC = *tc` kept (0.865).
  DrawBall 0x402eb0: `p = g_curBall->m_pos + ScaleTo(..)` (drop the separate `p = m_pos`) 0.915 -> 0.747;
  declaring sh before img / both at the top / sh assigned in the if condition leave the ebx/ebp swap.

## Wave 21 idioms
- (tables, negative) No change; don't repeat. UpdateLamps 0x10002240: the latch IV order (orig want, j+100
  counter, rects; ours want, rects, counter) moves with which arrays/counter are referenced (probes:
  flag[0] keeps it, dropping j+100 from the hit-f120 gives counter,rects,want, rects[0] gives counter,want)
  but neither forward nor reverse last-reference order fits; `int id = j + 100` with want/lamp via
  id-100 0.988, tick/flag via id-100 0.93-0.94, rects via id-100 0.865, `ScrRect&`/`ScrRect*` local 0.992.
  Car::Advance 0x10001770: only the two epilogue pops are scheduled earlier among the x87 ops (A1-like
  scheduler residue, no register/IV component). MysteryAward 0x10003620: pure block layout (balls join
  after a7 in orig, after a10 in ours), no register residue. Fn10007cd0: idx param loaded at entry in
  orig; `int idx = i;` copy at the top and `if (!TestFlag(9)) return;` 0.964; --regs 60 s: no gain.
  Fn1000cbe0: --regs 60 s no gain. Fn1000c8f0: see compiler_rules.md B1 Wave 21 note.
- (menus, GenericProc 0x409d20 match) When identical `EndDialog(h, x); break;` blocks appear in several
  switch cases of the original and only a scratch register in some OTHER case is off, make one of them
  a `goto` into the other's statement (compiler_rules.md C1 Wave 21 note); test each subset.
- (menus, negative) Don't repeat, wave 21 (scratchpad/menus21/). GenericButtonClick 0x40a630: no
  `focus` local, `focus` assigned late, `else if (inside && item == focus)`, `bool inside`, buttons
  declared/assigned apart, `if (!inside && item == focus) inside = g_genArmed;` (0.709, the orig's
  shared `cmp edx,edi; jne` block is a cross-jump, not a variable); --regs 60 s nothing.
  UpdateScore/MainMarquee: py = 0x1b + row*2 (0.823), px/py from col/row (0.793), row in the for-init
  (0.901), reusing i/j/x/y from loop 1 (0.883); --regs 60 s both: nothing. NewAccountDialog: `if ((r =
  TBDoDialog(..)) == 1)`, a `char* p = pass` alias at either use: unchanged 0.898. Exchange 0x430550:
  `volatile int size` with the late init 0.827 (memory form right, registers wrong). PBPlunger_Update
  0x42b300: `else if (pressed) {} else if (!g) return;`, then-arm `goto go` past a plain if, nested
  `else if (!pressed) { if (!g) return; goto held; }`: all 0.857 (layout canonicalised); `goto held`
  before the test 0.838.
- (toolbox2_ui) A constant the original keeps in a callee-saved register for memory compares (`or ebx,-1;
  cmp [esi+0x130],ebx`) where ours caches the members in registers (because later switch cases read the
  same fields): make the cases copy the struct (`col = m_color2;`) instead of the fields one by one
  (TBIStringListBox::DrawItem 0.944 -> 0.961). See compiler_rules.md C2, wave 21 notes.
- (toolbox2_ui) Drop single-assignment sum locals (`limit`, `newY`) and write the expression at each use
  when only the destination register of an add or lea differs (TBTextLayout::Compute 0x4564c0 matched).
  Also try `y += lineMax; lineMax = lineH;` in place of `y = newY` after `lineMax = lineH;`.
- (draw) TBBuffer::FillRect 0x41a240 matched by statement ORDER of the initialisers (`int x = r->x;` before
  `int y = r->y;`) plus `pixels + bpp * x + p * y` (member, not the `n` copy, in one product): commutative
  operand order follows first-assignment order, see compiler_rules.md C4. When a lea/add has its two
  registers swapped and every operand spelling "canonicalises", permute the initialising statements.
- (draw, behaviour fix) PBArle_Draw 0x4181e0 returned false for an empty image (`!w || !h`) and for one
  outside the clip; the original returns TRUE there (those jumps go to the final `mov al,1` exit; only bad
  type/magic return false). Fixed as `if (clip->Contains(..)) { ..draw.. } return true;`. The score did
  not move (branch targets are not scored): check where each early-exit jcc lands, not just its opcode.
- (draw, negative) AddMessage 0x41d6c0: every 2-Append shape (else arm, `if (!(f & 0x400))` arm, goto
  forms, `return;` after the shared copy) gives the plain-path copy edx and the shared copy eax (orig:
  the reverse); three copies make `&m_queue` a CSE'd ebp local in the 0x400 arm (0.895). SlideEffect::Step
  0x423d40: the original's `mov ecx,edi` (j copied from mid before the `even` test) means j is not
  coalesced with mid; shared-j forms (one `movY |= 1 << j` after the if/else) coalesce j into edi (0.960),
  outer-scope j, `j = mid; j -= ..`, `count / 2` without a mid local (0.941): none. DrawBitmap 0x4191e0:
  the original cross-jumps case 2's `row = clipB + h - 1` into case 3's copy BEFORE scheduling (case 2 has
  no row code); ours schedules both copies separately; `goto` into case 3 is tail-duplicated and
  reallocates the whole function (0.730); last-case/no-break/default/srcSkip spellings: 0.948.
  --regs 60 s on PBArle_Draw, Step, SetClipRect: no gain.

## Wave 22 idioms
- (menus) PrefsAdvScreen 0x411390 is one statement away from a match: `TBRect r` at function scope plus
  `{ TBInterface* n = 0; delete n; }` before `delete g_advIfc` leaves only the per-case epilogue copies
  after the final switch, and any real statement after the switch removes those (see compiler_rules.md
  B2 wave 22 note for the no-code statements that do not). Look for a behaviour-neutral statement the
  original had after the switch.
- (menus, negative) Don't repeat, wave 22 (scratchpad/menus22/). Exchange 0x430550: late `size = 4`
  with a dead `= 0`/`= 4` initialiser at the top: 0.915 (size gets edi; MSVC splits it, edi outside the
  inner loop, a slot inside). NewAccountDialog: age-question result assigned to r: 0.875.
  UpdateMain/ScoreMarquee: swapped latch `py += 2, row++`, `py++, py++`, `py = py + 1 + 1`: unchanged;
  `int row = 0;` before loop 1 / after h2 / at the top: 0.832. PrefsAdvScreen: `TBRect q` locals for the
  extra EH state 0.819-0.825; null delete moved after the switch 0.843 (state number lost).
- (toolbox_a, DrawString 0x436200 0.953 -> 0.963) When a reg+reg add/lea has its operands swapped and
  the variables are block locals, try moving them to function scope WITH a dead initialiser (`int gx =
  0, gy = 0;` then `gx = ..` in the loop): the dead store emits nothing but moves the first-assignment
  point (C4). Without the initialiser it does nothing. A permuter `(void)x;` placed before x's first
  assignment is the same lever; prefer the `= 0` spelling (no read of an uninitialised variable).
## Wave 22 idioms
- (toolbox2_ui, TBIScrollBar::Handle 0x450b60 match) A residue far from the edit: hoisting `POINT pt;` out
  of a loop body to the block that already declares `TBIRect fr;` fixed registers in a later switch case.
  When a --regs best adds a meaningless local (`int n_k = k + 1`), look for a natural declaration move
  that does the same. See compiler_rules.md C1 wave 22 notes.
- (toolbox2_ui) Name a call result used in a sum (`int h = GetItemHeight(i); if (h + y > m_y + m_h)`) when
  the two adds of a compare are scheduled in the wrong order (vDraw 0.989 -> 0.991).
- (toolbox2_ui, negative) Don't repeat, wave 22 (scratchpad/w22_tb2ui/*.txt, `sub.py src/x.cpp 0xADDR
  variants.txt` applies <<< old --- new >>> substitutions to one function). vDraw 0x4548b0: 32 decl-order x
  init-style combos for r/clip (clip first always 0.967), m_drawn++ / ++ / += 1, for-increment m_drawn,
  break/else forms, h scope, x/y/i/mode/st hoists: m_drawn's edx (orig ecx) stays; --regs 60 s + 90 s
  (clip-first scratch) no gain. Handle case 3 `Scroll(m_page * dir)` spellings (operand order, inline
  ternary, if-form dir, page local, `dir *= m_page`): all identical before the pt move. DrawItem 0x4535b0:
  r store orders (0.822), tf `|=`/assign-in-expr/split copy (0.936-0.961), per-field col copies (0.943),
  no bg/fg locals, `col = m_color4` init, cr/clip hoists: no gain; --regs 60 s none. TBBitmapTextControl::
  DrawString 0x456280: the original compares `*s` in memory (`cmp byte [ebp],0` / `[ebp],0x26`) where ours
  keeps it in al across the loop back edge; `s[0]`, (unsigned char), char local, early-return entry,
  `while (len)`, do-while, `*++s`, `(void)&len` / `(void)&x`: no change or worse.
- (physics, negative, no src change) Don't repeat, wave 22 (scratchpad/w22_physics/*.txt, `try.py`
  replaces one function). GridCheckBall 0x4071b0: the latch/exit placement is a cross-jump of the three
  `mov ecx,[g_curBall]` reload tails (compiler_rules.md C3 wave 22 note); while+i++, case order,
  default first: byte-identical. NewFlipper 0x404830: tx via `tc`, fresh `tp`/`pc` pointers, `f->m_tipC.r`
  at 12 positions: <= 0.943. FollowWire 0x407fc0: `&b->m_pos` CSE survives casts, pointer locals and copies.
  Resolve / PointInPolygon / ClosestPoints: see compiler_rules.md A2 wave 22 note; --regs 60 s on
  ClosestPoints, Resolve, NewFlipper: no gain.
- (io_core, ReadFormat1 0x44e420 match) A callee-saved register that holds a zero constant AND a sum
  in the original (`xor ebx,ebx; cmp [all],ebx; push ebx` ... `add ebx,eax`): declare the sum in the
  innermost block that uses it, write the literal 0 in the other arms, and try every loop-counter form
  as a grid (here `for (int k = m_count; k; k--)`). See compiler_rules.md C2 wave 22 note.
- (io_core, negative) Don't repeat, wave 22 (scratchpad/w22_io/*.txt; try2.py replaces just the function
  up to its closing brace). ReadPacked 0x457f30: case-3 `break`/`goto store` to the shared tail 0.964,
  case 0 own return 0.902. SetTableMusic 0x427fd0: on-arm first with early return, off-arm after a
  `goto`, `g_4893ec = on`, `OnMusic(on)`: 0.509-0.839. CryptRead 0x42c480: all 9 subsets of a shared
  `fail:` label over the three `if (buf) delete buf; return false;` copies: <= 0.965. TBReadRawBitmap
  0x44ed20: `src = bits; src += got - 1`, src before/after dst, a y local, separate j counter: <= 0.943.
  Stream::Play 0x44c950: `if (pr <= minp && g[i].sample >= 0)` with the pr load after the free-slot
  test (0.956, kept) leaves only i<->pr ecx/esi.
- (draw, PBArle_Draw 0x4181e0 0.947 -> equiv 0.960) Operands of a mul swapped (member loaded first where
  the original loads the parameter first and keeps it for a later call): the function had just stored
  `g_rleBuf = buf`; reading `g_rleBuf->bpp` instead of `buf->bpp` (same register, same code size) flips
  the operand rank. Try all subsets of the reads via the freshly stored global (compiler_rules.md C4,
  wave 22 draw note).
- (draw, negative) Don't repeat, wave 22 (scratchpad/w22_draw/v*.txt, `try.py src/x.cpp 0xADDR v.txt`;
  a `@@@` line in a variant puts the text before it above the annotation, for helpers). SetClipRect,
  Step, AddMessage, DrawBitmap: see compiler_rules.md C4 wave 22 draw notes; --regs 60 s on PBArle_Draw
  after the change: no gain.
- (tables, 3 MATCHES) Reference locals to array elements are a register/SR lever, not just spelling:
  `const int& flag = g_thr4Flag[idx];` bound before the first test loads idx at entry (Fn10007cd0);
  a second `int& state = g_ts.v18408[car];` keeps a single-use pointer local in ebp instead of folding
  it (Fn1000cbe0, replaces a `&& frame` stand-in); `int& state/frame` bound at loop top move the B1
  IV base (Fn1000c8f0). See compiler_rules.md B1 "Wave 22 notes (tables...)". Negative this wave:
  UpdateLamps 0x10002240 ref locals for lamp/tick/flag (30 orders/positions, all 0.992), --regs 60 s;
  MysteryAward 0x10003620: layout is by source order of the CASES (a switch case listed earlier moves
  its goto target block earlier; repro scratchpad/w22_tables/l3.cpp) and a join goes after all its
  preds, so the original's `a7, balls, a8..a10` order (balls before 3 of its preds) is not reached by
  goto order, stubs in the switch, label placement, loop form; --regs 60 s no gain.

## Wave 23 idioms
- (tables, negative, no src change; scratchpad/w23_tables/, `h.py variants.py` runs edit-list variants
  8-way parallel and can print block order via SHOW regexes). UpdateLamps 0x10002240: rects binding
  (`ScrRect&`/`const ScrRect&`/`ScrRect*`) at 6 positions from before `bool hit` to after cy (0.992 or
  0.974 inside the ball loop); `int& w`/`int* pw` binding moved to 8 positions with earlier uses spelt
  `g_st.want[j]` (0.992, 0.990 from the tick block on); cur/b/cx,cy/hit/i declaration scopes, i reusing
  k, pairs of these (all 0.992). Car::Advance 0x10001770: const Vec3& bindings to p->pos / p[1].pos (both
  orders, 3 positions), Vec3& to pos/prevPos, PathPt* q = p + 1, float& rem: all 0.984 (pos binding at
  the top 0.748); the residue is the two epilogue pops held back among x87 ops: same family as A1.
  MysteryAward 0x10003620: see compiler_rules.md B2 Wave 23 note (layout is CFG + case order only).
- (io_core, PBRaft_Event 0x424fa0 MATCH; BonusCountDown 0.876 -> 0.878) When a global pointer is loaded
  too early / into the wrong scratch register, or the operands of a mul with a member through it are
  swapped, name it: `PBTableDesc2* td = g_tableDesc2; td->camera->...`, `PBPlayer* cp = g_curPlayer;`
  right before the use. And when the original RELOADS a field the test just loaded (`img->images`
  tested, then `mov eax,[ebx+0x28]` again for `&images[frame]`), read the second one through the
  global the pointer was copied from (`&g_raftImgA->images[frame]`). See compiler_rules.md C4 wave 23.
- (io_core, negative, scratchpad/w23_io/*.py; sw.py = parallel replace-and-verify harness) Stream::Play
  0x44c950: TBSoundChannel&/* bindings at loop top (x break/steal arm via binding x pr position x the
  redundant sample test, 32), field refs (8), break/steal statement orders x `!=` loop test (30), idx
  folded into i (i gets ecx but minp then takes ebp, 0.944): <= 0.956. TBReadRawBitmap 0x44ed20: 6 src
  x 3 dst spellings x order x k/j counters x y local (216): 0.943; an index src off a `bits` local puts
  width in ebp like the original but is not strength-reduced (0.887). NewGame 0x425a40: 3-statement
  orders x ref/ptr/int bindings of g_47c06c/g_numPlayers (all 0.832, byte-identical). BonusCountDown
  case 5 / default `break` to the shared return (to un-share the constant 1): 0.83. FindChunk, CryptRead,
  SetTableMusic, ReadPacked, DrawSpans, Direct::Play: not reworked (layout / cross-jump, see waves 18-22).
- (menus, negative, no src change; scratchpad/menus23/, `rv.py src/x.cpp 0xADDR vars.py` = parallel
  edit-list variants, FF=<src> for scratch bases) Exchange 0x430550 (0.996): the late `size = 4` store
  needs size to lose its register to the outer record IV. A `PBWonScore* sc = in->m_scores[g]` + `sc++`
  inner loop does exactly that (size memory, store late, IV in edi as in orig) but bases the pointer at
  +0 instead of the original's +0x1c (m_1c) -> 0.988; every k-indexed form keeps +0x1c but gives size
  edi (0.913). Bindings (`PBWonScore&`/`*` per record, per row, row pointer `rs`), dead early inits
  (`= 0`, `(void)size`, 7 positions), `size += 4` from 0, `p - data`, for/while forms: none combine both.
  DetectBitDepth 0x412550: see compiler_rules.md C2 wave 23. IntroAnim2 0x411b90: orig keeps frame and
  frames in stack slots with ebx unused (last = edi shared with the 0 constant, anim = ebp); frame scope
  x last position (12) byte-identical. PrefsAdvScreen (pa4 base): if-chains, label/goto exits, do{}while(0),
  `int res` copy, `return;` arms, `if (g_advResult)` wrapper: 0.826-0.845, epilogue copies stay.
- (physics, GridCheck 0x407740 0.852 -> 0.897; scratchpad/w23_physics/, sw.py = parallel
  replace-and-verify, mk.py writes a named variant) When the original reloads a global pointer only at the
  loop latch and ours reloads it right after each call (and loses a scratch register in an inner loop),
  a later use of the global joined the loop-carried copy: read that use through a function-scope copy
  (`PBBall* cb = g_curBall;`). See compiler_rules.md C4 wave 23 physics note. Negative, wave 23 (reference
  bindings swept with scripts): NewFlipper 0x404830 `const float&` bindings of px/tx/py/r/ty, 1-2 at a
  time x 4 positions (and `float& tr` / `PBCircle&` for the r = 140 store at every position): <= 0.943;
  the binding position does not matter there. FollowWire 0x407fc0 `Vec3& pos = b->m_pos` at 6 positions
  x every subset of its 5 uses x m_pos-first arm (284): all 0.910 (references are transparent; the lea
  CSE stays). PointInPolygon `const Vec3& n` / `PBBall* cb` / hit-point / prev refs at every line: 0.974.
  Resolve 0x403320: final `return` spellings (1, ok var, !false) and a `const Vec3&` m_normal: <= 0.958.

## Wave 23 idioms
- (toolbox2_ui, DrawString 0x456280 0.848 -> 0.891) The original compares `*s` in memory at the loop top
  where ours keeps it in a register from the previous iteration's `if (!*s) break;` after `s++`: read the
  next byte before the advance, `char c = s[1]; s++; len--; if (!c) break;` (see compiler_rules.md C1/C2
  wave 23 notes).
- (toolbox2_ui, DrawItem 0x4535b0 0.961 -> 0.972) A saved copy of a flags field that the original takes as
  a register COPY of the load (load in eax, `mov edi,eax`, `or al,..` stored, `and edi,mask` after):
  fold the mask into the save, `unsigned tf = p->m_flags & 0x81; p->m_flags |= 0x80;`, rather than
  `tf = p->m_flags; p->m_flags = tf | 0x80; tf &= 0x81;`.
- (toolbox2_ui, negative) Don't repeat, wave 23 (scratchpad/w23_tb2ui/*.txt; sub.py = one function, sub2.py
  = whole-file substitutions for macros). TBEditNotify 0x44f780: the original's dead `lea edx,[eax+ecx*4
  +0x400]` / `lea; mov eax,[eax]` in the palette arm of TBI_GET_COLOR is not a pointer/reference local, a
  `p = &pal->rgb[i]` / `p = &c` phi (0.868 / 0.904, no lea), a ternary or inline function returning
  TBIColor by value (0.69-0.72) or a `const TBIColor&`-returning helper (0.812). vDraw 0x4548b0: int&
  bindings of m_drawn / m_h, `const int&` m_count: <= 0.991. DrawString: decl scope/order of clip/r,
  `RECT r = clip`, `int cw = ch->width`, the order of the c/s++/len-- statements: <= 0.891.
- (toolbox_a, DrawFrame 0x431af0 MATCH, AddLine 0x4422e0 0.957 -> equiv 0.988) When `v += e` is computed
  into a fresh register in ours but in place in v's register in the original, or a load at an if/else
  join takes the wrong register, declare the scalar through a reference: `int v0 = ..; int& v = v0;`
  (compiler_rules.md C1 wave 23 toolbox_a note: one web for all of v's definitions). Then grid the order
  of the statements that use it. Applied: AddLine's mx/my, DrawFrame case 3's rx/ry + `rx += x;` first.
- (toolbox_a, negative, don't repeat) DrawString 0x436200: refs to gy/clip.y/clip.h/gx/h at 4 positions x
  5 regions, ref-bound scalars (any 1-2 of gx/gy/h/w/sx/sy/oy, x/y/len params): 0.963 or worse. Hash
  0x432450: `w` decl at 9 positions x 4 spellings (`&m_weights[0]`, array ref, `this + 0x140`), w/b
  increment order, `*w++`, index-i / `m_weights[b - buf]` / `buf[w - m_weights]` / `b[wd + 0x140]` loops
  (0.745-0.894), ref-bound sum/x/b/w/c/h: <= 0.945. ParentWndProc: --regs 120 s (1501) nothing, ref-bound
  w/r/params identical. UpdateFrame: ref-bound locals identical. NextTab: ref-bound back/cur/list/h <= 0.736.
- (draw, SetClipRect 0x41aa90 MATCH) A reg+mem sum that is mem-first in ours (`mov ebp,[r+8]; add ebp,ecx`)
  where the original copies the cached field first: bind BOTH fields as references (`int& rx = r->x; int&
  rw = r->w;`) after the arm that stores through `r->`, and use them for the rest of the block. Sweep the
  binding position with a script; one field alone or at the function top does nothing.
- (draw, SlideEffect::Step 0x423d40 MATCH) A value computed into the wrong register and then `mov ecx,R`
  for a shift count: drop the named local (`int j = even ? a : b;`) and write the expression in both arms
  of an if/else, inside each statement (`movY |= 1 << (mid - d - 1);`). Block-local j per arm is not enough.
- (draw, negative) Don't repeat, wave 23 (scratchpad/w23_draw/: try.py full-function variants, sub.py
  substitutions, g*.py generators): PBArle_Draw, AddMessage, DrawBitmap, see compiler_rules.md C4 wave 23
  draw notes.

## Wave 24 idioms
- (io_core, TBReadRawBitmap 0x44ed20 MATCH) Original does `lea reg,[a+b]` then a separate `dec reg` (or an
  in-place add) where every plain spelling folds into one lea: bind the pointer to a reference
  (`T* p0 = a + b; T*& p = p0; p--;`) and write each step as its own statement. See compiler_rules.md C1
  wave 24 io_core note.
- (io_core, negative, scratchpad/w24_io/*.py, sw.py = parallel replace-and-verify) BonusCountDown 0x426e90:
  the whole residue is the constant 1 held in eax and shared with `return 1` in case 5 (`s_bcDone = 1`)
  and the default arm (`g_bcSkip != 1` as `cmp ecx,eax`); the original uses immediates. `break`/`goto` to
  the shared return in either/both arms and a nested if: 0.829-0.835 (cross-jumps change). NewGame 0x425a40:
  the g_47c06c store at all 23 positions x plain/const-ref/offset-pointer reads, and __int64 stores for
  f60/f68/f88 (`*(__int64*)&p->f68 = 0`, both orders): <= 0.832. Stream::Play / Direct::Play: see
  compiler_rules.md C1 wave 24 notes. EndBall, FindChunk, CryptRead, SetTableMusic, ReadPacked: rediagnosed
  only (scratch-register rotation / layout / cross-jump, as in waves 18-23), no new variants.
- (physics, SegmentsCross 0x406510 0.826 -> MATCH) The original computed and stored dead z differences: the
  side tests were `u.Dot(n)` with `Vec3 n = { dy, dx, 0.0f }` declared before `u = *a - *c; v = *a - *d`.
  A zero field of a struct is constant-propagated after dead-code elimination, so its products vanish but
  their other operands stay computed. When the original computes something unused, try a Dot/Cross/other
  vector op with a constant-zero (or one) component (compiler_rules.md A, wave 24 physics note). Negative,
  wave 24: NewFlipper 0x404830 reading the tip radius back through `f->m_tipC.r` for r2 / extent / tangent
  products (32 variants x tc/f store): <= 0.943.
## Wave 24 idioms
- (toolbox_a, TBDirty::AddLine 0x4422e0 MATCH) A memory-resident struct field in the wrong stack slot,
  where the original shares the slot of another (disjoint-lifetime) local: locals share slots with a
  local of the same SIZE. Split/resize the struct to match the partner (a 16-byte box `{x0,y0,x1,y1}`
  as two 8-byte points `Pt lo, hi;` moved lo from r[4]'s slot to the 8-byte end point's slot).
- (toolbox_a, TBButtonNextTab 0x43f7a0 0.736 -> 0.742) A global the original loads at entry, before an
  early-return test that does not need it: read it into a named local as the first statement.

- (menus, GenericButtonClick 0x40a630 0.757 -> MATCH; scratchpad/menus24/gb*.py) Two levers together.
  (1) An "uninitialised" local that the original keeps in a fastcall PARAMETER register (edx) was the
  parameter itself, reused: `flags = 1/0` instead of `int inside;` (on the !g_mouseValid path the
  incoming flags value stands). That alone fixed every register (buttons ebx, 1 ebp, inside edx;
  0.901). When an original reads an uninitialised value from ecx/edx, or a local lives in the register
  a dead fastcall param arrived in, try assigning to the parameter. (2) An `a || (b && g)` test whose
  second operand the original loads into a's REGISTER (`mov edx,[g]; cmp edx,edi`, cross-jumped with
  the `cmp edx,edi` of a) was folded into the preceding if/else chain as an assignment to a: `else if
  (item == focus) flags = g_genArmed;` then `if (!flags) {else-arm} else {body}` (arms inverted to get
  the original's fall-through order). Valid because the other chain arms make b && g false or a true.
  Negative: `flags = g` in a separate `if (!flags && b)` before the test (copy-propagated, cmp [mem]),
  ternaries, `flags || (b && (flags = g))`, volatile (loads into ecx), --regs 60 s.
- (menus, negative, no src change) Wave-23 reference levers on the rest of the group: `int& x = x0`
  bindings for row/py/col/px/i/j/x/y (UpdateMainMarquee), r/pass/param-as-r (NewAccountDialog),
  font/line/hfont/y/shade/cx in all 1-2 subsets (CreditsScroll, byte-identical), size at 9 positions
  (Exchange: early 0.996, any late form 0.909-0.915), buttons/inside/old/focus (GenericButtonClick):
  no gain. PBPlunger_Update: `else if (!pressed) { if (!g) return; }`, goto notpressed/release blocks,
  pressed bound to the reset param: 0.838-0.857.

## Wave 24 idioms
- (big) Two copies of one statement with different registers in the original = two source statements
  (an arm-local copy + `continue`, and the loop-end copy). A single shared statement is cross-jumped
  and moves the loop's whole allocation (DrawSpans 0.669 -> 0.740).
- (big) A block placed after the epilogue (`ret`) in the original, reached from inside a loop and
  jumping back to the latch: try inverting the skip test so the skip arm comes first and `continue`s
  (`if (x0 + x < 0 && (a = -x) > b) { p += len; continue; }`), the drawn code after it. Gotos to a
  label after `return` are laid out inline (canonical layout).
- (big) When a named local wins a register the original spills, replace ONE of its uses by the
  expression it copies (`sp.x0 + x` for `x0 + x`): same value, fewer refs; sweep each use separately.
## Wave 24 idioms
- (draw, PBArle_Draw 0x4181e0 MATCH) When two products of one sum need opposite operand-order fixes
  (`y * pitch` must load y first AND `x * bpp` must load x first), give each product its own NAMED
  pointer copy: `TBBuffer* b = buf; TBBuffer* rb = g_rleBuf;` then `b->pixels + x * rb->bpp + y *
  b->pitch` (pitch and bpp through different copies). One copy fixes one product and flips the other.
  Sweep copy sources x which field goes through which copy with a script (16/512 matched).
- (draw, negative, don't repeat; scratchpad/w24_draw/am*.py, db1.py, ul1.py, `sw.py src/x.cpp 0xADDR
  gen.py` = 8-lane parallel variant scorer, ONLY=<name> writes + udiffs one variant): AddMessage
  0x41d6c0 Append receivers/copies/goto orders, DrawBitmap 0x4191e0 goto-shared row tail, UpdateLamps
  0x10002240 ref-bound scalars: see compiler_rules.md C4 wave 24 draw notes.

## Wave 24 idioms
- (toolbox2_ui, DrawItem 0x4535b0 0.972 -> 0.976) Stores of a stack rect built from two sources (`r.m_x = m_x;
  r.m_h = m_text->m_h; ...`) that the original makes in a different order, with the other object's pointer
  loaded first: read the other object's fields into named int locals first (`int th = m_text->m_h; int ty =
  m_text->m_y;`), then store. Pointer copies or reference bindings get only the load order.
- (toolbox2_ui, DrawString 0x456280 0.891 -> 0.906) A block-local copy of a member pointer used by two calls
  (`TBBitmapTable* t = m_table;`) can fix downstream push/copy orders even when the original reloads the
  member (stand-in, `// DECOMP:` noted). Sweep it at each block entry and for each subset of uses.
- (toolbox2_ui, negative) Don't repeat, wave 24: see compiler_rules.md C2 wave 24 toolbox2_ui note.

## Wave 25 idioms
- (menus, negative, no src change; scratchpad/menus25/, `rv.py src/x.cpp 0xADDR vars.py`) Wave-24 levers on the
  group: dead-parameter reuse for NewAccountDialog's r (`nameLen/passLen/emailLen = TBDoDialog(..)`, or `int& r =
  <param>`): byte-identical 0.898. PBPlunger_Update: forced-launch arm as its own `if` with the `!pressed && !g`
  return test moved to the join (4 forms, the GenericButtonClick "test at a join" idea): 0.857 / 0.842 (layout
  canonicalised; the orig's inline `cmp cl,bl` block between the forced arm and the g_48947c test is still laid out
  after the start arm). PrefsAdvScreen (pa4 base): 13 more no-code statements after the final switch (dead store to
  the address-taken r, `r = r`, `saved = saved`, `if (0)`, `while (0)`, a second null delete, goto/label, `return;`)
  all 0.845: every one is gone before the tail-dup decision. DetectBitDepth: late-folded zero (struct/array field,
  `double zero`, int/unsigned zero, `z.k * 4M`, `speed = total` with total = 0.0): 0.795-0.828, all fold the
  `speed > 125` test. --regs 60 s on 0x42a680 / 0x40e2b0 / 0x42b300: nothing.
- (physics, GridCheck 0x407740 0.897 -> 0.904) After adding a stand-in local that changes how an operand is
  read (`cb` for g_curBall), re-sweep the term order of float sums that use it: MSVC reassociates `a + b + c`
  differently per spelling, and the old order may no longer give the original's fld order (here only
  `z, x, y` gives orig's (z + y) + x). Negative, wave 25: NewFlipper tc/r placement (108 variants), FollowWire
  per-arm `d = p - pos` (0.65-0.68) and step temps, GridCheck edge-loop p/prev forms and inline helper; see
  compiler_rules.md C wave 25 physics note.

## Wave 25 idioms
- (toolbox2_ui, Init 0x452460 MATCH) A template member the original calls out of line in ONE function but
  inlines elsewhere in the TU (TBArray::Decrement inside an inlined Clear) is an inline-budget effect: give
  the caller more inline calls AFTER the outer call (>= 6 trivial static-inline setters for the trailing
  stores here; before it, or plain stores, do nothing). See compiler_rules.md "Wave 25 notes (INLINE BUDGET)".
- (toolbox2_ui, TBEditNotify 0x44f780 0.904 -> 0.973) Two copies of one macro may need different spellings:
  a reference-bound index (`unsigned& f = f0`) in one, a reference-bound pointer in the other; pass the copy
  form as a macro parameter.
- (draw, negative, no src change; scratchpad/w25_draw/, `lp.py src/x.cpp 0xADDR gen.py START_RE END_RE` prints our
  instructions of one block per variant, faster than reading udiffs when the score does not move) UpdateLamps latch
  order follows where the hit call's `j + 100` is computed (before the ball loop: counter, rects, want; at the call:
  want, rects, counter; orig want, counter, rects not reached); AddMessage `inserted`-test spellings, DrawBitmap
  reference-bound w/h/clip/row/col (63 subsets), MysteryAward late-folded per-arm n: no gain. Default permuter
  240 s on UpdateLamps and AddMessage: nothing. See compiler_rules.md C4 "Wave 25 notes (draw)".

## Wave 25 idioms
- (big) A constant assignment in one arm (`col = -1;`) that lets the compiler thread that arm's edge past a
  later `col != -1 ||` test changes the LAYOUT of the whole if/else-if subtree (it is deferred until the next
  block ending in a jmp). If the original keeps source order, try reordering the `||` so the first test is
  not constant-known on that edge (TBIListBox::Update 0x4541f0: capture-first, 0.672 -> 0.838 with the
  follow-ups). Probe layouts with a marker script (scratchpad/w25_big/lay.py) instead of reading udiffs.
- (big) Merged-tail C1 lever on loops: write the pointer advance in the drawn arm + `continue` even when the
  original has only ONE copy (cross-jumped back): the extra reference of the length variable moves it into
  the callee-saved register the original uses (DrawSpans loop A, 0.779 -> 0.812).
- (big) Two stack structs that the original keeps in separate slots: give them DIFFERENT sizes (pad one);
  same-size disjoint structs are packed into one slot (DrawSpans frame 0x30 / 0x38 -> orig 0x34).

## Wave 25 idioms
- (io_core, NewGame 0x425a40 0.832 -> 0.866) A global LOAD the original schedules after an unrelated store
  (g_numPlayers after the g_gameSettings struct copy; g_47c06c after the first four g_players[i] field stores)
  while ours hoists it: the globals were members of ONE object in the original. MSVC tracks aliasing per
  symbol, so stores into any member of an object block loads of every other member. Declaring a block struct
  over the address range (here `PBGameBlock g_gameBlock` at 0x47bb8c: flags, rng, numPlayers, curPlayer,
  players[4], ..., settings) and using its members fixed both load positions at once. Check the addresses:
  several "separate" globals that are adjacent and written together are a hint. See compiler_rules.md C4
  "Wave 25 notes (io_core)".

## Wave 25 idioms
- (toolbox_a, TBButtonNextTab 0x43f7a0 0.742 -> 0.883) A loop re-test the original keeps but ours threads
  away (the loop becomes `jmp top`): MSVC only threads when the tested variable has a known constant value.
  Re-assign it in the condition from an expression (`while (!(back = flags & 4))`, same value each time) to
  keep the test. When the original then computes that flag in a parameter's register (`and ebx,4`) and reads
  the other bits from a stack copy, copy the parameter at entry (`unsigned int fl = flags;`), use fl for the
  bit tests and reuse the parameter (`while (!(flags &= 4))`). A plain copy without modifying the parameter
  is copy-propagated. See compiler_rules.md C3 "Wave 25 notes (toolbox_a, JUMP THREADING)".

## Wave 26 idioms
- (draw, AddMessage 0x41d6c0 MATCH) When the original has two copies of the same call with the scratch
  temps swapped relative to every structural spelling, end the else-if chain with a re-test that is already
  known (`} else if (!(flags & 0x400)) { m_queue.Append(mp); return; }` after `else if (flags & 0x400)`,
  or `else if (1)`): the known branch is folded only after register allocation and moves the round-robin
  temp choice. Plain `else` / `else goto` give the same layout with the registers swapped.
- (draw, negative, don't repeat) UpdateLamps 0x10002240: known-true/constant branches after each j-loop
  statement (60), loop counter as `id = 100..101` with any subset of the 5 arrays indexed `[id - 100]`
  (64, <= 0.950), a `ScrRect* r` user pointer incremented in the for header / at the body end with the
  static at function scope (0.918-0.926; moving the static out of the `w < 0` arm alone costs 0.926).
  MysteryAward 0x10003620: `if (1) goto` / `if (n) goto balls` in the stubs or the switch cases (16
  subsets), `if (n > 0)` guard / do-while for the balls loop: <= 0.983. DrawBitmap 0x4191e0: col/row
  stores moved out of the switch into `if (fl & 1)` / `if (fl & 2)` / `(fl & 3) == ..` tests (12:
  0.616-0.833), known-true guards on the case-2/3 row stores (81: 0.948 identical).

## Wave 26 idioms
- (toolbox_a, negative, no src change) NextTab loop-1 threading: the reused-parameter flag is folded/threaded in
  every zero-test spelling and loop form (while/for/do/goto, guard on the entry copy, back/flags copy chains); don't
  repeat them (list in compiler_rules.md C3 "Wave 26 notes (toolbox_a)"). UpdateFrame: the original's register map
  is written down there (style edx, first ebp, step edi); a fresh rewrite without the t_style90 stand-in reaches
  the 0x18 frame but 0.739-0.745.

## Wave 26 idioms
- (physics, GridCheck 0x407740 0.904 -> equiv 0.954) `if (cond && Call()) exit;` inside a loop whose register
  allocation is off: try routing the call result through a flag, `bool h = false; if (cond) h = Call(); if (h)
  exit;` (or an inline helper with an early `return false`): different webs/ref counts, prev.z got ebp over p.
  Writing a shared exit block at each site instead of `goto hit` (MSVC merges it back) fixed the stack slot
  order of the variables used there. Early `if (da > 0 && db > 0) continue;` instead of wrapping the rest in
  `if (da <= 0 || db <= 0) {}` moved the FP-pop block next to the latch. See compiler_rules.md C, wave 26.

## Wave 26 idioms
- (io_core, negative, no src change; scratchpad/w26_io/) ReadPacked: a single shared `TBMemFree; *pbuf = dst;
  return size;` tail is duplicated back by the compiler as ONE web (both copies get the same register), which
  confirms C1's duplicated-tail reading but picks eax, not the orig's ecx. SetTableMusic: if/else arm layout
  follows the condition's polarity (then-arm first); and a stored constant equal to the just-tested register
  (`g_x = false` after `if (!on)`) is emitted as `mov [m],cl` only in the fall-through then-arm, as an
  immediate in the else arm. FindChunk/CryptRead/Stream::Play/BonusCountDown: see compiler_rules.md C
  "Wave 26 notes (io_core)".

## Wave 26 idioms
- (toolbox2_ui, DrawItem 0x4535b0 0.976 -> 0.981) When the original's switch cases load two fields of a member
  struct in REVERSE field order and still compare the same member in memory before the switch, the cases were
  per-field reads (reverse order) that MSVC did not CSE with the earlier test. Our MSVC CSEs every plain
  spelling; a volatile read of the CSE'd field (`fg = *(const volatile int*)&m_colorN.fg;`) reproduces the
  original exactly (stand-in, `// DECOMP:`). Use it as a diagnostic first: if volatile on one load fixes a
  whole block, the residue is CSE, not scheduling. See compiler_rules.md C2 wave 26 notes.


## Wave 26 idioms
- (menus, lead, no src change) A local the original keeps in MEMORY with a late store, where ours either gets a
  register (late def) or a spill with an early store, can be forced into memory by putting it in an
  address-taken struct with another local whose address really escapes (Exchange: `struct { int v; int reply; }`
  with `&rs.reply` passed to ContestCall gives the exact instruction stream). Escaped objects are placed at the
  TOP of the frame, spills and volatile scalars in the bottom homes, so check the slot before keeping it.
  DetectBitDepth: `memset(&speed, 0, 0)` keeps a double's escape (orig's immediate 0.0 stores and the reload)
  but leaves the rep-stos setup. Details and dead ends in compiler_rules.md "Wave 26 notes (menus)".

## Wave 26 idioms
- (big, DrawSpans 0x447180 d 340 -> 272) Frame-slot grouping follows the number of source VARIABLES: when
  the original keeps two same-size struct copies in different slots (and packs a later int into one of
  them), declare the copy per loop (`TBSpan s = *(TBSpan*)p;` inside each loop body) instead of one or two
  function-scope locals or padded structs. See compiler_rules.md "Wave 26 notes (big, STACK-SLOT PACKING)".

## Wave 28 idioms
- (big) An arm the original reaches by TWO conditional jumps and lays out between the tests and the other arm
  (`test a; jne X; test b; jne Y; X: ...; jmp; Y: ...`) was written TWICE in nested ifs:
  `if (!a) { if (!b) {X} else {Y} } else {X}`. The copies are cross-jumped after layout into the first one.
  This also restored TBIListBox::Update 0x4541f0's col-first cursor test (0.838 -> 0.851); see compiler_rules.md
  "Wave 28 notes (big".
- (draw, MATCH) TBBuffer::DrawBitmap 0x4191e0: first function of tbbuffer_draw.cpp, so compiler_rules.md E1 applies:
  an empty `// DECOMP:` stand-in function before it fixed the switch residue every wave since 21 blamed on tail
  merging; then `else if (f & 0x80)` (formerly rejected at 0.968) matched. Re-score old rejected spellings after E1.
- (draw, negative, don't repeat) Car::Advance 0x10001770 (pop scheduling, A1-like): bool result local, `goto found`
  out of the loop with the hit code after the returns: byte-identical; `*rem = 0` before pos 0.866, prevPos first
  0.736, d before f 0.791. MysteryAward 0x10003620: balls as the after-switch join of `case: n = K; break;` cases:
  byte-identical (see compiler_rules.md E2 Wave 28 note). UpdateLamps 0x10002240: seq.py shows the latch reload is
  a cursor temp in orig (ecx after the tick arm's eax) but not in ours (esi); no new spelling tried (see wave 21-26).
- (menus, DetectBitDepth 0x412550 MATCH) An FP variable the original initialises with a constant, keeps in its slot
  and reloads only on the path that did not reassign it (`fld [slot]` falling into a shared `fcomp` that the other
  path reaches with the value in st0), where ours constant-folds the compare on that path: keep the plain init and
  read the slot through a volatile lvalue in a ternary arm of the compare,
  `if ((p ? speed : *(volatile double*)&speed) > 125.0)`. A volatile read of the whole compare also stores the
  other path's st0 first (0.891); memset-style escapes leave intrinsic setup. `// DECOMP:` stand-in.
- (toolbox2_ui, TBIStringListBox::DrawItem 0x4535b0 MATCH) A commutative lea over two fields of a struct-copy
  local whose operands come out swapped (`lea ebp,[edx+ecx]` vs orig `[ecx+edx]`): add a no-code reference to
  one field right after the copy, `TBIListRect cr = clip; (void)cr.m_x;` (or `cr.m_x = cr.m_x;`). Try each
  field; only one works (see compiler_rules.md C4 Wave 28 note). `// DECOMP:` stand-in.
- (toolbox2_ui, negative, don't repeat) DrawString 0x456280 (0.906): F4's hidden main-body cursor temp is not a
  second copy of the main body / tail in the & arm or an else arm (0.62-0.67), a per-fail-path `s++; len--;
  goto draw` copy (0.75-0.82), a copy at the end of the clip arm (identical, merged early), & block / tail
  `len--`/`s++` spellings and orders (0.898-0.906), or (void)/self-assign of params, `*s`, m_table, clip/r
  fields at 5 positions (identical). Orig facts: the main body's char and y loads share eax and the b->width
  and tail len loads share ecx (ours: edx/edx, eax then al/edx), i.e. pairs of consecutive temps in the same
  register. TBEditNotify 0x44f780 (0.973): the bg read as ptr (+ref) with a second use of q (`c.a = q->a` 0.961,
  keeps the lea live in eax), `c = *q` twice, a `TBIColor t` temp, q/v/f computed before `if (pal)` (0.907-0.924):
  the dead lea never lands in edx.
- (io_core, TBFile::ReadPacked 0x457f30 MATCH) A switch whose cases share one `cleanup; *out = x; return n;` tail
  (the compiler duplicates it back into each case) but whose scratch register is still off: make the earlier
  failure arm an early return with its OWN copy of the later cleanup (`if (Read(..) != n) { Free(src);
  if (dst != *pbuf) Free(dst); return 0; }`, no `else`). The copy is cross-jumped away, but it moves that block
  ahead of the switch in the register cursor's walk (compiler_rules.md F1 Wave 28 note). Negative, wave 28
  (scratchpad/w28_io/): EndBall 0x426cf0 Message3T in both arms of the `g_47bdc4 > 1` test (not sunk, the two
  copies get edx/eax and are not merged, 0.790; with the second copy everything after it matches the orig's
  registers, which confirms the one-step cursor lag), split `||` header / returning multiplayer arm: 0.851 =.
  SetTableMusic 0x427fd0: OFF-in-join shapes (`if (!on) {..} else {ON; return;} OFF-call;`) 0.839, `__assume`,
  switch/while/do-while around ON: 0.839 =. Stream::Play 0x44c950 i/pr swap: `ch = &g[idx]`, `best =
  &g[bestIdx]`, no pr variable, goto-found / break-then-test: <= 0.956. Direct::Play 0x44b0b0 with
  Stream::Play's loop source: 0.809.
- (physics, GridCheck 0x407740 equiv 0.954 -> 0.956) When the original reloads spilled variables at a block start
  in a different order than ours, the order is the variables' first reference in the function: a dead
  `T* p = 0;` at the top (real def later) moves p's reload first, no code emitted. Frame home order of two
  spilled struct locals moved only with extra memory (fld) references of one of them; see compiler_rules.md C
  "Wave 28 notes (physics)". Negative: Resolve's final `mov al,1`/`pop edi` order and FollowWire's mid exit
  look like the E3 SetTableMusic mechanism (kept exit elsewhere at layout time); no source form found.
- (toolbox_a) When one arm of an if/else chain ends by jumping into ANOTHER arm's identical store block (and a third
  identical copy elsewhere stays separate), write it as `goto label;` into that arm (label before the shared
  statement): TBIPushButton::UpdateFrame 0x440c70 0.794 -> 0.813, then dropping the `b` local (inline
  `step + m_firstFrame`) and `a++;` before `hot = 0;` 0.817. See compiler_rules.md "Wave 28 notes (toolbox_a".

## Wave 29 idioms
- (H) A "one-step lag" may be OURS taking one cursor step too many: `t = (t + 1) % n` on a global loads t via the
  cursor. Diagnose by deleting the suspect statement in a scratch copy; if later regs then match, wrap that load
  in a volatile read (`// DECOMP:` stand-in). Matched PBInit_EndBall 0x426cf0.
- (I) Frame slots: more memory refs = lower address; tie -> later last reference gets the higher slot. Register
  ties depend on other live (even memory-resident) locals, not just the contestants' counts (marquee w/h).
- (G) Only 3 functions in the game jump back to a mid-function exit; layout follows a threaded edge on a global.

## Wave 30 idioms
- (menus) A C1 tie lost by one reference: add a redundant known-value store inside a branch that already tests
  the value (`if (r == 1) { r = 1; ...`): no code, one more ref. Matched PBInet_NewAccountDialog 0x42a680.
- (menus) Remove an interfering single-use local (`int x = cx - w;` -> `cx - w` twice), THEN redo declaration
  order: for a copy chain `a = g; b = a;` the root variable matters (CreditsScroll 0x408600: `int line = 1;
  TBFont* hfont = g_credFont1; TBFont* font = hfont;` = match; neither change alone helps).
- (io_core) An arm's `return K` that the orig compiles as a JUMP into another arm's identical `mov eax,K; pop..; ret`
  block (and where ours instead shares K in a register with a compare or store, `mov eax,1; cmp ecx,eax` /
  `mov [g],eax`) was a `goto` to a label on an EARLIER `return K` in the source: put the label inside the early
  return's braces (`if (t <= next) { ret1: return 1; }`) and `goto ret1;` from each such arm (a `break` to the
  post-switch return re-lays out the whole switch instead). Matched PBInit_BonusCountDown 0x426e90 (0.878 ->
  1.000, two arms). It needs code in the target: a goto to an empty `return;` in a void function is threaded away
  (SetTableMusic, no change).
- (toolbox2_ui, DrawString 0x456280 MATCH) A load/conversion the original evaluates without a scratch-register
  rotation step: name it, `int code = (unsigned char)*s; f(code);` (a named local with a conversion is a C1 web,
  the inline expression a cursor temp; a plain-load init is copy-propagated and does nothing). Same for an advance:
  `const char* n = s + 1; char c = *n; s = n;`. Find it with the H1 deletion test applied to the block's OWN first
  temp (replace it with a constant). See compiler_rules.md H "Wave 30 notes (toolbox2_ui ...)".
- (draw, layout rule + negatives) A jump-table join is laid out after the FIRST textual case (others after the exit)
  only when it is the bounds-check `ja` target (no `default:`) AND the last textual case returns; otherwise after its
  last pred. MysteryAward's `ja` goes to the retry loop, so not its shape; UpdateLamps latch temp is not moved by
  deleting any tick-block statement (not H1). See compiler_rules.md E2 "Wave 30 notes (draw". Car::Advance stays A1.
- (big, DrawSpans 0x447180 0.865 -> 0.965) A named local that holds a CSE-able sum (`int yy = s.y + y;`) can
  outrank the CSE temp the original keeps in a register: write the expression at each use. After removing one
  local, re-sweep the other local-vs-field choices (x0) — their effect flipped. A third copy of a merged tail
  (`p += len * 3; continue;` at the end of the enclosing if) lifts len above p. Advance the base pointer itself
  (`d = d + off`) instead of a new pointer local to get the sum in the dying register. See compiler_rules.md
  B2 "Wave 30 notes (big".
- (toolbox_a, Hash 0x432450 lead, not adopted) When the original computes a two-array IV difference as
  `sub this_reg,buf; add this_reg,K` (subtract first, then the field offset, in place in `this`'s register), write
  the difference as an explicit local in that order: `int d = (const unsigned char*)this - buf + 0x140;` and
  index `b[d]` (a `w = m_weights` pointer gives `lea r,[this+K]; sub r,buf` instead). Left: a this/name
  register swap (0.918 vs HEAD 0.945). A volatile read of a loop flag stops jump threading of its re-test
  (NextTab diagnostic, 0.854). See compiler_rules.md C3 "Wave 30 notes (toolbox_a".
- (physics, negative) GridCheck's prev/cur home swap and Resolve's final `pop edi; mov al,1` resisted the wave-29
  rules too (I1 predicts ours for GridCheck; Resolve's tail is one duplicated IR tail, the orig block is its home).
  See compiler_rules.md I1 "Wave 30 notes (physics". scratchpad/w30_physics/v.py: `v.py src/x.cpp 0xADDR vars.py`
  with `V = [(name, [(old, new), ..]), ..]` scores text-substituted variants in parallel (set
  THRILLRIDE_FLAGS_FROM=src/<folder>/x.cpp; KEEP=<name> keeps that variant's scratch .cpp for udiff.py).

## Wave 32 idioms
- (draw, MATCH UpdateLamps 0x10002240) Latch order of several IVs next to a kept `j + K` counter: index EVERY array of
  one pointer family through `int id = j + K;` as `[id - K]` (and pass `id` where `j + K` was), and bind any family
  member that then gets its own K*4 IV through a reference at the loop top (`int& t = g_st.tick[id - K];`). Partial
  families don't move the order. See compiler_rules.md B1 "Wave 32 notes (draw".
- (toolbox_a, negative) A local copied from a member (`style = m_push.style`) that the original keeps in one register
  for the whole function may be rematerialised from memory in ours (`test byte [mem],2`, reloads after `sete`) once
  a stand-in temp is removed; a `x & k` local restores the register (UpdateFrame uf/g6). See compiler_rules.md
  "Wave 32 notes (toolbox_a".
- (big) Re-apply old idioms to old files: TBIListBox::Update still had `TBSound_Play(GetColor(k), ..)` although the named
  `int snd = GetColor(k);` idiom (toolbox_b) was known; +0.014. grep a file for call-as-argument sites when the original
  makes the inner call before the outer pushes. See compiler_rules.md "Wave 32 notes (big".
- (io_core) A clamped parameter the original never writes back (`mov ecx,[freq]; test; cmp; mov ecx,100 ...; push ecx`)
  but ours puts in the wrong scratch register: write the clamp as ONE conditional expression at the use
  (`Set(!f ? 0 : f <= 100 ? 100 : f >= 100000 ? 100000 : f)`), not `if (..) f = ..` assignments (TBSoundDeviceDirect::Play
  freq region now identical). Stream/Direct::Play i in esi is a coalesce with `ch = &g[i]` (i dies there), not a C1
  count: `ch = ..; idx = i;` order frees it (but shifts minp/pr). See compiler_rules.md "Wave 32 notes (io_core".

## Wave 33 idioms
- (agent O, diagnostic) The order of the conjuncts of one `&&` test decides scratch-register rotations far downstream (DrawSpans
  fast-path loop 1 0x447180: y-first orders give the original's loop body exactly, x-first keep ours) while a plain early
  reference of the same variable (`int y0 = y` at the top) changes nothing. When a downstream block is one rotation off and
  deletions inside it do nothing, grid the conjunct orders of the nearest preceding compound test (sd5.py, 24 orders).
- (agent M, MATCH NewFlipper 0x404830) A two-way select stored to one member (`else f->m_x = c ? a : b;`) and the
  if / else-if / else chain (`else if (c) f->m_x = a; else f->m_x = b;`) compile to the same arms but rank registers
  differently elsewhere in the function: try the chain when a pointer/counter pair is swapped and the function has a `?:`
  store. Also: when a score plateaus over many reorders, group the variants by the compiled sequence of the residue block
  (scratchpad/w33_M/sig.py); a group with the original's sequence at the SAME score is the base to continue from.

## Wave 34 idioms
- (agent Q, MATCH TBVolume::Hash 0x432450) A multi-way "any of these chars" test whose `||` form gets the right branch
  layout but the wrong registers elsewhere, while separate ifs get the registers but the wrong IV / branch threading:
  write the FIRST test as the condition of a `?:` whose false arm is the rest of the `||`:
  `if (*p == '\\' ? true : (*p == ':' || *p == '|')) name = p + 1;` (also `? 1 :` and `*p != '\\' ? (..) : true`).
  One copy of the arm, the `||` layout, and the weight of the separate-if forms. Nested `?:` for the second test too
  (`? true : *p == ':' ? true : *p == '|'`) loses it (0.945); `(a || b) ? true : c` 0.885.
- (agent R, method) Before chasing "hidden EH temporaries", dump the function's FuncInfo (`scratchpad/w34_R/fi.py 0xFUNCINFO`,
  the address is the `mov eax, imm` in the handler thunk pushed by the prologue): the unwind-map size is the number of
  states, each entry's parent/action tells which object it is. IntroAnim2 has only the two `new` cleanups, so no hidden
  object exists there. For truncation tests use `scratchpad/w34_R/pfx.py` (masks esp offsets, frame size and branch
  targets); a cut that makes the frame smaller merges slots and proves nothing about later code.
- (agent P, MATCH TBBuffer::DrawSpans 0x447180 0.965 -> 1.000) A NAMED pointer local that holds a sum used only in
  its own block (`unsigned int* pc = (unsigned int*)((char*)d + d->offA); p = (unsigned char*)(pc + 1); n = *pc;`,
  or `d = d + d->offB` reused) is a C1 web and takes no eax/ecx/edx cursor step (F1); the same sum written inline
  at each use (`p = (unsigned char*)d + d->offA + 4; for (n = *(unsigned int*)((char*)d + d->offA); ..)`) is CSE'd
  into a single-block temp that DOES step the cursor. One missing step there left every later block one rotation
  off. Symptom: orig `mov t,[d+off]; lea pc,[t+d]` (load in the cursor register, sum elsewhere) or an unfolded
  `mov edx,[edi+0x20]; add edi,edx`. Find the spot with a marker temp (`g_mk1 = g_mk0;`) inserted block by block
  in a scratch copy: where the marker restores the downstream registers, the original had one more cursor temp.
  Then `src = p + (a - s.x0)` via the struct field (not the x0 local) put src in p's dying register. See
  compiler_rules.md F "Wave 34 notes (agent P".

## Wave 35 idioms
- (agent S, method) The marker test (`g_mk1 = g_mk0;`) is a STORE: inside a loop whose residue depends on a CSE'd member sum
  (`m_h + m_y` shared by a break test and the rotated loop test) it aliases the members, kills the CSE and reshuffles
  everything (vDraw 0.991 -> 0.93), also with a file-static marker. Use it only where no member/global value is CSE'd across
  the insertion point; otherwise diagnose by deletion (H1). For a dead `lea` left before a partial-register write
  (`lea edx,..; mov dl,..`), the lea is an address the SELECTOR left unfolded (a single-block cursor temp) and the peephole
  folded the load afterwards: count it as one cursor step (compiler_rules.md "Wave 35 notes (agent S").
- (agent U, MATCH x2: TBSoundDevice[DirectStream|Direct]::Play 0x44c950 / 0x44b0b0) min-search loop where the running
  minimum loses its scratch register to the candidate temp: write the update as `best = &a[i]; minp = best->priority;
  bestIdx = i;` (read back through the just-stored pointer; CSE leaves one copy) and the free-slot arm as `ch = &a[i];
  idx = i;`. Gives the original's i ecx / minp edx / temp esi map and lets a separate bestIdx keep a register. Diagnosed
  with a `g_probe = minp;` after the steal `if` (one extra read of the merged value flips it; reads at the top don't).

## Wave 36 idioms
- (agent W, MATCH: PBBall::GridCheck 0x407740) Two scalar-replaced struct locals (prev/cur of an edge loop) with byte-identical
  code but swapped 12-byte frame homes: declare them as ONE array `Vec3 edge[2]` (or one struct with two members). The
  elements keep the aggregate's order in the frame (element 0 lower); code and registers do not change. Waves 26-35 spent on
  reference counts / tie-breaks for this swap were the wrong lever.
- (agent X, MATCH: TBBFile::FindChunk 0x44d8b0) A block the original lays out after the next `jmp`-ending block (G3
  deferral) can come from a LOCAL assigned in both arms and re-tested at the join: `if (n > 0) count = n; else
  { n = 1; count = 0; } if (count == 0) goto scan;`. When replacing an `if (0) { L: ... }` park, keep `if (0) goto L;`
  if the label's backward edge was shaping a loop (here it stopped the break path from being rotated); score both
  effects separately before dismissing a natural form.

## Wave 37 idioms
- (agent Y3, MATCH: PBPlunger_Update 0x42b300 0.857 -> 1.000; scratchpad/w37_Y3/) A threaded copy that the original
  lays out between two later arms (here `cmp [g]; je exit; jmp release` after the start arm, before the held/release
  chain) is a REAL source block at that position, not a compiler copy: jump to a label placed there and write the
  re-test out. `else if (!pressed) goto np; if (!g) { start; return; } np: if (!g) return; if (!pressed) release; else
  held..`. The B path's `!g` re-test is known and threaded away (no code), the np path's `!pressed` test is threaded
  into the release arm. Wrapping the label as `if (0) { np: if (!g) return; }` gives the same bytes; the label inside
  an else-arm 0.762. Read the original's block ORDER as source order before trying spellings of the condition.
- (agent Y4, negative, SetTableMusic 0x427fd0) To find whether a register residue in an early arm is caused by a later arm, delete
  the later arm (truncation) before trying spellings: SetTableMusic's OFF arm keeps d=eax alone, so its d=ecx in the orig
  comes from a live value at d's def (cur), not from ON. A known local re-test after a call is threaded BEFORE register
  allocation; one that sits after a call keeps the local alive across it (callee-saved reg), so don't use it to fake
  liveness. See compiler_rules.md "Wave 37 notes".
- (agent Y2, NewGame 0x425a40 0.866 -> MATCH) A residue that is only the ORDER of loads/stores inside one block is the
  scheduler, and its inputs are the memory dependence edges, not source order. Probe what an access may-alias first
  (MSVC 6 /O2): a pointer store through `p = &g_obj.arr[i]` blocks only loads of g_obj (p is tracked to its symbol);
  a load of a different global floats to the block top past every p-> store; a direct `g_obj.arr[i].f = 0` store
  may-aliases every later p-> store and gets scheduled earlier (more successors), and drags any earlier p-> store with
  it; a `*(volatile int*)&p->f = 0` store is a barrier for every later memory op without changing its own code. If the
  original pins a load after N stores but lets a later store go above it, use a different symbol for the load + a
  volatile barrier store (DECOMP stand-in). See compiler_rules.md "Wave 37 notes".
- (agent Y1, negative, FollowWire 0x407fc0) When a register residue might be a cross-block CSE temp (an address like
  `lea edx,[esi+0xc]` computed once and reused in later blocks, where the original recomputes it per block), delete the
  statements that use it one at a time (truncation) and count the leas: here removing ONE statement (the hit block's
  `m_pos = m_pos + step`) made the whole loop byte-identical, so the source shape is right and the residue is a
  1-reference C1 margin, not a spelling. MSVC 6 folds every address spelling (pointer arithmetic, casts, memcpy,
  inline params, references) into the same CSE. See compiler_rules.md "Wave 37 notes".

## Wave 38 idioms
- (Z4, MATCH PBInit_SetTableMusic 0x427fd0) Mid-function exit after the FIRST arm (`pop ecx; ret` there, the last arm
  with its own `ret` and failing tests jumping BACK): add a dead re-test of a global the last arm just stored that
  gotos into the first arm (`g = true; if (!g) goto X;`, `X:` before the first arm's first statement), marked
  `// DECOMP:`. No code; the label survives as a block boundary and changes the layout. Also: a `bool cur = g;` local
  tested in one arm lets the compiler substitute the tested param register for a stored constant (`mov [m],cl`) and
  pins later loads below it; test the global directly in that arm (CSE'd with the hoisted load) to get `mov [m],0`.
- (Z1, negative, FollowWire 0x407fc0) A cross-block address CSE (`lea r,[esi+0xc]` computed once, original recomputes
  it per block) is formed only where the address is anticipated on EVERY path out of the block that first computes it.
  Test this with a throwaway guard before the use in one successor (`if (b) use;`): if the original's per-block leas
  appear, the residue is the CFG at CSE time, not a register margin. Guards on locals fold before the CSE (no effect);
  the original's skip path must have been a late-threaded known-value test. See compiler_rules.md "Wave 38 notes (Z1)".
- (Z2, MATCH MysteryAward 0x10003620) Jump-table stubs that the original lays out AFTER their join's exit (`a7` falls into
  `balls`, a8..a10 `mov esi,K; jmp back` after its `ret`): add Z4's dead re-test in a LATER arm, right after an existing
  global store, jumping to the join: `g_ts.flag766 = 1; if (!g_ts.flag766) goto balls;` (`// DECOMP:`). Which arm hosts
  it also changes the scratch-register walk (a14/a15 match, a11/a12/a22 layout only): score every storing arm.

## Wave 39 idioms
- (AD, negative, marquees 0x40e2b0 / 0x40bb10) The wave-38 dead re-test (`g = K; if (g != K) ..`) deletes a dead ARM before
  register allocation, even an arm with loop-weighted uses: it only contributes a block boundary/edge (layout), never a C1
  reference. Gotos from it INTO a loop body/latch break loop rotation (big regressions). Don't use it to add weight to a
  variable. See compiler_rules.md "Wave 39 notes (agent AD)".
- (AB, MATCH FollowWire 0x407fc0 0.910 -> 1.000) A cross-block address CSE (`lea r,[esi+0xc]` once, orig recomputes it per
  block) AND a mid-function exit (exit after the FIRST arm, the last arm with its own `ret` and its null-callback `je`
  jumping back) were both fixed by ONE code-free edge: `if (0) goto X;` as the LAST statement of the function (after the
  final `if (cb) cb(b);`; also inside the call arm after the call), with `X:` in the earlier (hit) arm right AFTER the
  statement whose address use was CSE'd. A constant `if (0) goto` survives to layout here exactly like Z4's dead re-test
  of a stored global; it does not need a store. Hoist decls whose initialisation the goto would skip (C2362). Score the
  label at every statement boundary of the target arm: before the add 0.651, after it 1.000, later 0.90-0.95.
- (AC) A register residue at a function's ENTRY can be set by block structure far below it: TBIListBox::Update's head zero
  register (waves 24-34, every head spelling tried) came from one dead edge into the drag arm's while loop
  (`g_tbCaptureItem = 0; if (g_tbCaptureItem) goto dragged;` in the other release arm, `dragged:` after the loop): 0.865 ->
  0.891. When the head is "unfixable", grid the dead-edge lever over the WHOLE function (source store x target statement,
  scratchpad/w39_AC/edge.py), not just near the residue; also check which REAL-code probes fix it (here a kept phi read).
- (AA, GridCheckBall 0x4071b0 0.913 -> 0.920) A dead re-test only folds for a GLOBAL just stored from a register/constant
  (`g = nc; if (g != nc)`); stores through a pointer (`obj->m_flags`, `ball->m_6c`) are not value-tracked and leave a real
  test. When a shared compensation block (`mov ecx,[g_global]` reload before a loop latch) should be per-arm, wrap the
  arm's final call in two dead edges: `L1: Call(); L2: if (0) goto L1; if (0) goto L2;` (one alone does nothing). Score
  every label position: forward edges into joins never change layout here, backward ones do.

## Wave 40 idioms
- (AH, negative, marquees 0x40e2b0 / 0x40bb10) MSVC6 merges a duplicate induction variable (same init/step) into the
  original before C1 counting, and folds no-op conversions (short/unsigned params, `& 0xff`, casts) and inline-helper
  parameter copies (by value or by `int&`/`const int&`) before allocation: none of them adds a reference/weight to a
  variable. Don't use them to win a callee-saved tie. See compiler_rules.md "Wave 40 notes (agent AH)".
- (AF, negative, tool) `{ }` scope blocks do not change code on 8447 /O2: scratchpad/w40_AF/scopegrid.py SRC ADDR (reuses
  tools/edgegrid.py) wrapped every same-block statement range of IntroAnim2 (907 compiled) and TBFont::DrawString (193):
  every variant byte-identical to HEAD. Use scopes only for frame-slot sharing. IntroAnim2 / DrawString: no gain from local
  types, struct-held glyph coordinates or removing the frame local (compiler_rules.md "Wave 40 notes (agent AF)").
- (AG) Old stand-ins can block the real fix: TBIPushButton::UpdateFrame 0x440c70 0.817 -> 0.844 came from removing the
  wave-18 `t_style90 = style & 2` stand-in TOGETHER with naming the original's spilled `b = step + first` temp, an
  `a += ..` arm and `hot = 0;` before `a++;` (each alone neutral or worse); the dead-edge lever, exhausted on the old
  base, then gave +0.020 on the new one. After any real-code gain, rerun tools/edgegrid.py. See compiler_rules.md
  "Wave 40 notes (agent AG)".
