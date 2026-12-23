// pbgame.cpp: saved-game memory buffers.
// Up to 10 id-tagged blobs that table code (via the table API) parks here so they can be
// written into / read back from the save file by pbsave.cpp. A fetch hands the data back and
// frees the slot. Stream format: count, then {size, id, bytes} per buffer.
#include "pinball/pbsys.h"

#define PBGAME_FILE "D:\\PB\\GAME\\Source\\pbgame.cpp"
#define MAX_BUFFERS 10

static int s_bufSize[MAX_BUFFERS];   // 0x0047b1c8
static int s_bufId[MAX_BUFFERS];     // 0x0047b1f0
static void* s_buf[MAX_BUFFERS];     // 0x0047b218

static inline int FindBufferId(int id)
{
    for (int i = 0; i < MAX_BUFFERS; i++)
        if (id == s_bufId[i])
            return i;
    return -1;
}

static inline int FindFreeBuffer()
{
    for (int i = 0; i < MAX_BUFFERS; i++)
        if (!s_buf[i])
            return i;
    return -1;
}

void __fastcall PBGame_FreeBuffers();

static inline void WriteInt(TBStream* s, int v)
{
    s->Write(&v, 4);
}

static inline int ReadInt(TBStream* s)
{
    int v;
    s->Read(&v, 4);
    return v;
}

// Copies `size` bytes of data under `id`, replacing an existing buffer with that id.
// FUNCTION: PINBALL 0x00426420
bool __fastcall PBGame_StoreBuffer(void* data, size_t size, int id)
{
    if (!data)
        return false;
    int slot = FindBufferId(id);
    if (slot == -1) {
        slot = FindFreeBuffer();
        if (slot == -1) {
            PBDebugf("need more memory buffers.");
            return false;
        }
    }
    if (s_buf[slot])
        TBMemFree(s_buf[slot]);
    s_buf[slot] = TBMemAlloc(size, 0);
    PBAssert(s_buf[slot] != 0, true, PBGAME_FILE, 0x30a, PB_OUT_OF_MEM);
    memcpy(s_buf[slot], data, size);
    s_bufSize[slot] = size;
    s_bufId[slot] = id;
    return true;
}

// Copies buffer `id` back out and frees it. Fails if it is missing or its size differs.
// FUNCTION: PINBALL 0x00426510
bool __fastcall PBGame_FetchBuffer(void* data, size_t size, int id)
{
    if (data) {
        for (int i = 0; i < MAX_BUFFERS; i++) {
            if (s_buf[i] && s_bufId[i] == id) {
                if (s_bufSize[i] != (int)size) {
                    PBDebugf("memory buffers are being trashed!");
                    return false;
                }
                memcpy(data, s_buf[i], size);
                TBMemFree(s_buf[i]);
                s_buf[i] = 0;
                return true;
            }
        }
    }
    return false;
}

// FUNCTION: PINBALL 0x00426590
bool __fastcall PBGame_SaveBuffers(TBStream* s)
{
    int count = 0;
    for (int i = 0; i < MAX_BUFFERS; i++)
        if (s_buf[i])
            count++;
    WriteInt(s, count);
    for (i = 0; i < MAX_BUFFERS; i++) {
        if (s_buf[i]) {
            WriteInt(s, s_bufSize[i]);
            WriteInt(s, s_bufId[i]);
            s->Write(s_buf[i], s_bufSize[i]);
        }
    }
    return true;
}

// Replaces all buffers with the ones in the stream (slots are filled from 0 in file order).
// FUNCTION: PINBALL 0x00426620
bool __fastcall PBGame_LoadBuffers(TBStream* s)
{
    int count = ReadInt(s);
    PBGame_FreeBuffers();
    for (int i = 0; i < count; i++) {
        s_bufSize[i] = ReadInt(s);
        s_bufId[i] = ReadInt(s);
        s_buf[i] = TBMemAlloc(s_bufSize[i], 0);
        PBAssert(s_buf[i] != 0, true, PBGAME_FILE, 0x35b, PB_OUT_OF_MEM);
        if (!s_buf[i]) {
            PBDebugf("Failed to allocate memory!");
            return false;
        }
        s->Read(s_buf[i], s_bufSize[i]);
    }
    return true;
}

// FUNCTION: PINBALL 0x004266f0
void __fastcall PBGame_FreeBuffers()
{
    for (int i = 0; i < MAX_BUFFERS; i++) {
        if (s_buf[i]) {
            TBMemFree(s_buf[i]);
            s_buf[i] = 0;
        }
    }
}
