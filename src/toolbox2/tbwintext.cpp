// TBWinTextControl: text control drawn with a GDI font (TextOut on the display's DC), as
// opposed to TBBitmapTextControl's bitmap fonts. Also holds TBPathFileName.
#include "toolbox2/tb2common.h"
#include "toolbox2/tbtextctl.h"

// Pixel width of the first len chars, measured with the control's font on the main window DC.
// FUNCTION: PINBALL 0x0044a7f0
int TBWinTextControl::GetTextWidth(const char* s, unsigned int len, int unused)
{
    SIZE sz;
    if (s && *s && len) {
        HDC hdc = GetDC(g_tbHwnd);
        HGDIOBJ old;   // DECOMP: left uninitialised on purpose (the original reads the dead slot)
        if (m_hFont)
            old = SelectObject(hdc, m_hFont);
        GetTextExtentPoint32A(hdc, s, len < (unsigned int)TBStrLen(s) ? len : TBStrLen(s), &sz);
        if (m_hFont)
            SelectObject(hdc, old);
        ReleaseDC(g_tbHwnd, hdc);
        return sz.cx;
    }
    return 0;
}

// FUNCTION: PINBALL 0x0044a8a0
int TBWinTextControl::GetTextHeight(const char* s, unsigned int len)
{
    SIZE sz;
    if (s && *s && len) {
        HDC hdc = GetDC(g_tbHwnd);
        HGDIOBJ old;
        if (m_hFont)
            old = SelectObject(hdc, m_hFont);
        GetTextExtentPoint32A(hdc, s, len < (unsigned int)TBStrLen(s) ? len : TBStrLen(s), &sz);
        if (m_hFont)
            SelectObject(hdc, old);
        ReleaseDC(g_tbHwnd, hdc);
        return sz.cy;
    }
    return 0;
}

// Draws transparently in the display's current colour and adds the text box to its dirty list.
// FUNCTION: PINBALL 0x0044a950
void TBWinTextControl::DrawString(const char* s, int x, int y, unsigned int len)
{
    TBDisplay* disp = g_tbCurBuffer;
    HDC hdc = disp->GetDC();
    if (hdc) {
        HGDIOBJ old;
        if (m_hFont)
            old = SelectObject(hdc, m_hFont);
        {
        TBColor c;
        if (disp->m_palette) {
            c = disp->m_palette->m_rgb[disp->m_color];
        } else {
            int v = disp->m_color;
            if ((v & 0xffff0000) == 0x10000) {   // 0x1xxxx = 15-bit 5-5-5 colour, else 0x00BBGGRR
                c.r = (unsigned char)((unsigned short)v >> 10) << 3;
                c.g = (unsigned char)((unsigned short)v >> 5) << 3;
                c.b = (unsigned char)v << 3;
            } else {
                c.r = (unsigned char)v;
                c.g = (unsigned char)(v >> 8);
                c.b = (unsigned char)(v >> 16);
            }
        }
        if (len >= (unsigned int)TBStrLen(s))
            len = TBStrLen(s);
        SetBkMode(hdc, TRANSPARENT);
        SetTextColor(hdc, (((c.b << 8) | c.g) << 8) | c.r);   // COLORREF 0x00BBGGRR
        }
        TextOutA(hdc, x, y, s, len);
        if ((disp->m_flags & 0x10) && disp->m_dirty) {
            SIZE sz;
            GetTextExtentPoint32A(hdc, s, len, &sz);
            disp->m_dirty->AddRect(x, y, sz.cx, sz.cy, 0);
        }
        if (m_hFont)
            SelectObject(hdc, old);
        disp->ReleaseDC(hdc);
    }
}

// Returns the file-name part of a path if it has an extension, else the end of the string
// (so a path without an extension counts as a directory).
// FUNCTION: PINBALL 0x0044aac0
char* __fastcall TBPathFileName(const char* path)
{
    char* p = TBStrRChr(path, '\\');
    if (!p)
        p = TBStrRChr(path, ':');
    if (p && TBStrChr(p, '.'))
        return p + 1;
    if (!p && TBStrChr(path, '.'))
        return (char*)path;
    return (char*)path + TBStrLen(path);
}
