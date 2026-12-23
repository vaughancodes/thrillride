// TBStream: Toolbox byte stream interface (slot 0 Read, slot 1 Write). Shared by pbcore.h and pbsys.h.
#ifndef PINBALL_TBSTREAM_H
#define PINBALL_TBSTREAM_H

class TBStream {
public:
    virtual int Read(void* buf, int size) = 0;
    virtual int Write(const void* buf, int size) = 0;
};

#endif
