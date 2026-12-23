# Matching notes: src/pinball/pbphys.cpp

Moved out of the source (decompilation notes, not the original developers' comments).
Addresses: config/symbols.csv.

## PutOnWire (PINBALL 0x00407e60)
- before `void __fastcall PutOnWire(PBBall* b, int wire, float speed, float g)`: Length(d) before the stores gives the fst of d.y; the Drop() result in a local lets the 0.5 multiply sink past the last stores.

## FollowWire (PINBALL 0x00407fc0)
- before `void __fastcall FollowWire(PBBall* b)`: Wave 10: the partial step is the vector add `b->m_pos = b->m_pos + MakeVec3(...)` inside the loop (0.874 -> 0.978). Left: ours CSEs `lea [esi+0xc]` (&m_pos) across the loop blocks where the original recomputes it, and the add's temps land in other slots. Wave 13: `left -= len; m_wireSeg = ..; m_pos = p1;` order in the dir arm (0.978 -> 0.980). Wave 37: with `b->m_pos = p1/p0` FIRST in both arms (0.900) the loop body is byte-identical to the original as soon as the hit block's `m_pos = m_pos + step` is gone: that add's two &m_pos uses are what makes ours keep &m_pos as a cross-block CSE temp (edx), costing p1.y its ebx. Margin ~1 C1 reference (one extra int read of p1.y also undoes it); no code-free spelling found, so HEAD's arm order stays.
- at `int k;`: k/p0/p1/t/dir hoisted so the goto below may jump into their scope
- at `X:`: target of the dead goto at the end (see there)
- before `if (0)`: dead edge (no code) from the end into the hit block just past its m_pos add. The extra pred of X stops &b->m_pos being CSE'd across the d/arm/hit blocks (per-block leas, p1.y in ebx), and the post-loop arm no longer falls into the exit: the exit is laid out after the hit block, with this arm's null-callback test jumping back to it, as in the orig.

## InitInput (PINBALL 0x004082c0)
- before `extern HINSTANCE g_hInstance;`: falls inside pbphys.cpp's range; may really be a separate source file.

## PollKeyboard (PINBALL 0x004083c0)
- before `void __fastcall PollKeyboard()`: the retry is a real tail call (`jmp rel32` to the entry, no loop): a direct self call becomes a rotated loop, but a call through a function-pointer local is constant-folded after tail-recursion elimination, so it stays a tail jump (and edi is then pushed only around the memset, as in the original).

## PollJoysticks (PINBALL 0x00408480)
- before `int __fastcall PollJoysticks()`: The g_joyMap reset as a loop (unrolled by the compiler) gives the original's `mov eax,[g_useJoystick]; cmp eax,ebx`; the g_joyMap store first gives g_numJoys eax. Wave 13: matched by the store order id, present, rawX, rawY, x, y (a 720-way permutation of the six stores; `present` before the raw stores is what flips wX/wY regs).

## SecretDlgProc (PINBALL 0x00408c60)
- at `UINT __fastcall SecretDlgTick(TBItem* item, UINT flags);`: not attempted
