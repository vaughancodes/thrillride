// TBIButton and button focus/navigation helpers (0x43f1a0-0x440600).
// Buttons are hotspots created by a TBInterface from its file; they draw a frame of the
// interface's TBAnim. Keyboard navigation (Tab, arrows, Enter/Esc) moves g_tbFocus between
// hotspots of the same group and warps the mouse onto the new focus.
#include <windows.h>
#include "toolbox/tbinterface.h"
#include "toolbox/tbanim.h"
#include "toolbox/tbfile.h"
#include "toolbox/tbwindow.h"

// Minimal view of TBBuffer (full class: include/pinball/tbbuffer.h).
class TBBuffer {
public:
    virtual ~TBBuffer();
    virtual void Invalidate();
    virtual void Lock();
    virtual void Unlock();
    virtual void RealizePalette();
    virtual void SetPalette();
    virtual void DrawBitmap();
    virtual void FillRect();
    virtual void GetDC();
    virtual void ReleaseDC();
    virtual HWND GetHwnd();                               // 0x28
    static TBBuffer* __fastcall SetCurrent(TBBuffer* b);  // 0x418db0
    void GetClipRect(TBRect* r);                          // 0x41a920
    void SetClipRect(TBRect* r);                          // 0x41aa90
    unsigned int SetFlags(unsigned int f);                // 0x41ae50
    unsigned int ClearFlags(unsigned int f);              // 0x41aed0
    int m_type;
    TBBuffer* m_next;      // +0x08 (circular list from g_tbCurBuffer)
    char m_pad0c[0x3c - 0x0c];
    int m_originX;         // +0x3c
    int m_originY;         // +0x40
};

extern TBBuffer* g_tbCurBuffer;   // 0x47b120
extern int g_tbMouseX;             // 0x48a9d0
extern int g_tbMouseY;             // 0x48a9d4
extern TBBuffer* g_tbMouseSetBuffer; // 0x48a9e8
extern int g_tbMouseSetX;          // 0x48a9f0
extern int g_tbMouseSetY;          // 0x48a9f4
extern int g_tbMouseFake;          // 0x48a9fc
extern unsigned int g_tbMouseLeft; // 0x48aa00
extern TBBuffer* g_tbMouseBuffer;  // 0x48aa0c
extern int g_tbClickTime;          // 0x48aa18
extern TBBuffer* g_tbClickBuffer;  // 0x48aa28
extern int g_tbTime;               // 0x48aa34
extern int g_tbClickX;             // 0x48aa38
extern int g_tbClickY;             // 0x48aa3c
extern int g_tbBitmapError;        // 0x48da98
void __fastcall TBSetMousePos(int x, int y);  // 0x437900

#define TB_CENTER_POS 0x309   // magic x/y for TBButtonMoveMouse: centre of the hotspot

static inline void SyncMouse()
{
    g_tbMouseX = g_tbMouseSetX;
    g_tbMouseY = g_tbMouseSetY;
    g_tbMouseBuffer = g_tbMouseSetBuffer;
}

// Focus a hotspot by id (or TBHS_DEFAULT / TBHS_CANCEL: that button of the focused group, else of
// any group). With notify, the captured hotspot gets a 2, the new one a 4 and the mouse moves onto
// it unless its focus handler returns nonzero. Returns the previously focused id.
// FUNCTION: PINBALL 0x0043f1a0
unsigned int __fastcall TBButtonSetFocus(unsigned int id, bool notify)
{
    unsigned int old = g_tbFocus;
    if (id) {
        TBHotspot* h;
        if (id == TBHS_DEFAULT || id == TBHS_CANCEL) {
            TBHotspot* cur;
            if ((!old || !(cur = TBHotspotFind(old, 0)) ||
                 !(h = TBHotspotCollect(g_tbHotspots, cur->m_group, id))) &&
                !(h = TBHotspotCollect(g_tbHotspots, 0, id)))
                return old;
            id = h->m_id;
        } else {
            h = TBHotspotFind(id, 0);
            if (!h)
                return old;
        }
        if (notify) {
            if (g_tbHotspotCapture && g_tbHotspotCapture->m_id != id)
                TBHotspotSend(g_tbHotspotCapture->m_id, 2);
            bool move;
            if (h->m_focusFn)
                move = h->m_focusFn(h, 4) == 0;
            else
                move = h->OnFocus(4) == 0;
            if (move) {
                TBButtonMoveMouse(h->m_id, TB_CENTER_POS, TB_CENTER_POS);
                TBHotspotSend(id, 4);
            }
        }
        g_tbFocus = id;
    }
    return old;
}

// Put the mouse at x,y inside hotspot `id` (TB_CENTER_POS = centre); converts through the
// buffer origin and the window's client area to screen coordinates.
// FUNCTION: PINBALL 0x0043f280
void __fastcall TBButtonMoveMouse(unsigned int id, int x, int y)
{
    POINT pt;
    TBHotspot* h = TBHotspotFind(id, 0);
    if (h) {
        if (x == TB_CENTER_POS)
            pt.x = h->w / 2 + h->x;
        else
            pt.x = h->x + x;
        if (y == TB_CENTER_POS)
            pt.y = h->h / 2 + h->y;
        else
            pt.y = h->y + y;
        if (h->m_buffer) {
            pt.x -= h->m_buffer->m_originX;
            pt.y -= h->m_buffer->m_originY;
        }
        if (h->m_buffer && h->m_buffer->GetHwnd())
            ClientToScreen(h->m_buffer->GetHwnd(), &pt);
        TBSetMousePos(pt.x, pt.y);
        SyncMouse();
    }
}

// Keyboard navigation. key: VK_RETURN, VK_ESCAPE, VK_TAB, arrows, or 1 = act on the focused one.
// flags: 0x800 focus the tab stop under the mouse, 0x1000 focus the captured hotspot,
// 0x2000/0x20000 find a tab stop in the active window (0x20000: the window under the mouse),
// 0x4000 really set focus (and move the mouse), 0x8000/0x10000 fake a click (buttons 2 / 2+4);
// 0x100/0x200/0x400/4 are passed to NextTab/Nearest.
// FUNCTION: PINBALL 0x0043f360
void __fastcall TBButtonKey(int key, unsigned int flags)
{
    unsigned int target = 0;
    unsigned int group;
    TBHotspot* h = TBHotspotAtMouse(g_tbHotspots);
    if (h)
        group = h->m_group;
    else
        group = 0;
    for (; h; h = TBHotspotAtMouse(h->m_next)) {
        if (h->m_group != group) {
            h = 0;
            break;
        }
        if ((h->m_flags & 0x8c) == 0x80) {
            if (h && (flags & 0x800))
                g_tbFocus = h->m_id;
            break;
        }
    }
    if ((flags & 0x1000) && g_tbHotspotCapture && (g_tbHotspotCapture->m_flags & 0x80))
        g_tbFocus = g_tbHotspotCapture->m_id;
    if (flags & 0x22000) {
        HWND wnd = GetActiveWindow();
        if ((flags & 0x20000) && g_tbMouseBuffer)
            wnd = g_tbMouseBuffer->GetHwnd();
        if (wnd == TBWindow::s_parent)
            wnd = GetWindow(wnd, GW_CHILD);
        TBHotspot* found = 0;
        if (wnd) {
            while (1) {
                if (found)
                    break;
                bool visible = IsWindowVisible(wnd) != 0;
                TBBuffer* b = g_tbCurBuffer;
                if (b) {
                    while (1) {
                        if (found)
                            break;
                        if (b->GetHwnd() == wnd && visible) {
                            for (found = g_tbHotspots;
                                 found && (found->m_buffer != b || (found->m_flags & 0x8c) != 0x80);
                                 found = found->m_next)
                                ;
                        }
                        b = b->m_next;
                        if (b == g_tbCurBuffer || !b)
                            break;
                    }
                }
                wnd = GetWindow(wnd, GW_HWNDNEXT);
                if (!wnd)
                    break;
            }
            if (found) {
                if (!TBHotspotFind(g_tbFocus, 0) ||
                    found->m_buffer != TBHotspotFind(g_tbFocus, 0)->m_buffer) {
                    TBHotspot* t = TBHotspotCollect(g_tbHotspots, found->m_group, TBHS_DEFAULT);
                    if (!t && !(t = TBButtonTabList(found->m_group)))
                        t = found;
                    h = t;
                    g_tbFocus = h->m_id;
                }
            }
        }
    }
    if (TBHotspotFind(g_tbFocus, 0))
        group = TBHotspotFind(g_tbFocus, 0)->m_group;
    else if (!group && g_tbHotspots)
        group = g_tbHotspots->m_group;
    switch (key) {
    case 0xd:
        if (!h && !(h = TBHotspotCollect(g_tbHotspots, group, TBHS_DEFAULT)))
            goto done;
        target = h->m_id;
        break;
    case 0x1b:
        h = TBHotspotCollect(g_tbHotspots, group, TBHS_CANCEL);
        if (!h)
            goto done;
        target = h->m_id;
        break;
    case 9:
        target = TBButtonNextTab(group, flags);
        break;
    case 0x26:
        target = TBButtonNearest(group, 0, -1, flags);
        break;
    case 0x28:
        target = TBButtonNearest(group, 0, 1, flags);
        break;
    case 0x25:
        target = TBButtonNearest(group, -1, 0, flags);
        break;
    case 0x27:
        target = TBButtonNearest(group, 1, 0, flags);
        break;
    case 1:
        target = g_tbFocus;
        break;
    default:
        goto done;
    }
    if (target && (flags & 0x4000)) {
        TBButtonSetFocus(target, true);
        SyncMouse();
    }
done:
    if (flags & 0x18000) {
        g_tbMouseLeft |= 2;
        if (flags & 0x10000)
            g_tbMouseLeft |= 4;
        g_tbClickX = g_tbMouseX;
        g_tbClickY = g_tbMouseY;
        g_tbClickBuffer = g_tbMouseBuffer;
        g_tbClickTime = g_tbTime;
        g_tbMouseFake = 1;
    }
    if (target)
        g_tbFocus = target;
}

// Build a list (through m_link) of tab stops in `group` (0 = all), sorted by group, tab order, id.
// FUNCTION: PINBALL 0x0043f720
TBHotspot* __fastcall TBButtonTabList(unsigned int group)
{
    TBHotspot* head = 0;
    for (TBHotspot* h = g_tbHotspots; h; h = h->m_next) {
        if ((!group || h->m_group == group) && (h->m_flags & TBHS_TABSTOP)) {
            TBHotspot* prev = 0;
            TBHotspot* p;
            for (p = head; p; p = p->m_link) {
                if (h->m_group < p->m_group)
                    break;
                if (h->m_group == p->m_group) {
                    if (h->m_tabOrder < p->m_tabOrder)
                        break;
                    if (h->m_tabOrder == p->m_tabOrder && h->m_id < p->m_id)
                        break;
                }
                prev = p;
            }
            h->m_link = p;
            if (prev)
                prev->m_link = h;
            else
                head = h;
        }
    }
    return head;
}

// DECOMP: a macro, not an inline function: an inlined function returning a `&&` value, called in a
// loop, makes 8447 thread that loop's re-tests of (flags & 4) away, which the original keeps
// (compiler_rules.md "Wave 31 – known-value propagation / jump threading", L2/L3).
#define SAME_WINDOW(h) \
    ((h)->m_buffer && g_tbMouseBuffer && (h)->m_buffer->GetHwnd() == g_tbMouseBuffer->GetHwnd())

// Next (flags 4: previous) enabled tab stop after the focused one. flags: 0x100 any group,
// 0x200 same tab order only, 0x400 wrap around, 0x20000 same window as the mouse. 0 = none.
// FUNCTION: PINBALL 0x0043f7a0
unsigned int __fastcall TBButtonNextTab(unsigned int group, unsigned int flags)
{
    // DECOMP: the original loads g_tbFocus at entry, before the group test (named copy).
    unsigned int focus = g_tbFocus;
    if (flags & 0x100)
        group = 0;
    else if (!group)
        return 0;
    TBHotspot* cur = TBHotspotFind(focus, 0);
    TBHotspot* list = TBButtonTabList(group);
    if (!list)
        return 0;
    if (!list->m_link)
        return list->m_id;
    // Find the focused button in the tab list (or the next one in hotspot order that is).
    while (cur) {
        TBHotspot* p;
        for (p = list; p; p = p->m_link)
            if (p == cur)
                break;
        if (p)
            break;
        TBHotspot* n = cur->m_next;
        if (!(flags & 0x100) && n && n->m_group != cur->m_group)
            n = 0;
        cur = n;
    }
    if (!cur && !(flags & 0x400))
        return 0;
    // Two loops on the invariant (flags & 4); the original re-tests it at each loop end (kept
    // because nothing in the function triggers 8447's jump threading, see SAME_WINDOW).
    TBHotspot* h = cur;
    while (!(flags & 4)) {
        if (!h || !(h = h->m_link)) {
            if (!(flags & 0x400))
                return 0;
            // wrap once: clearing the list makes the second wrap fail
            h = list;
            list = 0;
            if (!h)
                return 0;
        }
        if (h == cur)
            return 0;
        if ((h->m_flags & TBHS_DISABLED) ||
            ((flags & 0x200) && (!cur || h->m_tabOrder != cur->m_tabOrder)))
            continue;
        if (!(flags & 0x20000) || SAME_WINDOW(h))
            return h->m_id;
    }
    bool wrapped = false;
    TBHotspot* stop = cur;
    while (flags & 4) {
        if (stop == list) {
            if (!(flags & 0x400) || wrapped)
                return 0;
            stop = 0;
            wrapped = true;
        }
        TBHotspot* p = list;
        while (p->m_link != stop)
            p = p->m_link;
        stop = p;
        if (p == cur)
            return 0;
        if ((p->m_flags & TBHS_DISABLED) ||
            ((flags & 0x200) && (!cur || p->m_tabOrder != cur->m_tabOrder)))
            continue;
        if (!(flags & 0x20000) || SAME_WINDOW(p))
            return p->m_id;
    }
    return 0;
}

// Nearest enabled tab stop in direction (dx, dy) from the focused one's centre. Distance is along
// the axis, plus the squared offset across it when the target doesn't overlap the centre line.
// DECOMP: the centre is a struct local (its fields get the last stack slots), h->x is read
// directly (an hx local flips the operand order of h->x + h->w).
// FUNCTION: PINBALL 0x0043f9b0
unsigned int __fastcall TBButtonNearest(unsigned int group, int dx, int dy, unsigned int flags)
{
    unsigned int g = group;
    unsigned int focus = g_tbFocus;
    if (flags & 0x100)
        g = 0;
    else if (!group)
        return 0;
    TBHotspot* cur = TBHotspotFind(focus, 0);
    if (!cur)
        return 0;
    struct { int x, y; } c;
    c.x = cur->w / 2 + cur->x;
    TBHotspot* best = 0;
    c.y = cur->h / 2 + cur->y;
    unsigned int bestDist = 0xffffffff;
    for (TBHotspot* h = g_tbHotspots; h; h = h->m_next) {
        if (h != cur && (h->m_flags & TBHS_TABSTOP) && !(h->m_flags & TBHS_DISABLED) &&
            (!g || h->m_group == cur->m_group) &&
            (h->m_group == cur->m_group || h->m_buffer == cur->m_buffer) &&
            (!(flags & 0x200) || h->m_tabOrder == cur->m_tabOrder)) {
            int hcx = h->w / 2 + h->x;
            int hy = h->h / 2 + h->y;
            unsigned int d;
            if (dx)
                d = (hcx - c.x) * dx;
            else
                d = (hy - c.y) * dy;
            if (!d) {
                if (dx)
                    d = (hy - c.y) * dx;
                else
                    d = (hcx - c.x) * dy;
            }
            if ((int)d >= 0) {
                if (dy && (h->x > c.x || h->x + h->w < c.x))
                    d += (hcx - c.x) * (hcx - c.x);
                else if (dx && (h->y > c.y || h->y + h->h < c.y))
                    d += (hy - c.y) * (hy - c.y);
                if (d < bestDist) {
                    bestDist = d;
                    best = h;
                }
            }
        }
    }
    return best ? best->m_id : 0;
}

// Read a button record from the interface file. The layout depends on g_tbInterfaceVersion:
// >= 2004 4-byte id, >= 2002 tab order, 0x44f..1999 two pad bytes, >= 0x44e image offset,
// >= 2000 start-on-last-frame, >= 2005 four colours.
// DECOMP: only the m_frame sum and the colour loop regs differ. Replacing `m_dirty = 1` by a store
// of 1 to any field the file branch overwrites later (x, y, m_tabOrder) makes the rest of the
// function identical (equiv 0.982), so the original 0x34 store is probably spelled another way.
// FUNCTION: PINBALL 0x0043fb90
TBIButton::TBIButton(TBInterface* itf, int type, TBFile* file)
{
    memset(&m_interface, 0, 13 * sizeof(int));
    m_interface = itf;
    m_type = type;
    m_dirty = 1;
    m_cursor = 0;
    m_drawnFrame = -1;
    // The early return (duplicated m_flags store) gives the original's register choice at the end.
    if (!file) {
        m_flags |= TBHS_BUTTON;
        return;
    }
    unsigned int v;
    unsigned int id;
    if (g_tbInterfaceVersion >= 2004) {
        file->Read(&v, 4);
        id = v;
    } else {
        file->Read(&v, 2);
        id = v & 0xffff;
    }
    m_id = id;
    file->Read(&v, 4);
    m_flags = v;
    file->Read(&v, 2);
    m_cursor = (short)v;
    file->Read(&v, 2);
    x = (short)v;
    file->Read(&v, 2);
    y = (short)v;
    file->Read(&v, 2);
    w = v & 0xffff;
    file->Read(&v, 2);
    h = v & 0xffff;
    if (g_tbInterfaceVersion >= 2002) {
        file->Read(&v, 2);
        m_tabOrder = v & 0xffff;
    }
    if (m_cursor == 0)
        m_cursor = 0;
    if (g_tbInterfaceVersion >= 0x44f && g_tbInterfaceVersion < 2000)
        file->Seek(2, 1);
    TBAnim* anim = itf->m_anim;
    file->Read(&v, 2);
    m_anim = v & 0xffff;
    m_firstFrame = anim ? anim->FindSequence(v & 0xffff) : 0;
    m_numFrames = anim ? anim->SequenceLength(m_anim) : 0;
    if (g_tbInterfaceVersion >= 0x44e) {
        file->Read(&v, 2);
        m_imageX = (short)v;
        file->Read(&v, 2);
        m_imageY = (short)v;
    } else {
        m_imageX = -x;
        m_imageY = -y;
    }
    if (g_tbInterfaceVersion >= 2000) {
        file->Read(&v, 2);
        m_state = (short)v;
    }
    m_frame = m_firstFrame + (m_state ? m_numFrames - 1 : 0);
    if (g_tbInterfaceVersion >= 2005) {
        for (int i = 0; i < 4; i++) {
            file->Read(&v, 2);
            m_colors[i] = (short)v;
        }
    }
    m_flags |= TBHS_BUTTON;
}

// FUNCTION: PINBALL 0x0043fe00
TBIButton* __fastcall TBButtonFind(unsigned int id)
{
    TBHotspot* h = TBHotspotFind(id, 0);
    if (!h || !(h->m_flags & TBHS_BUTTON))
        h = 0;
    return (TBIButton*)h;
}

// FUNCTION: PINBALL 0x0043fe20
void TBIButton::Draw()
{
    if (!(m_flags & TBHS_HIDDEN)) {
        if (m_flags & TBHS_ANIMATED) {
            if (!m_interface || !m_interface->m_anim || m_drawnFrame != -1)
                TBButtonRedraw(m_id);
            m_drawnFrame = -1;
        }
        TBBuffer* buf = m_buffer;
        if (buf && m_interface && m_interface->m_anim) {
            unsigned int old;
            if (m_flags & TBHS_DISABLED)
                old = buf->SetFlags(4);   // 4 = checkerboard blit: disabled buttons draw dithered
            else
                old = buf->ClearFlags(4);
            unsigned int frame = m_frame;
            if (frame || m_anim) {
                int dy = m_imageY + y;
                int dx = m_imageX + x;
                TBAnim* anim = m_interface->m_anim;
                TBBuffer* target = m_buffer;
                if (anim) {
                    TBBuffer* prev = TBBuffer::SetCurrent(target);
                    anim->Draw(frame, dx, dy, 0);
                    TBBuffer::SetCurrent(prev);
                }
                m_drawnFrame = m_frame;
            }
            m_buffer->ClearFlags(4);
            m_buffer->SetFlags(old);
        }
    }
}

// Per-tick event: steps animated buttons through their sequence (wrapping).
// FUNCTION: PINBALL 0x0043ff10
unsigned int TBIButton::OnEvent(unsigned int flags)
{
    if ((flags & 1) && (g_tbMouseLeft & 6))
        flags |= 0x300;
    if (m_numFrames > 1) {
        if (++m_frame >= m_numFrames + m_firstFrame)
            m_frame = m_firstFrame;
        m_dirty++;
    }
    return flags;
}

// Tell the owning window (or the parent window) about the button: message 0x2400, wParam = id.
// FUNCTION: PINBALL 0x0043ff50
unsigned int TBIButton::OnAction(unsigned int msg)
{
    if (m_buffer && m_buffer->GetHwnd())
        return SendMessageA(m_buffer->GetHwnd(), 0x2400, m_id, msg);
    if (TBWindow::s_parent)
        return SendMessageA(TBWindow::s_parent, 0x2400, m_id, msg);
    return msg;
}

// FUNCTION: PINBALL 0x0043ffb0
bool TBIButton::Save(TBFile* file)
{
    {
        unsigned int v = m_id;
        file->Write(&v, 4);
    }
    {
        unsigned int v = m_flags;
        file->Write(&v, 4);
    }
    {
        short s;
        s = (short)m_cursor;
        file->Write(&s, 2);
        s = (short)x;
        file->Write(&s, 2);
        s = (short)y;
        file->Write(&s, 2);
        s = (short)w;
        file->Write(&s, 2);
        s = (short)h;
        file->Write(&s, 2);
        s = (short)m_tabOrder;
        file->Write(&s, 2);
        s = (short)m_anim;
        file->Write(&s, 2);
        s = (short)m_imageX;
        file->Write(&s, 2);
        s = (short)m_imageY;
        file->Write(&s, 2);
        s = (short)m_state;
        file->Write(&s, 2);
        for (int i = 0; i < 4; i++) {
            s = (short)m_colors[i];
            file->Write(&s, 2);
        }
    }
    return g_tbBitmapError != 4;
}

// FUNCTION: PINBALL 0x00440100
void __fastcall TBButtonRedraw(unsigned int id)
{
    TBIButton* b = TBButtonFind(id);
    if (b && b->m_buffer)
        TBButtonRedrawGroup(id, b->m_group);
}

// Redraw the rect the button last drew into, with every hotspot above it that overlaps.
// FUNCTION: PINBALL 0x00440120
void __fastcall TBButtonRedrawGroup(unsigned int id, unsigned int group)
{
    TBIButton* b = TBButtonFind(id);
    if (b && b->m_buffer) {
        unsigned int saved = b->m_frame;
        if (b->m_drawnFrame != -1)
            b->m_frame = b->m_drawnFrame;
        TBRect r;
        TBButtonGetRect(id, &r);
        b->m_frame = saved;
        TBButtonRedrawRect(id, &r, group);
    }
}

// Clips c to clip (x/y raised to clip's, w/h cut at its right/bottom edge).
// DECOMP: an inline helper; the same code written in the caller evaluates the sums in another order.
static inline void TBClipTo(TBRect* c, TBRect* clip)
{
        if (clip->x > c->x) {
            c->w += c->x - clip->x;
            c->x = clip->x;
        }
        if (clip->w + clip->x < c->w + c->x)
            c->w = clip->w - c->x + clip->x;
        if (clip->y > c->y) {
            c->h += c->y - clip->y;
            c->y = clip->y;
        }
        if (clip->h + clip->y < c->h + c->y)
            c->h = clip->h - c->y + clip->y;
}

// Redraw r (clipped to the buffer clip): walks the hotspot list from the tail back to the button
// and draws the overlapping ones in the same buffer and group.
// FUNCTION: PINBALL 0x00440180
void __fastcall TBButtonRedrawRect(unsigned int id, TBRect* r, unsigned int group)
{
    TBIButton* b = TBButtonFind(id);
    if (b && b->m_buffer) {
        TBRect clip;
        // DECOMP: the original re-reads m_buffer after the clip zero stores (no CSE with the test);
        // only a volatile read reproduces that so far (natural shape unknown, see BRIEF wave 15).
        (*(TBBuffer* volatile*)&b->m_buffer)->GetClipRect(&clip);
        TBRect c = *r;
        TBClipTo(&c, &clip);
        if (c.w > 0 && c.h > 0) {
            b->m_buffer->SetClipRect(&c);
            TBBuffer* prev = TBBuffer::SetCurrent(b->m_buffer);
            for (TBHotspot* h = g_tbHotspotTail; h && h != b; h = h->m_prev) {
                if ((!group || h->m_group == b->m_group || h->m_group == group) &&
                    h->m_buffer == b->m_buffer && h->x < c.w + c.x && h->w + h->x >= c.x &&
                    h->y < c.h + c.y && h->h + h->y >= c.y) {
                    if (h->m_drawFn)
                        h->m_drawFn(h);
                    else
                        h->Draw();
                }
            }
            b->m_buffer->SetClipRect(&clip);
            TBBuffer::SetCurrent(prev);
        }
    }
}

// Screen rect of a button: its hotspot rect, or the current animation frame's rect if it has one.
// FUNCTION: PINBALL 0x00440310
bool __fastcall TBButtonGetRect(unsigned int id, TBRect* r)
{
    TBIButton* b = TBButtonFind(id);
    if (!b)
        return false;
    *r = *b;
    if (!b->m_interface)
        return false;
    if (b->m_anim && b->m_interface->m_anim) {
        r->h = 0;
        r->w = 0;
        r->y = 0;
        r->x = 0;
        b->m_interface->m_anim->GetFrameRect(b->m_frame, (int*)r);
        r->x += b->m_imageX + b->x;
        r->y += b->m_imageY + b->y;
    }
    return true;
}

// FUNCTION: PINBALL 0x004403a0
void TBIButton::Move(int dx, int dy, bool keepImage)
{
    x += dx;
    y += dy;
    if (!keepImage) {
        m_imageX -= dx;
        m_imageY -= dy;
    }
}

// FUNCTION: PINBALL 0x004403e0
void TBIButton::Resize(int dw, int dh, bool keepImage)
{
    w += dw;
    h += dh;
}

// FUNCTION: PINBALL 0x00440400
bool TBIButton::GetFrameRect(unsigned int frame, TBRect* r)
{
    if (!frame)
        frame = m_firstFrame;
    if (!r)
        r = this;
    if (m_interface && m_interface->m_anim)
        return m_interface->m_anim->GetFrameRect(frame, (int*)r);
}

// Empty virtual slot 8, Enable (inline in tbbutton.h; ICF-folded `ret 4`).
// FUNCTION: PINBALL 0x00440440
// SYMBOL: ?Enable@TBIButton@@UAEXH@Z

// FUNCTION: PINBALL 0x00440450
int TBIButton::GetColor(int i)
{
    if (i >= 0 && i < 4) {
        int c = m_colors[i];
        if (!c) {
            if (!m_interface || !(c = m_interface->m_colors[i]))
                c = g_tbButtonColors[i];
        }
        return c == -1 ? 0 : c;
    }
    return 0;
}

// FUNCTION: PINBALL 0x00440490
TBAnim* __fastcall TBButtonGetAnim(unsigned int id)
{
    TBIButton* b = TBButtonFind(id);
    if (b && b->m_interface)
        return b->m_interface->m_anim;
    return 0;
}

// Set the frame relative to the button's sequence; returns the old relative frame.
// FUNCTION: PINBALL 0x004404b0
int __fastcall TBButtonSetFrame(unsigned int id, int frame)
{
    int old = 0;
    TBIButton* b = TBButtonFind(id);
    if (b && b->m_interface && b->m_interface->m_anim) {
        old = b->m_frame - b->m_firstFrame;
        unsigned int f = b->m_firstFrame + frame;
        if (b->m_frame != f) {
            b->m_frame = f;
            b->m_dirty = 1;
        }
    }
    return old;
}

// Types 1-3 and 5-7 are fixed styles (and become type 0xc); other types read the style from the
// file. Styles with 0x18 get TBHS_ALWAYS so they see events without the mouse over them.
// FUNCTION: PINBALL 0x00440500
// DECOMP: one `m_type = 0xc` after the switch (the compiler copies it into each case after register
// allocation); six source copies give `this` six refs and swap it with &m_push (esi/edi).
TBIPushButton::TBIPushButton(TBInterface* itf, int type, TBFile* file) : TBIButton(itf, type, file)
{
    memset(&m_push, 0, sizeof(m_push));
    m_push.style = 0x48;
    switch (type) {
    case 1:
        m_push.style = 0;
        break;
    case 2:
        m_push.style = 0x18;
        break;
    case 3:
        m_push.style = 1;
        break;
    default:
        if (file) {
            unsigned int v;
            file->Read(&v, 4);
            file->Read(&v, 4);
            m_push.style = v;
        }
        goto done;
    case 5:
        m_push.style = 0x20;
        break;
    case 6:
        m_push.style = 8;
        break;
    case 7:
        m_push.style = 9;
        break;
    }
    m_type = 0xc;
done:
    if (m_push.style & 0x18)
        m_flags |= TBHS_ALWAYS;
}

// FUNCTION: PINBALL 0x00440600
// SYMBOL: ??_GTBIButton@@UAEPAXI@Z
