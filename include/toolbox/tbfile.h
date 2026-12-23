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
extern TBFileOpenHook g_tbFileOpenHook;  // 0x489a10

// A search location for files: either a directory (m_entries == 0) or a "TBVolume" archive.
// No vtable, size 0x17c. Kept in a list sorted by descending priority (s_head 0x4898e0).
class TBVolume {
public:
    TBVolume(int priority);                            // 0x4320b0
    ~TBVolume();                                         // 0x4320e0
    void Link();                                         // 0x432110
    void Unlink();                                       // 0x432150
    static bool __fastcall Mount(const char* path, int priority); // 0x432180
    static int __fastcall Unmount(int priority);         // 0x4323f0
    int Hash(const char* name);                          // 0x432450
    static TBVolume* __fastcall Find(const char* name, TBVolume* after, bool next); // 0x432540
    const char* GetPath(const char* name);               // 0x4325e0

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

// vtable 0x467728, size 0x1c. Derived: TBBFile (0x467a84), TBClipboard (0x467930) [toolbox2].
class TBFile {
public:
    TBFile();                                            // 0x432630
    ~TBFile();                                           // 0x432680

    virtual unsigned int Read(void* buf, unsigned int n);        // 0  0x432d00
    virtual unsigned int Write(const void* buf, unsigned int n); // 1  0x432d50
    // Chunk interface, only implemented by TBBFile (IFF-like 4-char chunk ids).
    virtual bool FindChunk(const char* id, int n);       // 2  0x432650 (TBBFile: 0x44d8b0)
    virtual bool StartChunk(const char* id);             // 3  0x432660 (TBBFile: 0x44d770)
    virtual bool EndChunk();                             // 4  0x432670 (TBBFile: 0x44d800)

    // Inline wrapper: the call stays virtual even on a local object (TBFont::Load).
    unsigned int Get(void* buf, unsigned int n) { return Read(buf, n); }

    static bool __fastcall AddVolume(const char* name, int priority); // 0x432690
    static int __fastcall RemoveVolumes(int priority);   // 0x4326b0
    static bool __fastcall Locate(const char* name, char* path, long* offset, long* size); // 0x4326c0
    bool Open(const char* name, const char* mode);       // 0x4328c0
    bool OpenInVolume(const char* name, const char* mode); // 0x432a90 ("volume|file")
    int Close();                                         // 0x432cc0
    long Tell();                                         // 0x432d80
    long Seek(long off, int whence);                     // 0x432da0
    long GetSize();                                      // 0x432e30
    int ReadString(char* buf, int max);                  // 0x432e80
    unsigned int WriteString(const char* s, unsigned int max); // 0x432ed0
    static bool __fastcall Exists(const char* path, bool noVolumes); // 0x432f20
    static char* __fastcall FindFile(const char* name);  // 0x433010

    long m_base;          // +0x04 offset of the file inside the volume
    unsigned long m_size; // +0x08 0 = plain file
    long m_pos;           // +0x0c position relative to m_base
    int m_pad10;          // +0x10 (never used)
    int m_pad14;          // +0x14
    FILE* m_fp;           // +0x18
};

#endif
