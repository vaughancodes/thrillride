// Toolbox memory and string helpers. All are NULL-tolerant (a NULL string acts like ""
// in compares) and __fastcall like the rest of the Toolbox's free functions.
#include <stdlib.h>
#include <ctype.h>
#include "toolbox/tbstring.h"

// flags bit 0: zero the block.
// FUNCTION: PINBALL 0x004330c0
void* __fastcall TBMemAlloc(size_t size, unsigned int flags)
{
    if (flags & 1)
        return calloc(size, 1);
    return malloc(size);
}

// FUNCTION: PINBALL 0x004330e0
void __fastcall TBMemFree(void* p)
{
    if (p)
        free(p);
}

// FUNCTION: PINBALL 0x004330f0
unsigned int __fastcall TBStrLen(const char* s)
{
    int n = 0;
    if (s) {
        while (*s++)
            n++;
    }
    return n;
}

// Returns a pointer to the terminating 0 written in dst, for chaining copies.
// FUNCTION: PINBALL 0x00433110
char* __fastcall TBStrCpy(char* dst, const char* src)
{
    if (src) {
        if (dst) {
            while ((*dst++ = *src++) != 0)
                ;
            return dst - 1;
        }
    } else if (dst) {
        *dst = 0;
    }
    return dst;
}

// Copies at most n chars; only terminates if there was room left. Returns the end of dst.
// FUNCTION: PINBALL 0x00433140
char* __fastcall TBStrNCpy(char* dst, const char* src, int n)
{
    if (src && dst) {
        while (*src) {
            if (!n)
                return dst;
            n--;
            *dst++ = *src++;
        }
        if (n)
            *dst = 0;
    }
    return dst;
}

// Appends src; returns the end of the result like TBStrCpy.
// FUNCTION: PINBALL 0x00433170
char* __fastcall TBStrCat(char* dst, const char* src)
{
    if (!src)
        return 0;
    if (!dst)
        return (char*)TBStrLen(0);  // i.e. NULL
    while (*dst)
        dst++;
    return TBStrCpy(dst, src);
}

// FUNCTION: PINBALL 0x004331a0
int __fastcall TBStrNICmp(const char* a, const char* b, int n)
{
    int ca = 0;
    int cb = 0;
    if (!a)
        return b ? -1 : 0;
    if (!b)
        return 1;
    if (n) {
        do {
            ca = toupper((unsigned char)*a++);
            cb = toupper((unsigned char)*b++);
        } while (--n && ca && ca == cb);
    }
    return ca - cb;
}

// FUNCTION: PINBALL 0x00433210
int __fastcall TBStrICmp(const char* a, const char* b)
{
    int ca, cb;
    if (!a)
        return b ? -1 : 0;
    if (!b)
        return 1;
    do {
        ca = toupper((unsigned char)*a++);
        cb = toupper((unsigned char)*b++);
    } while (ca && ca == cb);
    return ca - cb;
}

// FUNCTION: PINBALL 0x00433260
int __fastcall TBStrNCmp(const char* a, const char* b, int n)
{
    int ca = 0;
    int cb = 0;
    if (!a)
        return b ? -1 : 0;
    if (!b)
        return 1;
    if (n) {
        do {
            ca = (unsigned char)*a++;
            cb = (unsigned char)*b++;
        } while (--n && ca && ca == cb);
    }
    return ca - cb;
}

// Case-insensitive strchr.
// FUNCTION: PINBALL 0x004332b0
char* __fastcall TBStrIChr(char* s, unsigned char c)
{
    if (s) {
        c = toupper(c);
        while (*s) {
            if (toupper((unsigned char)*s) == c)
                break;
            s++;
        }
        if (*s)
            return s;
    }
    return 0;
}

// FUNCTION: PINBALL 0x00433310
char* __fastcall TBStrChr(char* s, unsigned char c)
{
    if (s) {
        while (*s) {
            if (*s == c)
                break;
            s++;
        }
        if (*s)
            return s;
    }
    return 0;
}

// FUNCTION: PINBALL 0x00433340
char* __fastcall TBStrRChr(char* s, unsigned char c)
{
    char* p = s + TBStrLen(s);
    if (p) {
        while (p > s && *p != (char)c)
            p--;
        if (*p == c)
            return p;
    }
    return 0;
}

// atoi: skips leading whitespace/control chars, optional '-', decimal digits only.
// FUNCTION: PINBALL 0x00433370
int __fastcall TBAtoI(const char* s)
{
    int n = 0;
    int sign = 1;
    if (!s)
        return 0;
    while (*s && *s <= ' ')
        s++;
    if (*s == '-') {
        sign = -1;
        s++;
    }
    while (*s >= '0' && *s <= '9')
        n = *s++ - '0' + n * 10;
    return sign * n;
}
