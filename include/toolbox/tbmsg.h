// Toolbox string tables, input state (mouse/keyboard), cursor and hotspot lists
// (0x4373c0-0x4383c0). Names are provisional.
#ifndef TOOLBOX_TBMSG_H
#define TOOLBOX_TBMSG_H

#include <windows.h>

// View of TBText (owned by F1/tbtext; vtable 0x467784, size 0x34): string table resource.
class TBStringTable {
public:
    virtual bool Remove();      // 0  0x437370
    int m_res[5];               // +0x04 TBResource fields
    TBStringTable* m_next;      // +0x18 list head 0x48a5c4
    char* m_text;               // +0x1c
    char** m_strings;           // +0x20
    unsigned int m_first;       // +0x24 first string id
    int m_count;                // +0x28
    int m_pad2c;                // +0x2c (unused)
    HINSTANCE m_module;         // +0x30 resource DLL (ids m_first..m_first+9999)
};

// View of TBBuffer (pinball/tbbuffer.h): slot 10 returns the window it draws to.
class TBBufferView {
public:
    virtual ~TBBufferView(); virtual void Invalidate(); virtual void Lock(); virtual void Unlock();
    virtual void RealizePalette(); virtual void SetPalette(); virtual void DrawBitmap(); virtual void FillRect();
    virtual void GetDC(); virtual void ReleaseDC();
    virtual HWND GetWindow();   // 10 (+0x28)
    int m_valid;                // +0x04 (3: always hit-testable)
    TBBufferView* m_next;       // +0x08 circular list
    int m_pad0c[9];             // +0x0c
    int m_width;                // +0x30
    int m_height;               // +0x34
    int m_bpp;                  // +0x38
    int m_originX;              // +0x3c
    int m_originY;              // +0x40
};

struct TBPoint {
    int x, y;
    TBPoint() { x = 0; y = 0; }
    TBPoint(int ax, int ay) { x = ax; y = ay; }
    ~TBPoint() {}
};

class TBStrings {
public:
    static int __fastcall Remove(unsigned int id);                 // 0x4373c0
    static TBStringTable* __fastcall Find(unsigned int id);        // 0x4373e0
    static int __fastcall GetCount(unsigned int id);               // 0x437420
    static char* __fastcall Get(unsigned int id);                  // 0x437440
};

class TBInput {
public:
    static void Update();                                          // 0x4375d0
    static void Reset();                                           // 0x4376c0
    static void __fastcall GetMouse(TBBufferView* buf, int* x, int* y); // 0x4376e0
    static void __fastcall Forget(TBBufferView* buf);              // 0x4377d0
    static TBBufferView* __fastcall GetLiveMouse(int* x, int* y);  // 0x4378e0
    static bool __fastcall SetMouse(int x, int y);                 // 0x437900
    static int __fastcall SetCursor(unsigned int id, unsigned int prio); // 0x437980
    static int __fastcall SetUserCursor(HCURSOR cur, unsigned int prio); // 0x437ab0
    static void __fastcall OnMessage(HWND wnd, UINT msg, WPARAM wp, LPARAM lp); // 0x437af0

    static TBPoint s_liveMouse;     // 0x48a9f0
    static TBPoint s_mouse;         // 0x48a9d0
    static TBPoint s_clickMouse;    // 0x48aa38
};

// Hotspot manager (0x438080-0x438380); TBHotspot and the first four are declared in tbbutton.h.
class TBHotspot;
unsigned int __fastcall TBHotspotSetFlags(unsigned int flags, unsigned int id, unsigned int group);   // 0x4382e0
unsigned int __fastcall TBHotspotClearFlags(unsigned int flags, unsigned int id, unsigned int group); // 0x438330
int __fastcall TBHotspotSetDirty(int dirty, unsigned int id, unsigned int group);                    // 0x438380

#endif
