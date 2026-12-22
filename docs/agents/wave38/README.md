# Wave 38: targeted wave, follow-up leads + volatile-store barrier (4 agents)

Read CLAUDE.md, docs/agents/BRIEF.md (rules + all idioms) and **docs/agents/compiler_rules.md (waves 20-37 –
read all of it first)**, then your group file here, AND your group's wave-21..37 notes in BRIEF ("## Wave 21..37 idioms") and compiler_rules.md ("Wave 21..37 notes, and all "## Wave 27/29/31 –" sections") (do not repeat listed dead ends). Budget ~60 min / ~100 tool calls.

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
the wave-20 rules go in compiler_rules.md (append a "Wave 38 notes" bullet under the right section);
idioms under "## Wave 38 idioms" in BRIEF.md.

Wave 38 focus. The 9 `// EQUIV-CHECKED:` functions are OFF LIMITS. Permuter only as a <=60 s check.
Read every earlier note for your function (grep compiler_rules.md / BRIEF.md for address and name, especially
the wave 35-37 notes); don't repeat dead ends. Levers (BRIEF "Wave 34..37 idioms"):
- **Volatile-store barrier (wave 37 NewGame):** `*(volatile T*)&x = v;` on an EXISTING store keeps its own code
  but blocks the scheduler/optimizer from moving memory ops across it and can change what is kept in registers.
  Acceptable only on a store that already exists (no added reads/writes, behaviour identical), marked
  `// DECOMP:`. Volatile READS change register choice and are NOT acceptable unless the read already exists and
  the codegen of that read is unchanged.
- **Source-order goto block (wave 37 Plunger):** a block the compiler seems to have threaded may be a real
  source block reached by `goto`; a bare label + re-test the compiler can thread away costs no code.
- Probe -> read-back (35), marker test (34), `?:` (34), if/else join re-test (36), aggregate slot order (36),
  truncation to separate an arm's own residue from pressure (37).

## Z1    owned: src/pinball/pbphys.cpp
FollowWire 0x407fc0 (0.910): wave 37 pinned it — with the m_pos-first arm order the loop is byte-identical once
the hit block's `b->m_pos = b->m_pos + ...` is deleted; residue is the &b->m_pos CSE temp (edx) beating p1.y for
ebx. Need one code-free reference on p1.y or one fewer on the CSE. Try: volatile-store barrier on an existing
m_pos/vel store (breaks the CSE across it?), p1 as aggregate member, p1.y read back from the vertex it came from.

## Z2    owned: src/tbl6main/part1.cpp
MysteryAward 0x10003620 (0.983): wave 35 — one throwaway temp in the a7 block / at `balls` / inside the Fn194 loop
gives the original loop+post-loop regs; per-arm copies constant-fold. Also the a8/a9/a10 stub layout. Try the
read-back lever and volatile-store barrier on an existing store in the a7 path, goto-source-order block.

## Z3    owned: src/pinball/pbwon.cpp
PBWonScores::Exchange 0x430550 (0.996): `size = 4` store late, but size live across the 2nd memset (wave 36).
Try a volatile-store barrier on an existing store (the size store itself into its record field, the memset-
adjacent stores), and stores of size into the record that already exist read back.

## Z4    owned: src/pinball/pbinit.cpp
PBInit_SetTableMusic 0x427fd0 (0.839): wave 37 — original has `cur` live when `d` defined but not across the
call; mid-function exit after OFF. Try volatile-store barrier on the existing `g_4893ec = 0` store (it is the
constant-substitution site), goto-source-order with the exit block placed after OFF in source.

Report: residue, what you tried (new only), matches gained, score changes, files touched.
