// TBAnim: sprite animation resource. Each frame is a rect plus a command stream of shorts
// (opcode, args...; lengths in g_tbAnimCmdLen). Opcodes seen here:
//   0/1 end of frame   2 bitmap {table, index, x, y, drawFlags}   3 filled rect {x, y, w, h,
//   colour, colour2}   4 line {x0, y0, x1, y1, colour}   5 sound {id}   6 stop sound {id}
//   8 sound {id, a, b}
// Draw flags: 1 = mirror horizontally, 2 = flip vertically. Drawing goes to g_tbCurBuffer through
// small virtuals so a subclass can redirect it. m_srcW/H -> m_dstW/H scale every coordinate.
#include "toolbox/tbfileread.h"
#include "toolbox/tbanim.h"
#include "toolbox/tbbitmap.h"
#include "toolbox/tbstring.h"
#include "toolbox/tbbutton.h"   // TBRect
#include "toolbox/tbbfile.h"
#include "toolbox2/tbatom.h"

// Minimal view of the game's TBBuffer (include/pinball/tbbuffer.h; can't be included here
// because pinball/pbdraw_tb.h declares its own TBAnim).
class TBBuffer {
public:
    virtual ~TBBuffer();
    virtual void Invalidate(void*);
    virtual void Lock(int);
    virtual void Unlock(int);
    virtual void RealizePalette(int);
    virtual void SetPalette(int);
    virtual void DrawBitmap(TBBitmap* bmp, int x, int y, int flags);   // 0x18
    virtual void FillRect(int* r);                                     // 0x1c
    void DrawScaled(TBBitmap* bmp, int x, int y, int w, int h, int flags); // 0x00419900
    void DrawLine(int* pts);                                           // 0x0041a500
    unsigned int SetColor(unsigned int c);                             // 0x0041acc0
    unsigned int SetFlags(unsigned int f);                             // 0x0041ae50
    unsigned int ClearFlags(unsigned int f);                           // 0x0041aed0
    char pad04[0x40];
    unsigned int m_color;  // +0x44
};
extern TBBuffer* g_tbCurBuffer;  // 0x0047b120

// TBSound statics (0x4411d0..)
void __fastcall TBSound_Play(int id, int prio, int flags, int pan, int vol, int freq);  // 0x004411d0
void __fastcall TBSound_Stop(int id);                                       // 0x00441210
void __fastcall TBSound_Load(int id);                                       // 0x00441290
void __fastcall TBSound_Unload(int id);                                     // 0x004412b0

// .tba loader support (0x431100).
// File layout ("ANM:" chunk of a TBBFile):
//   'T' 'B' short version  short nRemap  short nFrames  short nSeqs
//   cmdSize (u16 if version < 1005, else u32)  u16 width  u16 height  [version >= 1002: 6 bytes]
//   nRemap * u16 frame remap table
//   nFrames * {x, y, w, h, u16 offset}  [version >= 1002: 2 more bytes each]
//   nSeqs * {u16 first, u16 id}
//   cmdSize bytes of command stream. Frame offsets count shorts and wrap at 64K: an offset
//   smaller than the previous one means the next 64K block.
// A "TAG:" atom chunk follows naming the bitmap tables (atom ids 1..n), loaded from the anim's dir.
char* __fastcall TBPathFileName(const char* path);  // 0x44aac0
extern int g_tbAnimMaxVersion;                      // 0x473348 newest .tba version understood
extern unsigned int g_tbBitmapOption;                 // 0x489b04 TBBitmapTable::Load flags

// FUNCTION: PINBALL 0x004310d0
TBAnim::TBAnim()
{
    memset(&m_data, 0, 14 * sizeof(int));
}

// Load (or AddRef an already loaded) animation. `into` lets a caller supply a subclass object;
// 0 allocates a plain TBAnim.
// FUNCTION: PINBALL 0x00431100
TBAnim* __fastcall TBLoadAnim(const char* name, TBAnim* into)
{
    TBBFile file;
    TBAnim* found = dynamic_cast<TBAnim*>(TBResource::Find(name));
    if (found) {
        found->AddRef(1);
        return found;
    }
    if (!file.Open(name, "rb") || !file.FindChunk("ANM:", 0))
        return 0;

    if (TBReadChar(file) != 'T')
        return 0;
    if (TBReadChar(file) != 'B')
        return 0;
    int version = TBReadShort(file);
    int nRemap = TBReadShort(file);
    int nFrames = TBReadShort(file);
    int nSeqs = TBReadShort(file);
    unsigned int cmdSize;
    if (version >= 1005)
        cmdSize = TBReadLong(file);
    else
        cmdSize = TBReadUShort(file);
    if (version > g_tbAnimMaxVersion) {
        g_tbBitmapError = 2;
        return 0;
    }

    char* data = (char*)TBMemAlloc(cmdSize + (nRemap + 2 + (nSeqs + nFrames * 3) * 2) * 2, 1);
    if (!data)
        return 0;
    TBAnim* anim = into;
    if (!anim) {
        anim = new TBAnim;
        if (!anim) {
            TBMemFree(data);
            return 0;
        }
    }
    anim->Add(name);

    anim->m_data = data;
    anim->m_remap = nRemap ? (unsigned short*)data : 0;
    char* frames = data + nRemap * 2;
    anim->m_frames = nFrames ? (TBAnimFrame*)frames : 0;
    char* seqs = frames + nFrames * 12;
    anim->m_seqs = nSeqs ? (TBAnimSeq*)seqs : 0;
    unsigned short* cmds = (unsigned short*)(seqs + nSeqs * 4 + 4);
    anim->m_numFrames = nRemap ? nRemap : nFrames;
    anim->m_dstW = 1;
    anim->m_srcW = 1;
    anim->m_dstH = 1;
    anim->m_srcH = 1;

    anim->m_width = TBReadUShort(file);
    anim->m_height = TBReadUShort(file);
    anim->m_numSeqs = nSeqs;
    if (version >= 1002)
        file.Seek(6, SEEK_CUR);

    unsigned short* remap = anim->m_remap;
    for (; nRemap; nRemap--)
        *remap++ = TBReadUShort(file);

    int prev = 0;
    int hi = 0;
    TBAnimFrame* f = anim->m_frames;
    for (; nFrames; nFrames--) {
        f->x = TBReadShort(file);
        f->y = TBReadShort(file);
        f->w = TBReadShort(file);
        f->h = TBReadShort(file);
        unsigned short off = TBReadUShort(file);
        if (off < prev)
            hi += 0x10000;
        prev = off;
        f->cmds = cmds + (off + hi);
        f++;
        if (version >= 1002)
            file.Seek(2, SEEK_CUR);
    }

    TBAnimSeq* s = anim->m_seqs;
    for (int k = nSeqs; k; k--) {
        s->first = TBReadUShort(file);
        s->id = TBReadUShort(file);
        s++;
    }

    file.TBFile::Read(cmds, cmdSize);
    // Files older than 1002 store the bitmap draw flags (opcode 2, word 5) with bits 1/2 swapped.
    for (unsigned short* c = cmds; *c != 1; c += g_tbAnimCmdLen[*c]) {
        switch (*c) {
        case 2:
            if (version < 1002) {
                unsigned short fl = c[5];
                if (fl != 0 && fl != 3)
                    c[5] = fl ^ 3;
            }
            break;
        }
    }

    TBAtomRemoveAll(0x5fc1);
    int left = anim->m_numTables = TBAtomLoad(0x5fc1, &file, "TAG:");
    int n = 0;
    while (left) {
        n++;
        if (TBAtomGetString(0x5fc1, n))
            left--;
    }
    anim->m_numTables = n + 1;
    anim->m_tables = (TBBitmapTable**)TBMemAlloc((n + 1) * sizeof(TBBitmapTable*), 1);
    if (!anim->m_tables) {
        anim->Remove();
        return 0;
    }

    char path[300];
    TBStrCpy(path, anim->GetPath());
    char* fn = TBPathFileName(path);
    for (int i = 1; i < anim->m_numTables; i++) {
        const char* tag = TBAtomGetString(0x5fc1, i);
        if (tag) {
            TBStrCpy(fn, tag);
            anim->m_tables[i] = TBBitmapTable::Load(path, g_tbBitmapOption);
        }
    }
    TBAtomRemoveAll(0x5fc1);
    return anim;
}

// FUNCTION: PINBALL 0x00431620
bool TBAnim::Remove()
{
    if (!TBResource::Remove())
        return false;
    if (m_tables) {
        for (int i = 0; i < m_numTables; i++)
            if (m_tables[i])
                ((TBResource*)m_tables[i])->Remove();
        TBMemFree(m_tables);
    }
    TBMemFree(m_data);
    delete this;
    return true;
}

// Draw one frame (after the optional remap) at x,y. False if the index is out of range or the
// scale is degenerate.
// FUNCTION: PINBALL 0x00431680
bool TBAnim::Draw(unsigned int frame, int x, int y, unsigned int flags)
{
    if (frame >= m_numFrames || !m_srcW || !m_dstW || !m_srcH || !m_dstH)
        return false;
    unsigned int idx;
    if (m_remap)
        idx = m_remap[frame];
    else
        idx = frame;
    TBAnimFrame* f = &m_frames[idx];
    int dx, dy;
    if (flags & 1)
        dx = m_width - f->w - f->x;
    else
        dx = f->x;
    if (flags & 2)
        dy = m_height - f->h - f->y;
    else
        dy = f->y;
    if (m_srcW != m_dstW)
        dx = m_dstW * dx / m_srcW;
    if (m_srcH != m_dstH)
        dy = m_dstH * dy / m_srcH;
    DrawFrame(f, dx + x, dy + y, flags);
    return true;
}

// First frame of the sequence with this id (id -1 = one past the last frame).
// FUNCTION: PINBALL 0x00431760
unsigned int TBAnim::FindSequence(unsigned int id)
{
    if (id == (unsigned int)-1)
        return m_numFrames;
    TBAnimSeq* s = m_seqs;
    if (!s)
        return 0;
    while (s->id && s->id != id)
        s++;
    return s->first;
}

// FUNCTION: PINBALL 0x004317b0
int TBAnim::SequenceLength(unsigned int id)
{
    if (id == (unsigned int)-1)
        return m_numFrames;
    TBAnimSeq* s = m_seqs;
    if (!s)
        return 0;
    while (s->id && s->id != id)
        s++;
    if (!s->id)
        return 0;
    if (s[1].id)
        return s[1].first - s->first;
    return m_numFrames - s->first;
}

// rect = {x, y, w, h} of one frame; TBANIM_ALL returns the union of every frame.
// DECOMP: the loop reuses the frame parameter and a TBRect local (field-order zero stores);
// both branches fall to one `return true`.
// FUNCTION: PINBALL 0x00431830
bool TBAnim::GetFrameRect(unsigned int frame, TBRect* rect)
{
    if (frame == TBANIM_ALL) {
        rect->x = 0;
        rect->y = 0;
        rect->w = m_width;
        rect->h = m_height;
        for (frame = 0; frame < m_numFrames; frame++) {
            TBRect r;
            GetFrameRect(frame, &r);
            if (r.x + r.w > rect->x + rect->w)
                rect->w = r.x - rect->x + r.w;
            if (r.x < rect->x) {
                rect->w += rect->x - r.x;
                rect->x = r.x;
            }
            if (r.h + r.y > rect->y + rect->h)
                rect->h = r.y - rect->y + r.h;
            if (r.y < rect->y) {
                rect->h += rect->y - r.y;
                rect->y = r.y;
            }
        }
    } else {
        if (frame >= m_numFrames)
            return false;
        unsigned int idx;
        if (m_remap)
            idx = m_remap[frame];
        else
            idx = frame;
        TBAnimFrame* f = &m_frames[idx];
        rect->x = f->x;
        rect->y = f->y;
        rect->w = f->w;
        rect->h = f->h;
    }
    return true;
}

// Pull in the bitmaps and sounds a frame uses (TBANIM_ALL: every bitmap in every table).
// Unload below is the mirror image.
// FUNCTION: PINBALL 0x00431970
void TBAnim::Load(unsigned int frame)
{
    if (frame == TBANIM_ALL) {
        for (int i = 0; i < m_numTables; i++)
            if (m_tables[i])
                m_tables[i]->GetBitmap((unsigned int)-1);
        return;
    }
    if (frame >= m_numFrames)
        return;
    unsigned int idx;
    if (m_remap)
        idx = m_remap[frame];
    else
        idx = frame;
    unsigned short* c = m_frames[idx].cmds;
    while (*c != 0 && *c != 1) {
        switch (*c) {
        case 2: {
            TBBitmapTable* t = m_tables[(short)c[1]];
            if (t)
                t->GetBitmap((short)c[2]);
            break;
        }
        case 5:
        case 8:
            TBSound_Load((short)c[1]);
            break;
        }
        c += g_tbAnimCmdLen[*c];
    }
}

// FUNCTION: PINBALL 0x00431a30
void TBAnim::Unload(unsigned int frame)
{
    if (frame == TBANIM_ALL) {
        for (int i = 0; i < m_numTables; i++)
            if (m_tables[i])
                m_tables[i]->FreeBits((unsigned int)-1);
        return;
    }
    if (frame >= m_numFrames)
        return;
    unsigned int idx;
    if (m_remap)
        idx = m_remap[frame];
    else
        idx = frame;
    unsigned short* c = m_frames[idx].cmds;
    while (*c != 0 && *c != 1) {
        switch (*c) {
        case 2: {
            TBBitmapTable* t = m_tables[(short)c[1]];
            if (t)
                t->FreeBits((short)c[2]);
            break;
        }
        case 5:
        case 8:
            TBSound_Unload((short)c[1]);
            break;
        }
        c += g_tbAnimCmdLen[*c];
    }
}

// FUNCTION: PINBALL 0x00431af0
void TBAnim::DrawFrame(TBAnimFrame* f, int x, int y, unsigned int flags)
{
    TBBuffer* buf = g_tbCurBuffer;
    if (!buf)
        return;
    unsigned short* c = f->cmds;
    int by, bx;
    unsigned int oldColor;
    while (*c != 0 && *c != 1) {
        switch (*c) {
        case 2: {
            TBBitmapTable* t = m_tables[(short)c[1]];
            if (t) {
                TBBitmap* bmp = t->GetBitmap((short)c[2]);
                if (bmp) {
                    if (flags & 1)
                        bx = f->w - (short)c[3] - bmp->width;
                    else
                        bx = (short)c[3];
                    if (flags & 2)
                        by = f->h - bmp->height - (short)c[4];
                    else
                        by = (short)c[4];
                    if (m_dstW == m_srcW && m_dstH == m_srcH) {    // c[5] = per-blit flags, xored with ours
                        DrawBitmap(bmp, bx + x, by + y, (short)c[5] ^ flags);
                    } else {
                        bx = m_dstW * bx / m_srcW;
                        by = m_dstH * by / m_srcH;
                        DrawBitmapScaled(bmp, bx + x, by + y, bmp->width * m_dstW / m_srcW,
                                         bmp->height * m_dstH / m_srcH, (short)c[5] ^ flags);
                    }
                }
            }
            break;
        }
        case 3: {   // filled rect; c[6] bit 15 = fill with buffer flag 8 in colour c[6] first,
                    // then again in c[5] if that differs
            int r[4];
            r[0] = bx + x;
            r[1] = by + y;
            r[2] = (short)c[3];
            r[3] = (short)c[4];
            int neg = (char)(c[6] >> 15) & 1;
            unsigned int oldFlags;
            if (neg) {
                oldFlags = buf->SetFlags(8);
                oldColor = buf->SetColor(c[6] & 0x7fff);
            } else {
                oldFlags = buf->ClearFlags(8);
                oldColor = buf->SetColor((short)c[5]);
            }
            // DECOMP: rx/ry are reference locals bound to plain ints: with them (and `rx += x`
            // first) the y load of the final sums takes ebx as in the original (plain ints: edx).
            int rx0, ry0;
            int& rx = rx0;
            int& ry = ry0;
            if (flags & 1)
                rx = f->w - (short)c[1] - (short)c[3];
            else
                rx = (short)c[1];
            if (flags & 2)
                ry = f->h - (short)c[2] - (short)c[3];
            else
                ry = (short)c[2];
            if (m_dstW != m_srcW || m_dstH != m_srcH) {
                rx = m_dstW * rx / m_srcW;
                ry = m_dstH * ry / m_srcH;
                r[2] = m_dstW * rx / m_srcW;
                r[3] = m_dstH * ry / m_srcH;
            }
            rx += x;
            ry += y;
            r[0] = rx;
            r[1] = ry;
            FillRect(r);
            if (neg && buf->m_color != (unsigned int)(short)c[5]) {
                buf->ClearFlags(8);
                buf->SetColor((short)c[5]);
                FillRect(r);
            }
            buf->ClearFlags(8);
            buf->SetFlags(oldFlags);
            buf->SetColor(oldColor);
            break;
        }
        case 4: {   // line
            int p[4];
            p[0] = (short)c[1];
            p[1] = (short)c[2];
            p[2] = (short)c[3];
            p[3] = (short)c[4];
            oldColor = buf->SetColor((short)c[5]);
            if (flags & 1) {
                p[0] = f->w - p[0];
                p[2] = f->w - p[2];
            }
            if (flags & 2) {
                p[1] = f->h - p[1];
                p[3] = f->h - p[3];
            }
            if (m_dstW != m_srcW || m_dstH != m_srcH) {
                p[0] = m_dstW * p[0] / m_srcW;
                p[1] = m_dstH * p[1] / m_srcH;
                p[2] = m_dstW * p[2] / m_srcW;
                p[3] = m_dstH * p[3] / m_srcH;
            }
            p[0] += x;
            p[1] += y;
            p[2] += x;
            p[3] += y;
            DrawLine(p);
            buf->SetColor(oldColor);
            break;
        }
        case 5:
            PlaySound((short)c[1], 1, 0, 0, -1, 0);
            break;
        case 8:
            PlaySound((short)c[1], (short)c[2], (short)c[3], 0, -1, 0);
            break;
        case 6:
            StopSound((short)c[1]);
            break;
        }
        c += g_tbAnimCmdLen[*c];
    }
}

// FUNCTION: PINBALL 0x00431f60
void TBAnim::DrawBitmap(TBBitmap* bmp, int x, int y, int flags)
{
    g_tbCurBuffer->DrawBitmap(bmp, x, y, flags);
}

// FUNCTION: PINBALL 0x00431f90
void TBAnim::DrawBitmapScaled(TBBitmap* bmp, int x, int y, int w, int h, int flags)
{
    g_tbCurBuffer->DrawScaled(bmp, x, y, w, h, flags);
}

// FUNCTION: PINBALL 0x00431fc0
void TBAnim::FillRect(int* rect)
{
    g_tbCurBuffer->FillRect(rect);
}

// FUNCTION: PINBALL 0x00431fe0
void TBAnim::DrawLine(int* pts)
{
    g_tbCurBuffer->DrawLine(pts);
}

// FUNCTION: PINBALL 0x00432000
void TBAnim::StopSound(int id)
{
    TBSound_Stop(id);
}

// FUNCTION: PINBALL 0x00432010
void TBAnim::PlaySound(int id, int prio, int flags, int pan, int vol, int freq)
{
    TBSound_Play(id, prio, flags, pan, vol, freq);
}
