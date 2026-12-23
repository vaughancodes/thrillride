// TBFile: stdio-backed file, optionally a window [m_base, m_base+m_size) inside a TBVolume.
#ifndef TOOLBOX_TBFILE_H
#define TOOLBOX_TBFILE_H

#include <stdio.h>
#include <string.h>

struct TBVolumeEntry {
    int hash;
    long offset;
};

typedef void (__fastcall *TBFileOpenHook)(const char* path, const char* mode);
extern TBFileOpenHook g_tbFileOpenHook;

// A search location for files: either a directory (m_entries == 0) or a "TBVolume" archive.
// No vtable, size 0x17c. Kept in a list sorted by descending priority (s_head).
class TBVolume {
public:
    TBVolume(int priority);
    ~TBVolume();
    void Link();
    void Unlink();
    static bool __fastcall Mount(const char* path, int priority);
    static int __fastcall Unmount(int priority);
    int Hash(const char* name);
    static TBVolume* __fastcall Find(const char* name, TBVolume* after, bool next);
    const char* GetPath(const char* name);

    TBVolume* m_next;            // +0x000
    unsigned int m_priority;     // +0x004
    unsigned short m_count;      // +0x008
    unsigned short m_version;    // +0x00a <2000: 13-byte entry names, 2000: 24-byte
    char m_path[300];            // +0x00c
    TBVolumeEntry* m_entries;    // +0x138
    unsigned char m_perm[4];     // +0x13c name byte indices mixed into the hash
    unsigned char m_weights[24]; // +0x140 per-character hash weights
    FILE* m_fp;                  // +0x158 archive kept open while mounted
    long m_foundOffset;          // +0x15c result of the last Find
    int m_foundHash;             // +0x160
    char m_name[24];             // +0x164 last hashed name (upper case), checked against the entry

    static TBVolume* s_head;
};

// size 0x1c. Derived: TBBFile, TBClipboard [toolbox2].
class TBFile {
public:
    TBFile();
    ~TBFile();

    virtual unsigned int Read(void* buf, unsigned int n);        // 0
    virtual unsigned int Write(const void* buf, unsigned int n); // 1
    // Chunk interface, only implemented by TBBFile (IFF-like 4-char chunk ids).
    virtual bool FindChunk(const char* id, int n);       // 2 (TBBFile)
    virtual bool StartChunk(const char* id);             // 3 (TBBFile)
    virtual bool EndChunk();                             // 4 (TBBFile)

    // Inline wrapper: the call stays virtual even on a local object (TBFont::Load).
    unsigned int Get(void* buf, unsigned int n) { return Read(buf, n); }

    static bool __fastcall AddVolume(const char* name, int priority);
    static int __fastcall RemoveVolumes(int priority);
    static bool __fastcall Locate(const char* name, char* path, long* offset, long* size);
    bool Open(const char* name, const char* mode);
    bool OpenInVolume(const char* name, const char* mode); // "volume|file"
    int Close();
    long Tell();
    long Seek(long off, int whence);
    long GetSize();
    int ReadString(char* buf, int max);
    unsigned int WriteString(const char* s, unsigned int max);
    static bool __fastcall Exists(const char* path, bool noVolumes);
    static char* __fastcall FindFile(const char* name);

    long m_base;          // +0x04 offset of the file inside the volume
    unsigned long m_size; // +0x08 0 = plain file
    long m_pos;           // +0x0c position relative to m_base
    int m_pad10;          // +0x10 (never used)
    int m_pad14;          // +0x14
    FILE* m_fp;           // +0x18
};

#endif
