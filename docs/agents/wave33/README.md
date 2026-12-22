# Wave 33: targeted wave on the closest functions (3 agents)

Read CLAUDE.md, docs/agents/BRIEF.md (rules + all idioms) and **docs/agents/compiler_rules.md (waves 20-32 –
read all of it first)**, then your group file here, AND your group's wave-21..32 notes in BRIEF ("## Wave 21..32 idioms") and compiler_rules.md ("Wave 21..32 notes, and all "## Wave 27/29/31 –" sections") (do not repeat listed dead ends). Budget ~60 min / ~100 tool calls.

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
the wave-20 rules go in compiler_rules.md (append a "Wave 33 notes" bullet under the right section);
idioms under "## Wave 33 idioms" in BRIEF.md.

Wave 33 focus: a long permuter sweep (build/coord/perm32.log: ~1.2M variants, 720 s default + 480 s --regs per
function) found NO match; don't rerun the permuter except as a <=60 s check. The 9 `// EQUIV-CHECKED:` functions
are OFF LIMITS. Each agent owns 2-3 of the closest functions; depth over breadth. Read EVERY earlier wave note for
your functions first (grep compiler_rules.md/BRIEF.md for the address and name) and list the dead ends in your
report so you don't repeat them.

## M: permuter near misses    owned: src/pinball/pbflip.cpp, src/toolbox/tbfont.cpp, src/toolbox2/tbilistbox.cpp
The sweep improved three of these without matching; its best variants (NOT verified equivalent, may contain
non-semantic-preserving rewrites — check every diff hunk by hand) are:
  build/permute/PINBALL_0x00404830.best.cpp (NewFlipper 0x404830, distance 56.7 -> 48.0, now equiv 0.943)
  build/permute/PINBALL_0x00436200.best.cpp (TBFont::DrawString 0x436200, 36.8 -> 30.2, now 0.963)
  build/permute/PINBALL_0x004541f0.best.cpp (TBIListBox::Update 0x4541f0, 136.0 -> 125.4, now 0.865)
Diff each against src/, explain WHY each hunk helped (in terms of the rules), keep only behaviour-identical parts,
then push from there. TBIListBox::vDraw 0x4548b0 (equiv 0.991) is in the same file: try it too.

## N: one-residue functions    owned: src/pinball/pbwon.cpp, src/toolbox2/tbbfile.cpp, src/toolbox/tbfile.cpp
PBWonScores::Exchange 0x430550 (0.996: only where `size = 4` is stored; wave-32 menus notes: a volatile late def
gets slot/order/loads exactly but swaps in/n between ebp/ebx), TBBFile::FindChunk 0x44d8b0 (0.978: only the
`first:` block placement, B2/G3), TBVolume::Hash 0x432450 (0.967: only the strip loop's `p + 1` strength
reduction, wave-32 toolbox notes). Each has a single localized residue: build a minimal probe of just that
region, find the trigger, then apply.

## O: register residues    owned: src/toolbox2/tbedit.cpp, src/toolbox2/tbspans.cpp, src/toolbox2/tbsound.cpp
TBEditNotify 0x44f780 (0.973: the original's dead `lea edx` — see wave-30/31 notes), TBBuffer::DrawSpans 0x447180
(0.965: open items listed in wave-30/32 big notes), TBSoundDeviceDirect::Play 0x44b0b0 (0.938; permuter best
variant build/permute/PINBALL_0x0044b0b0.best.cpp, 62.1 -> 61.6, unverified) and Stream::Play 0x44c950 (0.956,
wave-32 io_core coalescing diagnosis).

Report: per function the residue, what you tried (new only), matches gained, score changes, files touched.
