// TBRegistry: a registry key ("HKEY_xxx\\path" or "Software\\Dynamix\\<exe>") with an INI
// fallback when no root is set (m_root == 0: m_path is the INI file name).
#ifndef TOOLBOX_TBREG_H
#define TOOLBOX_TBREG_H

#include <windows.h>

// size 0x3f0, no vtable. Global instance at 0x48c450 (constructed with 0).
class TBRegistry {
public:
    TBRegistry(const char* key);                                   // 0x441640
    ~TBRegistry();                                                 // empty, ICF-folded to 0x424ef0
    int ReadInt(const char* section, const char* key, int def);    // 0x441800
    char* Read(const char* section, const char* key, const char* def); // 0x441850
    BOOL WriteInt(const char* section, const char* key, int value); // 0x441a10
    BOOL Write(const char* section, const char* key, const char* value); // 0x441a50

    HKEY m_root;          // +0x000
    char m_path[1000];    // +0x004 key path (+ scratch subkey appended at m_end)
    char* m_end;          // +0x3ec end of the base path
};

extern TBRegistry g_tbRegistry;  // 0x48c450

#endif
