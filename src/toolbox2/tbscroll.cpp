#include <string.h>
#include "toolbox2/tbiui.h"
#include "toolbox2/tbtimer.h"

// TBIScrollBar: interface scroll bar with up/down buttons, thumb and track (vtable 0x00467ad4).
// Each part's look is an animation sequence in the button's background (first frame = normal,
// next = hover/pressed). Positions are floats in [m_min, m_max]; part offsets and lengths are in
// pixels along the bar. A "buddy" (list box, edit) can be attached; UpdateBuddy keeps the two in
// sync both ways. Parts with no image fall back to the track filling the space between buttons.
// DECOMP: `(char)(m_sbFlags >> 2) & 1` tests the horizontal bit; written that way for the
// DECOMP: original's shr/test sequence.

// File data after the TBIButton part: u32 version (ignored), u32 flags, u32 buddy item id,
// u16 repeat rate, u16 step, then the four part image ids.
// FUNCTION: PINBALL 0x00450a00
TBIScrollBar::TBIScrollBar(int itf, int type, TBBFile* f) : TBIButton(itf, type, f)
{
    Init();
    if (f) {
        int v;
        f->Read(&v, 4);
        f->Read(&v, 4);
        m_sbFlags = v;
        f->Read(&v, 4);
        m_buddyId = v;
        f->Read(&v, 2);
        m_repeat = *(short*)&v;
        f->Read(&v, 2);
        m_step = *(short*)&v;
        for (int i = 0; i < 4; i++) {
            f->Read(&v, 4);
            SetPartImage(i, v);
        }
    }
}

// FUNCTION: PINBALL 0x00450ad0
TBIScrollBar::~TBIScrollBar()
{
    if (m_buddy)
        m_buddy->m_bar = 0;
}

// FUNCTION: PINBALL 0x00450af0
void TBIScrollBar::Init()
{
    memset(&m_buddyId, 0, 0xa4);
    m_flags |= 0x1001;
    m_sbFlags |= 0xa;   // smooth thumb + relative drag
    m_repeat = 4;
    m_step = 1;
    m_pressed = -1;
    m_enabled = 0xffffffff;
    for (int i = 0; i < 4; i++)
        m_parts[i].m_drawnFrame = -1;
}

// Animation of a button background (toolbox1 TBAnim); only GetFrameRect.
class TBIAnim {
public:
    unsigned int FindSequence(unsigned int id);         // 0x00431760
    int SequenceLength(unsigned int id);                // 0x004317b0
    bool GetFrameRect(unsigned int frame, TBIRect* r);  // 0x00431830
};
struct TBIBackground {
    char pad[0x10];
    TBIAnim* m_anim;        // +0x10
};
struct TBIMousePos { int x, y; };
extern TBIMousePos g_tbMousePos;    // 0x0048a9d0
extern int g_tbMouseLeft;        // 0x0048aa00
extern TBIBuffer* g_tbMouseBuffer;  // 0x0048aa0c
void __fastcall TBSound_Play(int id, int prio, int flags, int pan, int vol, int freq);  // 0x004411d0
void __fastcall TBSendItemFlags(int id, int flags);    // 0x00438620
int __fastcall TBScrollBarKey(int id, int key, int mods);
extern TBIButton* g_tbFocusItem;    // 0x0048aa70 (also the mouse-capture item)
extern int g_tbKeyCode;             // 0x0048aa14
extern int g_tbKeyMods;             // 0x0048aa2c
void __fastcall TBButtonRedraw(unsigned int id);                            // 0x00440100
void __fastcall TBButtonRedrawRect(unsigned int id, TBIRect* r, unsigned int group); // 0x00440180
bool __fastcall TBSetMouse(int x, int y);   // 0x00437900 (TBInput::SetMouse)

// Part orders: keyboard warp (Handle flag 4), mouse hit test (-1 = the pressed part first), drawing.
int g_tbScrollWarpOrder[4] = { 1, 0, 2, 3 };        // 0x004749c8
int g_tbScrollHitOrder[5] = { -1, 0, 1, 2, 3 };     // 0x004749d8
int g_tbScrollDrawOrder[4] = { 3, 0, 1, 2 };        // 0x004749ec
int g_tbScrollLastPart = -1;        // 0x004749fc
static int s_dragStart;             // 0x00490e00 mouse coordinate where the thumb drag started
static int s_dragOffset;            // 0x00490e04 that coordinate minus the thumb offset

// Mouse/keyboard event. Flag 4 (keyboard focus arrives): warp the mouse over each part in turn.
// Flag 2: release. Otherwise hit-test the parts (the pressed one first) and act on the first that
// fires: arrows step, the thumb drags, the track pages (or jumps the thumb there if m_page is 0).
// Returns 0x200 if a part acted, | 0x100 while the bar holds the mouse capture.
// FUNCTION: PINBALL 0x00450b60
unsigned int TBIScrollBar::Handle(unsigned int flags)
{
    unsigned int r = 0;
    if (m_buddyId && !m_buddy)
        SetBuddyId(m_buddyId);
    if (m_layout == -1)
        m_layout = 0;
    if (flags & 4) {
        TBIRect fr;
        POINT pt;   // declared here, not in the loop body: gives the original's registers in case 3
        if (m_bg && ((TBIBackground*)m_bg)->m_anim) {
            for (int k = 0; k < 4; k++) {
                int part = g_tbScrollWarpOrder[k];
                if (m_parts[part].m_image) {
                    fr.x = 0;
                    fr.y = 0;
                    fr.w = 0;
                    fr.h = 0;
                    ((TBIBackground*)m_bg)->m_anim->GetFrameRect(m_parts[part].m_frameBase, &fr);
                    if (g_tbScrollWarpOrder[k] == 2) {
                        if ((char)(m_sbFlags >> 2) & 1)
                            fr.x += ThumbOffset();
                        else
                            fr.y += ThumbOffset();
                    }
                    pt.x = fr.w / 2 + m_imageX + x + fr.x;
                    pt.y = fr.h / 2 + m_imageY + y + fr.y;
                    MapWindowPoints(m_buffer->GetHwnd(), 0, &pt, 1);
                    TBSetMouse(pt.x, pt.y);
                }
            }
        }
        return 0;
    }
    if (flags & 2) {
        if (g_tbFocusItem == this)
            g_tbFocusItem = 0;
        if (m_pressed >= 0)
            m_pressed = -1;
        return 0;
    }
    for (int k = 0; k < 5; k++) {
        int part = g_tbScrollHitOrder[k];
        if (part == -1)
            part = m_pressed;
        if (HitPart(part)) {
            switch (part) {
            case 0:
                Scroll(-m_step);
                break;
            case 1:
                Scroll(m_step);
                break;
            case 2: {
                if (g_tbMouseLeft & 6) {
                    if ((char)(m_sbFlags >> 2) & 1)
                        s_dragStart = g_tbMousePos.x;
                    else
                        s_dragStart = g_tbMousePos.y;
                    s_dragOffset = s_dragStart - ThumbOffset();
                }
                int range = m_max - m_min;
                int len = TrackLength();
                if (range && len) {
                    int m = (char)(m_sbFlags >> 2) & 1 ? g_tbMousePos.x : g_tbMousePos.y;
                    if ((m_sbFlags & 8) && !(flags & 1))
                        m = s_dragStart;
                    SetPos((float)(m - s_dragOffset) * range / len + m_min);
                }
                int f = m_parts[2].m_frames + m_parts[2].m_frameBase - 1;
                if (f != m_parts[2].m_frame) {
                    m_parts[2].m_frame = f;
                    m_dirty = 1;
                }
                break;
            }
            case 3:
                if (m_page) {
                    int m;
                    if ((char)(m_sbFlags >> 2) & 1)
                        m = g_tbMousePos.x - x;
                    else
                        m = g_tbMousePos.y - y;
                    int dir = m < ThumbOffset() + m_parts[3].m_offset ? -1 : 1;
                    Scroll(m_page * dir);
                } else if (g_tbMouseLeft & 6) {
                    int range = m_max - m_min;
                    int len = TrackLength();
                    if (range && len) {
                        int thumb = m_parts[2].m_length;
                        int d = ((char)(m_sbFlags >> 2) & 1 ? g_tbMousePos.x - x : g_tbMousePos.y - y)
                            - m_parts[3].m_offset - thumb / 2;
                        SetPos((float)d * range / len + m_min);
                    }
                }
                break;
            }
            r = 0x200;
            break;
        }
    }
    if (m_pressed >= 0) {
        g_tbFocusItem = this;
        r |= 0x100;
    } else if (g_tbFocusItem == this)
        g_tbFocusItem = 0;
    if (flags & 1) {
        r |= 0x100;
        if (g_tbFocusItem != this)
            m_flags |= 0x1000;
    }
    UpdateBuddy();
    return r;
}

// Draws the parts in g_tbScrollDrawOrder (track first) through the base Draw, swapping each part's
// image/frame into the button; the thumb is drawn shifted by its offset. A pending re-layout
// (m_layout) or flag 0x40 first redraws the whole rect when there is a thumb.
// FUNCTION: PINBALL 0x00450f80
void TBIScrollBar::Draw()
{
    if (m_layout || (m_flags & 0x40)) {
        if (m_parts[2].m_image)
            TBButtonRedrawRect(m_id, this, 0);
        m_layout = -1;
    }
    if ((m_max - m_min != 0 || !(m_sbFlags & 0x10)) && m_enabled) {
        int* axis;
        if ((char)(m_sbFlags >> 2) & 1)
            axis = &m_imageX;
        else
            axis = &m_imageY;
        int off = ThumbOffset() + (m_parts[3].m_offset - m_parts[2].m_offset);
        int image = m_anim;
        unsigned int fl = m_flags;
        m_flags = fl & ~0x40;
        for (int k = 0; k < 4; k++) {
            int part = g_tbScrollDrawOrder[k];
            if (m_parts[part].m_image) {
                if (part == 2)
                    *axis += off;
                m_frame = m_parts[part].m_frame;
                m_drawnFrame = m_parts[part].m_drawnFrame;
                m_anim = m_parts[part].m_image;
                if (m_layout && !m_parts[2].m_image) {
                    TBButtonRedraw(m_id);
                    m_parts[part].m_drawnFrame = -1;
                }
                if ((1 << part) & m_enabled) {
                    BaseDraw();
                    m_parts[part].m_drawnFrame = m_frame;
                }
                if (part == 2)
                    *axis -= off;
            } else
                m_parts[part].m_drawnFrame = -1;
        }
        m_flags = fl;
        m_anim = image;
    }
}

// FUNCTION: PINBALL 0x00451110
bool TBIScrollBar::Save(TBBFile* f)
{
    BaseSave(f);
    {
        int v = 1000;   // version
        f->Write(&v, 4);
        v = m_sbFlags;
        f->Write(&v, 4);
        v = m_buddyId;
        f->Write(&v, 4);
    }
    {
        short s = (short)m_repeat;
        f->Write(&s, 2);
        s = (short)m_step;
        f->Write(&s, 2);
    }
    {
        for (int i = 0; i < 4; i++) {
            int v = m_parts[i].m_image;
            f->Write(&v, 4);
        }
    }
    return g_tbError != 4;
}


// Slot 3: flags & 4 is passed on with TBSendItemFlags; otherwise the current key goes to TBScrollBarKey
// unless another item has the focus. Returns -1 if the key was used.
// FUNCTION: PINBALL 0x004511d0
int TBIScrollBar::OnFocus(int how)
{
    if (how & 4) {
        TBSendItemFlags(m_id, 4);
        return 1;
    }
    if (!g_tbFocusItem || g_tbFocusItem == this) {
        if (TBScrollBarKey(m_id, g_tbKeyCode, g_tbKeyMods) > 0)
            return -1;
    }
    return 0;
}


// Mouse tracking for one part (0 up/left, 1 down/right, 2 thumb, 3 track): updates its frame
// (hover / pressed), plays the item's sounds (GetColor 1 hover, 2 press and repeat, 3 release)
// and returns true when the part should act now: on the press, on each auto-repeat tick (first
// after 500 ms, then 1000 / m_repeat ms; buttons only) and while the thumb is held.
// DECOMP: REPEAT casts to the base so the timer is read through its vtable, as in the original.
// FUNCTION: PINBALL 0x00451220
int TBIScrollBar::HitPart(int part)
{
    static TBCountDownTimer s_repeat((unsigned int)-1);
#define REPEAT ((TBTimer*)&s_repeat)
    if (part < 0 || part >= 4)
        return 0;
    if (IsEmpty()) {
        m_pressed = -1;
        return 0;
    }
    if (!((1 << part) & m_enabled)) {
        if (part == m_pressed)
            m_pressed = -1;
        return 0;
    }
    {
        {
            if (m_pressed >= 0 && m_pressed != part)
                return 0;
            TBIScrollPart* p = &m_parts[part];
            if (!p->m_image)
                return 0;
            TBIBackground* bg = (TBIBackground*)m_bg;
            if (!bg || !bg->m_anim)
                return 0;
            if (m_buffer != g_tbMouseBuffer)
                return 0;
            TBIRect r;
            r.x = 0;
            r.y = 0;
            r.w = 0;
            r.h = 0;
            bg->m_anim->GetFrameRect(p->m_frameBase, &r);
            r.x += m_imageX + x;
            r.y += m_imageY + y;
            if (part == 2) {   // the thumb's frame rect is at the track start: move it to the position
                int off = ThumbOffset() + (m_parts[3].m_offset - m_parts[2].m_offset);
                if ((char)(m_sbFlags >> 2) & 1)
                    r.x += off;
                else
                    r.y += off;
            }
            bool in;
            if (g_tbMousePos.x < r.x || g_tbMousePos.x >= r.x + r.w ||
                g_tbMousePos.y < r.y || g_tbMousePos.y >= r.y + r.h)
                in = false;
            else
                in = true;
            bool ret = false;
            if (g_tbMouseLeft) {
                if (part == 2 && (in || m_pressed == part))
                    ret = true;
                else
                    ret = false;
            }
            int old = p->m_frame;
            if (!in) {
                p->m_frame = p->m_frameBase;
                if (part == m_pressed && !g_tbMouseLeft)
                    m_pressed = -1;
            } else {
                if (part == m_pressed) {
                    if (old < p->m_frames + p->m_frameBase - 1) {
                        p->m_frame = old + 1;
                        REPEAT->Get(1);
                    } else if (!g_tbMouseLeft) {
                        p->m_frame = p->m_frameBase;
                        m_dirty = 1;
                        g_tbScrollLastPart = m_pressed;
                        m_pressed = -1;
                        { int snd = GetColor(3); TBSound_Play(snd, 0, 0, 0, -1, 0); }
                    } else if (m_repeat) {
                        int t = REPEAT->Get(s_repeat.m_autoReset);
                        if ((int)s_repeat.m_autoReset > 0)
                            REPEAT->Get(1);
                        if (!t && part != 2 && part != 3) {
                            s_repeat.m_max = 1000 / m_repeat;
                            { int snd = GetColor(2); TBSound_Play(snd, 0, 0, 0, -1, 0); }
                            ret = true;
                        }
                    }
                } else if (!g_tbMouseLeft) {
                    p->m_frame = (p->m_frames > 1) + p->m_frameBase;
                    if (p->m_frame != old && g_tbScrollLastPart != part)
                        { int snd = GetColor(1); TBSound_Play(snd, 0, 0, 0, -1, 0); }
                    g_tbScrollLastPart = -1;
                }
                if (g_tbMouseLeft & 6) {
                    m_pressed = part;
                    s_repeat.m_max = 500;
                    REPEAT->Get(1);
                    ret = true;
                    { int snd = GetColor(2); TBSound_Play(snd, 0, 0, 0, -1, 0); }
                }
            }
            if (old != p->m_frame)
                m_dirty = 1;
            return ret;
        }
    }
}
#undef REPEAT

// atexit destructor of HitPart's s_repeat timer.
// FUNCTION: PINBALL 0x004515b0
// SYMBOL: _$E2

// Slot 7: the button's image rect is the union of the part frames (not the thumb's, which moves).
// With no part images it falls back to the thumb's frame stretched across the bar, which also
// sets the image offset. Without any of these the base rect is used.
// DECOMP: the chained zero inits (h first) give the original's register order for the sums.
// FUNCTION: PINBALL 0x004515c0
void TBIScrollBar::SetImage(unsigned int frame, TBIRect* r)
{
    if (!r)
        r = this;
    TBIRect u;
    u.h = u.w = u.y = u.x = 0;
    for (int i = 0; i < 4; i++) {
        if (i != 2 && m_parts[i].m_image && m_bg && ((TBIBackground*)m_bg)->m_anim) {
            TBIRect fr;
            fr.h = fr.w = fr.y = fr.x = 0;
            ((TBIBackground*)m_bg)->m_anim->GetFrameRect(m_parts[i].m_frameBase, &fr);
            if (!u.w || !u.h) {
                u.x = fr.x;
                u.y = fr.y;
                u.w = fr.w;
                u.h = fr.h;
            } else {
                if (fr.w + fr.x > u.x + u.w)
                    u.w = fr.w - u.x + fr.x;
                if (fr.x < u.x) {
                    u.w += u.x - fr.x;
                    u.x = fr.x;
                }
                if (fr.y + fr.h > u.y + u.h)
                    u.h = fr.y - u.y + fr.h;
                if (fr.y < u.y) {
                    u.h += u.y - fr.y;
                    u.y = fr.y;
                }
            }
        }
    }
    if ((!u.w || !u.h) && m_parts[2].m_image && m_bg && ((TBIBackground*)m_bg)->m_anim) {
        TBIRect fr;
        fr.h = fr.w = fr.y = fr.x = 0;
        ((TBIBackground*)m_bg)->m_anim->GetFrameRect(m_parts[2].m_frameBase, &fr);
        u.y = fr.y;
        u.x = fr.x;
        m_imageY = -fr.y;
        m_imageX = -fr.x;
        if ((char)(m_sbFlags >> 2) & 1) {
            u.w = w;
            u.h = fr.h;
        } else {
            u.w = fr.w;
            u.h = h;
        }
    }
    if (u.w && u.h) {
        *r = u;
        return;
    }
    TBIButton::SetImage(frame, r);
}

// Without a track image the track stretches with the bar.
// FUNCTION: PINBALL 0x004517a0
void TBIScrollBar::Resize(int dw, int dh, bool keepImage)
{
    w += dw;
    h += dh;
    if (m_parts[3].m_image == 0) {
        if (!((char)(m_sbFlags >> 2) & 1))
            dw = dh;
        m_parts[3].m_length += dw;
    }
}

// Syncs with the buddy: if the buddy changed (pos/range/page) the bar takes its values, otherwise
// the bar's position is pushed to the buddy. With flag 0x20 the buddy is moved by the bar's width
// (height when horizontal) when the bar becomes empty or non-empty (flag 0x10).
// FUNCTION: PINBALL 0x004517e0
void TBIScrollBar::UpdateBuddy()
{
    if (!m_buddy)
        return;
    int pos = m_buddy->GetPos();
    int range = m_buddy->GetRange();
    int page = m_buddy->GetPage();
    if (pos == m_buddy->m_pos && range == m_buddy->m_range && page == m_page) {
        if ((double)m_pos != (double)m_buddy->m_pos)
            m_buddy->SetPos((int)m_pos);
    } else {
        SetRange(0, range);
        SetPos((float)pos);
        m_buddy->m_range = range;
    }
    SetPage(page);
    m_buddy->m_pos = (int)m_pos;
    if (m_sbFlags & 0x20) {
        if (m_buddy->m_disabled != (char)((m_max - m_min == 0 && (m_sbFlags & 0x10)) ? 1 : 0)) {
            int dx = (char)(m_sbFlags >> 2) & 1 ? 0 : w;
            int dy = (char)(m_sbFlags >> 2) & 1 ? h : 0;
            m_buddy->m_disabled = (m_max - m_min == 0 && (m_sbFlags & 0x10)) ? 1 : 0;
            if (IsEmpty())
                m_buddy->Offset(dx, dy);
            else
                m_buddy->Offset(-dx, -dy);
        }
    }
}

// Sets a part's animation; its offset/length along the bar come from the first frame's rect.
// The track image (part 3) is also the button's own background image. Returns the old image.
// FUNCTION: PINBALL 0x00451960
unsigned int TBIScrollBar::SetPartImage(int part, unsigned int image)
{
    unsigned int old = (unsigned int)-1;
    if (part >= 0 && part < 4) {
        old = m_parts[part].m_image;
        m_parts[part].m_image = image;
        if (m_bg && ((TBIBackground*)m_bg)->m_anim) {
            m_parts[part].m_frameBase = ((TBIBackground*)m_bg)->m_anim->FindSequence(image);
            m_parts[part].m_frames = ((TBIBackground*)m_bg)->m_anim->SequenceLength(image);
            m_parts[part].m_frame = m_parts[part].m_frameBase;
            TBIRect r;
            r.x = 0;
            r.y = 0;
            r.w = 0;
            r.h = 0;
            ((TBIBackground*)m_bg)->m_anim->GetFrameRect(m_parts[part].m_frameBase, &r);
            m_parts[part].m_offset = ((char)(m_sbFlags >> 2) & 1) ? m_imageX + r.x : m_imageY + r.y;
            m_parts[part].m_length = ((char)(m_sbFlags >> 2) & 1) ? r.w : r.h;
        }
        if (part == 3) {
            m_anim = m_parts[3].m_image;
            m_frameBase = m_parts[3].m_frameBase;
            m_frames = m_parts[3].m_frames;
            m_frame = m_parts[3].m_frame;
        }
        if (m_parts[3].m_image == 0) {
            int off = 0;
            int len = (char)(m_sbFlags >> 2) & 1 ? w : h;
            if (m_parts[0].m_image) {
                off = m_parts[0].m_length;
                len -= off;
            }
            if (m_parts[1].m_image)
                len -= m_parts[1].m_length;
            m_parts[3].m_offset = off;
            m_parts[3].m_length = len;
        }
        m_dirty = 1;
    }
    return old;
}

// Changes the range, keeping the position at the same fraction of it.
// FUNCTION: PINBALL 0x00451af0
void TBIScrollBar::SetRange(int lo, int hi)
{
    int range = m_max - m_min;
    char wasEmpty = range == 0 && (m_sbFlags & 0x10) ? 1 : 0;
    float old = m_pos;
    if (m_max != m_min)
        m_pos /= (float)range;
    m_min = lo;
    m_max = hi;
    SetPos((float)(hi - lo) * m_pos);
    m_dirty |= old != m_pos;
    if ((char)((m_max - m_min == 0 && (m_sbFlags & 0x10)) ? 1 : 0) != wasEmpty) {
        m_dirty = 1;
        m_layout = (unsigned char)((m_max - m_min == 0 && (m_sbFlags & 0x10)) ? 1 : 0);
    }
}

// Clamps pos to the range. With flag 0x10 the up/down buttons are disabled at the ends.
// FUNCTION: PINBALL 0x00451c00
float TBIScrollBar::SetPos(float pos)
{
    float old = m_pos;
    float lo = (float)m_min;
    m_pos = pos;
    if (pos < lo)
        m_pos = lo;
    float hi = (float)m_max;
    if (hi < m_pos)
        m_pos = hi;
    if (m_sbFlags & 0x10) {
        unsigned int e = m_enabled;
        m_enabled = e & ~3;
        if (m_pos > lo)
            m_enabled |= 1;
        if (m_pos < hi)
            m_enabled |= 2;
        if (m_enabled != e)
            m_layout = 1;
    }
    m_dirty |= old != m_pos;
    return old;
}

// FUNCTION: PINBALL 0x00451cf0
int TBIScrollBar::SetPage(int page)
{
    int old = m_page;
    m_page = page;
    return old;
}

// Attaches the item with this id as the buddy (0 detaches). Returns the old id, -1 if the item
// isn't a buddy type.
// FUNCTION: PINBALL 0x00451d10
int TBIScrollBar::SetBuddyId(int id)
{
    TBIScrollBarBuddy* b = 0;
    if (id) {
        b = dynamic_cast<TBIScrollBarBuddy*>((TBHotspot*)TBFindItem(id, 0));
        if (!b)
            return -1;
    }
    int old = m_buddyId;
    SetBuddy(b);
    m_buddyId = id;
    return old;
}

// FUNCTION: PINBALL 0x00451d70
void TBIScrollBar::SetBuddy(TBIScrollBarBuddy* b)
{
    if (m_buddy)
        m_buddy->m_bar = 0;
    m_buddyId = 0;
    m_buddy = b;
    if (b) {
        b->m_bar = this;
        m_buddy->m_disabled = (m_max - m_min == 0 && (m_sbFlags & 0x10)) ? 1 : 0;
        UpdateBuddy();
        m_buddy->m_disabled = (m_max - m_min == 0 && (m_sbFlags & 0x10)) ? 1 : 0;
    }
}

// FUNCTION: PINBALL 0x00451e10
int TBIScrollBar::Scroll(int delta)
{
    return (int)SetPos((float)delta + m_pos);
}

// Pixels the thumb can travel.
// FUNCTION: PINBALL 0x00451e30
int TBIScrollBar::TrackLength()
{
    return m_parts[3].m_length - m_parts[2].m_length;
}

// Thumb offset in pixels from the track start. Without flag 2 the position is rounded to a whole
// step first.
// FUNCTION: PINBALL 0x00451e40
int TBIScrollBar::ThumbOffset()
{
    int r = 0;
    int range = m_max - m_min;
    int len = TrackLength();
    if (range && len) {
        if (!(m_sbFlags & 2))
            r = (int)(m_pos - (float)m_min + 0.5f) * len / range;
        else
            r = (int)((m_pos - (float)m_min) * len / range);
    }
    return r;
}

TBIButton* __fastcall TBGetButton(int id);  // 0x0043fe00

// Keyboard: arrows move by m_step (left/right only on horizontal bars, up/down on vertical),
// PgUp/PgDn by a page (vertical only), Home/End to the ends. Returns 1 if the key was used, 0 if
// not, -1 if id isn't a scroll bar.
// FUNCTION: PINBALL 0x00451ec0
int __fastcall TBScrollBarKey(int id, int key, int mods)
{
    TBIScrollBar* sb = dynamic_cast<TBIScrollBar*>(TBGetButton(id));
    if (!sb)
        return -1;
    switch (key) {
    case VK_LEFT:
    case VK_RIGHT:
        if (((char)(sb->m_sbFlags >> 2) & 1)) {
            sb->Scroll((key != VK_LEFT ? 1 : -1) * sb->m_step);
            return 1;
        }
        break;
    case VK_UP:
    case VK_DOWN:
        if (!((char)(sb->m_sbFlags >> 2) & 1)) {
            sb->Scroll((key != VK_UP ? 1 : -1) * sb->m_step);
            return 1;
        }
        break;
    case VK_PRIOR:
    case VK_NEXT:
        if (!((char)(sb->m_sbFlags >> 2) & 1)) {
            sb->Scroll((key != VK_PRIOR ? 1 : -1) * sb->m_page);
            return 1;
        }
        break;
    case VK_HOME:
        sb->SetPos((float)sb->m_min);
        return 1;
    case VK_END:
        sb->SetPos((float)sb->m_max);
        return 1;
    }
    return 0;
}

// FUNCTION: PINBALL 0x00451fc0
// SYMBOL: ??_GTBIScrollBar@@UAEPAXI@Z
