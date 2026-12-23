#ifndef TBRANDOM2_H
#define TBRANDOM2_H

#include "toolbox/tbrandom.h"

extern "C" int TBMulDiv(int a, int b, int c);                            // asm
extern "C" unsigned int TBMulDivU(unsigned int a, unsigned int b, unsigned int c);  // asm

// Park-Miller "minimal standard" multiplicative generator.
class TBRandomMultiplitive : public TBRandom {
public:
    virtual void Seed();
    virtual void Warmup(unsigned int n);   // sets the seed
    virtual unsigned int Range(unsigned int lo, unsigned int hi);
    virtual unsigned int Rand(unsigned int n);
    virtual unsigned int Next();
    virtual float NextFloat();
    virtual int Chance(int num, unsigned int den);
    int m_seed;  // +0x04
};

#endif
