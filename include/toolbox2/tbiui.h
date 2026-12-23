// Toolbox interface buttons: TBIWinEditButton (vtable 0x00467a9c) and TBIScrollBar (0x00467ad4).
// Base classes TBHotspot (0x004668c4) / TBIButton (0x00467810) live in toolbox1's range; only the
// layout is reconstructed here. TBIButton's members are named after pbint.h's TBItem view.
#ifndef TB2_TBIUI_H
#define TB2_TBIUI_H

#include <windows.h>

// Chunked file (toolbox1's TBBFile); only the virtual I/O slots used here.
class TBBFile {
public:
    virtual unsigned int Read(void* buf, unsigned int n);         // 0
    virtual unsigned int Write(const void* buf, unsigned int n);  // 1
    long Seek(long off, int whence);                              // 0x00432da0
};
extern int g_tbError;   // 0x0048da98 (4: write failed)

// Toolbox drawing buffer (game range 0x418a30..); only the members used here.
class TBIBuffer {
public:
    virtual ~TBIBuffer();
    virtual void Update(void* r);           // +0x04
    virtual void Lock();                    // +0x08
    virtual void Unlock();                  // +0x0c
    virtual void RealizePalette();          // +0x10
    virtual void SetPalette(void* pal);     // +0x14
    virtual void DrawBitmap();              // +0x18
    virtual void FillRect(void* r);         // +0x1c
    virtual void GetDC();                   // +0x20
    virtual void ReleaseDC();               // +0x24
    virtual HWND GetHwnd();                 // +0x28
    unsigned int SetColor(unsigned int c);  // 0x0041acc0
    unsigned int SetFlags(unsigned int f);  // 0x0041ae50
    unsigned int ClearFlags(unsigned int f);// 0x0041aed0
    int m_type;             // +0x04
    int m_next;             // +0x08 TBBuffer* ring
    unsigned char* m_bits;  // +0x0c
    struct TBIPalette* m_palette; // +0x10
    int m_linked;           // +0x14
    int m_dirty;            // +0x18
    int m_clip[4];          // +0x1c
    int m_pitch;            // +0x2c
    int m_width;            // +0x30
    int m_height;           // +0x34
    int m_bpp;              // +0x38
    int m_originX;          // +0x3c
    int m_originY;          // +0x40
    unsigned int m_color;   // +0x44
    unsigned int m_flags;   // +0x48
    int m_rgb[3];           // +0x4c
    int m_pixelFormat;      // +0x58
    int m_font;             // +0x5c
    int m_wnd;              // +0x60 (TBWinBuffer: its window, 0 for an off-screen buffer)
};



struct TBIColor {
    unsigned char r, g, b, a;
};

struct TBIPalette {
    char pad[0x400];
    TBIColor rgb[256];      // +0x400
    int FindNearest(const unsigned char* rgb, int first, int count);  // 0x00439f60
};

struct TBIRect {
    int x, y, w, h;
};

// Filled by TBIButton::GetInfo (slot 9): a PROPSHEETPAGE for the button's properties page.
struct TBIClassInfo {
    int dwSize, dwFlags, hInstance;
    const char* pszTemplate; // +0x0c dialog resource name
    const char* pszIcon;     // +0x10
    int pszTitle;            // +0x14
    void* pfnDlgProc;        // +0x18
    void* lParam;            // +0x1c the button
};

class TBIButton;
typedef unsigned int (__fastcall* TBIButtonFn)(TBIButton* b, unsigned int flags);
typedef unsigned int (__fastcall* TBIButtonIdFn)(int id, unsigned int flags);

TBIButton* __fastcall TBFindItem(int id, int group);   // 0x004382b0

// Single inheritance as in toolbox1 (include/toolbox/tbbutton.h): TBIButton -> TBHotspot -> TBRect,
// vptr at +0, rect at +4.
class TBHotspot : public TBIRect {
public:
    virtual void Draw();                                // 0
    virtual unsigned int Handle(unsigned int flags);    // 1
    virtual LRESULT Notify(LPARAM l);                   // 2
    virtual int OnFocus(int how);                       // 3
};

class TBIButton : public TBHotspot {
public:
    TBIButton(int itf, int type, TBBFile* f);                // 0x0043fb90
    virtual ~TBIButton() {}                             // 4
    virtual void Move(int dx, int dy, bool keepImage);  // 5 0x004403a0
    virtual void Resize(int dw, int dh, bool keepImage);                // 6 0x004403e0
    virtual void SetImage(unsigned int frame, TBIRect* r); // 7 0x00440400
    virtual void Enable(bool on);                       // 8 0x00440440
    virtual int GetInfo(TBIClassInfo* info);       // 9 0x00455270
    virtual bool Save(TBBFile* f);                      // 10 0x0043ffb0
    virtual int GetColor(int i);                        // 11 0x00440450 (also sound ids)

    void BaseDraw();                                    // 0x0043fe20
    bool BaseSave(TBBFile* f);                          // 0x0043ffb0

    TBIButton* m_next;      // +0x14
    int m_prev;             // +0x18
    int m_link;             // +0x1c
    int m_id;               // +0x20
    int m_type;             // +0x24 (4: edit)
    int m_group;            // +0x28
    int m_cursor;           // +0x2c
    unsigned int m_flags;   // +0x30 (4 hidden, 0x100 ?, 0x80000000 notify on change)
    int m_dirty;            // +0x34
    int m_tabOrder;         // +0x38
    TBIBuffer* m_buffer;    // +0x3c
    void* m_draw;           // +0x40
    TBIButtonFn m_click;    // +0x44
    TBIButtonIdFn m_release; // +0x48
    int m_focusFn;          // +0x4c
    void* m_bg;             // +0x50
    int m_anim;             // +0x54 animation sequence id
    int m_frameBase;        // +0x58
    unsigned int m_frames;  // +0x5c
    int m_drawnFrame;       // +0x60 (-1 = none)
    int m_frame;            // +0x64
    int m_imageX;           // +0x68
    int m_imageY;           // +0x6c
    int m_created;          // +0x70
    int m_colors[4];        // +0x74
};

// vtable 0x00467a9c: a Win32 EDIT control placed over the interface.
class TBIWinEditButton : public TBIButton {
public:
    TBIWinEditButton(int itf, int type, TBBFile* f);         // 0x0044f240
    ~TBIWinEditButton();                                // 0x0044f330
    void Create();                                      // 0x0044f350
    virtual void Draw();                                // 0x0044f520
    virtual unsigned int Handle(unsigned int flags);    // 0x0044f5c0
    virtual bool Save(TBBFile* f);                      // 0x0044f700
    virtual void Move(int dx, int dy, bool keepImage);  // 0x0044fc10
    virtual void Resize(int dw, int dh, bool keepImage);                // 0x0044fc70
    virtual void Enable(bool on);                       // 0x0044fcb0
    virtual int GetInfo(TBIClassInfo* info);       // 0x0044fcf0

    HWND m_hwnd;            // +0x84 EDIT window (created lazily)
    char* m_text;           // +0x88 text buffer, kept in sync on EN_CHANGE
    DWORD m_style;          // +0x8c WS_/ES_ style bits
    int m_maxLen;           // +0x90 size of m_text including the terminator
    unsigned int m_fgColor; // +0x94 text colour (buffer colour value)
    unsigned int m_bgColor; // +0x98 background colour
};

// Object attached to a scroll bar (vtable 0x00467918; a secondary base of TBIEditButton/TBIListBox).
class TBIScrollBar;
class TBIScrollBarBuddy {
public:
    virtual void SetPos(int pos);                       // 0
    virtual int GetPos();                               // 1
    virtual int GetRange();                             // 2
    virtual int GetPage();                              // 3
    virtual void Offset(int dx, int dy);                // 4
    TBIScrollBar* m_bar;    // +0x04
    int m_pos;              // +0x08
    int m_range;            // +0x0c
    char m_disabled;        // +0x10
};

// One of the four scroll-bar parts (0 up/left, 1 down/right, 2 thumb, 3 track).
struct TBIScrollPart {
    unsigned int m_image;   // +0x00 image id (0: none)
    int m_frameBase;        // +0x04
    int m_frame;            // +0x08
    int m_frames;           // +0x0c
    int m_drawnFrame;       // +0x10 frame last drawn for this part (-1 = redraw)
    int m_offset;           // +0x14 along the bar
    int m_length;           // +0x18
};

// vtable 0x00467ad4
class TBIScrollBar : public TBIButton {
public:
    TBIScrollBar(int itf, int type, TBBFile* f);             // 0x00450a00
    ~TBIScrollBar();                                    // 0x00450ad0
    void Init();                                        // 0x00450af0
    virtual unsigned int Handle(unsigned int flags);    // 0x00450b60
    virtual void Draw();                                // 0x00450f80
    virtual bool Save(TBBFile* f);                      // 0x00451110
    virtual int OnFocus(int how);                       // 0x004511d0
    int HitPart(int part);                              // 0x00451220
    virtual void SetImage(unsigned int frame, TBIRect* r); // 0x004515c0
    virtual void Resize(int dw, int dh, bool keepImage);                // 0x004517a0
    void UpdateBuddy();                                 // 0x004517e0
    unsigned int SetPartImage(int part, unsigned int image); // 0x00451960
    void SetRange(int lo, int hi);                      // 0x00451af0
    float SetPos(float pos);                            // 0x00451c00 (returns the old position)
    int SetPage(int page);                              // 0x00451cf0
    int SetBuddyId(int id);                             // 0x00451d10
    void SetBuddy(TBIScrollBarBuddy* b);                // 0x00451d70
    int Scroll(int delta);                              // 0x00451e10
    int TrackLength();                                  // 0x00451e30
    int ThumbOffset();                                  // 0x00451e40

    int Horiz() { return m_horiz; }
    bool IsEmpty() { return m_max - m_min == 0 && (m_sbFlags & 0x10); }

    int m_buddyId;          // +0x84
    TBIScrollBarBuddy* m_buddy; // +0x88
    float m_pos;            // +0x8c
    int m_pad90;
    int m_min;              // +0x94
    int m_max;              // +0x98
    int m_page;             // +0x9c
    union {
        unsigned int m_sbFlags; // +0xa0 2 smooth thumb (no rounding), 4 horizontal, 8 relative drag, 0x10 disable when empty, 0x20 move buddy
        struct {
            unsigned int m_sbBit0 : 1, m_smooth : 1, m_horiz : 1;
        };
    };
    int m_repeat;           // +0xa4 auto-repeat rate (per second)
    int m_step;             // +0xa8
    int m_pressed;          // +0xac part being pressed, -1 none
    unsigned int m_enabled; // +0xb0 bit mask of active parts
    int m_layout;           // +0xb4
    TBIScrollPart m_parts[4]; // +0xb8
};

#endif
