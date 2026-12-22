# Package pbdrawB (Pinball.exe 0x41e000-0x426420)

## Files (address order)
| file | range | contents |
|---|---|---|
| src/pinball/pbscoreb.cpp | 0x41e000-0x41f000 | second half of the ScoreBoardContainer unit (unit starts below 0x41e000 in pbdrawA's range) + the List template instantiations it emits at its end (0x41eb20-0x41eff0) |
| src/pinball/pbmessage.cpp | 0x41f000-0x422440 | scoreboard message classes: ScoreBoardMessage, NormalMessage, BigMessage, DefaultMessage, SnackMessage, ModeMessage, BumpModeMessage, PinWheelMessage |
| src/pinball/pbfx.cpp | 0x422440-0x424fa0 | TextBoard, TextEffect, GlowEffect, ShadowEffect, SweepEffect, SlideEffect, EffectSequence, List<TextEffect*>, TimerBoard (written by a sub-fork) |
| src/pinball/pbtblapi.cpp | 0x424fa0-0x425bb0 | game services called by table code: ball/zone/light accessors, random, music, anim load/draw, NewGame (sub-fork) |
| src/pinball/pbsave.cpp | 0x425bb0-0x426420 | table selection, save/load game, file dialogs (sub-fork) |

Headers: include/pinball/pbdrawB.h (shared by pbscoreb.cpp and pbmessage.cpp), pbfx.h, pbtblapi.h, pbsave.h.

## RTTI is on — class names and vtables are recoverable
`.?AV...@@` type descriptors live in .data (0x46e2d0-0x46f308). Each vtable is preceded by a pointer to
a complete object locator (sig 0, offset, cdOffset, pTypeDescriptor, pCHD), so
vtable address -> class name is mechanical. Script: scratchpad/pbdrawB/vtmap.py, output
scratchpad/pbdrawB/vtables.txt (vtable, class, every slot's function address). This identifies
Ghidra-missed virtuals and slot numbers at once. 0x45a1e2 = __RTDynamicCast (dynamic_cast compiles
fine with the default flags — the emitted code only references the type descriptors).
Classes in range: ScoreBoardContainer, ScoreBoardMessage, NormalMessage, BigMessage, DefaultMessage,
SnackMessage, ModeMessage, BumpModeMessage, PinWheelMessage, TextBoard, TextEffect, GlowEffect,
ShadowEffect, SweepEffect, SlideEffect, EffectSequence, TimerBoard, List/LinkedList/ListIter/
ListIterator<T> for T = ScoreBoardContainer::MessagePack*, TBRect*, TextEffect*.
In pbdrawA's range: ScoreBoard (base, vtbl 0x466b98), AnimationBoard (0x466b20), SnackAnimation
(0x466b5c), TBBuffer, TBDDBuffer, TBWinTextControl.

## List templates (include/pinball/pbdrawB.h)
- `List<T>`: abstract (pure virtuals -> _purecall 0x45a134). Slots: dtor, InsertAt(i,v), Append(v),
  Contains(v), Get(i), IndexOf(v), IsEmpty(), Remove(v)->T, RemoveAt(i)->T, Replace(i,v)->T, Count().
- `LinkedList<T>` (0x10): +4 m_head, +8 m_end (both the same sentinel node; ctor
  `m_head = m_end = new ListNode<T>`), +0xc m_count. Node {T data; next; prev} (0xc) with ctor
  data=0,next=prev=this. Dtor deletes only the sentinel (`if (m_end) delete m_end;`).
- `ListIterator<T>` abstract; `ListIter<T>` (0x14): +4 list, +8 cur, +0xc next, +0x10 index.
  Slots: dtor, HasNext, HasPrev, Next, Prev, Remove, Set, Insert.
- Identical instantiations are ICF-folded (e.g. Get/IndexOf/IsEmpty/Remove/RemoveAt/Count live
  once at 0x424910-0x424a10 in pbfx's range). Annotate the folded address once with the
  MessagePack instantiation's SYMBOL. Use explicit instantiation (`template class LinkedList<X>;`)
  so every member is emitted in the obj.
- The template COMDATs sit at the END of the unit that instantiates them — a reliable unit
  boundary marker (ScoreBoardContainer unit ends at 0x41f000).

## Layouts
- ScoreBoard (0x1c): vtbl, +4 mode (1 after ctor; SetMode(n) is slot +0x1c), +8 TBRect rect,
  +0x18 f18 (message type id; NormalMessage 4, BigMessage 5, DefaultMessage 1). Slots: +0x04 Layout,
  +0x08 Update, +0x0c Draw, +0x1c SetMode, +0x20 SetRect(x,y,w,h), +0x24 SetRect(TBRect*),
  +0x28 TBRect* GetRect(), +0x2c GetRect(TBRect*), +0x30 int v30(a,b).
  MSVC lays out overloaded virtuals in reverse declaration order.
- ScoreBoardMessage extra slots: +0x34/38/3c SetLine1..3(const char*), +0x40 Start(a,b,c),
  +0x50 SetString1Effect(TextEffect*), +0x54 SetAnim(id, flags), +0x58 SetText(s, TextEffect*),
  +0x5c SetTimer, +0x60 GetTimer, +0x64 SetValue, +0x68 GetValue, +0x6c SetTimerVisible,
  +0x70 IsTimerVisible.
- ScoreBoardContainer: +0x1c MessagePack (0x2c: +0 id, +0x20 time), +0x48 ScoreBoardMessage*[10]
  ([1] = current), +0x70 count, +0x74 LinkedList<MessagePack*> queue, +0x84 LinkedList<TBRect*>,
  +0x94 LinkedList<TBRect*> dirty rects, +0xa4 default msg, +0xac/+0xb0 snack msgs, +0xbc current
  mode msg, +0xc0/+0xc4 mode msgs (types 2/3), +0xcc bool pending, +0xd0..+0x100 pending values
  (anim, text, 3 lines, timer, value, timer-visible, ?, 4 bump values), +0x104 timer handle,
  +0x108, +0x10c TimerBoard*.
- NormalMessage: +0x1c line1, +0x20 line2 (TextBoard*), +0x24 AnimationBoard*, +0x28 line3,
  +0x2c TimerBoard*, +0x30 bool. BigMessage: +0x1c line1, +0x20 anim, +0x24 line3, +0x28 timer.
- GetAnimationFlags (0x41e710) returns the AnimationBoard flags (13/9/1) for a string id.

## Status (pbscoreb.cpp + pbmessage.cpp)
See build/verify/pinball/pbscoreb.cpp.json and pbmessage.cpp.json for the current state.
WIP left in pbscoreb.cpp:
- 0x41e0a0 StartModeMessage 0.982: original holds the chosen message in eax then `mov ecx,eax`;
  ours keeps it in ecx. Tried goto/switch/inline helper.
- 0x41e150 Update 0.87: the `m_modes[1]->f18 < GetTime(0)` operand order / float temp scheduling.
- 0x41e980 ClearPending 0.833: original does `lea eax,[ecx+0xf4]` and stores the last 4 ints
  through eax (a sub-object at +0xf4 set by an inline helper?). Inline Set on a struct member did not
  reproduce it.
- 0x41ee40/0x41ee80/0x41eeb0 ListIter Prev/Next/Remove: register shuffles (`mov edx,eax` copy).
- equiv 0x41e800 SetPendingText.
WIP in pbmessage.cpp: 0x41f020 NormalMessage ctor 0.985 and 0x420d30 ModeMessage ctor 0.990 (both:
register choice for `y + h/2` in the last SetRect; suspected compiler version). equiv 0x4211f0
ModeMessage::Layout (esi/edi swapped).
Message layouts (pbdrawB.h): DefaultMessage f18=1 (+0x1c count, +0x20 cur player, +0x24
`new TextBoard[4]` names, +0x28 TextBoard[4] scores, +0x2c status; SetCurrent 0x420910).
SnackMessage f18=7 (+0x1c SnackAnimation*, +0x24/+0x28 TextBoard; SetSnack 0x420d10).
ModeMessage f18=2 (+0x1c anim, +0x20 text, +0x24 title, +0x28 score, +0x2c sub, +0x30 TimerBoard*).
BumpModeMessage (0x44) f18=3 derives ScoreBoardMessage directly (its vtable shares NormalMessage
code only via ICF); +0x30 TBAnim* LogoBumps.tba, +0x34 int bump[4]. PinWheelMessage f18=6: +0x28
TBAnim* LogoPin.tba, +0x2c blink mask, +0x30 lit mask (SetAnim: lit = id & 0x3f, blink = (id>>8) & 0x3f).
ICF-folded virtuals (BumpModeMessage Update/SetTimer/SetValue/SetTimerVisible, BigMessage::Start)
are defined but not annotated.
Message lessons: writing `color` through an array element only matched via an inline SetColor();
a 16-byte zeroed stack local plus an EH state bump means an unused TBRect local.

## Lessons
1. Recover class names/vtables from RTTI before anything else (see above).
2. Template members need `// SYMBOL:` lines (verify pairs by name otherwise and fails for
   templates); get decorated names from the obj (scratchpad/pbdrawB/syms.py).
3. Functions returning 1/0 in eax (`mov eax,1`) are int/BOOL, not bool (`mov al,1`).
4. `a < f()` where `a` is a member load: write `int t = a; if (t < f())` to get the
   load-before-call ordering the original shows.
5. NOTE for the coordinator: pbdrawB.h and pbfx.h both declare ScoreBoard/TextBoard/... with the
   same layout and signatures (written in parallel); they cannot be included together. When pbdrawA's
   ScoreBoard header exists, unify into one header.

## pbtblapi.cpp / pbsave.cpp (sub-fork notes)
Unit split is a guess: 0x424fa0 asserts with file "..\Tbl6A\Tbl6aRaft.h" (a header function compiled
into this unit). Strings of 0x424fa0, 0x425bb0, 0x426360 follow "ScoreTime.tba"; those of 0x425df0,
0x425fc0, 0x426260 are at 0x46f748/0x4704xx. pbtblapi + pbsave may be one source file.
WIP:
- 0x424fa0 PBRaft_Event 0.856 (EH frame + float; frame 4 bytes bigger; `#line 0x3b1` gives assert line 0x3c3).
- 0x4254f0 LightIndex::Center 0.935 (operand order of y/z adds, loop head).
- 0x4258b0 ShowPaused 0.987 (stack TBFontTextControl drawing string 0x4f30).
- 0x425a40 NewGame 0.950 (sprintf arg push interleaving in per-player loop).
- 0x425df0 PBSaveGame 0.993 (store of magic constant scheduled differently).
- 0x425fc0 PBLoadGame 0.980 (original reuses the `new` temp's stack slot).
Layouts/globals: PBPlayerRec 0xa0 x4 at 0x47bdd0 (0x489434 = current; +0x14 table name, +0x34 player
name, +0x58/+0x59 bools, +0x80 load mode). Settings 0x47b610 (0x340) copied to 0x47c05c for the running
game (player names at +0x2a0, 0x28 each). 0x47bb6c table load mode (-1 none, 1 saved, 2 new).
Per-player random generators at 0x47bbc4 ([4][16] x 8 bytes; vtable +8 Seed, +0x10 Next(range)).
Save file: magic 0x6081968, version 6000, numPlayers, curPlayer, loaded flag, settings 0x340, players
0x280, pbgame buffers (0x426590/0x426620), end marker 0x10011966; via TBFile (vtable slot0 Read, slot1 Write).
CRT: 0x45a06e sprintf, 0x45a760 strrchr; 0x4310c0/0x4310c6 GetOpenFileNameA/GetSaveFileNameA thunks.
Lessons: (a) a virtual call on an element of a global object array is devirtualized if the array has the
complete class type — declare raw storage and cast; (b) `x ? true : false` gives test/setne, `x != 0`
gives neg/sbb; (c) a thiscall struct-returning function taking an int in ecx can be a member of a dummy
class with `int i = (int)this`; (d) write duplicated error tails out in full.

## pbfx.cpp (sub-fork notes) — 0x422440-0x424fa0, one unit, 97 functions
WIP: 0x422590 TextBoard::Draw 0.917 (&rect kept in edi vs `add esi,8` recomputed), 0x422b00
GlowEffect::Update 0.923 (ebp holds -1 in orig), 0x422c20 GlowEffect::Draw 0.962 (`|0x200` folded),
0x422d40 SetColorRange 0.981, 0x422dd0 SetColors 0.524 (orig computes all six channels first),
0x423980 SlideEffect::Start 0.839 (stack slots; merged sprintf/PBDebugf cleanup), 0x423d40 Step
0.974, 0x424100 SlideEffect::SetMode 0.778 (block order), 0x424c20 TimerBoard::Update 0.974,
0x424ce0 TimerBoard::Draw 0.940 (orig has one extra TBRect temp). equiv: 0x423790, 0x424260.
0x424490, 0x4246c0, 0x4249a0 in starts.txt are not function starts.
Layouts: TextBoard (0x30) +0x1c text, +0x20 effect, +0x24 TBFont*, +0x28 TBFontTextControl*,
+0x2c color. TextEffect (0x18) +4 owner, +8 state (1 start, 2 running, 4 done), +0xc duration,
+0x10 endTime, +0x14 type. GlowEffect (100), ShadowEffect (0x24: +0x18 color, +0x1c dx, +0x20 dy),
SweepEffect (0x38), SlideEffect (0x88), EffectSequence (0x30: +0x18 cur, +0x1c LinkedList<TextEffect*>,
+0x2c index; static __fastcall Factory(type) 0x424450 for 0x1000/0x2000/0x4000/0x8000), TimerBoard
(0x48: +0x1c value, +0x20 TBAnim* ScoreTime.tba, +0x24 visible, +0x28 timer id, +0x30 frame ...).
TBTextControl (ctor 0x43e620(text, flags)): +4 rect, +0x14 text, +0x18 flags (bit2 centred);
virtuals GetWidth, GetHeight, Paint, DrawText; GetTextRect 0x43e860; TBFontTextControl +0x20 font.
TBFont: GetWidth 0x436120, Draw 0x436200, load 0x435d90 (fastcall).
Lessons: `~TextEffect` inline in class with out-of-line empty derived dtors (0x422ae0, 0x422af0);
declare timeGetTime `__declspec(dllimport)` to get `call [0x466390]` cached in a register; paired
clamp blocks as if/else-if with duplicated bodies; goto into a shared tail.
pbfx.h placeholder names: FXScoreBoardMgr (= ScoreBoardContainer), g_fxScoreBoard, g_fxBackBuf,
g_fxTimerRect (0x47b1a0), FXBuffer (TBBuffer methods), FXAnim_Release 0x4158b0. pbfx.h also
defines the List templates (same layout as pbdrawB.h) — the two headers cannot be included together.

## Header reconciliation (open item)
include/pinball/pbscore.h (pbdrawA) and pbdrawB.h both define ScoreBoard, the List templates,
ScoreBoardContainer and the message classes. Layouts agree, but the member names differ
(pbscore: Activate/SetState/m_state/m_type/v24/v2c; pbdrawB/pbfx: Layout/SetMode/mode/f18/
SetRect(TBRect*)/GetRect(TBRect*)). pbscore.h only declares ctor+padding for the message classes, its
ScoreBoardMessage virtuals use the old signatures, and its ScoreBoardContainer lacks the +0x64..+0x94
virtuals and most of the helpers pbscoreb.cpp implements. So pbscoreb.cpp/pbmessage.cpp cannot just
include pbscore.h without losing matches, and pbdrawB may not edit pbscore.h. Proposed merge (one
owner, one pass): move pbdrawB.h's ScoreBoardMessage..PinWheelMessage, the full ScoreBoardContainer
member list and the TimerBoard/TextBoard declarations into pbscore.h under one naming, then reduce
pbdrawB.h to `#include "pinball/pbscore.h"` and re-run verify on pbscore*.cpp, pbscoreb.cpp,
pbmessage.cpp. pbfx.h's duplicate ScoreBoard/List also needs to go.
Done: GetAnimationFlags (0x41e710) is a thiscall member; 0x489438 is the ScoreBoardContainer.
