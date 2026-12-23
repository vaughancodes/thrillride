# Matching notes: src/toolbox/tbbutton.cpp

Moved out of the source (decompilation notes, not the original developers' comments).
Addresses: config/symbols.csv.

## TBButtonNextTab (PINBALL 0x0043f7a0)
- before `#define SAME_WINDOW(h) \`: a macro, not an inline function: an inlined function returning a `&&` value, called in a loop, makes 8447 thread that loop's re-tests of (flags & 4) away, which the original keeps (compiler_rules.md "Wave 31 – known-value propagation / jump threading", L2/L3).
- before `unsigned int focus = g_tbFocus;`: the original loads g_tbFocus at entry, before the group test (named copy).

## TBButtonNearest (PINBALL 0x0043f9b0)
- before `unsigned int __fastcall TBButtonNearest(unsigned int group, int dx, int dy, unsigned int flags)`: the centre is a struct local (its fields get the last stack slots), h->x is read directly (an hx local flips the operand order of h->x + h->w).

## TBIButton::TBIButton (PINBALL 0x0043fb90)
- before `TBIButton::TBIButton(TBInterface* itf, int type, TBFile* file)`: only the m_frame sum and the colour loop regs differ. Replacing `m_dirty = 1` by a store of 1 to any field the file branch overwrites later (x, y, m_tabOrder) makes the rest of the function identical (equiv 0.982), so the original 0x34 store is probably spelled another way.

## TBClipTo
- before `static inline void TBClipTo(TBRect* c, TBRect* clip)`: an inline helper; the same code written in the caller evaluates the sums in another order.

## TBButtonRedrawRect (PINBALL 0x00440180)
- before `(*(TBBuffer* volatile*)&b->m_buffer)->GetClipRect(&clip);`: the original re-reads m_buffer after the clip zero stores (no CSE with the test); only a volatile read reproduces that so far (natural shape unknown, see BRIEF wave 15).

## TBIButton::GetColor (PINBALL 0x00440450)
- (compiler-generated 0x00440440) Empty virtual slot 8, Enable (inline in tbbutton.h; ICF-folded `ret 4`).

## TBIPushButton::TBIPushButton (PINBALL 0x00440500)
- before `TBIPushButton::TBIPushButton(TBInterface* itf, int type, TBFile* file) : TBIButton(itf, type, file)`: one `m_type = 0xc` after the switch (the compiler copies it into each case after register allocation); six source copies give `this` six refs and swap it with &m_push (esi/edi).
