// TBAnim as the game code sees it: the class of include/toolbox/tbanim.h (vtable 0x467700, size
// 0x50), on the game-side TBResource (pinball/tbresource.h, which explains why it is separate).
#ifndef PINBALL_TBANIM_H
#define PINBALL_TBANIM_H

#include "pinball/tbresource.h"

class TBBitmapTable;
struct TBBitmap;
class TBRect;

struct TBAnimFrame {           // 12 bytes
    short x, y, w, h;          // +0x00 frame rect
    unsigned short* cmds;      // +0x08 command stream
};

struct TBAnimSeq {             // {first frame, sequence id}, terminated by id 0
    unsigned short first;
    unsigned short id;
};

#define TBANIM_ALL 0x1e61   // "all frames" pseudo index

class TBAnim : public TBResource {
public:
    TBAnim();                                                             // 0x004310d0
    virtual bool Remove();                                                // 0 0x00431620
    virtual void DrawBitmap(TBBitmap* bmp, int x, int y, int flags);      // 1 0x00431f60
    virtual void DrawBitmapScaled(TBBitmap* bmp, int x, int y, int w, int h, int flags); // 2 0x00431f90
    virtual void FillRect(int* rect);                                     // 3 0x00431fc0
    virtual void DrawLine(int* pts);                                      // 4 0x00431fe0
    virtual void PlaySound(int id, int prio, int flags, int pan, int vol, int freq); // 5 0x00432010
    virtual void StopSound(int id);                                       // 6 0x00432000

    bool Draw(unsigned int frame, int x, int y, unsigned int flags);      // 0x00431680
    unsigned int FindSequence(unsigned int id);                           // 0x00431760: first frame of a sequence
    int SequenceLength(unsigned int id);                                  // 0x004317b0
    bool GetFrameRect(unsigned int frame, TBRect* r);                     // 0x00431830
    void Load(unsigned int frame);                                        // 0x00431970
    void Unload(unsigned int frame);                                      // 0x00431a30
    void DrawFrame(TBAnimFrame* f, int x, int y, unsigned int flags);     // 0x00431af0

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
    int m_srcW;               // +0x40
    int m_dstW;               // +0x44
    int m_srcH;               // +0x48
    int m_dstH;               // +0x4c
};

// 0x00431100: load (or AddRef an already loaded) .tba; `into` lets a caller supply a subclass object.
TBAnim* __fastcall TBLoadAnim(const char* name, TBAnim* into);

#endif
