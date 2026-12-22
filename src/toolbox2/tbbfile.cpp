// TBBFile: chunked binary file. A chunk is a 4-char id, a u32 size and the data; bit 31 of
// the size marks a container whose data is more chunks. Writing nests up to 2 levels (the
// size is patched in by EndChunk); reading tracks up to 3 levels, level 0 being the file.
#include "toolbox2/tb2common.h"
#include "toolbox/tbbfile.h"
#include <string.h>

#define m_rd m_read
#define m_state m_chunk

static const char s_zeroSize[4] = {0, 0, 0, 0};   // size placeholder until EndChunk

// FUNCTION: PINBALL 0x0044d710
TBBFile::TBBFile()
{
    memset(m_state, 0, sizeof(m_chunk));
    m_depth = 0;
}

// Closes any chunks still open so their sizes get written.
// FUNCTION: PINBALL 0x0044d740
TBBFile::~TBBFile()
{
    while (m_depth && EndChunk())
        ;
}

// Writes a chunk header (id must be exactly 4 chars) and opens it. On a write error the file
// position is put back. Returns false if the id is bad, nesting is full or the write fails.
// FUNCTION: PINBALL 0x0044d770
bool TBBFile::StartChunk(const char* id)
{
    if (id && TBStrLen(id) == 4 && m_depth < 2) {
        m_state[m_depth + 2] = Tell();
        if (Write(id, 4) == 4 && Write(s_zeroSize, 4) == 4) {
            if (m_depth)
                m_state[m_depth + 1] |= 0x80000000;   // parent now has children
            m_depth++;
            return true;
        }
        Seek(m_state[m_depth + 2], 0);
    }
    return false;
}

// Closes the innermost chunk: seeks back, writes its data size (with the container bit) and
// returns to the end. With nothing open it just clears the state.
// FUNCTION: PINBALL 0x0044d800
bool TBBFile::EndChunk()
{
    if (m_depth == 0) {
        memset(m_state, 0, sizeof(m_chunk));
        return false;
    }
    unsigned int end = Tell();
    int size = end - (m_state[m_depth + 1] & 0x7fffffff) - 8;
    if (size < 0)
        return false;
    if (!Seek(-4 - size, 1))
        return false;
    if (m_state[m_depth + 1] & 0x80000000)
        size |= 0x80000000;
    int hdr = size;
    bool ok = Write(&hdr, 4) != 0;
    Seek(end, 0);
    if (ok)
        m_depth--;
    return ok;
}

// Walks to the n-th chunk matching a path of 4-char ids (e.g. "ROOTCHLD"), leaving the file
// at its data. The first call checks the file starts with a printable id and records the file
// size as the level-0 end. Repeated calls on the same path continue from the last match
// instead of rescanning. On failure the previous position and state are restored.
// FUNCTION: PINBALL 0x0044d8b0
bool TBBFile::FindChunk(const char* path, int n)
{
    int len = TBStrLen(path);
    if (len < 4 || len % 4 != 0 || len > 8)
        return false;
    if (m_rd.end[0] == 0) {
        char hdr[4];
        Read(hdr, 4);
        Seek(-4, 1);
        for (int i = 0; i < 4; i++)
            if (hdr[i] <= ' ')
                return false;
        Seek(0, 2);
        m_rd.end[0] = Tell() | 0x80000000;
    }
    TBBChunkState saved = m_rd;
    int count;
    if (TBStrNCmp(path, m_rd.id[0], 9) == 0) {
        if (m_rd.index == 0 && Tell() == m_rd.pos)
            return true;
        int idx = m_rd.index;
        if (idx == -1) {
            Seek(m_rd.pos, 0);
            return true;
        }
        if (idx != 0) {
            if (n != 0) {
                count = n;
                if (idx < n) {
                    n -= idx;
                    goto scan;
                }
                if (idx <= n) {
                    Seek(m_rd.pos, 0);
                    return true;
                }
                goto reset;
            }
            count = idx + 1;
            n = 1;
            goto scan;
        }
        count = n;
        if (n != 0)
            goto reset;
        n = 1;
        goto scan;
    }
    if (n > 0)
        count = n;
    else {
        n = 1;
        count = 0;
    }
    if (count == 0)
        goto scan;
reset:
    {
        unsigned int e = m_rd.end[0];
        memset(m_chunk, 0, sizeof(m_chunk));
        m_rd.end[0] = e;
        Seek(0, 0);
    }
scan:
    if (!(m_rd.end[m_rd.level] & 0x80000000))
        m_rd.pos += m_rd.size;
    Seek(m_rd.pos, 0);
    while (n--) {
        for (;;) {
            int lv;
            unsigned int e;
            lv = m_rd.level;
            e = m_rd.end[lv];
            if ((e & 0x7fffffff) == m_rd.pos) {
                if (lv == 0)
                    goto fail;
                m_rd.level = lv - 1;
                continue;
            }
            if (!(e & 0x80000000)) {   // plain data chunk: skip over it
                m_rd.pos += m_rd.size;
                Seek(m_rd.pos, 0);
                continue;
            }
            if (Read(m_rd.id[lv], 4) != 4)
                goto fail;
            if (++m_rd.level > 2)
                goto fail;
            m_rd.id[m_rd.level][0] = 0;
            m_rd.pos += 8;
            int sz;
            Read(&sz, 4);
            m_rd.size = sz;
            m_rd.end[m_rd.level] = m_rd.pos + sz;
            m_rd.size &= 0x7fffffff;
            if (m_rd.size >= (m_rd.end[0] & 0x7fffffff))   // bigger than the file: corrupt
                goto fail;
            if (m_rd.level * 4 == len && TBStrNCmp(m_rd.id[0], path, len) == 0)
                break;
            if (0)   // DECOMP: code-free stand-in; without it the inner loop's break path is rotated
                goto scan;
        }
    }
    m_rd.index = count;
    return true;
fail:
    m_rd = saved;
    Seek(m_rd.pos, 0);
    return false;
}
