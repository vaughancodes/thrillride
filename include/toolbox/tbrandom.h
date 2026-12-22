// Toolbox random number generator (lagged Fibonacci, 56-entry table).
#ifndef TOOLBOX_TBRANDOM_H
#define TOOLBOX_TBRANDOM_H

// vtable 0x467670 (abstract)
class TBRandom {
public:
    virtual ~TBRandom() {}                                  // 0  0x4335e0
    virtual void Seed() {}                                  // 1
    virtual void Warmup(unsigned int n);                    // 2  0x433410
    virtual unsigned int Range(unsigned int lo, unsigned int hi); // 3 0x433470
    virtual unsigned int Rand(unsigned int n);              // 4  0x433440 (0..n-1)
    virtual unsigned int Next() = 0;                        // 5
    virtual float NextFloat() = 0;                          // 6
    virtual int Chance(int num, unsigned int den);         // 7  0x4334a0
};

// vtable 0x467740, size 0xec. Global instance at 0x489a18.
class TBRandomAdditive : public TBRandom {
public:
    TBRandomAdditive() { m_j = -1; m_k = -1; }
    virtual void Seed();                                    // 1  0x4334d0
    virtual unsigned int Range(unsigned int lo, unsigned int hi); // 3 0x4335c0
    virtual unsigned int Rand(unsigned int n);              // 4  0x4335b0
    virtual unsigned int Next();                            // 5  0x433500
    virtual float NextFloat();                              // 6  0x433580

    int m_table[56];  // +0x04
    int m_j;          // +0xe4
    int m_k;          // +0xe8
};

extern TBRandomAdditive g_random;

#endif
