// TBDDBuffer: DirectDraw-backed TBBuffer (Pinball.exe 0x0041bc10-0x0041c4a0, built with /GX).
// RTTI .?AVTBDDBuffer@@, vtable 0x00466acc, base TBBuffer, size 0x70. Owned by package pbdrawA.
// Names come from the assert/debug strings ("TBDDBuffer::AllocateImage", "::SetDisplayMode",
// "::Prepare") where available; others are provisional.
// The next TU (AnimationBoard / scoreboard code) starts at 0x0041c4a0.
#ifndef TBDDBUFFER_H
#define TBDDBUFFER_H

#include <windows.h>
#include <ddraw.h>        // VC98/Include/DDRAW.H: IDirectDraw (v1) / IDirectDrawSurface (v1)
#include "pinball/pbdraw_tb.h"   // TBRect, TBBuffer + helper types, TBMemAlloc/TBAssert

class TBDDBuffer : public TBBuffer
{
public:
    TBDDBuffer(int w, int h, int depth, int alloc);           // 0x0041bc10
    virtual ~TBDDBuffer();                                     // vtbl 0x00 (dtor 0x0041bd80, sdd 0x0041bd60)
    virtual void Invalidate(TBRect* r);                        // 0x04  0x0041c2e0 (copy from source)
    virtual void Lock(int a);                                  // 0x08  0x0041c070 ("Prepare")
    virtual void Unlock(int a);                                // 0x0c  0x0041c110
    virtual void RealizePalette(int a);                                   // 0x10  0x0041c150 (realize palette)
    virtual int GetDC();                                            // 0x20  0x0041c440 (surface GetDC)
    virtual void ReleaseDC(int dc);                                  // 0x24  0x0041c480 (surface ReleaseDC)

    static void ShutdownDirectDraw();                          // 0x0041be30 (FreeLibrary ddraw)
    void AllocateImage();                                      // 0x0041be50
    int SetDisplayMode(int w, int h, int bpp);                 // 0x0041c020

    // fields from 0x60 on
    LPDIRECTDRAWSURFACE surface;   // 0x60  primary (flip chain) or offscreen plain surface
    int primary;                   // 0x64  this buffer owns the primary surface
    int lockCount;                 // 0x68  nested Lock() count
    TBBuffer* source;              // 0x6c  Invalidate() copies from it
};

// 0x0041c160: build a GDI palette (static colours from the system palette) and realize it.
void __fastcall TBDDRealizePalette(TBPalette* pal, int a);

// Globals (this TU, .bss 0x0047b14c-0x0047b168 / .data 0x0046e61c)
extern int g_ddBpp;                    // 0x0047b14c  bytes per pixel of the display mode
extern LPDIRECTDRAWPALETTE g_ddPalette; // 0x0047b150  released on shutdown, never created here
extern int g_ddDebugger;               // 0x0047b154  FindWindow("TD32") != 0: unlock immediately
extern HMODULE g_ddLibrary;            // 0x0047b158  LoadLibrary("DDRAW.DLL")
extern LPDIRECTDRAW g_dd;              // 0x0047b15c
extern int g_ddPrimaryExists;          // 0x0047b160
extern FARPROC g_ddCreate;             // 0x0047b164  DirectDrawCreate
extern int g_ddReleaseAll;             // 0x0047b168  set by pbinit: release DirectDraw with any buffer
extern DWORD g_ddCoopLevel;            // 0x0046e61c  = DDSCL_EXCLUSIVE | DDSCL_FULLSCREEN

#endif
