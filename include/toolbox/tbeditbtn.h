// TBIEditButton / TBITextBox: editable text buttons.
#ifndef TOOLBOX_TBEDITBTN_H
#define TOOLBOX_TBEDITBTN_H

#include "toolbox/tbbutton.h"
#include "toolbox/tbarray.h"
#include "toolbox/tbtextctl.h"

class TBIScrollBar;   // toolbox2 (vt)
struct TBPoint;       // toolbox/tbmsg.h
class TBIScrollBarBuddy;

// Minimal view of toolbox2's TBIScrollBar (include/toolbox2/tbiui.h).
class TBIScrollBar {
public:
    void SetBuddy(TBIScrollBarBuddy* b);
};

// (interface a scroll bar uses to drive its buddy), size 8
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
    virtual int GetPageSize() { return 0; }                 // 3 (folded)
    virtual void Resize(int dw, int dh) {}                  // 4 (folded)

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

// (+0x84), size 0x11c
class TBIEditButton : public TBIButton, public TBIScrollBarBuddy {
public:
    TBIEditButton(TBInterface* itf, int type, TBFile* file);
    virtual ~TBIEditButton();
    void Reset();
    virtual void Draw();                                    // 0
    virtual unsigned int OnEvent(unsigned int flags);       // 1
    virtual int OnFocus(int how);                           // 3
    virtual bool Save(TBFile* file);                        // 10
    void SetTextControl(TBTextControl* ctl, const char* name);
    void GetTextRect(TBRect* r, bool local);
    int GetPageLines();
    void SetMargins(int l, int t, int r, int b);
    unsigned int SetStyle(unsigned int style);
    unsigned int ModifyStyle(unsigned int bits, int mode);  // 1 set, 0 clear, -1 toggle
    void SetSelection(int start, int end);
    void Select(bool scroll);
    int SetTopLine(int line);
    int GetLines(int* total, int* page);                    // returns m_topLine
    void SetText(const char* text, int len);                // \n \t \r escapes; len 0 = strlen, -1 = keep size
    int SetMaxLength(int len);
    int PosFromPoint(TBPoint* pt, int* line);
    TBPoint GetCharPos(int pos, unsigned int line, bool raw);
    int GetVisibleEnd(bool exact);
    bool IsCaretVisible();
    void ScrollBy(int delta);
    void AutoScroll();
    int TrimToFit();                                        // drops chars before the caret until one line fits
    unsigned int OnKey(int vk, unsigned int ch, unsigned int mods); // returns 0..4, see .cpp
    int Insert(const char* text);                           // returns chars inserted
    char* GetDisplayText();
    static const char* __fastcall GetTextById(unsigned int id);
    static bool __fastcall SetTextById(unsigned int id, const char* text, int len);

    // TBIScrollBarBuddy
    virtual void SetScrollPos(int pos);
    virtual int GetScrollPos();
    virtual int GetScrollRange();
    virtual int GetPageSize();
    virtual void Resize(int dw, int dh);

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

// +0x84
class TBITextBox : public TBIEditButton {
public:
};

#endif
