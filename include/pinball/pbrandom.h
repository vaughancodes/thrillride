// pbrandom.h: the game's view of the Toolbox random generator g_random (0x00489a18), called
// non-virtually (see include/toolbox/tbrandom.h for the real class).
#ifndef PINBALL_PBRANDOM_H
#define PINBALL_PBRANDOM_H

class TBRandom {                     // g_random
public:
    void Warmup(unsigned int n);     // 0x00433410
    unsigned int Rand(unsigned int n);   // 0x00433440 0..n-1
    unsigned int Next();             // 0x00433500 (TBRandomAdditive::Next)
    int Range(int lo, int hi);       // 0x00433470
};
extern TBRandom g_random;            // 0x00489a18

#endif
