# Wave 18 hand phase (8 groups, after the --regs permuter pass)

Read docs/agents/BRIEF.md (rules; all idioms incl. Wave 17 and "## Tools (wave 17)"), then your
group file. Own only its files. Budget ~30 min / ~70 tool calls.

New this wave: `tools/permute.py --regs` (register/slot mutations) already ran 90 s on every function
here; 28 improved. For an improved function, START from build/permute/<MOD>_<addr>.best.cpp: read it,
check it is behaviour-identical (reject reads-before-write, reordered calls, stale values; the
rewrites are regex-checked, not parsed), apply it if faithful and it scores higher, then work from
there. Use `--regs` yourself on top of any hand change (`--time 60 --jobs 2`, or `--file` on a
scratch copy; scratch copies now get the right flags automatically). Combine hand ideas + --regs:
the tool is good at slot/order/temp sweeps, you are good at structure (pointer vs array access per
field, ctor-only temp types, else-arm shapes, which array a loop pointer is based on).

Never change behaviour for score; flag stand-ins with `// DECOMP:`; no git stash/checkout/reset/
restore; no commits. End: verify owned files vs HEAD (git show HEAD:path) – no match lost, no score
below HEAD. Report matches, score changes, files, idioms appended under "## Wave 18 idioms" in BRIEF.
