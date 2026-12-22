# Wave 32: apply the wave-31 rules (6 agents incl. one structural-rewrite agent)

Read CLAUDE.md, docs/agents/BRIEF.md (rules + all idioms) and **docs/agents/compiler_rules.md (waves 20-31 –
read all of it first)**, then your group file here, AND your group's wave-21..31 notes in BRIEF ("## Wave 21..30 idioms") and compiler_rules.md ("Wave 21..30 notes, and all "## Wave 27/29/31 –" sections") (do not repeat listed dead ends). Budget ~45 min / ~80 tool calls.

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
the wave-20 rules go in compiler_rules.md (append a "Wave 32 notes" bullet under the right section);
idioms under "## Wave 32 idioms" in BRIEF.md.

Wave 32 focus: apply the wave-31 rules (compiler_rules.md "## Wave 31 –" sections J/K/L). 23 functions remain
(the 9 A1/A2 build-difference functions are now `// EQUIV-CHECKED:` and are OFF LIMITS: do not touch them).
For EVERY function in your list, run these checks first:
- J1 phantom priority reference: the ONLY known code-free reference that counts for register priority is a store
  of a value the variable is already known to hold because of an EXISTING compare on that same variable
  (`if (b == 7) { b = 7; ... }`, `case 7: b = 7;`, the store must be followed by a later use). Wherever a register
  tie/swap is left (C1/I2), look for an existing compare on the loser and add the known-value store inside the
  branch (`// DECOMP:` stand-in). J2: identical statements in separate `if`s on mutually exclusive values count
  once per copy but are merged back into one block.
- L2 threading trigger: a bool built from && / || and then branched on inside a loop (inline helper
  `return a && b;`, `bool b = a && b; if (b)`) makes that loop's re-tests get threaded away. If the original keeps
  a re-test that ours drops, look for such a helper/flag and write the condition directly in the `if` (macro or
  inline expansion). Conversely, if ours keeps a re-test the original threads, introduce one. Check the seven
  inline helpers returning && / || listed in compiler_rules.md L3 for every function that calls them.
- L1: a known-equal store (`x = 0` where x is known 0) disables same-condition threading of x (b) but not
  branch-fact propagation (a); reassignment from an expression disables both.
- K2: frame slots: in-loop memory refs decide; a register-level use of a struct local right after its init
  (before the loop) also counts, the same use after the loop does not.
Spend budget on the 2-3 functions where a rule plausibly applies. The big.md agent works differently: see its file.
