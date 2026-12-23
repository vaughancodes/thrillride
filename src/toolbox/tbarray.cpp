// Out-of-line TBArray<char> members (the edit buttons' text buffer).
#include "toolbox/tbarray.h"

template <class T>
void TBArray<T>::Init(int blockSize)
{
    memset(this, 0, sizeof(*this));
    m_flags = 4;
    m_blockSize = blockSize;
}

template class TBArray<char>;
