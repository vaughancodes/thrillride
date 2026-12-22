# Wave 16 (full wave, 8 groups; usage-limited)

Read docs/agents/BRIEF.md first, including the "Wave 14 idioms" and "Wave 15 idioms" sections, then
your group file here. All rules apply (8447 compiler; never change behaviour for score; keep
behaviour-identical higher scores; flag stand-ins like `volatile` with a `// DECOMP:` comment and
prefer natural shapes; never git stash/checkout/reset/restore; no commits; regressions forbidden).

Wave 15 lesson: targeted leads won 4/9. So START with the leads earlier waves wrote down for your
functions (docs/agents/*.md per-file notes, the "Wave 14 (<group>)"/"Wave 15" sections, BRIEF idioms),
apply the new wave-15 idioms where they fit (n-1 indexing for pointer-before-counter increments;
reference local `T*& w = m_arr;` for [reg+reg+ofs] operand order; a variable instead of an equal
constant to add a reference and flip operand order), and don't repeat shapes listed as tried.

Budget: stop after ~30 minutes or ~70 tool calls. Permuter max 60 s, --jobs 2, only within ~10
differing instructions. If the session usage guard pauses you, stop cleanly with files at a
verified state (never leave a half-edit).

End: verify every owned file against HEAD (git show HEAD:path) – no function may lose match or drop
below its HEAD score. Report: matches gained, score changes, files touched, idioms appended to BRIEF
under "Wave 16 idioms", and leads written to the per-file notes.
