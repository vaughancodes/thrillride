// Tbl6B.dll: second Thrillride mini-table. Each of the eight ramp/turn shots (helix,
// 1/2 turn, 1/4 turn, single/double dip) adds its track piece to a recorded list;
// hitting the station ends the build and the list is replayed as a sequence of
// track-piece animations. Repeating the same shot doubles its score.
// Same DLL interface as Tbl6A: InitTable() returns a TblDesc, everything else via g_api.
#include "tbl6b.h"
#include <string.h>
#include <ctype.h>

TblDesc g_desc;
TblStateB g_st;
TblApi* g_api;
TblDisplay* g_disp;
int g_blink;
char g_cheatMsg[8];

// Shots needed to win per difficulty (9999 = only the station counts).
static const int kDiffHits[5] = {0, 1, 3, 5, 9999};
// Sound ids loaded for this table (0-terminated).
static const int kSounds[] = {3200, 3204, 3205, 3206, 3207, 3208, 3209, 3210, 3211, 3212,
                              3213, 3214, 3306, 3355, 3399, 3400, 3401, 3402, 3403, 0};
// Per-light value passed to the overlay call in TableUpdate.
static const int kLightVal[8] = {445, 406, 417, 422, 422, 417, 406, 445};

// Cheat code compare: only every other character of code counts (see Tbl6A).
// FUNCTION: TBL6B 0x10001000
bool CheatMatch(const char* s, const char* code)
{
    int n = strlen(s);
    int m = (int)strlen(code) / 2;
    if (n != m)
        return false;
    while (n > 0) {
        if (toupper(*s) != toupper(*code))
            return false;
        n--;
        s++;
        code += 2;
    }
    return true;
}

// Options table id; 16 uses a different animation speed and overlay value.
// FUNCTION: TBL6B 0x10001070
int GetTableId()
{
    return g_api->GetOptions()->table;
}

// Append animation id v to the replay list (max 4000). x/y are not used.
// FUNCTION: TBL6B 0x10001080
void Record(int v, int x, int y)
{
    g_api->fc0();
    if (g_st.count < 4000) {
        g_st.buf[g_st.count] = v;
        g_st.count++;
    }
}

// Shot lights (objects 10..17). sel (1..8) marks the last shot (state 3);
// the rest are 0 when on, else 1 (2 once mode != 0). force redraws even if unchanged.
// FUNCTION: TBL6B 0x100010b0
void SetLights(char on, int sel, char force)
{
    if (on != g_st.lightsOn || force) {
        g_st.lightsOn = on;
        for (int i = 0; i < 8; i++) {
            if (i == sel - 1) {
                g_st.light[i] = 3;
                g_api->HideObject(i + 10, -1);
            } else if (on) {
                g_st.light[i] = 0;
                g_api->HideObject(i + 10, -1);
            } else {
                g_st.light[i] = (g_st.mode != 0) + 1;
                g_api->ShowObject(i + 10, -1);
            }
        }
    }
}

// Timer callback 1.5 s after a shot: put the lights back to normal.
// FUNCTION: TBL6B 0x10001150
void RefreshLights()
{
    if (!g_st.mode)
        SetLights(1, g_st.sel, 0);
}

// endTimer callback (30.9 s after the first launch): switch to mode 1, show object 8
// and turn the lights off. Retries every 2 s until at least two pieces are recorded.
// FUNCTION: TBL6B 0x10001170
void StartReplay()
{
    g_disp->v7c(0);
    g_disp->v78(-1);
    if (g_st.count < 2) {
        g_api->SetTimer(2.0f, StartReplay);
        return;
    }
    g_api->ShowObject(8, -1);
    g_st.mode = 1;
    SetLights(0, 0, 1);
    g_api->PlaySound(0xc84, 0, 100, 0, 0, -1);
    g_api->f13c(0x33, 0, -1);
    g_api->fc0();
    g_api->fb8(399, 199, 30000, 50);
    g_disp->v58(5, 0x4f1f, 4, 0);
    g_api->Animate(1, 3, 0xf, 0, 0x40000, 0, -1, 0, 0, 0, 0, 0, 1);
}

// FUNCTION: TBL6B 0x10001270
void GameTimeout()
{
    g_st.timer = 0;
    g_api->f168(0);
}

// Gauge callback for f164: time left on the game timer scaled to 50..250.
// FUNCTION: TBL6B 0x10001290
int TimeGauge()
{
    int left = 2000;
    if (g_st.timer)
        left = g_api->TimerLeft(g_st.timer);
    int v = left * 50;
    if (v < 50)
        return 50;
    if (v > 250)
        return 250;
    return v;
}

// Back to TBL6MAIN: won = 2 if enough shots were made or the station was reached.
// FUNCTION: TBL6B 0x100012d0
void EndGame()
{
    for (int i = 0; i < 10; i++)
        g_api->f134(0xc85);
    if (g_api->f140()) {
        g_api->SetTimer(2.0f, EndGame);
        return;
    }
    int won;
    if (g_st.hits < kDiffHits[g_st.opts->difficulty] && !g_st.stationHit)
        won = 0;
    else
        won = 2;
    g_disp->v7c(0);
    g_disp->v78(-1);
    g_disp->v60();
    g_disp->v5c(-1);
    g_disp->v44(5, 0x4f21, 0, 0);
    g_api->fc8();
    g_api->f9c("TBL6MAIN", 1, won);
}

// Common handler for the eight shots. obj = colliding object, x/y = screen position
// (unused), n = track-piece animation id, msg = message string id, idx = light 1..8.
// FUNCTION: TBL6B 0x100013b0
void ButtonHit(int obj, int x, int y, int n, int msg, int idx)
{
    if (g_st.tilt)
        return;
    if (g_st.lastHit == 0)
        Record(13, -1, -1);     // first shot: track start piece
    if (obj == g_st.lastHit) {
        g_st.mult *= 2;
        if (g_st.mult > 2048)   // x2048 cap
            g_st.mult = 2048;
        if (g_st.streak > 2)
            g_st.streak = 2;
        g_api->PlaySound(g_st.streak + 0xc8c, 0, 100, 0, 0, -1);
        g_st.streak++;
    } else {
        int r = g_st.missCount % 3;
        g_st.mult = 1;
        g_st.streak = 0;
        g_api->PlaySound(r + 0xc88, 0, 100, 0, 0, -1);
        g_st.missCount++;
    }
    g_st.lastHit = obj;
    g_st.sel = idx;
    SetLights(0, idx, 0);
    if (g_st.refreshTimer)
        g_api->KillTimer(g_st.refreshTimer);
    g_st.refreshTimer = g_api->SetTimer(1.5f, RefreshLights);
    int pts = g_st.mult * 25000;
    g_api->AddScore(pts);
    int reps = (msg == 0x4f28) + 1;     // double dip records its piece twice
    for (int i = reps; i > 0; i--)
        Record(n, x, y);
    g_st.hits++;
    g_disp->v5c(-1);
    g_disp->v48(4, msg, 0, 0x4e3e, pts, idx + 0x4f7d, 0, 2, 0, 0, 0x48);
}

// FUNCTION: TBL6B 0x10001570
void TableTilt()
{
    g_st.tilt = 1;
    GameTimeout();
}

// One of 5 random voice clips (0xd47..).
// FUNCTION: TBL6B 0x10001580
void PlayVoice(int vol)
{
    g_api->PlaySound(g_api->Random(5) + 0xd47, 0, vol, 0, 0, -1);
}

// Animation callback (ev 1 = frame advanced): clears g_st.anim on the last frame and
// plays sound cues at fixed frames of each track-piece animation; voices only in replay.
// FUNCTION: TBL6B 0x100015b0
char AnimEvent(int ev, TblAnim* a)
{
    if (ev == 1) {
        if (a->frame == a->nframes - 1)
            g_st.anim = 0;
        switch (a->id) {
        case 4:
            if (g_api->f138(0xc85) == 0) {
                g_api->f134(0xc85);
                g_api->PlaySound(0xc85, 0, 100, 1, 0, -1);
                return 1;
            }
            break;
        case 5:
        case 6:
            if (a->frame == 1)
                g_api->PlaySound(0xd1b, 0, 100, 0, 0, -1);
            if (g_st.mode == 3 && a->frame == 0x2e) {
                PlayVoice(90);
                return 1;
            }
            break;
        case 7:
        case 8:
            if (g_st.mode == 3 && a->frame == 0x12) {
                PlayVoice(70);
                return 1;
            }
            break;
        case 9:
        case 10:
            if (a->frame == 1)
                g_api->PlaySound(0xd1b, 0, 100, 0, 0, -1);
            if (g_st.mode == 3 && a->frame == 0x20) {
                PlayVoice(100);
                return 1;
            }
            break;
        case 11:
            if (g_st.mode == 3 && a->frame == 10) {
                PlayVoice(80);
                return 1;
            }
            break;
        case 13:
            if (a->frame == 1) {
                g_api->PlaySound(0xcea, 0, 100, 0, 0, -1);
                g_api->f134(0xc85);
                g_api->PlaySound(0xc85, 0, 100, 1, 0, -1);
                return 1;
            }
            break;
        case 14:
            if (a->frame == 0x28)
                g_api->PlaySound(0xcea, 0, 100, 0, 0, -1);
            if (a->frame == 0x46)
                g_api->f134(0xc85);
            break;
        }
    }
    return 1;
}

// FUNCTION: TBL6B 0x100017b0
void ResetOuts()
{
    g_st.outCount = 0;
}

void LaunchBall();

// TblDesc::Start: register the state block, start the gauge and the first launch (8 s).
// FUNCTION: TBL6B 0x100017c0
void TableStart()
{
    g_api->f70(&g_st, sizeof(g_st));
    g_st.opts = g_api->GetOptions();
    g_api->f13c(0x31, 0, -1);
    g_api->f13c(0x32, 0, -1);
    g_api->f164(0, 100, 0, 1, TimeGauge);
    g_api->fc4();
    g_api->fcc(1);
    g_api->f28(0, 0);
    g_api->SetTimer(8.0f, LaunchBall);
    g_api->PlaySound(0xc80, 0, 100, 0, 0, -1);
    g_api->f120(1, 2, 0, 4, -1, 0, 0);
    g_st.state = 1;
    g_disp->v8c();
    g_disp->v80(0);
    g_disp->v60();
    g_disp->v5c(-1);
    g_disp->v4c(2, 0x4eab, 0x4eac, 0, 0x4f62, 0, 0, 0);
    g_st.speed = GetTableId() == 16 ? 30 : 15;
    SetLights(1, 0, 1);
    Record(12, -1, -1);     // list always begins with piece 12
}

char LaunchDone(int ev, TblAnim* a);

// Plays the launch animation; LaunchDone puts the ball in play at frame 13.
// FUNCTION: TBL6B 0x10001930
void LaunchBall()
{
    if (g_st.state == 0)
        g_st.state = 2;
    g_api->PlaySound(0xcea, 0, 100, 0, 0, -1);
    g_api->Animate(1, 1, 0xc, 0, 0x800000, 0x80, 0, LaunchDone, 0, 0, 0, 0, 1);
}

// On frame 13 of the launch: place and fire the ball, and start the 30.9 s end timer
// and the game timer (timeScale seconds) the first time.
// FUNCTION: TBL6B 0x10001990
char LaunchDone(int ev, TblAnim* a)
{
    if (ev == 1 && a->frame == 0xd) {
        g_st.state = 3;
        PBBall* b = g_api->GetPlungerBall();
        g_api->SetBallPos(b, 7300.0f, 7105.0f, 1240.0f);
        g_api->SetBallVel(b, -83.0f, -55.699997f, 0.0f);
        if (!g_st.endTimer) {
            g_st.endTimer = g_api->SetTimer(30.9f, StartReplay);
            g_disp->v78(g_st.endTimer);
            g_disp->v7c(1);
        }
        if (!g_st.started) {
            g_st.timer = g_api->SetTimer((float)g_st.opts->timeScale, GameTimeout);
            g_st.started = 1;
        }
    }
    return 1;
}

// FUNCTION: TBL6B 0x10001a70
void TableSounds(int arg)
{
    g_api->f154(kSounds, arg);
}

// FUNCTION: TBL6B 0x10001a90
int TableQuery()
{
    return 0;
}

// TblDesc::Update, once per frame. Draws the shot-light overlays (ids 15..22) by state,
// then runs the animation queue: while one is playing nothing else happens; otherwise
// play the next recorded piece, or when the list is used up act on the mode
// (0/1 idle animation, 2 -> start the replay, 3 -> replay done, end in 1 s).
// A new press of input 0 or 1 during the replay (after piece 2) skips to the end.
// FUNCTION: TBL6B 0x10001aa0
void TableUpdate()
{
    static int s_prevA = -1;
    static int s_prevB = -1;
    g_st.frame++;
    for (int i = 0; i < 8; i++) {
        int id = i + 15;
        int st = g_st.light[i];
        int v = kLightVal[i];
        int bright = GetTableId() == 16 ? 0x400 : 0;
        g_api->f120(1, id, 0, 0x10, -1, 0, 0);
        int k;
        switch (st) {
        case 0:     // on: cycling frames 5..19
            if (g_st.opts->level < 75)
                bright = 0;
            k = g_st.frame / 3 % 15;
            g_api->f120(1, id, 2, 0x80, -1, 0, 0);
            g_api->f120(1, id, k + 5, bright, v, 0, 0);
            break;
        case 1:
            g_api->f120(1, id, 4, 0x80, -1, 0, 0);
            g_api->f120(1, id, 0x15, bright, v, 0, 0);
            break;
        case 3:     // last shot: blink
            k = g_st.frame / 6 % 2 ? 20 : 5;
            if (k == 20)
                bright = 0;
            g_api->f120(1, id, 3, 0x80, -1, 0, 0);
            g_api->f120(1, id, k, bright, v, 0, 0);
            break;
        case 2:
            g_api->f120(1, id, 1, 0x80, -1, 0, 0);
            break;
        }
    }
    if (g_st.mode == 3) {
        g_api->f1bc(g_blink++ & 0x10 ? 1 : 0);
        int a = g_api->GetInput(0)->button;
        int b = g_api->GetInput(1)->button;
        if (s_prevA == 0 && s_prevB == 0 && (a > 0 || b > 0) && g_st.playIdx > 2) {
            g_st.playIdx = g_st.count;
            if (g_st.anim) {
                g_api->StopAnim(g_st.anim);
                g_st.anim = 0;
            }
        }
        s_prevA = a;
        s_prevB = b;
    }
    if (g_st.anim)
        return;
    if (g_st.playIdx >= g_st.count) {
        switch (g_st.mode) {
        case 0:
            g_st.anim = g_api->Animate(1, g_st.lastHit ? 4 : 12, 0x1e, 0, 0x800000, 0, -1, AnimEvent, 0, 0, 0, 0, 1);
            return;
        case 1:
            g_st.anim = g_api->Animate(1, 4, 0x1e, 0, 0x800000, 0, -1, AnimEvent, 0, 0, 0, 0, 1);
            return;
        case 2:
            g_st.playIdx = 0;
            g_st.mode = 3;
            g_api->f13c(0x2f, 0, -1);
            g_api->f13c(0x2b, 0, -1);
            return;
        case 3:
            g_api->SetTimer(1.0f, EndGame);
            g_api->f13c(0x34, 0, -1);
            if (g_st.count)
                g_api->PlaySound(0xc86, 0, 100, 0, 0, -1);
            g_api->f120(1, 0xc, 0, 4, -1, 0, 0);
            g_st.mode = 4;
            return;
        case 4:
            return;
        }
    } else {
        int n = g_st.buf[g_st.playIdx++];   // negative entries are skipped
        if (n >= 0) {
            g_st.anim = g_api->Animate(1, n, g_st.speed, 0, 0x800000, 0, -1, AnimEvent, 0, 0, 0, 0, 1);
            g_st.playing = n;
        }
    }
}

// FUNCTION: TBL6B 0x10001ed0
extern "C" void Collide_Balltrap(PBBall* ball)
{
    g_api->SetBallPos(ball, 5275.0f, 5850.0f, 380.0f);
    g_api->SetBallVel(ball, 0.0f, 0.0f, 0.0f);
}

// Ball drained: relaunched while the game timer runs (lockLimit times at most);
// on tilt see Tbl6A's Collide_Ballout; otherwise the table ends after 1 s.
// FUNCTION: TBL6B 0x10001f10
extern "C" void Collide_Ballout(PBBall* ball)
{
    g_api->PlaySound(0xbc4, 0, 100, 0, 0, -1);
    if (g_st.timer && ++g_st.outCount > g_st.opts->lockLimit)
        GameTimeout();
    if (!g_st.tilt) {
        if (g_st.timer) {
            ball->active = 0;
            LaunchBall();
            g_api->f13c(0x5b, 1, -1);
            return;
        }
    } else {
        TblPair* p = g_api->f7c();
        if (p->b == 0 && p->a == 0) {
            ball->active = 0;
            g_api->GetGame()->flag28 = 1;
            return;
        }
    }
    g_api->SetTimer(1.0f, EndGame);
    g_api->fc4();
    g_api->f5c(ball, 100.0f);
    g_api->f60(ball, 100.0f);
}

// The station: ends the build. Scores 100000 + 10000 per recorded piece and moves to
// mode 2 (replay starts once the current animation finishes).
// FUNCTION: TBL6B 0x10002000
extern "C" void Collide_Station(PBBall* ball)
{
    ball->active = 0;
    g_api->f5c(ball, 1.5f);
    g_api->fc0();
    g_api->fc4();
    g_api->PlaySound(0xc86, 0, 100, 0, 0, -1);
    int pts = g_st.count * 10000 + 100000;
    g_api->AddScore(pts);
    g_disp->v60();
    g_disp->v5c(-1);
    g_disp->v48(4, 0x4f20, 0, 0x4e3e, pts, 0, 0, 3, 0, 0, 0x48);
    g_disp->v58(5, 0x4ead, 2, 0);
    g_disp->v4c(2, 0x4eab, 0x4ead, 0, 0x4f62, 0, 0, 0);
    Record(14, -1, -1);
    g_st.mode = 2;
    g_st.stationHit = 1;
}

// The eight shots: object id, screen x/y, piece animation, message id, light index.
// FUNCTION: TBL6B 0x10002110
extern "C" void Collide_Left_Helix(PBBall* ball)
{
    ButtonHit(ball->hitObj, 0x10f, 0xe7, 10, 0x4f2a, 1);
}

// FUNCTION: TBL6B 0x10002140
extern "C" void Collide_Left_1_2_Turn(PBBall* ball)
{
    ButtonHit(ball->hitObj, 0x11a, 0x132, 6, 0x4f25, 2);
}

// FUNCTION: TBL6B 0x10002170
extern "C" void Collide_Left_1_4_Turn(PBBall* ball)
{
    ButtonHit(ball->hitObj, 0x14a, 0x11b, 8, 0x4f27, 3);
}

// FUNCTION: TBL6B 0x100021a0
extern "C" void Collide_Single_Dip(PBBall* ball)
{
    ButtonHit(ball->hitObj, 0x174, 0x110, 11, 0x4f29, 4);
}

// FUNCTION: TBL6B 0x100021d0
extern "C" void Collide_Double_Dip(PBBall* ball)
{
    ButtonHit(ball->hitObj, 0x1ab, 0x110, 11, 0x4f28, 5);
}

// FUNCTION: TBL6B 0x10002200
extern "C" void Collide_Right_1_4_Turn(PBBall* ball)
{
    ButtonHit(ball->hitObj, 0x1d5, 0x11b, 7, 0x4f26, 6);
}

// FUNCTION: TBL6B 0x10002230
extern "C" void Collide_Right_1_2_Turn(PBBall* ball)
{
    ButtonHit(ball->hitObj, 0x207, 0x132, 5, 0x4f24, 7);
}

// FUNCTION: TBL6B 0x10002260
extern "C" void Collide_Right_Helix(PBBall* ball)
{
    ButtonHit(ball->hitObj, 0x213, 0xe7, 9, 0x4f2b, 8);
}

// FUNCTION: TBL6B 0x10002290
void TableEnd()
{
    if (g_api)
        g_api->f1bc(-1);
}

// TblDesc::Cheat: the one code gives a 180 s game timer.
// FUNCTION: TBL6B 0x100022b0
int TableCheat(const char* s, int a2, int a3, char** msg)
{
    char on = g_api->GetGame()->cheatsOn;
    if (CheatMatch(s, "I1MaA5BCO0z^o#")) {
        if (on)
            *msg = g_cheatMsg;
        if (g_st.timer)
            g_api->KillTimer(g_st.timer);
        g_st.timer = g_api->SetTimer(180.0f, GameTimeout);
        return 3;
    }
    return 0;
}

// FUNCTION: TBL6B 0x10002320
extern "C" void InitTable(TblApi* api, TblDesc** out)
{
    g_api = api;
    g_disp = api->GetDisplay();
    g_desc.f00 = 3;
    g_desc.f04 = 2;
    g_desc.f08 = 1;
    g_desc.f0c = 0;
    g_desc.f10 = 0;
    g_desc.f18 = 0xc1c;
    g_desc.f14 = 0xc1c;
    g_desc.f1c = 100.0f;
    g_desc.f20 = 100.0f;
    g_desc.Start = TableStart;
    g_desc.f28 = ResetOuts;
    g_desc.f44 = 0;
    g_desc.f2c = 0;
    g_desc.End = TableEnd;
    g_desc.Tilt = TableTilt;
    g_desc.Update = TableUpdate;
    g_desc.Sounds = TableSounds;
    g_desc.Query = TableQuery;
    g_desc.f4c = 0;
    g_desc.f50 = 0;
    g_desc.Cheat = TableCheat;
    g_desc.f54 = 0xfa8;
    g_desc.f58 = 1;
    g_desc.f5c = 0;
    g_desc.f60 = -1;
    g_desc.f64 = 0;
    g_desc.f68 = 6;
    *out = &g_desc;
}
