// TBText: string-table resource, loaded from a text file or a resource DLL.
#ifndef TOOLBOX_TBTEXT_H
#define TOOLBOX_TBTEXT_H

#include <windows.h>
#include "toolbox/tbresource.h"

// vtable 0x467784, size 0x34. Kept in its own list (s_head 0x48a5c4, link m_nextText).
class TBText : public TBResource {
public:
    TBText();                                   // 0x437070
    ~TBText();                                  // 0x4370b0
    virtual bool Remove();                      // 0 0x437370
    static TBText* __fastcall Load(int id, const char* name, unsigned int flags); // 0x437100

    TBText* m_nextText;   // +0x18
    char* m_data;         // +0x1c
    char** m_strings;     // +0x20
    int m_id;             // +0x24
    int m_count;          // +0x28
    unsigned int m_flags; // +0x2c
    HMODULE m_module;     // +0x30

    static TBText* s_head;  // 0x48a5c4
};

#endif
