// Declarations of Toolbox functions implemented outside toolbox1's range (0x445000+,
// owned by toolbox2) or in the CRT/game. Names are toolbox1's guesses; see docs/agents/toolbox1.md.
#ifndef TOOLBOX_TBEXTERN_H
#define TOOLBOX_TBEXTERN_H

// Debug-only diagnostics: compiled to empty bodies in the retail build.
void TBError(const char* fmt, ...);                 // 0x402040 (folded "ret")
bool TBAssert(bool failed, const char* fmt, ...);   // 0x43b3a0: returns `failed`

// String atom tables (0x44d110..). Table ids seen: 0x5fc3 = directories, 0x5fc4 = file names.
int __fastcall TBAtomAdd(int table, int id, const char* str);         // 0x44d110
int __fastcall TBAtomRemove(int table, int atom, const char* str);    // 0x44d2c0
const char* __fastcall TBAtomGetString(int table, int atom);          // 0x44d390
int __fastcall TBAtomFind(int table, const char* str);                // 0x44d3a0

// Path helpers; each returns a pointer into a static buffer.
char* __fastcall TBFullPath(const char* dir, const char* name);       // 0x44e350
char* __fastcall TBPathFileName(const char* path);                    // 0x44aac0
char* __fastcall TBPathDir(const char* path);                         // 0x456e60

#endif
