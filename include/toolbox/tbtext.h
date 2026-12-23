// TBText: string-table resource, loaded from a text file or a resource DLL.
#ifndef TOOLBOX_TBTEXT_H
#define TOOLBOX_TBTEXT_H

#include <windows.h>
#include "toolbox/tbresource.h"

// size 0x34. Kept in its own list (s_head, link m_nextText).
class TBText : public TBResource {
public:
    TBText();
    ~TBText();
    virtual bool Remove();                      // 0
    static TBText* __fastcall Load(int id, const char* name, unsigned int flags);

    TBText* m_nextText;   // +0x18
    char* m_data;         // +0x1c
    char** m_strings;     // +0x20
    int m_id;             // +0x24
    int m_count;          // +0x28
    unsigned int m_flags; // +0x2c
    HMODULE m_module;     // +0x30

    static TBText* s_head;
};

#endif
