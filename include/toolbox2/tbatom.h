// String atom tables: per-table sorted lists of (id, string) nodes.
#ifndef TBATOM_H
#define TBATOM_H

class TBFile;

#pragma pack(push, 1)
// Node layout shared by table headers (stride 13), short nodes (25) and long nodes (33).
struct TBAtom {
    TBAtom* next;          // +0x00 (table header: first node)
    unsigned int id;       // +0x04 (table header: table id)
    unsigned char flags;   // +0x08 1=owns allocation 2=short pool 4=long pool 8=heap 0x10=table
    char pad[3];
    char str[1];           // +0x0c
};
#pragma pack(pop)

int __fastcall TBParseArgs(const char* cmdline);
int __fastcall TBAtomAlloc(int nTables, int nShort, int nLong);
void TBAtomFreeAll();
unsigned int __fastcall TBAtomAdd(int table, unsigned int id, const char* str);
int __fastcall TBAtomRemove(int table, unsigned int id, const char* str);
const char* __fastcall TBAtomGetString(int table, unsigned int id);
unsigned int __fastcall TBAtomFind(int table, const char* str);
int __fastcall TBAtomRemoveAll(int table);
int __fastcall TBAtomLoad(int table, TBFile* f, const char* chunk);
TBAtom* __fastcall TBAtomFindTable(int table);
TBAtom* __fastcall TBAtomFindEntry(int table, unsigned int id, const char* str);

extern char** g_tbArgv;

#endif
