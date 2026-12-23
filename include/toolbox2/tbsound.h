// DirectSound audio devices (Pinball.exe).
// Base TBSoundDevice and its free helpers live in toolbox1's range
// they are only declared here.
#ifndef TBSOUND_H
#define TBSOUND_H

#include <windows.h>
#include <mmsystem.h>
#include <stdio.h>
#include <dsound.h>

extern char g_tbVolumeTable[];                    // [100 - vol] -> dB

// size 0x10 (derived: 0x20)
class TBSoundDevice {
public:
    TBSoundDevice();
    ~TBSoundDevice();                                  // not virtual
    virtual void Close();                              // 0
    virtual unsigned int Play(unsigned int id, unsigned int prio, unsigned int flags, int pan, int vol, int freq);  // 1
    virtual void Stop(unsigned int id);                // 2
    virtual void Idle();                               // 3
    virtual int Load(unsigned int id);                 // 4
    virtual int Unload(unsigned int id);               // 5
    virtual int IsPlaying(unsigned int id);            // 6
    virtual int Enable(int on);                        // 7
    virtual int Suspend(int on);                       // 8
    virtual int SetVolume(unsigned int id, int vol);   // 9
    virtual int SetPan(unsigned int id, int pan);      // 10
    virtual int SetFreq(unsigned int id, int freq);    // 11
    virtual int Reserved(int);                         // 12 (base & derived: folded `return 0`; never called)
    virtual void Notify(int what);                     // 13
    virtual const char* GetName(unsigned int id);      // 14

    TBSoundDevice* m_next;   // +0x04 list head
    unsigned int m_base;     // +0x08 first sound id; id == m_base means "all"
    unsigned int m_range;    // +0x0c
};

// streaming variant (same object, m_stream = 1)
class TBSoundDeviceDirect : public TBSoundDevice {
public:
    TBSoundDeviceDirect();
    ~TBSoundDeviceDirect();
    virtual void Close();
    virtual unsigned int Play(unsigned int id, unsigned int prio, unsigned int flags, int pan, int vol, int freq);
    virtual void Stop(unsigned int id);
    virtual void Idle();
    virtual int Load(unsigned int id);
    virtual int Unload(unsigned int id);
    virtual int IsPlaying(unsigned int id);
    virtual int Enable(int on);
    virtual int Suspend(int on);
    virtual int SetVolume(unsigned int id, int vol);
    virtual int SetPan(unsigned int id, int pan);
    virtual int SetFreq(unsigned int id, int freq);
    virtual const char* GetName(unsigned int id);
    virtual int Stream(int channel, int mode);         // 15

    void Reap();
    // DirectSound attenuation (hundredths of dB) for a 0..100 volume scaled by m_volume.
    int DBVolume(int vol)
    {
        char db;
        if (vol < 0)
            db = g_tbVolumeTable[100 - m_volume];
        else {
            int v = vol * m_volume / 100;
            db = v >= 100 ? g_tbVolumeTable[0] : g_tbVolumeTable[100 - v];
        }
        return db * -100;
    }
    int Cache(unsigned int id, int ref);
    int LoadBuffer(const char* path, IDirectSoundBuffer** buf, int* size);

    int m_suspended;         // +0x10
    int m_enabled;           // +0x14
    int m_volume;            // +0x18 0..100
    int m_stream;            // +0x1c
};

class TBSoundDeviceDirectStream : public TBSoundDeviceDirect {
public:
    TBSoundDeviceDirectStream() { }
    virtual unsigned int Play(unsigned int id, unsigned int prio, unsigned int flags, int pan, int vol, int freq);
};

// One cached sample buffer (500 at g_tbSamples, 16 bytes).
struct TBSoundSample {
    IDirectSoundBuffer* buf;   // +0x00
    unsigned int id;           // +0x04
    unsigned char refs;        // +0x08
    char pad09[3];
    int size;                  // +0x0c
};

// ADPCM stream decoder state (inside each channel at +0x1c; see src/toolbox2/tbadpcm.cpp).
struct TBSoundDecoder {
    char* src;                 // +0x00 compressed input
    char* dst;                 // +0x04 PCM output
    unsigned int inLen;        // +0x08
    unsigned int outLen;       // +0x0c
    int nibble;                // +0x10
    int predictor;             // +0x14
    int diff;                  // +0x18
    short byte;                // +0x1c
    short code;                // +0x1e
    short step;                // +0x20
    short index;               // +0x22
    short bits;                // +0x24 (struct padded to 0x28)
};

// One playing voice (16 at g_tbChannels, 0x50 bytes).
struct TBSoundChannel {
    IDirectSoundBuffer* buf;   // +0x00
    FILE* fp;                  // +0x04 open stream file
    int remain;                // +0x08 data bytes left to queue
    int writePos;              // +0x0c next write offset in the 0x15800-byte ring
    int playPos;               // +0x10 last play cursor (<0: not started)
    int length;                // +0x14 bytes per second of the stream
    int loopPos;               // +0x18 file offset to loop back to (0: no loop)
    TBSoundDecoder dec;        // +0x1c
    int compressed;            // +0x44 'TBW1' data
    short sample;              // +0x48 index into g_tbSamples, -1 = free
    char streaming;            // +0x4a 0 static buffer, 1 streaming, 2 stream finished
    volatile char lock;        // +0x4b
    int priority;              // +0x4c Play's prio; lower voices get stolen first
};

// A whole .wav file loaded into memory (TBSoundLoadWave).
struct TBWave {
    DWORD riff;                // +0x00 'RIFF' (or 'TBW1' compressed)
    DWORD riffSize;            // +0x04
    DWORD wave;                // +0x08
    DWORD fmt;                 // +0x0c
    DWORD fmtSize;             // +0x10
    WORD formatTag;            // +0x14
    WORD channels;             // +0x16
    DWORD samplesPerSec;       // +0x18
    DWORD avgBytesPerSec;      // +0x1c
    WORD blockAlign;           // +0x20
    WORD bitsPerSample;        // +0x22
    DWORD data;                // +0x24
    DWORD dataSize;            // +0x28
    unsigned char bytes[1];    // +0x2c
};

// The 0x2c-byte file header alone (what Stream reads from disk).
struct TBWaveFileHeader {
    DWORD riff;                // +0x00 'RIFF' (or 'TBW1' compressed)
    DWORD pad04[9];            // +0x04
    DWORD dataSize;            // +0x28
};

#define TB_SOUND_SAMPLES 500
#define TB_SOUND_CHANNELS 16
#define TB_SOUND_HANDLE 0x8000000

extern TBSoundDevice* g_tbSoundDevices;
extern int g_tbSoundRefs;
extern unsigned int g_tbSoundBits;
extern HMODULE g_tbDSoundLib;
extern TBSoundSample g_tbSamples[TB_SOUND_SAMPLES];
extern unsigned int g_tbSoundSuspends;
extern unsigned int g_tbSoundRate;
extern MMRESULT g_tbSoundTimer;
extern int g_tbSoundInTimer;
extern TBSoundChannel g_tbChannels[TB_SOUND_CHANNELS];
extern unsigned int g_tbSoundChans;
extern CRITICAL_SECTION g_tbSoundCS;
extern IDirectSound* g_tbDSound;
extern char g_tbSoundStr[];
extern char g_tbSoundName[];
extern DWORD g_tbSoundTime;
extern int g_tbSoundSpin;
extern int g_tbSoundBytes;
extern int g_tbSoundKeep;
extern int g_tbSoundCtrlFreq;
extern char* g_tbSoundDecomp;
extern int g_tbSoundCtrlPan;
extern char g_tbVolumeTable[];                    // [100 - vol] -> -dB/100

extern int g_tbError;
extern HWND g_tbHwnd;

TBSoundDevice* __fastcall TBSoundFindDevice(unsigned int id);
void __fastcall TBSoundNotify(unsigned int id, int what);
void* __fastcall TBSoundLoadWave(const char* path, int header);
const char* __fastcall TBSoundGetPath(unsigned int id);

void* __fastcall TBMemAlloc(unsigned int size, unsigned int flags);
void __fastcall TBMemFree(void* p);
char* __fastcall TBStrCpy(char* dst, const char* src);

bool __fastcall TBFileLocate(const char* name, char* path, long* offset, long* size);  // TBFile::Locate
void __cdecl PBDebugf(const char* fmt, ...);                          // empty
extern "C" void __cdecl TBAdpcmDecodeBlock(TBSoundDecoder* d, unsigned int n);
unsigned int __fastcall TBSoundReadStream(TBSoundDecoder* d, char* dst, unsigned int n, FILE* fp, int compressed);
#define TB_SOUND_RING 0x15800   // 88200 bytes: 0.5 s of 44.1 kHz 16-bit stereo

int __fastcall TBSoundOpenDirect(unsigned int base, unsigned int range, const char* dll, int stream);
void CALLBACK TBSoundTimerProc(UINT, UINT, DWORD, DWORD, DWORD);

// Lock a channel against the timer callback.
#define TB_LOCK(c) { (c)++; while ((c) == 2) g_tbSoundSpin++; if (!(c)) (c)++; }

#endif
