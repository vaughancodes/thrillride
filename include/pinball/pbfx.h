// pbfx.h: Toolbox text/font helpers used by TextBoard and the text effects.
// The board/effect classes themselves are in pbscore.h.
#ifndef PBFX_H
#define PBFX_H

#include "pinball/pbdraw_tb.h"
#include "pinball/pbscore.h"

void __cdecl PBDebugf(const char* fmt, ...);              // empty in release
extern "C" int __cdecl sprintf(char* buf, const char* fmt, ...);
#include "toolbox/tbstring.h"   // TBStrLen, TBStrCpy

class TBFont
{
public:
    virtual void Release();                                // vtbl[0]
    int GetWidth(const char* text, int n, bool a);
    void Draw(TBBuffer* buf, const char* text, int x, int y, int n);
};
TBFont* __fastcall TBLoadFont(const char* name);

class FXBuffer                                             // TBBuffer methods used here
{
public:
    unsigned int SetColor(unsigned int c);
    void GetClipRect(TBRect* r);
    void SetClipRect(TBRect* r);
};

// TBRect with the helpers used by the effects.
class FXRect : public TBRect
{
public:
    FXRect(int ax, int ay, int aw, int ah) : TBRect(ax, ay, aw, ah) {}
    void Union(const TBRect& o)
    {
        if (o.x + o.w > x + w)
            w = o.x + o.w - x;
        if (o.x < x) {
            w += x - o.x;
            x = o.x;
        }
        if (o.y + o.h > y + h)
            h = o.y + o.h - y;
        if (o.y < y) {
            h += y - o.y;
            y = o.y;
        }
    }
    void ClipToScreen();
};

// Toolbox text control (TBTextControl::TBTextControl).
class TBTextControl
{
public:
    TBTextControl(const char* text, int flags);
    virtual ~TBTextControl();
    virtual int GetTextWidth(const char* s, int n, int raw);     // +0x04
    virtual int GetTextHeight(const char* s, int n);           // +0x08
    virtual void Draw();                                   // +0x0c
    virtual void DrawString(const char* s, int x, int y, int n); // +0x10
    void GetTextRect(const char* s, TBRect* r, int a);
    TBRect rect;                // +0x04
    const char* text;           // +0x14
    unsigned int flags;         // +0x18
    int skipLines;              // +0x1c (toolbox/tbtextctl.h)
};
class TBFontTextControl : public TBTextControl
{
public:
    TBFontTextControl() : TBTextControl(0, 7) { font = 0; }
    virtual ~TBFontTextControl();
    virtual int GetTextWidth(const char* s, int n, int raw);
    virtual int GetTextHeight(const char* s, int n);
    virtual void DrawString(const char* s, int x, int y, int n);
    TBFont* font;               // +0x20
};

struct FXTableInfo { char pad[0x1024]; char fontName[1]; };

void __fastcall FXAnim_Release(TBAnim* a, int count);      // PBAnim_DeferRelease2

extern TBBuffer* g_backBuf;
// rgb = (0x10000 | rgb555) << 8 | palette index; returns the half the screen mode uses.
unsigned int __fastcall TBMapColor(TBBuffer* buf, unsigned int rgb);
extern "C" __declspec(dllimport) unsigned long __stdcall timeGetTime(void);

#endif
