// pbrandom.h: the game's view of the Toolbox random generator g_random (0x00489a18), called
// non-virtually (see include/toolbox/tbrandom.h for the real class).
#ifndef PINBALL_PBRANDOM_H
#define PINBALL_PBRANDOM_H

class TBRandom {                     // g_489a18
public:
    unsigned int Next(int range);    // 0x00433440 (TBRandom::Rand)
    unsigned short NextShort();      // 0x00433500
    int Range(int lo, int hi);       // 0x00433470
};
extern TBRandom g_random;            // 0x00489a18

#endif
