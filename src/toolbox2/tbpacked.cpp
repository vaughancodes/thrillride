// Packed data streams: TBFile::ReadPacked and the LZ decoder it uses.
#include "toolbox2/tbbmp2.h"

// Stream: u8 header (bits 0-6 method, bit 7 = full header), u32 packed size, [u32 unpacked size].
// With raw set and bit 7 clear only the packed size is present and max is the unpacked size;
// otherwise the packed size counts the size word too. Method 0 = stored, 3 = LZ; 1 and 2 are
// accepted but leave the output unfilled. *pbuf is allocated when null and output is limited to
// max (if nonzero). Returns the bytes produced, 0 on error (an unknown method is unread).
// FUNCTION: PINBALL 0x00457f30
unsigned int TBFile::ReadPacked(void** pbuf, unsigned int max, bool raw)
{
    if (pbuf) {
        unsigned char hdr;
        Read(&hdr, 1);
        int method = hdr & 0x7f;
        bool simple = raw && !(hdr & 0x80);
        if (method >= 0 && method < 4) {
            unsigned int packed;
            unsigned int size;
            if (simple) {
                unsigned int v;
                Read(&v, 4);
                packed = v;
                size = max;
            } else {
                {
                    unsigned int v;
                    Read(&v, 4);
                    packed = v - 4;
                }
                {
                    unsigned int v;
                    Read(&v, 4);
                    size = v;
                }
            }
            if (max && (*pbuf == 0 || max < size))
                size = max;
            if (packed && size) {
                unsigned char* dst = (unsigned char*)*pbuf;
                if (!dst)
                    dst = (unsigned char*)TBMemAlloc(size, 2);
                unsigned char* src = (unsigned char*)TBMemAlloc(packed, 2);
                if (dst && src) {
                    // The read-fail path's own copy of the cleanup (cross-jumped into the one below)
                    // makes the allocator visit it before the switch; the switch then shares ONE tail.
                    if (Read(src, packed) != packed) {
                        TBMemFree(src);
                        if (dst != *pbuf)
                            TBMemFree(dst);
                        return 0;
                    }
                    switch (method) {
                    case 3:
                        TBUnpackLZ(src, dst, size);
                        break;
                    case 0:
                        if (size > packed)
                            size = packed;
                        memcpy(dst, src, size);
                        break;
                    }
                    TBMemFree(src);
                    *pbuf = dst;
                    return size;
                }
                if (dst != *pbuf)
                    TBMemFree(dst);
            }
        } else {
            Seek(-1, 1);
        }
    }
    return 0;
}

// LZ decoder. Header: u8 n, then the item count big-endian in 1 (n == 0), 2 (n == 1) or 4 bytes.
// Then one flag bit per item (MSB first), then the items: flag 0 = literal byte, flag 1 = u16
// big-endian match, low 6 bits length - 3, high 10 bits distance - 1. Writes at most size bytes;
// returns the bytes written.
// FUNCTION: PINBALL 0x00458180
int __fastcall TBUnpackLZ(const unsigned char* src, unsigned char* dst, int size)
{
    unsigned char* start = dst;
    unsigned char n = *src;
    const unsigned char* fp = src + 1;
    unsigned int count = 0;
    if (n > 1) {
        count = *fp++ << 24;
        count += *fp++ << 16;
    }
    if (n > 0) {
        count += *fp++ << 8;
    }
    count += *fp++;
    char flags = *fp;
    const unsigned char* data = fp + ((count + 7) >> 3);
    fp++;
    for (unsigned int i = 0; i < count && size; i++) {
        if (flags < 0) {
            unsigned short v = *data++ << 8;
            v += *data++;
            unsigned short len = (v & 0x3f) + 3;
            const unsigned char* from = dst - (v >> 6) - 1;
            if (len > size)
                len = size;
            for (unsigned short k = len; k > 0; k--)
                *dst++ = *from++;
            size -= len;
        } else {
            *dst++ = *data++;
            size--;
        }
        if ((i & 7) == 7)
            flags = *fp++;
        else
            flags <<= 1;
    }
    return dst - start;
}
