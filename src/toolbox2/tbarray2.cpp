#include "toolbox2/tbarray2.h"

// Out-of-line TBArray<T> members for the list-box element types (TBListString rows of
// TBIStringListBox, TBListColumn columns of TBIListBox). The bodies are the template in
// toolbox2/tbarray2.h; the explicit instantiations below emit them.

template class TBArray<TBListString>;
template class TBArray<TBListColumn>;
