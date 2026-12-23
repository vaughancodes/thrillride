#include "toolbox2/tbbmp2.h"

// TBBitmapTable format readers (called from TBBitmapTable::GetBitmap 0x433790).
// Bitmap tables are TBBFile chunk files (or a plain .BMP for format 0). Common layout after the
// chunk header: u16 version, u16 count, [u16 bits per pixel], u32 offset per bitmap, then the
// bitmaps. With all = 0 every bitmap is read now; otherwise only the header is read and
// ReadBits/ReadCached load single bitmaps on demand through the offset table.
// m_flags: 4 apply MAP: remap, 8 no palette, 0x10 skip MAP:, 0x20 don't keep offsets,
// 0x40 load REL: (8 bytes per bitmap). Result goes in g_tbBitmapError (0 ok, 2 bad file,
// 10 bad index).

// Compressed table ("CPL:" header, "CPA:" bitmap data, version 1100); bitmaps via ReadPacked.
// DECOMP: failed allocation returns early (pushes at entry as in the original). n is declared in
// DECOMP: the CPA: block, the `all` arm stores a literal 0 and k is a `for (k; k; k--)` counter: then
// DECOMP: n shares ebx with the zero constant and k goes to the dead `path` slot, as in the original.
// FUNCTION: PINBALL 0x0044e420
void TBBitmapTable::ReadFormat1(const char* path, int all)
{
    TBBFile file;
    TBBFile* f = &file;
    if (m_file)
        f = m_file;
    else if (!file.Open(path, "rb"))
        goto out;
    if (!f->FindChunk("CPL:", 0) && !f->FindChunk("CPA:", 0)) {
        g_tbBitmapError = 2;
    } else {
        f->GetSize();
        {
            unsigned short v;
            f->Read(&v, 2);
            m_version = v;
        }
        if (m_version != 0x44c) {   // 1100
            g_tbBitmapError = 2;
        } else {
            {
                unsigned short v;
                f->Read(&v, 2);
                m_count = v;
            }
            TBBitmap* bmps = (TBBitmap*)TBMemAlloc(m_count * sizeof(TBBitmap), 1);
            if (!bmps) {
                file.Close();
                return;
            }
            {
                m_bitmaps = bmps;
                {
                    unsigned short v;
                    f->Read(&v, 2);
                    m_depth = v >> 3;   // bits -> bytes per pixel
                }
                if (m_depth == 1 && !(m_flags & 8))
                    m_palette = new TBPalette(0, false);
                for (int i = 0; i < m_count; i++) {
                    bmps[i].depth = (short)m_depth;
                    if (m_palette)
                        bmps[i].pal = m_palette->m_handle;
                }
                if (!(m_flags & 0x20)) {
                    m_offsets = (unsigned int*)TBMemAlloc(m_count * 4, 0);
                    if (m_offsets)
                        f->Read(m_offsets, m_count * 4);
                    else
                        f->Seek(m_count * 4, 1);
                } else {
                    f->Seek(m_count * 4, 1);
                }
                TBBitmap* b = m_bitmaps;
                if ((m_flags & 0x40) && f->FindChunk("REL:", 0)) {
                    m_rel = TBMemAlloc(m_count * 8, 0);
                    f->Read(m_rel, m_count * 8);
                }
                if (!all) {
                    if (!f->FindChunk("CPA:", 0)) {
                        g_tbBitmapError = 2;
                    } else {
                        int n = 0;
                        for (int k = m_count; k; k--) {
                            n += TBReadPackedBitmap(f, b);
                            b++;
                        }
                        if (n == m_count)
                            g_tbBitmapError = 0;
                    }
                } else {
                    g_tbBitmapError = 0;
                }
            }
        }
    }
    file.Close();
out:;
}

// Loads bitmap index of a compressed table on demand. Returns true if it is (now) loaded.
// FUNCTION: PINBALL 0x0044e670
bool TBBitmapTable::ReadBits(const char* path, int index)
{
    TBBFile file;
    TBBFile* f = &file;
    if (index < 0 || index >= m_count) {
        g_tbBitmapError = 10;
    } else {
        TBBitmap* b = &m_bitmaps[index];
        if (b->bits)
            return true;
        if (m_file)
            f = m_file;
        else if (!file.Open(path, "rb"))
            return false;
        if (m_offsets) {
            f->Seek(m_offsets[index], 0);
        } else {
            f->Seek(index * 4 + 0xe, 0);   // offset table after chunk header + 3 words
            int off;
            f->Read(&off, 4);
            f->Seek(off, 0);
        }
        if (TBReadPackedBitmap(f, b))
            g_tbBitmapError = 0;
        file.Close();
        return true;
    }
    return false;
}

// One compressed bitmap: u32 unpacked size, then a ReadPacked stream. The unpacked data keeps
// its own int header (width at [3], height at [4], [6] -> flags); [0] is replaced by the size.
// Returns 1, or 0 (bitmap cleared) if out of memory.
// FUNCTION: PINBALL 0x0044e770
int __fastcall TBReadPackedBitmap(TBFile* f, TBBitmap* b)
{
    int size;
    {
    unsigned int rd;
    f->Read(&rd, 4);
    size = rd;
    }
    b->bits = (unsigned char*)TBMemAlloc(size, 0);
    if (!b->bits) {
        memset(b, 0, sizeof(TBBitmap));
        return 0;
    }
    f->ReadPacked((void**)&b->bits, size, false);
    int* h = (int*)b->bits;
    h[0] = size;
    b->width = (short)h[3];
    b->height = (short)h[4];
    b->flags = (short)h[6];
    return 1;
}

// Uncompressed/packed table ("INF:" or "BMP:"). Version <= 1000 is the old layout (8-bit only,
// sizes stored per bitmap, raw-packed data); 1001 adds depth, a size table and optional PAL:
// (256 RGBQUAD), MAP: (256-byte remap) and REL: chunks before the BMP: data.
// DECOMP: the failed allocation closes and returns on its own (not `goto done`): an early return
// DECOMP: inside the body stops the compiler from shrink-wrapping esi/edi past the failed open.
// FUNCTION: PINBALL 0x0044e7f0
void TBBitmapTable::ReadFormat2(const char* path, int all)
{
    TBBFile file;
    TBBFile* f = &file;
    if (m_file)
        f = m_file;
    else if (!file.Open(path, "rb"))
        goto out;    // DECOMP: failed open: skip file.Close(), straight to the destructor (as the original)
    if (f->FindChunk("INF:", 0) || f->FindChunk("BMP:", 0)) {
        {
            unsigned short v;
            f->Read(&v, 2);
            m_version = v;
        }
        if (m_version <= 0x3e9 && m_version != 0x4e49) {
            {
                unsigned short v;
                f->Read(&v, 2);
                m_count = v;
            }
            TBBitmap* b = (TBBitmap*)TBMemAlloc(m_count * sizeof(TBBitmap), 1);
            if (!b) {
                file.Close();
                return;
            }
            m_bitmaps = b;
            if (m_version > 1000) {
                unsigned short d;
                f->Read(&d, 2);
                m_depth = d >> 3;
            } else {
                m_depth = 1;
            }
            if (m_depth == 1 && !(m_flags & 8))
                m_palette = new TBPalette(0, false);
            int i;
            for (i = 0; i < m_count; i++) {
                b[i].depth = (short)m_depth;
                if (m_palette)
                    b[i].pal = m_palette->m_handle;
            }
            if (!(m_flags & 0x20)) {
                m_offsets = (unsigned int*)TBMemAlloc(m_count * 4, 0);
                if (m_offsets)
                    f->Read(m_offsets, m_count * 4);
                else
                    f->Seek(m_count * 4, 1);
            } else {
                f->Seek(m_count * 4, 1);
            }
            if (m_version > 1000) {
                for (i = 0; i < m_count; i++) {
                    unsigned short w, h;
                    f->Read(&w, 2);
                    b->width = w;
                    f->Read(&h, 2);
                    b->height = h;
                    b++;
                }
                b = m_bitmaps;
            }
            if (m_version > 1000 && m_palette && f->FindChunk("PAL:", 0)) {
                RGBQUAD pal[256];
                f->Read(pal, sizeof(pal));
                TBPalette* p = m_palette;
                memcpy(p->m_rgb, pal, sizeof(pal));
                p->Update();
            }
            if (m_version > 1000 && !(m_flags & 0x10) && f->FindChunk("MAP:", 0)) {
                m_remap = (unsigned char*)TBMemAlloc(0x100, 0);
                f->Read(m_remap, 0x100);
            }
            if (m_version > 1000 && (m_flags & 0x40) && f->FindChunk("REL:", 0)) {
                m_rel = TBMemAlloc(m_count * 8, 0);
                f->Read(m_rel, m_count * 8);
            }
            if (!all) {
                if (m_version > 1000 && !f->FindChunk("BMP:", 0))
                    goto bad;
                int n = 0;
                for (int k = m_count; k; k--) {
                    n += TBReadRawBitmap(f, b, m_version);
                    if ((m_flags & 4) && m_remap)
                        Remap(b, m_remap);
                    b++;
                }
                if (n == m_count)
                    g_tbBitmapError = 0;
            } else {
                g_tbBitmapError = 0;
            }
            if (m_version <= 1000 && (m_flags & 0x40) && f->FindChunk("REL:", 0)) {
                m_rel = TBMemAlloc(m_count * 8, 0);
                f->Read(m_rel, m_count * 8);
            }
            goto done;
        }
    }
bad:
    g_tbBitmapError = 2;
done:
    file.Close();
out:;
}

// Loads bitmap index of an INF:/BMP: table on demand (remapped if m_flags & 4).
// FUNCTION: PINBALL 0x0044ebb0
bool TBBitmapTable::ReadCached(const char* path, int index)
{
    TBBFile file;
    TBBFile* f = &file;
    if (index < 0 || index >= m_count) {
        g_tbBitmapError = 10;
    } else {
        TBBitmap* b = &m_bitmaps[index];
        if (b->bits)
            return true;
        if (m_file)
            f = m_file;
        else if (!file.Open(path, "rb"))
            return false;
        if (!f->FindChunk("INF:", 0) && !f->FindChunk("BMP:", 0)) {
            g_tbBitmapError = 2;
            file.Close();
            return false;
        }
        if (m_offsets) {
            f->Seek(m_offsets[index], 0);
        } else {
            f->Seek(index * 4 + 0xe, 0);   // offset table after chunk header + 3 words
            int off;
            f->Read(&off, 4);
            f->Seek(off, 0);
        }
        if (TBReadRawBitmap(f, b, m_version)) {
            g_tbBitmapError = 0;
            if ((m_flags & 4) && m_remap)
                Remap(b, m_remap);
        }
        if (m_palette)
            b->pal = m_palette->m_handle;
        file.Close();
        return true;
    }
    return false;
}

// One uncompressed bitmap: s16 width, s16 height, then ReadPacked data (raw for version <= 1000).
// Rows are 4-byte aligned in memory; if the file stored them unpadded they are spread out in
// place, working backwards from the last byte so nothing is overwritten before it is moved.
// FUNCTION: PINBALL 0x0044ed20
int __fastcall TBReadRawBitmap(TBFile* f, TBBitmap* b, int version)
{
    short v;
    f->Read(&v, 2);
    b->width = v;
    f->Read(&v, 2);
    int pitch = (b->depth * b->width + 3) & ~3;
    int size = v * pitch;
    b->height = v;
    b->bits = (unsigned char*)TBMemAlloc(size, 0);
    b->pitch = (short)pitch;
    b->flags = 0;
    if (!b->bits) {
        memset(b, 0, sizeof(TBBitmap));
        return 0;
    }
    int got = f->ReadPacked((void**)&b->bits, size, version <= 1000);
    if (pitch != b->width && size != got) {
        // DECOMP: reference-bound locals keep each pointer in one web: src's `- 1` stays a separate
        // DECOMP: dec and dst's sum is computed in place (compiler_rules.md C1 wave 24 note).
        unsigned char* src0 = b->bits + got;
        unsigned char*& src = src0;
        src--;
        unsigned char* dst0 = b->bits;
        unsigned char*& dst = dst0;
        dst += b->height * pitch - 1;
        for (int y = b->height; y; y--) {
            int k;
            for (k = pitch - b->width; k; k--)
                *dst-- = 0;
            for (k = b->width; k; k--)
                *dst-- = *src--;
        }
    }
    return 1;
}

// Windows .BMP (8 bit, or 24 bit converted to 15 bit 5-5-5); also accepts a missing file header
// and OS/2 core headers.
// DECOMP: the file header is a 16-byte char buffer in the outer block, not a block-scoped
// DECOMP: BITMAPFILEHEADER (that one shares the core-header slot and the frame is 0xc too small).
// FUNCTION: PINBALL 0x0044ee10
void TBBitmapTable::ReadFormat0(const char* path)
{
    TBFile unused;
    int core = 0;
    TBBFile file;
    TBBFile* f = &file;
    if (m_file)
        f = m_file;
    else if (!file.Open(path, "rb"))
        return;
    {
        BITMAPINFOHEADER bi;
        char fh[16];   // BITMAPFILEHEADER (14 bytes); only bfType is looked at
        if (!f->Read(fh, 14))
            goto bad;
        if (*(unsigned short*)fh != 0x4d42)   // no "BM" file header: info header starts the file
            f->Seek(0, 0);
        if (!f->Read(&bi, sizeof(bi)))
            goto bad;
        if (bi.biSize == sizeof(BITMAPCOREHEADER)) {
            BITMAPCOREHEADER ch = *(BITMAPCOREHEADER*)&bi;
            bi.biSize = sizeof(BITMAPINFOHEADER);
            bi.biWidth = ch.bcWidth;
            bi.biHeight = ch.bcHeight;
            bi.biPlanes = ch.bcPlanes;
            bi.biBitCount = ch.bcBitCount;
            bi.biCompression = 0;
            bi.biSizeImage = 0;
            bi.biXPelsPerMeter = 0;
            bi.biYPelsPerMeter = 0;
            bi.biClrUsed = 0;
            bi.biClrImportant = 0;
            f->Seek(-0x1c, 1);   // read 40 bytes, header was 12: back up to the palette
            core = 1;
        }
        int is24 = bi.biBitCount == 24;
        if (is24)
            bi.biBitCount = 16;
        if (bi.biPlanes != 1 || (bi.biBitCount != 8 && bi.biBitCount != 16))
            goto bad;
        TBBitmap* b = (TBBitmap*)TBMemAlloc(sizeof(TBBitmap), 1);
        if (!b)
            goto close;
        int pitch = ((bi.biBitCount >> 3) * bi.biWidth + 3) & ~3;
        b->bits = (unsigned char*)TBMemAlloc(pitch * bi.biHeight, 0);
        if (!b->bits) {
            file.Close();
            TBMemFree(b);
            return;
        }
        m_count = 1;
        m_bitmaps = b;
        m_depth = bi.biBitCount >> 3;
        b->width = (short)bi.biWidth;
        b->height = (short)bi.biHeight;
        b->pitch = (short)pitch;
        b->depth = (short)m_depth;
        int ncol = bi.biClrUsed;
        if (!ncol && bi.biBitCount <= 8)
            ncol = 1 << bi.biBitCount;
        if (m_depth == 1 && !(m_flags & 8)) {
            RGBQUAD pal[256];
            memset(pal, 0, sizeof(pal));
            for (int k = 0; k < 256; k++) {   // file has B,G,R(,x): stored with R and B swapped
                unsigned char blue, red, green;
                f->Read(&red, 1);
                pal[k].rgbRed = red;
                f->Read(&green, 1);
                pal[k].rgbGreen = green;
                f->Read(&blue, 1);
                pal[k].rgbBlue = blue;
                if (!core)
                    f->Seek(1, 1);
            }
            m_palette = new TBPalette(pal, 0, 256);
            b->pal = m_palette->m_handle;
        } else {
            if (core)
                f->Seek(ncol * 3, 1);
            else
                f->Seek(ncol * 4, 1);
        }
        unsigned short* dst = (unsigned short*)b->bits;
        if (!is24) {
            f->Read(dst, b->height * b->pitch);
        } else {
            // 24-bit rows (B,G,R, padded to 4 bytes) -> 15-bit 0RRRRRGGGGGBBBBB
            int pad = ((b->width * 3 + 3) & ~3) - b->width * 3;
            for (int y = b->height; y; y--) {
                for (int x = b->pitch / 2; x; x--) {
                    unsigned char blue, red, green;
                    f->Read(&blue, 1);
                    *dst = blue >> 3;
                    f->Read(&green, 1);
                    *dst |= (green & ~7) << 2;
                    f->Read(&red, 1);
                    *dst++ |= (red & ~7) << 7;
                }
                f->Seek(pad, 1);
            }
        }
        TBFlipRows(b->bits, b->depth * b->width, b->height, b->pitch);   // BMP is bottom-up
        file.Close();
        g_tbBitmapError = 0;
        return;
    }
bad:
    g_tbBitmapError = 2;
close:
    file.Close();
}
