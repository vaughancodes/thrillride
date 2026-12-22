# Comment pass — make the source read like the developers' own

Read CLAUDE.md and docs/agents/BRIEF.md (rules section) first, plus the docs/agents/<pkg>.md notes for
your files: they hold most of what is known about what each structure and function does.

Your list: docs/agents/comments/<group>.txt (one source file per line). You own those files exclusively.
Do NOT change any code — only comments. Headers in include/ for your files may also get comments
(additive, comments only).

## What to write (style: a working programmer on a 2000-era PC game, writing for teammates)
- File header (a few lines): what the file/module is for and how it fits in (e.g. "Flipper physics:
  builds flipper segments from the table file and sweeps them against balls each tick").
- Function comment above `// FUNCTION:` lines only where purpose/params/return aren't obvious from the
  name. One or two lines; params/units/return values when useful.
- Inline comments only where something is non-obvious: magic numbers and what they mean, table/struct
  layouts, units (fixed point, degrees vs radians, pixels vs world units), coordinate systems, file
  format chunks, Win32/DirectDraw/DirectSound quirks, why an order of operations matters, edge cases.
- Struct/class members in headers: short trailing comments for fields whose meaning is known.
- Sparse. No comment on every line, no restating the code ("increment i"), no essays.

## What NOT to write
- Nothing invented: no fake history, author names, dates, ticket numbers, jokes, or claims that a
  comment is "original". If a purpose is unknown, say nothing (or `// unknown: ...` if genuinely useful).
- No claims you have not checked against the code / notes.
- Existing decomp/matching notes ("written this way so MSVC keeps x in esi", "matches when...") stay,
  but prefix them `// DECOMP:` so they are distinguishable from developer-style comments. Keep the
  reccmp annotation lines (`// FUNCTION:`, `// STATUS:`, `// SYMBOL:`) exactly as they are, and keep
  `// SYMBOL:` directly below its `// FUNCTION:` line.

## Line numbers are code in some files
Assert macros embed `__LINE__` and some files pin it with `#line N` directives (pbanim, pbinit,
pbdraw, pbarle, pbsupt, pbtblapi, pbswitchtable, and pbdraw_tb.h). In those files a new comment line
shifts every later `__LINE__` until the next `#line` (which resets numbering from that point). Rule for
those files: add end-of-line comments, turn existing blank lines into comment lines, or add lines only
directly above a `#line` directive (whose reset absorbs them). Verification below catches mistakes.

## Verification (mandatory)
Before you start, record a baseline: `.venv/bin/python tools/verify.py <each of your files>` and save the
output in /tmp/claude-1000/s/175663998388/scratchpad/cm_<group>/base.txt. After editing, re-run and
diff: the status and score of every function must be IDENTICAL. Any difference means a comment changed
code (line numbers, a broken `//` that swallowed code, a `\` continuation, a stray `*/`): fix it.
Never git stash/checkout/reset/restore.

## Report (short)
Files done, anything you could not verify identical, and any real facts you learned that belong in
docs/agents/<pkg>.md.

## Group notes
- toolbox2_asm (naked-asm blitters): file header + a short comment per function/section (what it blits,
  pixel format, register roles at entry) only; do not comment individual instructions. Comments inside
  `__asm` blocks use `;` or `//` — check that the file still compiles identically.
- Use scratch dir /tmp/claude-1000/s/175663998388/scratchpad/cm_<group>/ only.
- Compiler: verify.py now defaults to the game's own 8447 toolchain; nothing to configure.
