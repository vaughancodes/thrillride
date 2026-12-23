#include <string.h>
#include "toolbox2/tbiui.h"

// TBIWinEditButton: a Win32 EDIT child window that tracks an interface button.
// The window is created lazily (first Draw/Handle/Enable) over the button's rect in its buffer's
// window, and subclassed (TBEditProc) so keys still reach the Toolbox input code. The parent's
// window proc forwards WM_CTLCOLOREDIT / WM_COMMAND here (TBEditNotify) for colours and focus.
// Also a few unrelated fastcall helpers (hex atoi, current directory, byte swapping).

extern HWND g_tbHwnd;               // 0x00489b28
extern HINSTANCE g_tbInstance;      // 0x00489da0
extern TBIButton* g_tbFocusItem;    // 0x0048aa70
extern int g_tbModal;               // 0x004909d4
extern int g_tbWinMode;             // 0x00489b10
extern unsigned int g_tbMouseLeft;  // 0x0048aa00

void __fastcall TBDestroyWindow(HWND hwnd);         // 0x004340d0
void __fastcall TBSetCursor(int a, int b);          // 0x00437980

LRESULT CALLBACK TBEditProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp);

extern int g_tbInterfaceVersion;   // 0x0048aa90 (file version, e.g. 2005)

// Loads from an interface file: style (u16 before version 2003, then u32), text colour and
// background colour. Files older than version 2000 have 18 bytes here that are skipped.
// FUNCTION: PINBALL 0x0044f240
TBIWinEditButton::TBIWinEditButton(int itf, int type, TBBFile* f) : TBIButton(itf, type, f)
{
    memset(&m_hwnd, 0, 0x18);
    if (f) {
        if (g_tbInterfaceVersion < 2000) {
            f->Seek(0x12, 1);
            return;
        }
        int v;
        if (g_tbInterfaceVersion < 2003) {
            f->Read(&v, 2);
            m_style = (short)v;
        } else {
            f->Read(&v, 4);
            m_style = v;
        }
        f->Read(&v, 4);
        m_fgColor = v;
        f->Read(&v, 4);
        m_created = 0;
        m_bgColor = v;
    }
}

// FUNCTION: PINBALL 0x0044f310
// SYMBOL: ??_GTBIWinEditButton@@UAEPAXI@Z

// FUNCTION: PINBALL 0x0044f330
TBIWinEditButton::~TBIWinEditButton()
{
    TBDestroyWindow(m_hwnd);
}

// FUNCTION: PINBALL 0x0044f350
void TBIWinEditButton::Create()
{
    if (m_hwnd == 0 && m_buffer) {
        HWND parent = g_tbHwnd;
        if (m_buffer->GetHwnd())
            parent = m_buffer->GetHwnd();
        TBIBuffer* b = m_buffer;
        int px = x - b->m_originX;
        DWORD style = m_style & 0x2ffeffff | 0x50010000;   // never WS_POPUP; always CHILD|VISIBLE|TABSTOP
        int py = y - b->m_originY;
        int cw = w;
        int ch = h;
        m_hwnd = CreateWindowExA(0, "EDIT", m_text, style, px, py, cw, ch, parent, (HMENU)m_id,
                                 g_tbInstance, 0);
        if (m_hwnd) {
            // subclass: the original EDIT proc is kept in a window property for TBEditProc
            HANDLE old = (HANDLE)GetWindowLongA(m_hwnd, GWL_WNDPROC);
            ATOM atom = AddAtomA("ToolboxDefaultEditProc");
            if (SetPropA(m_hwnd, (LPCSTR)atom, old))
                SetWindowLongA(m_hwnd, GWL_WNDPROC, (LONG)TBEditProc);
            RECT r;
            SendMessageA(m_hwnd, EM_GETRECT, 0, (LPARAM)&r);
            int d = (r.top - r.bottom + h) / 2;   // shrink the window to centre the text line vertically
            GetWindowRect(m_hwnd, &r);
            ScreenToClient(parent, (LPPOINT)&r);
            ScreenToClient(parent, (LPPOINT)&r.right);
            r.bottom -= d;
            r.top += d;
            MoveWindow(m_hwnd, r.left, r.top, r.right - r.left, r.bottom - r.top, TRUE);
            EnableWindow(m_hwnd, (~style >> 11) & 1);   // ES_READONLY (0x800) edits start disabled
            if (m_text) {
                SendMessageA(m_hwnd, EM_LIMITTEXT, m_maxLen - 1, 0);
                SendMessageA(m_hwnd, WM_SETTEXT, 0, (LPARAM)m_text);
            }
        }
    }
}

// Shows/hides the EDIT window to match the button and fills the button rect with the background
// colour underneath it.
// FUNCTION: PINBALL 0x0044f520
void TBIWinEditButton::Draw()
{
    if (m_hwnd == 0 && m_created == 0) {
        Create();
        m_created = 1;
    }
    BaseDraw();
    HWND hwnd = m_hwnd;
    if (hwnd) {
        if (m_flags & 4) {
            ShowWindow(hwnd, SW_HIDE);
            return;
        }
        ShowWindow(hwnd, SW_SHOWNORMAL);
        unsigned int oldFlags = m_buffer->SetFlags(8);
        unsigned int oldColor = m_buffer->SetColor(m_bgColor);
        m_buffer->FillRect((TBIRect*)this);
        m_buffer->SetColor(oldColor);
        if (!oldFlags)
            m_buffer->ClearFlags(8);
    }
}

// Interface event handler. flags: 8 = destroy the window, 2 = drop focus, 4 = take focus (selects
// all text). Returns flags with 0x200 when focus was just released and 0x100 while focused.
// FUNCTION: PINBALL 0x0044f5c0
unsigned int TBIWinEditButton::Handle(unsigned int flags)
{
    if (flags == 8) {
        TBDestroyWindow(m_hwnd);
        m_hwnd = 0;
        return 0;
    }
    if (m_hwnd == 0 && m_created == 0) {
        Create();
        m_created = 1;
    }
    if (g_tbModal == 0) {
        TBSetCursor(0, m_group);
        if (flags & 2) {
            if (g_tbFocusItem == this) {
                if (m_buffer && m_buffer->m_wnd) {
                    if (g_tbWinMode) {   // windowed: toggling enable drops the focus
                        EnableWindow(m_hwnd, FALSE);
                        EnableWindow(m_hwnd, TRUE);
                    } else
                        SetFocus(g_tbHwnd);
                } else
                    SetFocus(g_tbHwnd);
                flags |= 0x200;
            }
            m_dirty = 1;
            g_tbFocusItem = 0;
        } else if ((g_tbMouseLeft & 6) || (flags & 4)) {
            if (!(flags & 5))
                return Handle(2);
            HWND hwnd = m_hwnd;
            if (GetFocus() != hwnd) {
                SetFocus(hwnd);
                SendMessageA(m_hwnd, EM_SETSEL, 0, -1);
            }
            g_tbFocusItem = this;
            m_dirty = 1;
        }
        if (g_tbFocusItem == this)
            flags |= 0x100;
    }
    return flags;
}

// FUNCTION: PINBALL 0x0044f700
bool TBIWinEditButton::Save(TBBFile* f)
{
    int created = m_created;
    m_created = 0;
    BaseSave(f);
    unsigned int v = m_style;
    m_created = created;
    f->Write(&v, 4);
    v = m_fgColor;
    f->Write(&v, 4);
    v = m_bgColor;
    f->Write(&v, 4);
    return g_tbError != 4;
}

extern HPALETTE g_tbPalette;        // 0x00489b0c
extern HBRUSH g_tbEditBrush;        // 0x00489b34
extern TBIColor g_tbEditBrushColor; // 0x00490de0

struct TBIColor15 {
    unsigned short b : 5, g : 5, r : 5;
};

// Converts a buffer colour (palette index, or 0x1xxxx 15-bit value) to RGB bytes.
// (Comments can't go inside the macro: every line ends in a continuation.)
// DECOMP: the palette copy is spelled differently per use (PAL_COPY_IDX / PAL_COPY_PTR):
// DECOMP: a reference-bound index in the bg read and a reference-bound pointer in the fg read
// DECOMP: give the original's registers in both (0.904 -> 0.973); the same spelling in both is
// DECOMP: 0.932. Left: the original's dead `lea edx,[eax+ecx*4+0x400]` after the bg load.
#define PAL_COPY_IDX(c, pal, field)                                     \
    {                                                                   \
        unsigned int index = field;                                     \
        unsigned int& idx = index;                                      \
        c = pal->rgb[idx];                                              \
    }
#define PAL_COPY_PTR(c, pal, field)                                     \
    {                                                                   \
        TBIColor* entry = &pal->rgb[field];                             \
        TBIColor*& ref = entry;                                         \
        c = *ref;                                                       \
    }
#define TBI_GET_COLOR(c, buf, field, PAL_COPY)                          \
    {                                                                   \
        TBIPalette* pal = (buf)->m_palette;                             \
        if (pal) {                                                      \
            PAL_COPY(c, pal, field);                                    \
        } else {                                                        \
            unsigned int v = field;                                     \
            if ((v & 0xffff0000) == 0x10000) {                          \
                TBIColor15 p = *(TBIColor15*)&v;                        \
                c.r = p.r << 3;                                         \
                c.g = p.g << 3;                                         \
                c.b = p.b << 3;                                         \
                c.a = 0;                                                \
            } else {                                                    \
                c.r = (unsigned char)v;                                 \
                c.g = (unsigned char)((int)v >> 8);                     \
                c.b = (unsigned char)((int)v >> 16);                    \
                c.a = 0;                                                \
            }                                                           \
        }                                                               \
    }

// Called from the main window proc for messages that concern edit buttons (m_type 4).
// WM_CTLCOLOREDIT: returns a brush in the button's background colour (one cached brush) and
// sets the text colours. WM_COMMAND: IDOK/IDCANCEL from an edit acts as a click + release on the
// focused item, then 0x2400 is sent to hwnd; EN_SETFOCUS/EN_KILLFOCUS/EN_CHANGE update focus and
// the button's text buffer.
// FUNCTION: PINBALL 0x0044f780
LRESULT CALLBACK TBEditNotify(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp)
{
    switch (msg) {
    case WM_CTLCOLOREDIT: {
        HDC hdc = (HDC)wp;
        int id = GetDlgCtrlID((HWND)lp);
        if (id) {
            TBIWinEditButton* item = (TBIWinEditButton*)TBFindItem(id, 0);
            if (item && item->m_type == 4 && item->m_buffer &&
                (item->m_fgColor || item->m_bgColor)) {
                TBIColor c;
                SelectPalette(hdc, g_tbPalette, FALSE);
                TBI_GET_COLOR(c, item->m_buffer, item->m_bgColor, PAL_COPY_IDX);
                if (g_tbEditBrush) {
                    if (c.r == g_tbEditBrushColor.r && c.g == g_tbEditBrushColor.g &&
                        c.b == g_tbEditBrushColor.b)
                        goto haveBrush;
                    DeleteObject(g_tbEditBrush);
                }
                g_tbEditBrush = CreateSolidBrush(PALETTERGB(c.r, c.g, c.b));
                g_tbEditBrushColor = c;
            haveBrush:
                SetBkColor(hdc, PALETTERGB(c.r, c.g, c.b));
                TBI_GET_COLOR(c, item->m_buffer, item->m_fgColor, PAL_COPY_PTR);
                SetTextColor(hdc, PALETTERGB(c.r, c.g, c.b));
                return (LRESULT)g_tbEditBrush;
            }
        }
    }
    break;
    case WM_COMMAND:
        switch (HIWORD(wp)) {
        case 0:
        case 1:
            if (g_tbFocusItem && g_tbFocusItem->m_type == 4 &&
                ((short)wp == 1 || (short)wp == 2)) {
                if (g_tbFocusItem->m_click)
                    g_tbFocusItem->m_click(g_tbFocusItem, 2);
                else
                    g_tbFocusItem->Handle(2);
                if (g_tbFocusItem) {
                    if (g_tbFocusItem->m_release)
                        g_tbFocusItem->m_release(g_tbFocusItem->m_id, 2);
                    else
                        g_tbFocusItem->Notify(2);
                }
                SendMessageA(hwnd, 0x2400, LOWORD(wp), 0);
                return 0;
            }
            break;
        case EN_SETFOCUS: {
            int id = LOWORD(wp);
            TBIButton* item = TBFindItem(id, 0);
            if (id && item && item->m_type == 4) {
                if (item->m_click) {
                    item->m_click(item, 4);
                    return 0;
                }
                item->Handle(4);
                return 0;
            }
            break;
        }
        case EN_KILLFOCUS: {
            int id = LOWORD(wp);
            TBIButton* item = TBFindItem(id, 0);
            if (id && item && item == g_tbFocusItem) {
                g_tbFocusItem = 0;
                if (item->m_release)
                    item->m_release(item->m_id, 0);
                else
                    item->Notify(0);
            }
            if (g_tbEditBrush)
                DeleteObject(g_tbEditBrush);
            g_tbEditBrush = 0;
            return 0;
        }
        case EN_CHANGE: {
            int id = LOWORD(wp);
            TBIWinEditButton* item = (TBIWinEditButton*)TBFindItem(id, 0);
            if (id && item && item->m_type == 4 && item->m_hwnd) {
                if (item->m_text)
                    GetWindowTextA(item->m_hwnd, item->m_text, item->m_maxLen);
                if (item->m_flags & 0x80000000) {   // wants a notify on every change
                    if (item->m_release) {
                        item->m_release(item->m_id, 0);
                        return 0;
                    }
                    item->Notify(0);
                }
            }
            break;
        }
        }
        return 0;
    }
    return 0;
}

// Sets an edit button's text/background colours (buffer colour values) and repaints it.
// FUNCTION: PINBALL 0x0044fbc0
void __fastcall TBSetEditColors(int id, unsigned int fg, unsigned int bg)
{
    TBIWinEditButton* item = (TBIWinEditButton*)TBFindItem(id, 0);
    if (item && (item->m_flags & 0x100) && item->m_type == 4) {
        item->m_fgColor = fg;
        item->m_bgColor = bg;
        if (item->m_hwnd)
            InvalidateRect(item->m_hwnd, 0, FALSE);
        item->m_dirty = 1;
    }
}

// FUNCTION: PINBALL 0x0044fc10
void TBIWinEditButton::Move(int dx, int dy, bool keepImage)
{
    int nx = x += dx;
    int ny = y += dy;
    if (!keepImage) {
        m_imageX -= dx;
        m_imageY -= dy;
    }
    if (m_hwnd)
        MoveWindow(m_hwnd, nx, ny, w, h, TRUE);
}

// FUNCTION: PINBALL 0x0044fc70
void TBIWinEditButton::Resize(int dw, int dh, bool keepImage)
{
    w += dw;
    h += dh;
    if (m_hwnd)
        MoveWindow(m_hwnd, x, y, w, h, TRUE);
}

// FUNCTION: PINBALL 0x0044fcb0
void TBIWinEditButton::Enable(bool on)
{
    if (m_hwnd == 0 && m_created == 0) {
        Create();
        m_created = 1;
    }
    HWND hwnd = m_hwnd;
    if (hwnd)
        EnableWindow(hwnd, on);
}

BOOL CALLBACK TBEditDlgProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp);

// Class info for the interface editor: name and properties dialog proc.
// FUNCTION: PINBALL 0x0044fcf0
int TBIWinEditButton::GetInfo(TBIClassInfo* info)
{
    info->pszTemplate = "TBIWinEditButton";
    info->pfnDlgProc = (void*)TBEditDlgProc;
    info->pszIcon = "TBIWinEditButton";
    info->lParam = this;
    return 1;
}

int __fastcall TBAtoi(const char* s);           // 0x00433650
extern "C" int __cdecl tolower(int c);

// "0x..." is parsed as hex (stops at the first non-hex digit), anything else via TBAtoi.
// FUNCTION: PINBALL 0x0044fd20
int __fastcall TBAtoiHex(const char* s)
{
    int v = 0;
    if (!s)
        return 0;
    if (*s == '0' && tolower(s[1]) == 'x') {
        char c;
        for (s += 2; (c = *s) != 0; s++) {
            v <<= 4;
            if (c >= '0' && c <= '9')
                v += c - '0';
            else if (c >= 'a' && c <= 'f')
                v += c - 'a' + 10;
            else if (c >= 'A' && c <= 'F')
                v += c - 'A' + 10;
            else
                break;
        }
        return v;
    }
    return TBAtoi(s);
}

// Window buffer view (toolbox's TBWinBuffer, vtable 0x467844, size 0x7c) for the colour swatches.
class TBIWinBuffer {
public:
    TBIWinBuffer(HWND wnd, int bits, int alloc);        // 0x004392c0
    virtual ~TBIWinBuffer();                            // 0
    virtual void Update(void* r);                       // 1 (r = {x, y, w, h})
    virtual void Lock();                                // 2
    virtual void Unlock();                              // 3
    virtual void RealizePalette();                      // 4
    virtual void SetPalette(TBIPalette* pal);           // 5
    virtual void DrawBitmap();                          // 6
    virtual void FillRect(void* r);                     // 7
    unsigned int SetColor(unsigned int c);              // 0x0041acc0
    unsigned int SetFlags(unsigned int f);              // 0x0041ae50
    static TBIWinBuffer* __fastcall Find(HWND wnd);     // 0x00439820

    int m_type;             // +0x04
    int m_next;             // +0x08
    unsigned char* m_bits;  // +0x0c
    TBIPalette* m_palette;  // +0x10
    int m_linked;           // +0x14
    int m_dirty;            // +0x18
    int m_clip[4];          // +0x1c
    int m_pitch;            // +0x2c
    int m_width;            // +0x30
    int m_height;           // +0x34
    int m_bpp;              // +0x38 bytes per pixel
    int m_rest3c[16];       // +0x3c origin, colour, flags, ... (unused here)
};

extern "C" int __cdecl sprintf(char* buf, const char* fmt, ...);   // 0x0045a06e

// toolbox's TBRect {x, y, w, h} with its inline constructor.
struct TBEditRect {
    int x, y, w, h;
    TBEditRect(int ax, int ay, int aw, int ah) { x = ax; y = ay; w = aw; h = ah; }
};

// Style check boxes of the properties page: control id, style bit.
struct TBEditStyleBit {
    int id;
    unsigned int bit;
};
TBEditStyleBit g_tbEditStyleBits[8] = {   // 0x00474920
    { 0x2779, ES_PASSWORD },
    { 0x277a, ES_RIGHT },
    { 0x277b, ES_CENTER },
    { 0x277c, ES_MULTILINE },
    { 0x277d, ES_UPPERCASE },
    { 0x277e, ES_LOWERCASE },
    { 0x277f, ES_READONLY },
    { 0x2780, WS_BORDER },
};

extern char g_tbEditDlgChanged;             // 0x004909d8
extern TBIWinEditButton* g_tbEditDlgItem;   // 0x00490ddc

// DECOMP: the swatch FillRect rects are TBRect temporaries (each gets its own stack slot, built by the
// inline ctor: h loaded first); the 0x2778/default buffers are char[65] (GetDlgItemText 0x41), the
// others char[64], which decides how the case-local buffers share slots. The default case's
// `goto found` keeps the original's loop exit straight to `return 0`.
// Property-sheet page for an edit button (interface editor). Edit fields 0x2774/0x2775 hold the
// text/background colours (hex "0x.." or decimal) with swatch windows 0x2776/0x2777 next to them
// (click or double-click: ChooseColor); 0x2778 is the style as hex, mirrored by the check boxes in
// g_tbEditStyleBits. PSN_APPLY writes the colours back and recreates the window if the style changed.
// FUNCTION: PINBALL 0x0044fda0
BOOL CALLBACK TBEditDlgProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp)
{
    switch (msg) {
    case WM_NOTIFY:
        SetWindowLongA(hwnd, DWL_MSGRESULT, 0);
        if (((NMHDR*)lp)->code == (UINT)-202 && g_tbEditDlgChanged) {   // PSN_APPLY
            char buf[64];
            GetDlgItemTextA(hwnd, 0x2774, buf, 64);
            int fg = TBAtoiHex(buf);
            GetDlgItemTextA(hwnd, 0x2775, buf, 64);
            TBSetEditColors(g_tbEditDlgItem->m_id, fg, TBAtoiHex(buf));
            GetDlgItemTextA(hwnd, 0x2778, buf, 64);
            DWORD style = TBAtoiHex(buf);
            if (style != g_tbEditDlgItem->m_style) {
                g_tbEditDlgItem->m_style = style;
                DestroyWindow(g_tbEditDlgItem->m_hwnd);
                g_tbEditDlgItem->m_hwnd = 0;
                g_tbEditDlgItem->Create();
                g_tbEditDlgItem->Enable(false);
            }
            g_tbEditDlgItem->m_flags |= 2;
        }
        return 0;
    case WM_DESTROY: {
        TBIWinBuffer* b = TBIWinBuffer::Find(GetDlgItem(hwnd, 0x2776));
        if (b)
            delete b;
        b = TBIWinBuffer::Find(GetDlgItem(hwnd, 0x2777));
        if (b)
            delete b;
        return 0;
    }
    case WM_INITDIALOG: {
        g_tbEditDlgItem = (TBIWinEditButton*)((PROPSHEETPAGEA*)lp)->lParam;
        SetDlgItemInt(hwnd, 0x2774, g_tbEditDlgItem->m_fgColor, FALSE);
        SetDlgItemInt(hwnd, 0x2775, g_tbEditDlgItem->m_bgColor, FALSE);
        TBIWinBuffer* main = TBIWinBuffer::Find(g_tbHwnd);
        int bits = main->m_bpp * 8;
        TBIWinBuffer* b = new TBIWinBuffer(GetDlgItem(hwnd, 0x2776), bits, 1);
        if (main->m_palette)
            b->SetPalette(main->m_palette);
        b->SetFlags(8);
        b->SetColor(g_tbEditDlgItem->m_fgColor);
        b->FillRect(&TBEditRect(0, 0, b->m_width, b->m_height));
        b = new TBIWinBuffer(GetDlgItem(hwnd, 0x2777), bits, 1);
        if (main->m_palette)
            b->SetPalette(main->m_palette);
        b->SetFlags(8);
        b->SetColor(g_tbEditDlgItem->m_bgColor);
        b->FillRect(&TBEditRect(0, 0, b->m_width, b->m_height));
        char buf[64];
        sprintf(buf, "0x%08x", g_tbEditDlgItem->m_style);
        SetDlgItemTextA(hwnd, 0x2778, buf);
        for (int i = 0; i < 8; i++)
            CheckDlgButton(hwnd, g_tbEditStyleBits[i].id,
                           (g_tbEditDlgItem->m_style & g_tbEditStyleBits[i].bit) != 0);
        g_tbEditDlgChanged = 0;
        return 0;
    }
    case WM_PAINT:
    case WM_CTLCOLORSTATIC:
        // refresh both swatches from the edit fields
        PostMessageA(hwnd, WM_COMMAND, 0x2774, 0);
        PostMessageA(hwnd, WM_COMMAND, 0x2775, 0);
        return 0;
    case WM_LBUTTONDBLCLK: {
        POINT pt;
        int x = LOWORD(lp);
        pt.x = x;
        int y = HIWORD(lp);
        pt.y = y;
        ClientToScreen(hwnd, &pt);
        RECT r;   // {x, y, w, h}
        GetClientRect(GetDlgItem(hwnd, 0x2776), &r);
        ClientToScreen(GetDlgItem(hwnd, 0x2776), (POINT*)&r);
        if (pt.x >= r.left && pt.x < r.right + r.left && pt.y >= r.top && pt.y < r.bottom + r.top)
            SendMessageA(hwnd, WM_COMMAND, 0x2776, 0);
        pt.x = x;
        pt.y = y;
        ClientToScreen(hwnd, &pt);
        GetClientRect(GetDlgItem(hwnd, 0x2777), &r);
        ClientToScreen(GetDlgItem(hwnd, 0x2777), (POINT*)&r);
        if (pt.x >= r.left && pt.x < r.right + r.left && pt.y >= r.top && pt.y < r.bottom + r.top)
            SendMessageA(hwnd, WM_COMMAND, 0x2777, 0);
        return 0;
    }
    case WM_COMMAND: {
        bool changed;
        switch (LOWORD(wp)) {
        case 0x2778: {
            char buf[65];
            GetDlgItemTextA(hwnd, 0x2778, buf, 65);
            changed = TBAtoiHex(buf) != g_tbEditDlgItem->m_style;
            break;
        }
        case 0x2774: {
            char buf[64];
            GetDlgItemTextA(hwnd, 0x2774, buf, 64);
            unsigned int c = TBAtoiHex(buf);
            changed = c != g_tbEditDlgItem->m_fgColor;
            TBIWinBuffer* b = TBIWinBuffer::Find(GetDlgItem(hwnd, 0x2776));
            if (b) {
                b->SetColor(c);
                b->FillRect(&TBEditRect(0, 0, b->m_width, b->m_height));
                TBEditRect u(0, 0, b->m_width, b->m_height);
                b->Update(&u);
            }
            break;
        }
        case 0x2775: {
            char buf[64];
            GetDlgItemTextA(hwnd, 0x2775, buf, 64);
            unsigned int c = TBAtoiHex(buf);
            changed = c != g_tbEditDlgItem->m_bgColor;
            TBIWinBuffer* b = TBIWinBuffer::Find(GetDlgItem(hwnd, 0x2777));
            if (b) {
                if (c == 0 && g_tbEditDlgItem->m_fgColor == 0)   // black on black: show white
                    c = b->m_bpp == 1 ? 0xff : 0xffff;
                b->SetColor(c);
                b->FillRect(&TBEditRect(0, 0, b->m_width, b->m_height));
                TBEditRect u(0, 0, b->m_width, b->m_height);
                b->Update(&u);
            }
            break;
        }
        case 0x2776:
        case 0x2777: {
            int editId;
            unsigned int old;
            if (wp == 0x2776) {
                editId = 0x2774;
                old = g_tbEditDlgItem->m_fgColor;
            } else {
                editId = 0x2775;
                old = g_tbEditDlgItem->m_bgColor;
            }
            char text[64];
            GetDlgItemTextA(hwnd, editId, text, 64);
            unsigned int c = TBAtoiHex(text);
            COLORREF cust[16];
            for (int i = 0; i < 16; i++)
                cust[i] = 0xffffff;
            TBIWinBuffer* main = TBIWinBuffer::Find(g_tbHwnd);
            TBIColor rgb;
            if (main->m_bpp == 2) {
                TBIColor15 p = *(TBIColor15*)&c;
                rgb.r = p.r << 3;
                rgb.g = p.g << 3;
                rgb.b = p.b << 3;
                rgb.a = 0;
            } else
                rgb = main->m_palette->rgb[c & 0xff];
            cust[0] = RGB(rgb.r, rgb.g, rgb.b);
            CHOOSECOLORA cc;
            memset(&cc, 0, sizeof(cc));
            cc.rgbResult = 0;
            cc.lStructSize = sizeof(cc);
            cc.hwndOwner = g_tbHwnd;
            cc.lpCustColors = cust;
            if (!ChooseColorA(&cc))
                return 0;
            rgb = *(TBIColor*)&cc.rgbResult;
            if (main->m_bpp == 2)
                c = 0x10000 | ((rgb.r >> 3) << 10) | ((rgb.g >> 3) << 5) | (rgb.b >> 3);
            else
                c = main->m_palette->FindNearest((unsigned char*)&rgb, 0, 256);
            changed = c != old;
            if (main->m_bpp == 2)
                sprintf(text, "0x%04x", c);
            else
                sprintf(text, "%d", c);
            SetDlgItemTextA(hwnd, editId, text);
            break;
        }
        default: {
            int i;
            for (i = 0; i < 8; i++)
                if (LOWORD(wp) == g_tbEditStyleBits[i].id)
                    goto found;
            return 0;
        found:
            // a style check box: toggle its bit in the hex style field
            char buf[65];
            GetDlgItemTextA(hwnd, 0x2778, buf, 65);
            DWORD style = TBAtoiHex(buf);
            sprintf(buf, "0x%08x", style ^ g_tbEditStyleBits[i].bit);
            SetDlgItemTextA(hwnd, 0x2778, buf);
            changed = true;
            break;
        }
        }
        if (changed) {
            SendMessageA(GetParent(hwnd), PSM_CHANGED, (WPARAM)hwnd, 0);
            g_tbEditDlgChanged = 1;
        }
        return 0;
    }
    }
    return 0;
}

void __fastcall TBHandleKey(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp);   // 0x00437af0

// Subclass proc for the EDIT windows: keys are also passed to the Toolbox key handler, and
// Tab/Enter/Esc are eaten so the control doesn't beep. Focus lost to nowhere goes to the parent.
// FUNCTION: PINBALL 0x00450720
LRESULT CALLBACK TBEditProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp)
{
    switch (msg) {
    case WM_KILLFOCUS:
        if (!wp)
            SetFocus(GetParent(hwnd));
        break;
    case WM_GETDLGCODE:
        return DLGC_WANTALLKEYS;
    case WM_KEYDOWN:
    case WM_KEYUP:
    case WM_CHAR:
        TBHandleKey(hwnd, msg, wp, lp);
        if (wp == VK_TAB || wp == VK_RETURN || wp == VK_ESCAPE)
            return 0;
        break;
    }
    ATOM atom = FindAtomA("ToolboxDefaultEditProc");
    return CallWindowProcA((WNDPROC)GetPropA(hwnd, (LPCSTR)atom), hwnd, msg, wp, lp);
}

char* __fastcall TBStrRChr(const char* s, char c);          // 0x00433340
char* __fastcall TBStrCpy(char* dst, const char* src);      // 0x00433110
char* __fastcall TBStrCat(char* dst, const char* src);      // 0x00433170

// SetCurrentDirectory that also accepts a file path (falls back to "path\..", its directory).
// FUNCTION: PINBALL 0x004508d0
BOOL __fastcall TBSetCurrentDir(const char* path)
{
    BOOL ok = SetCurrentDirectoryA(path);
    if (!ok) {
        if (TBStrRChr(path, '.') > (TBStrRChr(path, '\\'))) {
            char buf[260];
            TBStrCpy(buf, path);
            TBStrCat(buf, "\\..");
            return SetCurrentDirectoryA(buf);
        }
    }
    return ok;
}

extern "C" char* __cdecl _getdcwd(int drive, char* buf, int len);

// Current directory of a drive, given as a letter ('A'..'Z' / 'a'..'z') or a number (1 = A:).
// Returns 0 if out is null or the drive isn't available.
// FUNCTION: PINBALL 0x00450940
int __fastcall TBGetDriveDir(int drive, char* out)
{
    char buf[260];
    if (!out)
        return 0;
    if (drive >= 'A' && drive <= 'Z')
        drive -= '@';
    if (drive >= 'a' && drive <= 'z')
        drive -= '`';
    if (!_getdcwd(drive, buf, 260))
        return 0;
    TBStrCpy(out, buf);
    return 1;
}

// Byte-swaps n 32-bit values in place (big <-> little endian).
// FUNCTION: PINBALL 0x004509b0
void __fastcall TBSwapLongs(unsigned int* p, int n)
{
    if (p && n && n > 0) {
        int k = n;
        do {
            unsigned int v = *p;
            *p++ = (((v & 0xff00) + (v << 16)) << 8) + (((v >> 16) & 0xff) << 8) + (v >> 24);
        } while (--k);
    }
}
