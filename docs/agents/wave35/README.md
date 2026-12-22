# Wave 35: targeted wave, marker test + ?: lever (3 agents)

Read CLAUDE.md, docs/agents/BRIEF.md (rules + all idioms) and **docs/agents/compiler_rules.md (waves 20-34 –
read all of it first)**, then your group file here, AND your group's wave-21..34 notes in BRIEF ("## Wave 21..34 idioms") and compiler_rules.md ("Wave 21..34 notes, and all "## Wave 27/29/31 –" sections") (do not repeat listed dead ends). Budget ~60 min / ~100 tool calls.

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
the wave-20 rules go in compiler_rules.md (append a "Wave 35 notes" bullet under the right section);
idioms under "## Wave 35 idioms" in BRIEF.md.

Wave 35 focus. The 9 `// EQUIV-CHECKED:` functions are OFF LIMITS. Permuter only as a <=60 s check.
Read every earlier note for your functions (grep compiler_rules.md / BRIEF.md for address and name); don't repeat
dead ends. Wave 34 matched two functions with two new tools — use them FIRST on every function:
- **Marker test (agent P, DrawSpans; BRIEF "## Wave 34 idioms", scratchpad/w34_P/):** where scratch registers
  (eax/ecx/edx) are rotated one step vs the original from some block on, insert ONE throwaway temp
  (`g_mk1 = g_mk0;`, scratch copy only) at each candidate point before the divergence. Where it fixes the later
  registers, the original had one more short-lived temp there; where it makes things worse, ours has one too
  many (H1). Then find the real source form: named local vs inline expression (a named local used only in its
  block takes NO cursor step; the same sum inline does), struct field vs cached local, etc.
- **`?:` condition lever (agent Q, Hash):** when a test is right as one `||` statement for layout but needs
  several statements for registers, write its first part as `a ? true : (b || c)` (stops early threading, G3).

## S    owned: src/toolbox2/tbilistbox.cpp, src/toolbox2/tbedit.cpp
TBIListBox::vDraw 0x4548b0 (equiv 0.991; `m_drawn++` scratch reg ours edx / orig ecx = one cursor step; plus the
zero-store order of r/clip), TBEditNotify 0x44f780 (0.973; the original's dead `lea edx` = an extra temp the
compiler allocated then killed — marker test tells you where it sits in the cursor order).
TBIListBox::Update 0x4541f0 is also in your file: do not edit it unless you find its head zero.

## T    owned: src/tbl6main/part1.cpp, src/toolbox/tbfont.cpp
MysteryAward 0x10003620 (0.983; balls loop cursor one step ahead per wave 28; layout residue first per waves 30/32),
TBFont::DrawString 0x436200 (0.963; gy carried in eax across the y-clip join vs the original's reload).

## U    owned: src/toolbox2/tbsound.cpp
TBSoundDeviceDirectStream::Play 0x44c950 (0.956; i/pr swap, wave-32/33 coalescing diagnosis) and
TBSoundDeviceDirect::Play 0x44b0b0 (0.938; minp/pr/best regs, the missing bestIdx in ebp). Note: their permuter
"best" variant added volatile reads — rejected.

Report: per function the residue, what you tried (new only), matches gained, score changes, files touched.
