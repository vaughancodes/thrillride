# Wave 24: compiler rules, fourth pass (7 agents incl. one structural-rewrite agent)

Read CLAUDE.md, docs/agents/BRIEF.md (rules + all idioms) and **docs/agents/compiler_rules.md (waves 20-23 –
read all of it first)**, then your group file here, AND your group's wave-21..23 notes in BRIEF ("## Wave 21/22/23 idioms") and compiler_rules.md ("Wave 21/22/23 notes") (do not repeat listed dead ends). Budget ~45 min / ~80 tool calls.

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
the wave-20 rules go in compiler_rules.md (append a "Wave 24 notes" bullet under the right section);
idioms under "## Wave 24 idioms" in BRIEF.md.

Wave 24 focus: the wave-23 levers that produced 4 matches, now documented in compiler_rules.md:
- reference bound to a plain local (`int v0; int& v = v0;`) keeps all its definitions in one web, so
  `v += e` is computed in place in v's register (DrawFrame, AddLine);
- reference locals to fields bound mid-function, all needed fields together (SetClipRect: 24/160 variants);
- named local copy of a global pointer moves the global's load and operand order (PBRaft_Event);
- inline expressions per if/else arm instead of a named temp to prevent coalescing; the compiler
  cross-jumps the tails back (SlideEffect::Step);
- read the next byte before advancing so the loop-top test compares memory (bitmap DrawString).
Sweep these with a script (target × position × order) on every function where the residue is a register
choice, an operand order, an in-place vs fresh-register computation, or a load placed too early/late.
Spend budget on the 2-3 functions where they plausibly apply. Lines marked [SKIP] stay skipped.
The big.md agent works differently: see its group file.
