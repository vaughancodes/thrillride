#include "toolbox2/tb2common.h"
#include <ctype.h>

static char s_relPath[300];   // 0x00491648

// Returns path relative to the directory base (default "."), in a static buffer.
// Both are made absolute first; if base looks like a file name it is cut back to its directory.
// The comparison is case-insensitive. Paths on another drive (no common prefix) come back as
// the full absolute path; otherwise one "..\\" is emitted per directory left in base.
// DECOMP: one `return s_relPath;` at the end (if/else, the copy written in both else arms): with a
// DECOMP: return in each branch the compiler pushes esi at entry instead of shrink-wrapping it.
// FUNCTION: PINBALL 0x004568b0
char* __fastcall TBRelativePath(const char* base, const char* path)
{
    char b[300];
    char p[300];
    if (!path)
        return 0;
    if (!base)
        base = ".";
    GetFullPathNameA(base, 300, b, 0);
    GetFullPathNameA(path, 300, p, 0);
    if (TBStrRChr(b, '.') > TBStrRChr(b, '\\'))
        TBStrCpy(TBStrRChr(b, '\\'), 0);
    char* s = b;
    char* d = p;
    if (b[TBStrLen(b) - 1] != '\\')
        TBStrCat(b, "\\");
    while (*s && *d && toupper(*s) == toupper(*d)) {
        s++;
        d++;
    }
    if (*d == '.' && d > p && d[-1] != '\\') {
        s--;
        d--;
    }
    // back up to the last separator both paths share
    while ((s > b && *s != '\\' && *s != ':') || (d > p && *d != '\\' && *d != ':')) {
        s--;
        d--;
    }
    if (*s == '\\') {
        if (s > b && s[-1] == '\\') {
            s--;
            d--;
        }
        if (*s == '\\' && s != b) {
            s_relPath[0] = 0;
            s++;
            do {
                if (*s == '\\')
                    TBStrCat(s_relPath, "..\\");
            } while (*s++);
            TBStrCat(s_relPath, d + 1);
        } else
            TBStrCpy(s_relPath, p);
    } else
        TBStrCpy(s_relPath, p);
    return s_relPath;
}
