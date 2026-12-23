// pbpalglobal.cpp: a translation unit that only defines a global palette object (PBPalGlobal::s_defaultPal).
// Original name unknown.
#include "pinball/pbdraw_tb.h"   // TBRect, TBBuffer + helper types, TBMemAlloc/TBAssert

// A static class member (not a plain global): only those get the guard-bit atexit stub
// (see docs/agents/toolbox1.md). The owning class is unknown; the name is a guess.
class PBPalGlobal {
public:
    static TBPalette s_defaultPal;
};
TBPalette PBPalGlobal::s_defaultPal(0, 0);
