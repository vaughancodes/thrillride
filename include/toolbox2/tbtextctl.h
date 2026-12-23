// Text controls (base TBTextControl lives in toolbox1, vtable 0x00467948).
#ifndef TBTEXTCTL_H
#define TBTEXTCTL_H

#include <windows.h>

// size 0x14 (mirrors include/toolbox/tbbitmap.h)
struct TBBitmap {
    short width;          // +0x00
    short height;         // +0x02
    short depth;          // +0x04 bytes per pixel
    short pitch;          // +0x06
    unsigned char* bits;  // +0x08
    int pal;              // +0x0c palette / 16-bit remap
    int flags;            // +0x10 image flags (&3: packed / RLE)
};

class TBBitmapTable {
public:
    virtual void Release();                    // 0 (resource release)
    const char* GetPath();                     // 0x0043ef10 (TBResource::GetPath)
    static TBBitmapTable* __fastcall Load(const char* name, void* pal);  // 0x00433630
    TBBitmap* GetBitmap(unsigned int index);   // 0x00433790
    char pad04[0x18];
    int m_count;          // +0x1c
};

class TBTextControl {
public:
    TBTextControl(const char* text, unsigned int flags);   // 0x0043e620
    virtual int MeasureWord(const char* s, int* w, int* h, int raw); // 0 (no virtual dtor in this class)
    virtual int GetTextWidth(const char* s, unsigned int len, int unused);
    virtual int GetTextHeight(const char* s, unsigned int len);
    virtual void Draw();                        // 3 draws m_text in its rect
    virtual void DrawString(const char* s, int x, int y, unsigned int len);
    int m_x;                // +0x04
    int m_y;                // +0x08
    int m_w;                // +0x0c
    int m_h;                // +0x10
    const char* m_text;     // +0x14
    unsigned int m_flags;   // +0x18 (0x40: '&' marks an underlined mnemonic)
    int m_skipLines;        // +0x1c layout lines skipped (scrolled off the top)
};

// vtable 0x00466ab4
class TBWinTextControl : public TBTextControl {
public:
    virtual int GetTextWidth(const char* s, unsigned int len, int unused);
    virtual int GetTextHeight(const char* s, unsigned int len);
    virtual void DrawString(const char* s, int x, int y, unsigned int len);
    HFONT m_hFont;  // +0x20
};

// vtable 0x004678b4
class TBBitmapTextControl : public TBTextControl {
public:
    TBBitmapTextControl(const char* text, unsigned int flags)
        : TBTextControl(text, flags) { m_table = 0; }
    virtual int GetTextWidth(const char* s, unsigned int len, int unused);
    virtual int GetTextHeight(const char* s, unsigned int len);
    virtual void DrawString(const char* s, int x, int y, unsigned int len);
    TBBitmapTable* m_table;  // +0x20
};

#endif
