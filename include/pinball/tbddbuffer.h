// TBDDBuffer: DirectDraw-backed TBBuffer (Pinball.exe, built with /GX).
// RTTI .?AVTBDDBuffer@@, base TBBuffer, size 0x70. Owned by package pbdrawA.
// Names come from the assert/debug strings ("TBDDBuffer::AllocateImage", "::SetDisplayMode",
// "::Prepare") where available; others are provisional.
// The next TU (AnimationBoard / scoreboard code) starts.
#ifndef TBDDBUFFER_H
#define TBDDBUFFER_H

#include <windows.h>
#include <ddraw.h>        // VC98/Include/DDRAW.H: IDirectDraw (v1) / IDirectDrawSurface (v1)
#include "pinball/pbdraw_tb.h"   // TBRect, TBBuffer + helper types, TBMemAlloc/TBAssert

class TBDDBuffer : public TBBuffer
{
public:
    TBDDBuffer(int w, int h, int depth, int alloc);
    virtual ~TBDDBuffer();                                     // vtbl 0x00
    virtual void Invalidate(TBRect* r);                        // 0x04 (copy from source)
    virtual void Lock(int a);                                  // 0x08 ("Prepare")
    virtual void Unlock(int a);                                // 0x0c
    virtual void RealizePalette(int a);                                   // 0x10 (realize palette)
    virtual int GetDC();                                            // 0x20 (surface GetDC)
    virtual void ReleaseDC(int dc);                                  // 0x24 (surface ReleaseDC)

    static void ShutdownDirectDraw();                          // FreeLibrary ddraw
    void AllocateImage();
    int SetDisplayMode(int w, int h, int bpp);

    // fields from 0x60 on
    LPDIRECTDRAWSURFACE surface;   // 0x60  primary (flip chain) or offscreen plain surface
    int primary;                   // 0x64  this buffer owns the primary surface
    int lockCount;                 // 0x68  nested Lock() count
    TBBuffer* source;              // 0x6c  Invalidate() copies from it
};

// TBDDRealizePalette: build a GDI palette (static colours from the system palette) and realize it.
void __fastcall TBDDRealizePalette(TBPalette* pal, int a);

// Globals (this TU, .bss / .data g_ddCoopLevel)
extern int g_ddBpp;                    // bytes per pixel of the display mode
extern LPDIRECTDRAWPALETTE g_ddPalette; // released on shutdown, never created here
extern int g_ddDebugger;               // FindWindow("TD32") != 0: unlock immediately
extern HMODULE g_ddLibrary;            // LoadLibrary("DDRAW.DLL")
extern LPDIRECTDRAW g_dd;
extern int g_ddPrimaryExists;
extern FARPROC g_ddCreate;             // DirectDrawCreate
extern int g_ddReleaseAll;             // set by pbinit: release DirectDraw with any buffer
extern DWORD g_ddCoopLevel;            // = DDSCL_EXCLUSIVE | DDSCL_FULLSCREEN

#endif
