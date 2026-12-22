# Wave 25: compiler rules, fifth pass (7 agents incl. one structural-rewrite agent)

Read CLAUDE.md, docs/agents/BRIEF.md (rules + all idioms) and **docs/agents/compiler_rules.md (waves 20-24 –
read all of it first)**, then your group file here, AND your group's wave-21..24 notes in BRIEF ("## Wave 21..24 idioms") and compiler_rules.md ("Wave 21..24 notes") (do not repeat listed dead ends). Budget ~45 min / ~80 tool calls.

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
the wave-20 rules go in compiler_rules.md (append a "Wave 25 notes" bullet under the right section);
idioms under "## Wave 25 idioms" in BRIEF.md.

Wave 25 focus: the wave-24 levers (5 matches), all in compiler_rules.md "Wave 24 notes":
- reference-bound POINTER locals (`T* p0 = ..; T*& p = p0; p--;`) keep a separate step instead of a folded lea (TBReadRawBitmap);
- stack slots are shared between same-SIZED non-overlapping locals: split or merge struct locals to change which
  slot a value lands in (AddLine: 16-byte box -> two 8-byte points);
- late-folded constants: a dead computation in the original (value computed and stored, never read) often comes
  from a vector/struct op with a constant 0/1 component that is only folded after dead-code removal (SegmentsCross);
- reuse a dead/consumed PARAMETER as a local so it lives in the argument's register (GenericButtonClick, fastcall);
- move an `||` test into an if/else chain as its last arm to get the original's shared compare block;
- two named copies of the same pointer, one per sub-expression, set each product's operand order (PBArle_Draw);
- named int locals read before a run of stores fix store order (DrawItem).
Sweep with scripts (target x position x order). Spend budget on the 2-3 functions where they plausibly apply.
Lines marked [SKIP] stay skipped. The big.md agent works differently: see its group file.
