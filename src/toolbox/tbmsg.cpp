// Toolbox input and UI plumbing:
//  - string lookup by global id across all loaded TBText tables (TBStrings);
//  - mouse/keyboard state (TBInput). The window procs feed every input message to
//    OnMessage, which writes the "live" globals; Update() is called once per frame to
//    snapshot them, so game code sees a stable state for the whole frame;
//  - the cursor arbitration used by hotspots (SetCursor);
//  - the global hotspot list (TBHotspotAdd/Remove/Find and flag helpers).
#include "toolbox/tbmsg.h"
#include "toolbox/tbwindow.h"
#include "toolbox/tbextern.h"
#include "toolbox/tbbutton.h"

extern HINSTANCE g_tbInstance;          // 0x489da0
extern TBBufferView* g_tbCurBuffer;     // 0x47b120

TBStringTable* g_tbStringTables;        // 0x48a5c4
char g_tbStringBuf[1024];               // 0x48a5c8, Get() result for resource-module strings

// Input state. "live" values are written by the message handler, Update() snapshots them.
TBBufferView* g_tbFrameMouseBuf;        // 0x48aa0c
TBBufferView* g_tbLiveMouseBuf;         // 0x48a9e8
TBBufferView* g_tbClickBuf;             // 0x48aa28
int g_tbLiveClick;                      // 0x48a9dc
int g_tbClick;                          // 0x48a9fc
unsigned int g_tbLiveButtons[3];        // 0x48aa4c (1 down, 2 pressed, 4 double, 8 held)
unsigned int g_tbButtons[3];            // 0x48aa00
int g_tbLiveShift;                      // 0x48a9f8 (1 ctrl, 2 alt, 4 shift, 8 ralt, 0x10 repeat)
int g_tbShift;                          // 0x48aa2c
int g_tbLiveKey;                        // 0x48a9e4 (vk << 8 | char)
int g_tbChar;                           // 0x48aa24
int g_tbKey;                            // 0x48aa14
bool g_tbAnyInput;                      // 0x48aa10
int g_tbLiveTime;                       // 0x48aa40
int g_tbTime;                           // 0x48aa34
int g_tbClickTime;                      // 0x48aa18
void (*g_tbInputHook)();                // 0x48aa20
void (*g_tbInputHook2)();               // 0x48aa30
unsigned int g_tbCursorId;              // 0x48a9e0
unsigned int g_tbCursorPrio;            // 0x48aa48
unsigned int g_tbCurCursor;             // 0x48aa1c
HCURSOR g_tbUserCursor;                 // 0x48aa44
HWND g_tbDialog;                        // 0x489b10

// FUNCTION: PINBALL 0x004373c0
int __fastcall TBStrings::Remove(unsigned int id)
{
    TBStringTable* t = Find(id);
    if (t && t->Remove())
        return 1;
    return 0;
}

// Table holding string id: text tables cover [m_first, m_first + m_count), resource
// modules a fixed block of 10000 ids.
// FUNCTION: PINBALL 0x004373e0
TBStringTable* __fastcall TBStrings::Find(unsigned int id)
{
    TBStringTable* t;
    for (t = g_tbStringTables; t; t = t->m_next) {
        if (id >= t->m_first) {
            if (id < t->m_first + t->m_count)
                break;
            if (t->m_module && id < t->m_first + 10000)
                break;
        }
    }
    return t;
}

// FUNCTION: PINBALL 0x00437420
int __fastcall TBStrings::GetCount(unsigned int id)
{
    TBStringTable* t = Find(id);
    if (!t)
        return 0;
    if (t->m_module)
        return 10000;
    return t->m_count;
}

// Module strings are copied to a static buffer with "\r"/"\n" turned into newlines (text
// tables were converted at load); NULL if not found.
// FUNCTION: PINBALL 0x00437440
char* __fastcall TBStrings::Get(unsigned int id)
{
    char buf[1024];
    TBStringTable* t = Find(id);
    if (!t)
        return 0;
    if (t->m_module) {
        if (!LoadStringA(t->m_module, id, buf, sizeof(buf)))
            return 0;
        char* s = buf;
        char* d = g_tbStringBuf;
        while (*s) {
            // DECOMP: the escape letter itself is not skipped, so "\\n" gives a newline
            // followed by 'n' (as in the original).
            // DECOMP: the copy is written in both arms (tail-merged by the compiler); one shared
            // copy after the if gives the char a single web and the registers rotate.
            if (*s == '\\') {
                s++;
                if (*s == 'r' || *s == 'n') {
                    *d++ = '\n';
                    continue;
                }
                *d++ = *s++;
            } else
                *d++ = *s++;
        }
        *d = 0;
        return g_tbStringBuf;
    }
    return t->m_strings[id - t->m_first];
}

// FUNCTION: PINBALL 0x004374e0
// SYMBOL: _$E20
// FUNCTION: PINBALL 0x004374f0
// SYMBOL: _$E16
// FUNCTION: PINBALL 0x00437500
// SYMBOL: _$E19
// FUNCTION: PINBALL 0x00437510
// SYMBOL: _$E17
TBPoint TBInput::s_liveMouse;
// FUNCTION: PINBALL 0x00437530
// SYMBOL: _$E25
// FUNCTION: PINBALL 0x00437540
// SYMBOL: _$E22
// FUNCTION: PINBALL 0x00437550
// SYMBOL: _$E24
// FUNCTION: PINBALL 0x00437560
// SYMBOL: _$E23
TBPoint TBInput::s_mouse;
// FUNCTION: PINBALL 0x00437580
// SYMBOL: _$E30
// FUNCTION: PINBALL 0x00437590
// SYMBOL: _$E27
// FUNCTION: PINBALL 0x004375a0
// SYMBOL: _$E29
// FUNCTION: PINBALL 0x004375b0
// SYMBOL: _$E28
TBPoint TBInput::s_clickMouse;

// Per-frame snapshot of the live input. Buttons: "pressed"/"double" (2/4) only last one frame;
// a button still down becomes "held" (8). Keys and clicks are consumed.
// FUNCTION: PINBALL 0x004375d0
void TBInput::Update()
{
    s_mouse = s_liveMouse;
    g_tbTime = g_tbLiveTime;
    g_tbFrameMouseBuf = g_tbLiveMouseBuf;
    g_tbLiveTime = 0;
    g_tbClick = g_tbLiveClick;
    g_tbLiveClick = 0;
    for (int i = 0; i < 3; i++) {
        g_tbButtons[i] = g_tbLiveButtons[i];
        g_tbLiveButtons[i] &= 9;
        if (g_tbLiveButtons[i])
            g_tbLiveButtons[i] |= 8;
    }
    g_tbShift = g_tbLiveShift;
    g_tbLiveShift &= ~0x10;
    g_tbChar = g_tbLiveKey & 0xff;
    g_tbLiveShift &= ~0x10;
    g_tbKey = g_tbLiveKey >> 8;
    g_tbLiveKey = 0;
    if (g_tbButtons[0] || g_tbButtons[1] || g_tbButtons[2] || g_tbChar || g_tbKey)
        g_tbAnyInput = true;
    else
        g_tbAnyInput = false;
    if (g_tbInputHook)
        g_tbInputHook();
    if (g_tbInputHook2)
        g_tbInputHook2();
}

// FUNCTION: PINBALL 0x004376c0
void TBInput::Reset()
{
    g_tbLiveKey = 0;
    g_tbLiveShift = 0;
    g_tbLiveButtons[0] = 0;
    g_tbLiveButtons[1] = 0;
    g_tbLiveButtons[2] = 0;
}

// This frame's mouse position in buf's coordinates (buffer origin + window client), converting
// through screen coordinates when the mouse is over a different buffer/window.
// FUNCTION: PINBALL 0x004376e0
void __fastcall TBInput::GetMouse(TBBufferView* buf, int* x, int* y)
{
    POINT pt;
    pt.x = s_mouse.x;
    pt.y = s_mouse.y;
    if (g_tbFrameMouseBuf != buf) {
        if (g_tbFrameMouseBuf) {
            pt.x = s_mouse.x - g_tbFrameMouseBuf->m_originX;
            pt.y = s_mouse.y - g_tbFrameMouseBuf->m_originY;
            if (!g_tbFrameMouseBuf->GetWindow())
                goto done;
        }
        if (!buf || buf->GetWindow()) {
            HWND from = 0;
            if (g_tbFrameMouseBuf)
                from = g_tbFrameMouseBuf->GetWindow();
            if (!from)
                from = TBWindow::s_parent;
            ClientToScreen(from, &pt);
            ScreenToClient(buf ? buf->GetWindow() : 0, &pt);
        }
    done:
        if (buf) {
            pt.x += buf->m_originX;
            pt.y += buf->m_originY;
        }
    }
    *x = pt.x;
    *y = pt.y;
}

// Called when a buffer goes away: stored positions relative to it are turned back into screen
// coordinates and the buffer pointers cleared.
// FUNCTION: PINBALL 0x004377d0
void __fastcall TBInput::Forget(TBBufferView* buf)
{
    if (!buf)
        return;
    if (g_tbFrameMouseBuf == buf) {
        s_mouse.x -= g_tbFrameMouseBuf->m_originX;
        s_mouse.y -= g_tbFrameMouseBuf->m_originY;
        if (g_tbFrameMouseBuf->GetWindow())
            ClientToScreen(g_tbFrameMouseBuf->GetWindow(), (POINT*)&s_mouse);
        g_tbFrameMouseBuf = 0;
    }
    if (g_tbLiveMouseBuf == buf) {
        s_liveMouse.x -= g_tbLiveMouseBuf->m_originX;
        s_liveMouse.y -= g_tbLiveMouseBuf->m_originY;
        if (g_tbLiveMouseBuf->GetWindow())
            ClientToScreen(g_tbLiveMouseBuf->GetWindow(), (POINT*)&s_liveMouse);
        g_tbLiveMouseBuf = 0;
    }
    if (g_tbClickBuf == buf) {
        s_clickMouse.x -= g_tbClickBuf->m_originX;
        s_clickMouse.y -= g_tbClickBuf->m_originY;
        if (g_tbClickBuf->GetWindow())
            ClientToScreen(g_tbClickBuf->GetWindow(), (POINT*)&s_clickMouse);
        g_tbClickBuf = 0;
    }
}

// FUNCTION: PINBALL 0x004378e0
TBBufferView* __fastcall TBInput::GetLiveMouse(int* x, int* y)
{
    if (x)
        *x = s_liveMouse.x;
    if (y)
        *y = s_liveMouse.y;
    return g_tbLiveMouseBuf;
}

// FUNCTION: PINBALL 0x00437900
bool __fastcall TBInput::SetMouse(int x, int y)
{
    bool ok = SetCursorPos(x, y) != 0;
    if (ok) {
        POINT pt;
        pt.x = x;
        pt.y = y;
        if (TBWindow::s_parent)
            ScreenToClient(TBWindow::s_parent, &pt);
        OnMessage(TBWindow::s_parent, WM_MOUSEMOVE, 0x8000, MAKELONG(pt.x, pt.y));  // wParam 0x8000 = synthetic move
    }
    return ok;
}

// Cursor requests are arbitrated by priority: during hotspot dispatch each hotspot asks
// with its group as prio and the highest wins; a call with prio -1 then applies the winner.
// Special ids: -1 = the current winner, -2 = no cursor, -3 = query current, -4 = arrow,
// -5 = hourglass, -6 = the user cursor (SetUserCursor), 0 = stop managing the cursor;
// others are cursor resources in the exe. Returns 2 when applied or when id is the winner,
// 1 otherwise.
// While a Toolbox cursor is shown the parent window holds mouse capture (unless a dialog is up).
// FUNCTION: PINBALL 0x00437980
int __fastcall TBInput::SetCursor(unsigned int id, unsigned int prio)
{
    HCURSOR cur;
    if (id == (unsigned int)-3) {
        if (g_tbCurCursor)
            return g_tbCurCursor;
        return -3;
    }
    if (id == (unsigned int)-1)
        id = g_tbCursorId;
    if (prio >= g_tbCursorPrio) {
        g_tbCursorId = id;
        g_tbCursorPrio = prio;
    }
    if (prio == (unsigned int)-1) {
        if (id == g_tbCurCursor && (id != (unsigned int)-6 || TBWindow::s_cursor == g_tbUserCursor))
            goto done;
        g_tbCurCursor = id;
        switch (id) {
        case (unsigned int)-5:
            cur = LoadCursorA(0, IDC_WAIT);
            break;
        case (unsigned int)-4:
            cur = LoadCursorA(0, IDC_ARROW);
            break;
        case (unsigned int)-2:
            cur = 0;
            break;
        case 0:
            if (GetCapture() == TBWindow::s_parent)
                ReleaseCapture();
            TBWindow::s_cursor = 0;
            return 2;
        case (unsigned int)-6:
            cur = g_tbUserCursor;
            if (!cur)
                return 0;
            break;
        default:
            cur = LoadCursorA(g_tbInstance, MAKEINTRESOURCE(id));
            if (!cur)
                return 0;
            break;
        }
        TBWindow::s_cursor = cur;
        if (!g_tbDialog)
            SetCapture(TBWindow::s_parent);
        ::SetCursor(TBWindow::s_cursor);
    done:
        g_tbCursorPrio = 0;
        return 2;
    }
    return (id == g_tbCursorId) + 1;
}

// FUNCTION: PINBALL 0x00437ab0
int __fastcall TBInput::SetUserCursor(HCURSOR cur, unsigned int prio)
{
    if (prio >= g_tbCursorPrio) {
        g_tbUserCursor = cur;
        SetCursor((unsigned int)-6, prio);
    }
    if (!cur)
        return 0;
    return (cur == g_tbUserCursor) + 1;
}

static inline bool TBKeyDown(int vk)
{
    return (GetAsyncKeyState(vk) & 0x8000) || (GetKeyState(vk) & 0x8000);
}

// Input hook for the window procs. Mouse messages while the parent has capture (or synthetic
// ones from SetMouse) are re-targeted to the child window under the cursor; positions are
// then mapped into the TBBuffer under the point (g_tbCurBuffer ring), or left in parent
// client coordinates with no buffer.
// FUNCTION: PINBALL 0x00437af0
void __fastcall TBInput::OnMessage(HWND wnd, UINT msg, WPARAM wp, LPARAM lp)
{
    HWND target = wnd;
    int x, y;
    TBBufferView* b;
    POINT pt;
    if ((wp == 0x8000 || GetCapture() == TBWindow::s_parent) && wnd == TBWindow::s_parent
        && msg >= WM_MOUSEFIRST && msg <= WM_MBUTTONDBLCLK) {
        target = TBWindow::s_parent;
        pt.x = (short)LOWORD(lp);
        pt.y = (short)HIWORD(lp);
        if (pt.x >= 0 && pt.y >= 0) {
            target = ChildWindowFromPointEx(TBWindow::s_parent, pt, CWP_SKIPINVISIBLE);
            if (wp == 0x8000 && GetActiveWindow() != TBWindow::s_parent)
                target = GetActiveWindow();
            if (target) {
                ClientToScreen(TBWindow::s_parent, &pt);
                ScreenToClient(target, &pt);
                lp = MAKELONG(pt.x, pt.y);
            } else {
                target = TBWindow::s_parent;
            }
        }
    }
    switch (msg) {
    case WM_SETCURSOR:
        if (TBWindow::s_cursor)
            ::SetCursor(TBWindow::s_cursor);
        return;
    case WM_NCMOUSEMOVE:
    case WM_NCLBUTTONDOWN:
    case WM_NCLBUTTONUP:
    case WM_NCLBUTTONDBLCLK:
    case WM_NCRBUTTONDOWN:
    case WM_NCRBUTTONUP:
    case WM_NCRBUTTONDBLCLK:
    case WM_NCMBUTTONDOWN:
    case WM_NCMBUTTONUP:
    case WM_NCMBUTTONDBLCLK:
        if (target == TBWindow::s_parent) {
            x = 0;
            y = 0;
            b = 0;
        } else {
            pt.x = (short)LOWORD(lp);
            pt.y = (short)HIWORD(lp);
            ScreenToClient(TBWindow::s_parent, &pt);
            x = pt.x;
            y = pt.y;
            b = 0;
        }
        goto store;
    case WM_MOUSEMOVE:
    case WM_LBUTTONDOWN:
    case WM_LBUTTONUP:
    case WM_LBUTTONDBLCLK:
    case WM_RBUTTONDOWN:
    case WM_RBUTTONUP:
    case WM_RBUTTONDBLCLK:
    case WM_MBUTTONDOWN:
    case WM_MBUTTONUP:
    case WM_MBUTTONDBLCLK:
        x = (short)LOWORD(lp);
        y = (short)HIWORD(lp);
        b = g_tbCurBuffer;
        while (b) {
            int ox = b->m_originX;
            int oy = b->m_originY;
            if (((b->GetWindow() == target && IsWindowVisible(target)) || b->m_valid == 3)
                && ox + x >= 0 && ox + x < b->m_width && oy + y >= 0 && oy + y < b->m_height) {
                x += ox;
                y += oy;
                break;
            }
            b = b->m_next;
            if (b == g_tbCurBuffer)
                b = 0;
        }
        if (!b && target != TBWindow::s_parent) {
            pt.x = (short)LOWORD(lp);
            pt.y = (short)HIWORD(lp);
            ClientToScreen(target, &pt);
            ScreenToClient(TBWindow::s_parent, &pt);
            x = pt.x;
            y = pt.y;
            b = 0;
        }
        if (msg != WM_MOUSEMOVE) {
            s_clickMouse.x = x;
            s_clickMouse.y = y;
            g_tbClickBuf = b;
            g_tbClickTime = GetMessageTime();
            g_tbLiveClick = 1;
        }
    store:
        s_liveMouse.x = x;
        s_liveMouse.y = y;
        g_tbLiveMouseBuf = b;
        g_tbLiveTime = GetMessageTime();
        break;
    }
    switch (msg) {
    case WM_CHAR:
    case WM_SYSCHAR:
        if (lp & 0x40000000)            // previous key state: auto-repeat
            g_tbLiveShift |= 0x10;
        else
            g_tbLiveShift &= ~0x10;
        g_tbLiveKey ^= (g_tbLiveKey ^ wp) & 0xff;   // char into the low byte, keep the vk
        break;
    case WM_KEYDOWN:
    case WM_SYSKEYDOWN:
        if (wp == VK_CANCEL)            // Ctrl+Break
            TBError("User break key has been pressed.");
        if (lp & 0x40000000)
            g_tbLiveShift |= 0x10;
        else
            g_tbLiveShift &= ~0x10;
        g_tbLiveKey = wp << 8;
        // fall through
    case WM_KEYUP:
    case WM_SYSKEYUP: {
        g_tbLiveShift = (TBKeyDown(VK_SHIFT) ? 4 : 0) | (TBKeyDown(VK_CONTROL) ? 1 : 0)
                        | (TBKeyDown(VK_MENU) ? 2 : 0) | (TBKeyDown(VK_RMENU) ? 8 : 0)
                        | (g_tbLiveShift & 0x10);
        break;
    }
    case WM_LBUTTONDOWN:
        g_tbLiveButtons[0] = 3;         // down + pressed
        break;
    case WM_LBUTTONDBLCLK:
        g_tbLiveButtons[0] = 5;         // down + double
        break;
    case WM_LBUTTONUP:
    case WM_NCLBUTTONUP:
        g_tbLiveButtons[0] &= ~9;
        break;
    case WM_MBUTTONDBLCLK:
        g_tbLiveButtons[2] = 5;
        break;
    case WM_MBUTTONDOWN:
        g_tbLiveButtons[2] = 3;
        break;
    case WM_MBUTTONUP:
    case WM_NCMBUTTONUP:
        g_tbLiveButtons[2] &= ~9;
        break;
    case WM_RBUTTONDBLCLK:
        g_tbLiveButtons[1] = 5;
        break;
    case WM_RBUTTONDOWN:
        g_tbLiveButtons[1] = 3;
        break;
    case WM_RBUTTONUP:
    case WM_NCRBUTTONUP:
        g_tbLiveButtons[1] &= ~9;
        break;
    }
}

// Hotspot list: doubly linked, highest group first. Walkers keep their position in
// g_tbHotspotCurrent so a callback may remove hotspots: Remove() then backs it up to the
// previous node and sets g_tbHotspotRemoved.
TBHotspot* g_tbHotspotTail;     // 0x48aa5c
int g_tbHotspotNew;             // 0x48aa60 some hotspot still has TBHS_NEW
TBHotspot* g_tbHotspots;        // 0x48aa64
int g_tbHotspotRemoved;         // 0x48aa6c
TBHotspot* g_tbHotspotCapture;  // 0x48aa70 gets all mouse events (drag in progress)
TBHotspot* g_tbHotspotCurrent;  // 0x48aa74

// Inserts h (or the chain h->m_next...) sorted by descending group, then ascending id.
// An id of 0 gets the next free id; a duplicate id is rejected. New hotspots are flagged
// TBHS_NEW so the dispatch in progress skips them. Returns the number added.
// FUNCTION: PINBALL 0x00438080
int __fastcall TBHotspotAdd(TBHotspot* h)
{
    int n = 0;
    if (!h)
        return 0;
    if (h->m_next) {
        do {
            TBHotspot* next = h->m_next;
            h->m_next = 0;
            n += TBHotspotAdd(h);
            h = next;
        } while (h);
        return n;
    }
    unsigned int id = 1;
    TBHotspot* p;
    for (p = g_tbHotspots; p; p = p->m_next) {
        if (h->m_id == p->m_id)
            return 0;
        if (p->m_id >= id)
            id = p->m_id + 1;
    }
    if (!h->m_id)
        h->m_id = id;
    h->m_flags |= TBHS_NEW;
    g_tbHotspotNew = 1;
    if (!h->m_buffer)
        h->m_buffer = (TBBuffer*)g_tbCurBuffer;
    for (p = g_tbHotspots; p && h->m_group <= p->m_group; p = p->m_next) {
        if (p->m_group == h->m_group && p->m_id < h->m_id)
            break;
    }
    if (p == g_tbHotspots) {
        h->m_prev = 0;
        h->m_next = g_tbHotspots;
        if (g_tbHotspots) {
            g_tbHotspots->m_prev = h;
            g_tbHotspots = h;
            return 1;
        }
        g_tbHotspotTail = h;
        g_tbHotspots = h;
        return 1;
    }
    if (p) {
        h->m_prev = p->m_prev;
        h->m_next = p;
        h->m_prev->m_next = h;
        h->m_next->m_prev = h;
        return 1;
    }
    h->m_prev = g_tbHotspotTail;
    h->m_next = 0;
    g_tbHotspotTail->m_next = h;
    g_tbHotspotTail = h;
    return 1;
}

// Unlinks hotspot `id` (or, with id 0, every hotspot of `group`); returns the removed chain.
// FUNCTION: PINBALL 0x004381b0
TBHotspot* __fastcall TBHotspotRemove(unsigned int id, unsigned int group)
{
    TBHotspot* first = 0;
    TBHotspot* last = 0;
    TBHotspot* h = g_tbHotspots;
    while (h) {
        TBHotspot* next = h->m_next;
        if (h->m_id == id || (!id && group && h->m_group == group)) {
            if (h == g_tbHotspotCurrent) {
                g_tbHotspotCurrent = h->m_prev;
                g_tbHotspotRemoved = 1;
            }
            if (!h->m_prev) {
                g_tbHotspots = h->m_next;
                if (g_tbHotspots)
                    g_tbHotspots->m_prev = 0;
                else
                    g_tbHotspotTail = 0;
            } else if (h->m_next) {
                h->m_prev->m_next = h->m_next;
                h->m_next->m_prev = h->m_prev;
            } else {
                TBHotspot* prev = h->m_prev;
                g_tbHotspotTail = prev;
                prev->m_next = 0;
            }
            if (!last) {
                first = h;
                last = h;
                h->m_prev = 0;
                h->m_next = 0;
            } else {
                last->m_next = h;
                h->m_prev = last;
                h->m_next = 0;
                last = h;
            }
            if (g_tbHotspotCapture == h)
                g_tbHotspotCapture = 0;
            if (id)
                next = 0;
        }
        h = next;
    }
    return first;
}

// By id, or with id 0 the first hotspot of group.
// FUNCTION: PINBALL 0x004382b0
TBHotspot* __fastcall TBHotspotFind(unsigned int id, unsigned int group)
{
    TBHotspot* h;
    for (h = g_tbHotspots; h; h = h->m_next) {
        if (h->m_id == id)
            break;
        if (!id && h->m_group == group)
            break;
    }
    return h;
}

// FUNCTION: PINBALL 0x004382d0
unsigned int __fastcall TBHotspotGetFlags(unsigned int id, unsigned int group)
{
    TBHotspot* h = TBHotspotFind(id, group);
    if (!h)
        return 0;
    return h->m_flags;
}

// Set/Clear/SetDirty act on one hotspot, or with id 0 on the whole group (consecutive in the
// list); TBHS_NEW can't be changed this way. They return the first hotspot's old value.
// FUNCTION: PINBALL 0x004382e0
unsigned int __fastcall TBHotspotSetFlags(unsigned int flags, unsigned int id, unsigned int group)
{
    TBHotspot* h = TBHotspotFind(id, group);
    if (!h)
        return 0;
    unsigned int old = h->m_flags;
    flags &= ~TBHS_NEW;
    do {
        h->m_flags |= flags;
        h = h->m_next;
    } while (h && !id && h->m_group == group);
    return old;
}

// FUNCTION: PINBALL 0x00438330
unsigned int __fastcall TBHotspotClearFlags(unsigned int flags, unsigned int id, unsigned int group)
{
    TBHotspot* h = TBHotspotFind(id, group);
    if (!h)
        return 0;
    unsigned int old = h->m_flags;
    do {
        h->m_flags &= ~(flags & ~TBHS_NEW);
        h = h->m_next;
    } while (h && !id && h->m_group == group);
    return old;
}

// FUNCTION: PINBALL 0x00438380
int __fastcall TBHotspotSetDirty(int dirty, unsigned int id, unsigned int group)
{
    TBHotspot* h = TBHotspotFind(id, group);
    if (!h)
        return 0;
    int old = h->m_dirty;
    do {
        h->m_dirty = dirty;
        h = h->m_next;
    } while (h && !id && h->m_group == group);
    return old;
}
