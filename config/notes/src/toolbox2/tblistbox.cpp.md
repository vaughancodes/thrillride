# Matching notes: src/toolbox2/tblistbox.cpp

Moved out of the source (decompilation notes, not the original developers' comments).
Addresses: config/symbols.csv.

## TBIStringListBox::TBIStringListBox (PINBALL 0x00451fe0)
- address comment removed (0x004668ac): `// vtable 0x004668ac (toolbox1's TBFontTextControl).`

## SetListColor
- address comment removed (0x00453e60): `// TBArray<TBListString>::Decrement (0x453e60) out of line here, as in the original (Reset and`

## TBIStringListBox::Init (PINBALL 0x00452460)
- before `void TBIStringListBox::Init()`: the setter calls are needed for the inlining decision above (fewer than six inline calls after Clear inline Decrement); the m_style update last gives the store order.

## TBIStringListBox::InsertString (PINBALL 0x00452b90)
- at `e.flags = 0;`: redundant, but it is what keeps the flags/text/data zero stores

## TBIStringListBox::DrawItem (PINBALL 0x004535b0)
- before `bool TBIStringListBox::DrawItem(int i, int x, int y, unsigned int state)`: wave 18 (0.774 -> 0.944): cx is the dead parameter x (the original keeps it in x's stack slot), tf is masked to 0x81 right after the flag change, and the r/clip field store orders plus the `(void)y;` come from permute --regs. Wave 21 (0.944 -> 0.961): the colour pair is picked by a struct copy (`col = m_focusColor;`), so the fg == -1 tests are not CSE'd with the case loads: they compare memory and -1 goes to ebx (compiler_rules C2). Left: the bg/fg load order in the cases (orig loads bg first), r store order, the tf copy register. Wave 22: r in its own block shares the i == -2 line's stack slot as in the original. Wave 24 (0.972 -> 0.976): th/ty locals for m_text->m_h/m_y give the original's r block (m_text loaded first, stores y, w, h, x). Left: the case copies load bg before fg in the original (struct copy order), and `lea ebp,[ecx+edx]` operand order in the inlined TBIClipRect. Wave 26 (0.976 -> 0.981): per-field case reads, bg first, fg through a volatile read (no CSE with the fg == -1 tests, which stay memory compares against ebx = -1). Left: the lea only. Wave 28 (0.981 -> match): `(void)cr.m_x;` after the first column's `cr = clip` copy (an early reference to m_x) gives `lea ebp,[m_w + m_x]` in the inlined TBIClipRect; the old `(void)clip.m_w;` stand-in is then unnecessary.
- before `int bg, fg;`: stand-in (wave 26): the original reads each pair bg first, and its fg read is not CSE'd with the fg == -1 test above; only a volatile read reproduces that so far.
- at `(void)cr.m_x;`: stand-in (wave 28): early reference ranks m_w first in the w + x clip sum
