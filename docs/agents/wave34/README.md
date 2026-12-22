# Wave 34: targeted follow-up on two leads + an EH/lifetime angle (3 agents)

Read CLAUDE.md, docs/agents/BRIEF.md (rules + all idioms) and **docs/agents/compiler_rules.md (waves 20-33 –
read all of it first)**, then your group file here, AND your group's wave-21..33 notes in BRIEF ("## Wave 21..33 idioms") and compiler_rules.md ("Wave 21..33 notes, and all "## Wave 27/29/31 –" sections") (do not repeat listed dead ends). Budget ~60 min / ~100 tool calls.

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
the wave-20 rules go in compiler_rules.md (append a "Wave 34 notes" bullet under the right section);
idioms under "## Wave 34 idioms" in BRIEF.md.

Wave 34 focus. The 9 `// EQUIV-CHECKED:` functions are OFF LIMITS. Don't rerun the permuter except as a <=60 s check.
Read every earlier note for your functions (grep compiler_rules.md / BRIEF.md for address and name) and do not repeat
listed dead ends.

## P: DrawSpans conjunct-order lead    owned: src/toolbox2/tbspans.cpp
TBBuffer::DrawSpans 0x447180 (0.965). Wave 33 (agent O notes, scratchpad/w33_O/sd5.py): the ORDER of the four
conditions in the fast-path `&&` test decides fast-loop-1's register rotation; every order starting with the y test
(or the `d->h + y` compare) gives the original's loop body byte for byte (differing instrs 125 -> 93-99), but moves
y's register in the test block from eax to edx (best 0.953 < HEAD). The original TESTS x first yet ALLOCATES as if
y came first. Find a source form with x-first test code and y-first allocation: e.g. a nested `if (y..) if (x..)`
with the x test hoisted by the compiler, precomputed bools, a separate early-out on y, `d->h + y` computed into a
local before the test, splitting the test across an inline helper (beware L2: && bool helpers thread loops),
comma expressions, or testing via the clip rect struct. Then fix the remaining offA/offB and mask-loop items.

## Q: Hash two-copy lead    owned: src/toolbox/tbfile.cpp
TBVolume::Hash 0x432450 (0.967). Wave 33 (agent N notes, scratchpad/w33_N/h*.py): two copies
`if (c == '\\') name = p + 1; if (c == ':' || c == '|') name = p + 1;` keep the `p` pointer AND the whole hash loop
exact (0.957); the only leftover is that the '\\' branch skips the ':' test but still re-checks '|', so the two
`lea esi,[ecx+1]` copies are never merged. Goal: a two-copy form where the '\\' branch also skips the '|' test
(the original's branch layout). Use L1/L2 (compiler_rules.md Wave 31) on threading: what makes the compiler thread
the '\\'-true edge past BOTH later tests? (else-if, a switch on c, known-value facts, the order of ':' / '|',
char vs int comparisons, a `goto`, J2 mutually exclusive ifs.)

## R: EH state / temporary lifetimes, then truncation    owned: src/pinball/pbintprefsadv.cpp, src/toolbox2/tbilistbox.cpp, src/toolbox/tbpushbtn.cpp
IntroAnim2 0x411b90 (0.796; wave-32 menus notes): the original never uses ebx, keeps pal/skip/t/frames/frame in
memory, edi holds 0 then `last`, and the two exception-state -1 stores are immediates; ours merges -1 with `last`
into ebp. An EH function: check every `mov [ebp-4]/[esp+N], state` against the original — state numbers and
their positions reveal which C++ objects (incl. hidden temporaries from by-value class args/returns, implicit
conversions, objects with dtors) are live where. Try: explicit `{ }` scopes around objects so their dtors run where
the original's state stores say, objects constructed/destroyed in a different order, a temporary vs a named local,
by-value vs by-reference parameters of class type, an object declared in an inner scope or at function scope.
Each live EH object can pin registers/slots, explaining the "one fewer register". After that (or if budget
remains), apply the truncation test to TBIListBox::Update 0x4541f0 (0.865; head zero in ebx) and
TBIPushButton::UpdateFrame 0x440c70 (0.817) to find their first diverging statement.

Report: per function the residue, what you tried (new only), matches gained, score changes, files touched.
