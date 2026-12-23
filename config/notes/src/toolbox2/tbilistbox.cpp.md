# Matching notes: src/toolbox2/tbilistbox.cpp

Moved out of the source (decompilation notes, not the original developers' comments).
Addresses: config/symbols.csv.

## TBIListBox::TBIListBox (PINBALL 0x00453f90)
- before `#define TBARRAY_OUTLINE_INCDEC`: a separate translation unit in the original (its TBArray<TBListColumn> instantiations follow it at 0x455b10/0x455d40). TBArray::Increment/Decrement are called, not inlined, in this unit: TBARRAY_OUTLINE_INCDEC leaves only their declarations visible.

## TBIListBox::Reset (PINBALL 0x00454180)
- at `m_top = -1; }`: nested blocks for the original's store order

## TBIListBox::Update (PINBALL 0x004541f0)
- before `unsigned int TBIListBox::Update(unsigned int flags)`: wave 28: the release code is written twice (flags & 2 arm as the outer else, button-up arm inside), with both tests negated. The copies are cross-jumped after layout into the one block the original has, between the button test and the drag arm, and with them the col-first cursor test keeps source-order layout (one `||` release arm deferred the whole capture subtree, waves 24-26). Left: the original keeps 0 in ebx from entry (cmp eax,ebx / push ebx) and its TBArray index copies test the loaded value, not the copy. Wave 32: the two sounds take a named `snd` temp (GetColor is called before the pushes, BRIEF toolbox_b idiom; 0.851 -> 0.865).
- before `if (0) goto dragStart;`: dead edge (no code), found by tools/edgegrid.py: a back edge into the drag-start arm moves the drag arm's register allocation closer to the original (0.891 -> 0.908).
- before `if (g_tbCaptureItem)`: dead re-test of the just-stored global (wave 39, never taken, emits no code): its edge into the drag arm gives the original's head zero register (0.865 -> 0.891).

## TBIListBox::vDraw (PINBALL 0x004548b0)
- before `void TBIListBox::vDraw()`: the empty-clip early return (instead of falling through to the final store) makes the original push ebx/ebp/edi at entry. Aggregate `= {0, 0, 0, 0}` inits give the right registers (wave 18, 0.943 -> 0.989); left: the original stores clip's zeros before r's (clip declared first gives that order but the wrong registers), and m_drawn++'s scratch register (edx, orig ecx). Wave 22: the named `h` (style 0x10 test) fixes the add order.

## TBIListBox::OnFocus (PINBALL 0x00454d80)
- before `int TBIListBox::OnFocus(int flags)`: separate RECT zero stores and `return 0` (n is 0 there) give the edi zero register.
