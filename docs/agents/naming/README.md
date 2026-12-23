# Naming pass: every variable gets a real name

> Dec 2026: addresses moved out of the source into config/symbols.csv (CLAUDE.md "Symbols"). Rules below
> about `// 0xADDR` comments and `// FUNCTION:` lines are historical: renaming a global or function now means
> updating its rows (`tools/sym.py rename` / `resync`, or the name column for globals).

User requirement: "non-iterator/counter variables are actually named and don't rely on random comments to
distinguish them." Placeholder identifiers must go: locals/params like `v48`, `a0`, `t2`, `tmp3`, `local_10`,
`iVar3`; struct members like `f20`, `f04`, `unk_1c`, `field_30`; globals like `g_47bb91`, `G_0048940c`, `DAT_...`.
Loop indices/counters (`i`, `j`, `k`, `n` used as counts) may stay short.

## What a good name is
- Derived from evidence: how the value is used, what it's passed to, the strings/resources it touches, the
  object it's compared with, the class it lives in. Read the callers and callees. Ghidra pseudocode is in
  build/ghidra_c/<Bin>/<addr>.c; the game's own strings, menu names, registry keys and resource names are strong
  evidence. docs/hidden_features.md and docs/agents/* hold earlier findings.
- Specific: `ballsLocked`, `rapidsEntranceTimer`, `scoreMultiplier`, `prevFrameTime`, not `value`, `data`, `temp`.
- Consistent with existing names in the codebase (m_ prefix for class members where the class already uses it;
  g_ for globals; s_ for statics). Same concept = same name everywhere.
- If the purpose is truly unprovable, name what you DO know (`lampStateA`, `timerSlot2`, `kickoutFlag`) - never
  fall back to an offset or address. Padding never read or written: `pad_XX` is fine.
- Offsets/addresses stay as trailing comments (`int ballsLocked; // +0x20`, `// 0x0047bb91`); a comment may add
  detail but must never be the only thing that tells two variables apart.

## Hard rules
1. Matching must not change. After each file, `.venv/bin/python tools/verify.py <file.cpp>` for every .cpp you
   touched (headers: every .cpp that includes them). Every function keeps exactly its status and score.
   Renaming is codegen-neutral; do NOT change types, declaration order, statement order, or expressions.
   If a rename ever moves a score, revert that rename.
2. Globals: the address comment `// 0xADDR` must stay on the declaration line, as the FIRST address in that
   comment (port/tools/gen_glue.py links globals by it; an address in a name used to win, so after renaming
   the comment is the only link). Before naming a global, check docs/agents/naming/globals.tsv: if its address
   is already claimed, use that name. Otherwise append `addr<TAB>name<TAB>type<TAB>your-group` (append only,
   one line per address, `>>`). The same address declared under different names in different TUs must end up
   with ONE name.
3. Port recipes: port/recipes/*.json are exact text replacements applied to src/include at port build time
   (old text must appear exactly once). When you rename an identifier in a file that has a recipe
   (port/recipes/src__<dir>__<file>.json, include__...), update the recipe's old AND new text the same way.
   Re-read the JSON right before editing it (the port agent edits recipes too); keep it valid JSON. Also grep
   port/src, port/include, port/override, port/tools/manual_addrs.json and manual_thunks.json for the old name
   and update any reference.
4. Shared worktree: never git stash/checkout/reset/restore/commit. Others edit nearby files: re-read a file
   right before each edit, and never revert changes you didn't make. When you rename a member or global
   declared in a header you own, update every use across the repo (grep the whole tree).
5. Don't touch function names (Fn10001234 etc.) in this pass, nor annotations (`// FUNCTION:` lines).

## Groups (who owns which declarations)
- A tbl6main: src/tbl6main/*, include/tbl6main.h
- B pinball-ui/sys: src/pinball/{pbinit,pbsupt,pbtblapi,pbswitchtable,pbscore,pbintvault,pbintnewgame,pbintmain,
  pbintentry,pbinthint,pbintprefs,pbinthigh,pbintprefsadv,pbintcred,pbsave,pbpool,pbgame}.cpp,
  include/pinball/{pbint*,pbsys*,pbtblapi,pbsave,pbscore}.h, include/tblapi.h
- C pinball-engine: every other src/pinball/*.cpp (pbtimer, pbmessage, pbinetscore, tbbuffer_draw, pbutil, pbfx,
  pbdraw, pbarle, pbscoreb, pbgrid, tbbuffer, tbddbuffer, pb3d, pbwon, pbphys, pbflip, pbanim, pbmap, ...),
  the other include/pinball/*.h
- D engine+subtables: src/toolbox, src/toolbox2, src/tbl6a, src/tbl6b, src/supt, include/toolbox*, include/tbl6a.h,
  include/tbl6b.h
You own the declarations in your files; a global's owner is the group whose header declares it (else the first
claimant in globals.tsv).

## Done means
`grep -P '\b(v|a|t|r|tmp|local|arg)[0-9]+\b|\b[a-z]*Var[0-9]+\b|\bf[0-9a-f]{1,4}\b|\bunk_?[0-9a-f]+\b|\bfield_[0-9a-f]+\b|\bg_?[0-9a-f]{5,8}\b|\bG_00[0-9a-f]{6}\b|\bDAT_[0-9a-f]+\b'`
over your files finds only real words or justified leftovers, listed in your report with a reason; every touched
.cpp re-verified with unchanged status/score. Report: counts renamed, any leftovers, any score change (should be none).

## Phase 2: function names (user: "name the functions too")
386 functions are still named by address: `Fn10001234` (tbl6main, ~150), `TBBlit_4a1234` blitter variants
(toolbox/toolbox2, ~190), `TBBlend16_...`, `PBSupt_...`, `PBInit_...`, `PBTimer_4296c0` etc. Name each from what it
does (`Tbl6Main::OpenRapidsEntrance`, `TBBlit_Copy16Keyed`, `PBTimer_MergeTouchInput`...), same evidence standard.
- The owner is the group whose .cpp defines it; update every declaration, call, function pointer table, vtable,
  and comment reference across the whole tree, including port/src (asm_*.cpp, missing_*.cpp, glue), port/recipes
  (old+new text), port/tools/manual_thunks.json and manual_addrs.json (mangled names: re-mangle correctly, e.g.
  ?OldName@Class@@... -> ?NewName@Class@@...), port/OVERRIDES.md. Register `addr<TAB>name<TAB>group` in
  docs/agents/naming/functions.tsv.
- Never rename a symbol whose name is part of the binary's behaviour: DLL exports (GetProcAddress/.def/export
  table names, e.g. the table DLL entry points and Collide_* handlers), names looked up by string, or anything the
  original binary contains as text. Check the export tables (config/, Ghidra) before renaming DLL-boundary functions.
- `// FUNCTION:` annotation lines stay exactly as they are (address-keyed). Matching must not move; verify every
  touched .cpp. Then grep port/ once more for each old name.

## THE STANDARD: what the developers most likely wrote (user, emphatic)
The goal is source as close as possible to what Dynamix's programmers actually wrote. A name is judged by "would a
Dynamix programmer in 1999 have typed this?" - `Fn10001234`, `TBBlit_4a1234`, `v48`, `f20`, `g_47bb91` were never
written by anyone. Ground names in what survives from the original source, and imitate its conventions:
- Surviving original names (use them verbatim and copy their style): RTTI classes in Pinball.exe (TBInterface, TBRect,
  TBTextControl, TBFontTextControl, TBHotspot, TBBuffer, TBDDBuffer, TBWinBuffer, ScoreBoard, AnimationBoard,
  SnackAnimation, ScoreBoardContainer, ScoreBoardMessage + MessagePack, SnackMessage, NormalMessage, BigMessage,
  DefaultMessage, ModeMessage, BumpModeMessage, PinWheelMessage, TextBoard, TextEffect, GlowEffect, ShadowEffect,
  SweepEffect, SlideEffect, EffectSequence, TimerBoard, TBRandom(Multiplitive|Additive), TBAvi, TBResource, TBAnim,
  TBFile, TBBFile, TBBitmapTable, TBFont, TBText, TBI* controls, TBTimer, TBCountDownTimer, TBClipboard,
  TBSoundDevice(Direct|DirectStream), List/LinkedList/ListIterator/ListIter templates); the table DLL exports
  (`Collide_Ramp2_Target`, `Collide_Kickback`, `Collide_Slingshotl`, `Collide_Falcon_Wall`, `Collide_Kissing_Tower`,
  `InitTable`, ... - list them with tools or the PE export table); source file names (pb*.cpp, Supt/Crypt.cpp,
  ResOpen.cpp); every string in the binaries (object/sound/animation/bitmap/resource names, registry keys, ini keys,
  menu text, error messages); the table data files' object names.
- Table DLL style, inferred from its exports: C-style free functions, `Verb_Object` / `Collide_<ObjectName>` with the
  object names as they appear in the table data (Ramp2, Kickback, Slingshotl, Orbit03, Dropa, Balltrap...). Name the
  internal functions the same way (e.g. `Update_Kickback`, `Start_Multiball`, `Light_Ramp2_Target`,
  `Timer_<Something>`), and globals/locals in the same plain style the era used.
- Engine (TB*/PB*) style: classes with the TB/PB prefix, CamelCase methods (`TBBuffer::Blit`, `PB3D::Load`), member
  names in the style the existing matched classes already use. Blitters: CamelCase descriptive names in the TB style
  (e.g. `TBBlit16Keyed`, `TBBlitRLE8To16Clip`), consistent as a family.
- 1999 MSVC idiom: plain C/C++ types (int, long, char*, DWORD/BOOL where Win32 is involved), no modern naming.
- When an existing non-placeholder name in the code contradicts this evidence, fix it too (it was ours, not theirs).
