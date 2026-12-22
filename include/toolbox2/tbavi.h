#ifndef TBAVI_H
#define TBAVI_H

#include <windows.h>

// MCI "AVIVideo" player window (vtable 0x004676e0).
class TBAvi {
public:
    ~TBAvi();
    virtual void v0();
    virtual bool Play(HWND parent, const char* file, int x, int y, int w, int h, unsigned int flags);
    virtual void Stop();
    virtual bool IsPlaying();

    static TBAvi* __fastcall FindByHwnd(HWND hwnd);
    static void __fastcall RealizeVideoPalette(HWND hwnd);
    static LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp);
    static void StopAll();

    HPALETTE m_hPal;     // +0x04 the video's palette (MCI "status palette handle")
    HWND m_hWnd;         // +0x08 video window; 0 when not playing
    char m_alias[0x20];  // +0x0c MCI alias "TBAvi<n>"
    TBAvi* m_next;       // +0x2c list of all players (s_aviList)
    int m_closed;        // +0x30 set by WM_DESTROY
};

#endif
