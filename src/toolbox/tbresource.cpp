// TBResource: base for anything loaded from a file (bitmaps, fonts, text, anims). Each live
// resource sits in one global singly linked list (s_head) keyed by its directory and file
// name, both stored as atoms (table 0x5fc3 = directories, 0x5fc4 = file names), so loading
// the same file twice finds the existing object. Lifetime is reference counted.
#include "toolbox/tbresource.h"
#include "toolbox/tbextern.h"
#include "toolbox/tbstring.h"
#include "toolbox/tbarray.h"

TBResource* TBResource::s_head;
static char s_pathBuf[260];     // GetPath() result (MAX_PATH)

// Registers this resource under filename (made absolute) and takes a reference.
// FUNCTION: PINBALL 0x0043ed90
bool TBResource::Add(const char* filename)
{
    if (!filename)
        return false;
    AddRef(1);
    TBResource* found = Find(filename);
    if (found && found == this)
        return true;
    char* path = TBFullPath(0, filename);
    m_dir = TBAtomAdd(0x5fc3, 0, TBPathDir(path));
    m_name = TBAtomAdd(0x5fc4, 0, TBPathFileName(path));
    if (!IsRegistered()) {
        m_next = s_head;
        s_head = this;
    }
    return true;
}

// Drops a reference; on the last one (and not locked) unlinks from the list and releases the
// name/dir atoms unless another resource still uses them. True if it was unlinked.
// FUNCTION: PINBALL 0x0043ee20
bool TBResource::Remove()
{
    if (AddRef(-1) != 0 || m_locked != 0)
        return false;
    TBResource* prev = 0;
    TBResource* cur = s_head;
    while (cur != this) {
        prev = cur;
        cur = cur->m_next;
        if (!cur)
            TBError("TBResource::Remove()\nA invalid resource pointer is being used!");
    }
    if (prev)
        prev->m_next = m_next;
    else
        s_head = m_next;
    for (TBResource* r = s_head; r && m_name && m_dir; r = r->m_next) {
        if (r->m_name == m_name)
            m_name = 0;
        if (r->m_dir == m_dir)
            m_dir = 0;
    }
    if (m_name)
        TBAtomRemove(0x5fc4, m_name, 0);
    if (m_dir)
        TBAtomRemove(0x5fc3, m_dir, 0);
    m_next = 0;
    m_name = 0;
    m_dir = 0;
    return true;
}

// Adjusts the reference count (clamped at 0) and returns the new count.
// FUNCTION: PINBALL 0x0043eef0
int TBResource::AddRef(int delta)
{
    if ((m_refCount += delta) < 0)
        m_refCount = 0;
    return m_refCount;
}

// Full path rebuilt from the atoms, in a static buffer; NULL if unregistered.
// FUNCTION: PINBALL 0x0043ef10
const char* TBResource::GetPath()
{
    if (m_dir && m_name) {
        const char* name = TBAtomGetString(0x5fc4, m_name);
        TBStrCpy(s_pathBuf, TBFullPath(TBAtomGetString(0x5fc3, m_dir), name));
        return s_pathBuf;
    }
    return 0;
}

// FUNCTION: PINBALL 0x0043ef60
TBResource* __fastcall TBResource::Find(const char* filename)
{
    char* path = TBFullPath(0, filename);
    int dir = TBAtomFind(0x5fc3, TBPathDir(path));
    int name = TBAtomFind(0x5fc4, TBPathFileName(path));
    TBResource* r;
    for (r = s_head; r && (r->m_dir != dir || r->m_name != name); r = r->m_next)
        ;
    return r;
}

// FUNCTION: PINBALL 0x0043efc0
TBResource* TBResource::IsRegistered()
{
    TBResource* r;
    for (r = s_head; r && r != this; r = r->m_next)
        ;
    return r;
}

// DECOMP: a file-static TBArray of 24-byte records (block size 5) follows the TBResource code;
// its users are not identified yet. $E5 calls the constructor thunk $E2 and
// registers the destructor thunk $E3 via atexit ($E4).
struct TBResRecord { int f[6]; };
struct TBResRecordArray : TBArray<TBResRecord> {
    TBResRecordArray(int blockSize)
    {
        memset(this, 0, sizeof(*this));
        m_blockSize = blockSize;
        m_flags = 4;
    }
};
static TBResRecordArray s_records(5);  // 0x48b408

// FUNCTION: PINBALL 0x0043efe0
// SYMBOL: _$E5

// FUNCTION: PINBALL 0x0043eff0
// SYMBOL: _$E2

// FUNCTION: PINBALL 0x0043f020
// SYMBOL: _$E4

// FUNCTION: PINBALL 0x0043f030
// SYMBOL: _$E3
