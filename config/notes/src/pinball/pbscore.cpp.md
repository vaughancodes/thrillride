# Matching notes: src/pinball/pbscore.cpp

Moved out of the source (decompilation notes, not the original developers' comments).
Addresses: config/symbols.csv.

## AnimationBoard::AnimationBoard (PINBALL 0x0041c4a0)
- address comment removed (0x0041e020): `// pbscore.cpp (name unknown): scoreboard unit, first half (0x0041c4a0-0x0041e020).`
- address comment removed (0x0041e020): `// pbscoreb.cpp (pbdrawB) from 0x0041e020.`

## AnimationBoard::Update (PINBALL 0x0041c5a0)
- before `void AnimationBoard::Update()`: `int m = mode; if (m == 1)` gives the original's `mov eax,[esi+4]; cmp eax,1` (a switch gives `dec eax`, a plain if `cmp dword [esi+4],1`). Same in SnackAnimation::Update.

## SnackAnimation::~SnackAnimation (PINBALL 0x0041cab0)
- (compiler-generated 0x0041ca80) SnackAnimation::Load is an empty inline virtual (pbscore.h); every other empty two-argument virtual in the game is linker-folded onto this copy.

## ScoreBoardContainer::AddMessage (PINBALL 0x0041d6c0)
- before `m_queue.Append(mp);`: redundant re-test of 0x400 (known clear here; folded only after register allocation). It gives the plain case its own Append copy laid out after the exit with the original's eax/edx vtable temps; a plain `else { Append; return; }` or `else goto` swaps the two copies' registers (0.972). `else if (1)` works the same.
