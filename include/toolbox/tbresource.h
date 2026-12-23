// TBResource: ref-counted, named resource kept in a global singly linked list.
#ifndef TOOLBOX_TBRESOURCE_H
#define TOOLBOX_TBRESOURCE_H

#include <string.h>

// size 0x18
class TBResource {
public:
    TBResource() { memset(&m_next, 0, 5 * sizeof(int)); }
    ~TBResource() {}
    virtual bool Remove();                               // 0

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

    static TBResource* s_head;
};

#endif
