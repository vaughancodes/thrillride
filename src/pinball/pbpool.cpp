// pbpool.cpp: a translation unit that only defines a global 128 KB memory pool (0x0047b0e8).
// Original name unknown (0x00418140-0x00418190). pbtimer.cpp frees the block (g_47b100).
#include "pinball/pbdraw_tb.h"

struct PBPool                   // 0x1c bytes
{
    int f00, f04;
    int f08, f0c;               // both start at 0x800; unknown
    int f10;
    char* cur;                  // 0x14
    char* base;                 // 0x18 (0x0047b100)
    PBPool()
    {
        base = (char*)TBAlloc(0x20000, 1);
        f04 = 0;
        f00 = 0;
        f08 = 0x800;
        f0c = 0x800;
        f10 = 0;
        cur = base;
    }
};

// Compiler-generated dynamic initialiser for g_pool: a jmp thunk, then the inlined ctor.
// FUNCTION: PINBALL 0x00418140
// SYMBOL: _$E2
// FUNCTION: PINBALL 0x00418150
// SYMBOL: _$E1
PBPool g_pool;                  // 0x0047b0e8
