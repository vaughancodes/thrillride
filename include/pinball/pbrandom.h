// pbrandom.h: the game's view of the Toolbox random generator g_random, called
// non-virtually (see include/toolbox/tbrandom.h for the real class).
#ifndef PINBALL_PBRANDOM_H
#define PINBALL_PBRANDOM_H

class TBRandom {                     // g_random
public:
    void Warmup(unsigned int n);
    unsigned int Rand(unsigned int n);   // 0..n-1
    unsigned int Next();             // TBRandomAdditive::Next
    int Range(int lo, int hi);
};
extern TBRandom g_random;

#endif
