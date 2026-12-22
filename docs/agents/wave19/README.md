# Wave 19 hand phase (8 groups)

Read docs/agents/BRIEF.md: rules, ALL idioms (waves 12–18) and "## Tools (wave 18)". Then your group
file. Own only its files. Budget ~30 min / ~70 tool calls.

Lesson from waves 15–18: matches now come from STRUCTURAL ideas, not statement shuffling. The wave-19
permuter pass (new tools, strict behaviour guard, 5 min/function) improved only 2 of 38 functions and
matched none, so don't rely on long permuter runs. What has worked recently (look for each in your
functions):
- pointer local vs direct member-array index, chosen PER ACCESS / per field (palette: 2 matches)
- two adjacent 32-bit fields copied as one 64-bit value (Exchange 0.975 -> 0.996)
- a dead parameter reused as a local / loop variable (DrawItem 0.774 -> 0.944)
- destructor-less ctor-only temp type, `T r = T(args);` (DrawCircle 0.911 -> 0.958)
- aggregate init `= {0,0,0,0}` vs chained/field zero stores (vDraw 0.943 -> 0.989)
- operand order of every `int OP double` term; a shared variable declared once at function scope
  (GlowEffect, TBBlit16ZT matches)
- n-1 indexing; reference local `T*& w = m_arr`; writing a reused expression twice
Use `tools/permute.py --regs` only as a quick 30–60 s check AFTER a structural change (it's ~50
variants/s per target now; scratch copies need their src name or --flags-from).

Never change behaviour for score; flag stand-ins with `// DECOMP:`; no git stash/checkout/reset/
restore; no commits. End: verify owned files vs HEAD (git show HEAD:path) – no match lost, no score
below HEAD. Report matches, score changes, files, idioms under "## Wave 19 idioms" in BRIEF.
