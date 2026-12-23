// DirectSound sound devices. A device owns a range of sound ids (m_base .. m_base + m_range;
// m_base itself means "all of mine"); sound id n is the file "sx_nnnn.wav". All devices share
// one IDirectSound, 16 voices (g_tbChannels) and a 500-entry cache of loaded buffers
// (g_tbSamples, reference counted). TBSoundDeviceDirect plays whole files from static buffers;
// TBSoundDeviceDirectStream streams from disk into a ring buffer, optionally ADPCM ('TBW1')
// compressed, refilled every 50 ms by a multimedia timer. The timer runs on its own thread:
// channel fields are guarded by g_tbSoundCS and the per-channel TB_LOCK byte.
// Play returns a handle (channel | TB_SOUND_HANDLE) that the other calls accept instead of an id.
// Volumes are 0..100 (< 0 = device volume), pan -127..127, frequency in Hz (0 = original).
#include <string.h>
#include "toolbox2/tbsound.h"

typedef HRESULT (WINAPI* TBDSCreate)(LPGUID, LPDIRECTSOUND*, LPUNKNOWN);

// Closes the DirectSound device on exit if the game never did.
struct TBSoundCleanup {
    TBSoundCleanup() { }
    ~TBSoundCleanup()
    {
        if (g_tbSoundRefs > 0 && g_tbDSound) {
            TBSoundDevice* dev = new TBSoundDeviceDirect;
            g_tbSoundRefs = 1;
            dev->Close();
        }
    }
};

// FUNCTION: PINBALL 0x0044ab20
// SYMBOL: _$E4

// FUNCTION: PINBALL 0x0044ab30
// SYMBOL: _$E1

// FUNCTION: PINBALL 0x0044ab40
// SYMBOL: _$E3

// FUNCTION: PINBALL 0x0044ab50
// SYMBOL: _$E2
static TBSoundCleanup s_tbSoundCleanup;

static inline void TBSoundStartTimer()
{
    if (timeBeginPeriod(50) == 0) {   // 50 ms period, 10 ms resolution
        g_tbSoundTimer = timeSetEvent(50, 10, TBSoundTimerProc, 0, TIME_PERIODIC);
        if (!g_tbSoundTimer)
            timeEndPeriod(50);
        else
            g_tbSoundTime = timeGetTime();   // cleared by the first tick; see Idle
    }
}

// FUNCTION: PINBALL 0x0044ab90
TBSoundDeviceDirect::TBSoundDeviceDirect()
{
    m_enabled = 1;
    m_volume = 100;
    m_suspended = 0;
}

// FUNCTION: PINBALL 0x0044abc0
TBSoundDeviceDirect::~TBSoundDeviceDirect()
{
}

// Creates a device for ids base..base+range. The first device loads DSOUND.DLL (or dll),
// creates DirectSound (priority level, falling back to normal) and starts the timer.
// Returns 1, or 0 with g_tbError 13 (ids already taken), 14 (DirectSound failed), 8 (no memory).
// FUNCTION: PINBALL 0x0044abd0
int __fastcall TBSoundOpenDirect(unsigned int base, unsigned int range, const char* dll, int stream)
{
    if (TBSoundFindDevice(base) || TBSoundFindDevice(base + range)) {
        g_tbError = 13;
        return 0;
    }
    if (!g_tbSoundRefs) {
        if (!dll)
            dll = "DSOUND.DLL";
        TBDSCreate create;
        g_tbDSoundLib = LoadLibraryA(dll);
        if (!g_tbDSoundLib
            || (create = (TBDSCreate)GetProcAddress(g_tbDSoundLib, "DirectSoundCreate"), !g_tbDSoundLib)   // DECOMP: retests the lib, as the original
            || !create
            || create(0, &g_tbDSound, 0)
            || (g_tbDSound->SetCooperativeLevel(g_tbHwnd, DSSCL_PRIORITY)
                && g_tbDSound->SetCooperativeLevel(g_tbHwnd, DSSCL_NORMAL))) {
            if (g_tbDSound)
                g_tbDSound->Release();
            g_tbDSound = 0;
            g_tbError = 14;
            return 0;
        }
        InitializeCriticalSection(&g_tbSoundCS);
        for (int i = 0; i < TB_SOUND_CHANNELS; i++)
            g_tbChannels[i].sample = -1;
        TBSoundStartTimer();
        if (!g_tbSoundDecomp)
            g_tbSoundDecomp = (char*)TBMemAlloc(0xac00, 0);   // ADPCM input buffer, grown on demand
        TBStrCpy(g_tbSoundStr, ".wav");
    }
    g_tbSoundRefs++;
    TBSoundDeviceDirect* dev;
    if (stream)
        dev = new TBSoundDeviceDirectStream;
    else
        dev = new TBSoundDeviceDirect;
    if (!dev) {
        g_tbError = 8;
        return 0;
    }
    dev->m_stream = stream;
    dev->m_range = range;
    dev->m_base = base;
    return 1;
}

// Sets the primary buffer format (0 = keep the current value) and starts it playing so the
// mixer stays running between sounds.
// FUNCTION: PINBALL 0x0044add0
void __fastcall TBSoundSetFormat(unsigned int channels, unsigned int rate, unsigned int bits)
{
    if (!channels)
        channels = g_tbSoundChans;
    if (!rate)
        rate = g_tbSoundRate;
    if (!bits)
        bits = g_tbSoundBits;
    if ((channels || rate || bits) && g_tbDSound) {
        IDirectSoundBuffer* prim;
        DSBUFFERDESC desc;
        memset(&desc, 0, sizeof(desc));
        desc.dwSize = sizeof(desc);
        desc.dwFlags = DSBCAPS_PRIMARYBUFFER;
        if (g_tbDSound->CreateSoundBuffer(&desc, &prim, 0) == 0) {
            WAVEFORMATEX wf;
            memset(&wf, 0, sizeof(wf));
            wf.wFormatTag = WAVE_FORMAT_PCM;
            wf.nChannels = (WORD)channels;
            wf.nSamplesPerSec = rate;
            wf.wBitsPerSample = (WORD)bits;
            wf.nAvgBytesPerSec = (int)bits / 8 * channels * rate;
            wf.nBlockAlign = (WORD)((int)(channels * bits) / 8);
            if (prim->SetFormat(&wf) == 0) {
                g_tbSoundChans = wf.nChannels;
                g_tbSoundRate = wf.nSamplesPerSec;
                g_tbSoundBits = wf.wBitsPerSample;
            }
            prim->SetVolume(0);
            prim->SetPan(0);
            prim->SetFrequency(0);
            prim->Play(0, 0, DSBPLAY_LOOPING);
            prim->Release();
        }
    }
}

// Releases this device; the last one also stops everything and shuts DirectSound down.
// FUNCTION: PINBALL 0x0044af30
void TBSoundDeviceDirect::Close()
{
    if (--g_tbSoundRefs == 0 && g_tbDSound) {
        if (g_tbSoundTimer) {
            timeKillEvent(g_tbSoundTimer);
            timeEndPeriod(50);
            g_tbSoundTimer = 0;
        }
        TBSoundChannel* c = g_tbChannels;
        for (int n = TB_SOUND_CHANNELS; n; n--, c++) {
            TB_LOCK(c->lock);
            if (c->buf) {
                c->buf->Stop();
                c->buf->Release();
            }
            if (c->fp)
                fclose(c->fp);
            c->sample = -1;
            c->buf = 0;
            c->fp = 0;
            c->streaming = 0;
            c->lock = 0;
        }
        for (int i = 0; i < TB_SOUND_SAMPLES; i++) {
            TBSoundSample* s = &g_tbSamples[i];
            if (s->buf)
                s->buf->Release();
            int size = s->size;
            s->buf = 0;
            s->refs = 0;
            s->id = 0;
            s->size = 0;
            g_tbSoundBytes -= size;
        }
        if (g_tbDSound) {
            g_tbDSound->Release();
            g_tbDSound = 0;
        }
        if (g_tbDSoundLib) {
            FreeLibrary(g_tbDSoundLib);
            g_tbDSoundLib = 0;
        }
        if (g_tbSoundDecomp)
            TBMemFree(g_tbSoundDecomp);
        g_tbSoundDecomp = 0;
        DeleteCriticalSection(&g_tbSoundCS);
        delete this;
    } else
        delete this;
}

// Plays sound id on a free voice, or steals the lowest-priority voice not above prio (flags & 1:
// only strictly lower ones). flags: 2 loop, 4 don't start if this id is already playing,
// 8 only if already cached (adds a reference). Returns a channel handle or 0.
// DECOMP: status declared before the lock (in the inner block it lands in vol's dead slot).
// FUNCTION: PINBALL 0x0044b0b0
unsigned int TBSoundDeviceDirect::Play(unsigned int id, unsigned int prio, unsigned int flags, int pan, int vol, int freq)
{
    Reap();
    id &= ~TB_SOUND_HANDLE;
    if (id == m_base)
        return 0;
    if (m_suspended)
        return 0;
    if (!m_enabled)
        return 0;
    if (!g_tbDSound) {
        Suspend(0);
        if (!g_tbDSound)
            return 0;
    }
    if (DBVolume(vol) < -6000)   // below -60 dB: not worth a voice
        return 0;
    int i;
    if (flags & 4) {
        for (i = 0; i < TB_SOUND_CHANNELS; i++) {
            if (g_tbChannels[i].sample >= 0 && g_tbSamples[g_tbChannels[i].sample].id == id)
                return 0;
        }
    }
    int bestIdx;
    TBSoundChannel* best = 0;
    unsigned int minp = prio;
    TBSoundChannel* ch = 0;
    int idx;
    for (i = 0; i < TB_SOUND_CHANNELS; i++) {
        if (g_tbChannels[i].sample < 0) {
            ch = &g_tbChannels[i];
            idx = i;
            break;
        }
        if (g_tbChannels[i].priority <= (int)minp) {
            best = &g_tbChannels[i];
            minp = best->priority;
            bestIdx = i;
        }
    }
    if (!ch) {
        if (!best)
            return 0;
        if (!((unsigned int)minp < prio || !(flags & 1)))
            return 0;
        ch = best;
        idx = bestIdx;
    }
    if (ch->buf)
        Stop(idx | TB_SOUND_HANDLE);
    DWORD status;
    EnterCriticalSection(&g_tbSoundCS);
    ch->lock = 1;
    int s = Cache(id, (~flags >> 3) & 1);
    if (s >= 0) {
        if (flags & 8)
            g_tbSamples[s].refs++;
        if (g_tbDSound->DuplicateSoundBuffer(g_tbSamples[s].buf, &ch->buf) == 0 && ch->buf) {
            IDirectSoundBuffer* b = ch->buf;
            b->SetVolume(DBVolume(vol));
            int p;   // full left/right at the ends, otherwise at most 20 dB
            if (pan <= -127)
                p = -10000;
            else if (pan >= 127)
                p = 10000;
            else
                p = pan * 2000 / 127;
            ch->buf->SetPan(p);
            // DECOMP: one conditional expression (0 stays 0, else clamped to 100..100000); the if-chain
            // DECOMP: form puts freq in eax instead of the original's ecx.
            ch->buf->SetFrequency(!freq ? 0 : freq <= 100 ? 100 : freq >= 100000 ? 100000 : freq);
            ch->buf->GetStatus(&status);
            if ((status == DSBSTATUS_BUFFERLOST && !Stream(idx, 1))   // lost: reload the data from disk
                || ch->buf->Play(0, 0, (flags >> 1) & 1) != 0) {
                ch->buf->Release();
                ch->buf = 0;
                Cache(id, -1);
                ch->sample = -1;
            } else {
                ch->compressed = 0;
                ch->streaming = 0;
                ch->sample = (short)s;
                ch->lock = 0;
                ch->priority = prio;
                LeaveCriticalSection(&g_tbSoundCS);
                return idx | TB_SOUND_HANDLE;
            }
        }
    }
    ch->lock = 0;
    LeaveCriticalSection(&g_tbSoundCS);
    return 0;
}

// Stops one id or handle; m_base stops every sound of this device.
// DECOMP: the found voice `break`s to the one LeaveCriticalSection (a return inside the loop keeps
// DECOMP: ebp pushed at entry; the original shrink-wraps it).
// FUNCTION: PINBALL 0x0044b410
void TBSoundDeviceDirect::Stop(unsigned int id)
{
    if (id == m_base) {
        for (int j = 0; j < TB_SOUND_CHANNELS; j++) {
            if (g_tbChannels[j].buf) {
                unsigned int s = g_tbSamples[g_tbChannels[j].sample].id;
                if (s >= m_base && s <= m_base + m_range)
                    Stop(s);
            }
        }
    } else {
    EnterCriticalSection(&g_tbSoundCS);
    Reap();
    TBSoundChannel* c = g_tbChannels;
    for (int i = 0; i < TB_SOUND_CHANNELS; c++, i++) {
        if (id & TB_SOUND_HANDLE) {
            c = &g_tbChannels[id ^ TB_SOUND_HANDLE];
            if (c->sample >= 0)
                id = g_tbSamples[c->sample].id;
            i = TB_SOUND_CHANNELS;
        }
        if (c->sample >= 0 && g_tbSamples[c->sample].id == id && Cache(id, -1) >= 0) {
            TB_LOCK(c->lock);
            if (c->buf) {
                c->buf->Stop();
                c->buf->Release();
                c->buf = 0;
            }
            if (c->fp) {
                fclose(c->fp);
                c->fp = 0;
            }
            c->streaming = 0;
            c->lock = 0;
            c->sample = -1;
            break;
        }
    }
    LeaveCriticalSection(&g_tbSoundCS);
    }
}

// For a handle returns the id playing on that voice (0 if none); for an id 1 if playing.
// FUNCTION: PINBALL 0x0044b580
int TBSoundDeviceDirect::IsPlaying(unsigned int id)
{
    Reap();
    TBSoundChannel* c = g_tbChannels;
    for (int i = 0; i < TB_SOUND_CHANNELS; c++, i++) {
        if (id & TB_SOUND_HANDLE) {
            TBSoundChannel* h = &g_tbChannels[id ^ TB_SOUND_HANDLE];
            if (h->sample < 0)
                return 0;
            return g_tbSamples[h->sample].id;
        }
        if (c->sample >= 0 && g_tbSamples[c->sample].id == id)
            return 1;
        if (c->sample >= 0 && id == m_base && g_tbSamples[c->sample].id > m_base
                && g_tbSamples[c->sample].id <= m_base + m_range)
            return 1;
    }
    return 0;
}

// FUNCTION: PINBALL 0x0044b640
int TBSoundDeviceDirect::Load(unsigned int id)
{
    if (!m_suspended && Cache(id, 1) >= 0)
        return 1;
    return 0;
}

// Drops a reference to id and frees its buffer once nothing else holds or plays it;
// m_base unloads everything.
// FUNCTION: PINBALL 0x0044b670
int TBSoundDeviceDirect::Unload(unsigned int id)
{
    int s;
    if (id != m_base || m_stream) {
        s = Cache(id, 0);
        if (s < 0)
            return 0;
        int n = g_tbSamples[s].refs;
        for (int i = 0; i < TB_SOUND_CHANNELS; i++) {
            if (g_tbChannels[i].sample == s)
                n--;
        }
        if (n > 0) {
            g_tbSamples[s].refs--;
            n--;
        }
        if (n > 0)
            return 0;
    }
    TBSoundChannel* c = g_tbChannels;
    for (int k = TB_SOUND_CHANNELS; k; k--, c++) {
        if (c->sample >= 0 && (g_tbSamples[c->sample].id == id || id == m_base)) {
            TB_LOCK(c->lock);
            if (c->buf) {
                c->buf->Stop();
                c->buf->Release();
                c->buf = 0;
            }
            if (c->fp) {
                fclose(c->fp);
                c->fp = 0;
            }
            c->lock = 0;
            c->streaming = 0;
            c->sample = -1;
        }
    }
    if (id == m_base) {
        for (int i = 0; i < TB_SOUND_SAMPLES; i++) {
            TBSoundSample* p = &g_tbSamples[i];
            if (p->buf)
                p->buf->Release();
            g_tbSoundBytes -= p->size;
            p->buf = 0;
            p->refs = 0;
            p->id = 0;
            p->size = 0;
        }
    } else {
        if (g_tbSamples[s].buf)
            g_tbSamples[s].buf->Release();
        g_tbSoundBytes -= g_tbSamples[s].size;
        g_tbSamples[s].buf = 0;
        g_tbSamples[s].refs = 0;
        g_tbSamples[s].id = 0;
        g_tbSamples[s].size = 0;
    }
    TBSoundNotify(id, -1);
    return 1;
}

// on: 1 suspend, 0 resume, -1 query. Suspends are counted over all devices; when every device is
// suspended (e.g. the app lost focus) DirectSound is released completely, and it is recreated
// on the first resume (cached samples are reloaded if g_tbSoundKeep). Returns the state.
// FUNCTION: PINBALL 0x0044b830
int TBSoundDeviceDirect::Suspend(int on)
{
    EnterCriticalSection(&g_tbSoundCS);
    if (on != -1) {
        if (on == 0) {
            if (g_tbSoundSuspends)
                g_tbSoundSuspends--;
        } else if ((int)g_tbSoundSuspends < g_tbSoundRefs)
            g_tbSoundSuspends++;
        m_suspended = on;
        if (on) {
            Stop(m_base);
            Reap();
        }
        if ((int)g_tbSoundSuspends == g_tbSoundRefs && g_tbDSound) {
            for (int i = 0; i < TB_SOUND_SAMPLES; i++) {
                if (g_tbSamples[i].buf) {
                    g_tbSamples[i].buf->Release();
                    g_tbSamples[i].buf = 0;
                }
            }
            if (g_tbSoundTimer) {
                timeKillEvent(g_tbSoundTimer);
                timeEndPeriod(50);
                g_tbSoundTimer = 0;
            }
            if (g_tbDSound) {
                g_tbDSound->Release();
                g_tbDSound = 0;
            }
        } else if ((int)g_tbSoundSuspends < g_tbSoundRefs && !g_tbDSound && g_tbSoundRefs && g_tbHwnd) {
            TBDSCreate create = (TBDSCreate)GetProcAddress(g_tbDSoundLib, "DirectSoundCreate");
            if (!g_tbDSoundLib
                || !create
                || create(0, &g_tbDSound, 0)
                || (g_tbDSound->SetCooperativeLevel(g_tbHwnd, DSSCL_PRIORITY)
                    && g_tbDSound->SetCooperativeLevel(g_tbHwnd, DSSCL_NORMAL))) {
                if (g_tbDSound)
                    g_tbDSound->Release();
                g_tbDSound = 0;
                g_tbError = 14;
                LeaveCriticalSection(&g_tbSoundCS);
                return g_tbSoundSuspends;
            }
            TBSoundSetFormat(0, 0, 0);
            for (int i = 0; i < TB_SOUND_CHANNELS; i++) {
                g_tbChannels[i].sample = -1;
                g_tbChannels[i].buf = 0;
            }
            TBSoundStartTimer();
            if (g_tbSoundKeep) {
                for (int i = 0; i < TB_SOUND_SAMPLES; i++) {
                    if (g_tbSamples[i].id)
                        Cache(g_tbSamples[i].id, 1);
                }
            }
        }
    }
    LeaveCriticalSection(&g_tbSoundCS);
    return m_suspended != 0;
}

// Restarts the multimedia timer if it has not ticked within a second of being started.
// FUNCTION: PINBALL 0x0044ba80
void TBSoundDeviceDirect::Idle()
{
    if (g_tbSoundTime && g_tbSoundTimer && g_tbSoundTime + 1000 < timeGetTime()) {
        timeKillEvent(g_tbSoundTimer);
        timeEndPeriod(50);
        g_tbSoundTimer = 0;
        g_tbSoundTime = 0;
        TBSoundStartTimer();
    }
    Reap();
}

// on: 0 disables (stops all), 1 enables, < 0 queries. Returns the old state.
// FUNCTION: PINBALL 0x0044bb30
int TBSoundDeviceDirect::Enable(int on)
{
    int old = m_enabled;
    if (on == 0)
        Stop(m_base);
    else if (on < 0)
        return old;
    m_enabled = on;
    return old;
}

// Device description for m_base, else the sound's file name "sx_nnnn.wav" (static buffer).
// FUNCTION: PINBALL 0x0044bb70
const char* TBSoundDeviceDirect::GetName(unsigned int id)
{
    if (id == m_base) {
        TBStrCpy(g_tbSoundName, m_stream ? "DirectSound Streaming audio device" : "DirectSound audio device");
        return g_tbSoundName;
    }
    sprintf(g_tbSoundName, "sx_%04d%s", id, g_tbSoundStr);
    return g_tbSoundName;
}

// FUNCTION: PINBALL 0x0044bbc0
int TBSoundDeviceDirect::SetVolume(unsigned int id, int vol)
{
    int old = 0;
    if (id == m_base) {
        old = m_volume;
        vol &= (vol < 0) - 1;   // negative -> 0
        if (vol > 100)
            vol = 100;
        m_volume = vol;
        vol = 100;   // playing voices get the new device volume
    }
    vol = DBVolume(vol);
    TBSoundChannel* c = g_tbChannels;
    for (int i = 0; i < TB_SOUND_CHANNELS; c++, i++) {
        if (id & TB_SOUND_HANDLE) {
            c = &g_tbChannels[id ^ TB_SOUND_HANDLE];
            if (c->sample >= 0)
                id = g_tbSamples[c->sample].id;
            i = TB_SOUND_CHANNELS;
        }
        TB_LOCK(c->lock);
        if (c->sample >= 0 && c->buf
            && ((id == m_base && c->streaming == 0) || (m_stream && c->streaming == 1)
                || g_tbSamples[c->sample].id == id))
            c->buf->SetVolume(vol);
        c->lock = 0;
    }
    return old;
}

// FUNCTION: PINBALL 0x0044bd20
int TBSoundDeviceDirect::SetPan(unsigned int id, int pan)
{
    if (pan <= -127)
        pan = -10000;
    else if (pan >= 127)
        pan = 10000;
    else
        pan = pan * 2000 / 127;
    TBSoundChannel* c = g_tbChannels;
    for (int i = 0; i < TB_SOUND_CHANNELS; c++, i++) {
        if (id & TB_SOUND_HANDLE) {
            c = &g_tbChannels[id ^ TB_SOUND_HANDLE];
            if (c->sample >= 0)
                id = g_tbSamples[c->sample].id;
            i = TB_SOUND_CHANNELS;
        }
        TB_LOCK(c->lock);
        if (c->sample >= 0 && c->buf
            && ((id == m_base && c->streaming == 0) || (m_stream && c->streaming == 1)
                || g_tbSamples[c->sample].id == id))
            c->buf->SetPan(pan);
        c->lock = 0;
    }
    return pan;
}

// FUNCTION: PINBALL 0x0044be40
int TBSoundDeviceDirect::SetFreq(unsigned int id, int freq)
{
    if (freq == DSBFREQUENCY_ORIGINAL)
        freq = DSBFREQUENCY_ORIGINAL;
    else if (freq <= DSBFREQUENCY_MIN)
        freq = DSBFREQUENCY_MIN;
    else if (freq >= DSBFREQUENCY_MAX)
        freq = DSBFREQUENCY_MAX;
    TBSoundChannel* c = g_tbChannels;
    for (int i = 0; i < TB_SOUND_CHANNELS; c++, i++) {
        if (id & TB_SOUND_HANDLE) {
            c = &g_tbChannels[id ^ TB_SOUND_HANDLE];
            if (c->sample >= 0)
                id = g_tbSamples[c->sample].id;
            i = TB_SOUND_CHANNELS;
        }
        TB_LOCK(c->lock);
        if (c->sample >= 0 && (id == m_base || g_tbSamples[c->sample].id == id) && c->buf)
            c->buf->SetFrequency(freq);
        c->lock = 0;
    }
    return freq;
}

// Sample cache lookup by id. ref > 0 adds a reference (ref == 1 also loads the file if needed),
// ref < 0 drops one (unloading at zero), 0 just looks it up. Returns the slot or -1.
// FUNCTION: PINBALL 0x0044bf40
int TBSoundDeviceDirect::Cache(unsigned int id, int ref)
{
    int refs = 0;
    int slot = -1;
    for (int i = 0; i < TB_SOUND_SAMPLES; i++) {
        if (g_tbSamples[i].id == id) {
            if (ref > 0)
                g_tbSamples[i].refs++;
            else if (ref < 0) {
                if (g_tbSamples[i].refs)
                    g_tbSamples[i].refs--;
                if (!g_tbSamples[i].refs) {
                    Unload(id);
                    i = -1;
                }
            }
            if (ref != 1)
                return i;
            if (g_tbSamples[i].buf)
                return i;
            slot = i;
            refs = g_tbSamples[i].refs - (g_tbSoundKeep != 0);
            break;
        }
        if (slot < 0 && !g_tbSamples[i].id)
            slot = i;
    }
    if (slot >= 0 && ref > 0) {
        const char* name = GetName(id);
        if (name && LoadBuffer(name, &g_tbSamples[slot].buf, &g_tbSamples[slot].size)) {
            g_tbSamples[slot].id = id;
            g_tbSamples[slot].refs = refs ? refs : 1;
            if (!refs)
                g_tbSoundBytes += g_tbSamples[slot].size;
            TBSoundNotify(id, -1);
            return slot;
        }
    }
    return -1;
}

// Frees voices whose sound has finished and drops their cache references.
// FUNCTION: PINBALL 0x0044c090
void TBSoundDeviceDirect::Reap()
{
    TBSoundChannel* c = g_tbChannels;
    for (int n = TB_SOUND_CHANNELS; n; n--, c++) {
        if (c->sample >= 0) {
            DWORD status;
            if (!c->fp && c->streaming != 1) {
                if (c->buf && c->streaming == 0)
                    c->buf->GetStatus(&status);
                else
                    status = 0;
            } else
                status = DSBSTATUS_PLAYING;
            if (!(status & DSBSTATUS_PLAYING)) {
                Cache(g_tbSamples[c->sample].id, -1);
                TB_LOCK(c->lock);
                if (c->buf) {
                    c->buf->Release();
                    c->buf = 0;
                }
                if (c->fp) {
                    fclose(c->fp);
                    c->fp = 0;
                }
                c->streaming = 0;
                c->sample = -1;
                c->lock = 0;
            }
        }
    }
    Notify(0);
}

// Loads a .wav into a new static buffer. *size gets the data size. Returns 1 on success.
// FUNCTION: PINBALL 0x0044c180
int TBSoundDeviceDirect::LoadBuffer(const char* path, IDirectSoundBuffer** buf, int* size)
{
    DSBUFFERDESC desc;
    WAVEFORMATEX wf;
    if (path && buf) {
        *buf = 0;
        TBWave* w = (TBWave*)TBSoundLoadWave(path, 0);
        if (w) {
            DWORD flags = 0;
            if (g_tbSoundCtrlFreq)
                flags = DSBCAPS_CTRLFREQUENCY;
            if (g_tbSoundCtrlPan)
                flags |= DSBCAPS_CTRLPAN;
            flags |= DSBCAPS_CTRLVOLUME | DSBCAPS_STATIC;
            desc.dwSize = sizeof(desc);
            desc.dwFlags = flags;
            desc.dwBufferBytes = w->dataSize;
            desc.dwReserved = 0;
            desc.lpwfxFormat = &wf;
            wf.wFormatTag = w->formatTag;
            wf.nChannels = w->channels;
            wf.nSamplesPerSec = w->samplesPerSec;
            wf.nAvgBytesPerSec = w->avgBytesPerSec;
            wf.nBlockAlign = w->blockAlign;
            wf.wBitsPerSample = w->bitsPerSample;
            wf.cbSize = 0;
            if (g_tbDSound->CreateSoundBuffer(&desc, buf, 0) == 0 && *buf) {
                void* ptr;
                DWORD bytes;
                if ((*buf)->Lock(0, w->dataSize, &ptr, &bytes, 0, 0, 0)) {
                    TBMemFree(w);
                    (*buf)->Release();
                    *buf = 0;
                    return 0;
                }
                memcpy(ptr, w->bytes, bytes);
                (*buf)->Unlock(ptr, bytes, 0, 0);
                if (size)
                    *size = w->dataSize;
                TBMemFree(w);
                return 1;
            }
            TBMemFree(w);
        }
    }
    return 0;
}

// Fills a voice's buffer from its file. For a static buffer (no open file, mode != 2) the whole
// data is reloaded, e.g. after DSBSTATUS_BUFFERLOST. For a stream (mode 2, from the timer) the
// ring is refilled from writePos up to the play cursor: about 125% of what played since the
// last call (half a second the first time), in chunks of at least 4 KB. At the end of the file
// it loops back to loopPos or pads with 0x80 (8-bit silence) until the ring has played out,
// then marks the voice finished (streaming = 2). Returns 1 if data was written.
// FUNCTION: PINBALL 0x0044c2f0
int TBSoundDeviceDirect::Stream(int channel, int mode)
{
    DWORD n;
    DWORD play;
    DWORD size1;
    void* part1;
    void* part2;
    DWORD size2;
    EnterCriticalSection(&g_tbSoundCS);
    TBSoundChannel* c = &g_tbChannels[channel];
    if (c->buf && c->sample >= 0) {
        TB_LOCK(c->lock);
        FILE* fp = c->fp;
        long offset = 0;
        if (!fp && mode != 2) {
            const char* name = TBSoundGetPath(g_tbSamples[c->sample].id);
            if (!name)
                goto unlock;
            char path[300];
            TBWaveFileHeader hdr;
            TBFileLocate(name, path, &offset, 0);
            fp = fopen(path, "rb");
            if (!fp)
                goto unlock;
            fseek(fp, offset, SEEK_SET);
            fread(&hdr, 1, 0x2c, fp);
            n = hdr.dataSize;
            if (hdr.riff == 0x31574254)   // 'TBW1'
                c->compressed = 1;
        } else if (c->buf) {
            int d;
            if (c->playPos < 0)
                d = c->length / 2;
            else {
                c->buf->GetCurrentPosition(&play, &size1);
                d = play - c->playPos;
                if (d < 0)
                    d += TB_SOUND_RING;
            }
            n = (DWORD)(d * 125) / 100;
            if (n >= TB_SOUND_RING)
                n = TB_SOUND_RING;
        }
        if (!c->buf)
            goto leave;
        c->buf->GetCurrentPosition(&play, &size1);
        if (fp == c->fp) {
            offset = c->writePos;
            DWORD d = play - offset;
            if ((int)d <= 0)
                d += TB_SOUND_RING;
            if (n > d)
                n = d;
            if (n < 0x1000)
                goto unlock;
        }
        n &= ~3;
        if (c->buf->Lock(offset, n, &part1, &size1, &part2, &size2, 0)) {
            if (!c->fp)
                fclose(fp);
            c->lock = 0;
            goto leave;
        }
        if (!fp) {
            memset(part1, 0x80, size1);
            if (part2)
                memset(part2, 0x80, size2);
        } else if (size1 + size2 > (DWORD)c->remain) {
            if (!c->loopPos) {
                memset(part1, 0x80, size1);
                if (part2)
                    memset(part2, 0x80, size2);
            }
            n = c->remain;
            n -= TBSoundReadStream(&c->dec, (char*)part1, n < size1 ? n : size1, fp, c->compressed);
            if (n && part2)
                TBSoundReadStream(&c->dec, (char*)part2, n, fp, c->compressed);
            if (c->loopPos) {
                fseek(fp, c->loopPos, SEEK_SET);
                fread(&n, 4, 1, fp);
                if (c->compressed) {
                    c->dec.nibble = 0;
                    c->dec.predictor = 0;
                    c->dec.diff = 0;
                    c->dec.byte = 0;
                    c->dec.code = 0;
                    c->dec.step = 7;
                    c->dec.index = 0;
                }
                if (size1 > (DWORD)c->remain) {
                    TBSoundReadStream(&c->dec, (char*)part1 + c->remain, size1 - c->remain, fp, c->compressed);
                    if (part2)
                        TBSoundReadStream(&c->dec, (char*)part2, size2, fp, c->compressed);
                } else if (part2 && size2 + size1 > (DWORD)c->remain)
                    TBSoundReadStream(&c->dec, (char*)part2 + (c->remain - size1), size2 - c->remain + size1, fp, c->compressed);
                c->remain += n;
            }
        } else {
            size1 = TBSoundReadStream(&c->dec, (char*)part1, size1, fp, c->compressed);
            if (part2)
                size2 = TBSoundReadStream(&c->dec, (char*)part2, size2, fp, c->compressed);
        }
        c->buf->Unlock(part1, size1, part2, size2);
        c->writePos += size1 + size2;
        if (c->writePos >= TB_SOUND_RING)
            c->writePos -= TB_SOUND_RING;
        if (!fp) {
            int d = play - c->playPos;
            if (d < 0)
                d += TB_SOUND_RING;
            c->remain -= d;
            if (c->remain <= 0)
                c->streaming = 2;
        } else if (c->fp) {
            c->remain -= size1 + size2;
            if (c->remain <= 0) {
                fclose(c->fp);
                c->fp = 0;
                c->remain = offset - play;
                if (c->remain < 0)
                    c->remain += TB_SOUND_RING;
            }
        } else
            fclose(fp);
        TBSoundNotify(g_tbSamples[c->sample].id, 0);
        c->playPos = play;
        c->lock = 0;
        LeaveCriticalSection(&g_tbSoundCS);
        return 1;
    unlock:
        c->lock = 0;
    }
leave:
    LeaveCriticalSection(&g_tbSoundCS);
    return 0;
}

// Reads n bytes of PCM from fp, decoding 4-bit ADPCM if compressed (n / (bits / 4) input bytes).
// FUNCTION: PINBALL 0x0044c7e0
unsigned int __fastcall TBSoundReadStream(TBSoundDecoder* d, char* dst, unsigned int n, FILE* fp, int compressed)
{
    if (!compressed)
        return fread(dst, 1, n, fp);
    d->outLen = n;
    d->inLen = (int)n / (d->bits / 4);
    d->dst = dst;
    if (d->inLen > 0xac00) {
        PBDebugf("TBSoundDeviceDirect::ReadStream(): pCompressBuffer is not big enough.");
        TBMemFree(g_tbSoundDecomp);
        g_tbSoundDecomp = (char*)TBMemAlloc(d->inLen, 0);
    }
    d->src = g_tbSoundDecomp;
    if (d->inLen != fread(d->src, 1, d->inLen, fp))
        return 0;
    TBAdpcmDecodeBlock(d, n);
    return n;
}

// 50 ms timer (own thread): refills every streaming voice that isn't locked.
// FUNCTION: PINBALL 0x0044c8a0
void CALLBACK TBSoundTimerProc(UINT, UINT, DWORD, DWORD, DWORD)
{
    if (!g_tbSoundInTimer) {
        g_tbSoundInTimer = 1;
        g_tbSoundTime = 0;
        for (int i = 0; i < TB_SOUND_CHANNELS; i++) {
            TBSoundChannel* c = &g_tbChannels[i];
            if (c->sample >= 0 && (c->fp || c->streaming) && !c->lock) {
                TBSoundDeviceDirect* dev = dynamic_cast<TBSoundDeviceDirect*>(TBSoundFindDevice(g_tbSamples[c->sample].id));
                if (dev)
                    dev->Stream(i, 2);
            }
        }
        g_tbSoundInTimer = 0;
    }
}

// FUNCTION: PINBALL 0x0044c940
int __fastcall TBSoundOpenDirectStream(unsigned int base, unsigned int range, const char* dll)
{
    return TBSoundOpenDirect(base, range, dll, 1);
}

// Streaming play: same voice selection as TBSoundDeviceDirect::Play, but the sound gets its own
// TB_SOUND_RING-byte looping buffer fed from the open file by Stream. flags & 2 loops the file.
// FUNCTION: PINBALL 0x0044c950
unsigned int TBSoundDeviceDirectStream::Play(unsigned int id, unsigned int prio, unsigned int flags, int pan, int vol, int freq)
{
    if (!g_tbSoundTimer)
        return 0;
    Reap();
    if (id == m_base)
        return 0;
    if (m_suspended)
        return 0;
    if (!m_enabled)
        return 0;
    if (DBVolume(vol) < -5000)
        return 0;
    int i;
    if (flags & 4) {
        for (i = 0; i < TB_SOUND_CHANNELS; i++) {
            if (g_tbChannels[i].sample >= 0 && g_tbSamples[g_tbChannels[i].sample].id == id)
                return 0;
        }
    }
    int bestIdx;
    TBSoundChannel* best = 0;
    unsigned int minp = prio;
    TBSoundChannel* ch = 0;
    int idx;
    for (i = 0; i < TB_SOUND_CHANNELS; i++) {
        if (g_tbChannels[i].sample < 0) {
            ch = &g_tbChannels[i];
            idx = i;
            break;
        }
        if (g_tbChannels[i].priority <= (int)minp) {
            best = &g_tbChannels[i];
            minp = best->priority;
            bestIdx = i;
        }
    }
    if (!ch) {
        if (!best)
            return 0;
        if (!((unsigned int)minp < prio || !(flags & 1)))
            return 0;
        ch = best;
        idx = bestIdx;
    }
    if (ch->buf)
        Stop(idx | TB_SOUND_HANDLE);
    int s = Cache(id, 0);
    for (i = 0; s < 0; i++) {
        if (i >= TB_SOUND_SAMPLES)
            break;
        if (!g_tbSamples[i].id)
            s = i;
    }
    if (s < 0)
        return 0;
    const char* name = GetName(id);
    if (!name)
        return 0;
    TBWave* w = (TBWave*)TBSoundLoadWave(name, 1);
    if (!w)
        return 0;
    long offset;
    char path[300];
    TBFileLocate(name, path, &offset, 0);
    DSBUFFERDESC desc;
    WAVEFORMATEX wf;
    DWORD dsflags = 0;
    if (g_tbSoundCtrlFreq)
        dsflags = DSBCAPS_CTRLFREQUENCY;
    if (g_tbSoundCtrlPan)
        dsflags |= DSBCAPS_CTRLPAN;
    dsflags |= DSBCAPS_CTRLVOLUME;
    desc.dwSize = sizeof(desc);
    desc.dwFlags = dsflags;
    desc.dwBufferBytes = TB_SOUND_RING;
    desc.dwReserved = 0;
    desc.lpwfxFormat = &wf;
    wf.wFormatTag = w->formatTag;
    wf.nChannels = w->channels;
    wf.nSamplesPerSec = w->samplesPerSec;
    wf.nAvgBytesPerSec = w->avgBytesPerSec;
    wf.nBlockAlign = w->blockAlign;
    wf.wBitsPerSample = w->bitsPerSample;
    wf.cbSize = 0;
    if (g_tbDSound->CreateSoundBuffer(&desc, &ch->buf, 0) == 0 && ch->buf) {
        IDirectSoundBuffer* b = ch->buf;
        b->SetVolume(DBVolume(vol));
        int p;
        if (pan <= -127)
            p = -10000;
        else if (pan >= 127)
            p = 10000;
        else
            p = pan * 2000 / 127;
        ch->buf->SetPan(p);
        if (freq == DSBFREQUENCY_ORIGINAL)
            freq = DSBFREQUENCY_ORIGINAL;
        else if (freq <= DSBFREQUENCY_MIN)
            freq = DSBFREQUENCY_MIN;
        else if (freq >= DSBFREQUENCY_MAX)
            freq = DSBFREQUENCY_MAX;
        ch->buf->SetFrequency(freq);
        EnterCriticalSection(&g_tbSoundCS);
        ch->lock = 1;
        ch->fp = fopen(path, "rb");
        ch->remain = w->dataSize;
        ch->writePos = 0;
        ch->playPos = -1;
        ch->length = w->avgBytesPerSec;
        ch->loopPos = 0;
        memset(&ch->dec, 0, sizeof(ch->dec));
        ch->dec.bits = w->bitsPerSample;
        ch->dec.step = 7;
        ch->compressed = w->riff == 0x31574254;   // 'TBW1'
        ch->sample = (short)s;
        ch->streaming = 1;
        g_tbSamples[s].id = id;
        g_tbSamples[s].refs++;
        ch->priority = prio;
        fseek(ch->fp, offset + 0x2c, SEEK_SET);   // skip the 44-byte wave header
        if (flags & 2)
            ch->loopPos = ftell(ch->fp) - 4;
        TBMemFree(w);
        ch->lock = 2;   // held: the timer must not touch it before Play
        if (Stream(idx, 2) && ch->buf->Play(0, 0, DSBPLAY_LOOPING) == 0) {
            ch->lock = 0;
            LeaveCriticalSection(&g_tbSoundCS);
            return idx | TB_SOUND_HANDLE;
        }
        ch->buf->Release();
        fclose(ch->fp);
        TB_LOCK(ch->lock);
        ch->buf = 0;
        ch->fp = 0;
        ch->streaming = 0;
        ch->lock = 0;
        Cache(id, -1);
        ch->sample = -1;
        LeaveCriticalSection(&g_tbSoundCS);
        return 0;
    }
    TBMemFree(w);
    ch->lock = 0;
    return 0;
}

