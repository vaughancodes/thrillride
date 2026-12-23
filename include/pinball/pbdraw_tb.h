// Toolbox (TB*) declarations used by pbanim/pbdraw. Names are provisional (no symbols in the
// binary); addresses are given so other packages can unify them later.
#ifndef PBDRAW_TB_H
#define PBDRAW_TB_H

#include <string.h>

// The game is compiled as if with /Gr: free functions are __fastcall. Function pointers that are
// called with caller cleanup are explicitly __cdecl.

#include "toolbox/tbstring.h"   // TBMemAlloc (flags&1 = zeroed), TBMemFree
// TBAssert  (cond, fatal, file, line, message)
void __fastcall TBAssert(bool cond, bool fatal, const char* file, int line, const char* msg);
// TBSetLoadFlag  returns previous value
int __fastcall TBSetLoadFlag(int flag);

#define PB_ASSERT(c, msg) TBAssert((c) != 0, 1, __FILE__, __LINE__, msg)

#include "pinball/tbrect.h"

#include "pinball/tbanim.h"         // TBAnim, TBLoadAnim

#endif

#ifndef PBDRAW_TB_H_2
#define PBDRAW_TB_H_2

// Toolbox drawing buffer: see tbbuffer.h (implementation).
#include "pinball/tbbuffer.h"
#include "pinball/tbbuffer_types.h"

#include "pinball/tbbitmap.h"     // TBBitmap, TBBitmapTable

#endif
