// Interface list boxes: TBIListBox and TBIStringListBox.
// Both derive from TBIButton (toolbox1, size 0x84) and TBIScrollBarBuddy
// (at +0x84, size 0x1c).
#ifndef TBLISTBOX_H
#define TBLISTBOX_H

#include <windows.h>
#include "toolbox/tbfile.h"
#include "toolbox2/tbarray2.h"

class TBTextControl;
class TBIScrollBar;

// Drawing surface used by the interface (game TBBuffer; only what the list boxes call).
class TBIBuffer {
public:
    void GetClip(RECT* r);
    void SetClip(RECT* r);
    unsigned int SetColor(unsigned int c);
    unsigned int SetFlags(unsigned int f);
    unsigned int ClearFlags(unsigned int f);
    void DrawLine(RECT* r);             // x0, y0, x1, y1
    static TBIBuffer* __fastcall SetCurrent(TBIBuffer* b);   // returns the old one
    virtual ~TBIBuffer();
    virtual void Invalidate();
    virtual void Lock();
    virtual void Unlock();
    virtual void RealizePalette();
    virtual void SetPalette();
    virtual void DrawBitmap();
    virtual void FillRect(void* r);              // +0x1c
    virtual void GetDC();
    virtual void ReleaseDC();
    virtual HWND GetHwnd();                      // +0x28
};

// The hotspot rectangle (x, y, w, h) at +0x04 of a button (toolbox1's TBRect base).
struct TBIListRect {
    int m_x;            // +0x04
    int m_y;            // +0x08
    int m_w;            // +0x0c
    int m_h;            // +0x10
};

// Minimal view of TBIButton (toolbox1).
class TBIButton : public TBIListRect {
public:
    TBIButton(int itf, int type, TBFile* file);
    void Draw();                            // non-virtual call from derived Draw

    virtual void vDraw();                   // 0  +0x00
    virtual unsigned int Update(unsigned int flags);  // 1  +0x04
    virtual int OnAction(int msg);          // 2  +0x08
    virtual int OnFocus(int how);           // 3  +0x0c
    virtual ~TBIButton() {}                 // 4  +0x10
    virtual int Move(int dx, int dy, int keepImage);     // 5  +0x14
    virtual int Resize(int dw, int dh, int keepImage);   // 6  +0x18
    virtual int GetFrameRect(int frame, int r);          // 7  +0x1c
    virtual int Enable(int on);             // 8  +0x20
    virtual int GetInfo(int info);          // 9  +0x24
    virtual int Save(TBFile* file);         // 10 +0x28
    virtual int GetColor(int i);            // 11 +0x2c (also sound ids: 1 hover, 2 press)

    int m_next;         // +0x14
    int m_prev;         // +0x18
    int m_link;         // +0x1c
    int m_id;           // +0x20
    int m_type;         // +0x24
    unsigned int m_group; // +0x28
    int m_cursor;       // +0x2c
    unsigned int m_flags; // +0x30
    int m_dirty;        // +0x34 (1: redraw, 0x307..0x309)
    int m_tabOrder;     // +0x38
    TBIBuffer* m_buffer; // +0x3c
    int m_buttonRest[17]; // +0x40 callbacks, interface, animation frames, state, colours
};

class TBIScrollBarBuddy {
public:
    TBIScrollBarBuddy() { memset(&m_bar, 0, 0x18); }
    ~TBIScrollBarBuddy();
    virtual void SetPos(int pos) = 0;
    virtual int GetPos() = 0;
    virtual int GetRange() = 0;
    virtual int GetPage() = 0;
    virtual void Scroll(int dx, int dy) = 0;

    TBIScrollBar* m_bar;   // +0x04
    int m_pos;             // +0x08
    int m_range;           // +0x0c
    int m_disabled;        // +0x10
    int m_dx;              // +0x14
    int m_dy;              // +0x18
};

class TBIScrollBar {
public:
    void SetBuddy(TBIScrollBarBuddy* b);
    char m_pad[0x20];
    int m_id;               // +0x20 (TBIButton::m_id)
};

inline TBIScrollBarBuddy::~TBIScrollBarBuddy()
{
    if (m_bar)
        m_bar->SetBuddy(0);
}

void __fastcall TBSetCursor2(int cursor, unsigned int id);
void __fastcall TBButtonRedrawRect(unsigned int id, TBIListRect* r, unsigned int group);

// Clips r (x, y, w, h) to the rect x, y, w, h.
inline void TBIClipRect(TBIListRect& r, int x, int y, int w, int h)
{
    if (x > r.m_x) {
        r.m_w += r.m_x - x;
        r.m_x = x;
    }
    if (w + x < r.m_w + r.m_x)
        r.m_w = w - r.m_x + x;
    if (y > r.m_y) {
        r.m_h += r.m_y - y;
        r.m_y = y;
    }
    if (h + y < r.m_h + r.m_y)
        r.m_h = h - r.m_y + y;
}

class TBIListBox : public TBIButton, public TBIScrollBarBuddy {
public:
    TBIListBox(int itf, int type, TBFile* file);
    void ResetAll();
    void Nop();                                    // folded empty function
    int GetCount();
    int GetVisible();
    int GetCurrent();
    bool SelectRange(int from, int to, int sel);
    bool SelectMarked(int sel);
    int SetMark(int i);
    int GetMark();
    int SetMarkEnd(int i);
    int SetTop(int i);
    int GetTop();
    int SetFocus(int i, bool warp);
    int GetFocus();
    int SetHot(int i);

    virtual void vDraw();                          // 0
    virtual unsigned int Update(unsigned int flags); // 1
    virtual int OnFocus(int how);                  // 3
    // ~TBIListBox implicit (4, ??_G)
    virtual int Save(TBFile* file);                // 10
    virtual void Reset();                          // 12
    virtual int AddString(int text, int data);     // 13
    virtual int InsertString(int i, int text, int data); // 14
    virtual bool DeleteString(int i);              // 15
    virtual int FindPrefix(const char* s, int start);  // 16
    virtual int HitTest(int x, int y);             // 17
    virtual int FindExact(const char* s, int start);   // 18
    virtual int SetItemData(int i, int data);      // 19
    virtual int GetItemData(int i);                // 20
    virtual int SetItemHeight(int i, int h);       // 21
    virtual int GetItemHeight(int i);              // 22
    virtual bool GetItemRect(int i, RECT* r);      // 23
    virtual unsigned int SetItemState(int i, unsigned int s);  // 24
    virtual unsigned int GetItemState(int i);      // 25
    virtual unsigned int ModifyItemState(int i, unsigned int s, int mode); // 26
    virtual bool SetItemText(int i, int text);     // 27
    virtual const char* GetItemText(int i);        // 28
    virtual void InvalidateItem(int i);            // 29
    virtual void SelectPrefix(const char* s, int sel, int start); // 30
    virtual bool Select(int i, int sel);           // 31
    virtual bool IsSelected(int i);                // 32
    virtual unsigned int SetStyle(unsigned int s); // 33
    virtual unsigned int GetStyle();               // 34
    virtual unsigned int ModifyStyle(unsigned int s, int mode); // 35
    virtual void SetCursor();                      // 36
    virtual bool Sort(int order);                      // 37
    virtual bool DrawItem(int i, int x, int y, unsigned int state); // 38

    // TBIScrollBarBuddy
    virtual void SetPos(int pos);
    virtual int GetPos();
    virtual int GetRange();
    virtual int GetPage();
    virtual void Scroll(int dx, int dy);

    TBArray<TBListColumn> m_columns;   // +0xa0
    unsigned int m_style;   // +0xbc 1 multi-select, 4 sorted
    int m_sortOrder;        // +0xc0 1 ascending, -1 descending
    int m_count;            // +0xc4
    int m_visible;          // +0xc8
    int m_drawn;            // +0xcc
    int m_top;              // +0xd0 first visible item
    int m_prevTop;          // +0xd4
    int m_current;          // +0xd8 selected item (single-select), -1 none
    int m_prevCurrent;      // +0xdc
    int m_focus;            // +0xe0
    int m_prevFocus;        // +0xe4
    int m_hot;              // +0xe8 item under the mouse
    int m_prevHot;          // +0xec
    int m_mark;             // +0xf0 range-selection anchor (SelectMarked)
    int m_markEnd;          // +0xf4
    int m_scrollX;          // +0xf8 horizontal scroll (columns)
    bool m_redraw;          // +0xfc
    bool m_drawnOnce;       // +0xfd
    int m_itemHeight;       // +0x100
};

extern int g_tbListBoxNoRedraw;

// TBIStringListBox's item array: its ctor is not inlined there (the original calls the shared
// out-of-line TBArray ctor, ICF-folded at TBListStringArray::TBListStringArray).
class TBListStringArray : public TBArray<TBListString> {
public:
    TBListStringArray(int blockSize);
};

// Colour pair of a string list box (-1 = default).
struct TBIListColor {
    TBIListColor() { fg = bg = -1; }
    int fg;
    int bg;
};

class TBIStringListBox : public TBIListBox {
public:
    TBIStringListBox(int itf, int type, TBFile* file);
    void Init();                                   // text control, items, colours
    void Nop();                                    // folded empty function
    static void __fastcall DestroyItem(TBListString* e, bool create);
    static int __cdecl CompareUp(const void* a, const void* b);
    static int __cdecl CompareDown(const void* a, const void* b);

    virtual ~TBIStringListBox();                   // 4
    virtual int Save(TBFile* file);                // 10
    virtual void Reset();                          // 12
    virtual int AddString(int text, int data);     // 13
    virtual int InsertString(int i, int text, int data); // 14
    virtual bool DeleteString(int i);              // 15
    virtual int SetItemData(int i, int data);      // 19
    virtual int GetItemData(int i);                // 20
    virtual int SetItemHeight(int i, int h);       // 21
    virtual int GetItemHeight(int i);              // 22
    virtual unsigned int SetItemState(int i, unsigned int s);  // 24
    virtual unsigned int GetItemState(int i);      // 25
    virtual bool SetItemText(int i, int text);     // 27
    virtual const char* GetItemText(int i);        // 28
    virtual bool Select(int i, int sel);           // 31
    virtual bool IsSelected(int i);                // 32
    virtual bool Sort(int order);                      // 37
    virtual bool DrawItem(int i, int x, int y, unsigned int state); // 38
    virtual TBListString* GetItem(int i);          // 39
    virtual void SetTextControl(TBTextControl* ctl, const char* name); // 40

    TBListStringArray m_items;      // +0x104
    TBIListColor m_normalColor;     // +0x120 (fg also draws the column separators)
    TBIListColor m_selColor;        // +0x128 item state 4 (selected)
    TBIListColor m_focusColor;      // +0x130 state 1 (focus)
    TBIListColor m_selFocusColor;   // +0x138 states 1+4
    TBIListColor m_hotColor;        // +0x140 state 2 (hot); -1 = none
    TBTextControl* m_text;          // +0x148
    unsigned int m_textFlags;       // +0x14c we own: 1 text control, 2 font, 4 bitmap table
};

#endif
