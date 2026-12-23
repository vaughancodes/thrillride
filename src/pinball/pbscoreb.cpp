// pbscoreb.cpp (name unknown): second half of the ScoreBoardContainer unit, 0x0041e000-0x0041f000.
// The unit starts below 0x0041e000 (pbdrawA package); it ends with the List template
// instantiations it uses (0x0041eb20-0x0041eff0).
// Board slots: m_modes[0] is the wipe/snack animation behind the text, m_modes[1] the message on
// screen. Messages run until their timer fires (TimerDone) or something outranks them (CanShow); then the
// next queued pack is shown, else the current mode message, else the default (score) message.
// Boards redraw into the back buffer and queue their rects in m_dirty; Update copies those from the
// front buffer first so the previous frame's text is erased.
#include "pinball/pbdrawB.h"
#include "pinball/pbdraw.h"

// FUNCTION: PINBALL 0x0041e020
void ScoreBoardContainer::Message4(int a, int b, int c, unsigned int flags)
{
    AddMessage(a, b, -1, -1, -1, -1, -1, c, 0, 0, flags & 0xff81, 0);
}

// FUNCTION: PINBALL 0x0041e060
void ScoreBoardContainer::Message5(int a, int b, int c, int d, unsigned int flags)
{
    AddMessage(a, b, c, -1, -1, -1, -1, d, 0, 0, flags & 0xff93, 0);
}

// Types 2 and 3 (mode / bump mode): replaces any current mode message and flushes the queue.
// FUNCTION: PINBALL 0x0041e0a0
ScoreBoardMessage* ScoreBoardContainer::StartModeMessage(int type, const char* a, const char* b, int time, int text)
{
    StopMessage(-1);
    StopMode();
    if (type == 2) {
        if (!m_mode2)
            goto bad;
        m_curMode = m_mode2;
    } else if (type == 3) {
        if (!m_mode3)
            goto bad;
        m_curMode = m_mode3;
    } else {
        goto bad;
    }
    m_curMode->Start(a, b, 0);
    if (time > 0)
        m_curMode->SetAnim(time, 13);
    if (text > 0)
        m_curMode->SetText(PBGetString(text), 0);
    return m_curMode;
bad:
    PBDebugf("Invalide Mode Type passed into ScoreBoardContainer::StartModeMessage");
    return 0;
}

// Per frame: restore dirty rects, retire finished boards and swap in the next message (restarting
// the display timer from its pack's time, in seconds), then apply any SetPending* values to the
// message now in slot 1.
// FUNCTION: PINBALL 0x0041e150
void ScoreBoardContainer::Update()
{
    ListIterator<TBRect*>* it = m_dirty.GetIterator();
    while (it->HasNext()) {
        TBRect* r = it->Next();
        g_frontBuf->Copy(r, g_backBuf, r);
        g_backBuf->AddDirtyRect(r, 1);
        TBRect* d = it->Remove();
        if (d)
            delete d;
    }
    if (it)
        delete it;

    for (int i = 0; i < m_numModes; i++) {
        if (!m_modes[i])
            continue;
        int s = m_modes[i]->mode;
        if (s == 4 || s == 16 || (i == 1 && CanShow())) {
            int type;
            if (m_modes[i]->mode != 4 || (i == 1 && (type = m_modes[1]->type, GetTime(0) > type)))
                m_modes[i]->SetMode(16);
            RemoveMode(m_modes[i]);
            if (i == 1) {
                int t = GetTime(1);
                m_modes[1] = NextMessage();
                m_modes[1]->Layout();
                if (m_timer)
                    PBTimer_Free(m_timer);
                m_timer = 0;
                if (t > -1)
                    m_timer = SBC_StartTimer(this, (float)t, m_modes[1]->type);
                m_modes[1]->Update();
            }
        } else {
            m_modes[i]->Update();
        }
    }

    if (m_modes[1] && m_pending && dynamic_cast<ScoreBoardMessage*>(m_modes[1])) {
        ScoreBoardMessage* m = dynamic_cast<ScoreBoardMessage*>(m_modes[1]);
        if (m_pTime > -1)
            m->SetAnim(m_pTime, 13);
        if (m_pText > -1)
            m->SetText(PBGetString(m_pText), 0);
        if (m_pLine1 > -1)
            m->SetLine1(PBGetString(m_pLine1));
        if (m_pLine2 > -1)
            m->SetLine2(PBGetString(m_pLine2));
        if (m_pLine3 > -1)
            m->SetLine3(PBGetString(m_pLine3));
        if (m_pValue > -1)
            m->SetValue(m_pValue);
        if (m_pTimer > -1)
            m->SetTimer(m_pTimer);
        if (m_pTimerVisible > -1)
            m->SetTimerVisible(m_pTimerVisible != 0);
        if (m->type == 3)
            ((BumpModeMessage*)m)->SetBumps(m_pBump.v[0], m_pBump.v[1], m_pBump.v[2], m_pBump.v[3]);
        ClearPending();
    }
    m_pending = false;
    if (m_timerBoard)
        m_timerBoard->Update();
    if (mode == 1)
        SetMode(2);
}

// FUNCTION: PINBALL 0x0041e420
void ScoreBoardContainer::Draw()
{
    for (int i = 0; i < m_numModes; i++) {
        if (m_modes[i])
            m_modes[i]->Draw();
    }
    if (m_timerBoard)
        m_timerBoard->Draw();
    ListIterator<TBRect*>* it = m_dirty.GetIterator();
    while (it->HasNext())
        g_backBuf->AddDirtyRect(it->Next(), 1);
    if (it)
        delete it;
}

// FUNCTION: PINBALL 0x0041e4b0
int ScoreBoardContainer::AddMode(ScoreBoard* m)
{
    if (m && m_numModes < 10) {
        m_modes[m_numModes] = m;
        m_numModes++;
        return 1;
    }
    return 0;
}

// FUNCTION: PINBALL 0x0041e4e0
void ScoreBoardContainer::RemoveMode(ScoreBoard* m)
{
    int i;
    for (i = 0; i < m_numModes; i++) {
        if (m_modes[i] == m)
            break;
    }
    m_modes[i] = 0;
}

// FUNCTION: PINBALL 0x0041e510
ScoreBoardMessage* ScoreBoardContainer::NextMessage()
{
    ScoreBoardMessage* m = GetQueued();
    if (!m) {
        m = m_curMode;
        if (!m)
            m = m_default;
    }
    return m;
}

// which 0: type of the next message to show, 1: its display time (-1 = no timeout).
// FUNCTION: PINBALL 0x0041e530
int ScoreBoardContainer::GetTime(int which)
{
    if (!m_queue.IsEmpty()) {
        if (which == 0)
            return m_queue.Get(0)->type;
        if (which == 1)
            return m_queue.Get(0)->time;
    } else if (which == 1) {
        return -1;
    }
    if (m_curMode)
        return m_curMode->type;
    return m_default->type;
}

// True if the head of the queue may replace the message on screen: anything replaces types 0/1,
// and mode messages (2/3) give way to normal message types (> 3) and type 0.
// FUNCTION: PINBALL 0x0041e5a0
bool ScoreBoardContainer::CanShow()
{
    if (!m_queue.IsEmpty()) {
        if (!m_modes[1])
            return true;
        int cur = m_modes[1]->type;
        int next = m_queue.Get(0)->type;
        if (cur <= 1)
            return true;
        if (cur <= 3 && (next > 3 || next == 0))
            return true;
    }
    return false;
}

// Picks the ball or car wipe animation for slot 0 at random.
// FUNCTION: PINBALL 0x0041e5f0
void ScoreBoardContainer::PickSnack()
{
    if (m_modes[0] && !dynamic_cast<SnackMessage*>(m_modes[1]))
        return;
    if (g_random.Range(0, 2) == 2) {
        m_modes[0] = m_wipeBall;
        m_wipeBall->Layout();
    } else {
        m_modes[0] = m_wipeCar;
        m_wipeCar->Layout();
    }
}

// Display timer callback: ends the message on screen if it is still the one the timer was for.
// FUNCTION: PINBALL 0x0041e650
void ScoreBoardContainer::TimerDone(int type)
{
    ScoreBoard* m = m_modes[1];
    if (m && m->type == type)
        m->SetMode(8);
}

// Ends the message on screen and drops queued packs of type id (-1 = all).
// FUNCTION: PINBALL 0x0041e670
void ScoreBoardContainer::StopMessage(int id)
{
    if (m_modes[1])
        m_modes[1]->SetMode(4);
    ListIterator<ScoreBoardContainer::MessagePack*>* it = m_queue.GetIterator();
    while (it->HasNext()) {
        if (it->Next()->type == id || id == -1)
            delete it->Remove();
    }
    if (it)
        delete it;
}

// FUNCTION: PINBALL 0x0041e6e0
void ScoreBoardContainer::StopMode()
{
    if (m_curMode)
        m_curMode->SetMode(4);
    m_modeName = 0;
    m_curMode = 0;
}

// AnimationBoard flags (see AnimationBoard::Update) for each scoreboard animation string id.
// FUNCTION: PINBALL 0x0041e710
int ScoreBoardContainer::GetAnimationFlags(int id)
{
    switch (id) {
    case 0x4f50: case 0x4f51: case 0x4f52: case 0x4f53: case 0x4f54: case 0x4f55:
    case 0x4f56: case 0x4f57: case 0x4f58: case 0x4f59: case 0x4f5a: case 0x4f5b:
    case 0x4f5c: case 0x4f5d: case 0x4f5e: case 0x4f5f: case 0x4f60: case 0x4f61:
    case 0x4f62: case 0x4f63: case 0x4f64: case 0x4f65: case 0x4f67: case 0x4f68:
    case 0x4f6a: case 0x4f6b: case 0x4f6c: case 0x4f6e: case 0x4f6f: case 0x4f70:
    case 0x4f71: case 0x4f72: case 0x4f73: case 0x4f74: case 0x4f75: case 0x4f76:
    case 0x4f77: case 0x4f78: case 0x4f79: case 0x4f7a: case 0x4f7b: case 0x4f7c:
    case 0x4f91: case 0x4f92: case 0x4f93: case 0x4f94: case 0x4f95: case 0x4f96:
    case 0x4f97:
        return 13;
    case 0x4f69: case 0x4f7e: case 0x4f7f: case 0x4f80: case 0x4f81: case 0x4f82:
    case 0x4f83: case 0x4f84: case 0x4f85: case 0x4f86: case 0x4f87: case 0x4f88:
    case 0x4f89: case 0x4f8a: case 0x4f8b: case 0x4f8c: case 0x4f8d: case 0x4f8e:
    case 0x4f8f: case 0x4f90:
        return 9;
    case 0x4f66: case 0x4f6d: case 0x4f98: case 0x4f99: case 0x4f9a: case 0x4f9b:
    case 0x4f9c: case 0x4f9d: case 0x4f9e: case 0x4f9f: case 0x4fa0: case 0x4fa1:
    case 0x4fa2: case 0x4fa3: case 0x4fa4: case 0x4fa5: case 0x4fa6: case 0x4fa7:
    case 0x4fa8: case 0x4fa9: case 0x4faa: case 0x4fab:
        return 1;
    }
    PBDebugf("Invalid Animation Id in ScoreBoardContainer::GetAnimationFlags (%d = %s)", id,
             PBGetString(id));
    return 0;
}

// SetPending*: values applied to the current message on the next Update (-1 = unchanged).
// FUNCTION: PINBALL 0x0041e7e0
void ScoreBoardContainer::SetPendingTime(int v)
{
    m_pending = true;
    m_pTime = v;
}

// FUNCTION: PINBALL 0x0041e800
void ScoreBoardContainer::SetPendingText(int v, int)
{
    m_pending = true;
    m_pText = v;
}

// FUNCTION: PINBALL 0x0041e820
void ScoreBoardContainer::SetPendingLines(int a, int b, int c)
{
    m_pLine1 = a;
    m_pLine2 = b;
    m_pLine3 = c;
    m_pending = true;
}

// FUNCTION: PINBALL 0x0041e850
void ScoreBoardContainer::SetTimerValue(int v)
{
    if (m_timerBoard)
        m_timerBoard->SetValue(v);
}

// FUNCTION: PINBALL 0x0041e870
void ScoreBoardContainer::SetTimerId(int v)
{
    if (m_timerBoard)
        m_timerBoard->SetTimer(v);
}

// FUNCTION: PINBALL 0x0041e890
void ScoreBoardContainer::SetTimerVisible(bool v)
{
    if (m_timerBoard)
        m_timerBoard->SetVisible(v);
}

// FUNCTION: PINBALL 0x0041e8b0
void ScoreBoardContainer::SetTimerFrame(int v)
{
    if (m_timerBoard)
        m_timerBoard->SetFrame(v);
}

// FUNCTION: PINBALL 0x0041e8d0
void ScoreBoardContainer::MoveTimer(int x, int y)
{
    if (m_timerBoard) {
        TBRect* r = m_timerBoard->GetRect();
        m_timerBoard->SetRect(x, y, r->w, r->h);
    }
}

// FUNCTION: PINBALL 0x0041e910
void ScoreBoardContainer::ResetTimer()
{
    if (m_timerBoard) {
        m_timerBoard->SetRect(&g_sbTimerRect);
        m_timerBoard->SetFrame(0);
    }
}

// FUNCTION: PINBALL 0x0041e940
void ScoreBoardContainer::SetPendingBumps(int a, int b, int c, int d)
{
    m_pBump.v[0] = a;
    m_pBump.v[1] = b;
    m_pBump.v[2] = c;
    m_pBump.v[3] = d;
    m_pending = true;
}

// FUNCTION: PINBALL 0x0041e980
void ScoreBoardContainer::ClearPending()
{
    m_pTime = -1;
    m_pText = -1;
    m_pLine1 = -1;
    m_pLine2 = -1;
    m_pLine3 = -1;
    m_pTimer = -1;
    m_pValue = -1;
    m_pTimerVisible = -1;
    m_pUnused = -1;
    for (int i = 0; i < 4; i++)
        m_pBump.v[i] = -1;
}

// FUNCTION: PINBALL 0x0041e9d0
// SYMBOL: ?AddDirty@ScoreBoardContainer@@QAEXPAVTBRect@@@Z
void ScoreBoardContainer::AddDirty(TBRect* r)
{
    AddDirty(r->x, r->y, r->w, r->h);
}

// FUNCTION: PINBALL 0x0041e9f0
// SYMBOL: ?AddDirty@ScoreBoardContainer@@QAEXHHHH@Z
void ScoreBoardContainer::AddDirty(int x, int y, int w, int h)
{
    m_dirty.Append(new TBRect(x, y, w, h));
}

// Seconds until the queue drains: current timer plus queued display times; -1 if any is open-ended.
// FUNCTION: PINBALL 0x0041ea50
int ScoreBoardContainer::TotalTime()
{
    int t = 0;
    if (m_timer)
        t = PBTimer_Remaining(m_timer);
    ListIterator<ScoreBoardContainer::MessagePack*>* it = m_queue.GetIterator();
    while (it->HasNext()) {
        ScoreBoardContainer::MessagePack* p = it->Next();
        if (p->time <= -1) {
            t = -1;
            break;
        }
        t += p->time;
    }
    if (it)
        delete it;
    return t;
}

// FUNCTION: PINBALL 0x0041eab0
int ScoreBoardContainer::GetModeName()
{
    return m_modeName;
}

// FUNCTION: PINBALL 0x0041eac0
void ScoreBoardContainer::HideTimer()
{
    if (m_timerBoard) {
        m_timerBoard->SetVisible(false);
        m_timerBoard->SetTimer(-1);
        m_timerBoard->SetValue(-1);
        m_timer = -1;
    }
}

// FUNCTION: PINBALL 0x0041eb00
int ScoreBoardContainer::HasOverlay()
{
    if (m_timerBoard && m_timerBoard->IsVisible())
        return 1;
    return 0;
}

// ---- template instantiations (COMDAT, emitted at the end of the unit) ----

// FUNCTION: PINBALL 0x0041eb20
// SYMBOL: ??1?$List@PAUMessagePack@ScoreBoardContainer@@@@UAE@XZ

// FUNCTION: PINBALL 0x0041eb30
// SYMBOL: ??1?$List@PAVTBRect@@@@UAE@XZ

// FUNCTION: PINBALL 0x0041eb40
// SYMBOL: ??_G?$List@PAUMessagePack@ScoreBoardContainer@@@@UAEPAXI@Z

// FUNCTION: PINBALL 0x0041eb60
// SYMBOL: ??_G?$List@PAVTBRect@@@@UAEPAXI@Z

// FUNCTION: PINBALL 0x0041eb80
// SYMBOL: ?Contains@?$LinkedList@PAUMessagePack@ScoreBoardContainer@@@@UAE_NPAUMessagePack@ScoreBoardContainer@@@Z
template <class T> bool LinkedList<T>::Contains(T v)
{
    return IndexOf(v) != -1;
}

// FUNCTION: PINBALL 0x0041eba0
// SYMBOL: ?GetIterator@?$LinkedList@PAUMessagePack@ScoreBoardContainer@@@@QAEPAV?$ListIterator@PAUMessagePack@ScoreBoardContainer@@@@XZ

// FUNCTION: PINBALL 0x0041ebe0
// SYMBOL: ??1?$LinkedList@PAUMessagePack@ScoreBoardContainer@@@@UAE@XZ

// FUNCTION: PINBALL 0x0041ec40
// SYMBOL: ?InsertAt@?$LinkedList@PAUMessagePack@ScoreBoardContainer@@@@UAEXHPAUMessagePack@ScoreBoardContainer@@@Z
template <class T> void LinkedList<T>::InsertAt(int i, T v)
{
    ListNode<T>* at = GetNode(i);
    if (!at && i != 0)
        return;
    ListNode<T>* n = new ListNode<T>;
    n->data = v;
    if (at) {
        n->next = at;
        n->prev = at->prev;
    } else {
        n->next = m_head->next;
        n->prev = m_head;
    }
    n->prev->next = n;
    n->next->prev = n;
    m_count++;
}

// FUNCTION: PINBALL 0x0041ecd0
// SYMBOL: ?Append@?$LinkedList@PAUMessagePack@ScoreBoardContainer@@@@UAEXPAUMessagePack@ScoreBoardContainer@@@Z
template <class T> void LinkedList<T>::Append(T v)
{
    ListNode<T>* n = new ListNode<T>;
    n->data = v;
    n->prev = m_head->prev;
    n->next = m_end;
    m_head->prev->next = n;
    m_head->prev = n;
    m_count++;
}

// FUNCTION: PINBALL 0x0041ed20
// SYMBOL: ?Replace@?$LinkedList@PAUMessagePack@ScoreBoardContainer@@@@UAEPAUMessagePack@ScoreBoardContainer@@HPAU23@@Z
template <class T> T LinkedList<T>::Replace(int i, T v)
{
    T old = 0;
    if (i >= 0 && i < m_count) {
        ListNode<T>* n = m_head->next;
        for (; i != 0; i--)
            n = n->next;
        if (n) {
            old = n->data;
            n->data = v;
        }
    }
    return old;
}

// FUNCTION: PINBALL 0x0041ed60
// SYMBOL: ?GetIterator@?$LinkedList@PAVTBRect@@@@QAEPAV?$ListIterator@PAVTBRect@@@@XZ

// FUNCTION: PINBALL 0x0041eda0
// SYMBOL: ??1?$LinkedList@PAVTBRect@@@@UAE@XZ

// FUNCTION: PINBALL 0x0041ee00
// SYMBOL: ??_G?$LinkedList@PAUMessagePack@ScoreBoardContainer@@@@UAEPAXI@Z

// FUNCTION: PINBALL 0x0041ee20
// SYMBOL: ??_G?$LinkedList@PAVTBRect@@@@UAEPAXI@Z

// FUNCTION: PINBALL 0x0041ee40
// SYMBOL: ?Prev@?$ListIter@PAUMessagePack@ScoreBoardContainer@@@@UAEPAUMessagePack@ScoreBoardContainer@@XZ
template <class T> T ListIter<T>::Prev()
{
    if (m_index == 0)
        return 0;
    m_cur = m_next = m_next->prev;
    m_index--;
    return m_cur->data;
}

// FUNCTION: PINBALL 0x0041ee60
// SYMBOL: ?HasNext@?$ListIter@PAUMessagePack@ScoreBoardContainer@@@@UAE_NXZ
template <class T> bool ListIter<T>::HasNext()
{
    return m_index != m_list->Count();
}

// FUNCTION: PINBALL 0x0041ee80
// SYMBOL: ?Next@?$ListIter@PAUMessagePack@ScoreBoardContainer@@@@UAEPAUMessagePack@ScoreBoardContainer@@XZ
template <class T> T ListIter<T>::Next()
{
    int i = m_index;
    if (i == m_list->Count())
        return 0;
    m_cur = m_next;
    T& d = m_cur->data;
    m_next = m_cur->next;
    m_index = i + 1;
    return d;
}

// FUNCTION: PINBALL 0x0041eeb0
// SYMBOL: ?Remove@?$ListIter@PAUMessagePack@ScoreBoardContainer@@@@UAEPAUMessagePack@ScoreBoardContainer@@XZ
template <class T> T ListIter<T>::Remove()
{
    T v = m_list->Remove(m_cur->data);
    if (!v)
        return v;
    if (m_next == m_cur) {
        m_next = m_cur->next;
        m_cur = m_list->m_head;
    } else {
        m_index--;
        m_cur = m_list->m_head;
    }
    return v;
}

// FUNCTION: PINBALL 0x0041ef00
// SYMBOL: ?Set@?$ListIter@PAUMessagePack@ScoreBoardContainer@@@@UAEXPAUMessagePack@ScoreBoardContainer@@@Z
template <class T> void ListIter<T>::Set(T v)
{
    m_list->Replace(m_list->IndexOf(m_cur->data), v);
}

// FUNCTION: PINBALL 0x0041ef30
// SYMBOL: ?Insert@?$ListIter@PAUMessagePack@ScoreBoardContainer@@@@UAEXPAUMessagePack@ScoreBoardContainer@@@Z
template <class T> void ListIter<T>::Insert(T v)
{
    m_list->InsertAt(m_list->IndexOf(m_cur->data), v);
    m_index++;
}

// FUNCTION: PINBALL 0x0041ef60
// SYMBOL: ??_G?$ListIter@PAUMessagePack@ScoreBoardContainer@@@@UAEPAXI@Z

// FUNCTION: PINBALL 0x0041ef80
// SYMBOL: ??1?$ListIter@PAUMessagePack@ScoreBoardContainer@@@@UAE@XZ
template <class T> ListIter<T>::~ListIter()
{
}

// FUNCTION: PINBALL 0x0041ef90
// SYMBOL: ??_G?$ListIterator@PAUMessagePack@ScoreBoardContainer@@@@UAEPAXI@Z

// FUNCTION: PINBALL 0x0041efb0
// SYMBOL: ??_G?$ListIter@PAVTBRect@@@@UAEPAXI@Z

// FUNCTION: PINBALL 0x0041efd0
// SYMBOL: ??1?$ListIter@PAVTBRect@@@@UAE@XZ

// FUNCTION: PINBALL 0x0041efe0
// SYMBOL: ??_G?$ListIterator@PAVTBRect@@@@UAEPAXI@Z

template class List<ScoreBoardContainer::MessagePack*>;
template class List<TBRect*>;
template class LinkedList<ScoreBoardContainer::MessagePack*>;
template class LinkedList<TBRect*>;
template class ListIterator<ScoreBoardContainer::MessagePack*>;
template class ListIterator<TBRect*>;
template class ListIter<ScoreBoardContainer::MessagePack*>;
template class ListIter<TBRect*>;
