// Toolbox sound front end. Sound ids are global numbers; each TBSoundDevice (DirectSound
// buffers, streamed music, ...) registers itself in g_tbSoundDevices and claims the id range
// [m_base, m_base + m_range]. The TBSound_* calls route an id to its device; id -1 means
// "every device". Also the .wav loader shared by the devices.
#include <string.h>
#include "toolbox2/tbsound.h"
#include "toolbox/tbsound.h"
#include "toolbox/tbfile.h"
#include "toolbox/tbextern.h"

TBSoundDevice* g_tbSoundDevices;  // 0x48b44c
extern int g_tbError;             // 0x48da98

// FUNCTION: PINBALL 0x00441170
void __fastcall TBSoundCloseAll()
{
    TBSoundDevice* d = g_tbSoundDevices;
    while (d) {
        TBSoundDevice* next = d->m_next;
        d->Close();
        d = next;
    }
}

// FUNCTION: PINBALL 0x00441190
TBSoundDevice* __fastcall TBSoundFindDevice(unsigned int id)
{
    TBSoundDevice* d;
    for (d = g_tbSoundDevices; d; d = d->m_next)
        if (d->m_base <= id && d->m_base + d->m_range >= id)
            break;
    if (!d)
        g_tbError = 15;     // no device owns this id
    return d;
}

// FUNCTION: PINBALL 0x004411d0
unsigned int __fastcall TBSound_Play(unsigned int id, unsigned int prio, unsigned int flags, int pan, int vol, int freq)
{
    TBSoundDevice* d = TBSoundFindDevice(id);
    if (!d)
        return 0;
    return d->Play(id, prio, flags, pan, vol, freq);
}

// FUNCTION: PINBALL 0x00441210
void __fastcall TBSound_Stop(unsigned int id)
{
    if (id == (unsigned int)-1) {
        for (TBSoundDevice* d = g_tbSoundDevices; d; d = d->m_next)
            d->Stop(d->m_base);     // DECOMP: passes the device's base id, not -1
    } else {
        TBSoundDevice* d = TBSoundFindDevice(id);
        if (d)
            d->Stop(id);
    }
}

// FUNCTION: PINBALL 0x00441250
int __fastcall TBSound_IsPlaying(unsigned int id)
{
    TBSoundDevice* d = TBSoundFindDevice(id);
    if (!d)
        return 0;
    return d->IsPlaying(id);
}

// FUNCTION: PINBALL 0x00441270
void __fastcall TBSound_Idle()
{
    for (TBSoundDevice* d = g_tbSoundDevices; d; d = d->m_next)
        d->Idle();
}

// FUNCTION: PINBALL 0x00441290
int __fastcall TBSound_Load(unsigned int id)
{
    TBSoundDevice* d = TBSoundFindDevice(id);
    if (!d)
        return 0;
    return d->Load(id);
}

// FUNCTION: PINBALL 0x004412b0
int __fastcall TBSound_Unload(unsigned int id)
{
    if (id == (unsigned int)-1) {
        for (TBSoundDevice* d = g_tbSoundDevices; d; d = d->m_next)
            d->Unload(d->m_base);
        return 1;
    }
    TBSoundDevice* d = TBSoundFindDevice(id);
    if (d)
        return d->Unload(id);
    return 0;
}

// FUNCTION: PINBALL 0x00441300
int __fastcall TBSound_SetVolume(unsigned int id, int vol)
{
    TBSoundDevice* d = TBSoundFindDevice(id);
    if (!d)
        return 0;
    return d->SetVolume(id, vol);
}

// FUNCTION: PINBALL 0x00441320
int __fastcall TBSound_Suspend(unsigned int id, int on)
{
    if (id == (unsigned int)-1) {
        for (TBSoundDevice* d = g_tbSoundDevices; d; d = d->m_next)
            d->Suspend(on);
        return 0;
    }
    TBSoundDevice* d = TBSoundFindDevice(id);
    if (d)
        return d->Suspend(on);
    return 0;
}

// FUNCTION: PINBALL 0x00441360
const char* __fastcall TBSoundGetPath(unsigned int id)
{
    TBSoundDevice* d = TBSoundFindDevice(id);
    if (!d)
        return 0;
    return d->GetName(id);
}

// FUNCTION: PINBALL 0x00441380
void __fastcall TBSoundNotify(unsigned int id, int what)
{
    TBSoundDevice* d = TBSoundFindDevice(id);
    if (d)
        d->Notify(what);
}

// Loads a .wav (RIFF/WAVE/fmt/data) or 'TBW1' compressed wave; with `header` only the
// 0x2c-byte header is read (and not decompressed).
// FUNCTION: PINBALL 0x004413a0
void* __fastcall TBSoundLoadWave(const char* path, int header)
{
    TBFile f;
    if (!f.Open(path, "rb"))
        return 0;
    f.Seek(0, 2);
    unsigned int size = f.Tell();
    f.Seek(0, 0);
    if (header && size > sizeof(TBWaveHeader))
        size = sizeof(TBWaveHeader);
    TBWaveHeader* p = (TBWaveHeader*)TBMemAlloc(size, 0);
    if (!p) {
        TBError("TBSound::ReadWave();\nUnable to allocate memory for wave file (%s).  %d bytes needed.",
                path, size);
        return 0;
    }
    f.Read(p, size);
    if (p->riff == '1WBT') {    // 'TBW1' (multi-char constants are byte-reversed)
        if (!header)
            p = TBSoundDecompress(p);
    } else if (p->riff != 'FFIR' || p->wave != 'EVAW' || p->fmt != ' tmf' || p->data != 'atad') {
        TBMemFree(p);
        p = 0;
    }
    return p;
}

// Expands a 'TBW1' wave into a new PCM block (header copied, dataSize = PCM bytes) and frees
// src, also on failure.
// FUNCTION: PINBALL 0x004414a0
TBWaveHeader* __fastcall TBSoundDecompress(TBWaveHeader* src)
{
    TBWaveHeader hdr = *src;
    TBWaveHeader* dst = (TBWaveHeader*)TBMemAlloc(hdr.dataSize + sizeof(TBWaveHeader), 0);
    if (!dst) {
        TBError("TBSound::Decompress();\nDecompression failed.");
        if (src)
            TBMemFree(src);
        return 0;
    }
    *dst = hdr;
    short bits = hdr.bits;
    TBWaveDecoder d;
    memset(&d, 0, sizeof(d));
    d.bits = bits;
    d.size = hdr.dataSize;
    d.samples = hdr.dataSize / (bits / 4);
    d.bits = bits;
    d.size = hdr.dataSize;
    d.src = src + 1;        // sample data follows the 0x2c-byte header in both blocks
    d.step = 7;
    d.dst = dst + 1;
    TBWaveDecode(&d, hdr.dataSize);
    TBMemFree(src);
    return dst;
}

// Devices link themselves in on construction, newest first.
// FUNCTION: PINBALL 0x00441570
TBSoundDevice::TBSoundDevice()
{
    memset(&m_next, 0, 3 * sizeof(int));
    m_next = g_tbSoundDevices;
    g_tbSoundDevices = this;
}

// FUNCTION: PINBALL 0x004415a0
TBSoundDevice::~TBSoundDevice()
{
    if (g_tbSoundDevices == this) {
        g_tbSoundDevices = m_next;
        return;
    }
    for (TBSoundDevice* d = g_tbSoundDevices; d; d = d->m_next) {
        if (d->m_next == this) {
            d->m_next = m_next;
            return;
        }
    }
}

// DECOMP: base-class no-op virtuals (most ICF-folded with identical bodies elsewhere).
void TBSoundDevice::Close() {}

// FUNCTION: PINBALL 0x004415e0
unsigned int TBSoundDevice::Play(unsigned int, unsigned int, unsigned int, int, int, int)
{
    return 0;
}

void TBSoundDevice::Stop(unsigned int) {}
void TBSoundDevice::Idle() {}
int TBSoundDevice::Load(unsigned int) { return 0; }
int TBSoundDevice::Unload(unsigned int) { return 0; }
int TBSoundDevice::IsPlaying(unsigned int) { return 0; }
int TBSoundDevice::Enable(int) { return 0; }
int TBSoundDevice::Suspend(int) { return 0; }

// FUNCTION: PINBALL 0x004415f0
int TBSoundDevice::SetVolume(unsigned int, int)
{
    return 0;
}

int TBSoundDevice::SetPan(unsigned int, int) { return 0; }
int TBSoundDevice::SetFreq(unsigned int, int) { return 0; }
int TBSoundDevice::Reserved(int) { return 0; }
void TBSoundDevice::Notify(int) {}
const char* TBSoundDevice::GetName(unsigned int) { return 0; }
