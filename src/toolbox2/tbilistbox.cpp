// TBIListBox, the generic list box part (see tblistbox.cpp for TBIStringListBox): selection,
// focus and hover ("hot") item, marks for range selection, top item and scrolling (it is also a
// scroll-bar buddy); most item calls are stubs here.
// DECOMP: a separate translation unit in the original (its TBArray<TBListColumn> instantiations
// DECOMP: follow it at 0x455b10/0x455d40). TBArray::Increment/Decrement are called, not inlined,
// DECOMP: in this unit: TBARRAY_OUTLINE_INCDEC leaves only their declarations visible.
#define TBARRAY_OUTLINE_INCDEC
#include "toolbox2/tblistbox.h"

unsigned int __fastcall TBStrLen(const char* s);                          // 0x004330f0
int __fastcall TBStrCmp(const char* a, const char* b);           // 0x00433210
int __fastcall TBStrNICmp(const char* a, const char* b, int n);  // 0x004331a0

extern int g_tbError;   // 0x0048da98 (4: write failed)

// File data after the TBIButton part: u32 version, u32 style, u32 item height, u32 sort order,
// u16 column count, then per column u32 width and u32 flags.
// FUNCTION: PINBALL 0x00453f90
TBIListBox::TBIListBox(int itf, int type, TBFile* file)
    : TBIButton(itf, type, file), m_columns(5)
{
    ResetAll();
    if (file) {
        int v;
        file->Read(&v, 4);
        file->Read(&v, 4);
        m_style = v;
        file->Read(&v, 4);
        m_itemHeight = v;
        file->Read(&v, 4);
        m_sortOrder = v;
        file->Read(&v, 2);
        m_columns.SetSize((short)v);
        for (int i = 0; i < m_columns.m_count; i++) {
            file->Read(&v, 4);
            m_columns[i].width = v;
            int f;
            file->Read(&f, 4);
            m_columns[i].flags = f;
        }
    }
    Nop();
}

// FUNCTION: PINBALL 0x00454150
void TBIListBox::ResetAll()
{
    memset(&m_style, 0, 0x12 * 4);
    Reset();
    m_flags |= 1;
}

// FUNCTION: PINBALL 0x00454180
void TBIListBox::Reset()
{
    m_prevCurrent = -1;
    m_count = m_visible = m_drawn = 0;
    m_current = -1;
    m_prevFocus = -1;
    m_focus = -1;
    m_prevHot = -1;
    m_hot = -1;
    { { m_markEnd = -1;
    m_mark = -1; }
    m_prevTop = -1;
    m_top = -1; }   // DECOMP: nested blocks for the original's store order
    m_dirty = 1;
    m_redraw = true;
}

struct TBIListPoint { int x, y; };
bool __fastcall TBSetMouse(int x, int y);  // 0x00437900 (TBInput::SetMouse)
extern TBIListPoint g_tbListMouse;          // 0x0048a9d0
extern TBIListPoint g_tbListLiveMouse;      // 0x0048a9f0
extern unsigned int g_tbMouseLeft;       // 0x0048aa00 (1 left down, 6 pressed this frame)
extern unsigned int g_tbKeyMods;            // 0x0048aa2c (1 shift, 4 control)
extern TBIButton* g_tbCaptureItem;          // 0x0048aa70
void __fastcall TBSound_Play(int id, int prio, int flags, int pan, int vol, int freq);  // 0x004411d0
void __fastcall TBSendItemFlags(int id, int flags);                          // 0x00438620
int g_tbListDragColumn = -1;    // 0x00474a88 column being resized
static int s_dragMouse;         // 0x00490e0c mouse x at the last drag step (0: moved left)
static int s_dragOffset;        // 0x00490e10 mouse x minus the column edge at the start

// Slot 1, mouse handling. Style 0x20: dragging a column edge (within 2 pixels, or the bar's
// edges for columns past them) resizes the column, taking the width from the next one. Then the
// item under the mouse becomes the focus; a press selects it (multi-select: shift toggles,
// control extends from the mark). Plays the hover/press sounds and returns flags | 0x100 (keep
// the mouse) | 0x200 (acted).
// DECOMP: wave 28: the release code is written twice (flags & 2 arm as the outer else, button-up
// DECOMP: arm inside), with both tests negated. The copies are cross-jumped after layout into the
// DECOMP: one block the original has, between the button test and the drag arm, and with them the
// DECOMP: col-first cursor test keeps source-order layout (one `||` release arm deferred the whole
// DECOMP: capture subtree, waves 24-26). Left: the original keeps 0 in ebx from entry
// DECOMP: (cmp eax,ebx / push ebx) and its TBArray index copies test the loaded value, not the copy.
// DECOMP: Wave 32: the two sounds take a named `snd` temp (GetColor is called before the pushes, BRIEF
// DECOMP: toolbox_b idiom; 0.851 -> 0.865).
// FUNCTION: PINBALL 0x004541f0
unsigned int TBIListBox::Update(unsigned int flags)
{
    if (m_count)
        m_flags |= 0x80;
    else
        m_flags &= ~0x80;
    m_prevCurrent = m_current;
    m_prevFocus = m_focus;
    m_prevHot = m_hot;
    m_prevTop = m_top;
    m_drawnOnce = false;
    for (int i = 0; i < m_count; i++)
        ModifyItemState(i, 0x60, 0);
    int focus = -1;
    int hot = -1;
    if ((m_style & 0x20) && m_columns.m_count > 0) {
        int x = m_x - 4;
        int col = -1;
        if (flags & 1) {
            for (int k = 0; k < m_columns.m_count; k++) {
                x += m_columns[k].width;
                if (!(m_columns[k].flags & 1)) {
                    if ((g_tbListMouse.x >= x - 2 && g_tbListMouse.x <= x + 2)
                        || (x >= m_w + m_x && g_tbListMouse.x >= m_w + m_x - 2)
                        || (x < m_x && g_tbListMouse.x < m_x + 2)) {
                        col = k;
                        break;
                    }
                }
            }
        }
        if (!g_tbCaptureItem && col != -1 && (g_tbMouseLeft & 6)) {
            g_tbListDragColumn = col;
        dragStart:
            s_dragMouse = g_tbListMouse.x;
            s_dragOffset = g_tbListMouse.x - x;
            g_tbCaptureItem = this;
            if ((x >= m_w + m_x && g_tbListMouse.x >= m_w + m_x - 2)
                || (x < m_x && g_tbListMouse.x < m_x + 2))
                s_dragOffset = 0;
        } else if (g_tbCaptureItem == this) {
            if (!(flags & 2)) {
                if (!(g_tbMouseLeft & 1)) {
                    g_tbCaptureItem = 0;
                    g_tbListDragColumn = col = -1;
                } else {
                    // moving right past zero-width columns drags the last of them
                    while (s_dragMouse && g_tbListMouse.x > s_dragMouse
                           && g_tbListDragColumn < m_columns.m_count - 1
                           && !m_columns[g_tbListDragColumn + 1].width)
                        g_tbListDragColumn++;
                dragged:
                    if (g_tbListMouse.x != s_dragMouse)
                        s_dragMouse = 0;
                    int w = g_tbListMouse.x - m_x - s_dragOffset + 4;
                    if (g_tbListMouse.x > m_x + m_w)
                        w += g_tbListMouse.x - m_w - m_x;
                    for (int k = 0; k < g_tbListDragColumn; k++)
                        w -= m_columns[k].width;
                    if (w < 0)
                        w = 0;
                    if (w != m_columns[g_tbListDragColumn].width) {
                        if (g_tbListDragColumn != m_columns.m_count - 1) {
                            // DECOMP: dead edge (no code), found by tools/edgegrid.py: a back edge into the drag-start
                            // DECOMP: arm moves the drag arm's register allocation closer to the original (0.891 -> 0.908).
                            if (0) goto dragStart;
                            TBListColumn& next = m_columns[g_tbListDragColumn + 1];
                            int nw = next.width + m_columns[g_tbListDragColumn].width - w;
                            next.width = nw;
                            if (nw < 0) {
                                w += nw;
                                next.width = 0;
                            }
                        }
                        m_columns[g_tbListDragColumn].width = w;
                        m_dirty = 1;
                        m_redraw = true;
                    }
                }
            } else {
                g_tbCaptureItem = 0;
                // DECOMP: dead re-test of the just-stored global (wave 39, never taken, emits no code):
                // its edge into the drag arm gives the original's head zero register (0.865 -> 0.891).
                if (g_tbCaptureItem)
                    goto dragged;
                g_tbListDragColumn = col = -1;
            }
        }
        if (col != -1 || g_tbCaptureItem == this) {
            SetCursor();
            flags &= ~1;
        }
    }
    if ((flags & 1) && (g_tbMouseLeft & 6))
        flags |= 0x200;
    if (flags & 1)
        flags |= 0x100;
    if (m_count && (flags & 1)) {
        int i;
        for (i = m_top; i < m_top + m_drawn; i++) {
            RECT r;
            r.left = 0;
            r.top = 0;
            r.right = 0;
            r.bottom = 0;
            GetItemRect(i, &r);
            if (g_tbListMouse.x >= r.left && g_tbListMouse.x < r.right + r.left
                && g_tbListMouse.y >= r.top && g_tbListMouse.y < r.bottom + r.top)
                break;
        }
        if (i < m_drawn + m_top && !(GetItemState(i) & 8)) {
            focus = i;
            if (g_tbMouseLeft & 6) {
                if (m_style & 1) {
                    switch (g_tbKeyMods & 5) {
                    case 0:
                        SelectRange(0, m_count - 1, 0);
                        Select(i, 1);
                        SetMark(i);
                        break;
                    case 1:
                        Select(i, -1);
                        SetMark(i);
                        break;
                    case 4:
                        SelectRange(0, m_count - 1, 0);
                        SetMarkEnd(i);
                        SelectMarked(1);
                        break;
                    case 5:
                        SetMarkEnd(i);
                        SelectMarked(IsSelected(GetMark()));
                        break;
                    }
                } else
                    Select(i, 1);
            }
            if (g_tbMouseLeft && i == GetMark())
                hot = i;
        }
    }
    SetFocus(focus, false);
    SetHot(hot);
    if (m_prevFocus != m_focus && m_focus >= 0)
        { int snd = GetColor(1); TBSound_Play(snd, 0, 0, 0, -1, 0); }
    if (m_prevCurrent != m_current && m_current >= 0)
        { int snd = GetColor(2); TBSound_Play(snd, 0, 0, 0, -1, 0); }
    if (m_focus >= 0)
        m_flags |= 0x1000;
    if ((m_style & 2) && m_prevCurrent != m_current && m_current >= 0)
        flags |= 0x200;
    if (m_bar && (flags & 0x100))
        TBSendItemFlags(m_bar->m_id, 0);
    return flags;
}

// Slot 0. State 0x307 only clears the redraw flag. A full redraw (any state but 0x307..0x309, or
// m_redraw) draws the button, the background (item -1) and the column separators (item -2,
// style 0x40, skipping hidden columns). Then the visible items are drawn inside the clip: all of
// them on a full redraw, else only those with state bits 0x70 (0x30 = selected/focused both set).
// Mode bits passed to DrawItem: 0x40 normal, 0x50 full redraw, 0x10 full redraw with flag 0x40.
// DECOMP: the empty-clip early return (instead of falling through to the final store) makes the
// DECOMP: original push ebx/ebp/edi at entry. Aggregate `= {0, 0, 0, 0}` inits give the right
// DECOMP: registers (wave 18, 0.943 -> 0.989); left: the original stores clip's zeros before r's
// DECOMP: (clip declared first gives that order but the wrong registers), and m_drawn++'s scratch
// DECOMP: register (edx, orig ecx). Wave 22: the named `h` (style 0x10 test) fixes the add order.
// FUNCTION: PINBALL 0x004548b0
void TBIListBox::vDraw()
{
    if (m_flags & 4)
        return;
    if (m_dirty == 0x307) {
        m_redraw = false;
        m_dirty = 0;
        return;
    }
    if ((unsigned int)m_dirty < 0x307 || (unsigned int)m_dirty > 0x309)
        m_redraw = true;
    if (m_redraw || m_drawnOnce) {
        TBIButton::Draw();
        DrawItem(-1, m_x, m_y, 0);
        m_drawnOnce = true;
        m_redraw = true;
        if (m_style & 0x40) {
            int x = m_x - m_scrollX - 4;
            for (int i = 0; i < m_columns.m_count; i++) {
                x += m_columns[i].width;
                if (x >= m_x && x < m_w + m_x) {
                    if (!(m_columns[i].flags & 2))
                        DrawItem(-2, x, m_y, 0);
                }
            }
        }
    }
    if (m_count) {
        TBIListRect r = {0, 0, 0, 0};
        RECT clip = {0, 0, 0, 0};
        m_buffer->GetClip(&clip);   // as x, y, w, h
        r = *(TBIListRect*)this;
        if (clip.left > r.m_x) {
            r.m_w += r.m_x - clip.left;
            r.m_x = clip.left;
        }
        if (clip.right + clip.left < r.m_w + r.m_x)
            r.m_w = clip.right - r.m_x + clip.left;
        if (clip.top > r.m_y) {
            r.m_h += r.m_y - clip.top;
            r.m_y = clip.top;
        }
        if (clip.bottom + clip.top < r.m_h + r.m_y)
            r.m_h = clip.bottom - r.m_y + clip.top;
        if (r.m_w <= 0 || r.m_h <= 0) {
            m_redraw = false;
            return;
        }
        {
            m_buffer->SetClip((RECT*)&r);
            int x = m_x - m_scrollX;
            int y = m_y;
            int i = m_top;
            m_drawn = 0;
            unsigned int mode = 0x40;
            if (m_redraw || m_drawnOnce) {
                mode = 0x50;
                if (m_flags & 0x40)
                    mode = 0x10;
            }
            while (y < m_h + m_y && i < m_count) {
                if (m_style & 0x10) {
                    int h = GetItemHeight(i);
                    if (h + y > m_y + m_h)
                        break;
                }
                unsigned int st = GetItemState(i);
                if (st & 0x30)
                    st |= 0x30;
                if (m_redraw || (st & 0x70))
                    DrawItem(i, x, y, st | mode);
                SetItemState(i, st & ~0x10);
                y += GetItemHeight(i++);
                if (y > m_h + m_y)
                    break;
                m_drawn++;
            }
            m_buffer->SetClip(&clip);
            m_visible = m_drawn;
        }
    }
    m_redraw = false;
}

// The size is saved without the space a scroll-bar buddy offset took (m_dx/m_dy, see Scroll).
// FUNCTION: PINBALL 0x00454c10
int TBIListBox::Save(TBFile* file)
{
    m_w += m_dx;
    m_h += m_dy;
    TBIButton::Save(file);
    m_w -= m_dx;
    m_h -= m_dy;
    int v = 1000;
    file->Write(&v, 4);
    v = m_style;
    file->Write(&v, 4);
    v = m_itemHeight;
    file->Write(&v, 4);
    v = m_sortOrder;
    file->Write(&v, 4);
    v = m_columns.m_count;
    file->Write(&v, 2);
    for (int i = 0; i < m_columns.m_count; i++) {
        v = m_columns[i].width;
        file->Write(&v, 4);
        v = m_columns[i].flags;
        file->Write(&v, 4);
    }
    return g_tbError != 4;
}

void __fastcall TBButtonMoveMouse(unsigned int id, int x, int y);  // 0x0043f280 (0x309 = centre)
int __fastcall TBListBoxKey(int id, int key);
extern TBIButton* g_tbCaptureItem;  // 0x0048aa70
extern int g_tbKeyCode;             // 0x0048aa14

// Slot 3. Flag 4 (keyboard focus arrives): put the mouse at the right edge of the focus item, or
// the selection, or the top item if neither is visible. Otherwise the current key goes to
// TBListBoxKey unless another item holds the capture (Tab, Enter and Left/Right are left alone);
// a used key also moves the focus to the selection in single-select lists.
// DECOMP: separate RECT zero stores and `return 0` (n is 0 there) give the edi zero register.
// FUNCTION: PINBALL 0x00454d80
int TBIListBox::OnFocus(int flags)
{
    if (flags & 4) {
        int n = GetCount();
        if (!n)
            return 0;
        int top = GetTop();
        int last = GetTop() + GetVisible() - 1;
        int i = GetFocus();
        if (i < top || i > last)
            i = GetCurrent();
        if (i < top || i > last)
            i = top;
        RECT r;
        r.left = 0;
        r.top = 0;
        r.right = 0;
        r.bottom = 0;
        if (GetItemRect(i, &r))
            TBButtonMoveMouse(m_id, m_w - 16, r.bottom / 2 - m_y + r.top);
        else
            TBButtonMoveMouse(m_id, m_w - 16, 0x309);
        return 1;
    }
    if (!g_tbCaptureItem || g_tbCaptureItem == this) {
        switch (g_tbKeyCode) {
        case 9:
        case 10:
        case VK_LEFT:
        case VK_RIGHT:
            break;
        default:
            if (TBListBoxKey(m_id, g_tbKeyCode) > 0) {
                if (!(m_style & 1))
                    SetFocus(GetCurrent(), false);
                OnFocus(4);
            }
            return -1;
        }
    }
    return 0;
}

// FUNCTION: PINBALL 0x00454ee0
int TBIListBox::InsertString(int i, int text, int data)
{
    return -1;
}

// Item under a point in buffer coordinates, or -1.
// FUNCTION: PINBALL 0x00454ef0
int TBIListBox::HitTest(int x, int y)
{
    x -= m_x;
    y -= m_y;
    if (x >= 0 && y >= 0 && x < m_w && y < m_h) {
        for (int i = m_top; i < m_count; i++) {
            y -= GetItemHeight(i);
            if (y < 0)
                return i;
        }
    }
    return -1;
}

// Case-insensitive prefix search starting after start, wrapping around once. Returns the index
// or -1.
// FUNCTION: PINBALL 0x00454f60
int TBIListBox::FindPrefix(const char* s, int start)
{
    if (m_count) {
        int i = start;
        if (i >= m_count - 1 || i < 0)
            i = -1;
        int len = TBStrLen(s);
        start = i;
        i++;
        while (1) {
            if (!TBStrNICmp(s, GetItemText(i), len))
                return i;
            if (i >= m_count - 1)
                i = -1;
            if (i++ == start)
                break;
        }
    }
    return -1;
}

// FUNCTION: PINBALL 0x00454fe0
int TBIListBox::FindExact(const char* s, int start)
{
    if (m_count) {
        int i = start;
        if (i >= m_count - 1 || i < 0)
            i = -1;
        start = i;
        i++;
        while (1) {
            if (!TBStrCmp(s, GetItemText(i)))
                return i;
            if (i >= m_count - 1)
                i = -1;
            if (i++ == start)
                break;
        }
    }
    return -1;
}

// FUNCTION: PINBALL 0x00455050
int TBIListBox::AddString(int text, int data)
{
    return -1;
}

// FUNCTION: PINBALL 0x00455060
int TBIListBox::GetItemData(int i)
{
    return -1;
}

// FUNCTION: PINBALL 0x00455070
int TBIListBox::SetItemHeight(int i, int h)
{
    int old = m_itemHeight;
    if (h != old) {
        m_itemHeight = h;
        m_dirty = 1;
        m_redraw = true;
    }
    return old;
}

// FUNCTION: PINBALL 0x004550a0
int TBIListBox::GetItemHeight(int i)
{
    return m_itemHeight;
}

// Note: fills left/top with the item position but right/bottom with the width and height.
// FUNCTION: PINBALL 0x004550b0
bool TBIListBox::GetItemRect(int i, RECT* r)
{
    if (r && i >= 0 && i < m_count) {
        int skip = 0;
        r->left = m_x;
        r->top = m_y;
        r->right = m_w;
        r->bottom = 0;
        int last;
        if (m_top > i)
            last = m_top;
        else
            last = i;
        for (int j = 0; j <= last; j++) {
            int h = GetItemHeight(j);
            if (j == m_top)
                r->top -= skip;
            else
                skip += h;
            if (j == i)
                r->bottom = h;
            else if (j < i)
                r->top += h;
        }
        return true;
    }
    return false;
}

// Sets hot (2), focus (1) and selection (4) from the state bits. Returns the old state.
// FUNCTION: PINBALL 0x00455150
unsigned int TBIListBox::SetItemState(int i, unsigned int s)
{
    unsigned int old = GetItemState(i);
    if (s & 2)
        SetHot(i);
    if (s & 1)
        SetFocus(i, false);
    if (s & 4)
        Select(i, 1);
    return old;
}

// FUNCTION: PINBALL 0x004551a0
unsigned int TBIListBox::GetItemState(int i)
{
    unsigned int s = 0;
    if (m_current == i)
        s = 4;
    if (m_focus == i)
        s |= 1;
    if (m_hot == i)
        s |= 2;
    if (m_current != m_prevCurrent || m_focus != m_prevFocus || m_hot != m_prevHot)
        s |= 0x50;
    return s;
}

// mode: 1 set bits, 0 clear bits, -1 toggle bits. Returns the old state.
// FUNCTION: PINBALL 0x004551f0
unsigned int TBIListBox::ModifyItemState(int i, unsigned int s, int mode)
{
    unsigned int old = GetItemState(i);
    if (mode == 1)
        SetItemState(i, old | s);
    else if (mode == 0)
        SetItemState(i, ~s & old);
    else if (mode == -1)
        SetItemState(i, old ^ s);
    return old;
}

// FUNCTION: PINBALL 0x00455260
bool TBIListBox::SetItemText(int i, int text)
{
    return false;
}

// FUNCTION: PINBALL 0x00455270
const char* TBIListBox::GetItemText(int i)
{
    return 0;
}

// FUNCTION: PINBALL 0x00455280
void TBIListBox::InvalidateItem(int i)
{
    ModifyItemState(i, 0x10, 1);
    if ((m_dirty == 0 || m_dirty == 0x308) && !(m_flags & 0x800))   // unless a full redraw (1) is pending
        m_dirty = 0x309;
}

// FUNCTION: PINBALL 0x004552c0
bool TBIListBox::Select(int i, int sel)
{
    bool was = (GetItemState(i) >> 2) & 1;
    if (sel == -1)
        sel = !was;
    bool on = sel != 0;
    if (was != on) {
        m_current = on ? i : -1;
        InvalidateItem(i);
        InvalidateItem(m_prevCurrent);
    }
    return was;
}

// FUNCTION: PINBALL 0x00455320
bool TBIListBox::IsSelected(int i)
{
    return m_current == i;
}

// Turning sorting on sorts the items; leaving multi-select keeps only the current item selected.
// FUNCTION: PINBALL 0x00455340
unsigned int TBIListBox::SetStyle(unsigned int s)
{
    unsigned int old = GetStyle();
    m_style = s;
    if ((s & 4) && !(old & 4))
        Sort(-2);
    if (!(m_style & 1) && (old & 1)) {
        int cur = m_current;
        SelectRange(0, m_count, 0);
        Select(cur, 1);
    }
    return old;
}

// FUNCTION: PINBALL 0x004553b0
unsigned int TBIListBox::GetStyle()
{
    return m_style;
}

// FUNCTION: PINBALL 0x004553c0
unsigned int TBIListBox::ModifyStyle(unsigned int s, int mode)
{
    unsigned int old = GetStyle();
    if (mode == 1)
        SetStyle(old | s);
    else if (mode == 0)
        SetStyle(~s & old);
    else if (mode == -1)
        SetStyle(old ^ s);
    return old;
}

// FUNCTION: PINBALL 0x00455430
void TBIListBox::SetCursor()
{
    TBSetCursor2((int)LoadCursorA(0, MAKEINTRESOURCE(32644)), m_group);   // IDC_SIZEWE
}

// FUNCTION: PINBALL 0x00455450
int TBIListBox::GetCount()
{
    return m_count;
}

// FUNCTION: PINBALL 0x00455460
int TBIListBox::GetVisible()
{
    return m_visible;
}

// FUNCTION: PINBALL 0x00455470
int TBIListBox::GetCurrent()
{
    return m_current;
}

// Selects/deselects from..to inclusive (clamped, either order). Stops at the first item that
// was not selected before; returns the last Select result.
// FUNCTION: PINBALL 0x00455480
bool TBIListBox::SelectRange(int from, int to, int sel)
{
    bool r = false;
    if (m_count && (from >= 0 || to >= 0)) {
        int last = m_count - 1;
        if ((last < from ? last : from) < 0)
            from = 0;
        else if (last < from)
            from = last;
        if ((last < to ? last : to) < 0)
            to = 0;
        else if (last < to)
            to = last;
        if (from > to) {
            int t = from;
            from = to;
            to = t;
        }
        r = true;
        while (from <= to && r) {
            r = Select(from, sel);
            from++;
        }
    }
    return r;
}

// FUNCTION: PINBALL 0x00455500
bool TBIListBox::SelectMarked(int sel)
{
    int a = m_mark;
    if (a >= 0 && m_markEnd >= a)
        return SelectRange(a, m_markEnd, sel);
    int b = m_markEnd;
    if (b >= 0 && a >= b)
        return SelectRange(b, a, sel);
    return false;
}

// FUNCTION: PINBALL 0x00455550
int TBIListBox::SetMark(int i)
{
    int old = m_mark;
    m_mark = i;
    return old;
}

// FUNCTION: PINBALL 0x00455570
int TBIListBox::GetMark()
{
    return m_mark;
}

// FUNCTION: PINBALL 0x00455580
int TBIListBox::SetMarkEnd(int i)
{
    int old = m_markEnd;
    m_markEnd = i;
    return old;
}

// FUNCTION: PINBALL 0x004555a0
int TBIListBox::SetTop(int i)
{
    int top = m_top;
    if (i < 0)
        i = 0;
    if (i >= m_count)
        i = m_count - 1;
    if (top != i) {
        m_top = i;
        m_dirty = 1;
        m_redraw = true;
    }
    return top;
}

// FUNCTION: PINBALL 0x004555e0
int TBIListBox::GetTop()
{
    return m_top;
}


// Moves the focus to item i (-1 = none). warp also moves the mouse onto the item (horizontal
// centre; the half-height is added to bottom, so the cursor lands on the item's top edge).
// FUNCTION: PINBALL 0x004555f0
int TBIListBox::SetFocus(int i, bool warp)
{
    int old = m_focus;
    if (i != old && i >= -1 && i < m_count) {
        m_focus = i;
        if (warp && i >= 0) {
            RECT r;
            r.left = 0;
            r.top = 0;
            r.right = 0;
            r.bottom = 0;
            GetItemRect(i, &r);
            r.left += r.right / 2;
            r.bottom += r.bottom / 2;
            MapWindowPoints(m_buffer->GetHwnd(), 0, (POINT*)&r, 1);
            TBSetMouse(r.left, r.top);
            g_tbListMouse = g_tbListLiveMouse;
        }
        InvalidateItem(i);
        InvalidateItem(m_prevFocus);
    }
    return old;
}

// FUNCTION: PINBALL 0x004556f0
int TBIListBox::GetFocus()
{
    return m_focus;
}

// FUNCTION: PINBALL 0x00455700
int TBIListBox::SetHot(int i)
{
    int old = m_hot;
    if (i != old && i >= -1 && i < m_count) {
        m_hot = i;
        InvalidateItem(i);
        InvalidateItem(m_prevHot);
    }
    return old;
}

// FUNCTION: PINBALL 0x00455750
bool TBIListBox::DeleteString(int i)
{
    return false;
}

// FUNCTION: PINBALL 0x00455760
bool TBIListBox::DrawItem(int i, int x, int y, unsigned int state)
{
    return false;
}

TBIButton* __fastcall TBGetButton(int id);  // 0x0043fe00

// Keyboard navigation: Up/Down (also 10/9), PgUp/PgDn, Home/End move the focus (multi-select)
// or the selection, scrolling it into view. Returns 1 if used, 0 if not, -1 if not a list box.
// FUNCTION: PINBALL 0x00455770
int __fastcall TBListBoxKey(int id, int key)
{
    TBIListBox* lb = dynamic_cast<TBIListBox*>(TBGetButton(id));
    if (!lb || !lb->GetCount())
        return -1;
    int cur;
    if (lb->m_style & 1)
        cur = lb->GetFocus();
    else
        cur = lb->GetCurrent();
    if (cur == -1)
        cur = 0;
    switch (key) {
    default:
        return 0;
    case 9:
    case 10:
    case VK_UP:
    case VK_DOWN:
        cur += (key == VK_UP || key == 10) ? -1 : 1;
        break;
    case VK_END:
        cur = lb->GetCount() - 1;
        break;
    case VK_PRIOR: {
        int top = lb->GetTop();
        if (cur > top)
            cur = top;
        else
            cur -= lb->GetVisible();
        break;
    }
    case VK_NEXT: {
        int bottom = lb->GetTop();
        int vis = lb->GetVisible();
        bottom += vis - 1;
        if (cur < bottom)
            cur = bottom;
        else
            cur += vis;
        break;
    }
    case VK_HOME:
        cur = 0;
        break;
    }
    if (cur < 0)
        cur = 0;
    if (cur >= lb->GetCount())
        cur = lb->GetCount() - 1;
    if (lb->m_style & 1) {
        lb->SetFocus(cur, false);
        if (lb->m_focus >= lb->m_visible + lb->m_top)
            lb->SetTop(lb->m_focus - lb->m_visible + 1);
        else if (lb->m_focus < lb->m_top)
            lb->SetTop(lb->m_focus);
    } else {
        lb->Select(cur, 1);
        if (lb->m_current >= lb->m_visible + lb->m_top)
            lb->SetTop(lb->m_current - lb->m_visible + 1);
        else if (lb->m_current < lb->m_top)
            lb->SetTop(lb->m_current);
    }
    return 1;
}

// Buddy slot 0 (SetPos): the scroll bar moved, scroll the list there. The GetTop result is unused.
// FUNCTION: PINBALL 0x00455950
void TBIListBox::SetPos(int pos)
{
    SetTop(pos);
    GetTop();
}

// FUNCTION: PINBALL 0x00455970
int TBIListBox::GetPos()
{
    return GetTop();
}

// FUNCTION: PINBALL 0x00455980
int TBIListBox::GetRange()
{
    return GetCount() - GetVisible();
}

// FUNCTION: PINBALL 0x004559a0
int TBIListBox::GetPage()
{
    return GetVisible();
}

// Buddy callback when the scroll bar appears/disappears: grows or shrinks the list by dx/dy and
// remembers the total in m_dx/m_dy; a positive dx gives back everything taken so far.
// FUNCTION: PINBALL 0x004559b0
void TBIListBox::Scroll(int dx, int dy)
{
    if (dx > 0) {
        dx = m_dx;
        dy = m_dy;
    }
    m_w += dx;
    m_h += dy;
    m_redraw = true;
    m_dirty = 1;
    m_dx -= dx;
    m_dy -= dy;
}

// FUNCTION: PINBALL 0x00455a00
// SYMBOL: ??_GTBIListBox@@UAEPAXI@Z
