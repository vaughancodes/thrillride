// TBIEditButton / TBITextBox (0x43a350-0x43e3c0, partial).
// Single- or multi-line edit field on an interface button. The text lives in a TBArray<char>;
// a TBTextControl (font or bitmap font) lays it out and draws it. Positions are byte offsets
// into the text; m_scrollX (single line) and m_topLine (multi line) scroll the view. Lots of
// functions temporarily point the text control at the display text and the button's text rect,
// do the layout query, then restore it.
#include "toolbox/tbeditbtn.h"
#include "toolbox/tbstring.h"
#include "toolbox/tbfile.h"
#include "toolbox/tbmsg.h"
#include "toolbox2/tbtimer.h"
#include "toolbox/tbfont.h"
#include "toolbox/tbbitmap.h"
#include "toolbox/tbextern.h"
#include "toolbox/tbbfile.h"
#define TBRECT_DEFINED
#include "pinball/tbbuffer.h"
#include <stdlib.h>
#include <string.h>

char* __fastcall TBPathExt(const char* path);                     // 0x456a50
char* __fastcall TBRelativePath(const char* base, const char* path); // 0x4568b0
extern unsigned int g_tbBitmapOption;                               // 0x489b04
extern unsigned int g_tbButtons[3];   // 0x48aa00 left button: 1 down, 2 pressed, 4 double, 8 held
extern int g_tbKey;                   // 0x48aa14 virtual key of this frame
extern int g_tbChar;                  // 0x48aa24 character of this frame
extern int g_tbShift;                 // 0x48aa2c 1 ctrl, 2 alt, 4 shift
extern TBCountDownTimer g_tbFrameTimer;     // 0x48b2a8 caret blink
static HCURSOR s_tbEditCursor;              // 0x48b2d4 I-beam
void __fastcall TBSound_Play(int id, int prio, int flags, int pan, int vol, int freq);  // 0x004411d0

static inline unsigned int TimerGet(TBTimer* t, int reset) { return t->Get(reset); }
// DECOMP: reading m_autoReset inside the inline (not as the caller's argument) picks ecx for it.
static inline unsigned int TimerGetAuto(TBTimer* t) { return t->Get(t->m_autoReset); }
static inline unsigned int TimerAdjust(TBTimer* t, int ms) { return t->Adjust(ms); }

// Reads the edit-specific record after the TBIButton one: flags, style, max length, margins,
// password char, 3 colour pairs, initial text and the font/bitmap-font file name.
// FUNCTION: PINBALL 0x0043a350
TBIEditButton::TBIEditButton(TBInterface* itf, int type, TBFile* file)
    : TBIButton(itf, type, file), m_text(5)
{
    Reset();
    if (file) {
        int v;
        char name[0x12c];
        file->Read(&v, 4);
        file->Read(&v, 4);
        m_textFlags = v;
        file->Read(&v, 4);
        m_style = v;
        file->Read(&v, 4);
        m_maxLength = v;
        file->Read(&v, 2);
        m_marginL = (short)v;
        file->Read(&v, 2);
        m_marginT = (short)v;
        file->Read(&v, 2);
        m_marginR = (short)v;
        file->Read(&v, 2);
        m_marginB = (short)v;
        file->Read(&v, 1);
        m_passwordChar = (char)v;
        file->Read(&v, 4);
        m_textColor.fore = v;
        file->Read(&v, 4);
        m_textColor.back = v;
        file->Read(&v, 4);
        m_selColor.fore = v;
        file->Read(&v, 4);
        m_selColor.back = v;
        file->Read(&v, 4);
        m_caretColor.fore = v;
        file->Read(&v, 4);
        m_caretColor.back = v;
        int maxLen = m_maxLength;
        m_maxLength = 0;
        file->Read(&v, 4);
        SetMaxLength(v);
        file->ReadString(m_text.m_count ? &m_text[0] : 0, 0);
        SetMaxLength(maxLen);
        file->ReadString(name, 0);
        int kind = m_textFlags & 7;
        if (kind == 3)
            SetTextControl(new TBFontTextControl(0, 7, 0), name);
        else if (kind == 5)
            SetTextControl(new TBBitmapTextControl(0, 7), name);
        if (m_textCtl) {
            m_textFlags |= 1;
            SetStyle(m_style);
        }
    }
}

// FUNCTION: PINBALL 0x0043a660
TBIEditButton::~TBIEditButton()
{
    SetTextControl(0, 0);
}

// FUNCTION: PINBALL 0x0043a770
void TBIEditButton::Reset()
{
    memset(&m_textCtl, 0, 0x12 * sizeof(int));
    m_caretColor.fore = m_selColor.fore = m_textColor.fore = 0x10000;
    m_maxLength = m_goalPos = m_selStart = m_selEnd = -1;
    m_textColor.back = 0x17fff;
    m_selColor.back = 0x1001f;
    m_topLine = m_scrollX = m_style = 0;
    m_passwordChar = '*';
    m_marginT = m_marginB = m_marginL = m_marginR = 8;
    m_flags |= TBHS_ALWAYS;
    if (m_text.GetCount() == 0)
        m_text.SetSize(1);
}

// flags: 1 mouse over, 2 leave/release, 4 activated by keyboard (select all). m_state bit 0 = caret
// shown (blinks with g_tbFrameTimer), bit 1 = word selected by a double click (swallows the
// following button-down). Returns flags | 0x100 while it has the capture and the mouse is over
// it, | 0x200 when it fires (focus gained / lost, Enter, or a change with style 0x20).
// FUNCTION: PINBALL 0x0043aa30
unsigned int TBIEditButton::OnEvent(unsigned int flags)
{
    if (m_style & TBES_READONLY)
        return 0;

    if (flags & 2) {
        if (g_tbHotspotCapture == this) {
            flags |= 0x200;
            g_tbHotspotCapture = 0;
        }
        m_dirty = 1;
        m_state &= ~1;
        m_mouseSelecting = 0;
        m_selStart = -1;
        m_selEnd = -1;
    } else if (!(g_tbButtons[0] & 6) && !(flags & 4)) {
        if (!g_tbHotspotCapture && m_selEnd != -1) {
            g_tbHotspotCapture = this;
            goto body;
        }
    } else if (!(flags & 5)) {
        // pressed outside: keep the focus only when the press is on our scroll bar
        TBHotspot* sb = (TBHotspot*)m_scrollBar;
        if (!sb)
            return OnEvent(2);
        TBRect r = *sb;
        int mx, my;
        TBInput::GetMouse((TBBufferView*)sb->m_buffer, &mx, &my);
        if (!(mx >= r.x && mx < r.w + r.x && my >= r.y && my <= r.h + r.y))
            return OnEvent(2);
    } else {
        g_tbHotspotCapture = this;
        m_dirty = 1;
        flags |= 0x200;
        m_mouseSelecting = 0;
        if (flags & 4) {
            SetSelection(0, -1);
            if (g_tbKey == VK_UP || g_tbKey == VK_DOWN)   // the arrow key that brought the focus here
                g_tbKey = 0;
        } else {
            int snd = GetColor(2);
            TBSound_Play(snd, 0, 0, 0, -1, 0);
        }
    }

    if (g_tbHotspotCapture == this) {
    body:
        if ((flags & 1) && (g_tbButtons[0] & 4)) {
            // double click: select the word under the mouse (with its trailing blanks)
            int pos;
            {
                TBPoint p(TBInput::s_mouse.x - x, TBInput::s_mouse.y - y);
                pos = PosFromPoint(&p, 0);
            }
            char* s = GetDisplayText();
            m_selStart = m_selEnd = -1;
            int i = 0;
            if (*s) {
                do {
                    if ((unsigned char)s[i] > ' ') {
                        int start = i + m_scrollX;
                        if (start > pos && m_selEnd != 0)
                            break;
                        m_selStart = start;
                        int j = i + 1;
                        if (s[j]) {
                            while (1) {
                                if ((unsigned char)s[j] <= ' ' && (unsigned char)s[j + 1] > ' ')
                                    break;
                                j++;
                                if (!s[j])
                                    break;
                            }
                        }
                        m_selEnd = (s[j] != 0) + m_scrollX + j;
                        if (m_scrollX + j >= pos)
                            break;
                    }
                    i++;
                } while (s[i]);
            }
            m_caretAtLineEnd = 1;
            m_dirty = 1;
            TimerGet(&g_tbFrameTimer, 1);
            Select(true);
            m_state |= 2;
        }

        if ((m_state & 2) && (g_tbButtons[0] & 1))
            g_tbButtons[0] = 0;
        else
            m_state &= ~2;
        if (!(g_tbButtons[0] & 8))
            m_mouseSelecting = 0;
        if (m_mouseSelecting)
            flags |= 1;

        if ((flags & 1) && (g_tbButtons[0] & 3)) {
            AutoScroll();
            TBPoint p(TBInput::s_mouse.x - x, TBInput::s_mouse.y - y);
            int pos = PosFromPoint(&p, 0);
            if (g_tbButtons[0] & 2) {
                m_dirty |= m_selStart != pos;
                if (!(g_tbShift & 4))
                    m_selStart = pos;
                TimerGet(&g_tbFrameTimer, 1);
            }
            if (g_tbButtons[0] & 1) {
                m_dirty |= m_selEnd != pos;
                m_selEnd = pos;
                if (g_tbButtons[0] & 8)
                    m_mouseSelecting = 1;
            }
        }

        int key = g_tbKey, mods = g_tbShift, ch = g_tbChar;
        if (key || ch) {
            if (key == VK_RETURN && mods == 0)
                flags |= 0x200;
            if (OnKey(key, ch, mods) && (m_style & 0x20))
                flags |= 0x200;
        }

        unsigned int t = TimerGetAuto(&g_tbFrameTimer);
        if ((int)g_tbFrameTimer.m_autoReset > 0)
            TimerGet(&g_tbFrameTimer, 1);
        if (!t) {
            m_dirty = 1;
            m_state ^= 1;
        }
        TBIButton::OnEvent(0);
        if (flags & 1) {
            flags |= 0x100;
            if (m_scrollBar)
                TBHotspotSend(((TBHotspot*)m_scrollBar)->m_id, 0);
        }
    }

    if ((flags & 1) && !m_cursor) {
        if (!s_tbEditCursor)
            s_tbEditCursor = LoadCursorA(0, IDC_IBEAM);
        TBInput::SetUserCursor(s_tbEditCursor, m_group);
    }
    return flags;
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

// Draws the button image, then (clipped to the text rect) the background (m_textColor.back, or the
// interface's image behind the button when -1), the text (m_textColor.fore), the selection (background
// m_selColor.back, text m_selColor.fore) one layout line at a time, and the caret '|' (m_caretColor.fore) when it is
// in its visible blink phase.
// FUNCTION: PINBALL 0x0043aeb0
void TBIEditButton::Draw()
{
    TBIButton::Draw();
    if (m_flags & TBHS_HIDDEN)
        return;

    TBRect clip;
    TBRect r;
    m_buffer->GetClipRect(&clip);
    GetTextRect(&r, false);
    r.x += m_textX;
    TBClipTo(&r, &clip);
    if (r.w <= 0 || r.h <= 0)
        return;

    m_buffer->SetClipRect(&r);
    unsigned int oldFlags = m_buffer->SetFlags(8);
    unsigned int oldColor = m_buffer->SetColor(m_textColor.back);
    if (m_textColor.back != -1)
        m_buffer->FillRect(&r);
    else
        TBButtonRedrawRect(m_id, &r, 0);

    char* text = GetDisplayText();
    if (m_textCtl && text) {
        GetTextRect(m_textCtl, false);
        m_textCtl->m_text = text;
        if (m_style & (TBES_MULTILINE | TBES_READONLY)) {
            m_buffer->SetColor(m_textColor.fore);
            m_textCtl->Draw();
        } else {
            TBPoint p = GetCharPos(m_scrollX, (unsigned int)-1, true);
            m_buffer->SetColor(m_textColor.fore);
            m_textCtl->DrawString(text, x + p.x, y + p.y, GetVisibleEnd(false) + 1 - m_scrollX);
        }

        if (m_selStart != -1 && m_selStart != m_selEnd) {
            TBTextLayout layout(m_textCtl, false);
            int a = (m_selStart < m_selEnd ? m_selStart : m_selEnd) - m_scrollX;
            int b = (m_selStart > m_selEnd ? m_selStart : m_selEnd) - m_scrollX;
            int vis = GetVisibleEnd(false) + 1;
            if (a < 0)
                a = 0;
            vis -= m_scrollX;
            bool clipped = b > vis;
            if (clipped)
                b = vis;
            // the layout only covers the lines from g_tbTextLines[0] on
            int end = b;
            if ((unsigned int)(text + a) < (unsigned int)g_tbTextLines[0])
                a = g_tbTextLines[0] - text;
            if ((unsigned int)(text + b) < (unsigned int)g_tbTextLines[0])
                b = g_tbTextLines[0] - text;
            while (a != b) {
                // stop the segment at the next layout line start inside it
                for (unsigned int i = 1; i <= (unsigned int)layout.m_lines; i++) {
                    char* l = g_tbTextLines[i];
                    if ((unsigned int)(text + a) < (unsigned int)l && (unsigned int)(text + b) > (unsigned int)l)
                        b = l - text;
                }
                TBPoint segStart = GetCharPos(m_scrollX + a, (unsigned int)-1, true);
                TBPoint segEnd = GetCharPos(m_scrollX + b - 1, (unsigned int)-1, true);
                segEnd.x += m_textCtl->CharWidth(text[b - 1]);
                if (m_selColor.back != -1) {
                    TBRect hr;
                    hr.x = segStart.x + x;
                    hr.y = y + segStart.y;
                    hr.w = x - hr.x + segEnd.x;
                    hr.h = m_textCtl->GetTextHeight(text + a, b - a);
                    if (clipped && !(m_style & TBES_MULTILINE))
                        hr.w = w - m_marginR - segStart.x;
                    m_buffer->SetColor(m_selColor.back);
                    m_buffer->FillRect(&hr);
                }
                int nl = text[b - 1] == '\n';
                m_buffer->SetColor(m_selColor.fore != -1 ? m_selColor.fore : m_textColor.fore);
                m_textCtl->DrawString(text + a, x + segStart.x, y + segStart.y, b - nl - a);
                a = b;
                b = end;
            }
        }

        if ((m_state & 1) && IsCaretVisible()) {
            TBPoint c = GetCharPos(m_selEnd, (unsigned int)-1, false);
            int right = w - m_marginR;
            if (c.x >= right)
                c.x = right - 1;
            m_buffer->SetColor(m_caretColor.fore != -1 ? m_caretColor.fore : m_textColor.fore);
            m_textCtl->DrawString("|", x - m_textCtl->CharWidth('|') / 2 + c.x, y + c.y, (unsigned int)-1);
        }
    }

    m_buffer->ClearFlags(8);
    m_buffer->SetFlags(oldFlags);
    m_buffer->SetColor(oldColor);
    m_buffer->SetClipRect(&clip);
}

// Retail build: diagnostics compiled out, only the condition survives.
// FUNCTION: PINBALL 0x0043b3a0
bool TBAssert(bool failed, const char* fmt, ...)
{
    return failed;
}

// FUNCTION: PINBALL 0x0043b3b0
bool TBIEditButton::Save(TBFile* file)
{
    const char* path = 0;
    m_textFlags &= ~6;
    if (m_textFlags & 1) {
        if (dynamic_cast<TBFontTextControl*>(m_textCtl)) {
            m_textFlags |= 2;
            if (((TBFontTextControl*)m_textCtl)->m_font)
                path = ((TBResource*)((TBFontTextControl*)m_textCtl)->m_font)->GetPath();
        }
        if (dynamic_cast<TBBitmapTextControl*>(m_textCtl) && ((TBBitmapTextControl*)m_textCtl)->m_table)
            path = ((TBResource*)((TBBitmapTextControl*)m_textCtl)->m_table)->GetPath();
    }
    TBIButton::Save(file);
    {
        int v;
        v = 1000;   // record version
        file->Write(&v, 4);
        v = m_textFlags;
        file->Write(&v, 4);
        v = m_style;
        file->Write(&v, 4);
        v = m_maxLength;
        file->Write(&v, 4);
    }
    {
        short v;
        v = (short)m_marginL;
        file->Write(&v, 2);
        v = (short)m_marginT;
        file->Write(&v, 2);
        v = (short)m_marginR;
        file->Write(&v, 2);
        v = (short)m_marginB;
        file->Write(&v, 2);
    }
    {
        char v;
        v = m_passwordChar;
        file->Write(&v, 1);
    }
    {
        int v;
        v = m_textColor.fore;
        file->Write(&v, 4);
        v = m_textColor.back;
        file->Write(&v, 4);
        v = m_selColor.fore;
        file->Write(&v, 4);
        v = m_selColor.back;
        file->Write(&v, 4);
        v = m_caretColor.fore;
        file->Write(&v, 4);
        v = m_caretColor.back;
        file->Write(&v, 4);
    }
    {
        int v;
        v = TBStrLen(m_text.m_count ? &m_text[0] : 0);
        file->Write(&v, 4);
    }
    file->WriteString(m_text.m_count ? &m_text[0] : 0, 0);
    file->WriteString(TBRelativePath(0, path), 0);
    return g_tbBitmapError != 4;
}

// how & 4: the focus arrives by keyboard: warp the mouse to the right end of the box and send
// it the "activate" event (4). Otherwise tells the focus navigation whether the box keeps the
// arrow key: -1 = consumed (Left/Right while editing; Up/Down while a multi-line box can still
// move the caret or scroll), 0 = let the navigation move the focus.
// FUNCTION: PINBALL 0x0043b660
int TBIEditButton::OnFocus(int how)
{
    if (how & 4) {
        TBButtonMoveMouse(m_id, w - 16, 0x309);
        TBHotspotSend(m_id, 4);
        return 1;
    }
    TBHotspot* cap = g_tbHotspotCapture;
    if (cap && cap != this)
        return 0;
    switch (g_tbKey) {
    case VK_LEFT:
    case VK_RIGHT:
        if (cap == this)
            return -1;
        break;
    case VK_UP:
    case VK_DOWN:
        if (cap == this && (m_style & TBES_MULTILINE) && !(m_style & TBES_READONLY)) {
            int dir = g_tbKey == VK_UP ? -1 : 1;
            int page;
            GetLines(&how, &page);   // DECOMP: total lines go into the dead `how` (its stack slot)
            TBPoint p = GetCharPos(m_selEnd, (unsigned int)-1, false);
            int lh = m_textCtl->CharHeight(' ');
            p.y += lh * dir;
            if (p.y < 0 && m_topLine <= 0)
                return 0;
            if (p.y < GetPageLines() * lh || m_topLine < how - page)
                return -1;
        }
        break;
    }
    return 0;
}

// Replace the text control (deleting the old one and its font/table if we own them). With ctl = 0
// a control is made from the extension of `name`: .tbf = TBFont, .tbb = bitmap font. The font is
// then loaded from `name`, or from its bare file name if that fails.
// FUNCTION: PINBALL 0x0043b7b0
void TBIEditButton::SetTextControl(TBTextControl* ctl, const char* name)
{
    if (m_textCtl) {
        if ((m_textFlags & 2) && dynamic_cast<TBFontTextControl*>(m_textCtl) &&
            ((TBFontTextControl*)m_textCtl)->m_font)
            ((TBResource*)((TBFontTextControl*)m_textCtl)->m_font)->Remove();
        if ((m_textFlags & 4) && dynamic_cast<TBBitmapTextControl*>(m_textCtl) &&
            ((TBBitmapTextControl*)m_textCtl)->m_table)
            ((TBResource*)((TBBitmapTextControl*)m_textCtl)->m_table)->Remove();
        if (m_textFlags & 1) {
            if (m_textCtl)
                delete m_textCtl;
            m_textCtl = 0;
        }
    }
    m_textFlags &= ~7;
    m_textCtl = ctl;
    if (!ctl && !TBStrICmp(TBPathExt(name), ".tbf")) {
        m_textCtl = new TBFontTextControl(0, 7, 0);
        m_textFlags |= 1;
    } else if (!m_textCtl && !TBStrICmp(TBPathExt(name), ".tbb")) {
        m_textCtl = new TBBitmapTextControl(0, 7);
        m_textFlags |= 1;
    }
    ModifyStyle(0, 0);
    if (!name)
        return;
    if (dynamic_cast<TBFontTextControl*>(m_textCtl)) {
        TBFont* f = TBFont::Load(name);
        if (!f)
            f = TBFont::Load(TBPathFileName(name));
        if (f) {
            ((TBFontTextControl*)m_textCtl)->m_font = (TBFontView*)f;
            m_textFlags |= 2;
        }
    }
    if (dynamic_cast<TBBitmapTextControl*>(m_textCtl)) {
        TBBitmapTable* t = TBBitmapTable::Load(name, g_tbBitmapOption);
        if (!t) {
            t = TBBitmapTable::Load(TBPathFileName(name), g_tbBitmapOption);
            if (!t)
                return;
        }
        ((TBBitmapTextControl*)m_textCtl)->m_table = t;
        m_textFlags |= 4;
    }
}

// Rect inside the margins; local = relative to the button.
// FUNCTION: PINBALL 0x0043b9f0
void TBIEditButton::GetTextRect(TBRect* r, bool local)
{
    if (!r)
        return;
    *r = *(TBRect*)this;
    r->x += m_marginL - m_textX;
    r->y += m_marginT;
    r->w -= m_marginR + m_marginL;
    r->h -= m_marginB + m_marginT;
    if (local) {
        r->x -= x + m_textX;
        r->y -= y;
    }
}

// Text position under pt (clamped into the text rect); *line gets the line and the result
// becomes relative to it. The right 3/8 of a character counts as after it.
// FUNCTION: PINBALL 0x0043baa0
int TBIEditButton::PosFromPoint(TBPoint* pt, int* line)
{
    int pos = -1;
    if (m_textCtl) {
        TBRect saved = *m_textCtl;
        const char* text = m_textCtl->m_text;
        m_textCtl->m_text = GetDisplayText();
        GetTextRect(m_textCtl, true);
        m_textCtl->x += m_textX;
        if (pt->x < m_textCtl->x)
            pt->x = m_textCtl->x;
        if (pt->x >= m_textCtl->x + m_textCtl->w)
            pt->x = m_textCtl->x + m_textCtl->w - 1;
        if (pt->y < m_textCtl->y)
            pt->y = m_textCtl->y;
        if (pt->y >= m_textCtl->y + m_textCtl->h)
            pt->y = m_textCtl->y + m_textCtl->h - 1;
        if (!(m_style & TBES_MULTILINE))
            pt->y = m_textCtl->y;
        const char* p = m_textCtl->HitTest(pt->x, pt->y);
        if (p) {
            pos = p + (m_scrollX - (int)m_textCtl->m_text) - (const char*)0;
            TBPoint cp = GetCharPos(pos, (unsigned int)-1, true);
            int cw = m_textCtl->CharWidth(*p);
            if (cp.x + cw > m_textCtl->w + m_textCtl->x) {
                p--;
                pos--;
                cp.x -= cw;
                cw = m_textCtl->CharWidth(*p);
            }
            bool after = false;
            if (*p && pt->x >= cw * 5 / 8 + cp.x) {
                p++;
                pos++;
                after = true;
            }
            TBTextLayout layout(m_textCtl, false);
            unsigned int i;
            m_caretAtLineEnd = false;
            for (i = 1; i <= (unsigned int)layout.m_lines; i++) {
                if (!after || m_caretAtLineEnd)
                    break;
                m_caretAtLineEnd = g_tbTextLines[i] == p;
            }
            if (line) {
                *line = 0;
                for (i = 0; i < (unsigned int)layout.m_lines; i++) {
                    if (p < g_tbTextLines[i + 1])
                        break;
                    *line++;
                }
                pos = p - g_tbTextLines[*line];
                *line += m_topLine;
            }
        }
        m_textCtl->m_text = text;
        *(TBRect*)m_textCtl = saved;
    }
    return pos;
}

// Caret coordinates for text position pos (optionally on a given line).
// FUNCTION: PINBALL 0x0043bd10
TBPoint TBIEditButton::GetCharPos(int pos, unsigned int line, bool raw)
{
    TBRect r;
    GetTextRect(&r, true);
    int x = r.x;
    int y = r.y;
    if (m_textCtl) {
        TBRect saved = *m_textCtl;
        const char* text = m_textCtl->m_text;
        m_textCtl->m_text = GetDisplayText();
        pos -= m_scrollX;
        if (pos < 0)
            pos = 0;
        GetTextRect(m_textCtl, true);
        const char* s = m_textCtl->m_text;
        int len = TBStrLen(s);
        if (line != (unsigned int)-1 && (m_style & TBES_MULTILINE)) {
            TBTextLayout layout(m_textCtl, false);
            if (line >= (unsigned int)layout.m_lines)
                line = layout.m_lines - 1;
            if ((int)line >= 0) {
                s = g_tbTextLines[line];
                len = g_tbTextLines[line + 1] - s;
            }
        }
        if (pos > 0) {
            if (pos < len)
                len = pos;
            s += len;
        }
        bool wrapped = false;
        if (m_caretAtLineEnd && !raw) {
            TBTextLayout layout(m_textCtl, false);
            for (unsigned int i = 1; i <= (unsigned int)layout.m_lines; i++) {
                if (g_tbTextLines[i] == s) {
                    wrapped = *--s != '\n';
                    break;
                }
            }
        }
        TBRect caret;
        m_textCtl->GetCaret(s, &caret, false);
        x = m_textX + caret.x;
        y = caret.y;
        if (wrapped)
            x += m_textCtl->CharWidth(*s);
        m_textCtl->m_text = text;
        *(TBRect*)m_textCtl = saved;
    }
    return TBPoint(x, y);
}

// Last text position that is still visible (single-line scrolling).
// FUNCTION: PINBALL 0x0043bf10
int TBIEditButton::GetVisibleEnd(bool exact)
{
    int end = m_scrollX;
    if (m_textCtl) {
        TBRect saved = *m_textCtl;
        const char* text = m_textCtl->m_text;
        m_textCtl->m_text = GetDisplayText();
        GetTextRect(m_textCtl, true);
        TBTextLayout layout(m_textCtl, false);
        const char* p = g_tbTextLines[layout.m_lines];
        if (!p) {
            end = TBStrLen(m_textCtl->m_text) + m_scrollX;
        } else {
            p--;
            end = m_scrollX - (int)m_textCtl->m_text + (int)p;
            int right = m_textCtl->w + m_textCtl->x;
            while (end > m_scrollX) {
                int cx = GetCharPos(end, (unsigned int)-1, true).x;
                if (!exact)
                    cx += m_textCtl->CharWidth(*p);
                if (cx < right)
                    break;
                end--;
                p--;
            }
        }
        m_textCtl->m_text = text;
        *(TBRect*)m_textCtl = saved;
    }
    return end;
}

// FUNCTION: PINBALL 0x0043c070
void TBIEditButton::SetText(const char* text, int len)
{
    if (!text)
        text = "";
    char* buf = _strdup(text);
    char* src = buf;
    char* dst = buf;
    while (*src) {
        if (*src == '\\') {
            src++;
            switch (*src) {
            case 'n':
                *src = '\n';
                break;
            case 'r':
                goto next;
            case 't':
                *src = '\t';
                break;
            }
        }
        *dst++ = *src;
    next:
        src++;
    }
    if (len == 0)
        len = TBStrLen(buf);
    if (len != -1)
        SetMaxLength(len);
    unsigned int caret = m_selEnd;
    SetSelection(0, -1);
    Insert(buf);
    m_modified = 0;
    m_topLine = 0;
    m_selEnd = caret < (unsigned int)TBStrLen(m_text.GetCount() ? &m_text[0] : 0) ? caret : TBStrLen(m_text.GetCount() ? &m_text[0] : 0);
    Select(false);
    free(buf);
}

static char* s_tbEditDisplay;   // 0x48b2b8

// Text as displayed from the scroll position: password fields show m_passwordChar for every
// character (from a shared static buffer).
// FUNCTION: PINBALL 0x0043c1a0
char* TBIEditButton::GetDisplayText()
{
    char* p;
    if (m_text.m_count)
        p = &m_text[0];
    else
        p = 0;
    if (m_style & TBES_PASSWORD) {
        int len = TBStrLen(p);
        p = s_tbEditDisplay = (char*)realloc(s_tbEditDisplay, len + 1);
        p[len] = 0;
        if (len)
            memset(s_tbEditDisplay, (unsigned char)m_passwordChar, len);
    }
    if (m_style & TBES_MULTILINE)
        m_scrollX = 0;
    else
        m_topLine = 0;
    return p + m_scrollX;
}

// FUNCTION: PINBALL 0x0043c270
int TBIEditButton::GetPageLines()
{
    int total, page;
    GetLines(&total, &page);
    return page;
}

inline int TBMin(int a, int b) { return a < b ? a : b; }
inline int TBMax(int a, int b) { return a > b ? a : b; }

// FUNCTION: PINBALL 0x0043c290
int TBIEditButton::SetMaxLength(int len)
{
    if (len == -1 || len == m_maxLength) {
        m_maxLength = len;
        return len;
    }
    m_text.SetSize(len + 1);
    m_text[len] = 0;
    m_dirty = 1;
    m_maxLength = len;
    return len;
}

// FUNCTION: PINBALL 0x0043c4b0
void TBIEditButton::SetMargins(int l, int t, int r, int b)
{
    m_marginL = l;
    m_marginT = t;
    m_marginR = r;
    m_marginB = b;
    m_dirty = 1;
}

// Map edit styles onto text control flags (alignment, wrapping, centring).
// FUNCTION: PINBALL 0x0043c4f0
unsigned int TBIEditButton::SetStyle(unsigned int style)
{
    unsigned int old = m_style;
    m_style = style;
    if (m_textCtl) {
        unsigned int flags;
        if (style & 8)
            flags = TBTC_CENTER;
        else
            flags = (style & 0x10) ? TBTC_RIGHT : 8;
        if (style & TBES_MULTILINE)
            flags |= TBTC_NOWRAP;
        if (!(style & 0x40))
            flags |= 0x80;
        if (!(style & 0x80))
            flags |= 0x100;
        if (style & 0x200)
            flags |= TBTC_HCENTER;
        if (style & 0x100)
            flags |= TBTC_VCENTER;
        m_textCtl->m_flags = flags;
    }
    m_dirty |= m_style != old;
    return old;
}

// FUNCTION: PINBALL 0x0043c580
unsigned int TBIEditButton::ModifyStyle(unsigned int bits, int mode)
{
    unsigned int old = m_style;
    if (mode == 1)
        SetStyle(old | bits);
    else if (mode == 0)
        SetStyle(~bits & old);
    else if (mode == -1)
        SetStyle(old ^ bits);
    return old;
}

// FUNCTION: PINBALL 0x0043c5e0
void TBIEditButton::SetSelection(int start, int end)
{
    if (start < 0)
        start = -1;
    if (end < 0) {
        char* t;
        if (m_text.m_count)
            t = &m_text[0];
        else
            t = 0;
        end = TBStrLen(t);
    }
    m_selStart = start;
    m_selEnd = end;
    m_dirty = 1;
    Select(false);
    m_selEnd = end;
    m_selStart = start;
}

// DECOMP: kept as an inline helper: with the block open-coded, Insert has enough inline budget to
// open-code TBArray::Decrement in SetSize (the original calls it).
static inline bool TBEditDeleteSel(TBIEditButton* e, int& len)
{
    if (e->m_selStart >= 0 && e->m_selEnd >= 0 && e->m_selStart != e->m_selEnd) {
        int lo = TBMin(e->m_selStart, e->m_selEnd);
        int hi = TBMax(e->m_selStart, e->m_selEnd);
        memcpy(&e->m_text[lo], &e->m_text[hi], len - hi);
        if (e->m_selStart < e->m_selEnd)
            e->m_selEnd = e->m_selStart;
        e->m_selStart = -1;
        len += lo - hi;
        return true;
    }
    return false;
}

// Replace the selection with text (0 = just delete it) at the caret, up to the max length;
// grows the buffer when unlimited.
// FUNCTION: PINBALL 0x0043c660
int TBIEditButton::Insert(const char* text)
{
    int len = TBStrLen(m_text.m_count ? &m_text[0] : 0) + 1;
    bool changed = false;
    if (TBEditDeleteSel(this, len))
        changed = true;
    int n = TBStrLen(text);
    if (n + len > (m_maxLength == -1 ? len : m_maxLength + 1)) {
        if (m_maxLength == -1)
            m_text.SetSize(n + len);
        else
            n = m_maxLength - len;
    }
    if (n > 0) {
        m_selEnd = m_selEnd < 0 ? 0 : m_selEnd;
        memmove(&m_text[m_selEnd + n], &m_text[m_selEnd], len - m_selEnd);
        memcpy(&m_text[m_selEnd], text, n);
        m_selStart = -1;
        m_selEnd += n;
        changed = true;
    } else if (!changed) {
        return n;
    }
    m_dirty = 1;
    if (changed) {
        if (m_textCtl)
            TBTextLayout layout(m_textCtl, true);
        m_goalPos = -1;
        Select(false);
        m_modified = 1;
        return n;   // DECOMP: own return in the changed block (keeps n in edi)
    }
    return n;
}

// Scroll so the caret is visible: single-line fields scroll m_scrollX (8 characters of lead
// either way), multi-line ones move m_topLine one line at a time until the caret is on screen.
// FUNCTION: PINBALL 0x0043c9c0
void TBIEditButton::Select(bool restore)
{
    if (m_selEnd == -1)
        return;
    int caret = m_selEnd;
    int top = m_topLine;
    int scroll = m_scrollX;
    int wasEnd = m_caretAtLineEnd;
    unsigned int style = m_style;
    m_caretAtLineEnd = !(style & TBES_MULTILINE);
    if (!(style & TBES_MULTILINE) || !m_textCtl || m_selEnd < 0) {
        if (style & 0x400) {
            if (m_selEnd - 1 > GetVisibleEnd(false)) {
                const char* p = GetDisplayText();
                unsigned int target = m_selEnd + 7;
                if (target > (unsigned int)TBStrLen(m_text.m_count ? &m_text[0] : 0))
                    target = TBStrLen(m_text.m_count ? &m_text[0] : 0);
                while (*p++) {
                    if ((int)target <= GetVisibleEnd(false))
                        break;
                    m_caretAtLineEnd = true;
                    m_scrollX++;
                }
            }
            if (m_selEnd < m_scrollX) {
                m_scrollX = m_selEnd - 8;
                if (m_scrollX < 0)
                    m_scrollX = 0;
                if (m_textCtl) {
                    const char* p = GetDisplayText();
                    int end = m_selEnd;
                    int w = m_textCtl->w;
                    while (m_scrollX < end) {
                        if (m_textCtl->GetTextWidth(p, end - m_scrollX, 0) <= w)
                            break;
                        m_scrollX++;
                        p++;
                        end = m_selEnd;
                    }
                }
            }
        } else {
            if (m_selEnd < 0)
                m_selEnd = 0;
            int end = GetVisibleEnd(false);
            if (m_selEnd > end)
                m_selEnd = end;
        }
    } else {
        const char* text = m_textCtl->m_text;
        TBRect saved = *m_textCtl;
        unsigned int flags = m_textCtl->m_flags;
        m_textCtl->m_text = GetDisplayText();
        m_textCtl->m_flags &= ~0x80;
        GetTextRect(m_textCtl, true);
        while (1) {
            m_textCtl->m_skipLines = m_topLine;
            TBTextLayout layout(m_textCtl, false);
            if ((unsigned int)layout.m_lines <= 0)
                break;
            int t = m_topLine;
            if (t > 0 && m_textCtl->m_text + m_selEnd < g_tbTextLines[0]) {
                m_topLine = t - 1;
                continue;
            }
            const char* e = g_tbTextLines[layout.m_lines];
            if (!e)
                break;
            if (m_textCtl->m_text + m_selEnd > e) {
                m_topLine = t + 1;
                continue;
            }
            // DECOMP: the caret pointer is written out at each use, not kept in a local.
            if (wasEnd || m_textCtl->m_text + m_selEnd != e)
                break;
            m_topLine = t + 1;
        }
        m_textCtl->m_text = text;
        *(TBRect*)m_textCtl = saved;
        m_textCtl->m_flags = flags;
    }
    m_dirty |= !(m_selEnd == caret && m_scrollX == scroll && m_topLine == top);
    if (restore)
        m_caretAtLineEnd = wasEnd;
}

// FUNCTION: PINBALL 0x0043cd50
bool TBIEditButton::IsCaretVisible()
{
    bool found = false;
    if (m_textCtl && !(m_style & TBES_READONLY)) {
        TBRect saved = *m_textCtl;
        const char* text = m_textCtl->m_text;
        m_textCtl->m_text = GetDisplayText();
        GetTextRect(m_textCtl, false);
        TBTextLayout layout(m_textCtl, false);
        const char* caret = m_textCtl->m_text + (m_selEnd - m_scrollX);
        if (caret >= g_tbTextLines[0]) {
            for (unsigned int i = 1; !found && i <= (unsigned int)layout.m_lines; i++)
                found = !g_tbTextLines[i] || caret < g_tbTextLines[i];
        }
        m_textCtl->m_text = text;
        *(TBRect*)m_textCtl = saved;
    }
    return found;
}

// FUNCTION: PINBALL 0x0043ce70
int TBIEditButton::SetTopLine(int line)
{
    int old = m_topLine;
    int total, page;
    GetLines(&total, &page);
    if (line < 0)
        line = 0;
    if (line >= total - page)
        line = total - page;
    if (m_topLine != line) {
        m_dirty = 1;
        m_topLine = line;
        if (m_textCtl)
            m_textCtl->m_skipLines = line;
    }
    return old;
}

// FUNCTION: PINBALL 0x0043cee0
int TBIEditButton::GetLines(int* total, int* page)
{
    int t = 1;
    int n = 1;
    if (m_textCtl && (m_style & TBES_MULTILINE)) {
        TBRect saved = *m_textCtl;
        const char* text = m_textCtl->m_text;
        unsigned int flags = m_textCtl->m_flags;
        m_textCtl->m_text = GetDisplayText();
        m_textCtl->m_flags &= ~0x80;
        GetTextRect(m_textCtl, false);
        t = m_textCtl->GetExtent(0, 0);
        TBTextLayout layout(m_textCtl, false);
        n = layout.m_lines;
        m_textCtl->m_text = text;
        m_textCtl->m_flags = flags;
        *(TBRect*)m_textCtl = saved;
    }
    if (total)
        *total = t;
    if (page)
        *page = n;
    return m_topLine;
}

// FUNCTION: PINBALL 0x0043d000
void TBIEditButton::ScrollBy(int delta)
{
    if (!delta)
        return;
    if (m_style & TBES_MULTILINE) {
        SetTopLine(m_topLine + delta);
        return;
    }
    if (m_style & 0x400) {
        int old = m_selEnd;
        if (delta < 0 && m_scrollX)
            m_selEnd = m_scrollX - 1;
        if (delta > 0) {
            int end = GetVisibleEnd(true);
            char* t;
            if (m_text.m_count)
                t = &m_text[0];
            else
                t = 0;
            int len = TBStrLen(t);
            if (end < len)
                m_selEnd = end + 1;
            if (m_selEnd == old && m_selEnd < len)
                m_selEnd++;
        }
        if (m_selEnd != old) {
            Select(false);
            m_selEnd = old;
            Select(false);
        }
    }
}


// While mouse-selecting outside the text rect, scroll at a rate that grows with the distance
// (1000 / (d/8 + 4) ms per step).
// FUNCTION: PINBALL 0x0043d0e0
void TBIEditButton::AutoScroll()
{
    static TBTimer s_timer((unsigned int)-1, 1);
    if (!m_mouseSelecting) {
        TimerGet(&s_timer, 1);
        return;
    }
    TBRect r;
    GetTextRect(&r, false);
    int d;
    if (m_style & TBES_MULTILINE) {
        d = TBInput::s_mouse.y - r.y - r.h;
        if (d < 0) {
            d = TBInput::s_mouse.y - r.y;
            if (d > 0)
                return;
        }
    } else {
        if (!(m_style & 0x400))
            return;
        d = TBInput::s_mouse.x - r.w - r.x;
        if (d < 0) {
            d = TBInput::s_mouse.x - r.x;
            if (d > 0)
                return;
        }
    }
    if (d == 0)
        return;
    int dir = (d > 0) - (d < 0);
    if (d < 0)
        d = -d;
    int t = s_timer.TBTimer::Get(0);
    int step = 1000 / (d / 8 + 4);
    for (; t > step; t -= step)
        ScrollBy(dir);
    TimerAdjust(&s_timer, t);
}

// atexit destructor of AutoScroll's s_timer (inlined ~TBTimer: vptr reset).
// FUNCTION: PINBALL 0x0043d220
// SYMBOL: _$E7

// FUNCTION: PINBALL 0x0043d230
int TBIEditButton::TrimToFit()
{
    int removed = 0;
    if (m_textCtl && !(m_style & 0x406)) {
        if (TBStrLen(m_text.m_count ? &m_text[0] : 0)) {
            TBTextLayout layout(0, false);
            m_textCtl->m_flags |= TBTC_NOWRAP;
            m_textCtl->m_text = GetDisplayText();
            int width = w - m_marginR - m_marginL;
            bool ok = layout.Compute(m_textCtl, true);
            while (ok && ((unsigned int)layout.m_lines > 1 || layout.m_width > width)) {
                int pos = m_selEnd;
                if (pos < 1)
                    pos = 1;
                removed++;
                m_selEnd--;
                m_text.Remove(pos - 1);
                m_textCtl->m_text = GetDisplayText();
                if (!TBStrLen(m_textCtl->m_text))
                    break;
                ok = layout.Compute(m_textCtl, true);
            }
            m_textCtl->m_flags &= ~TBTC_NOWRAP;
            if (removed)
                m_dirty |= 1;
        }
    }
    return removed;
}

// Clipboard file (toolbox2, include/toolbox2/tbbmp2.h): a TBBFile on a temp copy of the
// clipboard contents. vtable 0x467930, size 0xa0.
// DECOMP: (members grouped in a sub-struct: with them inline, SetMaxLength above loses its match - MSVC6
// regalloc tie-break noise.)
struct TBClipboardInfo {
    bool m_write;           // +0x48 opened for writing
    char m_format[0x50];    // +0x49 clipboard format name ("TEXT" = CF_TEXT)
    void* m_textFile;       // +0x9c FILE* of the plain-text copy
};
class TBClipboard : public TBBFile {
public:
    bool Open(const char* format, const char* mode);   // 0x456a70
    int Close();                                        // 0x456c20
    TBClipboardInfo m_info; // +0x48
};

extern TBCountDownTimer g_tbFrameTimer;     // 0x48b2a8
extern char g_tbEmptyString[];              // 0x477f68

// FUNCTION: PINBALL 0x0043d420
// Keyboard input: vk = virtual key, ch = translated character, mods: 1 ctrl, 2 alt, 4 shift, 8.
// Returns 0 unhandled, 1 changed, 2 caret moved, 3 deleted, 4 copied.
unsigned int TBIEditButton::OnKey(int vk, unsigned int ch, unsigned int mods)
{
    if (m_style & TBES_READONLY)
        return 0;
    int old = m_selEnd;
    unsigned int handled = 0;
    bool scroll = false;

    switch (ch) {
    case 0:
    case 8:
    case 9:
    case 0x11:
    case 0x1b:
        break;
    case '\r':
        if (!(m_style & 0x8000))
            break;
        ch = '\n';
        // fall through
    default:
        if (!(mods & 0xb) && (!(m_style & 0x2000) || (ch >= '0' && ch <= '9'))) {
            if ((m_style & 0x800) && ch >= 'a' && ch <= 'z')
                ch -= 0x20;
            if ((m_style & 0x1000) && ch >= 'A' && ch <= 'Z')
                ch += 0x20;
            char buf[2];
            buf[0] = (char)ch;
            buf[1] = 0;
            handled = Insert(buf) != 0;
        }
        break;
    }

    switch (vk) {
    case 0x21:  // page up / down
    case 0x22: {
        if (!(m_style & 4))
            break;
        Select(true);
        int total, page;
        GetLines(&total, &page);
        TBPoint cp = GetCharPos(m_selEnd, (unsigned int)-1, false);
        m_topLine += ((vk != 0x21 ? 2 : 0) - 1) * page;
        if (m_selEnd != m_goalPos)
            m_goalX = cp.x;
        else
            cp.x = m_goalX;
        if (m_topLine > total - page) {
            int lh = m_textCtl ? m_textCtl->CharHeight(' ') : 0;
            cp.y += (m_topLine - total + page) * lh;
            if (cp.y >= lh * page) {
                cp.x = w;
                m_goalPos = -1;
            }
            m_topLine = total - page;
        }
        if (m_topLine < 0) {
            int lh = m_textCtl ? m_textCtl->CharHeight(' ') : 0;
            cp.y += m_topLine * lh;
            if (cp.y < 0) {
                cp.x = 0;
                m_goalPos = -1;
            }
            m_topLine = 0;
        }
        if (m_textCtl)
            m_textCtl->m_skipLines = m_topLine;
        int pos = PosFromPoint(&cp, 0);
        m_selEnd = pos;
        scroll = true;
        handled = 2;
        if (m_goalPos == -1)
            m_goalX = GetCharPos(pos, (unsigned int)-1, false).x;
        m_goalPos = m_selEnd;
        break;
    }
    case 0x26:  // up / down
    case 0x28: {
        if (!(m_style & 4))
            return OnKey(vk != 0x26 ? 0x27 : 0x25, 0, mods);
        Select(true);
        TBPoint cp = GetCharPos(m_selEnd, (unsigned int)-1, false);
        if (m_textCtl) {
            int lh = m_textCtl->CharHeight(' ');
            cp.y += ((vk != 0x26 ? 2 : 0) - 1) * lh;
            if (cp.y < 0 && m_topLine > 0) {
                cp.y += lh;
                m_textCtl->m_skipLines = --m_topLine;
            }
            int total, page;
            GetLines(&total, &page);
            if (cp.y >= GetPageLines() * lh && m_topLine < total - page) {
                cp.y -= lh;
                m_textCtl->m_skipLines = ++m_topLine;
            }
        }
        if (m_selEnd != m_goalPos)
            m_goalX = cp.x;
        else
            cp.x = m_goalX;
        m_selEnd = m_goalPos = PosFromPoint(&cp, 0);
        scroll = true;
        handled = 2;
        break;
    }
    case 0x27: { // right
        unsigned char* p = (unsigned char*)GetDisplayText();
        p += m_selEnd - m_scrollX;
        while (*p) {
            handled = 2;
            ++p;
            if (++m_selEnd, !(mods & 1))
                break;
            if (*p > ' ' && p[-1] <= ' ')
                break;
        }
        break;
    }
    case 0x25: { // left
        int sel = m_selEnd;
        unsigned char* p = (unsigned char*)GetDisplayText() + (sel - m_scrollX);
        while (sel > 0) {
            handled = 2;
            --p;
            if (sel = --m_selEnd, !(mods & 1))
                break;
            if (*p > ' ' && p[-1] <= ' ')
                break;
        }
        break;
    }
    case 0x24:  // home
        if ((m_style & 4) && !(mods & 1)) {
            TBPoint cp = GetCharPos(m_selEnd, (unsigned int)-1, false);
            cp.x = 0;
            m_selEnd = PosFromPoint(&cp, 0);
            if (!(mods & 4))
                m_selStart = m_selEnd;
        } else {
            m_scrollX = 0;
            m_selEnd = 0;
        }
        handled = 2;
        break;
    case 0x23:  // end
        if ((m_style & 4) && !(mods & 1)) {
            TBPoint cp = GetCharPos(m_selEnd, (unsigned int)-1, false);
            cp.x = 99999;
            m_selEnd = PosFromPoint(&cp, 0);
            scroll = true;
            if (!(mods & 4))
                m_selStart = m_selEnd;
        } else {
            m_selEnd = TBStrLen(m_text.m_count ? &m_text[0] : 0);
            m_scrollX = 0;
        }
        handled = 2;
        break;
    case 'A':
        if (!(mods & 1))
            break;
        SetSelection(0, -1);
        old = m_selEnd;
        handled = 1;
        break;
    case 8:     // backspace
        if (m_selStart == -1 || m_selStart == m_selEnd)
            m_selStart = m_selEnd - 1;
        Insert(0);
        handled = 3;
        break;
    case 0x2e:  // delete
        if (m_selStart == -1 || m_selStart == m_selEnd) {
            char* t = m_text.m_count ? &m_text[0] : 0;
            int sel = m_selEnd;
            if (sel != TBStrLen(t))
                m_selStart = sel + 1;
            if (m_caretAtLineEnd && sel > 0) {
                int s = m_selEnd;
                if (GetDisplayText()[s - 1] == '\n')
                    m_selStart = s - 1;
            }
        }
        Insert(0);
        handled = 3;
        break;
    case 'X':
        if ((mods & 1) && m_selStart != -1 && m_selStart != m_selEnd) {
            OnKey('C', 0, mods);
            OnKey(0x2e, 0, mods);
        }
        break;
    case 'C':
        if ((mods & 1) && m_selStart != -1 && m_selStart != m_selEnd) {
            TBClipboard clip;
            int a = (m_selStart < m_selEnd ? m_selStart : m_selEnd) - m_scrollX;
            int b = (m_selStart > m_selEnd ? m_selStart : m_selEnd) - m_scrollX;
            if (clip.Open("TEXT", "wb")) {
                clip.WriteString(GetDisplayText() + a, b - a);
                clip.WriteString(g_tbEmptyString, 0);
                clip.Close();
                handled = 4;
            }
        }
        break;
    case 'V':
        if (mods & 1) {
            TBClipboard clip;
            if (clip.Open("TEXT", "rb")) {
                int n = m_maxLength;
                if (n == -1)
                    n = clip.GetSize();
                char* buf = (char*)TBMemAlloc(n + 1, 1);
                clip.ReadString(buf, n);
                Insert(buf);
                TBMemFree(buf);
                handled = 1;
            }
        }
        break;
    }

    if (handled && !(mods & 4) && m_selEnd != old && m_selStart != -1)
        m_selStart = m_selEnd;
    else if (handled == 2 && (mods & 4) && m_selEnd != old && m_selStart == -1)
        m_selStart = old;
    if (handled) {
        TrimToFit();
        Select(scroll);
        ((TBTimer*)&g_tbFrameTimer)->Get(1);
        m_dirty = 1;
        m_state |= 1;
    }
    unsigned int snd;
    switch (handled) {
    case 1:
        snd = GetColor(0);
        break;
    case 2:
        snd = GetColor(1);
        break;
    case 3:
        snd = GetColor(3);
        break;
    default:
        return handled;
    }
    TBSound_Play(snd, 0, 0, 0, -1, 0);
    return handled;
}

// FUNCTION: PINBALL 0x0043ddc0
const char* __fastcall TBIEditButton::GetTextById(unsigned int id)
{
    TBIEditButton* b = dynamic_cast<TBIEditButton*>(TBButtonFind(id));
    if (b) {
        if (b->m_text.m_count)
            return &b->m_text[0];
        else
            return 0;
    }
    return 0;
}

// FUNCTION: PINBALL 0x0043de20
bool __fastcall TBIEditButton::SetTextById(unsigned int id, const char* text, int len)
{
    TBIEditButton* b = dynamic_cast<TBIEditButton*>(TBButtonFind(id));
    if (b)
        b->SetText(text, len);
    return b != 0;
}

// FUNCTION: PINBALL 0x0043de60
void TBIEditButton::SetScrollPos(int pos)
{
    SetTopLine(pos);
}

// FUNCTION: PINBALL 0x0043de80
int TBIEditButton::GetScrollPos()
{
    return m_topLine;
}

// FUNCTION: PINBALL 0x0043de90
int TBIEditButton::GetScrollRange()
{
    int total, page;
    GetLines(&total, &page);
    return total - page;
}

// FUNCTION: PINBALL 0x0043dec0
int TBIEditButton::GetPageSize()
{
    return GetPageLines();
}

// FUNCTION: PINBALL 0x0043ded0
void TBIEditButton::Resize(int dw, int dh)
{
    if (dw > 0) {
        dw = m_scrollPad[3];
        dh = m_scrollPad[4];
    }
    w += dw;
    h += dh;
    m_dirty = 1;
    m_scrollPad[3] -= dw;
    m_scrollPad[4] -= dh;
}
