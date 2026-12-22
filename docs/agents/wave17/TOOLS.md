# Wave 17 tools agent – owns tools/verify.py, tools/udiff.py, tools/permute.py (+ new tools/ files)
Never edit src/ or include/. Never break verify.py's output format (status.sh, progress.py, dashboard
parse it): after changes, a full `ls src/*/*.cpp | xargs -P8 -n1 .venv/bin/python tools/verify.py`
must give exactly the same match set and the same scores (or explain each score change and get it
right). Commit nothing.
1. Scratch-flags bug: verify.py/udiff.py/permute.py pick compile flags by the file's src/<folder>;
   a copy outside src/ gets the default (/GX) flags. Add `--flags-from src/<folder>/x.cpp` (or infer
   from a `// FLAGS-FROM:` header / the original path) so scratch copies compile like the real file.
   Also let verify.py accept files outside src/ (agents have hit this).
2. udiff false alarm: on a store of a relocated immediate the masking also blanks the stack offset,
   so `mov [esp],R` vs `mov [esp+0x24],R` shows as a difference. Mask only the reloc bytes.
3. Register-focused permuter mode: `permute.py --regs`: mutations that tend to move register
   allocation without changing behaviour – add/remove (void)x references, split/merge a temp
   (write a reused expression twice / introduce a temp), declaration-order and block-scope moves of
   locals, `T*& r = m_arr` reference locals, n-1 index rewrite, chained vs separate zero inits,
   zero-init order sweeps – ranked by the register-aware verify score. Validate on one already-solved
   case from BRIEF (e.g. revert TBClipSpans 0x41b4b0 to its HEAD~1 text in a scratch copy and see if
   --regs finds the match). Document usage in BRIEF.md under "Tools (wave 17)".
Report what changed and the validation results.
