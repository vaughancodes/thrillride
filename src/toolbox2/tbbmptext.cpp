// TBBitmapTextControl: text drawn with a bitmap font, one TBBitmap per character code in
// m_table. With m_flags & 0x40, '&' marks the next character as the accelerator (drawn
// underlined with the '_' glyph) and "&&" is a literal '&', as in Win32 menu text.
#include "toolbox2/tb2common.h"
#include "toolbox2/tbtextctl.h"

// Width in pixels of the first len chars (stops at the terminator); '&' markers take no space.
// FUNCTION: PINBALL 0x004561a0
int TBBitmapTextControl::GetTextWidth(const char* str, unsigned int len, int unused)
{
    const unsigned char* s = (const unsigned char*)str;
    if (s && *s && m_table && len) {
        int w = 0;
        while (1) {
            if (!len)
                break;
            if (!(m_flags & 0x40) || *s != '&' || s[1] == '&') {
                if ((int)*s < m_table->m_count) {
                    TBBitmap* b = m_table->GetBitmap(*s);
                    if (b)
                        w += b->width;
                }
            }
            s++;
            len--;
            if (!*s)
                break;
        }
        return w;
    }
    return 0;
}

// Height of the tallest glyph in the font (the string itself only has to be non-empty).
// FUNCTION: PINBALL 0x00456210
int TBBitmapTextControl::GetTextHeight(const char* s, unsigned int len)
{
    if (s && *s && m_table && len) {
        if (m_table->m_count == 0)   // not loaded yet: GetBitmap loads the table
            m_table->GetBitmap(0);
        int h = 0;
        for (int i = 0; i < m_table->m_count; i++) {
            TBBitmap* b = m_table->GetBitmap(i);
            if (b && h < b->height)
                h = b->height;
        }
        return h;
    }
    return 0;
}

// The glyph codes are named int locals (`next`, `code`) and the advance goes through `n = s + 1`:
// as plain expression temps each of those loads took a scratch-register rotation step the
// original did not (wave 30: all three are needed for the match; any two are equiv 0.938-0.969).
// FUNCTION: PINBALL 0x00456280
void TBBitmapTextControl::DrawString(const char* s, int x, int y, unsigned int len)
{
    if (s && *s && m_table && len) {
        while (1) {
            if (!len)
                break;
            if ((m_flags & 0x40) && *s == '&') {
                int next = (unsigned char)s[1];
                TBBitmap* ch = m_table->GetBitmap(next);
                TBBitmap* ul = m_table->GetBitmap('_');
                if (ch && ul && s[1] != '&') {
                    RECT clip;
                    RECT r;
                    g_tbCurBuffer->GetClip(&clip);
                    r = clip;
                    // clip the underline glyph to the character's width; narrow characters get
                    // one extra pixel and the underline starts a pixel to the left
                    r.right = ch->width + x;
                    if (ch->width <= ul->width - 2)
                        r.right++;
                    if (r.right >= r.left) {
                        g_tbCurBuffer->SetClip(&r);
                        g_tbCurBuffer->Blit(ul, x - (ch->width <= ul->width - 2), y, 0);
                        g_tbCurBuffer->SetClip(&clip);
                    }
                }
                s++;
                len--;
            }
            int code = (unsigned char)*s;
            TBBitmap* b = m_table->GetBitmap(code);
            if (b) {
                g_tbCurBuffer->Blit(b, x, y, 0);
                x += b->width;
            }
            // read the next byte before the advance: the loop top re-reads *s from memory
            const char* n = s + 1;
            char c = *n;
            s = n;
            len--;
            if (!c)
                break;
        }
    }
}
