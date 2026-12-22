# Wave 5 — near-miss sweep (all remaining wip/equiv, grouped by file)

Read first: CLAUDE.md, docs/agents/BRIEF.md (esp. "Wave 4 idioms" and "Rule: never change behaviour
for score"), and the per-package notes in docs/agents/ for your files.

Your list: docs/agents/wave5/<group>.txt (MODULE:addr size status score file, largest first). You own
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
- Append genuinely new idioms to BRIEF.md under "Wave 5 idioms" (append only, one line each).

## Report (short)
Matches gained (addr/name), notable score gains, files/headers touched, idioms added.
