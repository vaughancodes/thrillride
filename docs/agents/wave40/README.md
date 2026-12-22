# Wave 40: the last 8 (4 agents)

Read CLAUDE.md, docs/agents/BRIEF.md (rules + all idioms) and **docs/agents/compiler_rules.md (waves 20-39 –
read all of it first)**, then your group file here, AND your group's wave-21..39 notes in BRIEF ("## Wave 21..39 idioms") and compiler_rules.md ("Wave 21..39 notes, and all "## Wave 27/29/31 –" sections") (do not repeat listed dead ends). Budget ~60 min / ~100 tool calls.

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
the wave-20 rules go in compiler_rules.md (append a "Wave 40 notes" bullet under the right section);
idioms under "## Wave 40 idioms" in BRIEF.md.

Wave 40 focus. The 9 `// EQUIV-CHECKED:` functions are OFF LIMITS. TIME CAP: 75 minutes per agent, then write
notes and report. Read every earlier note for your functions (grep compiler_rules.md / BRIEF.md / docs/agents/
edgegrid_results.md for address and name); don't repeat dead ends.
The dead-edge lever is EXHAUSTED for these (tools/edgegrid.py ran full single + pair grids; see edgegrid_results.md).
Fresh levers to try, systematically (automate grids where you can: tools/edgegrid.py's scaffolding — parallel
compile, scoring, caching, function stripping — is reusable; extend it with new insertion kinds rather than
hand-writing variants):
- **Scope blocks:** wrap ranges of statements in `{ }` / move declarations into inner blocks to end lifetimes early
  (MSVC6 allocates per-scope; the original may have had block-local temporaries).
- **Inline helpers:** the original may have called small `inline`/`__inline` helpers or macros (TB toolbox style)
  that create/kill temporaries and CSE boundaries; try extracting candidate sub-expressions/blocks into static
  inline functions (by value / by reference params) and macros.
- **Temporaries:** named local vs inline expression for each multi-use expression (wave 34 marker logic), and
  struct/aggregate copies (wave 36 slot order).
- **Types/casts:** signed/unsigned/char/short/int of locals and of compare operands, explicit casts on loads.
- **Volatile-store barrier** on existing stores (wave 37), read-back (wave 35), `?:` (wave 34), goto source-order (37).
- **Toolchain-flag sanity:** none (8447 /O2 is settled) — don't spend time there.

## AE    owned: src/pinball/pbwon.cpp, src/toolbox2/tbedit.cpp
PBWonScores::Exchange 0x430550 (0.996): size live across 2nd memset's rep stos but stored late (waves 33/36/38).
TBEditNotify 0x44f780 (0.973): the original's dead `lea edx` = an unfolded address temp (wave 35 diagnosis).

## AF    owned: src/toolbox/tbfont.cpp, src/pinball/pbintprefsadv.cpp (IntroAnim2)
TBFont::DrawString 0x436200 (0.963): gy kept in eax across the y-clip join vs the original's reload (wave 35).
IntroAnim2 0x411b90 (0.796): original behaves as if one fewer callee-saved register; -1 as immediate (wave 34).

## AG    owned: src/toolbox2/tbilistbox.cpp, src/toolbox/tbpushbtn.cpp
TBIListBox::Update 0x4541f0 (0.908 after edgegrid; drag-arm while-loop layout residue, wave 39 AC).
TBIPushButton::UpdateFrame 0x440c70 (0.817; style in edx across six tests, wave 34/39). vDraw also in this file:
don't regress it.

## AH    owned: src/pinball/pbintmain.cpp, src/pinball/pbinthigh.cpp
UpdateMainMarquee 0x40e2b0 / UpdateScoreMarquee 0x40bb10 (~0.90): row needs one extra inner-loop reference that
survives to register allocation then becomes a no-op self-copy (wave 39 AD mechanism note). Try inline helpers
taking row by value/reference, scope blocks, the TBPoint built via a helper/ctor, row as a different type.

Report: residue, what you tried (new only), matches gained, score changes, files touched.
