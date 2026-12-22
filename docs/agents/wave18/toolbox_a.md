# Wave 18 – toolbox_a

Owned files (touch nothing else): src/toolbox/tbanim.cpp, src/toolbox/tbdirty.cpp, src/toolbox/tbfile.cpp, src/toolbox/tbfont.cpp, src/toolbox/tbmsg.cpp, src/toolbox/tbwindow.cpp

file addr score status name (closest first); "permuter dist a -> b" = wave-18 --regs pass improved the
function (lower = closer); its best variant is build/permute/<MOD>_<addr>.best.cpp:

    src/toolbox/tbanim.cpp 0x00431af0 0.961 wip TBAnim::DrawFrame   permuter dist 38.67 -> 38.67
    src/toolbox/tbdirty.cpp 0x004422e0 0.957 wip TBDirty::AddLine   permuter dist 43.35 -> 43.35
    src/toolbox/tbfont.cpp 0x00436200 0.948 wip TBFont::DrawString   permuter dist 52.00 -> 50.44
    src/toolbox/tbfile.cpp 0x00432450 0.945 wip TBVolume::Hash   permuter dist 55.09 -> 55.09
    src/toolbox/tbwindow.cpp 0x00434100 0.923 wip TBParentWndProc   permuter dist 76.79 -> 76.79
    src/toolbox/tbfile.cpp 0x00433010 0.897 wip TBFile::FindFile   permuter dist 103.92 -> 103.92
    src/toolbox/tbmsg.cpp 0x00437440 0.804 wip TBStrings::Get   permuter dist 196.88 -> 196.88
