// TBRegistry: settings store. Constructed from a path such as "HKEY_LOCAL_MACHINE\Software\X";
// a path without a recognised HKEY_ prefix goes under HKEY_CURRENT_USER\Software\Dynamix\, and
// a path that looks like a file name (has an extension) means "use this INI file" instead
// (m_root == 0, all calls go to TBIniRead/TBIniWrite). With no path the exe's base name is used.
// Sections are subkeys of m_path; values are REG_SZ strings (ints written as decimal text).
#include <windows.h>
#include <string.h>
#include "toolbox/tbreg.h"
#include "toolbox/tbini.h"
#include "toolbox/tbstring.h"
#include "toolbox/tbextern.h"

char* __fastcall TBPathExt(const char* path);  // 0x456a50 (toolbox2)

static char s_regBuf[0x1000];  // 0x48b450, Read() results (overwritten by the next call)

// DECOMP: dynamic initializer for g_tbRegistry (defined at the end of this file): $E4 calls the
// constructor thunk $E1 and registers the destructor thunk $E2 with atexit ($E3).
// FUNCTION: PINBALL 0x00441600
// SYMBOL: _$E4

// FUNCTION: PINBALL 0x00441610
// SYMBOL: _$E1

// FUNCTION: PINBALL 0x00441620
// SYMBOL: _$E3

// FUNCTION: PINBALL 0x00441630
// SYMBOL: _$E2

// FUNCTION: PINBALL 0x00441640
TBRegistry::TBRegistry(const char* key)
{
    memset(this, 0, sizeof(*this));
    unsigned int n = TBStrChr((char*)key, '\\') - key;  // length of the first path component
    if (n < (unsigned int)TBStrLen(key)) {
        if (!TBStrNICmp(key, "HKEY_CLASSES_ROOT", n))
            m_root = HKEY_CLASSES_ROOT;
        else if (!TBStrNICmp(key, "HKEY_CURRENT_USER", n))
            m_root = HKEY_CURRENT_USER;
        else if (!TBStrNICmp(key, "HKEY_LOCAL_MACHINE", n))
            m_root = HKEY_LOCAL_MACHINE;
        else if (!TBStrNICmp(key, "HKEY_USERS", n))
            m_root = HKEY_USERS;
        else if (!TBStrNICmp(key, "HKEY_PERFORMANCE_DATA", n))
            m_root = HKEY_PERFORMANCE_DATA;
        else if (!TBStrNICmp(key, "HKEY_CURRENT_CONFIG", n))
            m_root = HKEY_CURRENT_CONFIG;
        else if (!TBStrNICmp(key, "HKEY_DYN_DATA", n))
            m_root = HKEY_DYN_DATA;
        if (m_root)
            key += n + 1;
    }
    if (!m_root && TBStrRChr((char*)key, '.') <= TBStrRChr((char*)key, '\\')) {
        m_root = HKEY_CURRENT_USER;
        TBStrCpy(m_path, "Software\\Dynamix\\");
    }
    if (!key) {
        char exe[300];
        WIN32_FIND_DATAA fd;
        GetModuleFileNameA(0, exe, 300);
        FindClose(FindFirstFileA(exe, &fd));
        TBStrCat(m_path, TBPathFileName(fd.cFileName));
        TBStrCpy(TBPathExt(m_path), 0);
    } else {
        if (m_root && *key == '\\')
            key++;
        TBStrCat(m_path, key);
    }
    m_end = m_path + TBStrLen(m_path);  // section/key names are appended here per call
}

// FUNCTION: PINBALL 0x00441800
int TBRegistry::ReadInt(const char* section, const char* key, int def)
{
    char buf[40];
    wsprintfA(buf, "%d", def);
    return TBAtoI(Read(section, key, buf));
}

// Returns the value as a string in a static buffer (def if missing). With key == NULL it
// returns the section's value names as a double-0-terminated list in a TBMemAlloc'd block
// that the caller frees, or NULL if the section can't be opened. key may contain '\' to
// reach a subkey.
// FUNCTION: PINBALL 0x00441850
char* TBRegistry::Read(const char* section, const char* key, const char* def)
{
    HKEY hkey;
    if (!m_root)
        return TBIniRead(section, key, def, m_path);
    *m_end = 0;
    if (section) {
        if (*section != '\\')
            TBStrCat(m_end, "\\");
        TBStrCat(m_end, section);
    }
    if (!key) {
        if (RegOpenKeyExA(m_root, m_path, 0, KEY_ALL_ACCESS, &hkey))
            return 0;
        unsigned int len = 0;
        for (DWORD i = 0; len < 0xfff; i++) {
            DWORD n = 0x1000 - len;
            if (RegEnumValueA(hkey, i, s_regBuf + len, &n, 0, 0, 0, 0))
                break;
            len += n + 1;
        }
        RegCloseKey(hkey);
        s_regBuf[len] = 0;
        char* p = (char*)TBMemAlloc(len + 1, 0);
        if (p)
            memmove(p, s_regBuf, len + 1);
        return p;
    }
    if (*key == '\\')
        key++;
    TBStrCat(m_path, "\\");
    TBStrCat(m_path, key);
    char* name = TBStrRChr(m_path, '\\');
    *name = 0;
    if (RegOpenKeyExA(m_root, m_path, 0, KEY_ALL_ACCESS, &hkey)) {
        TBStrCpy(s_regBuf, def);
        return s_regBuf;
    }
    {
        DWORD size = 0x1000;
        if (RegQueryValueExA(hkey, name + 1, 0, 0, (LPBYTE)s_regBuf, &size))
            TBStrCpy(s_regBuf, def);
    }
    RegCloseKey(hkey);
    return s_regBuf;
}

// FUNCTION: PINBALL 0x00441a10
BOOL TBRegistry::WriteInt(const char* section, const char* key, int value)
{
    char buf[40];
    wsprintfA(buf, "%d", value);
    return Write(section, key, buf);
}

// Writes a REG_SZ value, creating keys as needed. With key == NULL, section is the value name.
// FUNCTION: PINBALL 0x00441a50
BOOL TBRegistry::Write(const char* section, const char* key, const char* value)
{
    if (!m_root)
        return TBIniWrite(section, key, value, m_path);
    if (!key) {
        if (!section)
            return false;
        key = section;
        section = 0;
    }
    *m_end = 0;
    if (section) {
        if (*section != '\\')
            TBStrCat(m_end, "\\");
        TBStrCat(m_end, section);
    }
    if (*key == '\\')
        key++;
    TBStrCat(m_path, "\\");
    TBStrCat(m_path, key);
    char* name = TBStrRChr(m_path, '\\');
    BOOL ok = FALSE;
    *name = 0;
    HKEY hkey;
    if (!RegCreateKeyExA(m_root, m_path, 0, 0, 0, KEY_ALL_ACCESS, 0, &hkey, 0)) {
        ok = RegSetValueExA(hkey, name + 1, 0, REG_SZ, (const BYTE*)value, TBStrLen(value) + 1) == 0;
        RegCloseKey(hkey);
    }
    return ok;
}

TBRegistry::~TBRegistry()
{
}

TBRegistry g_tbRegistry(0);     // HKCU\Software\Dynamix\<exe name>
