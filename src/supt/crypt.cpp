// Supt\Crypt.cpp: rolling-key stream cipher and checksum.
// Used for save data: CryptWrite/CryptRead wrap a block as
//   header {0x11111111, size, checksum}  +  data  +  0x22222222 trailer.
// When encrypted, 4 random salt bytes are put in front of the data before checksumming and
// ciphering, so the same data never encrypts the same way twice.
#include "pinball/pbsys.h"
#include "supt/supt.h"

#define CRYPT_FILE "D:\\PB\\GAME\\SOURCE\\Supt\\Crypt.cpp"

// FUNCTION: PINBALL 0x0042c1d0
TBCrypt::TBCrypt(const char* key)
{
    SetKey(key);
}

// Key is up to 19 chars; anything shorter than 2 falls back to the built-in "~T0?".
// FUNCTION: PINBALL 0x0042c1f0
void TBCrypt::SetKey(const char* key)
{
    m_len = 0;
    while (key && *key && m_len < 19)
        m_key[m_len++] = *key++;
    if (m_len < 2)
        SetKey("~T0?");
    Reset(0);
}

// Restart the key stream at byte offset pos (state = copy of the key).
// FUNCTION: PINBALL 0x0042c240
void TBCrypt::Reset(int pos)
{
    for (int i = 0; i < m_len; i++)
        m_state[i] = m_key[i];
    m_pos = m_len ? pos % m_len : 0;
}

// XOR buf in place. Symmetric: the same call encrypts and decrypts, given the same key/start.
// FUNCTION: PINBALL 0x0042c290
void TBCrypt::Apply(unsigned char* buf, int n)
{
    while (n--) {
        *buf++ ^= (unsigned char)(m_state[0] * (unsigned char)m_pos) ^ m_state[m_pos];
        m_state[m_pos] += m_pos < m_len - 1 ? m_state[m_pos + 1] : m_state[0];   // add next key byte (wraps)
        if (!m_state[m_pos])
            m_state[m_pos] = 1;          // never let a state byte go to zero
        if (++m_pos >= m_len)
            m_pos = 0;
    }
}

#pragma warning(disable : 4035)    // no return value: result is left in eax by the asm
// Rotating XOR checksum: dwords are XORed in, the 0-3 tail bytes replace the low byte.
// Seeded with the length; never returns 0.
// FUNCTION: PINBALL 0x0042c300
unsigned int __fastcall CryptChecksum(const void* buf, unsigned int n)
{
    __asm {
        mov esi, buf
        mov ecx, n
        mov edx, ecx
        mov eax, ecx
        shr ecx, 2
        je tail
    words:
        xor eax, [esi]
        add esi, 4
        ror eax, 1
        dec ecx
        jne words
    tail:
        and edx, 3
        je done
    bytes:
        mov al, [esi]
        inc esi
        ror eax, 1
        dec edx
        jne bytes
    done:
        or eax, eax
        jne finish
        mov eax, 1
    finish:
    }
}
#pragma warning(default : 4035)

struct CryptHeader {
    int magic;                       // 0x11111111
    unsigned int size;               // payload size, not counting the salt
    unsigned int sum;                // CryptChecksum of the plaintext (salt + data)
};

// Write one block to s; encrypt uses the default key. Returns false on any short write.
// FUNCTION: PINBALL 0x0042c350
bool __fastcall CryptWrite(TBStream* s, const void* data, unsigned int size, bool encrypt)
{
    unsigned char* buf = 0;
    const void* p = data;
    unsigned int total = size;
    if (encrypt) {
        total = size + 4;
        buf = new unsigned char[total];
        p = buf;
        PBAssert(buf != 0, true, CRYPT_FILE, 0xd1, 0);
        memcpy(buf + 4, data, size);
        for (int i = 0; i < 4; i++)
            buf[i] = (unsigned char)g_random.NextShort();
    }
    CryptHeader hdr;
    hdr.sum = CryptChecksum(p, total);
    hdr.magic = 0x11111111;
    hdr.size = size;
    if (encrypt) {
        TBCrypt c(0);                // no key -> default "~T0?"
        c.Reset(0);
        c.Apply(buf, total);
    }
    // DECOMP: ok flag first, then two returns with their own `if (buf) delete buf;` (fail first).
    int tail;                         // own frame slot, not a dead parameter's
    bool ok = false;
    if (s->Write(&hdr, 12) == 12 && s->Write(p, total) == (int)total) {
        tail = 0x22222222;
        if (s->Write(&tail, 4) == 4)
            ok = true;
    }
    if (!ok) {
        if (buf)
            delete buf;
        return false;
    }
    if (buf)
        delete buf;
    return true;
}

// Read a block written by CryptWrite. size must equal the stored size; fails on bad magic,
// trailer or checksum and leaves out untouched in that case when encrypted.
// FUNCTION: PINBALL 0x0042c480
bool __fastcall CryptRead(TBStream* s, void* out, unsigned int size, bool encrypted)
{
    CryptHeader hdr;
    // Three separate early returns, not one `||` test: the `||` form makes MSVC 6
    // cross-jump the checksum-fail cleanup into the read-fail copy (compiler_rules.md wave 27).
    if (s->Read(&hdr, 12) != 12)
        return false;
    if (hdr.magic != 0x11111111)
        return false;
    if (hdr.size != size)
        return false;
    unsigned char* buf = 0;
    unsigned char* dst = (unsigned char*)out;
    unsigned int total = size;
    if (encrypted) {
        total = size + 4;
        buf = new unsigned char[total];
        dst = buf;
        PBAssert(buf != 0, true, CRYPT_FILE, 299, 0);
    }
    if (s->Read(dst, total) != (int)total) {
        if (buf)
            delete buf;
        return false;
    }
    int tail = 0;
    if (s->Read(&tail, 4) != 4 || tail != 0x22222222) {
        if (buf)
            delete buf;
        return false;
    }
    if (encrypted) {
        TBCrypt c(0);
        c.Reset(0);
        c.Apply(dst, total);
    }
    if (hdr.sum != CryptChecksum(dst, total)) {
        if (buf)
            delete buf;
        return false;
    }
    if (encrypted)
        memcpy(out, dst + 4, size);      // skip the salt
    if (buf)
        delete buf;
    return true;
}
