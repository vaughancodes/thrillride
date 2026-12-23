# Matching notes: src/toolbox/tbeditbtn.cpp

Moved out of the source (decompilation notes, not the original developers' comments).
Addresses: config/symbols.csv.

## TimerGet
- address comment removed (0x0043e3c0): `// TBIEditButton / TBITextBox (0x43a350-0x43e3c0, partial).`

## TimerGetAuto
- before `static inline unsigned int TimerGetAuto(TBTimer* t) { return t->Get(t->m_autoReset); }`: reading m_autoReset inside the inline (not as the caller's argument) picks ecx for it.

## TBClipTo
- before `static inline void TBClipTo(TBRect* c, TBRect* clip)`: an inline helper; the same code written in the caller evaluates the sums in another order.

## TBIEditButton::OnFocus (PINBALL 0x0043b660)
- at `GetLines(&how, &page);`: total lines go into the dead `how` (its stack slot)

## TBEditDeleteSel
- before `static inline bool TBEditDeleteSel(TBIEditButton* e, int& len)`: kept as an inline helper: with the block open-coded, Insert has enough inline budget to open-code TBArray::Decrement in SetSize (the original calls it).

## TBIEditButton::Insert (PINBALL 0x0043c660)
- at `return n;`: own return in the changed block (keeps n in edi)

## TBIEditButton::Select (PINBALL 0x0043c9c0)
- before `if (wasEnd || m_textCtl->m_text + m_selEnd != e)`: the caret pointer is written out at each use, not kept in a local.

## TBIEditButton::TrimToFit (PINBALL 0x0043d230)
- (compiler-generated 0x0043d220) atexit destructor of AutoScroll's s_timer (inlined ~TBTimer: vptr reset).

## TBIEditButton::OnKey (PINBALL 0x0043d420)
- before `struct TBClipboardInfo {`: (members grouped in a sub-struct: with them inline, SetMaxLength above loses its match - MSVC6 regalloc tie-break noise.)
- address comment removed (0x00467930): `// clipboard contents. vtable 0x467930, size 0xa0.`
