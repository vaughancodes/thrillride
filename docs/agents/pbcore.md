# pbcore package notes (pb3d / pbflip / pbgrid / pbphys)

Files: src/pinball/{pb3d,pbflip,pbgrid,pbphys}.cpp, include/pinball/pbcore.h (all shared types live there).
Default flags (/O2 /GX) work for every function attempted; no flag changes were needed.

## Status (61 attempted: 54 match, 2 equiv, 5 wip)
- wip/equiv to revisit:
  - 0x00401540 PBTable::Free (equiv): only `[ebx+eax]` vs `[eax+ebx]` operand order in the wire loop.
  - 0x00401ed0 PBCamera::WorldToScreen (equiv): original frame is 0x18 (two separate 12-byte return
    temps); ours shares one temp (0xc). Logic is right.
  - 0x00404570 PBFlipper::Frame (0.97): the clamp `min(i, n)` register choice differs.
  - 0x00404ba0 InitFlippers (0.975): the original does `test eax` (alloc result) *before* pushing the
    TBAssert args; ours tests later. Probably an assert macro or inline-wrapper shape.
  - 0x00404e80 PBSegment::DistSq (0.83): the original keeps `ex*t` in a stack slot (4 locals instead of 3).
    Maybe written with a 2D/3D vector helper type.
  - 0x004083c0 PollKeyboard (0.81): the original pushes edi only around the inline memset (shrink-wrapped).
    The tail self-call `PollKeyboard()` gives the original's `jmp` back to the start.
  - 0x00408480 PollJoysticks (0.91): the original has an extra down-counter local; the x/y order differs.
- Not attempted yet:
  - pb3d: 401000 (table loader, 1341 bytes), 4015c0, 401830, 401a10, 401bf0, 401f80 (looks up
    `Collide_*` with GetProcAddress), 402a70 (ball physics step), 402eb0 (DrawBall), 403320, 403610,
    403820, 4039c0, 403bb0, 404120, 4042c0, 4045f0 (draw flippers, has an SEH frame).
  - pbflip: 404830 (NewFlipper, 880 bytes), 404fb0 (3959 bytes), 405f60, 406000, 4060f0, 406240,
    406350, 406410, 406510.
  - pbgrid: 4068e0 (PBGrid::Load), 406a30, 406b10, 406c80, 406ff0, 4070b0, 407170, 4071b0, 4074f0,
    407640, 4076c0, 407740 (PBBall::GridCheck), 407b10.
  - pbphys: 407e60 (not in Ghidra's list: __fastcall(ball, wireIdx, float, float), puts the ball on a
    wire), 407fb0, 407fc0 (wire follow), 408600 (not in the list, 1632 bytes, a dialog callback),
    408c60 (dialog proc).
- 0x00406750 (a jmp thunk) and 0x00406760 are the compiler-generated dynamic initialiser for
  `float g_gridCellSize = kGridCellSize;`. They are in pbgrid.cpp's source but can't be annotated (no
  user symbol).

## Functions Ghidra missed (they are real code; the gaps were found by scanning the padding)
0x402500 SaveBall, 0x402640 PBBall::SetPosition, 0x402710 PBBall::SetVelocity, 0x402730
PBBall::Remove, 0x402840 HasSavedBalls, 0x402e10 CompareBallY (qsort cb), 0x406750/0x406760 (above),
0x407e60, 0x408600. SetPosition/SetVelocity are the `TblBallApi` PMF targets (include/tblapi.h).

## Idioms that made things match
- Vec3 operators must be **free functions taking Vec3 by value** (`operator-(Vec3 a, Vec3 b)`,
  `operator+`, `operator*(Vec3, float)`, `Length(Vec3)`). VC6 copies the right-hand argument to the
  stack first, which shows up as stack copies of the operands. The `Dot` used in CollideBalls is a member
  taking its argument by value (`d.Dot(a - b)`).
- Assigning a call's Vec3 result to an **already-declared** local (`Vec3 c; c = f();`) gives the original's
  "copy out of the return temp" sequence. `Vec3 c = f();` is constructed in place instead (RVO). In
  CollideBalls a separate `Vec3 dv; dv = SetLength(...)` was needed for the stack layout.
- Functions returning Vec3 build a named local (`Vec3 r; r.x=..; return r;`), then copy it to the
  hidden return pointer. A by-value parameter can be modified and returned (`v.x = 0; ... return v;`).
- `ret 0x14` with a hidden return pointer and no `this` means `Vec3 __stdcall f(Vec3, float)`
  (0x402330 SetLength, 0x406470 ScaleTo).
- `this == NULL` means "apply to all balls" (PBBall::SetTimer70/74) or "use g_curBall" (LimitSpeed).
- A float divided by an `extern const float` (defined in another TU) stays `fdiv dword [mem]`. A literal
  turns into `fmul` by the reciprocal. Use this when the original has fdiv by a .rdata constant (CellAt).
- `(c & 0x80) != 0` on a **char** array gives `mov al; shr eax,7; and eax,1` (KeyDown).
- `delete p` on a class with an inline dtor gives a null check, then dtor, then `operator delete`
  (PBGrid has `~PBGrid() { Free(); }`).
- Tail self-recursion compiles to `jmp` back to the start of the function.

## Toolbox / CRT calls used (declared in pbcore.h)
- 0x0042e390 `void __fastcall TBAssert(bool ok, bool fatal, const char* file, int line, const char* msg)`.
  The first arg is the **condition** (e.g. `p != 0`); `false` means always fire.
- 0x004330c0 `void* __fastcall TBAlloc(unsigned size, int zero)`: the second arg must be int, not bool
  (`xor edx,edx`).
- 0x004330e0 `void __fastcall TBFree(void*)` (accepts NULL).
- 0x00427cb0 `void __fastcall PlaySound(int id, int, int vol, bool, bool, int)`.
- 0x00431680 `TBSprite::SetFrame(int frame, int, int, int)` (thiscall).

## Layouts (see pbcore.h for the full field list)
- PBBall 0xf0, `g_balls` (0x47bb58) points at 16 of them. Fields: +0 vel, +0xc pos, +0x60 state
  (2 = on wire), +0x64 hit flag, +0x70 / +0x74 timers (`frameTime + secs*1000`; non-zero means
  frozen / no ball-ball collisions), +0x78 active, +0x7c user int, +0x80 flipper/lamp mask bit,
  +0x88 grid cell, +0xd4..0xec wire-follow state. `g_curBall` is at 0x47c3a0.
- PBTable (`g_table`, 0x489408): +0 numWires, +8 verts (Vec3*), +0xc wires (PBWire, 100 bytes, +0x44
  numPoints, +0x48 firstPoint, +0x60 end callback), +0x10 ball start, +0x4c PBGrid*, +0x50
  PBCamera*.
- PBTableHooks (`g_tableHooks`, 0x48940c, from the table DLL): +0x28 OnNewBall(PBBall*), +0x58 max
  saved balls.
- PBCamera 0x74: pos, fwd, right, up, focal(+0x30), +0x38 screen centre; Load reads it from TBStream
  (vtbl slot 0 = Read(buf, n)).
- PBFlipper 0x16c, `g_flippers` (0x4769f8, array of pointers), `g_numFlippers` (0x47bb68). The local
  shapes (PBCircle 0x14, PBSegment 0x1c) are at +0x18..0x77 and their rotated copies at +0x78..0xd7.
  Pivot is at +0xd8. Sin/cos tables of 256 entries are at 0x4765f0 / 0x476070.
- PBGrid 0x40: origin, +0x18 cells (PBGridCell 0x2c: +4 data, +0x10 min, +0x1c max), +0x20 cols,
  +0x28 numCells. Cell size 1140.0 is at 0x4664cc.
- Input (0x4082c0-0x4085f5): DirectInput keyboard (g_keys 0x476b04), winmm joysticks
  (PBJoystick 0x3c, g_joy 0x476a10). This range may really be its own source file (pbinput.cpp?);
  it has no assert anchor.

## For other packages
- `PBBall` is also forward-declared in include/tblapi.h; its full definition is in
  include/pinball/pbcore.h.
- The globals listed above are defined in my .cpp files only so they compile. Addresses are in the
  comments.

## Wave 2

### Done in pb3d.cpp (coordinator-run)
- New matches: 0x401000 PBTable::Load (table loader), 0x4015c0 LoadZBuffer, 0x401f80 FindCollideProc,
  0x403610 PlaneContact, 0x4039c0 RecordHit.
- New wips: 0x401830/0x401a10/0x401bf0 PBCamera::SetPos/SetTarget/Zoom (0.90: the original copies
  m_44 into the dead param slot before the first FPU load of the cross product; operand order of
  the fmuls in Cross can't be forced from source; probably a different inline helper shape),
  0x402a70 MoveBalls (0.989: hi/lo store order of the unsigned->float temp, one fadd operand order),
  0x402eb0 DrawBall (0.64, structure right, register/scheduling drift), 0x403320 PBCollision::Resolve
  (0.66: original frame is 0x18 bigger — the three ScaleTo(m_normal,1) temps of the PB_DOT macro are
  not merged there), 0x403820 PointInPolygon (0.94, Cross operand loads).
- Not attempted: 0x403bb0 (1388 bytes), 0x404120, 0x4042c0, 0x4045f0 (flipper drawing, SEH frame).
- PBAssert: 0x42e390 is now declared in pbcore.h as `bool __fastcall PBAssert(cond, fatal, file,
  line, msg)` (same declaration as pbsys.h; pbcore.h can't include pbsys.h because both define a
  TBStream). All callers renamed; matches kept.
- Moved PBBall::LimitSpeed (0x403270) to its address-order slot; file is in address order now.

### Layout facts (pbcore.h)
- PBTable: +0x1c Vec3, +0x28, +0x2c width, +0x30 height, +0x34 rect[4], +0x44 PBFlipperDef*
  (0x10 each: Vec3 pos + char side), +0x48 count. Table file: version 1009 ("rb"), 7 ints, camera,
  wires, verts, per-wire data, flipper defs, ball start, +0x1c vec, then PBGrid::Load.
- PBWire (100 bytes) == pbdraw's PBObject (g_489414 = m_wires): +0 name[32], +0x24 numPts, +0x28 pts,
  +0x2c screen pos, +0x38 m_bounce, +0x3c m_kick, +0x40 m_kickMin (floats), +0x50 flags
  (|0x1000000), +0x58/+0x5c TBAnim FindSequence/NumFrames(i), +0x60 Collide_<Name> proc from the DLL.
- PBCollision (0x58): +0 point, +0xc centre, +0x18 normal, +0x24 vert, +0x30 offset (=ball m_18),
  +0x3c obj, +0x40 kick, +0x44 kickMin, +0x48 bounce, +0x4c time, +0x50 type, +0x54 ball.
- PBBall: +0x18 m_18 (normal * -380/len), +0x5c m_distSq, +0x8c floor height, +0x90 m_kicked,
  +0xac..+0xb8 ball sprite rect, +0xbc..+0xc8 shadow rect. g_ballSprite (0x47bb5c) = current ball
  mask; 0x47bb60 is g_numCollisions. PBTableHooks +0x4c OnBallStuck(PBBall*).
- 0x407b10 is `Vec3 PBBall::FloorPoint()` (pbgrid.cpp).

### Idioms
- Mixed virtual/direct TBFile::Read calls: direct on the local object (`f.Read`), virtual through an
  inline `ReadInt(TBFile* f)` helper.
- MoveBalls: one `Vec3 v` reused for three unrelated values gives the original's single stack slot.
- `if (r < 26) { if (r < 14) r = 14; } else r = 26;` for the original's jge/jge clamp.
- Vec3 `a + b` vs `b + a` matters (the right operand is copied first): try both.
- Loading a char field into a local before a call (`char side = d->side;`) fixed arg-load order.
- pb3d extra wip: 0x404120 PointInPolygon2 (0.82, original frame 0x18 bigger).

### pbflip.cpp (helper)
- New matches: 0x404e80 PBSegment::DistSq (was wip), 0x405f60 FlipperDistSq, 0x406000
  FlipperTouchesBall, 0x4060f0 FlipperClosestBall, 0x406410 PBCircle::Nearest.
- Wips: 0x404830 NewFlipper 0.88, 0x404fb0 UpdateFlippers 0.74, 0x406240 PBFlipper::Nearest 0.96
  (registers only), 0x406350 PBSegment::Nearest 0.82, 0x406510 SegmentsCross 0.78, 0x404ba0 0.969.
- 0x404fb0 was compiled with optimisation off (`push ebp; mov ebp,esp`, every local in memory):
  `#pragma optimize("", off/on)` around it reproduces the style; locals are then laid out by a hash of
  their names, not by declaration order, and there's one extra Vec3 copy per operation left.
- PBFlipper: +0x118 `Timing m_timing` (21 ints copied from 0x466440), m_fc/m_left/m_116 are unsigned
  char. NewFlipper constants: pivot r 270, tip r 140 at ±1893, angles ±23/∓18, 6 frames,
  m_baseFrame = slot*7 (left odd / right even slots). g_flipBallDist[6][16] 0x476470,
  g_prevFlipKeyL/R 0x4769f0/4. PBTableHooks +0x44 OnFlipperKey(int side). PBBall +0x84 m_index.
- No functions missed by Ghidra in 0x404830-0x406750.

### pbgrid.cpp / pbphys.cpp (helper)
- New matches: 0x4068e0 PBGrid::Load, 0x406b10 BallPlaneHit, 0x406ff0 PhysicsSteps, 0x4070b0
  UpdateBallTimers, 0x407170 GridAllBalls, 0x4074f0 EdgeTest, 0x407fb0 PBWirePt::Drop, 0x408c60
  SecretDlgProc. Equiv: 0x407b10 PBBall::FloorPoint (one fmul operand order).
- Wips: 0x406a30 RayPlane 0.97, 0x406c80 ClosestPoints 0.70, 0x4071b0 GridCheckBall 0.915 (block
  placement), 0x407640 NextCollision 0.98, 0x4076c0 ResolveCollision 0.97, 0x407740
  PBBall::GridCheck 0.90, 0x407e60 PutOnWire 0.95.
- Not attempted: 0x407fc0 (wire follow), 0x408600 (dialog callback, 1632 bytes); pb3d 0x403bb0
  EdgeHit(Vec3 a, Vec3 b) (by value, callee cleans), 0x4042c0 PBWire::Contains, 0x4045f0.
- pbinput.cpp NOT split: data order (g_joyPoll right after "Too many collisions!", then the 0x408600
  dialog's data) doesn't prove a separate file. If split later, move 0x4082c0-0x408d40 as one block.
- Grid cell data = {short obj; short poly;}; polygon = 6 ushorts (vertex indices, 0xffff end, [5] =
  normal index). Object types 3/4 = triggers (toggle the ball bit in m_flags, call m_onEnd); 7 skipped.
- Idioms: re-index `((PBGridEntry*)cell->m_data)[i]` each time (0.29 -> 0.92); a switch on the type
  gives the cmp 3/jl, cmp 4/jle, cmp 7 chain; `n > 0` on unsigned gives `jbe`; write dot products
  field-by-field on `g_curBall->` members when the original reads memory operands.

## Wave 6 (game_core)
- Matched: 0x403bb0 EdgeHit, 0x406a30 RayPlane (and 0x4258b0 PBApi_ShowPaused in pbtblapi).
- Up: NewFlipper 0.996 (now `NewFlipper(char, Vec3 pos)`, as pb3d.cpp already declared it),
  Resolve 0.898, camera SetPos/SetTarget/Zoom 0.956/0.956/0.950 (inline `SetAxes` helper),
  NextCollision equiv (registers only), BonusCountDown 0.469 (pbinit; case 4 progress-first).
- pbcore.h additions: `Vec3::CrossM`, `Scaled(v, k)`, `PBCircle::Set` (all inline, additive).
- Still open: BonusCountDown's shared `return 1` lives in case 3's progress tail in the original
  (case 1/4 progress tails jump into it); ours keeps it in case 4. ClosestPoints: the original
  keeps separate stack copies of d1/d2 for Length and for the scale (frame 0x48). PutOnWire:
  one fst/fstp of d.z. PBSaveGame: magic stored before the vtable load. PBAssert: s_inAssert
  store before `test bl`. CryptRead: checksum-fail block not merged with the first read fail.

## Wave 7 (game_core)
- Matched: 0x404fb0 UpdateFlippers (/Od), 0x406240 FlipperNearest, 0x406350 SegmentNearest.
- pbcore.h (non-additive, all includers re-verified): Vec3 is a POD (ctors removed, MakeVec3
  added); operators build a named local; CrossM computes into float locals; the three Nearest
  members are now `__fastcall` free functions (FlipperNearest/SegmentNearest/CircleNearest).
- Up: camera SetPos/SetTarget/Zoom 0.966/0.966/0.960, PointInPolygon 0.993, PointInPolygon2
  0.856, DrawBall 0.679, ClosestPoints 0.809 (file-local AddPts for its two additions),
  FollowWire 0.874 (component `+=`), PollJoysticks 0.990 (int loop index), DrawCircle 0.849.
- UpdateFlippers' local names were chosen to land in the original /Od frame slots (see BRIEF);
  they are not the original names.
- Still open: SegmentsCross 0.78 (original computes and dead-stores the z of each difference
  into one shared slot; tried assign/init mixes, a by-value Side helper (worse)). PollKeyboard
  0.805 (original's tail recursion jumps to the entry and saves edi only around the memset; permuter 90s
  no gain). BonusCountDown 0.469 (as Wave 6; breaks + single return 1 is much worse, 0.14).
  PointInPolygon 0.993: one load scheduled before an fld (permuter 90s no gain).

## Wave 8 (game_core)
- Matched: 0x425df0 PBSaveGame (function-scope `magic`), 0x42ea90 PBCheckCD (`while (1)` with top test).
- Up: BonusCountDown 0x426e90 0.469 -> 0.969 (case shapes, see BRIEF wave 8), PBRaft_Event 0.856 -> 0.953,
  CryptWrite 0.895 -> 0.956.
- Still open: BonusCountDown: case 4 finish loads s_bcTotal before mult (`imul eax,[edx+0x54]`), case 5
  `imul eax,ecx` operand/register and `mov [s_bcDone],1` immediate (ours reuses eax=1), default's
  `cmp [g_bcSkip],1; jne shared-return` (ours `mov eax,1; cmp` and its own return; `break` there moves
  the shared return and drops to 0.45). CryptWrite: original has two `if (buf) delete buf;` copies with
  the fail block laid out first; every two-return spelling puts it last (0.883), so the ok-flag form
  (0.956, one delete) stays. CryptRead: checksum-fail block partly cross-jumped in the original.
  PBRaft_Event: im->w/h register choice and g_tableDesc2 load placement. PBFormatInt64: original keeps
  buf in ebx and val.low in its param slot (ours the reverse). PBLoadGame: slot order of magic/v/end
  (function-scope declarations in every order tried: worse). Center 0x4254f0: fadd/fmul operand order
  (`s * x` in PBVec3::operator* changes nothing). NewGame 0x425a40 and SetTableMusic: scheduling only.

## Wave 9 (game_core)
- Matched: 0x415250 PBAnim_Update (keep flag), 0x42e390 PBAssert (volatile s_inAssert), 0x42e590
  PBFormatInt64 (copy before exit test), 0x42e700 PBPlayMovie (InvalidateWhole helper), 0x425fc0
  PBLoadGame (per-read `v` blocks), 0x42ca50 SetCursorImage (case-scope r2 + (char) cast).
- Up: Center 0x4254f0 0.935 -> 0.989 (PBVec3 operator+ via named local, operator*(double), index loop),
  BonusCountDown 0.969 -> 0.975 (case 5: s_bcNext before s_bcState++).
- Still open: BonusCountDown (case 4 imul operand order, case 5 `imul eax,ecx`/`mov [s_bcDone],1`,
  default's return 1 CSE: tried return-type, volatile, break/return combos, static/extern).
  Center: x87 fadd/fmul operand order of y/z (source operand order is canonicalised; ctor/local/friend
  forms tried). SetTableMusic: original loads ecx in the off-branch, uses `pop ecx`, and shares the
  off-branch's ret (12 if/return shapes tried). NewGame: g_numPlayers and g_47c06c loads not hoisted
  in the original (memcpy, aliasing via g_gameSettings fields, __int64 fields tried; permuter 120s).
  CryptRead: checksum-fail `if (buf)` test not merged into the tail-fail block (nesting/inverted forms
  tried, permuter 150s). EndBall: register rotation offset by one (permuter 150s). PBRaft_Event:
  original materialises `im` with `add eax,edi`.

## Wave 10 (game_core)
- Matched: 0x42c350 CryptWrite (ok flag + `if (!ok) {delete; return false;} delete; return true;`).
- Up: PBRaft_Event 0x424fa0 0.965 -> 0.988 (im before hot, w/h locals, nested g_detail test);
  SetTableMusic 0x427fd0 differing insns 6 -> 4 (`PBTableDLL* d = g_48940c;` in the off branch).
- Still open (tried this wave): SetTableMusic: off branch still eax/`add esp,4` (original ecx/`pop ecx`):
  inline helpers, param types char/int/BOOL, early returns, function-pointer local, permuter 90s.
  CryptRead: checksum-fail block still cross-jumped to the read-fail copy (ok flags, nested success,
  delete[]/`!= 0`/`return 0` mixes of each copy, permuter 150s). Center: PBVec3 operator+/operator*
  spellings (member/ctor/in-place/const ref, `s * x`) all canonicalised. NewGame: statement order,
  loop/pointer forms, `p` via g_curPlayerRec (much worse). EndBall: register rotation unchanged by
  `--`/`-= 1`, `!= 0` forms, scoreboard/player locals. BonusCountDown: imul operand order unchanged
  by `*=`/operand swaps/a static struct for the s_bc* block; `break` instead of `return 1` in
  default/case 4/case 5 is genuinely worse (30 -> 87+ differing insns, not a scoring artefact).
  PBRaft_Event block 2: original reloads img->images (`mov eax,[ebx+0x28]; add eax,edi`) and keeps
  w/h in edi/ebp; locals/order of hot2/im2 do not move it.

## Wave 10 (physics)
- Matched: 0x401ed0 PBCamera::WorldToScreen (reuse c for Project), 0x4045f0 DrawFlippers (`int fx`).
- Up: NewFlipper 0x404830 wip 0.996 -> equiv (`PBCircle* tc`), FollowWire 0x407fc0 0.874 -> 0.978
  (vector add, done block inside the loop; 108 -> 82 differing insns).
- Still open (tried this wave): PollKeyboard: original's retry is a tail `jmp` (e9 rel32) to its own
  entry with edi pushed only around the memset; a self call is turned into a rotated loop, and
  `#pragma optimize` g/y/s/t/a/w off, `(&PollKeyboard)()`, `::` do not stop that. SegmentsCross: every
  non-in-place Sub helper (named r, init list, MakeVec3, operator-, ctor struct, ptr/array stores)
  compiles identically: frame 0x24 right and only 65 differing insns (vs 133 now) but score 0.78 <
  0.841, so not taken; the original's dead z stores are still missing. GridCheck/GridCheckBall/
  FloorPoint: declaration scope/order, do-while, continue-after-switch, Contains-first, all 12 dot
  term orders and Dot() helpers: byte-identical output. ClosestPoints: AddPts spellings / temp for o1
  (permuter 90s). Camera SetPos/SetTarget/Zoom: file-local Cross spellings worse. DrawBall:
  ToScreen helper, declaration splits, `p = m_pos + ...` (worse). PollJoysticks: g_useJoystick is
  g_prefs.gamepad (+0xcc) but the struct member changes nothing; only a volatile read gives the
  `mov eax,[g]; cmp eax,ebx` (2 insns, not taken). PBTable::Free base/index order: 8 loop spellings.
  MoveBalls y-term fadd order: AddV helper spellings. Permuter 90-120s: no match for 403820,
  401540, 402a70, 403320, 406c80, 407fc0.

## Wave 12 (game_core)
- No matches, no score changes (all 7 near-misses re-tried with 8447; permuter 90 s on Raft/NewGame/Center: no gain).
- Tried and failed (don't repeat): SetTableMusic: switch(on), on-branch first, early-return off branch,
  goto to the on-branch, `bool cur = g_4893ec` local (0.964 but stores `cl` for false: not original),
  per-branch `PBTableDLL* d`. NewGame: loop body as an inline `ResetPlayer(p, i)` helper (alias theory:
  identical code), function-scope `int i`. Center: free `PBAdd(a, o)` with every component order and
  operand order (canonicalised; z-first/y-z swapped are worse), named `PBVec3 v` copy + in-place adds
  (0.72-0.97), `verts + c`, `double s` local for the scale with ctor/operator*/local forms (identical).
  PBRaft_Event block 2: im2 before hot2, w/h locals in both orders, casts on the `img->images` test
  (the original's reload of [ebx+0x28] is not reproduced). EndBall: `ScoreBoardContainer* sb` local.
  BonusCountDown: `break` in default / case 5 (0.93). CryptRead: checksum test as goto-fail label,
  inverted success-first, named sum temp, read+tail fails via one goto label (0.960).

## Wave 12 (physics)
- Up: NewFlipper 0x404830 equiv -> wip 0.996 (tip c.y stored direct), FloorPoint 0x407b10 equiv -> wip 0.996
  (`0.0f != m_hitNormal.z`), PollJoysticks 0x408480 wip -> equiv 0.990 (map store first).
- Tried, no gain: GridCheck edge loop as inline helper (0.942), prev/cur/first at every scope (identical),
  PBGridEntry* local; DrawBall img/sh decl order/scope/nested ifs (identical, img stays ebx), off temp,
  p reload after rel; PBTable::Free unsigned/`i[m]`/byte-offset IV (still `[ebx+eax]`); SegmentsCross with
  header operator- (65 diffs: only the two dead z subtractions missing, score 0.78); FollowWire ternary t,
  p0/p1 scope/order, pos temp (the original re-materialises `lea [esi+0xc]` per block, ours CSEs it into
  edx and spills p1.y); MoveBalls `m_pos + v`, Scaled, store order (identical); GridCheckBall
  if-wrapped/while+i++/continue everywhere (identical: the original duplicates the g_curBall reload
  into each path with the latch at the end, ours merges them). Permuter 90-150 s: 403820, 401830,
  403320, 406c80, 407b10, 404830, 408480 no match.

## Wave 13 (physics)
- Matched: 0x408480 PollJoysticks (full 720-way permutation of the six joystick stores: id, present, rawX, rawY, x, y).
- Up: FollowWire 0x407fc0 0.978 -> 0.980 (dir arm `left -= len; m_wireSeg = ..; m_pos = p1;`).
- Tried, no gain (don't repeat): GridCheck: `unsigned short* p = poly;` for the edge loop gives the original's whole
  register map (i=ebp, cell=ebx, poly=esi, verts=edi; 138 -> 114 differing insns) but verify drops 0.957 -> 0.955,
  so not applied (variant in build/w13_physics/v1.rep, good base for a later wave); whole polygon test as an inline
  `PolyHit()` returning bool (0.941; g_curBall still hoisted above `test al,al`); `g_curBall = this` after the
  m_vel swap scores 0.960 but moves the prologue away from the original (not applied). GridCheckBall: case 7 last,
  continue after the clear, Contains-true-first, goto out: identical or worse. Camera SetPos/SetTarget/Zoom: named
  temps for CrossM/Cross results, const-ref f, file-local Cross with locals or init list: identical. DrawBall:
  sh/img declaration splits and copies, statement order of c/p/cam/rel, shadow-rect store order: identical.
  NewFlipper: tip r direct (0.976-0.98), tx/curTip through tc, random 400 orders of the store run after
  m_tipC.c.y: no gain. SegmentsCross: one reused temp with SubV or operator- (0.684). FloorPoint: `float nz`
  local (0.989: z then stays on the FPU), MakeVec3 for m_vel (0.945), split/continue z test (equiv 0.99).
  PBTable::Free `(m_wires + i)->`, `i[m_wires]`, element pointer, void* temp: identical. Resolve: vel store order,
  single LimitSpeed call: identical. Toolchains 8168/8799/8966 and /G3-/G5//Ox give identical pb3d code (/G6, /Op worse).
  Permuter 60 s on ClosestPoints: no match.

## Wave 13 (io_core)
- BonusCountDown: case 5 `s_bcTotal *= mult > 0 ? mult : 1;` fixes the `imul eax,ecx`/ecx `this` load
  (score 0.983 unchanged, udiff 44 -> 35 lines). Still open: case 4 imul operand order (6 more spellings),
  the constant-1 CSE in case 5 / default (int/bool/char/short/unsigned/volatile/`return g` forms all CSE in a
  repro; the original's return-1 paths look like jumps to case 3's tail before CSE).
- SetTableMusic: `pop ecx` appears only when the off-branch call is the last code before the function
  exit; every if/goto/return layout tried either gets the off branch first with `add esp,4` or the
  on branch first. NewGame: a volatile read of g_47c06c reproduces the loop's load placement (0.97) but is
  a hack, not kept. Center: float/double scale locals and in-place forms identical. Raft block 2: nested
  ifs, early return, `images + frame`, inline `images[frame].w` all keep the CSE'd images pointer.

## Wave 14 (io_core)
- Matched: 0x4254f0 Center (field-by-field zero init of c + `operator*(float)`).
- Fixed behaviour: NewGame 0x425a40 RNG reseed walks all players' sets (`g_playerRng[n][j]`); second loop now
  identical. Left: g_numPlayers / g_47c06c loads not hoisted in the original.
- Tried, no gain: SetTableMusic (goto/early-return/nested/inline-member shapes in a 10-line repro: the
  off-branch with ecx + `pop ecx` appears only when it is laid out LAST; the original lays it out first);
  CryptRead goto-fail labels for read/tail fails, sum temp, success-first (0.937-0.965); Raft_Event `p` copy
  as field stores / ctor / camera local (worse); BonusCountDown s_bcDone/g_bcSkip unsigned/BOOL constants
  (constant 1 still CSE'd), `break` in case 5/default (0.831), all case-4 imul spellings (canonicalised).

## Wave 14 (physics)
- Matched: 0x402a70 MoveBalls (`(void)v.y;` reference: see BRIEF wave 14).
- Up (new score): SegmentsCross 0.649 -> 0.780 (SubF float-local differences + one `||` second test),
  DrawBall 0.904 -> 0.915 (file-local CrossF), FloorPoint 0.974 -> 0.979 equiv (`m_hitNormal.z != 0.0f` again).
- Tried, no gain (don't repeat): FloorPoint: 48 dot spellings (identical), m_vel store orders (z-first fixes
  the z operands but reorders terms and prologue), self/(void)/double stores of m_vel.z, m_speedSq from
  m_vel, vel copied field-wise, Dot3 helper (0.86). PointInPolygon: n/c/h locals, Cross(e, n) with `<`,
  free Dot, CrossM (all <=). Camera SetPos/SetTarget/Zoom: CrossF/CrossG/CrossH for m_up (identical; the
  residue is the store-after-fsubp order inside CrossM/Cross results). Resolve: `bool r`, single
  LimitSpeed, mov al,1 still after pop edi. NewFlipper: ax/bx via `f->m_seg1.a.x = ax = ..` or member
  re-read (<=), m_tipC.r direct (0.85). GridCheck: bool h / `== true` / PBBall* local after BallPlaneHit
  (g_curBall still hoisted above test al,al), vel decl/split/struct, (void) refs to prev fields.
  GridCheckBall: `goto next` label at the loop end (identical layout). FollowWire: all 16 arm statement
  orders + common `left -= len`, ternary t (0.79), pos local, field-wise d (0.86). SegmentsCross: one
  reused temp with SubF (0.661), SideV by value, header operator- (0.607): the four dead z stores are
  still missing. DrawBall: 90 statement orders of CrossF (all 0.915); img/sh register swap unchanged by
  (void)/self refs or `(sh = ..) != 0`. ClosestPoints: (void) refs to every u1/u2/c/diff field; permuter 60 s.

## Wave 16 (io_core)
- SetTableMusic 0x427fd0: second clue besides `pop ecx`: the original stores an IMMEDIATE 0 to g_4893ec
  after loading g_48940c into ecx; ours stores `cl` (on, known 0) and loads the DLL pointer into eax.
  Tried, no gain: `g_4893ec = on`, `OnMusic(on)`, func-pointer local, no `cur` local, `on == cur` early
  return, explicit returns in either arm, switch, static inline helpers for the call / the whole off
  branch; permuter 60 s: nothing.
- EndBall 0x426cf0: the register rotation already differs at the extraBalls branch's vtable load
  (orig eax, ours edx, 0x426de6), before the continue block. Tried there: `(void)PB_40a8b0`,
  `!= 0` tests, `--`/`-= 1`/`= x - 1` for continues, `0i64` stores: identical.

## Wave 16 (physics)
- No matches, no score changes; no owned src file modified (all identical to HEAD).
- Flags/toolchains ruled out for pb3d's one-slot store/fsubp residues (SetPos/SetTarget/Zoom, PointInPolygon,
  Resolve; same shape in ClosestPoints): /Oa and /Ow (0.81, many matches lost), /Ob2, /Op all worse;
  toolchains 9044 and 5.00-7303 worse (8168/8799/8966 identical per wave 13). The residue is source-level or unfixable.
- Tried, no gain (don't repeat): SetAxes as V3c-with-ctor return (0.76), field-by-field m_right, named t/u temps,
  SetAxes written inline in SetPos, as a macro, const-ref f, `c->m_fwd.CrossM` (0.877): all 0.966 or worse.
  PointInPolygon: Cross(n, cur - prev) without e, `Vec3 e; e = ..`, cur at function scope, n local, (void)n.z ref.
  NewFlipper: ay/by as `float ay; f->m_seg1.a.y = ay = ..`, `ay = f->.. = ..`, `float ay = ..; field = ay;`
  (fst field/fstp local order unchanged). Resolve: `return 1`, `&&`-merged kick test, early `l <= 0` return,
  PB_DOT operand order / reversed compare / spelled out (all canonical, 0.958).
  DrawCircle: x/y/rr int locals + int[4] / POD struct / chained / aggregate init / inline SetEllipse helper
  (0.894-0.911); permuter 60 s: no gain.
- Lead (DrawCircle 0x42f1e0): `int x = (int)s0.x; int y = (int)s0.y; int rr = (int)*radius; TBRect r(x, y, rr, rr);`
  gives the original's whole tail register map (x in edi, y in ebx, s0.x in ebp, all three ftols before the
  stores) but TBRect's empty dtor adds an EH frame (0.863). Every non-EH spelling (POD struct, array, inline
  helper, aggregate init) lets MSVC hoist the rr ftol first or store each result immediately. Needs a dtor-less
  rect type with that ctor (a pinball TBRect variant without ~TBRect?) — check which rect class pbmap.cpp
  really used.
- Lead (SegmentsCross 0x406510): in the original u.x/u.y never touch memory (FP stack), u.z is fstp'd to
  [esp+0x2c], then v is stored whole to 0x24/0x28/0x2c (v.z overwriting u.z's slot) and v.x/v.y are reloaded.
  So v is memory-resident (not scalar-replaced) and u.z shares v.z's slot. A V3c-with-ctor return type
  (0.619) still drops the z stores; reused temp `t` with header operator- 0.690, u + t 0.762.
