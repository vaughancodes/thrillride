// pbscore.h: the scoreboard (Pinball.exe): ScoreBoard and its boards
// ScoreBoardContainer (g_scoreBoard), the message classes, TextBoard + text effects, TimerBoard and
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

class TBBitmapTable;
class TBFont;
class TBFontTextControl;
struct FXTableInfo;

void __cdecl PBDebugf(const char* fmt, ...);              // empty in release
const char* __fastcall PBGetString(int id);
char* __fastcall TBStrCpy(char* dst, const char* src);
int __fastcall TBSetBitmapOption(int value);             // returns previous
int __fastcall TBGetBitmapOption();
// PBTimer_Set2 (pbtimer.cpp): timer calling cb(user, value)
int __fastcall PBTimer_Set2(float secs, void (__cdecl* cb)(void*, int), void* user, int value);
int __fastcall PBTimer_Remaining(int id);
void __fastcall PBTimer_Free(int id);
void __fastcall PBFormatNumber(int n, char* buf);
int __fastcall PBAddCommas(const char* src, char* dst);
void __fastcall PBFixText(char* s);

#include "pinball/tbanim.h"                                     // TBAnim, TBLoadAnim
void __fastcall PBAnim_DeferRelease(TBAnim* anim, int count);   // pbanim.cpp

// ---- intrusive doubly linked list templates (RTTI: List<T>, LinkedList<T>, ListIter<T>,
// ListIterator<T>). Instantiations: MessagePack*/TBRect* (bodies in
// pbscoreb.cpp), TextEffect* (inline bodies in pbfx.cpp). Members are only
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
        ListNode<T>* h = l->m_head;   // node temp: puts the next load in ecx (~EffectSequence)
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

    ListIterator<T>* GetIterator() { return new ListIter<T>(this); }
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

// ---- ScoreBoard: base of every board (size 0x1c) ----
class ScoreBoard
{
public:
    ScoreBoard();
    virtual ~ScoreBoard();                                 // +0x00
    virtual void Layout();                                 // +0x04 { SetMode(1); }
    virtual void Update();                                 // +0x08 (folded ret)
    virtual void Draw();                                   // +0x0c
    virtual void Unused10();                               // +0x10 (empty; only AnimationBoard overrides it, also empty; never called)
    virtual void TimerDone(int a);                               // +0x14 (folded ret 4)
    virtual void Select(int a, int b);                        // +0x18 (folded ret 8)
    virtual void SetMode(int m);                           // +0x1c
    // MSVC lays out overloaded virtuals in reverse declaration order
    virtual void SetRect(TBRect* r);                       // +0x24
    virtual void SetRect(int x, int y, int w, int h);      // +0x20
    virtual void GetRect(TBRect* r);                       // +0x2c (copy rect out)
    virtual TBRect* GetRect();                             // +0x28
    virtual int GetDirtyRects(int a, int b);                         // +0x30 (returns 0)

    int mode;                   // +0x04 (1 after construction; 4 = done)
    TBRect rect;                // +0x08
    int type;                    // +0x18 message type (-1)
};

// ---- AnimationBoard (size 0x4c) ----
class AnimationBoard : public ScoreBoard
{
public:
    AnimationBoard();
    virtual ~AnimationBoard();
    virtual void Update();                        // +0x08
    virtual void Draw();                          // +0x0c
    virtual void Load(const char* name, bool isAnim); // +0x34
    void SetPos(int x, int y, int mode);
    void SetHold(int time, int frame);
    void SetFlags(unsigned int f, bool add);
    int NumFrames() { return m_numFrames; }

    int m_frame;            // +0x1c
    int m_lastFrame;        // +0x20 (-1)
    unsigned int m_start;   // +0x24 start time (timeGetTime)
    int m_numFrames;        // +0x28
    int m_frameTime;        // +0x2c ms per frame (50)
    TBBitmapTable* m_images;  // +0x30
    TBAnim* m_anim;         // +0x34
    int m_holdTime;         // +0x38
    unsigned int m_holdUntil; // +0x3c
    int m_holdFrame;        // +0x40
    int m_dir;              // +0x44 1 forward, 2 backward
    unsigned int m_flags;   // +0x48 1 loop, 4 bounce, 8 repeat, 0x10 hold
};

// ---- SnackAnimation (size 0x58) ----
class SnackAnimation : public AnimationBoard
{
public:
    SnackAnimation();
    virtual ~SnackAnimation();
    virtual void Update();                        // +0x08
    virtual void Select(int id, int b);              // +0x18 (select snack)
    virtual void Load(const char* name, bool isAnim) {} // +0x34 (folded ret 8)

    TBAnim* m_all;          // +0x4c snackall.tba
    TBAnim* m_generic;      // +0x50 snackgeneric.tba
    int m_snack;            // +0x54 first frame of current snack in m_all
};
extern int g_snackLoaded;   // -1

// ---- TextBoard and text effects (pbfx.cpp) ----
class TextBoard;

class TextEffect
{
public:
    TextEffect(int a);
    virtual ~TextEffect() {}                               // ??_G
    virtual void Update();                                 // +0x04
    virtual void Draw(int a);                              // +0x08
    virtual void Start();                                  // +0x0c
    virtual void Unused10(int a, int b);                   // +0x10 (ret 8; never overridden or called)
    virtual bool Attach(TextBoard* b);                     // +0x14
    virtual void SetNext(int a);                           // +0x18
    virtual bool IsActive();                               // +0x1c
    void SetBoardRect(TextBoard* b, TBRect* r);

    TextBoard* owner;           // +0x04
    int state;                  // +0x08
    int duration;               // +0x0c
    int endTime;                // +0x10
    int type;                    // +0x14
};

class TextBoard : public ScoreBoard
{
public:
    TextBoard(const char* text = 0, FXTableInfo* info = 0, TBRect* r = 0);
    virtual ~TextBoard();
    virtual void Layout();
    virtual void Update();
    virtual void Draw();
    virtual void SetRect(TBRect* r);
    virtual void SetRect(int x, int y, int w, int h);
    virtual void GetRect(TBRect* r);
    virtual TBRect* GetRect();

    void SetText(const char* s);
    void SetFont(FXTableInfo* info);
    void SetFont(const char* name);
    void SetEffect(TextEffect* e);
    void SetFlags(unsigned int f);
    void ClearFlags(unsigned int f);
    void SetRectFrom(TBRect* r);
    int GetEffectValue();
    bool IsEffectActive();
    void SetColor(int c) { color = c; }

    char* text;                 // +0x1c
    TextEffect* effect;         // +0x20
    TBFont* font;               // +0x24
    TBFontTextControl* control; // +0x28
    int color;                  // +0x2c
};

class GlowEffect : public TextEffect
{
public:
    GlowEffect(TextBoard* b);
    virtual ~GlowEffect();
    virtual void Update();
    virtual void Draw(int a);
    void SetColorRange(int i, int from, int to);
    void SetColors(int rgb1, int rgb2);
    void SetPeriod(int p);
    void SetTimes(int on, int off);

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

class ShadowEffect : public TextEffect
{
public:
    ShadowEffect(TextBoard* b);
    virtual ~ShadowEffect();
    virtual void Update();
    virtual void Draw(int a);

    unsigned int SetColor(unsigned int c);

    unsigned int color;         // +0x18
    int dx;                     // +0x1c
    int dy;                     // +0x20
};

class SweepEffect : public TextEffect
{
public:
    SweepEffect(TextBoard* b);
    virtual ~SweepEffect();
    virtual void Update();
    virtual void Draw(int a);
    virtual void Start();
    unsigned int SetColor(unsigned int c);
    void SetDelay(int d);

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

class SlideEffect : public TextEffect                      // size 0x88
{
public:
    SlideEffect(TextBoard* b);
    virtual ~SlideEffect();
    virtual void Update();
    virtual void Draw(int a);
    virtual void Start();
    virtual bool Attach(TextBoard* b);
    void SetPath(int x0, int y0, int x1, int y1, bool rel);
    void Step();
    void GetDelta(int i, FXPoint* d);
    int IsMoving(int i);
    void SetSpeed(int sx, int sy, int i);
    void SetDelay(int d);
    void SetMode(int m, unsigned int f);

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

class EffectSequence : public TextEffect
{
public:
    EffectSequence(TextBoard* b);
    virtual ~EffectSequence();
    virtual void Update();
    virtual void Draw(int a);
    virtual void Start();
    void Add(TextEffect* e, int next);
    static EffectSequence* __fastcall Factory(int type);

    TextEffect* cur;            // +0x18
    LinkedList<TextEffect*> list; // +0x1c
    int index;                  // +0x2c
};

// ---- TimerBoard (0x48 bytes) ----
class TimerBoard : public ScoreBoard
{
public:
    TimerBoard();
    virtual ~TimerBoard();
    virtual void Layout();                                 // folded empty
    virtual void Update();
    virtual void Draw();
    void SetFrame(int f);
    void SetVisible(bool v);
    bool IsVisible();
    void SetTimer(int id);
    void SetValue(int v);
    int GetTimer();
    int GetValue();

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

// ---- message boards (pbmessage.cpp) ----
// RTTI ScoreBoardMessage.
class ScoreBoardMessage : public ScoreBoard
{
public:
    virtual ~ScoreBoardMessage() {}                         // / ??_G
    virtual void SetLine1(const char* s);                   // +0x34
    virtual void SetLine2(const char* s);                   // +0x38
    virtual void SetLine3(const char* s);                   // +0x3c
    virtual void Start(const char* a, const char* b, int c) {}  // +0x40
    virtual const char* GetLine1();                         // +0x44 (returns 0; never overridden or called)
    virtual const char* GetLine2();                         // +0x48
    virtual const char* GetLine3();                         // +0x4c
    virtual void SetString1Effect(TextEffect* e);           // +0x50
    virtual void SetAnim(int id, unsigned int flags);       // +0x54
    virtual void SetText(const char* s, TextEffect* e);     // +0x58
    virtual void SetTimer(int id);                          // +0x5c
    virtual int GetTimer() { return -1; }                   // +0x60
    virtual void SetValue(int v);                           // +0x64
    virtual int GetValue() { return -1; }                   // +0x68
    virtual void SetTimerVisible(bool v);                   // +0x6c
    virtual bool IsTimerVisible();                          // +0x70
};

// RTTI NormalMessage, 0x34 bytes.
class NormalMessage : public ScoreBoardMessage
{
public:
    NormalMessage();
    virtual ~NormalMessage();
    virtual void Layout();
    virtual void Update();
    virtual void Draw();
    virtual int GetDirtyRects(int a, int b);
    virtual void Start(const char* a, const char* b, int c);
    virtual void SetString1Effect(TextEffect* e);
    virtual void SetAnim(int id, unsigned int flags);
    virtual void SetText(const char* s, TextEffect* e);
    virtual void SetTimer(int id);
    virtual void SetValue(int v);
    virtual void SetTimerVisible(bool v);

    TextBoard* m_line1;         // +0x1c
    TextBoard* m_line2;         // +0x20
    AnimationBoard* m_anim;     // +0x24
    TextBoard* m_line3;         // +0x28
    TimerBoard* m_timer;        // +0x2c
    bool m_resetFlag;                  // +0x30
};

// RTTI BigMessage, 0x2c bytes.
class BigMessage : public ScoreBoardMessage
{
public:
    BigMessage();
    virtual ~BigMessage();
    virtual void Layout();
    virtual void Update();
    virtual void Draw();
    virtual int GetDirtyRects(int a, int b);
    virtual void Start(const char* a, const char* b, int c); // shared
    virtual void SetString1Effect(TextEffect* e);
    virtual void SetAnim(int id, unsigned int flags);
    virtual void SetText(const char* s, TextEffect* e);
    virtual void SetTimer(int id);
    virtual int GetTimer();
    virtual void SetValue(int v);
    virtual int GetValue();
    virtual void SetTimerVisible(bool v);
    virtual bool IsTimerVisible();

    TextBoard* m_line1;         // +0x1c
    AnimationBoard* m_anim;     // +0x20
    TextBoard* m_line3;         // +0x24
    TimerBoard* m_timer;        // +0x28
};

// RTTI DefaultMessage, 0x30 bytes: player names / scores / balls-left line.
class DefaultMessage : public ScoreBoardMessage
{
public:
    DefaultMessage();
    virtual ~DefaultMessage();
    virtual void Layout();                                  // Init
    virtual void Update();
    virtual void Draw();
    virtual int GetDirtyRects(int a, int b);
    void SetCurrent(int i);

    int m_count;                // +0x1c players laid out (-1 = not yet)
    int m_cur;                  // +0x20 highlighted player
    TextBoard* m_names;         // +0x24 TextBoard[4]
    TextBoard* m_scores;        // +0x28 TextBoard[4]
    TextBoard* m_status;        // +0x2c
};

// RTTI SnackMessage, 0x2c bytes.
class SnackMessage : public ScoreBoardMessage
{
public:
    SnackMessage();
    virtual ~SnackMessage();
    virtual void Layout();
    virtual void Update();
    virtual void Draw();
    virtual int GetDirtyRects(int a, int b);
    virtual void Start(const char* a, const char* b, int c);
    void SetSnack(int id);

    SnackAnimation* m_anim;     // +0x1c
    int m_snackId;              // +0x20 zeroed by the ctor, never read
    TextBoard* m_line1;         // +0x24
    TextBoard* m_line2;         // +0x28
};

// RTTI ModeMessage, 0x34 bytes.
class ModeMessage : public ScoreBoardMessage
{
public:
    ModeMessage();
    virtual ~ModeMessage();
    virtual void Layout();
    virtual void Update();
    virtual void Draw();
    virtual void SetMode(int m);
    virtual int GetDirtyRects(int a, int b);
    virtual void Start(const char* a, const char* b, int c);
    virtual void SetAnim(int id, unsigned int flags);
    virtual void SetText(const char* s, TextEffect* e);
    virtual void SetTimer(int id);
    virtual int GetTimer();
    virtual void SetValue(int v);
    virtual int GetValue();
    virtual void SetTimerVisible(bool v);
    virtual bool IsTimerVisible();

    AnimationBoard* m_anim;     // +0x1c
    TextBoard* m_text;          // +0x20 SetText line
    TextBoard* m_title;         // +0x24
    TextBoard* m_score;         // +0x28 current player's score
    TextBoard* m_sub;           // +0x2c
    TimerBoard* m_timer;        // +0x30
};

// RTTI BumpModeMessage, 0x44 bytes.
class BumpModeMessage : public ScoreBoardMessage
{
public:
    BumpModeMessage();
    virtual ~BumpModeMessage();
    virtual void Layout();
    virtual void Update();                                  // folded with NormalMessage::Update
    virtual void Draw();
    virtual void SetMode(int m);
    virtual int GetDirtyRects(int a, int b);
    virtual void Start(const char* a, const char* b, int c);
    virtual void SetAnim(int id, unsigned int flags);
    virtual void SetText(const char* s, TextEffect* e);
    virtual void SetTimer(int id);                          // folded
    virtual int GetTimer();
    virtual void SetValue(int v);                           // folded
    virtual int GetValue();
    virtual void SetTimerVisible(bool v);                   // folded
    virtual bool IsTimerVisible();
    void SetBumps(int a, int b, int c, int d);
    void ClearBumps();
    void DrawBumps();

    AnimationBoard* m_anim;     // +0x1c
    TextBoard* m_text;          // +0x20
    TextBoard* m_title;         // +0x24
    TextBoard* m_score;         // +0x28
    TimerBoard* m_timer;        // +0x2c
    TBAnim* m_bumpAnim;         // +0x30 LogoBumps.tba (6 frames per bumper)
    int m_bump[4];              // +0x34 0..5
};

// RTTI PinWheelMessage, 0x38 bytes.
class PinWheelMessage : public ScoreBoardMessage
{
public:
    PinWheelMessage();
    virtual ~PinWheelMessage();
    virtual void Layout();
    virtual void Update();
    virtual void Draw();
    virtual int GetDirtyRects(int a, int b);
    virtual void Start(const char* a, const char* b, int c);
    virtual void SetString1Effect(TextEffect* e);
    virtual void SetAnim(int id, unsigned int flags);       // sets the lit masks
    virtual void SetText(const char* s, TextEffect* e);
    virtual void SetTimer(int id);
    virtual int GetTimer();
    virtual void SetValue(int v);
    virtual int GetValue();
    virtual void SetTimerVisible(bool v);
    virtual bool IsTimerVisible();

    TextBoard* m_title;         // +0x1c
    TextBoard* m_text;          // +0x20
    TimerBoard* m_timer;        // +0x24
    TBAnim* m_wheel;            // +0x28 LogoPin.tba (frame 0 = wheel, 1.. = lights)
    unsigned int m_flash;       // +0x2c lights that blink
    unsigned int m_on;          // +0x30 lights that are lit
    bool m_blinkOn;             // +0x34
};

extern int g_detailLevel;                              // >= 0x4c: plain fonts
extern char g_fontB18[100];
extern char g_fontB20[100];
extern char g_fontB24[100];
extern bool g_sbCreated;

// ---- ScoreBoardContainer (size 0x110), at *g_scoreBoard ----
// Code: pbscore.cpp, pbscoreb.cpp.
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

    ScoreBoardContainer();
    virtual ~ScoreBoardContainer();
    virtual void Layout();                                  // +0x04 (init)
    virtual void Update();                                  // +0x08
    virtual void Draw();                                    // +0x0c
    virtual void TimerDone(int type);                             // +0x14
    virtual void Interrupt(int type, int s1, int s2, int s3, int s4, int anim, int text,
                           int time, int cb, int cbArg, unsigned int flags);           // +0x34
    virtual void Interrupt3T(int type, int s1, int s2, int s3, int anim, int text, int time,
                             unsigned int flags);                                     // +0x38
    virtual void Interrupt3(int type, int s1, int s2, int s3, int time, unsigned int flags); // +0x3c
    virtual void Interrupt2(int type, int s1, int s2, int time, unsigned int flags);   // +0x40
    virtual void Interrupt1(int type, int s1, int time, unsigned int flags);           // +0x44
    virtual void Message(int type, int s1, int s2, int s3, int s4, int anim, int text,
                         int time, int cb, int cbArg, unsigned int flags);             // +0x48
    virtual void Message3T(int type, int s1, int s2, int s3, int anim, int text, int time,
                           unsigned int flags);                                       // +0x4c
    virtual void Message3(int type, int s1, int s2, int s3, int time, unsigned int flags); // +0x50
    virtual void Message5(int a, int b, int c, int d, unsigned int flags);  // +0x54
    virtual void Message4(int a, int b, int c, unsigned int flags);         // +0x58
    virtual void StopMessage(int id);                       // +0x5c
    virtual void StopMode();                                // +0x60
    virtual int TotalTime();                                // +0x64
    virtual void SetPendingTime(int v);                     // +0x68
    virtual void SetPendingText(int v, int);                  // +0x6c
    virtual void SetPendingLines(int a, int b, int c);      // +0x70
    virtual void SetTimerValue(int v);                      // +0x74
    virtual void SetTimerId(int v);                         // +0x78
    virtual void SetTimerVisible(bool v);                   // +0x7c
    virtual void SetTimerFrame(int v);                      // +0x80
    virtual void HideTimer();                               // +0x84
    virtual void MoveTimer(int x, int y);                   // +0x88
    virtual void ResetTimer();                              // +0x8c
    virtual void SetPendingBumps(int a, int b, int c, int d); // +0x90
    virtual int GetModeName();                                   // +0x94

    void ClearTimer();
    void AddMessage(int type, int s1, int s2, int s3, int s4, int anim, int text, int time,
                    int cb, int cbArg, unsigned int flags, MessagePack* mp);
    ScoreBoardMessage* GetQueued();
    ScoreBoardMessage* ShowMessage(MessagePack* mp);
    ScoreBoardMessage* StartModeMessage(int type, const char* a, const char* b, int anim, int text);
    int AddMode(ScoreBoard* m);
    void RemoveMode(ScoreBoard* m);
    ScoreBoardMessage* NextMessage();
    int GetTime(int which);
    bool CanShow();
    void PickSnack();
    int GetAnimationFlags(int id);
    void ClearPending();
    void AddDirty(TBRect* r);
    void AddDirty(int x, int y, int w, int h);
    int HasOverlay();
    // Alias of ScoreBoardContainer::HasOverlay as PBDraw_Dirty sees it: the caller tests al, the body returns eax.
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

// TBRect globals with static initializers
extern TBRect g_sbRect0;    // 0,500,175,100
extern TBRect g_sbRect1;    // 175,550,625,50
extern TBRect g_sbTimerRect; // 743,503,51,43
extern TBRect g_sbRect3;    // 175,550,574,50

extern ScoreBoardContainer* g_scoreBoard;

// SBC_StartTimer
int __fastcall SBC_StartTimer(ScoreBoardContainer* c, float secs, int type);

#endif
