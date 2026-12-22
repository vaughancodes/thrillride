#ifndef TBTIMER_H
#define TBTIMER_H

// Millisecond timer that ignores time spent paused or in long stalls (vtable 0x004678a8).
class TBTimer {
public:
    TBTimer(unsigned int max, unsigned char autoReset);
    ~TBTimer() {}
    virtual unsigned int Get(int reset);   // reset: -1 = use m_autoReset
    virtual unsigned int Adjust(int ms);

    unsigned int m_start;      // +0x04
    unsigned int m_max;        // +0x08
    unsigned int m_autoReset;  // +0x0c
};

// Counts down from m_max (vtable 0x0046789c).
class TBCountDownTimer : public TBTimer {
public:
    TBCountDownTimer(unsigned int max) : TBTimer(max, 0) { m_autoReset = (unsigned int)-1; }
    virtual unsigned int Get(int reset);
    virtual unsigned int Adjust(int ms);
};

#endif
