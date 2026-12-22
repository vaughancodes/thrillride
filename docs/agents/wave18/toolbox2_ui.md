# Wave 18 – toolbox2_ui

Owned files (touch nothing else): src/toolbox2/tbbmptext.cpp, src/toolbox2/tbedit.cpp, src/toolbox2/tbilistbox.cpp, src/toolbox2/tblayout.cpp, src/toolbox2/tblistbox.cpp, src/toolbox2/tbscroll.cpp

file addr score status name (closest first); "permuter dist a -> b" = wave-18 --regs pass improved the
function (lower = closer); its best variant is build/permute/<MOD>_<addr>.best.cpp:

    src/toolbox2/tbilistbox.cpp 0x004548b0 0.943 equiv TBIListBox::vDraw   permuter dist 57.12 -> 57.12
    src/toolbox2/tblayout.cpp 0x004564c0 0.939 wip TBTextLayout::Compute   permuter dist 61.05 -> 57.85
    src/toolbox2/tbscroll.cpp 0x00450b60 0.930 wip TBIScrollBar::Handle   permuter dist 70.11 -> 61.80
    src/toolbox2/tbedit.cpp 0x0044f780 0.904 wip TBEditNotify   permuter dist 96.68 -> 96.68
    src/toolbox2/tbbmptext.cpp 0x00456280 0.848 wip TBBitmapTextControl::DrawString   permuter dist 152.85 -> 146.13
    src/toolbox2/tblistbox.cpp 0x004535b0 0.774 wip TBIStringListBox::DrawItem   permuter dist 226.68 -> 75.98
    src/toolbox2/tbilistbox.cpp 0x004541f0 0.672 wip TBIListBox::Update   permuter dist 328.87 -> 309.55
    src/toolbox2/tblistbox.cpp 0x00452460 0.415 wip TBIStringListBox::Init   permuter dist 586.65 -> 586.65
