// Path string helpers (fastcall, static result buffers).
#include "toolbox2/tb2common.h"
#include <direct.h>

char* __fastcall TBPathFileName(const char* path);

static char s_dirBuf[260];

// Returns a pointer to the extension ('.') of the file name, or the end of the string.
char* __fastcall TBPathExt(const char* path)
{
    char* p = TBStrRChr(TBPathFileName(path), '.');
    if (!p)
        p = (char*)path + TBStrLen(path);
    return p;
}

// Returns the directory part of path in s_dirBuf: cut where TBPathFileName says the file name
// starts, so a path whose last part has no extension is kept whole (taken as a directory).
char* __fastcall TBPathDir(const char* path)
{
    TBStrCpy(s_dirBuf, path);
    TBStrCpy(TBPathFileName(s_dirBuf), 0);   // copy of a null string = truncate here
    return s_dirBuf;
}
