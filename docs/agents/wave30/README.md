# Wave 30: apply the wave-29 rules (7 agents incl. one structural-rewrite agent)

Read CLAUDE.md, docs/agents/BRIEF.md (rules + all idioms) and **docs/agents/compiler_rules.md (waves 20-29 –
read all of it first)**, then your group file here, AND your group's wave-21..29 notes in BRIEF ("## Wave 21..29 idioms") and compiler_rules.md ("Wave 21..28 notes, and all "## Wave 27 –" and "## Wave 29 –" sections") (do not repeat listed dead ends). Budget ~45 min / ~80 tool calls.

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
4. Only then try structural idioms from BRIEF, and `permute.py --regs` for at most 60 s as a check.

Lines marked [SKIP] are a build difference (compiler_rules.md A1): don't work on them.
Rules: no git stash/checkout/reset/restore, no commits, touch only owned files, `// DECOMP:` on stand-ins,
verify owned files vs HEAD at the end (no match lost, no score below HEAD). New rules or corrections to
the wave-20 rules go in compiler_rules.md (append a "Wave 30 notes" bullet under the right section);
idioms under "## Wave 30 idioms" in BRIEF.md.

Wave 30 focus: apply the wave-29 rules (compiler_rules.md "## Wave 29 –" sections G/H/I; BRIEF "## Wave 29 idioms").
Wave 29 matched PBInit_EndBall by H1. For EVERY function in your list, run these checks first:
- H1 cursor over-step: if seq.py (scratchpad/w27_regs/seq.py) shows a one-step register lag/lead from some block on,
  DON'T assume a hidden temp in the original. In a scratch copy delete (or replace with a constant) each candidate
  statement before the divergence in turn; if every later register then matches, that statement's load takes a
  cursor step the original's didn't. Typical: `g = (g + 1) % n` / RMW on a global, a load feeding lea. Fix with a
  `*(volatile T*)&g` read of just that load (`// DECOMP:` stand-in) or a spelling that loads late. Tools:
  scratchpad/w29_H/order.py, eb.py. Top candidates: MysteryAward 0x10003620, DrawString 0x456280, BonusCountDown,
  DrawSpans fast-path loop 1, UpdateLamps latch, TBEditNotify.
- I1 frame slots: more memory refs (fld/lea/spill) = lower address; tie -> local whose last memory reference is
  later gets the higher slot; for spill homes, field loaded first gets the lower home. Check every function whose
  residue is swapped [esp+N] offsets.
- I2 register ties: the winner depends on OTHER live locals (even ones that end up in memory), e.g. whether w/h can
  take a register. Try making a contemporaneous local a global/param/address-taken, or give it fewer refs.
- G3: a re-test of a known GLOBAL is threaded and pulls its target block up; `?:` stops threading.
Spend budget on the 2-3 functions where a rule plausibly applies. [SKIP] stays skipped.
The big.md agent works differently: see its group file.
