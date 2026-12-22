// pbfx.cpp (name unknown): TextBoard, text effects, EffectSequence, TimerBoard.
// Pinball.exe 0x00422440-0x00424fa0. Class names from RTTI.
//
// Scoreboard text: a TextBoard is one line of text in a font, laid out inside a rect on the
// scoreboard back buffer (g_fxBackBuf). It can own one TextEffect that takes over drawing:
// glow (colour pulse), drop shadow, sweep (one highlighted letter running along the text),
// slide (letters fly in one by one) or an EffectSequence that runs several in turn.
// TimerBoard draws the two-digit countdown from ScoreTime.tba.
// Times are timeGetTime() milliseconds. Colours passed to TBMapColor are packed as
// (flag << 16 | rgb555) << 8 | palette index -- 0x1000000 black, 0x17fffff white -- and it
// returns whichever half suits the screen mode. Values handed straight to SetColor/SetColors
// here are already in the 16-bit form, 0x10000 | rgb555.
// Every drawn rect is reported to g_scoreBoard->AddDirty so the board knows what to blit.
#include "pinball/pbfx.h"

// DECOMP: List<TextEffect*> members this unit sees inline (0x004248e0-0x00424ae0).
template <class T> inline T LinkedList<T>::Get(int i)
{
    if (i >= 0 && i < m_count) {
        ListNode<T>* n = m_head->next;
        for (; i; i--)
            n = n->next;
        if (n)
            return n->data;
    }
    return 0;
}
template <class T> inline int LinkedList<T>::IndexOf(T v)
{
    ListNode<T>* n = m_head->next;
    int i = 0;
    while (n->data != v && n != m_head) {
        n = n->next;
        i++;
    }
    if (n->data != v)
        i = -1;
    return i;
}
template <class T> inline bool LinkedList<T>::IsEmpty() { return m_count == 0; }
template <class T> inline T LinkedList<T>::Remove(T v)
{
    int i = IndexOf(v);
    if (i > -1)
        return RemoveAt(i);
    return 0;
}
template <class T> inline T LinkedList<T>::RemoveAt(int i)
{
    ListNode<T>* n;
    if (i < 0 || i >= m_count) {
        n = 0;
    } else {
        n = m_head->next;
        for (; i; i--)
            n = n->next;
    }
    n->prev->next = n->next;
    n->next->prev = n->prev;
    T v = n->data;
    if (n)
        delete n;
    m_count--;
    return v;
}
template <class T> inline int LinkedList<T>::Count() { return m_count; }
template <class T> inline ListIter<T>::~ListIter() {}
template <class T> inline bool ListIter<T>::HasPrev() { return m_index != 0; }

// s: initial text (copied), info: table info whose fontName is loaded, r: layout rect.
// FUNCTION: PINBALL 0x00422440
TextBoard::TextBoard(const char* s, FXTableInfo* info, TBRect* r)
{
    control = new TBFontTextControl;
    text = 0;
    font = 0;
    effect = 0;
    color = -1;
    SetFont(info);
    SetText(s);
    SetRect(r);
    Layout();
}

// FUNCTION: PINBALL 0x00422500
TextBoard::~TextBoard()
{
    if (control)
        operator delete(control);
    if (text)
        delete text;
    if (font)
        font->Release();
    if (effect)
        delete effect;
}

// Draw the text at rect.x/y, or let the attached effect draw it. color -1 = font's own colour.
// FUNCTION: PINBALL 0x00422590
void TextBoard::Draw()
{
    if (text && font) {
        if (effect) {
            effect->Draw(0);
        } else if (color != -1) {
            ((FXBuffer*)g_fxBackBuf)->SetColor(color);
            font->Draw(g_fxBackBuf, text, rect.x, rect.y, -1);
            ((FXBuffer*)g_fxBackBuf)->SetColor(color);
        } else {
            font->Draw(g_fxBackBuf, text, rect.x, rect.y, -1);
        }
        g_scoreBoard->AddDirty(&rect);
    }
}

// FUNCTION: PINBALL 0x00422650
void TextBoard::Update()
{
    if (effect)
        effect->Update();
}

// Fit rect.w to the text width (+10 px slack), keeping it centred if the control's
// centre flag (2) is set, then copy the rect into the text control and restart the effect.
// FUNCTION: PINBALL 0x00422660
void TextBoard::Layout()
{
    if (!text)
        return;
    if (!font)
        return;
    control->text = text;
    control->font = font;
    int tw = font->GetWidth(text, -1, true) + 10;
    int w = rect.w;
    if (tw > w) {
        int d = tw - w;
        if (control->flags & 2)
            rect.x -= d / 2;
        w += d;
    } else {
        if (tw >= w)
            goto done;
        int d = w - tw;
        if (control->flags & 2)
            rect.x += d / 2;
        w -= d;
    }
    rect.w = w;
done:
    control->rect.x = rect.x;
    control->rect.y = rect.y;
    control->rect.h = rect.h;
    control->rect.w = rect.w;
    if (effect)
        effect->Start();
}

// FUNCTION: PINBALL 0x00422720
void TextBoard::SetText(const char* s)
{
    if (text)
        delete text;
    text = 0;
    if (s && TBStrLen(s) >= 1) {
        text = new char[TBStrLen(s) + 1];
        TBStrCpy(text, s);
        Layout();
    }
}

// FUNCTION: PINBALL 0x00422780
// SYMBOL: ?SetFont@TextBoard@@QAEXPAUFXTableInfo@@@Z
void TextBoard::SetFont(FXTableInfo* info)
{
    if (info) {
        if (font)
            font->Release();
        font = TBLoadFont(info->fontName);
        Layout();
    }
}

// FUNCTION: PINBALL 0x004227c0
// SYMBOL: ?SetFont@TextBoard@@QAEXPBD@Z
void TextBoard::SetFont(const char* name)
{
    if (name) {
        TBFont* f = TBLoadFont(name);
        if (f) {
            if (font)
                font->Release();
            font = f;
            Layout();
        }
    }
}

// FUNCTION: PINBALL 0x00422800
// SYMBOL: ?SetRect@TextBoard@@UAEXPAVTBRect@@@Z
void TextBoard::SetRect(TBRect* r)
{
    if (r)
        SetRect(r->x, r->y, r->w, r->h);
}

// FUNCTION: PINBALL 0x00422830
// SYMBOL: ?SetRect@TextBoard@@UAEXHHHH@Z
void TextBoard::SetRect(int x, int y, int w, int h)
{
    rect.x = x;
    rect.y = y;
    rect.w = w;
    rect.h = h;
    Layout();
}

// Takes ownership of e (deletes any previous effect). If e is already attached to another
// board it is not used (and not deleted).
// FUNCTION: PINBALL 0x00422860
void TextBoard::SetEffect(TextEffect* e)
{
    if (effect)
        delete effect;
    effect = 0;
    if (e && e->Attach(this)) {
        effect = e;
        e->Start();
    }
}

// FUNCTION: PINBALL 0x004228a0
void TextBoard::SetFlags(unsigned int f)
{
    if (control)
        control->flags |= f;
}

// FUNCTION: PINBALL 0x004228c0
void TextBoard::ClearFlags(unsigned int f)
{
    if (control)
        control->flags &= ~f;
}

// FUNCTION: PINBALL 0x004228e0
// SYMBOL: ?GetRect@TextBoard@@UAEPAVTBRect@@XZ
TBRect* TextBoard::GetRect()
{
    return &rect;
}

// FUNCTION: PINBALL 0x004228f0
// SYMBOL: ?GetRect@TextBoard@@UAEXPAVTBRect@@@Z
void TextBoard::GetRect(TBRect* r)
{
    *r = *GetRect();
}

// FUNCTION: PINBALL 0x00422920
void TextBoard::SetRectFrom(TBRect* r)
{
    rect.x = r->x;
    rect.y = r->y;
    rect.w = r->w;
    rect.h = r->h;
}

// Returns the effect's type id (f14), 0 with no effect.
// FUNCTION: PINBALL 0x00422940
int TextBoard::GetEffectValue()
{
    if (effect)
        return effect->f14;
    return 0;
}

// FUNCTION: PINBALL 0x00422950
bool TextBoard::IsEffectActive()
{
    if (effect)
        return effect->IsActive();
    return false;
}

// TextEffect base. state: 1 = (re)started, 2 = running, 4 = finished. duration -1 = forever.
// f14 is the effect type id: 1 glow, 4 shadow, 5 sweep, 6 slide, 7 sequence.
// FUNCTION: PINBALL 0x00422960
TextEffect::TextEffect(int a)
{
    state = 1;
    f14 = 0;
    endTime = -1;
    duration = -1;
}


// FUNCTION: PINBALL 0x00422990
// SYMBOL: ??_GTextEffect@@UAEPAXI@Z

// FUNCTION: PINBALL 0x004229b0
void TextEffect::SetBoardRect(TextBoard* b, TBRect* r)
{
    b->SetRectFrom(r);
}

// FUNCTION: PINBALL 0x004229d0
bool TextEffect::Attach(TextBoard* b)
{
    if (!b)
        return false;
    if (owner && owner != b) {
        PBDebugf("text effect can't be associated with multiple text boards");
        return false;
    }
    owner = b;
    return true;
}

// Sets how long (ms) the effect runs once started; used by EffectSequence::Add.
// FUNCTION: PINBALL 0x00422a10
void TextEffect::SetNext(int a)
{
    duration = a;
}

// FUNCTION: PINBALL 0x00422a20
void TextEffect::Start()
{
    state = 1;
}

// Defaults: 500 ms fade, then hold 400 ms at the 'on' end; yellow (0x7fe8) <-> orange (0x7ea8).
// FUNCTION: PINBALL 0x00422a30
GlowEffect::GlowEffect(TextBoard* b) : TextEffect(0)
{
    owner = b;
    f14 = 1;
    lastTime = timeGetTime();
    nextTime = timeGetTime();
    onTime = 400;
    offTime = 0;
    on = 1;
    period = 500;
    glowEnd = 0;
    for (int i = 0; i < 3; i++) {
        from[i] = 0;
        to[i] = 0;
        range[i] = 0;
        cur[i] = 0;
    }
    SetColors(0x17fe8, 0x17ea8);
}

// FUNCTION: PINBALL 0x00422ae0
GlowEffect::~GlowEffect()
{
}

// FUNCTION: PINBALL 0x00422af0
ShadowEffect::~ShadowEffect()
{
}

// FUNCTION: PINBALL 0x00422b00
void GlowEffect::Update()
{
    if (state == 1) {
        if (duration > -1)
            glowEnd = timeGetTime() + duration;
        state = 2;
    }
    if (glowEnd > -1 && state != 4 && glowEnd < timeGetTime())
        state = 4;
    if (timeGetTime() >= nextTime) {
        int dt = timeGetTime() - lastTime;
        if (dt < 0)
            dt = 0;
        double t = (double)dt / period;     // 0..1 through the current fade
        if (t >= 1.0) {
            t = 0;
            lastTime = timeGetTime();
            lastTime = (on == 1 ? onTime : offTime) + lastTime;  // hold at this end
            on = !on;
        }
        for (int i = 0; i < 3; i++) {   // fade each channel from/to, up when on, down when off
            if (range[i])
                cur[i] = (int)(on == 1 ? (from[i] <= to[i] ? from[i] + range[i] * t : to[i] + range[i] * t) : (from[i] <= to[i] ? to[i] - range[i] * t : from[i] - range[i] * t));
        }
    }
}

// r,g,b (0-255) to a tagged 15-bit colour (0x10000 | 5:5:5).
// DECOMP: Written with multiplies: with `<< 5`/`<< 2` MSVC folds the
// `| 0x200` into the last term, the original keeps `or dh,2` where it is.
static inline unsigned int FXRGB16(int r, int g, int b)
{
    return ((((r & ~7) | 0x200) * 32) | (g & ~7)) * 4 | b >> 3;
}

// FUNCTION: PINBALL 0x00422c20
void GlowEffect::Draw(int a)
{
    if (!owner) {
        PBDebugf("Trying to a draw text effect which is not attacted to a text board int GlowEffect::Draw()");
        return;
    }
    char* text = owner->text;
    TBFont* font = owner->font;
    TBFontTextControl* control = owner->control;
    TBRect r;
    if (text && font && control) {
        control->GetTextRect(text, &r, 1);
        unsigned int old = ((FXBuffer*)g_fxBackBuf)->SetColor(TBMapColor(g_fxBackBuf, 0x1000000));
        control->DrawText(text, r.x + 1, r.y + 1, -1);    // black shadow, 1 px down-right
        ((FXBuffer*)g_fxBackBuf)->SetColor(FXRGB16(cur[0], cur[1], cur[2]));
        control->Paint();
        ((FXBuffer*)g_fxBackBuf)->SetColor(old);
    }
}

// Set channel i (0 r, 1 g, 2 b) to fade between a and b (0-255).
// Note: b's clamp tests lo rather than b, so b is effectively unclamped (as in the original).
// FUNCTION: PINBALL 0x00422d40
void GlowEffect::SetColorRange(int i, int a, int b)
{
    int lo = a < 0 ? 0 : a;
    if (lo > 255)
        lo = 255;
    int hi = lo < 0 ? 0 : b;
    if (lo > 255)
        hi = 255;
    if (i >= 0 && i <= 2) {
        to[i] = hi;
        from[i] = lo;
        range[i] = to[i] - lo < 0 ? lo - to[i] : to[i] - lo;
        cur[i] = hi;
        return;
    }
    PBDebugf("Invalide color in GlowEffect::SetColorRange");
}

// c1/c2: 5:5:5 colours (high bits ignored); fades from c1 to c2.
// FUNCTION: PINBALL 0x00422dd0
void GlowEffect::SetColors(int c1, int c2)
{
    int a[3];
    int b[3];
    unsigned short x = (unsigned short)c1;
    a[0] = x >> 10 << 3;
    a[1] = (x >> 5 & 0x1f) << 3;
    a[2] = (x & 0x1f) << 3;
    unsigned short y = (unsigned short)c2;
    b[0] = y >> 10 << 3;
    b[1] = (y >> 5 & 0x1f) << 3;
    b[2] = (y & 0x1f) << 3;
    SetColorRange(0, a[0], b[0]);
    SetColorRange(1, a[1], b[1]);
    SetColorRange(2, a[2], b[2]);
}

// FUNCTION: PINBALL 0x00422e60
void GlowEffect::SetPeriod(int p)
{
    if (p <= 1)
        p = 1;
    period = p;
}

// Hold times (ms) at the 'on' and 'off' ends of the fade.
// FUNCTION: PINBALL 0x00422e80
void GlowEffect::SetTimes(int a, int b)
{
    onTime = a < 0 ? 0 : a;
    offTime = b < 0 ? 0 : b;
}

// Black shadow offset 1 px right and down.
// FUNCTION: PINBALL 0x00422eb0
ShadowEffect::ShadowEffect(TextBoard* b) : TextEffect(0)
{
    owner = b;
    color = g_fxBackBuf ? TBMapColor(g_fxBackBuf, 0x1000000) : 0x10000;
    f14 = 4;
    dy = 1;
    dx = 1;
}

// FUNCTION: PINBALL 0x00422f30
// SYMBOL: ??_GShadowEffect@@UAEPAXI@Z

// Out-of-line copy of the inline TBRect() constructor, emitted for the `new TBRect[n]` arrays
// (passed to the vector constructor iterator).
// FUNCTION: PINBALL 0x00422f50
// SYMBOL: ??0TBRect@@QAE@XZ

// FUNCTION: PINBALL 0x00422f60
void ShadowEffect::Update()
{
    if (state == 1) {
        if (duration > -1)
            endTime = timeGetTime() + duration;
        state = 2;
    }
    if (endTime > -1 && state != 4 && endTime < timeGetTime())
        state = 4;
}

// FUNCTION: PINBALL 0x00422fb0
void ShadowEffect::Draw(int a)
{
    TBRect r;
    char* text = owner->text;
    TBFontTextControl* control = owner->control;
    int col = owner->color;
    if (text && owner->font && control) {
        control->GetTextRect(text, &r, 1);
        unsigned int old = ((FXBuffer*)g_fxBackBuf)->SetColor(color);
        control->DrawText(text, dx + r.x, dy + r.y, -1);
        if (col > -1) {
            ((FXBuffer*)g_fxBackBuf)->SetColor(col);
            control->Paint();
            ((FXBuffer*)g_fxBackBuf)->SetColor(old);
        } else {
            ((FXBuffer*)g_fxBackBuf)->SetColor(old);
            control->Paint();
        }
    }
}

// FUNCTION: PINBALL 0x004230a0
unsigned int ShadowEffect::SetColor(unsigned int c)
{
    unsigned int old = color;
    color = c;
    return old;
}

// Defaults: red highlight, 75 ms per letter, flags 0x1c (bounce + draw lit + draw unlit).
// FUNCTION: PINBALL 0x004230b0
SweepEffect::SweepEffect(TextBoard* b) : TextEffect(0)
{
    owner = b;
    rects = 0;
    index = 0;
    hiColor = g_fxBackBuf ? TBMapColor(g_fxBackBuf, 0x17c0084) : 0x17c00;
    delay = 75;
    nextTime = timeGetTime();
    dir = 1;
    flags = 0x1c;
    f14 = 5;
    Start();
}

// FUNCTION: PINBALL 0x00423160
// SYMBOL: ??_GSweepEffect@@UAEPAXI@Z

// FUNCTION: PINBALL 0x00423180
SweepEffect::~SweepEffect()
{
    if (rects)
        delete[] rects;
}

// Advance the lit letter every 'delay' ms. flags 4: bounce back and forth instead of wrapping.
// FUNCTION: PINBALL 0x00423200
void SweepEffect::Update()
{
    if (state == 1) {
        if (duration > -1)
            endTime = timeGetTime() + duration;
        state = 2;
    }
    if (endTime > -1 && state != 4 && endTime < timeGetTime())
        state = 4;
    if (timeGetTime() >= nextTime) {
        if (index < 0) {
            if (flags & 4) {
                index = 0;
                dir = 2;
            } else {
                index = count - 1;
            }
        } else if (index >= count) {
            if (flags & 4) {
                dir = 1;
                index = count - 1;
            } else {
                index = 0;
            }
        } else {
            index += (dir & 2) ? 1 : -1;
        }
        nextTime = timeGetTime() + delay;
    }
}

// Draw letter by letter: flags 8 draws the lit letter in hiColor, flags 0x10 draws the
// others in the board colour; each with a black shadow.
// FUNCTION: PINBALL 0x004232e0
void SweepEffect::Draw(int a)
{
    char* text = owner->text;
    unsigned int col = owner->color;
    TBFontTextControl* control = owner->control;
    if (text && owner->font && control) {
        unsigned int old = ((FXBuffer*)g_fxBackBuf)->SetColor(-1);
        for (int i = 0; i < count; i++) {
            if ((i == index && (flags & 8)) || (i != index && (flags & 0x10))) {
                ((FXBuffer*)g_fxBackBuf)->SetColor(TBMapColor(g_fxBackBuf, 0x1000000));
                control->DrawText(text + i, rects[i].x + 1, rects[i].y + 1, 1);
            }
            if (i == index && (flags & 8)) {
                ((FXBuffer*)g_fxBackBuf)->SetColor(hiColor);
                control->DrawText(text + i, rects[i].x, rects[i].y, 1);
            } else if (i != index && (flags & 0x10)) {
                ((FXBuffer*)g_fxBackBuf)->SetColor(col);
                control->DrawText(text + i, rects[i].x, rects[i].y, 1);
            }
        }
        ((FXBuffer*)g_fxBackBuf)->SetColor(old);
    }
}

// Rebuild the per-letter rects from the current text.
// FUNCTION: PINBALL 0x00423400
void SweepEffect::Start()
{
    if (owner) {
        TBFontTextControl* control = owner->control;
        char* text = owner->text;
        if (control && text) {
            count = TBStrLen(text);
            if (rects)
                delete[] rects;
            rects = 0;
            rects = new TBRect[count];
            for (int i = 0; i < count; i++)
                control->GetTextRect(text + i, &rects[i], 0);
            nextTime = timeGetTime() + delay;
            Update();
        }
    }
}

// FUNCTION: PINBALL 0x00423510
unsigned int SweepEffect::SetColor(unsigned int c)
{
    unsigned int old = hiColor;
    hiColor = c;
    return old;
}

// FUNCTION: PINBALL 0x00423520
void SweepEffect::SetDelay(int d)
{
    if (d < 0)
        d = -d;
    delay = d;
}

// Letters start at 'from', fly to 'to' (both relative to the board rect if 'relative'),
// clipped to the union of the two rects. Max 64 letters (one bit each in movX/movY).
// FUNCTION: PINBALL 0x00423530
SlideEffect::SlideEffect(TextBoard* b) : TextEffect(0)
{
    owner = b;
    f14 = 6;
    cur = new TBRect[64];
    dest = new TBRect[64];
    speed = new FXPoint[64];
    count = 64;
    next = 0;
    movX = 0;
    movY = 0;
    nextTime = timeGetTime();
    delay = 0;
    fromX = 0;
    fromY = 0;
    toY = 0;
    toX = 0;
    mode = 1;
    saved = false;
    if (owner)
        owner->GetRect(&savedRect);
    SetSpeed(1, -1, -1);
    Start();
}

// FUNCTION: PINBALL 0x004236a0
// SYMBOL: ??_GSlideEffect@@UAEPAXI@Z

// Restore the board's original rect if the slide was interrupted.
// FUNCTION: PINBALL 0x004236c0
SlideEffect::~SlideEffect()
{
    if (saved)
        SetBoardRect(owner, &savedRect);
    saved = false;
    if (cur)
        delete[] cur;
    cur = 0;
    if (dest)
        delete[] dest;
    dest = 0;
    if (speed)
        delete speed;
    speed = 0;
}

// Release the next letter, move every moving letter, finish when none are left moving.
// FUNCTION: PINBALL 0x00423790
void SlideEffect::Update()
{
    Step();
    for (int i = 0; i < count; i++) {
        if ((char)IsMoving(i)) {
            FXPoint d;
            GetDelta(i, &d);
            cur[i].x += d.x;
            cur[i].y += d.y;
        }
    }
    if (state == 2 && movX == 0 && movY == 0) {
        state = 4;
        if (saved) {
            SetBoardRect(owner, &savedRect);
            saved = false;
        }
    }
}

// FUNCTION: PINBALL 0x00423840
void SlideEffect::Draw(int a)
{
    TBRect oldClip;
    char* text = owner->text;
    unsigned int col = owner->color;
    TBFontTextControl* control = owner->control;
    if (text && owner->font && control) {
        unsigned int old = ((FXBuffer*)g_fxBackBuf)->SetColor(-1);
        ((FXBuffer*)g_fxBackBuf)->GetClipRect(&oldClip);
        ((FXBuffer*)g_fxBackBuf)->SetClipRect(&clip);
        for (int i = 0; i < count; i++) {
            ((FXBuffer*)g_fxBackBuf)->SetColor(TBMapColor(g_fxBackBuf, 0x1000000));
            control->DrawText(text + i, cur[i].x + 1, cur[i].y + 1, 1);
            ((FXBuffer*)g_fxBackBuf)->SetColor(col);
            control->DrawText(text + i, cur[i].x, cur[i].y, 1);
        }
        ((FXBuffer*)g_fxBackBuf)->SetColor(old);
        ((FXBuffer*)g_fxBackBuf)->SetClipRect(&oldClip);
    }
}

// Compute each letter's start and end rect. mode = release order: 1 left to right,
// 2 right to left, 4 middle outwards.
// mode flag 8: letters start one text-width/height back along the path; 0x10: end one beyond it.
// DECOMP: matched with `+= c ? -w : w` deltas, h/w zeroed before the GetWidth call, sw/sh locals
// for the rect ctors and the rects at function scope (no EH state store after them).
// FUNCTION: PINBALL 0x00423980
void SlideEffect::Start()
{
    if (!owner)
        return;
    TBFontTextControl* control = owner->control;
    char* text = owner->text;
    if (!control || !text)
        return;
    count = TBStrLen(text);
    if (count > 64) {
        char buf[1024];
        sprintf(buf, "Slide effect can only handle %d letters \n (%s)", 64, text);
        PBDebugf(buf);
        return;
    }
    int bx = savedRect.x;
    int by = savedRect.y;
    int x0 = relative ? fromX + bx : fromX;
    int y0 = relative ? fromY + by : fromY;
    int x1 = relative ? toX + bx : toX;
    int y1 = relative ? toY + by : toY;
    int i;
    control->rect.y = y0;
    control->rect.x = x0;
    for (i = 0; i < count; i++)
        control->GetTextRect(text + i, &cur[i], 0);
    control->rect.x = x1;
    control->rect.y = y1;
    for (i = 0; i < count; i++)
        control->GetTextRect(text + i, &dest[i], 0);
    control->rect.x = bx;
    control->rect.y = by;
    int sw = savedRect.w;
    int sh = savedRect.h;
    FXRect r(x0, y0, sw, sh);
    FXRect r2(x1, y1, sw, sh);
    r.Union(r2);
    r.ClipToScreen();
    SetBoardRect(owner, &r);
    clip.x = r.x;
    clip.y = r.y;
    clip.w = r.w;
    clip.h = r.h;
    saved = true;
    nextTime = timeGetTime() + delay;
    if (mode & 4)
        next = count / 2;
    else if ((mode & 1) && x0 >= x1)
        next = 0;
    else
        next = count - 1;
    if (mode & 0x18) {
        int h = 0;
        int w = 0;
        if (x0 != x1)
            w = control->GetWidth(text, -1, 1);
        if (y0 != y1)
            h = control->GetHeight(text, -1);
        for (i = 0; i < count; i++) {
            if (mode & 8) {
                cur[i].x += x0 < x1 ? -w : w;
                cur[i].y += y0 < y1 ? -h : h;
            }
            if (mode & 0x10) {
                dest[i].x += x0 >= x1 ? -w : w;
                dest[i].y += y0 >= y1 ? -h : h;
            }
        }
    }
    movX = 0;
    movY = 0;
    state = 1;
}

// FUNCTION: PINBALL 0x00423d10
void SlideEffect::SetPath(int x0, int y0, int x1, int y1, bool rel)
{
    fromX = x0;
    fromY = y0;
    toY = y1;
    toX = x1;
    relative = rel;
    Start();
}

// Every 'delay' ms set the moving bit for the next letter (or pair, in mode 4).
// FUNCTION: PINBALL 0x00423d40
void SlideEffect::Step()
{
    if (next >= count || next < 0)
        return;
    if (nextTime > timeGetTime())
        return;
    if (state == 4)
        return;
    state = 2;
    nextTime = timeGetTime() + delay;
    if (mode & 4) {
        int mid = count / 2;
        bool even = count % 2 == 0;
        if (next == mid) {
            movY |= 1 << mid;
            movX |= 1 << mid;
            if (!even)
                goto inc;
            int j = mid - 1;
            movY |= 1 << j;
            movX |= 1 << j;
        } else {
            int d = next - mid;
            movY |= 1 << (mid + d);
            movX |= 1 << (mid + d);
            // Mirror letter: the shift written in both arms (cross-jumped back into one tail);
            // a shared `j` (ternary, if/else or per-arm local) is coalesced with mid's register.
            if (even) {
                movY |= 1 << (mid - d - 1);
                movX |= 1 << (mid - d - 1);
            } else {
                movY |= 1 << (mid - d);
                movX |= 1 << (mid - d);
            }
        }
    inc:
        next++;
    } else if (mode & 2) {
        movY |= 1 << next;
        movX |= 1 << next;
        next--;
    } else {
        movY |= 1 << next;
        movX |= 1 << next;
        next++;
    }
}

// Per-step move for letter i, snapping to dest and clearing its moving bit when it arrives.
// FUNCTION: PINBALL 0x00423ec0
void SlideEffect::GetDelta(int i, FXPoint* d)
{
    if (i < 0 || i >= count || !cur || !dest)
        return;
    bool negX = fromX > toX;
    bool negY = fromY > toY;
    d->x = negX ? -speed[i].x : speed[i].x;
    d->y = negY ? -speed[i].y : speed[i].x;  // .x, not .y: the original does this too
    if (fromX == toX)
        d->x = 0;
    if (fromY == toY)
        d->y = 0;
    int nx = cur[i].x + d->x;
    int ny = cur[i].y + d->y;
    int dx = dest[i].x;
    if (nx <= dx && negX) {
        d->x = 0;
        cur[i].x = dest[i].x;
        movX &= ~(1 << i);
    } else if (nx >= dx && !negX) {
        d->x = 0;
        cur[i].x = dest[i].x;
        movX &= ~(1 << i);
    }
    int dy = dest[i].y;
    if (ny <= dy && negY) {
        d->y = 0;
        cur[i].y = dest[i].y;
        movY &= ~(1 << i);
    } else if (ny >= dy && !negY) {
        d->y = 0;
        cur[i].y = dest[i].y;
        movY &= ~(1 << i);
    }
}

// FUNCTION: PINBALL 0x00424050
int SlideEffect::IsMoving(int i)
{
    __int64 bit = 1 << i;
    if ((movX & bit) == 0 && (movY & bit) == 0)
        return 0;
    return 1;
}

// Speed in pixels per Update; sy < 0 means same as sx; i = -1 sets every letter.
// FUNCTION: PINBALL 0x00424090
void SlideEffect::SetSpeed(int sx, int sy, int i)
{
    if (speed) {
        if (sx < 0)
            sx = -sx;
        if (sy < 0)
            sy = sx;
        if (i < count) {
            if (i > -1) {
                speed[i].x = sx;
                speed[i].y = sy;
                return;
            }
            for (int j = 0; j < count; j++) {
                speed[j].x = sx;
                speed[j].y = sy;
            }
        }
    }
}

// FUNCTION: PINBALL 0x004240f0
void SlideEffect::SetDelay(int d)
{
    if (d < 0)
        d = -d;
    delay = d;
}

// m: release order 1, 2 or 4 (other values keep the current one); f: 8/0x10 overshoot flags,
// 0 clears them. Restarts the slide on any change.
// FUNCTION: PINBALL 0x00424100
void SlideEffect::SetMode(int m, unsigned int f)
{
    int changed = 0;
    if (m > 0 && (m <= 2 || m == 4)) {
        mode = m;
        changed = 1;
    }
    if (f & 0x18 || !f) {
        mode = mode & ~0x18 | f;
        changed = 1;
    }
    if (changed)
        Start();
}

// FUNCTION: PINBALL 0x00424150
bool SlideEffect::Attach(TextBoard* b)
{
    if (!b)
        return false;
    if (owner && owner != b) {
        PBDebugf("Slide effect can't be associated with multiple text boards");
        return false;
    }
    owner = b;
    b->GetRect(&savedRect);
    return true;
}

// FUNCTION: PINBALL 0x00424190
bool TextEffect::IsActive()
{
    return state != 4;
}

// Runs a list of effects one after another on the same board; each one's duration is
// set by Add(e, ms).
// FUNCTION: PINBALL 0x004241a0
EffectSequence::EffectSequence(TextBoard* b) : TextEffect(0)
{
    owner = b;
    cur = 0;
    f14 = 7;
}

// FUNCTION: PINBALL 0x00424240
// SYMBOL: ??_GEffectSequence@@UAEPAXI@Z

// FUNCTION: PINBALL 0x00424260
EffectSequence::~EffectSequence()
{
    ListIter<TextEffect*>* it = new ListIter<TextEffect*>(&list);
    while (it->HasNext()) {
        it->Next();
        TextEffect* e = it->Remove();
        if (e)
            delete e;
    }
    if (it)
        delete it;
}

// FUNCTION: PINBALL 0x00424340
void EffectSequence::Update()
{
    if (cur) {
        cur->Update();
        if (!cur->IsActive()) {
            cur = 0;
            index++;
            if (!list.IsEmpty()) {
                int i = index;
                if (i < list.Count()) {
                    cur = list.Get(i);
                    cur->Attach(owner);
                    cur->Start();
                }
            }
        }
    }
}

// FUNCTION: PINBALL 0x004243b0
void EffectSequence::Draw(int a)
{
    if (cur)
        cur->Draw(0);
}

// FUNCTION: PINBALL 0x004243d0
void EffectSequence::Start()
{
    if (owner && owner->control && owner->text) {
        cur = 0;
        index = 0;
        if (!list.IsEmpty()) {
            cur = list.Get(index);
            cur->Attach(owner);
            cur->Start();
        }
    }
}

// next: duration in ms for e (0 = leave as is, i.e. forever -- use that for the last one).
// FUNCTION: PINBALL 0x00424420
void EffectSequence::Add(TextEffect* e, int next)
{
    if (e) {
        if (next)
            e->SetNext(next);
        list.Append(e);
    }
}

// Canned sequences for scoreboard text:
//   0x1000 letters slide up into place from below, middle outwards, 100 ms apart;
//          then glow 1.5 s, then shadow
//   0x2000 same with no delay between letters
//   0x4000 glow 2 s, then shadow
//   0x8000 white sweep 2 s, then shadow
// FUNCTION: PINBALL 0x00424450
EffectSequence* __fastcall EffectSequence::Factory(int type)
{
    EffectSequence* seq = new EffectSequence(0);
    if (type == 0x1000) {
        SlideEffect* slide = new SlideEffect(0);
        slide->SetPath(0, 30, 0, 0, true);
        slide->SetSpeed(0, 1, -1);
        slide->SetDelay(100);
        slide->SetMode(4, 8);
        GlowEffect* glow = new GlowEffect(0);
        glow->SetColors(0x17fe8, 0x17ea8);
        glow->SetPeriod(0);
        glow->SetTimes(200, 200);
        ShadowEffect* shadow = new ShadowEffect(0);
        seq->Add(slide, 0);
        seq->Add(glow, 1500);
        seq->Add(shadow, 0);
    } else if (type == 0x2000) {
        SlideEffect* slide = new SlideEffect(0);
        slide->SetPath(0, 30, 0, 0, true);
        slide->SetSpeed(0, 1, -1);
        slide->SetDelay(0);
        slide->SetMode(4, 8);
        GlowEffect* glow = new GlowEffect(0);
        glow->SetColors(0x17fe8, 0x17ea8);
        glow->SetPeriod(0);
        glow->SetTimes(200, 200);
        ShadowEffect* shadow = new ShadowEffect(0);
        seq->Add(slide, 0);
        seq->Add(glow, 1500);
        seq->Add(shadow, 0);
    } else if (type == 0x4000) {
        GlowEffect* glow = new GlowEffect(0);
        glow->SetColors(0x17fe8, 0x17ea8);
        glow->SetPeriod(0);
        glow->SetTimes(200, 200);
        ShadowEffect* shadow = new ShadowEffect(0);
        seq->Add(glow, 2000);
        seq->Add(shadow, 0);
    } else if (type == 0x8000) {
        SweepEffect* sweep = new SweepEffect(0);
        sweep->SetColor(TBMapColor(g_fxBackBuf, 0x17fffff));
        sweep->SetDelay(100);
        ShadowEffect* shadow = new ShadowEffect(0);
        seq->Add(sweep, 2000);
        seq->Add(shadow, 0);
    } else {
        PBDebugf("Invalide Sequence Type passed into EffectSequence::Factory()");
    }
    return seq;
}

// Clip to the back buffer's clip rect.
// FUNCTION: PINBALL 0x00424800
void FXRect::ClipToScreen()
{
    TBRect c;
    ((FXBuffer*)g_fxBackBuf)->GetClipRect(&c);
    int t = x;
    if (t < c.x) {
        x = c.x;
        w += t - c.x;
    }
    if (x > c.w + c.x) {
        x = c.w + c.x;
        w = 0;
    }
    t = y;
    if (t < c.y) {
        y = c.y;
        h += t - c.y;
    }
    int b = c.h + c.y;
    if (y > b) {
        y = b;
        h = 0;
    }
    if (w + x > c.x + c.w)
        w = c.w - x + c.x;
    if (h + y > b)
        h = c.h - y + c.y;
}

// FUNCTION: PINBALL 0x004248e0
// SYMBOL: ??1?$List@PAVTextEffect@@@@UAE@XZ

// FUNCTION: PINBALL 0x004248f0
// SYMBOL: ??_G?$List@PAVTextEffect@@@@UAEPAXI@Z

// FUNCTION: PINBALL 0x00424910
// SYMBOL: ?Get@?$LinkedList@PAVTextEffect@@@@UAEPAVTextEffect@@H@Z

// FUNCTION: PINBALL 0x00424940
// SYMBOL: ?IndexOf@?$LinkedList@PAVTextEffect@@@@UAEHPAVTextEffect@@@Z

// FUNCTION: PINBALL 0x00424970
// SYMBOL: ?IsEmpty@?$LinkedList@PAVTextEffect@@@@UAE_NXZ

// FUNCTION: PINBALL 0x00424980
// SYMBOL: ?Remove@?$LinkedList@PAVTextEffect@@@@UAEPAVTextEffect@@PAV2@@Z

// FUNCTION: PINBALL 0x004249b0
// SYMBOL: ?RemoveAt@?$LinkedList@PAVTextEffect@@@@UAEPAVTextEffect@@H@Z

// FUNCTION: PINBALL 0x00424a10
// SYMBOL: ?Count@?$LinkedList@PAVTextEffect@@@@UAEHXZ

// FUNCTION: PINBALL 0x00424a20
// SYMBOL: ??1?$LinkedList@PAVTextEffect@@@@UAE@XZ

// FUNCTION: PINBALL 0x00424a80
// SYMBOL: ??_G?$LinkedList@PAVTextEffect@@@@UAEPAXI@Z

// FUNCTION: PINBALL 0x00424aa0
// SYMBOL: ?HasPrev@?$ListIter@PAVTextEffect@@@@UAE_NXZ

// FUNCTION: PINBALL 0x00424ab0
// SYMBOL: ??_G?$ListIter@PAVTextEffect@@@@UAEPAXI@Z

// FUNCTION: PINBALL 0x00424ad0
// SYMBOL: ??1?$ListIter@PAVTextEffect@@@@UAE@XZ

// FUNCTION: PINBALL 0x00424ae0
// SYMBOL: ??_G?$ListIterator@PAVTextEffect@@@@UAEPAXI@Z

// ScoreTime.tba frames: 0-19 digits (digit*2, +1 = blink variant), 20-22 backgrounds.
// Shows either a fixed value or the time left on a PBTimer.
// FUNCTION: PINBALL 0x00424b00
TimerBoard::TimerBoard()
{
    value = -1;
    anim = TBLoadAnim("ScoreTime.tba", 0);
    visible = true;
    timer = -1;
    f2c = false;
    frame = 0;
    showZero = true;
    f18 = 8;
    tensBlink = 0;
    onesBlink = 0;
    ScoreBoard::SetRect(&g_sbTimerRect);
}

// FUNCTION: PINBALL 0x00424b90
// SYMBOL: ??_GTimerBoard@@UAEPAXI@Z

// FUNCTION: PINBALL 0x00424bb0
TimerBoard::~TimerBoard()
{
    if (anim)
        FXAnim_Release(anim, 2);
    anim = 0;
}

// When a digit changes, show its blink frame for the next 10 draws.
// FUNCTION: PINBALL 0x00424c20
void TimerBoard::Update()
{
    if (mode == 1)
        SetMode(2);
    if (value > -1) {
        shown = value;
        return;
    }
    if (timer > -1) {
        int r = PBTimer_Remaining(timer);
        int l = last;
        shown = r;
        if (r != l) {
            last = r;
            onesBlink = (r % 10 != l % 10) * 10;
            tensBlink = (r / 10 % 10 != l / 10 % 10) * 10;
            last = r;
        }
        return;
    }
    shown = -1;
}

// Background frame 20+frame, then the digits centred in it; a leading 0 is dropped
// unless showZero.
// FUNCTION: PINBALL 0x00424ce0
void TimerBoard::Draw()
{
    if (IsVisible() && anim) {
        TBRect fr;
        TBRect* r = GetRect();
        anim->GetFrameRect(20, &fr);
        int y = r->y;
        int x = r->x;
        TBRect box(x, y, fr.w, fr.h);
        if (frame > -1 && frame < 3) {
            anim->DrawFrame(frame + 20, x, y, 0);
            TBRect fr2;
            anim->GetFrameRect(frame + 20, &fr2);
            fr2.x = x;
            fr2.y = y;
            g_scoreBoard->AddDirty(&fr2);
        }
        int v = shown;
        if (v < 0)
            return;
        int ones = v % 10;
        int tens = v / 10 % 10;
        TBRect dr;
        anim->GetFrameRect(0, &dr);
        int w = (tens != 0 || showZero) ? dr.w * 2 : dr.w;
        int dx = (box.w - w) / 2 + x;
        int dy = (box.h - dr.h) / 2 + y;
        if (tens != 0 || showZero) {
            anim->DrawFrame((bool)(tensBlink != 0) + tens * 2, dx, dy, 0);
            anim->DrawFrame((bool)(onesBlink != 0) + ones * 2, dx + dr.w, dy, 0);
        } else {
            anim->DrawFrame((bool)(onesBlink != 0) + ones * 2, dx, dy, 0);
        }
        onesBlink = onesBlink > 0 ? --onesBlink : onesBlink;
        tensBlink = tensBlink > 0 ? --tensBlink : tensBlink;
    }
}

// FUNCTION: PINBALL 0x00424ef0
void TimerBoard::Layout()
{
}

// FUNCTION: PINBALL 0x00424f00
void TimerBoard::SetFrame(int f)
{
    frame = f;
}

// FUNCTION: PINBALL 0x00424f10
void TimerBoard::SetVisible(bool v)
{
    visible = v;
}

// FUNCTION: PINBALL 0x00424f20
bool TimerBoard::IsVisible()
{
    return visible;
}

// FUNCTION: PINBALL 0x00424f30
void TimerBoard::SetTimer(int id)
{
    value = -1;
    timer = id;
}

// FUNCTION: PINBALL 0x00424f50
void TimerBoard::SetValue(int v)
{
    timer = -1;
    value = v;
}

// FUNCTION: PINBALL 0x00424f70
int TimerBoard::GetTimer()
{
    return timer;
}

// Time left on the timer, or the fixed value (0 if none).
// FUNCTION: PINBALL 0x00424f80
int TimerBoard::GetValue()
{
    if (timer > -1)
        return PBTimer_Remaining(timer);
    return value > -1 ? value : 0;
}
