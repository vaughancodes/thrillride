// INI settings: defaults to <exe name>.INI (section = exe name without extension), found on the
// file search path or in the install directory recorded in WINDOWS\SIERRA.INI.
#include <windows.h>
#include <stdio.h>
#include <string.h>
#include "toolbox/tbini.h"
#include "toolbox/tbstring.h"
#include "toolbox/tbfile.h"
#include "toolbox/tbextern.h"

extern HINSTANCE g_tbInstance;  // 0x489da0
char g_tbIniFile[300];
char g_tbIniSection[300];
static char s_iniBuf[0x1000];   // 0x48c96c result buffer, overwritten by every read

// FUNCTION: PINBALL 0x00441b50
void TBIniInit()
{
    char path[300];
    if (g_tbIniFile[0])
        return;
    GetModuleFileNameA(g_tbInstance, path, 300);
    TBStrCpy(g_tbIniFile, path);
    TBStrCpy(TBStrRChr(g_tbIniFile, '.'), ".INI");
    char* p = TBStrRChr(g_tbIniFile, '\\');
    if (p) {
        TBStrCpy(g_tbIniSection, p + 1);
        if (TBFile::Exists(g_tbIniSection, false))
            TBStrCpy(g_tbIniFile, TBFullPath(0, g_tbIniSection));
        TBStrCpy(TBStrRChr(g_tbIniSection, '.'), 0);
    }
    if (!TBFile::Exists(g_tbIniFile, false)) {
        GetWindowsDirectoryA(path, 300);
        TBStrCat(path, "\\SIERRA.INI");
        char* dir = TBIniRead(g_tbIniSection, "InstallPath", 0, path);
        if (dir && *dir)
            sprintf(g_tbIniFile, "%s\\%s.INI", dir, g_tbIniSection);
    }
}

// Read section/key (0 = defaults from TBIniInit); returns def when missing. With key = 0 the
// double-0-terminated key list is returned as a TBMemAlloc'd copy the caller must free.
// FUNCTION: PINBALL 0x00441c70
char* __fastcall TBIniRead(const char* section, const char* key, const char* def, const char* file)
{
    if (!section || !file) {
        if (!g_tbIniFile[0])
            TBIniInit();
        if (!section)
            section = g_tbIniSection;
        if (!file)
            file = g_tbIniFile;
    }
    if (file && section)
        GetPrivateProfileStringA(section, key, "tirsnf", s_iniBuf, 0x1000, file);
    if (!file || !section || TBStrICmp(s_iniBuf, "tirsnf") == 0)   // marker default = key not found
        TBStrCpy(s_iniBuf, def);
    if (!key) {
        char* p = s_iniBuf;
        size_t size = 1;
        while (*p) {
            int n = TBStrLen(p) + 1;
            p += n;
            size += n;
        }
        char* copy = (char*)TBMemAlloc(size, 0);
        if (copy)
            memmove(copy, s_iniBuf, size);
        return copy;
    }
    return s_iniBuf;
}

// FUNCTION: PINBALL 0x00441d50
int __fastcall TBIniWrite(const char* section, const char* key, const char* value, const char* file)
{
    if (!section || !file) {
        if (!g_tbIniFile[0])
            TBIniInit();
        if (!section)
            section = g_tbIniSection;
        if (!file)
            file = g_tbIniFile;
    }
    if (!file || !section)
        return 0;
    return WritePrivateProfileStringA(section, key, value, file) != 0;
}
