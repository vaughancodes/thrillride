# Wave 22: apply the compiler rules, second pass (7 agents)

Read CLAUDE.md, docs/agents/BRIEF.md (rules + all idioms) and **docs/agents/compiler_rules.md (waves 20-21 –
read all of it first)**, then your group file here, AND your group's wave-21 notes in BRIEF "## Wave 21 idioms" and compiler_rules.md "Wave 21 notes" (do not repeat listed dead ends). Budget ~45 min / ~80 tool calls.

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
the wave-20 rules go in compiler_rules.md (append a "Wave 22 notes" bullet under the right section);
idioms under "## Wave 22 idioms" in BRIEF.md.

Wave 22 extra focus: compiler_rules.md now has more than the wave-20 rules: C4 operand-order rule (later-initialised
variable first in reg+reg adds), separate sum webs (Compute), struct-copy for C2 constants (DrawItem),
duplicated-tail goto (GenericProc), may-alias reads block hoisting (physics), same-lvalue arm stores are
merged before scheduling. Re-check each function against EVERY rule, especially the new ones, and spend
your budget on the 2-3 functions where a rule plausibly explains the residue rather than on all of them.
