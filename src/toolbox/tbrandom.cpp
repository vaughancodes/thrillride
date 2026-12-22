// Toolbox random numbers. TBRandom is the abstract interface (Next() gives a 16-bit value,
// the helpers below build ranges and odds on top of it); TBRandomAdditive is an additive
// lagged-Fibonacci generator over a 56-entry table (lags 24/55). g_random is the shared one.
#include <string.h>
#include "toolbox/tbrandom.h"

// Initial table contents; Seed() copies these in, so every run starts from the same sequence
// unless the caller warms it up first.
static const int s_seedTable[56] = {
    56611, 38195, 62413, 19394, 63458, 41695, 43632, 24746, 5195, 35144, 6442, 27405, 40459, 64497,
    34311, 18013, 60148, 27133, 27716, 6951, 56177, 58255, 43956, 56391, 4062, 19854, 64637, 36152,
    22856, 58223, 43554, 12070, 17402, 46501, 8427, 60805, 62915, 33183, 11676, 45677, 59691, 38869,
    15777, 35309, 58356, 29877, 44, 54111, 15112, 3573, 62078, 49776, 9609, 11915, 25426, 55853,
};

// DECOMP: dynamic initializer of g_random: $E4 calls $E1 (construct) and $E3 (atexit($E2)).
// FUNCTION: PINBALL 0x004333c0
// SYMBOL: _$E4
// FUNCTION: PINBALL 0x004333d0
// SYMBOL: _$E1
// FUNCTION: PINBALL 0x004333f0
// SYMBOL: _$E3
// FUNCTION: PINBALL 0x00433400
// SYMBOL: _$E2
TBRandomAdditive g_random;

// Throw away (n % 10000) values, e.g. with a time-based n to vary the sequence.
// FUNCTION: PINBALL 0x00433410
void TBRandom::Warmup(unsigned int n)
{
    unsigned int i = n % 10000;
    while (i--)
        Next();
}

// Uniform value in [0, n); 0 when n is 0.
// FUNCTION: PINBALL 0x00433440
unsigned int TBRandom::Rand(unsigned int n)
{
    return (unsigned short)(n ? Next() % n : 0);
}

// Uniform value in [lo, hi] inclusive; lo if the range is empty.
// FUNCTION: PINBALL 0x00433470
unsigned int TBRandom::Range(unsigned int lo, unsigned int hi)
{
    if (lo >= hi)
        return lo;
    return Rand(hi - lo + 1) + lo;
}

// True with probability num/den (compared against the 16-bit Next()).
// FUNCTION: PINBALL 0x004334a0
int TBRandom::Chance(int num, unsigned int den)
{
    if (den)
        return Next() < (unsigned int)(num << 16) / den;
    return 0;
}

// FUNCTION: PINBALL 0x004334d0
void TBRandomAdditive::Seed()
{
    memcpy(m_table, s_seedTable, sizeof(m_table));
    m_j = 24;
    m_k = 55;
}

// FUNCTION: PINBALL 0x00433500
unsigned int TBRandomAdditive::Next()
{
    if (m_j < 0 || m_k < 0)
        Seed();
    m_table[m_k] += m_table[m_j];       // x[n] = x[n-55] + x[n-24], indices wrap at 56
    unsigned short r = (unsigned short)m_table[m_k++];
    if (m_k == 56)
        m_k = 0;
    if (++m_j == 56)
        m_j = 0;
    return r;
}

// FUNCTION: PINBALL 0x00433580
float TBRandomAdditive::NextFloat()
{
    return (float)Next() * (1.0f / 65535.0f);   // 0.0 .. 1.0 inclusive
}

// FUNCTION: PINBALL 0x004335b0
unsigned int TBRandomAdditive::Rand(unsigned int n)
{
    return TBRandom::Rand(n);
}

// FUNCTION: PINBALL 0x004335c0
unsigned int TBRandomAdditive::Range(unsigned int lo, unsigned int hi)
{
    return TBRandom::Range(lo, hi);
}

// DECOMP: scalar deleting destructor (TBRandomAdditive's is identical and folded into it).
// FUNCTION: PINBALL 0x004335e0
// SYMBOL: ??_GTBRandom@@UAEPAXI@Z
