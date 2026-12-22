# Wave 10 — near-miss sweep, round 6

Read first: CLAUDE.md, docs/agents/BRIEF.md (esp. "Wave 4 idioms" and "Rule: never change behaviour
for score"), and the per-package notes in docs/agents/ for your files.

Your list: docs/agents/wave10/<group>.txt (MODULE:addr size status score file name, largest first). You own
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
- Append genuinely new idioms to BRIEF.md under "Wave 10 idioms" (append only, one line each).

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
- Scratch files: use ONLY /tmp/claude-1000/s/175663998388/scratchpad/w10_<group>/ (create it).
- If you hit a usage-limit warning, finish your current edit, verify, and report what is left.

## Wave 10 notes
- Scores were recomputed: verify.py now uses difflib with autojunk=False, so long functions score much
  higher than before (TBParentWndProc 0.66 -> 0.945, IntroAnim2 0.49 -> 0.888). Scores in your list are
  the new ones. For long functions also count differing instructions (tools/udiff.py) — that is the
  real distance.
- Read BRIEF.md "Wave 9 idioms" (about 35 lines). Strongest wave-9 levers: combination scripts over
  declaration order / statement order / scope (DrawRotated, PBLoadGame needed two changes at once);
  separate globals that are really struct fields (PrefsCommand, TBHotspotAtMouse: check the absolute
  address); small static inline helpers for repeated member-chain calls (one ToScreen helper matched 3
  PBMap functions); `int m = mode; if (m == 1)` for cmp-vs-dec; memset constructors; early return
  instead of wrapping the body in an if; single shared DefWindowProc after a WndProc switch.
- Reusable combination scorers from wave 9 (copy into your own scratch dir, don't edit in place):
  /tmp/claude-1000/s/175663998388/scratchpad/w9_menus/combo.py (spec file of text alternatives),
  /tmp/claude-1000/s/175663998388/scratchpad/w9_toolbox_a/vt.py (masked differing bytes/instructions),
  /tmp/claude-1000/s/175663998388/scratchpad/w9_tables/sc.py (score a scratch copy without touching src/).
- Leads left open in wave 9: `#pragma optimize("y", off)` reproduces IntroAnim2's register shortage and
  `#pragma optimize("s", on)` the shared switch epilogue in small tests — check whether the original
  file used such a pragma around those functions (other files in this game do use #pragma optimize).
- A separate web-port effort is running in port/. It never edits src/ or include/; do not touch port/.
- Delete stray compiler output (e.g. vc60.pdb in the repo root) if your commands create it.
