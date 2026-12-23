#include "toolbox/tbtextctl.h"

// Word wrapping for text controls. TBTextLayout::Compute breaks ctl->m_text into lines that fit
// the control's w x h box and records where each line starts in g_tbTextLines (null-terminated,
// at most 500 lines). The last result and a copy of the control it was computed for are cached,
// so redrawing unchanged text costs nothing.

// FUNCTION: PINBALL 0x00456420
// SYMBOL: _$E2

// FUNCTION: PINBALL 0x00456430
// SYMBOL: _$E1

static TBTextLayout s_lastLayout(0, false);     // 0x00490e48
char* g_tbTextLines[501];                       // 0x00490e54
// DECOMP: A static class member, not a plain global: only those get the guard-bit atexit stub
// DECOMP: (0x456470). The owning class is unknown; the $E numbers below are this file's, not the original's.
class TBTextLayoutCache {
public:
    static TBTextControl s_lastCtl;             // 0x00491628
};
TBTextControl TBTextLayoutCache::s_lastCtl(0, 7);
#define s_lastCtl TBTextLayoutCache::s_lastCtl

// FUNCTION: PINBALL 0x00456440
// SYMBOL: _$E9

// FUNCTION: PINBALL 0x00456450
// SYMBOL: _$E5

// FUNCTION: PINBALL 0x00456460
// SYMBOL: _$E8

// FUNCTION: PINBALL 0x00456470
// SYMBOL: _$E6

// DECOMP: memset, not three field stores: it keeps ecx = this for the stores and the call.
// FUNCTION: PINBALL 0x00456490
TBTextLayout::TBTextLayout(TBTextControl* ctl, bool force)
{
    memset(this, 0, sizeof(*this));
    Compute(ctl, force);
}

// Lays out ctl's text (force = ignore the cache). Control flags used: 1 = multi-line (else stop
// after the first line), 0x80 = allow one extra line of height past the box, 0x100 = words too
// wide for a line are broken per character. ctl->m_skipLines lines are skipped (scrolled off the top).
// Result: m_width = widest line in pixels, m_height = total height, m_lines = line count.
// FUNCTION: PINBALL 0x004564c0
bool TBTextLayout::Compute(TBTextControl* ctl, bool force)
{
    int x;
    if (ctl == 0 || ctl->m_text == 0)
        return false;
    if (!force && s_lastCtl.w == ctl->w && s_lastCtl.h == ctl->h &&
        s_lastCtl.m_flags == ctl->m_flags && s_lastCtl.m_skipLines == ctl->m_skipLines &&
        s_lastCtl.m_text == ctl->m_text && g_tbTextLines[0] == ctl->m_text &&
        *(int*)&s_lastCtl == *(int*)ctl) {   // same vtable = same kind of control/font
        *this = s_lastLayout;
        return true;
    }
    int y = 0;
    x = 0;
    unsigned int lines = 0;
    char** line = g_tbTextLines;
    s_lastCtl = *ctl;
    s_lastLayout.m_width = 0;
    s_lastLayout.m_height = 0;
    s_lastLayout.m_lines = 0;
    int skip = ctl->m_skipLines;
    const char* pos = ctl->m_text;
    const char* start = pos;
    int spaceW = ctl->GetTextWidth(" ", (unsigned int)-1, 1);
    int lineH = ctl->GetTextHeight(" ", (unsigned int)-1);
    int extra = (ctl->m_flags & 0x80) ? lineH : 0;
    int lineMax = lineH;
    int done = 0;
    int w, h;
    while (*pos && lines < 500 && !done) {
        unsigned int len = ctl->MeasureWord(pos, &w, &h, 1);
        if (y + lineMax > ctl->h + extra || h + y > ctl->h + extra) {
            lines--;
            break;
        }
        if ((ctl->m_flags & 0x100) && len > 1) {
            if ((x != 0 || y != 0) && w + x > ctl->w) {
                len = 1;
                w = 1;
            }
        }
        if ((x != 0 || y != 0) && w + x > ctl->w) {
            if (skip) {
                start = pos;
                lineMax = lineH;
                skip--;
            } else {
                *line++ = (char*)start;
                y += lineMax;
                lineMax = lineH;
                start = pos;
                lines++;
                if (!(ctl->m_flags & 1) || y + lineMax > ctl->h + extra || h + y > ctl->h + extra) {
                    lines--;
                    break;
                }
            }
        }
        if (lineMax < h)
            lineMax = h;
        pos += len;
        x = ctl->GetTextWidth(start, pos - start, 1);
        if (x > s_lastLayout.m_width)
            s_lastLayout.m_width = x;
        // whitespace after the word: '\n' forces a line break, spaces just advance x
        while (*pos && (unsigned char)*pos <= ' ' && y + lineMax <= ctl->h + extra) {
            if (*pos == '\n') {
                if (skip) {
                    lineMax = lineH;
                    skip--;
                    start = pos + 1;
                    x = 0;
                } else {
                    *line++ = (char*)start;
                    y += lineMax;
                    x = 0;
                    lineMax = lineH;
                    start = pos + 1;
                    lines++;
                    if (!(ctl->m_flags & 1)) {
                        done = 1;
                        lines--;
                        break;
                    }
                }
            } else if (*pos == ' ') {
                x += spaceW;
            }
            pos++;
        }
    }
    if (*pos == 0 && pos > ctl->m_text && pos[-1] != '\n')
        y += lineMax;
    line[0] = (char*)start;
    line[1] = 0;
    s_lastLayout.m_lines = lines + 1;
    if (y)
        s_lastLayout.m_height = y;
    else
        s_lastLayout.m_height = lineH;
    *this = s_lastLayout;
    return true;
}
