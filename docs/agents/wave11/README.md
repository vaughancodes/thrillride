# Wave 11 — newly found functions, then near-misses

Read first: CLAUDE.md, docs/agents/BRIEF.md (esp. "Wave 4 idioms" and "Rule: never change behaviour
for score"), and the per-package notes in docs/agents/ for your files.

Your list: docs/agents/wave11/<group>.txt (MODULE:addr size status score file name, largest first). You own
those files exclusively; other agents own the other lists. Shared headers: additive changes only; if a
declaration must change, re-verify every src file including that header.

## Order of work (maximise matched bytes per token)
1. Triage pass (cheap): for each function, look at `.venv/bin/python tools/udiff.py <file> 0xADDR`
   for a minute. If the remaining diff fits a known idiom from BRIEF.md (scope blocks for stack slots,
   `(char)` on bool-ish int tests, `(char)(x >> n) & 1` for shr/test, `||` merge of branches ending in
   the same call, parameter order of __fastcall callees, inline budget via helper split, store order =
   source order, typed-pointer copy -> lea, ...) fix it right away.
2. Then the largest functions first. Low scores (< 0.6) usually mean a structural mismatch (wrong
   inlining, wrong loop/switch shape, missing inline helper, wrong types): re-read the original
   disassembly (`tools/diff.py --orig MODULE 0xADDR <n>`) and restructure rather than tweak.
3. Close ones (only a few differing instructions): `.venv/bin/python tools/permute.py MODULE:0xADDR
   --time 90 --jobs 1` after a fresh verify of the file. The permuter only writes exact matches.

Budget: ~5 honest attempts per function, then move on. Stop when you have worked through the list or
your context is getting long; finish with a report rather than running out mid-edit.

## Rules
- Never git stash/checkout/reset/restore. Baselines via `git show HEAD:path`.
- Before finishing, verify every file you touched and confirm no function that matched at HEAD
  regressed and no score went down below its HEAD value (revert such a change).
- Behaviour must stay identical to the original (see BRIEF rule).
- Append genuinely new idioms to BRIEF.md under "Wave 11 idioms" (append only, one line each).

## Report (short)
Matches gained (addr/name), notable score gains, files/headers touched, idioms added.

## Wave 8 notes
- Compiler: verify.py now defaults to the game's own toolchain (msvc-6.00-8447, the c2.dll recorded
  in the Rich headers). Scores in your list were measured with it. Do not set THRILLRIDE_MSVC.
  8447 differs from the SP6 compiler earlier waves used in small ways (e.g. it merges stack pops after
  consecutive cdecl calls), so re-try anything earlier notes wrote off as "compiler residue".
- The source now has developer-style comments (comment pass). Keep them; update a comment if you change
  what the code does. Comments go ABOVE the `// FUNCTION:` line, never between it and the function
  (verify.py pairs the annotation with the next ~10 lines). Matching notes start with `// DECOMP:`.
- `#line`/`__LINE__` files (pbanim, pbinit, pbdraw, pbarle, pbsupt, pbtblapi, pbswitchtable,
  pbdraw_tb.h): adding or removing lines shifts asserted line numbers; re-check with verify.
- Read BRIEF.md "Wave 7 idioms" first. New in wave 7: file-`static` globals (fixed the "delete g_x"
  pattern on 7 screens); static class member for guard-bit atexit stubs; `Vec3` as a plain struct;
  unoptimised functions place locals by a hash of their names (rename locals to move slots);
  `continue;` shapes; free functions that look like members are often `__fastcall`; switch-case store
  order and function-scope locals shared across cases; `while(1){...; if(i>=N) break;}` for two-array walks.
- Your list includes functions earlier waves worked on; check docs/agents/<pkg>.md and their "Still
  open" notes, but do re-test with the new compiler.
- Mismatches can be real behaviour bugs (waves 5-7 found eleven): if the original does something the
  source doesn't, fix the source to match the original.
- Temporary copies of source files for baselines must live in the scratchpad, never under src/.
- Scratch files: use ONLY /tmp/claude-1000/s/175663998388/scratchpad/w11_<group>/ (create it).
- If you hit a usage-limit warning, finish your current edit, verify, and report what is left.

## Wave 11 notes
- NEW this wave: a Ghidra gap pass found 78 game functions (19.7 KB) that auto-analysis never defined,
  because nothing calls them directly (reached only through vtables, window/dialog procedures, timer and
  hotspot callbacks, or the table-DLL API pointer table). They are at the TOP of your list marked `todo`
  / `(NEW: ...)`. Do these FIRST: writing a function from scratch usually reaches match faster than
  another round on a near-miss. Pseudocode is in build/ghidra_c/<Bin>/<addr>.c; check config/functions
  for its size, and `tools/diff.py --orig MODULE 0xADDR <n>` for the disassembly.
  - The suggested file is the one holding the nearest preceding function; keep address order within the
    file. If the address sits between two files, or it is clearly a different class, choose the right one.
  - Find who references it (the vtable, callback table or `TBCreateWindow`/hotspot call that passes its
    address) — that tells you its name, class and signature. Wire the reference up in the source if the
    existing code passes a stub or a 0 where the original passes this function.
  - Small ones (< 16 bytes) are usually thunks, scalar/vector deleting destructors, or one-line virtuals.
  - The web port has working (non-matching) reimplementations of some of these in
    port/src/missing_*.cpp (missing_tblapi.cpp: 0x425480, 0x42df30, 0x42e100, 0x417fa0, 0x417900;
    missing_procs.cpp, missing_wndproc.cpp, missing_pushbtn.cpp, missing_editbtn.cpp). Read them as a
    reference for behaviour; never edit port/.
- After the new functions, continue with the near-misses below them (same approach as wave 10).
- Read BRIEF.md "Wave 10 idioms". Scorer scripts from wave 10 are in the scratchpad w10_* dirs.
- A web port in port/ compiles src/ too. Keep src/ compiling with no warnings-as-errors surprises; don't
  edit port/.
- Delete stray compiler output (e.g. vc60.pdb in the repo root) if your commands create it.
