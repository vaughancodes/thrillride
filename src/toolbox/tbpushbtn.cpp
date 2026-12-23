// TBIPushButton (0x440620-0x441130): push / check / radio buttons of a TBInterface, plus the
// id-based helpers the game calls to set a button's state. The button's on/off state is m_state.
#include <windows.h>
#include "toolbox/tbbutton.h"
#include "toolbox/tbfile.h"
#include "toolbox2/tbtimer.h"

extern int g_tbBitmapError;   // 0x48da98
extern int g_tbMouseFake;          // 0x48a9fc click injected by TBButtonMoveMouse
extern unsigned int g_tbMouseLeft; // 0x48aa00 left button: 1 down, 2 pressed, 4 double, 8 held
extern TBBuffer* g_tbClickBuffer;  // 0x48aa28
extern int g_tbClickX;             // 0x48aa38
extern int g_tbClickY;             // 0x48aa3c
extern int g_tbRepeatDelay;        // 0x473c3c auto-repeat first delay (ms)
extern int g_tbRepeatRate;         // 0x473c40 auto-repeat rate (per second)
extern int g_tbPushPressed;        // 0x48b444 press state of the captured button (>0 in, -1 push held)
extern int g_tbPushRepeat;         // 0x48b448 auto-repeat tick of the last event (1 tick, |2 rate set)
void __fastcall TBSound_Play(int id, int prio, int flags, int pan, int vol, int freq);  // 0x004411d0

static inline unsigned int TimerGet(TBTimer* t, int reset) { return t->Get(reset); }

// FUNCTION: PINBALL 0x00440620
bool TBIPushButton::Save(TBFile* file)
{
    TBIButton::Save(file);
    unsigned int v = 1000;          // push-button record version
    file->Write(&v, 4);
    v = m_push.style;
    file->Write(&v, 4);
    return g_tbBitmapError != 4;    // 4 = write error
}

// Mouse handling for push (style & 7 == 0), check (1) and radio (2) buttons. flags: 1 mouse over,
// 2 leave/release, 4 ignore. Captures the mouse on a press, toggles/steps the state (check: m_state
// cycles 0..1, or 0..2 with style 4), auto-repeats with style 0x20 (first after g_tbRepeatDelay
// ms, then 1000 / g_tbRepeatRate ms), animates through UpdateFrame, plays the GetColor sounds and
// returns flags | 0x100 while captured, | 0x200 when the button fires.
// DECOMP: g_tbPushRepeat is read directly (no local copy); the order of the snapshot locals
// below decides the register/stack assignment.
// FUNCTION: PINBALL 0x00440670
unsigned int TBIPushButton::OnEvent(unsigned int flags)
{
    static TBCountDownTimer s_repeat((unsigned int)-1);   // 0x48b430
    if (flags & 4)
        return 0;
    if (g_tbMouseFake && g_tbClickBuffer == m_buffer &&
        g_tbClickX >= x && g_tbClickX < w + x &&
        g_tbClickY >= y && g_tbClickY < h + y)
        flags |= 1;

    bool isPush = (m_push.style & 7) == 0;
    TBHotspot* oldCapture = g_tbHotspotCapture;
    bool over = flags & 1;
    bool redraw = m_push.mode == 0x10;
    unsigned int oldFrame = m_frame;
    int oldOn = m_state;
    char hadForce = (char)(m_flags >> 31) & 1;

    if (m_push.style & 0x20) {
        if (!g_tbHotspotCapture && (!over || !g_tbRepeatRate || !(g_tbMouseLeft & 8))) {
            s_repeat.m_max = g_tbRepeatDelay;
            TimerGet(&s_repeat, 1);
            g_tbPushRepeat = 0;
        } else if (g_tbHotspotCapture == this) {
            unsigned int t = TimerGet(&s_repeat, s_repeat.m_autoReset);
            if ((int)s_repeat.m_autoReset > 0)
                TimerGet(&s_repeat, 1);
            g_tbPushRepeat = t == 0;
            if (g_tbPushRepeat) {
                s_repeat.m_max = 1000 / g_tbRepeatRate;
                g_tbPushRepeat |= 2;
            }
        }
    }

    if (!g_tbHotspotCapture && over && ((g_tbPushRepeat | g_tbMouseLeft) & 6))
        g_tbHotspotCapture = this;

    if (flags & 2) {
        if (this == g_tbHotspotCapture) {
            if (g_tbPushPressed > 0)
                flags |= 0x200;
            g_tbPushPressed = 0;
            g_tbHotspotCapture = 0;
        }
    }
    if (this == g_tbHotspotCapture) {
        // captured: pressed, held, or released over/away from the button
        if ((g_tbPushRepeat | g_tbMouseLeft) & 6) {
            if (g_tbPushRepeat || !g_tbPushPressed || (m_push.style & 0x40)) {
                if (isPush && over && (g_tbPushRepeat || g_tbPushPressed > 0)) {
                    flags |= 0x200;
                    int snd = GetColor(2);
                    TBSound_Play(snd, 0, 0, 0, -1, 0);
                } else if (!(m_push.style & 2) || !m_state) {
                    SetState((m_state + 1) % (int)(((m_push.style & 4) | 8) >> 2));
                }
            }
            redraw = !((m_push.style >> 2) & 1);
            g_tbPushPressed = isPush ? -1 : 1;
        }
        if (isPush && g_tbMouseLeft) {
            if ((int)over != (m_state == 1)) {
                SetState(over != 0);
                redraw = true;
            }
        }
        if (!g_tbMouseLeft && g_tbPushPressed == -1)
            g_tbPushPressed = over;
        if (redraw)
            m_push.mode = 0x10;
        else if (over)
            m_push.mode = m_push.style & 8;
        else
            m_push.mode = 0;
        UpdateFrame(over);
        if (!redraw || m_frame == oldFrame) {
            if (redraw) {
                if (g_tbPushPressed > 0 && (!isPush || !m_state)) {
                    g_tbPushPressed = 0;
                    flags |= 0x200;
                }
                m_push.mode = over ? (m_push.style & 8) : 0;
                UpdateFrame(over);
            }
            if (!g_tbMouseLeft) {
                if (isPush && m_state) {
                    SetState(0);
                    m_push.mode = 0x10;
                    if (m_numFrames > 1 && m_frame == m_firstFrame + m_numFrames - 1)
                        m_frame--;
                } else {
                    g_tbHotspotCapture = 0;
                }
            }
        }
        flags |= 0x100;
    } else {
        if (isPush)
            SetState(0);
        if (redraw)
            m_push.mode = 0x10;
        else if (over)
            m_push.mode = m_push.style & 8;
        else
            m_push.mode = 0;
        UpdateFrame(over);
        if (redraw && m_frame == oldFrame) {
            m_push.mode = over ? (m_push.style & 8) : 0;
            UpdateFrame(over);
        } else if (m_push.mode == 8 && m_frame != oldFrame &&
                   (!(m_push.style & 0x10) || oldFrame == m_firstFrame)) {
            int snd = GetColor(1);
            TBSound_Play(snd, 0, 0, 0, -1, 0);
        }
        if (!hadForce)
            g_tbPushPressed = 0;
    }

    if (m_state != oldOn) {
        switch (m_state) {
        case 0: { int snd = GetColor(3); TBSound_Play(snd, 0, 0, 0, -1, 0); break; }
        case 1: { int snd = GetColor(2); TBSound_Play(snd, 0, 0, 0, -1, 0); break; }
        case 2: { int snd = GetColor(0); TBSound_Play(snd, 0, 0, 0, -1, 0); break; }
        }
    }
    if (oldCapture != this && g_tbHotspotCapture != this && (m_push.style & 8) && over)
        m_flags |= 0x1000;
    if (g_tbHotspotCapture != this &&
        (m_push.mode == 0x10 || (m_push.mode == 0 && (m_push.style & 0x10)))) {
        m_flags |= 0x80001001;
    } else if (m_flags & 0x80000000) {
        m_flags &= 0x7fffefff;
        SetStyle(m_push.style);
    }
    if (m_frame != oldFrame)
        m_dirty = 1;
    return flags;
}

// atexit destructor of OnEvent's s_repeat (inlined ~TBTimer: vptr reset).
// FUNCTION: PINBALL 0x00440c60
// SYMBOL: _$E3

// Steps m_frame one frame toward the target frame of the current state/mode. Frames of a
// button: [first, first+step) off (step 2 with style 8: off/hover), then the state frames;
// m_state 1/2 pick the last/second-last block. Style 0x10 loops the animation between the
// state's frames instead of stepping toward a target.
// DECOMP: wave 40: `b = step + first` named once after the m_state block (the original's [esp+0x1c]), the
// DECOMP: wave-18 t_style90 stand-in removed (style & 2 inline), `a += ..` in the m_state == 1 arm and
// DECOMP: `hot = 0` before `a++`: head registers now match (first ebp, a in ebx over the !0x10 region),
// DECOMP: 0.817 -> 0.844; plus one dead edge 0.864. Left: a/hot slots swapped, m_frame stores cross-jumped.
// FUNCTION: PINBALL 0x00440c70
void TBIPushButton::UpdateFrame(bool over)
{
    unsigned int hi;
    unsigned int orig = m_frame;
    unsigned int cur = m_frame;
    unsigned int mode = m_push.mode;
    unsigned int hot = mode == 8;
    if (mode == 0x10) {
        if (over && (m_push.style & 8))
            hot = 1;
        else
            hot = 0;
    }
    unsigned int style = m_push.style;
    unsigned int radio;
    radio = style & 8;
    unsigned int step = (radio != 0) + 1;
    unsigned int a = m_firstFrame;                       // target frame of the state
    if (m_state == 1)
        a += m_numFrames - step;
    else if (m_state == 2)
        a = a + (m_numFrames - step * 2);
    unsigned int b = step + m_firstFrame;
    unsigned int span = ((style & 4) ? 2 : 1) * step;
    unsigned int c = m_numFrames - span + m_firstFrame;
    bool isPush = (style & 7) == 0;
    if ((isPush || (style & 2)) && radio) {
        c++;
    deadEdge:   // DECOMP: target of the dead edge below
        if (m_state == 1) {
            hot = 0;
            a++;
        }
    }

    if (!(style & 0x10)) {
        if (m_push.mode != 0x10) {
            m_frame = a + hot;
        } else if (cur > a) {
            if (cur >= b) {
                m_frame = cur - 1;
                if (cur == b)
                    m_frame = a + hot;
                if (m_frame == m_firstFrame + 1 && radio && (style & 2))
                    m_frame--;
            }
        } else if (cur < a) {
            if (cur <= c) {
                m_frame = cur + 1;
                if (cur == c)
                    m_frame = a + hot;
                if (m_frame == m_firstFrame + 1 && radio && (style & 2) && m_numFrames > 2)
                    m_frame++;
            }
        }
    } else {
        hi = c + span;
        unsigned int lo;
        if (isPush) {
            // DECOMP: dead edge (no code, never taken), found by edgegrid on the wave-40 rewrite: 0.844 -> 0.864
            if (0) goto deadEdge;
            lo = b;
            if (radio) {
                lo--;
                hi -= step;
            }
        } else {
            lo = b;
        }
        unsigned int m;
        m = m_push.mode;
        if (m == 0x10) {
            // The original shares the next arm's `a + hot` block (one IR block, two edges).
            if ((isPush || (style & 2)) && radio)
                goto setA;
            m_frame = m_firstFrame + hot;
        } else if (m != 8 && m_state == 0) {
        setA:
            m_frame = a + hot;
        } else if (radio && m_state == 1) {
            m_frame = a + hot;
        } else if (m_state == 2) {
            m_frame = cur - 1;
            if (m_frame < lo || m_frame >= hi)
                m_frame = hi - 1;
        } else {
            m_frame = cur + 1;
            if (m_frame < lo || m_frame >= hi)
                m_frame = lo;
        }
    }
    if (m_frame != orig)
        m_dirty = 1;
}

// Sets on/off and returns the old state. Turning on a style-2 (radio) button turns off the
// adjacent radio buttons of the same group in the hotspot list, in both directions.
// FUNCTION: PINBALL 0x00440ef0
int TBIPushButton::SetState(int state)
{
    int old = m_state;
    m_state = state;
    if (state && (m_push.style & 2)) {
        TBIPushButton* p;
        for (p = dynamic_cast<TBIPushButton*>(m_prev);
             p && p->m_group == m_group && (p->m_push.style & 2);
             p = dynamic_cast<TBIPushButton*>(p->m_prev))
            p->SetState(0);
        for (p = dynamic_cast<TBIPushButton*>(m_next);
             p && p->m_group == m_group && (p->m_push.style & 2);
             p = dynamic_cast<TBIPushButton*>(p->m_next))
            p->SetState(0);
    }
    if (m_state != old) {
        if (m_push.mode == 0) {
            m_push.mode = 0x10;     // force a redraw with the new frame
            m_flags |= 0x80001000;
        }
        m_dirty = 1;
    }
    return old;
}

// FUNCTION: PINBALL 0x00441010
unsigned int TBIPushButton::SetStyle(unsigned int style)
{
    unsigned int old = m_push.style;
    m_push.style = style;
    if (style & 0x18)               // these styles want events even when the mouse is elsewhere
        m_flags |= TBHS_ALWAYS;
    else
        m_flags &= ~TBHS_ALWAYS;
    return old;
}

// how: 1 set bits, 0 clear bits, -1 toggle bits. Returns the old style.
// FUNCTION: PINBALL 0x00441040
unsigned int TBIPushButton::ModifyStyle(unsigned int bits, int how)
{
    unsigned int old = GetStyle();
    if (how == 1)
        SetStyle(old | bits);
    else if (how == 0)
        SetStyle(~bits & old);
    else if (how == -1)
        SetStyle(old ^ bits);
    return old;
}

// Returns the old state, or -1 if id is not a push button.
// FUNCTION: PINBALL 0x004410b0
int __fastcall TBButtonSetState(unsigned int id, int state)
{
    TBIPushButton* b = dynamic_cast<TBIPushButton*>(TBButtonFind(id));
    if (b)
        return b->SetState(state);
    return -1;
}

// FUNCTION: PINBALL 0x004410f0
int TBIPushButton::GetState()
{
    return m_state;
}

// FUNCTION: PINBALL 0x00441100
unsigned int TBIPushButton::GetStyle()
{
    return m_push.style;
}

// FUNCTION: PINBALL 0x00441110
void __fastcall TBButtonSetOn(unsigned int id, int on)
{
    TBHotspot* h = TBHotspotFind(id, 0);
    if (h && (h->m_flags & TBHS_BUTTON))
        ((TBIButton*)h)->SetOn(on);
}

// Shows the last animation frame when on, the first when off.
// FUNCTION: PINBALL 0x00441130
void TBIButton::SetOn(int on)
{
    m_state = on != 0;
    unsigned int old = m_frame;
    m_frame = m_firstFrame + (on ? m_numFrames - 1 : 0);
    if (old != m_frame)
        m_dirty = 1;
}
