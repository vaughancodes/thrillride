// Supt\ResOpen.cpp and Supt\Crypt.cpp (reconstructed).
#ifndef SUPT_H
#define SUPT_H

#include <stddef.h>

// Toolbox file object (0x1c bytes); methods live in the Toolbox (0x00432630..).
class TBFile {
public:
    TBFile();                                        // 0x00432630
    ~TBFile();                                       // 0x00432680
    bool Open(const char* name, const char* mode);   // 0x004328c0
    void Close();                                    // 0x00432cc0
    unsigned int Read(void* buf, unsigned int n);    // 0x00432d00
    unsigned int GetSize();                          // 0x00432e30
    char m_data[0x1c];
};

// ResOpen.cpp
extern unsigned int g_resSize;                       // 0x00489510: size of last ResLoad
void* __fastcall ResLoad(const char* name, bool complain);   // 0x0042c080
void __fastcall ResFree(void* p);                    // 0x0042c1c0

// Crypt.cpp: simple rolling-key stream cipher.
class TBCrypt {
public:
    TBCrypt(const char* key);                        // 0x0042c1d0
    void SetKey(const char* key);                    // 0x0042c1f0
    void Reset(int pos);                             // 0x0042c240
    void Apply(unsigned char* buf, int n);           // 0x0042c290

    char m_key[0x14];                                // +0x00
    unsigned char m_state[0x14];                     // +0x14
    int m_pos;                                       // +0x28
    int m_len;                                       // +0x2c
};
unsigned int __fastcall CryptChecksum(const void* buf, unsigned int n);   // 0x0042c300

class TBStream;
// Block format: {0x11111111, size, checksum} data[size (+4 random salt bytes if encrypted)] 0x22222222
bool __fastcall CryptWrite(TBStream* s, const void* data, unsigned int size, bool encrypt);   // 0x0042c350
bool __fastcall CryptRead(TBStream* s, void* out, unsigned int size, bool encrypted);         // 0x0042c480

#endif
