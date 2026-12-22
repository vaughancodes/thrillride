# Wave 31: compiler-behaviour investigations, round 4 — phantom references (3 agents)

Same method as wave 20 (docs/agents/wave20/README.md): instead of rewording functions, find out WHAT in the
source makes MSVC 6 (c2.dll 12.00.8447, tools/compilers/toolchains/msvc-6.00-8447) take a decision, using tiny
standalone test files compiled with the real toolchain (wibo ../thug2/tools/wibo; flags as in
config/flags.json). Start from a reduced copy of a real stuck function, shrink it while the odd choice persists,
then vary one thing at a time until you know the trigger. Write rules with minimal examples into
docs/agents/compiler_rules.md under a new "## Wave 31 – <topic>" section. Then apply them to your functions
(owned files below; behaviour-identical only; `// DECOMP:` on stand-ins). Verify owned files vs HEAD at the end
(no match lost, no score below HEAD). No git stash/checkout/reset/restore, no commits.

Read CLAUDE.md, docs/agents/BRIEF.md and ALL of docs/agents/compiler_rules.md first — especially every note on
your topic from waves 20–30 (they list many failed spellings; do not repeat them, explain them).
Budget ~50 min / ~90 tool calls. Useful prior tooling: scratchpad/w20_layout/ (cc.sh, midret.py, rule.py),
scratchpad/w20_regs/ (cc.sh, show.sh), scratchpad/w25_draw/lp.py (prints one block per variant),
scratchpad/w25_big/lay.py (where marker blocks land).
Wave-27 tooling: scratchpad/w27_regs/seq.py (scratch-register cursor per block), scratchpad/w27_xj/ (merge
probes), scratchpad/w27_E/lay.sh + exits.py + epi.py (layout / exit placement). Wave-28 per-group notes in
compiler_rules.md ("Wave 28 notes (...)") and BRIEF "## Wave 28 idioms" hold this wave's starting diagnoses.
Wave-29/30 tooling also: scratchpad/w29_H/order.py + eb.py (cursor walk), scratchpad/w29_I/ (slot/tie probes),
scratchpad/w30_physics/v.py (parallel variant scorer), scratchpad/w30_menus etc. Read every "Wave 30 notes" bullet.

Common theme: in each case the original evidently had ONE MORE use of a variable that counts in the compiler's
decisions (register priority, frame-slot order, known-value propagation) but emits NO instruction. Known
survivors so far: `r = 1;` inside `if (r == 1)` (wave 30, NewAccountDialog: +1 priority ref, no code);
`(void)s.f` / `s.f = s.f` on a struct-local field (wave 28, counts for C4 operand order); `if (row == 0) row = 0;`
(gives the marquee's exact register map but leaves a dead `test/jne`). Known NON-survivors: (void)x on scalars,
self-assign on scalars, dead stores, +0/*1, casts (H2 list). Build a systematic catalogue first: for each candidate
form, measure in a tiny probe (a) does it change register priority, (b) frame-slot order, (c) const propagation /
jump threading, (d) does it emit code. Candidates to include: assignment of a value already known equal (`x = 0`
right after `if (x == 0)`, `x = k` inside `case k:`), `x = x` under a condition, redundant re-assignment of a
param, compare-and-assign idioms (`if (x > m) x = m` with known bounds), `?:` selecting the same var, `x |= 0`,
`x &= ~0`, dead loop-carried copies, `do {} while(0)` wrappers, unreachable `if (0)` uses, `__assume`, returning a
var already returned, unused reference bindings (`int& r = x;` then r used), address-of a local passed to an
inline function that ignores it, struct-field vs scalar versions of each. Write it into compiler_rules.md as a table.

## J: phantom REGISTER-priority references    owned: src/pinball/pbintmain.cpp, src/pinball/pbinthigh.cpp, src/toolbox2/tbilistbox.cpp, src/toolbox/tbfile.cpp
UpdateMainMarquee 0x40e2b0 (0.906) / UpdateScoreMarquee 0x40bb10 (0.902): `if (row == 0) row = 0;` in the inner
loop reproduces the original's register map exactly except a dead test — find the code-free form of that extra row
use. TBIListBox::Update 0x4541f0 (0.851): the original keeps 0 in ebx from entry; its head must contain uses of 0 that
count but leave no code. TBVolume::Hash 0x432450 (0.945; wave-30 `int d = this - buf + 0x140` variant 0.918 has only a
this/name ebx/esi swap left — see Wave 30 notes toolbox_a, scratchpad/w30_tba/).

## K: phantom MEMORY references / frame slots    owned: src/pinball/pbgrid.cpp
PBBall::GridCheck 0x407740 (equiv 0.956, last 5 instrs = prev.z/cur.z homes swapped). I1 says more memory refs →
lower address, tie → later last mem ref gets higher slot; one real extra `fld prev.z` flips it. Wave 30 showed I1's
tie rule predicts OUR layout, so the original's prev had a memory reference that counted and left no code (or I1
is incomplete — refine it). Probe what counts as a memory ref for slot ordering without emitting: dead loads of a
field, a field passed by value to an inline function that drops it, `&prev` taken and discarded, a struct copy
that is later fully overwritten, compare of a field with itself, prev used in a folded constant expression.
Then GridCheckBall 0x4071b0 (0.913, D3 per-arm g_curBall reloads) if budget remains.

## L: suppressing known-value propagation / jump threading    owned: src/toolbox/tbbutton.cpp, src/pinball/pbinit.cpp, src/pinball/pbphys.cpp, src/toolbox2/tbbfile.cpp
TBButtonNextTab 0x43f7a0 (0.883): a volatile read of the direction flag at the loop-1 test reproduces the original's
bottom re-test (so the original's flag was NOT a known constant in loop 1) but costs registers (0.854). Find the
non-volatile source that makes the compiler forget a value: assignment through a pointer/reference alias, passing
&flag to a call, a flag that is a struct member / param / global, a re-assignment from a call result, a loop where
the flag is written on some path, comparisons the optimizer can't fold (bit tests vs ==). G3/G4: a re-test of a
known GLOBAL is threaded and pulls its target up; find which forms are threaded vs folded vs kept. Apply to
SetTableMusic 0x427fd0 (0.839, mid-function exit; G4 says the last arm lost its fall-in before layout),
FollowWire 0x407fc0 (0.910, same G4 shape), FindChunk 0x44d8b0 (0.978, `first:` block after a threaded jump).

Report: the catalogue (form → priority / slot / threading / code), matches gained, score changes, files touched.
