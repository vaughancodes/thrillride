// TBRandomMultiplitive: Lehmer generator mod 2^31-1. Each Next() applies two multiplies
// (24112 then 26143, product 630360016) with the 16-bit split trick so nothing overflows
// 32 bits. Seed is always kept in [1, 2^31-2].
#include "toolbox2/tbrandom2.h"

// FUNCTION: PINBALL 0x0044d560
void TBRandomMultiplitive::Seed()
{
    m_seed = 0x759dc150;
}

// One step of x = x * 630360016 mod (2^31 - 1), done as two partial multiplies. Returns the new seed.
// FUNCTION: PINBALL 0x0044d570
unsigned int TBRandomMultiplitive::Next()
{
    int lo, hi, s;
    lo = (m_seed & 0xffff) * 0x5e30;   // 0x5e30 = 24112
    hi = (m_seed >> 16) * 0x5e30 + (lo >> 16);
    s = ((hi & 0x7fff) << 16) + (hi >> 15) + (lo & 0xffff) - 0x7fffffff;
    if (s < 0)
        s += 0x7fffffff;
    lo = (s & 0xffff) * 0x661f;        // 0x661f = 26143
    hi = (s >> 16) * 0x661f + (lo >> 16);
    s = ((hi & 0x7fff) << 16) + (hi >> 15) + (lo & 0xffff) - 0x7fffffff;
    if (s < 0)
        s += 0x7fffffff;
    m_seed = s;
    return s;
}

// Sets the seed to n, clamped to [1, 0x7ffffffe] (0 and 2^31-1 are fixed points).
// FUNCTION: PINBALL 0x0044d640
void TBRandomMultiplitive::Warmup(unsigned int n)
{
    int s = n;
    m_seed = s;
    if (s <= 1)
        s = 1;
    m_seed = s;
    if (s >= 0x7fffffff)
        s = 0x7ffffffe;
    m_seed = s;
}

// Uniform integer in [0, n).
// FUNCTION: PINBALL 0x0044d670
unsigned int TBRandomMultiplitive::Rand(unsigned int n)
{
    return TBMulDivU(Next(), n, 0x7fffffff);
}

// Uniform integer in [lo, hi] inclusive; returns lo if the range is empty.
// FUNCTION: PINBALL 0x0044d690
unsigned int TBRandomMultiplitive::Range(unsigned int lo, unsigned int hi)
{
    int n = hi - lo + 1;
    if (n <= 0)
        return lo;
    return TBMulDivU(Next(), n, 0x7fffffff) + lo;
}

// True with probability num/den (false if den is 0).
// FUNCTION: PINBALL 0x0044d6c0
int TBRandomMultiplitive::Chance(int num, unsigned int den)
{
    if (den)
        return Rand(den) < (unsigned int)num;
    return 0;
}

// Float in (0, 1): top 23 bits of the seed made odd, over 2^24, so never exactly 0 or 1.
// FUNCTION: PINBALL 0x0044d6e0
float TBRandomMultiplitive::NextFloat()
{
    return (float)((double)((Next() >> 8) * 2 + 1) * (1.0 / 16777216.0));
}
