// TBIEditButton / TBITextBox: editable text buttons (0x43a350-0x43e3c0).
#ifndef TOOLBOX_TBEDITBTN_H
#define TOOLBOX_TBEDITBTN_H

#include "toolbox/tbbutton.h"
#include "toolbox/tbarray.h"
#include "toolbox/tbtextctl.h"

class TBIScrollBar;   // toolbox2 (vt 0x467ad4)
struct TBPoint;       // toolbox/tbmsg.h
class TBIScrollBarBuddy;

// Minimal view of toolbox2's TBIScrollBar (include/toolbox2/tbiui.h).
class TBIScrollBar {
public:
    void SetBuddy(TBIScrollBarBuddy* b);                    // 0x451d70
};

// vtable 0x467918 (interface a scroll bar uses to drive its buddy), size 8
// (its inline ctor zeroes 6 dwords from m_scrollBar, i.e. also TBIEditButton::m_scrollPad).
class TBIScrollBarBuddy {
public:
    TBIScrollBarBuddy() { memset(&m_scrollBar, 0, 6 * sizeof(int)); }
    ~TBIScrollBarBuddy()
    {
        if (m_scrollBar)
            m_scrollBar->SetBuddy(0);
    }
    virtual void SetScrollPos(int pos) = 0;                 // 0
    virtual int GetScrollPos() = 0;                         // 1
    virtual int GetScrollRange() = 0;                       // 2
    virtual int GetPageSize() { return 0; }                 // 3  (folded 0x419e10)
    virtual void Resize(int dw, int dh) {}                  // 4  (folded 0x41ca80)

    TBIScrollBar* m_scrollBar;   // +0x04 (+0x88 in TBIEditButton)
};

// Edit style (+0xdc). Other bits seen in the code: 8 centre, 0x10 right-align, 0x400 scroll
// horizontally, 0x800 force upper case, 0x1000 force lower case, 0x2000 digits only,
// 0x8000 Enter inserts a newline.
#define TBES_MULTILINE  0x0004
#define TBES_READONLY   0x0002
#define TBES_PASSWORD   0x4000

// Two-int colour entry at +0xbc/+0xc4/+0xcc (ctor sets both to -1, back first).
struct TBIEditColor {
    TBIEditColor() { fore = back = -1; }
    int fore;   // text / caret colour (-1 = use the normal text colour)
    int back;   // background (-1 = the interface image behind the button)
};

// vtable 0x4678e4 (+0x84: 0x4678cc), size 0x11c
class TBIEditButton : public TBIButton, public TBIScrollBarBuddy {
public:
    TBIEditButton(TBInterface* itf, int type, TBFile* file); // 0x43a350
    virtual ~TBIEditButton();                               // 0x43a660
    void Reset();                                           // 0x43a770
    virtual void Draw();                                    // 0  0x43aeb0
    virtual unsigned int OnEvent(unsigned int flags);       // 1  0x43aa30
    virtual int OnFocus(int how);                           // 3  0x43b660
    virtual bool Save(TBFile* file);                        // 10 0x43b3b0
    void SetTextControl(TBTextControl* ctl, const char* name); // 0x43b7b0
    void GetTextRect(TBRect* r, bool local);                // 0x43b9f0
    int GetPageLines();                                     // 0x43c270
    void SetMargins(int l, int t, int r, int b);            // 0x43c4b0
    unsigned int SetStyle(unsigned int style);              // 0x43c4f0
    unsigned int ModifyStyle(unsigned int bits, int mode);  // 0x43c580 (1 set, 0 clear, -1 toggle)
    void SetSelection(int start, int end);                  // 0x43c5e0
    void Select(bool scroll);                               // 0x43c9c0
    int SetTopLine(int line);                               // 0x43ce70
    int GetLines(int* total, int* page);                    // 0x43cee0 (returns m_topLine)
    void SetText(const char* text, int len);                // 0x43c070 (\n \t \r escapes; len 0 = strlen, -1 = keep size)
    int SetMaxLength(int len);                              // 0x43c290
    int PosFromPoint(TBPoint* pt, int* line);               // 0x43baa0
    TBPoint GetCharPos(int pos, unsigned int line, bool raw); // 0x43bd10
    int GetVisibleEnd(bool exact);                          // 0x43bf10
    bool IsCaretVisible();                                  // 0x43cd50
    void ScrollBy(int delta);                               // 0x43d000
    void AutoScroll();                                      // 0x43d0e0
    int TrimToFit();                                        // 0x43d230 (drops chars before the caret until one line fits)
    unsigned int OnKey(int vk, unsigned int ch, unsigned int mods); // 0x43d420 (returns 0..4, see .cpp)
    int Insert(const char* text);                           // 0x43c660 (returns chars inserted)
    char* GetDisplayText();                                 // 0x43c1a0
    static const char* __fastcall GetTextById(unsigned int id);   // 0x43ddc0
    static bool __fastcall SetTextById(unsigned int id, const char* text, int len); // 0x43de20

    // TBIScrollBarBuddy
    virtual void SetScrollPos(int pos);                     // 0x43de60
    virtual int GetScrollPos();                             // 0x43de80
    virtual int GetScrollRange();                           // 0x43de90
    virtual int GetPageSize();                              // 0x43dec0
    virtual void Resize(int dw, int dh);                    // 0x43ded0

    int m_scrollPad[5];                // +0x8c
    TBArray<char> m_text;       // +0xa0
    TBIEditColor m_textColor;        // +0xbc colours (was int m_bc[6]; Reset: {0x10000, 0x17fff},
    TBIEditColor m_selColor;        // +0xc4   {0x10000, 0x1001f}, {0x10000, file value})
    TBIEditColor m_caretColor;        // +0xcc
    TBTextControl* m_textCtl;   // +0xd4
    int m_textFlags;                   // +0xd8 1 owns m_textCtl, 2 owns its font, 4 owns its bitmap table
                                //       (in the file, &7: 3 = font text, 5 = bitmap text)
    unsigned int m_style;       // +0xdc TBES_*
    int m_scrollX;              // +0xe0
    int m_topLine;              // +0xe4
    int m_selStart;             // +0xe8 selection anchor (-1 = none)
    int m_selEnd;               // +0xec caret position
    int m_maxLength;                   // +0xf0 max length (-1 = unlimited)
    int m_textX;                // +0xf4 horizontal text offset
    char m_modified;                  // +0xf8 set when the text has been edited
    char m_passwordChar;        // +0xf9 ('*')
    char m_padfa[2];
    int m_marginL;              // +0xfc
    int m_marginR;              // +0x100
    int m_marginT;              // +0x104
    int m_marginB;              // +0x108
    bool m_caretAtLineEnd;                 // +0x10c caret drawn at the end of the previous line
    char m_pad10d[3];
    int m_goalPos;                  // +0x110 caret pos for which m_goalX is valid (-1 = none)
    int m_goalX;                  // +0x114 remembered caret x for up/down/page keys
    char m_mouseSelecting;                 // +0x118 mouse selecting (auto scroll)
    char m_pad119[3];
};

// vtable 0x4677dc (+0x84: 0x4677c4)
class TBITextBox : public TBIEditButton {
public:
};

#endif
