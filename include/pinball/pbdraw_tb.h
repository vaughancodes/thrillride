// Toolbox (TB*) declarations used by pbanim/pbdraw. Names are provisional (no symbols in the
// binary); addresses are given so other packages can unify them later.
#ifndef PBDRAW_TB_H
#define PBDRAW_TB_H

#include <string.h>

// The game is compiled as if with /Gr: free functions are __fastcall. Function pointers that are
// called with caller cleanup are explicitly __cdecl.

// 0x004330c0
void* __fastcall TBAlloc(int size, int zero);
// 0x004330e0
void __fastcall TBFree(void* p);
// 0x0042e390  (cond, fatal, file, line, message)
void __fastcall TBAssert(bool cond, bool fatal, const char* file, int line, const char* msg);
// 0x00433970  returns previous value
int __fastcall TBSetLoadFlag(int flag);

#define PB_ASSERT(c, msg) TBAssert((c) != 0, 1, __FILE__, __LINE__, msg)

#include "pinball/tbrect.h"

// Animation / sprite set (Toolbox, 0x431xxx).
class TBAnim
{
public:
    virtual void Release();                       // vtbl[0]
    int FindSequence(int seq);                    // 0x00431760: first frame of sequence
    int NumFrames(int seq);                       // 0x004317b0
    bool GetFrameRect(int frame, TBRect* r);      // 0x00431830
    void DrawFrame(int frame, int x, int y, int a); // 0x00431680
    void PlaySound(int frame);                    // 0x00431a30 (provisional)
};

// 0x00431100
TBAnim* __fastcall TBLoadAnim(const char* name, void* unused);

#endif

#ifndef PBDRAW_TB_H_2
#define PBDRAW_TB_H_2

// Toolbox drawing buffer: see tbbuffer.h (implementation 0x418a30-0x41bc10).
#include "pinball/tbbuffer.h"
#include "pinball/tbbuffer_types.h"

// Image list (0x4336xx)
struct TBImage
{
    short w, h;
    short xstep, ystep;
    char* bits;
    void* remap;            // 0x0c
    int flags;              // 0x10
};

class TBImageList
{
public:
    virtual void Release();
    void* GetImage(int i);        // 0x00433790
    void Free(int a);             // 0x004338b0
    int next, refCount, locked, name, dir;   // 0x04-0x14 TBResource (toolbox/tbresource.h)
    int file;                     // 0x18 TBBFile*
    int count;                    // 0x1c
};

#endif
