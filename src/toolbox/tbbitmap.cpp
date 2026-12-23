// TBBitmapTable: shared, reference-counted table of 8-bit bitmaps read from one file. The
// header (count and sizes) is read on first use; pixel data per bitmap on demand, and can be
// freed again with FreeBits. Three on-disk formats are tried in turn (readers live in toolbox2).
#include "toolbox/tbbitmap.h"
#include "toolbox/tbbfile.h"
#include "toolbox/tbstring.h"

int g_tbBitmapError;
static int s_bitmapOption;   // set/read through TBSetBitmapOption / TBGetBitmapOption

// FUNCTION: PINBALL 0x00433600
TBBitmapTable::TBBitmapTable()
{
    memset(&m_file, 0, 10 * sizeof(int));
}

// Find an already loaded table by name (AddRef) or create one. flags: 2 = load every bitmap now,
// 0x80 = read the header now and fail if it has no bitmaps, 0x100 = keep a TBBFile open on it
// (only honoured together with 1).
// FUNCTION: PINBALL 0x00433630
TBBitmapTable* __fastcall TBBitmapTable::Load(const char* name, unsigned int flags)
{
    TBBitmapTable* t = dynamic_cast<TBBitmapTable*>(TBResource::Find(name));
    if (t) {
        t->AddRef(1);
        return t;
    }
    t = new TBBitmapTable;
    if (!t)
        return 0;
    t->Add(name);
    t->m_flags = flags;
    if (!(flags & 1))
        flags &= ~0x100;
    if (flags & 0x100) {
        t->m_file = new TBBFile;
        if (!t->m_file->Open(name, "rb")) {
            t->Remove();
            return 0;
        }
    }
    if (flags & 0x80) {
        t->GetBitmap((unsigned int)-2);
        if (!t->m_count) {
            t->Remove();
            return 0;
        }
    }
    if (flags & 2)
        t->GetBitmap((unsigned int)-1);
    return t;
}

// FUNCTION: PINBALL 0x00433710
bool TBBitmapTable::Remove()
{
    if (!TBResource::Remove())
        return false;
    if (m_file)
        delete m_file;
    FreeBits((unsigned int)-1);
    if (m_palette)
        operator delete(m_palette);
    TBMemFree(m_remap);
    TBMemFree(m_offsets);
    TBMemFree(m_rel);
    TBMemFree(m_bitmaps);
    delete this;
    return true;
}

// Bitmap `index` with its pixels loaded, or 0. index -1 loads every bitmap. If the header has not
// been read yet, tries format 0, 1, then 2 until one yields bitmaps; g_tbBitmapError 1 (no file)
// or 8 stops the search.
// FUNCTION: PINBALL 0x00433790
TBBitmap* TBBitmapTable::GetBitmap(unsigned int index)
{
    if (index < (unsigned int)m_count && m_bitmaps && m_bitmaps[index].bits)
        return &m_bitmaps[index];
    const char* path = GetPath();
    if (!path) {
        g_tbBitmapError = 1;
        return 0;
    }
    if (!m_count) {
        int all = ((m_flags & 1) && index != (unsigned int)-1) ? 1 : 0;
        g_tbBitmapError = 0;
        int fmt = 0;   // which reader to try next
        while (1) {
            if (g_tbBitmapError == 1)
                break;
            switch (fmt) {
            case 0:
                ReadFormat0(path, all);
                break;
            case 1:
                ReadFormat1(path, all);
                break;
            case 2:
                ReadFormat2(path);
                break;
            default:
                return 0;
            }
            if (m_count)
                break;
            fmt++;
            if (g_tbBitmapError == 8)
                break;
        }
        if (!m_count)
            return 0;
    }
    if (index == (unsigned int)-1) {
        for (int i = 0; i < m_count; i++) {
            if (!ReadCached(path, i))
                ReadBits(path, i);
        }
    }
    if (index >= (unsigned int)m_count)
        return 0;
    if (!ReadCached(path, index))
        ReadBits(path, index);
    return &m_bitmaps[index];
}

// FUNCTION: PINBALL 0x004338b0
void TBBitmapTable::FreeBits(unsigned int index)
{
    if (index == (unsigned int)-1) {
        for (int i = 0; i < m_count; i++) {
            TBMemFree(m_bitmaps[i].bits);
            m_bitmaps[i].bits = 0;
        }
    } else if (index < (unsigned int)m_count) {
        TBMemFree(m_bitmaps[index].bits);
        m_bitmaps[index].bits = 0;
    }
}

// Run every pixel of an 8-bit bitmap through a 256-entry index table, in place.
// FUNCTION: PINBALL 0x00433920
void TBBitmapTable::Remap(TBBitmap* bmp, const unsigned char* table)
{
    if (bmp && table) {
        unsigned char* p = bmp->bits;
        for (int y = bmp->height; y; y--) {
            for (int x = bmp->width; x; x--) {
                *p = table[*p];
                p++;
            }
            p += bmp->pitch - bmp->width;
        }
    }
}

// FUNCTION: PINBALL 0x00433970
int __fastcall TBSetBitmapOption(int value)
{
    int old = s_bitmapOption;
    s_bitmapOption = value;
    return old;
}

// FUNCTION: PINBALL 0x00433980
int TBGetBitmapOption()
{
    return s_bitmapOption;
}

// Number of bitmaps; reads the header if needed.
// FUNCTION: PINBALL 0x00433990
int TBBitmapTable::GetCount()
{
    if (!m_count)
        GetBitmap(0);
    return m_count;
}
