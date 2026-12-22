# Wave 36: targeted wave, the read-back lever (3 agents)

Read CLAUDE.md, docs/agents/BRIEF.md (rules + all idioms) and **docs/agents/compiler_rules.md (waves 20-35 –
read all of it first)**, then your group file here, AND your group's wave-21..35 notes in BRIEF ("## Wave 21..35 idioms") and compiler_rules.md ("Wave 21..35 notes, and all "## Wave 27/29/31 –" sections") (do not repeat listed dead ends). Budget ~60 min / ~100 tool calls.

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
the wave-20 rules go in compiler_rules.md (append a "Wave 36 notes" bullet under the right section);
idioms under "## Wave 36 idioms" in BRIEF.md.

Wave 36 focus. The 9 `// EQUIV-CHECKED:` functions are OFF LIMITS. Permuter only as a <=60 s check.
Read every earlier note for your functions (grep compiler_rules.md / BRIEF.md for address and name); don't repeat
dead ends. Tools, in this order:
- **Probe first:** a store `g_probe = v;` (scratch copy only, diagnostic) at candidate points tells you WHICH
  variable needs ONE more use and WHERE to get the original's allocation (wave 35 agent U: only `g_probe = minp`
  just before the loop increment worked; the same probe with other variables did not).
- **Read-back lever (wave 35, matched both sound Play functions):** a use that leaves NO code: read the value
  back through a pointer/struct you just stored it into or loaded it from, so the compiler merges the read with
  an existing load (`best = &g_ch[i]; minp = best->priority;` where the compare already loaded best->priority).
  Variants to try: `v = s.f` right after `s.f = v`, `v = *p` after `*p = v`, re-reading a member that was just
  compared, `x = arr[i]` where arr[i] was just loaded, assigning from a field the existing code already reads.
- Also: known-value store under an existing compare (J1), marker test (wave 34), `?:` condition (wave 34).

## V: marquees    owned: src/pinball/pbintmain.cpp, src/pinball/pbinthigh.cpp
UpdateMainMarquee 0x40e2b0 (0.906) / UpdateScoreMarquee 0x40bb10 (0.902): the original ranks py over row; one
extra row reference in the inner loop (wave 30: `if (row == 0) row = 0;` gives the exact register map but a dead
test) reproduces it. Find the code-free form: e.g. row re-read from something the loop already loads, or
row assigned from an existing load. Fix one, then port to the other.

## W: grid    owned: src/pinball/pbgrid.cpp
PBBall::GridCheck 0x407740 (equiv 0.956): K2 says prev needs one more use BEFORE the edge loop (a register-level
use right after `Vec3 prev = first;` counts; after the loop doesn't); K3 open lead: "a pre-loop use of prev that
compiles to an instruction that is already there" — exactly the read-back lever (e.g. prev.z re-read from the
vertex it was copied from, or `first`'s field re-read from prev). Then GridCheckBall 0x4071b0 (0.913, D3
per-arm g_curBall reloads) if budget remains. Do not edit ClosestPoints (EQUIV-CHECKED).

## X: io    owned: src/pinball/pbwon.cpp, src/toolbox2/tbbfile.cpp
PBWonScores::Exchange 0x430550 (0.996): `size` must be live across the point where edi is pinned (second memset's
rep stos / counts loop) while being stored late; wave 33 notes. A read-back of size through the record it is
written into may supply the liveness without code. TBBFile::FindChunk 0x44d8b0 (0.978): `first:` placement
after a late-threaded jump (G3); wave 33 notes.

Report: per function the residue, what you tried (new only), matches gained, score changes, files touched.
