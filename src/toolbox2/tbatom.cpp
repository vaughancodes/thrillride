// Command-line splitting and string atoms. Atoms map (table, id) <-> string. Tables are a
// fixed array of 13-byte headers; entries come from two free pools (short nodes hold strings
// up to 12 chars, long up to 20) and anything longer is a heap block of its own. Each table's
// entries are kept sorted by id. Atoms can be loaded from a chunk in a TBBFile.
#include "toolbox2/tb2common.h"
#include "toolbox2/tbatom.h"
#include "toolbox/tbbfile.h"

#define ATOM_AT(p, off) ((TBAtom*)((char*)(p) + (off)))   // nodes are packed, step by byte size

char** g_tbArgv;                // 0x004900ac
static int s_longCount;         // 0x004900b0
static TBAtom* s_freeShort;     // 0x004900b4
static TBAtom* s_freeLong;      // 0x004900b8
static int s_shortCount;        // 0x004900bc
static TBAtom* s_tables;        // 0x004900c0
static int s_tableCount;        // 0x004900c4

// Splits a command line into g_tbArgv (quotes group words). Returns argc.
// One block holds the pointer array (argc + 1 slots) followed by the string copies.
// FUNCTION: PINBALL 0x0044ce60
int __fastcall TBParseArgs(const char* cmdline)
{
    if (g_tbArgv) {
        TBMemFree(g_tbArgv);
        g_tbArgv = 0;
    }
    int argc = 0;
    const char* p = cmdline;
    if (cmdline) while (p) {
        if (*p == 0)
            break;
        while (*p && *p == ' ')
            p++;
        if (*p)
            argc++;
        while (*p && *p != ' ') {
            if (*p == '"') {
                p++;
                while (*p && *p != '"')
                    p++;
                if (*p)
                    p++;
            } else {
                p++;
            }
        }
    }
    if (!argc)
        return 0;
    char** argv = (char**)TBMemAlloc(TBStrLen(cmdline) + argc * 4 + 5, 1);
    if (!argv)
        return 0;
    g_tbArgv = argv;
    char* d = (char*)argv + argc * 4 + 4;
    p = cmdline;
    for (int i = 0; i < argc; i++) {
        g_tbArgv[i] = d;
        while (*p && *p == ' ')
            p++;
        while (*p && *p != ' ') {
            if (*p == '"') {
                p++;
                while (*p && *p != '"')
                    *d++ = *p++;
                if (*p)
                    p++;
            } else {
                *d++ = *p++;
            }
        }
        *d++ = 0;
    }
    return argc;
}

// Allocates one block holding nTables headers (only on the first call; at least 1) plus
// nShort/nLong pool nodes, and pushes the nodes onto the free lists. Returns 0 if out of memory.
// FUNCTION: PINBALL 0x0044cf70
int __fastcall TBAtomAlloc(int nTables, int nShort, int nLong)
{
    if (s_tables)
        nTables = 0;
    else if (!nTables)
        nTables = 1;
    TBAtom* p = (TBAtom*)TBMemAlloc(nTables * 13 + nShort * 25 + nLong * 33, 3);
    if (!p)
        return 0;
    p->flags |= 1;   // first node of a block: TBAtomFreeAll frees through it
    if (nTables) {
        s_tableCount = nTables;
        s_tables = p;
        while (nTables--) {
            p->flags |= 0x10;
            p = ATOM_AT(p, 13);
        }
    }
    s_shortCount += nShort;
    while (nShort--) {
        p->flags |= 2;
        p->next = s_freeShort;
        s_freeShort = p;
        p = ATOM_AT(p, 25);
    }
    s_longCount += nLong;
    while (nLong--) {
        p->flags |= 4;
        p->next = s_freeLong;
        s_freeLong = p;
        p = ATOM_AT(p, 33);
    }
    return 1;
}

// Frees every atom block. Walks the free lists and the table chains, collects the nodes that
// start an allocation (flag 1) into one list, then frees them.
// FUNCTION: PINBALL 0x0044d060
void TBAtomFreeAll()
{
    TBAtom* tbl = s_tables;
    TBAtom* tail = 0;
    TBAtom* list = 0;
    TBAtom* head = 0;
    for (;;) {
        while (list) {
            if (list->flags & 1) {
                if (!tail)
                    head = tail = list;
                else {
                    tail->next = list;
                    tail = list;
                }
                list = list->next;
                tail->next = 0;
            } else {
                list = list->next;
            }
        }
        if ((list = s_freeShort) != 0) {
            s_freeShort = 0;
        } else if ((list = s_freeLong) != 0) {
            s_freeLong = 0;
        } else if (s_tableCount--) {
            list = tbl;
            tbl = ATOM_AT(tbl, 13);
        } else {
            s_tableCount = 0;
        }
        if (!list)
            break;
    }
    while (head) {
        TBAtom* next = head->next;
        TBMemFree(head);
        head = next;
    }
    s_shortCount = 0;
    s_longCount = 0;
    s_tables = 0;
}

// Adds str to table (table ids are nonzero) and returns its atom id. If the string is already
// there its id is returned. id 0 picks the next unused id. Errors (return 0, g_tbError):
// 5 = all table slots in use, 6 = id already used by a different string.
// FUNCTION: PINBALL 0x0044d110
unsigned int __fastcall TBAtomAdd(int table, unsigned int id, const char* str)
{
    if (!table || !str)
        return 0;
    if (!s_tables && !TBAtomAlloc(16, 256, 0))
        return 0;
    TBAtom* a = TBAtomFindEntry(table, id, str);
    if (a)
        return a->id;
    TBAtom* t = TBAtomFindTable(table);
    if (!t) {
        TBAtom* p = s_tables;
        for (int n = s_tableCount; n; n--) {
            if (t)
                break;
            if (p->id == 0)
                t = p;
            p = ATOM_AT(p, 13);
        }
        if (!t) {
            g_tbError = 5;
            return 0;
        }
    }
    t->id = table;
    if (id && (a = TBAtomFindEntry(table, id, 0))) {
        if (TBStrCmp(a->str, str) != 0) {
            g_tbError = 6;
            return 0;
        }
        return id;
    }
    unsigned int len = TBStrLen(str);
    TBAtom* n;
    if (len <= 12 && (*(TBAtom* volatile*)&s_freeShort || TBAtomAlloc(0, 0x40, 0))) {
        n = s_freeShort;
        s_freeShort = n->next;
    } else if (len <= 20 && (*(TBAtom* volatile*)&s_freeLong || TBAtomAlloc(0, 0, 0x40))) {
        n = s_freeLong;
        s_freeLong = n->next;
    } else {
        n = 0;
    }
    if (!n) {
        n = (TBAtom*)TBMemAlloc(len + 13, 3);   // too long for the pools: own heap block
        if (!n)
            return 0;
        n->flags = 9;   // heap | owns allocation
    }
    TBStrCpy(n->str, str);
    if (!id) {
        id = 1;
        for (TBAtom* p = t->next; p; p = p->next)
            if (p->id == id)
                id = p->id + 1;
    }
    n->id = id;
    // insert sorted by id
    TBAtom* prev = 0;
    TBAtom* p = t->next;
    while (p && p->id < id) {
        prev = p;
        p = p->next;
    }
    n->next = p;
    if (prev) {
        prev->next = n;
        return id;
    }
    t->next = n;
    return id;
}

// Removes one entry matched by id, by string, or by both (pass 0 for the one not used).
// Pool nodes go back to their free list; heap nodes are freed. Returns 1 if removed.
// FUNCTION: PINBALL 0x0044d2c0
int __fastcall TBAtomRemove(int table, unsigned int id, const char* str)
{
    TBAtom* t = TBAtomFindTable(table);
    if (!t)
        return 0;
    TBAtom* prev = t;
    TBAtom* p = t->next;
    for (;;) {
        if (!p)
            return 0;
        if (id == p->id && !str)
            break;
        if (TBStrCmp(p->str, str) == 0 && !id)
            break;
        if (id == p->id && TBStrCmp(p->str, str) == 0)
            break;
        prev = p;
        p = p->next;
    }
    if (!p)
        return 0;
    prev->next = p->next;
    unsigned char f = p->flags;
    if ((f & 8) && (f & 1)) {
        TBMemFree(p);
        return 1;
    }
    if (f & 2) {
        p->next = s_freeShort;
        s_freeShort = p;
        return 1;
    }
    if (f & 4) {
        p->next = s_freeLong;
        s_freeLong = p;
        return 1;
    }
    return 0;
}

// FUNCTION: PINBALL 0x0044d390
const char* __fastcall TBAtomGetString(int table, unsigned int id)
{
    TBAtom* a = TBAtomFindEntry(table, id, 0);
    if (!a)
        return 0;
    return a->str;
}

// FUNCTION: PINBALL 0x0044d3a0
unsigned int __fastcall TBAtomFind(int table, const char* str)
{
    TBAtom* a = TBAtomFindEntry(table, 0, str);
    if (!a)
        return 0;
    return a->id;
}

// Removes every entry of table and releases the table slot. Returns the number removed.
// FUNCTION: PINBALL 0x0044d3c0
int __fastcall TBAtomRemoveAll(int table)
{
    TBAtom* t = TBAtomFindTable(table);
    if (!t)
        return 0;
    int n = 0;
    TBAtom* p = t->next;
    while (p) {
        TBAtom* next = p->next;
        TBAtomRemove(table, p->id, 0);
        n++;
        p = next;
    }
    t->id = 0;
    return n;
}

// Reads atoms into table from f (at chunk, if given): u16 count, then per atom u16 id and a
// string. Duplicates (error 6) are skipped. Returns the number added.
// DECOMP: the loop exits are `return count;`, not `break;`: with a single return after the loop
// DECOMP: the compiler shrink-wraps ebx/edi past the early returns, the original pushes them at entry.
// FUNCTION: PINBALL 0x0044d400
int __fastcall TBAtomLoad(int table, TBFile* f, const char* chunk)
{
    unsigned short w;
    char buf[0x200];
    if (!table || !f)
        return 0;
    if (chunk && !f->FindChunk(chunk, 0))
        return 0;
    f->Read(&w, 2);
    int count = 0;
    for (unsigned int n = w; n--;) {
        f->Read(&w, 2);
        if (f->ReadString(buf, 0x200) == 0x200)
            return count;
        if (!TBAtomAdd(table, w, buf)) {
            if (g_tbError != 6)
                return count;
        } else {
            count++;
        }
    }
    return count;
}

// FUNCTION: PINBALL 0x0044d4d0
TBAtom* __fastcall TBAtomFindTable(int table)
{
    TBAtom* p = s_tables;
    TBAtom* r = 0;
    for (int n = s_tableCount; n && !r; n--) {
        if (p->id == (unsigned int)table)
            r = p;
        p = ATOM_AT(p, 13);
    }
    return r;
}

// Finds an entry by id (str null), by string (id 0), or by both. Returns the node or 0.
// FUNCTION: PINBALL 0x0044d500
TBAtom* __fastcall TBAtomFindEntry(int table, unsigned int id, const char* str)
{
    TBAtom* t = TBAtomFindTable(table);
    if (!t)
        return 0;
    TBAtom* p;
    for (p = t->next; p; p = p->next) {
        if (id == p->id && !str)
            break;
        if (TBStrCmp(p->str, str) == 0 && !id)
            break;
        if (id == p->id && TBStrCmp(p->str, str) == 0)
            break;
    }
    return p;
}
