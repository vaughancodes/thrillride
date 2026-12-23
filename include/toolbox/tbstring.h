// Toolbox memory and string helpers (all __fastcall), 0x4330c0-0x433370.
#ifndef TOOLBOX_TBSTRING_H
#define TOOLBOX_TBSTRING_H

#include <stddef.h>

void* __fastcall TBMemAlloc(size_t size, unsigned int flags);  // flags&1: zeroed (calloc)
void __fastcall TBMemFree(void* p);
unsigned int __fastcall TBStrLen(const char* s);
char* __fastcall TBStrCpy(char* dst, const char* src);           // returns end of dst
char* __fastcall TBStrNCpy(char* dst, const char* src, int n);
char* __fastcall TBStrCat(char* dst, const char* src);
int __fastcall TBStrNICmp(const char* a, const char* b, int n);
int __fastcall TBStrICmp(const char* a, const char* b);
int __fastcall TBStrNCmp(const char* a, const char* b, int n);
char* __fastcall TBStrIChr(char* s, unsigned char c);
char* __fastcall TBStrChr(char* s, unsigned char c);
char* __fastcall TBStrRChr(char* s, unsigned char c);
int __fastcall TBAtoI(const char* s);

#endif
