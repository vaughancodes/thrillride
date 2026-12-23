// Hotspot dispatch (TBHotspot, 0x4383c0-0x438a70): once a frame the hotspot list is walked
// from the highest group down, sending each hotspot an event (bit 0 = mouse over it). An
// event result with 0x200 set triggers the hotspot's action; 0x100 means "handled, stop the
// dispatch". The default action posts message 0x2400 (wParam = hotspot id) to the window of
// the hotspot's buffer, which is how button clicks reach the game's window procedure.
// Drawing goes the other way (tail first) so higher groups paint on top.
#include <windows.h>
#include "toolbox/tbbutton.h"
#include "toolbox/tbmsg.h"

// DECOMP: minimal view of TBBuffer (full class: include/pinball/tbbuffer.h).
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
};

extern TBBuffer* g_tbCurBuffer;   // 0x47b120
extern unsigned int g_tbMouseLeft; // 0x48aa00 left button this frame (tbmsg.cpp g_tbButtons[0])
extern TBBuffer* g_tbMouseBuffer;  // 0x48aa0c
extern int g_tbCaptureArg;         // 0x48aa68
void __fastcall TBSetCursor(unsigned int cursor, unsigned int group); // 0x437980

// DECOMP: through TBInput::s_mouse (0x48a9d0), not two int globals: the struct members are
// hoisted out of TBHotspotAtMouse's loop in the original's order (y first).
static inline bool MouseOver(TBHotspot* h)
{
    return g_tbMouseBuffer == h->m_buffer && TBInput::s_mouse.x >= h->x && TBInput::s_mouse.x < h->x + h->w &&
           TBInput::s_mouse.y >= h->y && TBInput::s_mouse.y < h->y + h->h;
}

// Only hotspots with group >= minGroup take part (lets a modal interface block the ones
// below it). The capture hotspot, if any, is served first and always gets the event.
// FUNCTION: PINBALL 0x004383c0
void __fastcall TBHotspotDispatch(unsigned int minGroup)
{
    unsigned int over = 0;
    if (g_tbHotspotNew) {
        for (TBHotspot* n = g_tbHotspots; n; n = n->m_next)
            n->m_flags &= ~TBHS_NEW;
        g_tbHotspotNew = 0;
    }
    TBHotspot* cap = g_tbHotspotCapture;
    TBHotspot* savedCur = g_tbHotspotCurrent;
    int savedRemoved = g_tbHotspotRemoved;
    if (cap) {
        if (MouseOver(cap))
            over = 1;
        if (cap->m_cursor == 0 || cap->m_cursor == (unsigned int)-3)
            TBSetCursor((unsigned int)-4, cap->m_group);    // arrow
        else
            TBSetCursor(cap->m_cursor, cap->m_group);
        g_tbHotspotRemoved = 0;
        g_tbHotspotCurrent = cap;
        if (TBHotspotSend(cap->m_id, over) & 0x100) {
            if (g_tbHotspotCurrent) {
                TBHotspotSendLeave(0, g_tbHotspotCurrent->m_group, g_tbHotspotCurrent->m_group);
                TBHotspotSendUp(0, 0, 0);
            }
            g_tbHotspotCurrent = savedCur;
            g_tbHotspotRemoved = savedRemoved;
            return;
        }
    }
    unsigned int lastId = 0;
    unsigned int lastGroup = 0;
    TBHotspot* h = g_tbHotspots;
    while (h && h->m_group >= minGroup && !(h->m_flags & TBHS_NEW)) {
        if (MouseOver(h))
            over = 1;
        else
            over = 0;
        g_tbHotspotCurrent = h;
        g_tbHotspotRemoved = 0;
        if (h->m_cursor && over && !(h->m_flags & TBHS_DISABLED) &&
            (h->m_group != lastGroup || h->m_id > lastId)) {
            TBSetCursor(h->m_cursor, h->m_group);
            lastGroup = h->m_group;
            lastId = h->m_id;
        }
        if (h != g_tbHotspotCapture && !(h->m_flags & TBHS_DISABLED) &&
            ((over && (g_tbMouseLeft & 6)) || (h->m_flags & TBHS_ALWAYS)) &&   // clicked / double-clicked
            (TBHotspotSend(h->m_id, over) & 0x100)) {
            if (g_tbHotspotCurrent) {
                unsigned int id = g_tbHotspotCurrent->m_id;
                unsigned int group = g_tbHotspotCurrent->m_group;
                TBHotspotSendLeave(id, group, group);
                TBHotspotSendUp(id, group, 0);
            }
            g_tbHotspotCurrent = savedCur;
            g_tbHotspotRemoved = savedRemoved;
            return;
        }
        h = g_tbHotspotCurrent ? g_tbHotspotCurrent->m_next : g_tbHotspots;   // survives removal of h
    }
    g_tbHotspotCurrent = savedCur;
    g_tbHotspotRemoved = savedRemoved;
}

// Sends one event to hotspot id (callback or virtual), then its action if the result asks for
// it and the hotspot wasn't removed meanwhile. Returns the final flags.
// FUNCTION: PINBALL 0x00438620
unsigned int __fastcall TBHotspotSend(unsigned int id, unsigned int flags)
{
    TBHotspot* h = TBHotspotFind(id, 0);
    if (!h)
        return 0;
    h->m_flags &= ~0x1000;
    if (!(h->m_flags & TBHS_NOEVENT)) {
        if (h->m_eventFn)
            flags = h->m_eventFn(h, flags);
        else
            flags = h->OnEvent(flags);
    }
    if ((flags & 0x200) && !g_tbHotspotRemoved) {
        if (h->m_actionFn)
            flags = h->m_actionFn(h->m_id, flags);
        else
            flags = h->OnAction(flags);
    }
    return flags;
}

// FUNCTION: PINBALL 0x00438690
void __fastcall TBHotspotSendLeave(unsigned int id, unsigned int group, unsigned int minGroup)
{
    for (TBHotspot* h = TBHotspotNext(id, group); h && h->m_group >= minGroup;
         h = g_tbHotspotCurrent ? g_tbHotspotCurrent->m_next : g_tbHotspots) {
        g_tbHotspotCurrent = h;
        g_tbHotspotRemoved = 0;
        if (h->m_flags & 0x200)
            TBHotspotSend(h->m_id, 0);
    }
}

// FUNCTION: PINBALL 0x004386e0
void __fastcall TBHotspotSendUp(unsigned int id, unsigned int group, unsigned int minGroup)
{
    for (TBHotspot* h = TBHotspotNext(id, group); h && h->m_group >= minGroup;
         h = g_tbHotspotCurrent ? g_tbHotspotCurrent->m_next : g_tbHotspots) {
        g_tbHotspotCurrent = h;
        g_tbHotspotRemoved = 0;
        if (h->m_flags & 0x1000)
            TBHotspotSend(h->m_id, 0);
    }
}

// Draws dirty hotspots (id = group = 0), one hotspot, or a group. Returns how many were drawn.
// FUNCTION: PINBALL 0x00438730
int __fastcall TBHotspotRedraw(unsigned int id, unsigned int group)
{
    int count = 0;
    TBBuffer* savedBuf = g_tbCurBuffer;
    TBHotspot* savedCur = g_tbHotspotCurrent;
    int savedRemoved = g_tbHotspotRemoved;
    TBHotspot* h = g_tbHotspotTail;
    while (h) {
        g_tbHotspotCurrent = h;
        g_tbHotspotRemoved = 0;
        if ((!id && !group && (h->m_dirty || (h->m_flags & 0x800))) || id == h->m_id ||
            group == h->m_group) {
            if (h->m_dirty)
                h->m_dirty--;
            if (h->m_buffer)
                TBBuffer::SetCurrent(h->m_buffer);
            if (h->m_drawFn)
                h->m_drawFn(h);
            else
                h->Draw();
            count++;
            if (id || h->m_group < group)
                break;
            if (g_tbHotspotRemoved) {
                h = g_tbHotspotCurrent;
                continue;
            }
        }
        h = h->m_prev;
    }
    g_tbHotspotCurrent = savedCur;
    g_tbHotspotRemoved = savedRemoved;
    TBBuffer::SetCurrent(savedBuf);
    return count;
}

// First hotspot after id (or the list head), restricted to group when group != 0.
// FUNCTION: PINBALL 0x00438820
TBHotspot* __fastcall TBHotspotNext(unsigned int id, unsigned int group)
{
    TBHotspot* h;
    if (id)
        h = TBHotspotFind(id, 0);
    else
        h = g_tbHotspots;
    if (!h)
        return 0;
    if (!group) {
        if (id)
            return h->m_next;
        return g_tbHotspots;
    }
    if (id)
        h = h->m_next;
    while (h && h->m_group > group)
        h = h->m_next;
    if (h && h->m_group == group)
        return h;
    return 0;
}

// Threads the hotspots matching group/flags (0 = any) through m_link; returns the first.
// FUNCTION: PINBALL 0x00438880
TBHotspot* __fastcall TBHotspotCollect(TBHotspot* from, unsigned int group, unsigned int flags)
{
    TBHotspot* first = 0;
    TBHotspot* last = 0;
    for (; from; from = from->m_next) {
        if ((!group || from->m_group == group) && (!flags || (from->m_flags & flags))) {
            from->m_link = 0;
            if (last)
                last->m_link = from;
            if (!first)
                first = from;
            last = from;
        }
    }
    return first;
}

// FUNCTION: PINBALL 0x004388d0
TBHotspot* __fastcall TBHotspotAtMouse(TBHotspot* from)
{
    while (from && !MouseOver(from))
        from = from->m_next;
    return from;
}

// Hands mouse capture to hotspot id: the current holder gets event 2 (release), the new one
// event 4 and is expected to set g_tbHotspotCapture itself. Fails if the old holder kept it.
// FUNCTION: PINBALL 0x00438920
bool __fastcall TBHotspotCapture(unsigned int id, int arg)
{
    TBHotspot* cap = g_tbHotspotCapture;
    unsigned int r;
    if (cap) {
        if (!(cap->m_flags & TBHS_NOEVENT)) {
            if (cap->m_eventFn)
                r = cap->m_eventFn(cap, 2);
            else
                r = cap->OnEvent(2);
        }
        if (r & 0x200) {
            if (cap->m_actionFn)
                cap->m_actionFn(cap->m_id, r);
            else
                cap->OnAction(r);
        }
    }
    if (g_tbHotspotCapture)
        return false;
    TBHotspot* h = TBHotspotFind(id, 0);
    g_tbCaptureArg = arg;
    if (h) {
        if (!(h->m_flags & TBHS_NOEVENT)) {
            if (h->m_eventFn)
                r = h->m_eventFn(h, 4);
            else
                r = h->OnEvent(4);
        }
        if (r & 0x200) {
            if (h->m_actionFn)
                h->m_actionFn(h->m_id, r);
            else
                h->OnAction(r);
        }
    }
    return g_tbHotspotCapture != 0;
}

// FUNCTION: PINBALL 0x00438a20
void __fastcall TBHotspotSetCallbacks(unsigned int id, TBHotspotDrawFn draw, TBHotspotEventFn ev,
                                      TBHotspotActionFn act)
{
    TBHotspot* h = TBHotspotFind(id, 0);
    if (h) {
        h->m_drawFn = draw;
        h->m_eventFn = ev;
        h->m_actionFn = act;
    }
}

// FUNCTION: PINBALL 0x00438a50
unsigned int TBHotspot::OnEvent(unsigned int flags)
{
    if (g_tbMouseLeft & 2)       // left button pressed this frame -> action
        flags |= 0x200;
    return flags;
}

// FUNCTION: PINBALL 0x00438a70
unsigned int TBHotspot::OnAction(unsigned int msg)
{
    if (m_buffer && m_buffer->GetHwnd())
        return SendMessageA(m_buffer->GetHwnd(), 0x2400, m_id, msg);
    return msg;
}
