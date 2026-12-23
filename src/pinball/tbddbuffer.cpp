// tbddbuffer.cpp: TBDDBuffer, the DirectDraw display buffer (0x0041bc10-0x0041c4a0).
// DirectDraw (v1 interfaces) is loaded at run time from DDRAW.DLL by the first TBDDBuffer.  The
// first buffer to allocate becomes the full-screen primary surface (sets the display mode, one
// back buffer in a flip chain); later ones are offscreen plain surfaces.  Pixels are only valid
// between Lock and Unlock; when the TD32 debugger window exists the surface is unlocked again
// straight after Lock (the pointer is used unlocked).
#include "pinball/tbddbuffer.h"

void __cdecl TBError(const char* fmt, ...);   // 0x00402040 (debug printf, empty in release)
extern HWND g_tbHwnd;                         // 0x00489b28
extern HGDIOBJ g_tbPalette;                   // 0x00489b0c

typedef HRESULT (WINAPI* DDCreateFunc)(GUID* guid, LPDIRECTDRAW* dd, IUnknown* outer);

int g_ddBpp;                    // 0x0047b14c
LPDIRECTDRAWPALETTE g_ddPalette; // 0x0047b150
int g_ddDebugger;               // 0x0047b154
HMODULE g_ddLibrary;            // 0x0047b158
LPDIRECTDRAW g_dd;              // 0x0047b15c
int g_ddPrimaryExists;          // 0x0047b160
FARPROC g_ddCreate;             // 0x0047b164
int g_ddReleaseAll;             // 0x0047b168
DWORD g_ddCoopLevel = DDSCL_EXCLUSIVE | DDSCL_FULLSCREEN;  // 0x0046e61c

// First instance creates the DirectDraw object; pixels are not allocated by the base (alloc 0).
// FUNCTION: PINBALL 0x0041bc10
TBDDBuffer::TBDDBuffer(int w, int h, int depth, int alloc)
    : TBBuffer(w, h, depth, 0)
{
    if (!g_dd) {
        if (!g_ddLibrary)
            g_ddLibrary = LoadLibraryA("DDRAW.DLL");
        if (g_ddLibrary && (g_ddCreate = GetProcAddress(g_ddLibrary, "DirectDrawCreate")) != 0) {
            if (((DDCreateFunc)g_ddCreate)(0, &g_dd, 0))
                MessageBoxA(0, "DirectDrawCreate failed.\n", "DirectDraw initialization error", MB_ICONHAND);
            if (g_dd && g_dd->SetCooperativeLevel(g_tbHwnd, g_ddCoopLevel))
                MessageBoxA(0, "SetCooperativeLevel failed.\n", "DirectDraw initialization error", MB_ICONHAND);
        } else {
            MessageBoxA(0, "DirectDraw could not initialize.\n", "DirectDraw initialization error", MB_ICONHAND);
        }
        g_ddDebugger = FindWindowA(0, "TD32") != 0;
    }
    memset(&surface, 0, 16);    // surface, primary, lockCount, source
    valid = 3;
    if (alloc)
        AllocateImage();
}

// FUNCTION: PINBALL 0x0041bd60
// SYMBOL: ??_GTBDDBuffer@@UAEPAXI@Z

// Destroying the primary (or any buffer when g_ddReleaseAll is set) releases the palette and
// the DirectDraw object as well.
// FUNCTION: PINBALL 0x0041bd80
TBDDBuffer::~TBDDBuffer()
{
    if (g_dd) {
        if (surface)
            surface->Release();
        if (primary)
            g_ddPrimaryExists = 0;
        surface = 0;
        if (primary || g_ddReleaseAll) {
            if (g_ddPalette) {
                g_ddPalette->Release();
                g_ddPalette = 0;
            }
            if (g_dd)
                g_dd->Release();
            g_dd = 0;
        }
        pixels = 0;
    }
}

// FUNCTION: PINBALL 0x0041be30
void TBDDBuffer::ShutdownDirectDraw()
{
    if (g_ddLibrary) {
        FreeLibrary(g_ddLibrary);
        g_ddLibrary = 0;
    }
}

// FUNCTION: PINBALL 0x0041be50
void TBDDBuffer::AllocateImage()
{
    DDSURFACEDESC desc;
    if (!g_dd)
        TBError("TBDDBuffer::AllocateImage : DirectDraw has not been initialized!");
    if (surface)
        TBError("TBDDBuffer::AllocateImage : pSurface has already been allocated!");
    if (bpp == 1)
        palette = new TBPalette(0, 0);
    if (!g_ddPrimaryExists) {
        g_ddPrimaryExists = 1;
        primary = 1;
        g_dd->SetDisplayMode(width, height, bpp * 8);
        g_ddBpp = bpp;
        memset(&desc, 0, sizeof(desc));
        desc.dwSize = sizeof(desc);
        desc.dwFlags = DDSD_CAPS | DDSD_BACKBUFFERCOUNT;
        desc.ddsCaps.dwCaps = DDSCAPS_PRIMARYSURFACE | DDSCAPS_FLIP | DDSCAPS_COMPLEX;
        desc.dwBackBufferCount = 1;
        if (g_dd->CreateSurface(&desc, &surface, 0)) {
            TBError("TBDDBuffer::AllocateImage : CreateSurface failed!");
            return;
        }
    } else {
        memset(&desc, 0, sizeof(desc));
        desc.dwSize = sizeof(desc);
        desc.dwFlags = DDSD_CAPS | DDSD_HEIGHT | DDSD_WIDTH;
        desc.dwWidth = width;
        desc.dwHeight = height;
        desc.ddsCaps.dwCaps = DDSCAPS_OFFSCREENPLAIN;
        if (g_dd->CreateSurface(&desc, &surface, 0)) {
            TBError("TBDDBuffer::AllocateImage : CreateSurface failed- creating non-visible surface!");
            return;
        }
    }
    if (surface)
        surface->Restore();
}

// FUNCTION: PINBALL 0x0041c020
int TBDDBuffer::SetDisplayMode(int w, int h, int bpp)
{
    if (!g_dd) {
        TBError("TBDDBuffer::SetDisplayMode : DirectDraw has not been initialized!");
    } else if (g_dd->SetDisplayMode(w, h, bpp) == DD_OK) {
        return 1;
    }
    MessageBoxA(0, "SetDisplayMode failed.\n", "DirectDraw initialization error", MB_ICONHAND);
    return 0;
}

// Nested: only the outermost Lock locks the surface (retrying once after restoring a lost
// surface) and picks up its pixel pointer and pitch.
// FUNCTION: PINBALL 0x0041c070
void TBDDBuffer::Lock(int a)
{
    if (lockCount++ == 0 && surface) {
        DDSURFACEDESC desc;
        desc.dwSize = sizeof(desc);
        HRESULT hr = surface->Lock(0, &desc, DDLOCK_WAIT, 0);
        if (hr == DDERR_SURFACELOST) {
            surface->Restore();
            hr = surface->Lock(0, &desc, DDLOCK_WAIT, 0);
        }
        if (hr == DD_OK) {
            pixels = (char*)desc.lpSurface;
            pitch = desc.lPitch;
            if (g_ddDebugger)
                surface->Unlock(pixels);
        } else {
            TBError("TBDDBuffer::Prepare : pSurface->Lock failed!");
        }
    }
}

// FUNCTION: PINBALL 0x0041c110
void TBDDBuffer::Unlock(int a)
{
    if (--lockCount == 0 && pixels && surface && !g_ddDebugger) {
        if (surface->Unlock(pixels))
            TBError("TBDDBuffer::Prepare : pSurface->Unlock failed!");
    }
}

// FUNCTION: PINBALL 0x0041c150
void TBDDBuffer::RealizePalette(int a)
{
    TBDDRealizePalette(palette, a);
}

struct TBPaletteEntries { PALETTEENTRY e[256]; };

static inline void CopyBytes(void* d, const void* s, unsigned int n) { memcpy(d, s, n); }

// 8-bit display only.  Entries 0-9 and 246-255 are the Windows static colours; the rest are marked
// PC_NOCOLLAPSE and nudged by one step if they equal one of the high static colours, so GDI does
// not map them onto the system entries.
// FUNCTION: PINBALL 0x0041c160
void __fastcall TBDDRealizePalette(TBPalette* pal, int a)
{
    if (pal && g_dd && g_ddBpp == 1) {
        LOGPALETTE* lp = (LOGPALETTE*)TBMemAlloc(sizeof(LOGPALETTE) + 256 * sizeof(PALETTEENTRY), 0);
        if (lp) {
            HDC dc = GetDC(0);
            CopyBytes(lp->palPalEntry, pal->data + 0x400, 256 * sizeof(PALETTEENTRY));   // r,g,b,flags
            memset(&lp->palPalEntry[0], 0, 10 * sizeof(PALETTEENTRY));
            memset(&lp->palPalEntry[246], 0, 10 * sizeof(PALETTEENTRY));
            GetSystemPaletteEntries(dc, 0, 10, &lp->palPalEntry[0]);
            GetSystemPaletteEntries(dc, 246, 10, &lp->palPalEntry[246]);
            lp->palVersion = 0x300;
            lp->palNumEntries = 256;
            ReleaseDC(0, dc);
            for (int i = 10; i < 246; i++) {
                lp->palPalEntry[i].peFlags = PC_NOCOLLAPSE;
                for (int j = 0; j < 10; j++) {
                    if (lp->palPalEntry[i].peRed == lp->palPalEntry[246 + j].peRed
                        && lp->palPalEntry[i].peGreen == lp->palPalEntry[246 + j].peGreen
                        && lp->palPalEntry[i].peBlue == lp->palPalEntry[246 + j].peBlue) {
                        if (lp->palPalEntry[i].peRed)
                            lp->palPalEntry[i].peRed--;
                        else if (lp->palPalEntry[i].peGreen)
                            lp->palPalEntry[i].peGreen--;
                        else if (lp->palPalEntry[i].peBlue)
                            lp->palPalEntry[i].peBlue--;
                    }
                }
            }
            if (g_tbPalette)
                DeleteObject(g_tbPalette);
            g_tbPalette = CreatePalette(lp);
            HDC wdc = GetDC(g_tbHwnd);
            SelectPalette(wdc, (HPALETTE)g_tbPalette, FALSE);
            RealizePalette(wdc);
            ReleaseDC(g_tbHwnd, wdc);
            TBMemFree(lp);
        }
    }
}

// Copy rect r (clipped to this buffer) of this buffer into `source`, scaled when flag 0x40 is
// set (Copy goes this -> argument, so `source` is really the destination).
// FUNCTION: PINBALL 0x0041c2e0
void TBDDBuffer::Invalidate(TBRect* r)
{
    TBRect dst = *r;
    TBRect src;
    TBBuffer* s = source;
    if (s) {
        if (dst.x < 0) {
            dst.w += dst.x;
            dst.x = 0;
        }
        if (dst.x + dst.w > width)
            dst.w = width - dst.x;
        if (dst.y < 0) {
            dst.h += dst.y;
            dst.y = 0;
        }
        if (dst.y + dst.h > height)
            dst.h = height - dst.y;
        if (dst.w > 0 && dst.h > 0) {
            if (!(flags & 0x40)) {
                src.x = dst.x;
                src.y = dst.y;
                src.w = dst.w;
                src.h = dst.h;
            } else {
                src.x = s->width * dst.x / width;
                src.y = s->height * dst.y / height;
                src.w = s->width * dst.w / width;
                src.h = s->height * dst.h / height;
            }
            src.x -= originX;
            src.y -= originY;
            Lock(1);
            Copy(&dst, s, &src);
            Unlock(1);
        }
    }
}

// GDI DC for the surface; 0 on failure.  Release with ReleaseDC.
// FUNCTION: PINBALL 0x0041c440
int TBDDBuffer::GetDC()
{
    HDC dc;
    if (surface && surface->GetDC(&dc) == DD_OK) {
        if (g_ddDebugger)
            surface->Unlock(pixels);
        return (int)dc;
    }
    return 0;
}

// FUNCTION: PINBALL 0x0041c480
void TBDDBuffer::ReleaseDC(int dc)
{
    if (surface && dc)
        surface->ReleaseDC((HDC)dc);
}
