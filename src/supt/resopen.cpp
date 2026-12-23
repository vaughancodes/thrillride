// Supt\ResOpen.cpp: load a whole resource file into a Toolbox heap block.
// ResLoad reads the file in one go and leaves its length in g_resSize; free with ResFree.
#include "pinball/pbsys.h"
#include "supt/supt.h"

#define RESOPEN_FILE "D:\\PB\\GAME\\SOURCE\\Supt\\ResOpen.cpp"

unsigned int g_resSize;              // 0x00489510  size of the last successful ResLoad (0 on failure)

// Returns the file contents (TBMalloc'd) or 0. complain = fatal assert on any failure.
// FUNCTION: PINBALL 0x0042c080
void* __fastcall ResLoad(const char* name, bool complain)
{
    g_resSize = 0;
    TBFile f;
    if (!f.Open(name, "rb")) {
        if (complain)
            PBAssert(false, true, RESOPEN_FILE, 0x20, 0);
        return 0;
    }
    unsigned int size = f.GetSize();
    void* buf = TBMemAlloc(size, 0);
    if (!buf) {
        if (complain)
            PBAssert(false, true, RESOPEN_FILE, 0x29, PB_OUT_OF_MEM);
        return 0;
    }
    if (f.Read(buf, size) != size) {
        if (complain)
            PBAssert(false, true, RESOPEN_FILE, 0x30, 0);
        ResFree(buf);
        return 0;
    }
    f.Close();
    g_resSize = size;
    return buf;
}

// FUNCTION: PINBALL 0x0042c1c0
void __fastcall ResFree(void* p)
{
    if (p)
        TBMemFree(p);
}
