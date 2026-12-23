// TBTextControl: a rectangle of (word-wrapped) text drawn through virtual text metrics.
// Same member offsets as toolbox2's view (include/toolbox2/tbtextctl.h).
#ifndef TOOLBOX_TBTEXTCTL_H
#define TOOLBOX_TBTEXTCTL_H

#include "toolbox/tbbutton.h"   // TBRect

class TBTextControl;

// Word-wrap layout of a text control (toolbox2's range). The line starts are
// written to the global g_tbTextLines (0-terminated, max 500).
class TBTextLayout {
public:
    TBTextLayout(TBTextControl* ctl, bool force);
    bool Compute(TBTextControl* ctl, bool force);
    int m_width;    // +0
    int m_height;   // +4
    int m_lines;    // +8
};
extern char* g_tbTextLines[];

// Font view (TBFont is fork F1's, include/toolbox/tbfont.h; only the calls used here).
class TBFontView {
public:
    int TextWidth(const char* s, int len, int raw);
    int TextHeight(const char* s, int len);
    void DrawText(class TBDisplayView* buf, const char* s, int x, int y, int len);
};

// View of the current TBBuffer (pinball/tbbuffer.h; global g_tbDisplayView).
class TBDisplayView {
public:
    void GetClipEdges(TBRect* r);
    void SetClipEdges(TBRect* r);
    char pad00[0x5c];
    TBFontView* m_font;             // +0x5c default font
};
extern TBDisplayView* g_tbDisplayView;

// Text control flags (+0x18)
#define TBTC_NOWRAP     0x01
#define TBTC_HCENTER    0x02    // with 0x20
#define TBTC_VCENTER    0x04
#define TBTC_RIGHT      0x10
#define TBTC_CENTER     0x20
#define TBTC_MNEMONIC   0x40    // '&' marks an underlined mnemonic

// size 0x20. Base TBRect at +4.
class TBTextControl : public TBRect {
public:
    TBTextControl(const char* text, unsigned int flags);
    // Measures the word at s: returns its length, width/height through w/h.
    virtual int MeasureWord(const char* s, int* w, int* h, int raw);       // 0
    virtual int GetTextWidth(const char* s, unsigned int len, int raw);    // 1
    virtual int GetTextHeight(const char* s, unsigned int len);            // 2
    virtual void Draw();                                                   // 3
    virtual void DrawString(const char* s, int x, int y, unsigned int len);// 4

    int GetCaret(const char* pos, int* caret);
    int GetCaret(const char* pos, TBRect* caret, bool wrap);               // actual call shape: 3 args
    const char* HitTest(int x, int y);
    int GetExtent(int* w, int* h);
    int CharWidth(int c);
    int CharHeight(int c);

    const char* m_text;     // +0x14
    unsigned int m_flags;   // +0x18 TBTC_*
    int m_skipLines;        // +0x1c layout lines skipped (scrolled off the top)
};

// size 0x24
class TBFontTextControl : public TBTextControl {
public:
    TBFontTextControl(const char* text, unsigned int flags, TBFontView* font)
        : TBTextControl(text, flags) { m_font = font; }
    virtual int GetTextWidth(const char* s, unsigned int len, int raw);    // 1
    virtual int GetTextHeight(const char* s, unsigned int len);            // 2
    virtual void DrawString(const char* s, int x, int y, unsigned int len);// 4

    TBFontView* m_font;     // +0x20 (0: the current buffer's font)
};

// size 0x24 (code in toolbox2:; see include/toolbox2/tbtextctl.h)
class TBBitmapTextControl : public TBTextControl {
public:
    TBBitmapTextControl(const char* text, unsigned int flags)
        : TBTextControl(text, flags) { m_table = 0; }
    virtual int GetTextWidth(const char* s, unsigned int len, int raw);    // 1
    virtual int GetTextHeight(const char* s, unsigned int len);            // 2
    virtual void DrawString(const char* s, int x, int y, unsigned int len);// 4

    void* m_table;          // +0x20 TBBitmapTable*
};

#endif
