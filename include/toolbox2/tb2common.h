// Shared declarations used by the second half of the Toolbox library (0x445000-0x4592a0).
// Functions that live in the first half (owned by package toolbox1) are only declared here.
#ifndef TB2COMMON_H
#define TB2COMMON_H

#include <windows.h>

// The Toolbox was built without /GX (config/flags.json compiles src/toolbox2/ without it).

// --- memory helpers (first half, __fastcall) ---
void* __fastcall TBMemAlloc(unsigned int size, unsigned int flags);   // 0x004330c0 flags&1: zeroed
void __fastcall TBMemFree(void* p);                       // 0x004330e0

extern int g_tbError;                                     // 0x0048da98

// --- string helpers (first half, __fastcall) ---
char* __fastcall TBStrCpy(char* dst, const char* src);    // 0x00433110
unsigned int __fastcall TBStrLen(const char* s);                   // 0x004330f0
char* __fastcall TBStrChr(const char* s, char c);         // 0x00433310
char* __fastcall TBStrRChr(const char* s, char c);        // 0x00433340
char* __fastcall TBStrCat(char* dst, const char* src);          // 0x00433170
int __fastcall TBStrCmp(const char* a, const char* b);           // 0x00433210
int __fastcall TBStrNCmp(const char* a, const char* b, int n);   // 0x00433260

extern HWND g_tbHwnd;                                     // 0x00489b28
extern HGDIOBJ g_tbPalette;                               // 0x00489b0c

HWND __fastcall TBCreateWindow(const char* title, WNDPROC proc, DWORD style, int x, int y, int w, int h);  // 0x00433d90
int __fastcall TBPumpMessages(int a, int b);              // 0x00435ae0
void TBIdle();                                            // 0x004375d0
void __fastcall TBSetCursor(int a, int b);                // 0x00437980
extern int g_tbMouseLeft;                                 // 0x0048aa00
extern int g_tbMouseRight;                                  // 0x0048aa04
extern int g_tbKeyChar;                                  // 0x0048aa24
extern int g_tbKeyCode;                                    // 0x0048aa14
extern int g_tbKeyMods;                                    // 0x0048aa2c

LRESULT CALLBACK TBDefWindowProc(HWND, UINT, WPARAM, LPARAM);   // 0x00434af0



struct TBColor {
    unsigned char r, g, b, a;
};

struct TBPalette {
    char pad000[0x400];
    TBColor m_rgb[256];   // +0x400
};

// Dirty-rectangle list (first half; AddRect = 0x00441f70).
class TBDirtyList {
public:
    void AddRect(int x, int y, int w, int h, int* clip);
};

// The display/surface manager (global at 0x0047b120).
struct TBBitmap;

class TBDisplay {
public:
    void GetClip(RECT* r);              // 0x0041a950
    void SetClip(RECT* r);              // 0x0041a980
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

extern TBDisplay* g_tbCurBuffer;                            // 0x0047b120
#endif
