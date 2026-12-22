# Wave 3: pinball header merge + todo_pinball.txt

## Scoreboard header merge (done, no regressions)
- `include/pinball/pbscore.h` is now the single definition of ScoreBoardContainer (0x489438, `g_scoreBoard`),
  ScoreBoard/AnimationBoard/SnackAnimation, TextEffect family, EffectSequence, TimerBoard, List templates,
  all ScoreBoardMessage subclasses. It depends only on pinball/tbrect.h + new pinball/pbrandom.h (TBRandom,
  moved out of pbsys.h) so pbsys.h can include it.
- `pbdrawB.h` = includes only. `pbfx.h` lost its duplicates. `pbdraw.h` PBScoreBoard, `pbsys.h` PBLayerMgr,
  `pbtblapi.h` PBLayerMgr2/g_scoreBoard2, `pbsave.h` PBLayerMgr3/g_layerMgr all became ScoreBoardContainer/g_scoreBoard.
- Naming follows pbdrawB (List: InsertAt/Append/Contains/Get/IndexOf/...; ScoreBoard: Layout/SetMode/SetRect/
  GetRect overloads, fields mode/rect/f18; MessagePack anim +0x14, time +0x20). Old pbscore/pbinit/pbsupt/
  pbtimer names were renamed in place (Message->Interrupt, Show->Interrupt3T, Play->Interrupt1, Show2->Message3T,
  Clear->StopMessage, Activate->Layout, ...).
- List template member bodies stay declared-only in the header; pbfx.cpp defines the ones it inlines
  (keeps each unit's /Ob1 inlining).
- GetRect/SetRect overloads need `// SYMBOL:` lines in pbscore.cpp (verify pairs by name).
- Alias: `bool ScoreBoardContainer::HasOverlayB()` = 0x41eb00 as PBDraw (0x4161d0) sees it (tests al);
  the definition keeps `int HasOverlay()`. Making it bool breaks 0x41eb00.
- Counts (match/equiv) before -> after: pbscoreb 51/1 -> 52/1 (StartModeMessage matched from typing),
  pbinit 24/1 -> 24/2 (LoadTable wip->equiv); pbscore 51/2, pbfx 85/2, pbmessage 101/1, pbdraw 22/1,
  pbsupt 24/1, pbtimer 24/0, pbtblapi 28/0, pbsave 3/0 unchanged.

## Work list
| addr | name | file | status |
|---|---|---|---|
| 0x4042c0 | PBWire::Contains | pb3d.cpp | match |
| 0x4171c0 | PBDraw_AntiAlias16 | pbdraw.cpp | match (`int c = *d;` + `0x1fu` masks) |
| 0x42ebd0 | ??_GTBAvi | pbutil.cpp | match (local TBAvi class with virtual dtor, emitted by 0x42e700's `delete`) |
| 0x4045f0 | DrawFlippers | pb3d.cpp | equiv 0.99 (x/y load order) |
| 0x42e700 | PBPlayMovie | pbutil.cpp | equiv 0.99 (rect stores 0,0 before loading w/h in the last two Invalidates) |
| 0x419900 | TBBuffer::DrawScaled | tbbuffer_draw.cpp | wip 0.73 (register/stack-slot allocation; orig keeps sx in esi, reuses param slots w/x/bmp for srcW/mode/fn) |
| 0x407fc0 | FollowWire | pbphys.cpp | wip 0.66 (loop layout: orig has the end-of-wire block at the bottom, inner seg+1 kept in a stack slot) |
| 0x403bb0 | EdgeHit | pb3d.cpp | wip 0.49 (register allocation) |
| 0x426e90 | PBInit_BonusCountDown | pbinit.cpp | wip 0.46 (per-case duplicated tails; shared-goto version was worse) |
| 0x419e30 | TBBuffer::DrawScaledRotated | tbbuffer_draw.cpp | wip 0.98 (only `fsh - sh - sy` operand load order in cases 1-3; init order fixes it but breaks the prologue) |
| 0x4094c0 | GenericInterface | pbintentry.cpp | match (`memset(g_genIds,0,16)` gives the separate xor ecx; saved38 loaded before savedUI; `delete ui` without if) |
| 0x409d20 | GenericProc (dialog proc) | pbintentry.cpp | wip 0.795 (0x2400 switch: tail-merge keeps the first duplicate EndDialog in the original, the last in ours; case 1 falls through into case 100) |

- PBBall +0xe8 (`m_e8`, pbcore.h) is an int: wire-end side +1/-1 (0 = callback mid-wire).
- TBAvi has an inline ctor (memset 0x30, link into list 0x4900d0, then Play) - that's why Play is a
  direct call in 0x42e700.
- TBScaleFn tables (0x473f58/0x4740f8/0x474178/0x474398) take 16 args, see tbbuffer_draw.cpp.

- GenArea (pbint_entry.h) now has the full 0x40-byte GenBoxDef layout (+0x1c bw, +0x20 bh, +0x24 by,
  +0x28/+0x2c/+0x34 button x arrays for 1/2/3 buttons). GenericInterface's 4th param is const char* button3.
- New pbintentry.cpp globals: g_genIds[4] 0x476c48 (button ids, 0-terminated), g_genBtnX 0x476e64,
  g_genTimeout 0x476e6c. g_tbScaleRot8[] 0x4744e0 (tbbuffer_draw.cpp): same 16-arg TBScaleFn, args
  (..., w, h, fw, fh, cy, cx, rot, parity).
