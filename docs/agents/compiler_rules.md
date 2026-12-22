
## C: register allocation (wave 20, agent C)

Test files: scratchpad/w20_regs/ (`cc.sh x.cpp` compiles with the 8447 toolchain + Toolbox flags and
disassembles; `show.sh x.cpp` prints one line per function; `try.py src/f.cpp 0xADDR variants.txt`
verifies whole-function replacement variants in a scratch copy). t5/t7/t8/t10/t12/t13/t14/t15.cpp are
the probes behind the rules below.

### C1. Registers go to variables in priority order; priority = loop-weighted reference count
- Scratch registers are handed out eax, ecx, edx in decreasing priority; callee-saved ones esi, edi,
  ebx, ebp (t12: four ints live across calls with 4/3/2/1 refs get esi/edi/ebx/ebp, whatever the
  declaration or use order).
- Each reference counts once; a reference inside a loop counts ~11-12 straight-line refs (t8:
  one extra `p[5] = 3` in a `while` body outweighs 11 refs after the loop, not 12; with `for(;;)`
  + break it is ~18). References inside an `if` (any nesting depth, t13) count the same as
  unconditional ones: there is no branch-probability weighting.
- Ties go to the variable referenced first (t8 S0/S1: swapping the two statements in the loop
  swaps eax/ecx; swapping the parameter order does not).
- Only references that survive optimisation count: `(void)s;`, `s = s;`, a redundant `*s` that CSE
  removes, `x++` vs `x += 1` change nothing (t6).
- Ref counts are taken BEFORE the late code-layout passes. The compiler's own tail duplication
  (copying a small join block into each predecessor that jumps to it) and cross-jumping
  (tail-merging identical block ends) run after allocation. So:
  - code the compiler DUPLICATED was one statement in the source (counted once);
  - code the compiler MERGED may have been several statements (each counted, each its own web).
  When the instruction stream matches and only a register permutation is left, look for duplicated
  or merged tails in the original and move the statement into / out of the arms.

Examples (both matched this wave):
- TBIPushButton ctor 0x440500 (this/&m_push esi<->edi): the original's six `mov [edi+0x24],0xc`
  case stores were ONE `m_type = 0xc;` after the switch (default arm `goto done;` past it). Six source
  copies gave `this` five extra refs and the top callee-saved register.
- TBStrings::Get 0x437440 (s/d/char rotated through eax/ecx/edx): the original's single
  `mov [ecx],dl; inc ecx; inc eax` was the copy `*d++ = *s++;` written in BOTH arms of
  `if (*s == '\\') {..} else` and merged by the compiler. With one shared copy, `*s` and `s[1]` are one
  web (the char), and its refs put it above s and d (al); split in two webs, each is below s and d,
  so s=eax, d=ecx, char=dl as in the original.
- Wave 21 notes (menus): C1's duplicated-tail rule matched GenericProc 0x409d20 (0.945 -> match).
  The original has three identical `mov eax,[hwnd]; push -1; push eax; call EndDialog` blocks (cases
  99, 1 and 2 of the 0x2400 switch); the copy in case 1 was the compiler's duplicate of case 99's
  statement, reached from case 1 by `goto` (label inside case 99's `if (!t1 && !t2) { m1: EndDialog(hwnd,
  -1); }`). With its own copy in case 1 the hwnd temp of case 102 got ecx instead of eax: a
  one-statement difference elsewhere moved a scratch register in an unrelated case. Sharing case 2's
  copy as well, or putting the label in case 2, is worse (0.84-0.93): only the copy the compiler can
  duplicate back to the same layout works, so try each subset of identical blocks.
  Negative, C1 counts do not explain: GenericButtonClick 0x40a630 (buttons 4 refs vs the 1 constant's
  5 memory stores; orig buttons ebx / 1 ebp, ours 1 ebx / buttons edx and the sum temp ebp);
  CreditsScroll 0x408600 (font ~29 refs in one web, shade 7, yet orig gives shade edi over font ebx;
  the 22 CTRL `font =` arms are straight-line copies in both builds, no merged tail);
  PBInet_NewAccountDialog 0x42a680 (r 3 refs beats pass 2 in orig, ours gives pass ebp).

- Wave 22 notes (menus, C1, negative/diagnostic; scratchpad/menus22/):
  - PBInet_NewAccountDialog 0x42a680: the ebp contest is pass (stack param, ref'd at TBSetEditText and
    strcpy) vs r (TBDoDialog result: def, `== 1`, return); both live across the inlined strcpy rep movs
    so neither can take esi/edi, ebx = ui. Ours gives pass ebp, i.e. pass >= r (a C1 tie 3:3 with the
    param's entry def counted would explain it, pass referenced first). Folding the age-question result
    into r (`r = GenericInterface(..); if (!r)`, a second web of the same variable) does NOT add to r's
    priority: 0.875 (ours then keeps name in ebp). Ref counts of disjoint webs of one variable are not
    additive (same as C3's CreditsScroll note).
  - UpdateMain/ScoreMarquee 0x40e2b0 / 0x40bb10: final-code counts are row 1 inner + 2 outer, py 1 inner +
    1 outer, so C1 predicts row > py (ours: row ebx, py ebp); the original gives row ebp, which is the
    register of row's first web (the `xor ebp,ebp` zero before the h<=0 join). So the original
    coalesced the two row webs rather than ranking them; C1 alone does not explain it. `py++, py++`
    and `py = py + 1 + 1` (extra pre-optimisation refs) change nothing, as C1 predicts; `row = 0` before
    loop 1 (3 positions) 0.832.

### C2. Constants get a register by instruction form, not by source spelling
- A constant used as a 32-bit immediate stored to memory (`mov [m], 0` / `mov [m], -1`) is put in a
  register from 2 uses on (`xor eax,eax` / `or eax,-1`); compared against memory
  (`cmp [m], -1`) from 4 uses on, then it takes a callee-saved register (`or esi,-1`) (t14, t15).
- `cmp reg, -1` and `push -1` never count. Spelling it as a local (`int none = -1;`) is
  constant-propagated and changes nothing.
- So "-1 kept in ebx" in an original (TBIStringListBox::DrawItem 0x4535b0) means its comparisons
  were against memory (member re-read at each test): fix the member loads that ours caches in a
  register (`mov ebp,[esi+0x130]; cmp ebp,-1`) and the constant follows. Not solved here.

- Wave 21 notes (toolbox2_ui): C2's DrawItem case is solved in part. Ours CSE'd the `m_colorN.fg == -1`
  tests with the switch-case loads of the same fields (`mov ebp,[esi+0x130]; cmp ebp,-1` ... `mov ebx,ebp`).
  When each case copies the whole pair instead (`TBIListColor col; switch: case 1: col = m_color2; ...`
  then `bg = col.bg; fg = col.fg;`), the block copy is not CSE'd with the earlier scalar loads. The
  tests then compare memory (3 memory compares + 3 register compares) and -1 goes to ebx as in the
  original (0.944 -> 0.961). Pointer selection (`col = &m_color2`) is worse (0.924). So if a value the
  original reloads is CSE'd in ours, the original may have read it as part of a struct copy.
- Wave 21 notes (toolbox2_ui, C1): a named local that holds a sum the compiler CSEs anyway (`int limit
  = ctl->h + extra; int newY = y + lineMax;`) is its own web. The original computed the loaded operand
  into a different register than the sum (`mov edx,[h]; lea ecx,[edx+eax]`, and `mov edx,h; add edx,eax`
  with y left in eax). Writing the expression at each use, with no local, and `y += lineMax;` instead of
  `y = newY` matched TBTextLayout::Compute 0x4564c0 (0.939 -> match). A local that is assigned once
  and read 2-3 times is worth inlining when only the destination register of an add/lea is wrong.

- Wave 22 notes (toolbox2_ui, C1 ties): the SCOPE of a block-local declaration moves register ties in
  unrelated code. TBIScrollBar::Handle 0x450b60 (0.930 -> match): the only residue was in switch case 3
  (`m_page` loaded into edx for `imul edx,eax` vs ours `imul eax,[m_page]`, and the m_sbFlags temp
  ecx vs edx), but the fix was in the flag-4 warp loop at the top: `POINT pt;` declared next to
  `TBIRect fr;` (outer block) instead of inside the loop body. Code of the warp loop is unchanged.
  Found by `permute.py --regs` as an odd `int n_k = k + 1; ...[n_k - 1]` index rewrite (2 s); the
  stand-in only added a symbol, so try moving address-taken struct locals (POINT/RECT) to an outer
  block, or in/out of a loop body, when a --regs best has a meaningless extra local.
- Wave 22 notes (toolbox2_ui, C4-like): a call result added to a register variable: TBIListBox::vDraw
  0x4548b0's `GetItemHeight(i) + y > m_y + m_h` computed `add eax,ebp` before `add ecx,ebx`; the
  original computes the member sum first. Naming the call result (`int h = GetItemHeight(i); if (h + y
  > m_y + m_h)`) flips the schedule (0.989 -> 0.991). Operand order / side swaps of the compare do not.
- Wave 22 notes (toolbox2_ui, slot sharing): a function-scope struct local only shares a stack slot with
  an earlier block-local of the same size (TBIStringListBox::DrawItem's i == -2 `RECT line` and r)
  when it is in a sibling scope: wrapping r and the rest of the function in `{ }` gives the original's
  shared slot (score unchanged, 0.961, but one residue fewer).
- Wave 24 notes (toolbox_a, slot sharing by SIZE, MATCH): TBDirty::AddLine 0x4422e0 (equiv 0.988 -> match).
  The only residue was the slot of the box's memory-resident field (orig shares the 8-byte end point
  e's slot 0x14, ours shared r[4]'s 0x1c). The box was ONE 16-byte struct `{ x0, y0, x1, y1 }`, so it
  paired with the 16-byte r[4]; as two 8-byte point structs (`struct Pt { int x, y; } lo, hi;`, or any
  two 8-byte structs) lo pairs with e as in the original. So disjoint-lifetime locals share a stack
  slot with a local of the SAME SIZE (consistent with the wave-22 DrawItem note): when the original
  puts a value in another local's slot, size the struct holding it to match that local. Scalar
  stand-ins (a ref to b.x0) do nothing. Repro: scratchpad/w24_tba/al1.py.

- Wave 22 notes (io_core, C2 + scope, MATCH): TBBitmapTable::ReadFormat1 0x44e420 (0.930 -> match).
  The original's `xor ebx,ebx` is ONE register shared by the zero constant (`cmp [all],ebx`, `push ebx`
  for FindChunk's 0, `mov [g_tbBitmapError],ebx` in the `all` arm) and the sum n (`add ebx,eax` in the
  read loop, `cmp ebx,[m_count]` after it); the count-down k lives in path's dead slot. Ours had n at
  the outer scope (`int n = 0;` before `if (!all)`, all arm `= n`) and a `do { } while (--k)`: k got ebx,
  n a stack slot. The fix needs BOTH: `int n = 0;` declared inside the CPA: block (all arm stores a
  literal 0) AND `for (int k = m_count; k; k--)`. Each alone is worse (0.891 / 0.895); while(k--) 0.961,
  `k > 0` 0.971. So when the original shares a callee-saved register between a constant and a
  variable, give the variable the narrowest scope, write the constant as a literal elsewhere, and
  then score the loop-counter forms as a grid (one-at-a-time edits missed this in waves 16-21).
- Wave 22 notes (io_core, C1, negative): TBSoundDeviceDirectStream::Play 0x44c950: with the B1
  base fixed by a redundant `&& sample >= 0` after the priority test (pr load back after the sample
  test, as in the original), the only residue is i<->pr in ecx/esi (0.956). The break arm is laid out
  outside the loop (ch from i, not the IV), so i's loop refs are just `bestIdx = i` and the inc; pr
  has 3. Reordering best/bestIdx, `best = &g[bestIdx]`, while loop, pr in block scope, swapped
  compare, `minp = g[i].priority`: no change; --regs 60 s nothing. PBInit_EndBall 0x426cf0: the
  scratch registers of the reload chain rotate (orig after `dec`: edx,eax,ecx,...; ours ecx,edx,eax);
  the orig's `continues--` value temp takes part in the rotation, ours does not (allocated earlier,
  by priority?). `--x`, `x -= 1`, `x = x - 1`, pointer local, OnPlayerChange local, `g_players +`,
  arm nesting/early return: byte-identical; --regs 60 s only the unfaithful bonus-store move.
- Wave 23 notes (menus, C1 + B1, negative but a usable lever; scratchpad/menus23/ex*.py): a USER pointer
  that walks a record array (`sc = in->m_scores[g]; do { sc->..; sc++; } while (--n)`) is allocated
  differently from the compiler's strength-reduced IV for the k-indexed form of the same loop. In
  PBWonScores::Exchange 0x430550, `int size = 4;` written late (where the original stores it) gets edi
  when the loop is k-indexed (the compiler IV loses, 0.913); with the user pointer the IV wins edi and
  size stays in memory as in the original, but MSVC does not rebase a `p++` user pointer, so the base
  is the record start instead of the original's field +0x1c (0.988; HEAD, early `size = 4`, 0.996).
  So "variable X wins a register over a loop pointer" can be flipped by turning the index into a
  pointer local; the cost is the B1 base, which only a strength-reduced index picks.
- Wave 23 notes (menus, C2, negative): DetectBitDepth 0x412550: the original stores `double speed`'s
  0.0 as two `mov [m],0` immediates (late-expanded double constant, like the unsigned->double hi-word
  stores) and still tests `speed > 125.0` on the TBAlloc-failed path (fld from the home slot). Every
  0.0 initialiser we tried (`= 0.0/0/0.0f`, at top / after the alloc / else arm / `if (!p)`, struct or
  array wrapper, pointer/reference local, inverted compares) lets MSVC fold that test (0.795);
  `*(__int64*)&speed = 0`, two int stores or a union make 0 an ebp constant (0.825); memset/ZeroMemory
  (HEAD) gives `xor eax,eax` + 2 register stores (0.871). `#pragma optimize("p", on)`: 0.60.

- Wave 23 notes (toolbox2_ui, CSE across a loop back edge): a byte the original compares in MEMORY at the
  loop top (`cmp byte [ebp],0x26`) where ours keeps it in al was a value our build had CSE'd from the
  bottom-of-loop exit test of the previous iteration (`s++; if (!*s) break;` -> `*s` available at the
  head on both edges). Reading the byte BEFORE the advance (`char c = s[1]; s++; len--; if (!c) break;`)
  makes the two loads different expressions, so nothing is available at the head and every `*s` is a
  memory compare again (TBBitmapTextControl::DrawString 0x456280, 0.848 -> 0.891; `if (!s[1]) break;
  s++;` moves the inc and is worse, 0.766). Left: scratch registers rotated by one (orig eax/ecx where
  ours edx/eax) in 6 blocks; --regs 60 s nothing.
- Wave 23 notes (toolbox2_ui, saved-flag copy): `tf = f->m_flags; f->m_flags = tf | 0x80; tf &= 0x81;` gives
  the long-lived tf the load's register and ORs a copy; the original loads into eax, copies to edi for tf,
  ORs eax in place and masks edi after the store. That is `unsigned tf = f->m_flags & 0x81; f->m_flags |=
  0x80; f->m_flags &= ~1;` (the mask folded into the declaration, `|=` re-reading through the CSE'd
  load). TBIStringListBox::DrawItem 0x4535b0 0.961 -> 0.972 (that block now identical). With it, the
  chained rect zeroing `clip.m_h = clip.m_w = clip.m_y = clip.m_x = 0;` gives the original's x,y,w,h store
  order (score unchanged, one residue fewer). Negative there: per-field case copies of the colour pair in
  either order and direct bg/fg locals (0.943-0.944, -1 leaves ebx), all 24 orders of the four r stores
  (<= 0.971), member-wise copy of cr (0.81-0.83), `r = *(TBIListRect*)m_text` (wrong layout), reference
  binding `unsigned& fl = m_text->m_flags` (0.955-0.960), tf/cur/bg/fg/col declared at function scope
  (identical); --regs 60 s nothing.
- Wave 23 notes (toolbox2_ui, reference binding, negative): binding members through `int&`/`const int&`
  (vDraw 0x4548b0 `int& drawn = m_drawn` at fn/block/loop top or before `= 0`, `const int& hh = m_h`)
  turns the member into a may-alias memory access: the `m_h + m_y` CSE across the latch is lost (0.950-
  0.967). Binding to a MEMBER is not the tables lever (globals indexed by a loop variable); don't sweep
  it on member-only residues.
- Wave 24 notes (toolbox2_ui, named local copies of a MEMBER pointer / member reads; scratchpad/w24_tb2ui/,
  `sw.py src/x.cpp 0xADDR gen.py`, ND=1 adds the udiff residue count `nd`, which moves when the score does not):
  the wave-23 PBRaft lever (named copy of a global pointer) works for member pointers and member reads too.
  - TBIStringListBox::DrawItem 0x4535b0 (0.972 -> 0.976): `int th = m_text->m_h; int ty = m_text->m_y;`
    before the four `r.m_x = m_x; r.m_h = th; r.m_y = ty; r.m_w = m_w;` stores makes the original's
    block exactly (m_text loaded BEFORE m_x, stores y, w, h, x with x last). A `TBTextControl* tc =
    m_text` copy alone gives the m_text-first load but not the store order (0.973); `int&`/`const int&`
    th/ty 0.973; all 24 store orders x {copy, ref, int} x {hy, yh} swept (144), only int locals + order
    x,h,y,w reach it. Aggregate init `r = { m_x, .., m_h }` 0.823.
  - TBBitmapTextControl::DrawString 0x456280 (0.891 -> 0.906, stand-in): `TBBitmapTable* t = m_table;` at the
    top of the '&' block, used for both GetBitmap calls, keeps t in esi (the original reloads `this` into eax
    and reads [eax+0x20]) but fixes the GetClip push order and the `r = clip` copy order downstream. Refs to
    params (`int& x = x0` etc., 15 subsets), a g_tbDisplay copy (0.60-0.76), `TBBitmapTable*&`/`* const&`/
    `self = this` (folded, identical), unsigned-char s, a shared `c` for `*s`/`s[1]` (0.866-0.895), block-local
    vs function-scope b/ch/ul/c, `int w = b->width`: no further gain; --regs 60 s (3211) nothing.
  - Negative: DrawItem's case copies load bg before fg in the original (fg is field 0): struct copy, per-field
    copies, direct bg/fg locals, `int&` bindings to col fields: unchanged or 0.956-0.958. The inlined
    TBIClipRect `w + x < r.m_w + r.m_x` gives `lea ebp,[edx+ecx]` (orig [ecx+edx]) at the first column clip
    only: `cr; cr = clip`, ref-bound cr/clip/x/cw, a local helper with the arm rewritten 5 ways: no change
    or worse. TBEditNotify 0x44f780's dead `lea edx,[eax+ecx*4+0x400]`: memcpy/memmove for the palette copy,
    casts to 4-byte structs of other shapes (char[4], 2 shorts, uint): identical (char[3] worse).
- Wave 23 notes (toolbox_a, C1 webs, reference to a SCALAR LOCAL: 1 MATCH + 1 equiv; scratchpad/w23_tba/,
  `sw.py src/x.cpp 0xADDR script.py [basefile]` scores python-generated variants). A plain int local is
  split into one web per definition, so `v += e` / `v = v + e` gets a fresh scratch register for the sum
  (`lea eax,[..]` / `add eax,esi`, v's register left alone). Declaring it as `int v0 = ..; int& v = v0;`
  (the reference is folded away, no code) keeps ALL of v's definitions in one web: the sum is computed in
  place in v's register (`add esi,eax`), and the changed web set moves scratch choices nearby.
  - TBDirty::AddLine 0x4422e0 (0.957 -> equiv 0.988): `int& mx = mx0; int& my = my0;` for the midpoint
    makes `mx += (e.x - mx) / 4` / `my += ..` in place and puts the quarter-point stores in source order.
    Only both refs work (`my` alone 0.910). Left: b.x0's slot (orig shares a.x's 0x14, ours r[0]'s 0x1c);
    invariant under all 6 a/e/r declaration orders, function-scope a/e/r, reusing b for a, refs on
    b.x0/a.x/wide/tall/w/h, and --regs 90 s (11k variants).
  - TBAnim::DrawFrame 0x431af0 (0.961 -> MATCH): case 3's `int rx0, ry0; int& rx = rx0; int& ry = ry0;` plus
    `rx += x; ry += y;` (x first). Refs alone moved the x/y loads of the join to eax/ebx the wrong way
    round (0.956); the statement order then picks which load takes ebx. Refs with the old ry-first order,
    `r[1] = ry + y` forms or refs on only one of rx/ry: 0.90-0.961. So when a load at an if/else join takes
    a callee-saved register the code doesn't need, try reference-bound locals for the variables defined
    in both arms, then grid the order of the join statements.
  - No effect (identical code) on TBFont::DrawString 0x436200 (gx/gy/h/w/sx/sy/oy, x/y/len params, any
    one or two), TBVolume::Hash 0x432450 (sum/x/b/w/c/h), UpdateFrame 0x440c70 (each of its 12 unsigned
    locals), TBParentWndProc 0x434100 (w, r, hwnd/wParam/lParam); NextTab 0x43f7a0 worse (0.701).
    A `TBRect& clip` / `const TBRect& c = clip` in DrawString: 0.815.

- Wave 24 notes (io_core, reference to a POINTER local, MATCH; scratchpad/w24_io/rr.py): the wave-23
  scalar-local reference lever works on pointer locals too. TBReadRawBitmap 0x44ed20 (0.943 -> match): the
  original builds src as `lea ebx,[bits+got]` and decrements it with a separate `dec ebx`, and computes dst
  as `lea eax,[edx+eax-1]` (bits first); every plain spelling of `bits + got - 1` folds the -1 into one lea
  (waves 19-23, 216+ variants). `unsigned char* src0 = b->bits + got; unsigned char*& src = src0; src--;`
  keeps the dec separate (one web, updated in place), and dst needs the same treatment:
  `unsigned char* dst0 = b->bits; unsigned char*& dst = dst0; dst += b->height * pitch - 1;` (bits first).
  src before dst is required (dst first: 0.89); `--src`/`src -= 1`/declaring then assigning are equal;
  `src += got - 1` from bits, or the whole sum in the initialiser, stay 0.943-0.948. With the src ref
  alone 0.995. So when the original splits an address computation into lea + a separate inc/dec/add on
  the same register, bind the pointer to a reference and write the steps as separate statements.
- Wave 24 notes (io_core, negative): reference-bound pr/minp/bestIdx/i (all 15 subsets) in
  TBSoundDeviceDirectStream::Play 0x44c950: identical (0.956) or worse with a separate loop-2 counter
  (0.945); renaming the other two loops' i: identical. TBSoundDeviceDirect::Play 0x44b0b0: the original's
  bestIdx is ebp initialised from the FLAGS argument slot ([esp+0x24], a dead read; flags stays live in
  memory), `this` stays in ebx for the whole function; every Stream-style bestIdx form (plain, ref, `=
  flags/prio/id`, top/late, pr local, redundant sample test, int/unsigned minp: 72) spills `this` and
  keeps flags in ebx after the loop (0.803-0.809 < HEAD 0.919).

- Wave 25 notes (physics, C4-like float term order + negatives; scratchpad/w25_physics/*.py via sw.py):
  - GridCheck 0x407740 (0.897 -> 0.904): the wave-23 `cb` stand-in had flipped the da/db fld order back to
    x, z, y (orig z, y, x). The 36 term-order pairs for da/db: only `z, x, y` in the source (`a.z*n.z + a.x*n.x
    + a.y*n.y`, same for db) gives the original's (z + y) + x sequence; = the volatile diagnostic. Re-check
    the float sum order whenever a stand-in changes how an operand is loaded. Left: in the inlined edge loop
    orig keeps prev.z in ebp (+ a memory copy for the fld) and spills p to the dead d.x param slot (shared
    with db); ours gives p ebp. No change from: p before/after first/prev (6 orders), `unsigned short*& p`,
    `Vec3& prev`, walking poly, per-field `prev = cur`, a static inline EdgesHit helper (0.880), cb vs
    g_curBall vs this for each of da/db/m_hitVert (27 x 3 orders), the hit-exit spellings (s copy, `PBBall*&
    saved`, `Vec3& vel`, cb->m_vel 0.857, per-field 0.860); --regs 60 s (3589) nothing.
  - NewFlipper 0x404830 (equiv 0.943): the original stores tip r through f (`[ebp+0x38]`) but c.x through a
    pointer in eax that is computed before `test bl` (`lea eax,[ebp+0x2c]`). With r via f, our tc web (3 refs:
    c.x store, tx read, copy source, the same 3 as the original) drops to edx and the lea is scheduled late
    (0.863-0.867); without tc, c.x is stored `[ebp+0x2c]` (0.858-0.87). 108-variant sweep of tc declaration
    position (6) x r position (3) x {f, tc} x {ptr, ptr&, *const}: <= 0.943.
  - FollowWire 0x407fc0: the original's m_pos by-value temps sit in different 12-byte slots (operator+'s copy
    of m_pos reuses operator-'s slot 0x38, result in t's 0x2c; ours p1's 0x44 / 0x38). Per-arm `d = p1 -
    b->m_pos` / `d = verts[k+1] - ..` (arms not cross-jumped: 0.647-0.683), named step / np temps, `d *
    (left/len)`, `Vec3*&` bindings of &b->m_pos for d and for the add, ternary t (0.804): <= 0.910.
  - PointInPolygon 0x403820 and PBCollision::Resolve 0x403320: their residue is the A1/A2 one-slot scheduling
    shape (orig issues the independent load before the dependent fld / `sub esp`); not worked further.
- Wave 26 notes (physics, C1 via a flag JOIN + slot order + B2, GridCheck 0x407740 0.904 -> equiv 0.954;
  scratchpad/w26_physics/gc*.py via sw.py):
  - The inline edge loop's register contest (orig prev.z in ebp + memory home, p in the dead d.x param slot;
    ours p in ebp) was decided by the hit TEST's shape: `bool h = false; if (prev.z != 0 || cur.z != 0) h =
    EdgeHit(prev, cur); if (h) <exit>` (or the same as a static inline helper with if/return, any param form)
    gives the original's allocation; the `(..) && EdgeHit(..)` condition, a `?:` helper, an `int` helper and
    `bool h = (..) && EdgeHit(..)` do not. So a call result that reaches its test through a join/flag (later
    threaded away, no code left) changes ref counts / webs like C1's merged tails. Try it wherever an
    `if (a && Call())` result goes straight to a goto/return and the loop's registers are off.
  - Stack slot ORDER of locals follows where they are used, not declared: with the hit exit as one `hit:`
    block after `return false` (goto from 2 sites), saved/vel got slots after verts/cell and first; writing
    the 3-line exit at both sites (compiler cross-jumps them back into one block) gave the original's
    order (vel before first, saved before verts). Declaration scope/order of first/prev/cur/p/h: no effect.
  - `Vec3 first = verts[*poly]; unsigned short* p = poly;` (first read via poly, then the copy) lets p start
    in poly's register (no `mov ebx,esi`); walking poly itself: 0.867.
  - B2: `if (da > 0 && db > 0) continue;` instead of `if (da <= 0 || db <= 0) { .. }` puts the `fstp st(0)`
    pop block right before the latch (falls into it) as in the original. The same edit in GridCheckBall
    0x4071b0 (continue or break, with/without else) changes nothing: its residue is the cross-jump.
  - Left (equiv): prev/cur memory homes swapped (orig prev.z 0x64 / cur.z 0x70) and the loop-top reload
    order p/verts; per-field prev = cur (0.704), cur/prev at function scope, p at 4 scopes: no gain.
- Wave 26 notes (physics, negative): NewFlipper 0x404830 with the inline PBCircle::Set for pivot and/or tip
  (f-> / pointer-local this, ternary arg or a precomputed x) 0.928-0.941, r stored early via f 0.85-0.86, a
  fresh pc/tp pointer for the px/tx reads 0.941 (px then after the m_baseFrame store but tx before px).

- Wave 25 notes (io_core, alias by OBJECT, NewGame 0x425a40 0.832 -> 0.866; scratchpad/w25_io/ng*.py): MSVC 6's
  alias analysis works per symbol, not per field: a store to any member of a global object may-aliases a load
  of any other member, and through a pointer derived from it. HEAD's separate externs (g_gameSettings,
  g_numPlayers, g_players, g_47c06c = gameSettings+0x10) let ours hoist the g_numPlayers load above the 0x340
  rep-movs copy and the g_47c06c load above the record stores; the original loads them after the copy / after
  the first four `p->fNN = 0` stores. One struct over 0x47bb8c..0x47c39c (`PBGameBlock`, members used for
  every access in the function, numBalls read as `*(int*)&settings.pad[0x10]`) gives both orders. Left: the
  p->f88 store goes before the numBalls load in ours (orig: load, lea, push, f88, push, f00): all 23x24
  positions of the f88/f00 statements, an `int`/`int&`/`const int&`/pointer copy of numBalls at 6 positions
  (single-use locals are forwarded to the use), name/sprintf-arg locals, `g_gameBlock.players[i].fNN` for any
  1-3 of the first six stores: <= 0.866; --regs 60 s (9572) nothing. Same struct for EndBall 0x426cf0's
  g_47bdc4/g_47bdc8/g_players/g_47bb9x: byte-identical (its residue is a scratch rotation, not alias).
  Rule: when a load of a global is not hoisted over a store to an "unrelated" global in the original, the two
  are likely fields of one object.
- Wave 25 notes (io_core, negative): ReadPacked 0x457f30 case-3 `*pbuf` temp (edx vs orig ecx): pointer copy,
  `void*`/cast store, ref-bound dst, block scope, return-value local: identical. FindChunk 0x44d8b0 `first:`
  block: in an `else if (0)` arm after the level-up arm, a `switch (0)` after it, inside the `lv == 0` test,
  after `if (1) continue;`, level-up arm without continue + else-chain: 0.913-0.978 (never moves before the
  plain-chunk test). CryptRead / SetTableMusic / BonusCountDown / Stream::Play / Direct::Play: rediagnosed
  only (cross-jump / layout / constant-in-eax / C1 i<->pr / `this` spill), no new lever applies.

- Wave 26 notes (draw, REDUNDANT RE-TEST in an else-if chain, MATCH; scratchpad/w26_draw/am*.py via sw.py):
  ScoreBoardContainer::AddMessage 0x41d6c0 (equiv 0.996 -> match). The original has two Append copies with
  different vtable temps (shared copy edx, plain copy eax, laid out after the exit). Every two-copy form of
  waves 17-25 (`else { Append; return; }`, `else goto plain;`, gotos, 9 shapes) gives the right layout with
  the temps swapped (0.972). Writing the final arm as a re-test that is already known true,
  `} else if (flags & 0x400) { ..iterator.. if (inserted) return; } else if (!(flags & 0x400)) { Append;
  return; } Append;`, matches; so do `else if (1) {..}`, `else if (true)`, `else { if (1) goto plain; }`.
  So a constant/known condition in an else-if chain survives as a real branch until after register
  allocation: it changes which scratch register the round-robin picks for temps in the arms (here not the
  layout). `else if (mp)` (not known) 0.979; `!(flags & 0x500)` 0.976. Negative with the same lever:
  `if (1) stmt` / known-true `if (fl & 2)` etc. around DrawBitmap 0x4191e0's case-2/3 row stores (81
  variants: identical code, folded early outside an else-if chain); `if (1) {}` / `else if (1) {}` /
  `else if (1) goto` inserted after each statement of UpdateLamps 0x10002240's j loop (60): identical.

- Wave 26 notes (io_core, all negative, no src change; scratchpad/w26_io/*.py via sw.py):
  - TBFile::ReadPacked 0x457f30 (equiv 0.994): the orig's two `*pbuf = dst` tails (case 3, and the case-0/default
    join) both load pbuf into ecx with `mov eax,ebp` before the store; ours gives case 3's copy edx. ONE shared
    tail (case 3 `break;`, any case order/default/fall-through into a shared TBMemFree) makes both copies one web
    (the compiler duplicates the tail back, so C1's "duplicated tail = one statement" holds) but that web gets eax
    and the return move sinks after the store (0.964). If-chain 3,0 0.982 (layout differs), 0,3 0.885. Known
    re-tests (`if (method == 3)`, `if (dst)` in case 3, `else if (1)` in an if-chain or after case 0's clamp:
    the wave-26 draw lever) are folded inside a switch: identical. Ref/pointer locals for pbuf/out/src/dst,
    casts, `(void)`: identical; --regs 60 s (3823) nothing.
  - TBBFile::FindChunk 0x44d8b0 (0.978): the orig places the `first:` block (n <= 0 entry: `n = 1; count = 0;
    goto scan`) right after the level-up block's `jmp` (the first jmp-ending block after its `jle`), as if
    deferred by a threaded edge (wave-25 Update rule). Natural forms (`if (n <= 0) {..goto scan;}`, if/else with
    the reset arm, a `doReset` flag known on both edges, `count = 0; if (n > 0) count = n; else n = 1; if (count)
    reset`) all lay it out inline after the `jle` (0.913-0.917); HEAD's if(0)-parked stand-in stays best.
  - CryptRead 0x42c480 (0.965): the orig has two copies of `test ebp; je ret0; jmp <delete call>` (read fail and
    checksum fail) and the tail-check fail jumping into the full `if (buf) delete` block. One shared `fail:`
    label (goto for all 3, or nested ifs with one final `if (buf) delete buf; return false;`) is NOT tail-
    duplicated into the preds by ours (0.913); goto for 2 of 3 fails: 0.937-0.965; checksum-success arm first
    / `else` / sum local: identical. The 3-copy form's checksum copy is still cross-jumped into the read copy.
  - Stream::Play 0x44c950 (0.956): all 12 orders of the break-arm (idx, ch) x steal-arm (best, bestIdx, minp)
    statements: <= 0.956 (orig's order minp-before-bestIdx in the arm does not move i above pr).
  - BonusCountDown 0x426e90 (0.878): residue = constant 1 shared with the return value in eax (`mov eax,1; cmp
    ecx,eax` for `g_bcSkip != 1` + `return 1`; `s_bcDone = 1; return 1;` stores eax). The orig's default arm
    jumps to a shared `return 1` block; `break;` to the post-switch `return 1` in the default arm and/or case 5
    reshuffles the function's tail merging (0.829-0.835).
  - Toolchains 8168/8799/8966 give the same scores for SetTableMusic/BonusCountDown; 9044 and 5.0 worse.

### C3. Things that did not work (this wave)
- CreditsScroll 0x408600 (font/y ebx<->edi): routing all four `<FONTn>` arms through one shared
  `setfont: hfont = font; continue;` drops font below ebp (overshoots); routing 1-3 of them
  changes nothing. Ref counts on a variable with many disjoint webs are not simply additive.
- TBVolume::Hash 0x432450: the original computes the weights-buf difference IV in `this`'s register
  as `(this - buf) + 0x140`; ours `(this + 0x140) - buf` into a new register. This is the
  strength-reduction/reassociation, not allocation priority; m_weights[b-buf], `b[wd]` with
  `int wd = m_weights - buf`, an index i: all worse.
- Limit of C1's tail rule: it moved whole-function (callee-saved / loop-carried) choices. For a
  short scratch-register residue in a return tail (TBFile::ReadPacked 0x457f30, `*pbuf = dst` via
  edx instead of ecx in case 3), turning case 3's own `TBMemFree; *pbuf = dst; return size;` into
  `break;` to the shared tail is worse (0.994 -> 0.964: the compiler does duplicate the tail, but
  the eax/ecx/edx round-robin in both copies changes). Reverted.

- Wave 21 notes (toolbox_a, all negative, no src change):
  - Wrapping a scalar local in a one-field struct (`struct { unsigned v; } a;`) gives byte-identical code
    (scalar replacement); a copy `t = a` used in one branch is copy-propagated away. Neither reproduces
    a variable that is memory-resident but cached in a callee-saved register over one region
    (UpdateFrame 0x440c70's `a`: [esp+0x10] + ebx over the `!(style & 0x10)` branch, with the
    `mov ebx,[a]` duplicated into both predecessors of the join).
  - C1's merged-tail rule does not always apply when the arms differ in more than the tail: writing
    Hash 0x432450's `sum += *w * *b; x ^= *b;` in both arms of the upper-case `if` (to give x the
    refs to beat the w IV) is NOT cross-jumped back (0.823-0.828); UpdateFrame's mode==0x10 arm that
    jumps into another arm's `m_frame = a + hot` copy, rewritten as one shared statement
    (`m == 0x10 && !cond` / `m == 0x10 || ...`), is worse (0.739 -> 0.699).
  - TBButtonNextTab 0x43f7a0's flags/back register swap is a consequence of jump threading, not of
    the spelling: ours threads away the bottom-of-loop `test back` re-tests (the original keeps even
    a test right after the same failed test), which removes back's loop-weighted refs, so flags wins
    ebx. Fix the threading first; no source form found that disables it.
- Wave 24 notes (toolbox_a, negative; scripts scratchpad/w24_tba/*.py via sw.py):
  - TBFont::DrawString 0x436200: the residue is ONE web. In ours gy's value at the join after the
    `gy < clip.y` arm is enregistered (arm ends with `mov eax,ebx`, then `imul edx,eax` for pitch*gy);
    the original reloads gy from memory there (`imul eax,[gy]`), which frees eax for clip.y (orig
    clip.y=eax, clip.h/sum=ebx, gy temp=edx with `gy + h` in place). gx's equivalent join is NOT
    enregistered in either build. No change from: the 3 statements of the arm in all orders with and
    without oy (0.951-0.963), ref-bound oy, the 12 term/operand orders of the dst sum, a pitch local,
    an offset local, dead initialisers on gx only / gy only / none (0.948-0.958), swapped compares.
    A `volatile` gy read (diagnostic) 0.911.
  - TBVolume::Hash 0x432450: `TBVolume* v = this` (also `* const`), `&m_weights[b - buf]`,
    `m_weights + (b - buf)`, w before b, `w`/`b` bound through pointer references: byte-identical;
    an int/unsigned i index into m_weights alongside the b pointer 0.809. The orig's `sub ebx,buf;
    add ebx,0x140` (IV difference computed in place in this's register) stays out of reach.
  - UpdateFrame 0x440c70: reference-bound a and first (`unsigned a0; unsigned& a = a0`) on HEAD and on
    the `first`-local version (0.685): byte-identical.
  - NextTab 0x43f7a0 (with the focus copy): back as int/unsigned/int&/const int& x loop-2 `flags & 4` /
    `back`: <= 0.742; --regs 60 s (1643 variants) nothing. The `back` re-tests are still threaded away.
  - TBParentWndProc 0x434100 residue = scratch registers rotated by one in 4 blocks (orig ecx/edx
    where ours eax/ecx; switch index orig ecx, ours edx). Loop form of the ACTIVATEAPP walk
    (for/while/do) and compare operand order change nothing.
- Wave 25 notes (toolbox_a, JUMP THREADING = constant propagation of branch facts; TBButtonNextTab 0x43f7a0
  0.742 -> 0.883; scratchpad/w25_tba/nt*.py via sw.py): 8447 threads a loop's bottom re-test away only
  when the tested VARIABLE has a known constant value there (from the entry test, `while (!back)` -> back
  == 0 in the body). It does not reason about expression values: `while (!(back = flags & 4))` (the same
  invariant value re-assigned in the condition, LICM hoists the `and`) keeps every re-test, including the
  original's back-to-back `test; je; test` at the loop-1/loop-2 boundary (0.742 -> 0.853). But re-assigning
  from the variable itself (`flags &= 4` while flags is known 0) is folded and threaded again.
  The second half was C1 + parameter reuse: the original's `and ebx,4` computes the direction flag IN
  flags' register and keeps the other flag bits in a stack copy. `unsigned int fl = flags;` at entry, the
  loops' bit tests via fl, and the PARAMETER reused as the flag (`while (!(flags &= 4))`, `while ((flags &=
  4))`) gives that (0.883: frame, slots 0x14/0x1c, entry and both loop bodies' allocation). A copy alone is
  copy-propagated (fl as int/long/const, any position: identical, 0.853); only modifying the parameter
  keeps the two apart. Left: loop 1 still threaded (flags is known 0 inside it, which also makes MSVC
  materialise the `& 8` test constant as `mov bl,8`), so loop 1's bottom and the `mov [0x1c],ebx` after the
  first `and` are missing. `flags = fl & 4` in either condition (not folded) reallocates the entry (0.77-
  0.83). --regs 60 s on both bases: nothing.
- Wave 25 notes (toolbox_a, negative): TBFont::DrawString 0x436200: an `int cy = clip.y` local for the
  h-clip test/arm, the gx-style arm without oy, a `TBBuffer* b2 = buf` / pitch / `ry = gy` copy for dst
  (48 combos): 0.963 or the known 0.959 (gx-like arm); --regs 60 s (1868) nothing. TBVolume::Hash
  0x432450: weights read as `m_weights[b - buf]` (5 spellings) is not strength-reduced at all (x lands in
  edi as in the original but 0.827); a fully indexed `buf[i]`/`m_weights[i]` loop is not reduced either
  (0.745-0.758); w through a reference with a separate `w += 0x140` step from `this`: identical; x/sum
  types (16 combos) <= 0.945. UpdateFrame 0x440c70: reusing the dead `over` parameter as isPush: identical.

- Wave 26 notes (toolbox_a, all negative, no src change; scratchpad/w26_tba/*.py via sw.py):
  - TBButtonNextTab 0x43f7a0 (0.883): the loop-1 latch is threaded in every form where the tested variable is
    the reused parameter. Byte-identical (0.883): `(flags &= 4) == 0`, `!(flags = flags & 4)`, `!(bool)..`, `?:`,
    `for(;;){if ((flags &= 4)) break;}` (0.836), guarded do-while, `goto next1`/`goto top1` loop forms, a separate
    `back = (flags &= 4)` / `flags = back = flags & 4` (copy-propagated back into flags). Guarding a do-while with
    an expression on the COPY (`flags &= 4; if (!(fl & 4)) do {..} while (!flags);`) still threads the latch
    (0.811-0.813). Tests that are not a plain zero test (`< 1`, `<= 0`, `!= 4`, `& 4`, `>> 2`) emit other code
    (0.71-0.82). Original facts for whoever continues: `and ebx,4; mov [esp+0x1c],ebx` happen ONCE before loop 1
    (0x1c is the flag's home, used by loop 2's reload), the entry `jne` targets the second of the back-to-back
    `test ebx,ebx` pair; loop 1 never reloads. --regs 60 s (1740) nothing.
  - TBIPushButton::UpdateFrame 0x440c70 (0.794): original allocation, for a rewrite: style = edx for the whole
    function (`test dl,2/7/0x10` every time, no `style & 2` slot), m_firstFrame = ebp (a register local, `inc ebp`
    for first+1, `add ebp,[hot]` for the first+hot store), step = edi, c/hi = eax, span = esi; a, hot, s8, b, cur,
    orig in memory (frame 0x18) and isPush in the dead `over` argument slot. A from-scratch rewrite with `first`
    local and `style & 2` inline (no t_style90 stand-in) gets the 0x18 frame but puts a in esi and style in ebx
    (0.739; 16 first/m_firstFrame combos for a/a1/b/c 0.745). HEAD's stand-in stays.
  - TBFont::DrawString 0x436200 (0.963): the x-clip block matches because clip.x is ALREADY in ebx from the
    skip loop (`add eax,ebx` for clip.x + clip.w); the y block has no such earlier value, so ours loads clip.y
    first into ebx (orig: clip.h -> ebx, clip.y -> eax, gy + h in place in edx). Not reached; --regs 60 s (3310)
    nothing. TBVolume::Hash 0x432450 / TBParentWndProc 0x434100: rediagnosed only (IV reassociation in `this`'s
    register / scratch rotation), --regs 60 s (4455) on Hash nothing.
- Wave 30 notes (toolbox_a; scratchpad/w30_tba/h*.py n1.py u*.py via sw.py, no src change):
  - TBVolume::Hash 0x432450, the IV form SOLVED, a register tie left: an explicit difference local
    `int d = (const unsigned char*)this - buf + 0x140;` (declared after sum/b/x) with `b[d]` in the loop and no
    w pointer gives the original's `lea ecx,buf; sub this_reg,ecx; add this_reg,0x140; [this_reg+eax]` and x in
    edi, byte for byte. What is left is ONE swap: this+d web esi / name ebx (orig name esi / this+d ebx), and
    that costs more than HEAD's residue (0.918 < 0.945, not adopted). Not fixed by: the 24 decl orders of
    s/b/x/d, int/long/unsigned/pointer d, `d += 0x140` as a second step, `d[b]`, operand order, a separate
    strip pointer `s`, `name++; c = *name`, for-strip, no second `!name`, 16 x/sum types, d declared at the top
    or before memset (0.817-0.896), --regs 60 s (11355 variants). The inline forms (`b[(uchar*)this - buf +
    0x140]`) are not strength-reduced (0.827); `w = (uchar*)this` + `w[0x140]` keeps a separate w IV (0.899).
    The flip is I2-like: adding d's web to `this` lifts this above name AND x (name drops from esi to ebx),
    so the next agent should look for a way to lower the this+d web (or lift name) without touching the loop.
  - TBButtonNextTab 0x43f7a0: a volatile read of the direction flag at the loop-1 test (`back = flags & 4`
    separate, `while (!*(volatile unsigned*)&back)`) stops the threading: loop 1 gets the original's bottom
    re-test, the back-to-back test pair and `test byte [esi+0x30],8` (no `mov bl,8`), but the flag test
    reads memory and the fl copy coalesces into edi (0.854); on the reused-parameter form (0.834-0.845).
    So the original's loop-1 flag was NOT known zero in the body; still no non-volatile form.
  - TBIPushButton::UpdateFrame 0x440c70: an instruction-order-faithful rewrite (first/b locals, `lo = b`,
    `(style & 2)` inline) = 0.744 (a in esi, style ebx and reloaded from [ecx+0x84]); + `style & 2` temp
    0.719, without first 0.729/0.791, `t = a` copy for the second region, style decl order, volatile style:
    <= 0.744. The orig's register-pressure picture: region 1 has style edx, first ebp, step edi, span esi,
    c eax, isPush bl = every register busy, which is why a is memory there.
- Wave 21 notes (physics, all negative, no src change; repro variants in scratchpad/w21_physics/*.txt,
  `try.py src/x.cpp 0xADDR variants.txt` replaces just the function body):
  - Stores of the SAME lvalue at the end of if/else arms are sunk into the join before scheduling,
    so C1's "merged tail written in every arm" lever does not exist for them: NewFlipper 0x404830's
    `m_baseFrame = n*7` in 1, 2 or 3 arms (if / else-if / else, ternary, `(n+1)*7`) is byte-identical.
    The original's join block starts AFTER that store (the next `px = m_pivotC.c.x` load is not
    hoisted above it); ours hoists it. Reading px through a pointer local (`PBCircle* pc =
    &f->m_pivotC; px = pc->c.x`) does block the hoist (alias analysis treats the local pointer as
    may-alias even though it CSEs to the same esi), but then tx is scheduled first (0.941 / 0.935 for
    all 18 px/tx/r orders, with/without pc for r). So a "load not hoisted over a store" residue can
    be a may-alias read; it was not the answer here.
  - Leading identical statements of both if/else arms are hoisted above the branch (FollowWire
    0x407fc0: `left -= len;` first in both arms -> one fsub before `test cl,cl`; the original has it
    per arm). Putting `b->m_pos = p1/p0` first in both arms un-hoists it (orig shape) but the score
    drops 0.910 -> 0.900: the real residue is `&b->m_pos` (lea [esi+0xc]) CSE'd into edx across all
    loop blocks, where the original recomputes the lea in 3 places (d block, before the dir test,
    len>left block); that frees ebx for p1.y in the original. Not reached.
  - GridCheck 0x407740: the original's inner edge loop keeps prev AND cur (6 ints) in ecx/edx/ebp and
    esi/edi/ebx, with p and verts in stack slots, and reloads g_curBall only on the edges into the
    outer latch. Ours keeps g_curBall loop-carried in ecx and reloads it INSIDE the inner loop after
    EdgeHit, which costs prev.y/z their registers. Walking `poly` itself (0.813), a static-inline
    edge helper (0.776), `Vec3& n` / `PBBall* cb` / Dot() for da/db (0.852 / 0.758): none.
  - Resolve 0x403320: one shared `LimitSpeed(); return true;` (the kick arm falling through) and two
    copies give identical code; the residues are the A1-like `sub esp,0xc` vs `mov edx,[eax+4]`
    order in the two ScaleTo arg copies and `pop edi; mov al,1` in the final exit (orig `mov al,1`
    first, as in its duplicated early exit).
  - GridCheckBall 0x4071b0 (B2-type layout, not registers): ours lays the loop latch + exit right
    after the case-3/4 `m_flags &= ~mask` arm (the first block that reaches it); the original keeps
    latch + exit LAST, entered by fall-through from the `fstp st(0)` (da/db > 0) block, with every
    other predecessor doing `mov ecx,[g_curBall]; jmp latch`. `continue` / `goto next;` before the
    latch / nested `if (Contains())` give the same or worse (0.913 / 0.913 / 0.885); --regs 60 s
    (1751 variants) no gain.
- Wave 22 notes (physics, may-alias refinement, negative; scratchpad/w22_physics/*.txt, `try.py` as in
  wave 21): only a pointer local that is NEW at the read blocks hoisting of the read above a store. In
  NewFlipper 0x404830, `tx = tc->c.x` through the `tc = &f->m_tipC` pointer already used for the
  earlier stores is byte-identical to `f->m_tipC.c.x` (hoisted). A fresh `PBCircle* tp = &f->m_tipC` read
  is not hoisted either (0.941, same as pc). `PBFlipper* g = f` copy: identical (copy-propagated). With
  pc + tp, r via pc, py via pc, r read first: 0.930-0.941. The `m_tipC.r = 140` store: via `f->` (orig
  form `mov [ebp+0x38]`) at any of 12 positions 0.854-0.867 (it splits the tc CSE); via `tc->` at the
  positions after `isLeft` 0.943 (= HEAD). --regs 60 s (2271 variants) nothing.
  FollowWire 0x407fc0: `&b->m_pos` is still CSE'd across the d / len>left / dir blocks in every spelling:
  `*(Vec3*)(PBWirePt*)&b->m_pos`, a `Vec3* bp` local, a `Vec3 pos = b->m_pos` copy for d, a pointer local
  for the `+=` copy, each with and without wave 21's m_pos-first arms (0.910 / 0.900). Address CSE does
  not depend on the pointer's type or on a cast.

- Wave 21 notes (io_core, negative): CryptRead 0x42c480: the residue is a cross-jump, not
  allocation: ours merges the checksum-fail copy of `test ebp; je; jmp delete` into the
  read-fail copy (jumps back), the original keeps both. delete vs delete[] / (void*) in one arm
  (to make the blocks differ) and one shared `fail:` label: no change / 0.913. ReadPacked
  0x457f30: case order swap, if-chain, case-0 own return, pointer temp for `*pbuf`: no gain.
  ReadFormat1 0x44e420 (orig n=ebx doubles as the zero constant, k in memory; ours the reverse):
  `for (k..)` instead of if+do-while, `n = n + ..`, `b++` in the call, `= 0` in the all-arm: no gain.
- Wave 22 notes (physics, cross-jump, negative): GridCheckBall 0x4071b0's B2-type layout residue is the
  same phenomenon as CryptRead: a cross-jump of identical tails. The cached-g_curBall reload
  (`mov ecx,[g_curBall]`) that ends the `m_flags &= ~mask` arm, the NewCollision arm and the EdgeTest arm
  is ONE block in ours (the &= arm falls into it, the other two `jmp` to it), and the loop latch + exit are
  laid out right after that merged block, i.e. mid-function. The original keeps three
  `mov ecx,[g_curBall]; jmp latch` copies, so the only fall-through into the latch is the `fstp st(0)`
  (da/db > 0) block at the end and latch + exit come last. Probes (behaviour-changing, scratch only):
  removing the &= arm moves the latch to after the next block that ends in the merged reload; while+i++,
  case 7 first, default first: byte-identical; if-chain + continue 0.891. Same score with the 8168 and
  8799 toolchains, so not a c2 version difference. When the original has several identical
  `reload; jmp X` blocks and ours has one block others jump into, nothing at source level has yet made
  MSVC keep the copies (CryptRead, GridCheckBall).

### C4. Wave 21 notes (draw): operand order of a commutative op follows FIRST-ASSIGNMENT order
- For `a + b` (and the terms of a reassociated sum) of two register variables, `lea r,[A+B]` /
  `mov r,A; add r,B` puts first the variable whose first assignment comes LATER in the source. Source
  operand order (`y + x`), parentheses / association (`p + (a + b)`, `d = p + a; d += b`) and the
  DECLARATION order (`int x, y, w, h;` up front, 24 orders) change nothing; the order of the
  initialising statements (`int x = r->x;` before `int y = r->y;`) does, even though the loads
  themselves are scheduled in the same order. (FillRect: x + w, h + y and x + y all obey it.)
- A product with a MEMBER operand (`bpp * x`) does not take its rank from a local copy (`n * x` with
  `int n = bpp;`): mixing the two in one sum moves that term without touching other uses of x/y.
- TBBuffer::FillRect 0x41a240 (equiv 0.988 -> match): parity `(x + y) & 1` wanted y first and the dst
  sum wanted the x term first; with HEAD's init order y,w,x,h both followed x. Fix: init x before y
  (flips both), then `pixels + bpp * x + p * y` (member bpp in the x term) flips the dst sum back.
- Negative (same lever): SetClipRect 0x41aa90 (`mov ebp,ecx; add ebp,[r+8]` for r->x + r->w; the
  y block is mem-first in both): operands are memory expressions, not variables; all 24 orders of the
  ox/oy/ow/oh copies, direct `r->` copies, `r->w + r->x`: 0.974. PBArle_Draw 0x4181e0 (x vs y CSE'd
  into eax for the DrawShade call): local n/pitch copies in any mix, `px` copy: 0.947.
- Wave 22 notes (toolbox_a, C4 extension): a DEAD initialiser counts as the first assignment.
  TBFont::DrawString 0x436200 (0.953 -> 0.963): gx/gy were block locals of the glyph loop (`int gx =
  g->x + x;` before `int h`, `int w`); the dirty-rect tests `gx + w > d.x + d.w` / `gy + h > ..` came
  out as `lea ecx,[esi+eax]` (orig `lea edx,[esi+eax]` with the other sum in ecx). `int gx = 0, gy = 0;`
  at function scope (no code: the stores are dead) and plain `gx = ..; gy = ..;` in the loop flips
  both. `int gx, gy;` at function scope without the initialiser changes nothing; `(void)gx` before the
  first assignment (the permuter's form) does the same as `= 0` (any early "definition"). Same trick
  tried with no effect: DrawFrame rx/ry (`= 0` at function or block scope), AddLine mx/my/q temps.
- Wave 28 notes (toolbox2_ui, C4 via a no-code FIELD reference, MATCH; scratchpad/w28_tb2ui/di*.py via sw.py):
  TBIStringListBox::DrawItem 0x4535b0 (0.981 -> match). The last residue was the first inlined TBIClipRect's
  `w + x < r.m_w + r.m_x` sum: ours `lea ebp,[edx+ecx]` (m_x first), orig `[ecx+edx]` (m_w first). One no-code
  statement right after the copy, `TBIListRect cr = clip; (void)cr.m_x;` (or `cr.m_x = cr.m_x;`), flips it; the
  old wave-18 `(void)clip.m_w;` stand-in is then unnecessary and was removed. `(void)cr.m_y` 0.980, `(void)cr.m_h`
  / `(void)cr` / `(void)&cr.m_x` / `(void)clip.m_x` / `int d = cr.m_x` 0.981, `cr.m_x = clip.m_x` 0.924; all 24
  per-field copy orders 0.82-0.835. So a `(void)s.f;` / `s.f = s.f;` on a field of a scalar-replaced struct
  LOCAL is not dropped before C4 ranking: it is an extra reference/definition of that field's web at that point
  (cf. wave 22's `(void)gx` = dead init). Try it on the field whose register should move in a commutative
  lea/add, placed right after the struct's initialising copy. Not a general lever: the same (void)/self-assign
  of params, locals, `*s`, m_table and of the address-taken RECT fields in DrawString 0x456280 (36+36 variants)
  and of pal/q/c/field in TBEditNotify 0x44f780 (24+30) changed no byte.
- Wave 22 notes (toolbox_a, negative): DrawFrame 0x431af0's last residue is ONE register: the `y` load
  for `ry += y` after the scale arm goes to ebx in orig (edx in ours; ebx is dead there in both).
  Not a merged tail (writing `ry += y; rx += x; r[0..1] =` in both arms of the scale `if` is not
  cross-jumped, 0.83), not operand/statement order, not rx/ry = bx/by (0.65).
  TBParentWndProc 0x434100: the four differing blocks (ACTIVATEAPP, the 0xa3.. dispatch, COMMAND,
  SYSCOMMAND) are one CONTIGUOUS run in the layout, matched code on both sides; source case order
  does not change any byte (cases are laid out canonically). Per-case `return DefWindowProcA(..)`
  in any subset of those three cases (duplicated-tail rule): all worse (0.78-0.92).
  AddLine 0x4422e0: the quarter-point `mx += (e.x - mx) / 4` is computed in place in mx's register in
  orig (`add esi,eax`), into a fresh eax in ours; named q temps, interleaving, dead inits: no change.
- Wave 22 notes (draw, C4 extension, PBArle_Draw 0x4181e0 wip 0.947 -> equiv 0.960): a member read
  through a DIFFERENT POINTER EXPRESSION that CSEs to the same register still ranks differently.
  `g_rleBuf = buf;` is stored just before; `x * g_rleBuf->bpp` compiles to the same `[esi+0x38]` as
  `x * buf->bpp`, but x becomes the first operand (`mov ecx,eax; imul ecx,[esi+0x38]`, orig) and x is
  the value CSE'd into eax for the later DrawShade call (with `buf->bpp` it was bpp first, y in eax).
  Over all 16 buf/g_rleBuf choices for pixels/bpp/pitch/g_rlePitch: bpp via g_rleBuf AND exactly one of
  the two pitch reads via g_rleBuf = 0.960; all-buf 0.947, all-g_rleBuf 0.957. Locals (`int px = x`,
  `int pitch = buf->pitch` after the store) and a static inline `RleAt(b, x, y)` are copy-propagated and
  change nothing. Left: `y * pitch` still loads pitch first and the two products land in ecx/edx the
  other way round (orig y-term into edx first, x-term into ecx). So when the operands of a mul/add are
  swapped and the function just stored a pointer to a global, try reading fields through that global.
- Wave 22 notes (draw, negative): SetClipRect 0x41aa90 (`mov ebp,ecx; add ebp,[r+8]` for the x block
  only; the y block is mem-first in both builds): `int x = r->x` local before/after the width test,
  `right` local, `int w = width`, `width < ..` / unsigned / `- width > 0` compares, x-arm with a saved
  old x / `r->w = r->x + r->w` / `changed = 1` first, `((TBRectPod*)r)->` reads in any subset of the
  x-block reads: all 0.974 or worse. SlideEffect::Step 0x423d40 (orig copies mid to ecx BEFORE the
  `even` test and computes j in ecx; ours computes in mid's edi then `mov ecx,edi`): if/else j, `j = mid;
  j -= d [+1]`, `j = mid - d; if (even) j--` (0.954), `mid - d - (even ? 1 : 0)`, `(even ? mid-1 : mid) -
  d`, `2*mid - next`, `mid - (next - mid)`: 0.934-0.974, none better. AddMessage 0x41d6c0: Append in
  every arm (0x100 fail, 0x400 !inserted, plain) 0.895, 0x100-arm own Append 0.926, plain-first test
  0.792. DrawBitmap 0x4191e0: `row = ..` first in case 2 (0.948), in both (0.939), col last (0.945).

- Wave 23 notes (io_core, C4/scheduling, MATCH): a NAMED LOCAL COPY of a global pointer is not just
  copy-propagated away: it moves where the global is loaded and which operand comes first.
  PBRaft_Event 0x424fa0 (0.922 -> match): `PBTableDesc2* td = g_tableDesc2; td->camera->Project(&p)`
  after the `PBVec3 p = obj->pos` copy loads g_tableDesc2 AFTER the copy (into the freed eax, orig) where
  `g_tableDesc2->camera->` hoists it into edx inside the copy; the same edit also fixed an unrelated
  later `x/200` sign-temp register (eax vs edx). Plus the second layer: `&g_raftImgA->images[frame]`
  (the global, == img) for im2, bound BEFORE `hot2`, makes the original's reload of `images` for im2
  instead of reusing the `img->images` test's load (any subset where the test and im2 differ in pointer
  expression gives it; 21/64), and `int w2 = im2->w;` after hot2 loads w before h. All three needed
  (each ablated: 0.934 / 0.940). BonusCountDown 0x426e90 case 4: `PBPlayer* cp = g_curPlayer;` for
  `s_bcTotal * cp->mult` puts s_bcTotal first (`mov eax,[s_bcTotal]; imul eax,[edx+0x54]`, orig) where
  `g_curPlayer->mult` gave `mov eax,[mult]; imul eax,[s_bcTotal]` (0.876 -> 0.878; the local declared
  before the TBSound_Stop call is worse, 0.833). Same lever, no effect: NewGame 0x425a40 (int/ref/ptr
  copies of g_47c06c/g_numPlayers/g_players/g_settings at every position), EndBall 0x426cf0
  (sb/cp/q locals for the scoreboard call, continues test and the reload chain).
- Wave 24 notes (toolbox_a, global copy pins an entry load): TBButtonNextTab 0x43f7a0 loads g_tbFocus at
  entry (`mov ecx,[g_tbFocus]` before the `flags & 0x100` / `!group` early return), ours after it, for
  the TBHotspotFind call. `unsigned int focus = g_tbFocus;` as the first statement gives the
  original's first 30 bytes (0.736 -> 0.742); `const unsigned int&` 0.701. A global read placed
  before an early-return test in the original is a named copy at the top of the source.
- Wave 23 notes (physics, C1/C4, global copy, GridCheck 0x407740 0.852 -> 0.897; scratchpad/w23_physics/
  gc*.py): a global pointer the loop keeps in a scratch register is a loop-carried value that MSVC re-loads
  after every call that kills it, and a later use of the same global joins that value. In GridCheck,
  ours used the da/db `g_curBall->m_hitNormal` load (after BallPlaneHit) as the loop-carried ecx, so the
  reload went right after each call (also after EdgeHit INSIDE the edge loop) and ecx was lost to prev.
  The original loads g_curBall FRESH into eax for da/db and re-loads ecx only at the latch, which frees
  ecx/edx/ebp for prev. A `volatile` read for da/db reproduces that exactly (0.904, diagnostic);
  `PBBall* cb = g_curBall;` at function scope (after the first block, used for da/db + m_hitVert) gives
  the latch reload too (0.897, kept as a stand-in; cb costs a 4-byte slot). Block-local copies, `PBBall*&`,
  `PBBall* const`, `**pp`, inline Dot/NDot helpers (6 forms), `this->` for da/db: byte-identical or worse.
  Open: which plain C++ makes one read of a global a separate value from the loop-carried copy.
  Not the same in GridCheckBall 0x4071b0: its original does use the loop-carried ecx for da/db (cb
  0.899, volatile 0.903 < 0.913).

- Wave 23 notes (draw, reference binding, MATCH): SetClipRect 0x41aa90 (0.974 -> match). The x-block
  sum `r->x + r->w` came out mem-first (`mov ebp,[r+8]; add ebp,ecx`); the original copies the cached
  r->x first (`mov ebp,ecx; add ebp,[r+8]`). `int& rx = r->x; int& rw = r->w;` bound AFTER the `x < 0`
  arm (before the `x > width` test) or right before the sum, and used for every later x/w access, gives
  it. Sweep (scratchpad/w23_draw/gclip2.py, 160 variants: int& / int* for each of x, w; 4 positions;
  both sum orders): 24 matches, all need BOTH x and w bound at position 2-3 with w not before x; x or
  w alone, or either bound at the function top (before the copy `o = *r` or the x<0 arm), stays 0.974.
  The sum's source operand order does not matter. So the binding acts as a new value reference for C4
  ranking only when it comes after the stores the earlier arm makes through `r->`.
- Wave 23 notes (draw, C1 coalescing, MATCH): SlideEffect::Step 0x423d40 (0.974 -> match). The original
  computes the mirror bit index `mid - d - 1` / `mid - d` directly in ecx (shift count) after a hoisted
  `mov ecx,edi` copy; every NAMED form (ternary `int j`, if/else into j, block-local j per arm, shared j
  after the if/else, j initialised from mid, dead `j = 0`) coalesces the subtraction with mid's edi and
  copies to ecx afterwards. Writing the expression in each statement with no local, `if (even) { movY |=
  1 << (mid - d - 1); movX |= 1 << (mid - d - 1); } else { ..(mid - d).. }` (CSE'd per arm, tails
  cross-jumped) matches. Same lesson as the wave 21 sum-local rule: a single-use temp that must end in
  a fixed register (shift count, here) is better spelled inline. Static-inline helpers (by pointer or
  by reference) are copy-propagated and change nothing.
- Wave 23 notes (draw, negative): PBArle_Draw 0x4181e0 (equiv 0.960): reference/pointer bindings of
  buf->pitch/bpp/pixels at 4 positions (incl. via g_rleBuf after the store; 330 combos), `const int&`
  bindings of x/y, named/dead-initialised xo/yo product locals, all 6 term orders x operand orders x
  buf/g_rleBuf sources (192): <= 0.960; the y-term still loads pitch first. AddMessage 0x41d6c0: a
  `goto append` from the 0x100 fail path to a copy in the 0x400 arm with the plain Append as the final
  statement (iterator part in its own block) reproduces the original LAYOUT exactly (both copies, plain
  copy last) but with eax/edx swapped (0.972); a `LinkedList&`/`*` binding of m_queue (any position,
  any subset of Appends) 0.82-0.94; --regs 60 s on the goto form nothing. DrawBitmap 0x4191e0: `int&`
  to h/row, `*&h`, a hoisted `clipB + h - 1` local (0.686), 24 orders of the clipB/clipR/row/col inits,
  5 spellings of the row sum and 2 of col: all 0.948; --regs 60 s on DrawBitmap and Step: nothing.
- Wave 24 notes (draw, C4 + named pointer copies, MATCH; scratchpad/w24_draw/ar1.py, ar2.py, sw.py):
  PBArle_Draw 0x4181e0 (equiv 0.960 -> match). The two products of `pixels + x*bpp + y*pitch` each
  need their own operand rank, and one pointer expression can only give one: ONE pointer local
  `TBBuffer* rb = g_rleBuf;` (after the store) used for pitch + the g_rlePitch copy fixed the y-term
  (`mov edx,y; imul edx,[pitch]`) but flipped the x-term back (0.963 wip, 68/512). TWO named copies
  match: `TBBuffer* b = buf; TBBuffer* rb = g_rleBuf;` with pixels/pitch via b and bpp/g_rlePitch via
  rb (16/512; either declaration order; pixels via either copy; the copy sources may be swapped as long
  as pitch and bpp go through DIFFERENT copies and g_rlePitch goes with bpp). So a named pointer copy is
  a per-product rank lever, not only a load-placement one: when two mul/add operand orders of one sum
  need opposite fixes, give each its own named copy of the same pointer.
- Wave 24 notes (draw, negative): AddMessage 0x41d6c0: the two Append copies' vtable temps (orig: first
  laid-out copy edx, plain copy eax) do not follow source order: `if (flags & 0x400) goto sorted;` with
  the plain Append textually FIRST still gives first-copy eax / plain edx (0.972, same as the goto form).
  Byte-identical over: `bool&`/int inserted (int 0.955), `delete it` without the null test, it at
  function scope, inserted in block scope, `for(;;)`, Next() result local, `type` for `mp->type`, Append
  receivers (`this->`, base-class cast, `List*`/`LinkedList&` local, `MessagePack* m` copy,
  `ScoreBoardContainer* sb = this` at 3 positions x every subset of copies; 90+ variants). DrawBitmap
  0x4191e0: every `goto flipY` form (24 case orders x break/no-break, label after the switch) is 0.72-0.73:
  the row tail is still duplicated per case and the function reallocated; --regs 90 s on the goto form:
  no match. UpdateLamps 0x10002240: `int&` bound plain locals for j/cur/hit/i/cx,cy, `TblApi* api` copy,
  `ScrRect* rs = rects`: 0.992 / 0.974.
- Wave 25 notes (draw, all negative, no src change; scratchpad/w25_draw/: sw.py = parallel scorer, lp.py =
  same but prints OUR instructions between two regexes (or `GREP re`) per variant, to watch one block move):
  - UpdateLamps 0x10002240 (0.992): the residue is the latch of the outer j loop. Orig IV updates: want (edi),
    j+100 counter (ebx), rects (memory IV via ecx: `mov ecx,[r]; add edi,4; inc ebx; add ecx,0x10; mov [r],ecx`);
    ours want, rects, counter with the rects temp in esi. Probes (lp.py ul_b..ul_f): the order is decided by WHERE
    the hit call's `j + 100` is computed. Any `j + 100` value computed before the ball loop and reused by the
    hit-arm f120 (an `id` local at loop top or just before `bool hit`, any of the 31 subsets of calls through
    `id`) gives counter, rects, want (temp edx, 0.988); computed at the hit call (HEAD, or `id` declared after the
    ball loop) gives want, rects, counter. rects stays in the middle in every variant; want flips end with the
    counter. Without effect on the latch: refs/pointer bindings of tick/flag/lamp/want/rects/j at every position,
    want binding moved after the hit block or before the tick block, i loop as do/while, int hit (0.927),
    function-scope b/cx/cy/hit (with and without dead inits), `100 + j`. Default permuter 240 s (22.8k variants)
    nothing. The original's want, counter, rects order is not reached by moving j+100; the C1 temp register
    seems to follow the order (ecx only when rects is updated last).
  - AddMessage 0x41d6c0 (equiv 0.996; two-copy goto form 0.972 as base): `if (inserted)` spellings (`!= false`,
    `!!`, ternary, bool copy, `goto append` / `else goto`), `it = 0` after delete, delete without the test:
    byte-identical; `== 1` 0.954; delete moved into the inserted arm 0.858. Diagnostic probes on HEAD: with the
    delete removed the shared copy's vtable temp becomes edx (as orig), with the iterator loop removed it stays
    eax, so the temp register depends on the 0x400 arm's code before it, not on the Append spelling. Default
    permuter: exhausted (2295 variants), nothing.
  - DrawBitmap 0x4191e0 (0.948): `int v0 = ..; int& v = v0;` for every subset of w/h/clipB/clipR/row/col (63):
    all 0.948. Cause unchanged: ours schedules case 3's `mov ebx,[h]` above the col store (and the same in case 2),
    so the two `row = clipB + h - 1` tails never become identical; the original keeps the row code as its own
    block (no hoist in case 3), i.e. merged before scheduling.
  - MysteryAward 0x10003620 (0.983): per-arm full copies of the balls code with n from a late-folded struct/array
    field (`{K, 0}` 2-int struct, `n = nb.c + nb.d`, `int nb[2]`, `K + nb.z * nb.c`, 3-field `a*b+c`): all 0.922,
    same as the plain constant copies: the loop guard is still constant-folded before cross-jumping. The balls block
    also has a scratch rotation (orig ecx/edx/eax for the three global loads, ours eax/ecx/edx).
  - Car::Advance 0x10001770 (0.984): the only residue is `pop ebp; pop ebx` issued right after `pop esi` in ours,
    held back 4 insns in the original (all esp offsets in between differ by 8 because of it): A1-like, skip.

- Wave 25 notes (toolbox2_ui, INLINE BUDGET, MATCH; scratchpad/w25_tb2ui/in*.py via sw.py): a nested inline
  (callee of an inlined callee) is dropped to an out-of-line call when the caller has enough OTHER inline
  calls AFTER the outer call in source order. TBIStringListBox::Init 0x452460 (0.415 -> match): the
  original inlines `m_items.Clear()` but calls TBArray<TBListString>::Decrement (0x453e60), while Reset and
  the dtor (same TU, no other inline calls) inline both. Ours inlined Decrement until Init had >= 6 trivial
  inline calls after the Clear (5: still inlined; 6, 7, ... 30: out of line). The same calls placed BEFORE
  the Clear (8, 15, 30) change nothing; a second Clear with 5 setters gets its Decrement out of line while
  the first keeps it; plain stores (any number, 1-8 extra) and moving statements into ONE static-inline
  helper change nothing; Init's position in the TU does not matter. The match: `SetDestroy(&m_items,
  DestroyItem)` + five `SetListColor(&m_colorN, fg)` static-inline setters, then `m_style |= 0x10;` last
  (store order; the other 5 orders 0.939-0.974). So when the original calls a template member out of line
  that it inlines elsewhere in the same TU, the caller had more inline calls (accessors/setters) after the
  outer call: write the trailing plain stores as inline setter calls (stand-ins), count >= 6 here.
- Wave 25 notes (toolbox2_ui, reference-bound index/pointer, TBEditNotify 0x44f780 0.904 -> 0.973): the two
  palette copies of the CTLCOLOR arm need DIFFERENT wave-24 bindings: `unsigned f0 = field; unsigned& f = f0;
  c = pal->rgb[f];` in the bg read and `TBIColor* q0 = &pal->rgb[field]; TBIColor*& q = q0; c = *q;` in the
  fg read (registers then identical; same spelling in both 0.932; index ref only in the bg read 0.969).
  Left: the original's dead `lea edx,[eax+ecx*4+0x400]` after the folded bg load (a pointer the peephole
  folded into the load but could not delete, edx being partially rewritten by `mov dl,..` next). Not from:
  ref/plain pointer + ref index combos, inline PalPtr/PalRef/PalVal/PalGet helpers, a `q = &pal->rgb[f]` /
  `q = &c` phi with `c = *q` at the join (0.73-0.86).
- Wave 25 notes (toolbox2_ui, negative): DrawItem 0x4535b0 (0.976): an inline PickColor(this, state) returning
  TBIListColor by value / by const ref / via a local, `.bg`/`.fg` read twice: 0.886-0.976, the case loads stay
  fg-then-bg. DrawString 0x456280 (0.906): reference-bound ch/ul/b pointers with and without the t copy (16):
  0.816-0.906.
- Wave 26 notes (toolbox2_ui, CSE of a test load into switch cases, DrawItem 0x4535b0 0.976 -> 0.981;
  scratchpad/w26_tb2ui/di*.py via sw.py): the original's case blocks load bg BEFORE fg, i.e. per-field reads
  `bg = m_colorN.bg; fg = m_colorN.fg;` (a struct copy always lowers in field order: TBIListColor / POD /
  array / __int64 / memcpy / ctor / dead `col.bg` inits first: all byte-identical, fg first). Per-field reads
  are CSE'd with the earlier `m_colorN.fg == -1` tests (so -1 loses ebx, 0.956-0.958), and EVERY plain way to
  name the same member was folded into that CSE: pointer/reference locals for the tests, a `self = this`
  copy, `(&m_color0)[n]`, `*(TBIColor*)((char*)&m_color0 + k)`, casts to unsigned/long, an inline
  PickColors(.., int& / int*) helper. Only `fg = *(const volatile int*)&m_colorN.fg` (bg plain, bg first)
  keeps the tests as memory compares and gives the original's case blocks exactly (volatile on bg instead:
  0.958). Kept as a `// DECOMP:` stand-in. So the original had a per-field read that MSVC did not CSE with a
  dominating load of the same member; which plain C++ does that is open (not a may-alias store: none
  between). Left there: `lea ebp,[ecx+edx]` (w + x) in the first inlined TBIClipRect; a local ClipCol copy
  with the x-arm as `r.m_w += r.m_x - x; r.m_x = x;` / `r.m_w = r.m_x - x + r.m_w` and 3 test spellings
  (0.981), x stored first via an `ox` temp (0.923, frame -4), a `d` temp (0.945). --regs 60 s (1701): nothing.
- Wave 26 notes (toolbox2_ui, TBEditNotify 0x44f780 dead lea, negative but narrowed): a ref-bound POINTER
  in the bg read WITHOUT a ref-bound index (`TBIColor* q0 = &pal->rgb[field]; TBIColor*& q = q0; c = *q;`,
  also plain/const/`pal->rgb + field`/`q += field`/dword copy forms) does produce the original's dead lea
  (`mov edi,[eax+ecx*4+0x400]` + a dead `lea`), but into eax (q takes the dying pal register) where the
  original has edx, and the else arm's mask temp moves ecx -> edx (0.908). With a ref-bound index f in any
  combination the lea is folded away entirely (0.973). So in the original pal or the index was still live
  after q's lea (q could not take eax/ecx); no source form found that keeps them live. --regs 60 s on the
  0.908 ptr base (2451): nothing.
- Wave 26 notes (toolbox2_ui, DrawString 0x456280, negative): the main-body scratch rotation is independent
  of the wave-24 `t` stand-in (same residue without it). The orig loads len (ecx) before `c = s[1]` (al) at
  the loop bottom; all 3 legal orders of c / s++ / len-- and len-- moved before / into the b block: 0.894-0.906.
  --regs 60 s (4595): nothing.

- Wave 28 notes (physics, C1 web ORDER for spill reloads and frame homes; scratchpad/w28_physics/gc*.py via ds.py /
  ds2.py = sw.py variant runner that also prints the differing-insn count d and selected slot/register pairs):
  - Reloads of several spilled variables at one block start are emitted in the order of the variables' FIRST
    reference in the function, not by declaration or priority. GridCheck 0x407740's loop head reloads p ([d.x
    arg slot]) before verts in the original, ours verts first: `unsigned short* p = 0;` at the top of the
    function (dead store, no code; the later `p = poly` is the real def) puts p's web first -> original order
    (d 7 -> 5, 0.954 -> 0.956). Declaring p at function scope without the init: no change. `(void)p;` does the
    same but reads an uninitialised value (permute.py --regs found that form).
  - Frame order of two scalar-replaced Vec3 locals whose z fields need memory homes (prev, cur in the edge loop;
    each gets a whole 12-byte home, only z used) follows a memory-reference weight: one extra `fld prev.z`
    anywhere in the loop or before it flips prev to the lower home (orig layout), extra prev.y / cur.y refs
    (CSE'd loads) or extra cur.z refs do not. With 1 fld each the tie goes to cur in ours, to prev in the
    original. NOT the tie-breaker: test order (`cur.z != 0 || prev.z != 0`), declaration order/scope (top, loop,
    before first), dead `= {0,0,0}` / `= kZeroVec2` / `.z = 0` inits at the top (the p trick), prev/cur
    field-wise copies (0.70-0.78), `prev = cur` before the exit test (0.74), a static inline edge helper (0.92).
    Last 5 differing insns of GridCheck are this swap; whoever finds the tie-breaker gets a match.
  - PBCollision::Resolve 0x403320: final exit `pop edi; mov al,1` (orig `mov al,1; pop edi`, like both builds'
    kick-arm copy). By E1 the original's final block looks like an epilogue COPY, i.e. its kept exit block was
    elsewhere (same family as E3 SetTableMusic and FollowWire below). `ok` var, split kick ifs, early `||` /
    split returns, `goto done`: byte-identical (d=10 each).
  - FollowWire 0x407fc0: the original is also a mid-function-exit shape: the len>left arm's onEnd call falls
    into the REAL exit (0x408243) and the post-loop onEnd call has a copy, its null-test `je` jumping BACK to
    0x408243. By E2 (exit after all preds in RPO) that edge cannot exist at layout time: same unsolved
    mechanism as E3. Not reached by for(;;)+returning end arm (0.694), explicit trailing `return;`, inverted
    `if (!onEnd) return;` in either arm (0.910 =). Its register residue (p1.y in ebx, &b->m_pos rebuilt per
    block in orig) is unchanged from waves 21-25.

## B: strength-reduction base and block layout (wave 20, agent B)

Repros: scratchpad/w20_layout/ (cc.sh = 8447 cl + objdump of one scratch file; sr.h, p_*.cpp,
pats/ and pats2/ = 230 generated loops with results in res.txt; rule.py / rule3.py = the model below,
fit.py / fit2.py = the search that found it).

### B1. Which array a strength-reduced loop pointer is based on (8447, /O2)
Setting: `for (i...)` over several same-stride arrays (`g.a[i]`, `g.b[i]`, fields of one global, or
fields of a record array). MSVC makes ONE pointer IV and addresses the others as `[iv +/- k]`.
Which array the IV points at is decided by this fold (fits 230/230 generated loops, plus every
hand-made case below):

    candidates = the arrays, ordered by the position of their LAST reference in the loop body
    base = candidates[0]; total = refs(candidates[0])
    for c in candidates[1:]:
        if refs(c) >= total: base = c      # >=, ties go to the later one
        total += refs(c)

i.e. the base is the last-referenced-later array whose own reference count reaches the combined
count of every array whose last reference comes before it. "Source position" is plain source/IR
order: then-arm before else-arm, switch cases in source order, all cases before the code after the
switch; branch nesting does NOT weight the counts (w1-w4, d1-d5).
What counts as a reference:
- every load and every store left in the code: `x++` / `x += 1` = 2 (load + store);
- a load that is CSE'd away does not count (`h(a[i] + a[i])` = 1, k1/k2);
- a store killed by a later store to the same element in the same block (no call between) does not
  count (pats2: 72/80 -> 80/80 with that one change); stores in different blocks all count, even when
  dead (MSVC 6 has no cross-block DSE);
- a load reached by a store of the same element still counts (no store->load forwarding);
- derefs through a pointer/reference local (`int* p = &a[i]; *p`) count for that array exactly like
  direct indexing (k3-k5; `int& t = g_ts.v18428[i]` gives identical code to direct indexing);
- the order is AFTER single-use-local forwarding: `int x = a[i];` used once with no call between
  definition and use is folded into its use, so its reference moves there (u1-u6: `x=a; y=b; h(x);
  h(y)` -> base a, but `x=a; y=b; h(y); h(x)` -> base b). Arguments are evaluated right to left
  (`h2(a[i], b[i])` refs b then a). `i` itself, `i*10` and other strides are separate families.
Examples (each loop body is `h(g.X[i]);` per letter): ab->b, ba->a, abc->b, abcd->b, aab->a,
abab->b, abba->a, abcdd->b (d has 2 refs but 2 < 1+1+1), abcab->a, abccb->c.
Practical use: to move the base to array X, make X's last reference come later than the arrays
whose counts you can keep small, or remove references (merged 64-bit copies, a value cached in a
local) from the arrays that are last-referenced earlier. Previous partial fits ("most refs",
"second distinct field", "third distinct field") are special cases of this fold.

Applied to Fn1000c8f0 0x1000c8f0 loop 2 (no change made): refs in our source = v18428 9, v18438 6,
v18408 6, v18418 4, v18448 1; last-reference order v18428 (case 2..6), v18418 (post-switch store),
v18438 (post-switch reload), v18448, v18408 (final `!= 17`). The fold gives v18428 (ours). The
original's base v18438 needs, in that order, v18428 <= 2 counted refs, or v18428's last reference
AFTER the post-switch v18418/v18438 references. The final code of both builds has the same 9
v18428 accesses, so the original's loop body must have had a different reference order at SR time
(e.g. code placed after the switch in source that the original merges/moves later). Everything that
keeps that order (reference locals, constant else-arm stores, renamed counters, the wave 16-19
list) cannot move the base: don't spend more time on spellings that leave v18428 first in
last-reference order with 9 refs.
- Wave 21 notes (tables): B1 is NOT predictive for Fn1000c8f0 loop 2 once the post-switch block is
  repeated in the arms. Probe (C1 merged-tail idea): the post-switch tail (3 stores, the SetDigit
  test+call, the `!= 17` test) written at the end of every case arm plus a `default:` arm. MSVC
  did not cross-jump them (7 SetDigit calls left; 0.929 -> 0.586) and the final code has
  v18428 9, v18438 15, v18418 9, v18408 15, v18448 5 accesses with last-ref order
  v18428 (case 2..6), v18418, v18438, v18448, v18408 (case 17's tail). The fold predicts v18418
  (9 >= 9); the compiled base stayed v18428. So with several call-containing blocks after the
  last v18428 use, the base is not this fold of whole-body counts (maybe counted per block / up to
  the first call). Repro: scratchpad/w21_tables/c8f0_def.cpp (function text only).
- Wave 21 notes (io_core): B1 confirmed on a 2-field record loop. TBSoundDeviceDirectStream::Play
  0x44c950 voice search (`if (ch[i].sample < 0) {..break;} pr = ch[i].priority; if (pr <= minp)..`):
  sample 1 ref, priority 1 ref, priority last -> base priority (ours, `[eax-4]` for sample). Moving
  `pr = g_tbChannels[i].priority;` above the sample test (a side-effect-free load, behaviour
  identical) makes sample last-referenced and the base flips to sample as in the original
  (`cmp word [eax],0; mov esi,[eax+4]`), 0.954 -> 0.955. Adding a redundant `&& sample >= 0`
  after the priority test does the same (CSE removes the test, but the ref still counts at SR
  time). The remaining residue there is C1: orig i=ecx > minp=edx > pr=esi, ours pr=ecx > minp > i=esi.
  Folding `idx` into `i` (one variable, cache loop on its own `j`) does lift i to ecx, but adds
  spills (0.942); per-loop counters, statement order in the steal arm, no `pr` local: no change.
  The same loop in TBSoundDeviceDirect::Play 0x44b0b0 needs this plus a separate bestIdx register
  (orig ebp, initialised from the dead read of its home slot = the flags arg slot); with both, our
  build spills `this` and grows the frame by 4 (0.919 -> 0.807). Open.

- Wave 22 notes (tables, B1 + reference locals, MATCH): Fn1000c8f0 0x1000c8f0 (0.929 -> match). The
  missing ingredient was REFERENCE LOCALS bound at the top of the loop body: `int& state = g_ts.v18408[i];
  int& frame = g_ts.v18438[i];` (then `int fr = frame; int st = state; ...` and every later v18408/v18438
  access through them). That alone moved the IV base from v18428 to v18438 (0.929 -> 0.988; 85-variant
  sweep of 1-3 refs over the 5 arrays in scratchpad/w22_tables/t7.py: only {408, then 438} with 438
  bound LAST works, in any superset; 438 bound before 408 gives 0.944). So the binding statement is a
  reference event at SR time that the B1 fold does not model (B1 said derefs through a ref count "like
  direct indexing"; the binding position evidently counts too). Residue then was C1: case 17's -1 web
  landed in dg's register; writing it `v18418[i] = -1; dg = -1; fr = -1; frame = fr;` (constant stores
  first, then dg, then fr) put -1 in fr's edi and let the case-7..11 arm cross-jump into case 17's
  `mov [esi],edi` as in the original -> match. (Order variants: 6 tried, only this one; t10.py.)
- Wave 22 notes (tables, reference locals pin loads, 2 MATCHES): a reference/pointer local bound EARLY,
  whose address folds into its single later use, still leaves its index load where it was bound.
  Fn10007cd0 0x10007cd0: idx param loaded into esi in the entry block (before the TestFlag branch) in
  the original, lazily in ours; `const int& flag = g_thr4Flag[idx];` as the first statement (before
  `if (TestFlag(9))`), used once at the end, -> match (binding a ref to g_thr4Score gives equiv 0.995,
  g_thr4Id/Snd worse). Fn1000cbe0 0x1000cbe0: the original keeps `lea ebp,&v18438[car]` from the top
  (a pointer local used once, at the end); alone, ours folds it into `mov [esi*4+X],0`. Adding a SECOND
  reference local `int& state = g_ts.v18408[car];` before it (used for the range test, the switch and
  the final store) keeps `frame` in ebp -> match, and replaces the old `&& frame` stand-in. Unused
  reads, `int* const`, `v18438 + car`, `int&` frame alone, def at function top: all still fold.
  Rule of thumb: when the original keeps an address in a callee-saved register or loads an index early
  for no visible reason, bind reference locals to the arrays at the point where the load happens.

- Wave 32 notes (draw, MATCH: UpdateLamps 0x10002240 0.992 -> 1.000; scratchpad/w32_draw/rv.py = variant scorer
  `SHOW=regex CTX=n rv.py src/x.cpp MODULE 0xADDR vars.py`, prints our n instructions before the regex): the 3-IV latch
  order (orig want ptr, j+100 counter, rects ptr) is the wave-15 "derived counter" rule applied to EVERY member of one
  pointer family: lamp/want/tick (the edi family, `[edi-8]/[edi]/[edi+8]`) all indexed `[id - 100]` through
  `int id = j + 100;` at the loop top, the five f120 calls passing `id`, rects/flag left on j. Any family member
  still on j puts want after the counter (want-only/lamp-only/tick-only subsets, u2.py/u4.py). Writing tick as
  `g_st.tick[id - 100]` directly made a second 4*id IV (the wave-15 0.84 shape); binding it ONCE at the loop top
  (`int& t = g_st.tick[id - 100];`, also `int* t`) folds it back into the edi family. The binding must be at the top
  (bound just before the tick block: 0.940). The latch temp then becomes the cursor's ecx by itself: the esi "web"
  was a consequence of the IV order, not a separate C1 effect. Lever: when a latch's IV order is wrong and a kept
  counter `j + K` exists, move a whole family (all arrays sharing one IV) to `[id - K]`, and bind any member that
  then grows its own IV through a reference at the loop top.
- Wave 32 notes (draw, negative): MysteryAward 0x10003620: per-arm full copies with n read from a
  `static const int kMysteryBalls[4]` table are NOT folded (memory loads, guard kept) but each arm keeps its own
  loop and only the v48 tail merges (0.951 vs 0.922 for constant copies, HEAD 0.983). The RPO argument stands:
  a8..a10 can only sit after balls if they had no edge to balls at layout time.

### B2. Block layout of if/else / goto / return (8447, /O2)
- Layout is canonical: `if (!on) {A} else {B}`, `if (on) goto L; A; return; L: B`, `if (!on) {A;
  return;} B`, early returns, explicit `return;` at arm ends, `for(;;){...break;}`, `do{}while(0)`,
  int vs bool parameter, `on == false`, a static inline helper per arm: all give byte-identical code
  (scratchpad/w20_layout/v*.cpp, w*.cpp, y*.cpp). The first test's sense decides arm order: the arm
  that runs when the test is false-ish in `if (!x)` form falls through.
- The function's exit block (`ret`) is always laid out LAST; every earlier arm that ends gets a
  duplicated `ret`, and its 4-byte arg cleanup stays `add esp,4`. Only the arm that falls into the
  real exit gets `pop ecx` for the cleanup (peephole sees the epilogue next).
- An exit `ret` in the MIDDLE of a function (jumps from later code going BACK to it) happens when the
  textually last arm ends in a tail call (`call X; ret` -> `jmp X`): the final exit disappears and all
  jumps to it are retargeted to the earlier arm's duplicated `ret` (PBNudgeUp 0x42ace0, repro
  n0.cpp vs n1.cpp: adding one store after the tail call puts the exit back at the end).
  Every Pinball function <0x200 bytes with this shape (found with midret.py): 0x427fd0, 0x429320,
  0x42ace0, 0x42ad60, 0x42ade0; all but SetTableMusic are matched and all of those end in a tail call.
- PBInit_SetTableMusic 0x427fd0 has the mid-function exit (off-arm falls into it with `pop ecx`, the
  on-arm comes after with its own `ret`) but its last arm ends in a plain store, not a tail call. No
  source shape tried reproduces it (all of the above); by the rule above the original must have had
  something after the on-arm's store that left no code (a tail call that was later removed?), or
  was built differently. Open.

- Wave 22 notes (menus, B2): the EH epilogue (`pop x3; mov fs:[0],ecx; add esp,N; ret`, ~24 bytes) is
  tail-duplicated into every switch case that ends in a jump when the switch is the LAST statement, and
  NOT duplicated as soon as ANY real statement follows the switch (diagnostic `g_overlayBuf = 0;` after
  PrefsAdvScreen 0x411390's switch removes both copies and leaves only that store as residue). Statements
  that leave no code do not block it: `return;`, `default: break;`, case reordering, `g_x;`, a dead local
  store (`oldProc = 0`, `saved.d[0] = 0`), `(void)saved`, `{ TBRect q; }`, `{ TBInterface* n = 0; delete
  n; }` after the switch. So the duplication decision is taken after dead-code removal; the original's
  exit block must have held something that was removed later (or nothing, with a different heuristic).
  For PrefsAdvScreen: r at function scope (HEAD closes its scope early) + `{ TBInterface* n = 0; delete
  n; }` before `delete g_advIfc` gives the original's EH numbering, no ebp=-1 constant (C2: the extra
  end-of-scope state store was what pushed -1 into ebp) and leaves ONLY the two duplicated epilogues
  (0.845, below HEAD's 0.856 because of the size shift; repro scratchpad/menus22/pa4.cpp). Whoever finds
  the exit-block statement gets a match there.

- Wave 23 notes (tables, B2, MysteryAward 0x10003620, negative but sharpens the rule): block layout is
  a function of the CFG and the switch's case order only. Byte-identical code for: every textual order of
  the a7..a10/balls label blocks (forward gotos, balls at the end after `show`, a7 falling in last,
  a8 before a7), `for`/`do`/`while`/goto-loop forms of the ball loop, the loop removed (so loops get no
  special placement), an empty `b2: goto balls;` relay block, and balls/stubs moved inside the
  `for(;;)` body after the switch. Order of the CASE labels moves blocks (10987 order gives
  n4 n3 n2 a7 balls). The fit is RPO: a join is placed after its last pred. For the original's
  `a7, balls, a8, a9, a10` the a8..a10 -> balls edges must not exist at layout time, i.e. they were made
  later by cross-jumping (tail merge of identical copies). But full per-arm copies (or an inline
  `GiveBalls(n)` helper) are constant-specialised (`mov esi,2; L: call; dec esi; jne`, no `test`) and
  only their `push...; call [v48]` tails merge (0.922). So the original's stub arms needed a copy that is
  NOT constant-folded; not found. The scratch-register rotation in the balls block (orig ecx|edx,eax,
  ours eax|ecx,edx) is unchanged by every textual reorder too. Scratch: scratchpad/w23_tables/ma*.py.

- Wave 24 notes (menus, B2 + C1, MATCH): GenericButtonClick 0x40a630. A cross-jumped `cmp edx,edi; jne
  body` block shared by `if (a || (b && g))`'s two operand tests (g loaded into a's register first) does
  not come from any spelling of the `||`: MSVC copy-propagates `a = g; if (a)` into `cmp [g],edi`.
  It came from assigning `a = g` in the LAST arm of the if/else chain just before the test (`else if
  (b) a = g;`), so the test is a join of several chain exits and the value has to be in a's register;
  the branch sense / arm order then follows `if (!a) {else} else {body}` (B2). See BRIEF wave 24 for
  the parameter-reuse half (a was the fastcall `flags` param, which fixed every other register).

- Wave 24 notes (big, B2 + C1, TBBuffer::DrawSpans 0x447180 0.566 -> 0.779; scratchpad/w24_big/sw.py,
  t5/t7/t8/sweep.py): two copies of the same statement with DIFFERENT registers in the original
  (`lea edx,[edi+ebp]; lea ebp,[edx+edi*2]` and `lea eax,..` for `p += len*3`) were two source statements;
  one shared statement gets cross-jumped into one block and shifts the whole loop's allocation. Writing
  the advance in the drawn arm + `continue` and again at the loop end: 0.669 -> 0.740. In the mask loop
  the original lays the drawn block out AFTER the function epilogue; that came from the inverted skip test
  `if (x0 + x < 0 && (a = -x) > b) { p += len; continue; } draw...; p += len; continue;` (the `||` form
  with the drawn arm first, `else`-copies, goto to a label after `return` or inside the loop: all laid
  out inline). That layout costs one spill slot (frame 0x38) until x0's priority drops: spelling the
  a-test as `sp.s.x0 + x < 0` (the struct field instead of the x0 local, same value) spills x0 as in the
  original and the frame is back to 0x34 (sweep of x0/sp.x0 in each of the 4 uses: only this one).
  Also: `unsigned char* src = p;` before the right-edge clamp (not inside the drawn arm), as in the other
  clipped loops: 0.566 -> 0.669 (p back in a callee-saved register). Open: p/d swapped edi<->ebp and
  loop A's x0 kept in ecx where the original spills it (all 16 x0/sp.x0 combinations in loop A identical).
- Wave 24 notes (big, B2, negative): TBIListBox::Update 0x4541f0 (0.672). Ours lays out the whole
  `else if (g_tbCaptureItem == this)` subtree (test, drag arm, release arm) AFTER the rest of the
  function; the original keeps it in source order before the SetCursor tail. Dropping the release arm's
  `col = -1` (behaviour change, diagnostic only) gives the original layout exactly (0.767), but the
  original's release arm does jump past the `col != -1` test, so col IS known -1 there. Byte-identical to
  HEAD: separate / reordered / chained `col = -1`, `col = focus/hot/~0/|= -1/= g_tbListDragColumn`,
  inverted drag/release test, explicit `goto checkcap` into the tail's second test, col declared at
  function scope or first. So the threading of the release arm happens before layout in ours and (it
  seems) after it in the original; no source form found.

- Wave 25 notes (big, B2, IR jump threading moves whole subtrees; scratchpad/w25_big/lay.py prints the
  compiled position of marker blocks): TBIListBox::Update 0x4541f0 (0.672 -> 0.838). The release arm's
  `col = -1` lets the IR thread its edge past the `col != -1` test of the following `if (col != -1 ||
  g_tbCaptureItem == this)`; after that the join is laid out straight after the drag-START arm (it falls
  into it) and the whole `else if (g_tbCaptureItem == this)` subtree is deferred to the first block after
  it that ends in an unconditional jump (later moved by unrelated if/else swaps). Any form with no
  constant-known edge into the join gives the source-order layout: dropping `col = -1` (unfaithful),
  duplicating the SetCursor tail per test, or writing the test capture-first (`g_tbCaptureItem == this ||
  col != -1`, same behaviour; col is then stored in the release arm, so it is a stand-in, 0.801). The
  original has the threaded jump AND source-order layout, i.e. it threaded after layout; not reproduced.
  With the layout fixed, ordinary B2/C1 levers work again: `if (m_style & 1) {switch} else Select(..)`
  (0.823), if/else instead of `?:` for the flag bit, the five state copies in order current, focus, hot,
  top, drawnOnce (0.836). Left: 0 in ebx from entry (orig `cmp eax,ebx`/`push ebx` before col takes ebx).
- Wave 25 notes (big, C1 merged tail + slot sharing by size, TBBuffer::DrawSpans 0x447180 0.779 -> 0.865):
  (1) the C1 merged-tail rule applied to the 16-bit clipped loop: `p += len * 2; continue;` written in the
  drawn arm as well as at the loop end. The compiler merges the copies back (one `lea ebp,[ebp+edi*2]`,
  same as the original) but len's extra reference lifts it to edi and moves p to ebp and d to edi as in
  the original (0.779 -> 0.812). (2) dropping the `int x0 = sp.t.x0;` local in that loop (all reads via
  the struct) spills it as in the original (0.860; any 1 of the 4 uses through the struct is enough);
  in the 24-bit loop the opposite: `x0 + x >= 0` through the local makes the original's CSE of x0 + x
  (0.863). (3) two span structs of DIFFERENT sizes (`struct { TBSpan t; short pad[2]; }` and
  `struct { TBSpan s; }`) give the original's 0x34 frame: same-size copies (two TBSpans, any 8-byte
  pair) pack into one slot (0x30), one 16-byte struct costs a slot (0x38) (d 462 -> 340). Open: orig
  has t at +0x24, s at +0x2c and the mask loop's len in t's slot; ours t/s share +0x28.

- Wave 26 notes (big, STACK-SLOT PACKING, TBBuffer::DrawSpans 0x447180, d 340 -> 272, score 0.865 =):
  8447 packs disjoint locals into shared frame slots and which locals end up together depends on how
  many VARIABLES the source has, not on their size or declaration order. The original's slots (clipped
  16/24-bit loops' span at +0x24 sharing with the mask loop's len, every other span at +0x2c) come from
  one loop-local `TBSpan s = *(TBSpan*)p;` per loop (8 variables). With one function-scope span shared by
  the fast path and the type-2 clipped loops, the type-3 clipped span packs with it (+0x28) and len gets
  its own slot; per-block variables, function-scope pairs/triples in any declaration order, and padded
  structs that round to 8 bytes all give one of two wrong groupings (scratchpad/w26_big/s9.py sweeps
  fast/clip2/clip3 x {function scope, shared, per loop}: only "fast path per loop" gives the original's
  grouping). A 12-byte padded struct gets the right grouping but a 0x38 frame. So when the original keeps
  two same-size copies apart, try splitting the variable per loop/block before padding it.
  Dead ends (no d change): per-loop loop counters, function-scope pc / p, `d->offB + (char*)d` operand
  order (canonicalised), `y + s.y` for yy. Left: second-list setup `pc` computed into a scratch register
  (orig reuses d's edi: `add edi,edx`), 24-bit loop orig spills x0 (x's arg slot +0x4c) and CSEs x0 + x into
  a stack temp while ours keeps x0 in edx and recomputes x0 + x (re-sweep of the 5 x0 / s.x0 sites: best
  official score 0.868 at d 284, `len = s.x1 - s.x0 + 1` + `a != x0`; not taken).
- Wave 26 notes (big, B2, TBIListBox::Update 0x4541f0, negative, 0.838 =): the original's release arm
  jumps to the `g_tbCaptureItem == this` test (past `col != -1`) with source-order layout. A per-arm copy
  of the cursor test in the release arm + `goto` past the tail (to get the jump by cross-jumping instead
  of threading) is merged early and still defers the capture subtree (col-first 0.621 -> 0.584). Also
  noted: the capture-first stand-in makes ours hoist `g_tbMouseButtons` into dl for the start and release
  tests (orig tests memory both times; the col-first head does too), and `next.width +=` forms of the
  column shrink (0.836) do not give the original's `lea ebp,[eax+1]` index coalesced with &next.
- Wave 28 notes (big, B2 + E2 + F2 cross-jump, TBIListBox::Update 0x4541f0 0.838 -> 0.851, col-first restored):
  the "threaded after layout" puzzle of waves 24-26 is a DUPLICATED release arm merged after layout. The
  original's order `test flags,2; jne REL; test [buttons],1; jne DRAG; REL: ...; jmp; DRAG:` is not reachable
  from one `if ((flags & 2) || !(buttons & 1)) {REL} else {DRAG}` arm (ours: DRAG falls through, REL after it,
  and with `col = -1` threaded the whole capture subtree is deferred). Written as
  `if (!(flags & 2)) { if (!(buttons & 1)) {REL} else {DRAG} } else {REL}` (both REL copies identical,
  `col = -1` kept: faithful) the E2 DFS visits the inner REL as the button test's fall-through, the outer copy
  is laid out later and cross-jumped into the first one (F2: first copy in layout survives), and the col-first
  `if (col != -1 || g_tbCaptureItem == this)` keeps source order with the threaded jump of the original.
  Polarity matters here (pp 0.847, pn 0.836, np 0.621, nn 0.851; `else if` chains with two copies 0.825-0.847;
  capture-first + any of these <= 0.840). So when the original has an arm reached by two conditional jumps
  laid out BETWEEN the tests and the other arm, try writing it twice as nested-if arms (scratchpad/w28_big/u3-u4.py).
  Left: zero constant in ebx from entry (col init spellings: col = hot/focus/-1, function scope, chains: all
  identical, constant-propagated), and the TBArray index copies: the original tests the loaded drag value
  and copies it into the index register (`test ecx,ecx; mov ebx,ecx`, `mov eax,[g]; lea ebp,[eax+1]`), ours
  loads straight into the index register; `+=`/paren/`<`/operand-swap forms of the column shrink: <= equal.
- Wave 28 notes (big, TBBuffer::DrawSpans 0x447180, negative, 0.865 =): the four second-list setups put
  `d + d->offB` into d's reload register in the original (`add edi,edx`; then n in edi); reusing d
  (`d = (TBSpanData*)((char*)d + d->offB); pc = (unsigned int*)d;`, each site alone or all, assignment inside
  the expression, operand swap) is byte-identical to HEAD. seq.py: fast-path loop 1's first temp is ecx in the
  original (cursor continues from the fast-path test's eax) but eax in ours; span-copy spellings (`TBSpan* sp`,
  separate assignment, `p = p + 6`, `n` instead of `n > 0`) do not move it (0.863-0.865).

- Wave 30 notes (big, C1 named locals + merged tails, TBBuffer::DrawSpans 0x447180 0.865 -> 0.965, d 272 -> 73;
  scratchpad/w30_big/s1-s10.py via sw.py, `BASE=` env picks the base text): the residue was register priority,
  not structure (block layout already matched). (1) The named `int yy = s.y + y;` row local outranked the
  CSE'd `s.x0 + x` (ours: yy spilled, x0 + x in ebp; orig: the reverse). Writing `s.y + y` at every use, no
  local, in the fill loop: 0.865 -> 0.885; in the 24-bit and mask loops too: 0.895 (16-bit loop: identical).
  (2) With yy gone, wave 25/26's "x0 local in the 24-bit loop" flips: dropping the x0 local there entirely
  (all reads `s.x0`) spills x0 and CSEs x0 + x as in the original, 0.941 (15 of 16 x0/s.x0 site mixes give it;
  only all-local is bad). So re-sweep earlier local/field choices after removing a named local.
  (3) C1 merged tail again: a THIRD `p += len * 3; continue;` at the end of the clipped loop's outer if (the
  path falls to the loop-end copy anyway) gives len edi / p ebp as in the original, 0.948 (16-bit loop +0.001).
  (4) Second-list setups: `d = (TBSpanData*)((char*)d + d->offB); p = (unsigned char*)d + 4; for (n =
  *(unsigned int*)d; ...)` (d advanced, no pc) puts the sum in d's register as the original (0.959); wave 28's
  `d = ...; pc = (unsigned int*)d;` was identical to HEAD only because pc stayed. Ours then folds offB into
  `add edi,[edi+0x20]` where the original loads it first (`mov ecx,[edi+0x20]; add edi,ecx`, a cursor temp);
  `*(volatile int*)&d->offB` splits it (0.964, stand-in; register still lowest-free, not the cursor's).
  Cast/operand-order spellings of the sum (int, unsigned, unsigned char*, `&((char*)d)[off]`, `off + d`), a
  block-local `int off`, and `n = *pc++`: identical. Left: type-2 first-list `mov ecx,[off]; lea eax,[ecx+edi]`
  (ours `mov eax,[off]; add eax,edi`), fast loop 1's first cursor temp (orig ecx), one `ja`/`jbe` in the fast
  mask loop, mask-loop tail temps.
- Wave 30 notes (big, TBIListBox::Update 0x4541f0, negative, 0.851 =): the original's zero in ebx at entry is
  NOT blocked by col/-1 coalescing: with focus/hot/col initialised to other constants (diagnostic) ours still
  has no zero register in the head. focus/hot declared at the function top (0.855: moves their stores, wrong),
  chained / hot-first / hot = focus, col at function scope / first / `col = -1` per arm, ModifyItemState(.., false),
  `m_count > 0`: <= 0.851. permute.py --regs 60 s (2313 variants): nothing. So the head must have had zero uses
  that count (memory stores/compares, C2) that left no code, or something else entirely; open.
- Wave 32 notes (big, TBIListBox::Update 0x4541f0 0.851 -> 0.865; TBBuffer::DrawSpans 0x447180 0.965 =; scratchpad/w32_big/
  sw.py = w30 scorer, s1-s7.py spans, u1-u5.py listbox): (1) Update's two `TBSound_Play(GetColor(k), ..)` calls take a named
  `int snd = GetColor(k);` (orig calls GetColor before the pushes; BRIEF toolbox_b idiom, never applied here): +0.014.
  (2) One root cause now explains most of Update's residue: the original's head zero in ebx (pushed at entry) means
  ebp is pushed lazily ALONE and popped right after SetHot (`pop ebp` mid-tail, flags read at [esp+0x2c]); ours pushes
  ebx+ebp together and pops both at the end. It also forces the -1 into an ecx temp and `mov ebx,ecx` for col. Still
  open. (3) Column-shrink block: orig index temps are distinct from the loaded global (`mov eax,[g]; test eax,eax;
  mov ebx,eax`, `lea ebp,[eax+1]` with i coalesced into &next), ours loads straight into the index register. Byte-
  identical to HEAD: pointer / `int&` / `int c = g+1` forms of next, a two-level inline `LbCol(a,k){return a[k];}`
  wrapper at any subset of the 4 sites, `g + 0` / `(int)g` indexes; `next.width +=` forms 0.860 (orig's `sub; add`
  order but other registers). J1/L comma/`!(a && b)` forms of the col-first cursor test: identical; split if: 0.622.
  (4) DrawSpans mask loop: orig computes `src = p + (a - x0)` IN PLACE in p's dying eax (`sub eax,ebp; add eax,edx`, then
  `mov ecx,eax` at the call), ours in a new ecx (`mov ecx,edx; sub; add`): src is preferenced to the fastcall ecx in
  ours. Every spelling of the sum (p - x0 + a, &p[..], int casts, `src +=`, s.x0 for x0) is canonicalised; `src = src
  + ..`, a named dst, `(void*)src`: identical; ternary / if-else src / later `src = p`: 0.83-0.85. offA setups (orig
  `mov t,[d+0x1c]; lea pc,[t+d]`): volatile offA, `off + d`, block-local off: identical; p-first forms worse.
  permute.py --regs 60 s each: nothing for either.
- Wave 26 notes (io_core, B2 refinement, PBInit_SetTableMusic 0x427fd0, negative): the arm order IS the
  condition's polarity: `if (on) {ON} else {OFF}` (also `on != 0`, `!!on`, switch, `if (on) goto L`, on-first
  early return) lays out ON first and OFF last (OFF falls into the exit with `pop ecx`, 0.509); `if (!on)
  {OFF} else {ON}` (HEAD) lays out OFF first and ON last with the exit at the end (0.839). The orig is a
  third shape: OFF first falling into a mid-function exit, ON after it with its own ret. Side effect worth
  knowing: in the OFF-as-then-arm layout the `g_4893ec = false` store is `mov [m],cl` (cl = on, known 0
  there) and d moves to eax; with OFF as the ELSE arm it is `mov byte [m],0` with d in eax (orig: imm 0, d in
  ecx). So a stored constant equal to a just-tested register is substituted only in the fall-through arm.
  Not reached by: `!on && cur` / `on && !cur && g` else-if chains (threaded edge idea, 0.807-0.839), two ifs,
  nested `if (on)` blocks, `on != cur`, cur-first nesting (0.714), `(int)on == 0`.

## A: Vec3 copy vs x87 scheduling (wave 20, agent A)

Scratch: scratchpad/w20_vec3/ (cc.sh = raw compile+disasm with any toolchain/flags, scan*.py / gap.py =
binary-wide shape scanners, cam.cpp / pip.cpp = reduced SetPos / PointInPolygon with #if V variants).

### Rule A1 — the camera/DrawBall/DrawCircle residue is ONE shape, and our compiler never emits it
Shape (orig): `fld; fmul; fld; fmul; mov R,[esp+t]; f<op>p; mov [p],R` — the int load of a just-fstp'd
temp, then the pending arith-pop, then the dependent store of R (store held back one slot).
Ours: `... mov R,[esp+t]; mov [p],R; f<op>p` (dependent store issued at once).
Evidence (scan4.py over the whole retail Pinball.exe + 3 DLLs vs all our objs):
- retail: 14 occurrences, ALL the held-back form (0 immediate). They are exactly the 12 sites in
  SetPos/SetTarget/Zoom (m_right / m_up stores), DrawBall 0x402fc9, DrawCircle 0x42f2b2.
- ours (every obj in build/obj): the same 14 sites, ALL the immediate form; the held-back form occurs
  nowhere in ~2050 compiled functions, and no matched function contains either form.
- gap.py (int insns between `fld;fmul;fld;fmul` and the arith-pop): retail has gap 1 at 15 sites where ours
  has gap 2; everywhere else (matched code) both agree. The orig *does* fill 2 slots when the two ints are
  independent (DrawBall 0x402fe5, DrawCircle 0x42f2ce: `mov [edx+4],ecx; lea ecx,..; fsubp; push ecx`),
  so the difference is specifically "int consumer of a just-loaded register vs a ready arith-pop".
- Invariant under everything tried in a 6-line reduction (`*o = Cross(a, b)`, scratch x.cpp/y.cpp/q.cpp/
  al.cpp/ctx.cpp/dbl.cpp): Cross as free/member/const-ref/aggregate/float-locals/double-locals/ctor type/
  out-param/MakeVec3, destination pointer/global/this/ref/return slot/member-wise (member-wise turns into
  fstp, different code), extra named local, second use of the result, address-taken result, all 64
  factor orders of the 6 products (canonicalised: identical code), surrounding context (call before/after,
  EH object, loop, early return, fastcall/stdcall, big frame), unrelated TU contents before the function,
  environment size. Toolchains c2 8168/8447/8799/8966/9044 (5.0 gives other code), c1xx 8168 front end
  with c2 8447. Flags /G3 /G4 /G5 /GB /G6 /Gy /GF /Ge /Gr /Gd /GR /Za /Zp1/4/16 /Gs4096 /QIfdiv /Oi-
  /Ob0 /Op /Oa /Ow /Ox /Ob2 /Ogtyb1 /Zi /Z7 /Zd: none produce the held-back form (most give the same
  0.966 on the reduced SetPos; /Ge /Za /Ob0 worse).
Conclusion: not a source-spelling lever we can reach; treat as "suspected build difference" — do not
spend more time rewording the cross products in pb3d/pbmap for this residue. If someone gets a new
toolchain / c2 build, the 6-line `*o = Cross(a,b)` test (scratchpad/w20_vec3/y.cpp TA + cls.py) is a
2-second oracle: retail-style codegen prints DEL, ours prints NOW.

### Rule A2 — the PointInPolygon residue (store -> fld of the same slot) IS a normal, source-sensitive choice
Shape: after `mov [esp+t],R` (int copy of a Vec3 field into a by-value temp) the next field's int load
`mov R2,[B+8]` and `fld [esp+t]` are both ready. Orig PointInPolygon: load first (SEP); ours: fld first
(IMM). sf.py: both forms occur in retail AND in our matching functions in the same numbers
(Pinball.exe: retail IMM 44 / SEP 23, ours IMM 44 / SEP 23; per site, only PIP 0x403911 and one
SegmentsCross site (wip) differ), e.g. CollideBalls
0x40219f is IMM, 0x40229d SEP, both matched. So the scheduler does choose either; but none of these moved
it in PIP: named `n` before/after e, `PBBall* b`, Dot free/member, `Vec3 d = hit - prev` first, Cross
by const-ref (removes the copy: worse), CrossF/CrossV/CrossM spellings, `Vec3 c = Cross(..)`; and the
default-mode permuter exhausted its mutations (4865 variants, no gain). Lead left open: the choice
correlates with which field the first fmul needs (PIP needs n.y first, i.e. the field just stored;
CollideBalls' IMM cases need the field just stored as well), so try sources where n.y is not the first
consumer only if a behaviour-identical reordering exists (none found).
- Wave 22 notes (physics, A1/A2 family, negative): ClosestPoints 0x406c80 (0.984) has one residue of the A1
  kind: after `mov ecx,[esp+0x30]; fstp st(0); fld [esp+0x24]` the original issues `fmul [esp+8]` before
  the dependent store `mov [edx+8],ecx` (o1.z), ours stores at once (fld; store; fmul). The original holds
  the int store back, as in A1; --regs 60 s (1611 variants) nothing. Treat as A1 unless a new toolchain
  appears. PointInPolygon 0x403820 (A2): reading m_hitNormal through `Vec3*` / `const Vec3&` locals, free
  Dot, `Vec3 e; e = ..` give byte-identical code; `Cross(..).Dot(hit - prev)` 0.859, a `PBBall* ball`
  local for both reads 0.944, `hit` copied inside the loop 0.922. PBCollision::Resolve 0x403320: the
  `sub esp,0xc` vs `mov edx,[eax+4]` order between the ScaleTo calls and the final `pop edi; mov al,1` are
  unchanged by PB_DOT operand order (vel first, explicit terms), nesting the kick tests in one `if`,
  `goto done` to the final LimitSpeed, or dropping the kick arm's own exit; --regs 60 s (1651) nothing.

- Wave 24 notes (physics, late constant folding, MATCH; scratchpad/w24_physics/sc7.py, sc8.py): a dead
  computation that the original keeps (and even stores) can come from a product with a CONSTANT FIELD of a
  struct. SegmentsCross 0x406510 (0.826 -> match): the original computes the z of all four `*a - *c`
  differences and fstp's them into one slot (v.z's), the only such dead store pattern in all 5 binaries
  (scratchpad/w24_physics/deadst.py scans for `fstp [esp+X]` overwritten with no read). The side tests are
  dot products with the edge's 2D normal: `Vec3 n = { b->y - a->y, a->x - b->x, 0.0f }; Vec3 u = *a - *c;
  Vec3 v = *a - *d; float s1 = u.Dot(n);` (member Dot, free Dot, `n.Dot(u)`, per-field `n.z = 0.0f`, or a
  `float nz = 0.0f` local all match). The zero reaches `u.z * n.z` only after dead-code elimination has
  run, so the multiply disappears but the z difference it fed stays live. Every direct spelling
  (`u.x * dy + u.y * dx`, `+ u.z * 0.0f` written as a literal, dead locals using u.z, reference temps,
  by-value / const-ref / member side() helpers, ctor/copy-ctor/operator= temp types, array members)
  drops z: MSVC's DCE iterates, and literal `* 0.0f` folds before it. Statement order matters too: n
  (dy, dx) before u and v; n after u is 0.736-0.746. So when the original computes a value nobody uses,
  look for an operation with a constant operand that only becomes visible after copy propagation
  (a zero/one field of a struct, a local initialised to a constant).

### Rule A3 (tool hygiene)
cl.exe run with /Zi from the project root drops vc60.idb/vc60.pdb in the root; delete them after.

## Wave 25 notes (menus)
- B2 / EH, PrefsAdvScreen 0x411390 (facts for whoever continues): the original's funcinfo (0x46a0b0) has 5 states:
  0/1 = the two `new` cleanups (parent -1), 2 = r's ~TBRect (parent -1), 3 = parent 2 with a NULL action, 4 =
  parent 2, `this+0x14` member dtor inside the inlined ~TBInterface of `delete g_advIfc` (state stores 4/2
  around its call 0x4278a0). Its single epilogue is the PBQuit case's fall-through block (`call PBQuit; mov
  ecx,[esp+0x364]` before the pops); the 0x3e81/0x3e82 cases `jmp` to that mov. Ours duplicates the epilogue into
  those two cases (loading ecx after the pops, [esp+0x358]); our final copy is byte-identical to the original's.
  No dead/no-code statement after the switch changes this (BRIEF wave 25).
- C1, PBInet_NewAccountDialog 0x42a680: the original also reuses PASS's argument slot ([esp+0x38]) for the
  `delete ui` temp at the end (ours reuses passLen's slot, where ours spilled r). So in the original r never left
  ebp and the dead-param-slot reuse is just the consequence; ebp is pushed with ebx right after the age check
  because it is live to the end. Making r a reused parameter does not change anything (stack params).

## Wave 26 notes (menus; all negative, no src change; scratchpad/menus26/*.py via rv.py)
- C1 / memory form, PBWonScores::Exchange 0x430550 (HEAD 0.996, early `size = 4`): making size MEMORY-resident
  through a real escape gives the original's instruction stream exactly: `struct { int v; int reply; } rs;`
  with `rs.v = 4` at the late position (after `p += 4`), `rs.v += n * 0x42`, and `(unsigned short*)&rs.reply`
  passed to ContestCall. The late store, its order (`mov [size],4; mov [g],eax; mov [iv],edi`) and the outer IV
  in edi all match (0.985); the only residue is the slot: the struct goes to the TOP of the frame (0x24, above
  the spill homes), the original has size in the BOTTOM home (0x10, below `this`), i.e. a spill home, not an
  address-taken object. Field order, declaring the struct first / at replySize / late, `int rs[2]`: same 0.985.
  Non-escaping wrappers (`int size[1]`, one-field struct) are scalar-replaced (0.913). `volatile int size` DOES
  get the bottom slot (volatile scalars are homed like spills) but perturbs `in`/n registers (0.827; with `{ int
  s = size; size = s + n*0x42; }` for the load order, 0.933). So the original's size was a spilled register
  candidate with the late def; what made it lose edi to the IV is still unknown.
- C2 / escape, DetectBitDepth 0x412550: a zero-length intrinsic after `double speed = 0.0;` (`memset(&speed, 0,
  0)`, also `0 * sizeof`, through a `double* ps`) keeps the escape: the 0.0 is then stored as the original's two
  `mov [m],0` immediates and the `speed > 125` test on the !p path stays (fld from the slot), but the dead
  rep-stos setup (`xor ecx; push edi; xor eax; lea edi,[speed]`) is left: 0.833 < HEAD's memset 0.871. A no-op
  static inline taking `void*`, `if (&speed == 0)`, memcmp/memmove(.., 0), volatile double / __int64 stores:
  0.795-0.825. The original's escape must leave no code; not found.
- B2, PBPlunger_Update 0x42b300: forced-launch arm as `pressed = g_47c050` (non-constant), `unsigned char`/`int`/
  ref-bound pressed, `if (!g_47c050) {..} else {..}`, `switch (g_47c050)`, `goto join` from the forced arm, the
  else arm as `while (!pressed) { ..; break; }` or with `goto notp` into the release arm: 0.832-0.857 (layout
  unchanged; ours places the else arm's `cmp cl,bl` block far, orig inline before the join).
- C1, UpdateMainMarquee 0x40e2b0: inner loop / pixel test as static inline helpers (row/py become inlined
  params), while / do-while / guarded-goto outer loop, row declared after BuildMainMarquee or in the for-init
  with py outside: 0.902-0.906 (row stays ebx).
- IntroAnim2 0x411b90: the original never uses ebx and keeps frame (and frames, skip) in memory while ebx is
  free, so frame is not a register candidate there (address-taken / volatile-like?), not a pressure spill. Our
  -1 EH state constant is CSE'd with `last = -1` into ebp; the original stores the two -1 states as immediates.
  `#pragma optimize` g/a/w/t/p/s on/off: no gain (g off 0.397).
- NewAccountDialog 0x42a680: `r = GenericInterface(<3rd call>)`, `r = 0` at the top / before PauseGame (dead
  defs): byte-identical 0.898 (the original's `push ebp` sits before the 3rd GenericInterface call, i.e. ebp's
  web starts in that block). CreditsScroll 0x408600: reusing the unused `flags` param for line/hl/shade/cx: 0.844.

## Wave 28 notes (menus; scratchpad/menus28/*.py via rv.py)
- C2 / FP constant folding, DetectBitDepth 0x412550 MATCH (0.871 -> 1.000): the original's `double speed = 0.0;`
  slot store (two `mov [m],0` immediates), the `fld [slot]` on the !p path and the p path's value staying in st0
  into one shared `fcomp` at the join are given by `double speed = 0.0; ... if ((p ? speed : *(volatile
  double*)&speed) > 125.0)`. Facts behind it: (a) `*(volatile double*)&x = 0.0` alone emits exactly the two
  immediate stores (no zero register), but a later plain read is then treated as undefined and the test is dropped;
  (b) int-typed zero stores through a cast (`((int*)&x)[0] = 0`, `*(__int64*)&x = 0`, union int members) put
  the 0 in a callee-saved register (C2: several store-form uses) and the `if (p)` test becomes `cmp esi,ebp`
  (0.825); (c) a volatile read at the join (`if (*(volatile double*)&speed > 125)`) keeps the !p reload but makes
  the p path store st0 to the slot first (0.891); (d) the ternary confines the volatile read to the !p arm, and the
  compiler then merges the two arms' compares into one join with st0 from the p arm. Two separate compares in the
  two arms (if/else, early return) are NOT merged (each gets its own epilogue copy; 0.754). Zero-length/self
  memcpy/memset escapes leave rep-movs/stos setup (0.827-0.833).
- B2, PBPlunger_Update 0x42b300 (negative, 0.857 =): the original's layout is test, forced arm (`jmp B`), else arm
  (`cmp cl,bl; je C`) falling into B, ..., C (`cmp [48947c]; je exit; jmp release`) after B's start path. Ours puts
  the else arm after B's start path (`jne B` back). `if (pressed && !CountBalls()..)` inside `!g_48947c` (no early
  return): C is not threaded at all (0.842); `if (pressed || g_48947c) { rest }`, `else if (pressed) {} else if
  (!g_48947c) return;`, a `notp:` block after the body with `goto rel` into the release arm, `else if (!pressed)
  { if (g_48947c) goto rel; return; }`: 0.704-0.857, never the original's order.
- F1/F2 check (seq.py) for the whole group: NewAccountDialog, CreditsScroll, Exchange, both marquees: every block's
  scratch defs equal the original's (residues are callee-saved C1 webs only); IntroAnim2's differ only downstream of
  frame being a register in ours (orig keeps frame/frames in memory with ebx unused); DetectBitDepth's only
  difference was the memset `xor eax`. So no wave-27 cursor fix applies to them.

## Wave 27 – scratch-register rotation (agent F; probes scratchpad/w27_regs/t1..t17.cpp, `python3 sh.py tN.cpp`
## prints one line per function with relocations named; `seq.py src/x.cpp 0xADDR` prints per-block scratch defs
## orig vs ours; sw.py = the w24 variant scorer)

### F1. eax/ecx/edx for block-local temps come from ONE round-robin cursor walked in final layout order
- Two allocators. (a) Webs that cross a block boundary (variables, CSE temps used in two blocks, a load
  tested in one block and pushed in the next, a param's web in a tail block) are placed by C1 priority.
  (b) Every other temp (load-and-push, load-and-store, vtable load, lea of a local for a push) takes the
  NEXT register after the last one (b) handed out, eax -> ecx -> edx -> eax, skipping registers that are
  busy at that point (C1 webs, fixed call-arg registers such as thiscall ecx). t1 f1: `a=b; c=d; e=f; g=h;`
  = eax, ecx, edx, eax. t5 f1: q in eax, then ecx, edx, ecx (eax skipped), edx, eax.
- Fixed-register defs (fastcall args `or ecx,-1`/`xor edx,edx`, `mov ecx,this`), C1 webs and calls do NOT
  move the cursor (t9 q1/q2/q6/q7: `a=b; K1(-1); c=d;` -> b eax, d ecx). Nothing resets it: it runs across
  calls, blocks, arms and loop bodies for the whole function.
- The walk is the FINAL layout order, not source order: for a binary-tree switch the case source order
  changes nothing (t7: 3 orders byte-identical, cursor follows the tree layout), for a jump-table switch the
  case order is the layout order and the registers follow it (t6). If/else: then-arm, then-arm's copy of a
  duplicated return tail, else-arm, its copy (t1 f3/f4, t3); a join block continues from the arm laid out
  before it (t15).
- Switch-break tails (the post-switch `return f(..)` the compiler copies into each case) are allocated ONCE
  at their home position and then copied (t10 w2: all copies edx/eax); C1 webs in them (a param) are the
  same register in every copy (t10 w1, TBParentWndProc's lParam ecx / wParam ebp copies).
- A memory operand that is split off late (`cmp reg,[m]` / `cmp [m],imm` turned into `mov r,[m]; cmp`) and
  spill reloads (`mov eax,[this_slot]`) take the LOWEST free register and do not move the cursor (t3 f1/f5:
  `mov eax,[x]; cmp eax,3` while the cursor is at ecx/edx; TBParentWndProc SYSCOMMAND `cmp ecx,eax` with
  eax=[esi+0x30]).

- Wave 34 notes (agent P, F1 applied, MATCH TBBuffer::DrawSpans 0x447180 0.965 -> 1.000; scratchpad/w34_P/: rv.py =
  w33_O scorer with per-variant PRE, feat.py = score/nd/y-reg/loop-1 cursor per variant, t14.py markers, t16-t18.py fixes).
  Wave 33's "conjunct order decides fast loop 1" was a red herring: the y-first orders only happened to move the cursor
  by one. Marker test (`g_mk1 = g_mk0;` = one cursor temp, PRE `extern int g_mk0, g_mk1;`) inserted at each point between
  the fast-path test and loop 1: before the test it shifts the test block; inside the fast arm / before the pc setup it
  takes eax and gives loop 1 the original's ecx with the test block unchanged (0.967). So the original had ONE more cursor
  temp between the h test (edx) and loop 1: the span-list sum. Named `pc` (and `d = d + offB`) are C1 webs (no step,
  lowest free / coalesced: `mov eax,[off]; add eax,edi`, `add edi,[edi+0x20]`); inline CSE'd sums
  (`p = (unsigned char*)d + d->offA + 4; for (n = *(unsigned int*)((char*)d + d->offA); ..)`) are block-local cursor
  temps: all 4 offA sites 0.984 (nd 125 -> 38; clipped sites now `mov ecx,[off]; lea eax,[ecx+edi]` as orig), plus all 4
  offB sites (sum still lands in d's dying edi, the volatile stand-in is gone) 0.991. Last: the mask loop's
  `src = p + (a - x0)` (x0 local) -> `p + (a - s.x0)` (field, as the other loops) or `p - s.x0 + a` or `p - (x0 - a)`:
  MATCH (src computed in p's dying eax, `mov ecx,eax` at the call). The wave-32 "every spelling is canonicalised" was true
  only while the cursor was off. Rule: when the original loads a value into the cursor register and combines it into a
  DIFFERENT register (`mov t,[m]; lea r,[t+x]`, unfolded `mov t,[m]; add r,t`), the original's value was an unnamed
  single-block temp; replace the named local by the expression at each use. Re-sweep "canonicalised" spellings after
  any cursor fix.

### F2. Cross-jumping runs AFTER this allocation, and the removed copy still advanced the cursor (MATCH)
- Identical tails are merged only if the cursor happened to give both copies the same registers. The copy
  that disappears still consumed cursor steps at its layout position, so every later temp is one (or more)
  steps further on than the final code explains. t17: `case 1: if (g) H(x,y); else F(x,y);` + `case 3:
  F(x,y);` -> the else copy is cross-jumped into case 3 (the FIRST copy in layout survives), but its two
  temps moved the cursor; the `goto in` form allocates nothing there.
- Diagnosis recipe: run seq.py; find the first block where orig and ours differ although every earlier
  block matches. Simulate the cursor from the previous temp; if the original is k steps AHEAD, it had k
  hidden temps in between: look for a block between them in layout whose code reappears (with the SAME
  registers) somewhere else, i.e. a `goto`/fallthrough in our source that the original wrote as its own copy.
- TBParentWndProc 0x434100 (0.923 -> MATCH): orig cursor one step ahead from ACTIVATEAPP to SYSCOMMAND (4
  blocks, waves 22-26 found nothing). The block before them in layout is WM_SETCURSOR, whose `goto input`
  was the original's own `else TBInputOnMessage(hwnd, msg, wParam, lParam); break;` — its lParam temp gets
  eax, exactly the register of the input case's copy (`mov eax,[lParam]` at 0x434703), so it is cross-jumped
  away after allocation and only the rotation is left. Both the `if/else` and `break;`-then-copy forms match.
- Consequence for C1's "code the compiler MERGED may have been several statements": that also holds for
  SCRATCH registers — a merged block's lost copy shows up only as a one-step rotation downstream.
- Wave 28 notes (io_core, F1 correction, MATCH: TBFile::ReadPacked 0x457f30 0.994 -> 1.000; scratchpad/w28_io/rp*.py):
  the cursor walk is NOT always the final layout order. A tail the compiler duplicates back into several arms
  (one shared source statement, e.g. switch `break;` -> `TBMemFree(src); *pbuf = dst; return size;`) is allocated
  ONCE at its home position, and where that home sits in the walk relative to other blocks follows the IR, not
  the final layout. Diagnose by listing the scratch temps of the candidate blocks and finding the ORDER in which
  they form one eax->ecx->edx chain: ReadPacked's orig reads `read block (eax,ecx) -> read-fail pbuf (edx) ->
  memcpy count (eax) -> shared tail pbuf (ecx, both copies)`; the wave-26 shared-tail variant gave `memcpy (edx)
  -> tail (eax) -> read-fail (ecx)`, i.e. the read-fail block was walked AFTER the switch. Fix: give the
  read-fail arm its own full cleanup and early return (`TBMemFree(src); if (dst != *pbuf) TBMemFree(dst);
  return 0;`, the second statement a copy of the post-if cleanup that the compiler cross-jumps back into the
  one copy) and drop the `else`; with that the switch's case 3 `break;`s into ONE shared tail = match. So when
  a shared/duplicated tail gets the right "one web" shape but the wrong register, look for the block whose
  temp should precede it in the chain and move that block earlier in the IR by making it an early-return arm.

### F3. A variable coalesces with the function-wide constant register only when IT ranks below its rival
- t16 z7/z8: `int row = 0;` after a loop that clobbers the zero register. When py outranks row (py has the
  extra inner-loop ref), py gets ebx and row gets ebp, and the zero constant MOVES to ebp to share it (no
  separate `xor`): the original's UpdateMainMarquee/UpdateScoreMarquee shape. When row outranks py, row gets
  its own register and the zero is re-materialised separately (`xor ebp,ebp` at the loop exit + `xor ebx,ebx`
  for row): our shape. So the marquee residue is a C1 priority tie/ordering row vs py, not coalescing.
  No source spelling found that makes py outrank row (row++ at body end, py/row init orders, `int& rr`,
  TBPoint local, nested if, col/px order, do-while, i/j/x/y reuse, `row*2+0x5c` forms: 0.797-0.906).

### F4. Diagnoses left for others (no source fix found)
- TBBitmapTextControl::DrawString 0x456280: the main-body block is one cursor step BEHIND the original
  (orig `xor eax,eax; mov al,[ebp]` / vtable edx / width ecx where ours edx/eax/eax); every block before it
  has the same scratch defs. By F2 the original had one hidden temp (with ecx busy, so edx) between the &
  block's `len--` and the main body. A second `s++; len--;` copy in an else arm: identical; copies inside
  the clip arm: 0.737.
- PBInit_EndBall 0x426cf0 (pbinit.cpp, agent E's file): the same one-step lag from the extraBalls block
  (426dcb vtable orig eax / ours edx) to the end; the `continues--` chain is NOT a separate cause (its pointer
  and value are C1 webs in both; the reloads after it just continue the lagging cursor). Look for a hidden
  copy in the multiplayer arm (laid out before 426dcb); not found in budget, no patch left.

## Wave 27 – cross-jumping / tail merging (agent D; scratchpad/w27_xj/)
Tools: `sh.sh f.cpp [flags]` (toolbox flags, one line per insn), `shf.sh f.cpp <func> [flags]` (pinball
flags /GX, one function), `summ.py` (insn count + every jump with direction + ret positions), `var.py`
(`go(template, {name: {KEY: text}})` compiles text-substituted variants in parallel), `sw.py` (wave-26
helper, verifies variants of a real function), x*.py = the probe batches behind the rules below.

### D1. Two different tail merges, two different phases (8447, /O2)
- (IR, before scheduling) identical LAST statements of the arms of an if/else (any nesting) that meet
  at one join are sunk into the join: `if (a) {c(1); g=5;} else if (b) {d(2); g=5;} else {c(3); g=5;}`
  has one `g=5` store (m1/m2.cpp). Switch cases are NOT sunk this way (m2 f3: case 2/3 keep their own
  identical `g1 = 5` stores; d1.cpp: identical `row = k + h - 1` in case 2 and 3 scheduled separately).
  Identical whole `{ if (p) del(p); return 0; }` blocks after consecutive early tests are merged into
  ONE IR block (all the jcc's go to one copy: m3/m4/r1 NOT-tail case).
- (machine code, after scheduling + register allocation) common instruction suffixes of blocks that
  jump to the same label are merged: `if (a) c(1); else if (b) d(2); else c(3);` shares `add esp,4`
  for all three and `call c` for arms 1/3 (`push 1; jmp <arm3's call>`, m2 f2). Blocks that end in a
  duplicated `ret` are not merged with each other by this pass (m2 f3).

### D2. An `||` early return switches on the merge of later cleanup copies (CryptRead MATCH)
Repro r5/r7/r8.cpp: `buf` from new, then 3 tests each followed by `{ if (buf) del(buf); return false; }`.
- A cleanup copy reached by an `||` condition (2 edges) is never IR-merged, and its presence keeps the
  OTHER copies apart too (r3: `Rd()!=4 || t!=7` -> 4 separate copies; `&&` or a single test -> all merge).
- With such a copy present, whether the two single-edge copies (read fail, checksum fail) are merged
  (later copy -> `jne` back to the earlier one) depends ONLY on whether an EARLIER `return false` in the
  function is reached by >= 2 edges: header `if (A() || B()) return false;` -> merged; the same header as
  `if (A()) return false; if (B()) return false;` (identical CFG!), a single `if (A()) return false;`, no
  header test, or the `||` return placed AFTER the copies -> kept apart (x3/x4/x6 tables: 8 header
  shapes x 4 positions of unrelated if/else blocks, all follow this). An `||` `return true` or an `&&`
  return does not have the effect. Flags (/O1 /Os /Ox /G5 /G6 /Oy- /Ob*) and toolchains 8168..9044 do
  not change it.
- So: when the original keeps two identical `cleanup; return X;` copies that ours cross-jumps, split any
  earlier `if (a || b || c) return X;` into one `if` per condition. CryptRead 0x42c480 0.965 -> MATCH
  (`if (Read != 12) return false; if (magic != ..) return false; if (size != ..) return false;`).
  The same split in FindChunk 0x44d8b0 (`len < 4 || len % 4 || len > 8`): 0.901 (all three) / 0.978
  (partial), no gain; in DrawBitmap 0x4191e0 (3 `||` returns, 8 combos) and GridCheckBall 0x4071b0
  (2 `||` returns): byte-identical, their residues are not this mechanism.

### D3. GridCheckBall 0x4071b0: the shared block is a register-allocator reload, not a source tail
- Repro q1.cpp (loop with a global pointer used enough to be enregistered in ecx; switch arms that
  store / call). The `mov ecx,[g_curBall]` before the latch is compensation code for the enregistered
  global after a kill (call or a store that may alias). Ours puts ONE reload block on all reload-needing
  edges (&= arm, |= false edge, NewCollision arm, EdgeTest arm) and lays the latch out after it. The
  original has per-arm reloads present BEFORE scheduling (NewCollision's is scheduled above the
  `g_curCollision = eax` store, so it was in that block; ours schedules the store first because the
  reload is not in the block) and only the |= conditional edge reuses EdgeTest's copy.
- Not changed by: `continue` instead of `break` in any of the 4 arms (16 combos, byte-identical),
  splitting the two `||` returns, removing case 7, E-only / N;E arms in q1. Open: what makes the
  allocator emit per-predecessor reloads.

### D4. DrawBitmap 0x4191e0 (negative)
`case 2: case 3: if ((fl & 3) == 2) srcSkip = ..; else { srcSkip = ..; col = ..; } row = ..;` (one row
statement, 5 condition spellings): the `cmp eax,2` survives (no jump-table threading), row is tail-
duplicated, 0.717-0.730 (same as the wave-21 goto). Splitting its `||` returns: 0.948 =.

- Wave 28 notes (toolbox_a, D1 corollary: an arm that JUMPS INTO another arm's identical block is an IR-level
  merge = a `goto` in the source, not a machine cross-jump, when the two copies would get different scratch
  registers by F1). TBIPushButton::UpdateFrame 0x440c70: the orig's `mode == 0x10` true-arm `jne`s into the
  `m != 8 && m_70 == 0` arm's `mov eax,[a]; mov edx,[hot]; add; mov [m_frame],eax` while the identical
  `s8 && m_70 == 1` copy stays separate. By F1 the cursor would have given the 0x10 arm's own copy edx/eax (ours
  did), so the machine pass could not have merged it: `if (cond) goto setA; m_frame = first + hot; } else if
  (m != 8 && m_70 == 0) { setA: m_frame = a + hot; }` 0.794 -> 0.813 (the `||`-joined condition form: 0.788).
  Check: if the surviving copy's registers differ from what F1 predicts for the jumping arm, it was a goto.
  Then dropping the `b = step + first` local (4 inline uses) + `a++` before `hot = 0`: 0.817 (--regs best).
  Negative (no src change): TBVolume::Hash 0x432450: moving `x = 0` before `sum = 0` gives the orig's diff-IV
  form `lea edi,[this+0x140]; lea ecx,buf; sub edi,ecx` (no in-place coalesce with `this`) but `this` then
  loses ebx and sum/x swap (0.857-0.868); 24 decl orders x 3 return forms, 64 type/order combos <= 0.945.
  TBFont::DrawString: gy/gx dead-init order, `int gy; int gx;`, dst term order, pitch local, gx/gy assignment
  order (24 combos): byte-identical 0.963 (the dst imul order is fixed by the gy web, not by C4 ranks).

- Wave 30 notes (io_core, D1 corollary for RETURN blocks, MATCH: PBInit_BonusCountDown 0x426e90 0.878 -> 1.000;
  scratchpad/w30_io/bc1.py, bc2.py): the wave-24..29 "constant 1 shared with the return value" residue (case 5
  `s_bcDone = 1; return 1;` storing eax, default `g_bcSkip != 1` compiled `mov ecx,[g]; mov eax,1; cmp ecx,eax; jne
  <shared epilogue>`) is what an arm's OWN `return 1` gives: the `mov eax,1` is CSE'd with the arm's other uses of 1
  and the remaining `pop..; ret` merges with another epilogue. The orig's default `jne`s BACK into case 3's
  `pop edi; pop esi; mov eax,1; pop ebx; ret` block (the post-switch return home, which the early
  `return 1`s also share by D1), and case 5 stores `mov [m],1` + its own `mov eax,1`. Source: both arms
  `goto ret1;` to a label inside the early return (`if (g_curTime <= s_bcNext) { ret1: return 1; }`; the label on
  the TBSound_IsPlaying early return is identical). One arm alone: 0.879/0.880 (both needed); `break` to the
  post-switch return in either/both arms: 0.829-0.835 (the extra join preds move the return home to the end, E2).
  Check: an arm that jumps (often backward) into another arm's `mov eax,K; ...; ret` while ours materialises K
  in a register in that arm = a goto to the shared return block.
- Wave 30 notes (io_core, negatives): SetTableMusic 0x427fd0: `done: return;` labels in the OFF arm reached by
  `goto` from ON's failing tests (4 forms) are threaded away = HEAD 0.839; `if (!on && cur) {OFF; return;} if (on
  && !cur && g) ON` / global re-tests / `cur == on` early out: 0.509-0.839. NewGame 0x425a40: `p->f00 = numBalls`
  BEFORE `p->f88 = 0` gives the orig's load position (after the four stores, before f88) but our scheduler then
  keeps the f88 store after the f00 store (orig: load, lea, push, f88, push, f00): 0.866 at all 18 later f88
  positions; a `nb` local copy 0.856. Stream::Play 0x44c950: a separate loop counter `k`, `ch = &g[idx = i]`:
  0.956 =; idx/ch set after the loop from `i < N`: 0.909.

## Wave 27 – block layout / exit placement / epilogue duplication (agent E; scratchpad/w27_E/)
Tools: `scratchpad/w27_E/lay.sh f.cpp` (one line per function: call targets, jumps, rets, const stores),
`tv.py base.cpp variants.txt ADDR [show]` (base has a `//@@` line; variants split on `=====`, first line = name;
prints score, length, ret/jmp counts), `exits.py match` (classifies every matched original function as exit LAST /
MID_ret / MID_tailjmp, jump tables cut off), `epi.py match` (functions whose original jmps into an EH epilogue).

### E1. The FIRST function compiled in a translation unit duplicates epilogues more eagerly (MATCH: PrefsAdvScreen)
- A `jmp` to the function's epilogue is replaced by a copy of the epilogue when the epilogue is small. The size limit
  counts (number of callee-saved pops) + (bytes of `add esp,N`: 3 for imm8, 6 for imm32) + (bytes of `ret`/`ret N`:
  1/3). Copies are made if that cost is <= 9, and <= 10 in the first function of the .cpp. Measured (EH frame,
  if/else and switch, scratchpad/w27_E/e7..e14.cpp): 4 pops/small frame/ret (8) dup; 2 pops/imm32/ret (9) dup;
  3 pops/imm32/ret (10) dup only as first function; 4 pops/small/ret 4 (10) same; 4 pops/imm32 (11) never.
  The `mov ecx,[esp+X]` / `mov fs:[0],ecx` EH part is not counted. Copies are made before scheduling (the copy
  has `pop..; mov ecx,[esp+X-12]`, the kept one `mov ecx,[esp+X]; pop..`).
- "First function" means first function body the compiler emits for the TU: ANY earlier function (even an empty
  `void f() {}`, or an inline function emitted out of line because its address is taken) switches it off. A
  `static` unreferenced function or an explicit template instantiation does not count (not emitted / emitted later).
  The code of the earlier function does not matter (empty, 4 pushes, EH, big frame: all the same).
- So a file whose first original function has ONE shared epilogue where ours has copies (cost 10) needs a
  function before it. PrefsAdvScreen 0x411390 (3 pops, add esp,0x364, ret = 10) is the first function in
  pbintprefsadv.cpp: wave 22's pa4 shape (r at function scope + `{ TBInterface* n = 0; delete n; }`) + an empty
  `void __fastcall PrefsAdv_FirstFunctionStandIn() {}` before it = match. This explains wave 22's "any real statement
  after the switch stops it" (the exit block is no longer a pure epilogue) and wave 25's "no no-code statement changes
  it". The original TU probably compiled an inline/COMDAT function first (dropped or folded by the linker).
- Scan of other files whose first function is not matched (dummy function prepended in a scratch copy):
  TBBuffer::DrawBitmap 0x4191e0 (tbbuffer_draw.cpp, agent D) 0.948 -> 0.963; NewFlipper 0x404830, CreditsScroll
  0x408600, ReadPacked 0x457f30, DrawSpans 0x447180 unchanged. Check this lever whenever the first function of a
  file is stuck on a tail/epilogue difference.
- Non-EH tails: a join tail of <= 2 small statements + ret (`C(); g = 1;` or `g = 1;`) is copied into every
  jmp-predecessor; `g1 = 2; g2 = 3;` (two 10-byte stores) is not (p2.cpp).

- Wave 28 notes (draw): E1 + one respelling = MATCH for TBBuffer::DrawBitmap 0x4191e0 (0.948 -> 0.963 -> 1.000).
  With the empty `TBBufferDraw_FirstFunctionStandIn()` before it the whole switch (wave 21-27's "case 2/3 row tail
  merge" residue) matched as is: that residue was the epilogue-duplication budget, not a source tail. The rest was
  the 16-bit blitter chain: `if (z && (f & 0x80)) ZT; else if (f & 0x80) Z; else if (z) T; else table[mode];`
  (orig re-tests z at the `else if (z)` arm instead of threading it). `else if (f & 4)` for the third test matches
  too. Lesson: when a first-in-file function's residue looks like tail merging, apply E1 FIRST and re-score the
  older "rejected because the score dropped" spellings on top of it.

### E2. Layout model (checks out on all repros of this wave and wave 20/23/26 notes)
- Layout is reverse post-order of the CFG with the DFS visiting the TAKEN successor of a conditional branch first
  and the fall-through second. Consequences: the then-arm (fall-through of the test) comes right after the test,
  the else-arm after it, a join after its last predecessor (wave 23's rule), the exit last whenever every path
  reaches the same exit.
- An exit gets placed in the MIDDLE only when some arm does not reach it at layout time: an arm whose `return`
  skips a non-empty join (`if (!on) {A();} else {B(); g = 0; return;} J;` -> test, A, J, ret, B, ret: the returning
  else-arm goes AFTER the exit, its own conditional exits jump to its own ret: p4/p5.cpp r5..r7), a tail call
  (wave 20), or jump-table switch cases (first case falls into the join, the other cases are laid out after the
  exit: p3.cpp s3..s5, the PBLight_StartAttract 0x417d80 shape). A compare-chain switch lays its cases out in
  REVERSE case order with the last one falling into the join (p3.cpp s1).
- Text order of goto-label blocks does matter when it changes which block is the fall-through of a test:
  `if (on) goto ON_; OFF1; goto OFF2; ON_: ON; return; OFF2: ...` gives ON first (0.509); `if (!on) goto off; ON;
  return; off: OFF` is identical to HEAD (the `goto` arm is threaded before layout).
- Of 633 matched original functions with an epilogue, 601 have the exit last, 9 mid-exit with a final tail `jmp`,
  23 mid-exit ending in `ret` (12 of those are inline-asm blenders; the rest are jump-table / returning-arm shapes).

- Wave 28 notes (draw, negative): MysteryAward 0x10003620. Orig layout `a7 (mov esi,ebx) -> balls loop + v48 + ret
  -> a8/a9/a10 stubs (mov esi,K; jmp back to the balls test)`: the stubs are jump-table targets laid out AFTER their
  join, which pure RPO cannot produce for forward edges (a8 -> balls). The guard `test esi,esi` is kept, so at
  constant-propagation time balls was a 4-pred join; the cursor at the balls loop is also one step ahead in the
  original (orig ecx/edx-eax-ecx, ours eax/ecx-edx-ecx), consistent with F2 (a hidden copy before it). Tried: the
  n cases as `case ..: n = K; break;` in the main switch with balls after the switch inside the for loop (retry cases
  `continue`, `default: continue;`): byte-identical to HEAD. Open: what makes a jump-table case target land after
  its join.

- Wave 30 notes (draw, E2 refinement + negatives; scratchpad/w30_draw/ p3..p6.cpp = switch probes via `./lay.sh`,
  q1..q4.cpp = MysteryAward skeleton, `tv.py` variant scorer copy): the "first case falls into the join, the other
  cases after the exit" jump-table shape (s3/PBLight_StartAttract) needs BOTH (a) the join is the bounds check's
  `ja` target (no `default:` label, or default = the join) and (b) the LAST TEXTUAL case does not fall into the join
  (returns). Then the join is laid out after the first case in TEXT order (y1: `case 2` written first -> after B).
  Not when: an explicit `default:` that returns (w1/w3), the last textual case `break`s (u2/t3), extra jump-table
  entries to the join (`case 5..8: break;`, y3), or an earlier taken `jne join` (y2). For MysteryAward 0x10003620 the
  original's `ja` goes to the retry loop top, so balls cannot be that target: the shape is not this one. In the q1
  skeleton (balls reached only by unconditional case gotos) every form gives join-after-last-pred: n-cases `break`
  to balls after the switch with `continue` retries (v1/v2), a goto-retry form without a loop (v3), balls written
  inside the a7 case body with labels after the loop (q3 x1/x2), `if (1) goto` / `if (r == 4) goto` / a duplicated
  else-if goto on a global in the a7 case (q4 k1..k6: all folded before layout, r == case value is known).
  UpdateLamps 0x10002240: the latch temp stays esi when any single tick-block statement (tick reset, either
  PlaySound, either ++w/--w clamp, the flag test) is deleted (scratchpad/w30_draw/ut_v1.txt), so it is not an H1
  cursor-step effect from that block; want/lamp via `int id = j + 100; [id - 100]` (folded, 0.992), with j+100 calls
  through id 0.988, tick/flag via id 0.94; rects as `(rects + j)->`, `int jj = j` copy, swapped `w + x` sums,
  `char hit`: 0.992 identical. `--regs` 60 s on UpdateLamps / Car::Advance / MysteryAward: nothing.

### E3. Negative: PBInit_SetTableMusic 0x427fd0 (0.839 =)
- The original's order (OFF arm, real exit with `pop ecx; ret`, ON arm with its own ret, ON's two failing tests
  jumping BACK to the exit) is not reachable by E2: the ON arm reaches the exit through its two conditional jumps,
  so RPO must put the exit after ON. All 32 source variants in scratchpad/w27_E/stm_v1..v6.txt, 3 preceding-function contexts and 14 flag sets (returns, no-code / dead /
  unreachable statements after the if, labels, goto splits, `g = on`, loops, inline helpers;
  /O1 /Ox /Og /Ob0-2 /G3-6 /Gy /Op /Oy-) give HEAD's layout or the ON-first one. The no-code statements
  are all removed before layout (`cur = false;`, `L: ;`, `(void)0;`, `if (on) X();` after the if: identical).
  So the original's ON arm had its conditional exits pointing at an exit of its own at layout time that a later
  pass merged with the OFF arm's (cross-jump of `ret` blocks choosing the FIRST copy): agent D's topic.

## Wave 29 – register-priority and frame-slot ties (agent I; probes scratchpad/w29_I/, `./hv.sh pN.cpp` prints
## frame stores/flds per function, `python3 hz.py pN.s` the a.z/b.z registers + homes, `sw.py src/x.cpp 0xADDR v.py` variants)

### I1. Frame slots: memory-reference count first, then a reference-ORDER tie-break (not declaration, not name)
- Struct locals / spill homes are ordered by the number of MEMORY references (fld of a field, lea of the local);
  more references -> LOWER address. Register-level refs of a scalar-replaced struct (field copies, by-value
  argument pushes from registers, `gv = prev`, a third by-value argument) do not count (p6 w2-w6); `(void)s.f`,
  `s.f = 0` dead stores, `if (0) use(&s)` and dead copies do not count either (p14 q1-q3, p23 d1-d6). One real
  extra fld of any field (x/y/z) of a struct flips it (p4 xa/xb/xd; only uncached loads: a CSE'd load is not one).
  Loop weighting applies (p22 z5, p19 y5: 1 pre-loop + 1 in-loop fld < 2 in-loop flds).
- Ties, address-taken locals (p9-p11, 6/6): the variable whose LAST reference in code order comes later gets the
  HIGHER address. `I(&a); I(&b); U(&a,&b)` -> b lower (args are evaluated right to left, so &a is the last ref);
  `U(&b,&a)` -> a lower. Declaration order, first use and names change nothing (p2, p10).
- Ties, spill homes of register-resident fields in straight-line code (p15 8/8, p17): the field whose fld comes
  first gets the lower home, i.e. same "later last ref -> higher" rule; in an if/else the arm order of the SOURCE
  decides, and here it equals the layout (g4/g5). Declaration order picks the registers, not the homes.
- GridCheck 0x407740's loop shape (p1: prev.z ebp + home stored at the def and the latch, cur.z ebx + home stored
  right before its fld): cur always gets the lower home in 40+ no-code variants: names, declaration order/scope,
  `V&` bindings of either, a derived struct type, test order, `||` vs else-if vs goto, `!(x == 0)`, float-as-bool,
  float locals for the tests, H argument order, extra unrelated address-taken locals (p18), dead stores/inits.
  Only balanced REAL refs move the tie: prev +1 fld before the loop and cur +1 fld after it -> prev lower
  (p22 z4 / p19 y1), both extra in the loop -> cur lower (y2/y3). That fits "later last memory ref (spill
  stores included, in RPO/source order) -> higher": the latch `prev = cur` store is prev's, and it is last in any
  topological order of the body. Rotated loops (`for(;;){..; if (*p == 0xffff) break; prev = cur;}`, `goto body;
  do { prev = cur; body: .. }`) keep the same homes in the probe and drop GridCheck to 0.806 / 0.807 (different
  allocation). So the original's prev must have had a memory reference ours lacks (or cur one less) that left
  no code; no such construct found. Not a declaration/name/scope effect: stop trying those.

- Wave 30 notes (physics, negative, no src change; scratchpad/w30_physics/v.py = parallel text-substitution
  variant scorer, gc*.py / rs*.py variant lists). GridCheck 0x407740 prev/cur homes (I1 tie): the I1 "later last
  memory ref -> higher" rule predicts ours (prev's latch store is last), so the original's prev must win on
  something else. No change (0.956 =) from `Vec3 prev; prev = first;`, `else prev = cur;` on the h test,
  `bool h; if (..) h = EdgeHit; else h = false;` and the inverted `if (prev.z == 0 && cur.z == 0) h = false;`,
  const-ref / float copies of prev.z / cur.z, a volatile read of cur.z; worse: volatile prev.z (0.953: the cur.z
  home store moves), `Vec3 prev = verts[*poly]; Vec3 first = prev;` (0.939, first copied the other way round),
  ternary cur (0.731), `cur = first; if (..) cur = verts[*p];` (0.861), per-field latch copy (0.704).
  PBCollision::Resolve 0x403320 final `pop edi; mov al,1`: the `LimitSpeed(); return true;` tail is ONE IR
  tail duplicated into the kick arm (a flag form with a single call gives identical bytes), and the original's
  home copy is the block the early-fail jcc's target, so it is the home's scheduling, not a missing copy.
  Identical (0.958) for do{..break..}while(0), dead `return false`, an extra else copy, `return 1`, `return ok`
  (a constant bool local, either arm, top or late), `return !false`. --regs 60 s on ClosestPoints, PointInPolygon,
  Resolve, NewFlipper, GridCheckBall, FollowWire, GridCheck (1573-2907 variants each): no gain.

### I2. Callee-saved ties are not a pure priority sort: interfering LOSERS change the winner (minimal pair)
- Probe m3/m4 (the marquee's second loop, free functions): identical code except `sx < gw` (global) vs `sx < w`
  (param, still compared from memory `cmp eax,[esp+0x18]`) flips row/py: global w -> row ebp + zero shared,
  py ebx (the ORIGINAL shape); param w -> row ebx, py ebp (ours). Over w/h as global/param/local: py gets ebx
  whenever at most ONE of w, h is a register candidate; with both (the real function: locals stored to
  [esp+0x10]/[esp+0x14]) it is always ours. Unrelated candidates with disjoint live ranges (0-8 extra locals,
  m5) change nothing. So candidates that END UP IN MEMORY but interfere with the contest still take part in it
  (graph-colouring-like order, not C1's sort) — the marquee residue is about w/h, not about row/py refs.
- No-effect on the marquee (real function, 0.906 =): `(void)P.y` / `P.y = P.y` on a one-field struct holding py
  (any position: scalar-replaced field refs add no C1 priority), row in a struct (0.902), `int& w`/`int& h`
  bindings, `h + h`, dead `row = 0` / `py = 0` at the top; `h` declared before `w` 0.838; loop-1 bound on y 0.796.
  In the probe: increment order, `h > row`, `w > sx`, for-init, px/col order, `(unsigned)sx < (unsigned)w`: all ours.
  Next step for whoever continues: find a form where w or h stops being a candidate yet keeps its stack slot.

## Wave 29 – backward edges to a mid-function exit (agent G; scratchpad/w29_G/)
Tools: `lay.sh f.cpp` / `cc.sh` (copies of w27_E, pinball flags), `tv.py` (w27_E variant scorer), `exits2.py all`
(exits.py + `back=N` = jumps going BACK to the mid exit, `jt=` jump table present), `fw.cpp`+`fw_parts.py`+`g1.py`
(FollowWire variant generator), `stm.cpp` + v1..v6.txt (SetTableMusic), `pl.cpp` + plv*.txt (PBPlunger_Update).

### G1. Census: only two functions in the whole game have a backward jump to a mid-function exit without a jump table
`exits2.py all` over every verified function: Fn1000a820 (jump table: cases after the exit, E2) and exactly the two
open ones, FollowWire 0x407fc0 and SetTableMusic 0x427fd0. No matched function shares their shape, so there is no
in-repo example to copy. Both share one pattern: the FIRST arm (in-loop return arm / OFF arm) ends in
`if (fp) fp(x);` and falls into the real exit (SetTableMusic: `pop ecx; ret`, i.e. it fell into the exit when the
pop-ecx peephole ran); the LATER arm has a duplicated epilogue and its conditional exits jump back.
Ours always has the mirror image: the first arm gets the copy, the last arm falls into the exit at the end.

### G2. Rotated loops DO produce backward jumps to a mid exit in ours, but with the other arm first (probes f2/f3/f7.cpp)
- A loop whose first block is an exit test (`for(;;){ if (fail) break; ..}`, `while (ok) {..}`, a goto loop, and the
  same with the fail arm written as an in-loop `{ P; return; }` and the other arm after the loop via `break`) is
  ROTATED: the header test is split, one operand moves to the bottom (`cmp; jg top`). Its header-exit target and that
  target's chain into the function exit (post-loop code, callback, epilogue) are laid out as the latch fall-through,
  and the remaining loop exit (the in-loop `return` arm) is laid out AFTER the exit, its null-callback `je` jumping
  back to it: b2/b4/c1/c2/d2/e1/e2 all give `loop, P, EXIT, R`. Which arm is textually inside the loop does not matter
  (c1/e1 swap them: identical code).
- The flag form `do { more = ..; if (more) {..} } while (more);` (HEAD FollowWire; also int flag, `continue`,
  `if (!more) continue/break`, `goto hit` to a label after the post code, `hit` flag tested after the loop) is
  threaded before layout: two `jmp top` back edges, plain RPO `loop, R(copy), P, EXIT` (c3..c7, d1, d3..d6).
- These are the only two layouts any of 15 loop spellings produce. The original FollowWire (`jmp` back edges = not
  rotated, but `R, EXIT, P`) is a third one, so it is NOT a loop-form question. On the real function: for(;;)/break
  0.694, P as in-loop return + break to R 0.694, flag + P as in-loop return 0.870, flag + `goto past` 0.861, hit
  flag 0.910 (= HEAD, identical code).

### G3. Threaded edges re-lay out the join: "a `jmp Y` whose target lost its fall-in pulls Y up" (probes h1/h2.cpp)
- `if (ga) { g1 = 1; f = 1; } else if (!f && !gb) return; if (!gb) ..; else if (!f) ..` (t4): the `!gb` re-test after
  the `else if` is known on the T2 path, T2's edge is threaded past it, T2 no longer falls into the join, and the join
  is laid out straight after the then-arm (which falls into it instead of `jmp`); the else-arm test + T2 are moved
  after the next block ending in an unconditional exit and jump BACK to the join. With an unrelated join test (t3,
  `!gc`) the else-arm stays inline and the then-arm keeps `jmp join`. This is exactly ours PBPlunger_Update 0x42b300
  (and the wave-25 TBIListBox::Update deferral).
- A `?:` condition stops the threading: `else if (f ? 0 : !gb)`, `f ? false : gb == 0`, `!f ? !gb : 0` (t5/t6/t8)
  lay the else-arm out inline (orig-like) but keep T2 falling into a real re-test of gb; `!(f || gb)` = t4.
  On PBPlunger: 0.793 / 0.788 (the re-test costs more than the layout gains).
- The original PBPlunger has BOTH: else-arm inline (`cmp cl,bl; je T2` falling into the join) AND T2 threaded and
  deferred (`cmp [48947c]; je exit; jmp release`). The jcc polarity (`je T2`) says T2 was the TAKEN successor of the
  else test in the IR, i.e. the `!pressed` test was the condition of an if whose else-branch held T2. Not reached by
  `pressed ? false : !g`, `!pressed ? !g : false`, `else if (pressed) ; else {..}`, `if (!pressed) { if (g ? false :
  true) return; }`, a known `else if (pressed) {}` after it, or a duplicated release arm in the else-if (never merged:
  0.718). All in plv.txt / plv2.txt.

### G4. SetTableMusic / FollowWire explained by G3, source form still open
- Both originals look like the G3 move applied to the EXIT: the exit is laid out after the FIRST block that `jmp`s
  to it (OFF's callback / R's callback), which only happens if, at that point, the last arm no longer fell into the
  exit (its fall-in edge was threaded away or went through a block that vanished after layout). That also explains
  the orig's `pop ecx` on OFF (OFF fell into the exit when the peephole ran) and the copied `ret` on ON.
- A real tail call at the end of ON (`X(1);`, tail_X in v3.txt) gives the retargeted backward jumps but OFF keeps
  `add esp,4; ret` (the copy was made before), 0.767: so the original's vanished edge was gone before epilogue
  duplication, unlike wave 20's tail-call shape.
- Not reached (all byte-identical to HEAD 0.839 or the ON-first 0.509 layout): known re-tests in an else-if chain
  (`else if (on)`, `else if (1)`, `else if (!on) {..}` / `else if (cur && !on) Y();` dead arms, `if (!on && on)`),
  reading g_4893ec per arm instead of the `cur` local (0.825), dead `if (cur) Y();` / `if (!on) Y();` / `if (cur)
  return;` at the end of ON (all folded before layout: a test on a local/param already tested on that path is
  folded early; only re-tests of a GLOBAL survive to the threading pass, G3). Next idea: a global re-tested after
  ON's store on every path, whose dead arm is code-free only after threading.

## Wave 29 – the "one hidden temp" (agent H; probes scratchpad/w29_H/)
Tools: `order.py tmpl.cpp` (blocks marked `@k` become `mK = nK;`; adds a 2nd temp to each block in turn and prints
which blocks' registers shift = the cursor walk order), `eb.py base.cpp vars.py` (text-substituted variants of the
reduced EndBall e1.cpp; prints the M3 vtable reg + every `g_cp` load reg), `sw.py` (= w28 sw.py, `SEQ=1` adds seq.py
mismatches), p1..p12.cpp (tiny probes, `FLAGS="/nologo /c /O2 /GX /W3 /MT" python3 sh.py pN.cpp`).

### H1. Some "one-step lags" are one cursor step TOO MANY in ours, not a hidden temp in the original (MATCH: EndBall)
- A cursor temp that follows a fixed-register def skips the busy register (F1). Right after `mov ecx,this` the
  vtable load gets edx whether the cursor stood at ecx or at edx; only a cursor at eax gives eax (e1.cpp: a marker
  temp at any of 5 spots before `g_sb->M3(..)` takes ecx and the vtable stays edx). So "orig eax, ours edx" at a
  vtable load means the orig cursor was at eax: two steps ahead of ours OR ONE STEP BEHIND. F2's cross-jumped copy
  explains "ahead"; "behind" needs one of OUR cursor temps to be a non-cursor def in the original.
- An invisible extra step in ours: a load that takes the cursor but happens to land in the register a fixed use
  wants. `t = (t + 1) % n` (global t) loads t through the cursor (`mov ecx,[t]; lea eax,[ecx+1]` when the cursor is
  at ecx, p10 q0/q1/q3/q4/q8), and when the cursor is at eax that is `mov eax,[t]; inc eax; cdq; idiv` (EndBall),
  indistinguishable from a non-cursor load but the cursor moved. `t % n` (fixed eax, q9), `t = t + 1` (q2) and a
  VOLATILE read (`(*(volatile int*)&t + 1) % n`, p12 y1/y2) load into the lowest free register without moving it.
  Every other spelling of the increment (++t, t += 1, local copy, inline helper, unsigned, struct field, pointer,
  `-~t`, `t - -1`; p10/p11/p12) is the cursor form.
- Diagnose by deletion: in a scratch copy remove (behaviour-changing, diagnosis only) the statement suspected of the
  extra step; if every later register then matches, the original had no cursor temp there. EndBall: removing the
  `g_47bdc8 = ...` line (or making it `g_47bdc8 % g_47bdc4`) gave exactly the orig's M3 vtable eax and the
  `continues--` chain (e1 eb.py ev11 `diag_*`); markers showed it is the only cursor temp in ours between the entry
  and M3 (all C1 webs/fixed regs otherwise).
- PBInit_EndBall 0x426cf0 equiv 0.851 -> MATCH: `g_47bdc8 = (*(volatile int*)&g_47bdc8 + 1) % g_47bdc4;`
  (`// DECOMP:` stand-in; patch scratchpad/w29_H/endball.patch, for agent G). `*(volatile int*)&g_47bdc4` as the
  divisor instead: 0.846. The original was probably a form that is late-split like a volatile read; not found.
- Lever: when a lag starts at a block whose only scratch def follows a fixed-register def, also try making the
  nearest EARLIER cursor load a volatile read (DetectBitDepth 0x412550 already uses a volatile read stand-in).

- Wave 30 notes (toolbox2_ui, H1 corollary: a NAMED local is not a cursor temp; MATCH TBBitmapTextControl::DrawString
  0x456280 0.906 -> 1.000; scratchpad/w30_tb2ui/mb.py = variant runner printing the main-body scratch defs).
  Deletion diagnosis (H1): removing ANY & block statement left the main body's registers unchanged, but replacing the
  main-body char argument `(unsigned char)*s` by a constant gave the original's Blit registers at once, i.e. the
  original's char load took no cursor step yet sat in eax (lowest free). `int code = (unsigned char)*s;
  GetBitmap(code);` does exactly that: a named local initialised with a CONVERSION (zero-extend) becomes a C1 web
  (lowest free register, no cursor step) where the same expression inline is a cursor temp. A plain-load init
  (`int f = field;`, `(int)field`, `long f = field`) is copy-propagated and stays a cursor temp (TBEditNotify,
  no change). Same lever twice more in the function: `int next = (unsigned char)s[1];` for the & block's GetBitmap
  (removes the wave-24 `t = m_table` stand-in: the second m_table read is then the original's `mov eax,[this
  slot]; mov ecx,[eax+0x20]`), and the tail advance through a pointer local, `const char* n = s + 1; char c = *n;
  s = n; len--;` (orig len load ecx before c al). All three are needed (any two: equiv 0.938-0.969). So when a
  block's registers are one rotation off and deleting earlier statements changes nothing, delete the block's OWN
  first temp; if the rest then matches, name that value in an int local (with its conversion) or a pointer local.
- Wave 30 notes (toolbox2_ui, TBEditNotify 0x44f780 0.973, negative but narrowed): the original's bg read is
  `mov ecx,[field]` (ecx), `mov edi,[eax+ecx*4+0x400]` (c web), dead `lea edx,..`, and the else arm's mask temp ecx.
  By the cursor that is "field a web (no step) + q a CURSOR temp at edx (eax=pal, ecx=field busy) that was not
  folded at selection", or field cursor ecx + q cursor edx. Ours: ref-index f (HEAD) = field web, q folded at
  selection (no lea, mask ecx); any non-ref index (plain/cast/int/long/unsigned locals, memcpy, int copy, inline
  helpers, references, char-pointer arithmetic: 0.907) = q folded, field cursor, mask edx; ref-bound q = q a web in
  the dying pal register eax, mask edx (0.908); a second use of q that is CSE'd later (`c = *q; c.r = q->r;`, also
  with `unsigned char r = q->r` first, int copy, `TBIColor* d = &c`) gives the dead lea and mask ecx but lea eax +
  value in edx (equiv 0.972, below HEAD: not applied); c.g/c.b/c.a variants 0.961-0.966; ref f + ref q 0.973 (no
  lea), ref f + q_r 0.967. Open: a spelling where q is an unfolded single-block temp while pal/field stay busy.

### H2. Catalogue: what does NOT consume a cursor step without leaving an instruction (p1-p9, p12)
Straight-line `a=b; X; c=d; e=f; g=h;` with X = dead local load, `(void)g`, `g = g`, dead store overwritten,
cast/truncation, `x ? f : f`, `f + 0`, `f * 1`, `*&e = f`, pointer-local store, inline accessor, inline wrappers
around a virtual call (member, static, with param copies), unused call result, known-true/false `if` outside an
else-if chain, a known-false `else if (0)`/`else` arm, `if (1) {} else {..}`, struct copy (s3: the dead field copy
is EMITTED, not removed), derived/multiple-inheritance `this` conversions at offset 0: all byte-identical to the
baseline cursor sequence. The only no-instruction step found remains F2's cross-jumped copy; the opposite case
(H1) is a real cursor step with no visible difference.

### H3. Negative (no source fix): DrawString 0x456280, MysteryAward 0x10003620
- TBBitmapTextControl::DrawString: the main body's char push (orig eax, ours edx after the clip arm's `lea ecx`)
  becomes eax with `GetBitmap(*(volatile unsigned char*)s)` (0.903: the late split also reschedules the block) but the
  Blit block after it stays one behind (orig x push eax / vtable edx / width ecx). Volatile reads of len (& arm 0.898,
  tail 0.894), `c`, m_flags, `*s`, s[1], m_table: <= 0.906 (HEAD). Dropping the `t = m_table` local gives the orig's
  second m_table read via a reloaded `this` in eax (`mov eax,[esp+0x10]; mov ecx,[eax+0x20]`) but ours reloads into
  ecx directly (0.891): open.
- MysteryAward: not attempted beyond diagnosis; its residue starts with block layout (jump-table stubs laid out
  after their join, E2 Wave 28 note), so seq.py's blocks misalign. Note by H1 that wave 28's "orig one step ahead"
  at the balls loop may equally be "ours one cursor step too many": try the deletion diagnosis there first.

## Wave 30 notes (menus; scratchpad/menus30/*.py via rv.py, same format as menus28)
- C1/I2, CreditsScroll 0x408600 equiv -> MATCH: two changes, each needed (either alone: 0.846 / 0.850):
  (a) drop the `int x = cx - w;` local and write `cx - w` at both DrawText calls (x stops being a candidate; the
  draw block's w/x/y then take the original's registers modulo the global swap), (b) declare `int line = 1;` first,
  then `TBFont* hfont = g_credFont1; TBFont* font = hfont;` (the copy chain rooted in hfont instead of font). (b)
  flips the whole-function ebx/edi tie font vs shade/y, which no single decl-order change did in waves 21-29: the
  winner of a callee-saved tie depends on which variable of a copy chain is the ROOT (initialised from the global)
  and on the other candidates present (I2), so re-run decl-order permutations after removing an interfering local.
- C1, PBInet_NewAccountDialog 0x42a680 0.898 -> MATCH: a redundant known-value store `r = 1;` as the first statement
  of `if (r == 1) {..}` leaves no code but gives r one more reference, so r beats the stack param pass for ebp (the
  wave-22 3:3 tie). Lever: when a C1 tie is lost by one ref, add `v = K;` inside a branch that already tests v == K.
- Lead (no code-free form yet), UpdateMainMarquee 0x40e2b0 / UpdateScoreMarquee 0x40bb10: `if (row == 0) row = 0;`
  (also `if (!row) ..`, `switch (row) {case 0: ..}`) INSIDE the inner loop gives exactly the original register map
  (row ebp sharing the zero, py ebx) and the only residue is the leftover `test ebp,ebp; jne +0` (0.906 -> 0.918,
  0.902 -> 0.914). The same test before the inner loop, before the pixel test, or on py/px/col: worse. So the
  original's row has one more INNER-LOOP reference than ours that leaves no code; `row = row`, `row += 0`,
  `row & row`, ternaries, `w + row - row`, `row == 0 ? 0 : row` as GetPixel arg are folded too early (0.906).
  Inlined address-taken w/h (GetSz(&w,&h) helpers) are scalar-replaced: 0.906.
- Exchange 0x430550 (negative): `size = p - data` late (0.891), for-init `size = 4` (0.913), r reused for size
  (early 0.996 / late 0.913), unsigned short size 0.996, `(void)&size`, `int* ps` alias (0.915), early + late `= 4`
  (0.915), dead `size = 0` on the failure return (0.996). Late defs always give size edi in the outer loop
  (live-range split, `mov edi,4`), the original keeps it in its home.

## Wave 31 – known-value propagation / jump threading (agent L; probes scratchpad/w31_L/)
Tools: `cc.sh f.cpp [flags]` (8447 objdump), `FL="/O2 /DWIN32 /D_WINDOWS" python3 sh.py f.cpp [fn]` (one line per
function), `cnt.py f.cpp` (per function: register of the `and r,4` flag and how many `test r,r` re-tests survive),
`sw.py src/x.cpp 0xADDR vars.py` (variant scorer; every variant is saved to keep/<name>.cpp, `dd.sh name src/x.cpp
0xADDR` diffs it). Probes p2-p11.cpp, nt*.py (NextTab), stm1.py, fc1.py.
Probe hygiene: MSVC 6's preprocessor shifts an EMPTY macro argument (`F(name,,X)` puts X into the first empty
parameter). Write `(void)0` for "nothing" in probe macros (p8/p9 first results were wrong because of this).

### L1. Three different mechanisms remove a re-test; they react to different source forms (p2, p11)
Loop `int back = flags & 4; while (!back) {..} while (back) {..}` with bodies that never write back: 8447 drops the
latch re-test of BOTH loops (loop 1: `jmp top`, loop 2: `je top` on the call result only).
- (a) Constant propagation of branch facts: on the `!back` edge back IS 0, uses are replaced by 0. Only for a user
  VARIABLE (local, param, struct-local field, `*p`/`r` of a pointer/reference bound to it: all scalar-replaced) tested
  against a constant. Survives any later known-equal store (`back = 0` stays 0).
- (b) Same-condition jump threading of a VARIABLE (back known non-zero in loop 2: not a constant, so not (a)):
  switched off by ANY store to the variable anywhere in the function, even a code-free one.
- (c) Threading of a CSE'd EXPRESSION temp (`while (!(flags & 4))`, `flags & 4` again in loop 2): NOT done by (a) or
  (b). Every re-test survives (top/bottom copies of the rotated loop, the back-to-back `test r,r; je; test r,r` pair at
  the loop-1/loop-2 boundary with the entry `jne` aimed at the second test, loop 2 reloading the flag from its home)
  UNLESS the loop contains a trigger (L2). Straight-line re-tests of the same expression are always merged (p9 s00).
Catalogue (statement put in loop 1's body, `back` local; "kills" = re-test kept; all leave NO instruction except where
noted; p11.cpp c00-c23):
| form | (a) const-prop | (b) var threading | code |
|---|---|---|---|
| `back = 0` (known-equal store), `if (back == 0) back = 0`, `do { back = 0; } while (0)`, `{ int* p = &back; *p = 0; }`, inline `set0(int& r)` / `setp(int*, 0)` | not killed (loop 1 still `jmp top`) | killed (loop 2 keeps `test; jne`) | none |
| `back = flags & 4` (same invariant expression; LICM hoists it) and the same on one path only (`if (h->fl & 2) back = flags & 4`) | killed | killed | none (one `and` before the loop) — wave 25's lever |
| `back = back`, `back \|= 0`, `back &= ~0`, `back ^= 0`, `back * 1`, `back + k - k`, `(int)(unsigned)back`, `k ? back : back`, `{ int& r = back; r = r; }`, `touch(&back)` (inline no-op on the address), `__assume(back == 0)`, `if (0) back = 1;`, reads through `int* p = &back` / `int& r = back` | not killed | not killed | none (byte-identical to the base) |
| `if (back > 5) back = 5` | killed | killed | emits a compare |
So "the original kept a re-test of an unchanged value" means: the tested thing was an expression (or a variable
re-assigned from an expression), never a plain variable with only no-op uses; and if only the NON-constant (loop 2,
`!= 0`) re-test survives, look for a known-equal store of the variable somewhere in the function.

### L2. The jump-threading cleanup that threads expression re-tests is triggered by a materialised `&&`/`||` value in the same loop (p5, p8, p9)
- A bool VALUE built from `&&` / `||` and then branched on — an inline function `return a && b;` / `return a || b;`
  used in an `if` (also `if (!f(h))`, `if (x || f(h))`), or `bool b = a && b; if (b)` — inside a loop makes 8447 thread
  that loop's expression re-tests away (its latch becomes `jmp top`), but no other loop's: a trigger in loop 1 leaves
  loop 2's re-tests (p9 b01/b02), a trigger before the loops or in an earlier loop threads nothing (b03/b04).
- NOT triggers: the same `&&` written directly in the `if` condition (a05, a15), an inline returning a compare,
  `!x`, `x ? g() : 0`, or an if/return chain (a08-a12), an int local from a compare (a13), `k = a && b` / `k = f(h)`
  stored to a global (a04, a16), `int b = 0; if (x) b = g(); if (b)` (a18).
- The non-loop part of a function is not affected the same way: SetTableMusic with an inline `StmCan(cur)` returning
  `!cur && g_47b611`, or an inline `cur || !g_47b611`, compiles byte-identically to HEAD.

### L3. MATCH: TBButtonNextTab 0x43f7a0 (0.883 -> 1.000)
The original's loop-1 bottom re-test, which waves 21-30 could only get with a volatile read, was being threaded
because of the `static inline bool SameWindow(h) { return h->m_buffer && g_tbMouseBuffer && ... == ...; }` helper
(an L2 trigger in both loops). Written as a macro (same expression, expanded in the `if`), the natural form
`while (!(flags & 4)) {..} .. while (flags & 4) {..}` (no `fl` copy, no `flags &= 4` param reuse) keeps every
re-test the original has and gives its exact allocation (0.971). The last 0.03 was loop 2's predecessor walk
`p = list; while (p->m_link != stop) p = p->m_link;` (not a `for (n = list->m_link; ..) p = n;` walk) with
`stop = p;` written BEFORE `if (p == cur) return 0;` (the orig schedules `mov edi,esi` before the `je`).
Lever for other functions: if a loop's re-tests vanish and the loop calls an inline `&&`/`||` bool helper, expand the
helper as a macro (or write the `&&` in the `if`) before trying other spellings. Inline bool helpers with `&&`/`||`
still in src/ (possible candidates, not checked): tbmsg.cpp:352, tbrect.cpp:37, tbpalette.cpp:200, pbmap.cpp:29,
pbintnewgame.cpp:32, pbtimer.cpp:696, pbintcred.cpp:31.

### L4. Negatives this wave
- PBInit_SetTableMusic 0x427fd0 (0.839 =): inline `&&`/`||` helpers for the ON condition: identical; a `bool can =
  !cur && g_47b611;` local is evaluated eagerly before the `on` test (materialised `setcc`-style, 0.641).
- TBBFile::FindChunk 0x44d8b0 (0.978 =): `first:` as an inline `if (n <= 0) {n = 1; count = 0; goto scan;}`, and as a
  `count = n; if (n <= 0) {..} if (count > 0) {reset}` / `if ((count = n) <= 0) .. if (count != 0)` flag join: 0.913
  (laid out inline after the `jle`). HEAD's `if (0)`-parked stand-in stays.
- FollowWire 0x407fc0 (0.910 =): its `more = !(.. || ..)` bool local is an L2-shaped trigger inside the loop, but
  `more = a > b && seg >= 0`, `more = false; if (..) more = true;`, `more = true; if (..) more = false;` and an int
  `more` are all byte-identical to HEAD (G2's loop forms already cover the no-flag spellings).

## Wave 31 – phantom memory references / frame-slot order (agent K; scratchpad/w31_K/)
Tools: `./run.sh cN.py` (gen.py fills tmpl.cpp = the wave-29 p1 edge-loop probe with @PRE@/@LTOP@/@ARM1@/@ARM2@/
@IN1@/@IN2@/@LATCH@/@POST@ hooks, or a per-file `T`; compiles with 8447 + pinball flags; an.py prints per function
which struct home is lower (prev = ebp's home, cur = ebx's) and `same-code` / `ADDONLY+n` / `CODE±n` vs the first
function, slot offsets masked); `python3 dd.py x.s fA fB` = instruction diff; `v.py src/x.cpp ADDR rN.py` = the
w30 variant scorer (now writes a `// FLAGS-FROM:` line, which verify.py requires for scratch copies).

### K1. Catalogue: phantom forms vs. frame-slot order (probe: prev/cur homes, base = cur lower, like GridCheck)
Every form below left the code byte-identical to the base (modulo nothing) AND left the slot order unchanged,
unless stated. "pre" = right after `V prev = first;`, "in" = in the loop before the hit test.
| form (applied to prev) | code | slot |
|---|---|---|
| `(void)prev.z;` pre/in/post, `prev.z = prev.z;` pre/in, `prev = prev;` pre/in | same | no |
| inline `IgnV(prev)` / `IgnP(&prev)` / `IgnR(prev)` / `IgnF(prev.z)` (empty bodies) | same | no |
| inline identity in the test: `Id(prev.z) != 0`, `IdR(prev).z != 0` | same | no |
| `(void)(prev.z * 0.0f)`, `do { (void)prev.z; } while (0)`, `if (0) gi = (int)prev.z`, `if (0) return prev.z` after the loop | same | no |
| dead struct copy `V t = prev; t = cur;`, `V cur = prev;` / `= first;` / `cur.z = prev.z` at the loop top (both arms overwrite) | same | no |
| `if (prev.z != prev.z) {}`, `__assume(prev.z == prev.z)`, `sizeof(prev.z)`, `&prev.z == &prev.z` | same (folded) | no |
| test spelled `((void)prev.z, prev.z != 0) \|\| ..`, `(..) && (1 \|\| prev.z)`, `0 && prev.z \|\| ..` | same | no |
| `const float& rz = prev.z` / `const V* pp = &prev` used in the test | same | no |
| redundant FLOAT re-tests: `prev.z != 0 \|\| cur.z != 0 \|\| prev.z != 0`, `prev.z \|\| prev.z \|\| cur.z`, nested same test, `else if` with the H call duplicated, `h = (..); if (h) h = H(..)`, `h = prev.z != 0; if (!h) h = cur.z != 0;` | same (CSE'd / merged before counting) | no |
| redundant whole-struct stores `prev = cur; prev = cur;`, `V prev = first; prev = first;` | same (removed) | no |
| dead stores on the else / hit paths: `else prev.z = 0.0f;`, `else prev.z = cur.z;`, `if (h) { prev = cur; return 1; }` | same | no |
| latch shapes: `while (prev = cur, *p != 0xffff)`, `while (1) {..; prev = cur; if (*p == 0xffff) break;}`, `goto top` loop | same | no |
| redundant FIELD stores `prev.z = first.z` after `prev = first`, `prev.z = cur.z` after the latch, `first = prev;`, `first.z = prev.z;` | NOT removed: emits a move / reallocates | (flips when it adds a pre-loop prev use) |
| `if (&prev == 0) return ..` | NOT folded: `lea; test; jne` + a return block | flips (the lea is a memory ref) |
| the prev.z test duplicated into both cur arms (`goto call`) | not cross-jumped: the scheduler pulls each arm's loads into the fld/fcomp sequence, so the tails differ | flips (real ref) |
So: 8447 drops every no-code use of a struct field before frame layout; unlike `r = 1` under `if (r == 1)` (ints,
wave 30) there is no known-value store for float fields (it never eliminates field-wise redundant copies at all, so
the trick can't exist for them), and float re-tests are CSE'd early. The only no-code slot lever remains a
cross-jumped duplicate (wave 26 hit exit) — and it needs duplicate blocks whose scheduled tails are identical.

### K2. I1 refined: what counts for the order of two scalar-replaced struct homes
- In-loop extra flds, m on prev and n on cur (any order, any position in the body): prev lower iff m > n; m = n
  -> cur lower (the base tie). Clean add-only probes (c4.py p2c0/c0p2/p0c2): the test order inside the body does
  NOT break the tie, so "later last ref -> higher" is not the in-loop tie-breaker either.
- Register-level references DO count, before the loop: `g[0].z = prev.z;` (or `.x`/`.y`) right after
  `V prev = first;`, compiled `mov eax,ebp; mov [esi+8],eax` with no home access, flips the tie (c6/c8/c14).
  Weight 1 against one in-loop cur fld: pre ref + cur fld -> cur lower, 2 pre refs + cur fld -> prev lower. The
  same register-level ref AFTER the loop does not flip (c7 post_pz/post_px), nor do 3 extra in-loop by-value
  pushes of prev (`H3(prev, cur, prev)`, wave-29 p6 w2). So I1's "register-level refs do not count" holds for
  in-loop and post-loop uses only; the model behind the pre-loop exception is open (one hypothesis: the home
  belongs to the web that is live into the loop, and only refs of the pre-loop part of that web are counted
  separately from the loop's memory refs).
- Struct-level: refs of ANY field (x, y in caller-saved registers, z in ebp) count for the struct's 12-byte home.
- Consequence for GridCheck 0x407740: the original's prev needs one extra reference BEFORE the edge loop (or in it
  as a memory ref) that leaves no instruction. The real pre-loop code (`lea eax,verts[*poly]; mov ecx,eax`; prev
  from [eax], first from [ecx]) has two load sequences, i.e. both are loaded from verts rather than copied.

### K3. GridCheck 0x407740 trials (all in the real function, 0.956 = HEAD unless noted)
`Vec3 prev = verts[*poly];` (CSE'd with first's load: identical bytes), `= verts[*p]`, `prev` declared before
`p = poly`, `else prev = cur;` after the hit test, `if (h != false)`, `prev = *(&cur)`, `if (!h) { prev = cur;
continue; }`: 0.956. `first = prev;` after `Vec3 prev = first;` (before or after `p = poly`) 0.939 (= wave-30
`Vec3 prev = verts[*poly]; Vec3 first = prev;`: first's stores then come from prev's registers; homes unchanged),
`first.z = prev.z` 0.943, `if (&prev == 0) return false;` 0.935, pre-loop `g_curBall->m_hitVert.z = prev.z` 0.874.
No source change. Next step: a pre-loop prev use that compiles to an instruction already present (the home store
`mov [prev.z home],ebp` and the [eax] loads are the only pre-loop instructions touching prev).

## Wave 31 – phantom REGISTER-priority references (agent J; probes scratchpad/w31_J/)
Tools: `python3 cat.py [scalar|field]` (catalogue: one probe function per form, a/b C1 tie where a wins esi by
being referenced first; prints b's register and whether the code differs from the base), `t2.py` (same forms
standalone, no neighbouring test), `t3.py` (dead vs live known stores), `rv.py src/x.cpp 0xADDR vars.py` (menus30
scorer + `PRE=` helper text), `sw.py` (w30_tba scorer), mq*.py / hs*.py = the marquee / Hash batches.

### J1. Catalogue: what adds a C1 priority reference without emitting code (8447 /O2; scalar local = struct field)
Probe: `int a = g1(), b = g2(); ext(a); ext(b); if (a == 7) ext(0); <FORM>; ext(a); ext(b);` (a tie, a wins esi).
"counts" = b takes esi. "adjacent" = FORM follows/contains the existing `if (b == 7) ext(1);`; "alone" = no b test near.
Columns (b) frame slot / (c) threading: see agents K / L; here only (a) priority and (d) code.

| form (for b) | counts | code |
|---|---|---|
| real extra use `ext(b)` | yes | +2 insns |
| `if (b == 7) { b = 7; ...}` (store first or last in the arm) | YES | none |
| `if (b != 7) ; else { b = 7; ... }` | YES | none |
| `switch (b) { case 7: b = 7; ... }` | YES | none |
| `if (b == 7) ext(1); if (b == 7) b = 7;` (second test threaded into the first) | YES | none |
| `b = (b == 7) ? 7 : b;` / `b = (b != 7) ? b : 7;` adjacent to a b == 7 test | YES | none |
| the same two forms ALONE, K != 0 | yes | `cmp; jne +0` (3-4 bytes) |
| `b = (b == 0) ? 0 : b;` (K = 0) | no (folded to `b` by the front end) | none |
| `if (b == 0) b = 0;` alone (wave 30 marquee lead) | yes | `test; jne +0` |
| known store whose variable is DEAD after it (`if (b == 7) { b = 7; return; }`) | no (DSE first) | none |
| `b = b`, `(void)b`, `b \|= 0`, `&= ~0`, `+= 0`, `*= 1`, `^= 0`, `-(-b)`, `b ? b : b`, `(b, b)`, `else b = b` | no | none |
| `if (b == 7 && b == 7)`, nested re-test, `b == b`, `if (b >= 0)` inside `b == 7` | no (CSE / folded tests) | none |
| `if (b == 7) { if (b > 100) b = 100; }` (clamp with known bounds) | no | none |
| `if (0) ext(b)`, `if (0) b = 3`, `do {..} while (0)`, `for (k = 0; k < 0; k++) b = b`, `while (b != b)` | no | none |
| `__assume(b == 7)` inside the arm, `__assume(b >= 0)` | no | none |
| `int& r = b` (r used instead of b, or `r = r`) | no | none |
| inline `ign(&b)`, `ignv(b)`, `ignr(b)` that drop their argument | no | none |
| `int c = b; (void)c;` / `c = c;` dead copies; copy round trips `int r = row; ...; row = r;` | no | none |
| `ext(b - 6)` / `ext(b == 7)` inside `b == 7` (value use substituted) | no | none |
| `1 + b - b`, `b * 0`, `b += sx - sx`, `b ^= sx ^ sx`, `sx < 0 ? b : b`, `Id(b)` inline | no | none |
| casts `(unsigned)b`, `(long)b` as an argument | no | none |

Rule: the only code-free extra reference is a STORE of a constant that the variable is already known to hold on
that edge because of a compare on the same variable (`cmp/test reg; je/jne`). The front end and the pre-RA
optimiser do not use branch facts, so the store survives to register allocation and is counted (def + constant
use); the post-allocation peephole then deletes `mov reg,K` where reg is known to be K (the same pass that turns
`mov [m],0` into `mov [m],cl` after `test cl,cl`, wave 26 SetTableMusic note). The compare is only free when the
program already has it (same arm, or a second identical `if` that jump threading folds into the first); written
on its own it leaves `cmp/test; jne +0`. The variable must be live after the store (a dead store is removed
before counting). Every algebraic identity, cast, alias, dead copy or unreachable use is folded before counting.

### J2. Several identical statements in mutually exclusive SEPARATE ifs count once each (Hash, +0.022)
- `if (c == A) v = e; if (c == B) v = e; if (c == C) v = e;` (exclusive tests on one value: threaded and the three
  `v = e` blocks cross-jumped back into ONE block, same layout as the `||` form) gives v three C1 references
  (each loop-weighted); `if (A || B || C) v = e;`, `else if` chains and `switch` cases are merged in the IR first
  (D1 sinking) and count once. This is C1's "merged code may have been several statements" with a concrete,
  natural spelling, usable when a variable must be lifted above an IV / another callee-saved candidate.
- TBVolume::Hash 0x432450 0.945 -> 0.967: the three-`if` strip loop lifts `name` to esi; the hash loop then
  compiles byte-identical to the original (x in edi, the weights-buf difference IV `sub ebx,ecx; add ebx,0x140`
  in this's register, from the ORDINARY `w`/`b` two-pointer form, no `d` local needed). Left: with three
  `p + 1` expressions the strip loop strength-reduces p + 1 instead of p (`lea ecx,[esi+1]` at entry, `mov esi,ecx;
  mov al,[ecx]` vs orig `mov ecx,esi` ... `lea esi,[ecx+1]; mov al,[ecx+1]`). Two-copy forms keep the p IV but are
  not cross-jumped (`'\\'` then `':' || '|'`: 0.957, only the `jne; lea; jmp` arm differs) or lose the map
  (`'\\' || ':'` then `'|'` 0.914, `'\\' || '|'` 0.909, else-if mixes 0.879-0.884, `!(.. && ..)` 0.957);
  `name = p; name++;` per arm, `q = p + 1` temp, `&p[1]`, for-loop, `++p`: identical to three ifs (0.967);
  post-increment scans (`ch = *p++; name = p`) 0.849-0.901; the wave-30 `d` local + three ifs 0.895.

### J3. Diagnoses (no code-free form found)
- UpdateMainMarquee 0x40e2b0 / UpdateScoreMarquee 0x40bb10: by J1 a code-free extra row reference needs an
  existing compare on row in the inner loop, and the inner loop has none (sx >= 0, sx < w, GetPixel, col). So the
  wave-30 `if (row == 0) row = 0;` cannot be made code-free; the original's extra weight is something else.
  Position check (end of inner body): row K=0 0.918, K=1 0.914 (same map, 1 byte longer test), py 0.882, w 0.756,
  h 0.805, col 0.776, px 0.751, sx 0.906 — only row works. No effect (0.906) from: `row < h` / `row >= 0` added to
  the pixel test (0.811-0.818, code), `row = (row == 1) ? 1 : row` (0.739, code), copies `int sy = row` / round
  trips / inline `Keep(int&)` / `Id(row)` / `row += sx - sx` / `row ^= sx ^ sx` (all 0.906), casts of the GetPixel
  argument (`(short)`/`(char)` 0.874, `(unsigned short)` 0.855, `(unsigned)`/`(long)` 0.906), `col < 0x194 && row
  < h` (0.811), w/h in a struct/array/TBPoint/TBRect local (0.906 / 0.707 / 0.669), split/continue/bool forms of
  the pixel test (0.906; `bool on = false; if (..) on = GetPixel` 0.819).
- TBIListBox::Update 0x4541f0: the original's ebx = 0 serves `cmp m_count,0` twice, `push 0` in the
  ModifyItemState loop and `cmp m_columns.m_count,0` (ours `test eax,eax` / `push 0`), then ebx becomes col (copy
  `mov ebx,ecx` of a -1 temp; ours coalesces -1 into col's ebx). By J1 a phantom 0 use needs a LOCAL tested against
  0 in the head; there is none (all tests are on members), so the head's extra zero uses are not phantom stores.
  A 70-line probe of the head (scratchpad/w31_J/lb.py) did not reproduce the zero register either (2 extra dword
  stores of 0 drop ebx altogether). Open.

## Wave 32 notes (physics; all negative, no src change; scratchpad/w32_physics/ v.py = w31_K variant scorer with
## FLAGS-FROM per file, `./dd.sh vars.py name src/x.cpp 0xADDR` = diff of one variant; nf1-5.py, gb1.py)
- NewFlipper 0x404830 (equiv 0.943 =): the two residues are coupled. Every form that makes the `m_tipC.r = 140` store
  come out f-relative (`mov [ebp+0x38]`, the original's form) - r via f at any position, fresh `pc`/`tp`/`float*`
  pointers for the px/tx reads, the separate-if baseFrame forms below - also moves the whole caller-saved picture one
  rotation: tc's lea is scheduled late and lands in edx, n (g_numFlippers) takes eax, c.y/isLeft eax/ecx (orig: tc
  eax early, n ecx, c.y ecx, isLeft edx). Holds even with tc kept a 3-use cross-block web exactly like the original
  (c.x store + tx read + m_curTipC copy source via tc, r via f: 0.930); with c.y also via tc it is 0.943 but with a
  different, larger residue (restAngle push/frame slots), not an improvement. J1 does not apply (no compare on tc;
  n outranks tc by raw count in both, so the HEAD tc=eax is not a plain priority win - I2-type interference).
  J2-style separate exclusive ifs for the m_baseFrame arms (`if (left) {..} if (!left) {..}`: byte-identical 0.943;
  `if (n & 1) .. if (!(n & 1)) ..` inside the else, or a 3-if chain: 0.888-0.897) do not stop the px load from being
  hoisted above the join's store: the store is still sunk into one block before scheduling.
- GridCheckBall 0x4071b0 (0.913 =): L2 triggers in the loop (inline `&&`/`||` helpers for the m_active/m_70 exit, the
  da/db front test, the header test, a `bool` local): all 0.913 identical. There are no re-tests to thread; the
  residue stays D3's shared reload block / latch placement.
- FollowWire 0x407fc0 (0.910 =): J1 has nothing to work with: the register loser is p1.y (orig ebx, ours a frame
  home) against the loop-carried `&b->m_pos` CSE temp (ours edx; orig rematerialises `lea eax,[esi+0xc]` per block
  because its eax copy dies at `fnstsw ax`), and p1.y has no compare that a known-value store could sit under. The
  m_wireDir re-test is already a register re-test (`test cl,cl` twice) in both. L4's flag forms not repeated.
- GridCheck 0x407740 (equiv 0.956 =): K3 covered the K2 lever; no compare on prev/cur fields (floats, K1: no
  known-value store exists for float fields), so J1 cannot add the missing pre-loop prev reference. Not re-run.

## Wave 32 notes (menus; all negative, no src change; scratchpad/menus32/*.py via rv.py = menus30 scorer)
- L2/G3, PBPlunger_Update 0x42b300 (0.857 =): `pressed = g_serveAllowed && g_btnLaunch` is a materialised `&&`
  but not in a loop, so no L2 trigger applies. Forced arm + separate `if (!pressed && !g_48947c) return;` after
  it (join form, both store orders), nested `if (!pressed) { if (!g) return; }`, `if/else` instead of the `&&`
  bool, `else if (pressed || g) {} else return;`, `else { if (pressed) goto go; if (!g) return; } go:`,
  `!(pressed || g)`, `do { if (pressed) break; if (!g) return; } while (0)`, `else if (!pressed) { if (!g)
  return; goto rel; }` with `rel:` in the release arm, and re-spelling the join's / else-arm's g_48947c test
  (`& 0xff`, `*&g`, `== 0`, `(int)g == 0`, `g ? false : true`): all byte-identical 0.857 (`if (g) goto rel;
  return;` 0.838, `else if (pressed) {} else if (g) goto rel; else return;` 0.704, `pressed ? false : !g` 0.793).
  So every spelling reaches the same IR before G3's early threading; the original's late (post-layout) threading
  of T2 needs something else. pbinetscore.cpp has no inline `&&`/`||` helper.
- Exchange 0x430550 (0.996 =): the def `size = 4` gives the original's whole-spill (bottom home) iff size is live
  across the SECOND `new` (def after `if (!data) return -2;` or after the first memset: 0.996, same early store);
  def after the second memset / replySize / `p = data` / `p += 4`: 0.905-0.913 (live-range split, size in edi).
  volatile late def + `{ int s = size; size = s + n*0x42; }` (0.933): slot, store and loads exactly right, only
  `in`/n swap ebp<->ebx and n is loaded via ecx; decl orders of g/k/n, `unsigned n`, `(n = counts[g]) > 0`,
  `--n != 0` don't move it (0.927-0.933). No J1 store is available (n/in have no equality compare with n live
  after it). permute --regs 60 s: nothing.
- IntroAnim2 0x411b90 (0.796 =): `goto`-free `while (1) { if (!TBEndDialog()) break; ..}` 0.786; frame declared at
  function scope (before or after skip/last) 0.796. Facts for the next agent: the original keeps pal ([esp+0x10]),
  skip, t, frames and frame in memory and never touches ebx (ebp pushed late, shrink-wrapped); its edi is the 0
  constant (Draw(0,0,0,0), PBFadeScreen 0.0f pushes) and then last (`or edi,-1`), and the two EH -1 states are
  immediates. Everything follows from the allocator having one callee-saved register fewer (y-off note, BRIEF).
- Marquees 0x40e2b0 / 0x40bb10 (0.906 / 0.902 =): no equality compare on row or py exists in the inner loop, so
  neither J1 nor J2 (no existing mutually exclusive tests around GetPixel/Plot) has a code-free form; permute
  --regs 60 s on both: nothing. The wave-30 `if (row == 0) row = 0;` (0.918 / 0.914, leaves `test; jne +0`)
  remains the only gain and is still not adopted (a fake instruction).

## Wave 32 notes (toolbox_a; all negative, no src change; scratchpad/w32_tba/: rv.py = w31_J scorer, fv.py src ADDR
## 'sig-prefix' f*.cpp = whole-function replacement scorer, uf/*.cpp = UpdateFrame rewrites, h*.py Hash, d1.py DrawString)
- TBVolume::Hash 0x432450 (0.967 =): residue is only the strip loop's IV (ours strength-reduces p + 1, orig keeps p and
  writes `lea esi,[ecx+1]` / `mov al,[ecx+1]`). Name needs the three J2 copies to win esi (J1 has no free compare on
  name: its only compares are `!name` tests whose taken edge returns), and the three `p + 1` copies are what make p + 1
  the IV. Every spelling of p + 1 in one/two of the copies is canonicalised to the same IR (`1 + p`, `p - -1`, `&1[p]`,
  int/unsigned/char-pointer casts, `(p + 2) - 1`: 25 mixes, all 0.967); `char ch = *p` local 0.912/0.967, guarded
  do-while `*++p`, `p += 1`, `++p`, for-loop: 0.967; index loop 0.910; `q = p++` 0.800; `if (!p[1]) break;` 0.947.
- TBIPushButton::UpdateFrame 0x440c70 (0.817 =): no loops, so L/K2 do not apply; J1 cannot help because the swapped
  values (orig span esi / step edi / m_firstFrame ebp vs ours step esi / first edi / span ebp) have no constant
  compares. Faithful rewrite from the original's instruction order (uf/f1.cpp: `first` local, `b = step + first`
  stored early at 0x1c, `style & 2` inline, lo = b, isPush && s8) 0.744: style is then copy-propagated as a memory
  value (`test byte [ecx+0x84],2`, style reloaded into ebx). Adding a `s2 = style & 2` local (uf/g6.cpp, 0.784) gives
  the original's head exactly up to the m_70 block (style edx, first ebp, step edi, `lea eax,[edi+ebp]` b) but `a`
  takes esi and span goes to memory; orig keeps a in memory with ebx = a only in the `!(style & 0x10)` region (loaded
  at the join from both preds, `mov eax,[a]` again in the 0x10 region where ebx is lo) and `m_frame = a + hot` there
  cross-jumped into the `m_frame = lo` store. So the original allocated a per region; no source form found. g6 +
  order/decl variants 0.719-0.784, --regs 60 s on g6 (1928) best 0.797; t = a copies are copy-propagated. HEAD stays.
- TBFont::DrawString 0x436200 (0.963 =): J1 stores under the loop's existing `bpp == 1` tests (one/both blits): identical;
  sy before gy in the oy arm 0.951. Residue unchanged (y-clip temps: orig clip.h ebx / clip.y eax / gy+h in place).
- TBEditNotify 0x44f780 (0.973): not worked (dead-lea residue, outside J/K/L; no loop, no tie).
- L3's tbmsg.cpp:352 TBKeyDown helper: every function in tbmsg.cpp already matches; nothing to do.

## Wave 32 notes (io_core; scratchpad/w32_io/: rv.py = w31_J scorer writing a FLAGS-FROM line, id.py src ADDR = address-free instruction diff, sp*.py Stream::Play / dp*.py Direct::Play variants)
- C1/C4, MATCHED REGION (TBSoundDeviceDirect::Play 0x44b0b0, 0.919 -> 0.938 with the B1 item below): the freq clamp
  `if (freq) { if (freq <= 100) freq = 100; else if (freq >= 100000) freq = 100000; }` + `SetFrequency(freq)` put freq
  in eax and the `ch->buf` temp in ecx (orig: freq ecx, buf eax). Re-assigning the param makes it a multi-def web that
  wins eax; a copy local `int f = freq` gets ecx but leaves `mov eax,[freq]; test; mov ecx,eax`; an if/else chain into
  a never-reassigned f needs an explicit `else f = 0` (`jmp; xor ecx,ecx`). ONE conditional expression as the call
  argument, `!freq ? 0 : freq <= 100 ? 100 : freq >= 100000 ? 100000 : freq`, gives the original's code exactly
  (`freq ? (..) : 0`, a TBClampFreq inline, `int f = ?:` local: 0.935, one branch sense off). Lever: when a clamped
  parameter lands in the wrong scratch register and the original never stores it, the clamp was an expression, not
  assignments to the parameter.
- B1 (Direct::Play): HEAD's `TBSoundChannel* c = &g[i]` loop with ONE idx kept the IV based on +0x4c (priority). The
  redundant `&& c->sample >= 0` alone does nothing there (0.936 =); together with a named `int pr = c->priority;`
  (`if (pr <= minp && c->sample >= 0) { best = c; minp = pr; idx = i; }`) the base flips to +0x48 (`cmp word [eax],0;
  mov edx,[eax+4]`) as in the original. Index form `g[i].priority <= minp && g[i].sample >= 0` (no c, no pr) works too.
  So the stand-in needs the priority read to be a separate statement / CSE'd reference, not a pointer-local field read
  in the same condition. A separate bestIdx on top of this still spills `this` (0.823, 3 forms incl. `= flags`).
- C1 is NOT the mechanism of Stream::Play 0x44c950's i/pr swap (i esi, pr ecx; orig i ecx, pr esi). Probes with REAL
  extra uses (`g_probe = i` in the steal arm, in the break arm, `g_probe = pr`, `g_probe = minp`) leave i in esi: i is
  coalesced with ch (`idx = i; ch = &g[i];` — i dies at ch's def, ch's esi is offered to i). Swapping the break arm to
  `ch = &g[i]; idx = i;` (i live past ch's def) puts i in ecx and the break arm then matches the original byte for byte
  (`lea esi,[ecx+ecx*4]; mov [esp+14],ecx`), but pr takes edx and minp coalesces with prio's ebp (prio reloaded from
  memory for `minp < prio`), best/bestIdx swap ebx/edi: 0.950 < 0.956. On that base, minp position (top/late/first/
  last decl), int minp, no pr, pr block-local, 3 steal-arm orders, flipped `prio > minp`: 0.947-0.951. --regs 60 s
  from the ch-first file returned to HEAD's order. Open: the original has i > minp > pr AND minp not coalesced with
  prio; a copy-coalescing decision, not a reference count. J1 has no candidate here (no compare of i, minp or pr
  against a constant).
- Negative/diagnosis only: FindChunk 0x44d8b0 (0.978, B2 `first:` placement; no register residue, J/K/L have no
  target), SetTableMusic 0x427fd0 (0.839, mid-exit layout E3/G4; the OFF arm's `mov [g_4893ec],cl` vs orig
  `mov ecx,d; mov [g],0` is a consequence of d taking eax, not a J1 tie; L4 already covered), NewGame 0x425a40 (0.866,
  scheduler position of one `p->f88 = 0` store; no register/threading residue).

## Wave 33 notes (agent N, one-residue functions; all negative, no src change; scratchpad/w33_N/: rv.py = w32 scorer,
## fc*.py FindChunk, h*.py Hash, e*.py Exchange variant lists)
- TBVolume::Hash 0x432450 (0.967 =), lead: the strip loop's IV and the hash loop's x/d registers come from DIFFERENT
  source features, and no single form so far has both. `||` form (1 copy): strip loop byte-identical (p IV, `lea
  esi,[ecx+1]`, `mov al,[ecx+1]`) but x takes this's ebx and d edi (0.945). Three ifs / switch with separate cases
  (3 copies; `sw2` = `if ('\\')` + `switch { case ':': case '|': }` is byte-identical to HEAD): hash loop exact,
  strip IV becomes p + 1 (0.967). TWO copies, `if (*p == '\\') name = p + 1; if (*p == ':' || *p == '|') name = p + 1;`
  (also as `goto sep` into the '|' arm, inline `IsSep(p)` helper, `bool s = ..`): p IV AND the whole hash loop exact;
  the only residue is that the '\\' arm's edge is threaded past the ':' test but NOT past the '|' test (`jne; lea
  esi,[ecx+1]; jmp <cmp al,'|'>`), so the two copies are not cross-jumped (0.957). A `char ch = *p` local makes the
  arms fold early (branch-fact const-prop, L1 (a)) -> merged but back to the p + 1 IV and the x/d swap (0.912).
  So the open question is now a THREADING one: what makes the second hop (known '\\' => not '|') happen with only
  two `name = p + 1` copies. Orders `'|' || ':'` 0.952, `('\\' || ':')` + '|' 0.891-0.914, else-if mixes <= 0.945;
  load spellings (`(unsigned char*)`, `(signed char*)`, `(int)*p != 0`) canonical (0.967); `else if (!*p) break;`,
  `if (*p) p++;`, a re-test at the top, `p += *p != 0`: 0.850-0.942.
- TBBFile::FindChunk 0x44d8b0 (0.978 =): the orig's placement of `first:` (after the first `jmp`-ending block that
  follows the `jle`, i.e. the level-up block) is exactly G3's deferral of a THREADED edge; our goto block is a plain
  source block, so every placement of it is RPO: bare labels (after the level-up `continue`, inside the plain-chunk
  arm) go inline after the `jle` (0.913), `if (0)` parks at the top of the for / while body or after the plain arm go
  to the function end (0.976). goto-based inner loops (level-up `goto up`, whole inner loop as gotos) are rotated
  (0.848-0.918). Flag/expression joins (`count = n > 0 ? n : 0; if (n <= 0) n = 1; if (!count) goto scan;`,
  `count = 0; if (n > 0) count = n; else n = 1;`, a member store `m_rd.index = count` in the test, a second
  TBStrNCmp test): 0.877-0.916 (local tests fold before threading, G3/G4). Needs a re-test of MEMORY on the n <= 0
  path whose arm is dead only after threading; none found.
- PBWonScores::Exchange 0x430550 (0.996 =), diagnosis: in the original the outer request loop leaves edi FREE at the
  outer level (iv and g are memory homes cached only inside the body: `mov edi,[1c]; add edi,0x1e0; mov [1c],edi`),
  yet size is not enregistered there. Our late def makes size win edi at the outer level and pushes iv to a home
  (0x10) with a separate 0x24 spill slot for size around the inner loop. So the original's size was allocated
  (spilled) at a level where it interfered with an edi use, i.e. its live range crossed a pinned-edi point (the
  rep stos of the second memset / the counts loop's edi temp: exactly what our early def does). Negative: a variable
  REUSED as size (first loop's k or g as `size`): separate webs, 0.913-0.915; late size as short / unsigned short /
  unsigned / long 0.913, __int64 0.953, float/double 0.887-0.891; a `char* f = &..m_1c` (or `short*`) user pointer
  stepped by the record size is canonicalised to the k-indexed IV (0.913); a `PBWonScore* sc` per-row pointer with
  `sc++` 0.863.

## Wave 33 notes (agent O, register residues; all negative, no src change; scratchpad/w33_O/: rv.py = w32_io scorer
## (function text), rvw.py = same with replacements over the WHOLE file (macros), rep.sh DIR ADDR = score + nd (address-free
## differing-insn count via nd.sh) + DrawSpans loop-1 first temp per variant; sd*.py DrawSpans, sp*.py Stream::Play, ed*.py TBEditNotify)
- TBBuffer::DrawSpans 0x447180 (0.965 =), NEW DIAGNOSIS of the fast-path loop-1 rotation (orig `mov ecx,ebp` / x1 in ax / arg
  load hoisted, ours `mov eax,ebp` / cx): it is decided by the ORDER OF THE FAST-PATH `&&` TESTS, not by anything in the loop or its
  setup. All 24 orders of `x >= 0`, `y >= 0`, `d->w + x < r.right`, `d->h + y < r.bottom` (sd5.py): every order whose first
  conjunct is the y test or the h compare gives the original's loop 1 byte for byte (and nd 125 -> 93-99), every order starting
  with x or w keeps ours (nd 125-141). But in the y-first orders the y web in the test block moves eax -> edx (orig: x first, y eax)
  and one clipped-loop block gets worse, so the score drops (best yxwh 0.953 < 0.965). So the original has x-first code with the
  allocation of a y-first IR. Not from a y reference before the test (`int y0 = y` / `int& y0 = y` at the top or before the
  img test, `(void)y`, `y = y`: byte-identical) nor from test spellings (`!(x < 0)`, `!(.. || ..)`, `y + d->h`, `r.bottom >`,
  extra `&& y >= 0` / `&& 1`, regrouping: identical or worse). Deletion check: removing the x test, or replacing r.right/r.bottom by
  constants, or a volatile r.bottom read also gives loop 1 = ecx (all with the y-edx test block). Deleting pc/n/offA (loop setup)
  or changing the body (dst local, x-term first, s declared then assigned) never moves loop 1. Open: a form whose layout tests x
  first while the y conjunct is the first in the IR (or that gives the y-first allocation another way).
- TBSoundDeviceDirectStream::Play 0x44c950 (0.956 =): in the original, pr SHARES esi with ch (disjoint webs), i is ecx, minp edx,
  prio keeps ebp across the loop. In the wave-32 ch-first variant (`ch = &g[i]; idx = i;`, i ecx) esi is UNUSED inside the loop,
  i.e. ours drops prio's register web (minp loaded straight from prio's slot into ebp, post-loop `cmp ebp,[prio]`) although a
  register is free: so the loss is not a lack of registers but pr outranking minp (pr edx). ch's init position is irrelevant:
  `for (i = 0; ; i++) { if (i >= N) { ch = 0; break; } ..}` (no ch = 0 before the loop) is byte-identical to the ch-first file.
  Also identical / worse: `ch = &g[idx]`, `ch = g + i`, goto-found block (0.942), idx folded into i with a j cache loop (0.944,
  same pr edx / minp ebp map), J2 two exclusive ifs (`pr < minp` / `pr == minp`, both arm orders, both break orders: 0.941-0.951),
  steal-arm order best/minp/bestIdx (= orig instruction order) on both break orders (0.950 / 0.956).
- TBSoundDeviceDirect::Play 0x44b0b0 (0.938 =): the permuter's best (62.1 -> 61.6) is `IDirectSoundBuffer* b` at function scope
  (byte-identical alone, both positions) plus two `(void)ch->lock` reads of a VOLATILE member (unfaithful extra reads, 0.939).
  Nothing to keep. Same loop mystery as Stream::Play (pr esi = ch's register, i ecx) plus the dead `mov ebp,[flags slot]`:
  consistent with an uninitialised bestIdx whose never-stored home was packed onto the flags slot (a home with no stores
  conflicts with nothing), i.e. the original had a bestIdx variable; wave 24/32 showed that form spills `this` in ours.
- TBEditNotify 0x44f780 (0.973 =), dead `lea edx` (ed1/ed2.py, macro edits via rvw.py): binding the address to an unnamed
  temporary (`TBIColor* const& q = &pal->rgb[f]`, `*(TBIColor* const&)&..`), `const TBIColor& cr = pal->rgb[f]; c = cr;`,
  `*&pal->rgb[f]`: byte-identical to HEAD (lea folded). Second uses (`c.r/c.g/c.b/c.a = ..` after the copy, through q, a
  reference or the plain expression, f or f0 index): 0.965-0.971, value moves to edx and no lea. Orig's order is LOAD then
  lea, so the lea was not the copy's source pointer folded by a peephole before the load in IR order (or the scheduler moved it).

## Wave 33 notes (agent M, permuter near misses; scratchpad/w33_M/: rv.py = w32 scorer, dd.sh file addr = non-reloc
## differing lines only, sig.py addr regex names.. = our insns matching a regex per variant (groups variant outcomes),
## nf*.py NewFlipper, fd*.py DrawString, vd*.py vDraw)
- NewFlipper 0x404830 (equiv 0.943 -> MATCH). The permuter best (0.952) was one behaviour-identical hunk: the order of the
  reads after the m_baseFrame join. 840 orders of the r/px/py/tx/ty/r2-store/d statements (nf4.py) plateau at 0.952 in
  two DIFFERENT residue shapes; grouping the variants by the compiled copy sequence (sig.py) showed 14 orders (r read
  first, then px, py, tx; e.g. `r, px, py, tx, r2=`) whose copies are the original's exactly (store, px edx, tx edx, r/py/ty
  ecx) - score is blind to it, the residue-shape grouping is not. Then the coupled r-store residue (waves 18-32: `f->m_tipC.r`
  via f always shifted tc's lea late and gave n eax): on the new base, r via f right after c.y + the m_baseFrame choice as
  `if (left) {..} else if (n & 1) base = n*7 - 7; else base = n*7;` (instead of `?:` in the else arm) + EITHER `tx = tc->c.x`
  OR `m_curTipC = *tc` (one extra tc reference, not both: 0.948) = match (nf7.py, 4/120). Ablations on the match: ternary
  else arm 0.861, old read order 0.946, r store after isLeft 0.952. So: (1) when a score plateau hides two residue shapes,
  group variants by the compiled instruction sequence of the residue block, not by score; (2) the `?:` -> else-if rewrite
  of a two-store select changed which of n / the tc pointer outranked the other (wave-11 slot-chain idiom applied to the
  m_baseFrame select as well); (3) "every f-relative store of X shifts the registers" was base-dependent: re-test old dead
  ends after an unrelated residue is fixed.
- TBFont::DrawString 0x436200 (wip 0.963 =): permuter best hunk 1 (`gy + clip.y < h + clip.h`) is NOT equivalent; hunk 2
  (oy-arm order, `-oy + clip.y`) is: all 3 test spellings x 3 h-assignment spellings x 6 arm orders x 2 sy spellings
  (fd1.py, 108) <= 0.963. The residue stays the gy value carried in eax across the `gy < clip.y` join (orig reloads [gy]
  for `pitch * gy`), which pushes clip.y to ebx. No effect: `(void)&gy`, `*(int*)&gy = clip.y`, `*&gy` at dst, `int& gy`,
  `int* pgy` for dst, gy as a 1-element array, a cy local in the arm (all byte-identical); volatile store / dst read / test
  read 0.951 / 0.911 / 0.959 (diagnostic only).
- TBIListBox::Update 0x4541f0 (wip 0.865 =): permuter best's only hunk is `unsigned int nw` with the `nw < 0` test kept,
  i.e. it removes the original's `jns` branch (not equivalent; the original has the test). Not worked further.
- TBIListBox::vDraw 0x4548b0 (equiv 0.991 =): residue (a) the r/clip zero-init store order (orig stores clip's 4 zeros
  first), (b) m_drawn++ temp edx (orig ecx). (a) clip declared/zeroed first flips the later r.m_w + r.m_x / clip sums (C4,
  0.967 for all 24 chained r inits, 24 chained clip inits, (void) of each r field after the copy); `TBIListRect r;
  (void)r.m_x; (void)r.m_y; RECT clip = {0,0,0,0}; r.m_x = 0; ..` (no-code early reference of r's fields BEFORE clip's
  zeros, wave-22 C4 dead-definition rule) gives the original's store order AND keeps the sums: (a) gone, score still 0.991
  (any subset containing x+y, y+w, x+h or w+h; 18/31). Not adopted: reads uninitialised fields and does not move the score.
  (b) `++`, `+= 1`, `= m_drawn + 1`, `self->`, for-increment / goto / continue / if-else loop shapes, named ih / k / dn
  locals: identical; `int&` 0.967; volatile read of m_drawn still gets edx (so ecx is not free there in ours) and moves the
  post-loop temps (0.983). The permuter best (st at function scope) is byte-identical to HEAD.

## Wave 34 notes (agent Q, Hash two-copy lead; scratchpad/w34_Q/: rv.py = w33_N scorer, a2.py / a3.py variant lists)
- TBVolume::Hash 0x432450 0.967 -> MATCH. The strip-loop test `if (*p == '\\' ? true : (*p == ':' || *p == '|'))
  name = p + 1;` (ONE `name = p + 1`) gives the original byte for byte: p stays the IV (`lea esi,[ecx+1]`,
  `mov al,[ecx+1]`), the three compares share one arm, and the hash loop keeps the J2 allocation (x edi, the
  weights-buf difference IV in this's ebx). So the J2 diagnosis ("name needs three statement copies") was one way to
  get name's priority, not the original's: the `?:` condition (G3: a `?:` condition stops the early threading/sinking)
  gives the same allocation with the `||` block layout. Spellings that also match: `? 1 :`, `*p != '\\' ? (.. || ..)
  : true`. Not: nested `?:` for ':' (0.945), `('\\' || ':') ? true : '|'` (0.885), `'\\' || (':' ? true : '|')`
  (0.945). Two-copy forms tried this wave (all < HEAD): statements swapped (`':' || '|'` first) 0.909, full switch
  with two arms 0.901, `continue` / `goto next` after the '\\' arm 0.945, `else if` for '|' 0.879, nested
  `if (!= '\\') {..} else` 0.945, `!(!= && !=)` 0.957 (= the two-copy form). Lever: when a separator/char-class test
  is between a one-statement `||` form (right layout) and several statements (right registers), try a `?:` condition.

## Wave 34 notes (agent R, EH state / truncation; all negative, no src change; scratchpad/w34_R/: rv.py = menus32 scorer,
## fv.py = w32_tba whole-function scorer, fi.py ADDR = dump a FuncInfo's unwind map, sd.sh = compact side-by-side,
## pfx.py file addr = first mismatch with esp offsets / branch targets / frame size masked (for truncation tests))
- EH check, IntroAnim2 0x411b90 (0.796 =): FuncInfo 0x46a128 has exactly 2 unwind states (0/1 = the two `new`
  cleanups, both parent -1, no try blocks), and the original's state stores (0 / -1 / 1 / -1) sit where ours are. So there
  are no hidden temporaries or dtor objects in this function; the EH angle is closed. What differs is only the -1:
  ours CSEs it into a callee-saved register shared with `last` (C2 + F3), the original stores immediates because the
  -1 constant has no register. Diagnostics: truncated before the loop, ours gives -1 its register and stores 0
  as an immediate (so the contest is 0 vs -1 vs frame for the 4th callee-saved register). Byte-identical to HEAD
  (inlining is fully transparent): frame address-taken via an inline `Set(int*)` / `Set(int&)` helper or an `int* pf`
  alias, the sound calls or loads through inline wrappers, the whole loop as an inline function taking anim/buf/frames,
  last declared first / after g_introRunning, `if (frame == last) {} else`, the Draw test negated, `(unsigned)frame`
  switch. `int skip` 0.787, volatile frame 0.776 (skip takes bl then), `frame - 25 > frames` 0.798 (changes behaviour on
  overflow, not adopted). Toolchains 8168/8799/8966: 0.796; VC5 7303: 0.825 (not the original's compiler).
- Truncation test, TBIListBox::Update 0x4541f0 (0.865 =): the first divergence is the prologue (`push ebx; xor ebx,ebx`
  at entry in the original), i.e. the head zero register. No truncation reproduces it: cut after the ModifyItemState
  loop, after focus/hot (pinned live with a return), after the column-search loop, after the column block, after the
  item block, before the sounds, and with the column block / item block disabled (`if (flags == K)`), ours never puts 0
  in a register in the head (`test eax,eax` / `push 0`; ebx is pushed lazily for -1/col). So the head zero is not a
  pressure or downstream effect in ours: something in the original's head itself makes 0 a register candidate there.
  Fact: the original's col has BOTH a home and ebx (`mov ebx,[esp+0x10]; cmp ebx,-1` at the end of the column block,
  ours `cmp dword [esp+0x10],-1`).
- Truncation test, TBIPushButton::UpdateFrame 0x440c70 (0.817 =): cuts (drop the style-0x10 arm, drop the !0x10 arm,
  replace both by one store) make the frame smaller and merge cur/orig (divergence at insn 5), so a prefix test is not
  informative for this function (no loop, every variable spans both arms). On the full function: HEAD diverges at
  insn 25 (first not loaded into ebp before `push esi`), f1 (faithful rewrite) at insn 20 (style in ebx instead of edx),
  g6 at insn 24 (the s2 local). In f1, style is a memory-equivalent value: ours tests `[ecx+0x84]` again instead of
  keeping it; with an aliasing store right after the load (diagnostic `*g_p = 0`) ours spills style to a stack slot
  instead (0.735), and with one at the end it still rematerialises (0.742). So in ours style takes ebx when it has all its
  refs (f1) and gets edx only in g6, where the s2 local takes four of them; the original has style = edx over the whole
  function with all six `test dl,K` sites (open: what outranks style for the callee-saved registers there). `int` / `const` / split decl / `| 0` / copy `sty2` for the `& 2` tests: identical (0.744).

## Wave 35 notes (agent T, MysteryAward / TBFont::DrawString; all negative, no src change; scratchpad/w35_T/: rv.py = w33_M
## scorer with MOD=<module> env for the annotation tag, d*.py DrawString, m*.py MysteryAward variant lists)
- MysteryAward 0x10003620 (0.983 =), marker test: ONE throwaway temp (`g_mk1 = g_mk0;`) in the a7 block, at the balls label, or
  inside the Fn194 loop body all give the original's balls registers (loop `mov ecx,[g_api]; call [ecx+0x194]`, after the loop
  `mov edx,[g_obj]` / `mov eax,[g_api]` / `mov edi,[edx]`); after the loop (before v48) it does not. So the original had one more
  short-lived scratch temp on a7's path at or before the balls loop. Not supplied by any loop spelling (`k = 0; k < n; k++` is
  byte-identical to HEAD; `k <= n`, `while (k-- > 0)`, `while (k--)`, `k; k--`, `k != 0`, guarded do-while: 0.975-0.981).
  Layout fact sharpened: the original places balls right after its FIRST pred (a7) and the a8..a10 stubs in plain case order
  between balls' `ret` and a11, i.e. exactly where full per-arm copies would sit before cross-jumping, which fits the wave-23
  "copies merged late" reading (the hidden temp would then be one of a7's own copy). Copies still constant-fold with n as int /
  short / uchar / `award = K; n = award` / a block-static const / `k = -n; k < 0` / `k++ < n` (0.922); `static int n` 0.933,
  volatile-derived n 0.955 (not faithful). `int n = 1;` (init, a7 = bare label) puts n in ebp (0.956). --regs 60 s: nothing.
- TBFont::DrawString 0x436200 (0.963 =): first divergence is the y-clip block (everything before 0x4363c0 matches). New and
  negative: dst through an inline helper (3 parameter shapes, `static inline PixA(buf,bpp,gx,gy)` etc.): byte-identical; oy
  copied BEFORE the `gy < clip.y` test (test on oy or gy, 3 arm orders, loop-scope oy, oy also used in the h-clip): 0.906-0.959;
  `gy >= clip.y ? false : true` test: identical. Marker temps (before the y block, at the arm start/end, after the arm, inside
  `w > 0 && h > 0`, before the x block) all reshuffle the frame slots (sy moves to 0x24) and keep a carried gy register at the
  join (ebx then), so the residue is not a cursor step. With the marker at the arm end the y-block's ORDER becomes the
  original's (clip.h loaded first, `gy + h` in place, gy store first in the arm) with registers rotated (gy eax / clip.y edx vs
  orig edx / eax). --regs 60 s (2911): nothing.

## Wave 35 notes (agent S, TBEditNotify / TBIListBox::vDraw; all negative, no src change; scratchpad/w35_S/: rv.py SRC ADDR
## vars.py = whole-file replacement scorer that also prints a per-variant SIG(ours) of the residue block (vars.py defines V
## and optionally SIG), e*.py TBEditNotify bg-read variants, d*.py vDraw latch variants)
- TBEditNotify 0x44f780 (wip 0.973 =). Cursor diagnosis of the bg read (F1): orig = field load ecx (cursor), q = `lea edx`
  (cursor, NOT folded at instruction selection; the peephole later folded the load into `mov edi,[eax+ecx*4+0x400]` and
  could not delete the lea because `mov dl,[esp+0xc]` only partially overwrites edx), c dword edi (web), else-arm mask
  ecx (eax = v busy). The orig fg read fits the same model (field edx cursor, q eax cursor, `mov eax,[eax]` left unfolded
  because dest == base), so the original probably used ONE spelling for both reads that kept the address an unfolded
  single-block temp. Plain marker test: a marker before the field load in the plain form (`c = pal->rgb[field]`, 0.907)
  gives mask ecx (0.965) = the original's count of steps, confirming exactly one missing cursor temp (the address).
  Every way tried to get that temp: all fold the address into the load at selection (0.907, mask edx) or make it a web
  in pal's dying eax (0.908): named/assigned/array-held pointers, `pal->rgb + f`, `TBIColor* rgb = pal->rgb` (+ref), `TBIPalette*&`,
  RGBQUAD / unsigned long / char* casts of the source, wrapper structs with a user operator= / converting ctor (dword
  copy through the reference), inline CopyC(TBIColor&, const TBIColor&) / (TBIColor*, const TBIColor*) / PalAt returning
  ptr or ref, memcpy(&c, q, 4), copy-ctor temp. Two loads through the address in one block (CSE'd address = a real
  cursor temp, unfolded) give the dead lea and mask ecx but put the c dword in edx with the lea in eax (`c.r =
  pal->rgb[field].r` after the copy, plain or via q: equiv 0.972; `.g/.b/.a` second loads are folded separately,
  0.961-0.971; the second load BEFORE the copy is dead-store-removed first: = plain or = HEAD with the ref index).
  --regs 60 s (725): nothing. Open: a single-use struct-copy source address that the selector does not fold.
- TBIListBox::vDraw 0x4548b0 (equiv 0.991 =), m_drawn++ temp ours edx / orig ecx. Latch block cursor (ours): vtable edx
  -> i copy eax -> m_y load ecx (eax busy) -> m_drawn edx; orig ecx means either the m_y load was not a cursor step
  (late-split / lowest-free) or edx was busy at m_drawn (an F2 cross-jumped copy). The m_y load is split off only
  while the sum `m_h + m_y` is CSE'd with the rotated loop's bottom test: deleting `y < m_h + m_y` from the while
  condition gives m_y edx and m_drawn ecx (0.957, other residue), so the sum's CSE is what costs the step.
  Marker test is UNUSABLE here: any `g_mk1 = g_mk0` (also file-static) store aliases this->m_h/m_y, kills that CSE and
  reloads the sum (0.933-0.945). Identical (edx): `m_drawn = m_drawn + 1`, `+= 1`, named `b = m_h + m_y` (in the block or
  after the y update), `ny` local, `!(y <= ..)`, `else m_drawn++`, `if (y <= ..) m_drawn++; else break;`, m_y/m_h
  operand orders in the latch / while / both. Worse: deleting any other loop statement (0.84-0.98, still edx),
  a full exit-code copy in the break arm (return / break / goto forms, 0.92-0.96: not cross-jumped), i++ moved out of
  the GetItemHeight call or into a for-increment (m_drawn then ebx, 0.980), `m_h + m_y < y` (0.985), volatile m_y/m_h
  (0.958-0.960). --regs 60 s (1374): nothing.

## Wave 35 notes (agent U, voice-steal loops, 2 MATCHES; scratchpad/w35_U/: rv.py = w32_io scorer, sig.sh = score + nd +
## loop register signature per variant, loop.sh = our insns from a pattern, s*.py Stream::Play / d1.py Direct::Play)
- C1 via a READ-BACK THROUGH A NEW POINTER (TBSoundDeviceDirectStream::Play 0x44c950 0.956 -> match, TBSoundDeviceDirect::Play
  0x44b0b0 0.938 -> match). Both originals allocate the steal loop IV eax, i ecx, minp edx, priority temp esi (= ch's
  register, disjoint), best edi, bestIdx a callee-saved register. Ours had the priority temp above minp in every form of
  waves 21-34. Diagnosis (behaviour-changing probes on the `ch = &g[i]; idx = i;` base): extra minp reads at the loop TOP
  (1) or after the loop (1) do not flip it, two at the top or ONE `g_probe = minp;` AFTER the steal `if` (the join before
  the latch) does; the same probe with i / pr / bestIdx / prio / a constant does not; an `else pr = minp; minp = pr;` join
  def also gives the original allocation (with an extra copy, 0.961). So minp needed one more reference of the value
  merged at the steal join. Source that gives it with no code: the steal arm reads the new minimum back through the
  pointer it just stored, `best = &g[i]; minp = best->priority; bestIdx = i;` (that order; `best, bestIdx, minp` 0.961-
  0.966 equiv). The load is CSE'd with the compare's `[eax+4]` (one `mov edx,esi` left), yet minp outranks the temp. The
  break arm must be `ch = &g[i]; idx = i;` (i live past ch's def, no i/ch coalescing). With this the wave-21 B1 stand-in
  `&& sample >= 0` and the `pr` local are unnecessary (all match with or without); Direct::Play then takes a separate
  bestIdx (`idx = bestIdx` after the loop) without spilling `this`, which every earlier form did. Lever: when a
  min/max-search loop's running value loses its register to the candidate temp, read the new value back through the
  just-assigned best pointer (`best = &a[i]; m = best->f;`) instead of copying the temp.
- No effect on this loop (both bases): `(void)minp` / `minp = minp` / `+= 0` / `|= 0` at the join, known re-tests
  (`else if (1) {}`, `else if (pr > minp) {}`, nested `if (pr <= minp) minp = pr`), reference-bound minp/pr/i/best/
  bestIdx (all 1-3 subsets), `?:` steal / post-loop conditions, while / for(;;) loops (do-while / goto 0.918-0.925),
  minp dead init / int minp / block-local pr, marker `g_mk1 = g_mk0` at 8 points (its load is hoisted and takes a
  register, so it is no marker inside a loop).

## Wave 36 notes (agent X, io; scratchpad/w36_X/: rv.py = w33_N scorer, f*.py FindChunk, e*.py Exchange variant lists)
- TBBFile::FindChunk 0x44d8b0 0.978 -> MATCH. The old `if (0)`-parked `first:` block was doing TWO jobs, and every
  earlier natural form fixed one and broke the other. (1) Entry: `if (n > 0) count = n; else { n = 1; count = 0; }
  if (count == 0) goto scan;` (falls into `reset:`) gives the original's placement of the n <= 0 block (after the
  level-up `jmp`), i.e. the threaded/deferred edge of G3, even though count is a local: count is assigned on both arms
  and re-tested at the join, so the else-arm's edge is threaded past the test (also `count != 0 ? false : true`,
  `!count`, `count == 0 ? false : true` + `goto reset`). (2) Loop: with no backward `goto scan` left inside the while
  loop, the inner loop's break path is rotated (the `while (n--)` test is copied into the break, 0.928). Any
  `if (0) goto scan;` anywhere in the outer or inner loop body restores it (byte-identical). So wave 31/33's
  "count join" forms (0.913-0.928) were probably right on the entry and lost only to the loop. Lesson: when an
  `if (0)` park is removed, score the parked block's LABEL edge separately: an `if (0) goto L` keeps L's
  backward-edge/loop shape. Not: `continue`/empty `if (0)` body, goto-based `next:` outer loop, `?:` or nested break
  test (0.919-0.928).
- PBWonScores::Exchange 0x430550 (0.996 =). New diagnosis: moving the second memset (rep stos) after a LATE
  `size = 4` (scratch, behaviour-identical) gives the late store + home slot and 0.979 (the memset is then in the
  wrong place), confirming wave 33: size must cross an edi-pinned point. And the volatile result (store/slot right,
  in/n swapped) says size's EARLY liveness shapes in/n's allocation, so the original web really is live across the
  rep stos with no def there. Negative: `g_probe = size` (uninitialised) at the top / before or after the second
  memset / after the counts loop (separate web, 0.912-0.913); probes after the late def / in the outer or inner loop
  (size wins ebp/edi, 0.860-0.908); read-backs `size += counts[g] * 0x42`, `n = counts[g]` re-read after/before the
  size update (early 0.996, late 0.905-0.913); `size = 0` early + `size += 4` / `|= 4` / `+= sizeof(int)` late
  (0.915); late def before/after the `*(int*)p = counts` store, before the counts loop, around replySize, inside the
  counts loop (0.903-0.909); decl at the top / after g,k,n / `register` (0.913); scalar-replaced `struct {int v;}`,
  `int sz[1]`, union (0.913). Open: a code-free early def or a path on which a late use sees the entry value.

## Wave 36 notes (agent W, grid; scratchpad/w36_W/: rv.py = w35_U scorer, hv.py src vars.py = scorer + prev/cur home
## offsets for GridCheck, `ADDR=0x4071b0 hb.py` = scorer + latch position for GridCheckBall; a*.py / b*.py variant lists)
- MATCH PBBall::GridCheck 0x407740 (equiv 0.956 -> match): the K1-K3/I1 prev/cur frame-home swap is NOT a reference-count
  effect. Writing the pair as ONE aggregate local, `Vec3 edge[2]` (edge[0] = prev, edge[1] = cur) or `struct { Vec3 a, b; } e`,
  scalar-replaces both elements into exactly the same registers and code, but their 12-byte homes keep the aggregate's
  element order (element 0 lower), i.e. the original's prev.z 0x64 / cur.z 0x70. Reversed member order (`struct { Vec3 b, a; }`
  with a = prev) gives our old swap back (0.956), so it is the layout, not a new reference. Rule: when two scalar-replaced
  struct locals have the right code but swapped homes and no count/tie-break lever works, try them as an array or one struct.
  (The p = 0 web-order init from wave 28 is kept; the edge loop's comments in pbgrid.cpp say why.)
- Diagnosis that confirmed refs were the wrong lever: a `g_pf = prev.z` probe flips the homes pre-loop, at the loop top,
  before the h test, in the hit-exit arm and before the latch; after the loop it does not (K2 confirmed, now also in-loop and
  in the exit arm). Copies did nothing (copy-propagated before counting): `Vec3 q = prev` in the test / call / latch, `const
  Vec3&`, `q` at the def, assignment chains `prev = first = verts[*poly]` (0.956; `first = prev = ...` 0.939). Field re-reads
  `prev.z = verts[*poly].z`, `fv->z` through a pointer: they emit a move (0.771). `return h` 0.892, `&&` instead of the flag 0.792.
- GridCheckBall 0x4071b0 (0.913 =): the latch is laid out after the shared reload block in ours (D3). Probe `g_pb = g_curBall;`
  (volatile) at the end of the `&= ~g_47bb5c` arm ALONE moves the latch to the function end as in the original (that arm then
  gets its own reload + jmp); probes at the NewCollision / EdgeTest arm ends do not. So the original's `&=` arm has a
  g_curBall use (or its reload is not shared for another reason). No code-free form found: mask via local, `x = x & ~m`, the
  inverted Contains if/else (0.885). permute.py --regs 60 s: 9665 variants, no gain.

## Wave 36 notes (agent V, marquees; all negative, no src change; scratchpad/w36_V/: rv.py = w35_T scorer, a*.py variant
## lists, sig.py ADDR variant.. = row/py registers (unreliable for py, read the loop-2 diff), every variant under v/<name>/)
- UpdateMainMarquee 0x40e2b0 / UpdateScoreMarquee 0x40bb10 (0.906 / 0.902 =). Diagnosis per README: (C1) row 1 inner +
  3 outer refs vs py 1 inner + 2 outer; no merged or duplicated tails in the original (three skip jumps to the one
  latch, same as ours). (B1/B2) not involved, loops/layout identical. (C2) row_eq1 `if (row == 1) row = 1;` (K=1, no
  zero use) gives the original map just like K=0, so the extra weight is row's, NOT the zero constant's (a real inner
  `g_probe = 0;` store breaks loop 1 instead). Probe: a real `g_probe = row;` anywhere in the inner loop (top, before
  Plot, end) also gives the exact loop-2 map (row ebp, py ebx, px edi, col esi) but spills loop 1's i counter
  (`dec eax; mov [esp+0x10],eax`); py/w/h/col/px probes: ours. (Trunc.) cutting after BuildMainMarquee changes loop 1
  (EH state 1 into bl, i counter to memory): the whole function is one allocation, prefixes say nothing here.
- Read-back lever, all 0.906 with ours' map (folded before counting): `TBPoint pt(px,py); py = pt.y / px = pt.x`
  before or after Plot (after: 0.889, reload), loop-1 `y = pt.y` / `x = pt.x`, `h2 = clip.h`, `h = m_height` twice,
  GetPixel through a by-value POD/ctor struct {sx,row} (+ `row = pp.y`), `int qy = py` copy. `w = m_width` re-read 0.838,
  `h = clip.h / 2` 0.786.
- w/h candidacy (I2 lead): `(void)&w`, `int* pw = &w` no effect; `if (0) sink(&w)` makes w memory-only (stored before the
  pushes, 0.898) and row STILL gets ebx — so I2's "at most one of w,h a candidate" does not transfer to the real
  function; `if (0) sink(&h)` 0.782 (loop 1 no longer counts down), `int* volatile p = &w/&h` 0.855, `volatile w` 0.866,
  `volatile h` 0.752.
- Other no-gain forms: py as `0x5c + row*2` (5 spellings, inner arg or outer local) 0.827; unsigned/long py 0.906,
  short py 0.874, unsigned px+col 0.898, unsigned row 0.906; inner latch duplicated in both arms of the pixel test, nested
  ifs, continue chain 0.906; GetPixel duplicated in two exclusive arms (`sx == 0` split): the two `push row` merge into
  one hoisted push but both row and py gain, map unchanged (0.754); `?:` pixel tests 0.810-0.819, `!= false`, `!(||)`
  0.906; TBPoint named before the test 0.879; `h2 = m_height*2` / `h + h`, `pos = pos + 2`, `col + pos` 0.906.
  permute --regs 60 s on 0x40bb10 (5096 variants): nothing.
- Conclusion: the original's row has exactly one more inner-loop C1 reference than ours, and by J1 no code-free source
  form for it exists without an equality compare on row in the inner loop; none of the wave-35 read-back forms reach
  row because row is never stored to or loaded from memory (inline `int&` helpers were already scalar-replaced, J3).
  Recommend parking both marquees (or adopting the wave-30 `if (row == 0) row = 0;` only if fake code is ever accepted).

## Wave 37 notes
- B2/G3 correction, PBPlunger_Update 0x42b300 MATCH (agent Y3): G3's "late (post-layout) threading of T2" was wrong.
  T2 is a source block written between the start arm (now ending in `return;`) and the held/release chain, reached by
  `goto np` from the else arm: `np: if (!g_48947c) return;`. Layout is plain source order (test, forced `jmp B`, E,
  B, start, np, C, release, held); the fall-through re-test of g on the B path is threaded away at no cost. The
  waves 22-32 attempts all kept the early return inside the else-if, or put the label after the whole body.
- PBInit_SetTableMusic 0x427fd0 (agent Y4, 0.839 =, all negative, no src change; scratchpad/w37_Y4/: rv.py vars.py =
  whole-function replacement scorer, a1..a9 / b1..b5 variant lists, every variant under v/<name>/). New diagnosis:
  (1) Truncation: OFF alone (ON arm deleted, t_off) still gives d=eax + `mov [g],cl`, so the OFF-arm register residue
  is NOT pressure from ON. The orig's `mov ecx,[g_48940c]; mov byte [g],0` needs cur (al) live at d's def: loading d
  BEFORE the `if (cur)` test (dfirst) gives exactly the orig's ecx/imm-0 code but the load is not sunk below the test
  (0.825). (2) A use of cur reachable from OFF's end (`if (!cur) return; OFF; } if (cur) return; ..` f1) keeps cur
  live across the call (ebx) and lays out OFF falling into the ON tests in source order, i.e. the threading of a
  known local re-test happens BEFORE register allocation, so the orig's d=ecx cannot come from a later-threaded use.
  (3) Y3's PBPlunger lever (real source block at the exit position, reached by goto, re-test written out): `X: if (!on
  || cur || !g_47b611) return;` after OFF with ON's failing tests `goto X` (x1-x8): the call in OFF kills the
  branch facts on the OFF-end path, the re-test survives (0.50-0.70); `X: return;` is threaded (= HEAD). (4) Local
  constant joins / loops whose back edge re-tests a local (w1-w9, x9-x15), `?:`-conditions, expression forms of the
  null-checked call (`fp && (fp(0),0)`, `fp ? fp(0) : (void)0`, `if (!fp) return;`), `__asm {}` barriers in either arm
  or after the if, inline helpers (incl. __fastcall with d as the ecx param), d declared at function scope / shared
  with ON: all HEAD 0.839 or the ON-first 0.509. 5.0-7303 = 0.839; 9782 does not run under wibo (mspdb60 import).
  permute.py (non-regs) exhausts its space in 2 s (68 variants, no gain).
- (agent Y2, MATCH NewGame 0x425a40 0.866 -> 1.000; scratchpad/w37_Y2/: rv.py SRC ADDR vars.py = process-pool scorer
  printing the loop-body instruction signature per variant, v1..v14.py variant lists). The residue (orig: four record
  stores, `mov eax,[numBalls]`, `lea ecx`, `push ebp`, f88 store, `push ecx`, f00 store) is the list scheduler; no
  statement order gives it (all 23x24 orders were done in waves 25-26). Dependence edges seen in probes: (1) a p-> store
  (p = &g_gameBlock.players[i]) blocks a load of g_gameBlock but NOT of another global (g_gameSettings / g_47c06c),
  even when that global's address is taken elsewhere in the TU; such a load (and the lea paired with it) is hoisted to
  the block top. (2) A direct `g_gameBlock.players[i].f = 0` store may-aliases p-> stores; it gets scheduled earlier
  (between the two sprintf pushes) and an earlier-in-source p-> store it depends on is dragged above `push ebp`.
  (3) A volatile load or store is a barrier for all memory ops (non-aliasing ones too); a volatile LOAD into a temp
  changes register choice (the lea takes eax), a volatile STORE leaves codegen unchanged. (4) A single-use temp
  `int nb = load; ...; p->f00 = nb;` is rebuilt at the def (the store moves up), no help. Match = numBalls from
  g_gameSettings + `*(volatile int*)&p->f64 = 0` (barrier after the 4th store) + f88 written by name, hd order.
  Non-volatile barriers tried, all 0.866: `((int*)p)[0x19]`, `*(int*)((char*)p+0x64)`, f64 by name; memset of
  f60..f6c 0.70-0.72. The original's barrier is unknown (maybe a volatile member).
- FollowWire 0x407fc0 (agent Y1, 0.910 =, all negative, no code change; scratchpad/w37_Y1/: `fw.py v1.txt ..` = scorer
  taking whole replacement bodies (optional `PRE<<<helper text>>>` header; lower-case file names only: wibo lower-cases
  the /Fo path), mf.txt = m_pos-first arms, n3.txt = the truncation below). New diagnosis: with `b->m_pos = p1/p0`
  FIRST in both arms (wave 21's 0.900 form) and the len>left block's `b->m_pos = b->m_pos + MakeVec3(..)` deleted
  (n3), the whole loop (loads, t select, d block, both arms incl. the hoisted `lea eax,[esi+0xc]` before `je`, p1.y in
  ebx) is BYTE-IDENTICAL to the original. So the m_pos-first arms ARE the source, and the only residue is that the
  add's two &b->m_pos uses tip &b->m_pos into a cross-block CSE temp (ours edx, d block -> arms -> add), which costs
  p1.y its ebx. Margin ~1 C1 reference: one extra int read of p1.y (`g_probei = *(int*)&p1.y`) also undoes the CSE
  (float probes `g_probe = p1.y`, `(int)&p1` do not). The CSE is not a lexical/label effect: inverted test, the add
  outside the loop via goto, hit-flag joins after the loop (5 forms), `if (more)` re-test splits: all still CSE.
  No-effect spellings of the add (all 0.900, CSE kept): Vec3-pointer arithmetic (`(Vec3*)b + 1`, `(&b->m_vel)[1]`,
  `(char*)b + 12`, `(int)b + 12`), PBWirePt-typed copies in/out, memcpy in/out, wrapper-struct cast, inline helpers
  (AddTo(Vec3&/Vec3*), StepBy(PBBall*,..), the whole hit block as a static inline with Vec3/const Vec3& d), named
  step/np/pos temps, operand swap, vel-before-pos. Also no effect: Sub/Add helper bodies for d, `this` member form
  (PBWireRider::FollowWire), d/len/seg scope, p[2] array (either order), t from verts, `next = seg + 1` local,
  `++seg`/`--seg`, J1 `more = true` stores, dir local + known store. Other toolchains (8168/8799/8966) same, 9044
  worse. permute --regs 60 s on the mf form: no gain. Open: a code-free +1 for p1.y or -1 for the CSE temp.

## Wave 38 notes (agent Z3, Exchange; all negative, no src change; scratchpad/w38_Z3/: rv.py = w36_X scorer, e1..e9.py variant lists)
- PBWonScores::Exchange 0x430550 (0.996 =). Diagnosis refined: with the late def, size wins edi at the OUTER loop level
  over the outer strength-reduced IV (orig: IV in edi across the back edge + home 0x1c, size whole-spilled at 0x10;
  late-def ours: size edi with a 0x24 split around the inner loop, IV home 0x10). The early def wins only because size
  then interferes with the 2nd memset's rep-stos edi; the counts loop's edi temp does NOT constrain it (def before the
  counts loop: size takes edi, the temp moves to ebx, 0.905). Extending size's range at the END (real `g_probe = size`
  after ContestCall / in the fail path / at the end) does not make it lose edi (0.894-0.939), so it is the edi
  interference, not range length. Every way to make a late kill non-killing folds before allocation: `if (data|reply|p|
  replySize) size = 4`, `size = data ? 4 : size`, `size -= size; size += 4`, `^=`, `& 0`, `* 0`, `size == size`,
  `size ? 4 : 4`, shifts, early `= 0` + late `= 4` (0.881-0.915). Copies of a loop exit value (`size = g`, `k - 1`) are
  coalesced (0.891-0.899). Volatile-store barriers: late/early `*(volatile int*)&size = 4` (0.844-0.846; it makes size
  memory, worse than `volatile int`), volatile on the existing counts / replySize / counts[g] = 0 stores with HEAD or
  late (0.993-0.996 / 0.910-0.913). `volatile int size` late + in/n spellings (`int n, g, k`, `unsigned char n`, `(n =
  counts[g]) != 0`, split update): 0.825-0.933 (in/n swap stays). Per-row user pointer (`PBWonScore* row =
  in->m_scores[g]` inside/outside the n > 0 block) is canonicalised to the same IV (late 0.913 / head 0.996).
  Conclusion: the original's size web is live at the 2nd rep stos with its only def in the loop preheader, which
  needs an upward-exposed use that survives to allocation with no code; none exists in this CFG (all branches rejoin
  before the preheader, early returns reach no use). Candidates left: a source construct we have not modelled whose
  infeasible path is removed AFTER allocation.

## Wave 38 notes (agent Z4, MATCH PBInit_SetTableMusic 0x427fd0 0.839 -> 1.000; scratchpad/w38_Z4/: rv.py = w37_Y4 scorer, a1..c7.py variant lists)
- G4 correction / E3 resolved: the mid-function exit is reached with a DEAD global re-test after the last arm's store
  that jumps INTO the first arm: `g_4893ec = true; if (!g_4893ec) goto X;` with `X:` inside the OFF arm (before its
  store/first statement; not at the OFF arm's end, not before `if (cur)` / `if (!on)`, which give HEAD or ON-first).
  It costs no code (the test is folded from the store), yet the ON arm no longer falls into the exit: layout becomes
  OFF, exit (`pop ecx; ret`), ON (own ret) with ON's failing tests jumping back = the orig (0.852 alone). A dead arm
  with its own code (`if (!g) g2 = 0;`), `return` forms and a label at the arm end do nothing. Lever for FollowWire-
  like shapes: a dead re-test of a just-stored global + `goto` into the EARLIER arm.
- The goto's label is a block boundary that survives the early fold: a named local defined after it (`d = g_48940c`)
  becomes a cross-block web (lowest free = eax), and locals re-tested after it are still folded early (`!cur`,
  `cur && on`, `if (cur)` re-tests, loops: all fold, cur not kept live). `cur ^ 1` does keep cur live (d -> ecx) but
  emits `xor al,1`.
- Register residue (orig `mov ecx,[g_48940c]; mov byte [g],0; mov eax,[ecx+40]`): the `bool cur = g_4893ec` LOCAL
  was the cause. With the local, the OFF store is `mov [g],cl` (on known 0) and any load of g_48940c after it is pinned
  below it by the cl/ecx anti-dependence. Writing both tests as `g_4893ec` reads (CSE'd into the one hoisted
  `mov al,[g]`, as in waves 26-37's 0.825 probe) and the natural OFF arm `X: g_4893ec = false; if (g_48940c->OnMusic)
  g_48940c->OnMusic(0);` gives the imm-0 store and lets the scheduler hoist the ecx load above it: MATCH. Keeping
  `cur` only for the ON test (`bool cur = g_4893ec; ... if (g_4893ec)` in OFF) also matches. The 0.825 per-arm-read
  probe of earlier waves was right about the registers and only missed the layout lever.
- Negatives: volatile store barrier on either store (no change, the cl substitution survives a volatile store); inline
  member/static helpers for OFF/ON, conversion-initialised d, `&d->OnMusic` pointer, reference d, call-arg forms
  (`OnMusic(on)`, `OnMusic(g_4893ec)`, `!cur`), side-effect-in-index forms (`g_48940c[g_4893ec = false].OnMusic`):
  0.70-0.873. permute.py --regs: no variants left (HEAD and the equiv stand-in).

## Wave 38 notes (agent Z1, FollowWire 0x407fc0; 0.910 =, no src change; scratchpad/w38_Z1/: fw.py = w37_Y1 scorer, nd.sh = diff count + `lea [esi+0xc]` count, gen*.py variant lists over mf.txt = wave 21 m_pos-first arms)
- NEW DIAGNOSIS: the `&b->m_pos` cross-block CSE is an ANTICIPATION (very-busy) effect, not a reference-count margin.
  Any reference to m_pos in the hit block (the read alone, the 3 stores alone, one field `m_pos.x = m_pos.x + ..`) keeps
  the shared temp (x1..x3); none (n3) gives the original. A GUARD before the add that leaves a path from the d block to
  the return without touching m_pos breaks it: `if (b) add;` / `if (seg >= 0) add;` / `if (b->m_e8) add;` (j2, y4, y1)
  give the original's per-block leas (4 = prologue, d, hoisted arms, hit), p1.y in ebx, and a hit block that is
  instruction-for-instruction the original's (`lea eax; mov ecx,eax; ..`, slots 0x38/0x2c/0x50) apart from the guard's own
  `test/jcc` + `fstp st(0); jmp` (0.952, NOT applied: it adds code). So the original had, when the global CSE ran, a
  path d -> exit that skips the add, and that path vanished later without code.
- Guards that fold too early (CSE kept, = mf): re-tests of locals (`if (more)`, `if (len > left)`, `if (more) add; else
  add;`, `if (!(len>left)) goto skip;`), a post-loop `if (more) {hit}` after `break` (n1, threaded before CSE), `__assume`
  in any form (as1..as6, accepted by cl, no effect). Guards that stay as code: `seg >= 0`, `seg != -1`, `seg + 1 > 0`,
  `w->m_numPoints > seg + 1`, `b->m_wireSeg == seg` (memory vs register is not known), `&b->m_pos`, `b`, `w`, `s >= 10`.
  Only a global/memory re-test with a KNOWN VALUE (Z4's `g = true; if (!g) goto X;`) is threaded after the CSE, and the
  d -> hit path has no store before the add to make one known. Open: which existing known-value fact sits there.
- Other negatives this wave (all 0.900 or worse on the mf form, CSE kept): volatile-store barriers on every existing store
  (m_wireSeg either arm, m_vel.x/y/z, m_e8, m_wireDir, componentwise m_pos in an arm or in the hit block); p1 componentwise
  /self-assign/int copies/decl order/function-scope p0 p1 t; operator+= (free, member, by value / const&), member Plus,
  `d * left / len` with an operator/ (0.851); `Vec3 pos` copies shared by d and the add; inverted/continue arm forms;
  labels/blocks/`if (1)` around the arms; hit block after the loop via goto; join store `b->m_pos = np` after the arms
  (h1, breaks the CSE but duplicates the store into the arms, 0.780).

## Wave 38 notes (agent Z2, MATCH MysteryAward 0x10003620 0.983 -> 1.000; scratchpad/w38_Z2/: rv2.py vars.py = scorer that
## also saves v/<name>/diff.txt and prints the a7..balls signature, q/ = q1 skeleton + lay.sh, z4/z5.py = the winning lists)
- Z4's lever solves the "jump-table stubs laid out AFTER their join" shape (waves 22-35, E2 Wave 28 note): a dead re-test of a
  just-stored global in a LATER arm that gotos the join: `a14: g_ts.flag766 = 1; if (!g_ts.flag766) goto balls;`. No code
  (folded from the store), but at layout time balls has a pred laid out after a10, so it is placed after its first pred a7
  (a7 falls in) and a8..a10 come after balls's `ret`, jumping back to the guard = orig. It ALSO fixes the balls-block
  scratch rotation (the wave-35 "one hidden temp"): with the edge from a14 or a15 the loop/post-loop registers are the
  orig's (match); from a11 (v748 / flags store), a12 (score49c), a22 (flag765) the layout is right but the rotation stays
  (0.997); from a6 (lamps7b8, before the call) nothing (0.983, folded earlier?); a re-test of `flags & 0x800` after `|=`
  is kept (0.95). So the dead edge's SOURCE position also moves the cursor walk: try every storing arm.
- Diagnosis facts on the way (all superseded by the match): layout is graph-only (stubs in the switch cases, `if (0) goto
  balls` refs before `goto a8`, early-threaded relay blocks `T: if (n > 0) / (r <= 8) / (r >= 5) / (r != 4) goto balls`:
  MSVC knows r's RANGE per jump-table case and folds all of them; a matching global test in the case is folded too).
  Writing bonus as per-arm copies shows the cross-jump shape (first copy in place, the other arm `mov edi,K; jmp back`
  after its exit), but per-arm ball copies stay constant-folded in every loop form. A nested `switch (r)` keeps its own
  jump table. Deleting any one a0..a3 AddScore (one g_api cursor load) also gives the orig's balls registers.

## Wave 39 notes (agent AD, marquees; all negative, no src change; scratchpad/w39_AD/: rv.py = w36_V scorer, a1..a5.py (Main), b1..b3.py (Score))
- UpdateMainMarquee 0x40e2b0 / UpdateScoreMarquee 0x40bb10 (0.906 / 0.902 =). Diagnosis per README: (C1) unchanged from
  wave 36 (row needs +1 inner-loop ref; no merged/duplicated tails). (B1/B2) loops/layout identical. (C2) no. (Trunc.) one
  allocation (wave 36). Neither function has a constant global store in or near loop 2 except Score's `g_marqueePos = -0xbc`
  (Main's only global store is the non-constant `+= 2`); the inner loop stores nothing but the TBPoint temp and EH state.
- Wave-38 dead re-test lever, all no gain: (a) Score `{ g_marqueePos = -0xbc; if (g_marqueePos != -0xbc) goto L; }` (folded, no
  code) to labels before `+= 2` / `row = 0` / the `> w` test / after loop 2: 0.902 (=, no layout or register change); into
  loop 2 (outer top, inner top, before GetPixel, before Plot, inner latch, outer latch): 0.739-0.864 (the side entry kills
  loop rotation). (b) Same in Main from the address-taken `TBRect clip` constant stores (`if (clip.x != 0x17e) goto L;`, also
  `old.x != 0`), 11 targets from GetClipRect to the final SetClipRect: 0.906 =; into loop 2: 0.743-0.868. (c) Dead ARMS
  (not gotos) after a known-value store are deleted before allocation: `if (g != K) { g_sink = row; }`, the same with
  `while (g_sink) g_sink = row;` (one or two nesting levels, i.e. loop-weighted row refs), `row = g_sink`, `g_sink = w`:
  0.902 / 0.906 = in both functions (clip-based and global-based). So the lever only ever adds a block boundary/edge, never
  a C1 reference; it cannot give row its missing inner-loop weight. (d) Local known-value tests on the TBPoint temp before or
  after Plot (`TBPoint pt(px,py); if (pt.y != py) {g_sink = row; | row = 0; | row++;}`, pt.x/px): 0.906 before (folded),
  0.80-0.90 after (real code). `g_marqueePos != pos` (register value) folds, only the `lea` spelling differs (0.872).
- Other: volatile store barrier on `g_marqueePos = -0xbc` / `+= 2`: 0.838-0.862. J1 `if (row == 0) row = 0;` placements
  (Score): inner top / inside the Plot arm 0.914 (the known lead), as the pixel test's else arm 0.904, in an `sx < 0`
  continue arm 0.897, with a dead `else goto` past the loops 0.789.
- Mechanism note for the J1 lead: its leftover `test ebp,ebp; jne +0` means the `row = 0` copy survives to allocation and is
  only deleted afterwards as a self-copy (row coalesced with the zero register ebp), so the missing reference is likely a
  def/copy of row in the inner loop that becomes a no-op only after coalescing; copies of row in any spelling are
  propagated before allocation. Recommend keeping both marquees parked.

## Wave 39 notes (agent AB, MATCH FollowWire 0x407fc0 0.910 -> 1.000; scratchpad/w39_AB/: fw.py = w38_Z1 scorer, gen*.py variant lists over mf.txt, g/ = 370-variant source x label grid, m_b.txt = the match)
- Source = wave 21's m_pos-first arms (mf.txt), decls of k/p0/p1/t/dir hoisted to function scope, `X:` right after the
  hit block's `b->m_pos = b->m_pos + MakeVec3(..)`, and `if (0) goto X;` after the final `if (w->m_onEnd) w->m_onEnd(b);`.
- Two separate effects of the edge, found in that order: (1) any dead edge into X (dead re-test of ANY post-loop store:
  m_wire/m_wireSeg/m_state/m_dc/m_wireDir/m_e8 re-tests, all folded, no code) breaks the `&b->m_pos` CSE (Z1's
  anticipation residue) -> per-block leas, p1.y in ebx: equiv 0.986, only the exit layout left. Label before the add:
  0.651 (worse); after vel.x or later: 0.90. (2) the exit layout (orig: hit, EXIT, post with own ret and `je` back) needs
  the edge to come from the LAST block before the exit, i.e. after the post-loop callback call (at the very end, or in
  the call arm after the call). The same `if (0) goto X` after the e8 store gives 0.962 and after m_wire 0.986.
- Correction to "locals/constants fold too early": after a CALL, `if (0) goto X;`, `k = 0; if (k) goto X;`, `dir = 0;
  if (dir) ..`, `t.x = 0; if (t.x != 0) ..` all survive to layout and all match. Before the call (in the post-loop
  stores) they behave like the global re-tests (layout effect only where noted). So the "store + known re-test" is not
  what matters: a constant-false goto is enough; what matters is the block it ends and the label's position.
- Negatives on the way (all with the CSE fix): a 2nd dead edge from each post store to every hit-block label (H2..H6,
  0.877-0.986); dead re-test in the hit block (m_e8 = 0, m_vel.z) to post-loop labels (0.977-0.986); hit block after the
  post-loop via goto (graph-identical, 0.986); `goto R` into an empty label before the hit's return (empty block removed,
  0.986); `if (!cb) { if (cb) goto Y; ..}` known-null re-tests (0.866-0.944); 370-variant grid of 10 store re-tests x 37
  labels: best 0.986.

## Wave 39 notes (agent AC, TBIListBox::Update 0x4541f0 0.865 -> 0.891, UpdateFrame 0x440c70 0.817 =; scratchpad/w39_AC/: rv.py = text-
## replacement scorer (+nd = differing-line count), lv.py src addr gen.py = line-generator scorer, edge.py = dead-edge helper
## (source store x target statement), a*/b*/c*.py Update lists, u*.py UpdateFrame lists, c1.out / u3.out = grid results)
- TBIListBox::Update: the waves 24-34 "head zero register" (orig `push ebx; xor ebx,ebx` at entry, `cmp eax,ebx` / `push ebx`
  in the head, -1 in ecx copied into col's ebx) is NOT in the head: it is set by the DRAG ARM's block structure. Any edge into
  the drag arm's while-loop region gives the original head byte for byte: a dead re-test of the outer release arm's store
  `g_tbCaptureItem = 0; if (g_tbCaptureItem) goto dragged;` with `dragged:` right after the `while (..) g_tbListDragColumn++;`
  (adopted; `if (0) goto dragged;` there is identical). Labels on the loop body (`{ LL: g_tbListDragColumn++; }`) from ANY
  store (drag-start, inner release, m_state, next.width..) also fix the head (0.880). The inner release arm's copy folds early
  for the `dragged` target (0.865 =); labels on the while head / later drag-arm statements / the cursor join: no change.
  Real code that keeps a phi of `s_dragOffset` (0 / off) alive after the edge-zero block (`if (s_dragOffset == 5) ..`,
  `else s_dragOffset = off;`) also fixed the head, which is how this was found (diagnostic only). Re-tests of the head's own
  stores (m_drawnOnce, m_d4) and of m_count in the m_flags arms: folded early, no effect.
- Update residue now (0.891): the drag arm's while loop. The orig enters the rotated loop with `test edx,edx; je; jmp MID`
  (MID skips the loop-top `mov eax,[mouse]` reload) and its after-loop block reloads only eax; with the dead edge ours moves
  the mouse reload into the latch (no entry jmp) and the after-loop block reloads eax/ecx/edx (the edge pred has none).
  Tried on top (all <= 0.891): a second dead edge from every drag-arm / release / drag-start store to every drag-arm statement
  and the cursor join (b8/c2), loop forms for / break-in-body x3 / for(;;) / `if (s_dragMouse) while` / goto loop / continue /
  guarded do-while, each x 6 sources x 20 targets (c1, 242 variants; `if (s_dragMouse) while` + body edge 0.886).
  permute --regs 60 s best = moving `m_columns[..].width = w;` after `m_state = 1; m_redraw = true;` (0.915: ours then
  materialises 1 in eax for both stores, `mov [m_state],eax; mov [m_redraw],al`, and reloads col into ebx at the cursor join as
  the orig does; NOT adopted: the orig stores width first and uses immediates). `int x` at function top, `(void)col`: no effect.
- UpdateFrame: dead re-tests after each of the 12 `m_frame =` stores x targets {end, m_dirty, setA, `!(style & 0x10)` head,
  hi, m} (u1/u2) and `if (0) goto LL;` from the end / after six m_frame stores x every statement boundary (u3, 392 variants):
  nothing above 0.817 (most byte-identical). The head has no memory stores to re-test, and its residue is register choice in
  the head (style edx / first ebp), so the edge lever does not reach it.

## Wave 39 notes (agent AA, GridCheckBall 0x4071b0 0.913 -> 0.920, still wip; scratchpad/w39_AA/: rv.py = scorer (score, latch index, insn count; BASE=file, callable variants), a*.py = dead re-test grids, b1..b5.py = `if (0) goto` source x label grids (b1 single, b2 2-3 edges = 2576 variants, b3 3rd edge on the best pair), p*.py = probes)
- Diagnosis (README steps): registers/slots are identical to the orig everywhere; the residue is ONLY block layout (D3), so the
  C1/B1/C2 counts and truncation have nothing to bite on. Orig: &=, NewCollision and EdgeTest arms each end in their own
  `mov ecx,[g_curBall]` (NC's scheduled above the `g_curCollision = eax` store, so it was in-block), the |= false edge
  jumps into EdgeTest's reload, and the latch is LAST, fallen into by the `fstp st(0)` (da,db > 0) block. Ours: one shared
  reload block for all four, latch right after it.
- README lever (dead re-test of the &= store): memory through a pointer is not value-tracked. `obj->m_flags & g_47bb5c`,
  `v = flags & ~m; flags = v; if (flags != v)`, `g_curBall->m_6c != x`, `g_curCollision->m_ball != g_curBall` all stay as
  code. Only the GLOBAL store `g_curCollision = nc; if (g_curCollision != nc) goto L;` folds; from it, BACKWARD labels
  (rh / mb: 0.916, the shared reload + latch move after the NC arm; andpre 0.809, m6c/or/onend 0.83-0.84, loop head 0.72)
  matter, forward ones do nothing. A 2nd re-test of the same store folds early (only the first goto counts).
- AB's `if (0) goto X;` works here too (and needs no store): best = two dead edges around the EdgeTest call,
  `edge: EdgeTest(..); edgeDone: if (0) goto edge; if (0) goto edgeDone;` -> 0.920 (EdgeTest arm gets its own reload block,
  latch after it; either goto order; same with or without decls hoisted). Applied, `// DECOMP:`. Neither edge alone does
  anything (0.913). Any edge into a label right after the NC store: 0.916 from every source. A 3rd edge (every source incl.
  after-call positions x 29 labels, b3) never beats 0.920; forward edges into the if/arm joins: no effect.
- Still open: NC's in-block reload and fstp-before-latch. Probes (volatile `g_pb = g_curBall`): after &= + ET pair 0.936
  (only the probe store + NC jumping into ET's reload + fstp after exit left); after NC 0.932. So the original's &= (and NC)
  arm had something that made the g_curBall reload part of the arm. Volatile stores on the 8 existing stores, static/
  __forceinline helpers for the trigger and polygon arms, `break`/`continue`/nested/inverted forms of the da/db chain:
  all 0.913 = HEAD or worse. permute.py --regs 60 s (6007 variants on the 0.916 form): no gain.

## Wave 40 notes (agent AE, Exchange / TBEditNotify; all negative, no src change; scratchpad/w40_AE/: rv.py = function-text
## scorer (w38_Z3 copy, PRE= prepended helpers), rvw.py = whole-file replacement scorer, e1..e4.py Exchange, t1..t5.py TBEditNotify)
- PBWonScores::Exchange 0x430550 (0.996 =). Scope blocks are inert for allocation: `{ int size = 4; ..loops..; r = ContestCall(); }`
  late, data/reply allocation in its own block, block-scoped n (`int n = counts[g]`, `for (int n = ..)`) and k: late 0.913,
  early 0.996, byte-identical to the unscoped forms. Code-free upward-exposed uses through inline helpers (`TouchV(int)`,
  `TouchR(int&)`, `TouchP(int*)` called on the uninitialised size at the top / before / after the 2nd memset, late def): 0.915,
  the touch is a separate dead web (size still edi + split). Late defs via inline `Four()`, `Keep(4)`, `Set4(int&)`, `Set4p(int*)`:
  0.913 (= plain late). Infeasible `goto lab` paths that bypass the late def (lab before `*(int*)p = in->m_780` or before the
  ContestCall, decls split for C2362): sources `if (replySize != 0x878)`, `if (!replySize)`, `if (!data)` / `if (!reply)` re-tests,
  `if (!p)`, `if (0)`, `if (*(int*)p != *(int*)counts)` after the store, `if (counts[g])` after `counts[g] = 0`, `*(unsigned
  short*)&replySize` re-test: ALL byte-identical to plain late (0.913) / HEAD (0.996), i.e. folded before allocation; volatile or
  data-dependent tests emit code (0.776-0.904); a label inside the n > 0 block breaks the loop (0.82-0.96). So no local/stack-memory
  re-test survives to allocation here (unlike wave 38's global re-test, there is no global store in Exchange to re-test).
- TBEditNotify 0x44f780 (0.973 =). bg-read index forms that might keep the address an unfolded selection temp: `((TBIColor*)pal)[field
  + 0x100]` / `[0x100 + field]`, 2-D `((TBIColor(*)[256])pal)[1][field]`, `unsigned long*` arithmetic `(ulong*)pal + 0x100 + field`,
  volatile dword source: plain 0.907 (folded); the same with the ref-bound index: 0.973 = HEAD (no lea). Dead pointer locals
  (`TBIColor* q = &pal->rgb[f];` unused, before/after the copy): DCE'd (= base). `if (q) c = *q;` with ref f: the test is folded
  (0.907, i.e. it also undoes the ref-index gain); plain `if (q)`/`if (!q)` emit tests (0.83-0.84). Store-back `*q = c` 0.908,
  `TBIColor& cc = c` 0.973 =, reference source with per-field copies 0.855 / + `c.a = s.a` 0.961. The second-load form (`c.r = q->r`,
  equiv 0.972) shows why the lea lands in eax there: the c dword becomes a CURSOR temp (edx) instead of the HEAD/orig edi web, so the
  lea takes the next cursor slot; with the ref index (keeps c edi) the lea is folded again (0.967). The whole TBI_GET_COLOR as a
  static inline function (by-value return, `TBIColor&` / `TBIColor*` out param, early `return pal->rgb[field]`): by-value
  `field` is hoisted above the pal test (0.862/0.802); `const unsigned&` / `unsigned&` / `int&` field params restore the in-arm load
  but give the plain 0.907 (0.812 for the early-return form). Open, as before: a single-use copy source address that selection
  does not fold while the c dword stays a web.

## Wave 40 notes (agent AH, marquees; all negative, no src change; scratchpad/w40_AH/: rv.py = w39_AD scorer, a1..a11.py)
- UpdateMainMarquee 0x40e2b0 / UpdateScoreMarquee 0x40bb10 (0.906 / 0.902 =). Diagnosis per README: (C1) unchanged (row
  1 inner + 2 outer + init vs py 1 inner + 1 outer + init; the original coalesces row with the zero register ebp, ours
  gives row ebx and py ebp); no merged/duplicated tails (one latch, three skip jumps in both). (B1/B2) loops/layout
  identical. (C2) the zero constant is the coalescing partner (orig h<=0 `jle` lands after the post-loop-1 `xor ebp,ebp`,
  so ebp == 0 == row on both paths). (Trunc.) one allocation (waves 36/39). Only diff: the row/py ebx<->ebp swap.
- New levers, all 0.906 / 0.902 with ours' map unless noted:
  - Duplicate IVs: a second counter `sy` (same init/step as row) used as the GetPixel y, in any init/latch order, or as the
    loop test: merged into row before counting (no extra weight). Same for reusing loop 1's i/j/x/y as row/py/col/px:
    the full 49-combo grid is byte-identical (webs are per-def; variable identity is irrelevant).
  - Inline helpers (static inline): Plot via `Dot(int,int)` / `Dot(const int&, const int&)`, the pixel test as
    `LitW(x,y,w)` / `LitWR(x,int& y,w)`, the whole cell as `Cell(col,row,px,py,w)` / with `int&` row/py: all scalar-replaced
    (0.906). `bool Lit(x,y)` / `if (x<0) return false;` forms materialise a bool (0.819). TBPoint returned by value from a
    helper 0.871.
  - TBPoint ctor shapes (cast to `const TBPoint&` of a same-layout struct): `const int&` params, init list: 0.906; default
    ctor (empty or zeroing) + field assignment 0.894 (store order only); `AHPz() = AHPz(px,py)` 0.824.
  - GetPixel return/param types (it really returns `ax | 0x10000`, the caller tests al): `unsigned & 0xff`, `(BYTE)`,
    `(char)`, BYTE/char return, `short y` / `unsigned y` / `short x, short y` params (truncation = no-op): all 0.906, so a
    no-op conversion temp on row is folded before allocation too.
  - Scope blocks around row / loop 2 / the inner body / sx / loop 1 / both: 0.906. All locals at function scope, row/py
    decl order at top: 0.906. h2 inline 0.898, h2 after `old` 0.898 (lea scheduling only), `old` before w/h 0.875.
  - Loop-1 countdown forms (`i = h; i > 0; i--`, inner `j = 0x194; j > 0`): 0.906; `i != 0` / `i` 0.898; if+do 0.796.
  - POD structs holding {px,py}, {col,row}, {row,py}, {sx,row}: scalar-replaced, 0.906.
  - row types: long 0.906, DWORD 0.891, short 0.864, char 0.863, unsigned char 0.800, unsigned short 0.789.
  - py/px as `0x5c + row*2` / `0x17e + col*2` (inner or outer): 0.797-0.827, but note the 0.827 form DOES give row the zero
    register (row coalesced with zero in ebx, py IV in ebp); it fails because h becomes a loop-2 register (ebp, `cmp ebp,ebx`
    entry test) and the zero moves to ebx for the whole function.
- Conclusion: unchanged from waves 36/39. Keep both parked.
## Wave 40 notes (agent AF, TBFont::DrawString / IntroAnim2; all negative, no src change; scratchpad/w40_AF/: rv.py = w34_R
## function-text scorer, scopegrid.py SRC ADDR = automated `{ }` scope-block grid on top of tools/edgegrid.py (strip, compile, score))
- SCOPE BLOCKS ARE NOT A LEVER on 8447 /O2 (automated, exhaustive): scopegrid.py wraps every statement range [i, j) of the same
  block in `{ }` (all nesting levels; ranges that end a declaration's scope just fail C2065). IntroAnim2: 1473 ranges, 907
  compiled, ALL byte-identical to HEAD; DrawString: 391 ranges, 193 compiled, ALL byte-identical. Scope only matters for frame
  SLOT sharing (wave 22), never for allocation/layout here. Don't grid scopes again; the tool is reusable for other functions.
- IntroAnim2 0x411b90 (0.796 =). New facts: IntroAnim1 0x4118d0 (matched, same shape without the switch) uses all four
  callee-saved registers (ebx = -1 constant + last, ebp = 0 constant + frame), so the 3-register shape is specific to IntroAnim2.
  In the original, ebx is never touched while frame, frames, skip and the -1 constant are all memory/immediates: a priority or
  spill-cost ordering cannot leave a free register unused, so either ebx was taken by a web whose every use was later
  rewritten to immediates (the -1 constant: stores/`or edi,-1` only), or frame is not a candidate. Volatile frame+skip+frames
  (diagnostic) gives the original's 0x14 frame and two entry pushes, but then the 0 constant takes ebx through the loop
  (`push ebx` in the switch arms), so "frame/frames/skip are non-candidates" alone is not the original either.
  Tried, all <= 0.796: no frame variable (`(int)t` written at every use, CSE'd temp: still ebx; `last = (int)t; t += 0.5`
  0.796, after the increment 0.790); `const int& frame = (int)t` / ref to a copy (identical); 36 type combos last
  int/unsigned/long x frame int/long x skip bool/char/uchar/BOOL (0.796, BOOL 0.787); TBWinBuffer* buf (IntroAnim1's
  spelling), hoisted `lim = frames + 25`, for(;;) form, `default: break;`, unbraced `if (..) switch`, separate frames decl,
  nested Draw ifs (0.796); break-test first 0.789; `double t` 0.771; operand swaps of the three compares 0.791-0.793.
- TBFont::DrawString 0x436200 (0.963 =). Glyph rect as an aggregate: gx/gy as TBRect fields (function scope 0.955, loop scope
  0.950), all four of gx/gy/w/h in a TBRect 0.955, `struct { int x, y; } gp = {0, 0}` 0.963 (= HEAD), without init 0.953.
  The residue stays the gy register carried across the `gy < clip.y` join (orig reloads [gy] for the dst imul and keeps
  clip.y in eax across the y block, clip.h+clip.y sum in ebx, gy+h in place in edx).

## Wave 40 notes (agent AG, TBIListBox::Update 0x4541f0 0.908 =, TBIPushButton::UpdateFrame 0x440c70 0.817 -> 0.864;
## scratchpad/w40_AG/: rv.py = w39_AC text-replacement scorer (FF=flags origin for scratch copies), sgrid.py = copy of
## tools/edgegrid.py with an `s:S>L` scope-block kind (`{` before S, `}` before L, same-depth ranges only), a*.py Update
## lists, u*.py UpdateFrame lists, sg_*.log grid runs)
- UpdateFrame: the gain is a combination; each part alone is neutral or worse (C1 weights move together). (1) remove the
  wave-18 `t_style90 = style & 2` stand-in (inline `style & 2`; alone 0.655), (2) name `unsigned b = step + m_firstFrame`
  right after the m_70 block and use it for `cur >= b`, `cur == b` and both `lo = b` (the original's `lea eax,[edi+ebp]`
  -> [esp+0x1c]; alone 0.740-0.791), (3) `a += m_numFrames - step` in the m_70 == 1 arm instead of
  `a = m_firstFrame + (..)` (alone 0.812). 1+2+3 = 0.821: the head now matches up to the span imul (first ebp, b stored at
  0x1c, `test dl,2` inline). (4) `hot = 0; a++;` instead of `a++; hot = 0;` in the m_70 == 1 arm: 0.844, ebx = a over the
  whole !(style & 0x10) region as in the original (before, ebx held hot). The `(void)m_push.style` stand-in is then
  byte-neutral (removed). (5) edgegrid on that base: `if (0) goto deadEdge;` before `lo = b` in the isPush arm, label before
  `if (m_70 == 1)` in the c++ block: 0.864 (applied, `// DECOMP:`). A second edge adds 0.001 (not applied). `c++` after the
  m_70 block (0.847 without the edge, 0.810-0.842 with it) and the edge do not stack. Left: a/hot stack slots swapped
  (orig a 0x10, hot 0x14), the m_70 == 1 arm's `mov [a],ebx` store, and ours cross-jumps the !0x10 arms' final m_frame
  stores into one tail (orig stores in each arm); the 0x10 region has lo/hi in eax/edi vs orig ebx/eax.
  Neutral (byte-identical): int instead of unsigned for any single local, declaring a/lo/hi at the top, `++a`/`a += 1`,
  `s8 ? 2 : 1` step, `step * (..)` span. Worse: isPush as int/unsigned 0.784, hot as bool 0.768, hi computed early 0.722,
  `span = step; if (style & 4) span *= 2` 0.686, b before the m_70 block 0.797, swapping `lo--`/`hi -= step` 0.831.
- Lesson: a stand-in temp that won an earlier local optimum (t_style90) can block the real one; re-test removing old
  stand-ins together with each new named temp, not one at a time.
- TBIListBox::Update (0.908 =): scope-block grid (sgrid.py `s` kind, 3351 ranges): every same-depth range byte-identical
  or worse (best 0.845); an unbalanced range scored 0.920 but changes behaviour (moves code out of an if) - check depth.
  Named temps / orders in the drag arm, all <= 0.908: `int last = m_columns.m_count - 1` for the loop (0.901) and the
  `!= count - 1` test (0.899), `TBListColumn* next`, `int& cw` for the current width, `nw` operand orders / split,
  `w` split, `m_redraw` before `m_state` (0.907), `next.width = 0` before `w += nw` (0.885); loop forms for(;;)-break
  (identical), guarded do-while (0.899). Residue unchanged (wave 39: rotated while loop's mouse reload in the latch,
  TBArray index copies tested on the copy).
