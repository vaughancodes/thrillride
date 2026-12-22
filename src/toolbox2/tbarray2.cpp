#include "toolbox2/tbarray2.h"

// Out-of-line TBArray<T> members for the list-box element types (TBListString rows of
// TBIStringListBox, TBListColumn columns of TBIListBox). The bodies are the template in
// toolbox2/tbarray2.h; the explicit instantiations below emit them.

// FUNCTION: PINBALL 0x00453c60
// SYMBOL: ?Resize@?$TBArray@UTBListColumn@@@@QAE_NH@Z

// FUNCTION: PINBALL 0x00453e60
// SYMBOL: ?Decrement@?$TBArray@UTBListString@@@@QAEXXZ

// FUNCTION: PINBALL 0x00453ec0
// SYMBOL: ?Clear@?$TBArray@UTBListColumn@@@@QAEXXZ

// FUNCTION: PINBALL 0x00455b10
// SYMBOL: ?Increment@?$TBArray@UTBListColumn@@@@QAEXXZ

// FUNCTION: PINBALL 0x00455d40
// SYMBOL: ?Decrement@?$TBArray@UTBListColumn@@@@QAEXXZ

template class TBArray<TBListString>;
template class TBArray<TBListColumn>;
