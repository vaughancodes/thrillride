// pbfx.h: Toolbox text/font helpers used by TextBoard and the text effects (Pinball.exe
// 0x00422440-0x00424fa0). The board/effect classes themselves are in pbscore.h.
#ifndef PBFX_H
#define PBFX_H

#include "pinball/pbdraw_tb.h"
#include "pinball/pbscore.h"

void __cdecl PBDebugf(const char* fmt, ...);              // 0x00402040 (empty in release)
extern "C" int __cdecl sprintf(char* buf, const char* fmt, ...); // 0x0045a06e
unsigned int __fastcall TBStrLen(const char* s);                   // 0x004330f0
char* __fastcall TBStrCpy(char* d, const char* s);        // 0x00433110

class TBFont
{
public:
    virtual void Release();                                // vtbl[0]
    int GetWidth(const char* text, int n, bool a);         // 0x00436120
    void Draw(TBBuffer* buf, const char* text, int x, int y, int n);  // 0x00436200
};
TBFont* __fastcall TBLoadFont(const char* name);           // 0x00435d90

class FXBuffer                                             // TBBuffer methods used here
{
public:
    unsigned int SetColor(unsigned int c);                 // 0x0041acc0
    void GetClipRect(TBRect* r);                           // 0x0041a920
    void SetClipRect(TBRect* r);                           // 0x0041aa90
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
    void ClipToScreen();                                   // 0x00424800
};

// Toolbox text control (0x0043e620).
class TBTextControl
{
public:
    TBTextControl(const char* text, int flags);           // 0x0043e620
    virtual ~TBTextControl();
    virtual int GetTextWidth(const char* s, int n, int raw);     // +0x04
    virtual int GetTextHeight(const char* s, int n);           // +0x08
    virtual void Draw();                                   // +0x0c
    virtual void DrawString(const char* s, int x, int y, int n); // +0x10
    void GetTextRect(const char* s, TBRect* r, int a);     // 0x0043e860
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

void __fastcall FXAnim_Release(TBAnim* a, int count);      // 0x004158b0 (PBAnim_DeferRelease2)

extern TBBuffer* g_backBuf;                              // 0x00489428
// rgb = (0x10000 | rgb555) << 8 | palette index; returns the half the screen mode uses.
unsigned int __fastcall TBMapColor(TBBuffer* buf, unsigned int rgb); // 0x0042e1d0
extern "C" __declspec(dllimport) unsigned long __stdcall timeGetTime(void);

#endif
