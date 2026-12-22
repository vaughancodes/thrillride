# Wave 26: compiler rules, sixth pass (7 agents incl. one structural-rewrite agent)

Read CLAUDE.md, docs/agents/BRIEF.md (rules + all idioms) and **docs/agents/compiler_rules.md (waves 20-25 –
read all of it first)**, then your group file here, AND your group's wave-21..25 notes in BRIEF ("## Wave 21..25 idioms") and compiler_rules.md ("Wave 21..25 notes") (do not repeat listed dead ends). Budget ~45 min / ~80 tool calls.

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
the wave-20 rules go in compiler_rules.md (append a "Wave 26 notes" bullet under the right section);
idioms under "## Wave 26 idioms" in BRIEF.md.

Wave 26 focus. The wave-24 levers still apply (see compiler_rules.md). New wave-25 levers to sweep:
- inline budget: whether MSVC inlines a call depends on how many small inline calls FOLLOW it in the
  function (Init: 6 setters after Clear made Decrement out-of-line) -- check any residue that is a call
  inlined in one build and not the other;
- jump threading removes re-tests only when the tested variable has a known constant inside the loop;
  re-assigning it in the loop condition (`while (!(back = flags & 4))`) keeps them (NextTab);
- reuse a parameter's register for a computed flag (`flags &= 4`) with an entry copy for the other bits;
- globals that the original treats as one object: declaring them as members of one struct changes alias
  analysis (a store to one member blocks loads of the others) and moves loads late (NewGame);
- different bindings per macro expansion copy (TBEditNotify);
- capture-first `||` ordering to avoid a known-constant path into a join (Update layout).
Prefer the highest-score functions in your list (>= 0.95): a single residue there is one lever away
from a match. Spend budget on the 2-3 functions where a lever plausibly applies. [SKIP] stays skipped.
The big.md agent works differently: see its group file.
