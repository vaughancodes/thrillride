# Wave 28: apply the wave-27 rules (7 agents incl. one structural-rewrite agent)

Read CLAUDE.md, docs/agents/BRIEF.md (rules + all idioms) and **docs/agents/compiler_rules.md (waves 20-27 –
read all of it first)**, then your group file here, AND your group's wave-21..27 notes in BRIEF ("## Wave 21..26 idioms") and compiler_rules.md ("Wave 21..26 notes, and the three "## Wave 27 –" sections") (do not repeat listed dead ends). Budget ~45 min / ~80 tool calls.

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
the wave-20 rules go in compiler_rules.md (append a "Wave 28 notes" bullet under the right section);
idioms under "## Wave 28 idioms" in BRIEF.md.

Wave 28 focus: apply the three wave-27 rule sets (compiler_rules.md "## Wave 27 –" sections; they produced
3 matches: TBParentWndProc, CryptRead, PrefsAdvScreen). For EVERY function in your list, run these checks first:
- F1/F2 scratch-register cursor: run scratchpad/w27_regs/seq.py on ours vs orig. If ours is k cursor
  steps behind/ahead from some block on, the original had k more/fewer hidden temps there — usually a
  `goto`/shared statement in ours that the original wrote out as its own copy (merged away after
  allocation), or vice versa. Rewrite that one spot.
- D1/D2 tail merging: if the original keeps identical cleanup copies that ours merges (or the reverse),
  check for an earlier `if (a || b) return X;` — splitting it into one if per condition stops the merge;
  joining separate ifs into `||` enables it. if/else arms ending in the same statement are sunk before
  scheduling; switch cases never are.
- E1 epilogue budget: the epilogue is copied into predecessors when its cost (pops + 3/6 for add esp +
  1/3 for ret) is <= 9, or <= 10 for the FIRST function emitted in the .cpp. If ours copies/doesn't copy
  the epilogue differently, check whether the function is first in its file; an empty or inline function
  placed before it changes the budget (`// DECOMP:` stand-in). Known lead: TBBuffer::DrawBitmap 0x4191e0
  goes 0.948 -> 0.963 with an empty function before it in tbbuffer_draw.cpp.
- E2 layout: reverse post-order, conditional target before fall-through (use scratchpad/w27_E/lay.sh).
Known leads: DrawString 0x456280 and EndBall 0x426cf0 have one hidden cursor temp (see F4 notes);
UpdateMain/ScoreMarquee need py ranked above row (F3); SetTableMusic probably needs a post-layout ret merge.
Spend budget on the 2-3 functions where a rule plausibly applies. [SKIP] stays skipped.
The big.md agent works differently: see its group file.
