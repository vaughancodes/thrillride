// pbpalglobal.cpp: a translation unit that only defines a global palette object (0x0047a8b0).
// Original name unknown (0x004180f0-0x00418140).
#include "pinball/pbdraw_tb.h"   // TBRect, TBBuffer + helper types, TBMemAlloc/TBAssert

// FUNCTION: PINBALL 0x004180f0
// SYMBOL: _$E6
// FUNCTION: PINBALL 0x00418100
// SYMBOL: _$E2
// FUNCTION: PINBALL 0x00418110
// SYMBOL: _$E5
// FUNCTION: PINBALL 0x00418120
// SYMBOL: _$E3
// A static class member (not a plain global): only those get the guard-bit atexit stub (0x418120)
// (see docs/agents/toolbox1.md). The owning class is unknown; the name is a guess.
class PBPalGlobal {
public:
    static TBPalette s_defaultPal;   // 0x0047a8b0
};
TBPalette PBPalGlobal::s_defaultPal(0, 0);
