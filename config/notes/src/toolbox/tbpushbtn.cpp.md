# Matching notes: src/toolbox/tbpushbtn.cpp

Moved out of the source (decompilation notes, not the original developers' comments).
Addresses: config/symbols.csv.

## TBIPushButton::OnEvent (PINBALL 0x00440670)
- before `unsigned int TBIPushButton::OnEvent(unsigned int flags)`: g_tbPushRepeat is read directly (no local copy); the order of the snapshot locals below decides the register/stack assignment.

## TBIPushButton::UpdateFrame (PINBALL 0x00440c70)
- (compiler-generated 0x00440c60) atexit destructor of OnEvent's s_repeat (inlined ~TBTimer: vptr reset).
- before `void TBIPushButton::UpdateFrame(bool over)`: wave 40: `b = step + first` named once after the m_state block (the original's [esp+0x1c]), the wave-18 t_style90 stand-in removed (style & 2 inline), `a += ..` in the m_state == 1 arm and `hot = 0` before `a++`: head registers now match (first ebp, a in ebx over the !0x10 region), 0.817 -> 0.844; plus one dead edge 0.864. Left: a/hot slots swapped, m_frame stores cross-jumped.
- at `deadEdge:`: target of the dead edge below
- before `if (0) goto deadEdge;`: dead edge (no code, never taken), found by edgegrid on the wave-40 rewrite: 0.844 -> 0.864
