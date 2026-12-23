# Matching notes: src/pinball/pbmessage.cpp

Moved out of the source (decompilation notes, not the original developers' comments).
Addresses: config/symbols.csv.

## ScoreBoardMessage::SetString1Effect (PINBALL 0x0041f000)
- address comment removed (0x00422440): `// pbmessage.cpp (name unknown): scoreboard message classes, 0x0041f000-0x00422440.`

## ModeMessage::ModeMessage (PINBALL 0x00420d30)
- before `ModeMessage::ModeMessage()`: the x of the score and the y of the sub-line are written as r.x + r.w / 2 and r.y + r.h / 2 (CSE'd with w/h); `w + r.x` / `h + r.y` give other registers.

## BumpModeMessage::Update
- before `void BumpModeMessage::Update()`: folded with NormalMessage::Update (0x0041f320).

## BumpModeMessage::SetTimer
- before `void BumpModeMessage::SetTimer(int id)`: folded with NormalMessage::SetTimer (0x0041f6a0).

## BumpModeMessage::SetValue
- before `void BumpModeMessage::SetValue(int v)`: folded with NormalMessage::SetValue (0x0041f6c0).

## BumpModeMessage::SetTimerVisible
- before `void BumpModeMessage::SetTimerVisible(bool v)`: folded with NormalMessage::SetTimerVisible (0x0041f6e0).

## BigMessage::Start
- before `void BigMessage::Start(const char* a, const char* b, int c)`: folded with PinWheelMessage::Start (0x004221a0).
