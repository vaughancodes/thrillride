# Package pbdraw (Pinball.exe 0x415190-0x426420)

## Status (first pass)
82 functions attempted: 71 match, 2 equiv, 9 wip.

| file | range | functions |
|---|---|---|
| src/pinball/pbanim.cpp | 0x415190-0x415bc0 | 22 (19 match, 3 wip) |
| src/pinball/pbdraw.cpp | 0x415bc0-0x417680 | 28 (21 match incl. 5 static-init stubs, 1 equiv, 6 wip) |
| src/pinball/pblight.cpp | 0x417680-0x417e90 | 25 (24 match, 1 equiv) |
| src/pinball/pbobjanim.cpp | 0x417e90-0x4180f0 | 7 (7 match) |

Headers: include/pinball/pbanim.h, pbdraw.h, pbdraw_tb.h (Toolbox classes: TBRect, TBAnim,
TBBuffer, TBImage, TBImageList), pbdraw_light.h.

WIP (address, score, what is wrong):
- 0x415250 PBAnim_Update 0.996: ebx/ebp swapped (orig keeps 0 in ebx, anim in ebp) and `cmp al,bl`
  where we get `test al,al` after the ball-hit callback.
- 0x4155d0 PBAnim_StartEx 0.967: store scheduling of the slot fields (cb/user/margin).
- 0x4159a0 PBSparkle_Start 0.846: our compile caches 0 in ebx, which pushes y out of a register.
- 0x416450 PBDraw_ClipToBall 0.804: orig stores to g_drawRect fields immediately and reloads h;
  probably written with an inline TBRect helper (Union/Clip on `this`), not plain field code.
- 0x416960 PBDraw_Light 0.906: register choice only.
- 0x416a70 / 0x416c10 ball mask loaders 0.86/0.84: orig does not strength-reduce the first counting
  loop (recomputes ystep*y + bits per row, reloads h each row). Loop shape not found yet.
- 0x416dd0 PBDraw_Reflect 0.981: orig `sub eax,edx; test eax,eax; jge` where we emit `sub; jns`.
  Possibly a compiler-SP difference (8447 vs 8804); everything else matches.
- 0x4175b0 PBDraw_4175b0 0.989: orig loads both operands of `prev->x + prev->w` into registers.
- equiv: 0x416610 PBDraw_Message (one load scheduled differently), 0x417790 PBLight_Update (our
  compiler narrows `(x) & 0xf` to byte ops before the char compare; orig keeps 32-bit ops).

Not attempted in this range (addresses from config/functions/Pinball.csv; the csv misses many
functions, see gaps with any disassembly of the range):
- pbdraw: 0x4169a0 (build 8-bit remap table g_remap via 0x439f60), 0x416f60 (16-bit reflection,
  returns a static TBImage copy at 0x4795e8 with pixels at 0x479620), 0x4171c0 (16-bit antialias).
- 0x4180f0-0x418140: static initializer for an object at 0x47a8b0 (ctor 0x439ca0(0,0)); 0x418140:
  initializer of a 0x20000-byte pool (globals 0x47b0e8-0x47b100). Start of a new TU, unknown name.
- 0x418190-0x41bc10: TBBuffer (Toolbox). Static null buffer at 0x47a848 = 0x46e28c (ctor 0x418a30,
  dtor 0x418c40), AllocateImage 0x418cf0, SetCurrent 0x418db0, SetClipRect 0x41a980/0x41aa90/0x41abf0,
  SetFlags 0x41ae50, ClearFlags 0x41aed0, Clear 0x41afc0, Draw(Bitmap) 0x419900 ...
  NOTE: these functions have EH frames, so they were compiled with /GX, unlike the src/toolbox/*
  flags in config/flags.json. If they go into a src/pinball file the default flags are right.
- 0x41bc10-0x41c5xx: TBDDBuffer (DirectDraw).
- 0x41c9d0-0x4223xx: ScoreBoardContainer and its message/mode classes (strings "snackall.tba",
  "VerdanaB*.tbf", "LogoBumps.tba", "LogoPin.tba"). 0x41eb00 = PBScoreBoard::HasOverlay.
- 0x422440-0x424cxx: effects (GlowEffect::SetColorRange 0x422d40, slide effect 0x423980,
  EffectSequence::Factory 0x424450, ScoreTime.tba 0x424b00); many tiny virtuals 0x424ef0-0x425470.
- 0x425bb0-0x426420: save/load game ("Pinball Game.sav", "$USE_DIALOG$", "*.DLL"). Probably a
  different source file (pbsupt.cpp?).

## File boundaries found
- pbanim.cpp ends at 0x415bc0, not 0x415c10: 0x415bc0/0x415bd0/0x415bf0/0x415c00 are the static
  initializer of g_drawRect (0x479600), which pbdraw.cpp uses, so pbdraw.cpp starts at 0x415bc0.
- 0x417680-0x417e90 is a self-contained light table (one struct at 0x479ba0 cleared with a single
  memset). No assert strings, name unknown: put in pblight.cpp. It may still be part of pbdraw.cpp.
- 0x417e90-0x4180f0 table-object animations (pbobjanim.cpp, name unknown, same caveat).
- 0x4180f0 begins static initializers of other TUs (see above).

## Compiler / idioms learned
- **Pinball.exe is compiled as if with /Gr**: every free function is __fastcall (ecx, edx, then
  stack, callee pops). I write `__fastcall` explicitly on every free function. Member functions stay
  thiscall. Function pointers called with caller cleanup (anim callbacks, qsort compare, PBObj_ShowLast)
  are explicit `__cdecl`.
- Assert macro: `TBAssert(cond != 0, 1, __FILE__, __LINE__, msg)` (0x42e390). The line number is an
  immediate, so set it with `#line N` right before the PB_ASSERT (see pbdraw_tb.h).
- Static initializers: use `// SYMBOL:` lines. For one global with a destructor (TBRect has an empty
  user dtor) MSVC emits _$E4 (calls E1, jmp E3), _$E1 (ctor), _$E3 (atexit(E2)), _$E2 (dtor). A
  function-static TBRect's atexit dtor showed up as _$E7.
- TBRect has a user-declared empty destructor: local TBRects create EH frames (state 0/1...), and
  `TBRect r(x,y,w,h)` constructors give the state numbering seen in 0x4161d0.
- Argument evaluation order is controllable with temporaries: `int f = it->frame;` before
  `it->images->GetImage(f)` fixed a load-order diff in PBDraw_Flush; `TBImageList* list = g_x;`
  before a branch fixed PBDraw_BallShadow.
- `g_tbCurBuffer->SetClipRect(0, 0, width, height)` matches only through an inline member
  (`TBBuffer::ResetClip()`); written out it loads width/height in the opposite order.
- Comparisons: orig often has `x <= 174` / `x + w >= 176` style constants; MSVC does not canonicalize
  `<175` to that, so write the constant the binary shows. `z > a[i]` vs `a[i] < z` changes operand order.
- fastcall with float + pointer: `PBTimerAdd(float secs, PBTimerFunc f)` (0x428b20) - the pointer
  goes in ecx and is loaded before the float is pushed.
- permuting statement order mechanically (small script) is a cheap way to fix store scheduling.

## Types (shared; please reuse)
- TBRect {int x,y,w,h;} with TBRect() zeroing, TBRect(x,y,w,h), empty ~TBRect().
- TBAnim (Toolbox, 0x431xxx): vtbl[0] Release(); FindSequence(seq) 0x431760 -> first frame or -1;
  NumFrames(seq) 0x4317b0; bool GetFrameRect(frame, TBRect*) 0x431830; DrawFrame(frame,x,y,a)
  0x431680; 0x431a30(int) unknown (called with 0x1e61 before Release; named PlaySound, provisional).
- TBImageList (0x4336xx): load with TBLoadImages(name, a) 0x433630 (fastcall); GetImage(i) 0x433790;
  Free(int) 0x4338b0; count at +0x1c; vtbl[0] Release. TBImage {short w,h,xstep,ystep; char* bits; ...}
  (0x14 bytes).
- TBBuffer (vtbl 0x466a60): +0x08 next (list), +0x0c pixels, +0x18 surface, +0x1c clip TBRect,
  +0x2c pitch, +0x30 width, +0x34 height, +0x38 bytes/pixel, +0x48 flags. Virtuals used: +0x04
  Invalidate(TBRect*), +0x08 Lock(int), +0x0c Unlock(int), +0x18 DrawBitmap(img,x,y,flags),
  +0x38 Copy(dst,src buf,srcRect), +0x40 AddDirtyRect(TBRect*,int), +0x44 AddDirty(x,y,w,h,int),
  +0x48 Present(int). Globals: current buffer 0x47b120 (cached w/h/?/flags at 0x47b130..0x47b13c),
  z value 0x47b12c (short), null buffer 0x46e28c.
- PBBall (0xf0 bytes, 16 at *0x47bb58): +0x78 active, +0x7c type, +0xac rect, +0xbc prevRect.
  Current ball pointer 0x47c3a0.
- PBView (*0x489408): +0 numObjects, +0x0c PBObject* (100-byte objects; +0x54 anim id, +0x58 base
  frame, +0x5c frame count), +0x2c width, +0x30 height, +0x34 playfield rect.
- Draw list: PBDrawItem (0x2c bytes, 500) at *0x478638, count 0x479b68; layers at 0x478640/0x478648.
- PBAnimSlot (0x48 bytes, 128) at *0x478530; see pbanim.h. Callback
  `bool __cdecl cb(int event, PBAnimSlot*, void*)`: 0 finished, 1 frame, 2 idle, 3 ball hit.
- Globals named provisionally by address (g_anim47bb74 etc.) are owned by other files; see pbdraw.h.
- Other packages' functions I declared: TBAlloc 0x4330c0(size, zero), TBFree 0x4330e0,
  TBAssert 0x42e390, TBFatal 0x42e4d0(msg, bool), TBError 0x402040 (cdecl printf-style),
  TBMapColor 0x42e1d0, TBLoadAnim 0x431100, TBSetLoadFlag 0x433970, PBGetString 0x429c80,
  PBDrawText 0x4099d0 (7 args), PBTimerAdd 0x428b20, PBFreeHandle 0x428c90, PBDraw_404770 0x404770.

## Wave 2 (pbdrawA: 0x415190-0x41e000)

### Translation units found in 0x4180f0-0x41e000
| file | range | notes |
|---|---|---|
| src/pinball/pbpalglobal.cpp | 0x4180f0-0x418140 | only `TBPalette g_defaultPal(0,0)` (0x47a8b0). _$E2 (0x418120) wip: it sets a function-static guard bit 0x47a840, i.e. TBPalette's inline dtor contains an optimised-away local static; not reproduced. |
| src/pinball/pbpool.cpp | 0x418140-0x418190 | global 128 KB span pool PBPool at 0x47b0e8 (base 0x47b100, freed by pbtimer). match. |
| src/pinball/pbarle.cpp | 0x418190-0x418a30 | D:\PB\GAME\Source\PBArle.cpp (assert string). Static null TBBuffer `g_tbNullBufferObj(1,1,1,1)` (0x47a848) and `g_tbNullBuffer` (0x46e28c, .data pointer to it), RLE sprite blitters, full-screen shade masks. Three blitters are inline __asm (ebp frame + cld, params spilled) and match exactly. |
| src/pinball/tbbuffer.cpp | 0x418a30-0x4191e0, 0x41a980-0x41b280 | TBBuffer core (ctor/dtor, Copy, Invalidate, GetBitmap, clip, colour, flags, dirty list). |
| src/pinball/tbbuffer_draw.cpp | 0x4191e0-0x41a980 (+ later helpers) | TBBuffer drawing methods (sub-agent); same original TU as tbbuffer.cpp, kept as a separate file. |
| src/pinball/tbddbuffer.cpp | 0x41bc10-0x41c4a0 | TBDDBuffer (DirectDraw; uses the real VC98 DDRAW.H). Header include/pinball/tbddbuffer.h, size 0x70. |
| (scoreboard sub-agent) | 0x41c4a0-0x41e000 | AnimationBoard (vtable 0x466b20) from 0x41c4a0, ScoreBoardContainer from 0x41c9d0; see the scoreboard header. |

### Status (my files; sub-agent files reported separately in their sections below)
- pbdraw.cpp: +0x4169a0 PBDraw_BuildRemap (match), +0x416f60 PBDraw_Reflect16 (wip 0.81). 0x4171c0 not attempted.
- pbpalglobal 3 match/1 wip, pbpool 2 match, pbarle 12 match/4 wip, tbbuffer.cpp 21 match/2 equiv/3 wip.
- wip: 0x4181e0 PBArle_Draw 0.956 (orig keeps &clip in ebp, x/y on the stack; ours caches y), 0x418440
  PBArle_DrawShade 0.79 (orig knows the run count is non-zero: `dec al; store; movzx; inc` count;
  ours re-tests), 0x418550 PBArle_Shade 0.80 (orig keeps a dead `|0x200` bit through 32-bit ops,
  ours folds `& 0xfff8`: suspected compiler version), 0x418740 PBArle_ShadeMask 0.77 (register
  allocation), 0x418b30 TBBuffer(TBBuffer*,int) 0.977 (store scheduling), 0x41acc0 SetColor 0.865,
  0x41b1e0 RemoveDirty 0.90 (orig pushes a 0 via `xor eax,eax; push eax`).

### TBBuffer (include/pinball/tbbuffer.h — the shared definition; pbdraw_tb.h includes it)
- Size 0x60, vtable 0x466a60, 20 slots (see header; slots 2,3,4,9 fold to `ret 4` 0x419de0, 8/10 to
  0x419e10, 11 to 0x41ca80 `ret 8`). Fields: +04 valid, +08 next (circular list headed by
  g_tbCurBuffer), +0c pixels, +10 TBPalette*, +14 linked buffer, +18 TBDirtyList* (lazy, 0x1c bytes,
  f08 = 9), +1c clip TBRect, +2c pitch, +30 w, +34 h, +38 bytes/pixel, +3c/+40 origin, +44 colour,
  +48 flags, +58 (0x22b), +5c current TBFont*.
- **Copy(srcRect, dst, dstRect) copies FROM this TO dst** (wave-1 names had it reversed).
  AddDirty/AddDirtyRect/RemoveDirty/Present take `bool` (byte compares); PBDraw_Dirty's `a` is bool now.
- SetFlags tests the *existing* flags for 0xffff0000, ClearFlags tests the argument.
- TBImage is 0x14 bytes (+0c remap, +10 flags); fixed in pbdraw_tb.h.
- TBBitmap (0x10, static at 0x47b108) is what GetBitmap returns and DrawBitmap/DrawScaled consume.
- TBPalette::FindNearest 0x439f60 (rgb bytes, first, count); g_tbPalRGB 0x47acb0.

### Idioms
- TBRect has a dtor, so a by-value copy made only to report errors must use a POD struct
  (`TBRectPod o = *(TBRectPod*)r;`) or an EH frame appears; this matched SetClipEdges/SetClipRect.
- `FillRect(&TBRect(0, 0, w, h))` (address of a temporary) gives the orig EH states in Clear.
- Strength-reduced index loops over global arrays compile to signed pointer compares (`jl`); a
  pointer loop gives `jb`. Write the index loop.
- Copying a 4-byte struct to a local then reading its bytes (`PBPalEntry c = *e; c.r`) gives the
  orig's spill-and-reload of byte fields (BuildRemap).
- Inline __asm functions reproduce byte-exactly, including labels placed after `xor eax,eax`.

### Header layout after wave 2 (coordinator request: tbbuffer.h usable by Toolbox code)
- include/pinball/tbbuffer.h: TBBuffer only. TBPalette/TBDirtyList/TBPoint/TBBitmap are forward
  declarations. It needs a complete TBRect: if you already have one (e.g. toolbox/tbbutton.h),
  `#define TBRECT_DEFINED` before including it; otherwise it pulls in pinball/tbrect.h.
- include/pinball/tbrect.h: pinball TBRect (defines TBRECT_DEFINED).
- include/pinball/tbbuffer_types.h: pinball-side TBPalette (opaque 0x804), TBDirtyList, TBPoint,
  TBBitmap. These conflict with toolbox headers; Toolbox code should not include this file.
- include/pinball/pbdraw_tb.h includes all three (pinball code includes this).

### Sub-agent results
- tbbuffer_draw.cpp (0x4191e0-0x41a980 and 0x41b280-0x41bc10): 14 match, 1 equiv, 6 wip. wip:
  DrawBitmap 0x4191e0 0.65, DrawRotated 0x419620 0.55, DrawEllipse 0x41a650 0.98, TBClipLine
  0x41b280 0.95, TBClipSpans 0x41b4b0 0.87, TBBlit16ZT 0x41b7c0 0.80. Not attempted: 0x419900
  DrawScaled (signature fixed by Copy, which matches) and 0x419e30 (scaled+rotated).
  Not real function starts: 0x4192f0, 0x41a830, 0x41b470, 0x41b480, 0x41b520, 0x41b880, 0x41b940.
  Blitter tables 0x473ed8.. are indexed by flags (1->1, 0x100->2, 0x80->4 z, 4->8 blend, 0x200->0x10).
- tbddbuffer.cpp (0x41bc10-0x41c4a0): 12 match, 1 wip (0x41c160 TBDDRealizePalette 0.992,
  two swapped setup instrs before rep movsd: suspected compiler). 0x41bff0 is a shared tail, not
  a function. TBDDBuffer size 0x70: +60 surface, +64 primary, +68 lockCount, +6c source buffer.
- pbscore.cpp (0x41c4a0-0x41e020; AnimationBoard, SnackAnimation, ScoreBoard, ScoreBoardContainer,
  header include/pinball/pbscore.h): 51 match, 2 equiv, 4 wip. Continues into pbdrawB's
  pbscoreb.cpp. **To reconcile:** pbdrawB.h duplicates the ScoreBoard*/List classes (names and
  offsets agree; pbscore.h is fuller) — pbdrawB.h should include pbscore.h. The object at
  0x489438 is a ScoreBoardContainer (pbdraw.h still calls it PBScoreBoard; pbsys.h's PBLayerMgr).
  GetAnimationFlags 0x41e710 is a thiscall member, not static.

## Wave 13 (draw)
Matched 0x420d30 ModeMessage::ModeMessage. SetClipRect(TBRect*) 0x41aa90 wip -> equiv (`r->x + r->w > width`;
left: `mov ebp,[w]; add ebp,ecx` operand order, every sum spelling and the `r->w += r->x` spellings
canonicalise the same). TBClipSpans 0.954 -> 0.977 (left: first/top in esi/eax swapped; declaration orders,
`clip->y` re-reads, compare spellings tried). DrawCircle 0.904 -> 0.910 (`float sx = s.x;`; left: orig keeps
s0.x in ebp and the three ftol results in edi/ebx/eax before the rect stores; array/struct/aggregate-init/
inline-helper/locals-first spellings all store right after each ftol). Tried without gain:
- TBBlit16ZT g shift (sar vs shr): every unsigned spelling of `c >> 5` moves c/d/a to other registers
  (`unsigned short c` everywhere, `(unsigned)c`, `(unsigned short)c`, `& 0x3e0`, `/ 32`, z-test spellings).
- FillRect `(x + y) & 1` lea operand order: all sum/dst spellings canonicalise; permuter 60 s nothing.
- DrawBitmap switch case 2 -> case 3 tail merge: goto into case 3's `row =` (duplicated, 0.947), row-first
  statement orders (no change).
- SlideEffect::Step j in edi (orig: `mov ecx,edi` copy before `test bl`): if/else, `j = mid` first,
  shared j tail after both arms (0.974), count/2 re-reads, ternary inline in the shifts.
- GlowEffect::Update constant 4 CSE'd into ebp: nested ifs, `!(state == 4)`, unsigned compare; dt slot
  (0xc vs 0x14): function-scope/block-scope dt, renames.
- AddMessage: the two Append copies have swapped eax/edx; `if (!inserted) Append` forms, reversed
  0x400 test, `if (inserted) return` after the chain. ~EffectSequence: ListIter ctor `m_next` load goes
  to edx (orig ecx); base-type local, GetIterator() (0.941). PBArle_Draw caches y instead of x in eax:
  all g_rleDst spellings and statement orders. Permuter (60 s each) found nothing on 0x41d6c0, 0x41b7c0,
  0x41aa90, 0x41b4b0, 0x420d30 (before the match), 0x4181e0, 0x41a240.

## Wave 14 (draw)
Changes: TBBlit16ZT wip -> equiv, PBMap::DrawCircle 0.864 -> 0.911 (see BRIEF wave 14). Tried without gain:
- FillRect parity `lea [ebx+edi]`: declaring `int w, x, y, h;` up front, `(y + x)`, an inline parity helper with
  either argument order, a `par` local at 3 positions (lower), `y + h` in the outline branch. Every spelling canonicalises.
- TBBlit16ZT: what is left is c/d copied into esi/ecx the other way round in r. Tried: term order in r/g, casts on the test, permuter 60 s.
- SlideEffect::Step: `j = mid; j -= ...` forms, `mid - d - even`, `(even ? mid-1 : mid) - d`, a k local for
  mid + d, `1 << next`. Permuter 60 s found nothing. Copy propagation always removes the `mov ecx,edi` copy.
- SetClipRect(TBRect*): inline TBRight helpers (TBRect* and POD&), an x local, `r->w = r->x + r->w` spellings (all canonicalise).
- AddMessage: `goto end`, `if (!inserted) Append` at the end, plain `delete it`. ~EffectSequence: do/while, for,
  `delete e` unconditional, e at function scope, GetIterator() (0.863). The ListIter ctor temp in edx vs ecx is still open.
- DrawBitmap: all 12 statement orders of switch cases 2 and 3, row/col as a 2-int struct, 5 row-sum spellings.
  The original never hoists the h load (`[esp+0x3c]`, the dead bmp param slot) in cases 2 and 3, and that is what lets case 2 tail-merge.
- TBClipSpans: all 840 orders of the 8 setup statements (no gain), pool->f00 re-reads (lower).
- PBArle_Draw: an inline PixelAt(buf,x,y) helper in 4 orders and 4 g_rleDst sum orders (all canonical). The original keeps x and not y.
- GlowEffect::Update: dt sharing a variable with the loop's `a` (slots unchanged).
- DrawCircle: x/y/radius ftol results in locals, a POD inline ctor, TBRect temp. The original still holds them in edi/ebx
  until after the third ftol; ours stores each one right away.

## Wave 16 (draw)
Matched TBClipSpans 0x41b4b0 (no temp for `top - first`, zero inits first; see BRIEF wave 16). AddMessage 0x41d6c0
equiv 0.972 -> 0.996 (one shared Append tail; the original has a second copy of the tail for the plain case, laid out last and using eax;
an explicit else arm brings the copy back but swaps eax/edx; `goto last` / label forms, a duplicated `if (!inserted)`, and Appends
inside the 0x100 arm (0.895) all tried). Tried without gain:
- GlowEffect::Update (4 CSE'd into ebp; the orig keeps `cmp [esi+8],4` and an imm store): an inline `state != 4` helper, an inline
  `state = 4` setter, nested ifs, `(unsigned)glowEnd`, a `now` local, `nextTime <= now`; dt/t slot sharing: `double t` declared first,
  t in its own block, `t = dt; t /= period`. None move.
- ~EffectSequence: `delete it` with no test, for(;;)+break, if-declaration of e, `== true`. The ListIter ctor (pbscore.h, shared) is
  the lever; header not owned this wave.
- FillRect `lea [ebx+edi]` (y + x): `(void)y`/`(void)x` refs, casts, `(y - -x)`, drew decl position (3), y-clip before x-clip (0.903),
  no `p` temp (0.970), a `par` local. SetClipRect(TBRect*): `r->x = changed`, `-r->x + width`, `r->w = r->x + r->w`.
- PBArle_Draw (orig CSEs x into eax, ours y): `(void)x` refs, a `bx`/`px` local, avail order, g_rlePitch first (0.909).
- SlideEffect::Step: j as d reuse, `j = mid; j -= even ? d+1 : d` (0.953), `j = mid - d; if (even) j--` (0.954), `mid - 1 - d`.
Leads: the "no temp for a reused difference" lever may also apply to Step (`int d = next - mid` is the d whose web feeds j) and to
FillRect's clip block (`w += x - e.left`); an order sweep of zero-inits after each register fix is cheap (56 compiles, ~2 min).

## Wave 18 (draw)
Matched GlowEffect::Update 0x422b00 (`from[i] + range[i] * t` operand order, no locals) and TBBlit16ZT 0x41b7c0
(`unsigned short r, g, b, d;` at function scope). See BRIEF wave 18. Rejected: DrawBitmap permuter best (moves
`clipR = ...` below the `w -= clipR` that reads it). Tried without gain:
- SlideEffect::Step: function-scope mid/even/d/j in all 15 combinations, a static inline FXSetBit(this, b), no-d
  `next - mid` spellings, `count / 2` re-reads, `(mid - 1) - d`, `mid - d - (even ? 1 : 0)`; --regs 120 s (2939 variants).
- AddMessage: explicit else-arm Append (0.972; copies in the right places, eax/edx still swapped), else-if 0x80 chain,
  `!(flags & 0x400)` arm first, goto append, `it`/`inserted` scope moves; --regs 120 s seeded from the else-arm form.
- SetClipRect(TBRect*): `r->w + r->x`, `width < ...`, an x local, field-by-field o copy (0.764); --regs 120 s.
- PBArle_Draw: all 24 g_rleDst product/sum spellings, avail spellings, clip at top (0.817).

## Wave 19 (draw)
No src change. ~EffectSequence 0x424260 matches with the ListIter ctor node-temp change in pbscore.h
(scratchpad/draw19/listiter_ctor.patch; header not owned; GetIterator x2 still match). Tried without gain:
- AddMessage: `else goto plain` two-copy form (0.972, copies laid out in the wrong order, regs still swapped); --regs 60 s.
- ~EffectSequence without the header: `LinkedList* l = &list` local (0.863), `it;` split decl, `&this->list`, GetIterator (0.821).
