#ifndef PBANIM_H
#define PBANIM_H

#include "pinball/pbdraw_tb.h"

struct PBAnimSlot;
struct PBBall;

// event: 0 = finished, 1 = frame advanced, 2 = idle tick, 3 = ball hit (data = PBBall*)
typedef bool (__cdecl *PBAnimCallback)(int event, PBAnimSlot* slot, void* data);

struct PBAnimSlot           // 0x48 bytes, 128 of them (slot 0 unused)
{
    TBAnim* anim;           // 0x00
    int id;                 // 0x04  0 = free
    int seq;                // 0x08
    int nextTime;           // 0x0c
    int delay;              // 0x10  ms per frame
    int baseFrame;          // 0x14
    int frame;              // 0x18
    int numFrames;          // 0x1c
    int step;               // 0x20
    unsigned int flags;     // 0x24
    int loops;              // 0x28
    int margin;             // 0x2c
    PBAnimCallback cb;      // 0x30
    void* user;             // 0x34
    int x;                  // 0x38
    int y;                  // 0x3c
    int z;                  // 0x40
    unsigned int drawFlags; // 0x44
};

struct PBDeferredAnim       // 8 bytes, 32 of them
{
    TBAnim* anim;
    int count;
};

struct PBSparkle            // 0x20 bytes, 6 of them
{
    int nextTime;
    int endTime;
    int delay;
    int baseFrame;
    int frame;
    int numFrames;
    int x;
    int y;
};

void __fastcall PBAnim_Init();
void __fastcall PBAnim_Free();
PBAnimSlot* __fastcall PBAnim_GetSlot(int id);
void __fastcall PBAnim_UpdateAll();
void __fastcall PBAnim_Update(PBAnimSlot* s);
PBBall* __fastcall PBAnim_FindBall(int x, int y, int w, int h, int margin);
int __fastcall PBAnim_Start(TBAnim* anim, int seq, int fps, int loops, unsigned int flags,
                            unsigned int drawFlags, int z);
int __fastcall PBAnim_StartEx(TBAnim* anim, int seq, int fps, int loops, unsigned int flags,
                              unsigned int drawFlags, int z, PBAnimCallback cb, void* user,
                              int margin, int x, int y, int step);
void __fastcall PBAnim_Stop(int id);
void __fastcall PBAnim_ClearLoops(int id);
void __fastcall PBAnim_StopAll();
int __fastcall PBAnim_GetFrame(int id);
void __fastcall PBAnim_ClearDeferred();
void __fastcall PBAnim_FlushDeferred(bool force);
void __fastcall PBAnim_DeferRelease(TBAnim* anim, int count);
void __fastcall PBSparkle_UpdateAll();
int __fastcall PBSparkle_Start(int x, int y, int duration, int delay);
void __fastcall PBSparkle_Kill(int i);
void __fastcall PBSparkle_KillAll();
void __fastcall PBSparkle_Init();
void __fastcall PBSparkle_Free();
void __fastcall PBAnim_Shutdown();

#endif
