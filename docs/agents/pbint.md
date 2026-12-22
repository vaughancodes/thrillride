# pbint package notes (interface screens, Pinball.exe 0x408d50-0x415190)

Files: src/pinball/pbint{cred,entry,high,hint,main,newgame,prefs,vault}.cpp (pbintprefsadv.cpp not
started), shared header include/pinball/pbint.h (all Toolbox re-declarations live there).

Status: 60 attempted, 52 match, 8 wip (no "equiv").

## Matched
- cred: 0x408f80 TBBuffer::UpdateAll
- entry: 0x409c00 LoadGenericRes, 0x409c80 FreeGenericRes, 0x40a860 PlayTimer, 0x40ab50 LoadHighScores,
  0x40ac00 SaveHighScores, 0x40acd0 ClearHighScores, 0x40acf0 SortHighScores, 0x40ad20 CompareHighScores,
  0x40ad60 ResetHighScores, 0x40aee0 HighScores, 0x40b070 GetScoreLine, 0x40b190 BuildMarquee,
  0x40b290 SetMarquee, 0x40b380 DrawBoxText
- high: 0x40c8e0 DrawScoreText
- hint: 0x40d2a0 HintParseLine, 0x40d300 HintGetPixel, 0x40d380 HintDarken
- main: 0x40df50 SetMainMarquee, 0x40e630 UpdatePlayerButtons
- newgame: 0x40f2f0 Clamp, 0x40f310 SetVolumeSliders
- prefs: 0x410420 IsWinNT, 0x410470 PrefsButtonClick, 0x410620 Wrap, 0x410d70 StepValue
- vault: 0x4135c0, 0x4135f0 ApplyPreset, 0x413660 IsPreset, 0x413720 GetTableIndex, 0x413770 InitShell,
  0x4138d0 FreeShell, 0x4139f0 DrawWallpaper, 0x413d00/0x413d30 Confirm*, 0x413d60 DrawItemText,
  0x413de0 DrawRectText, 0x413fc0 SetButtonColor, 0x413ff0 CreateButton, 0x414040 DrawButton,
  0x414100 DrawButtonProc, 0x414120 ButtonClick (Ghidra missed it), 0x414190, 0x4141c0, 0x4141e0
  SetButtonText, 0x4142d0 DrawButtonFace, 0x4144f0, 0x4149c0, 0x414fe0 UpdateMenuBar, 0x415070
  HandleGameKey, 0x415100 PlayAmbient

## WIP (close; all remaining diffs are register/scheduling)
- 0x40a8b0 CheckHighScore 0.97: only `pop edi` / `mov al,bl` order at the end.
- 0x411030 InitPrefsItems 0.91: original loads the fastcall register args (edx=proc, ecx=id) BEFORE the
  stack pushes for TBSetItemProcs; ours pushes first. Not caused by param types or an inline wrapper.
- 0x412550 DetectBitDepth 0.87: we constant-fold `speed = 0.0` on the alloc-failed path; the original
  keeps `speed` in memory and still does the `> 125.0` compare.
- 0x413550 ResetSettings 0.94, 0x40de10 MainMenuProc 0.89: original pushes esi late (inside the branch
  that needs it, "shrink-wrapped"); ours pushes at entry. Rewriting the scopes didn't help.
- 0x413960 HandleDialogKeys 0.93: the original has `cmp esi,0xd; jne +0` (an if whose body was optimized
  away) before computing `mods|0x400`. Best guess so far is in the source.
- 0x414490 CreateMainWindow 0.91: the original stores g_hwnd/g_bgBrush before the ShowWindow pushes.
- 0x414f20 ShowMenuBar 0.97: one `mov esi,eax` / `push 4` swap.

## Not attempted (address: notes)
- Large dialog procs and screens, all with SEH and many Toolbox calls: 0x408d50 credits, 0x408600 (credits
  scroll proc, Ghidra missed it; it falls in the pbphys range in config), 0x408c60 credits dlgproc (also
  in the pbphys range), 0x4090f0, 0x4094c0 GenericInterface, 0x4099d0, 0x409d20, 0x40b590 HighScoreScreen,
  0x40bb10, 0x40bcf0, 0x40c010 NetScoreScreen, 0x40c5d0, 0x40c950 hint screen, 0x40d4f0 main menu,
  0x40e040 BuildMainMarquee (623), 0x40e2b0, 0x40e750 new game, 0x40edf0, 0x40f3c0, 0x40f920, 0x40fb20,
  0x40fc60 prefs, 0x410640 SetPrefsItemText, 0x4110a0 DrawPrefsItem (Ghidra missed it), 0x410da0,
  0x411390/0x4118d0/0x411b90 (prefsadv/intro anims), 0x412070 vault, 0x412640 LoadSettings (registry,
  2179 bytes, names every g_prefs field), 0x412ed0, 0x413a80 DrawFrame, 0x414540, 0x4146a0 HideMenuBar,
  0x414890.
- Out-of-line copies of inline ctors: 0x40a780 = PBText::PBText(TBFont*) (inline in the header, out of
  line where 0x409d20 calls it), 0x40a7a0 = ctor of a 0x50-byte class (vtable 0x4668c4, used by the
  globals 0x476c58/0x476ce0/0x476d38/0x476d88 and by 0x42b735). To annotate these, the ctor has to be
  defined out of line in pbintentry.cpp.
- Compiler-generated $E static-init stubs (0x4093c0.., 0x40a7d0.., 0x40a830/40, 0x40eda0..0x40ede0)
  can't be annotated. They come from the global definitions' ctors (HighScoreTable has a 9-arg
  default ctor at 0x4303d0, PlayTimes has an inline zeroing ctor).

## Idioms and lessons (useful to other packages)
- Everything in this range is __fastcall (free functions); member functions are __thiscall. Write
  `__fastcall` explicitly (default flags don't include /Gr).
- A fastcall with a leading __int64 param: FormatNumber at 0x42e590 is
  `char* __fastcall FormatNumber(__int64 v, char* buf = 0, UINT size = 0)`. With the int64 declared
  first, ecx/edx are still buf/size, but MSVC evaluates the registers first and keeps v in esi/edi.
  This was the fix for 3 functions.
- Uninitialized locals are reproduced faithfully: in DrawRectText/DrawBoxText the switch default leaves x
  unset, and the compiler loads it from a dead parameter slot. Don't "fix" it.
- MSVC6 reuses dead incoming-parameter stack slots for locals.
- Indexing: `bmp[i*3+2]` with `int i = (599-y)*800+x` matched, but pointer forms did not, because the
  compiler folds the constant into the lea.
- RGB555 repack with WORD casts and `& ~7`: `(WORD)((((WORD)r & ~7) << 5 | ((WORD)g & ~7)) << 2 | (b >> 3))`.
- Field-by-field copies from a table indexed by n: use `const T* s = &tbl[n];` (ApplyPreset/IsPreset).
- Reading a global into a local first (`int now = g_gameTime;`) changes load order. It fixed PlayAmbient.
- `switch` on a global with one special case compiles to `mov eax,[g]; sub eax,2; je`. An
  `if (g != 2)` compiles to `cmp [g],2` instead.
- An unrolled 3-element init in the original means the source was written out by hand (ResetHighScores ext[]).
- String literals are pooled across TUs (/Gf from /O2), so a literal's address can sit far from the file's
  own .data.
- RTTI is on (TBFont/TBResource type descriptors exist; dynamic_cast in TBLoadFont).

## Shared types inferred (include/pinball/pbint.h)
- TBRect {x,y,w,h}: zeroing default ctor plus a user-declared empty dtor. That is why every rect local
  gets an EH state.
- TBBuffer (size 0x60, ctor 0x418a30, vtable slots: 0 dtor, 1 Update(TBRect*), 4 ?, 5 SetPalette,
  7 FillRect, 16 Present(TBRect*,int)). Fields: +0xc bits, +0x10 palette, +0x2c pitch, +0x30 w,
  +0x34 h, +0x38 bytes/pixel, +0x44 current color, +0x48 flags. Methods: SetClipRect(x,y,w,h)
  0x41abf0, SetClipRect(TBRect*) 0x41aa90, GetClipRect 0x41a920, SetColor 0x41acc0, SetFlags 0x41ae50,
  ClearFlags 0x41aed0, Clear 0x41afc0, SetOrigin 0x41af40, DrawImage 0x41b060, SetLinked 0x418de0.
- TBItem (interface item; has a vtable, slots 5/6 set text margins): +4 rect, +0x14 next, +0x20 id,
  +0x28 group, +0x30 flags, +0x34 dirty, +0x3c buffer, +0x40 draw proc, +0x44 click proc,
  +0x50 bg (->+0x10 TBImage*), +0x58 text, +0x5c style (bits 0-1 align, frame<<2), +0x60 font,
  +0x64 state.
- TBTextBox (ctor 0x43e620(text, format), vtable 0x467948, slot 3 Draw) and PBText (adds font at +0x20).
  The g_text global (0x489440) is used for all button text.
- TBInterface (0x34, ctor 0x438ab0): +0xc buffer, +0x1c/+0x20 size; Load 0x438d00, SetBuffer
  0x439110, Close 0x439040 (inline dtor calls Close).
- TBFile (0x1c, vtable 0x467728): ctor 0x432630, dtor 0x432680, Open 0x4328c0, Close 0x432cc0;
  CryptRead 0x42c480 / CryptWrite 0x42c350 (fastcall: file, buf, size, bool).
- HighScoreTable (0x850, 8-aligned): HighScore cat[4][5] (0x60 each: __int64 score, PlayTimes,
  level, short, name[0x28], extra[0x18]) + HighCount ext[3] (0x44). Globals 0x476e88 / 0x4776e0.
- PBPrefs at 0x47b610 (registry settings; fields up to +0x5c named in the header) and PrefsPreset
  table 0x4668d8 (0x38 per preset). GetTableIndex 0x413720 returns the preset index.
- Free Toolbox functions (fastcall): TBError 0x42e390, TBMessage 0x42e4d0, TBSprintf 0x42e4b0 (cdecl
  varargs), GetString 0x429c80, TBLoadFont 0x435d90, TBLoadImage 0x433630, TBLoadText 0x437100 /
  TBFreeText 0x4373c0 / TBGetText 0x437440, TBFindItem 0x4382b0, TBGetButton 0x43fe00,
  TBGetItemRect 0x440310, TBGetItemImage 0x440490, TBSetItemValue 0x4404b0, TBSetItemOn 0x4410b0,
  TBSetItemDirty 0x438380, TBSetItemFlags 0x4382e0, TBClearItemFlags 0x438330, TBSetItemProcs
  0x438a20, TBPlaySound 0x427cb0, TBSetCurrentBuffer 0x418db0, TBMapColor 0x42e1d0,
  TBSetColorRGB 0x42e270. TBRandom g_random 0x489a18: Random(n) 0x433440 returns UINT; Next() 0x433500.
- 0x402040 and 0x424ef0 are both a bare `ret` (folded empty functions/dtors).

## Tool notes
- tools/diff.py --orig shows call/jmp targets relative to the start address you pass, not absolute.

## Wave 2
Done by forks (F1-F4, then G1-G4 after a usage-limit outage) plus the package agent. All 9 files verified at
the end: 99 match, 0 equiv, 36 wip (cred 2/2, entry 45/5, high 1/5, hint 4/1, main 2/4, newgame 11/3,
prefsadv 0/3 (new file), prefs 5/4, vault 29/9).

New matches/attempts (address: status)
- cred: 0x408600 CreditsScroll wip .94, 0x408d50 Credits wip .96.
- entry: 0x408fe0 EntryDlgProc wip .98, 0x4090f0 EntryDialog wip .995, $E stubs 0x4093c0-0x4094b0 (4 TBHotspot
  globals, E4/E1/E3/E2 ... E19/E16/E18/E17) match, 0x4099d0 GenericBox wip .95, 0x409be0/0x409bf0 (statics'
  atexit stubs) match, 0x40a300 GenericDrawBg match, 0x40a460 match, 0x40a470 match, 0x40a480 GenericDrawButton
  match, 0x40a620 match, 0x40a630 GenericButtonClick wip .92 (original keeps the constant 1 in ebp),
  0x40a780 PBText ctor match, 0x40a7a0 TBHotspot ctor match, $E 0x40a7d0-0x40a840 match. Bytes
  0x40a280-0x40a2fd are 0x409d20's switch table.
- high: 0x40b590 .68, 0x40bb10 .98, 0x40bcf0 .83, 0x40c010 .65, 0x40c5d0 .89 (all wip).
- hint: 0x40c930 HintProc match (Ghidra missed it), 0x40c950 HintScreen wip .77.
- main: 0x40d4f0 MainMenu wip .78, 0x40e040 .99, 0x40e2b0 .98.
- newgame: 0x40e750 NewGame wip .81, 0x40f8d0 PrefsKeyProc / 0x40fa60 / 0x40fab0 match (missed by Ghidra),
  0x40edf0 .69, 0x40f3c0 .86. 0x40f838-0x40f8cf is a jump table.
- prefs: 0x40fc60 PrefsScreen wip .55, 0x410da0 EditReplayValue wip .94, 0x411000 CompareReplay match (qsort cb),
  0x410640 SetPrefsItemText still .34.
- prefsadv (new file): 0x411390 PrefsAdvScreen .67, 0x4118d0 IntroAnim1 .71, 0x411b90 IntroAnim2 .43.
- vault: 0x411f80 VaultProc match (missed by Ghidra; vault file starts here), 0x412070 VaultScreen .78,
  0x412640 LoadSettings, 0x412ed0 SaveSettings .998, 0x413a80, 0x414540 etc. (see verify output).

Not attempted: 0x4094c0 GenericInterface (real signature is (text, btn1, btn2, btn3, font, format): the
4th param is a button-text pointer, not `int b` as pbint.h has it), 0x409d20, 0x410500 PrefsAdvProc
(prefs range), 0x40e490 new-game key proc (main range).

Header changes
- pbint.h: TBBuffer slot 6 = Blit(void* src, int x, int y, int flags), slot 17 = PresentXY(x,y,w,h,flag),
  TBTextBox::GetExtent 0x43ecc0, and `struct TBDtorBase { ~TBDtorBase() {} }` as TBTextBox's base. That base
  gives TBTextBox/PBText a non-trivial but empty implicit dtor: static PBTexts register an atexit stub that
  jmps to the folded `ret` at 0x402040, and local PBTexts get an EH state. (x,y,w,h is probably a TBRect
  member in the original.) A user-declared ~PBText(){} does NOT work: it stores the vptr.
- Per-file headers: pbint_entry.h, pbint_screens.h (high/hint/main), pbint_prefs.h (newgame/prefs,
  PBPrefsData), pbint_prefsadv.h (PrefsBlock 0x340 = whole g_prefs block copied with rep movsd; TBAnimSeq),
  pbint_vault.h.

Lessons
- Out-of-line copies of inline ctors (0x40a780) come from function-statics whose ctor the original did
  not inline. `#pragma inline_depth(0)` around those two functions reproduces it; elsewhere in the same
  file (GenericBox) the ctor is inlined.
- The numbering of _$E stubs shifts when you add function statics with dtors (each takes a number for its
  atexit stub). Re-dump the obj's _$E symbols after adding any static.
- Implicit dtors of polymorphic classes don't reset the vptr; user-declared empty ones do.
- A recurring residue that is probably the SP difference: the original loads fastcall register args
  (ecx/edx) before the stack pushes, and saves ebx/ebp late ("shrink-wrapped"). Most remaining wips are this.
- Loop-carried constants: declare the local at the top; `while (!g) { if (!f()) break; ... }` after
  `g = 0` gives the original's jump-into-loop shape; index loops over global arrays give signed jl.

## Comment pass (menus) findings
- TBSetColorRGB colours: bits 8-22 = RGB555, low byte = 8-bit palette index (0x17fe0bd yellow/0xbd,
  0x1108441 dark-grey shadow).
- TB_438730 = TBHotspotRedraw(id, group). Msg 0x2400 = item notify (wp = item id); 0x2403 = idle tick.
- GetTableIndex returns difficulty: 0/1/2 easy/medium/hard presets, 3 custom; indexes HighScoreTable.cat[].
- HighScore: level = balls per game, m_1c = LIGHTS OUT column, m_1e = RANK (filled by WON server).
  HighScore and PBWonScore are the same 0x60-byte record (score lo/hi = m_score/m_id; PlayTimes = WON
  stamp). Uploaded only if all four stamp fields are set.
- g_gamma is the detail level (registry "DetailLevel", item 12053).
- g_prefs+0x150/0x154 = g_curBitDepth/g_curAudioDepth.
- Main menu returns: 0 quit, 1 play (0x2711), 2 options, 3 high scores, 4 vault. After 55 s idle with the
  mouse still it starts a game with g_47c052 set (boxes auto-close after 5 s, NewGame presses PLAY after
  5 s) - looks like a demo mode, unconfirmed.
- Options item 0x2f17 (12055) = ADVANCED. Bind buttons 12001-12006 = LEFT FLIPPER, RIGHT FLIPPER,
  PLUNGER, LEFT/CENTER/RIGHT NUDGE (don't match the g_key* names).
- HideMenuBar 0x4146a0 = enter full screen (800x600 via DirectDraw, caption/menu moved off screen).
- Original quirks: PBWon::Init never stores m_hDll (Shutdown never unloads); PBWonScore ctor fills pw
  from name; PBInet_NewAccount limits password copy by nameLen; SaveSettings writes ReplayAt1 twice;
  IsPreset ignores kickback memory.

## Wave 9 (menus)
- match: 0x40f3c0 PrefsCommand (the reset case reads g_prefs.bitDepth/audioDepth; PBPrefs now has
  m_132, winRect[4], bitDepth +0x144, audioDepth +0x148).
- Still open (findings):
  - IntroAnim2 0x411b90: the original never uses ebx and keeps `frame` in a stack slot; `#pragma
    optimize("y", off)` gives the same allocation (ebp as frame register instead), so the original saw
    one register fewer. Declaration order (random sweep), scopes, an inline switch helper, `(int)t`
    instead of a frame local: no effect (score stuck at 0.49).
  - PrefsAdvScreen 0x411390: `{ TBInterface* n = 0; delete n; }` before `delete g_advIfc` reproduces
    the extra null-action EH state (delete gets state 4), but the shared switch epilogue is still
    open (/Os removes the tail duplication in a repro but breaks the rest).
  - GenericProc 0x409d20, MainMenuProc 0x40de10 (original shrink-wraps esi into the 0x2400 branch),
    PBPlunger_Update 0x42b300 (the `!forced` pressed test is out of line in ours for every if/else
    shape), GenericButtonClick 0x40a630 (buttons in ebx/1 in ebp), UpdateScore/MainMarquee (row/py
    swapped), DetectBitDepth (original: separate accumulator starting at a 0.0 constant AND an unfolded
    `speed = 0` at the !p join; ours folds one or the other): all insensitive to the shapes tried.

## Wave 13 (menus)
- PBWonScores::Exchange 0x430550 0.984 -> 0.997: `int size = 4;` declared before the allocations. Left: the
  original stores the 4 only at the request loop, and its strength-reduced IVs are based at m_1c (+0x1c) in
  the input loop and m_name[0x27] (+0x47) in the output loop (ours +4 / +0x1c). Tried: pointer/reference
  locals for the record, temp for m_1c, field order swaps, sc++ walker, late `size = 4` (back to 0.984).
- PrefsAdvScreen 0x411390: without the scope around r and with `{ TBInterface* n = 0; delete n; }` before
  `delete g_advIfc` (build file kept as the faithful EH shape: states 0-4 as in the original funcinfo) the
  ONLY diff is the duplicated epilogue in the 0x3e82/0x3e81 cases (0.955; HEAD's 0.979 variant is kept).
  The duplicate disappears when the scope of r ends before `delete g_advIfc` (bisected), or when 4
  callee-saved regs are pushed (repro). Not: default:, case order, if-chain, `return` in a case, a second
  TBRect, a TBRect temporary, if/local/after variants of the deletes.
- DetectBitDepth 0x412550: every non-memset form of `speed = 0` (array, struct, pointer, `*(__int64*)`,
  int halves, top-level, else-branch, inline helper taking &speed) is constant-folded or CSEs the zero
  into a register; only memset keeps the join reload. Left: memset's `xor eax` stores vs the original's
  immediates.
- PBPlunger_Update 0x42b300: `if (forced) {..} if (!pressed && !g_48947c) return;` compiles identically to
  the else-if form; the inline `cmp cl,bl` block is still out of line.
- CreditsScroll 0x408600: `top > y` flips one cmp (wip 0.998, worse than the equiv); `unsigned w`, chained
  assignment order, y/cx order: no effect on the ebx/edi swap.
- UpdateMain/ScoreMarquee: the original's row reuses the zero register ebp (`xor ebp,ebp`), ours keeps a
  separate xor ebx,ebx for row; row/py declaration places, reuse of i/j/x/y, early row: no effect.
- IntroAnim2: an inline `SetFrame(int*, float)` (address of frame) is promoted away; no effect.
- GenericProc (case 102 hwnd in ecx vs eax), GenericButtonClick, NewAccountDialog: type/declaration-order
  variants and 60 s permuter runs found nothing faithful (the permuter's NewAccountDialog best moves
  ReleaseAnim after the buffer creation: behaviour change, rejected).

## Wave 14 (menus)
No new matches; all files left at HEAD. Findings (leads, not answers):
- Exchange 0x430550: the IV base is a memory-operand field (lea'd addresses don't count). Ours takes the
  3rd memory ref of the loop body (input: stamp copy, score, id -> +4; output: score, id, 1c -> +0x1c),
  the original the 4th in BOTH loops (+0x1c, +0x47). Removing the m_1c store (diagnostic) gives the
  output loop the original's +0x47. Permuter best (13.3 vs 25.1) only reorders stores past `p += 8` /
  name[0x27] before strncpy: behaviour changes, rejected. Tried: direct indexing, sc walker per row or
  whole table, m_1c first, stamp as 4 field stores, idafter (`p += 8; *(int*)(p - 4) = id`).
- GenericProc 0x409d20: the hwnd reload temps rotate eax -> ecx -> edx in SOURCE order of the 0x2400
  cases (99 eax, 102 ecx, PostMessage edx, -1 eax, 100 ecx, 101 edx, case 2 eax/ecx/edx); the original
  has 102 = eax too, i.e. two extra temps (or a reset) between case 99 and case 102. Moving cases
  shifts the whole rotation (all worse). 60 s permuter: nothing.
- UpdateMain/ScoreMarquee: ours' `xor ebp,ebp` after the first loop IS row's first web (row = 1 makes it
  vanish); the loop re-materialises 0 into ebx instead of continuing in ebp. Tried all 18 placements of
  `row = 0` / `py = 0x5c` around the calls, for-init, `py = py + 2`, swapped increments, py/px derived
  from row/col: no effect or worse.
- NewAccountDialog 0x42a680: ours keeps `pass` in ebp (after the -1 EH constant) and r in edi (spilled
  around the rep movs); the original reloads pass and keeps r in ebp. r = 0 init, late decl, goto shape,
  temp for TBGetEditText, inline strcpy/SetEdit helpers: no effect.
- GenericButtonClick: the original shares one `cmp edx,edi` between `inside` and a g_genArmed load
  (threading of `inside || (item == focus && g_genArmed)`); writing that as `else if (item == focus)
  inside = g_genArmed;` in the first chain scores lower (0.711). Also tried: int/bool/char inside, inline
  MouseIn helpers, buttons via the flags param, UINT buttons.
- PBPlunger_Update: nested / reversed / goto forms of the forced-launch test: the inline `cmp cl,bl` stays
  out of line (rev forms 0.832).
- PrefsAdvScreen: whole-body block, block around r..switch, final `return;`, no break in the last case:
  the 0x3e82/0x3e81 epilogue copies stay. Under the new score HEAD (0.856) still beats nulldel (0.845).
- CreditsScroll: shade declared at top / loop top / function top, font/hfont init order, the CTRL block as
  an inline helper with reference params: ebx/edi swap unchanged.

## Wave 16 (menus)
No new matches; all owned files left at HEAD (verified identical). Findings (leads/negatives):
- DetectBitDepth 0x412550: unions (double/__int64, double/int[2]), two int-half stores through casts,
  two 4-byte memsets, memcpy from a zero __int64 (0.865) or a static const 0.0 (0.869): all fold or keep
  the `xor eax` stores; HEAD memset (0.871) stays best.
- GenericProc 0x409d20: code layout of the 0x2400 cases follows SOURCE order (every reordering 0.88-0.92);
  `goto yes` instead of fall-through into case 100 is byte-identical to HEAD. Case 99 variants (inverted
  test + break, nested ifs, `return lp`, hwnd copy local) and `return lp` in case 102: no effect on the
  102 ecx/eax temp.
- PBPlunger_Update 0x42b300: the original puts the non-forced `cmp cl,bl; je` test in line after the
  forced block (its pressed-path falls into the main `g_48947c` check; the !pressed check sits out of
  line after the first big block). Byte-identical to HEAD: `else if (!pressed) { if (!g_48947c) return;
  goto release; }`, `goto notPressed` to a label at function end, `goto go` out of the forced block,
  `else if (pressed) goto go;`, whole tail nested in `if (pressed || g_48947c)` (g_48947c-first 0.842).
- IntroAnim2 0x411b90: the original SHRINK-WRAPS ebp (push ebp at 0x411c4b just before SetPalette,
  pop at 0x411eda after anim->Release; ebp = anim), never uses ebx, and stores the EH state as
  immediates (ours: ebp = -1 constant, ebx = 0, edi = anim, frame in ebx). Edi = 0 early, then `last`.
  The "one register fewer" from wave 9 is ebp being reserved for the anim region only.
- CreditsScroll 0x408600: `font = X; hfont = font;`, `hfont = X; font = hfont;`, `font = hfont = X`,
  hfont-first init, both inited from g_credFont1, `font = hfont` before the TextHeight call: no effect;
  `DrawText(text, cx - w, y)` instead of x: 0.850 (+0.001, not kept). 60 s permuter: no gain.
- NewAccountDialog 0x42a680: `if ((r = TBDoDialog(..)) == 1)`, a `p` temp for the pass strcpy: identical;
  `--passLen` args 0.855. Original: ebp pushed right after the first GenericInterface returns, r in ebp,
  pass reloaded from its param slot at both uses.
- Exchange 0x430550: wave-15 n-1 indexing in the input loop (`k++` first, `[k - 1]`: 0.963; k from 1:
  0.972) and a `PBWonScore*& o = sc` reference in the output loop (0.975, identical): no gain.
- UpdateMain/ScoreMarquee: not retried (wave 15 exhausted the row/py shapes).
