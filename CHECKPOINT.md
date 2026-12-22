# Checkpoint — 2026-12-19 (after wave 2)

Game code: 1684/2059 functions match (52.3% of bytes), 25 equiv, 249 wip, 101 todo.
TBL6B 100%; TBL6MAIN 65.7%; TBL6A 62.3%; PINBALL 49.6%; TOOLBOX 49.0%. WONDLL not started.
Function totals grew from 1594 as agents found functions Ghidra missed (vtable/callback-only).
By count 82% match; by bytes 52% — what's left is the large functions and near-misses.

Wave 2: 9 agents (+ forks), interrupted once by the 5-hour usage limit, resumed. Notes per package in
docs/agents/<pkg>.md; carry-overs for wave 3 at the end of docs/agents/BRIEF.md.

Wave 3 plan:
1. Header merges: scoreboard (pbscore.h/pbdrawB.h/pbfx.h), toolbox2 tbiui.h -> toolbox/tbbutton.h,
   toolbox1 tbbitmap.h names, TBAvi virtual dtor (0x42ebd0).
2. ~100 unattempted large functions (lists in each notes file).
3. ~250 wips: many share suspected SP6-vs-12.00.8447 codegen residue (fastcall arg load before pushes,
   late callee-saved pushes, test byte vs shr/test, sub;jns, byte narrowing). Sourcing the exact VC6 SP
   (cl 12.00.8447) would likely flip a large share of them.
4. Later phase: WONDLL middleware (4909 functions).

Wave 3 finding: the Pinball near-miss sweep (50 wips >= 0.95) matched only 6 for ~276K tokens. Most
residue is register scheduling or suspected compiler version. Don't spend LLM tokens on wip sweeps again
until either the exact compiler (cl 12.00.8447) is available or an automated permuter exists.

# After wave 3 — 2026-12-19
1745/2070 functions match (55.8% of bytes), 28 equiv, 270 wip, 27 todo. TBL6MAIN 71.6%, TOOLBOX 54.4%,
PINBALL 51.0%, TBL6A 62.3%, TBL6B 100%. Scoreboard headers merged into include/pinball/pbscore.h.
Yield: fresh functions ~50-60% match on first serious attempt now (they're the big ones); wip sweeps
~5-10%. Remaining 27 todo: TBIEditButton block 0x43a350-0x43d420 and a few others (lists in notes).
Next best lever: automated permuter for the 270 wips (no LLM tokens), or the exact compiler 12.00.8447.
