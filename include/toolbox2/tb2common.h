// Shared declarations used by the second half of the Toolbox library.
// Functions that live in the first half (owned by package toolbox1) are only declared here.
#ifndef TB2COMMON_H
#define TB2COMMON_H

#include <windows.h>

// The Toolbox was built without /GX (config/flags.json compiles src/toolbox2/ without it).

// --- memory helpers (first half, __fastcall) ---
void* __fastcall TBMemAlloc(unsigned int size, unsigned int flags);   // flags&1: zeroed
void __fastcall TBMemFree(void* p);

extern int g_tbError;

// --- string helpers (first half, __fastcall) ---
char* __fastcall TBStrCpy(char* dst, const char* src);
unsigned int __fastcall TBStrLen(const char* s);
char* __fastcall TBStrChr(const char* s, char c);
char* __fastcall TBStrRChr(const char* s, char c);
char* __fastcall TBStrCat(char* dst, const char* src);
int __fastcall TBStrCmp(const char* a, const char* b);
int __fastcall TBStrNCmp(const char* a, const char* b, int n);

extern HWND g_tbHwnd;
extern HGDIOBJ g_tbPalette;

HWND __fastcall TBCreateWindow(const char* title, WNDPROC proc, DWORD style, int x, int y, int w, int h);
int __fastcall TBPumpMessages(int a, int b);
void TBIdle();
void __fastcall TBSetCursor(int a, int b);
extern int g_tbMouseLeft;
extern int g_tbMouseRight;
extern int g_tbKeyChar;
extern int g_tbKeyCode;
extern int g_tbKeyMods;

LRESULT CALLBACK TBDefWindowProc(HWND, UINT, WPARAM, LPARAM);



struct TBColor {
    unsigned char r, g, b, a;
};

struct TBPalette {
    char pad000[0x400];
    TBColor m_rgb[256];   // +0x400
};

// Dirty-rectangle list (first half; AddRect).
class TBDirtyList {
public:
    void AddRect(int x, int y, int w, int h, int* clip);
};

// The display/surface manager (global at g_tbCurBuffer).
struct TBBitmap;

class TBDisplay {
public:
    void GetClip(RECT* r);
    void SetClip(RECT* r);
    virtual ~TBDisplay();
    virtual void Invalidate();
    virtual void Lock();
    virtual void Unlock();
    virtual void RealizePalette();
    virtual void SetPalette();
    virtual void Blit(TBBitmap* bmp, int x, int y, int flags);   // +0x18
    virtual void FillRect();
    virtual HDC GetDC();                // +0x20
    virtual void ReleaseDC(HDC hdc);    // +0x24
    virtual HWND GetHwnd();             // +0x28
    char pad04[0x04];
    TBDisplay* m_next;      // +0x08 circular list
    char pad0c[0x04];
    TBPalette* m_palette;   // +0x10
    char pad14[0x04];
    TBDirtyList* m_dirty;   // +0x18
    char pad1c[0x28];
    int m_color;            // +0x44
    unsigned int m_flags;   // +0x48
};

extern TBDisplay* g_tbCurBuffer;
#endif
