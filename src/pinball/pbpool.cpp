// pbpool.cpp: a translation unit that only defines a global 128 KB memory pool (0x0047b0e8).
// Original name unknown (0x00418140-0x00418190). pbtimer.cpp frees the block (g_poolBuffer).
#include "pinball/pbdraw_tb.h"

struct PBPool                   // 0x1c bytes
{
    int firstRow, rowCount;     // span rows (tbbuffer_draw.cpp rasterizers)
    int capacity, remaining;    // both start at 0x800
    int unused;                 // zeroed, never read
    char* cur;                  // 0x14
    char* base;                 // 0x18 (0x0047b100)
    PBPool()
    {
        base = (char*)TBMemAlloc(0x20000, 1);
        rowCount = 0;
        firstRow = 0;
        capacity = 0x800;
        remaining = 0x800;
        unused = 0;
        cur = base;
    }
};

// Compiler-generated dynamic initialiser for g_pool: a jmp thunk, then the inlined ctor.
// FUNCTION: PINBALL 0x00418140
// SYMBOL: _$E2
// FUNCTION: PINBALL 0x00418150
// SYMBOL: _$E1
PBPool g_pool;                  // 0x0047b0e8
