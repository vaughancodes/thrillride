// TBText: string tables. A table is either a resource module (.dll/.exe, strings fetched
// with LoadString on demand) or a text file read whole and split into one string per line.
// Loaded tables are shared through the TBResource name list and also kept on their own list.
#include "toolbox/tbtext.h"
#include "toolbox/tbstring.h"
#include "toolbox/tbbfile.h"

TBText* TBText::s_head;

// FUNCTION: PINBALL 0x00437070
TBText::TBText()
{
    memset(&m_nextText, 0, 7 * sizeof(int));
    m_nextText = s_head;
    s_head = this;
}

// FUNCTION: PINBALL 0x004370b0
TBText::~TBText()
{
    if (s_head == this) {
        s_head = m_nextText;
        return;
    }
    TBText* p = s_head;
    while (p && p->m_nextText != this)
        p = p->m_nextText;
    if (p)
        p->m_nextText = m_nextText;
}

// Loads string table `id` from a resource DLL/EXE (strings via LoadString) or a text file
// (lines become strings; \\n / \\r escapes unless flags & 1).
// FUNCTION: PINBALL 0x00437100
TBText* __fastcall TBText::Load(int id, const char* name, unsigned int flags)
{
    HMODULE module = 0;
    TBBFile f;
    TBText* t = dynamic_cast<TBText*>(TBResource::Find(name));
    if (t) {
        t->AddRef(1);
        return t;
    }
    char* ext = TBStrRChr((char*)name, '.');
    if (!TBStrICmp(ext, ".dll") || !TBStrICmp(ext, ".exe"))
        module = LoadLibraryA(name);
    if (!module && !f.Open(name, "rb"))
        return 0;
    t = new TBText;
    if (!t) {
        if (module)
            FreeLibrary(module);
        return 0;
    }
    t->Add(name);
    t->m_id = id;           // caller's table id
    t->m_flags = flags;
    if (module) {
        t->m_module = module;
        return t;
    }
    f.Seek(0, 2);
    unsigned int size = f.Tell();
    t->m_data = (char*)TBMemAlloc(size, 0);
    if (!t->m_data) {
        t->Remove();
        return 0;
    }
    f.Seek(0, 0);
    f.TBFile::Read(t->m_data, size);
    f.Close();
    char* d = t->m_data;
    char* s = d;
    // Compact in place: CR ends a string (written as 0), LF is dropped, "\r"/"\n" become a
    // newline, backslash-CR continues the line, any other "\x" keeps x.
    while (s < t->m_data + size) {
        int c = *s++;
        if (c == '\\') {
            if (!(flags & 1)) {
                c = *s++;
                if (c == '\r')
                    continue;
                if (c == 'r' || c == 'n')
                    c = '\n';
            }
        } else if (c == '\r') {
            *d++ = 0;
            continue;
        } else if (c == '\n') {
            continue;
        }
        *d++ = c;
    }
    if (d < s) {            // zero the slack left by the compaction
        unsigned int n = s - d;
        memset(d, 0, n);
        size -= n;
    }
    t->m_count = 0;
    char* p;
    char* end = t->m_data + size;
    for (p = t->m_data; p < end;)
        t->m_count += *p++ == 0 ? 1 : 0;
    t->m_strings = (char**)TBMemAlloc(t->m_count * 4 + 4, 1);  // one pointer per string + spare, zeroed
    if (!t->m_strings) {
        t->Remove();
        return 0;
    }
    char** out = t->m_strings;
    p = t->m_data;
    *out++ = p;
    while (p < t->m_data + size) {
        if (!*p++)
            *out++ = p;
    }
    return t;
}

// FUNCTION: PINBALL 0x00437370
bool TBText::Remove()
{
    if (!TBResource::Remove())
        return false;
    TBMemFree(m_data);
    TBMemFree(m_strings);
    if (m_module)
        FreeLibrary(m_module);
    delete this;
    return true;
}
