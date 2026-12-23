// Tbl6A.dll: first Thrillride mini-table (roller coaster). Coaster cars run along
// fixed spline paths (two tracks, each a start path, a choice of two middle paths and an
// end path) and knock down the 15 rocks (drop targets, table objects Rock_*: Collide_Rock_); rocks stay down until no car is near.
// The game loads the DLL, calls InitTable() and then drives everything through the
// TblDesc callbacks (Start/Update/Tilt/End/Cheat); all game services go through g_api.
#include "tbl6a.h"
#include <string.h>
#include <ctype.h>

TblApi* g_api;
TblDisplay* g_disp;
Car g_cars[12];
Rock g_rocks[15];

// Saved/restored game state (registered with the game via f70, 0x34 bytes).
struct TblState {
    TblOptions* opts;   // +0x00
    int pad04;          // +0x04 never touched by the DLL
    int lockTimer;      // +0x08
    int lockCount;      // +0x0c
    int carCount;       // +0x10
    int carsDone;       // +0x14
    char tilt;          // +0x18
    char carNearEnd[2]; // +0x19
    int lampFrame[2];   // +0x1c
    int lampWant[2];    // +0x24
    int lampTick[2];    // +0x2c
};
TblState g_st;
extern PathDef g_paths[8];
// Rock re-raise delay multiplier, indexed by difficulty 0..4.
static const float kDiffTime[5] = {1.5f, 1.25f, 1.0f, 0.9f, 0.8f};

Rock* GetRock(int i);

// Cheat codes are stored with a junk character after every real one; compare
// case-insensitively against the even characters only.
// FUNCTION: TBL6A 0x10001000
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

// Table object id -> rock index (rocks are objects 5..19, index 1..15).
// FUNCTION: TBL6A 0x10001070
int ObjToRock(int obj)
{
    int i = obj - 4;
    GetRock(i);   // result unused
    return i;
}

// Rocks are numbered from 1.
// FUNCTION: TBL6A 0x10001090
Rock* GetRock(int i)
{
    return &g_rocks[i - 1];
}

// FUNCTION: TBL6A 0x100010a0
int RockState(int i)
{
    return GetRock(i)->state;
}

// Animation callback for a target's raise/drop animation: ev 0 = finished.
// FUNCTION: TBL6A 0x100010c0
char RockAnimDone(int ev, TblAnim* anim)
{
    if (ev == 0) {
        int obj = anim->obj;
        GetRock(ObjToRock(obj))->animating = 0;
        g_api->ObjShowLast(obj);
        return 1;
    }
    return 1;
}

// FUNCTION: TBL6A 0x10001100
void RaiseRock(int i)
{
    GetRock(i)->want = 1;
}

// FUNCTION: TBL6A 0x10001120
void DropRock(int i)
{
    GetRock(i)->want = 0;
}

// Timer callback: target i wants to come back up once the track is clear.
// FUNCTION: TBL6A 0x10001140
void RockTimeout(int i)
{
    Rock* rock = GetRock(i);
    rock->raisePending = 1;
    rock->raiseTimer = 0;
}

bool RockClear(int i);

// Per-frame target logic: a down target with a raise pending goes up when no car is
// near; otherwise state is moved toward want, playing the raise/drop animation.
// FUNCTION: TBL6A 0x10001160
void UpdateRock(int i)
{
    Rock* rock = GetRock(i);
    if (rock->state == 0) {
        if (rock->raisePending == 1) {
            if (RockClear(i) == 1) {
                rock->raisePending = 0;
                RaiseRock(i);
            }
        } else if (!RockClear(i) && g_st.opts->difficulty > 0) {
            rock->raisePending = 1;
        }
    }
    if (rock->state != rock->want && !rock->animating) {
        if (rock->want == 1) {
            rock->state = 1;
            rock->animating = 1;
            g_api->HideObject(rock->obj, -1);
            g_api->ObjStopAnim(rock->obj);
            g_api->ObjStartAnim(rock->obj, 2, 0x14, 0, 0, 0, -1, RockAnimDone, 0, 0, 0, 0, 1);
        } else if (rock->want == 0) {
            rock->state = 0;
            rock->raisePending = 0;
            rock->animating = 1;
            g_api->ShowObject(rock->obj, -1);
            // dropped: score it and schedule the re-raise
            g_api->ObjStartAnim(rock->obj, 1, 0x14, 0, 0, 0, -1, RockAnimDone, 0, 0, 0, 0, 1);
            g_api->AddScore(25000);
            g_api->PlaySound(0xc1f, 0, 100, 0, 0, -1);
            g_disp->Message(4, 0x4f14, 0, 0x4e3e, 25000, 0, 0, 1, 0, 0, 0x48);
            if (rock->raiseTimer)
                g_api->KillTimer(rock->raiseTimer);
            float secs = kDiffTime[g_st.opts->difficulty] * 20.0f;
            rock->raiseTimer = g_api->SetTimerArg(secs, RockTimeout, i);
        }
    }
}

// True if no car is close to target i (within 1950 units; cars more than 1300 below it in y are ignored).
// FUNCTION: TBL6A 0x10001310
bool RockClear(int i)
{
    for (int k = 0; k < 12; k++) {
        Vec3 cp = g_cars[k].pos;
        Rock* rock = GetRock(i);
        Vec3 tp = rock->pos;
        if (cp.y + 1300.0f > tp.y) {
            if (Length(rock->pos - cp) < 1950.0f)
                return false;
        }
    }
    return true;
}

// Clears the cars, fills in each path segment's length and sets all targets up at
// their table object positions (z forced to 380).
// DECOMP: the position goes through a named Vec3 (all three loads before the stores).
// FUNCTION: TBL6A 0x100013e0
void InitCars()
{
    memset(g_cars, 0, sizeof(g_cars));
    for (int k = 0; k < 8; k++) {
        PathDef* p = &g_paths[k];
        float total = 0.0f;     // computed but never used
        for (int j = 0; j < p->count - 1; j++) {
            PathPt* pt = &p->pts[j];
            pt->len = Length(pt->pos - pt[1].pos);
            total += pt->len;
        }
    }
    for (int i = 1; i <= 15; i++) {
        Rock* rock = GetRock(i);
        rock->obj = i + 4;
        rock->want = 1;
        rock->state = 1;
        rock->raisePending = 0;
        rock->animating = 0;
        Vec3 p = (TBL_OBJ(i + 4)->*g_api->GetObjectPos)();
        rock->pos = p;
        rock->pos.z = 380.0f;
    }
}

// Timer callback: start a car on track 0 or 1 (-1 = random) in the first free slot.
// FUNCTION: TBL6A 0x10001500
void SpawnCar(int track)
{
    if (track < 0)
        track = g_api->RandUnsigned(2);
    for (int k = 0; k < 12; k++) {
        Car* c = &g_cars[k];
        if (!c->active) {
            memset(c, 0, sizeof(Car));
            c->track = track;
            c->active = 1;
            c->segPos = 0;
            c->path = &g_paths[track ? 4 : 0];
            c->speed = (float)g_api->RandUnsigned(10) * 0.05f + 1.5f;    // 1.5 .. 1.95
            c->clockStep = (float)g_api->RandUnsigned(10) * 0.025f + 0.75f;
            c->lastHit = 1.0;
            float rem;
            c->Advance(0, &rem);    // place it at the path start
            if (g_st.carCount++ != 0)
                g_api->QueueMusic(0x30, 0, -1);
            return;
        }
    }
}

// True if car k must hold back this frame: a raised target within 1300 units, or a
// car ahead of it (lower y, ties broken by index) within 2000.
// FUNCTION: TBL6A 0x10001600
bool CarNearSomething(int k)
{
    Car* c = &g_cars[k];
    for (int i = 1; i <= 15; i++) {
        Rock* rock = GetRock(i);
        if (rock->state != 0 && Length(rock->pos - c->pos) < 1300.0f)
            return true;
    }
    for (int j = 0; j < 12; j++) {
        if (j != k && g_cars[j].active) {
            if (g_cars[j].pos.y < c->pos.y || (g_cars[j].pos.y == c->pos.y && j > k)) {
                if (Length(g_cars[j].pos - c->pos) < 2000.0f)
                    return true;
            }
        }
    }
    return false;
}

// Moves the car delta units along its path. Returns false at the end of the path, with
// the distance left over in *rem so the next path can continue from it.
// FUNCTION: TBL6A 0x10001770
// EQUIV-CHECKED: same instructions; pop ebp/ebx issued before the trailing FP ops with esp offsets adjusted (A1). Revisit at the end.
bool Car::Advance(float delta, float* rem)
{
    segPos += delta;
    int n = path->count - 1;
    PathPt* pts = path->pts;
    PathPt* p = pts;
    int dist = segPos;      // whole units
    for (int i = 0; i < n; i++, p++) {
        if (dist <= p->len) {
            float f = dist / p->len;
            Vec3 seg = p[1].pos - p->pos;
            prevPos = pos;
            pos = p->pos + seg * f;
            *rem = 0;
            return true;
        }
        dist = dist - p->len;
    }
    pos = pts[n].pos;
    *rem = dist;
    return false;
}

// Car hit a ball: bounce it straight back (0.75 s lockout), score 10, and maybe schedule
// one down target that is not in the car's way to come back up (20%..100% odds per pass).
// FUNCTION: TBL6A 0x100018e0
void Car::HitBall(PBBall* ball)
{
    float now = g_api->GetTime();
    if (now >= lastHit) {
        lastHit = now + 0.75f;
        ball->vel = ball->vel * -1.0f;
        g_api->PlaySound(0xc1e, 0, 100, 0, 0, -1);
        g_api->AddScore(10);
        g_disp->Message4(5, 0x4f15, 1, 0);
        int count = 0;
        for (int chance = 20; chance < 120; chance += 20) {
            for (int i = 1; i <= 15; i++) {
                if (count < 1 && RockState(i) == 0 && g_api->RandUnsigned(100) < chance && Blocked(i)) {
                    RockTimeout(i);
                    count++;
                }
            }
        }
    }
}

// Returns false if the target lies in the box ahead of the car (6500 units in the
// direction of travel, 1950 to the sides and behind); only x/y are tested.
// DECOMP: the three-way chain per axis (lo written in every arm) is what puts lo/hi in the
// original's stack slots; a `?:` for hi with one shared lo store swaps them.
// FUNCTION: TBL6A 0x10001a10
bool Car::Blocked(int rock)
{
    Vec3 d = pos - prevPos;
    Vec3 hi, lo;
    if (d.x < 0.0f) {
        hi.x = pos.x + 1950.0f;
        lo.x = pos.x - 6500.0f;
    } else if (d.x > 0.0f) {
        hi.x = pos.x + 6500.0f;
        lo.x = pos.x - 1950.0f;
    } else {
        hi.x = pos.x + 1950.0f;
        lo.x = pos.x - 1950.0f;
    }
    if (d.y < 0.0f) {
        hi.y = pos.y + 1950.0f;
        lo.y = pos.y - 6500.0f;
    } else if (d.y > 0.0f) {
        hi.y = pos.y + 6500.0f;
        lo.y = pos.y - 1950.0f;
    } else {
        hi.y = pos.y + 1950.0f;
        lo.y = pos.y - 1950.0f;
    }
    Vec3* tp = &GetRock(rock)->pos;
    if (tp->x >= lo.x && tp->x <= hi.x && tp->y >= lo.y && tp->y <= hi.y)
        return false;
    return true;
}

// Per-frame car update: hits nearby balls, advances along the path and at a path end
// picks the next one. Path types: 0/4 = start of track 0/1, 1,2 / 5,6 = alternative
// middles, 3/7 = finish (car scores 125000 and respawns 1-3 s later). The middle
// path is chosen by which targets are down.
// FUNCTION: TBL6A 0x10001b60
void Car::Update()
{
    if (!active)
        return;
    float step = speed * 25.0f;
    clock += clockStep;
    for (int i = 0; i < 16; i++) {
        PBBall* b = g_api->GetBall(i);
        if (b->active && Length(b->pos - pos) < 1000.0f)
            HitBall(b);
    }
    float rem;
    while (1) {
        if (Advance(step, &rem)) {
            moving = 1;
            return;
        }
        int next;
        bool a, b;
        switch (path->type) {
        case 0:
            a = !RockState(14) && !RockState(11) && !RockState(10);
            b = RockState(12) == 0;
            if (a && !b)
                next = 1;
            else if (a && b || !a && !b)
                next = g_api->RandUnsigned(2) ? 1 : 2;
            else
                next = 2;
            break;
        case 4:
            a = !RockState(15) && !RockState(11) && !RockState(10);
            b = RockState(13) == 0;
            if (a && !b)
                next = 5;
            else if (a && b || !a && !b)
                next = g_api->RandUnsigned(2) ? 5 : 6;
            else
                next = 6;
            break;
        case 1:
        case 2:
            next = 3;
            break;
        case 5:
        case 6:
            next = 7;
            break;
        case 3:
        case 7:
            active = 0;
            g_st.carsDone++;
            g_api->SetTimerArg((float)(g_api->RandUnsigned(3) + 1), SpawnCar, track);
            g_api->PlaySound(0xc21, 0, 100, 0, 0, -1);
            g_api->QueueMusic(g_api->RandUnsigned(2) ? 0x2e : 0x2f, 0, -1);
            g_api->AddScore(125000);
            g_disp->Message5(5, 0x4f16, 125000, 2, 0x12);
            // fall through: 8 = no next path
        default:
            next = 8;
            break;
        }
        if (next >= 8)
            break;
        path = &g_paths[next];
        segPos = 0;
        if (moving)
            step = rem;
        else
            step = 0;
    }
    moving = 0;
}

// Ball-lock (ball saver) period over.
// FUNCTION: TBL6A 0x10001e70
void LockTimeout()
{
    g_st.lockTimer = 0;
    g_api->LampStop(0);
}

// Kick out the ball in the plunger lane (random strength 70..89).
// FUNCTION: TBL6A 0x10001e90
void KickBall()
{
    PBBall* obj = g_api->GetPlungerBall();
    if (obj) {
        float v = (float)(g_api->RandUnsigned(20) + 70);
        g_api->PutOnWire(obj, 0x22, v, 6.0f);
    }
}

// FUNCTION: TBL6A 0x10001ef0
void LockStart()
{
    if (!g_st.lockTimer)
        g_st.lockTimer = g_api->SetTimer((float)(g_st.opts->timeScale * 2), LockTimeout);
    KickBall();
}

// Cars that must finish to win, per difficulty.
static const int kDiffCars[5] = {0, 0, 1, 2, 3};
// Sound ids this table uses (0-terminated), handed to the game's sound loader.
static const int kSounds[] = {3100, 3101, 3102, 3103, 3104, 3105, 3106, 3107, 3108, 3109, 0};

// Ends the mini-table and switches back to TBL6MAIN with the win flag;
// retries every 2 s while f140() reports the game busy.
// FUNCTION: TBL6A 0x10001f30
void EndGame()
{
    if (g_api->MusicBusy()) {
        g_api->SetTimer(2.0f, EndGame);
        return;
    }
    int won = g_st.carsDone >= kDiffCars[g_st.opts->difficulty];
    for (int i = 0; i < 10; i++)
        g_api->StopSound(0xc22);
    g_disp->StopMode();
    g_api->EnableServe();
    g_api->SetTable("TBL6MAIN", 1, won);
}

// FUNCTION: TBL6A 0x10001fc0
void TableTilt()
{
    g_st.tilt = 1;
    LockTimeout();
}

// FUNCTION: TBL6A 0x10001fd0
void ResetLocks()
{
    g_st.lockCount = 0;
}

// TblDesc::Start: register the save state, set up the display and timers, raise the
// targets and launch the first car on each track (5 s and 15 s in).
// FUNCTION: TBL6A 0x10001fe0
void TableStart()
{
    g_api->Zero(&g_st, sizeof(g_st));    // state the game saves/restores for us
    g_st.opts = g_api->GetSettings();
    g_api->RaftEvent(2, 0);
    g_api->Blink(0, 300, 0, 1, 0);
    g_api->DisableServe();
    g_api->SetFlippersVisible(1);
    g_api->AwardExtraBall(0, 0);
    g_api->SetTimer(4.0f, LockStart);
    g_api->PlaySound(0xc1c, 0, 100, 0, 0, -1);
    g_api->QueueMusic(0x2d, 0, -1);
    g_api->ShowObject(0x1b, -1);
    g_disp->ResetTimer();
    g_disp->SetTimerFrame(0);
    g_disp->StopMode();
    g_disp->StopMessage(-1);
    g_disp->Interrupt3T(2, 0x4ea9, 0x4eaa, 0, 0x4f64, 0, 0, 0);
    g_st.lampWant[1] = -1;
    g_st.lampWant[0] = -1;
    if (g_st.opts->level >= 10) {
        g_api->StartAnim(4, 2, 0x14, -1, 0x200000, 0, -1);
        g_api->StartAnim(4, 3, 0x14, -1, 0x200000, 0, -1);
        g_api->StartAnim(4, 4, 0x14, -1, 0x200000, 0, -1);
        g_api->StartAnim(4, 5, 0x14, -1, 0x200000, 0, -1);
    }
    InitCars();
    int r = g_api->RandUnsigned(2);
    g_api->SetTimerArg(5.0f, SpawnCar, r);
    g_api->SetTimerArg(15.0f, SpawnCar, r == 0);
}

// FUNCTION: TBL6A 0x100021f0
void TableEnd()
{
    if (g_api)
        g_api->RaftEvent(1, 0);
}

// FUNCTION: TBL6A 0x10002210
void TableSounds(int arg)
{
    g_api->LoadSounds(kSounds, arg);
}

// FUNCTION: TBL6A 0x10002230
int TableQuery()
{
    return 0;
}

struct ScrRect {
    int x, y, w, h;
    ScrRect(int ax, int ay, int aw, int ah) : x(ax), y(ay), w(aw), h(ah) {}
    ~ScrRect() {}
};

// Two animated overlays (ids 100/101), one per track: the frame (want, -1 = hidden,
// 0..14) runs up while a car is near the end of that track and back down otherwise,
// one step every 3 frames. flag[1] is track 0 (paths 1-3), flag[0] track 1 (paths 5-7).
// While hidden, a ball inside the overlay's screen rect (pixels) forces frame 0.
// FUNCTION: TBL6A 0x10002240
void UpdateLamps()
{
    g_st.carNearEnd[0] = 0;
    g_st.carNearEnd[1] = 0;
    for (int k = 0; k < 12; k++) {
        Car* c = &g_cars[k];
        if (c->active) {
            if (c->path->type == 1 && c->segPos > 14106.0f)
                g_st.carNearEnd[1] = 1;
            if (c->path->type == 2 && c->segPos > 13064.0f)
                g_st.carNearEnd[1] = 1;
            if (c->path->type == 3 && c->segPos < 1750.0f)
                g_st.carNearEnd[1] = 1;
            if (c->path->type == 5 && c->segPos > 13459.0f)
                g_st.carNearEnd[0] = 1;
            if (c->path->type == 6 && c->segPos > 13188.0f)
                g_st.carNearEnd[0] = 1;
            if (c->path->type == 7 && c->segPos < 1750.0f)
                g_st.carNearEnd[0] = 1;
        }
    }
    for (int j = 0; j < 2; j++) {
        // Lamp ids are 100 + j; the per-lamp state is indexed through the id (id - 100), which
        // decides the latch order of the strength-reduced pointers (want, id, rects).
        int id = j + 100;
        int& want = g_st.lampWant[id - 100];
        int& tick = g_st.lampTick[id - 100];
        int cur = g_st.lampFrame[id - 100];
        if (cur >= 0) {
            g_api->DrawFrame(1, id, cur, 0x10, -1, 0, 0);
            g_st.lampFrame[id - 100] = -1;
        }
        if (want < 0) {
            if (cur >= 0)
                g_api->DrawFrame(1, id, 0x10, 0x84, 1, 0, 0);
        }
        if (want >= 0) {
            if (cur < 0)
                g_api->DrawFrame(1, id, 0x11, 0x84, 1, 0, 0);
        }
        if (want >= 0) {
            g_api->DrawFrame(1, id, want, 0, 100, 0, 0);
            g_st.lampFrame[id - 100] = want;
        }
        if (want < 0) {
            static ScrRect rects[2] = {
                ScrRect(208, 311, 132, 160),
                ScrRect(550, 340, 138, 128),
            };
            bool hit = false;
            for (int i = 0; i < 16; i++) {
                PBBall* b = g_api->GetBall(i);
                if (b->active) {
                    int cx = b->scrW / 2 + b->scrX;
                    int cy = b->scrH / 2 + b->scrY;
                    if (cx > rects[j].x && cx < rects[j].x + rects[j].w &&
                        cy > rects[j].y && cy < rects[j].y + rects[j].h)
                        hit = true;
                }
            }
            if (hit)
                g_api->DrawFrame(1, id, 0, 0, 100, 0, 0);
        }
        if (++tick > 2) {
            tick = 0;
            if (g_st.carNearEnd[j]) {
                if (want == 1)
                    g_api->PlaySound(0xc23, 0, 100, 0, 0, -1);
                if (++want >= 15)
                    want = 14;
            } else {
                if (want == 14)
                    g_api->PlaySound(0xc24, 0, 100, 0, 0, -1);
                if (--want < -1)
                    want = -1;
            }
        }
    }
}

// DECOMP: compiler-generated for UpdateLamps' function-static rects[2]: $E8 is the atexit
// destructor (eh vector destructor iterator over the 2 rects), followed by ~ScrRect.
// FUNCTION: TBL6A 0x100025a0
// SYMBOL: _$E8

// FUNCTION: TBL6A 0x100025c0
// SYMBOL: ??1ScrRect@@QAE@XZ

// TblDesc::Update, once per frame. A car that would end up blocked is put back where
// it was (only its clock and hit lockout keep the new values).
// FUNCTION: TBL6A 0x100025d0
void TableUpdate()
{
    if (g_api->IsSoundPlaying(0xc22) == 0)        // restart looping sound 0xc22 if it stopped
        g_api->PlaySound(0xc22, 0, 100, 1, 0, -1);
    for (int k = 0; k < 12; k++) {
        if (g_cars[k].active) {
            Car save = g_cars[k];
            g_cars[k].Update();
            if (g_cars[k].active && CarNearSomething(k)) {
                Car now = g_cars[k];
                g_cars[k] = save;
                Car* c = &g_cars[k];
                c->clock = now.clock;
                c->lastHit = now.lastHit;
            }
            g_api->RaftEvent(0, &g_cars[k]);
        }
    }
    for (int i = 1; i <= 15; i++)
        UpdateRock(i);
    UpdateLamps();
}

// Exported collision handlers; the game calls them with the colliding ball.
// FUNCTION: TBL6A 0x100026c0
extern "C" void Collide_Balltrap(PBBall* ball)
{
    g_api->SetPosition(ball, 5400.0f, 5500.0f, 380.0f);
    g_api->SetVelocity(ball, 0.0f, 0.0f, 0.0f);
}

// Ball drained. During ball lock it is replaced from the plunger; on tilt, if both f7c()
// counts are 0 the ball is just removed (game flag28 set); otherwise the table ends after 1 s.
// FUNCTION: TBL6A 0x10002700
extern "C" void Collide_Ballout(PBBall* ball)
{
    g_api->PlaySound(0xbc4, 0, 100, 0, 0, -1);
    if (g_st.lockTimer && ++g_st.lockCount > g_st.opts->lockLimit)
        LockTimeout();
    if (!g_st.tilt) {
        if (g_st.lockTimer) {
            ball->active = 0;
            KickBall();
            g_api->QueueMusic(0x5b, 1, -1);
            return;
        }
    } else {
        TblPair* p = g_api->GetCurPlayer();
        if (p->b == 0 && p->a == 0) {
            ball->active = 0;
            g_api->GetGame()->flag28 = 1;
            return;
        }
    }
    g_disp->StopMessage(-1);
    g_disp->Interrupt1(5, 0x4f18, 0, 0);
    g_api->PlaySound(0xc1d, 0, 100, 0, 0, -1);
    g_api->SetTimer(1.0f, EndGame);
    g_api->DisableServe();
    g_api->SetBallTimer(ball, 100.0f);
    g_api->SetBallTimer2(ball, 100.0f);
}

// FUNCTION: TBL6A 0x10002830
extern "C" void Collide_Rock_(PBBall* ball)
{
    DropRock(ObjToRock(ball->hitObj));
}

int g_lastWall;
double g_lastWallTime;
char g_cheatMsg[8];

// Wall hit sound, at most once per 2 s per wall; object 0x1f is silent.
// FUNCTION: TBL6A 0x10002850
extern "C" void Collide_Wall_(PBBall* ball)
{
    if (ball->hitObj != 0x1f) {
        double now = g_api->GetTime();
        if (ball->hitObj != g_lastWall || now > (float)g_lastWallTime + 2.0f) {
            g_lastWall = ball->hitObj;
            g_lastWallTime = now;
            g_api->PlaySound(0xc20, 0, 100, 0, 0, -1);
        }
    }
}

// TblDesc::Cheat. Returns 3 if code matched (*str set when cheats are enabled), else 0.
// First code: 180 s ball lock; second: drop every rock.
// FUNCTION: TBL6A 0x100028c0
int TableCheat(const char* code, int sound, int msgId, char** str)
{
    char on = g_api->GetGame()->cheatsOn;
    if (CheatMatch(code, "I1MaA5BCO0z^o#")) {
        if (on)
            *str = g_cheatMsg;
        if (g_st.lockTimer)
            g_api->KillTimer(g_st.lockTimer);
        g_st.lockTimer = g_api->SetTimer(180.0f, LockTimeout);
        return 3;
    }
    if (CheatMatch(code, "TxI1TxAFnRI1CX")) {
        if (on)
            *str = g_cheatMsg;
        for (int i = 1; i <= 15; i++)
            DropRock(i);
        return 3;
    }
    return 0;
}

TblDesc g_desc;

// Exported entry the game calls first: keep the API table and return our descriptor.
// FUNCTION: TBL6A 0x10002970
extern "C" void InitTable(TblApi* api, TblDesc** out)
{
    g_api = api;
    g_disp = api->GetScoreBoard();
    g_desc.tableNum = 2;
    g_desc.animCycle = 2;
    g_desc.numLights = 1;
    g_desc.numAmbients = 0;
    g_desc.reserved10 = 0;
    g_desc.plungerSound = 0xc1c;
    g_desc.launchSound = 0xc1c;
    g_desc.launchMin = 10.0f;
    g_desc.launchMax = 10.0f;
    g_desc.Start = TableStart;
    g_desc.NewBall = ResetLocks;
    g_desc.FlipperKey = 0;
    g_desc.Save = 0;
    g_desc.Tilt = TableTilt;
    g_desc.Update = TableUpdate;
    g_desc.Sounds = TableSounds;
    g_desc.End = TableEnd;
    g_desc.Query = TableQuery;
    g_desc.BallStuck = 0;
    g_desc.reserved50 = 0;
    g_desc.Cheat = TableCheat;
    g_desc.music = 0xfa7;
    g_desc.maxSavedBalls = 3;
    g_desc.extraBallSound = 0;
    g_desc.extraBallLamp = -1;
    g_desc.extraBallMusic = 0;
    g_desc.revision = 8;
    *out = &g_desc;
}
