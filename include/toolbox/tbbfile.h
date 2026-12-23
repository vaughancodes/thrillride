// TBBFile: chunked ("IFF-like", 4-char ids) binary file on top of TBFile.
// Implemented in toolbox2's range (TBBFile::TBBFile..0x44db..). Declared here because toolbox1 code
// (TBBitmapTable, ...) creates them; toolbox2 should include this header rather than redefine.
// Chunk-state layout recovered by toolbox2 (see include/toolbox2/tbbfile.h).
#ifndef TOOLBOX_TBBFILE_H
#define TOOLBOX_TBBFILE_H

#include "toolbox/tbfile.h"

// Reader view of the +0x20 chunk state (same layout as toolbox2's TBBFileReadState).
struct TBBChunkState {
    int level;              // +0x20 current nesting level (0..2)
    int index;              // +0x24 index of the current chunk among matches (-1: exact)
    unsigned int end[3];    // +0x28 end offset per level (bit31: container chunk)
    unsigned int pos;       // +0x34 start of the current chunk's data
    unsigned int size;      // +0x38 size of the current chunk's data
    char id[3][4];          // +0x3c 4-char id per level
};

// size 0x48
class TBBFile : public TBFile {
public:
    TBBFile();
    ~TBBFile();
    virtual bool FindChunk(const char* id, int n); // 2
    virtual bool StartChunk(const char* id);       // 3
    virtual bool EndChunk();                       // 4

    int m_depth;          // +0x1c writer nesting depth (0..2)
    union {
        // Writer view: m_chunk[depth+2] = start of the open chunk (bit31: has children).
        int m_chunk[10];          // +0x20
        TBBChunkState m_read;     // +0x20 reader view (FindChunk)
    };
};

#endif
