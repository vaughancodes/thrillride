// TBTextControl: a rectangle of (word-wrapped) text drawn through virtual text metrics.
// Same member offsets as toolbox2's view (include/toolbox2/tbtextctl.h).
#ifndef TOOLBOX_TBTEXTCTL_H
#define TOOLBOX_TBTEXTCTL_H

#include "toolbox/tbbutton.h"   // TBRect

class TBTextControl;

// Word-wrap layout of a text control (toolbox2's range, 0x456490..). The line starts are
// written to the global g_tbTextLines (0-terminated, max 500).
class TBTextLayout {
public:
    TBTextLayout(TBTextControl* ctl, bool force);          // 0x456490
    bool Compute(TBTextControl* ctl, bool force);          // 0x4564c0
    int m_width;    // +0
    int m_height;   // +4
    int m_lines;    // +8
};
extern char* g_tbTextLines[];   // 0x490e54

// Font view (TBFont is fork F1's, include/toolbox/tbfont.h; only the calls used here).
class TBFontView {
public:
    int TextWidth(const char* s, int len, int raw);                       // 0x436120
    int TextHeight(const char* s, int len);                                // 0x4361b0
    void DrawText(class TBDisplayView* buf, const char* s, int x, int y, int len); // 0x436200
};

// View of the current TBBuffer (pinball/tbbuffer.h; global 0x47b120).
class TBDisplayView {
public:
    void GetClipEdges(TBRect* r);   // 0x41a950
    void SetClipEdges(TBRect* r);   // 0x41a980
    char pad00[0x5c];
    TBFontView* m_font;             // +0x5c default font
};
extern TBDisplayView* g_tbDisplayView;   // 0x47b120

// Text control flags (+0x18)
#define TBTC_NOWRAP     0x01
#define TBTC_HCENTER    0x02    // with 0x20
#define TBTC_VCENTER    0x04
#define TBTC_RIGHT      0x10
#define TBTC_CENTER     0x20
#define TBTC_MNEMONIC   0x40    // '&' marks an underlined mnemonic

// vtable 0x467948, size 0x20. Base TBRect at +4.
class TBTextControl : public TBRect {
public:
    TBTextControl(const char* text, unsigned int flags);                   // 0x43e620
    // Measures the word at s: returns its length, width/height through w/h.
    virtual int MeasureWord(const char* s, int* w, int* h, int raw);       // 0  0x43e660
    virtual int GetTextWidth(const char* s, unsigned int len, int raw);    // 1  0x43e6b0
    virtual int GetTextHeight(const char* s, unsigned int len);            // 2  0x43e6e0
    virtual void Draw();                                                   // 3  0x43e6f0
    virtual void DrawString(const char* s, int x, int y, unsigned int len);// 4  0x43e850

    int GetCaret(const char* pos, int* caret);                             // 0x43e860
    int GetCaret(const char* pos, TBRect* caret, bool wrap);               // 0x43e860 (actual call shape: 3 args)
    const char* HitTest(int x, int y);                                     // 0x43eb30
    int GetExtent(int* w, int* h);                                         // 0x43ecc0
    int CharWidth(int c);                                                  // 0x43ed50
    int CharHeight(int c);                                                 // 0x43ed70

    const char* m_text;     // +0x14
    unsigned int m_flags;   // +0x18 TBTC_*
    int m_skipLines;        // +0x1c layout lines skipped (scrolled off the top)
};

// vtable 0x4668ac, size 0x24
class TBFontTextControl : public TBTextControl {
public:
    TBFontTextControl(const char* text, unsigned int flags, TBFontView* font)
        : TBTextControl(text, flags) { m_font = font; }
    virtual int GetTextWidth(const char* s, unsigned int len, int raw);    // 1  0x43e2f0
    virtual int GetTextHeight(const char* s, unsigned int len);            // 2  0x43e3c0
    virtual void DrawString(const char* s, int x, int y, unsigned int len);// 4  0x43e400

    TBFontView* m_font;     // +0x20 (0: the current buffer's font)
};

// vtable 0x4678b4, size 0x24 (code in toolbox2: 0x4561a0..; see include/toolbox2/tbtextctl.h)
class TBBitmapTextControl : public TBTextControl {
public:
    TBBitmapTextControl(const char* text, unsigned int flags)
        : TBTextControl(text, flags) { m_table = 0; }
    virtual int GetTextWidth(const char* s, unsigned int len, int raw);    // 1  0x4561a0
    virtual int GetTextHeight(const char* s, unsigned int len);            // 2  0x456210
    virtual void DrawString(const char* s, int x, int y, unsigned int len);// 4  0x456280

    void* m_table;          // +0x20 TBBitmapTable*
};

#endif
