# Wave 13 — the remaining near-misses

Read first: CLAUDE.md, docs/agents/BRIEF.md (esp. "Wave 4 idioms" and "Rule: never change behaviour
for score"), and the per-package notes in docs/agents/ for your files.

Your list: docs/agents/wave13/<group>.txt (MODULE:addr size status score file name, largest first). You own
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
- Append genuinely new idioms to BRIEF.md under "Wave 13 idioms" (append only, one line each).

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
- Temporary copies of source files for baselines must live in build/w13_<group>/, never under src/.
- Scratch files: use ONLY build/w13_<group>/ (create it; build/ is git-ignored).
- If you hit a usage-limit warning, finish your current edit, verify, and report what is left.

## Wave 13 notes
- Every function left is a near-miss earlier waves failed on. Before touching one, read its notes in
  docs/agents/<pkg>.md (incl. the "Wave 12" sections) and do NOT repeat a shape listed as tried.
- Read BRIEF.md "Wave 12 idioms" and "Rule (wave 12): build on higher-scoring variants" first. Wave 12's
  matches all came from SHAPE idioms found by hand, e.g.: callee-saved pushes are shrink-wrapped only
  when the register's region has a single exit (early return -> push at entry; merged exits -> late
  push); per-case `r = true;` keeps a bool in bl through a switch; a `hit` flag set in each arm then
  `if (!hit) return;` makes MSVC keep the FIRST copy of a shared tail; struct copy vs field stores fixes
  operand order of sums; a new local in a dead parameter's stack slot explains an unconditional store.
  For each residue ask "what source shape makes MSVC emit THIS block order / register / push placement?"
  and test hypotheses in a 10-line standalone .cpp before editing the real file.
- Permuter: now beam search, ranks by verify's score, ~3x faster (precompiled headers). Use it ONLY on
  functions within ~10 differing instructions, at most 60 s per run, `--jobs 2`, seeded with your best
  saved variants. Wave 12 spent long stretches on permuter queues that found nothing; don't wait on it.
- Reject any permuter/variant output that changes behaviour (reads before writes, reordered calls,
  stale values) — check against the original disassembly.
- verify.py needs paths under src/: experiment in the real file, verify, revert from your saved copy.
- Group io_core = the former toolbox2_io and game_core lists (one agent owns both).
- The port in port/ links all of src/. Don't edit port/. Keep extern names consistent per address.
- If you hit a usage-limit warning, finish your current edit, verify, and report what is left.
