// pbscore.h: the scoreboard (Pinball.exe 0x0041c4a0-0x00424fa0): ScoreBoard and its boards,
// ScoreBoardContainer (0x00489438), the message classes, TextBoard + text effects, TimerBoard and
// the List templates. Class names come from RTTI type descriptors; method names are provisional
// unless an assert string names them. This is the only definition of these classes: pbdrawB.h is
// an alias, pbfx.h adds the Toolbox text classes, pbdraw.h and pbsys.h include this.
// Depends only on TBRect, so it can be included next to any package's Toolbox declarations.
#ifndef PBSCORE_H
#define PBSCORE_H

#include "pinball/tbrect.h"
#include "pinball/pbrandom.h"
#include <string.h>

extern "C" __declspec(dllimport) unsigned long __stdcall timeGetTime(void);

class TBAnim;
class TBAnimN;              // TBAnim with the frame count visible (pbmessage.cpp)
class TBImageList;
class TBFont;
class TBFontTextControl;
struct FXTableInfo;

void __cdecl PBDebugf(const char* fmt, ...);              // 0x00402040 (empty in release)
const char* __fastcall PBGetString(int id);              // 0x00429c80
char* __fastcall TBStrCpy(char* dst, const char* src);   // 0x00433110
int __fastcall TBSetBitmapOption(int value);             // 0x00433970 (returns previous)
int __fastcall TBGetBitmapOption();                      // 0x00433980
// 0x00428bd0 (pbtimer.cpp): timer calling cb(user, value)
int __fastcall PBTimer_Set2(float secs, void (__cdecl* cb)(void*, int), void* user, int value);
int __fastcall PBTimer_Remaining(int id);                 // 0x00428c30
void __fastcall PBTimer_Free(int id);                     // 0x00428c90
void __fastcall PBFormatNumber(int n, char* buf);        // 0x0042d310
int __fastcall PBAddCommas(const char* src, char* dst);   // 0x0042e4e0
void __fastcall PBFixText(char* s);                       // 0x0042e6a0

// = TBAnim (toolbox/tbanim.h); only what the scoreboard uses.
class SBAnim
{
public:
    virtual void Release();                             // vtbl[0] (TBAnim::Remove)
    bool Draw(unsigned int frame, int x, int y, unsigned int flags); // 0x00431680
    int SequenceLength(unsigned int id);                // 0x004317b0
    bool GetFrameRect(unsigned int frame, TBRect* r);   // 0x00431830
    void Load(unsigned int frame);                      // 0x00431970
    void Unload(unsigned int frame);                    // 0x00431a30
    char pad04[0x28 - 4];
    unsigned int m_numFrames;                           // +0x28
};
SBAnim* __fastcall SBLoadAnim(const char* name, void* unused);   // 0x00431100 (TBLoadAnim)
void __fastcall PBAnim_DeferRelease2(SBAnim* a, int count);      // 0x004158b0
int __fastcall TBImageCount(TBImageList* l);                     // 0x00433990

// ---- intrusive doubly linked list templates (RTTI: List<T>, LinkedList<T>, ListIter<T>,
// ListIterator<T>). Instantiations: MessagePack*/TBRect* at 0x0041eb20-0x0041eff0 (bodies in
// pbscoreb.cpp), TextEffect* at 0x004248e0-0x00424ae0 (inline bodies in pbfx.cpp). Members are only
// declared here so each unit keeps its own inlining; identical instantiations are ICF-folded.
template <class T> struct ListNode
{
    T data;
    ListNode* next;
    ListNode* prev;
    ListNode() { data = 0; next = this; prev = this; }
};

template <class T> class ListIterator
{
public:
    virtual ~ListIterator() {}
    virtual bool HasNext() = 0;          // +0x04
    virtual bool HasPrev() = 0;          // +0x08
    virtual T Next() = 0;                // +0x0c
    virtual T Prev() = 0;                // +0x10
    virtual T Remove() = 0;              // +0x14
    virtual void Set(T v) = 0;           // +0x18
    virtual void Insert(T v) = 0;        // +0x1c
};

template <class T> class List
{
public:
    virtual ~List() {}
    virtual void InsertAt(int i, T v) = 0;   // +0x04
    virtual void Append(T v) = 0;            // +0x08
    virtual bool Contains(T v) = 0;          // +0x0c
    virtual T Get(int i) = 0;                // +0x10
    virtual int IndexOf(T v) = 0;            // +0x14
    virtual bool IsEmpty() = 0;              // +0x18
    virtual T Remove(T v) = 0;               // +0x1c
    virtual T RemoveAt(int i) = 0;           // +0x20
    virtual T Replace(int i, T v) = 0;       // +0x24
    virtual int Count() = 0;                 // +0x28
};

template <class T> class LinkedList;

template <class T> class ListIter : public ListIterator<T>
{
public:
    ListIter(LinkedList<T>* l)
    {
        m_list = l;
        m_cur = l->m_head;
        ListNode<T>* h = l->m_head;   // node temp: puts the next load in ecx (~EffectSequence 0x424260)
        m_next = h->next;
        m_index = 0;
    }
    virtual ~ListIter();
    virtual bool HasNext();
    virtual bool HasPrev();
    virtual T Next();
    virtual T Prev();
    virtual T Remove();
    virtual void Set(T v);
    virtual void Insert(T v);

    LinkedList<T>* m_list;   // +0x04
    ListNode<T>* m_cur;      // +0x08
    ListNode<T>* m_next;     // +0x0c
    int m_index;             // +0x10
};

template <class T> class LinkedList : public List<T>
{
public:
    LinkedList() { m_head = m_end = new ListNode<T>; m_count = 0; }
    virtual ~LinkedList()
    {
        if (m_end)
            delete m_end;
    }
    virtual void InsertAt(int i, T v);
    virtual void Append(T v);
    virtual bool Contains(T v);
    virtual T Get(int i);
    virtual int IndexOf(T v);
    virtual bool IsEmpty();
    virtual T Remove(T v);
    virtual T RemoveAt(int i);
    virtual T Replace(int i, T v);
    virtual int Count();

    ListIterator<T>* GetIterator() { return new ListIter<T>(this); }   // 0x0041eba0
    ListNode<T>* GetNode(int i)
    {
        if (i < 0 || i >= m_count)
            return 0;
        ListNode<T>* n = m_head->next;
        for (; i != 0; i--)
            n = n->next;
        return n;
    }

    ListNode<T>* m_head;     // +0x04
    ListNode<T>* m_end;      // +0x08
    int m_count;             // +0x0c
};

// ---- ScoreBoard: base of every board (vtable 0x00466b98, size 0x1c) ----
class ScoreBoard
{
public:
    ScoreBoard();                                          // 0x0041cf70
    virtual ~ScoreBoard();                                 // +0x00 dtor 0x0041cfd0, sdd 0x0041cfb0
    virtual void Layout();                                 // +0x04 0x0041cfe0 { SetMode(1); }
    virtual void Update();                                 // +0x08 0x00424ef0 (folded ret)
    virtual void Draw();                                   // +0x0c 0x00424ef0
    virtual void v10();                                    // +0x10 0x00424ef0
    virtual void TimerDone(int a);                               // +0x14 0x00440440 (folded ret 4)
    virtual void Select(int a, int b);                        // +0x18 0x0041ca80 (folded ret 8)
    virtual void SetMode(int m);                           // +0x1c 0x0041d010
    // MSVC lays out overloaded virtuals in reverse declaration order
    virtual void SetRect(TBRect* r);                       // +0x24 0x00422800
    virtual void SetRect(int x, int y, int w, int h);      // +0x20 0x0041d050
    virtual void GetRect(TBRect* r);                       // +0x2c 0x0041d070 (copy rect out)
    virtual TBRect* GetRect();                             // +0x28 0x0041cdd0
    virtual int GetDirtyRects(int a, int b);                         // +0x30 0x0041cde0 (returns 0)

    int mode;                   // +0x04 (1 after construction; 4 = done)
    TBRect rect;                // +0x08
    int type;                    // +0x18 message type (-1)
};

// ---- AnimationBoard (vtable 0x00466b20, size 0x4c; code 0x0041c4a0-0x0041c9c0) ----
class AnimationBoard : public ScoreBoard
{
public:
    AnimationBoard();                             // 0x0041c4a0
    virtual ~AnimationBoard();                    // 0x0041c510, sdd 0x0041c4f0
    virtual void Update();                        // +0x08 0x0041c5a0
    virtual void Draw();                          // +0x0c 0x0041c790
    virtual void Load(const char* name, bool isAnim); // +0x34 0x0041c860
    void SetPos(int x, int y, int mode);          // 0x0041c950
    void SetHold(int time, int frame);            // 0x0041c980
    void SetFlags(unsigned int f, bool add);      // 0x0041c9a0
    int NumFrames() { return m_numFrames; }

    int m_frame;            // +0x1c
    int m_lastFrame;        // +0x20 (-1)
    unsigned int m_start;   // +0x24 start time (timeGetTime)
    int m_numFrames;        // +0x28
    int m_frameTime;        // +0x2c ms per frame (50)
    TBImageList* m_images;  // +0x30
    SBAnim* m_anim;         // +0x34
    int m_holdTime;         // +0x38
    unsigned int m_holdUntil; // +0x3c
    int m_holdFrame;        // +0x40
    int m_dir;              // +0x44 1 forward, 2 backward
    unsigned int m_flags;   // +0x48 1 loop, 4 bounce, 8 repeat, 0x10 hold
};

// ---- SnackAnimation (vtable 0x00466b5c, size 0x58) ----
class SnackAnimation : public AnimationBoard
{
public:
    SnackAnimation();                             // 0x0041c9d0
    virtual ~SnackAnimation();                    // 0x0041cab0, sdd 0x0041ca90
    virtual void Update();                        // +0x08 0x0041cbb0
    virtual void Select(int id, int b);              // +0x18 0x0041cb30 (select snack)
    virtual void Load(const char* name, bool isAnim) {} // +0x34 0x0041ca80 (folded ret 8)

    SBAnim* m_all;          // +0x4c snackall.tba
    SBAnim* m_generic;      // +0x50 snackgeneric.tba
    int m_snack;            // +0x54 first frame of current snack in m_all
};
extern int g_snackLoaded;   // 0x0046e8ac (-1)

// ---- TextBoard and text effects (code 0x00422440-0x00424800, pbfx.cpp) ----
class TextBoard;

class TextEffect                                           // vtbl 0x004671b4
{
public:
    TextEffect(int a);                                     // 0x00422960
    virtual ~TextEffect() {}                               // ??_G 0x00422990
    virtual void Update();                                 // +0x04
    virtual void Draw(int a);                              // +0x08
    virtual void Start();                                  // +0x0c
    virtual void v10(int a, int b);                        // +0x10
    virtual bool Attach(TextBoard* b);                     // +0x14
    virtual void SetNext(int a);                           // +0x18
    virtual bool IsActive();                               // +0x1c
    void SetBoardRect(TextBoard* b, TBRect* r);            // 0x004229b0

    TextBoard* owner;           // +0x04
    int state;                  // +0x08
    int duration;               // +0x0c
    int endTime;                // +0x10
    int type;                    // +0x14
};

class TextBoard : public ScoreBoard                        // vtbl 0x0046717c
{
public:
    TextBoard(const char* text = 0, FXTableInfo* info = 0, TBRect* r = 0);  // 0x00422440
    virtual ~TextBoard();                                  // 0x00422500
    virtual void Layout();
    virtual void Update();
    virtual void Draw();
    virtual void SetRect(TBRect* r);
    virtual void SetRect(int x, int y, int w, int h);
    virtual void GetRect(TBRect* r);
    virtual TBRect* GetRect();

    void SetText(const char* s);                           // 0x00422720
    void SetFont(FXTableInfo* info);                       // 0x00422780
    void SetFont(const char* name);                        // 0x004227c0
    void SetEffect(TextEffect* e);                         // 0x00422860
    void SetFlags(unsigned int f);                         // 0x004228a0
    void ClearFlags(unsigned int f);                       // 0x004228c0
    void SetRectFrom(TBRect* r);                           // 0x00422920
    int GetEffectValue();                                  // 0x00422940
    bool IsEffectActive();                                 // 0x00422950
    void SetColor(int c) { color = c; }

    char* text;                 // +0x1c
    TextEffect* effect;         // +0x20
    TBFont* font;               // +0x24
    TBFontTextControl* control; // +0x28
    int color;                  // +0x2c
};

class GlowEffect : public TextEffect                       // vtbl 0x004671d8
{
public:
    GlowEffect(TextBoard* b);                              // 0x00422a30
    virtual ~GlowEffect();                                 // 0x00422ae0
    virtual void Update();                                 // 0x00422b00
    virtual void Draw(int a);                              // 0x00422c20
    void SetColorRange(int i, int from, int to);           // 0x00422d40
    void SetColors(int rgb1, int rgb2);                    // 0x00422dd0
    void SetPeriod(int p);                                 // 0x00422e60
    void SetTimes(int on, int off);                        // 0x00422e80

    int lastTime;               // +0x18
    int nextTime;               // +0x1c
    int onTime;                 // +0x20
    int offTime;                // +0x24
    int period;                 // +0x28
    char on;                    // +0x2c
    int glowEnd;                // +0x30
    int from[3];                // +0x34
    int to[3];                  // +0x40
    int range[3];               // +0x4c
    int cur[3];                 // +0x58
};

class ShadowEffect : public TextEffect                     // vtbl 0x00467204
{
public:
    ShadowEffect(TextBoard* b);                            // 0x00422eb0
    virtual ~ShadowEffect();                               // 0x00422af0
    virtual void Update();                                 // 0x00422f60
    virtual void Draw(int a);                              // 0x00422fb0

    unsigned int SetColor(unsigned int c);                 // 0x004230a0

    unsigned int color;         // +0x18
    int dx;                     // +0x1c
    int dy;                     // +0x20
};

class SweepEffect : public TextEffect                      // vtbl 0x00467228
{
public:
    SweepEffect(TextBoard* b);                             // 0x004230b0
    virtual ~SweepEffect();                                // 0x00423180
    virtual void Update();                                 // 0x00423200
    virtual void Draw(int a);                              // 0x004232e0
    virtual void Start();                                  // 0x00423400
    unsigned int SetColor(unsigned int c);                 // 0x00423510
    void SetDelay(int d);                                  // 0x00423520

    int index;                  // +0x18
    unsigned int hiColor;       // +0x1c
    int count;                  // +0x20
    int nextTime;               // +0x24
    int delay;                  // +0x28
    unsigned int flags;         // +0x2c
    int dir;                    // +0x30 1 forward, 2 backward
    TBRect* rects;              // +0x34
};

struct FXPoint { int x, y; };

class SlideEffect : public TextEffect                      // vtbl 0x0046724c (size 0x88)
{
public:
    SlideEffect(TextBoard* b);                             // 0x00423530
    virtual ~SlideEffect();                                // 0x004236c0
    virtual void Update();                                 // 0x00423790
    virtual void Draw(int a);                              // 0x00423840
    virtual void Start();                                  // 0x00423980
    virtual bool Attach(TextBoard* b);                     // 0x00424150
    void SetPath(int x0, int y0, int x1, int y1, bool rel); // 0x00423d10
    void Step();                                           // 0x00423d40
    void GetDelta(int i, FXPoint* d);                      // 0x00423ec0
    int IsMoving(int i);                                   // 0x00424050
    void SetSpeed(int sx, int sy, int i);                  // 0x00424090
    void SetDelay(int d);                                  // 0x004240f0
    void SetMode(int m, unsigned int f);                   // 0x00424100

    TBRect* cur;                // +0x18
    TBRect* dest;               // +0x1c
    TBRect clip;                // +0x20
    FXPoint* speed;             // +0x30
    int pad34;
    int count;                  // +0x38
    int next;                   // +0x3c
    __int64 movX;               // +0x40
    __int64 movY;               // +0x48
    int delay;                  // +0x50
    int nextTime;               // +0x54
    int fromX;                  // +0x58
    int fromY;                  // +0x5c
    int toY;                    // +0x60
    int toX;                    // +0x64
    bool relative;              // +0x68
    unsigned int mode;          // +0x6c
    bool saved;                 // +0x70
    TBRect savedRect;           // +0x74
};

class EffectSequence : public TextEffect                   // vtbl 0x00467270
{
public:
    EffectSequence(TextBoard* b);                          // 0x004241a0
    virtual ~EffectSequence();                             // 0x00424260
    virtual void Update();                                 // 0x00424340
    virtual void Draw(int a);                              // 0x004243b0
    virtual void Start();                                  // 0x004243d0
    void Add(TextEffect* e, int next);                     // 0x00424420
    static EffectSequence* __fastcall Factory(int type);  // 0x00424450

    TextEffect* cur;            // +0x18
    LinkedList<TextEffect*> list; // +0x1c
    int index;                  // +0x2c
};

// ---- TimerBoard (vtable 0x0046733c, 0x48 bytes; code 0x00424b00-0x00424f80) ----
class TimerBoard : public ScoreBoard
{
public:
    TimerBoard();                                          // 0x00424b00
    virtual ~TimerBoard();                                 // 0x00424bb0
    virtual void Layout();                                 // 0x00424ef0 (folded empty)
    virtual void Update();                                 // 0x00424c20
    virtual void Draw();                                   // 0x00424ce0
    void SetFrame(int f);                                  // 0x00424f00
    void SetVisible(bool v);                               // 0x00424f10
    bool IsVisible();                                      // 0x00424f20
    void SetTimer(int id);                                 // 0x00424f30
    void SetValue(int v);                                  // 0x00424f50
    int GetTimer();                                        // 0x00424f70
    int GetValue();                                        // 0x00424f80

    int value;                  // +0x1c
    TBAnim* anim;               // +0x20 ScoreTime.tba
    bool visible;               // +0x24
    int timer;                  // +0x28
    bool unusedFlag;                   // +0x2c
    int frame;                  // +0x30
    int shown;                  // +0x34
    int tensBlink;              // +0x38
    int onesBlink;              // +0x3c
    bool showZero;              // +0x40
    int last;                   // +0x44
};

// ---- message boards (code 0x0041f000-0x00422440, pbmessage.cpp) ----
// RTTI ScoreBoardMessage, vtable 0x00466e34.
class ScoreBoardMessage : public ScoreBoard
{
public:
    virtual ~ScoreBoardMessage() {}                         // 0x0041f210 / ??_G 0x0041f240
    virtual void SetLine1(const char* s);                   // +0x34
    virtual void SetLine2(const char* s);                   // +0x38
    virtual void SetLine3(const char* s);                   // +0x3c
    virtual void Start(const char* a, const char* b, int c) {}  // +0x40 0x0041f220
    virtual void v44();
    virtual void v48();
    virtual void v4c();
    virtual void SetString1Effect(TextEffect* e);           // +0x50 0x0041f000
    virtual void SetAnim(int id, unsigned int flags);       // +0x54
    virtual void SetText(const char* s, TextEffect* e);     // +0x58
    virtual void SetTimer(int id);                          // +0x5c
    virtual int GetTimer() { return -1; }                   // +0x60 0x0041f230
    virtual void SetValue(int v);                           // +0x64
    virtual int GetValue() { return -1; }                   // +0x68 0x0041f230
    virtual void SetTimerVisible(bool v);                   // +0x6c
    virtual bool IsTimerVisible();                          // +0x70
};

// RTTI NormalMessage, vtable 0x00466dbc, 0x34 bytes.
class NormalMessage : public ScoreBoardMessage
{
public:
    NormalMessage();                                        // 0x0041f020
    virtual ~NormalMessage();                               // 0x0041f280
    virtual void Layout();                                  // 0x0041f3c0
    virtual void Update();                                  // 0x0041f320
    virtual void Draw();                                    // 0x0041f370
    virtual int GetDirtyRects(int a, int b);                          // 0x0041f5b0
    virtual void Start(const char* a, const char* b, int c); // 0x0041f3e0
    virtual void SetString1Effect(TextEffect* e);           // 0x0041f660
    virtual void SetAnim(int id, unsigned int flags);       // 0x0041f410
    virtual void SetText(const char* s, TextEffect* e);     // 0x0041f4b0
    virtual void SetTimer(int id);                          // 0x0041f6a0
    virtual void SetValue(int v);                           // 0x0041f6c0
    virtual void SetTimerVisible(bool v);                   // 0x0041f6e0

    TextBoard* m_line1;         // +0x1c
    TextBoard* m_line2;         // +0x20
    AnimationBoard* m_anim;     // +0x24
    TextBoard* m_line3;         // +0x28
    TimerBoard* m_timer;        // +0x2c
    bool m_resetFlag;                  // +0x30
};

// RTTI BigMessage, vtable 0x00466eac, 0x2c bytes.
class BigMessage : public ScoreBoardMessage
{
public:
    BigMessage();                                           // 0x0041f700
    virtual ~BigMessage();                                  // 0x0041f870
    virtual void Layout();                                  // 0x0041f980
    virtual void Update();                                  // 0x0041f900
    virtual void Draw();                                    // 0x0041f940
    virtual int GetDirtyRects(int a, int b);                          // 0x0041fb40
    virtual void Start(const char* a, const char* b, int c); // 0x004221a0 (shared)
    virtual void SetString1Effect(TextEffect* e);           // 0x0041fbd0
    virtual void SetAnim(int id, unsigned int flags);       // 0x0041f9a0
    virtual void SetText(const char* s, TextEffect* e);     // 0x0041fa40
    virtual void SetTimer(int id);                          // 0x0041fc10
    virtual int GetTimer();                                 // 0x0041fc90
    virtual void SetValue(int v);                           // 0x0041fc30
    virtual int GetValue();                                 // 0x0041fc80
    virtual void SetTimerVisible(bool v);                   // 0x0041fc50
    virtual bool IsTimerVisible();                          // 0x0041fc70

    TextBoard* m_line1;         // +0x1c
    AnimationBoard* m_anim;     // +0x20
    TextBoard* m_line3;         // +0x24
    TimerBoard* m_timer;        // +0x28
};

// RTTI DefaultMessage, vtable 0x00466f24, 0x30 bytes: player names / scores / balls-left line.
class DefaultMessage : public ScoreBoardMessage
{
public:
    DefaultMessage();                                       // 0x0041fca0
    virtual ~DefaultMessage();                              // 0x0041fd30
    virtual void Layout();                                  // 0x004201f0 (Init)
    virtual void Update();                                  // 0x0041fdb0
    virtual void Draw();                                    // 0x00420060
    virtual int GetDirtyRects(int a, int b);                          // 0x00420880
    void SetCurrent(int i);                                 // 0x00420910

    int m_count;                // +0x1c players laid out (-1 = not yet)
    int m_cur;                  // +0x20 highlighted player
    TextBoard* m_names;         // +0x24 TextBoard[4]
    TextBoard* m_scores;        // +0x28 TextBoard[4]
    TextBoard* m_status;        // +0x2c
};

// RTTI SnackMessage, vtable 0x00466f9c, 0x2c bytes.
class SnackMessage : public ScoreBoardMessage
{
public:
    SnackMessage();                                         // 0x00420930
    virtual ~SnackMessage();                                // 0x00420b80
    virtual void Layout();                                  // 0x00420c60
    virtual void Update();                                  // 0x00420c00
    virtual void Draw();                                    // 0x00420c30
    virtual int GetDirtyRects(int a, int b);                          // 0x00420cb0
    virtual void Start(const char* a, const char* b, int c); // 0x00420c80
    void SetSnack(int id);                                  // 0x00420d10

    SnackAnimation* m_anim;     // +0x1c
    int m_snackId;              // +0x20 zeroed by the ctor, never read
    TextBoard* m_line1;         // +0x24
    TextBoard* m_line2;         // +0x28
};

// RTTI ModeMessage, vtable 0x00467014, 0x34 bytes.
class ModeMessage : public ScoreBoardMessage
{
public:
    ModeMessage();                                          // 0x00420d30
    virtual ~ModeMessage();                                 // 0x00420fd0
    virtual void Layout();                                  // 0x004211f0
    virtual void Update();                                  // 0x00421080
    virtual void Draw();                                    // 0x00421150
    virtual void SetMode(int m);                            // 0x004215d0
    virtual int GetDirtyRects(int a, int b);                          // 0x00421330
    virtual void Start(const char* a, const char* b, int c); // 0x00421300
    virtual void SetAnim(int id, unsigned int flags);       // 0x00421430
    virtual void SetText(const char* s, TextEffect* e);     // 0x004214d0
    virtual void SetTimer(int id);                          // 0x00421660
    virtual int GetTimer();                                 // 0x004216e0
    virtual void SetValue(int v);                           // 0x00421680
    virtual int GetValue();                                 // 0x004216d0
    virtual void SetTimerVisible(bool v);                   // 0x004216a0
    virtual bool IsTimerVisible();                          // 0x004216c0

    AnimationBoard* m_anim;     // +0x1c
    TextBoard* m_text;          // +0x20 SetText line
    TextBoard* m_title;         // +0x24
    TextBoard* m_score;         // +0x28 current player's score
    TextBoard* m_sub;           // +0x2c
    TimerBoard* m_timer;        // +0x30
};

// RTTI BumpModeMessage, vtable 0x0046708c, 0x44 bytes.
class BumpModeMessage : public ScoreBoardMessage
{
public:
    BumpModeMessage();                                      // 0x004216f0
    virtual ~BumpModeMessage();                             // 0x00421900
    virtual void Layout();                                  // 0x00421a50
    virtual void Update();                                  // folded with NormalMessage::Update
    virtual void Draw();                                    // 0x004219c0
    virtual void SetMode(int m);                            // 0x00421cc0
    virtual int GetDirtyRects(int a, int b);                          // 0x00421ac0
    virtual void Start(const char* a, const char* b, int c); // 0x00421a90
    virtual void SetAnim(int id, unsigned int flags);       // 0x00421b20
    virtual void SetText(const char* s, TextEffect* e);     // 0x00421bc0
    virtual void SetTimer(int id);                          // folded 0x0041f6a0
    virtual int GetTimer();                                 // 0x00421d00
    virtual void SetValue(int v);                           // folded 0x0041f6c0
    virtual int GetValue();                                 // 0x00421cf0
    virtual void SetTimerVisible(bool v);                   // folded 0x0041f6e0
    virtual bool IsTimerVisible();                          // 0x00421ce0
    void SetBumps(int a, int b, int c, int d);              // 0x00421d10
    void ClearBumps();                                      // 0x00421d70
    void DrawBumps();                                       // 0x00421d80

    AnimationBoard* m_anim;     // +0x1c
    TextBoard* m_text;          // +0x20
    TextBoard* m_title;         // +0x24
    TextBoard* m_score;         // +0x28
    TimerBoard* m_timer;        // +0x2c
    TBAnim* m_bumpAnim;         // +0x30 LogoBumps.tba (6 frames per bumper)
    int m_bump[4];              // +0x34 0..5
};

// RTTI PinWheelMessage, vtable 0x00467104, 0x38 bytes.
class PinWheelMessage : public ScoreBoardMessage
{
public:
    PinWheelMessage();                                      // 0x00421e30
    virtual ~PinWheelMessage();                             // 0x00421fb0
    virtual void Layout();                                  // 0x00422180
    virtual void Update();                                  // 0x00422050
    virtual void Draw();                                    // 0x004220a0
    virtual int GetDirtyRects(int a, int b);                          // 0x004222e0
    virtual void Start(const char* a, const char* b, int c); // 0x004221a0
    virtual void SetString1Effect(TextEffect* e);           // 0x00422370
    virtual void SetAnim(int id, unsigned int flags);       // 0x004221c0 (sets the lit masks)
    virtual void SetText(const char* s, TextEffect* e);     // 0x004221e0
    virtual void SetTimer(int id);                          // 0x004223b0
    virtual int GetTimer();                                 // 0x00422430
    virtual void SetValue(int v);                           // 0x004223d0
    virtual int GetValue();                                 // 0x00422420
    virtual void SetTimerVisible(bool v);                   // 0x004223f0
    virtual bool IsTimerVisible();                          // 0x00422410

    TextBoard* m_title;         // +0x1c
    TextBoard* m_text;          // +0x20
    TimerBoard* m_timer;        // +0x24
    TBAnimN* m_wheel;           // +0x28 LogoPin.tba (frame 0 = wheel, 1.. = lights)
    unsigned int m_flash;       // +0x2c lights that blink
    unsigned int m_on;          // +0x30 lights that are lit
    bool m_blinkOn;             // +0x34
};

extern int g_detailLevel;                              // 0x0047b75c (>= 0x4c: plain fonts)
extern char g_fontB18[100];                       // 0x0046e9a0
extern char g_fontB20[100];                       // 0x0046ea04
extern char g_fontB24[100];                       // 0x0046ea68
extern bool g_sbCreated;                          // 0x0047b1b4

// ---- ScoreBoardContainer (vtable 0x00466bd0, size 0x110), at *0x00489438 ----
// Code: pbscore.cpp 0x0041d090-0x0041e020, pbscoreb.cpp 0x0041e020-0x0041f000.
class ScoreBoardContainer : public ScoreBoard
{
public:
    struct MessagePack          // 0x2c bytes
    {
        int type;               // +0x00 2/3 mode, 4 normal, 5/9 big, 6 pinwheel, 7 snack
        int str[4];             // +0x04 string ids (or numbers, flags 1/2/4/8), -1 = none
        int anim;               // +0x14 animation id (SetAnim)
        int text;               // +0x18
        unsigned int flags;     // +0x1c 0x80 interrupt, 0x100, 0x400 sorted
        int time;               // +0x20 display time in seconds (-1 = until replaced)
        void (__cdecl* cb)(int); // +0x24
        int cbArg;              // +0x28
    };

    ScoreBoardContainer();                                  // 0x0041d090
    virtual ~ScoreBoardContainer();                         // 0x0041d230, sdd 0x0041d210
    virtual void Layout();                                  // +0x04 0x0041d3a0 (init)
    virtual void Update();                                  // +0x08 0x0041e150
    virtual void Draw();                                    // +0x0c 0x0041e420
    virtual void TimerDone(int type);                             // +0x14 0x0041e650
    virtual void Interrupt(int type, int s1, int s2, int s3, int s4, int anim, int text,
                           int time, int cb, int cbArg, unsigned int flags);           // +0x34 0x0041de00
    virtual void Interrupt3T(int type, int s1, int s2, int s3, int anim, int text, int time,
                             unsigned int flags);                                     // +0x38 0x0041de50
    virtual void Interrupt3(int type, int s1, int s2, int s3, int time, unsigned int flags); // +0x3c 0x0041de90
    virtual void Interrupt2(int type, int s1, int s2, int time, unsigned int flags);   // +0x40 0x0041df10
    virtual void Interrupt1(int type, int s1, int time, unsigned int flags);           // +0x44 0x0041ded0
    virtual void Message(int type, int s1, int s2, int s3, int s4, int anim, int text,
                         int time, int cb, int cbArg, unsigned int flags);             // +0x48 0x0041df50
    virtual void Message3T(int type, int s1, int s2, int s3, int anim, int text, int time,
                           unsigned int flags);                                       // +0x4c 0x0041dfa0
    virtual void Message3(int type, int s1, int s2, int s3, int time, unsigned int flags); // +0x50 0x0041dfe0
    virtual void Message5(int a, int b, int c, int d, unsigned int flags);  // +0x54 0x0041e060
    virtual void Message4(int a, int b, int c, unsigned int flags);         // +0x58 0x0041e020
    virtual void StopMessage(int id);                       // +0x5c 0x0041e670
    virtual void StopMode();                                // +0x60 0x0041e6e0
    virtual int TotalTime();                                // +0x64 0x0041ea50
    virtual void SetPendingTime(int v);                     // +0x68 0x0041e7e0
    virtual void SetPendingText(int v, int);                  // +0x6c 0x0041e800
    virtual void SetPendingLines(int a, int b, int c);      // +0x70 0x0041e820
    virtual void SetTimerValue(int v);                      // +0x74 0x0041e850
    virtual void SetTimerId(int v);                         // +0x78 0x0041e870
    virtual void SetTimerVisible(bool v);                   // +0x7c 0x0041e890
    virtual void SetTimerFrame(int v);                      // +0x80 0x0041e8b0
    virtual void HideTimer();                               // +0x84 0x0041eac0
    virtual void MoveTimer(int x, int y);                   // +0x88 0x0041e8d0
    virtual void ResetTimer();                              // +0x8c 0x0041e910
    virtual void SetPendingBumps(int a, int b, int c, int d); // +0x90 0x0041e940
    virtual int GetModeName();                                   // +0x94 0x0041eab0

    void ClearTimer();                                   // 0x0041d6b0
    void AddMessage(int type, int s1, int s2, int s3, int s4, int anim, int text, int time,
                    int cb, int cbArg, unsigned int flags, MessagePack* mp); // 0x0041d6c0
    ScoreBoardMessage* GetQueued();                         // 0x0041d820
    ScoreBoardMessage* ShowMessage(MessagePack* mp);        // 0x0041d870
    ScoreBoardMessage* StartModeMessage(int type, const char* a, const char* b, int anim, int text); // 0x0041e0a0
    int AddMode(ScoreBoard* m);                             // 0x0041e4b0
    void RemoveMode(ScoreBoard* m);                         // 0x0041e4e0
    ScoreBoardMessage* NextMessage();                       // 0x0041e510
    int GetTime(int which);                                 // 0x0041e530
    bool CanShow();                                         // 0x0041e5a0
    void PickSnack();                                       // 0x0041e5f0
    int GetAnimationFlags(int id);                          // 0x0041e710
    void ClearPending();                                    // 0x0041e980
    void AddDirty(TBRect* r);                               // 0x0041e9d0
    void AddDirty(int x, int y, int w, int h);              // 0x0041e9f0
    int HasOverlay();                                       // 0x0041eb00
    // Alias of 0x0041eb00 as PBDraw_Dirty (0x004161d0) sees it: the caller tests al, the body returns eax.
    bool HasOverlayB();

    MessagePack m_pack;                  // +0x1c current message
    ScoreBoard* m_modes[10];             // +0x48 ([0] = snack wipe, [1] = current message)
    int m_numModes;                      // +0x70
    LinkedList<MessagePack*> m_queue;    // +0x74
    LinkedList<TBRect*> m_unusedRects;        // +0x84
    LinkedList<TBRect*> m_dirty;         // +0x94
    DefaultMessage* m_default;           // +0xa4
    NormalMessage* m_normalMsg;                 // +0xa8
    AnimationBoard* m_wipeBall;          // +0xac wipe_ball.tba
    AnimationBoard* m_wipeCar;           // +0xb0 wipe_car.tba
    BigMessage* m_bigMsg;                    // +0xb4
    SnackMessage* m_snackMsg;                  // +0xb8
    ScoreBoardMessage* m_curMode;        // +0xbc
    ModeMessage* m_mode2;                // +0xc0
    BumpModeMessage* m_mode3;            // +0xc4
    PinWheelMessage* m_pinWheelMsg;               // +0xc8
    bool m_pending;                      // +0xcc
    int m_pTime;                         // +0xd0
    int m_pText;                         // +0xd4
    int m_pLine1, m_pLine2, m_pLine3;    // +0xd8
    int m_pTimer;                           // +0xe4
    int m_pValue;                           // +0xe8
    int m_pTimerVisible;                           // +0xec
    int m_pUnused;                           // +0xf0
    struct Quad { int v[4]; void Set(int a, int b, int c, int d) { v[0] = a; v[1] = b; v[2] = c; v[3] = d; } };
    Quad m_pBump;                        // +0xf4
    int m_timer;                         // +0x104
    int m_modeName;                           // +0x108
    TimerBoard* m_timerBoard;            // +0x10c
};

// TBRect globals with static initializers (0x0041cdf0-0x0041cf60)
extern TBRect g_sbRect0;    // 0x0047b180 (0,500,175,100)
extern TBRect g_sbRect1;    // 0x0047b190 (175,550,625,50)
extern TBRect g_sbTimerRect; // 0x0047b1a0 (743,503,51,43)
extern TBRect g_sbRect3;    // 0x0047b170 (175,550,574,50)

extern ScoreBoardContainer* g_scoreBoard;   // 0x00489438

// 0x0041cff0
int __fastcall SBC_StartTimer(ScoreBoardContainer* c, float secs, int type);

#endif
