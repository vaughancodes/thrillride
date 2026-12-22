# Wave 3 — PINBALL near-matches (near_pinball.txt, PINBALL rows)

## Matched (6)
- 0x00408fe0 EntryDlgProc — `if (key==13) .. else if (key==27) ..` → `switch (g_lastKey)`.
- 0x004090f0 EntryDialog — `len > 24 ? "DlgEntry2" : "DlgEntry"` (ternary arm order picks the default
  register value) + swapped the declaration order of two saved locals (stack slot order).
- 0x0041e0a0 ScoreBoardContainer::StartModeMessage — test the member, then assign `m_curMode = m_modeN`,
  then call through `m_curMode` (no local `m`).
- 0x00404570 PBFlipper::Frame — result into a fresh variable: `f = 0` / `f = (i > n) ? n : i`.
- 0x0041f020 NormalMessage::NormalMessage — `int half = rect.h / 2; SetRect(x, rect.y + half, w, half)`.
- 0x004076c0 ResolveCollision — the original's dead load is `*(volatile int*)&g_curBall->m_active;`
  at the end of the `m_obj > 0` block.

## Equiv (1)
- 0x00428020 PBInit_LoadTable — `PBRectL full` lives in a `{}` block that ends after
  `PBFadeScreen(g_backBufL, ..)`. That puts back the missing EH state -1 store. What is left is the
  TBRect(0,0,w,h) ctor: the original stores the zeros before it loads w/h. The same thing shows up in
  HideMenuBar, and default-ctor + field stores came out worse.

## Improved, still wip
- 0x004181e0 PBArle_Draw 0.956→0.988: `clip->y - y + clip->h` (go through the `clip` pointer). Left:
  which register caches x and y.
- 0x00425fc0 PBLoadGame: putting `v` in an inner `{}` block fixes the frame size (0xc), but the stack
  slot order is still different (orig magic=+8, end=+0xc, v/new-temp=+0x10). Score stays 0.98.

## Left (reason)
- Suspected compiler version (per the brief): 0x00412ed0 SaveSettings (late `push esi` for the
  delete), 0x00424c20 TimerBoard::Update and 0x0041c5a0 AnimationBoard::Update (late ebx/ebp pushes),
  0x00422d40 GlowEffect::SetColorRange (late push edi), 0x00416dd0 PBDraw_Reflect (sub;jns),
  0x0042de40 PBLerpByte and 0x00418b30 TBBuffer::TBBuffer (byte narrowing: `and al,0xfc` /
  `mov al,cl`), 0x0042c480 CryptRead (the original does not tail-merge the duplicated `if(buf) delete`
  epilogues), 0x0042cb90 PBFadeScreen (PBSupt_HighColor's body gives `mov eax,1`, but callers test `al`,
  so the original treats it as bool; declaring it bool here gives `mov al,1` and breaks 0x42ca30. Also
  `step` is spilled into the dead `speed` parameter slot).
- 0x00422c20 GlowEffect::Draw: the original keeps `(r&~7)|0x200` as `or dh,2`, and ours moves the
  constant into the blue term (`or ecx,0x80000`). Temps and parens did not change it. Suspected
  compiler.
- Register/scheduling residue only (2-3 tries each, nothing changed): 0x0042f980 DrawFlippers
  (this in ebx vs ebp), 0x0042f3d0 DrawLine, 0x00402a70 MoveBalls (fadd operand order of the Vec3
  operator+; written either way it compiles the same), 0x00415250 PBAnim_Update (the zero register is
  ebp vs ebx, which also turns `cmp al,bl` into `test al,al`), 0x0040a8b0 CheckHighScore (pop order),
  0x00420d30 ModeMessage ctor,
  0x0040e040 BuildMainMarquee, 0x0040e2b0 UpdateMainMarquee and 0x0040bb10 UpdateScoreMarquee (loop
  counter zeroed early: tried a pre-declared row and reused i/y, no luck), 0x00408d50 Credits,
  0x004146a0/0x00414f20 Hide/ShowMenuBar (GetSystemMetrics scheduling), 0x00425df0 PBSaveGame (magic
  store scheduling), 0x0042e390 PBAssert, 0x0041c160 TBDDRealizePalette, 0x00404ba0 InitFlippers,
  0x0041d090 ScoreBoardContainer ctor, 0x004258b0 ShowPaused, 0x00425a40 NewGame,
  0x004155d0 PBAnim_StartEx (field store order: tried 2 orders), 0x00423d40 SlideEffect::Step (j in ecx
  vs edi), 0x0041a650 DrawEllipse, 0x004175b0 PBDraw_4175b0, 0x00407640 NextCollision, 0x0042b770
  InitDescript, 0x0041ee40 ListIter::Prev (the original does `mov ecx,eax; mov eax,[ecx]`).
- Block layout: 0x0042b300 PBPlunger_Update. The original puts the `!pressed && !g_48947c` exit inline;
  ours moves it to the end. Rewriting it as a nested if gave the same code.
- 0x0041cbb0 SnackAnimation::Update and 0x0041c5a0 AnimationBoard::Update: the original does
  `mov eax,[esi+4]; cmp eax,1`, but the switch gives `dec eax` and `if (mode==1)` gives `cmp [mem],1`,
  and both functions also have late pushes. Not touched further.
- Not retried (wave-2 notes already list tries): 0x00407e60 PutOnWire, 0x00406240 PBFlipper::Nearest,
  0x00406a30 RayPlane.

## Idioms worth reusing
- if/else-if chain of `==` against one variable → try `switch`.
- A named temp for a repeated subexpression (`half`) changes which register gets reused.
- Ternary arm order decides which constant is loaded first (`cmp; mov eax,A; jg; mov eax,B`).
- A dead load in the original: `*(volatile T*)&x;` in the matching block.
- A missing EH `state = -1` store mid-function means a local object's scope ends early: add `{}`.
- A missing `mov ecx,eax` before a call through a member pointer: assign the member and call through
  the member, not through a local.
