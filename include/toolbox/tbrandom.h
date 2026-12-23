// Toolbox random number generator (lagged Fibonacci, 56-entry table).
#ifndef TOOLBOX_TBRANDOM_H
#define TOOLBOX_TBRANDOM_H

// abstract
class TBRandom {
public:
    virtual ~TBRandom() {}                                  // 0
    virtual void Seed() {}                                  // 1
    virtual void Warmup(unsigned int n);                    // 2
    virtual unsigned int Range(unsigned int lo, unsigned int hi); // 3
    virtual unsigned int Rand(unsigned int n);              // 4 (0..n-1)
    virtual unsigned int Next() = 0;                        // 5
    virtual float NextFloat() = 0;                          // 6
    virtual int Chance(int num, unsigned int den);         // 7
};

// size 0xec. Global instance at g_random.
class TBRandomAdditive : public TBRandom {
public:
    TBRandomAdditive() { m_j = -1; m_k = -1; }
    virtual void Seed();                                    // 1
    virtual unsigned int Range(unsigned int lo, unsigned int hi); // 3
    virtual unsigned int Rand(unsigned int n);              // 4
    virtual unsigned int Next();                            // 5
    virtual float NextFloat();                              // 6

    int m_table[56];  // +0x04
    int m_j;          // +0xe4
    int m_k;          // +0xe8
};

extern TBRandomAdditive g_random;

#endif
