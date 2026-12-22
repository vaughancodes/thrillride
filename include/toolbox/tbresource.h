// TBResource: ref-counted, named resource kept in a global singly linked list.
#ifndef TOOLBOX_TBRESOURCE_H
#define TOOLBOX_TBRESOURCE_H

#include <string.h>

// vtable 0x467720, size 0x18
class TBResource {
public:
    TBResource() { memset(&m_next, 0, 5 * sizeof(int)); }
    ~TBResource() {}
    virtual bool Remove();                               // 0  0x43ee20

    bool Add(const char* filename);                      // 0x43ed90
    int AddRef(int delta);                               // 0x43eef0
    const char* GetPath();                               // 0x43ef10
    static TBResource* __fastcall Find(const char* filename); // 0x43ef60
    TBResource* IsRegistered();                          // 0x43efc0

    TBResource* m_next;  // +0x04
    int m_refCount;      // +0x08
    int m_locked;        // +0x0c
    int m_name;          // +0x10 atom in table 0x5fc4
    int m_dir;           // +0x14 atom in table 0x5fc3

    static TBResource* s_head;  // 0x48b2d8
};

#endif
