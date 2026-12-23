// TBTextControl / TBFontTextControl (0x43e2f0-0x43ed90). A text control lays its text out in
// its rectangle (word wrap by TBTextLayout, which leaves the line starts in g_tbTextLines)
// and draws/measures through virtuals, so the same layout code serves font text, bitmap
// text and edit boxes (caret placement and mouse hit-testing are here too). The base class
// measures in characters: width = char count, height = 1 per line.
#include "toolbox/tbtextctl.h"
#include "toolbox/tbstring.h"
#include <string.h>

struct TBClipEdges { int left, top, right, bottom; };   // TBBuffer::GetClipEdges layout

// Pixel width with the current font. With TBTC_MNEMONIC the '&' markers don't count ("&&"
// shows as one '&').
// FUNCTION: PINBALL 0x0043e2f0
int TBFontTextControl::GetTextWidth(const char* s, unsigned int len, int raw)
{
    if (!s || !*s)
        return 0;
    if (!m_font)
        m_font = g_tbDisplayView->m_font;
    if (!m_font)
        return 0;
    int w = m_font->TextWidth(s, len, raw);
    if (m_flags & TBTC_MNEMONIC) {
        const char* end = s + ((int)len > 0 ? len : TBStrLen(s));
        int dbl = m_font->TextWidth("&&", -1, 1) - (m_font->TextWidth("&", -1, 1));  // width of one '&'
        for (const char* p = TBStrChr((char*)s, '&'); p && p < end; p = TBStrChr((char*)p, '&')) {
            p++;
            if (*p == '&')
                p++;
            w -= dbl;
        }
    }
    return w;
}

// FUNCTION: PINBALL 0x0043e3c0
int TBFontTextControl::GetTextHeight(const char* s, unsigned int len)
{
    TBFontView* font = m_font;
    if (s && *s && (font || (font = g_tbDisplayView->m_font)))
        return font->TextHeight(s, len);
    return 0;
}

// Draws with the current font. With TBTC_MNEMONIC each "&x" draws x with an underscore
// drawn over it (clipped to x's width), and "&&" draws one '&'.
// DECOMP: the underline block reads p[1] and s = p + 1 is assigned only after it (assigning s
// before the block kept s in esi and x in memory).
// FUNCTION: PINBALL 0x0043e400
void TBFontTextControl::DrawString(const char* s, int x, int y, unsigned int len)
{
    TBFontView* font = m_font;
    if (!s || !*s || !len || (!font && !(font = g_tbDisplayView->m_font)))
        return;
    const char* end = s + ((int)len > 0 ? len : TBStrLen(s));
    if ((m_flags & TBTC_MNEMONIC) && TBStrChr((char*)s, '&') && TBStrChr((char*)s, '&') < end) {
        for (const char* p = TBStrChr((char*)s, '&'); p && p < end - 1;
             p = TBStrChr(*s ? (char*)s + 1 : 0, '&')) {
            font->DrawText(g_tbDisplayView, s, x, y, p - s);
            x += font->TextWidth(s, p - s, 1);
            if (p[1] != '&') {
                char ch[2];
                ch[0] = p[1];
                ch[1] = 0;
                int cw = font->TextWidth(ch, -1, 1);
                int uw = font->TextWidth("_", -1, 1);
                if (cw && uw) {
                    TBClipEdges clip;
                    g_tbDisplayView->GetClipEdges((TBRect*)&clip);
                    TBClipEdges r = clip;
                    r.right = x + cw;
                    if (cw <= uw - 2)
                        r.right++;
                    if (r.right >= r.left) {
                        g_tbDisplayView->SetClipEdges((TBRect*)&r);
                        font->DrawText(g_tbDisplayView, "_", x - (cw <= uw - 2), y, -1);
                        g_tbDisplayView->SetClipEdges((TBRect*)&clip);
                    }
                }
            }
            s = p + 1;
        }
        font->DrawText(g_tbDisplayView, s, x, y, end - s);
        return;
    }
    font->DrawText(g_tbDisplayView, s, x, y, len);
}

// FUNCTION: PINBALL 0x0043e620
TBTextControl::TBTextControl(const char* text, unsigned int flags)
{
    memset(&m_text, 0, 3 * sizeof(int));
    m_text = text;
    m_flags = flags;
}

// FUNCTION: PINBALL 0x0043e660
int TBTextControl::MeasureWord(const char* s, int* w, int* h, int raw)
{
    if (!s)
        return 0;
    int n = 0;
    while ((unsigned char)s[n] > ' ')
        n++;
    *w = GetTextWidth(s, n, raw);
    *h = GetTextHeight(s, n);
    return n;
}

// FUNCTION: PINBALL 0x0043e6b0
int TBTextControl::GetTextWidth(const char* s, unsigned int len, int raw)
{
    int n = 0;
    while (len && s && *s) {
        s++;
        len--;
        n++;
    }
    return n;
}

// FUNCTION: PINBALL 0x0043e6e0
int TBTextControl::GetTextHeight(const char* s, unsigned int len)
{
    return s != 0;
}

// Draws each laid-out line, trailing whitespace trimmed, aligned per TBTC_* flags.
// FUNCTION: PINBALL 0x0043e6f0
void TBTextControl::Draw()
{
    TBTextLayout lay(0, false);
    if (!lay.Compute(this, false))
        return;
    int x = this->x;
    int y = this->y;
    if (m_flags & (TBTC_HCENTER | TBTC_CENTER))
        x += (w - lay.m_width) / 2;
    else if (m_flags & TBTC_RIGHT)
        x += w - lay.m_width;
    if (m_flags & TBTC_VCENTER)
        y += (h - lay.m_height) / 2;
    char** line = g_tbTextLines;
    int n = lay.m_lines;
    while (*line && n--) {
        int len;
        const char* e = line[1];
        if (e) {
            e--;
            while (e > line[0] && (unsigned char)*e <= ' ')
                e--;
            e++;
        }
        if (e)
            len = e - line[0];
        else
            len = -1;
        int dx = 0;
        if (m_flags & (TBTC_RIGHT | TBTC_CENTER)) {
            dx = lay.m_width - GetTextWidth(line[0], len, 1);
            if (m_flags & TBTC_CENTER)
                dx /= 2;
        }
        if (*line[0] && *line[0] != '\n')
            DrawString(line[0], x + dx, y, len);
        y += GetTextHeight(line[0], len);
        line++;
    }
}

// FUNCTION: PINBALL 0x0043e850
void TBTextControl::DrawString(const char* s, int x, int y, unsigned int len)
{
}

// Caret rectangle (one character cell) for text position pos. Returns 0 if pos is outside
// the text, 2 if the caret wrapped to the start of the next line (after a trailing space or
// newline, when wrap is set), else 1.
// FUNCTION: PINBALL 0x0043e860
int TBTextControl::GetCaret(const char* pos, TBRect* caret, bool wrap)
{
    TBTextLayout lay(0, false);
    if (!pos || !m_text || pos < m_text || pos > m_text + TBStrLen(m_text)
        || !lay.Compute(this, false))
        return 0;
    int x = this->x;
    int y = this->y;
    int right;
    int result = 1;
    int lh;
    if (m_flags & (TBTC_HCENTER | TBTC_CENTER))
        x += (w - lay.m_width) / 2;
    else if (m_flags & TBTC_RIGHT)
        x += w - lay.m_width;
    if (m_flags & TBTC_VCENTER)
        y += (h - lay.m_height) / 2;
    char** line = g_tbTextLines;
    const char* next = line[1];
    while (next && *next && (pos > next || (pos == next && *pos))) {
        y += GetTextHeight(line[0], next - line[0]);
        line++;
        next = line[1];
    }
    int len = TBStrLen(line[0]);
    const char* e = line[1];
    if (e) {
        e--;
        while (e > line[0] && (unsigned char)*e <= ' ')
            e--;
        len = e + 1 - line[0];
    }
    int cx = 0;
    if (m_flags & (TBTC_RIGHT | TBTC_CENTER)) {
        cx = lay.m_width - GetTextWidth(line[0], len, 1);
        if (m_flags & TBTC_CENTER)
            cx /= 2;
    }
    cx += GetTextWidth(line[0], pos - line[0], 0);
    lh = GetTextHeight(line[0], pos - line[0]);
    right = lay.m_width;
    if (!(m_flags & TBTC_NOWRAP) && *pos == ' ') {
        const char* p = pos;
        int sw = CharWidth(' ');
        while (*p == ' ') {
            right += sw;
            if (p-- == line[0])
                break;
        }
        if (right > w)
            right = w;
    }
    if (cx >= right && *pos >= ' ' && wrap) {
        cx = 0;
        y += lh;
        result = 2;
    }
    if (!*pos && pos[-1] == '\n') {
        y += lh;
        result = 2;
        cx = 0;
        if (m_flags & TBTC_CENTER)
            cx = lay.m_width / 2;
        else if (m_flags & TBTC_RIGHT) {
            cx = lay.m_width;
            if (!(m_flags & TBTC_HCENTER))
                cx = w;
        }
    } else if (!*pos && pos[-1] <= ' ' && cx + x + CharWidth(' ') >= w + this->x) {
        result = 2;
        y += lh;
        cx = 0;
    }
    if (caret) {
        caret->x = cx + x;
        caret->y = y;
        caret->w = CharWidth(*pos);
        caret->h = CharHeight(*pos);
    }
    return result;
}

// Text position under point (px, py), in the same coordinates as the control's rectangle.
// FUNCTION: PINBALL 0x0043eb30
const char* TBTextControl::HitTest(int px, int py)
{
    TBTextLayout lay(0, false);
    if (!m_text)
        return 0;
    if (!lay.Compute(this, false))
        return 0;
    int x = this->x;
    int y = this->y;
    if (m_flags & (TBTC_HCENTER | TBTC_CENTER))
        x += (w - lay.m_width) / 2;
    else if (m_flags & TBTC_RIGHT)
        x += w - lay.m_width;
    if (m_flags & TBTC_VCENTER)
        y += (h - lay.m_height) / 2;
    char** line = g_tbTextLines;
    const char* next = line[1];
    while (next && *next) {
        y += GetTextHeight(line[0], next - line[0]);
        if (y > py)
            break;
        next = line[2];
        line++;
    }
    int len = TBStrLen(line[0]);
    const char* e = line[1];
    if (e) {
        e--;
        while (e > line[0] && (unsigned char)*e <= ' ')
            e--;
        len = e + 1 - line[0];
    }
    int dx = 0;
    if (m_flags & (TBTC_RIGHT | TBTC_CENTER)) {
        dx = lay.m_width - GetTextWidth(line[0], len, 1);
        if (m_flags & TBTC_CENTER)
            dx /= 2;
    }
    if (px < dx + x || !*line[0])
        return line[0];
    const char* p = line[0];
    if (*p++) {
         while (1) {
            if (px < GetTextWidth(line[0], p - line[0], 0) + dx + x)
                break;
            if (line[1] && p >= line[1])
                break;
            if (!*p++)
                break;
        }
    }
    return p - 1;
}

// Unwrapped size of the whole text; returns the line count. Re-runs the layout with the
// real settings afterwards so g_tbTextLines is left as the caller expects.
// FUNCTION: PINBALL 0x0043ecc0
int TBTextControl::GetExtent(int* w, int* h)
{
    if (!m_text)
        return 0;
    int oldH = this->h;
    int oldSkip = m_skipLines;
    unsigned int oldFlags = m_flags;
    m_flags = oldFlags | TBTC_NOWRAP;
    this->h = 0x7fffffff;
    m_skipLines = 0;
    TBTextLayout lay(this, true);
    int lines = lay.m_lines;
    if (w)
        *w = lay.m_width;
    if (h)
        *h = lay.m_height;
    this->h = oldH;
    m_flags = oldFlags;
    m_skipLines = oldSkip;
    lay.Compute(this, true);
    return lines;
}

// FUNCTION: PINBALL 0x0043ed50
int TBTextControl::CharWidth(int c)
{
    char s[2];
    s[0] = c;
    s[1] = 0;
    return GetTextWidth(s, -1, 0);
}

// FUNCTION: PINBALL 0x0043ed70
int TBTextControl::CharHeight(int c)
{
    char s[2];
    s[0] = c;
    s[1] = 0;
    return GetTextHeight(s, -1);
}
