// Declarations of Toolbox functions implemented outside toolbox1's range
// (owned by toolbox2) or in the CRT/game. Names are toolbox1's guesses; see docs/agents/toolbox1.md.
#ifndef TOOLBOX_TBEXTERN_H
#define TOOLBOX_TBEXTERN_H

// Debug-only diagnostics: compiled to empty bodies in the retail build.
void TBError(const char* fmt, ...);                 // folded "ret"
bool TBAssert(bool failed, const char* fmt, ...);   // returns `failed`

// String atom tables. Table ids seen: 0x5fc3 = directories, 0x5fc4 = file names.
int __fastcall TBAtomAdd(int table, int id, const char* str);
int __fastcall TBAtomRemove(int table, int atom, const char* str);
const char* __fastcall TBAtomGetString(int table, int atom);
int __fastcall TBAtomFind(int table, const char* str);

// Path helpers; each returns a pointer into a static buffer.
char* __fastcall TBFullPath(const char* dir, const char* name);
char* __fastcall TBPathFileName(const char* path);
char* __fastcall TBPathDir(const char* path);

#endif
