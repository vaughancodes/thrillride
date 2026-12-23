// TBResource as the game code sees it: the same class as include/toolbox/tbresource.h (vtable
// size 0x18) minus the static list head.
#ifndef PINBALL_TBRESOURCE_H
#define PINBALL_TBRESOURCE_H

#include <string.h>

class TBResource {
public:
    TBResource() { memset(&m_next, 0, 5 * sizeof(int)); }
    ~TBResource() {}
    virtual bool Remove();                               // 0: drop a reference, delete at 0

    bool Add(const char* filename);
    int AddRef(int delta);
    const char* GetPath();
    static TBResource* __fastcall Find(const char* filename);
    TBResource* IsRegistered();

    TBResource* m_next;  // +0x04
    int m_refCount;      // +0x08
    int m_locked;        // +0x0c
    int m_name;          // +0x10 atom in table 0x5fc4
    int m_dir;           // +0x14 atom in table 0x5fc3
};

#endif
