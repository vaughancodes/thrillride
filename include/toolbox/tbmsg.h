// Toolbox string tables, input state (mouse/keyboard), cursor and hotspot lists
// Names are provisional.
#ifndef TOOLBOX_TBMSG_H
#define TOOLBOX_TBMSG_H

#include <windows.h>

// View of TBText (owned by F1/tbtext;, size 0x34): string table resource.
class TBStringTable {
public:
    virtual bool Remove();      // 0
    int m_res[5];               // +0x04 TBResource fields
    TBStringTable* m_next;      // +0x18 list head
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
    static int __fastcall Remove(unsigned int id);
    static TBStringTable* __fastcall Find(unsigned int id);
    static int __fastcall GetCount(unsigned int id);
    static char* __fastcall Get(unsigned int id);
};

class TBInput {
public:
    static void Update();
    static void Reset();
    static void __fastcall GetMouse(TBBufferView* buf, int* x, int* y);
    static void __fastcall Forget(TBBufferView* buf);
    static TBBufferView* __fastcall GetLiveMouse(int* x, int* y);
    static bool __fastcall SetMouse(int x, int y);
    static int __fastcall SetCursor(unsigned int id, unsigned int prio);
    static int __fastcall SetUserCursor(HCURSOR cur, unsigned int prio);
    static void __fastcall OnMessage(HWND wnd, UINT msg, WPARAM wp, LPARAM lp);

    static TBPoint s_liveMouse;
    static TBPoint s_mouse;
    static TBPoint s_clickMouse;
};

// Hotspot manager; TBHotspot and the first four are declared in tbbutton.h.
class TBHotspot;
unsigned int __fastcall TBHotspotSetFlags(unsigned int flags, unsigned int id, unsigned int group);
unsigned int __fastcall TBHotspotClearFlags(unsigned int flags, unsigned int id, unsigned int group);
int __fastcall TBHotspotSetDirty(int dirty, unsigned int id, unsigned int group);

#endif
