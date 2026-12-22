// pbmessage.cpp (name unknown): scoreboard message classes, 0x0041f000-0x00422440.
// ScoreBoardMessage, NormalMessage, BigMessage, DefaultMessage, SnackMessage, ModeMessage,
// BumpModeMessage, PinWheelMessage (names from RTTI).
// BumpModeMessage, PinWheelMessage (names from RTTI).
//
// Each message is one screenful of the scoreboard, built from TextBoards (pbfx.cpp),
// an optional AnimationBoard and a TimerBoard; ScoreBoardContainer (pbscoreb.cpp) owns them
// and shows one at a time. f18 is the message type id the container looks them up by:
// 1 default (player scores), 2 mode, 3 bump mode, 4 normal (two lines), 5 big (one line),
// 6 pinwheel, 7 snack. Fonts are VerdanaB18/20/24.tbf. Colours used throughout:
// 0x17fc8d8 yellow (titles / names), 0x17fffff white (scores), 0x1000000 black (shadows).
//
// v30(rects, n) is the dirty-rect query: with rects == 0 it returns how many rects the
// message covers, otherwise it fills rects[0..n-1] (n must equal that count) and returns n.
#include "pinball/pbdrawB.h"
#include "pinball/pbdraw.h"

// TBAnim with the frame count visible (Toolbox TBAnim +0x28).
class TBAnimN : public TBAnim
{
public:
    char pad04[0x28 - 0x04];
    unsigned int numFrames;     // +0x28
};

extern TBRect g_47b180;                  // 0x0047b180  third-line / extra text rect

// Base version: this message has no first line, so just throw e away.
// FUNCTION: PINBALL 0x0041f000
void ScoreBoardMessage::SetString1Effect(TextEffect* e)
{
    if (e)
        delete e;
    PBDebugf("SetString1Effect not implemented by this Message");
}

// Two lines in the middle third of the board: yellow over white.
// FUNCTION: PINBALL 0x0041f020
NormalMessage::NormalMessage()
{
    f18 = 4;
    m_line1 = 0;
    m_line2 = 0;
    m_anim = 0;
    m_line3 = 0;
    m_timer = 0;
    m_30 = false;
    TBRect r;
    ((ScoreBoard*)g_scoreBoard)->GetRect(&r);
    SetRect(r.w / 3, r.y, r.w / 3, r.h);

    m_line1 = new TextBoard(0, 0, 0);
    m_line1->SetFont("VerdanaB20.tbf");
    m_line1->color = TBMapColor(g_backBuf, 0x17fc8d8);
    m_line1->SetRect(rect.x, rect.y, rect.w, rect.h / 2);
    m_line1->SetEffect(new ShadowEffect(0));

    m_line2 = new TextBoard(0, 0, 0);
    m_line2->SetFont("VerdanaB20.tbf");
    m_line2->color = TBMapColor(g_backBuf, 0x17fffff);
    int half = rect.h / 2;
    m_line2->SetRect(rect.x, rect.y + half, rect.w, half);
    m_line2->SetEffect(new ShadowEffect(0));
}

// FUNCTION: PINBALL 0x0041f210
// SYMBOL: ??1ScoreBoardMessage@@UAE@XZ

// FUNCTION: PINBALL 0x0041f220
// SYMBOL: ?Start@ScoreBoardMessage@@UAEXPBD0H@Z

// FUNCTION: PINBALL 0x0041f230
// SYMBOL: ?GetTimer@ScoreBoardMessage@@UAEHXZ

// FUNCTION: PINBALL 0x0041f240
// SYMBOL: ??_GScoreBoardMessage@@UAEPAXI@Z

// FUNCTION: PINBALL 0x0041f260
// SYMBOL: ??_GNormalMessage@@UAEPAXI@Z

// FUNCTION: PINBALL 0x0041f280
NormalMessage::~NormalMessage()
{
    if (m_line1)
        delete m_line1;
    if (m_line2)
        delete m_line2;
    if (m_anim)
        delete m_anim;
    if (m_line3)
        delete m_line3;
    if (m_timer)
        delete m_timer;
    m_line1 = 0;
    m_anim = 0;
    m_line3 = 0;
    m_timer = 0;
}

// FUNCTION: PINBALL 0x0041f320
void NormalMessage::Update()
{
    if (m_line1)
        m_line1->Update();
    if (m_line2)
        m_line2->Update();
    if (m_anim)
        m_anim->Update();
    if (m_line3)
        m_line3->Update();
    if (m_timer)
        m_timer->Update();
}

// FUNCTION: PINBALL 0x0041f370
void NormalMessage::Draw()
{
    if (m_line1)
        m_line1->Draw();
    if (m_line2)
        m_line2->Draw();
    if (m_anim)
        m_anim->Draw();
    if (m_line3)
        m_line3->Draw();
    if (m_timer)
        m_timer->Draw();
}

// Called when the message is (re)shown: back to mode 1 with the timer hidden.
// FUNCTION: PINBALL 0x0041f3c0
void NormalMessage::Layout()
{
    SetMode(1);
    m_30 = false;
    if (m_timer)
        m_timer->SetVisible(false);
}

// FUNCTION: PINBALL 0x0041f3e0
void NormalMessage::Start(const char* a, const char* b, int c)
{
    if (a)
        m_line1->SetText(a);
    if (b)
        m_line2->SetText(b);
}

// id: string id of the .tba name (-1 = none); flags: AnimationBoard flags.
// FUNCTION: PINBALL 0x0041f410
void NormalMessage::SetAnim(int id, unsigned int flags)
{
    if (m_anim)
        delete m_anim;
    m_anim = 0;
    if (id != -1) {
        m_anim = new AnimationBoard;
        m_anim->Load(PBGetString(id), true);
        m_anim->SetFlags(flags, true);
        m_anim->Layout();
    }
}

// Optional third text line; e defaults to a drop shadow. Takes ownership of e.
// FUNCTION: PINBALL 0x0041f4b0
void NormalMessage::SetText(const char* s, TextEffect* e)
{
    if (m_line3)
        delete m_line3;
    m_line3 = 0;
    if (s) {
        m_line3 = new TextBoard(0, 0, 0);
        m_line3->SetText(s);
        m_line3->SetFont("VerdanaB20.tbf");
        m_line3->SetRect(&g_47b180);
        m_line3->color = TBMapColor(g_backBuf, 0x17fc8d8);
        if (!e)
            e = new ShadowEffect(0);
        m_line3->SetEffect(e);
    }
}

// FUNCTION: PINBALL 0x0041f5b0
int NormalMessage::v30(int a, int b)
{
    int n = (m_line2 != 0) + (m_line1 != 0) + (m_line3 != 0) + (m_anim != 0);
    if (!a)
        return n;
    if (b != n || n == 0)
        return 0;
    int i = 0;
    if (m_line1) {
        i = 1;
        m_line1->GetRect((TBRect*)a);
    }
    if (m_line2)
        m_line2->GetRect((TBRect*)(a + i++ * 16));
    if (m_anim)
        m_anim->GetRect((TBRect*)(a + i++ * 16));
    if (m_line3)
        m_line3->GetRect((TBRect*)(a + i++ * 16));
    return i;
}

// FUNCTION: PINBALL 0x0041f660
void NormalMessage::SetString1Effect(TextEffect* e)
{
    if (m_line1) {
        m_line1->SetEffect(e);
        return;
    }
    PBDebugf("Message has no string to add an effect to. NormalMessage::SetString1Effect");
    if (e)
        delete e;
}

// FUNCTION: PINBALL 0x0041f6a0
void NormalMessage::SetTimer(int id)
{
    if (m_timer)
        m_timer->SetTimer(id);
}

// FUNCTION: PINBALL 0x0041f6c0
void NormalMessage::SetValue(int v)
{
    if (m_timer)
        m_timer->SetValue(v);
}

// FUNCTION: PINBALL 0x0041f6e0
void NormalMessage::SetTimerVisible(bool v)
{
    if (m_timer)
        m_timer->SetVisible(v);
}

// One yellow line across the whole board, 24 pt.
// FUNCTION: PINBALL 0x0041f700
BigMessage::BigMessage()
{
    f18 = 5;
    m_line1 = 0;
    m_anim = 0;
    m_line3 = 0;
    m_timer = 0;
    TBRect r;
    ((ScoreBoard*)g_scoreBoard)->GetRect(&r);
    SetRect(r.x, r.y, r.w, r.h);

    m_line1 = new TextBoard(0, 0, 0);
    m_line1->SetFont("VerdanaB24.tbf");
    m_line1->color = TBMapColor(g_backBuf, 0x17fc8d8);
    m_line1->SetRect(rect.x, rect.y, rect.w, rect.h);
    ShadowEffect* e = 0;
    e = new ShadowEffect(m_line1);
    e->SetColor(TBMapColor(g_backBuf, 0x1000000));
    m_line1->SetEffect(e);
}

// FUNCTION: PINBALL 0x0041f850
// SYMBOL: ??_GBigMessage@@UAEPAXI@Z

// FUNCTION: PINBALL 0x0041f870
BigMessage::~BigMessage()
{
    if (m_line1)
        delete m_line1;
    if (m_anim)
        delete m_anim;
    if (m_line3)
        delete m_line3;
    if (m_timer)
        delete m_timer;
    m_line1 = 0;
    m_anim = 0;
    m_line3 = 0;
    m_timer = 0;
}

// FUNCTION: PINBALL 0x0041f900
void BigMessage::Update()
{
    if (m_line1)
        m_line1->Update();
    if (m_anim)
        m_anim->Update();
    if (m_line3)
        m_line3->Update();
    if (m_timer)
        m_timer->Update();
}

// FUNCTION: PINBALL 0x0041f940
void BigMessage::Draw()
{
    if (m_line1)
        m_line1->Draw();
    if (m_anim)
        m_anim->Draw();
    if (m_line3)
        m_line3->Draw();
    if (m_timer)
        m_timer->Draw();
}

// FUNCTION: PINBALL 0x0041f980
void BigMessage::Layout()
{
    SetMode(1);
    if (m_timer)
        m_timer->SetVisible(false);
}

// FUNCTION: PINBALL 0x0041f9a0
void BigMessage::SetAnim(int id, unsigned int flags)
{
    if (m_anim)
        delete m_anim;
    m_anim = 0;
    if (id != -1) {
        m_anim = new AnimationBoard;
        m_anim->Load(PBGetString(id), true);
        m_anim->SetFlags(flags, true);
        m_anim->Layout();
    }
}

// FUNCTION: PINBALL 0x0041fa40
void BigMessage::SetText(const char* s, TextEffect* e)
{
    if (m_line3)
        delete m_line3;
    m_line3 = 0;
    if (s) {
        m_line3 = new TextBoard(0, 0, 0);
        m_line3->SetText(s);
        m_line3->SetFont("VerdanaB20.tbf");
        m_line3->SetRect(&g_47b180);
        m_line3->color = TBMapColor(g_backBuf, 0x17fc8d8);
        if (!e)
            e = new ShadowEffect(0);
        m_line3->SetEffect(e);
    }
}

// FUNCTION: PINBALL 0x0041fb40
int BigMessage::v30(int a, int b)
{
    int n = (m_line1 != 0) + (m_line3 != 0) + (m_anim != 0);
    if (!a)
        return n;
    if (b != n || n == 0)
        return 0;
    int i = 0;
    if (m_line1) {
        i = 1;
        m_line1->GetRect((TBRect*)a);
    }
    if (m_anim)
        m_anim->GetRect((TBRect*)(a + i++ * 16));
    if (m_line3)
        m_line3->GetRect((TBRect*)(a + i++ * 16));
    return i;
}

// FUNCTION: PINBALL 0x0041fbd0
void BigMessage::SetString1Effect(TextEffect* e)
{
    if (m_line1) {
        m_line1->SetEffect(e);
        return;
    }
    PBDebugf("Message has no string to add an effect to. BigMessage::SetString1Effect");
    if (e)
        delete e;
}

// FUNCTION: PINBALL 0x0041fc10
void BigMessage::SetTimer(int id)
{
    if (m_timer)
        m_timer->SetTimer(id);
}

// FUNCTION: PINBALL 0x0041fc30
void BigMessage::SetValue(int v)
{
    if (m_timer)
        m_timer->SetValue(v);
}

// FUNCTION: PINBALL 0x0041fc50
void BigMessage::SetTimerVisible(bool v)
{
    if (m_timer)
        m_timer->SetVisible(v);
}

// FUNCTION: PINBALL 0x0041fc70
bool BigMessage::IsTimerVisible()
{
    if (!m_timer)
        return false;
    return m_timer->IsVisible();
}

// FUNCTION: PINBALL 0x0041fc80
int BigMessage::GetValue()
{
    if (!m_timer)
        return 0;
    return m_timer->GetValue();
}

// FUNCTION: PINBALL 0x0041fc90
int BigMessage::GetTimer()
{
    if (m_timer)
        return m_timer->GetTimer();
    return -1;
}

extern TBRect g_47b190;                  // 0x0047b190  default-message area (names/scores)
extern int g_numPlayers;                 // 0x0047bdc4
extern int g_curPlayer;                  // 0x0047bdc8
extern int g_47c06c;                     // balls per game
extern bool g_47bb93;
struct PBPlayerRecM                      // 0xa0 bytes (pbtblapi.h PBPlayerRec)
{
    int f00[5];
    char table[0x20];                    // +0x14
    char name[0x20];                     // +0x34
    char pad54[0x68 - 0x54];
    int score;                           // +0x68 (low dword)
    char pad6c[0xa0 - 0x6c];
};
extern PBPlayerRecM g_players[4];        // 0x0047bdd0
struct PBGameInfoM { int ballsPlayed; int x04; };
extern PBGameInfoM* g_489434;
void __fastcall PBIntToStr(int n, char* out);                 // 0x0042d310
int __fastcall PBAddCommas(const char* digits, char* out);    // 0x0042e4e0
char* __fastcall TBStrCpy(char* dst, const char* src);        // 0x00433110
int CountBalls();                                             // 0x00402820
extern "C" int __cdecl sprintf(char* buf, const char* fmt, ...); // 0x0045a06e

// FUNCTION: PINBALL 0x0041fca0
DefaultMessage::DefaultMessage()
{
    m_names = 0;
    m_scores = 0;
    m_status = 0;
    f18 = 1;
    m_count = -1;
    m_cur = 0;
    SetRect(&g_47b190);
}

// FUNCTION: PINBALL 0x0041fd10
// SYMBOL: ??_GDefaultMessage@@UAEPAXI@Z

// FUNCTION: PINBALL 0x0041fd30
DefaultMessage::~DefaultMessage()
{
    if (m_names)
        delete[] m_names;
    if (m_scores)
        delete[] m_scores;
    if (m_status)
        delete m_status;
    m_names = 0;
    m_scores = 0;
    m_status = 0;
}

// On a player change, move the highlight (glow, 20 pt) from the old player's name and score
// to the new one's; the old one goes back to a plain shadow at 18 pt. Score glow is grey <-> white.
// FUNCTION: PINBALL 0x0041fdb0
void DefaultMessage::Update()
{
    if (m_cur != g_curPlayer) {
        if (m_count > 1) {
            m_names[m_cur].SetColor(TBMapColor(g_backBuf, 0x17fc8d8));
            m_names[m_cur].SetEffect(new ShadowEffect(0));
            m_names[m_cur].SetFont("VerdanaB18.tbf");
            m_names[g_curPlayer].SetColor(TBMapColor(g_backBuf, 0x17fc8d8));
            GlowEffect* g = new GlowEffect(&m_names[g_curPlayer]);
            g->SetColors(0x17fe8, 0x17ea8);
            m_names[g_curPlayer].SetEffect(g);
            m_names[g_curPlayer].SetFont("VerdanaB20.tbf");

            m_scores[m_cur].SetColor(TBMapColor(g_backBuf, 0x17fc8d8));
            m_scores[m_cur].SetEffect(new ShadowEffect(0));
            m_scores[m_cur].SetFont("VerdanaB18.tbf");
            m_scores[g_curPlayer].SetColor(TBMapColor(g_backBuf, 0x17fffff));
            g = new GlowEffect(0);
            g->SetColors(0x16f7b, 0x17fff);
            m_scores[g_curPlayer].SetEffect(g);
            m_scores[g_curPlayer].SetFont("VerdanaB20.tbf");
        }
        m_cur = g_curPlayer;
    }
    for (int i = 0; i < m_count; i++) {
        m_names[i].Update();
        m_scores[i].Update();
    }
    m_status->Update();
}

// Scores are re-read and comma-formatted every frame. The bottom status line comes from
// string 0x4e26 (formatted with balls left), 0x4e29 or 0x4e2b, depending on whether a ball
// is in play (CountBalls) and on how many balls have been played.
// FUNCTION: PINBALL 0x00420060
void DefaultMessage::Draw()
{
    TBRect unused;
    char text[100];
    char fmt[100];
    char digits[256];
    char score[256];
    for (int i = 0; i < m_count; i++) {
        PBIntToStr(g_players[i].score, digits);
        PBAddCommas(digits, score);
        m_scores[i].SetText(score);
        m_names[i].Draw();
        m_scores[i].Draw();
    }
    if (!CountBalls()) {
        if (g_47bb93 || (!g_489434->ballsPlayed && !g_489434->x04)) {
            TBStrCpy(text, PBGetString(0x4e29));
        } else {
            TBStrCpy(fmt, PBGetString(0x4e26));
            sprintf(text, fmt, g_47c06c - g_489434->ballsPlayed);
        }
    } else if (!g_489434->ballsPlayed) {
        TBStrCpy(text, PBGetString(0x4e2b));
    } else {
        TBStrCpy(fmt, PBGetString(0x4e26));
        sprintf(text, fmt, g_47c06c - g_489434->ballsPlayed);
    }
    m_status->SetText(text);
    m_status->Draw();
}

// Rebuild the boards only when the player count changed. One player: name over score,
// full width. Otherwise a 4-column grid, two players per row: name, score, name, score.
// FUNCTION: PINBALL 0x004201f0
void DefaultMessage::Layout()
{
    SetMode(1);
    if (m_count == g_numPlayers) {
        if (m_count < 0)
            PBDebugf("Zero or Less players detected in DefaultMessage::Init()");
        for (int i = 0; i < m_count; i++)
            m_names[i].SetText(g_players[i].name);
        return;
    }
    m_count = g_numPlayers;
    if (m_names)
        delete[] m_names;
    m_names = 0;
    if (m_scores)
        delete[] m_scores;
    m_scores = 0;
    if (m_status)
        delete m_status;
    m_status = 0;
    m_names = new TextBoard[4];
    m_scores = new TextBoard[4];
    m_status = new TextBoard(0, 0, 0);

    int x = g_47b190.x;
    int y = g_47b190.y;
    int w = g_47b190.w / 4;
    int h = g_47b190.h / 2;
    m_status->SetFont("VerdanaB20.tbf");
    m_status->SetColor(TBMapColor(g_backBuf, 0x17fffff));
    m_status->SetRect(g_47b180.x, g_47b180.y + 8, g_47b180.w, 25);
    m_status->SetEffect(new ShadowEffect(0));

    if (m_count == 1) {
        m_names->SetFont("VerdanaB20.tbf");
        m_names->SetColor(TBMapColor(g_backBuf, 0x17fc8d8));
        m_names->SetRect(0, g_47b190.y, 800, g_47b190.h / 2);
        m_names->SetText(g_players[0].name);
        m_names->SetEffect(new ShadowEffect(0));
        m_scores->SetFont("VerdanaB20.tbf");
        m_scores->SetRect(0, g_47b190.h / 2 + g_47b190.y, 800, g_47b190.h / 2);
        m_scores->SetColor(TBMapColor(g_backBuf, 0x17fffff));
        m_scores->SetEffect(new ShadowEffect(0));
        return;
    }

    int col = 0;
    for (int i = 0; i < m_count; i++) {
        if (i >= 4)
            return;
        if (i == 2)
            y += h;
        m_names[i].SetFont("VerdanaB18.tbf");
        m_names[i].SetColor(TBMapColor(g_backBuf, 0x17fc8d8));
        m_names[i].ClearFlags(2);
        m_names[i].SetFlags(8);
        m_names[i].SetRect(col++ * w + x, y, w, h);
        m_names[i].SetText(g_players[i].name);
        m_names[i].SetEffect(new ShadowEffect(0));
        if (i == 0) {
            GlowEffect* g = new GlowEffect(0);
            g->SetColors(0x17fe8, 0x17ea8);
            m_names->SetEffect(g);
            m_names->SetFont("VerdanaB20.tbf");
        }
        m_scores[i].SetFont("VerdanaB18.tbf");
        m_scores[i].ClearFlags(2);
        m_scores[i].SetFlags(8);
        m_scores[i].SetRect(col++ * w + x, y, w, h);
        m_scores[i].SetColor(TBMapColor(g_backBuf, 0x17fc8d8));
        m_scores[i].SetEffect(new ShadowEffect(0));
        if (i == 0) {
            m_scores->SetColor(TBMapColor(g_backBuf, 0x17fffff));
            GlowEffect* g = new GlowEffect(0);
            g->SetColors(0x16f7b, 0x17fff);
            m_scores->SetEffect(g);
            m_scores->SetFont("VerdanaB20.tbf");
        }
        col %= 4;
    }
}

// FUNCTION: PINBALL 0x00420810
// SYMBOL: ??_ETextBoard@@UAEPAXI@Z

// FUNCTION: PINBALL 0x00420870
// SYMBOL: ??_FTextBoard@@QAEXXZ

// FUNCTION: PINBALL 0x00420880
int DefaultMessage::v30(int a, int b)
{
    int n = m_count * 2 + 1;
    if (!a)
        return n;
    if (b != n)
        return 0;
    for (int i = 0; i < m_count; i++) {
        if (i >= n - 1)
            break;
        m_names[i].GetRect((TBRect*)a + i * 2);
        m_scores[i].GetRect((TBRect*)a + i * 2 + 1);
    }
    m_status->GetRect((TBRect*)a + n - 1);
    return n;
}

// FUNCTION: PINBALL 0x00420910
void DefaultMessage::SetCurrent(int i)
{
    if (i >= 0 && i < g_numPlayers)
        m_cur = i;
}

// Snack animation (SnackAnimation) plus two text lines in the middle third.
// FUNCTION: PINBALL 0x00420930
SnackMessage::SnackMessage()
{
    SetRect(((ScoreBoard*)g_scoreBoard)->GetRect());
    f18 = 7;
    m_anim = new SnackAnimation;
    m_anim->Layout();
    m_anim->SetPos(rect.x, 500, 0);
    m_anim->SetHold(1500, m_anim->NumFrames() - 1);
    m_anim->SetFlags(0x14, true);
    m_20 = 0;

    m_line1 = new TextBoard(0, 0, 0);
    m_line1->SetFont("VerdanaB20.tbf");
    m_line1->color = TBMapColor(g_backBuf, 0x17fc8d8);
    m_line1->SetRect(rect.w / 3 + rect.x, rect.y, rect.w / 3, rect.h / 2);
    m_line1->SetEffect(new ShadowEffect(0));

    m_line2 = new TextBoard(0, 0, 0);
    m_line2->SetFont("VerdanaB20.tbf");
    m_line2->SetRect(rect.w / 3 + rect.x, rect.y + rect.h / 2, rect.w / 3, rect.h / 2);
    m_line2->color = TBMapColor(g_backBuf, 0x17fffff);
    m_line2->SetEffect(new ShadowEffect(0));
}

// FUNCTION: PINBALL 0x00420b60
// SYMBOL: ??_GSnackMessage@@UAEPAXI@Z

// FUNCTION: PINBALL 0x00420b80
SnackMessage::~SnackMessage()
{
    if (m_line2)
        delete m_line2;
    if (m_line1)
        delete m_line1;
    if (m_anim)
        delete m_anim;
}

// FUNCTION: PINBALL 0x00420c00
void SnackMessage::Update()
{
    if (m_anim)
        m_anim->Update();
    m_line1->Update();
    m_line2->Update();
}

// FUNCTION: PINBALL 0x00420c30
void SnackMessage::Draw()
{
    if (m_anim)
        m_anim->Draw();
    m_line1->Draw();
    m_line2->Draw();
}

// FUNCTION: PINBALL 0x00420c60
void SnackMessage::Layout()
{
    SetMode(1);
    if (m_anim)
        m_anim->Layout();
}

// FUNCTION: PINBALL 0x00420c80
void SnackMessage::Start(const char* a, const char* b, int c)
{
    if (a)
        m_line1->SetText(a);
    if (b)
        m_line2->SetText(b);
}

// FUNCTION: PINBALL 0x00420cb0
int SnackMessage::v30(int a, int b)
{
    if (a) {
        if (b != 3)
            return 0;
        TBRect* r = (TBRect*)a;
        if (m_anim) {
            m_anim->GetRect(r);
        } else {
            r->x = 0;
            r->y = 0;
            r->h = 0;
            r->w = 0;
        }
        m_line1->GetRect(r + 1);
        m_line2->GetRect(r + 2);
    }
    return 3;
}

// id: which snack to show.
// FUNCTION: PINBALL 0x00420d10
void SnackMessage::SetSnack(int id)
{
    if (m_anim)
        m_anim->v18(id, -1);
}

extern TBRect g_47b170;                  // 0x0047b170  mode-message text area

// Layout inside g_47b170: title (top left), current score (top right), glowing
// sub-line across the bottom half.
// DECOMP: the x of the score and the y of the sub-line are written as r.x + r.w / 2 and
// r.y + r.h / 2 (CSE'd with w/h); `w + r.x` / `h + r.y` give other registers.
// FUNCTION: PINBALL 0x00420d30
ModeMessage::ModeMessage()
{
    SetRect(((ScoreBoard*)g_scoreBoard)->GetRect());
    f18 = 2;
    m_anim = 0;
    m_text = 0;
    m_title = 0;
    m_score = 0;
    m_sub = 0;
    m_timer = 0;
    TBRect r(g_47b170.x, g_47b170.y, g_47b170.w, g_47b170.h);

    m_title = new TextBoard(0, 0, 0);
    m_title->SetFont("VerdanaB20.tbf");
    m_title->SetColor(TBMapColor(g_backBuf, 0x17fc8d8));
    int h = r.h / 2;
    int w = r.w / 2;
    m_title->SetRect(r.x, r.y, w, h);
    m_title->SetEffect(new ShadowEffect(0));

    m_score = new TextBoard(0, 0, 0);
    m_score->SetFont("VerdanaB18.tbf");
    m_score->SetColor(TBMapColor(g_backBuf, 0x17fffff));
    m_score->SetRect(r.x + r.w / 2, r.y, w, h);
    m_score->SetEffect(new ShadowEffect(0));

    m_sub = new TextBoard(0, 0, 0);
    m_sub->SetFont("VerdanaB18.tbf");
    m_sub->SetColor(TBMapColor(g_backBuf, 0x17fc8d8));
    m_sub->SetRect(r.x, r.y + r.h / 2, r.w, h);
    m_sub->SetEffect(new GlowEffect(0));
}

// FUNCTION: PINBALL 0x00420fb0
// SYMBOL: ??_GModeMessage@@UAEPAXI@Z

// FUNCTION: PINBALL 0x00420fd0
ModeMessage::~ModeMessage()
{
    if (m_title)
        delete m_title;
    if (m_score)
        delete m_score;
    if (m_sub)
        delete m_sub;
    if (m_anim)
        delete m_anim;
    if (m_text)
        delete m_text;
    if (m_timer)
        delete m_timer;
    m_title = 0;
    m_score = 0;
    m_sub = 0;
    m_anim = 0;
    m_text = 0;
    m_timer = 0;
}

// While the title is still sliding in (effect type 6) nothing else updates; once it
// finishes it is given a plain shadow.
// FUNCTION: PINBALL 0x00421080
void ModeMessage::Update()
{
    if (m_anim)
        m_anim->Update();
    if (m_text)
        m_text->Update();
    if (m_title) {
        m_title->Update();
        if (m_title->GetEffectValue() == 6) {
            if (m_title->IsEffectActive())
                return;
            m_title->SetEffect(new ShadowEffect(0));
        }
    }
    if (m_score)
        m_score->Update();
    if (m_sub)
        m_sub->Update();
    if (m_timer)
        m_timer->Update();
}

// FUNCTION: PINBALL 0x00421150
void ModeMessage::Draw()
{
    char digits[256];
    char score[256];
    PBIntToStr(g_players[g_curPlayer].score, digits);
    PBAddCommas(digits, score);
    if (m_anim)
        m_anim->Draw();
    if (m_text)
        m_text->Draw();
    if (m_title) {
        m_title->Draw();
        if (m_title->GetEffectValue() == 6)
            return;
    }
    if (m_score) {
        m_score->SetText(score);
        m_score->Draw();
    }
    if (m_sub)
        m_sub->Draw();
    if (m_timer)
        m_timer->Draw();
}

// On show, the title slides up into place from below, letters released from the middle out.
// FUNCTION: PINBALL 0x004211f0
void ModeMessage::Layout()
{
    int m = mode;
    if (m == 0x10) {
        SetMode(2);
        return;
    }
    SetMode(1);
    if (m_title) {
        TBRect r;
        m_title->SetEffect(0);
        m_title->GetRect(&r);
        SlideEffect* e = new SlideEffect(0);
        e->SetPath(0, 40, 0, 0, true);
        e->SetSpeed(0, 1, -1);
        e->SetDelay(100);
        e->SetMode(4, 8);
        m_title->SetEffect(e);
    }
    if (m_anim)
        m_anim->Layout();
    if (m_text)
        m_text->Layout();
}

// FUNCTION: PINBALL 0x00421300
void ModeMessage::Start(const char* a, const char* b, int c)
{
    if (m_title)
        m_title->SetText(a);
    if (m_sub)
        m_sub->SetText(b);
}

// FUNCTION: PINBALL 0x00421330
int ModeMessage::v30(int a, int b)
{
    int n = (m_text != 0) + (m_title != 0) + (m_score != 0) + (m_timer != 0) + (m_sub != 0) +
            (m_anim != 0);
    if (!a)
        return n;
    if (b != n || n == 0)
        return 0;
    int i = 0;
    if (m_title) {
        i = 1;
        m_title->GetRect((TBRect*)a);
    }
    if (m_score)
        m_score->GetRect((TBRect*)(a + i++ * 16));
    if (m_sub)
        m_sub->GetRect((TBRect*)(a + i++ * 16));
    if (m_anim)
        m_anim->GetRect((TBRect*)(a + i++ * 16));
    if (m_text)
        m_text->GetRect((TBRect*)(a + i++ * 16));
    if (m_timer)
        m_timer->GetRect((TBRect*)(a + i++ * 16));
    return i;
}

// FUNCTION: PINBALL 0x00421430
void ModeMessage::SetAnim(int id, unsigned int flags)
{
    if (m_anim)
        delete m_anim;
    m_anim = 0;
    if (id != -1) {
        m_anim = new AnimationBoard;
        m_anim->Load(PBGetString(id), true);
        m_anim->SetFlags(flags, true);
        m_anim->Layout();
    }
}

// FUNCTION: PINBALL 0x004214d0
void ModeMessage::SetText(const char* s, TextEffect* e)
{
    if (m_text)
        delete m_text;
    m_text = 0;
    if (s) {
        m_text = new TextBoard(0, 0, 0);
        m_text->SetText(s);
        m_text->SetFont("VerdanaB24.tbf");
        m_text->SetRect(&g_47b180);
        m_text->color = TBMapColor(g_backBuf, 0x17fc8d8);
        if (!e)
            e = new ShadowEffect(0);
        m_text->SetEffect(e);
    }
}

// Mode 8 is treated as 4. Modes 4 and 0x10 cut a title slide short.
// FUNCTION: PINBALL 0x004215d0
void ModeMessage::SetMode(int m)
{
    if (m == 8)
        m = 4;
    mode = m;
    if ((m == 0x10 || m == 4) && m_title) {
        if (m_title->GetEffectValue() == 6)
            m_title->SetEffect(new ShadowEffect(0));
    }
}

// FUNCTION: PINBALL 0x00421660
void ModeMessage::SetTimer(int id)
{
    if (m_timer)
        m_timer->SetTimer(id);
}

// FUNCTION: PINBALL 0x00421680
void ModeMessage::SetValue(int v)
{
    if (m_timer)
        m_timer->SetValue(v);
}

// FUNCTION: PINBALL 0x004216a0
void ModeMessage::SetTimerVisible(bool v)
{
    if (m_timer)
        m_timer->SetVisible(v);
}

// FUNCTION: PINBALL 0x004216c0
bool ModeMessage::IsTimerVisible()
{
    if (!m_timer)
        return false;
    return m_timer->IsVisible();
}

// FUNCTION: PINBALL 0x004216d0
int ModeMessage::GetValue()
{
    if (!m_timer)
        return 0;
    return m_timer->GetValue();
}

// FUNCTION: PINBALL 0x004216e0
int ModeMessage::GetTimer()
{
    if (m_timer)
        return m_timer->GetTimer();
    return -1;
}

void __fastcall FXAnim_Release(TBAnim* a, int count);      // 0x004158b0

// Title over current score, plus the four bump indicators from LogoBumps.tba.
// FUNCTION: PINBALL 0x004216f0
BumpModeMessage::BumpModeMessage()
{
    f18 = 3;
    m_anim = 0;
    m_text = 0;
    m_title = 0;
    m_score = 0;
    m_timer = 0;
    m_bumpAnim = 0;
    TBRect r = g_47b190;
    SetRect(&r);

    m_title = new TextBoard(0, 0, 0);
    m_title->SetFont("VerdanaB20.tbf");
    m_title->SetColor(TBMapColor(g_backBuf, 0x17fc8d8));
    m_title->SetRect(r.x, r.y, r.w, r.h / 2);
    m_title->SetEffect(new ShadowEffect(0));

    m_score = new TextBoard(0, 0, 0);
    m_score->SetFont("VerdanaB20.tbf");
    m_score->SetColor(TBMapColor(g_backBuf, 0x17fffff));
    m_score->SetRect(r.x, r.h / 2 + r.y, r.w, r.h / 2);
    m_score->SetEffect(new ShadowEffect(0));

    m_bumpAnim = TBLoadAnim("LogoBumps.tba", 0);
    ClearBumps();
}

// FUNCTION: PINBALL 0x004218e0
// SYMBOL: ??_GBumpModeMessage@@UAEPAXI@Z

// FUNCTION: PINBALL 0x00421900
BumpModeMessage::~BumpModeMessage()
{
    if (m_title)
        delete m_title;
    if (m_score)
        delete m_score;
    if (m_anim)
        delete m_anim;
    if (m_text)
        delete m_text;
    if (m_timer)
        delete m_timer;
    if (m_bumpAnim)
        FXAnim_Release(m_bumpAnim, 2);
    m_title = 0;
    m_score = 0;
    m_anim = 0;
    m_text = 0;
    m_timer = 0;
    m_bumpAnim = 0;
}

// DECOMP: folded with NormalMessage::Update (0x0041f320).
void BumpModeMessage::Update()
{
    if (m_anim)
        m_anim->Update();
    if (m_text)
        m_text->Update();
    if (m_title)
        m_title->Update();
    if (m_score)
        m_score->Update();
    if (m_timer)
        m_timer->Update();
}

// FUNCTION: PINBALL 0x004219c0
void BumpModeMessage::Draw()
{
    char digits[256];
    char score[256];
    PBIntToStr(g_players[g_curPlayer].score, digits);
    PBAddCommas(digits, score);
    if (m_anim)
        m_anim->Draw();
    if (m_text)
        m_text->Draw();
    if (m_title)
        m_title->Draw();
    if (m_score) {
        m_score->SetText(score);
        m_score->Draw();
    }
    DrawBumps();
    if (m_timer)
        m_timer->Draw();
}

// FUNCTION: PINBALL 0x00421a50
void BumpModeMessage::Layout()
{
    if (mode == 0x10) {
        SetMode(2);
        return;
    }
    SetMode(1);
    if (m_anim)
        m_anim->Layout();
    if (m_text)
        m_text->Layout();
}

// FUNCTION: PINBALL 0x00421a90
void BumpModeMessage::Start(const char* a, const char* b, int c)
{
    if (m_title)
        m_title->SetText(a);
    if (m_score)
        m_score->SetText(b);
}

// FUNCTION: PINBALL 0x00421ac0
int BumpModeMessage::v30(int a, int b)
{
    int n = (m_anim != 0) + 1;
    if (!a)
        return n;
    if (b != n || n == 0)
        return 0;
    int i = 0;
    GetRect((TBRect*)(a + i++ * 16));
    if (m_anim)
        m_anim->GetRect((TBRect*)(a + i++ * 16));
    return i;
}

// FUNCTION: PINBALL 0x00421b20
void BumpModeMessage::SetAnim(int id, unsigned int flags)
{
    if (m_anim)
        delete m_anim;
    m_anim = 0;
    if (id != -1) {
        m_anim = new AnimationBoard;
        m_anim->Load(PBGetString(id), true);
        m_anim->SetFlags(flags, true);
        m_anim->Layout();
    }
}

// FUNCTION: PINBALL 0x00421bc0
void BumpModeMessage::SetText(const char* s, TextEffect* e)
{
    if (m_text)
        delete m_text;
    m_text = 0;
    if (s) {
        m_text = new TextBoard(0, 0, 0);
        m_text->SetText(s);
        m_text->SetFont("VerdanaB24.tbf");
        m_text->SetRect(&g_47b180);
        m_text->color = TBMapColor(g_backBuf, 0x17fc8d8);
        if (!e)
            e = new ShadowEffect(0);
        m_text->SetEffect(e);
    }
}

// FUNCTION: PINBALL 0x00421cc0
void BumpModeMessage::SetMode(int m)
{
    if (m == 8)
        m = 4;
    mode = m;
}

// DECOMP: folded with NormalMessage::SetTimer (0x0041f6a0).
void BumpModeMessage::SetTimer(int id)
{
    if (m_timer)
        m_timer->SetTimer(id);
}

// DECOMP: folded with NormalMessage::SetValue (0x0041f6c0).
void BumpModeMessage::SetValue(int v)
{
    if (m_timer)
        m_timer->SetValue(v);
}

// DECOMP: folded with NormalMessage::SetTimerVisible (0x0041f6e0).
void BumpModeMessage::SetTimerVisible(bool v)
{
    if (m_timer)
        m_timer->SetVisible(v);
}

// FUNCTION: PINBALL 0x00421ce0
bool BumpModeMessage::IsTimerVisible()
{
    if (!m_timer)
        return false;
    return m_timer->IsVisible();
}

// FUNCTION: PINBALL 0x00421cf0
int BumpModeMessage::GetValue()
{
    if (!m_timer)
        return 0;
    return m_timer->GetValue();
}

// FUNCTION: PINBALL 0x00421d00
int BumpModeMessage::GetTimer()
{
    if (m_timer)
        return m_timer->GetTimer();
    return -1;
}

// Bump levels 0-5 per indicator; out-of-range values leave that indicator unchanged.
// FUNCTION: PINBALL 0x00421d10
void BumpModeMessage::SetBumps(int a, int b, int c, int d)
{
    if (a <= -1 || a > 5)
        a = m_bump[0];
    m_bump[0] = a;
    if (b <= -1 || b > 5)
        b = m_bump[1];
    m_bump[1] = b;
    if (c <= -1 || c > 5)
        c = m_bump[2];
    m_bump[2] = c;
    if (d <= -1 || d > 5)
        d = m_bump[3];
    m_bump[3] = d;
}

// FUNCTION: PINBALL 0x00421d70
void BumpModeMessage::ClearBumps()
{
    m_bump[0] = 0;
    m_bump[1] = 0;
    m_bump[2] = 0;
    m_bump[3] = 0;
}

// LogoBumps.tba: 6 frames per indicator (frame = indicator * 6 + level), drawn at 0,0
// (the frame offsets place them).
// FUNCTION: PINBALL 0x00421d80
void BumpModeMessage::DrawBumps()
{
    if (m_bumpAnim) {
        for (int i = 0; i < 4; i++) {
            int frame = m_bump[i] + i * 6;
            m_bumpAnim->DrawFrame(frame, 0, 0, 0);
            TBRect r;
            m_bumpAnim->GetFrameRect(frame, &r);
            ((ScoreBoardContainer*)g_scoreBoard)->AddDirty(&r);
        }
    }
}

extern "C" __declspec(dllimport) unsigned long __stdcall timeGetTime(void);

// LogoPin.tba: frame 0 is the wheel, frames 1..n-1 its lit segments.
// FUNCTION: PINBALL 0x00421e30
PinWheelMessage::PinWheelMessage()
{
    f18 = 6;
    m_title = 0;
    m_wheel = 0;
    m_text = 0;
    m_timer = 0;
    m_flash = 0;
    m_on = 0;
    m_blinkOn = false;
    TBRect r;
    ((ScoreBoard*)g_scoreBoard)->GetRect(&r);
    SetRect(r.x, r.y, r.w, r.h);

    m_title = new TextBoard(0, 0, 0);
    m_title->SetFont("VerdanaB24.tbf");
    m_title->color = TBMapColor(g_backBuf, 0x17fc8d8);
    m_title->SetRect(rect.x, rect.y, rect.w, rect.h);
    ShadowEffect* e = 0;
    e = new ShadowEffect(m_title);
    e->SetColor(TBMapColor(g_backBuf, 0x1000000));
    m_title->SetEffect(e);
    m_wheel = (TBAnimN*)TBLoadAnim("LogoPin.tba", 0);
}

// FUNCTION: PINBALL 0x00421f90
// SYMBOL: ??_GPinWheelMessage@@UAEPAXI@Z

// FUNCTION: PINBALL 0x00421fb0
PinWheelMessage::~PinWheelMessage()
{
    if (m_title)
        delete m_title;
    if (m_wheel)
        FXAnim_Release(m_wheel, 2);
    if (m_text)
        delete m_text;
    if (m_timer)
        delete m_timer;
    m_title = 0;
    m_wheel = 0;
    m_text = 0;
    m_timer = 0;
}

// Flashing segments blink on a 200 ms cycle.
// FUNCTION: PINBALL 0x00422050
void PinWheelMessage::Update()
{
    if (m_title)
        m_title->Update();
    if (m_text)
        m_text->Update();
    if (m_timer)
        m_timer->Update();
    if (timeGetTime() % 200 > 100)
        m_blinkOn = true;
    else
        m_blinkOn = false;
}

// FUNCTION: PINBALL 0x004220a0
void PinWheelMessage::Draw()
{
    if (m_title)
        m_title->Draw();
    if (m_text)
        m_text->Draw();
    if (m_timer)
        m_timer->Draw();
    if (m_wheel) {
        m_wheel->DrawFrame(0, 0, 0, 0);
        for (unsigned int i = 0; i < m_wheel->numFrames - 1; i++) {
            unsigned int bit = 1 << i;
            if ((!(m_flash & bit) || !m_blinkOn) && (m_on & bit))
                m_wheel->DrawFrame(i + 1, 0, 0, 0);
        }
        TBRect r;
        m_wheel->GetFrameRect(0, &r);
        ((ScoreBoardContainer*)g_scoreBoard)->AddDirty(&r);
    }
}

// FUNCTION: PINBALL 0x00422180
void PinWheelMessage::Layout()
{
    SetMode(1);
    if (m_timer)
        m_timer->SetVisible(false);
}

// FUNCTION: PINBALL 0x004221a0
void PinWheelMessage::Start(const char* a, const char* b, int c)
{
    if (a)
        m_title->SetText(a);
}

// DECOMP: folded with PinWheelMessage::Start (0x004221a0).
void BigMessage::Start(const char* a, const char* b, int c)
{
    if (a)
        m_line1->SetText(a);
}

// id is a packed segment mask, not an anim: bits 0-5 lit, bits 8-13 which of those flash.
// FUNCTION: PINBALL 0x004221c0
void PinWheelMessage::SetAnim(int id, unsigned int flags)
{
    m_on = id & 0x3f;
    m_flash = (id >> 8) & 0x3f;
}

// FUNCTION: PINBALL 0x004221e0
void PinWheelMessage::SetText(const char* s, TextEffect* e)
{
    if (m_text)
        delete m_text;
    m_text = 0;
    if (s) {
        m_text = new TextBoard(0, 0, 0);
        m_text->SetText(s);
        m_text->SetFont("VerdanaB20.tbf");
        m_text->SetRect(&g_47b180);
        m_text->color = TBMapColor(g_backBuf, 0x17fc8d8);
        if (!e)
            e = new ShadowEffect(0);
        m_text->SetEffect(e);
    }
}

// FUNCTION: PINBALL 0x004222e0
int PinWheelMessage::v30(int a, int b)
{
    int n = (m_title != 0) + (m_wheel != 0) + (m_text != 0);
    if (!a)
        return n;
    if (b != n || n == 0)
        return 0;
    int i = 0;
    if (m_title) {
        i = 1;
        m_title->GetRect((TBRect*)a);
    }
    if (m_wheel)
        m_wheel->GetFrameRect(0, (TBRect*)(a + i++ * 16));
    if (m_text)
        m_text->GetRect((TBRect*)(a + i++ * 16));
    return i;
}

// FUNCTION: PINBALL 0x00422370
void PinWheelMessage::SetString1Effect(TextEffect* e)
{
    if (m_title) {
        m_title->SetEffect(e);
        return;
    }
    PBDebugf("Message has no string to add an effect to. PinWheelMessage::SetString1Effect");
    if (e)
        delete e;
}

// FUNCTION: PINBALL 0x004223b0
void PinWheelMessage::SetTimer(int id)
{
    if (m_timer)
        m_timer->SetTimer(id);
}

// FUNCTION: PINBALL 0x004223d0
void PinWheelMessage::SetValue(int v)
{
    if (m_timer)
        m_timer->SetValue(v);
}

// FUNCTION: PINBALL 0x004223f0
void PinWheelMessage::SetTimerVisible(bool v)
{
    if (m_timer)
        m_timer->SetVisible(v);
}

// FUNCTION: PINBALL 0x00422410
bool PinWheelMessage::IsTimerVisible()
{
    if (!m_timer)
        return false;
    return m_timer->IsVisible();
}

// FUNCTION: PINBALL 0x00422420
int PinWheelMessage::GetValue()
{
    if (!m_timer)
        return 0;
    return m_timer->GetValue();
}

// FUNCTION: PINBALL 0x00422430
int PinWheelMessage::GetTimer()
{
    if (m_timer)
        return m_timer->GetTimer();
    return -1;
}
