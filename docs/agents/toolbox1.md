# toolbox1 notes (Toolbox library, Pinball.exe 0x431200-0x445000)

## BLOCKER: compiler flags
The Toolbox was compiled **without /GX** (no EH frames around `new T(...)`, implicit
destructors inlined into `delete this`). Please add to config/flags.json (toolbox1 can't):

    "src/toolbox/*.cpp": "/nologo /c /O2 /W3 /MT /DWIN32 /D_WINDOWS"

(toolbox2 almost certainly needs the same for src/toolbox2/.) Under the default flags, every
function that does `new`/`delete` of a class with a ctor/dtor scores wip. I verify with a
small script that imports tools/verify.py and replaces `verify.flags_for` with a lambda returning those flags; the counts below are under the no-/GX flags.
RTTI is on in the binary (dynamic_cast -> __RTDynamicCast, type descriptors), but cl emits the
same call without /GR (warning C4541 only), so /GR is not needed for code matching.

## Conventions found
- Free functions and static members are `__fastcall` (Toolbox was probably built with /Gr);
  variadic diagnostics stay cdecl. Member functions are normal thiscall.
- Diagnostics are compiled out: `TBError(fmt, ...)` -> 0x402040 (an ICF-folded `ret`), and
  `bool TBAssert(bool failed, fmt, ...)` -> 0x43b3a0 (`mov al,[esp+4]; ret`), so strings stay.
- Identical COMDAT folding is on: tiny virtuals (`ret 4`, `xor eax,eax; ret`) are shared across
  unrelated classes, even with game code (0x419de0, 0x419e10, 0x41ca80, 0x440440, 0x424ef0,
  0x455270 = `xor eax,eax; ret 4`, 0x45a134 = _purecall).
- TBResource has a non-virtual inline dtor; derived `Remove()` does `delete this`, which shows up
  as "store TBResource vtable 0x467720; call operator delete".
- memset() of a member range is how ctors/Close zero fields (rep stosd / mov sequence).
- Compiler-generated pieces can't be annotated by verify.py's name matcher: dynamic initializers
  / atexit stubs (0x4333d0, 0x4333f0, 0x433400, 0x43eff0, 0x43f020, 0x432050, 0x432060) and
  scalar deleting destructors (0x4335e0). Template members (TBArray<T>) also can't be matched:
  sym_matches doesn't understand `?$TBArray@D@@` scopes, and several instantiations share a name.

## Headers (include/toolbox/) — toolbox2 please include these rather than redefining
- tbstring.h  TBMemAlloc/TBMemFree/TBStr* (0x4330c0-0x433370)
- tbrandom.h  TBRandom (abstract, vt 0x467670), TBRandomAdditive (vt 0x467740, g_random @0x489a18).
              TBRandomMultiplitive (vt 0x46764c, 0x44d560..) is toolbox2's: derive from TBRandom.
- tbresource.h TBResource (vt 0x467720, size 0x18; list head 0x48b2d8)
- tbfile.h    TBFile (vt 0x467728, size 0x1c), TBVolume (no vt, 0x17c), g_tbFileOpenHook @0x489a10
- tbbfile.h   TBBFile : TBFile (vt 0x467a84, size 0x48) — code is toolbox2's (0x44d710..);
              TBClipboard : TBBFile (vt 0x467930) also toolbox2's.
- tbbitmap.h  TBBitmapTable : TBResource (vt 0x467768, size 0x40), TBBitmap (0x14)
- tbextern.h  my declarations of functions in toolbox2's range (names are guesses; tell me
              your names in your notes and I'll switch): TBAtomAdd 0x44d110, TBAtomRemove
              0x44d2c0, TBAtomGetString 0x44d390, TBAtomFind 0x44d3a0 (fastcall, table ids
              0x5fc3=dirs, 0x5fc4=file names); TBFullPath 0x44e350, TBPathFileName 0x44aac0,
              TBPathDir 0x456e60; TBBitmapTable::ReadFormat0/1/2 0x44e7f0/0x44e420/0x44ee10,
              ReadCached 0x44ebb0, ReadBits 0x44e670.


## Status (72 functions attempted)
With no-/GX flags: 68 match, 4 wip. With current default flags (build/verify): 65 match, 7 wip
(TBVolume::Mount, TBBitmapTable::Load, TBBitmapTable::Remove only differ by the /GX EH frame).

| file | range | notes |
|---|---|---|
| src/toolbox/tbfile.cpp | 0x4320b0-0x433010 | TBVolume + TBFile, all match except TBVolume::Hash 0x432450 (0.87, loop/regalloc), TBFile::FindFile 0x433010 (0.86, `name` should stay spilled on stack) |
| src/toolbox/tbstring.cpp | 0x4330c0-0x433370 | all 13 match |
| src/toolbox/tbrandom.cpp | 0x433410-0x4335c0 | all 9 match |
| src/toolbox/tbbitmap.cpp | 0x433600-0x433990 | all match except GetBitmap 0x433790 (0.98: original keeps the `g_tbBitmapError != 1` check on loop entry) |
| src/toolbox/tbwindow.cpp | 0x4339b0, 0x433a50 | IsAlreadyRunning match; CreateParent wip 0.43 (logic believed right; register allocation edi/ebp swapped) |
| src/toolbox/tbini.cpp | 0x441b50-0x441d50 | all 3 match |
| src/toolbox/tbdirty.cpp | 0x441db0, 0x441e20 | both match |
| src/toolbox/tbresource.cpp | 0x43ed90-0x43efc0 | all 6 match |

Not attempted (address order): 0x431620-0x432060 TBAnim (vt 0x467700: Remove 0x431620, frame/rect
lookups 0x431680-0x431af0; frame table of 12-byte short rects at +0x20, remap at +0x1c); 0x433d90
CreateChild, 0x433fd0-0x434af0 window procs (0x434100 = default parent WndProc), 0x434b50
ToolboxDefaultDialogProc / StubWnd, 0x435310-0x436120 TBFont (vt 0x467774, ctor 0x435d60),
0x436200-0x437070 text rendering, 0x437070-0x437370 TBText (vt 0x467784), 0x437440-0x438080
(message loop: "User break key has been pressed."), 0x4383c0-0x438a70 TBHotspot/TBRect,
0x438ae0-0x439040 TBInterface (CreateButton, "ITF:INF:"/"ITF:BTN:" chunk ids), 0x4392a0-0x439ba0
TBWinBuffer (vt 0x467844, WinG), 0x439db0 palette loader ("'%s' is not a Microsoft palette file"),
0x43a350-0x43e3c0 TBIEditButton/TBITextBox + TBArray<T> instantiations, 0x43e620-0x43e850
TBTextControl (vt 0x467948), 0x43ecc0-0x43ed70, 0x43f1a0-0x440620 TBIButton (vt 0x467810),
0x440620-0x441360 TBIPushButton (vt 0x467964), 0x4413a0-0x4415a0 TBSound/TBSoundDevice (vt
0x4679b0), 0x441640-0x441a50 registry helpers (HKEY_* names; object: +0 HKEY root, +4 key path,
+0x3ec scratch ptr; 0x441a50 falls back to TBIniWrite when root==0), 0x441ea0-0x4425c0 TBDirty
Copy/Add/..., 0x442610-0x444fff hand-written blitter fragments (no callers, odd addresses — likely
asm jump-table targets; probably not C++).

## TBArray<T> (template, header-only; instantiations inlined everywhere)
Layout (0x1c): +0 flags (1 = owns buffer, 2 = read only, 4 = zero-fill), +4 count, +8 allocated
bytes, +0xc block size (grow granularity, bytes), +0x10 data, +0x14 element destroy callback
`void (__fastcall*)(T* elem, bool)` called on Decrement, +0x18 ?. Ctor (0x43e0f0 for T=char):
zero 7 dwords, flags = 4, blockSize = arg. Out-of-line TBArray<char> copies: Resize 0x43df10,
ctor 0x43e0f0, Reset 0x43e110, Decrement 0x43e1f0, Clear 0x43e240. Every check is
`if (TBAssert(cond, "TBArray::X - ...")) ...` so the strings survive. Not written yet because
verify.py can't name template members (see above).

## Other layouts learned
- TBFile +4 m_base (offset in volume), +8 m_size (0 = plain file), +0xc m_pos, +0x18 FILE*.
  Volume entries: {hash, offset}; at offset: name[13 or 24 if version>=2000], u32 size, data.
- TBVolume::Hash: up-cased name, weighted sum with m_weights[24], xor, plus 4 bytes picked by m_perm.
- TBDirtyRect 0x1c {next, area, flags, l, t, r, b}; pool head 0x48daa4, size 0x48daa0.
- Globals: g_tbInstance 0x489da0 (HINSTANCE, defined elsewhere), g_random 0x489a18,
  g_tbIniFile 0x48c840, g_tbIniSection 0x48d96c.

## RTTI class map (all vtables in Pinball.exe; from complete object locators)
See the table at the end of this file.
```
0x46681c .?AVTBInterface@@ off=0 bases= []
     0:438ae0 1:455270 2:455270
0x4668ac .?AVTBFontTextControl@@ off=0 bases= ['TBTextControl', 'TBRect']
     0:43e660 1:43e2f0 2:43e3c0 3:43e6f0 4:43e400
0x4668c4 .?AVTBHotspot@@ off=0 bases= ['TBRect']
     0:424ef0 1:438a50 2:438a70 3:455270
0x466a60 .?AVTBBuffer@@ off=0 bases= []
     0:418b10 1:419010 2:419de0 3:419de0 4:419de0 5:419df0 6:4191e0 7:41a240 8:419e10 9:419de0 10:419e10 11:41ca80 12:419e20 13:41ae40 14:418df0 15:41b1e0 16:41b170 17:41b100 18:41b250 19:41a230
0x466ab4 .?AVTBWinTextControl@@ off=0 bases= ['TBTextControl', 'TBRect']
     0:43e660 1:44a7f0 2:44a8a0 3:43e6f0 4:44a950
0x466acc .?AVTBDDBuffer@@ off=0 bases= ['TBBuffer']
     0:41bd60 1:41c2e0 2:41c070 3:41c110 4:41c150 5:419df0 6:4191e0 7:41a240 8:41c440 9:41c480 10:419e10 11:41ca80 12:419e20 13:41ae40 14:418df0 15:41b1e0 16:41b170 17:41b100 18:41b250 19:41a230
0x466c6c .?AV?$LinkedList@PAVTBRect@@@@ off=0 bases= ['?$List@PAVTBRect@@']
     0:41ee20 1:41ec40 2:41ecd0 3:41eb80 4:424910 5:424940 6:424970 7:424980 8:4249b0 9:41ed20 10:424a10
0x466c9c .?AV?$LinkedList@PAUMessagePack@ScoreBoardContainer@@@@ off=0 bases= ['?$List@PAUMessagePack@ScoreBoardContainer@@']
     0:41ee00 1:41ec40 2:41ecd0 3:41eb80 4:424910 5:424940 6:424970 7:424980 8:4249b0 9:41ed20 10:424a10
0x466ccc .?AV?$List@PAUMessagePack@ScoreBoardContainer@@@@ off=0 bases= []
     0:41eb40 1:45a134 2:45a134 3:45a134 4:45a134 5:45a134 6:45a134 7:45a134 8:45a134 9:45a134 10:45a134
0x466cfc .?AV?$List@PAVTBRect@@@@ off=0 bases= []
     0:41eb60 1:45a134 2:45a134 3:45a134 4:45a134 5:45a134 6:45a134 7:45a134 8:45a134 9:45a134 10:45a134
0x466d2c .?AV?$ListIter@PAUMessagePack@ScoreBoardContainer@@@@ off=0 bases= ['?$ListIterator@PAUMessagePack@ScoreBoardContainer@@']
     0:41ef60 1:41ee60 2:424aa0 3:41ee80 4:41ee40 5:41eeb0 6:41ef00 7:41ef30
0x466d50 .?AV?$ListIter@PAVTBRect@@@@ off=0 bases= ['?$ListIterator@PAVTBRect@@']
     0:41efb0 1:41ee60 2:424aa0 3:41ee80 4:41ee40 5:41eeb0 6:41ef00 7:41ef30
0x466d74 .?AV?$ListIterator@PAUMessagePack@ScoreBoardContainer@@@@ off=0 bases= []
     0:41ef90 1:45a134 2:45a134 3:45a134 4:45a134 5:45a134 6:45a134 7:45a134
0x466d98 .?AV?$ListIterator@PAVTBRect@@@@ off=0 bases= []
     0:41efe0 1:45a134 2:45a134 3:45a134 4:45a134 5:45a134 6:45a134 7:45a134
0x467294 .?AV?$LinkedList@PAVTextEffect@@@@ off=0 bases= ['?$List@PAVTextEffect@@']
     0:424a80 1:41ec40 2:41ecd0 3:41eb80 4:424910 5:424940 6:424970 7:424980 8:4249b0 9:41ed20 10:424a10
0x4672c4 .?AV?$List@PAVTextEffect@@@@ off=0 bases= []
     0:4248f0 1:45a134 2:45a134 3:45a134 4:45a134 5:45a134 6:45a134 7:45a134 8:45a134 9:45a134 10:45a134
0x4672f4 .?AV?$ListIter@PAVTextEffect@@@@ off=0 bases= ['?$ListIterator@PAVTextEffect@@']
     0:424ab0 1:41ee60 2:424aa0 3:41ee80 4:41ee40 5:41eeb0 6:41ef00 7:41ef30
0x467318 .?AV?$ListIterator@PAVTextEffect@@@@ off=0 bases= []
     0:424ae0 1:45a134 2:45a134 3:45a134 4:45a134 5:45a134 6:45a134 7:45a134
0x46764c .?AVTBRandomMultiplitive@@ off=0 bases= ['TBRandom']
     0:429cf0 1:44d560 2:44d640 3:44d690 4:44d670 5:44d570 6:44d6e0 7:44d6c0
0x467670 .?AVTBRandom@@ off=0 bases= []
     0:4335e0 1:424ef0 2:433410 3:433470 4:433440 5:45a134 6:45a134 7:4334a0
0x4676e0 .?AVTBAvi@@ off=0 bases= []
     0:42ebd0 1:44dba0 2:44e020 3:44e0d0
0x467700 .?AVTBAnim@@ off=0 bases= ['TBResource']
     0:431620 1:431f60 2:431f90 3:431fc0 4:431fe0 5:432010 6:432000
0x467720 .?AVTBResource@@ off=0 bases= []
     0:43ee20
0x467728 .?AVTBFile@@ off=0 bases= []
     0:432d00 1:432d50 2:432650 3:432660 4:432670
0x467740 .?AVTBRandomAdditive@@ off=0 bases= ['TBRandom']
     0:4335e0 1:4334d0 2:433410 3:4335c0 4:4335b0 5:433500 6:433580 7:4334a0
0x467768 .?AVTBBitmapTable@@ off=0 bases= ['TBResource']
     0:433710 1:419de0
0x467774 .?AVTBFont@@ off=0 bases= ['TBResource']
     0:4360c0
0x467784 .?AVTBText@@ off=0 bases= ['TBResource']
     0:437370
0x467790 .?AVTBIUserButton@@ off=0 bases= ['TBIButton', 'TBHotspot', 'TBRect']
     0:43fe20 1:43ff10 2:43ff50 3:455270 4:440600 5:4403a0 6:4403e0 7:440400 8:440440 9:455270 10:43ffb0 11:440450
0x4677c4 .?AVTBITextBox@@ off=132 bases= ['TBIEditButton', 'TBIButton', 'TBHotspot', 'TBRect', 'TBIScrollBarBuddy']
     0:43de60 1:43de80 2:43de90 3:43dec0 4:43ded0
0x4677dc .?AVTBITextBox@@ off=0 bases= ['TBIEditButton', 'TBIButton', 'TBHotspot', 'TBRect', 'TBIScrollBarBuddy']
     0:43aeb0 1:43aa30 2:43ff50 3:43b660 4:439150 5:4403a0 6:4403e0 7:440400 8:440440 9:455270 10:43b3b0 11:440450
0x467810 .?AVTBIButton@@ off=0 bases= ['TBHotspot', 'TBRect']
     0:43fe20 1:43ff10 2:43ff50 3:455270 4:440600 5:4403a0 6:4403e0 7:440400 8:440440 9:455270 10:43ffb0 11:440450
0x467844 .?AVTBWinBuffer@@ off=0 bases= ['TBBuffer']
     0:4392a0 1:439630 2:439790 3:4397d0 4:4398e0 5:439b10 6:4191e0 7:41a240 8:439b90 9:440440 10:43de80 11:439850 12:419e20 13:41ae40 14:418df0 15:41b1e0 16:41b170 17:41b100 18:41b250 19:41a230
0x46789c .?AVTBCountDownTimer@@ off=0 bases= ['TBTimer']
     0:456140 1:456180
0x4678a8 .?AVTBTimer@@ off=0 bases= []
     0:456070 1:456120
0x4678b4 .?AVTBBitmapTextControl@@ off=0 bases= ['TBTextControl', 'TBRect']
     0:43e660 1:4561a0 2:456210 3:43e6f0 4:456280
0x4678cc .?AVTBIEditButton@@ off=132 bases= ['TBIButton', 'TBHotspot', 'TBRect', 'TBIScrollBarBuddy']
     0:43de60 1:43de80 2:43de90 3:43dec0 4:43ded0
0x4678e4 .?AVTBIEditButton@@ off=0 bases= ['TBIButton', 'TBHotspot', 'TBRect', 'TBIScrollBarBuddy']
     0:43aeb0 1:43aa30 2:43ff50 3:43b660 4:439150 5:4403a0 6:4403e0 7:440400 8:440440 9:455270 10:43b3b0 11:440450
0x467918 .?AVTBIScrollBarBuddy@@ off=0 bases= []
     0:45a134 1:45a134 2:45a134 3:419e10 4:41ca80
0x467930 .?AVTBClipboard@@ off=0 bases= ['TBBFile', 'TBFile']
     0:432d00 1:432d50 2:44d8b0 3:44d770 4:44d800
0x467948 .?AVTBTextControl@@ off=0 bases= ['TBRect']
     0:43e660 1:43e6b0 2:43e6e0 3:43e6f0 4:43e850
0x467964 .?AVTBIPushButton@@ off=0 bases= ['TBIButton', 'TBHotspot', 'TBRect']
     0:43fe20 1:440670 2:43ff50 3:455270 4:440600 5:4403a0 6:4403e0 7:440400 8:440440 9:455270 10:440620 11:440450 12:4410f0 13:440ef0 14:441100 15:441010 16:441040 17:440c70
0x4679b0 .?AVTBSoundDevice@@ off=0 bases= []
     0:424ef0 1:4415e0 2:440440 3:424ef0 4:455270 5:455270 6:455270 7:455270 8:455270 9:4415f0 10:4415f0 11:4415f0 12:455270 13:440440 14:455270
0x4679f0 .?AVTBSoundDeviceDirect@@ off=0 bases= ['TBSoundDevice']
     0:44af30 1:44b0b0 2:44b410 3:44ba80 4:44b640 5:44b670 6:44b580 7:44bb30 8:44b830 9:44bbc0 10:44bd20 11:44be40 12:455270 13:440440 14:44bb70 15:44c2f0
0x467a34 .?AVTBSoundDeviceDirectStream@@ off=0 bases= ['TBSoundDeviceDirect', 'TBSoundDevice']
     0:44af30 1:44c950 2:44b410 3:44ba80 4:44b640 5:44b670 6:44b580 7:44bb30 8:44b830 9:44bbc0 10:44bd20 11:44be40 12:455270 13:440440 14:44bb70 15:44c2f0
0x467a84 .?AVTBBFile@@ off=0 bases= ['TBFile']
     0:432d00 1:432d50 2:44d8b0 3:44d770 4:44d800
0x467a9c .?AVTBIWinEditButton@@ off=0 bases= ['TBIButton', 'TBHotspot', 'TBRect']
     0:44f520 1:44f5c0 2:43ff50 3:455270 4:44f310 5:44fc10 6:44fc70 7:440400 8:44fcb0 9:44fcf0 10:44f700 11:440450
0x467ad4 .?AVTBIScrollBar@@ off=0 bases= ['TBIButton', 'TBHotspot', 'TBRect']
     0:450f80 1:450b60 2:43ff50 3:4511d0 4:451fc0 5:4403a0 6:4517a0 7:4515c0 8:440440 9:455270 10:451110 11:440450
0x467b0c .?AVTBIStringListBox@@ off=132 bases= ['TBIListBox', 'TBIButton', 'TBHotspot', 'TBRect', 'TBIScrollBarBuddy']
     0:455950 1:455970 2:455980 3:4559a0 4:4559b0
0x467b24 .?AVTBIStringListBox@@ off=0 bases= ['TBIListBox', 'TBIButton', 'TBHotspot', 'TBRect', 'TBIScrollBarBuddy']
     0:4548b0 1:4541f0 2:43ff50 3:454d80 4:453f70 5:4403a0 6:4403e0 7:440400 8:440440 9:455270 10:452530 11:440450 12:4529f0 13:452af0 14:452b90 15:452f30 16:454f60 17:454ef0 18:454fe0 19:453090 20:4530c0 21:4530f0 22:453130 23:4550b0 24:453190 25:453270 26:4551f0 27:4532b0 28:453310 29:455280 30:4533f0 31:453340 32:453420 33:455340 34:4553b0 35:4553c0 36:455430 37:4534a0 38:4535b0 39:4529b0 40:452740
0x467bd0 .?AVTBIListBox@@ off=132 bases= ['TBIButton', 'TBHotspot', 'TBRect', 'TBIScrollBarBuddy']
     0:455950 1:455970 2:455980 3:4559a0 4:4559b0
0x467be8 .?AVTBIListBox@@ off=0 bases= ['TBIButton', 'TBHotspot', 'TBRect', 'TBIScrollBarBuddy']
     0:4548b0 1:4541f0 2:43ff50 3:454d80 4:455a00 5:4403a0 6:4403e0 7:440400 8:440440 9:455270 10:454c10 11:440450 12:454180 13:455050 14:454ee0 15:455750 16:454f60 17:454ef0 18:454fe0 19:455050 20:455060 21:455070 22:4550a0 23:4550b0 24:455150 25:4551a0 26:4551f0 27:455260 28:455270 29:455280 30:4533f0 31:4552c0 32:455320 33:455340 34:4553b0 35:4553c0 36:455430 37:455750 38:455760
```

## Wave 2
Done by 5 sub-agents plus the coordinator agent. Final verify.py over src/toolbox/*.cpp (toolbox flags):
**349 annotated: 298 match, 4 equiv, 47 wip** (wave 1: 72). toolbox2 still compiles (302 match / 3 equiv / 46 wip).

| file | range | match/equiv/wip | non-matching |
|---|---|---|---|
| tbanim.cpp (new) | 0x431620-0x432010 | 12/0/2 | GetFrameRect 0x431830 (0.96), DrawFrame 0x431af0 (0.56) |
| tbfile.cpp | +0x432040-0x432080 static init, Locate 0x4326c0 | 32/0/2 | Hash 0x432450, FindFile 0x433010 (wave 1) |
| tbrandom.cpp | +_$E 0x4333c0-0x433400, ??_GTBRandom 0x4335e0 | 14/0/0 | |
| tbwindow.cpp | 0x4339b0-0x433d90 | 1/0/2 | CreateParent 0x433a50 (0.44), CreateChild 0x433d90 (0.89) |
| tbfont.cpp (new) | 0x435310-0x4361b0 | 3/0/6 | window helpers 0x435310/500/740/830/930, GetTextWidth 0x436120 |
| tbtext.cpp (new) | 0x437070-0x437370 | 3/0/0 | |
| tbmsg.cpp (new) | 0x4373c0-0x438380 | 26/0/5 | Get 0x437440, Update 0x4375d0 (byte narrowing, suspected compiler), GetMouse 0x4376e0, HotspotAdd 0x438080, HotspotRemove 0x4381b0 |
| tbrect.cpp (new) | 0x4383c0-0x438a70 hotspot dispatch | 9/2/1 | Dispatch 0x4383c0; equiv 0x438730, 0x4388d0 |
| tbinterface.cpp (new) | 0x438ab0-0x439110 | 5/0/1 | Unload 0x439040 |
| tbwinbuf.cpp (new) | 0x439250-0x439b90 | 8/1/3 | ctor(HWND) 0x4392c0, Find 0x439820, SetColors 0x439b10; equiv SetPalette 0x4398e0 |
| tbpalette.cpp (new) | 0x439ba0-0x43a340 | 9/0/4 | 0x439ba0, Load 0x439db0, FindNearest 0x439f60, operator== 0x43a070 |
| tbeditbtn.cpp (new) | TBAssert 0x43b3a0, 0x43b9f0-0x43ded0 | 13/0/3 | SetText 0x43c070, SetSelection 0x43c5e0, GetTextById 0x43ddc0 (inlined GetData: original reloads m_count before the index assert; 3 rewrites of GetData didn't fix it) |
| tbarray.cpp (new) | TBArray<char> 0x43df10-0x43e240 (SYMBOL) | 4/0/1 | Resize 0x43df10 (0.95) |
| tbtextctl.cpp (new) | 0x43e2f0-0x43ed70 | 10/0/2 | FontTextControl::GetTextWidth 0x43e2f0, HitTest 0x43eb30 |
| tbresource.cpp | +_$E 0x43efe0-0x43f030 (static TBArray @0x48b408) | 10/0/0 | |
| tbbutton.cpp (new) | 0x43f1a0-0x440600 | 14/1/10 | 0x43f1a0, 0x43f280, Key 0x43f360 (0.19), 0x43f720, NextTab 0x43f7a0, 0x43f9b0, TBIButton ctor 0x43fb90, 0x440180, TBIPushButton ctor 0x440500; equiv Save 0x43ffb0 |
| tbpushbtn.cpp (new) | 0x440620-0x441130 | 9/0/0 | |
| tbsound.cpp (new) | 0x4413a0-0x4415f0 | 5/0/1 | Decompress 0x4414a0 |
| tbreg.cpp (new) | 0x441600-0x441a50 | 8/0/1 | Read 0x441850 (0.99) |
| tbdirty.cpp | +Copy/Add/AddLine/Clear | 3+1/0/3 | Copy 0x441ea0, Add 0x441f70, AddLine 0x4422e0 |
| asm_blit0-3.cpp (new) | 0x442610-0x444f9b (MASM blitters, naked __asm, toolbox2asm method) | 76/0/0 | |

### Not attempted (left for wave 3)
0x433fd0 dialog-from-interface, 0x4340d0 destroy window, 0x434100 TBParentWndProc (1.8 KB), 0x434af0 child
WndProc, 0x434b50 ToolboxDefaultDialogProc, 0x435a30 app init, 0x435ae0 message pump, 0x435d10-0x435d40
TBPalette global static init, 0x435d90 TBFont::Load, 0x436200-0x437070 text rendering, 0x437100
TBText::Load, 0x437af0 input OnMessage, 0x439150 ??_GTBITextBox, 0x439170-0x4391f0 static inits (0x4391c0..
probably start of the winbuf TU), 0x439400 AllocateImage, 0x439630 Invalidate, 0x4398f0 TBRealizePalette,
0x43a0d0 AddSystemColors, edit button big members 0x43a350 ctor/0x43a660 dtor/0x43a770/0x43aa30/0x43aeb0/
0x43b3b0/0x43b660/0x43b7b0/0x43baa0/0x43bd10/0x43bf10/0x43c1a0/0x43c290/0x43c660/0x43c9c0/0x43cd50/0x43cee0/
0x43d000/0x43d0e0/0x43d230/0x43d420, 0x43d220 TBTimer global static init, 0x43e400 FontTextControl::DrawString,
0x43e860 GetCaret, 0x440670 TBIPushButton::OnEvent (+0x440c60 atexit of its local static timer), 0x440c70
UpdateFrame, 0x441170-0x441380 TBSound device dispatch helpers (toolbox2 names 0x441190 TBSoundFindDevice,
0x441360 TBSoundGetPath, 0x441380 TBSoundNotify), 0x442490 TBDirty::Flush (needs TBBuffer vtable).

### Layouts (see headers for details)
- TBBFile (tbbfile.h): +0x20 is `union { int m_chunk[10]; TBBChunkState m_read; }` = toolbox2's TBBFileReadState
  (level, index, end[3], pos, size, id[3][4]). toolbox2's macros on m_chunk keep working.
- TBAnim (tbanim.h, vt 0x467700), TBFont (tbfont.h, vt 0x467774, 0x1044, TBGlyph[256] @+0x20), TBText
  (tbtext.h, vt 0x467784, 0x34, list head 0x48a5c4 — also the string tables).
- TBRect {x,y,w,h} no vtable; TBHotspot : TBRect@+4 (vt 0x4668c4, 0x50); TBIButton : TBHotspot (0x84,
  single inheritance — toolbox2's tbiui.h `TBHotspot, TBIRect` is wrong); TBIPushButton (0x90, m_push@+0x84);
  TBInterface (vt 0x46681c, 0x34) — all in tbbutton.h / tbinterface.h.
- TBIEditButton (tbeditbtn.h): buddy subobject @+0x84, TBArray<char> text @+0xa0, TBTextControl* @+0xd4, style
  @+0xdc, ~0x11c. TBTextControl : TBRect@+4 (0x20; text +0x14, flags +0x18, top line +0x1c).
- TBArray<T> (tbarray.h): same names as toolbox2's tbarray2.h; 0x43e0f0 is `void Init(int)`, not a ctor. Inline
  ~TBArray tests `!(m_flags & 2)` -> Reset() first (fixed in wave 2; made 0x43f030 match).
- TBWinBuffer (tbwinbuf.h, vt 0x467844, 0x7c, own fields +0x60..+0x78); TBPalette (tbpalette.h, 0x804, no vt).
- TBRegistry (tbreg.h, 0x3f0, global 0x48c450); TBDirty bounding box +0xc..+0x18; TBWaveHeader/Decoder (tbsound.h).
- Several files use local minimal TBBuffer views because pinball/tbbuffer.h / pbdraw_tb.h define conflicting
  TBAnim/TBRect/TBPalette. Consolidating TBBuffer into a shared header is a wave-3 cleanup.
- Hotspot globals 0x48aa5c..0x48aa74 are defined once, in tbmsg.cpp.

### Idioms
- `$E` static-initializer symbols are numbered per .obj (not address order) and renumber when code is added
  above; compile, list obj symbols and annotate with `// SYMBOL: _$En`. Renumber script (scratch, may vanish):
  fixE.py <src> <obj>. Static member of a class with inline ctor + empty inline dtor -> 4 stubs (wrapper, ctor,
  atexit, guard-bit dtor); members in one TU share a guard byte.
- Keep remapped indices in a new variable (`idx = m_remap ? m_remap[f] : f`) — reassigning the param changes codegen.
- MSVC6 reuses dead param slots as temps; uninitialized locals show as bare `push ecx`; whole-struct copies
  (`*r = *b`, `TBRGB c = color`) reproduce copy sequences; switch case order controls block placement.
- Second-base virtual overrides are ordinary member functions (`this` adjusted by -0x84 in the body).
- MASM blitters: toolbox2asm's generator plus one fix — string instructions written bare (`rep movsb`).
- For toolbox2: the countdown-timer static init 0x43a2f0 needs TBTimer with an empty inline dtor and
  `TBCountDownTimer(max) : TBTimer(max,0) { m_autoReset = -1; }`; tbpalette.cpp uses local views until
  toolbox2's tbtimer.h has them.

## Wave 3 (todo_toolbox_lo, 0x431200-0x445000)

Result on the 61-entry list: 28 match, 9 wip, 24 not attempted. Off-list fixes that now match:
TBColorMap::Update 0x436e90, TBWinBuffer::SetPalette 0x439040, 0x4398e0, the 4 TBColorMap::s_palette
`$E` stubs (0x435d10-40), TBWinBuffer::s_palette + s_manager `$E` stubs (0x439170-0x4391f0),
~TBWinBufferManager 0x439200.

Matched: TBSound* wrappers 0x441170-0x441380 (tbsound.cpp), TBDialogBox, TBWindowDestroy,
TBChildWndProc, ToolboxDefaultDialogProc (tbwindow.cpp), WinMain, TBBlitGlyph8/16, TBFont::Expand
(tbfont.cpp), ??_GTBITextBox 0x439150.

Left wip (best score, what is still different):
- TBParentWndProc 0x434100 0.43: register allocation (original ebx=msg, edi=hwnd, ebp=wParam), and
  the case block order. Source case order so far: DESTROY, PAINT, NCHITTEST, GETMINMAXINFO, SIZE,
  SETCURSOR, ACTIVATEAPP, COMMAND, SYSCOMMAND, VSCROLL/HSCROLL (shared tail), ENTERIDLE,
  CTLCOLOREDIT, button-down group falling through to input, PALETTECHANGED/QUERYNEWPALETTE,
  `default:`, 0x2402/0x2401/0x2400. Taking out the explicit `default:` made it worse.
- TBPollMessages 0x435ae0 0.985: one register swap in the negative-ms branch.
- TBFont::Load 0x435d90 0.90: the name is spilled to the stack, the glyph pointer base is +0x24,
  and the frame is 8 bytes bigger.
- TBBlitGlyphAA8/AA555/AA565 0x4367b0/0x436980/0x436b00 0.76-0.81: stack slots for the rgb bytes
  and the blend order. AA8 keeps the palette entry pointer in a stack slot.
- TBText::Load 0x437100 0.58: the original keeps file size in ebp and the write pointer in edi,
  and keeps `size` live, not reloading m_data. Escape handling is right.
- TBPalette::AddSystemColors 0x43a0d0 0.68: the 3 GetSysColor results share stack slots with the
  `start` local, and each entry compare reloads the bytes.
- TBDirty::Flush 0x442490 0.938: `this` is in ebx and the 0 constant in ebp in the original (ours
  has ebp/edi). Probably a local declaration order issue.

Idioms:
- A static class member with an empty inline dtor gives 4 `$E` stubs: wrapper, ctor, atexit and a
  guard-bit dtor. A plain global gets no guard-bit dtor, which is why 0x48aaa0 is
  `TBWinBuffer::s_palette` and the 0x489db8 palette is `TBColorMap::s_palette`. `$E` numbers per obj
  shift whenever code or inlines above change: list them with verify.coff_functions. The obj order
  is (n+3, n, n+2, n+1).
- MSVC6 does not devirtualize a virtual call on a local object made through an inline wrapper
  (`TBFile::Get` -> `Read`).
- An `int c[3]` array local reproduces separate fild/stack slots, where scalars get merged.
- Byte-field conversions: `(unsigned char)((unsigned short)c >> 10) << 3` gives `shr dx,0xa; shl dl,3`.
  Without the casts it folds to `shr 7; and 0xf8`. An index loop `for (i<256) { &a[i], &b[i] }` beat
  a pointer loop for TBColorMap::Update.
- Comparison operand order is kept as written: `d->m_base <= id` vs `id >= d->m_base`.

Header changes: TBPalette `~TBPalette() {}`; TBWinBuffer::s_palette; SetPalette(int); TBBuffer
(tbwinbuf.h) GetClipRect/SetClipRect/SetFlags/ClearFlags; TBFile::Get inline; TBFont m_size is an
int and Expand returns bool; TBDirty::Flush(TBBuffer*).
TBArray::Resize (0x43df10, 0.954): the toolbox2 tip (compute `grow` before the flag test) is already
how tbarray.h does it. Moving `grow` above `if (p)` dropped it to 0.937. What is left is that the
original keeps `ok` in a stack byte.

## Comment pass (toolbox_a): facts learned
- MASM blitters 0x442610-0x444f9b (src/toolbox/asm_blit0-3.cpp) are the entries of six 32-entry
  tables used by TBBuffer::DrawBitmap / DrawScaled: g_tbBlit16 0x473ed8, g_tbScale16 0x473f58,
  g_tbBlit8to16 0x473ff8, g_tbBlit8to16M 0x474078 (mirrored), g_tbScale8to16 0x4740f8,
  g_tbScale8to16M 0x474178. Index bits: 1 (buffer flags&1) colour 0 transparent; 2 (&0x100) source
  index through the 256-byte table 0x474200 (8->16 only; 16->16 routines ignore it); 4 (&0x80) only
  write dst pixels that are 0; 8 (&4) checkerboard, every other pixel with phase (x+y)&1 (the parity
  arg); 0x10 (&0x200) XOR onto dst. Several slots share one routine.
- 8->16 routines index the remap as ebx = remap>>1 with the source index in bl, so the remap table
  must be 512-byte aligned.
- Scaled routines: x step = integer + 32-bit fraction (add/adc); y step picks one of two row
  increments from 0x473ec0/0x473ec4 (16-bit src) or 0x473fe0/0x473fe4 (8-bit src) by the carry.
- 0x444d1e, 0x444ded, 0x444ec2, 0x444f9b are not referenced by any table (scaled 8->16 variants
  combining only-into-empty + checkerboard + XOR).
- g_tbBlit16[0] 0x442610 is the only optimised one (rep movsd when src/dst share dword alignment).
- TBFile::Locate returns offset = entry offset + 0x1c (24-byte name + size), which is only right for
  version-2000 volumes; Open/OpenInVolume read the name length by version correctly.
- TBColorMap::Update 0x436e90: the RGB555 branch `(c & 0xffff0000) == 0x10000` is dead for c < 0x8000,
  so the map is built from the else branch (c taken as R | G<<8 | B<<16 bytes).

## Wave 12 (toolbox_a)
Matched: TBWindow::CreateParent 0x433a50 (`int cx = w ? w : GSM()` new local in w's dead slot, then
`w = cx + extraW`; `extraH = 0` up front), TBBlitGlyphAA8 0x4367b0 (`255 - a` inline per channel).
Raised: TBMakeDialogTemplate 0x435830 0.848 -> 0.896 (cx computed before x, LOWORD inline,
`units = HIWORD(units)`), TBFont::DrawString 0x436200 0.982 -> 0.984 (`h += gy - clip.y`).
Still open:
- TBParentWndProc 0.945: only 4 blocks differ, all temp-register choice (ACTIVATEAPP loop pushes
  ecx/edx, second switch dispatch ecx, COMMAND edx, SYSCOMMAND rect compare); everything else incl.
  tables is byte-exact. Loop forms, w declaration placement, permuter (beam) did nothing.
- DrawFrame 0.972: case 3 `ry += y` loads y into ebx (orig) vs edx; store order/forms tried.
- DrawString 0.984: gy and dst slots swapped (orig gy at 0x10), gy kept in eax at the join in ours.
- AA555 equiv: c[] and d[] slots swapped (orig c below d), which also flips fmul operand order.
- FontTextControl::DrawString 0.961: orig spills s to a new 0x10 slot and keeps x in esi inside the
  underline block; helper/copy-variable/`s = ++p` forms gave identical code.

## Wave 13 (toolbox_a)
No new matches; src unchanged. Tried (all no change unless noted), so don't repeat:
- AA555 0x436980: d[] declared first / at function or loop scope / one `int c[3], d[3]` / struct
  members / brace initialisers / renaming c (6 names) / swapped operand order `d*g + c*f` /
  scalar c0..c2 (same score, other slots) / unsigned short color param / e[] for results. Slot
  order (orig c BELOW d, opposite of matched AA565) does not follow names or declaration order.
- MakeDialogTemplate 0x435830: original's LOWORD(units) is in ecx and dies before p is
  materialised (t[1] stored via [ebp+2]); t[0]/t[1] through t with p = t+2 (0.840), cx/sx locals
  before the zeros, WORD/int/DWORD bx locals (0.83), DWORD units (0.848), WORD* p: none got it.
- TBFont::DrawString 0x436200: every equivalent spelling of the y-clip compare/assign is
  canonicalised; gy/dst declared at function or loop top, dst expression order: identical code.
  The permuter's only gain was `gy + clip.y < h + clip.h` (NOT equivalent, rejected).
- FontTextControl::DrawString 0x43e400: `s = ++p` + `*p`/`ch[0] = *p` (0.933) gives the
  original's spill shape (s in a new 0x10 slot, x in esi) but {this,p} and s swap ebx/esi; p
  declared at top/in the if, `*p ? p + 1 : 0` update, `int n = p - s`, s-vs-p uses mixed: no swap.
  Permuter's gain (`r.right = x + cw; r = clip;`) changes behaviour, rejected.
- DrawFrame 0x431af0: y temp ebx (orig) vs edx; `==`/else and `!()` forms of the scale test,
  `r[n] = rv + y` forms, `int yy = y`, reusing bx/by (0.842), permuter 60 s: nothing.
- TBParentWndProc 0x434100: the 4 differing blocks are the original's temp registers rotated
  by one (orig ecx/edx where ours eax/ecx, ecx where ours edx, eax where ours ecx); constant-msg
  args, block-local RECT (0.930), declaration swaps, comparison operand swaps: no change.

## Wave 14 (toolbox_a)
Matched: TBMakeDialogTemplate 0x435830 (w/x divided in place before the header stores,
`units = HIWORD(units)` after the two style stores), TBFontTextControl::DrawString 0x43e400
(underline block reads p[1]; `s = p + 1` assigned after the block).
Still open (tried this wave, don't repeat):
- DrawFrame 0x431af0 0.961 (rest of the score loss is the jump table): y temp ebx vs edx. rx-first,
  direct `r[n] = rv + y`, init spellings/order, bx/by reuse (0.654), permuter 60 s: nothing.
- AA555 0x436980 equiv: arrays are scalarised per element (int v[2][3] / int v[6] in either order
  give the same slots); results not written back into d[] (scalars or inline) -> 0.751.
- TBFont::DrawString 0x436200 0.948: sy unsigned, gy/gx and h/w order, dst operand order, late sy
  decl, cy local, struct gy/dst: no gain. `h -= sy` / `gy += sy` reach 0.951 by different code,
  not the original's shape; not kept.
- TBParentWndProc 0x434100 0.923 (much of the loss is jump tables): untouched beyond review.

## Wave 16 (toolbox_b)
No score changes (files identical to HEAD). Findings / leads:
- TBIButton ctor 0x43fb90 0.963: only residue is `mov edx,[esi+0x58]; add edx,eax` (orig) vs `add eax,[esi+0x58]` for m_frame, and in the colour loop orig uses eax=vtable/ecx=lea/edx=movsx where every other Read call (and ours) uses edx/eax/ecx. Spellings of the sum, helpers and loop shapes listed in BRIEF Wave 16 all compile identically; the loop's different register order hints the loop Read is a different call shape in the original (an inline wrapper?), untested.
- TBIPushButton ctor 0x440500 0.741: pure esi<->edi swap (orig this=edi, &m_push=esi). Pointer/reference locals for m_push are canonicalised away; permuter 60 s: nothing.
- UpdateFrame 0x440c70 0.715: orig frame 0x18 vs ours 0x14: orig keeps `a` in memory (slot 0) and hot at 4, s8 at 8, b at 0xc, orig/cur at 0x10/0x14; ours keeps `a` in esi. Something else must be register-resident in the original (register pressure elsewhere); not found.
- NextTab 0x43f7a0 0.736: orig puts back = flags&4 in ebx itself (`and ebx,4`, flags kept in its [esp+0x14] slot) and loop 2's bottom reloads back from [esp+0x1c] after the inlined SameWindow clobbers ebx, i.e. loop 2 also tests `back` and neither loop is known-infinite to the compiler. `while (back)` for loop 2 alone scores 0.675.

## Wave 16 (toolbox_a)
No new matches; src unchanged (every owned file identical to HEAD). Scratch: scratchpad/w16tba/
(var.py = apply N text variants of a block to a src file, udiff each, restore).
Leads / tried (don't repeat):
- AddSystemColors 0x43a0d0 0.874: LEAD. The original stores `start = 246` to a stack slot BEFORE the
  GetStockObject/GetPaletteEntries calls (`mov [esp+0x10],0xf6`) and reloads it after the `=10` store.
  Declaring `int start = 246;` right after `PALETTEENTRY stock[256];` (before the call) reproduces that
  exactly and aligns every instruction offset with the original, but scores 0.869 (not kept: below HEAD)
  because the slots are still wrong: orig {start,shadow} share 0x10 and highlight is 0x14; ours
  {start,shadow} 0x14 and highlight 0x10 (light 0x18 in both), which also rotates the compare temp
  regs. With the early start: decl order/separate decls of light/highlight/shadow, `(void)` refs on
  start/highlight/shadow, `PALETTEENTRY c[3]` in all 6 orders (0.78-0.86), stock/start at function
  scope, shadow in a later decl: no change of the slot pair.
- operator== 0x43a070 equiv: only the latch order of the two pointer IVs differs (orig p's IV `edx`
  first). b-before-a decls (0.765), reference locals, index form, `++i`, split ifs, `!(==&&)`, n-1
  counter (right latch but extra mov, 0.872), pointer walk (0.729), for (0.814), inline helpers
  (same/diff/reversed args, 0.765-0.903): none.
- AddLine 0x4422e0 0.957: b.x0 slot (orig shares e.x's 0x14, ours r[0]'s 0x1c) and the quarter-point
  block (orig finishes a.x's add before `mx +=` so mx updates in place in esi). All statement orders
  of that block, r[] written directly (0.909), e.x/e.y updated in place (0.875), q temps, int vs
  struct a/e (0.948), r/e decl at block top, if/else and inverted-if around Add: no change.
- TBVolume::Hash 0x432450 0.945: orig computes the weights-minus-buf IV as `sub ebx,ecx; add ebx,0x140`
  in this's register and x in edi; ours `lea edi,[ebx+0x140]; sub edi,ecx`, x in ebx. `m_weights[b-buf]`
  (0.827), int index for both (0.745) or weights only (0.809), w decl placement (0.868 late),
  w++/b++ order, mul operand order, x short/int, sum unsigned/int: none; permuter 60 s: no gain.
- TBStrings::Get 0x437440 0.804: identical code with registers rotated (orig s=eax, d=ecx, char=dl;
  ours s=ecx, d=edx, char=al). d-first decl (0.786), char local, top decls, int n for LoadString result,
  HINSTANCE local, inline helper (d,s)/(s,d)/returning d, for loop: no change.
