# Wave 39: targeted wave, the dead re-test layout edge (4 agents)

Read CLAUDE.md, docs/agents/BRIEF.md (rules + all idioms) and **docs/agents/compiler_rules.md (waves 20-38 –
read all of it first)**, then your group file here, AND your group's wave-21..38 notes in BRIEF ("## Wave 21..38 idioms") and compiler_rules.md ("Wave 21..38 notes, and all "## Wave 27/29/31 –" sections") (do not repeat listed dead ends). Budget ~60 min / ~100 tool calls.

For EVERY function in your list, before any rewording, do this diagnosis and write one line per function
in your report:
1. **Register rule (C1/C2):** compute the loop-weighted reference counts of the variables that land in the
   wrong registers. Then look in the ORIGINAL disassembly for merged tails (identical instruction runs at the
   end of several arms reached by jumps) and duplicated tails (the same code copied into several arms). A
   merged tail may have been written in every arm in the source (each copy counts); a duplicated tail was
   one statement. Rewrite to match, behaviour-identical. This found TBStrings::Get and the TBIPushButton
   ctor after 15+ failed spellings.
2. **Loop-base rule (B1):** for loops whose pointer is based on the wrong array, apply the fold in B1 to
   your source and to the original's access order; change the reference order/count, not the spelling.
3. **Constant-in-register (C2) and block layout (B2):** check whether they explain the residue.
4. **Truncation test (new, top-down):** in a scratch copy, cut the function off after a block (return early with
   the same return type) and compare just the prefix to the original's prefix (scratchpad/w34_*/; compare
   instructions up to the cut). Binary-search for the FIRST statement whose registers/slots diverge and fix there
   first; a divergence early in the function cascades. (Truncation lowers register pressure, so a prefix
   that matches only proves the divergence is later or pressure-driven; note which.)
5. Only then try structural idioms from BRIEF, and `permute.py --regs` for at most 60 s as a check.

Lines marked [SKIP] are a build difference (compiler_rules.md A1): don't work on them.
Rules: no git stash/checkout/reset/restore, no commits, touch only owned files, `// DECOMP:` on stand-ins,
verify owned files vs HEAD at the end (no match lost, no score below HEAD). New rules or corrections to
the wave-20 rules go in compiler_rules.md (append a "Wave 39 notes" bullet under the right section);
idioms under "## Wave 39 idioms" in BRIEF.md.

Wave 39 focus. The 9 `// EQUIV-CHECKED:` functions are OFF LIMITS. Permuter only as a <=60 s check.
Read every earlier note for your functions (grep compiler_rules.md / BRIEF.md for address and name, especially
wave 35-38 notes); don't repeat dead ends.
**Main lever (wave 38, matched SetTableMusic + MysteryAward):** right after an existing store to a global/memory
value, a re-test of that value that is known-false + `goto L`: `g = 1; if (!g) goto L;`. It emits NO code (folded
from the store after layout/allocation) but its edge exists at block-layout time, so it moves the join L / exit
blocks, and which arm holds it can shift the scratch-register rotation. Re-tests of LOCALS fold too early (no
effect); re-tests of flags after `|=` stay as real code. Try every existing store in the relevant region and
every useful target label. Also: volatile-store barrier on existing stores (37), source-order goto block (37),
probe/read-back (35), marker test (34), `?:` (34), aggregate slot order (36), truncation (37).

## AA    owned: src/pinball/pbgrid.cpp
GridCheckBall 0x4071b0 (0.913): layout — the loop increment/test must go to the function end with per-branch
g_curBall reloads (wave 36: a `g_pb = g_curBall` probe at the end of the `&= ~g_47bb5c` branch alone does it).
That branch stores to memory: dead re-test of that store + goto. Do not edit ClosestPoints (EQUIV-CHECKED).

## AB    owned: src/pinball/pbphys.cpp
FollowWire 0x407fc0 (0.910): wave 38 — needs a path from the d block past the hit-block add that leaves no code;
any guard before the add gives the original's code exactly (0.952, but adds a test). The arms store b fields
(m_wireSeg, m_vel, m_wireDir, m_e8): dead re-test of one of them (`b->m_wireSeg = s; if (b->m_wireSeg != s) goto
past_add;`), also of globals stored nearby. Note Z1 saw `b->m_wireSeg == seg` kept as real code: try `!=` of
the exact stored value, and stores of constants (`b->m_e8 = 0; if (b->m_e8) goto`).

## AC    owned: src/toolbox2/tbilistbox.cpp, src/toolbox/tbpushbtn.cpp
TBIListBox::Update 0x4541f0 (0.865; original zeroes ebx at entry for the head compares — something in the head
makes 0 a register candidate) and TBIPushButton::UpdateFrame 0x440c70 (0.817; style kept in edx across all six
tests). Try the dead re-test edge in their heads and the other wave 34-38 levers. vDraw also lives in
tbilistbox.cpp: don't regress it.

## AD    owned: src/pinball/pbintmain.cpp, src/pinball/pbinthigh.cpp
UpdateMainMarquee 0x40e2b0 / UpdateScoreMarquee 0x40bb10 (~0.90): row needs ONE extra inner-loop reference with
no code (wave 30 `if (row == 0) row = 0;` gives the exact map but leaves a dead test). A known-value re-test on
memory folds late: find a store in or near the inner loop (Plot / buffer writes, globals) whose re-test with a
goto can give row its reference, or a form where row's re-test folds late. Fix one, port to the other.

Report: residue, what you tried (new only), matches gained, score changes, files touched.
