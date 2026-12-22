# Wave 15 (small, targeted: 3 agents, budget-limited)

Read docs/agents/BRIEF.md first (all rules apply: 8447 compiler, keep behaviour-identical higher
scores, never change behaviour for score, never git stash/checkout/reset/restore, no commits,
regressions forbidden). Each agent owns ONLY the files listed for it; touch nothing else and no
headers unless the brief says so. Budget: stop after about 25 minutes of work or ~60 tool calls,
whichever first. Permuter: at most 60 s, --jobs 2, only within ~10 differing instructions.

Each agent attacks a short list of specific leads written down by earlier waves (read the named
notes first; do not repeat shapes already listed as tried).

## A: loops (tables)        files: src/tbl6main/part2.cpp, src/tbl6a/tbl6a.cpp
- TBL6MAIN 0x1000b6c0 Fn1000b6c0 (0.996) and TBL6A 0x10002240 UpdateLamps (0.990): the two
  loop-counter increments at the loop bottom come out swapped. One cause probably fixes both.
  Notes: docs/agents/tbl6ab.md, tbl6main1.md (Wave 14 sections), BRIEF "Wave 14 idioms" item 3.
- Then TBL6A 0x10001770 Car::Advance (0.984): two pops scheduled early.

## B: register re-reads (toolbox / menus)   files: src/toolbox/tbbutton.cpp, src/pinball/pbintmain.cpp, src/pinball/pbinthigh.cpp
- PINBALL 0x440180 TBButtonRedrawRect (0.913): the original re-reads b->m_buffer from memory after
  the `TBRect clip` zero stores; a volatile hack gives 0.982 with every later register right. Find
  a natural shape that forces the re-read (e.g. a call/alias between, the read inside a helper, the
  clip init via a function, different declaration point). Revert wave 14's operand swap if needed.
- PINBALL 0x40e2b0 UpdateMainMarquee (0.906) and 0x40bb10 UpdateScoreMarquee (0.902): after the
  first loop the original carries 0 in ebp into the second loop; ours reloads 0 into ebx. One
  fix should match both. Notes: docs/agents/pbint.md "Wave 14 (menus)" (18 placements tried).

## C: equiv/near-miss sweep (pinball core)   files: src/pinball/pb3d.cpp (PBTable::Free), src/pinball/pbgrid.cpp (ClosestPoints, FloorPoint), src/toolbox2/tbbfile.cpp (FindChunk)
- PINBALL 0x401540 PBTable::Free (equiv 0.990), 0x406c80 ClosestPoints (0.984),
  0x407b10 PBBall::FloorPoint (equiv 0.979), 0x44d8b0 TBBFile::FindChunk (0.978).
  Check the per-file notes in docs/agents/ for what was tried.

Report: matches gained, score changes, files touched, idioms appended to BRIEF.md "Wave 15 idioms".
Verify every owned file at the end against HEAD (git show HEAD:path) – no function may lose match
or drop below its HEAD score.
