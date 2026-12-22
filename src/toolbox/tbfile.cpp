// TBFile / TBVolume: the Toolbox's file layer. A TBFile is a thin stdio wrapper that can also
// read a file packed inside a "TBVolume" archive (as a window into the archive file). Mounted
// volumes form a search path by priority; a directory can be mounted as a volume too.
//
// Volume file: "TBVolume\0" (9 bytes), short version (<= 2000), short count, 4 perm bytes,
// 24 weight bytes, then count x {int hash, long offset}. At each offset: name (13 bytes, or 24
// from version 2000), long size, data. Files are looked up by hash, then the stored name is
// compared to make sure.
//
// "volume|file" names open a file from that specific archive.
#include <string.h>
#include "toolbox/tbfile.h"
#include <windows.h>
#include "toolbox/tbstring.h"
#include "toolbox/tbextern.h"

TBVolume* TBVolume::s_head;
TBFileOpenHook g_tbFileOpenHook;
static CRITICAL_SECTION s_volumeLock;  // 0x489798

// Static guard object (0x4897b0): creates the volume lock, unmounts all volumes at exit.
// DECOMP: $E? calls the construct and atexit stubs; the atexit stub jumps to the out-of-line dtor.
struct TBVolumeInit {
    TBVolumeInit() { InitializeCriticalSection(&s_volumeLock); }
    ~TBVolumeInit();
};
// FUNCTION: PINBALL 0x00432040
// SYMBOL: _$E5
// FUNCTION: PINBALL 0x00432050
// SYMBOL: _$E2
// FUNCTION: PINBALL 0x00432060
// SYMBOL: _$E4
// FUNCTION: PINBALL 0x00432070
// SYMBOL: _$E3
static TBVolumeInit s_volumeInit;

// FUNCTION: PINBALL 0x00432080
TBVolumeInit::~TBVolumeInit()
{
    while (TBVolume::s_head)
        TBVolume::Unmount(TBVolume::s_head->m_priority);
    DeleteCriticalSection(&s_volumeLock);
}
static char s_volumePath[300];
static char s_exeDir[300];
extern HINSTANCE g_tbInstance;  // 0x489da0

// FUNCTION: PINBALL 0x004320b0
TBVolume::TBVolume(int priority)
{
    memset(&m_priority, 0, 0x5e * sizeof(int));
    m_priority = priority;
    Link();
}

// FUNCTION: PINBALL 0x004320e0
TBVolume::~TBVolume()
{
    TBMemFree(m_entries);
    Unlink();
    if (m_fp)
        fclose(m_fp);
}

// FUNCTION: PINBALL 0x00432110
void TBVolume::Link()
{
    TBVolume* prev = 0;
    for (TBVolume* v = s_head; v; v = v->m_next) {
        if (v->m_priority <= m_priority)
            break;
        prev = v;
    }
    if (prev) {
        m_next = prev->m_next;
        prev->m_next = this;
        return;
    }
    m_next = s_head;
    s_head = this;
}

// FUNCTION: PINBALL 0x00432150
void TBVolume::Unlink()
{
    if (this == s_head) {
        s_head = m_next;
        return;
    }
    for (TBVolume* v = s_head; v; v = v->m_next) {
        if (v->m_next == this) {
            if (v)
                v->m_next = m_next;
            return;
        }
    }
}

// Mount an archive (or a directory: a path without an extension) at `priority`. Remounting the
// same path only changes its priority.
// FUNCTION: PINBALL 0x00432180
bool __fastcall TBVolume::Mount(const char* name, int priority)
{
    if (!name || !*name)
        return false;
    char* path = TBFullPath(0, name);
    TBVolume* v;
    for (v = s_head; v; v = v->m_next) {
        if (TBStrICmp(path, v->m_path) == 0)
            break;
    }
    if (v) {
        if (priority != v->m_priority) {
            v->m_priority = priority;
            v->Unlink();
            v->Link();
        }
        return true;
    }
    if (!TBStrRChr(path, '.') || !TBStrRChr(path, '.')[1]) {
        EnterCriticalSection(&s_volumeLock);
        v = new TBVolume(priority);
        if (v)
            TBStrCpy(v->m_path, path);
        LeaveCriticalSection(&s_volumeLock);
        return v != 0;
    }
    if (g_tbFileOpenHook)
        g_tbFileOpenHook(path, "rb");
    FILE* fp = fopen(path, "rb");
    if (!fp)
        return false;
    short version;
    char sig[12];
    fread(sig, 9, 1, fp);
    fread(&version, 2, 1, fp);
    if (TBStrICmp(sig, "TBVolume") != 0 || version > 2000) {
        fclose(fp);
        return false;
    }
    EnterCriticalSection(&s_volumeLock);
    v = new TBVolume(priority);
    if (!v) {
        fclose(fp);
        LeaveCriticalSection(&s_volumeLock);
        return false;
    }
    TBStrCpy(v->m_path, path);
    v->m_version = version;
    v->m_fp = fp;
    fread(&v->m_count, 2, 1, fp);
    fread(v->m_perm, 4, 1, fp);
    fread(v->m_weights, 0x18, 1, fp);
    v->m_entries = (TBVolumeEntry*)TBMemAlloc(v->m_count * 8, 0);
    if (v->m_entries && fread(v->m_entries, v->m_count * 8, 1, fp)) {
        LeaveCriticalSection(&s_volumeLock);
        return true;
    }
    LeaveCriticalSection(&s_volumeLock);
    delete v;
    return false;
}

// Unmount every volume with this priority; returns how many.
// FUNCTION: PINBALL 0x004323f0
int __fastcall TBVolume::Unmount(int priority)
{
    int n = 0;
    EnterCriticalSection(&s_volumeLock);
    TBVolume* v = s_head;
    while (v) {
        TBVolume* next = v->m_next;
        if (v->m_priority == priority) {
            delete v;
            n++;
        }
        v = next;
    }
    LeaveCriticalSection(&s_volumeLock);
    return n;
}

// Hash of the file-name part of `name` (after the last \\, : or |), up to 23 characters,
// upper-cased: (xor of the bytes * weighted sum) + 4 bytes picked by m_perm. Leaves the
// upper-cased name in m_name.
// DECOMP: the separator test is a `?:` whose false arm is the `:`/`|` `||` (wave 34); the plain
// DECOMP: three-way `||` swaps the hash loop's registers, three separate ifs make p + 1 the IV.
// FUNCTION: PINBALL 0x00432450
int TBVolume::Hash(const char* name)
{
    if (!name)
        return 0;
    // Strip any directory / volume prefix.
    const char* p = name;
    while (*p) {
        if (*p == '\\' ? true : (*p == ':' || *p == '|'))
            name = p + 1;
        p++;
    }
    if (!name || !*name)
        return 0;
    unsigned char c = *name;
    unsigned char buf[24];
    memset(buf, 0, sizeof(buf));
    short sum = 0;
    unsigned char* b = buf;
    const unsigned char* w = m_weights;
    unsigned short x = 0;
    // Upper-cased copy of the first 23 characters; weighted sum and xor of them.
    while (1) {
        if (b >= buf + 23)
            break;
        *b = c;
        if (c >= 'a' && c <= 'z')
            *b = c ^ 0x20;
        sum += (unsigned short)*w * (unsigned short)*b;
        x ^= *b;
        w++;
        b++;
        c = *++name;
        if (!c)
            break;
    }
    int h = 0;
    for (unsigned int j = 0; j < 4; j++)
        h = (h << 8) + buf[m_perm[j]];
    TBStrCpy(m_name, (char*)buf);
    return (short)(sum * x) + h;
}

// First volume at/after `after` (next: strictly after) that has `name`; sets m_foundOffset.
// FUNCTION: PINBALL 0x00432540
TBVolume* __fastcall TBVolume::Find(const char* name, TBVolume* after, bool next)
{
    TBVolume* v;
    if (after)
        v = next ? after->m_next : after;
    else
        v = s_head;
    for (; v; v = v->m_next) {
        if (!v->m_entries) {
            if (TBFile::Exists(v->GetPath(name), true))
                return v;
        } else {
            int h = v->Hash(name);
            for (int i = 0; i < v->m_count; i++) {
                if (v->m_entries[i].hash == h) {
                    long off = v->m_entries[i].offset;
                    v->m_foundHash = h;
                    v->m_foundOffset = off;
                    return v;
                }
            }
        }
    }
    return v;
}

// Directory volume: "dir\\file" (static buffer). Archive: the archive path.
// FUNCTION: PINBALL 0x004325e0
const char* TBVolume::GetPath(const char* name)
{
    if (!m_entries && name) {
        wsprintfA(s_volumePath, "%s\\%s", m_path, TBPathFileName(name));
        return s_volumePath;
    }
    return m_path;
}

// FUNCTION: PINBALL 0x00432630
TBFile::TBFile()
{
    memset(&m_base, 0, 6 * sizeof(int));
}

// FUNCTION: PINBALL 0x00432650
bool TBFile::FindChunk(const char* id, int n)
{
    return false;
}

// FUNCTION: PINBALL 0x00432660
bool TBFile::StartChunk(const char* id)
{
    return false;
}

// FUNCTION: PINBALL 0x00432670
bool TBFile::EndChunk()
{
    return false;
}

// FUNCTION: PINBALL 0x00432680
TBFile::~TBFile()
{
    Close();
}

// FUNCTION: PINBALL 0x00432690
bool __fastcall TBFile::AddVolume(const char* name, int priority)
{
    return TBVolume::Mount(FindFile(name), priority);
}

// FUNCTION: PINBALL 0x004326b0
int __fastcall TBFile::RemoveVolumes(int priority)
{
    return TBVolume::Unmount(priority);
}

// Finds `name` on disk or in a mounted volume; returns the containing path, the offset of the
// data inside it and its size.
// FUNCTION: PINBALL 0x004326c0
bool __fastcall TBFile::Locate(const char* name, char* path, long* offset, long* size)
{
    if (g_tbFileOpenHook)
        g_tbFileOpenHook(name, "rb");
    FILE* fp = fopen(name, "rb");
    if (fp) {
        TBStrCpy(path, name);
        if (offset)
            *offset = 0;
        if (size) {
            fseek(fp, 0, 2);
            *size = ftell(fp);
        }
        fclose(fp);
        return true;
    }
    EnterCriticalSection(&s_volumeLock);
    TBVolume* v;
    for (v = TBVolume::Find(name, 0, true); v; v = TBVolume::Find(name, v, true)) {
        if (g_tbFileOpenHook)
            g_tbFileOpenHook(v->GetPath(name), "rb");
        fp = fopen(v->GetPath(name), "rb");
        if (fp) {
            if (!v->m_entries) {
                TBStrCpy(path, v->GetPath(name));
                if (offset)
                    *offset = 0;
                if (size) {
                    fseek(fp, 0, 2);
                    *size = ftell(fp);
                }
                fclose(fp);
                LeaveCriticalSection(&s_volumeLock);
                return true;
            }
            fseek(fp, v->m_foundOffset, 0);
            char tag[24];
            long len;
            fread(tag, v->m_version < 2000 ? 13 : 24, 1, fp);
            fread(&len, 4, 1, fp);
            fclose(fp);
            if (TBStrICmp(tag, v->m_name) == 0) {
                if (v) {
                    TBStrCpy(path, v->m_path);
                    if (offset)
                        *offset = v->m_foundOffset + 0x1c;   // 24-byte name + size: assumes a version 2000 volume
                    if (size)
                        *size = len;
                }
                break;
            }
        }
    }
    LeaveCriticalSection(&s_volumeLock);
    return v != 0;
}

// Plain fopen first; for reading, fall back to the mounted volumes in priority order.
// FUNCTION: PINBALL 0x004328c0
bool TBFile::Open(const char* name, const char* mode)
{
    if (m_fp || !name || !*name)
        return false;
    if (TBStrChr((char*)name, '|'))
        return OpenInVolume(name, mode);
    if (g_tbFileOpenHook)
        g_tbFileOpenHook(name, mode);
    m_fp = fopen(name, mode);
    if (m_fp)
        return true;
    if (TBStrIChr((char*)mode, 'w') || TBStrIChr((char*)mode, 'a'))
        return false;
    EnterCriticalSection(&s_volumeLock);
    TBVolume* v;
    for (v = TBVolume::Find(name, 0, true); v; v = TBVolume::Find(name, v, true)) {
        if (g_tbFileOpenHook)
            g_tbFileOpenHook(v->GetPath(name), mode);
        m_fp = fopen(v->GetPath(name), mode);
        if (m_fp) {
            if (!v->m_entries) {
                LeaveCriticalSection(&s_volumeLock);
                return true;
            }
            fseek(m_fp, v->m_foundOffset, 0);
            char tag[24];
            fread(tag, v->m_version < 2000 ? 13 : 24, 1, m_fp);
            if (TBStrICmp(tag, v->m_name) == 0)
                break;
            fclose(m_fp);
            m_fp = 0;
        }
    }
    if (!v) {
        LeaveCriticalSection(&s_volumeLock);
        return false;
    }
    fread(&m_size, 4, 1, m_fp);
    m_base = ftell(m_fp);
    m_pos = 0;
    LeaveCriticalSection(&s_volumeLock);
    return true;
}

// "archive|file": opens the file from that archive, mounting it temporarily if needed.
// FUNCTION: PINBALL 0x00432a90
bool TBFile::OpenInVolume(const char* name, const char* mode)
{
    if (m_fp || !name)
        return false;
    if (!TBStrChr((char*)name, '|') || TBStrIChr((char*)mode, 'w') || TBStrIChr((char*)mode, 'a'))
        return false;
    char volPath[300];
    TBStrCpy(volPath, name);
    TBStrCpy(TBStrChr(volPath, '|'), 0);
    TBStrCpy(volPath, TBFullPath(0, volPath));
    const char* file = TBStrChr((char*)name, '|') + 1;
    EnterCriticalSection(&s_volumeLock);
    TBVolume* v;
    for (v = TBVolume::s_head; v && TBStrICmp(volPath, v->m_path) != 0; v = v->m_next)
        ;
    bool temp = false;
    if (!v) {
        if (!TBVolume::Mount(volPath, -1)) {
            LeaveCriticalSection(&s_volumeLock);
            return false;
        }
        temp = true;
        v = TBVolume::s_head;
    }
    if (TBVolume::Find(file, v, false) != v) {
        if (temp && v)
            delete v;
        LeaveCriticalSection(&s_volumeLock);
        return false;
    }
    if (g_tbFileOpenHook)
        g_tbFileOpenHook(v->GetPath(file), mode);
    m_fp = fopen(v->GetPath(file), mode);
    if (m_fp && v->m_entries) {
        fseek(m_fp, v->m_foundOffset, 0);
        char tag[24];
        fread(tag, v->m_version < 2000 ? 13 : 24, 1, m_fp);
        if (TBStrICmp(tag, v->m_name) != 0) {
            fclose(m_fp);
            m_fp = 0;
        } else {
            fread(&m_size, 4, 1, m_fp);
            m_base = ftell(m_fp);
            m_pos = 0;
        }
    }
    if (temp && v)
        delete v;
    LeaveCriticalSection(&s_volumeLock);
    return m_fp != 0;
}

// FUNCTION: PINBALL 0x00432cc0
int TBFile::Close()
{
    int r = -1;
    while (EndChunk())
        ;
    if (m_fp)
        r = fclose(m_fp);
    memset(&m_base, 0, 6 * sizeof(int));
    return r;
}

// Reads are clamped to the end of the packed file when inside a volume.
// FUNCTION: PINBALL 0x00432d00
unsigned int TBFile::Read(void* buf, unsigned int n)
{
    unsigned int r = 0;
    if (m_fp && buf && n) {
        if (m_size) {
            unsigned int left = m_size - m_pos;
            if (n > left)
                n = left;
        }
        r = fread(buf, 1, n, m_fp);
        m_pos += n;
    }
    return r;
}

// FUNCTION: PINBALL 0x00432d50
unsigned int TBFile::Write(const void* buf, unsigned int n)
{
    unsigned int r = 0;
    if (m_fp && buf && n)
        r = fwrite(buf, 1, n, m_fp);
    return r;
}

// FUNCTION: PINBALL 0x00432d80
long TBFile::Tell()
{
    if (!m_fp)
        return -1;
    if (m_size)
        return m_pos;
    return ftell(m_fp);
}

// FUNCTION: PINBALL 0x00432da0
long TBFile::Seek(long off, int whence)
{
    FILE* fp = m_fp;
    if (!fp)
        return -1;
    long r;
    if (m_size) {
        long pos = off;
        if (whence == 1)
            pos = m_pos + off;
        else if (whence == 2)
            pos = m_size - off;
        if (pos < 0)
            pos = 0;
        if ((unsigned long)pos > m_size)
            pos = m_size;
        m_pos = pos;
        r = pos;
        fseek(fp, m_base + pos, 0);
    } else {
        fseek(fp, off, whence);
        r = ftell(m_fp);
    }
    return r;
}

// FUNCTION: PINBALL 0x00432e30
long TBFile::GetSize()
{
    if (!m_fp)
        return 0;
    if (m_size)
        return m_size;
    long pos = Tell();
    Seek(0, 2);
    long size = Tell();
    Seek(pos, 0);
    return size;
}

// Read a 0-terminated string (at most max bytes, 0 = no limit; buf may be 0 to skip it).
// Returns bytes consumed including the terminator.
// FUNCTION: PINBALL 0x00432e80
int TBFile::ReadString(char* buf, int max)
{
    int n = 0;
    if (!max)
        max = -1;
    while (max--) {
        char c;
        n++;
        Read(&c, 1);
        if (buf)
            *buf++ = c;
        if (!c)
            break;
    }
    return n;
}

// Write s with its terminator (truncated to max if max != 0); s = 0 writes an empty string.
// FUNCTION: PINBALL 0x00432ed0
unsigned int TBFile::WriteString(const char* s, unsigned int max)
{
    if (s) {
        unsigned int n = TBStrLen(s) + 1;
        if (max && n > max)
            n = max;
        return Write(s, n);
    }
    char zero = 0;
    return Write(&zero, 1);
}

// FUNCTION: PINBALL 0x00432f20
bool __fastcall TBFile::Exists(const char* path, bool noVolumes)
{
    if (!noVolumes) {
        for (TBVolume* v = TBVolume::Find(path, 0, true); v; v = TBVolume::Find(path, v, true)) {
            FILE* fp = fopen(v->GetPath(path), "rb");
            if (fp) {
                if (!v->m_entries) {
                    fclose(fp);
                    return true;
                }
                fseek(fp, v->m_foundOffset, 0);
                char tag[24];
                fread(tag, v->m_version < 2000 ? 13 : 24, 1, fp);
                fclose(fp);
                if (TBStrICmp(tag, v->m_name) == 0)
                    return true;
            }
        }
    }
    WIN32_FIND_DATAA fd;
    HANDLE h = FindFirstFileA(path, &fd);
    if (h != INVALID_HANDLE_VALUE)
        FindClose(h);
    return h != INVALID_HANDLE_VALUE;
}

// Full path of `name` found in ".", then each mounted directory, then the exe's directory;
// 0 if none has it.
// FUNCTION: PINBALL 0x00433010
char* __fastcall TBFile::FindFile(const char* name)
{
    char* path;
    const char* dir; // set by case 0 before first use; no initialiser (the original has none)
    TBVolume* v = TBVolume::s_head;
    for (int i = 0; i < 3; i++) {
        switch (i) {
        case 0:
            dir = ".";
            break;
        case 1:
            for (; v; v = v->m_next) {
                if (!v->m_entries)
                    break;
            }
            if (v) {
                dir = v->m_path;
                v = v->m_next;
                i = 0;
            }
            break;
        case 2:
            GetModuleFileNameA(g_tbInstance, s_exeDir, 300);
            TBStrCpy(TBPathFileName(s_exeDir), 0);
            dir = s_exeDir;
            break;
        }
        path = TBFullPath(dir, name);
        if (Exists(path, true))
            return path;
    }
    return 0;
}
