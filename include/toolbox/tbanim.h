// TBAnim: animation (sprite sequence) resource. Frames reference bitmaps in TBBitmapTables
// and carry a small command stream (bitmap blits, rects, lines, sounds).
#ifndef TOOLBOX_TBANIM_H
#define TOOLBOX_TBANIM_H

#include "toolbox/tbresource.h"

class TBBitmapTable;
struct TBBitmap;
class TBRect;

// 12 bytes
struct TBAnimFrame {
    short x, y, w, h;          // +0x00 frame rect
    unsigned short* cmds;      // +0x08 command stream (see TBAnim::Draw)
};

// {first frame, sequence id} pairs, terminated by id 0.
struct TBAnimSeq {
    unsigned short first;
    unsigned short id;
};

#define TBANIM_ALL 0x1e61   // "all frames" pseudo index

// Command lengths in shorts, indexed by opcode.
extern const int g_tbAnimCmdLen[];

class TBAnim : public TBResource {
public:
    TBAnim();
    virtual bool Remove();                                                // 0
    virtual void DrawBitmap(TBBitmap* bmp, int x, int y, int flags);      // 1
    virtual void DrawBitmapScaled(TBBitmap* bmp, int x, int y, int w, int h, int flags); // 2
    virtual void FillRect(int* rect);                                     // 3
    virtual void DrawLine(int* pts);                                      // 4
    virtual void PlaySound(int id, int prio, int flags, int pan, int vol, int freq); // 5
    virtual void StopSound(int id);                                       // 6

    bool Draw(unsigned int frame, int x, int y, unsigned int flags);
    unsigned int FindSequence(unsigned int id);
    int SequenceLength(unsigned int id);
    bool GetFrameRect(unsigned int frame, TBRect* r);
    void Load(unsigned int frame);
    void Unload(unsigned int frame);
    void DrawFrame(TBAnimFrame* f, int x, int y, unsigned int flags);

    void* m_data;             // +0x18 file blob
    unsigned short* m_remap;  // +0x1c optional frame remap
    TBAnimFrame* m_frames;    // +0x20
    TBAnimSeq* m_seqs;        // +0x24
    unsigned int m_numFrames; // +0x28
    int m_width;              // +0x2c
    int m_height;             // +0x30
    int m_numSeqs;            // +0x34
    int m_numTables;          // +0x38
    TBBitmapTable** m_tables; // +0x3c
    int m_srcW;               // +0x40 scale x: m_dstW / m_srcW
    int m_dstW;               // +0x44
    int m_srcH;               // +0x48
    int m_dstH;               // +0x4c
};

// TBLoadAnim: load (or AddRef an already loaded) .tba; `into` lets a caller supply a subclass object.
TBAnim* __fastcall TBLoadAnim(const char* name, TBAnim* into);

#endif
