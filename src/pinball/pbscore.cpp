// pbscore.cpp (name unknown): scoreboard unit, first half (0x0041c4a0-0x0041e020).
// ScoreBoardContainer continues in
// pbscoreb.cpp (pbdrawB) from 0x0041e020.
// The scoreboard is the strip under the playfield (y 500..600 in an 800x600 screen). The container
// owns a queue of MessagePacks; each pack, when its turn comes, is turned into text and handed to one
// of the preallocated message boards (normal, big, snack, mode, ...). AnimationBoard plays a .tba
// animation or an image list on a timer; SnackAnimation is the variant used for the snack icons.
#include "pinball/pbscore.h"
#include "pinball/pbdraw.h"
#include <stdio.h>

int g_snackLoaded = -1;     // 0x0046e8ac  first snackall.tba frame currently loaded (-1 none)

// FUNCTION: PINBALL 0x0041c4a0
AnimationBoard::AnimationBoard()
{
    m_images = 0;
    m_anim = 0;
    m_frame = 0;
    m_start = 0;
    m_numFrames = 0;
    m_holdTime = 0;
    m_holdUntil = 0;
    m_flags = 1;
    m_dir = 1;
    m_lastFrame = -1;
    m_frameTime = 50;
}

// FUNCTION: PINBALL 0x0041c4f0
// SYMBOL: ??_GAnimationBoard@@UAEPAXI@Z

// FUNCTION: PINBALL 0x0041c510
AnimationBoard::~AnimationBoard()
{
    if (m_anim)
        PBAnim_DeferRelease(m_anim, 2);
    if (m_images) {
        m_images->FreeBits(-1);
        m_images->Remove();
    }
    g_frontBuf->AddDirtyRect(&rect, 1);
}

// Advances m_frame from the elapsed time (m_frameTime ms per frame). Mode 1 = just started (stamp the
// start time), 4 = finished. Flags: 4 bounces (direction flips at the end of a run), 8 restarts
// when the run ends (else the board goes to mode 4), 0x10 pauses m_holdTime ms on m_holdFrame.
// rect is grown to cover the previous frame too when frames are skipped, so both get redrawn.
// DECOMP: `int m = mode; if (m == 1)` gives the original's `mov eax,[esi+4]; cmp eax,1` (a switch
// gives `dec eax`, a plain if `cmp dword [esi+4],1`). Same in SnackAnimation::Update.
// FUNCTION: PINBALL 0x0041c5a0
void AnimationBoard::Update()
{
    int m = mode;
    if (m == 1) {
        m_start = timeGetTime();
        SetMode(2);
    }
    if (timeGetTime() < m_holdUntil)
        return;
    int t = timeGetTime() - m_start;
    if (t < 0)
        t = 0;
    int frame = t / m_frameTime;
    unsigned int flags = m_flags;
    if ((flags & 4) && frame >= m_numFrames && frame < m_numFrames * 2) {
        frame += 1 - m_numFrames;
        if (flags & m_dir)
            m_dir = (m_dir == 1) ? 2 : 1;
    }
    if (frame < m_numFrames) {
        if (m_dir == 1)
            m_frame = frame;
        else if (m_dir == 2)
            m_frame = m_numFrames - frame - 1;
        else
            PBDebugf("AnimationBoard: bad direction");
        if (m_frame == m_holdFrame && (m_flags & 0x10)) {
            m_holdUntil = timeGetTime() + m_holdTime;
            m_start = timeGetTime() + (m_holdTime - (m_frame + 1) * m_frameTime);
        }
    } else {
        if (flags & 1) {
            m_frame = 0;
            m_dir = 1;
        } else {
            m_dir = 2;
            m_frame = m_numFrames - 1;
        }
        if (flags & 8)
            m_start = timeGetTime();
        else
            SetMode(4);
    }
    if (m_anim)
        m_anim->GetFrameRect(m_frame, &rect);
    unsigned int last = m_lastFrame;
    if (last != m_frame - 1 && (last != m_anim->m_numFrames - 1 || m_frame != 0)) {
        TBRect* d = &rect;
        TBRect r;
        m_anim->GetFrameRect(last, &r);
        TBRect* p = &r;
        if (p->w + p->x > d->w + d->x)
            d->w = p->x - d->x + p->w;
        if (p->x < d->x) {
            d->w += d->x - p->x;
            d->x = p->x;
        }
        if (p->y + p->h > d->h + d->y)
            d->h = p->y - d->y + p->h;
        if (p->y < d->y) {
            d->h += d->y - p->y;
            d->y = p->y;
        }
    }
    m_lastFrame = m_frame;
}

// FUNCTION: PINBALL 0x0041c790
void AnimationBoard::Draw()
{
    if (mode == 4)
        return;
    if (m_anim) {
        m_anim->Draw(m_frame, 0, 0, 0);
        TBRect r;
        m_anim->GetFrameRect(m_frame, &r);
        g_scoreBoard->AddDirty(&r);
        return;
    }
    if (m_images) {
        void* img = m_images->GetBitmap(m_frame);
        g_backBuf->DrawBitmap(img, rect.x, rect.y, 0);
        g_scoreBoard->AddDirty(&rect);
    }
}

// Loads a .tba animation (isAnim) or an image list and sizes rect to its first frame.
// FUNCTION: PINBALL 0x0041c860
void AnimationBoard::Load(const char* name, bool isAnim)
{
    if (m_anim && isAnim)
        m_anim->Remove();
    m_anim = 0;
    if (m_images && !isAnim) {
        m_images->FreeBits(-1);
        m_images->Remove();
    }
    m_images = 0;
    if (isAnim == true) {
        m_anim = TBLoadAnim(name, 0);
        m_frame = 0;
        m_lastFrame = -1;
        m_start = 0;
        m_numFrames = m_anim->SequenceLength(-1);
        m_frameTime = 50;
        m_anim->GetFrameRect(0, &rect);
    } else {
        m_images = TBBitmapTable::Load(name, g_tbBitmapOption);
        m_frame = 0;
        m_lastFrame = -1;
        m_start = 0;
        m_numFrames = m_images->GetCount();
        m_frameTime = 50;
        TBBitmap* img = m_images->GetBitmap(0);
        rect.x = 0;
        rect.y = 0;
        rect.h = img->height;
        rect.w = img->width;
        m_images->FreeBits(0);
    }
    SetMode(1);
}

// Does nothing when the mode argument (not the member) is 1, 2 or 3.
// FUNCTION: PINBALL 0x0041c950
void AnimationBoard::SetPos(int x, int y, int mode)
{
    if (mode == 1 || mode == 2 || mode == 3)
        return;
    rect.x = x;
    rect.y = y;
}

// FUNCTION: PINBALL 0x0041c980
void AnimationBoard::SetHold(int time, int frame)
{
    m_holdTime = time;
    m_holdFrame = frame;
}

// FUNCTION: PINBALL 0x0041c9a0
void AnimationBoard::SetFlags(unsigned int f, bool add)
{
    if (add) {
        m_flags |= f;
        return;
    }
    m_flags = f;
}

// FUNCTION: PINBALL 0x0041c9d0
SnackAnimation::SnackAnimation()
{
    m_snack = 0;
    int old = TBGetBitmapOption();
    TBSetBitmapOption(old | 0x101);     // load option only for snackall.tba
    m_all = TBLoadAnim("snackall.tba", 0);
    TBSetBitmapOption(old);
    m_generic = TBLoadAnim("snackgeneric.tba", 0);
    m_flags = 5;
    m_frame = 0;
    m_lastFrame = -1;
    m_start = 0;
    m_numFrames = 15;   // 13 generic frames, then 2 frames of the chosen snack
    m_frameTime = 50;
    m_all->GetFrameRect(0, &rect);
}

// SnackAnimation::Load is an empty inline virtual (pbscore.h); every other empty two-argument
// virtual in the game is linker-folded onto this copy.
// FUNCTION: PINBALL 0x0041ca80
// SYMBOL: ?Load@SnackAnimation@@UAEXPBD_N@Z

// FUNCTION: PINBALL 0x0041ca90
// SYMBOL: ??_GSnackAnimation@@UAEPAXI@Z

// FUNCTION: PINBALL 0x0041cab0
SnackAnimation::~SnackAnimation()
{
    if (m_all)
        PBAnim_DeferRelease(m_all, 2);
    if (m_generic)
        PBAnim_DeferRelease(m_generic, 2);
    m_anim = 0;
}

// Selects the snack: ids 0x4ee0..0x4f11 map to frame pair (id - 0x4ee0) * 2 in snackall.tba;
// only that pair is kept loaded.
// FUNCTION: PINBALL 0x0041cb30
void SnackAnimation::Select(int id, int b)
{
    if (id > 0x4edf && id < 0x4f12) {
        m_snack = id * 2 - 0x9dc0;
        if (g_snackLoaded >= 0) {
            m_all->Unload(g_snackLoaded);
            m_all->Unload(g_snackLoaded + 1);
        }
        m_all->Load(m_snack);
        m_all->Load(m_snack + 1);
        g_snackLoaded = m_snack;
        return;
    }
    PBDebugf("SnackAnimation: bad snack id");
    m_snack = 0;
}

// Same timing as AnimationBoard::Update, but the last two frames come from the selected snack in
// m_all and the rest from m_generic.
// FUNCTION: PINBALL 0x0041cbb0
void SnackAnimation::Update()
{
    int m = mode;
    if (m == 1) {
        m_start = timeGetTime();
        SetMode(2);
    }
    if (timeGetTime() < m_holdUntil)
        return;
    int t = timeGetTime() - m_start;
    if (t < 0)
        t = 0;
    int frame = t / m_frameTime;
    unsigned int flags = m_flags;
    if ((flags & 4) && frame >= m_numFrames && frame < m_numFrames * 2) {
        frame += 1 - m_numFrames;
        if (flags & m_dir)
            m_dir = (m_dir == 1) ? 2 : 1;
    }
    if (frame < m_numFrames) {
        if (m_dir == 1)
            m_frame = frame;
        else if (m_dir == 2)
            m_frame = m_numFrames - frame - 1;
        else
            PBDebugf("SnackAnimation: bad direction");
        if (m_frame == m_holdFrame && (m_flags & 0x10)) {
            m_holdUntil = timeGetTime() + m_holdTime;
            m_start = timeGetTime() + (m_holdTime - (m_frame + 1) * m_frameTime);
        }
    } else {
        if (flags & 1) {
            m_frame = 0;
            m_dir = 1;
        } else {
            m_dir = 2;
            m_frame = m_numFrames - 1;
        }
        if (flags & 8)
            m_start = timeGetTime();
        else
            SetMode(4);
    }
    if (m_frame < m_numFrames - 2) {
        m_anim = m_generic;
    } else {
        m_anim = m_all;
        m_frame = m_snack - m_numFrames + 2 + m_frame;
    }
    if (m_anim)
        m_anim->GetFrameRect(m_frame, &rect);
    unsigned int last = m_lastFrame;
    if (last != m_frame - 1 && (last != m_anim->m_numFrames - 1 || m_frame != 0)) {
        TBRect* d = &rect;
        TBRect r;
        m_anim->GetFrameRect(last, &r);
        TBRect* p = &r;
        if (p->w + p->x > d->w + d->x)
            d->w = p->x - d->x + p->w;
        if (p->x < d->x) {
            d->w += d->x - p->x;
            d->x = p->x;
        }
        if (p->y + p->h > d->h + d->y)
            d->h = p->y - d->y + p->h;
        if (p->y < d->y) {
            d->h += d->y - p->y;
            d->y = p->y;
        }
    }
    m_lastFrame = m_frame;
}

// FUNCTION: PINBALL 0x0041cdd0
// SYMBOL: ?GetRect@ScoreBoard@@UAEPAVTBRect@@XZ
TBRect* ScoreBoard::GetRect()
{
    return &rect;
}

// FUNCTION: PINBALL 0x0041cde0
int ScoreBoard::GetDirtyRects(int a, int b)
{
    return 0;
}

// Static initializers of the TBRect globals (compiler-generated).
// FUNCTION: PINBALL 0x0041cdf0
// SYMBOL: _$E4
// FUNCTION: PINBALL 0x0041ce00
// SYMBOL: _$E1
// FUNCTION: PINBALL 0x0041ce30
// SYMBOL: _$E3
// FUNCTION: PINBALL 0x0041ce40
// SYMBOL: _$E2
TBRect g_sbRect0(0, 500, 175, 100);     // 0x0047b180  x, y, w, h (screen pixels)
// FUNCTION: PINBALL 0x0041ce50
// SYMBOL: _$E9
// FUNCTION: PINBALL 0x0041ce60
// SYMBOL: _$E6
// FUNCTION: PINBALL 0x0041ce90
// SYMBOL: _$E8
// FUNCTION: PINBALL 0x0041cea0
// SYMBOL: _$E7
TBRect g_sbRect1(175, 550, 625, 50);    // 0x0047b190
// FUNCTION: PINBALL 0x0041ceb0
// SYMBOL: _$E14
// FUNCTION: PINBALL 0x0041cec0
// SYMBOL: _$E11
// FUNCTION: PINBALL 0x0041cef0
// SYMBOL: _$E13
// FUNCTION: PINBALL 0x0041cf00
// SYMBOL: _$E12
TBRect g_sbTimerRect(743, 503, 51, 43); // 0x0047b1a0  TimerBoard
// FUNCTION: PINBALL 0x0041cf10
// SYMBOL: _$E19
// FUNCTION: PINBALL 0x0041cf20
// SYMBOL: _$E16
// FUNCTION: PINBALL 0x0041cf50
// SYMBOL: _$E18
// FUNCTION: PINBALL 0x0041cf60
// SYMBOL: _$E17
TBRect g_sbRect3(175, 550, 574, 50);    // 0x0047b170

// FUNCTION: PINBALL 0x0041cf70
ScoreBoard::ScoreBoard()
{
    mode = 1;
    rect.x = 0;
    rect.y = 0;
    rect.w = 0;
    rect.h = 0;
    type = -1;
}

// FUNCTION: PINBALL 0x0041cfb0
// SYMBOL: ??_GScoreBoard@@UAEPAXI@Z

// FUNCTION: PINBALL 0x0041cfd0
ScoreBoard::~ScoreBoard()
{
}

// FUNCTION: PINBALL 0x0041cfe0
void ScoreBoard::Layout()
{
    SetMode(1);
}

static void __cdecl SBC_TimerDone(void* user, int arg);

// Starts a game timer of `secs` seconds; when it fires the container gets TimerDone(type).
// FUNCTION: PINBALL 0x0041cff0
int __fastcall SBC_StartTimer(ScoreBoardContainer* c, float secs, int type)
{
    return PBTimer_Set2(secs, SBC_TimerDone, c, type);
}

// 8 and 16 are requests to stop (16 = interrupted by a higher-priority message); both end in 4.
// FUNCTION: PINBALL 0x0041d010
void ScoreBoard::SetMode(int s)
{
    if (s == 8 || s == 16) {
        mode = 4;
        return;
    }
    mode = s;
}

// FUNCTION: PINBALL 0x0041d030
static void __cdecl SBC_TimerDone(void* user, int arg)
{
    ((ScoreBoardContainer*)user)->TimerDone(arg);
    g_scoreBoard->m_timer = 0;
}

// FUNCTION: PINBALL 0x0041d050
// SYMBOL: ?SetRect@ScoreBoard@@UAEXHHHH@Z
void ScoreBoard::SetRect(int x, int y, int w, int h)
{
    rect.x = x;
    rect.y = y;
    rect.w = w;
    rect.h = h;
}

// FUNCTION: PINBALL 0x0041d070
// SYMBOL: ?GetRect@ScoreBoard@@UAEXPAVTBRect@@@Z
void ScoreBoard::GetRect(TBRect* r)
{
    r->x = rect.x;
    r->y = rect.y;
    r->w = rect.w;
    r->h = rect.h;
}


// FUNCTION: PINBALL 0x0041d090
ScoreBoardContainer::ScoreBoardContainer()
{
    m_numModes = 0; for (int i = 0; i < 10; i++) m_modes[i] = 0;
    rect.x = 0;
    rect.y = 550;       // bottom 50 rows of the 800x600 screen
    rect.w = 800;
    rect.h = 50;
    m_default = 0;
    m_normalMsg = 0;
    m_wipeBall = 0;
    m_wipeCar = 0;
    m_bigMsg = 0;
    m_snackMsg = 0;
    m_curMode = 0;
    m_mode2 = 0;
    m_mode3 = 0;
    m_pinWheelMsg = 0;
    m_timerBoard = 0;
    m_timer = 0;
    m_modeName = 0;
    m_pending = false;
    ClearPending();
}

// FUNCTION: PINBALL 0x0041d210
// SYMBOL: ??_GScoreBoardContainer@@UAEPAXI@Z

// FUNCTION: PINBALL 0x0041d230
ScoreBoardContainer::~ScoreBoardContainer()
{
    if (m_default)
        delete m_default;
    if (m_normalMsg)
        delete m_normalMsg;
    if (m_wipeBall)
        delete m_wipeBall;
    if (m_wipeCar)
        delete m_wipeCar;
    if (m_bigMsg)
        delete m_bigMsg;
    if (m_snackMsg)
        delete m_snackMsg;
    if (m_mode2)
        delete m_mode2;
    if (m_mode3)
        delete m_mode3;
    if (m_pinWheelMsg)
        delete m_pinWheelMsg;
    if (m_timerBoard)
        delete m_timerBoard;
}

// Font file names; Layout swaps in the "x" variants when g_detailLevel <= 0x4b.
char g_fontB18[100] = "VerdanaB18.tbf";   // 0x0046e9a0
char g_fontB20[100] = "VerdanaB20.tbf";   // 0x0046ea04
char g_fontB24[100] = "VerdanaB24.tbf";   // 0x0046ea68
bool g_sbCreated;                         // 0x0047b1b4

// One-time creation of all boards (guarded by g_sbCreated); the font choice is redone every call.
// FUNCTION: PINBALL 0x0041d3a0
void ScoreBoardContainer::Layout()
{
    m_timer = 0;
    if (g_detailLevel > 0x4b) {
        TBStrCpy(g_fontB18, "VerdanaB18.tbf");
        TBStrCpy(g_fontB20, "VerdanaB20.tbf");
        TBStrCpy(g_fontB24, "VerdanaB24.tbf");
    } else {
        TBStrCpy(g_fontB18, "VerdanaB18x.tbf");
        TBStrCpy(g_fontB20, "VerdanaB20x.tbf");
        TBStrCpy(g_fontB24, "VerdanaB24x.tbf");
    }
    if (g_sbCreated)
        return;
    g_sbCreated = true;
    m_wipeCar = new AnimationBoard;
    m_wipeCar->Load("wipe_car.tba", true);
    AddMode(m_wipeCar);
    m_wipeBall = new AnimationBoard;
    m_wipeBall->Load("wipe_ball.tba", true);
    m_default = new DefaultMessage;
    m_default->SetCurrent(0);
    m_default->Layout();
    AddMode(m_default);
    m_normalMsg = new NormalMessage;
    m_normalMsg->Layout();
    m_snackMsg = new SnackMessage;
    m_snackMsg->Layout();
    m_bigMsg = new BigMessage;
    m_bigMsg->Layout();
    m_mode2 = new ModeMessage;
    m_mode2->Layout();
    m_mode3 = new BumpModeMessage;
    m_mode3->Layout();
    m_pinWheelMsg = new PinWheelMessage;
    m_pinWheelMsg->Layout();
    m_timerBoard = new TimerBoard;
    m_timerBoard->SetRect(&g_sbTimerRect);
    m_timerBoard->SetVisible(false);
}

// FUNCTION: PINBALL 0x0041d6b0
void ScoreBoardContainer::ClearTimer()
{
    m_timer = 0;
}

// Queues a message. s1..s4 are string ids, or numbers when flags bit 1/2/4/8 is set; 0 or -1 = none.
// Queue position from flags: 0x80 goes to the front and stops the board on screen, 0x100 does the
// same only if it outranks the current message's type, 0x400 inserts before the first queued pack
// of lower type; otherwise appended. mp may be a caller-owned pack to reuse.
// FUNCTION: PINBALL 0x0041d6c0
void ScoreBoardContainer::AddMessage(int type, int s1, int s2, int s3, int s4, int anim, int text,
                                     int time, int cb, int cbArg, unsigned int flags,
                                     MessagePack* mp)
{
    bool inserted = false;
    if (!mp)
        mp = new MessagePack;
    mp->type = type;
    if (!s1 && !(flags & 1))
        s1 = -1;
    mp->str[0] = s1;
    if (!s2 && !(flags & 2))
        s2 = -1;
    mp->str[1] = s2;
    if (!s3 && !(flags & 4))
        s3 = -1;
    mp->str[2] = s3;
    if (!s4 && !(flags & 8))
        s4 = -1;
    mp->str[3] = s4;
    if (!anim)
        anim = -1;
    mp->anim = anim;
    if (!text)
        text = -1;
    mp->text = text;
    mp->flags = flags;
    if (!time)
        time = -1;
    mp->time = time;
    mp->cb = (void (__cdecl*)(int))cb;
    mp->cbArg = cbArg;
    if (flags & 0x80) {
        if (m_modes[1])
            m_modes[1]->SetMode(16);
        m_queue.InsertAt(0, mp);
        return;
    }
    if (flags & 0x100) {
        if (m_modes[1] && m_modes[1]->type < type) {
            m_modes[1]->SetMode(16);
            m_queue.InsertAt(0, mp);
            return;
        }
    } else if (flags & 0x400) {
        ListIterator<MessagePack*>* it = m_queue.GetIterator();
        while (it->HasNext()) {
            if (it->Next()->type < mp->type) {
                it->Insert(mp);
                inserted = true;
                break;
            }
        }
        if (it)
            delete it;
        if (inserted)
            return;
    } else if (!(flags & 0x400)) {
        // DECOMP: redundant re-test of 0x400 (known clear here; folded only after register
        // allocation). It gives the plain case its own Append copy laid out after the exit with
        // the original's eax/edx vtable temps; a plain `else { Append; return; }` or `else goto`
        // swaps the two copies' registers (0.972). `else if (1)` works the same.
        m_queue.Append(mp);
        return;
    }
    m_queue.Append(mp);
}

// Pops the next pack (copy kept in m_pack) and starts it; 0 if the queue is empty.
// FUNCTION: PINBALL 0x0041d820
ScoreBoardMessage* ScoreBoardContainer::GetQueued()
{
    if (m_queue.IsEmpty())
        return 0;
    MessagePack* mp = m_queue.RemoveAt(0);
    m_pack = *mp;
    ScoreBoardMessage* r = ShowMessage(mp);
    delete mp;
    return r;
}

// Builds up to four text lines from the pack and starts the board for its type (see MessagePack).
// Flags 0x10/0x20/0x40 use a line as a printf format for the next one; 0xf000 selects a text effect
// (EffectSequence::Factory) for line 1. Returns the board now showing, or 0.
// FUNCTION: PINBALL 0x0041d870
ScoreBoardMessage* ScoreBoardContainer::ShowMessage(MessagePack* mp)
{
    char tmp[0x400];
    char line2[0x400];
    char line1[0x400];
    char line3[0x400];
    char line4[0x400];
    memset(line1, 0, sizeof(line1));
    memset(line2, 0, sizeof(line2));
    memset(line3, 0, sizeof(line3));
    memset(line4, 0, sizeof(line4));
    memset(tmp, 0, sizeof(tmp));
    if (mp->cb)
        mp->cb(mp->cbArg);
    int type = mp->type;
    int s1 = mp->str[0];
    int s2 = mp->str[1];
    int s3 = mp->str[2];
    int s4 = mp->str[3];
    int time = mp->anim;
    int text = mp->text;
    unsigned int flags = mp->flags;
    if (s1 > -1) {
        if (flags & 1) {
            PBFormatNumber(s1, tmp);
            PBAddCommas(tmp, line1);
        } else {
            TBStrCpy(line1, PBGetString(s1));
        }
    }
    if (s2 > -1) {
        if (flags & 2) {
            PBFormatNumber(s2, tmp);
            PBAddCommas(tmp, line2);
        } else {
            TBStrCpy(line2, PBGetString(s2));
        }
    }
    if (s3 > -1) {
        if (flags & 4) {
            PBFormatNumber(s3, tmp);
            PBAddCommas(tmp, line3);
        } else {
            TBStrCpy(line3, PBGetString(s3));
        }
    }
    if (s4 > -1) {
        if (flags & 8) {
            PBFormatNumber(s4, tmp);
            PBAddCommas(tmp, line4);
        } else {
            TBStrCpy(line4, PBGetString(s4));
        }
    }
    if (s1 > -1 && s2 > -1 && (flags & 0x10)) {
        sprintf(tmp, line1, line2);
        TBStrCpy(line1, tmp);
        memset(line2, 0, sizeof(line2));
    }
    if (s2 > -1 && s3 > -1 && (flags & 0x20)) {
        sprintf(tmp, line2, line3);
        TBStrCpy(line2, tmp);
        memset(line3, 0, sizeof(line3));
    }
    if (s3 > -1 && s4 > -1 && (flags & 0x40)) {
        sprintf(tmp, line3, line4);
        TBStrCpy(line2, tmp);       // result goes to line2, unlike the two cases above
        memset(line3, 0, sizeof(line3));
        memset(line4, 0, sizeof(line4));
    }
    PBFixText(line1);
    PBFixText(line2);
    int fx = flags & 0xf000;
    switch (type) {
    case 2:
    case 3:
        m_modeName = s1;
        return StartModeMessage(type, line1, line2, time, text);
    case 4:
        m_normalMsg->Start(line1, line2, 0);
        if (time > 0) {
            m_normalMsg->SetAnim(time, GetAnimationFlags(time));
        } else {
            m_normalMsg->SetAnim(-1, 13);
            if (g_tableDLL->tableNum == 1)
                PickSnack();
        }
        if (text > 0)
            m_normalMsg->SetText(PBGetString(text), 0);
        if (fx)
            m_normalMsg->SetString1Effect(EffectSequence::Factory(fx));
        m_normalMsg->Layout();
        return m_normalMsg;
    case 9:
        fx = 0x1000;    // big message with a forced effect; falls through
    case 5:
        m_bigMsg->Start(line1, 0, 0);
        if (time > 0) {
            m_bigMsg->SetAnim(time, GetAnimationFlags(time));
        } else {
            m_bigMsg->SetAnim(-1, 13);
            if (g_tableDLL->tableNum == 1)
                PickSnack();
        }
        if (text > 0)
            m_bigMsg->SetText(PBGetString(text), 0);
        if (fx)
            m_bigMsg->SetString1Effect(EffectSequence::Factory(fx));
        m_bigMsg->Layout();
        return m_bigMsg;
    case 6:
        m_pinWheelMsg->Start(line1, 0, 0);
        if (time > 0)
            m_pinWheelMsg->SetAnim(time, 0);
        else
            m_pinWheelMsg->SetAnim(0, 13);
        if (text > 0)
            m_pinWheelMsg->SetText(PBGetString(text), 0);
        if (fx)
            m_pinWheelMsg->SetString1Effect(EffectSequence::Factory(fx));
        m_pinWheelMsg->Layout();
        return m_pinWheelMsg;
    case 7:
        if (!m_modes[0])
            m_snackMsg->Layout();
        m_snackMsg->Start(line1, line2, 0);
        m_snackMsg->SetSnack(s1);
        return m_snackMsg;
    }
    return 0;
}

// Wrappers: Interrupt* set 0x80 (show now), Message* queue normally. The masks clear the number /
// format flags for the string slots a wrapper doesn't take.
// FUNCTION: PINBALL 0x0041de00
void ScoreBoardContainer::Interrupt(int type, int s1, int s2, int s3, int s4, int anim, int text,
                                    int time, int cb, int cbArg, unsigned int flags)
{
    AddMessage(type, s1, s2, s3, s4, anim, text, time, cb, cbArg, flags | 0x80, 0);
}

// FUNCTION: PINBALL 0x0041de50
void ScoreBoardContainer::Interrupt3T(int type, int s1, int s2, int s3, int anim, int text,
                                      int time, unsigned int flags)
{
    AddMessage(type, s1, s2, s3, -1, anim, text, time, 0, 0, flags & 0xff37 | 0x80, 0);
}

// FUNCTION: PINBALL 0x0041de90
void ScoreBoardContainer::Interrupt3(int type, int s1, int s2, int s3, int time, unsigned int flags)
{
    AddMessage(type, s1, s2, s3, -1, -1, -1, time, 0, 0, flags & 0xff37 | 0x80, 0);
}

// FUNCTION: PINBALL 0x0041ded0
void ScoreBoardContainer::Interrupt1(int type, int s1, int time, unsigned int flags)
{
    AddMessage(type, s1, -1, -1, -1, -1, -1, time, 0, 0, flags & 0xff01 | 0x80, 0);
}

// FUNCTION: PINBALL 0x0041df10
void ScoreBoardContainer::Interrupt2(int type, int s1, int s2, int time, unsigned int flags)
{
    AddMessage(type, s1, s2, -1, -1, -1, -1, time, 0, 0, flags & 0xff13 | 0x80, 0);
}

// FUNCTION: PINBALL 0x0041df50
void ScoreBoardContainer::Message(int type, int s1, int s2, int s3, int s4, int anim, int text,
                                  int time, int cb, int cbArg, unsigned int flags)
{
    AddMessage(type, s1, s2, s3, s4, anim, text, time, cb, cbArg, flags, 0);
}

// FUNCTION: PINBALL 0x0041dfa0
void ScoreBoardContainer::Message3T(int type, int s1, int s2, int s3, int anim, int text,
                                    int time, unsigned int flags)
{
    AddMessage(type, s1, s2, s3, -1, anim, text, time, 0, 0, flags & 0xffb7, 0);
}

// FUNCTION: PINBALL 0x0041dfe0
void ScoreBoardContainer::Message3(int type, int s1, int s2, int s3, int time, unsigned int flags)
{
    AddMessage(type, s1, s2, s3, -1, -1, -1, time, 0, 0, flags & 0xffb7, 0);
}
