# Matching notes: src/toolbox/tbinterface.cpp

Moved out of the source (decompilation notes, not the original developers' comments).
Addresses: config/symbols.csv.

## TBInterface::TBInterface (PINBALL 0x00438ab0)
- address comment removed (0x004391a0): `// TBInterface: loads a set of buttons from an "ITF" chunk file (0x438ab0-0x4391a0).`
- address comment removed (0x00467a9c): `class TBIWinEditButton : public TBIButton {      // vtable 0x467a9c (toolbox2)`
- address comment removed (0x00467ad4): `class TBIScrollBar : public TBIButton {          // vtable 0x467ad4 (toolbox2)`
- address comment removed (0x00467918): `// vtable 0x467918`
- address comment removed (0x004678e4, 0x004678cc): `// vtables 0x4678e4 / 0x4678cc, size 0x11c (toolbox1 F4)`
- address comment removed (0x0043a660): `~TBIEditButton();                                             // 0x43a660`
- address comment removed (0x004677dc, 0x004677c4): `// vtables 0x4677dc / 0x4677c4`

## (file scope)
- scalar deleting destructor of TBITextBox (implicit ~TBITextBox -> ~TBIEditButton), emitted here because CreateButton news a TBITextBox.
