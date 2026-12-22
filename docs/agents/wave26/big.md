# Wave 26 – big structural rewrites

Owned files (touch nothing else): src/toolbox2/tbspans.cpp, src/toolbox2/tbilistbox.cpp

These score low because the source STRUCTURE differs from the original (block sizes / layout differ by
hundreds of bytes), not because of register choice. Re-derive them from the original disassembly
(tools/diff.py --orig, build/ghidra_c/Pinball/<addr>.c) block by block: find which blocks are missing,
extra, merged or split, and rewrite the source structure to match; then apply the compiler rules. A large
score gain without a match is a good result. vDraw (equiv) shares tbilistbox.cpp: keep it at >= HEAD.

file addr score status name:

    src/toolbox2/tbspans.cpp 0x00447180 0.865 wip TBBuffer::DrawSpans
    src/toolbox2/tbilistbox.cpp 0x004548b0 0.991 equiv TBIListBox::vDraw
    src/toolbox2/tbilistbox.cpp 0x004541f0 0.838 wip TBIListBox::Update
