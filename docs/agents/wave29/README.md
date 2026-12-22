# Wave 29: compiler-behaviour investigations, round 3 (3 agents)

Same method as wave 20 (docs/agents/wave20/README.md): instead of rewording functions, find out WHAT in the
source makes MSVC 6 (c2.dll 12.00.8447, tools/compilers/toolchains/msvc-6.00-8447) take a decision, using tiny
standalone test files compiled with the real toolchain (wibo ../thug2/tools/wibo; flags as in
config/flags.json). Start from a reduced copy of a real stuck function, shrink it while the odd choice persists,
then vary one thing at a time until you know the trigger. Write rules with minimal examples into
docs/agents/compiler_rules.md under a new "## Wave 29 – <topic>" section. Then apply them to your functions
(owned files below; behaviour-identical only; `// DECOMP:` on stand-ins). Verify owned files vs HEAD at the end
(no match lost, no score below HEAD). No git stash/checkout/reset/restore, no commits.

Read CLAUDE.md, docs/agents/BRIEF.md and ALL of docs/agents/compiler_rules.md first — especially every note on
your topic from waves 20–28 (they list many failed spellings; do not repeat them, explain them).
Budget ~50 min / ~90 tool calls. Useful prior tooling: scratchpad/w20_layout/ (cc.sh, midret.py, rule.py),
scratchpad/w20_regs/ (cc.sh, show.sh), scratchpad/w25_draw/lp.py (prints one block per variant),
scratchpad/w25_big/lay.py (where marker blocks land).
Wave-27 tooling: scratchpad/w27_regs/seq.py (scratch-register cursor per block), scratchpad/w27_xj/ (merge
probes), scratchpad/w27_E/lay.sh + exits.py + epi.py (layout / exit placement). Wave-28 per-group notes in
compiler_rules.md ("Wave 28 notes (...)") and BRIEF "## Wave 28 idioms" hold this wave's starting diagnoses.

## G: backward edges to a mid-function exit    owned: src/pinball/pbinit.cpp, src/pinball/pbphys.cpp, src/pinball/pbinetscore.cpp, src/toolbox/tbbutton.cpp
Puzzle: under E2 (reverse post-order, target before fall-through) a block that reaches the exit should be laid
out before it, yet the original has jumps going BACK to an exit placed mid-function. SetTableMusic 0x427fd0
(0.839: ON arm's two failing tests jump back to the earlier exit; OFF arm stores immediate 0 → maybe an else),
FollowWire 0x407fc0 (0.910: in-loop return falls into the exit, null-callback jump after the loop goes back to
it). Hypotheses to test with probes: post-layout ret-block merging that keeps the FIRST copy (E3/D1 interplay);
loop rotation / loop-exit placement; `return` inside a loop body vs after it; a do/while or for(;;) with the
exit as the loop's natural successor; layout of `__try`-free functions with a dead store before ret. Find any
matched function in the repo with the same shape (scratchpad/w27_E/exits.py lists the 23 mid-function rets).
Also re-check PBPlunger_Update 0x42b300 (else-arm placement) and TBButtonNextTab 0x43f7a0 (latch threading,
per-edge reload) with whatever you learn. EndBall 0x426cf0 is in your pbinit.cpp but belongs to H: apply H's
patch only if H's report gives one (H will put it in scratchpad/w29_H/endball.patch; check before finishing).

## H: the one hidden temp    owned: src/toolbox2/tbbmptext.cpp, src/tbl6main/part1.cpp (EndBall: work in a scratch copy of pbinit.cpp, leave a tested patch at scratchpad/w29_H/endball.patch for G)
Three functions where the F1/F2 cursor proves the original allocated exactly one more short-lived temp at a
known point, with no source form found: DrawString 0x456280 (main-body block one step behind, after the `&` arm's
len--), PBInit_EndBall 0x426cf0 (from the extra-balls Message3T vtable load on; duplicating Message3T in both
arms of `g_47bdc4 > 1` makes every later register match, 0.790, but is not merged), MysteryAward 0x10003620
(balls loop one step ahead). Systematically catalogue what can produce an invisible temp that consumes one
cursor step: copies merged before or after allocation (D1 pre-scheduling sink, D2 post-layout merge), dead
loads removed after allocation, a test whose value is recomputed (e.g. `if (x)` then `x` reused), a temp for a
compare folded into flags, a struct copy, a cast/truncation, an inlined accessor returning a member, a
volatile-free double read, `?:` materialisation. Probe each in a tiny function and record which consume a
cursor step without leaving an instruction. Then try those forms at the known spots.

## I: register-priority and frame-slot ties    owned: src/pinball/pbgrid.cpp, src/pinball/pbintmain.cpp, src/pinball/pbinthigh.cpp, src/pinball/pbintcred.cpp, src/toolbox/tbfile.cpp, src/toolbox/tbfont.cpp, src/toolbox2/tbsound.cpp
When C1 reference counts are equal or the original contradicts them, what breaks the tie? Cases:
PBBall::GridCheck 0x407740 (equiv 0.956, last 5 instrs: frame homes of scalar-replaced prev/cur swapped; one
extra `fld prev.z` flips to the original's layout — a tie on memory refs), UpdateMainMarquee 0x40e2b0 / Update-
ScoreMarquee 0x40bb10 (original ranks py over row though counts favour row), CreditsScroll 0x408600 (shade gets
the higher reg despite font's ~29 refs vs 7), TBVolume::Hash 0x432450, TBFont::DrawString 0x436200 (gy kept in eax
across a join), Stream::Play 0x44c950 (i/pr swapped). Probe: equal-count ties broken by declaration order, first
reference, last reference, web number / live-range start, live-range length, type size, address-taken-ness, loop
depth weighting variants (x2? x4? x8?), whether a `(void)s.f` or dead store counts (wave 28 found struct-field
`(void)` counts for C4). For frame slots: slot order by first def, by size, by ref count, by scalar-replacement
order of struct fields. PBInet_NewAccountDialog 0x42a680 (pass vs r for ebp) is in G's file: leave a patch at
scratchpad/w29_I/newaccount.patch if you find one.

Report: rules found (with minimal examples), matches gained, score changes, files touched, patches left for others.
