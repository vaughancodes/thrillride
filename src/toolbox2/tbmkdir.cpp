#include "toolbox2/tb2common.h"
#include <direct.h>

// Creates a directory; returns 1 on success, 0 on failure or a null path.
// unknown: the game calls this on a temp file path, so the real name may be something else.
// FUNCTION: PINBALL 0x004580e0
int __fastcall TBMakeDir(const char* path)
{
    char buf[260];
    if (!path)
        return 0;
    TBStrCpy(buf, path);
    return _mkdir(buf) == 0;
}
