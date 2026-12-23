// TBRect / TBHotspot / TBIButton / TBIPushButton / TBIUserButton (Toolbox interface buttons).
// DECOMP: owned by toolbox1 (fork F3). Member names are stable: add, don't rename.
// Hotspot manager (list/find/flags, 0x438080-0x438380) is in the message-loop range; its
// functions are declared at the bottom with provisional names.
#ifndef TOOLBOX_TBBUTTON_H
#define TOOLBOX_TBBUTTON_H

#include <string.h>

class TBBuffer;      // drawing buffer (pinball/tbbuffer.h); +0x3c/+0x40 window origin, vt[10] = HWND
class TBAnim;        // animation (0x431620..)
class TBFile;
class TBInterface;   // include/toolbox/tbinterface.h

// size 0x10, no vtable (inline ctor zeroes, empty dtor). The same class as pinball/tbrect.h, which
// a game TU may have included first. DECOMP: kept as two declarations because MSVC's codegen in
// tbmsg.cpp / tbeditbtn.cpp moves when the game one's extra inline members (4-int ctor, Contains)
// are visible.
#ifndef TBRECT_DEFINED
#define TBRECT_DEFINED
class TBRect {
public:
    TBRect() { x = 0; y = 0; w = 0; h = 0; }
    ~TBRect() {}
    int x, y, w, h;
};
#endif

// Hotspot callbacks (when set they replace the virtual of the same slot).
class TBHotspot;
typedef void (__fastcall* TBHotspotDrawFn)(TBHotspot* h);
typedef unsigned int (__fastcall* TBHotspotEventFn)(TBHotspot* h, unsigned int flags);
typedef unsigned int (__fastcall* TBHotspotActionFn)(unsigned int id, unsigned int flags);
typedef int (__fastcall* TBHotspotFocusFn)(TBHotspot* h, int how);

// Hotspot flags (+0x30)
#define TBHS_ALWAYS     0x001   // send events even when the mouse is not over it
#define TBHS_NEW        0x002   // just added (cleared by the dispatcher)
#define TBHS_HIDDEN     0x004   // not drawn
#define TBHS_DISABLED   0x008
#define TBHS_DEFAULT    0x010   // Enter target
#define TBHS_CANCEL     0x020   // Escape target
#define TBHS_ANIMATED   0x040
#define TBHS_TABSTOP    0x080
#define TBHS_BUTTON     0x100   // a TBIButton (owned by a TBInterface)
#define TBHS_NOEVENT    0x400

// vtable 0x4668c4, size 0x50. Base TBRect at +4.
class TBHotspot : public TBRect {
public:
    TBHotspot() { memset(&m_next, 0, 15 * sizeof(int)); }
    virtual void Draw() {}                                   // 0  (folded 0x424ef0)
    virtual unsigned int OnEvent(unsigned int flags);        // 1  0x438a50
    virtual unsigned int OnAction(unsigned int msg);         // 2  0x438a70
    virtual int OnFocus(int how) { return 0; }               // 3  (folded 0x455270)

    TBHotspot* m_next;        // +0x14 global list (sorted by group desc, id)
    TBHotspot* m_prev;        // +0x18
    TBHotspot* m_link;        // +0x1c temporary filtered list (TBHotspotCollect)
    unsigned int m_id;        // +0x20
    int m_type;               // +0x24 button type (TBInterface::CreateButton)
    unsigned int m_group;     // +0x28 interface id / priority
    unsigned int m_cursor;    // +0x2c
    unsigned int m_flags;     // +0x30 TBHS_*
    int m_dirty;              // +0x34 redraw count
    unsigned int m_tabOrder;  // +0x38
    TBBuffer* m_buffer;       // +0x3c
    TBHotspotDrawFn m_drawFn;     // +0x40
    TBHotspotEventFn m_eventFn;   // +0x44
    TBHotspotActionFn m_actionFn; // +0x48
    TBHotspotFocusFn m_focusFn;   // +0x4c
};

// vtable 0x467810, size 0x84
class TBIButton : public TBHotspot {
public:
    TBIButton(TBInterface* itf, int type, TBFile* file);     // 0x43fb90
    virtual void Draw();                                     // 0  0x43fe20
    virtual unsigned int OnEvent(unsigned int flags);        // 1  0x43ff10
    virtual unsigned int OnAction(unsigned int msg);         // 2  0x43ff50
    virtual ~TBIButton() {}                                  // 4  0x440600 (??_G)
    virtual void Move(int dx, int dy, bool keepImage);       // 5  0x4403a0
    virtual void Resize(int dw, int dh, bool keepImage);     // 6  0x4403e0
    virtual bool GetFrameRect(unsigned int frame, TBRect* r); // 7  0x440400
    virtual void Enable(int on) {}                           // 8  (folded 0x440440; TBIScrollBar: Enable)
    virtual int GetInfo(int info) { return 0; }              // 9  (folded 0x455270; TBIScrollBar: GetInfo)
    virtual bool Save(TBFile* file);                         // 10 0x43ffb0
    virtual int GetColor(int i);                             // 11 0x440450 (also sound ids)
    void SetOn(int on);                                      // 0x441130 (m_state, first/last frame)

    TBInterface* m_interface; // +0x50
    unsigned int m_anim;      // +0x54 animation sequence id
    unsigned int m_firstFrame;// +0x58
    unsigned int m_numFrames; // +0x5c
    int m_drawnFrame;         // +0x60 (-1 = none)
    unsigned int m_frame;     // +0x64
    int m_imageX;             // +0x68 image offset from the rect
    int m_imageY;             // +0x6c
    int m_state;              // +0x70 push/check state (nonzero: start on the last frame; edit buttons: bit 0 caret shown)
    int m_colors[4];          // +0x74 (0: use interface's, then g_tbButtonColors)
};

// vtable 0x467790 (no overrides): type 0 / unknown types
class TBIUserButton : public TBIButton {
public:
    TBIUserButton(TBInterface* itf, int type, TBFile* file) : TBIButton(itf, type, file) {}
};

// +0x84 of TBIPushButton (zeroed by a memset in TBIPushButton's ctor body)
// DECOMP: no ctor here: a memset ctor runs before the vptr store; the original stores the vptr first.
struct TBIPushState {
    unsigned int style;       // +0x00 (0 push, 1 check, 8/9 radio, 0x18, 0x20, 0x48 default)
    int state;                // +0x04
    unsigned int mode;        // +0x08 highlight mode (0, 8, 0x10)
};

// vtable 0x467964, size 0x90 (types 1,2,3,5,6,7,0xc)
class TBIPushButton : public TBIButton {
public:
    TBIPushButton(TBInterface* itf, int type, TBFile* file); // 0x440500
    virtual unsigned int OnEvent(unsigned int flags);        // 1  0x440670
    virtual bool Save(TBFile* file);                         // 10 0x440620
    virtual int GetState();                                  // 12 0x4410f0 (m_state)
    virtual int SetState(int state);                         // 13 0x440ef0
    virtual unsigned int GetStyle();                         // 14 0x441100
    virtual unsigned int SetStyle(unsigned int style);       // 15 0x441010
    virtual unsigned int ModifyStyle(unsigned int bits, int how); // 16 0x441040 (1 set, 0 clear, -1 toggle)
    virtual void UpdateFrame(bool over);                     // 17 0x440c70

    TBIPushState m_push;      // +0x84
};

// Hotspot manager globals
extern TBHotspot* g_tbHotspotTail;   // 0x48aa5c
extern int g_tbHotspotNew;           // 0x48aa60
extern TBHotspot* g_tbHotspots;      // 0x48aa64 head
extern int g_tbHotspotRemoved;       // 0x48aa6c (set when the current one is removed)
extern TBHotspot* g_tbHotspotCapture;// 0x48aa70
extern TBHotspot* g_tbHotspotCurrent;// 0x48aa74
extern unsigned int g_tbFocus;       // 0x48aa58 focused hotspot id
extern int g_tbButtonColors[4];      // 0x48aa78

// Hotspot manager (0x438080-0x438380, message-loop range)
int __fastcall TBHotspotAdd(TBHotspot* h);                                 // 0x438080
TBHotspot* __fastcall TBHotspotRemove(unsigned int id, unsigned int group);// 0x4381b0
TBHotspot* __fastcall TBHotspotFind(unsigned int id, unsigned int group);  // 0x4382b0
unsigned int __fastcall TBHotspotGetFlags(unsigned int id, unsigned int group); // 0x4382d0
// 0x4383c0.. (this file)
void __fastcall TBHotspotDispatch(unsigned int minGroup);                  // 0x4383c0
unsigned int __fastcall TBHotspotSend(unsigned int id, unsigned int flags);// 0x438620
void __fastcall TBHotspotSendLeave(unsigned int id, unsigned int group, unsigned int minGroup); // 0x438690
void __fastcall TBHotspotSendUp(unsigned int id, unsigned int group, unsigned int minGroup);    // 0x4386e0
int __fastcall TBHotspotRedraw(unsigned int id, unsigned int group);       // 0x438730
TBHotspot* __fastcall TBHotspotNext(unsigned int id, unsigned int group);  // 0x438820
TBHotspot* __fastcall TBHotspotCollect(TBHotspot* from, unsigned int group, unsigned int flags); // 0x438880
TBHotspot* __fastcall TBHotspotAtMouse(TBHotspot* from);                   // 0x4388d0
bool __fastcall TBHotspotCapture(unsigned int id, int arg);                // 0x438920
void __fastcall TBHotspotSetCallbacks(unsigned int id, TBHotspotDrawFn draw,
                                      TBHotspotEventFn ev, TBHotspotActionFn act); // 0x438a20

// Button helpers (0x43f1a0..)
unsigned int __fastcall TBButtonSetFocus(unsigned int id, bool notify);    // 0x43f1a0
void __fastcall TBButtonMoveMouse(unsigned int id, int x, int y);          // 0x43f280 (0x309 = center)
void __fastcall TBButtonKey(int key, unsigned int flags);                  // 0x43f360
TBHotspot* __fastcall TBButtonTabList(unsigned int group);                 // 0x43f720
unsigned int __fastcall TBButtonNextTab(unsigned int group, unsigned int flags); // 0x43f7a0
unsigned int __fastcall TBButtonNearest(unsigned int group, int dx, int dy, unsigned int flags); // 0x43f9b0
TBIButton* __fastcall TBButtonFind(unsigned int id);                       // 0x43fe00
void __fastcall TBButtonRedraw(unsigned int id);                           // 0x440100
void __fastcall TBButtonRedrawGroup(unsigned int id, unsigned int group);  // 0x440120
void __fastcall TBButtonRedrawRect(unsigned int id, TBRect* r, unsigned int group); // 0x440180
bool __fastcall TBButtonGetRect(unsigned int id, TBRect* r);               // 0x440310
TBAnim* __fastcall TBButtonGetAnim(unsigned int id);                       // 0x440490
int __fastcall TBButtonSetFrame(unsigned int id, int frame);               // 0x4404b0
int __fastcall TBButtonSetState(unsigned int id, int state);               // 0x4410b0 (-1: not a push button)
void __fastcall TBButtonSetOn(unsigned int id, int on);                    // 0x441110

#endif
