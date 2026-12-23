# Matching notes: src/toolbox2/tblayout.cpp

Moved out of the source (decompilation notes, not the original developers' comments).
Addresses: config/symbols.csv.

## TBTextLayout::TBTextLayout (PINBALL 0x00456490)
- before `class TBTextLayoutCache {`: A static class member, not a plain global: only those get the guard-bit atexit stub (0x456470). The owning class is unknown; the $E numbers below are this file's, not the original's.
- before `TBTextLayout::TBTextLayout(TBTextControl* ctl, bool force)`: memset, not three field stores: it keeps ecx = this for the stores and the call.
