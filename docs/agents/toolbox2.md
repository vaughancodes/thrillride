# toolbox2 notes (Pinball.exe 0x445000-0x4592a0)

## Flags / build facts
- **Toolbox was built WITHOUT /GX**; config/flags.json now compiles src/toolbox2/* without it.
  (Before that, declaring callees `throw()` also removed the EH frames.)
- RTTI is on (/GR): every vtable has a COL pointer at [-1]; class names recovered with a COL
  scan (.?AV... names). Code is unaffected.
- Linker ICF folds trivial functions: 0x455270 (`xor eax,eax; ret 4`) lives in this range.
- Hand-written asm (no 16-byte alignment, `add esp,-N` MASM style): 0x445000-0x44a541 (blitters,
  zero callers, called via tables), 0x456fb3, 0x457f00 TBMulDiv, 0x457f0e TBMulDivU.
  `__declspec(naked)` + `__asm` reproduces the bytes exactly, BUT verify.py does not trim the
  compiled side's trailing nop padding, so an unaligned asm function can never score `match`
  (0x457f00 shows 0.82 only because of 2 pad bytes). Tool limitation, not a code problem.
- C with inline __asm (ebp frames, `mov [ebp-8],ecx`): 0x447180-0x4486e0, 0x457130-0x457df0.
- config/functions/Pinball.csv misses ~100 functions in this range (vtable-only targets).
  I found them by scanning call targets + data pointers; Ghidra pseudocode for them can be
  produced by copying ghidra/ to a scratch dir (lock files removed) and running
  DecompileFunctions.java with an address list (did this; output in my scratch dir only).

## Idioms learned
- Uninitialised locals: MSVC happily "loads" an uninitialised var from a dead param slot
  (TBWinTextControl::GetTextWidth: `HGDIOBJ old;` only set under `if (m_hFont)`).
- Scoping a temp in `{}` lets two locals share a stack slot (DrawString color vs SIZE).
- `while (n--)` after a known-nonzero n produces `lea ecx,[esi]` + `dec ecx; jne`.
- Free functions in Toolbox are __fastcall (string helpers etc.).
- `x = (wr.right - wr.left - rc.right + rc.left)/2`: operand order is canonicalised by
  MSVC; couldn't reproduce original load order (TBAvi::Play stays `equiv`).

## Classes (layouts)
- TBWinTextControl (vtable 0x466ab4, base TBTextControl): +0x20 HFONT.
- TBDisplay (global 0x47b120): vtbl +0x20 GetDC, +0x24 ReleaseDC, +0x28 GetHwnd; +0x08 next
  (circular), +0x10 palette (RGBQUAD at +0x400), +0x18 dirty-rect list, +0x44 color, +0x48 flags.
- TBRandomMultiplitive (0x46764c): +4 seed; Park-Miller with 16-bit split, 2 steps (0x5e30,0x661f).
- TBBFile (0x467a84) : TBFile, +0x1c depth, +0x20 union{int[10] write starts; read state
  {level, index, end[3], pos, size, id[3][4]}}.
- TBAvi (0x4676e0): +4 HPALETTE, +8 HWND, +0xc alias[0x20], +0x2c next (list 0x4900d0), +0x30 closed.
- TBAtom (pack 1, 13-byte header): next, id, flags(byte), pad[3], str[]; table headers stride 13,
  short nodes 25, long 33. Globals 0x4900ac..0x4900c4.

## Shared headers
- I include toolbox1's include/toolbox/tbrandom.h (TBRandom base) and include/toolbox/tbbfile.h
  (TBBFile/TBFile). include/toolbox2/tbbfile.h adds `TBBFileReadState`, the recovered layout of
  TBBFile::m_chunk[10] (+0x20 level, +0x24 index, +0x28 end[3], +0x34 pos, +0x38 size, +0x3c id[3][4]);
  toolbox1 may want to put it in its header. Writer view: m_chunk[depth+1] = chunk start offset.
- My names agree with toolbox1's tbextern.h: TBAtomAdd/Remove/GetString/Find, TBFullPath,
  TBPathFileName, TBPathDir. Mine are `unsigned int id` (the sorted insert uses `jae`).
- Other things declared only in my headers (first-half functions): TBCreateWindow 0x433d90,
  TBPumpMessages 0x435ae0, TBIdle 0x4375d0, TBSetCursor 0x437980, TBDefWindowProc 0x434af0,
  TBDisplay::GetClip/SetClip 0x41a950/0x41a980 (game TBBuffer), input flags 0x48aa00.. .
- TBArray<T>: template in include/toolbox2/tbarray2.h (Decrement, Clear). Instantiations matched
  via `// SYMBOL:`. Element types TBListItem16/TBListItem8 are placeholders (list-box items).

## Status (verify.py, 54 annotated)
45 match, 1 equiv, 8 wip.
- match: TBWinTextControl 0x44a7f0/0x44a8a0/0x44a950, TBPathFileName 0x44aac0, TBParseArgs 0x44ce60,
  atoms 0x44cf70 0x44d060 0x44d2c0 0x44d390 0x44d3a0 0x44d3c0 0x44d4d0 0x44d500,
  TBRandomMultiplitive 0x44d560-0x44d6e0 (7), TBBFile 0x44d710/0x44d740/0x44d770/0x44d800,
  TBAvi 0x44db60 0x44e020 0x44e0d0 0x44e160 0x44e220 0x44e240 0x44e2f0, TBMessageBox 0x44e310,
  TBFullPath 0x44e350, TBArray Decrement 0x453e60/0x455d40, Clear<8> 0x453ec0, TBTimer 0x456040
  0x456070 0x456120, TBCountDownTimer 0x456140 0x456180, TBBitmapTextControl::GetTextHeight
  0x456210, TBPathExt 0x456a50, TBPathDir 0x456e60, TBMakeDir 0x4580e0.
- equiv: TBAvi::Play 0x44dba0 (only operand order of a centring expression).
- wip: TBAtomAdd 0x44d110 (0.997, one register choice), TBAtomLoad 0x44d400 (callee-saved push
  placement), TBBFile::FindChunk 0x44d8b0 (0.87, one block placed differently + const hoist),
  TBBitmapTextControl::GetTextWidth 0x4561a0 / DrawString 0x456280 (loop not rotated in the
  original), TBArray<16>::Clear 0x452460 (original calls Decrement out of line; mine inlines),
  TBMulDiv/TBMulDivU 0x457f00/0x457f0e (bytes are exact; tool counts trailing padding).

## Not attempted (addresses)
- 0x44ab20-0x44ab50 compiler-generated static init/atexit for a sound cleanup object.
- TBSoundDeviceDirect / ...Stream (vt 0x4679f0 / 0x467a34): 0x44ab90-0x44c950 (+0x44c8a0 timer
  callback). Heavy use of globals: channels 16 x 0x50 bytes at 0x48fa38, buffers 500 x 16 at
  0x48dae8, IDirectSound* 0x48ff58, CRITICAL_SECTION 0x48ff40, device refcount 0x48dadc.
- TBBitmapTable readers 0x44e420 (CPL:/CPA:/REL: chunks), 0x44e670, 0x44e770, 0x44e7f0, 0x44ebb0,
  0x44ed20, 0x44ee10, 0x44f240.
- UI: TBIWinEditButton 0x44f310-0x44fd20 (+edit proc 0x450720), TBIScrollBar 0x450b60-0x4517a0,
  TBIStringListBox/TBIListBox 0x451fe0-0x455a00 (TBArray users), 0x455270 (folded `return 0`).
- WinG loader 0x455de0 (+thunks 0x455f10-0x455fc0), 0x456450-0x456490 static init,
  TBBitmap/TBRect helpers 0x456490-0x4568b0, "Toolbox.cbd" 0x456a70/0x456c20, ADPCM decoder
  0x456e90, 0x457f30, 0x458180.
- asm: 0x445000-0x44a541, 0x447180-0x4486e0 & 0x457130-0x457df0 (C + inline asm), 0x456fb3,
  0x458120 (asm row flip, cdecl, int3-padded -> same verify padding limitation).

## Wave 2

Work was split across four forks (sound, bitmap readers + misc tail, edit/scroll UI, list boxes);
the wave-1 wips and 0x447180 were done directly. Final verify.py over all non-asm toolbox2 files:
**213 annotated: 164 match, 3 equiv, 46 wip.** (The asm_*.cpp files are toolbox2asm's: 138/138 match,
including TBMulDiv/TBMulDivU now that verify trims padding.)

Per file (match/equiv/wip): tbsound 21/0/8, tbbmpread 2/0/5, tbpacked 1/0/1, tbwing 12/0/0,
tblayout 5/0/2, tbadpcm 1/0/0, tbrelpath 0/0/1, tbcbd 0/0/2, tbedit 12/2/3, tbscroll 10/0/6,
tblistbox 52/0/10, tbarray2 3/0/3, tbspans 0/0/1, plus the wave-1 files (tbatom 10/0/1,
tbbfile 4/0/1, tbbmptext 1/0/2, the rest all match).

### Wave-1 wips
- TBAtomAdd 0x44d110 now matches: the free-list heads are tested through a volatile read
  (`*(TBAtom* volatile*)&s_freeShort`), so the test goes into eax and the pointer is reloaded.
- TBAtomLoad 0x44d400, TBBFile::FindChunk 0x44d8b0 and TBBitmapTextControl::GetTextWidth/DrawString
  0x4561a0/0x456280 stay wip: callee-saved push placement, block placement and loop rotation that
  no source form changed (do/while, for(;;), while, goto were all tried). Suspected compiler version.
- TBArray<TBListString>::Clear 0x452460 stays wip (the original calls Decrement out of line).

### New: 0x447180 TBBuffer::DrawSpans (src/toolbox2/tbspans.cpp, include/toolbox2/tbspans.h), wip 0.21
Ordinary thiscall C++ handed over by toolbox2asm. It draws a span-encoded image
(`TBSpanImage`: type 2 at +4, data at +8). Data: +0xc w, +0x10 h, +0x18 type, +0x1c/+0x20 offsets
to two span lists (count, then 6-byte {y, x0, x1} spans). Type 3: list A has 16-bit pixels and goes to
blend slot 0x48dac8, list B has 24-bit pixels and goes to 0x48dacc. Type 2: list A is solid fill
(0x48dad0, fastcall(dst, n, TBRGB by value, arg)), list B is an 8-bit mask
(0x48dad4, fastcall(src, dst, TBRGB, n, arg)). TBRGB is TBBuffer+0x4c. There's a fast path when the
image is fully inside the clip, and four clipped loops, each testing its bounds in a different order.
It selects the blend with TBSelectBlend(flags, GetF58()) (0x4486e0), brackets the drawing with
Lock/Unlock (vt +8/+0xc), then calls surface->Add(x, y, w, h, &clip). The frame size matches with two
separate span locals; the remaining diffs are register allocation (the original keeps data in edi)
and the loop-counter slots. Uses a local TBBuffer view, so don't include it together with
pinball/tbbuffer.h.

### Coordinator requests done
- tbtimer.h: `~TBTimer() {}` and `TBCountDownTimer(unsigned max) : TBTimer(max, 0) { m_autoReset = -1; }`
  (needed by toolbox1's static initializer 0x43a2f0). The timer matches are unchanged.
- tbiui.h now uses single inheritance: TBIButton -> TBHotspot -> TBIRect (vptr +0, rect +4). The
  scores are identical. Fork C's member names are kept; fully switching to
  include/toolbox/tbbutton.h means renaming every member use in tbedit/tbscroll (and in tblistbox.h's
  own view), so that's left as follow-up.
- include/toolbox2/tbbfile.h is deleted; tbbfile.cpp and tbatom.cpp now use toolbox1's
  TBBFile::m_read (TBBChunkState). The scores are unchanged.

### Layouts (details in the headers)
- Sound (tbsound.h): TBSoundDevice vt 0x4679b0 has 16 slots (0 Close ... 14 GetName, Direct adds
  15 Stream). The samples table at 0x48dae8 is 500 x {buf, id, refs, size}. The channels table at
  0x48fa38 is 16 x 0x50 (ADPCM state at +0x1c, sample at +0x48, lock byte at +0x4b). Play returns
  `channel | 0x8000000`.
- Bitmap (tbbmp2.h): the reader names in toolbox1's tbbitmap.h are wrong. The correct ones are
  ReadFormat0 0x44ee10 (.BMP), ReadFormat1 0x44e420, ReadFormat2 0x44e7f0 (path, all),
  ReadCached 0x44ebb0 -> bool, ReadBits 0x44e670 -> bool. TBFile::ReadPacked 0x457f30 is method 0
  stored, 3 LZ (TBUnpackLZ 0x458180). TBClipboard (vt 0x467930) is a TBBFile with +0x48 write,
  +0x49 format[0x50], +0x9c FILE*. 0x4580e0 ("TBMakeDir") is called on a temp file path, so it's
  probably a delete.
- UI (tbiui.h): TBIButton slot 6 Resize takes 3 args. TBIWinEditButton +0x84 HWND .. +0x98 bg colour.
  TBIScrollBar +0x84..+0xb4 plus 4 parts x 0x1c at +0xb8. The buddy (vt 0x467918) sits at +0x84 of
  list boxes.
- List boxes (tblistbox.h): TBIListBox +0xa0 TBArray<TBListColumn>, +0xbc.. state.
  TBIStringListBox +0x104 TBArray<TBListString>, +0x148 TBTextControl*. TBArray gained Reset/Resize/
  Increment/SetSize/operator[]/Remove/Sort with the original assert strings.

### Idioms (wave 2)
- `$E` static-init/atexit helpers match with `// SYMBOL: _$E<n>`. The numbering is not in address
  order, so try permutations.
- Zero a DirectSound struct with memset before assigning its fields to get the original's
  zero-then-overwrite stores.
- Read into a separate local instead of a dead parameter to get the parameter-slot reuse right.
- SetPos(float) returns the old float. Setters often return the old value.
- Unsolved: the original's `shr reg,2; test al,1` flag test (MSVC always emits `test byte`).
- Unsigned `for (n = cnt; n > 0; n--)` gives the original's `test; jbe`.

### Left (not attempted)
- 0x44f240 TBIWinEditButton ctor, 0x44fda0 edit properties dialog proc.
- TBIScrollBar 0x450b60 Handle, 0x450f80 Draw, 0x451220 HitPart (has a function-static
  TBCountDownTimer at 0x490df0, atexit 0x4515b0), 0x4515c0 SetImage, 0x4517e0 UpdateBuddy.
- TBIStringListBox ctor 0x451fe0, Save 0x452530, SetTextControl 0x452740, 0x452af0, 0x452b90,
  DrawItem 0x4535b0. TBIListBox 0x4541f0, 0x4548b0, 0x454c10, 0x454d80, 0x4555f0, 0x455770,
  0x455950. 0x453f70 is annotated by SYMBOL but not scored.
- TBTextLayout::Compute 0x4564c0.
- Not functions (labels, switch targets or data): 0x4503c2 0x450700 0x450789 0x450795 0x4507b8
  0x451f31 0x451f72 0x452bc6 0x453c48 0x454890 0x454e73 0x454eac 0x455867 0x455908 0x4582a0.

## Wave 3

### Unattempted list (14): 7 match, 1 equiv, 6 wip
- match: 0x44a541 TBEllipseClipSpans (hand-written MASM, new file src/toolbox2/tbblit3.cpp, made with the
  toolbox2asm generator), 0x452740 SetTextControl, 0x455770 TBListBoxKey, 0x454c10 TBIListBox::Save,
  0x4555f0 SetFocus, 0x4556f0 GetFocus, 0x44f240 TBIWinEditButton ctor.
- equiv: 0x451fe0 TBIStringListBox ctor (0.990).
- wip: 0x451220 HitPart 0.989 and 0x4517e0 UpdateBuddy 0.988 (both only the `shr;test` flag idiom),
  0x452530 StringListBox::Save 0.989 (extra local instead of reusing the param slot),
  0x452af0 sorted insert 0.984 (register order), 0x451960 SetPartImage 0.942 (shr idiom plus an
  ebx/ebp swap), 0x4564c0 TBTextLayout::Compute 0.849 (the original keeps `pos` in the dead `force`
  param slot; also a byte spill).

### Near list (>=0.95)
- Now match: 0x455b10 TBArray::Increment (Resize fix below), 0x439040 TBInterface::Unload. For
  Unload, `h = next` and `next = h->m_next` on separate lines with `while (next)` gives the
  original's `mov ecx, esi` before `jne`.
- Better: 0x441850 TBRegistry::Read 0.987->0.991 (copy `section` into a local), and 0x453c60
  TBArray::Resize 0.936->0.947.
- Left as residue: 0x451110 Scroll Save (word narrowing), 0x44f780 TBEditNotify (dead lea),
  0x452250 dtor (`mov bl,4` constant register), 0x4561a0 GetTextWidth, 0x44f350 Create (argument
  register order; inlining or reordering made it worse), and the TBSoundDeviceDirect functions
  Stop, Unload, LoadBuffer (WAVEFORMATEX word-copy scheduling), Stream (4-byte frame size), Play.
  Also 0x4568b0 TBRelativePath (push esi is sunk past the early return: shrink-wrapping),
  0x44ed20 and 0x44e770 bitmap readers, and TBHotspotAdd and TBHotspotRemove. In toolbox1:
  0x431830 GetFrameRect (esi is live over both paths, so there is a different variable shape),
  GetBitmap, FindNearest, Input::Update (`and al` narrowing), GetMouse, the TBWinBuffer ctor,
  ButtonMoveMouse and FindFile (scheduling). 0x43df10 is in a toolbox1 header and was skipped.

### Findings
- **0x452460 is TBIStringListBox::Init, not `TBArray<TBListString>::Clear`.** tbarray2.cpp
  annotates it wrongly (0.569). Init zeroes m_text and m_textFlags, clears m_items, sets the destroy
  callback to 0x452990, sets style |= 0x10, and sets the colours. 0x424ef0 is a folded empty
  function (`Nop`).
- TBArray::Resize: compute `int extra = size - m_alloc*sizeof(T);` *before* testing
  `(m_flags & 4) && extra > 0`. The same pattern is in toolbox1's include/toolbox/tbarray.h and
  should be changed there too. I did not change it, because that file is not mine.
- Stopping a template ctor from being inlined: wrap it in a derived class with an out-of-line ctor
  (`TBListStringArray : TBArray<TBListString>`, 0x43e0f0). An explicit specialization declaration
  is ignored by MSVC6.
- Member stores before the vptr store mean member constructors. TBIListColor{fg=bg=-1} has to be
  5 separate members, because an array of them turns into a loop.
- Header changes: tbiui.h vtable slot 11 is `GetColor(int)`. TBIBuffer::GetHwnd is virtual.
  TBBitmapTable has a vptr (Release at slot 0, pad04[0x18]). TBTextControl ctor is
  (text, flags) 0x43e620. TBBFile::Seek is at 0x432da0.
- Virtual call on a function-static object: `((TBTimer*)&s)->Get()` keeps the vtable call.
- When a fastcall argument is evaluated first in the original, use a temp:
  `int c = GetColor(3); TBSound_Play(c, ...)`.
- Comparing a char member with `(char)(cond ? 1 : 0)` gives `cmp byte`. A
  `(double)a != (double)b` compare gives `fld; fild; fcompp`.

## Wave 4 (near-miss list, docs/agents/wave4/toolbox2.txt)
- match: 0x451fe0 TBIStringListBox ctor (no `goto done`: the neither-3-nor-5 path falls into the
  `if (m_text)` test), 0x4517e0 UpdateBuddy (bonus: `(char)(flags >> 2) & 1` idiom).
- equiv 0.990: 0x44e7f0 ReadFormat2 (the only diff left is the Open-failure jump: the original skips
  file.Close() and jumps straight to the destructor; `return` / `goto out` make MSVC shrink-wrap esi/edi),
  0x451220 HitPart (register residue).
- improved wip: 0x44c950 StreamPlay 0.957->0.996 (left: the free-channel loop keeps minp in ebp instead
  of edx), 0x44c2f0 Stream 0.964->0.997 (left: one dead-looking store of n after the min),
  0x44ee10 ReadFormat0 0.909->0.977 (left: TBBFile file vs fh frame order), 0x44d8b0 FindChunk
  0.870->0.976 (left: placement of the `n = 1; count = 0` block; `if (0) { first: ... }` hack inside the
  loop is what got it this far), 0x451960 SetPartImage 0.942->0.957, 0x44b0b0 Play 0.845->0.869.
- unchanged: 0x44dba0 TBAvi::Play (operand order; also tried 8447/8168 compilers: same),
  0x44f780 TBEditNotify (dead `lea edx` from the palette lookup; 9 source shapes tried).

## Wave 5 (near-miss sweep, docs/agents/wave5/toolbox2.txt)
- match: TBClipboard::Open 0x456a70 / Close 0x456c20 (failure-block placement), TBIScrollBar Resize
  0x4517a0 (`(char)(m_sbFlags >> 2) & 1`), SetPartImage 0x451960, SetBuddy 0x451d70, ThumbOffset
  0x451e40, TBScrollBarKey 0x451ec0 (cases written out in full, no goto), TBIListBox GetItemRect
  0x4550b0, FindPrefix 0x454f60, FindExact 0x454fe0 (`while (1)`), ??_GTBIListBox 0x455a00 and
  ~TBIStringListBox 0x452250 (TBIListBox has an implicit dtor), TBIStringListBox::Sort 0x4534a0
  (switch), TBArray<TBListColumn>::Resize 0x453c60 (`bool ok` form in tbarray2.h),
  TBBitmapTextControl::GetTextWidth 0x4561a0 (`while (1)`), TBSwapLongs 0x4509b0,
  TBIWinEditButton::Resize 0x44fc70, TBSoundDeviceDirect::IsPlaying 0x44b580 (re-read `c->sample` in
  each test, `TBSoundChannel* h = &g_tbChannels[id ^ H]` for the handle path).
- improved: ReadFormat0 0x44ee10 0.977->0.997 (fh in its own block; width/height store order),
  TBTextLayout::Compute 0x4564c0 0.849->0.884, SetRange 0x451af0 -> equiv, v15 0x452f30 0.930->0.982,
  DrawString 0x456280 0.937->0.969, TBIListBox ctor 0x453f90 0.772->0.777 (`Nop()` at the end, which
  the original calls; the rest is Increment being inlined into SetSize, see BRIEF inline_depth note).
- 0x452460 stays annotated as `TBArray<TBListString>::Clear` (0.569) although it is
  TBIStringListBox::Init: the correct Init source scores 0.503 (Decrement gets inlined, the original
  calls it; it reaches 0.915 only under a file-wide `#pragma inline_depth(1)` that breaks Reset).
  Init source for reference: m_text = m_textFlags = 0; m_items.Clear(); m_items.m_destroy =
  DestroyItem; m_style |= 0x10; m_color0..3.fg = 0x1000000, 0x10000a4, 0x1a4a4a4, 0x10000ff;
  m_color4.fg = -1.
- left: ReadFormat1/ReadFormat2 0x44e420/0x44e7f0 and TBAtomLoad 0x44d400 (callee-saved pushes
  sunk past the early return; a `goto fail` at the end did not help), the channel-search loops in
  Play 0x44b0b0 / StreamPlay 0x44c950 (IV based on +0x4c instead of +0x48), Stream 0x44c2f0 (one
  dead store of n), crypt.cpp (tail-merged failure paths), TBSoundDeviceDirect::Stop/Unload etc.

## Wave 6 (docs/agents/wave6/toolbox2.txt)
- 0x447180 TBBuffer::DrawSpans: 0.205 -> 0.210 (verify's metric is noisy at this size; a per-call-segment
  diff went 0.32 -> 0.45 exact, 0.70 -> 0.79 with registers/offsets normalised). The blend slots take
  `float alpha` (as asm_blend16.cpp's TBBlendFill565/TBBlendMaskFill565), and the fill/mask prototypes in
  tbspans.h now put TBRGB first (same ABI, see BRIEF). With that, the fast-path fill/mask loops and the
  clipped fill loop are identical up to stack offsets. Writing `src = p` inside the inner `if` of the
  clipped 16-bit loop moved `d` into edi as in the original. Still open: the original frame is 0x34
  (ours 0x2c): the two span copies t (0x24) and s (0x2c) get separate slots in the original but share in
  ours, and spill-slot/x-slot assignment differs in the clipped loops. Tried: scope of s/t (function,
  block, per loop), memcpy/array/ReadSpan-helper forms, local dst/len temporaries, inline PixelAddr,
  function-scope declarations of every temp, src placement in all three clipped loops (108-variant
  search in scratch), while vs for loops; a 15-minute permuter run found only non-faithful variants.
- TBSoundReadStream 0x44c7e0: `if (d->inLen != fread(...))` (operand order of the cmp); still 0.928 (the
  original keeps dst in ebx and pushes ebx at entry).
- Checked without a gain (notes for the next pass): StreamPlay 0x44c950 (int/unsigned minp, per-iteration
  channel pointer), Stream 0x44c2f0 (ternary min; the dead store of n survives in the original only),
  ReadFormat0 0x44ee10 (fh at function/bi scope gives the 0x4b8 frame but puts fh below file; the
  original has unused 0x54, file 0x70, fh 0xb8, pal 0xc8, ch 0x48), TBTextLayout ctor 0x456490 (separate
  stores / init list: ours still loads ctl into ecx first), TBAtomLoad 0x44d400 (single-exit `if`, count
  at top: worse), _$E5 0x456470 is s_lastCtl's atexit dtor whose body only sets a guard bit at 0x490e40
  (same unsolved pattern as TBPalette's _$E2).

## Wave 7 (docs/agents/wave7/toolbox2.txt)
- match: tblayout _$E5 0x456470 (s_lastCtl as a static class member, TBTextLayoutCache; the $E SYMBOL
  numbers were remapped to what our compile emits: _$E9/_$E5/_$E8/_$E6), TBIStringListBox::SetItemState
  0x453190 (`flags &= ~4`), v15 0x452f30 (TBArray::Remove asserts `i < 0 || i >= m_count`; clamp without
  a temp), Save 0x452530 (each Write temp in its own block, lands in the dead `file` slot).
- equiv: TBIWinEditButton::Create 0x44f350 (left: operand order of `(r.top - r.bottom + h) / 2`),
  TBIScrollBar::Save 0x451110 (left: the original stores the word fields with a dword store).
- improved: ReadFormat1 0x44e420 0.685 -> 0.746 (goto out, if/do-while counter; left: n spilled instead of
  the counter, and ebx/ebp shrink-wrapped), TBTextLayout::Compute 0x4564c0 0.884 -> 0.892
  (`if (y == 0) y = lineH; m_height = y;`; the original keeps a store in each arm and puts the else block
  after the `lines--` blocks, which no if/else/ternary/goto shape reproduced). TBRelativePath: toupper
  compare operand order fixed (score unchanged; the remaining diff is esi shrink-wrapped in the original).
- Tried without gain: TBTextLayout ctor 0x456490 (separate stores, helpers, locals: the original keeps
  `this` in ecx for the stores), StreamPlay 0x44c950 (prio copy, inline priority read, decl order),
  TBEditNotify dead lea (pointer/ref/inline helper/memcpy shapes), ReadFormat2 shrink-wrap (return,
  f = 0, empty-then), ReadPacked 0x457f30 (packed/size slot order, `+= -4`), TBIListBox ctor (Increment
  defined outside the class or after SetSize: still inlined), Stop 0x44b410 (early return, base local,
  inline helper: the original shrink-wraps ebp, ours doesn't), DrawString *s CSE, TBReadPackedBitmap,
  TBReadRawBitmap pointer forms, TBAvi::Play sum spelling/decl order, HitPart frame add order.
  Permuter (90 s each) on 0x44c2f0, 0x44ee10, 0x452af0, 0x44ed20, 0x456490: no match; its best for
  0x44c2f0 changes `n1 + n2 > remain` into `n2 > remain + n1` (not equivalent; rejected).
- Shrink-wrapping goes both ways between ours and the original (ours shrink-wraps ReadFormat1/2 and
  TBAtomLoad, the original shrink-wraps TBRelativePath and Stop), so that residue is probably not one
  source idiom.

## Comment pass (toolbox2) findings
- 0x44a541 TBEllipseClipSpans is an ellipse rasterizer (two-region midpoint) over 0x40-byte row records
  (span start +0xc, length +0x38; writes ends to +4/+8, ORs +0: 4 empty, 8 cut left, 0x10 cut right).
- TBRandomMultiplitive::Next: 0x5e30*0x661f = 630360016, the Lehmer multiplier mod 2^31-1.
- Text control flag 0x01 (TBTC_NOWRAP in tbtextctl.h) actually ALLOWS multiple lines: name looks inverted.
  0x80 = one extra line of height, 0x100 = break long words per character.
- TBIWinEditButton::Create: (~style>>11)&1 tests ES_READONLY (0x800), not WS_DISABLED.
- TBIListBox: GetItemRect fills right/bottom with width/height; SetFocus(i,warp) puts mouse on top edge;
  SetCursor loads 32644 (IDC_SIZEWE); SelectRange stops at first not-already-selected item (bug?).
- Scroll bar m_sbFlags bit 2 = smooth thumb (clear -> ThumbOffset rounds to whole step).
- TB_SOUND_RING 0x15800 = 0.5 s of 44.1 kHz 16-bit stereo. TBSoundChannel::streaming: 0 static, 1 streaming,
  2 finished. Play flags: 1 steal only lower priority, 2 loop, 4 no restart if playing, 8 only if cached.
  Pan maps to +-2000, +-10000 at the ends.
- 0x4580e0 "TBMakeDir" is just _mkdir; TBClipboard::Close calls it on the temp file path (no effect), so
  the real name is unknown.
- tblistbox.cpp is out of address order (0x453f90 before 0x453f70/0x452250; 0x455a00 before 0x455970).

## Wave 10 (docs/agents/wave10/toolbox2.txt)
- match: TBIListBox ctor 0x453f90 (TBIListBox code moved to its own unit src/toolbox2/tbilistbox.cpp,
  which defines TBARRAY_OUTLINE_INCDEC so TBArray::Increment/Decrement are called, not inlined; the
  out-of-line copies still come from tbarray2.cpp), TBIScrollBar::SetRange 0x451af0 (store order
  m_min then m_max picks lo's dead arg slot for the fild temp).
- improved: TBTextLayout::Compute 0x4564c0 0.934 -> 0.995 (8 differing insns left: register choice
  of `limit = ctl->h + extra` and `h + newY`), StreamPlay 0x44c950 0.996 -> 0.998 (`idx = i;` before
  `ch = ...`, `bestIdx = i;` before `minp = pr;`; left: IV base +0x4c vs the original's +0x48).
- 0x452460 Init: writing the real TBIStringListBox::Init still inlines Decrement (0.503 < the Clear
  annotation's 0.569, so the Clear annotation stays). In the original Init keeps `lea esi,&m_items`
  and calls Decrement, which is what our code does when Decrement is not inlined into Clear;
  `#pragma inline_depth(1)` reproduces it only when in effect at the end of the TU (breaks Reset/dtor).
  Eager-instantiation test (bodies defined after Init) changed nothing.
- Tried without gain: TBAtomLoad (#pragma optimize s/y/g/p/t per function: none keeps all pushes at
  entry), TBIWinEditButton::Create and TBAvi::Play sum operand order (every spelling, casts, temps and a
  separate RECT canonicalise to the same order), ReadPacked case 3 (break/if/switch order), Save
  0x451110 (short temps/inline helper: the original's dword store of a word load is unexplained),
  TBReadRawBitmap pointer/loop spellings, FindChunk `first:` placement inside the loop, DrawString *s
  CSE (casts, s[0], *++s), Stop shrink-wrap (base local, compare order, loop shapes),
  Play 0x44b0b0 (StreamPlay's loop shape: no change). Permuter 90-120 s on 0x44c950, 0x44b0b0, 0x4564c0:
  no match (its 0x4564c0 best used a non-equivalent `w + ctl->w < x`).

## Wave 11 (gap-pass functions)
- New: TBIScrollBar Handle 0x450b60 (0.981), Draw 0x450f80 (match), _$E2 0x4515b0 (match, HitPart's
  s_repeat atexit dtor), SetImage 0x4515c0 (0.994); TBIStringListBox v14/Insert 0x452b90 (0.995),
  DrawItem 0x4535b0 (0.90); TBIListBox Update 0x4541f0 (0.75), vDraw 0x4548b0 (0.97), v03 0x454d80
  (0.89), b00/SetPos 0x455950 (match).
- Not functions: 0x450f6d, 0x451f9a, 0x455915 (padding before switch tables).
- Not attempted: 0x44fda0 (TBIWinEditButton properties dialog proc, 2399 B: CHOOSECOLOR, two
  TBWinBuffer previews, check-box table at 0x474920).
- Headers: tblistbox.h TBIButton now derives from TBIListRect (m_x..m_h, same layout), m_id at +0x20,
  slot 1 `unsigned int Update(unsigned int)`, slot 11 GetColor; TBIBuffer gained colour/flag/line
  calls; TBIClipRect helper (the rect-clamp shape of vDraw/DrawItem). tbtextctl.h: TBTextControl
  +4..+0x14 named (m_x, m_y, m_w, m_h, m_text). tbarray2.h: TBArray::Insert.
- Open: vDraw/v03 push ebx/ebp/edi at entry in the original (ours shrink-wraps); v03 keeps a 0 in
  edi; DrawItem keeps -1 in ebx and its column loop in dead param slots; Update's capture branch
  is laid out after the rest in ours.

## Wave 13 (toolbox2_ui, docs/agents/wave13/toolbox2_ui.txt)
- match: TBIScrollBar::SetImage 0x4515c0 (chained `h = w = y = x = 0` rect inits, `!u.w || !u.h`),
  TBIScrollBar::HitPart 0x451220 (store m_frame then re-read it instead of a temp), TBIListBox::v03
  0x454d80 (separate RECT zero stores + `return 0;` -> edi zero register pushed at entry).
- improved: TBIListBox::vDraw 0x4548b0 0.968 -> equiv (early `return` with `m_redraw = false` when the
  clipped rect is empty gives the entry pushes; chained clip init gives the order; left: r.m_y in edi vs
  ebp and clip.left in edx vs edi; TBClipTo/TBIClipRect helpers, decl order, rect copy as fields: no change).
- Tried without gain: Compute 0x4564c0 (limit/newY spellings, w/h decl order, no limit local; permuter
  60 s), v14 0x452b90 (field-wise/memset/{0,0,0}/{0,0} inits: see BRIEF; {0,0} leaves 2 diffs, worse score),
  DrawString 0x456280 (casts on the *s tests, loop shapes, early return: the original's eax use for the
  m_table/len tests kills al so `*s` is re-read; unresolved), Handle 0x450b60 (m_page load before the
  compare: Scroll(m_page * dir) spellings), Save 0x451110 (the dword store of `mov dx, word` comes from
  the compiler knowing v == edx; masks/casts don't give it), Update 0x4541f0 (original: ebx = 0 constant
  register pushed at entry and the capture branch in source order; col/focus/hot decl orders, extra
  return, if/else nesting: no change), DrawItem 0x4535b0 (original keeps -1 in ebx, frame 0x60; a
  `none` variable is constant-propagated), Init 0x452460 (real source + `memset(&m_text, 0, 8)` = 0.518 <
  the Clear annotation's 0.569; wrapper depth, helper split, position, `inline` Init: Decrement still
  inlined or Init inlined into the ctor).

## Wave 13 (io_core)
- Up: Play 0x44b0b0 0.954 -> 0.991 (one idx var, status at function scope; left: loop IV base +0x4c vs +0x48
  and the original's bestIdx in ebp), ReadPacked 0x457f30 equiv 0.990 -> wip 0.994 (`size = max;` before the
  Read in the simple arm; left: case 3 `*pbuf` in edx vs ecx).
- Tried, no gain: StreamPlay single idx (0.985, worse); IV base: pointer/index/do-while/continue/else forms
  and unsigned priority all base on +0x4c; TBReadRawBitmap separate k/j counters and 6 src/dst spellings
  (identical), permuter 60 s; FindChunk `first:` block after the level-up `continue` (moved to the end) or
  as a label after `continue;` (merged into the `jle`, 0.917); ReadFormat1 for/while/do counters, k/n
  declaration order and scope, `g_tbBitmapError = 0` (n stays spilled); ReadPacked case 3 `break` (0.982).

## Wave 14 (io_core)
- Up: ReadPacked 0x457f30 wip 0.988 -> equiv 0.994 (`size = max;` AFTER the Read in the simple arm on the
  new score). Left: case 3 `*pbuf` load in edx vs ecx (case order swap, permuter 60 s: nothing).
- Tried, no gain: FindChunk `first:` block in 5 more spots inside the loop (all land at the end, 0.976);
  TBReadRawBitmap byte temp / `src--` / bits local / unsigned got; ReadFormat1 n at function scope,
  `all` as counter, for/while counters; StreamPlay IV base (pointer local, `else if`, re-read priority,
  goto found, `&&` loop condition: only reading priority BEFORE the sample test bases on +0x48, which
  hoists the load; repro in build/w14_io_core/iv2.cpp).

## Wave 14 (toolbox2_ui)
- match: TBIStringListBox::v14 0x452b90 (`memset(&e, 0, sizeof(e)); e.flags = 0;`), TBIScrollBar::Save
  0x451110 (word fields through a `short` temp in its own block), TBIWinEditButton::Create 0x44f350
  (`int ch = h;` for the CreateWindowEx height, like cw).
- 0x452460 now annotated as the real TBIStringListBox::Init (src/toolbox2/tblistbox.cpp; the wrong
  TBArray<TBListString>::Clear annotation is gone from tbarray2.cpp). wip 0.415 (memset of m_text/
  m_textFlags; the plain stores give 0.387): ours still inlines Decrement into the inlined Clear.
  Tried: TBARRAY_OUTLINE_INCDEC for the unit (Init 0.847 but Reset/dtor/v14 regress: they inline
  Decrement/Increment in the original), nested-if / out-of-class Decrement, per-function inline_depth
  (inlining of template members is decided at the end of the TU: only the pragma state there counts),
  dummy stores, inline setters, dtor placement, 8168/8799/VC5 toolchains. Repros in build/w14_toolbox2_ui/t*.cpp.
  The dtor 0x452250 is now in address order (right after the ctor); everything still matches.
- Update 0x4541f0 0.649 -> 0.672: header copies reordered (drawnOnce, prevHot, prevFocus, prevCurrent,
  d4; exhaustive 120 orders, several tie). Left: ebx = 0 register from entry, capture branch layout.
- Tried, no gain: Compute 0x4564c0 (limit/newY/len/w,h scopes and spellings, permuter 60 s), Handle
  0x450b60 (m_page * dir in 12 spellings incl. inline Page()/ScrollPage helpers; permuter best was
  non-faithful), DrawString 0x456280 (while(len)/do-while/== 0/s[0] shapes: *s stays CSE'd in al).

## Wave 16 (toolbox2_ui)
- No new matches. vDraw 0x4548b0 equiv 0.941 -> 0.943: `r.m_h = 0;` before the chained clip init,
  then r.m_x/m_y/m_w (best of all 120 r-store orders x clip-line positions; clip chain re-permuted on
  top: no gain). Left: r.m_y in edi (orig ebp), clip.left in edx (orig edi) in the clip-x block.
  Permuter 60 s: best was this interleaving plus `clip.bottom + clip.top - r.m_y` (no score effect).
- Compute 0x4564c0: the udiff `mov [esp], R` vs `[esp+0x24]` line is a udiff masking artifact (the
  `line = g_tbTextLines` store is the same slot in both). Real residue is only two register choices:
  `limit = ctl->h + extra` (orig `mov edx,[esi+0x10]; ...; lea ecx,[edx+eax]`, ours loads into ecx and
  `add`s) and `h + newY > ctl->h + extra` in the line-break test (orig clobbers h's copy: `add edx,eax`,
  ours newY's). Operand spellings (h+newY / newY+h / h+y / y+h, extra+ctl->h, newY/limit order)
  all compile identically.
- Handle 0x450b60: original loads m_page right after `m_parts[3].m_offset` (before the compare) and
  then copies the setge/dec/and/inc result `mov eax,ecx` before `imul edx,eax`. Tried 14 more
  spellings (page/offset/t locals after the call in several orders, reusing m for dir, `dir *= m_page`,
  `if (m < t) p = -p`, static inline PageScroll(sb,dir)/(page,dir)/Dir(bool) helpers): all same or worse.
  The second residue (m_sbFlags in ecx vs edx in the next case) is probably the round-robin knock-on.
- TBEditNotify 0x44f780: the dead `lea edx,[pal+idx*4+0x400]` appears only in the FIRST
  TBI_GET_COLOR (bg); the second (fg) loads `lea eax,[..]; mov eax,[eax]` (pointer then deref). Not tried
  further this wave; a lead is that the two uses differ in shape (pointer local only in the second?).
- Scratch: scratchpad/w16_tb2ui/tryn.py (variant runner scoring by verify + udiff line count),
  dump.py (both disassemblies to ours.s/orig.s for a plain `diff`).

## Wave 16 (io_core)
- Up: ReadFormat1 0x44e420 0.925 -> 0.930: each `v` read in its own block, frame now 0x48 as in the
  original. Left: n and k swapped (orig: n in ebx, k in the dead `path` slot; ours k in ebx, n in the
  slot). Tried, no gain (with the new blocks): for/while/do counter forms (0.882-0.895), `n = n + ..`,
  `k--; while (k)`, k or n at block/function scope, `FindChunk("CPA:", n)`; permuter 60 s (best is
  non-faithful: `m_count + sizeof`).
- Tried, no gain: StreamPlay 0x44c950 second loop: `(void)g_tbChannels[i].sample` in three places,
  store-order swaps in both arms, `TBSoundChannel* c = g_tbChannels` copy, `a[n - 1]` indexing (0.938):
  the IV still bases on +0x4c (priority). TBReadRawBitmap 0x44ed20: 7 src/dst pointer spellings
  (`&bits[got] - 1`, `bits - 1 + got`, `(got - 1)`, separate `src--; dst--;`, bits local): identical;
  permuter 60 s: nothing. Original computes `src = bits + got` then `dec ebx` after the imul, with
  src in ebx and the second inner counter in ebp.
