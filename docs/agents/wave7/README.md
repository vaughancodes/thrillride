# Wave 7 — near-miss sweep, round 3

Read first: CLAUDE.md, docs/agents/BRIEF.md (esp. "Wave 4 idioms" and "Rule: never change behaviour
for score"), and the per-package notes in docs/agents/ for your files.

Your list: docs/agents/wave7/<group>.txt (MODULE:addr size status score file, largest first). You own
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
- Append genuinely new idioms to BRIEF.md under "Wave 7 idioms" (append only, one line each).

## Report (short)
Matches gained (addr/name), notable score gains, files/headers touched, idioms added.

## Wave 7 notes
- Read BRIEF.md "Wave 4/5/6 idioms" first: wave 5 found that most "compiler-version
  residue" was source shape (`__fastcall` on parameterless game functions, `while (1)` for unrotated
  loops, writing duplicate case tails out, `cond ? 1 : 0`, implicit vs user-written virtual dtors,
  inline budget via helper splits). Re-test every function previous notes wrote off as residue.
- Your list includes functions earlier waves already worked on; check docs/agents/<pkg>.md and the
  "Still open" notes before repeating an attempt that already failed.
- Mismatches can be real behaviour bugs (wave 5 found five): if the original does something the
  source doesn't (an extra call, different flags/sizes), fix the source to match the original.
- Temporary copies of source files for baselines must live in the scratchpad, never under src/.
- Scratch files: use ONLY /tmp/claude-1000/s/175663998388/scratchpad/w7_<group>/ (create it). Other agents
  share the scratchpad; generic paths like scratchpad/base/ get clobbered.

## Group-specific targets
- menus_delete: FIRST crack the open "delete g_x" pattern (BRIEF.md, menus entry: PrefsScreen,
  HighScore/NetScoreScreen, VaultScreen, Credits, PrefsAdvScreen, SaveSettings, ResetSettings, all
  0.94-0.998 with that as the only diff). Key clue: NewGame (matches) compiles its delete as
  `mov esi,[g]` while the others test in a scratch reg and copy into esi inside the block — diff the
  *source* of NewGame against the others (what precedes the delete, whether the pointer is used again
  after, the class's dtor/inline status, whether the global is declared in a different header/type,
  whether something live in esi spans the delete). Build a minimal repro in your scratch dir and vary
  one thing at a time. Then the rest of your list.
- toolbox2: tblayout `_$E5` 0x456470 (score 0, guard-bit exit stub) — apply the wave-6 draw idiom
  (make the global a static class member; see BRIEF "(draw) Guard-bit atexit stub"). Then the rest.
- Everyone: wave-6 idioms solved several "residue" classes (constant kept in a register via pointer
  locals that force reloads; struct-by-value parameter order; `if (b) { do..while }`; declare/init order
  swap for swapped registers). Re-test functions whose notes blame residue.
