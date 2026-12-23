// Supt\ResOpen.cpp and Supt\Crypt.cpp (reconstructed).
#ifndef SUPT_H
#define SUPT_H

#include <stddef.h>

// Toolbox file object (0x1c bytes); methods live in the Toolbox.
class TBFile {
public:
    TBFile();
    ~TBFile();
    bool Open(const char* name, const char* mode);
    void Close();
    unsigned int Read(void* buf, unsigned int n);
    unsigned int GetSize();
    char m_data[0x1c];
};

// ResOpen.cpp
extern unsigned int g_resSize;                       // size of last ResLoad
void* __fastcall ResLoad(const char* name, bool complain);
void __fastcall ResFree(void* p);

// Crypt.cpp: simple rolling-key stream cipher.
class TBCrypt {
public:
    TBCrypt(const char* key);
    void SetKey(const char* key);
    void Reset(int pos);
    void Apply(unsigned char* buf, int n);

    char m_key[0x14];                                // +0x00
    unsigned char m_state[0x14];                     // +0x14
    int m_pos;                                       // +0x28
    int m_len;                                       // +0x2c
};
unsigned int __fastcall CryptChecksum(const void* buf, unsigned int n);

class TBStream;
// Block format: {0x11111111, size, checksum} data[size (+4 random salt bytes if encrypted)] 0x22222222
bool __fastcall CryptWrite(TBStream* s, const void* data, unsigned int size, bool encrypt);
bool __fastcall CryptRead(TBStream* s, void* out, unsigned int size, bool encrypted);

#endif
