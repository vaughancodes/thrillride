# pbsys package notes (Pinball.exe 0x426420-0x4310c0)

## Files (address order)
| file | range | notes |
|---|---|---|
| src/pinball/pbgame.cpp | 0x426420-0x426720 | saved-game memory buffers. complete. |
| src/pinball/pbinit.cpp | 0x426720-0x428960 | init/table load, sound queue + music helpers. |
| src/pinball/pbtimer.cpp | 0x428960-0x429c00 | timers (start at 0x428960, not 0x428a20 as config says), main loop, play loop, quit, menu commands, input polling. |
| (pbinetscore.cpp) | 0x429c00-0x42c080 | not started. 0x429c00..0x429cf0 is a global-object ctor/dtor + eh-vector helpers (object at 0x47bb68, array of 8 x 0x40 at +0x5c). |
| src/supt/resopen.cpp | 0x42c080-0x42c1d0 | ResLoad / ResFree. complete. |
| src/supt/crypt.cpp | 0x42c1d0-0x42c5c0 | TBCrypt cipher class + checksum (inline asm) + CryptWrite/CryptRead block format. |
| src/pinball/pbblend.cpp | 0x42c5c0-0x42ca30 | name unknown. RGB555 blend loops (inline asm, MMX), blend selector, HasMMX (cpuid via _emit). |
| src/pinball/pbsupt.cpp | 0x42ca30-0x42d7d0 | name from assert string at 0x42d650. accessors for g_489434 table info, light flags, cheat-code match. |
| (pbswitchtable.cpp) | 0x42d7d0-0x42dcc0 | one big SEH function (Ghidra missed it); strings "%s1.TBA".."%s.PAL" + pbswitchtable.cpp. not started. |
| src/pinball/pbutil.cpp | 0x42dcc0-~0x430a10 | name unknown. PBAssert (0x42e390), PBError, PBFormat, ShellExecute/browser, number formatting, CD check. |
| (WON loader) | 0x430a10-0x4310c0 | not started. |

Ghidra's function list (config/functions/Pinball.csv) misses many functions in this range
(0x4278e0, 0x428b70, 0x42b8d0.., 0x42c6d0, 0x42c8a0, 0x42ce70, 0x42d0d0, 0x42d0f0-0x42d140,
0x42d270, 0x42d7d0, 0x42df30, ...). Scan for 16-byte-aligned code after padding.

## Calling convention / build
- The whole game is built with /Gr (fastcall default). Free functions: first two int-sized args in
  ECX/EDX, callee pops the rest (ret N). Virtuals/members stay thiscall; varargs stay cdecl.
  We write `__fastcall` explicitly; default flags are fine.
- Callbacks stored in structs (timer fns, table DLL fns) are explicitly __cdecl.
- VC6 here does tail calls (`jmp`) for void calls at function end, and converts self tail-recursion
  into loops (PBQueueMusic 0x427ec0).
- Empty functions are ICF-folded: 0x402040 (cdecl varargs debug printf, also used as an empty
  out-of-line dtor) and 0x424ef0 (called with 0,1 or 2 register args). Declare a distinct stub
  prototype per call shape.

## Shared helpers (declared in include/pinball/pbsys.h)
- 0x42e390 `bool PBAssert(bool cond, bool fatal, const char* file, int line, const char* msg)` - always returns false. (pbcore.h calls it TBError(fatal, minimize, ...) - the first arg is really the condition.)
- 0x42e4d0 `void PBError(const char* msg, bool fatal)`; 0x42e4b0 `char* PBFormat(fmt, ...)` (static 512 buffer).
- 0x4330c0 `void* TBMalloc(size_t, int flags)` (bit0 = zero), 0x4330e0 `TBFree`, 0x433110 TBStrCpy, 0x433170 TBStrCat.
- 0x4094c0 `int PBMessageBox(text, btn1, btn2, btn3, font, flags)` (pbint package).
- 0x433440 `TBRandom::Next(range)` on g_random (0x489a18), 0x433500 NextShort.
- Sound: 0x4411d0 Play(id, loop, flags, pan, vol, x), 0x441210 Stop, 0x441250 IsPlaying, 0x441290 Load, 0x4412b0 Unload.
- TBStream vtable: slot0 `int Read(void*, int)`, slot1 `int Write(const void*, int)`. Use inline ReadInt/WriteInt helpers (param copy) to get the shared stack slot seen in pbgame.
- TBFile (0x1c bytes): ctor 0x432630, dtor 0x432680, Open 0x4328c0, Close 0x432cc0, Read 0x432d00, GetSize 0x432e30 (include/supt/supt.h).

## Globals learned
- 0x4893f4 g_curTime (ms game clock), 0x4893f8 game-loop exit code, 0x489408 table loaded,
  0x48940c table DLL callback struct (+0x34 OnFrame, +0x40 OnMusic(int), +0x58 int),
  0x489434 PBGameInfo* (+0x04,+0x08 (<=99),+0x0c,+0x10,+0x14 name[],+0x54,+0x58 bool),
  0x489414 light array (100-byte entries, flags at +0x50), 0x489438 layer mgr (vtable slot 2 Update, 3 Draw, 17 Play(a,id,b,c)),
  0x489424/0x489428 views, 0x47b120 surface (+0x30 w, +0x34 h), 0x489b28 main HWND, 0x48942c display object (virtual dtor).
- 0x47b610/611/612 ambient/sfx/music on, 0x47b614/618/61c volumes, 0x47c058 current ambient.
- 0x47b6c4..0x47b6d8 key codes, 0x47b6dc use joystick, 0x47b6e0 joy buttons [2][6], 0x47bba8..0x47bbbc button states (int).
- 0x47bb58 ball array (0xf0 each; +0x78 active, +0xac x,y,w,h), 0x47bb68 zone count, 0x4769f8 zone ptrs.

## Status
See build/verify/*.json. Near misses (wip) left:
- 0x42e390 PBAssert: only `mov [s_inAssert],1` vs `test bl,bl` scheduling order differs.
- 0x42e590 PBFormatInt64, 0x42e6a0 PBFixDecimalPoint (loop not rotated in original), 0x42ea90 PBCheckCD (loop shape).
- 0x427cb0 PBPlaySound (search loop register use), 0x427fd0 PBInit_SetTableMusic (ecx vs eax).
- 0x42c350 CryptWrite (original keeps an extra stack copy of the buffer pointer), 0x42c480 CryptRead.
- 0x42c8a0 BlendAlpha (register allocation, 0.785).
- 0x42de40 PBLerpByte (0.960; `and ecx,0xff; mov eax,ecx` order). 0x42e6a0 PBFixDecimalPoint is a while-loop with strstr(s, ",000") whose loop is not rotated in the original.

Not attempted: 0x426720 PBInit, 0x426bc0, 0x426cf0, 0x426e90 (BonusCountDown), 0x427830, 0x4278e0,
0x4278f0, 0x427a90, 0x428020 (LoadTable), 0x428680 (FreeTable), all of pbinetscore (0x429c00-0x42c080),
0x42ca50, 0x42cb90, 0x42cf00, 0x42cfc0, 0x42d1c0, 0x42d340, 0x42d400, 0x42d578, 0x42d650,
pbswitchtable 0x42d7d0, 0x42dcc0 (palette fade, SEH), 0x42de90 (palette remap), 0x42df30-0x42e1c0, 0x42e700, 0x42ebd0-0x4310c0 (incl. WON loader 0x430a10).

## Wave 2

New/extended files: src/pinball/pbswitchtable.cpp (new), pbinit.cpp, pbsupt.cpp, pbutil.cpp; forks own
src/pinball/pbinetscore.cpp + include/pinball/pbsys_inet.h and src/pinball/pbwon.cpp + include/pinball/pbsys_won.h
(their results are merged below when they finish).

Matched this wave (pbinit/pbsupt/pbutil/pbswitchtable):
- 0x426720 PBInit, 0x426bc0 PBInit_MountVolume(name, variant, priority) ("<gamedir>\data\<name><n>.tbv", CD fallback),
  0x427830 PBInit_Congratulate, 0x4278e0 PBInit_TurnWarning, 0x4278f0 PBInit_CheckTurnTime, 0x427a90 PBInit_YourTurn,
  0x428680 PBInit_FreeTable.
- 0x42cf00 PBAddScore, 0x42cfc0 PBAddStats, 0x42d060 PBAddBonus, 0x42d090, 0x42d1c0 PBAwardExtraBall,
  0x42d340 pause/resume (shifts timers, lights, ball times), 0x42d400 PBCheatKey, 0x42d650 PBCheckCheat.
- 0x42d7d0 PBSwitchTable (first try), 0x42de90 PBRemapPalette.
Near misses: 0x426cf0 PBInit_EndBall equiv (reg alloc), 0x428020 PBInit_LoadTable 0.995 (one TBRect ctor store order),
0x42ca50 SetCursorImage equiv (two scoped rects share a slot in ours; `test al` vs `test eax` because
PBSupt_HighColor returns int here but bool in the original — see below), 0x42cb90 PBFadeScreen 0.991 (original spills
the int step into the dead float-param slot), 0x42dcc0 PBFadePalette 0.81-0.87 (loop pointer shape).
Not attempted: 0x426e90 BonusCountDown (2307-byte state machine; pseudocode is readable, budget ran out).

Layouts / facts:
- Player record PBPlayer (0xa0, 4 at 0x47bdd0, g_489434 = &players[g_47bdc8]): +0 balls, +4 extraBalls,
  +8 continues, +0x14 table name[0x20], +0x34 player name, +0x54 int (<=0x400), +0x58/+0x59 bool (+0x59 double
  scoring), +0x60 __int64 bonus, +0x68 __int64 score, +0x70..+0x7c stats[4], +0x80 int (table mode), +0x88 __int64
  -score and +0x90 -stats[4] (tamper check, 0x42ce90). pbsupt.cpp's PBGameInfo == this struct.
- Table DLL struct (g_48940c) fields: +0x08 numLights, +0x24 OnStart(mode, x), +0x2c OnPlayerChange(), +0x38 OnUnload(),
  +0x3c OnCheat(code,&sound,&msg,&str), +0x54 ambient, +0x5c/+0x60/+0x64 extra-ball sound/light/music, +0x68 logic revision.
  InitTable(api 0x4673d0, &g_48940c) is the DLL export.
- g_489438 (ScoreBoardContainer, 0x110): vtable slots 13 Message(11 args, callback), 14 Show(8), 17 Play(4),
  19 Show2(8), 23 Clear(int). Added to pbsys.h PBLayerMgr.
- g_489408 PBTable 0x54 bytes: inline ctor memset + revision(+0x28)=1, +0x2c/+0x30 size, Load 0x401000, dtor 0x401540.
- TBPalette 0x804: entries PALETTEENTRY[256] at +0x400; copy ctor 0x439d50 (takes pointer), Match 0x439f60.
- TBBuffer vtable: +4 Update(rect*), +8 Lock, +0xc Unlock, +0x10 ?, +0x14 SetPalette, +0x18 Blit(bitmap,0,0,0),
  +0x38 Blit(src rect, dst, dst rect), +0x44 Update(x,y,w,h,1), +0x48 Flip(1); fields +0xc bits, +0x2c pitch,
  +0x30 w, +0x34 h, +0x38 mode (1 = 8-bit).
- 0x42cb90 PBFadeScreen is fastcall (surf, bool unused-in-edx, float).
- PBSupt_HighColor 0x42ca30: callers test `al`, so the original returns bool, yet the body emits `mov eax,1`
  (suspected compiler-version byte-narrowing difference). Kept as int (matches itself; costs callers `test eax`).

Idioms:
- Signed `jl` on a pointer loop bound means the source loop used an int index (`for (i=0;i<4;i++) a[i]`), not a pointer.
- `delete p` with an out-of-line dtor produces the load-early ordering (FreeTable); explicit `p->Free(); operator delete(p)` doesn't.
- Identical call tails in if/else-if chains are cross-jumped: write the call in each branch (LoadTable's message id).
- Two block-scoped locals of the same type share a slot in SP6 but not in the original in some cases (SetCursorImage).

### Wave 2: WON / map range (0x42ebd0-0x4310c0, fork)
- 0x42ebd0 is the TBAvi scalar deleting dtor (vtable 0x4676e0) and closes the pbutil unit. Not annotated yet:
  it needs `virtual ~TBAvi()` in include/toolbox2/tbavi.h (toolbox2's file). Add `// SYMBOL: ??_GTBAvi@@UAEPAXI@Z` at the end of pbutil.cpp once that's done.
- src/pinball/pbmap.cpp + include/pinball/pbmap.h (0x42ebf0-0x430340): PBMap, the debug overhead map, a 0x10-byte
  object, single instance g_48974c (= g_options elsewhere): +0 TBBuffer*, +4 PBTable*, +8 selected wire, +0xc show normals,
  +0xd enabled (skips normal drawing), +0xe needs full redraw. 6 match, 1 equiv (Redraw 0x42ec10), 4 wip:
  DrawFlippers 0x42f980 0.99, DrawLine 0x42f3d0 0.986, DrawCircle 0x42f1e0 0.83 (fmul order of inlined Cross; same as
  pb3d DrawBall 0x402eb0), DrawWire 0x42ed50 0.715.
- src/pinball/pbwon.cpp (0x430340-0x4310c0): 13 match; Init 0x430a10 now matches; Exchange 0x430550 0.789 wip.
- PBWire +0x28: 12-byte polygons of 6 ushort vertex indices (0xffff-terminated; [5] = normal index).
- Lessons: declare locals in original order (register choice); a `const float` file constant stops constant folding;
  assign struct members individually instead of `p = Vec3(...)` to avoid temporaries.

### Wave 2: pbinetscore (0x429c00-0x42c080, fork)
- src/pinball/pbinetscore.cpp + include/pinball/pbsys_inet.h: 42 match, 4 wip, whole range attempted.
  Wips: 0x42a680 PBInet_NewAccountDialog 0.86 (ebp holds a different variable), 0x42aba0 0.929 (empty `cmp esi,0xd; jne +0`,
  same as pbint 0x413960; suspected compiler version), 0x42b300 PBPlunger_Update 0.98 (block placement),
  0x42b770 InitDescript 0.981 (WNDCLASS store order).
- The range holds more than net code: login/new-account dialogs, tilt/nudge 0x42ac20-0x42af70, ball serve/plunger
  0x42afc0-0x42b710, and the "DescriptWindow" hover popup 0x42b770-0x42bf40 (jump table 0x42bfd0-0x42c080).
  0x429c00.. is the static init of g_gameState (0x47bb68, holds 64 TBRandomMultiplitive at +0x5c); 0x429c80 GetString(id).
- Table DLL (0x48940c): +0 mode (1 = auto serve), +0x14/+0x18 launch/plunger sounds, +0x1c/+0x20 launch min/max floats,
  +0x30 OnTilt. Table (0x489408) +0x1c launch direction. Ball +0 pos float[3], +0x7c int.
- Lessons: an extra `ok = false;` on every loop exit changes register weights. `$E` numbers shift when statics are added
  above existing ones, so relist the obj symbols. If the original sets a member after an inline ctor, assign it after the ctor.
