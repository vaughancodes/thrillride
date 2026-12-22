// Toolbox sound helpers in toolbox1's range (0x4413a0-0x441600). The TBSoundDevice class
// itself is declared in include/toolbox2/tbsound.h (toolbox2 owns the DirectSound devices).
#ifndef TOOLBOX_TBSOUND_H
#define TOOLBOX_TBSOUND_H

// RIFF/WAVE header as stored at the start of a .wav (or 'TBW1' compressed) file, 0x2c bytes.
struct TBWaveHeader {
    int riff;            // +0x00 'RIFF' or 'TBW1'
    int riffSize;        // +0x04
    int wave;            // +0x08 'WAVE'
    int fmt;             // +0x0c 'fmt '
    int fmtSize;         // +0x10
    short tag;           // +0x14
    short channels;      // +0x16
    int rate;            // +0x18
    int bytesPerSec;     // +0x1c
    short blockAlign;    // +0x20
    short bits;          // +0x22
    int data;            // +0x24 'data'
    int dataSize;        // +0x28
};

// Decoder state for 0x456e90 (toolbox2's range), 0x28 bytes.
struct TBWaveDecoder {
    void* src;           // +0x00
    void* dst;           // +0x04
    int samples;         // +0x08 dataSize / (bits / 4)
    int size;            // +0x0c output bytes
    int unk10[4];        // +0x10
    short type;          // +0x20 (7)
    short unk22;
    short bits;          // +0x24
    short unk26;
};

void TBWaveDecode(TBWaveDecoder* d, int size);                       // 0x456e90 (cdecl)
TBWaveHeader* __fastcall TBSoundDecompress(TBWaveHeader* src);       // 0x4414a0 (frees src)
void* __fastcall TBSoundLoadWave(const char* path, int header);      // 0x4413a0

#endif
