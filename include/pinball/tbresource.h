// TBResource as the game code sees it: the same class as include/toolbox/tbresource.h (vtable
// 0x467720, size 0x18) minus the static list head. DECOMP: a static data member declaration bumps
// MSVC's $E counter, and the game TUs' static-initializer symbols ($E2.. in pbdraw, pbpalglobal,
// pbscore) only match without it, so the game was built against a header that did not declare
// it, while the Toolbox TUs' numbering needs it.
#ifndef PINBALL_TBRESOURCE_H
#define PINBALL_TBRESOURCE_H

#include <string.h>

class TBResource {
public:
    TBResource() { memset(&m_next, 0, 5 * sizeof(int)); }
    ~TBResource() {}
    virtual bool Remove();                               // 0  0x0043ee20: drop a reference, delete at 0

    bool Add(const char* filename);                      // 0x0043ed90
    int AddRef(int delta);                               // 0x0043eef0
    const char* GetPath();                               // 0x0043ef10
    static TBResource* __fastcall Find(const char* filename); // 0x0043ef60
    TBResource* IsRegistered();                          // 0x0043efc0

    TBResource* m_next;  // +0x04
    int m_refCount;      // +0x08
    int m_locked;        // +0x0c
    int m_name;          // +0x10 atom in table 0x5fc4
    int m_dir;           // +0x14 atom in table 0x5fc3
};

#endif
