#include <windows.h>

// WinG loader: on Win32s (Windows 3.1) the WinG entry points come from WING32.DLL, elsewhere they are
// emulated with plain GDI calls. One static instance at 0x00490e14.

typedef HDC (WINAPI* WinGCreateDCProc)();
typedef HBITMAP (WINAPI* WinGCreateBitmapProc)(HDC, BITMAPINFO*, void**);
typedef UINT (WINAPI* WinGColorTableProc)(HDC, UINT, UINT, RGBQUAD*);
typedef BOOL (WINAPI* WinGBitBltProc)(HDC, int, int, int, int, HDC, int, int);
typedef BOOL (WINAPI* WinGStretchBltProc)(HDC, int, int, int, int, HDC, int, int, int, int);

WinGCreateDCProc g_WinGCreateDC;            // 0x00490e18
WinGCreateBitmapProc g_WinGCreateBitmap;    // 0x00490e1c
WinGColorTableProc g_WinGSetDIBColorTable;  // 0x00490e20
WinGColorTableProc g_WinGGetDIBColorTable;  // 0x00490e24
WinGBitBltProc g_WinGBitBlt;                // 0x00490e28
WinGStretchBltProc g_WinGStretchBlt;        // 0x00490e2c
HMODULE g_hWinG;                            // 0x00490e30

class TBWinG {
public:
    TBWinG();
    ~TBWinG();
};

HDC WINAPI TBWinGCreateDC();
HBITMAP WINAPI TBWinGCreateBitmap(HDC hdc, BITMAPINFO* bi, void** bits);
UINT WINAPI TBWinGSetDIBColorTable(HDC hdc, UINT start, UINT n, RGBQUAD* rgb);
UINT WINAPI TBWinGGetDIBColorTable(HDC hdc, UINT start, UINT n, RGBQUAD* rgb);
BOOL WINAPI TBWinGBitBlt(HDC dst, int x, int y, int w, int h, HDC src, int sx, int sy);
BOOL WINAPI TBWinGStretchBlt(HDC dst, int x, int y, int w, int h, HDC src, int sx, int sy, int sw, int sh);

// FUNCTION: PINBALL 0x00455de0
TBWinG::TBWinG()
{
    if (!g_WinGCreateDC) {
        DWORD v = GetVersion();
        if ((int)(v & 0xff) < 4 && (v & 0x80000000)) {   // major < 4 and high bit: Win32s
            g_hWinG = LoadLibraryA("WING32.DLL");
            if (!g_hWinG
                || !(g_WinGBitBlt = (WinGBitBltProc)GetProcAddress(g_hWinG, "WinGBitBlt"))
                || !(g_WinGCreateBitmap = (WinGCreateBitmapProc)GetProcAddress(g_hWinG, "WinGCreateBitmap"))
                || !(g_WinGCreateDC = (WinGCreateDCProc)GetProcAddress(g_hWinG, "WinGCreateDC"))
                || !(g_WinGSetDIBColorTable = (WinGColorTableProc)GetProcAddress(g_hWinG, "WinGSetDIBColorTable"))
                || !(g_WinGGetDIBColorTable = (WinGColorTableProc)GetProcAddress(g_hWinG, "WinGGetDIBColorTable"))
                || !(g_WinGStretchBlt = (WinGStretchBltProc)GetProcAddress(g_hWinG, "WinGStretchBlt")))
                MessageBoxA(0, "WinG is required.", "Initialization error", MB_ICONHAND);
        } else {   // Win95/NT: DIB sections do the same job
            g_WinGBitBlt = TBWinGBitBlt;
            g_WinGCreateBitmap = TBWinGCreateBitmap;
            g_WinGCreateDC = TBWinGCreateDC;
            g_WinGSetDIBColorTable = TBWinGSetDIBColorTable;
            g_WinGGetDIBColorTable = TBWinGGetDIBColorTable;
            g_WinGStretchBlt = TBWinGStretchBlt;
        }
    }
}

// FUNCTION: PINBALL 0x00455f10
HDC WINAPI TBWinGCreateDC()
{
    return CreateCompatibleDC(0);
}

// FUNCTION: PINBALL 0x00455f20
HBITMAP WINAPI TBWinGCreateBitmap(HDC hdc, BITMAPINFO* bi, void** bits)
{
    return CreateDIBSection(hdc, bi, DIB_RGB_COLORS, bits, 0, 0);
}

// FUNCTION: PINBALL 0x00455f40
UINT WINAPI TBWinGSetDIBColorTable(HDC hdc, UINT start, UINT n, RGBQUAD* rgb)
{
    return SetDIBColorTable(hdc, start, n, rgb);
}

// FUNCTION: PINBALL 0x00455f60
UINT WINAPI TBWinGGetDIBColorTable(HDC hdc, UINT start, UINT n, RGBQUAD* rgb)
{
    return GetDIBColorTable(hdc, start, n, rgb);
}

// FUNCTION: PINBALL 0x00455f80
BOOL WINAPI TBWinGBitBlt(HDC dst, int x, int y, int w, int h, HDC src, int sx, int sy)
{
    return BitBlt(dst, x, y, w, h, src, sx, sy, SRCCOPY);
}

// FUNCTION: PINBALL 0x00455fc0
BOOL WINAPI TBWinGStretchBlt(HDC dst, int x, int y, int w, int h, HDC src, int sx, int sy, int sw, int sh)
{
    return StretchBlt(dst, x, y, w, h, src, sx, sy, sw, sh, SRCCOPY);
}

// FUNCTION: PINBALL 0x00456000
TBWinG::~TBWinG()
{
    g_WinGBitBlt = 0;
    g_WinGCreateBitmap = 0;
    g_WinGCreateDC = 0;
    g_WinGSetDIBColorTable = 0;
    g_WinGGetDIBColorTable = 0;
    g_WinGStretchBlt = 0;
    if (g_hWinG) {
        FreeLibrary(g_hWinG);
        g_hWinG = 0;
    }
}

static TBWinG s_winG;   // 0x00490e14

// DECOMP: Compiler-generated dynamic initializer / atexit thunks for s_winG (they sit before the ctor).
// FUNCTION: PINBALL 0x00455da0
// SYMBOL: _$E4

// FUNCTION: PINBALL 0x00455db0
// SYMBOL: _$E1

// FUNCTION: PINBALL 0x00455dc0
// SYMBOL: _$E3

// FUNCTION: PINBALL 0x00455dd0
// SYMBOL: _$E2
