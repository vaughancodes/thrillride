#include <windows.h>

// WinG loader: on Win32s (Windows 3.1) the WinG entry points come from WING32.DLL, elsewhere they are
// emulated with plain GDI calls. One static instance at s_winG.

typedef HDC (WINAPI* WinGCreateDCProc)();
typedef HBITMAP (WINAPI* WinGCreateBitmapProc)(HDC, BITMAPINFO*, void**);
typedef UINT (WINAPI* WinGColorTableProc)(HDC, UINT, UINT, RGBQUAD*);
typedef BOOL (WINAPI* WinGBitBltProc)(HDC, int, int, int, int, HDC, int, int);
typedef BOOL (WINAPI* WinGStretchBltProc)(HDC, int, int, int, int, HDC, int, int, int, int);

WinGCreateDCProc g_WinGCreateDC;
WinGCreateBitmapProc g_WinGCreateBitmap;
WinGColorTableProc g_WinGSetDIBColorTable;
WinGColorTableProc g_WinGGetDIBColorTable;
WinGBitBltProc g_WinGBitBlt;
WinGStretchBltProc g_WinGStretchBlt;
HMODULE g_hWinG;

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

HDC WINAPI TBWinGCreateDC()
{
    return CreateCompatibleDC(0);
}

HBITMAP WINAPI TBWinGCreateBitmap(HDC hdc, BITMAPINFO* bi, void** bits)
{
    return CreateDIBSection(hdc, bi, DIB_RGB_COLORS, bits, 0, 0);
}

UINT WINAPI TBWinGSetDIBColorTable(HDC hdc, UINT start, UINT n, RGBQUAD* rgb)
{
    return SetDIBColorTable(hdc, start, n, rgb);
}

UINT WINAPI TBWinGGetDIBColorTable(HDC hdc, UINT start, UINT n, RGBQUAD* rgb)
{
    return GetDIBColorTable(hdc, start, n, rgb);
}

BOOL WINAPI TBWinGBitBlt(HDC dst, int x, int y, int w, int h, HDC src, int sx, int sy)
{
    return BitBlt(dst, x, y, w, h, src, sx, sy, SRCCOPY);
}

BOOL WINAPI TBWinGStretchBlt(HDC dst, int x, int y, int w, int h, HDC src, int sx, int sy, int sw, int sh)
{
    return StretchBlt(dst, x, y, w, h, src, sx, sy, sw, sh, SRCCOPY);
}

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

static TBWinG s_winG;
