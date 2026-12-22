// Out-of-line TBArray<char> members (the edit buttons' text buffer).
#include "toolbox/tbarray.h"

template <class T>
void TBArray<T>::Init(int blockSize)
{
    memset(this, 0, sizeof(*this));
    m_flags = 4;
    m_blockSize = blockSize;
}

// The bodies are the inline ones in tbarray.h; the explicit instantiation at the bottom emits
// the TBArray<char> copies the binary has out of line.
// FUNCTION: PINBALL 0x0043df10
// SYMBOL: ?Resize@?$TBArray@D@@QAE_NH@Z

// FUNCTION: PINBALL 0x0043e0f0
// SYMBOL: ?Init@?$TBArray@D@@QAEXH@Z

// FUNCTION: PINBALL 0x0043e110
// SYMBOL: ?Reset@?$TBArray@D@@QAEXXZ

// FUNCTION: PINBALL 0x0043e1f0
// SYMBOL: ?Decrement@?$TBArray@D@@QAEXXZ

// FUNCTION: PINBALL 0x0043e240
// SYMBOL: ?Clear@?$TBArray@D@@QAEXXZ

template class TBArray<char>;
