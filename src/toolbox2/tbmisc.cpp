// Small Win32 helpers: printf-style message box and full-path building. Both return/use
// static buffers, so results must be copied before the next call.
#include "toolbox2/tb2common.h"
#include <stdio.h>
#include <stdarg.h>

static char s_msgBuf[0x800];     // 0x004900d4
static char s_pathBuf[0x100];    // 0x004908d4

// printf-style MessageBox on the main window; type is the MB_* flags.
// FUNCTION: PINBALL 0x0044e310
void TBMessageBox(UINT type, const char* caption, const char* fmt, ...)
{
    va_list args;
    va_start(args, fmt);
    vsprintf(s_msgBuf, fmt, args);
    MessageBoxA(g_tbHwnd, s_msgBuf, caption, type);
}

// Builds a full path: dir (default ".") joined with name unless name is absolute.
// If dir names a file (has an extension) the file part is dropped first. Returns s_pathBuf.
// FUNCTION: PINBALL 0x0044e350
char* __fastcall TBFullPath(const char* dir, const char* name)
{
    char* file = 0;
    char buf[300];
    if (dir && *dir == 0)
        dir = 0;
    if (name && *name == 0)
        name = 0;
    if (!dir)
        dir = ".";
    GetFullPathNameA(dir, 300, buf, &file);
    if (TBStrChr(file, '.'))
        *file = 0;
    if (name && (name[1] == ':' || *name == '\\')) {   // "X:..." or "\\..." = absolute
        GetFullPathNameA(name, 300, buf, &file);
    } else {
        if (buf[TBStrLen(buf) - 1] != '\\')
            TBStrCat(buf, "\\");
        TBStrCat(buf, name);
    }
    GetFullPathNameA(buf, 0x100, s_pathBuf, 0);
    return s_pathBuf;
}
