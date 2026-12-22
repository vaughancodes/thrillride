# Wave 27: compiler-behaviour investigations, round 2 (3 agents)

Same method as wave 20 (docs/agents/wave20/README.md): instead of rewording functions, find out WHAT in the
source makes MSVC 6 (c2.dll 12.00.8447, tools/compilers/toolchains/msvc-6.00-8447) take a decision, using tiny
standalone test files compiled with the real toolchain (wibo ../thug2/tools/wibo; flags as in
config/flags.json). Start from a reduced copy of a real stuck function, shrink it while the odd choice persists,
then vary one thing at a time until you know the trigger. Write rules with minimal examples into
docs/agents/compiler_rules.md under a new "## Wave 27 – <topic>" section. Then apply them to your functions
(owned files below; behaviour-identical only; `// DECOMP:` on stand-ins). Verify owned files vs HEAD at the end
(no match lost, no score below HEAD). No git stash/checkout/reset/restore, no commits.

Read CLAUDE.md, docs/agents/BRIEF.md and ALL of docs/agents/compiler_rules.md first — especially every note on
your topic from waves 20–26 (they list many failed spellings; do not repeat them, explain them).
Budget ~50 min / ~90 tool calls. Useful prior tooling: scratchpad/w20_layout/ (cc.sh, midret.py, rule.py),
scratchpad/w20_regs/ (cc.sh, show.sh), scratchpad/w25_draw/lp.py (prints one block per variant),
scratchpad/w25_big/lay.py (where marker blocks land).

## D: cross-jumping / tail merging    owned: src/supt/crypt.cpp, src/pinball/pbgrid.cpp, src/pinball/tbbuffer_draw.cpp, src/tbl6main/part1.cpp, src/toolbox2/tbbfile.cpp
Our compiler merges identical tails that the original keeps apart, or merges at a different stage
(before vs after scheduling). Functions: CryptRead 0x42c480 (orig keeps two `test ebp; je; jmp delete`
copies), GridCheckBall 0x4071b0 (orig keeps three `mov ecx,[g_curBall]; jmp latch` copies), DrawBitmap
0x4191e0 (orig merges case 2 into case 3's `row =` BEFORE scheduling), MysteryAward 0x10003620 (balls
block placed before its a8–a10 predecessors), FindChunk 0x44d8b0 (`first:` block placement).
Questions: when does MSVC 6 cross-jump (minimum tail length? identical register assignment required? only
blocks ending in jmp/ret? only within one switch?), and in which phase (before/after scheduling, before/after
register allocation)? What source shape keeps two identical tails apart (different EH state, a call vs
inline, a volatile, different block nesting, a label that is a jump target, `__asm` is NOT allowed)?
Also: which shape makes the merge happen before scheduling (so a hoistable load stays in the shared block)?

## E: block layout / exit placement    owned: src/pinball/pbinit.cpp, src/pinball/pbinetscore.cpp, src/pinball/pbintprefsadv.cpp, src/toolbox2/tbilistbox.cpp
Functions: SetTableMusic 0x427fd0 (orig: OFF arm first falling into a mid-function exit, ON arm after it,
ON's last statement is a plain store), PBPlunger_Update 0x42b300 (orig keeps the `!pressed` test inline),
PrefsAdvScreen 0x411390 (one shared epilogue where ours duplicates it per switch case), TBIListBox::Update
0x4541f0 (capture subtree out of source order; current source has a capture-first stand-in).
Questions: the full MSVC 6 block-ordering algorithm (wave 20 B2 + wave 23/26 notes are partial): how are
the arms of an if/else ordered, where does the return block go, when is the epilogue duplicated (size limit?
number of predecessors? EH frames?), how does jump threading interact with layout. Build a predictor like
B1's and check it on 20+ matched functions with mid-function exits (scratchpad/w20_layout/midret.py finds them).

## F: scratch-register rotation    owned: src/toolbox/tbwindow.cpp, src/pinball/pbintmain.cpp, src/pinball/pbinthigh.cpp, src/pinball/pbintcred.cpp, src/toolbox2/tbbmptext.cpp (EndBall's pbinit.cpp belongs to E: leave a tested patch in scratchpad)
Functions: TBParentWndProc 0x434100 (4 contiguous blocks rotated by one), UpdateMainMarquee 0x40e2b0 /
UpdateScoreMarquee 0x40bb10 (row joined with the function-wide zero register in the original), CreditsScroll
0x408600 (ebx/edi/ebp rotation), TBBitmapTextControl::DrawString 0x456280 (main-loop scratch rotation),
PBInit_EndBall 0x426cf0 (read-only for you: pbinit.cpp belongs to E; leave a patch in scratchpad).
Questions: how MSVC 6 picks among FREE scratch registers (eax/ecx/edx) when C1 priorities tie or don't apply:
order of temp creation? last-freed register? operand position? And when does it coalesce a variable with a
constant register (row with the zero in ebp)? Build tiny repros that show a one-step rotation and find the trigger.
