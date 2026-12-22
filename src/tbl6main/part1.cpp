// Tbl6Main.dll, first half: the main Thrillride table. The game loads the DLL and calls the
// exported InitTable, which hands us the TblApi callback table and gets back g_desc (the table's
// callbacks: init, per-frame update, save, cheat codes, ...). Everything else is reached through
// the exported Collide_<name> handlers (one per named collision object in the table file) and
// through timer/blink/anim callbacks. All per-game state lives in g_ts (see tbl6main.h) so the
// game can save/restore it in one block when we switch to the Tbl6A/Tbl6B sub-tables.
//
// g_ts.flags bits used here: 1..10 and 12..17 are "a mode is running" (see Fn10006000);
// 6..10 are the five thrill-zone rides (zones 10..14); 11 = light the zone ride as soon as
// nothing else runs; 13/15 block several extras. Lamp and object ids are the table file's numbering.
#include <ctype.h>
#include <math.h>
#include <string.h>
#include "tbl6main.h"

TblApi* g_api;
GameObj* g_obj;
TableDesc g_desc; // 0x100187d0

unsigned int g_counter7c8; // 0x100187c8
extern const int g_tbl1556c[];  // 0x1001556c
extern const char g_data15560[]; // 0x10015560
extern const int g_tbl151e8[];  // 0x100151e8
extern const char g_data1510c[]; // 0x1001510c
extern Box g_box15498[4];        // 0x10015498
struct TrapAward { int msg, score, weight; };
extern TrapAward g_trapAwards[50];  // 0x10015240
extern const unsigned int g_15230[];  // 0x10015230 mystery thresholds [3]
typedef bool (*InBoxBool)(Box* b, PBBall* ball); // DECOMP: callers test al

// Returns v rescaled to length len (zero vector stays zero).
// FUNCTION: TBL6MAIN 0x10001000
Vec3 ScaleTo(Vec3 v, float len)
{
    Vec3 r;
    float m = (float)sqrt(v.x * v.x + v.y * v.y + v.z * v.z);
    if (m == 0.0f) {
        r.z = 0.0f;
        r.y = 0.0f;
        r.x = 0.0f;
    } else {
        r.x = v.x * len / m;
        r.y = v.y * len / m;
        r.z = v.z * len / m;
    }
    return r;
}

// True if all n bytes at p equal c.
// FUNCTION: TBL6MAIN 0x100010a0
bool AllEqual(const char* p, int n, char c)
{
    while (n > 0) {
        if (*p != c)
            return false;
        n--;
        p++;
    }
    return true;
}

// Ball position inside the axis-aligned box (inclusive)?
// FUNCTION: TBL6MAIN 0x100010c0
int InBox(Box* b, PBBall* ball)
{
    float* p = &ball->px;
    if (p[0] >= b->lo.x && p[0] <= b->hi.x &&
        p[1] >= b->lo.y && p[1] <= b->hi.y &&
        p[2] >= b->lo.z && p[2] <= b->hi.z)
        return 1;
    return 0;
}

// Case-insensitive compare of a against every other char of w (w[0], w[2], ...). The cheat
// codes below are stored padded with junk chars in between so they don't show up in a hex dump.
// FUNCTION: TBL6MAIN 0x10001120
bool StrEqWide(const char* a, const char* w)
{
    int n = strlen(a);
    if (n != (int)strlen(w) / 2)
        return false;
    while (n > 0) {
        if (toupper(*a) != toupper(*w))
            return false;
        n--;
        a++;
        w += 2;
    }
    return true;
}

// (Re)start the timer in *timer; secs <= 0 just kills it.
// FUNCTION: TBL6MAIN 0x10001190
void SetTimer(int* timer, float secs, TimerCb cb)
{
    if (*timer)
        g_api->KillTimer(*timer);
    *timer = 0;
    if (secs > 0.0f)
        *timer = g_api->CreateTimer(secs, cb);
}

// FUNCTION: TBL6MAIN 0x100011e0
int GetPlayer144()
{
    return *(int*)(g_api->GetPlayer() + 0x144);
}

// FUNCTION: TBL6MAIN 0x100011f0
void Timer340Done()
{
    g_ts.timer340 = 0;
    g_api->Fn168(0);
}

// Blink callback: lamp blink period follows the time left on timer340 (50..250).
// FUNCTION: TBL6MAIN 0x10001210
int Blink340Period()
{
    int v = 0;
    if (g_ts.timer340)
        v = g_api->TimerLeft(g_ts.timer340);
    v *= 50;
    return ClampInt(v, 50, 250);
}

// Start (or extend) timer340 and blink lamp 0 while it runs; ignored while flag33c is set.
// FUNCTION: TBL6MAIN 0x10001250
void StartTimer340(float secs)
{
    if (g_ts.timer340) {
        if ((float)g_api->TimerLeft(g_ts.timer340) >= secs)
            return;
        g_api->KillTimer(g_ts.timer340);
        g_ts.timer340 = 0;
    }
    if (!g_ts.flag33c) {
        g_api->Blink(0, 100, 0, 1, Blink340Period);
        g_ts.timer340 = g_api->CreateTimer(secs, Timer340Done);
        g_ts.val348 = 0;
    }
}

// End of the 5 s jackpot window opened in Fn100021b0 (lamps 0x36/0x39); val370 is its timer.
// FUNCTION: TBL6MAIN 0x100012e0
void Stop370()
{
    if (g_ts.val370) {
        g_ts.val370 = 0;
        g_api->Fn168(0x39);
        g_api->Fn168(0x36);
        g_api->Fn174(0x39, 0);
        g_api->Fn174(0x36, 0);
    }
}

// FUNCTION: TBL6MAIN 0x10001340
int Blink370Period()
{
    int v = 0;
    if (g_ts.val370)
        v = g_api->TimerLeft(g_ts.val370);
    v *= 50;
    return ClampInt(v, 50, 250);
}

// Timer callbacks that close short "combo" windows (v35c..v36c hold the timer handles).
// FUNCTION: TBL6MAIN 0x10001380
void Clear35c()
{
    g_ts.v35c = 0;
}

// FUNCTION: TBL6MAIN 0x10001390
void Clear360()
{
    g_ts.v360 = 0;
}

// FUNCTION: TBL6MAIN 0x100013a0
void Clear364()
{
    g_ts.v364 = 0;
}

// FUNCTION: TBL6MAIN 0x100013b0
void Clear368()
{
    g_ts.v368 = 0;
}

// FUNCTION: TBL6MAIN 0x100013c0
void Clear36c()
{
    g_ts.v36c = 0;
}

// Single-ball play? The orbit/ramp combo awards are only given then.
// FUNCTION: TBL6MAIN 0x100013d0
bool FewBalls()
{
    return g_api->NumBalls() <= 1;
}

// AnimCb for the gate animations started in UpdateGates.
// FUNCTION: TBL6MAIN 0x100013f0
bool GateAnimDone(int a, char* obj)
{
    if (a == 0)
        g_api->Fnfc(*(int*)(obj + 0x34));
    return true;
}

// FUNCTION: TBL6MAIN 0x10001420
bool CheckInPlay()
{
    bool r = g_api->IsBallInPlay();
    if (!r) {
        g_ts.flag765 = r;
        return false;
    }
    return true;
}

// Random roll against the player setting at obj338[0x44/4] (a percentage, 0..99).
// FUNCTION: TBL6MAIN 0x10001440
bool CheckValue()
{
    if (!g_api->IsBallInPlay())
        return false;
    return g_api->Random(0, 0x63, 3) < g_ts.obj338[0x44 / 4];
}

// FUNCTION: TBL6MAIN 0x10001480
void PlayStateSound()
{
    switch (g_api->GetState(4)) {
    case 0:
        g_api->PlaySound13c(0x2a, 0, -1);
        return;
    case 1:
        g_api->PlaySound13c(0x3d, 0, -1);
        return;
    case 2:
        g_api->PlaySound13c(0x3e, 0, -1);
        return;
    case 3:
        g_api->PlaySound13c(0x3f, 0, -1);
        return;
    }
}

// Fn148(0xfab) while flag 13 or 15 is running, else Fn148(0xfa1) (same id as g_desc.v54).
// FUNCTION: TBL6MAIN 0x10001500
void Do148()
{
    bool b = TestFlag(13) || TestFlag(15);
    if (b)
        g_api->Fn148(0xfab);
    else
        g_api->Fn148(0xfa1);
}

// Switch to the Tbl6A / Tbl6B sub-table. Our state is saved first so Fn10002370 can reload it
// when we come back. If Fn140 says the game is busy, retry in 2 s.
// FUNCTION: TBL6MAIN 0x10001540
void GoTableA()
{
    g_ts.flag32c = 1;
    if (g_api->Fn140()) {
        g_api->Fn5c(0, 10.0f);
        g_api->Fn60(0, 10.0f);
        g_api->CreateTimer(2.0f, GoTableA);
        return;
    }
    SaveTableState();
    LoadSub("Tbl6A");
    g_obj->v60();
    g_obj->v5c(-1);
    g_api->Fnc8();
    g_api->SwitchTable("TBL6A", 2, 0);
}

// FUNCTION: TBL6MAIN 0x100015e0
void GoTableB()
{
    g_ts.flag32c = 1;
    if (g_api->Fn140()) {
        g_api->Fn5c(0, 10.0f);
        g_api->Fn60(0, 10.0f);
        g_api->CreateTimer(2.0f, GoTableB);
        return;
    }
    SaveTableState();
    LoadSub("Tbl6B");
    g_obj->v60();
    g_obj->v5c(-1);
    g_api->Fnc8();
    g_api->SwitchTable("TBL6B", 2, 0);
}

// Two gauges on display 3 (SetDigit slots 2 and 3), stepped one unit per call towards their
// target (only every 6th call unless force). Slot 2: score49c (score4a0 while flag 12 is on),
// clamped 0..99, in half steps. Slot 3: val4b0/5 clamped 0..19. disp4b4/disp4b8 = shown values.
// FUNCTION: TBL6MAIN 0x10001680
void UpdateDisplay(bool force)
{
    if (g_counter7c8++ % 6 == 0 || force) {
        int a2 = (g_ts.score49c < 0 ? 0 : (g_ts.score49c > 99 ? 99 : g_ts.score49c)) * 2;
        int r = (int)(g_ts.val4b0 * 0.2f);
        int b = r < 0 ? 0 : (r > 19 ? 19 : r);
        if (TestFlag(12))
            a2 = (g_ts.score4a0 < 0 ? 0 : (g_ts.score4a0 > 99 ? 99 : g_ts.score4a0)) * 2;
        if (force) {
            g_ts.disp4b4 = a2 - 1;
            g_ts.disp4b8 = b - 1;
        }
        if (a2 != g_ts.disp4b4) {
            g_ts.disp4b4 += a2 > g_ts.disp4b4 ? 1 : -1;
            int v = g_ts.disp4b4;
            g_api->SetDigit(3, 2, v / 20 * 2 + 1, 0x84, -1, 0, 0);
            g_api->SetDigit(3, 2, v % 20 + 0x16, 0x84, -1, 0, 0);
        }
        if (b != g_ts.disp4b8) {
            g_ts.disp4b8 += b > g_ts.disp4b8 ? 1 : -1;
            g_api->SetDigit(3, 3, g_ts.disp4b8, 0x84, -1, 0, 0);
        }
    }
}


// FUNCTION: TBL6MAIN 0x100017f0
void Fn100017f0()
{
    if (CheckInPlay()) {
        g_ts.flag765 = 1;
        g_obj->v58(5, 0x4e6a, 2, 0);
        g_api->Fn130(0xe14, 0, 100, 0, 0, -1);
        Fn10001890();
    }
}

// FUNCTION: TBL6MAIN 0x10001840
void SetLamp(int id, char on)
{
    if (on)
        g_api->LampOn(id, -1);
    else
        g_api->LampOff(id, -1);
}

// FUNCTION: TBL6MAIN 0x10001870
void Fn10001870()
{
    SetLamp(0x3a, Fn10006110() | g_ts.flag765);
}

// Refresh every playfield lamp from g_ts: 9..14 letters, 0x13..0x16 lane/gate lamps,
// 0x17..0x25 the 15 target lamps (0x26 repeats target 4), plus the blinking current zone (blink6b4) and ride (blink34c).
// FUNCTION: TBL6MAIN 0x10001890
void Fn10001890()
{
    int i;
    CheckInPlay();
    SetLamp(2, g_ts.flag765);
    Fn10001870();
    for (i = 9; i < 15; i++)
        SetLamp(i, g_ts.letters[i - 9]);
    for (i = 0x13; i < 0x17; i++)
        SetLamp(i, g_ts.lamps7b8[i - 0x13]);
    for (i = 0x17; i < 0x26; i++) {
        g_api->Fn168(i);
        SetLamp(i, g_ts.lamps76e[i - 0x17]);
    }
    SetLamp(0x26, g_ts.lamps76e[0x1b - 0x17]);
    if (g_ts.blink6b4 >= 0)
        g_api->Blink(g_ts.blink6b4 + 0x17, 300, 0, 1, 0);
    if (g_ts.blink34c >= 0)
        g_api->Blink(g_ts.blink34c + 0x1c, 300, 0, 1, 0);
}

// Light letter i (lamp 9+i) and show the letters message with the lit-letter bitmask.
// FUNCTION: TBL6MAIN 0x10001960
void LightLetter(int i, int, bool)
{
    if (!g_ts.letters[i]) {
        g_ts.letters[i] = 1;
        g_api->LampOn(i + 9, -1);
        g_api->Blink(i + 9, 100, 5000, 1, 0);
        g_api->Fn130(0xd45, 0, 100, 0, 0, -1);
        unsigned int mask = 1 << (i + 8);
        for (int k = 0; k < 6; k++) {
            if (g_ts.letters[k])
                mask |= 1 << k;
        }
        g_obj->v4c(6, i + 0x4e97, 0, 0, mask, 0, 2, 0);
    }
}

// Mark target lamp i; completing 5..9, 10..14 or all 15 lights letters 2, 1 and 0
// (all 15 also resets the bank).
// FUNCTION: TBL6MAIN 0x10001a10
void HitTarget(int i)
{
    g_ts.lamps76e[i] = 1;
    if (AllEqual(&g_ts.lamps76e[5], 5, 1))
        LightLetter(2, 0, true);
    if (AllEqual(&g_ts.lamps76e[10], 5, 1))
        LightLetter(1, 0, true);
    if (AllEqual(g_ts.lamps76e, 15, 1)) {
        LightLetter(0, 0, true);
        memset(g_ts.lamps76e, 0, 15);
    }
    Fn10001890();
}

// Move the ride selector (blink34c, 0..4) by d, skipping rides whose target lamp is lit.
// FUNCTION: TBL6MAIN 0x10001ab0
void CycleBlink34c(int d)
{
    int n = 5;
    int v = g_ts.blink34c;
    do {
        v += d;
        if (v < 0)
            v = 4;
        else if (v >= 5)
            v = 0;
        g_ts.blink34c = v;
    } while (g_ts.lamps76e[5 + v] && n-- > 0);
    Fn10001890();
}

// Pick the next unlit zone 10..14 for cur6b8.
// FUNCTION: TBL6MAIN 0x10001af0
void NextTarget6b8()
{
    if (g_ts.cur6b8 < 10 || g_ts.cur6b8 > 14)
        g_ts.cur6b8 = g_api->Random(10, 14, 2);
    int n = 100;
    do {
        if (++g_ts.cur6b8 > 14)
            g_ts.cur6b8 = 10;
    } while (g_ts.lamps76e[g_ts.cur6b8] && n-- > 0);
}

// FUNCTION: TBL6MAIN 0x10001b50
void BlinkLamps3to8()
{
    for (int j = 0; j < 6; j++) {
        g_api->LampOff(j + 3, -1);
        g_api->Blink(j + 3, 0x113 + j * 5, 0, 1, 0);
    }
}

// m = 1 lights the thrill-zone ride (flag767, lamps 0x31/0x32), m = 0 unlights it.
// FUNCTION: TBL6MAIN 0x10001b90
void SetMode(int m)
{
    switch (m) {
    case 0: {
        bool r = Fn1000ba70();
        if (!r) {
            g_ts.flag767 = r;
            ClearFlag(11);
            g_api->Fn38(0x1c, -1);
            g_api->Fn3c(0x1b, -1);
            g_api->LampOff(0x31, -1);
            g_api->LampOff(0x32, -1);
            g_api->Fn168(0x31);
            g_api->Fn168(0x32);
        }
        break;
    }
    case 1:
        ClearFlag(11);
        g_ts.flag767 = 1;
        g_api->Fn3c(0x1c, -1);
        g_api->Fn38(0x1b, -1);
        if (!TestFlag(15)) {
            g_api->LampOn(0x31, -1);
            g_api->Blink(0x31, 200, 0, 1, 0);
            if (!TestFlag(16)) {
                g_api->LampOn(0x32, -1);
                g_api->Blink(0x32, 200, 0, 1, 0);
            }
            Fn10006250(1);
        }
        break;
    }
}

// FUNCTION: TBL6MAIN 0x10001ce0
void Fn10001ce0()
{
    g_api->Fn10c(1, 0x1f7, 0xc, -1, 0x200000, 0, -1);
    g_api->Fn10c(1, 0x1f9, 0xc, -1, 0x200000, 0, -1);
}

// Common reset when (re)entering this table; name is the sub-table we came from ("" = none).
// FUNCTION: TBL6MAIN 0x10001d30
void LoadSub(const char* name)
{
    g_api->Fn148(0);
    g_ts.disp4b4 = -1;
    g_ts.disp4b8 = -1;
    g_ts.v704 = -1;
    g_ts.v708 = -1;
    Fn10008600(true);
    g_api->Fne4(0, -1);
    if (*name) {
        g_ts.v6a8 = 0;
        Fn100062f0(-1, 0, 1, 0);
        g_ts.v6a0 = 0;
    }
}

static const int s_vals[] = { 0, 80, 40, 120, 20, 60, 100, 140, -1 }; // -1 terminated, stored at obj+0x18

// Second half of entering the table. obj338[0x14c/4] (thresholds 25/50/75) sets how many 1000+i objects to spawn.
// FUNCTION: TBL6MAIN 0x10001da0
void StartTable(const char* name)
{
    if (!*name) {
        NextTarget6b8();
    } else {
        int lvl = g_ts.obj338[0x14c / 4];
        int n;
        if (lvl < 25)
            n = 0;
        else if (lvl < 50)
            n = 1;
        else {
            n = 2;
            if (lvl >= 75)
                n = 4;
        }
        for (int i = 0; s_vals[i] >= 0 && i < n; i++) {
            int h = g_api->Fn10c(4, 1, 0xf, -1, 0, 0x20, i + 1000);
            if (h)
                *(int*)(g_api->GetObj(h) + 0x18) = s_vals[i];
        }
        if (g_ts.obj338[0x14c / 4] > 0x4b)
            g_api->Fn10c(4, 2, 0xf, -1, 0, 0, 0);
    }
    Fn10008600(false);
    UpdateDisplay(true);
    Fn10001890();
    UpdateGates(0);
    Fn10009b90();
    Fn10001ce0();
}

// FUNCTION: TBL6MAIN 0x10001ea0
void InitSub(const char* name)
{
    LoadSub(name);
    g_api->Fndc(name);
    StartTable(name);
}

// Open/close the two gates (objects 10 and 11) from lamps7b8[0] / lamps7b8[3].
// which: 0 = both, 1 = left only, 2 = right only. v704/v708 remember the last state (-1 = unknown).
// FUNCTION: TBL6MAIN 0x10001ed0
void UpdateGates(int which)
{
    if (which <= 0 || which == 1) {
        if (g_ts.lamps7b8[0] && !g_ts.flag33c) {
            g_api->Fn38(10, -1);
            if (g_ts.v704 != 0)
                g_api->Anim(10, 1, 0x3c, 0, 0, 0, 0, GateAnimDone, 0, 0, 0, 0, 1);
            g_ts.v704 = 0;
        } else {
            g_api->Fn3c(10, -1);
            if (g_ts.v704 != 1)
                g_api->Anim(10, 2, 0x3c, 0, 0, 0, 0, GateAnimDone, 0, 0, 0, 0, 1);
            g_ts.v704 = 1;
        }
    }
    if (which <= 0 || which == 2) {
        if (g_ts.lamps7b8[3] && !g_ts.flag33c) {
            g_api->Fn38(11, -1);
            if (g_ts.v708 != 0)
                g_api->Anim(11, 1, 0x3c, 0, 0, 0, 0, GateAnimDone, 0, 0, 0, 0, 1);
            g_ts.v708 = 0;
        } else {
            g_api->Fn3c(11, -1);
            if (g_ts.v708 != 1)
                g_api->Anim(11, 2, 0x3c, 0, 0, 0, 0, GateAnimDone, 0, 0, 0, 0, 1);
            g_ts.v708 = 1;
        }
    }
}

// FUNCTION: TBL6MAIN 0x10002050
void Fn10002050()
{
    g_ts.flag33c = 1;
    Timer340Done();
}

// Per-frame update (TableDesc cb34): run every mode's tick.
// FUNCTION: TBL6MAIN 0x10002060
void TableUpdate()
{
    UpdateDisplay(false);
    Fn1000c1a0();
    Fn1000c8f0();
    Fn1000d580();
    Fn10007060();
    Fn10007510();
    Fn10007a30();
    Fn10007cb0();
    Fn10008480();
    Fn10009950();
    Fn1000a820();
    Fn10009fe0();
    Fn1000b6c0();
    Fn10008af0();
    Fn100090d0();
    Fn10006a90();
    Fn10005640();
}

// TableDesc cb2c. The save key is (player+0x260 value + 1) << 16 | 1000.
// FUNCTION: TBL6MAIN 0x100020c0
void SaveTableState()
{
    char* p = g_api->GetPlayer14();
    g_api->SaveState(&g_ts, sizeof(g_ts), (*(int*)(p + 0x260) + 1) << 16 | 1000);
}

// TableDesc cb44: rotate the four lane lamps (lamps7b8[4..7] -> lamps 0xf..0x12) left/right.
// FUNCTION: TBL6MAIN 0x100020f0
void RotateLanes(int d)
{
    char t;
    if (d < 0) {
        t = g_ts.lamps7b8[4];
        g_ts.lamps7b8[4] = g_ts.lamps7b8[5];
        g_ts.lamps7b8[5] = g_ts.lamps7b8[6];
        g_ts.lamps7b8[6] = g_ts.lamps7b8[7];
        g_ts.lamps7b8[7] = t;
    } else if (d > 0) {
        t = g_ts.lamps7b8[7];
        g_ts.lamps7b8[7] = g_ts.lamps7b8[6];
        g_ts.lamps7b8[6] = g_ts.lamps7b8[5];
        g_ts.lamps7b8[5] = g_ts.lamps7b8[4];
        g_ts.lamps7b8[4] = t;
    }
    for (int i = 0xf; i < 0x13; i++) {
        g_api->LampOff(i, -1);
        if (g_ts.lamps7b8[i - 0xf + 4])
            g_api->LampOn(i, -1);
    }
}

// FUNCTION: TBL6MAIN 0x10002190
void Fn10002190(int a)
{
    g_api->Fn154(g_data1510c, a);
}

// TableDesc cb28 (v358 counts the calls): restart the ball-save timer340 (obj338[0x10] secs),
// open the 5 s 0x36/0x39 jackpot window, and apply the gate setting obj338[0x12].
// FUNCTION: TBL6MAIN 0x100021b0
void Fn100021b0()
{
    g_ts.val348 = 0;
    bool first = g_ts.v358 == 0;
    g_ts.v358++;
    if (g_ts.flag33c)
        g_ts.flag33c = 0;
    if (!g_api->Fn1ac())
        g_api->LampOff(1, -1);
    else
        g_api->LampOn(1, -1);
    if (g_ts.timer340 == 0)
        StartTimer340((float)g_ts.obj338[0x10]);
    if (g_ts.val370 == 0 && !TestFlag(13) && !TestFlag(15)) {
        g_api->Fn174(0x39, 1);
        g_api->Fn174(0x36, 1);
        g_api->Blink(0x39, 100, 0, 1, Blink370Period);
        g_api->Blink(0x36, 100, 0, 1, Blink370Period);
        g_ts.val370 = g_api->CreateTimer(5.0f, Stop370);
    }
    if (g_ts.obj338[0x12] == 1) {
        g_ts.lamps7b8[3] = 1;
        g_ts.lamps7b8[0] = 1;
        UpdateGates(0);
        Fn10001890();
    }
    if (g_ts.obj338[0x12] == 0) {
        if (g_ts.obj338[0x13] == 0) {
            g_ts.lamps7b8[3] = 0;
            g_ts.lamps7b8[0] = 0;
        }
        UpdateGates(0);
        Fn10001890();
    }
    if (!Fn10006000() && !first)
        g_api->PlaySound13c(g_api->GetState(3) + 2, 0, -1);
}

struct FlipperCfg { int d[21]; };  // 0x54 bytes, copied to flipper object +0x118
extern const FlipperCfg g_15164;  // 0x10015164 left flipper settings
extern const FlipperCfg g_151b8;  // 0x100151b8 right flipper settings

struct FlipperObj { char pad[0x118]; FlipperCfg cfg; };

// TableDesc cb24: table init. mode 1 = coming back from a sub-table (reload the saved g_ts and
// clear all timers/sound handles, which are stale; sub 1/2 = returned from Tbl6A/Tbl6B and gets
// that ride's target), mode 2 = fresh start. Then common lamp/flipper setup.
// FUNCTION: TBL6MAIN 0x10002370
void Fn10002370(int mode, int sub)
{
    g_api->Fn70(&g_ts, sizeof(g_ts));
    for (int i = 0x33; i <= 0x3a; i++) {
        g_api->Fn170(i, 2);
        g_api->Fn174(i, 0);
    }
    char* pl = g_api->GetPlayer14();
    g_ts.obj338 = (int*)g_api->GetPlayer();
    if (mode == 1) {
        g_api->Fn78(&g_ts, sizeof(g_ts), (*(int*)(pl + 0x260) + 1) << 16 | 1000);
        int zone = g_ts.blink6b4;
        g_ts.flag32c = 0;
        g_ts.v18330 = 0;
        g_ts.v18334 = 0;
        g_ts.flag33c = 0;
        g_ts.timer340 = 0;
        g_ts.timer344 = 0;
        g_ts.v35c = 0;
        g_ts.v360 = 0;
        g_ts.v364 = 0;
        g_ts.v368 = 0;
        g_ts.v36c = 0;
        g_ts.val370 = 0;
        g_ts.v18394 = 0;
        g_ts.v18398 = 0;
        g_ts.v1839c = 0;
        g_ts.v183a0 = 0;
        g_ts.v183a4 = 0;
        g_ts.v183a8 = 0;
        g_ts.t3d0 = 0;
        g_ts.snd3d8 = 0;
        g_ts.v183f8 = 0;
        g_ts.snd400 = 0;
        g_ts.v18458 = 0;
        g_ts.t18460 = 0;
        g_ts.snd468 = 0;
        g_ts.v18470 = 0;
        g_ts.v184ac = 0;
        g_ts.disp4b4 = 0;
        g_ts.disp4b8 = 0;
        g_ts.v184c0 = 0;
        g_ts.v184c8 = 0;
        g_ts.v184d0 = 0;
        g_ts.v184d4 = 0;
        g_ts.v184d8 = 0;
        g_ts.v18500 = 0;
        g_ts.v18550 = 0;
        g_ts.v6bc = 0;
        g_ts.v6c0 = 0;
        g_ts.v186d8 = 0;
        g_ts.v186dc = 0;
        g_ts.v186ec = 0;
        g_ts.v186f0 = 0;
        g_ts.v186f4 = 0;
        g_ts.lastOrbit = 0;
        g_ts.v718 = 0;
        g_ts.v69c = 0;
        g_ts.v6a0 = 0;
        g_ts.v6a8 = 0;
        g_ts.timer6b0 = 0;
        g_ts.cur6b8 = zone;
        g_ts.blink6b4 = -1;
        if (zone <= 0)
            NextTarget6b8();
        g_api->Fn70(g_ts.v183ac, sizeof(g_ts.v183ac));
        g_api->Fn70(g_ts.v183bc, sizeof(g_ts.v183bc));
        switch (sub) {
        case 1:
            HitTarget(7);
            CycleBlink34c(1);
            break;
        case 2:
            HitTarget(8);
            CycleBlink34c(1);
            break;
        }
    } else if (mode == 2) {
        g_api->LampOff(0, 0x3a);
        if (g_ts.obj338[0x54 / 4] <= 2)
            g_ts.flag766 = 1;
        if (g_ts.obj338[0x48 / 4] >= 1) {
            g_ts.lamps7b8[3] = 1;
            g_ts.lamps7b8[0] = 1;
        }
        if (g_ts.obj338[0x48 / 4] == 2) {
            g_ts.lamps7b8[3] = 1;
            g_ts.lamps7b8[2] = 1;
            g_ts.lamps7b8[1] = 1;
            g_ts.lamps7b8[0] = 1;
        }
        g_ts.score49c = 50;
        g_ts.v183f4 = -1;
        g_ts.cur6b8 = -1;
        g_ts.blink6b4 = -1;
        g_ts.blink34c = g_api->Rand(5);
        NextTarget6b8();
        g_api->PlaySound13c(1, 0, -1);
        g_ts.v1837c = 25000;
    }
    g_api->Fn38(0x3c, -1);
    g_api->Fn38(0x3d, -1);
    g_api->Fn38(0x3e, -1);
    g_api->Fn38(0x33, -1);
    g_api->Fn38(0x32, -1);
    if (g_ts.obj338[0x54 / 4] > 0)
        g_api->Fn38(0x73, -1);
    Fn1000ce60();
    Fn10006410(g_ts.cur6b8, true);
    g_api->Fnc8();
    g_api->Fn18c(0, 0x3a, 0);
    g_api->Fncc(true);
    g_api->Fn1b8(false);
    BlinkLamps3to8();
    Fn10005640();
    SetMode(0);
    CycleBlink34c(1);
    RotateLanes(0);
    g_ts.v704 = -1;
    g_ts.v708 = -1;
    Fn10008600(true);
    Fn10008600(false);
    g_obj->v8c();
    g_obj->v7c(0);
    g_obj->v78(-1);
    g_obj->v80(0);
    g_obj->v60();
    g_obj->v5c(-1);
    if (!g_ts.flag703) {
        g_ts.flag703 = 1;
        g_obj->v4c(5, 0x4e73, 0, 0, 0x4f50, 0, 2, 0);
    }
    g_api->Fn190(3);
    g_api->Fn130(0xcf4, 0, 100, 0, 0, -1);
    UpdateDisplay(true);
    Fn10001890();
    UpdateGates(0);
    Fn10009b90();
    Fn10001ce0();
    if (!g_api->Fn1ac())
        g_api->LampOff(1, -1);
    else
        g_api->LampOn(1, -1);
    char* f2 = g_api->Fn84(2);
    char* f3 = g_api->Fn84(3);
    *(int*)(f2 + 0xf0) = 0;
    *(float*)(f2 + 0xe4) = -42.0f;
    *(float*)(f2 + 0xec) = -42.0f;
    *(int*)(f3 + 0xf0) = 0;
    *(float*)(f3 + 0xe4) = 42.0f;
    *(float*)(f3 + 0xec) = 42.0f;
    g_api->Fn84(2);
    g_api->Fn84(3);
    FlipperObj* f = (FlipperObj*)g_api->Fn84(0);
    f->cfg = g_15164;
    g_api->Fn84(0);
    f = (FlipperObj*)g_api->Fn84(1);
    f->cfg = g_151b8;
    g_api->Fn84(1);
}

// FUNCTION: TBL6MAIN 0x10002910
void Fn10002910()
{
    g_api->Fn130(0xe12, 0, 100, 0, 0, -1);
    g_api->PlaySound13c(5, 0, -1);
}

// Drop target bank A (ids 12..14, two drops each in drops[]); lamps 3..8. While v6ac <= 5 and
// obj338[0x54/4] <= 2 one hit drops both of a pair. All six: 25,000, flag 11, Fn10002ad0(1).
// FUNCTION: TBL6MAIN 0x10002940
extern "C" void Collide_Dropa(PBBall* ball)
{
    int id = ball->id6c;
    int i = id * 2 - 24;
    if (g_ts.drops[i] && g_ts.drops[i + 1]) {
        g_api->AddScore(10);
    } else if (g_ts.v6ac <= 5 && g_ts.obj338[0x54 / 4] <= 2) {
        int lamp = i + 3;
        g_ts.drops[i] = 1;
        g_ts.drops[i + 1] = 1;
        g_api->AddScore(5000);
        g_api->Fn168(lamp);
        g_api->LampOn(lamp, -1);
        lamp++;
        g_api->Fn168(lamp);
        g_api->LampOn(lamp, -1);
    } else {
        i += g_ts.drops[i] != 0;
        int lamp = i + 3;
        g_ts.drops[i] = 1;
        g_api->AddScore(5000);
        g_api->Fn168(lamp);
        g_api->LampOn(lamp, -1);
    }
    g_api->Fn130(0xd3b, 0, 100, 0, 0, -1);
    Fn10008760(id);
    g_api->Fnf0(ball->id6c, 1, 0x1e, 0, g_tbl151e8[id]);
    if (AllEqual(g_ts.drops, 6, 1)) {
        memset(g_ts.drops, 0, 6);
        BlinkLamps3to8();
        SetFlag(11);
        g_ts.v748 = 0;
        g_api->AddScore(25000);
        g_api->Fn130(0xd3c, 0, 100, 0, 0, 800);
        Fn10002ad0(1, true);
    }
}

// Call Fn194 n times and optionally show message 0x4e31 with the Fn1a8() count.
// FUNCTION: TBL6MAIN 0x10002ad0
void Fn10002ad0(int n, bool b)
{
    for (; n > 0; n--)
        g_api->Fn194();
    if (b)
        g_obj->v4c(4, 0x4e31, g_api->Fn1a8(), 0, 0, 0, 1, 0x12);
}

// Drop target bank B (ids 15..17).
// FUNCTION: TBL6MAIN 0x10002b20
extern "C" void Collide_Dropb(PBBall* ball)
{
    int id = ball->id6c;
    char was = g_ts.dropsB[id - 15];
    g_ts.dropsB[id - 15] = 1;
    Fn10008760(id);
    g_api->AddScore(was ? 10 : 5000);
    g_api->Fn130(0xd39, 0, 100, 0, 0, -1);
    g_api->Fnf0(ball->id6c, 1, 0x1e, 0, g_tbl151e8[id]);
    g_ts.score49c -= 5;
    if (g_ts.score49c <= 0)
        g_ts.score49c = 0;
    if (AllEqual(g_ts.dropsB, 3, 1)) {
        if (!g_ts.lamps7b8[1] || !g_ts.lamps7b8[2]) {
            g_obj->v58(5, 0x4e78, 2, 0);
            g_ts.lamps7b8[2] = 1;
            g_ts.lamps7b8[1] = 1;
        }
        g_api->Fn130(0xd3a, 0, 100, 0, 0, 400);
        g_ts.flag701 = 1;
        memset(g_ts.dropsB, 0, 3);
        Fn10002ad0(1, true);
        Fn10001890();
        g_ts.score4a0++;
    }
}

// Orbit award ladder on count v354+add. quiet = only ask "is there an award at this count?"
// (used to find how many more orbits to the next one). Returns true if there is one.
// DECOMP: `r = true;` in every case (not once after the switch) keeps r a bool in bl to the end.
// FUNCTION: TBL6MAIN 0x10002c50
bool CheckAward(bool quiet, int add)
{
    bool r = false;
    bool b1 = false;
    bool b2 = false;
    int score = 0;
    int msg = 0x4ec5;
    switch (g_ts.v354 + add - 5) {
    case 0:
    case 0x37:
        if (!quiet) {
            b2 = true;
            msg = 0x4ec8;
        }
        r = true;
        break;
    case 10:
        if (!quiet)
            score = 350000;
        r = true;
        break;
    case 0x19:
        if (!quiet) {
            if (CheckValue()) {
                b1 = true;
                msg = 0x4ec6;
            } else {
                score = 450000;
            }
        }
        r = true;
        break;
    case 0x28:
        if (!quiet) {
            if (Fn1000a4b0()) {
                msg = 0x4ec7;
                g_ts.flags2 |= 0x2000;
            } else {
                score = 500000;
            }
        }
        r = true;
        break;
    case 0x46:
        if (!quiet) {
            if (CheckValue()) {
                b1 = true;
                msg = 0x4ec6;
            } else {
                score = 750000;
            }
        }
        r = true;
        break;
    default:
        if (g_ts.v354 <= 0x4b)
            goto done;
        if ((g_ts.v354 - 0x4b) % 15 != 0)
            goto done;
        if (!quiet) {
            if (((g_ts.v354 - 0x4b) / 15) & 1) {
                b2 = true;
                msg = 0x4ec8;
            } else {
                score = 1000000;
            }
        }
        r = true;
        break;
    }
    if (!quiet) {
        g_obj->v48(4, 0x4ec4, 0, msg, score, 0x4f6c, 0, 2, 0, 0, 0x48);
        g_api->Fn30(1, 0, 0, 0);
        g_api->Fn130(0xd36, 0, 100, 0, 0, -1);
        g_api->PlaySound13c(0x19, 0, -1);
        if (score)
            g_api->AddScore(score);
        if (b2)
            Fn10009ab0(0);
        if (b1)
            Fn100017f0();
    }
done:
    return r;
}

// Orbit shot; at most one per 5 seconds (lastOrbit).
// FUNCTION: TBL6MAIN 0x10002ea0
extern "C" void Collide_Orbit1(PBBall* ball)
{
    float now = g_api->GetTime();
    if (g_ts.lastOrbit + 5.0 <= now) {
        g_ts.lastOrbit = now;
        g_api->AddScore(10000);
        g_api->Fn24(2000);
        if (!g_api->Fn138(0xd32) && !(g_ts.flags & 0x30000) && !TestFlag(12))
            g_api->Fn130(0xd32, 0, 100, 0, 0, -1);
        HitTarget(4);
        g_api->Fnf0(ball->id6c, 1, 0xf, 0, 0x226);
        Fn1000aec0(ball->vx < 0.0f ? 0x37 : 0x38);
        if (g_ts.v35c && FewBalls()) {
            g_ts.v360 = g_api->CreateTimer(2.0f, Clear360);
            g_api->Fnb8(0x172, 0xb0, 0x6d6, 0x32);
        }
        if (g_ts.v364 && FewBalls()) {
            g_ts.v368 = g_api->CreateTimer(2.0f, Clear368);
            g_ts.v36c = g_api->CreateTimer(2.0f, Clear36c);
            g_api->Fnb8(0x199, 0xa0, 0x6d6, 0x32);
            g_api->Fnb8(0x1ca, 0x8e, 0x6d6, 0x32);
        }
        if (Fn10006130() && !g_ts.flag702 && !Fn100061f0()) {
            g_api->SetPosition(ball, -15500.0f, 20000.0f, 0.0f);
            g_api->SetVelocity(ball, -25.0f, -10.0f, 0.0f);
            Fn10006810(ball);
        }
        g_ts.v354++;
        if (!CheckAward(false, 0)) {
            for (int i = 1; i < 100; i++) {
                if (CheckAward(true, i)) {
                    if (!Fn10006000())
                        g_obj->v4c(4, (unsigned char)(i == 1) + 0x4ec2, i, 0, 0x4f7c, 0, 1, 0x12);
                    return;
                }
            }
        }
    }
}

// Orbit02..05: v6a4 = id of the last orbit sensor hit; 03/04 only act when it was 0x35.
// FUNCTION: TBL6MAIN 0x10003110
extern "C" void Collide_Orbit02(PBBall* ball)
{
    g_ts.v6a4 = ball->id6c;
}

// FUNCTION: TBL6MAIN 0x10003120
extern "C" void Collide_Orbit03(PBBall* ball)
{
    if (g_ts.v6a4 == 0x35)
        Fn10006810(ball);
    g_ts.v6a4 = ball->id6c;
}

// FUNCTION: TBL6MAIN 0x10003150
extern "C" void Collide_Orbit04(PBBall* ball)
{
    if (g_ts.v6a4 == 0x35 && !Fn100061f0()) {
        g_api->Fn5c(ball, 1.0f);
        Fn10006180();
        SetMode(0);
    }
    g_ts.v6a4 = ball->id6c;
}

// FUNCTION: TBL6MAIN 0x100031b0
extern "C" void Collide_Orbit05(PBBall* ball)
{
    g_ts.flag702 = 0;
}

// FUNCTION: TBL6MAIN 0x100031c0
extern "C" void Collide_Balltrap(PBBall* ball)
{
    g_api->SetPosition(ball, 6278.0f, 17945.0f, 380.0f);
    g_api->SetVelocity(ball, 0.0f, 0.0f, 0.0f);
}

// Ball drained. While the ball-save timer340 runs (and fewer than obj338[0x3c/4] saves were
// used, val348) the ball is relaunched instead.
// FUNCTION: TBL6MAIN 0x10003200
extern "C" void Collide_Ballout(PBBall* ball)
{
    ball->v78 = 0;
    g_api->Fn130(0xbc4, 0, 100, 0, 0, -1);
    if (g_ts.timer340) {
        if (!g_ts.flag33c && ++g_ts.val348 > g_ts.obj338[0x3c / 4]) {
            Timer340Done();
            if (g_ts.flag33c)
                Timer340Done();
        }
        if (g_ts.timer340 && !g_ts.flag33c) {
            Fn10004350(ball->v7c, 1.0f, true);
            g_api->PlaySound13c(0x5b, 1, -1);
            g_obj->v38(5, 0x4e3c, 0, 0, 0x4f6a, 0, 1, 0);
            return;
        }
    }
    if (!TestFlag(5)) {
        int n = g_api->NumBalls();
        if (n == 0) {
            Stop370();
            Fn10005fa0();
            g_api->GetPlayer14()[0x28] = 1;
            if (g_ts.timer344) {
                g_api->Fn1b8(false);
                g_api->KillTimer(g_ts.timer344);
                g_ts.timer344 = 0;
            }
        } else if (n > 1) {
            return;
        }
        if (!g_api->Fn50()) {
            Fn10008a00();
            Fn10009000();
        }
    }
}

// FUNCTION: TBL6MAIN 0x10003350
extern "C" void Collide_Ballout01(PBBall* ball)
{
    if (!Fn100061f0()) {
        g_api->Fn130(0xbc4, 0, 100, 0, 0, -1);
        g_api->Fn5c(ball, 1.0f);
        Fn10006180();
        SetMode(0);
    }
}

// FUNCTION: TBL6MAIN 0x100033a0
extern "C" void Collide_Slingshotl(PBBall* ball)
{
    if (!g_ts.flag33c && ball->b90) {
        CycleBlink34c(-1);
        g_api->Fn130(0xcee, 0, 100, 0, 0, -1);
        g_api->AddScore(100);
        g_api->Anim(ball->id6c, 1, 0x1e, 0, 0, 0x20, 0, 0, 0, 1, 0, 0, 1);
    }
}

// FUNCTION: TBL6MAIN 0x10003420
extern "C" void Collide_Slingshotr(PBBall* ball)
{
    if (!g_ts.flag33c && ball->b90) {
        CycleBlink34c(1);
        g_api->Fn130(0xcee, 0, 100, 0, 0, -1);
        g_api->AddScore(100);
        g_api->Anim(ball->id6c, 1, 0x1e, 0, 0, 0x20, 0, 0, 0, 1, 0, 0, 1);
    }
}

// Message callback (passed to g_obj->v48 with an event number): plays the matching sound.
// FUNCTION: TBL6MAIN 0x100034a0
void PlayEvent(int ev)
{
    switch (ev) {
    case 1:
        switch (g_api->GetState(3)) {
        case 0:
        case 1:
            g_api->PlaySound13c(0xc, 0, -1);
            return;
        case 2:
            g_api->PlaySound13c(0xb, 0, -1);
            return;
        }
        return;
    case 2:
        g_api->Fn130(0xd3e, 0, 100, 0, 0, -1);
        return;
    case 3:
        g_api->Fn130(0xcec, 0, 100, 0, 0, -1);
        g_api->PlaySound13c(0x1a, 0, -1);
        return;
    case 4:
        g_api->Fn130(0xd3d, 0, 100, 0, 0, -1);
        g_api->Fn130(0xd3f, 0, 100, 0, 0, 600);
        switch (g_api->GetState(4)) {
        case 0:
            g_api->PlaySound13c(8, 0, -1);
            return;
        case 1:
        case 2:
            g_api->PlaySound13c(9, 0, -1);
            return;
        case 3:
            g_api->PlaySound13c(10, 0, -1);
            return;
        }
        return;
    case 5:
        g_api->Fn130(0xd01, 0, 100, 0, 0, -1);
        return;
    }
}

// Random award, weighted by the case ranges of Random(0, 110). Awards that are not available now
// re-roll; after 1000 tries it falls back to 100,000 points.
// FUNCTION: TBL6MAIN 0x10003620
void MysteryAward()
{
    int award = 0;
    int tries = 1000;
    int msg;
    int n;
    int k;
    g_obj->v48(5, 0x4e66, 0, 0, 0, 0, 0, 1, (int)PlayEvent, 1, 0);
    for (;;) {
        unsigned int r = g_api->Random(0, 0x6e, 1);
        if (--tries < 0)
            r = 0;
        switch (r) {
        case 0: case 1: case 2: case 3: case 4: case 5:
            goto a0;
        case 6: case 7: case 8: case 9: case 10:
            goto a1;
        case 11: case 12: case 13: case 14:
            goto a2;
        case 15: case 16: case 17: case 18:
            goto a3;
        case 19: case 20: case 21: case 22: case 23: case 24:
            goto a4;
        case 25: case 26: case 27: case 28: case 29:
            goto a5;
        case 30: case 31: case 32: case 33: case 34: case 35:
            if (!g_ts.lamps7b8[1] || !g_ts.lamps7b8[2])
                goto a6;
            break;
        case 36: case 37: case 38: case 39: case 40: case 41: case 42:
            goto a7;
        case 43: case 44: case 45: case 46: case 47: case 48:
            goto a8;
        case 49: case 50: case 51: case 52: case 53:
            goto a9;
        case 54: case 55: case 56: case 57:
            goto a10;
        case 58: case 59: case 60: case 61: case 62:
            if (Fn10006bc0() && !TestFlag(11) && !g_ts.flag767)
                goto a11;
            break;
        case 63: case 64: case 65: case 66:
            if (Fn10009860())
                goto a12;
            break;
        case 67: case 68: case 69: case 70:
            if (!g_api->Fn19c())
                goto a13;
            break;
        case 71: case 72: case 73: case 74: case 75: case 76: case 77: case 78: case 79: case 80:
            if (!g_ts.flag766 && !Fn10006000())
                goto a14;
            break;
        case 81: case 82: case 83: case 84:
            if (!g_ts.lamps7b8[0] || !g_ts.lamps7b8[3])
                goto a15;
            break;
        case 85: case 86: case 87: case 88: case 89: {
            int i = g_ts.obj338[0x50 / 4];
            unsigned int lim = (i >= 0 && i < 3) ? g_15230[i] : g_15230[0]; // indexed by obj338[0x50/4]
            if ((g_ts.flags & 0x30000) == 0 && g_api->GetState(100) < lim) {
                if (g_ts.v18380 < 2 && g_api->GetState(10) < 3) {
                    Fn10008d70();
                    return;
                }
                if (g_ts.v18384 < 2) {
                    Fn10009260();
                    return;
                }
            }
            break;
        }
        case 90: case 91: case 92: case 93: case 94: case 95:
            if (g_ts.v184a4 < 9 && !TestFlag(13) && !TestFlag2(13))
                goto a17;
            break;
        case 96: case 97: case 98: case 99: case 100:
            if (g_ts.v184a4 < 8 && !TestFlag(13) && !TestFlag2(13))
                goto a18;
            break;
        case 101: case 102: case 103: case 104:
            if (g_ts.v184a4 < 7 && !TestFlag(13) && !TestFlag2(13))
                goto a19;
            break;
        case 105: case 106: case 107:
            if (g_ts.v184a4 < 6 && !TestFlag(13) && !TestFlag2(13))
                goto a20;
            break;
        case 108: case 109:
            if (g_ts.timer344 == 0)
                goto a21;
            break;
        case 110:
            if (!g_ts.flag765 && CheckValue())
                goto a22;
            break;
        }
    }
a0:
    g_api->AddScore(100000);
    msg = 0x4e3e;
    award = 100000;
    goto show;
a1:
    g_api->AddScore(150000);
    msg = 0x4e3e;
    award = 150000;
    goto show;
a2:
    g_api->AddScore(200000);
    msg = 0x4e3e;
    award = 200000;
    goto show;
a3:
    g_api->AddScore(250000);
    msg = 0x4e3e;
    award = 250000;
    goto show;
a4:
    award = 25000;
    goto bonus;
a5:
    award = 50000;
bonus:
    msg = 0x4e6e;
    g_ts.v1837c += award;
    goto show;
a6:
    g_ts.lamps7b8[2] = 1;
    g_ts.lamps7b8[1] = 1;
    Fn10001890();
    msg = 0x4e78;
    goto show;
a7:
    n = 1;
balls:
    for (k = n; k > 0; k--)
        g_api->Fn194();
    g_obj->v48(4, 0x4e72, n, 0x4e31, g_api->Fn1a8(), 0, 0, 2, (int)PlayEvent, 2, 0x5a);
    return;
a8:
    n = 2;
    goto balls;
a9:
    n = 3;
    goto balls;
a10:
    n = 4;
    goto balls;
a11:
    g_ts.v748 = 0;
    g_ts.flags |= 0x800;
    msg = 0x4e6b;
    goto show;
a12:
    g_ts.score49c = 0;
    msg = 0x4e6f;
    goto show;
a13:
    g_api->Fn198();
    msg = 0x4e69;
    goto show;
a14:
    g_ts.flag766 = 1;
    if (!g_ts.flag766) // DECOMP: dead re-test of the store (no code); its edge lays balls out after a7 (wave 38)
        goto balls;
    Fn10001890();
    msg = 0x4e6c;
    goto show;
a15:
    g_ts.lamps7b8[3] = 1;
    g_ts.lamps7b8[0] = 1;
    Fn10001890();
    UpdateGates(0);
    msg = 0x4e6d;
    goto show;
a17:
    msg = 0x4e70;
    award = 1;
    Fn10009ab0(0);
    goto show;
a18:
    msg = 0x4e71;
    award = 2;
    Fn10009ab0(0);
    Fn10009ab0(0);
    goto show;
a19:
    msg = 0x4e71;
    award = 3;
    Fn10009ab0(0);
    Fn10009ab0(0);
    Fn10009ab0(0);
    goto show;
a20:
    msg = 0x4e71;
    award = 4;
    Fn10009ab0(0);
    Fn10009ab0(0);
    Fn10009ab0(0);
    Fn10009ab0(0);
    goto show;
a21:
    g_obj->v48(4, 0x4e67, 0x4e68, 0, 0, 0, 0, 3, (int)PlayEvent, 2, 0);
    g_ts.timer344 = g_api->CreateTimer(30.0f, Fn10003c40);
    g_api->Fn1b8(true);
    return;
a22:
    g_ts.flag765 = 1;
    Fn10001890();
    msg = 0x4e6a;
show:
    g_obj->v48(5, msg, award, 0, 0, 0, 0, 2, (int)PlayEvent, 2, 0x12);
}

// timer344 expired (30 s Fn1b8 mode started by MysteryAward / the 1942 code).
// FUNCTION: TBL6MAIN 0x10003c40
void Fn10003c40()
{
    g_api->Fn1b8(false);
    g_ts.timer344 = 0;
}

// Trap 1: picks one of the 50 g_trapAwards by weight, never repeating until all were given
// (used77d). Hold time scales with g_obj->v64(), cut to 60% in multiball.
// FUNCTION: TBL6MAIN 0x10003c60
extern "C" void Collide_Trap1(PBBall* ball)
{
    if (TestFlag(14)) {
        Fn1000a350(ball);
        return;
    }
    Fn1000aec0(0x39);
    if (g_ts.v360 && FewBalls()) {
        g_api->AddScore(100000);
        g_obj->v48(4, 0x4e42, 0, 0x4e3e, 100000, 0, 0, 2, (int)PlayEvent, 3, 0x48);
    }
    if (g_ts.val370)
        AwardJackpot((g_ts.v374++ * 5 + 25) * 2000);
    int total = 0;
    int i;
    for (i = 0; i < 50; i++) {
        if (!g_ts.used77d[i])
            total += g_trapAwards[i].weight;
    }
    int r = g_api->Random(0, total - 1, 0);
    TrapAward* sel = 0;
    for (i = 0; i < 50; i++) {
        if (!g_ts.used77d[i]) {
            r -= g_trapAwards[i].weight;
            if (r < 0) {
                sel = &g_trapAwards[i];
                g_ts.used77d[i] = 1;
                break;
            }
        }
    }
    g_api->AddScore(sel->score);
    g_ts.v185d0++;
    if (Fn10006000()) {
        g_obj->v48(4, sel->msg, 0, 0x4e3e, sel->score, 0, 0, 2, (int)PlayEvent, 4, 0x48);
    } else {
        g_obj->v48(5, 0x4ede, 0, 0, 0, 0x4f70, 0, 2, (int)PlayEvent, 5, 0x8000);
        g_obj->v48(7, sel->msg, 0, 0x4e3e, sel->score, 0, 0, 3, (int)PlayEvent, 4, 0x48);
    }
    if (g_ts.flag701) {
        MysteryAward();
        g_ts.flag701 = 0;
    }
    int count = 0;
    for (i = 0; i < 50; i++) {
        if (g_ts.used77d[i])
            count++;
    }
    if (++g_ts.v185d4 >= 10)
        LightLetter(3, 0, true);
    if (count >= 50) {
        g_ts.flags2 |= 0x4000;
        memset(g_ts.used77d, 0, 50);
    }
    int t = ClampInt(g_obj->v64() - 3, 2, 12);
    if (g_api->NumBalls() > 1)
        t = t * 60 / 100;
    g_api->Fn5c(ball, (float)t);
    Fn10001890();
}

// Jackpot: score plus four Fn194 awards.
// FUNCTION: TBL6MAIN 0x10003ee0
void AwardJackpot(int score)
{
    Stop370();
    g_api->AddScore(score);
    g_api->Fn194();
    g_api->Fn194();
    g_api->Fn194();
    g_api->Fn194();
    g_obj->v48(4, 0x4e3b, score, 0x4e31, g_api->Fn1a8(), 0x4f6d, 0, 2, (int)Fn10002910, 0, 0x5a);
}

// Timer callback (4 s after Trap2): start the ride chosen by blink34c.
// 0 kiss tower, 1 bumper cars, 2 Tbl6A, 3 Tbl6B, 4 falcon.
// FUNCTION: TBL6MAIN 0x10003f70
void Fn10003f70(PBBall* ball)
{
    int m = g_ts.blink34c;
    g_ts.flag766 = 0;
    if (m < 0)
        return;
    switch (m) {
    case 0:
        g_ts.flag32c = 0;
        Fn1000bdf0();
        return;
    case 1:
        g_api->SetPosition(ball, -6840.0f, 20400.0f, 380.0f);
        g_api->SetVelocity(ball, 0.0f, 0.0f, 0.0f);
        g_api->Fn5c(ball, 3.0f);
        g_ts.flag32c = 0;
        Fn1000c5f0();
        return;
    case 2:
        GoTableA();
        return;
    case 3:
        GoTableB();
        return;
    case 4:
        g_ts.flag32c = 0;
        Fn1000cef0();
        return;
    }
}

// Trap 2: starts the ride selected by blink34c when it is lit (flag766, Fn10006110).
// FUNCTION: TBL6MAIN 0x10004020
extern "C" void Collide_Trap2(PBBall* ball)
{
    g_api->AddScore(5000);
    g_api->Fn130(0xd40, 0, 100, 0, 0, -1);
    if (g_ts.flag765) {
        if (CheckInPlay()) {
            g_api->Fn28(0x4e25, true);
            g_api->PlaySound13c(0x22, 0, -1);
        }
        g_ts.flag765 = 0;
    }
    if (g_ts.v368 && FewBalls()) {
        g_api->Fn130(0xcf5, 0, 100, 0, 0, -1);
        g_api->AddScore(100000);
        g_api->PlaySound13c(0x1a, 0, -1);
        g_obj->v48(4, 0x4e42, 0, 0x4e3e, 100000, 0, 0, 2, 0, 0, 0x48);
    }
    bool idle = true;
    if (Fn10006110()) {
        g_ts.flag32c = 1;
        g_ts.flag766 = 0;
        idle = false;
        g_api->CreateTimerArg2(4.0f, (void (*)(int))Fn10003f70, (int)ball);
        g_api->PlaySound13c(0x23, 0, -1);
        g_api->Fn130(0xcef, 0, 100, 0, 0, -1);
        g_api->Fn190(3);
        g_obj->v48(5, 0x4e9d, 0, 0, 0, 0, 0, 4, 0, 0, 0x8000);
    }
    Fn10001890();
    int t = ClampInt(g_obj->v64(), 2, 12);
    if (g_api->NumBalls() > 1)
        t = t * 60 / 100;
    if (!idle && t < 4)
        t = 4;
    if (t > 0)
        g_api->Fn5c(ball, (float)t);
    Fn1000aec0(0x3a);
}

// FUNCTION: TBL6MAIN 0x10004230
extern "C" void Collide_Watersplash(PBBall* ball)
{
    if (g_ts.obj338[0x14c / 4] >= 50 && !TestFlag(13) && !TestFlag(15) && !g_ts.v718)
        g_api->Fn110(4, 2, 0x1e, 0, 0, 0, 0x2bc, 0, 0, 0, 0, 0, 1);
}

// Launch the ball up spline 0x25 at 3x its speed, clamped to 300..500.
// FUNCTION: TBL6MAIN 0x10004290
extern "C" void Collide_Ramp1Target(PBBall* ball)
{
    float s = Length(*(Vec3*)ball) * 3.0f;
    if (s < 300.0f)
        s = 300.0f;
    else if (s > 500.0f)
        s = 500.0f;
    g_api->Fn8c(ball, 0x25, s, 7.0f);
    g_ts.flag702 = 1;
}

// FUNCTION: TBL6MAIN 0x10004330
extern "C" void Collide_Spline_Ball_Launch(PBBall* ball)
{
    if (ball->dirE8 == 1)
        Collide_Ramp1Target(ball);
}

// Relaunch the plunger ball on spline 0x74; t is scaled by 300 and clamped to 200..400.
// FUNCTION: TBL6MAIN 0x10004350
void Fn10004350(int v, float t, bool snd)
{
    t = ClampF(t * 300.0f, 200.0f, 400.0f);
    PBBall* b = g_api->GetBall();
    b->v7c = v;
    g_api->Fn8c(b, 0x74, t, 4.0f);
    if (snd)
        g_api->Fn130(0xceb, 0, 100, 0, 0, -1);
}

// FUNCTION: TBL6MAIN 0x100043e0
extern "C" void Collide_Ramp2(PBBall* ball)
{
    if (!g_api->Fn138(0xd1e) && !g_api->Fn138(0xd1f))
        g_api->Fn130(0xd1e, 0, 100, 0, 0, -1);
}

// FUNCTION: TBL6MAIN 0x10004430
extern "C" void Collide_Ramp2_Target(PBBall* ball)
{
    Fn10009bd0(ball->vel, 1.0f);
    Fn1000aec0(0x33);
    HitTarget(0);
    Fn10008dd0(0x26);
    if (!Fn10006000())
        g_obj->v48(4, 0x4e74, 0, 0x4e3e, 25000, 0x4f78, 0, 1, 0, 0, 0x48);
    g_api->AddScore(25000);
    g_api->Fn24(2000);
    if (!g_api->Fn138(0xd1f))
        g_api->Fn130(0xd1f, 0, 100, 0, 0, -1);
    float s = Length(ball->vel) * 4.0f;
    float r;
    if (s < 0.0f) {
        r = 0.0f;
    } else if (s > 250.0f) {
        r = 250.0f;
    } else {
        r = s;
        if (s > 90.0f && s < 165.0f)
            r = 165.0f;
    }
    g_api->Fn8c(ball, 0x28, r, 5.0f);
}

// FUNCTION: TBL6MAIN 0x100045c0
extern "C" void Collide_Ramp2_Spline(PBBall* ball)
{
    if (ball->dirE8 == 1) {
        g_api->SetVelocity(ball, 0.0f, 0.0f, 0.0f);
        if (FewBalls())
            g_ts.v35c = g_api->CreateTimer(3.0f, Clear35c);
    }
}

// FUNCTION: TBL6MAIN 0x10004600
extern "C" void Collide_Ramp3_Target(PBBall* ball)
{
    Fn10009bd0(ball->vel, 1.0f);
    Fn1000aec0(0x34);
    HitTarget(1);
    Fn10009310();
    if (!Fn10006000())
        g_obj->v48(4, 0x4e75, 0, 0x4e3e, 25000, 0x4f79, 0, 1, 0, 0, 0x48);
    g_api->AddScore(25000);
    g_api->Fn24(2000);
    g_api->Fn130(g_api->GetState(3) + 0xd0c, 0, 100, 0, 0, -1);
    float s = Length(ball->vel) * 4.0f;
    float r;
    if (s < 0.0f)
        return;
    if (s > 300.0f) {
        r = 300.0f;
    } else {
        r = s;
        if (s < 40.0f)
            return;
        if (s < 80.0f)
            r = 80.0f;
    }
    g_api->Fn8c(ball, 0x2b, r, 6.0f);
}

// FUNCTION: TBL6MAIN 0x10004780
extern "C" void Collide_Ramp3_Spline(PBBall* ball)
{
    if (ball->dirE8 == 1) {
        g_api->SetVelocity(ball, 0.0f, 0.0f, 0.0f);
        if (FewBalls())
            g_ts.v364 = g_api->CreateTimer(3.0f, Clear364);
    }
    if (ball->dirE8 == 0 && !TestFlag(13) && !TestFlag(15) && ball->vd8 != ball->vec) {
        int m;
        ball->vec = ball->vd8;
        switch (ball->vd8) {
        case 0x10:
            m = 3;
            break;
        case 0x20:
            m = 4;
            break;
        case 0x2f:
            m = 7;
            break;
        case 0x38:
            m = 6;
            break;
        case 0x3f:
            m = 8;
            break;
        default:
            return;
        }
        g_api->Fn110(4, m + 1, 0x1e, 0, 0, 0, 0x2bc, 0, 0, 0, 0, 0, 1);
    }
}

// FUNCTION: TBL6MAIN 0x100048b0
extern "C" void Collide_Ramp4_Target(PBBall* ball)
{
    float s = Length(ball->vel) * 5.0f;
    float r;
    if (s < 0.0f)
        return;
    if (s > 350.0f) {
        r = 350.0f;
    } else {
        r = s;
        if (s < 60.0f)
            return;
        if (s < 105.0f)
            r = 105.0f;
    }
    g_api->Fn8c(ball, 0x2e, r, 6.0f);
    if (!TestFlag(13) && !TestFlag(15)) {
        int p = GetPlayer144();
        g_api->Fnf0(0x2c, 1, p != 8 ? 0x1e : 0xf, 0, 0x20e);
    }
    Fn10009bd0(ball->vel, 1.0f);
    Fn1000aec0(0x35);
    Fn100093f0(ball);
    HitTarget(2);
    if (!Fn10006000())
        g_obj->v48(4, 0x4e76, 0, 0x4e3e, 25000, 0x4f7a, 0, 1, 0, 0, 0x48);
    g_api->AddScore(25000);
    g_api->Fn24(2000);
    if (!g_api->Fn138(0xd28) && !g_api->Fn138(0xd32) && !TestFlag(16) && !TestFlag(12))
        g_api->Fn130(0xd28, 0, 100, 0, 0, -1);
}

// FUNCTION: TBL6MAIN 0x10004aa0
extern "C" void Collide_Ramp4_Spline(PBBall* ball)
{
    if (ball->dirE8 == 1)
        g_api->SetVelocity(ball, 0.0f, 0.0f, 0.0f);
}

// Ramp 5 award ladder on count v350+add; same quiet/return contract as CheckAward.
// FUNCTION: TBL6MAIN 0x10004ac0
bool Fn10004ac0(bool quiet, int add)
{
    bool ret = false;
    bool flag = false;
    int award = 0;
    // DECOMP: `ret = true;` in every case as in CheckAward. The 1000000 award is ONE store (label
    // big in case 22, the other paths goto it): fewer award refs put msg in ebp and award on the stack.
    int msg = 0x4ec5;
    int i = 0;
    switch (g_ts.v350 + add) {
    case 3:
        if (!quiet)
            award = 500000;
        ret = true;
        break;
    case 7:
        if (!quiet) {
            if (Fn1000a4b0()) {
                msg = 0x4ec7;
                g_ts.flags2 |= 0x2000;
            } else {
                goto big;
            }
        }
        ret = true;
        break;
    case 17:
        if (!quiet) {
            msg = 0x4ec9;
            for (; i < 1000; i++) {
                int r = g_api->GetState(6);
                if (!g_ts.letters[5] && g_api->GetState(100) < 0x32 && i == 0)
                    r = 5;
                if (!g_ts.letters[r]) {
                    LightLetter(r, 1, false);
                    g_api->Fn190(3);
                    break;
                }
            }
        }
        ret = true;
        break;
    case 22:
        if (!quiet)
        big:
            award = 1000000;
        ret = true;
        break;
    case 12:
    case 27:
        if (!quiet) {
            if (CheckValue()) {
                flag = true;
                msg = 0x4ec6;
            } else {
                goto big;
            }
        }
        ret = true;
        break;
    default:
        if (g_ts.v350 <= 0x1b || (g_ts.v350 - 0x1b) % 5 != 0)
            goto done;
        if (!quiet)
            goto big;
        ret = true;
        break;
    }
    if (!quiet) {
        if (award)
            g_api->AddScore(award);
        if (flag)
            Fn100017f0();
        g_obj->v48(4, 0x4ec1, 0, msg, award, 0x4f6e, 0, 2, 0, 0, 0x48);
        g_api->Fn30(0, 1, 0, 0);
        g_api->Fn130(0xced, 0, 100, 0, 0, -1);
        g_api->PlaySound13c(g_api->GetState(3) ? 0x17 : 0x18, 0, -1);
    }
done:
    return ret;
}

// FUNCTION: TBL6MAIN 0x10004d00
extern "C" void Collide_Ramp5Target(PBBall* ball)
{
    if (g_ts.val370)
        AwardJackpot((g_ts.v378++ * 5 + 15) * 10000);
    if (g_ts.v36c && FewBalls()) {
        g_api->Fn130(0xcf5, 0, 100, 0, 0, -1);
        g_api->AddScore(200000);
        g_api->PlaySound13c(0x1a, 0, -1);
        g_obj->v48(4, 0x4e42, 0, 0x4e3e, 200000, 0, 0, 2, 0, 0, 0x48);
    }
    Fn10008dd0(0x2f);
    Fn10009bd0(ball->vel, 2.0f);
    Fn1000aec0(0x36);
    g_api->Fn130(0xd2e, 0, 100, 0, 0, -1);
    Vec3 v = ball->vel;
    float s = (float)sqrt(v.y * v.y + v.x * v.x) * 1.5f;
    if (s < 10.0f)
        s = 10.0f;
    else if (s > 350.0f)
        s = 350.0f;
    g_api->Fn8c(ball, 0x31, s, 3.0f);
    if (s > 150.0f) {
        g_api->AddScore(25000);
        g_api->Fn24(2000);
        HitTarget(3);
        g_ts.v350++;
        if (!Fn10004ac0(false, 0)) {
            for (int i = 1; i < 100; i++) {
                if (Fn10004ac0(true, i)) {
                    if (!Fn10006000())
                        g_obj->v4c(4, (bool)(i == 1) + 0x4ebf, i, 0, 0x4f6f, 0, 1, 0x12);
                    return;
                }
            }
        }
    }
}

// Inlane/outlane rollovers (ids 4..7 -> lamps7b8[4..7]). A lit gate lamp moves across to
// the other lamp of its pair; obj338[0x12] == 2 keeps both lit. Gates follow 5 s later.
// FUNCTION: TBL6MAIN 0x10004f30
extern "C" void Collide_Rollovr(PBBall* ball)
{
    int i = ball->id6c - 4;
    if (g_ts.flag33c) {
        UpdateGates(0);
        return;
    }
    bool two = g_ts.obj338[0x12] == 2;
    char old0 = g_ts.lamps7b8[0];
    char old3 = g_ts.lamps7b8[3];
    switch (ball->id6c - 4) {
    case 0:
        if (g_ts.lamps7b8[0]) {
            if (!two)
                g_ts.lamps7b8[0] = 0;
            if (!g_ts.lamps7b8[1])
                g_ts.lamps7b8[1] = 1;
        }
        if (!g_ts.lamps7b8[4 + i])
            g_api->Fn130(0xcf3, 0, 100, 0, 0, -1);
        break;
    case 1:
        if (g_ts.lamps7b8[1]) {
            if (!g_ts.lamps7b8[0])
                g_ts.lamps7b8[0] = 1;
            if (!two)
                g_ts.lamps7b8[1] = 0;
        }
        if (!g_ts.lamps7b8[4 + i])
            g_api->Fn130(0xcf3, 0, 100, 0, 0, -1);
        break;
    case 2:
        if (g_ts.lamps7b8[2]) {
            if (!g_ts.lamps7b8[3])
                g_ts.lamps7b8[3] = 1;
            if (!two)
                g_ts.lamps7b8[2] = 0;
        }
        if (!g_ts.lamps7b8[4 + i])
            g_api->Fn130(0xcf3, 0, 100, 0, 0, -1);
        break;
    case 3:
        if (g_ts.lamps7b8[3]) {
            if (!two)
                g_ts.lamps7b8[3] = 0;
            if (!g_ts.lamps7b8[2])
                g_ts.lamps7b8[2] = 1;
        }
        if (!g_ts.lamps7b8[4 + i])
            g_api->Fn130(0xcf3, 0, 100, 0, 0, -1);
        break;
    }
    if (old0 != g_ts.lamps7b8[0])
        g_api->CreateTimerArg2(5.0f, UpdateGates, 1);
    if (old3 != g_ts.lamps7b8[3])
        g_api->CreateTimerArg2(5.0f, UpdateGates, 2);
    g_api->AddScore(1000);
    g_ts.lamps7b8[4 + i] = 1;
    if (AllEqual(&g_ts.lamps7b8[4], 4, 1)) {
        *(int*)&g_ts.lamps7b8[4] = 0; // clear all four lane lamps
        g_api->Fn130(0xd38, 0, 100, 0, 0, -1);
        g_obj->v58(4, 0x4e79, 2, 0);
        Fn10002ad0(2, true);
        g_ts.flag766 = 1;
    }
    RotateLanes(0);
    Fn10001890();
}

// Kickbacks 8 (left) and 9 (right): fire straight up from the outlane.
// FUNCTION: TBL6MAIN 0x10005120
extern "C" void Collide_Kickback(PBBall* ball)
{
    g_api->Fn130(0xce9, 0, 100, 0, 0, -1);
    g_api->Fnf0(ball->id6c, 1, 0x14, 0, 0);
    g_api->SetVelocity(ball, 0.0f, 250.0f, 0.0f);
    switch (ball->id6c) {
    case 8:
        g_api->SetPosition(ball, -6451.19970703125f, ball->py, 380.0f);
        break;
    case 9:
        g_api->SetPosition(ball, 6689.2802734375f, ball->py, 380.0f);
        break;
    }
}

// Keep a minimum sideways speed of 50 (random direction if slower).
// FUNCTION: TBL6MAIN 0x100051b0
extern "C" void Collide_Line01(PBBall* ball)
{
    int v = (int)ball->vx;
    if (fabs(v) < 50.0)
        v = g_api->GetState(2) ? -70 : 70;
    g_api->SetVelocity(ball, (float)v, 120.0f, 0.0f);
}

// FUNCTION: TBL6MAIN 0x10005210
extern "C" void Collide_Detect_01(PBBall* ball)
{
    g_api->SetVelocity(ball, -75.0f, 120.0f, 0.0f);
}

// FUNCTION: TBL6MAIN 0x10005230
extern "C" void Collide_Detect_02(PBBall* ball)
{
    g_api->SetPosition(ball, -9162.0f, 6693.0f, 0.0f);
    g_api->SetVelocity(ball, 86.0f, -30.0f, 0.0f);
}

// FUNCTION: TBL6MAIN 0x10005270
extern "C" void Collide_Detect_03(PBBall* ball)
{
    g_api->SetPosition(ball, ball->px, ball->py + 425.0f, ball->pz);
    g_api->SetVelocity(ball, 30.0f, 30.0f, 0.0f);
}

// FUNCTION: TBL6MAIN 0x100052b0
extern "C" void Collide_Detect_04(PBBall* ball)
{
    g_api->SetPosition(ball, ball->px, ball->py + 425.0f, ball->pz);
    g_api->SetVelocity(ball, -30.0f, 30.0f, 0.0f);
}

// FUNCTION: TBL6MAIN 0x100052f0
extern "C" void Collide_Flipper_Right_Floor_Target(PBBall* ball)
{
    g_api->SetPosition(ball, 3164.16f, 6443.5205078125f, 0.0f);
    g_api->SetVelocity(ball, -60.0f, 60.0f, 0.0f);
    ball->b90 = 1;
    ball->id6c = 0x13;
    Collide_Slingshotr(ball);
}

// FUNCTION: TBL6MAIN 0x10005340
extern "C" void Collide_Flipper_Left_Floor_Target(PBBall* ball)
{
    g_api->SetPosition(ball, -2918.4f, 6144.0f, 0.0f);
    g_api->SetVelocity(ball, 60.0f, 60.0f, 0.0f);
    ball->b90 = 1;
    ball->id6c = 0x12;
    Collide_Slingshotl(ball);
}

// TableDesc cb38: table shutdown, free every sound we loaded.
// FUNCTION: TBL6MAIN 0x10005390
void Fn10005390()
{
    Fn10008600(false);
    g_api->FreeSound(&g_ts.v1839c, 0);
    g_api->FreeSound(&g_ts.v183a0, 0);
    g_api->FreeSound(&g_ts.v183a4, 0);
    g_api->FreeSound(&g_ts.snd3d8, 0);
    g_api->FreeSound(&g_ts.snd400, 0);
    g_api->FreeSound(&g_ts.snd468, 0);
    g_api->FreeSound(&g_ts.v184c0, 0);
    g_api->FreeSound(&g_ts.v18550, 0);
    g_api->FreeSound(&g_ts.v6bc, 0);
    g_api->FreeSound(&g_ts.v186ec, 0);
    g_api->FreeSound(&g_ts.v718, 0);
}

// TableDesc cb4c, per-ball check. vd0 counts frames the ball has been stuck (30 per second):
// after 20 s it is moved out of the two g_box15498 pockets, at 300/600/900 frames it gets a
// nudge, and past 0x546 frames (single ball) or 0xa8c frames it gets Fn48 and a relaunch.
// FUNCTION: TBL6MAIN 0x10005460
void Fn10005460(PBBall* ball)
{
    float t = ball->vd0 * 0.033333335f;
    bool act = ball->v78 && !ball->v74;
    if (!act)
        return;
    if (t > 20.0f) {
        if (((InBoxBool)InBox)(&g_box15498[0], ball)) {
            g_api->SetPosition(ball, -5900.0f, 9000.0f, 0.0f);
            g_api->SetVelocity(ball, 0.0f, 0.0f, 0.0f);
        }
        if (((InBoxBool)InBox)(&g_box15498[1], ball)) {
            g_api->SetPosition(ball, 5900.0f, 9000.0f, 0.0f);
            g_api->SetVelocity(ball, 0.0f, 0.0f, 0.0f);
        }
    }
    if (((InBoxBool)InBox)(&g_box15498[2], ball) || ((InBoxBool)InBox)(&g_box15498[3], ball))
        return;
    int d = ball->vd0;
    if (d == 300) {
        Fn100055c0((float*)ball, 50);
        return;
    }
    if (d == 600) {
        Fn100055c0((float*)ball, 75);
        return;
    }
    if (d == 900) {
        Fn100055c0((float*)ball, 100);
        return;
    }
    if ((d > 0x546 && g_api->NumBalls() <= 1) || ball->vd0 > 0xa8c) {
        int v = ball->v7c;
        g_api->Fn48(ball);
        Fn10004350(v, 1.0f, true);
    }
}

// Random nudge: writes vx/vy of the ball (out) at n percent strength.
// FUNCTION: TBL6MAIN 0x100055c0
void Fn100055c0(float* out, unsigned int n)
{
    out[0] = (float)((25 - g_api->GetState(0x32)) * n / 100);
    out[1] = (float)((g_api->GetState(0x32) + 50) * n / 100);
}

// FUNCTION: TBL6MAIN 0x10005640
extern "C" void Collide_Falcon_Wall(PBBall* ball)
{
}

// TableDesc cb48.
// FUNCTION: TBL6MAIN 0x10005650
int Fn10005650()
{
    return 0;
}

// TableDesc cb3c: cheat codes typed during play. Each string is the code with a junk char after
// every letter (see StrEqWide). Returns 0 = not ours, 1 = known but not allowed now,
// 2 = accepted, 3 = accepted (message only if the player's show-cheats byte +0x58 is set).
// FUNCTION: TBL6MAIN 0x10005660
int Fn10005660(const char* cmd, int* snd, int unused, const char** msg)
{
    char show = g_api->GetPlayer14()[0x58];
    if (StrEqWide(cmd, "S5p^i1l1l1sx")) { // SPILLS
        if (show)
            *msg = g_187cc;
        g_ts.score49c = 0;
        return 3;
    }
    if (StrEqWide(cmd, "M5o0OF")) { // MOO
        *msg = g_187cc;
        g_api->GetPlayer14()[0x59] = 1;
        return 2;
    }
    if (StrEqWide(cmd, "g/O#TTm1I1l1k)")) { // GOTMILK
        *msg = g_187cc;
        *snd = 0xd4e;
        if (g_ts.v718 == 0) {
            g_ts.v718 = g_api->LoadSound("CFall.tba");
            g_api->PlaySound(g_ts.v718, 1, 0xc, -1, 0xa00000, 0, 0x3e7, Fn10005e60, 0, 0, 0, 0, 1);
        }
        return 2;
    }
    if (StrEqWide(cmd, "F@wwE5r6K0")) { // FWERK
        *msg = g_187cc;
        if (!TestFlag(13))
            return 1;
        g_ts.v184fc = 1;
        g_ts.v18504 = 2500;
        return 2;
    }
    if (StrEqWide(cmd, "I1MaA5BCO0z^o#")) { // IMABOZO
        if (show)
            *msg = g_187cc;
        StartTimer340(180.0f);
        return 3;
    }
    if (StrEqWide(cmd, "O0p6E&n+S5E!S5a MXE ")) { // OPENSESAME
        if (show)
            *msg = g_187cc;
        g_ts.v748 = 0;
        g_ts.flags |= 0x800;
        return 3;
    }
    if (StrEqWide(cmd, "t1O2N^yJ")) { // TONY
        if (g_ts.v69c == 1)
            return 1;
        if (show)
            *msg = g_187cc;
        SetCur6b8(10);
        return 3;
    }
    if (StrEqWide(cmd, "Z$eNr5O3g?")) { // ZEROG
        if (g_ts.v69c == 1)
            return 1;
        if (show)
            *msg = g_187cc;
        SetCur6b8(11);
        return 3;
    }
    if (StrEqWide(cmd, "SSSsSssSSs")) { // SSSSS
        if (g_ts.v69c == 1)
            return 1;
        if (show)
            *msg = g_187cc;
        SetCur6b8(12);
        return 3;
    }
    if (StrEqWide(cmd, "I2m*D9I5ZZZZy@")) { // IMDIZZY
        if (g_ts.v69c == 1)
            return 1;
        if (show)
            *msg = g_187cc;
        SetCur6b8(13);
        return 3;
    }
    if (StrEqWide(cmd, "M!O2O3n~")) { // MOON
        if (g_ts.v69c == 1)
            return 1;
        if (show)
            *msg = g_187cc;
        SetCur6b8(14);
        return 3;
    }
    if (StrEqWide(cmd, "S5m#O1O2CDhi")) { // SMOOCH
        if (!Fn10006bc0())
            return 1;
        if (show)
            *msg = g_187cc;
        Fn1000bdf0();
        return 3;
    }
    if (StrEqWide(cmd, "nJg4R3i1nJd9")) { // NGRIND
        if (!Fn10006bc0())
            return 1;
        if (show)
            *msg = g_187cc;
        Fn1000c5f0();
        return 3;
    }
    if (StrEqWide(cmd, "FflxyxW5I1t)h(MWe$")) { // FLYWITHME
        if (!Fn10006bc0())
            return 1;
        if (show)
            *msg = g_187cc;
        Fn1000cef0();
        return 3;
    }
    if (StrEqWide(cmd, "c[o7O]L#i tY")) { // COOLIT
        if (Fn10006000())
            return 1;
        if (show)
            *msg = g_187cc;
        GoTableA();
        return 3;
    }
    if (StrEqWide(cmd, "I1ftU{BDuxI2l*d i2TR")) { // IFUBUILDIT
        if (Fn10006000())
            return 1;
        if (show)
            *msg = g_187cc;
        GoTableB();
        return 3;
    }
    if (StrEqWide(cmd, "ABf4t EDr DEaxR^kn")) { // AFTERDARK
        if (show)
            *msg = g_187cc;
        g_ts.flags2 |= 0x2000;
        return 3;
    }
    if (StrEqWide(cmd, "O1x9E nmffr EEEE")) { // OXENFREE
        if (show)
            *msg = g_187cc;
        g_ts.flags2 |= 0x4000;
        return 3;
    }
    if (StrEqWide(cmd, "EqDxi1S5o2N<")) { // EDISON
        if (show)
            *msg = g_187cc;
        memset(g_ts.letters, 1, 6);
        return 3;
    }
    if (StrEqWide(cmd, "n6I2G H>TRONWxL<")) { // NIGHTOWL
        if (show)
            *msg = g_187cc;
        g_ts.v1854c = 1;
        return 3;
    }
    if (StrEqWide(cmd, "bRE#n+D|eTRX")) { // BENDER
        if (show)
            *msg = g_187cc;
        g_ts.lamps7b8[3] = 1;
        g_ts.lamps7b8[0] = 1;
        Fn10001890();
        UpdateGates(0);
        return 3;
    }
    if (StrEqWide(cmd, "12904623")) { // 1942
        if (show)
            *msg = g_187cc;
        if (g_ts.timer344 == 0) {
            g_obj->v48(4, 0x4e67, 0x4e68, 0, 0, 0, 0, 3, (int)PlayEvent, 2, 0);
            g_ts.timer344 = g_api->CreateTimer(30.0f, Fn10003c40);
            g_api->Fn1b8(true);
        }
        return 3;
    }
    if (StrEqWide(cmd, "e N5jxO0y$")) { // ENJOY
        if (show)
            *msg = g_187cc;
        g_ts.flag766 = 1;
        Fn10001890();
        return 3;
    }
    if (StrEqWide(cmd, "m@O0r$EX")) { // MORE
        if (show)
            *msg = g_187cc;
        Fn100017f0();
        return 3;
    }
    if (StrEqWide(cmd, "PRLXU3S415")) { // PLUS1
        if (show)
            *msg = g_187cc;
        Fn10002ad0(1, true);
        return 3;
    }
    if (StrEqWide(cmd, "h0OXL1d#i1t=")) { // HOLDIT
        if (show)
            *msg = g_187cc;
        g_api->Fn198();
        return 3;
    }
    if (StrEqWide(cmd, "TxP5l1i1V7E2S5")) { // TPLIVES
        if (show)
            *msg = g_187cc;
        g_api->Fn28(0x4e25, false);
        return 3;
    }
    if (StrEqWide(cmd, "G5I1mMm3E3")) { // GIMME
        if (show)
            *msg = g_187cc;
        MysteryAward();
        return 3;
    }
    if (StrEqWide(cmd, "p6I1N*")) { // PIN
        for (int tries = 0; tries < 1000; tries++) {
            int r = g_api->Rand(6);
            if (!g_ts.letters[5] && g_api->GetState(100) < 50 && tries == 0)
                r = 5;
            if (!g_ts.letters[r]) {
                LightLetter(r, 1, false);
                g_api->Fn190(3);
                break;
            }
        }
        if (show)
            *msg = g_187cc;
        return 3;
    }
    if (StrEqWide(cmd, "L5o8C-kTr C@")) { // LOCKRC
        if (show)
            *msg = g_187cc;
        Fn10008d70();
        return 3;
    }
    if (StrEqWide(cmd, "L5o8C-kTLOFT")) { // LOCKLF
        if (show)
            *msg = g_187cc;
        Fn10009260();
        return 3;
    }
    return 0;
}

// Sound callback for CFall.tba (GOTMILK): remaps event angle 0x49 to 0xd.
// FUNCTION: TBL6MAIN 0x10005e60
bool Fn10005e60(int type, TblHit* hit, PBBall* ball)
{
    if (type == 1 && hit->angle18 == 0x49)
        hit->angle18 = 0xd;
    return true;
}

// DLL entry point called by Pinball.exe: keep the API table and return our descriptor.
// DECOMP: fields must be assigned in struct order to match.
// FUNCTION: TBL6MAIN 0x10005e80
extern "C" void InitTable(TblApi* api, TableDesc** out)
{
    g_api = api;
    g_obj = api->Fn1b0();
    g_desc.v00 = 1;
    g_desc.v04 = 6;
    g_desc.v08 = 0x3b;
    g_desc.v0c = 0;
    g_desc.v10 = 0;
    g_desc.v14 = 0xceb;
    g_desc.v18 = 0;
    g_desc.f1c = 1200.0f;
    g_desc.f20 = 1200.0f;
    g_desc.cb24 = (void*)Fn10002370;
    g_desc.cb28 = (void*)Fn100021b0;
    g_desc.cb2c = (void*)SaveTableState;
    g_desc.cb30 = (void*)Fn10002050;
    g_desc.cb34 = (void*)TableUpdate;
    g_desc.cb38 = (void*)Fn10005390;
    g_desc.cb3c = (void*)Fn10005660;
    g_desc.cb40 = (void*)Fn10002190;
    g_desc.cb44 = (void*)RotateLanes;
    g_desc.cb48 = (void*)Fn10005650;
    g_desc.cb4c = (void*)Fn10005460;
    g_desc.v50 = 0;
    g_desc.v54 = 0xfa1;
    g_desc.v58 = 3;
    g_desc.v5c = 0xe11;
    g_desc.v60 = 1;
    g_desc.v64 = 0;
    g_desc.v68 = 0x2c;
    *out = &g_desc;
}

// End of ball: stop every running mode.
// FUNCTION: TBL6MAIN 0x10005fa0
void Fn10005fa0()
{
    g_ts.flag32c = 0;
    Fn1000bff0();
    Fn1000c5d0();
    Fn1000d2f0();
    Fn10006a80();
    Fn10009770();
    Fn1000b4d0();
    Fn10009f10();
    Fn1000a740();
    g_obj->v60();
    g_obj->v7c(0);
    g_obj->v78(-1);
}

// Is anything running that must not be interrupted (zone ride in progress, sub-table switch
// pending, player busy bytes, or any mode flag)? Most new awards/modes check this first.
// FUNCTION: TBL6MAIN 0x10006000
bool Fn10006000()
{
    if (g_ts.v69c == 1)
        return true;
    if (g_ts.flag32c)
        return true;
    char* p = g_api->GetPlayer14();
    if (p[0x28])
        return true;
    if (p[0x2b])
        return true;
    if (TestFlag(1))
        return true;
    if (TestFlag(2))
        return true;
    if (TestFlag(3))
        return true;
    if (TestFlag(4))
        return true;
    if (TestFlag(5))
        return true;
    if (TestFlag(6))
        return true;
    if (TestFlag(7))
        return true;
    if (TestFlag(8))
        return true;
    if (TestFlag(9))
        return true;
    if (TestFlag(10))
        return true;
    if (TestFlag(12))
        return true;
    if (TestFlag(13))
        return true;
    if (TestFlag(14))
        return true;
    if (TestFlag(15))
        return true;
    if (TestFlag(16))
        return true;
    bool r = TestFlag(17);
    return r;
}

// Trap ride lit (flag766) and nothing else running.
// FUNCTION: TBL6MAIN 0x10006110
bool Fn10006110()
{
    if (!g_ts.flag766)
        return false;
    return !Fn10006000();
}

// FUNCTION: TBL6MAIN 0x10006130
bool Fn10006130()
{
    return g_ts.flag767;
}

// v69c is the zone ride state: 0 idle, 1 running, 2 finished, 3 start the intro once the zone anim is done.
// FUNCTION: TBL6MAIN 0x10006140
bool Fn10006140()
{
    return g_ts.v69c == 2;
}

// FUNCTION: TBL6MAIN 0x10006150
void Fn10006150()
{
    if (g_ts.v69c == 2) {
        g_ts.v69c = 0;
        NextTarget6b8();
    }
}

// FUNCTION: TBL6MAIN 0x10006170
void SetCur6b8(int v)
{
    g_ts.cur6b8 = v;
}

// FUNCTION: TBL6MAIN 0x10006180
void Fn10006180()
{
    if (g_ts.v69c == 1) {
        g_ts.v69c = 2;
        SetTimer(&g_ts.timer6b0, -1.0f, 0);
        memset(g_ts.drops, 0, 6);
        BlinkLamps3to8();
    }
}

// FUNCTION: TBL6MAIN 0x100061c0
void Fn100061c0()
{
    if (g_ts.flag767) {
        SetMode(0);
        SetFlag(11);
        g_ts.v748 = 0;
    }
}

// FUNCTION: TBL6MAIN 0x100061f0
bool Fn100061f0()
{
    bool r = TestFlag(16);
    return r;
}

// FUNCTION: TBL6MAIN 0x10006200
void Fn10006200()
{
    SetMode(1);
    Fn10006250(1);
    if (g_ts.v69c != 1)
        Fn100069d0();
}

// FUNCTION: TBL6MAIN 0x10006230
void Fn10006230()
{
    SetMode(0);
    Fn10006250(0);
    Fn10006180();
}

// Flag byte +0x116 on flipper objects 4 and 5.
// FUNCTION: TBL6MAIN 0x10006250
void Fn10006250(int b)
{
    g_api->GetFlipper(4)[0x116] = (char)b;
    g_api->GetFlipper(5)[0x116] = (char)b;
}

// FUNCTION: TBL6MAIN 0x10006290
void Fn10006290()
{
    Fn10006250(0);
    g_obj->v7c(0);
    g_obj->v78(-1);
    SetTimer(&g_ts.timer6b0, -1.0f, 0);
    g_api->Fn130(0xd79, 0, 100, 0, 0, -1);
}

// FUNCTION: TBL6MAIN 0x100062f0
void Fn100062f0(int a, const char* b, bool c, bool d)
{
    g_api->Fne0(a, b, c, d);
    if (d) {
        g_ts.v704 = -1;
        g_ts.v708 = -1;
        UpdateGates(0);
        UpdateDisplay(true);
    }
}

// Message callback for the zone ride intro; event 3 actually starts the ride.
// FUNCTION: TBL6MAIN 0x10006340
void Fn10006340(int ev)
{
    switch (ev) {
    case 1:
        g_api->Fn130(0xcf1, 0, 100, 0, 0, -1);
        g_api->Fn190(3);
        break;
    case 2:
        g_api->PlaySound13c(0x26, 0, -1);
        break;
    case 3:
        Fn100069d0();
        break;
    }
}

// Any active ball (v60 == 2) in one of the thrill-zone areas (vd4 = area id)?
// FUNCTION: TBL6MAIN 0x100063a0
bool AnyBallInZone()
{
    for (int i = 0; i < 16; i++) {
        PBBall* b = g_api->GetBallN(i);
        if (b->v78 && b->v60 == 2) {
            int z = b->vd4;
            if (z == 0x42 || z == 0x43 || z == 0x47 || z == 0x4f || z == 0x50 || z == 0x51 ||
                z == 0x52 || z == 0x53 || z == 0x54 || z == 0x56 || z == 0x57)
                return true;
        }
    }
    return false;
}

// Select thrill zone 10..14 (-1 = none): Fn38 on every zone object, Fn3c on this zone's,
// pick the TZ<n>.TBA animation (n = v6a8, 5 for any other zone) and play it.
// v6a0 is 1 while a zone animation plays, -1 while the "off" animation plays.
// DECOMP: one block-scoped buf per Fn110 path (same frame slot): a function-scope buf lets the
// DECOMP: compiler cross-jump the two Fn110 tails.
// FUNCTION: TBL6MAIN 0x10006410
void Fn10006410(int zone, bool b)
{
    g_ts.blink6b4 = zone;
    g_ts.cur6b8 = zone;
    Fn10001890();
    b = !b;
    g_api->Fn38(0x40, -1);
    g_api->Fn38(0x41, -1);
    g_api->Fn38(0x44, -1);
    g_api->Fn38(0x45, -1);
    g_api->Fn38(0x46, -1);
    g_api->Fn38(0x48, -1);
    g_api->Fn38(0x49, -1);
    g_api->Fn38(0x4a, -1);
    g_api->Fn38(0x4b, -1);
    g_api->Fn38(0x4c, -1);
    g_api->Fn38(0x4d, -1);
    g_api->Fn38(0x4e, -1);
    g_api->Fn38(0x55, -1);
    g_api->Fn38(0x58, -1);
    UpdateGates(0);
    switch (zone) {
    case 11:
        g_api->Fn3c(0x40, -1);
        g_api->Fn3c(0x41, -1);
        g_api->Fn3c(0x44, -1);
        g_api->Fn3c(0x45, -1);
        g_ts.v6a8 = 4;
        break;
    case 12:
        g_api->Fn3c(0x46, -1);
        g_api->Fn3c(0x48, -1);
        g_ts.v6a8 = 1;
        break;
    case 13:
        g_api->Fn3c(0x49, -1);
        g_api->Fn3c(0x4a, -1);
        g_api->Fn3c(0x4b, -1);
        g_api->Fn3c(0x4c, -1);
        g_api->Fn3c(0x4d, -1);
        g_api->Fn3c(0x4e, -1);
        g_ts.v6a8 = 3;
        break;
    case 14:
        g_api->Fn3c(0x55, -1);
        g_api->Fn3c(0x58, -1);
        g_ts.v6a8 = 2;
        break;
    case -1: {
        Fn100062f0(-1, 0, 1, true);
        g_ts.v6a0 = 0;
        if (g_ts.v6a8 == 0)
            return;
        char buf[32];
        sprintf(buf, "TZ%d.TBA", g_ts.v6a8);
        g_ts.v6a0 = -1;
        g_ts.v6a8 = 0;
        g_api->Fn110((int)buf, 1, 0xf, 0, 0x440000, 0x20, 1, Fn10006770, 0, 0, 0, 0, g_ts.v6a0);
        return;
    }
    default:
        g_ts.v6a8 = 5;
        break;
    }
    {
        char buf[32];
        sprintf(buf, "TZ%d.TBA", g_ts.v6a8);
        Fn100062f0(g_ts.v6a8 - 1, "TZoneZ.bmx", b, true);
        g_ts.v6a0 = 1;
        g_api->Fn110((int)buf, 1, 0xf, 0, 0x440000, 0x20, 1, Fn10006770, 0, 0, 0, 0, g_ts.v6a0);
    }
}

// AnimCb for TZ<n>.TBA: a == 0 finished, a == 1 a frame event.
// FUNCTION: TBL6MAIN 0x10006770
bool Fn10006770(int a, char* obj)
{
    if (a == 1) {
        if (g_ts.v6a8 == 5) {
            g_api->Fn88(2);
            g_api->Fn88(4);
            g_api->Fn88(5);
        }
    } else if (a == 0) {
        g_ts.v6a0 = a;
        if (g_ts.v6a8 == 2)
            Fn100082e0(true);
        g_api->Fn88(2);
        g_api->Fn88(4);
        g_api->Fn88(5);
    }
    return true;
}

// Start the intro for the current zone's ride (random message per zone); holds the ball meanwhile.
// FUNCTION: TBL6MAIN 0x10006810
void Fn10006810(PBBall* ball)
{
    if (Fn10006bc0()) {
        g_ts.v69c = 1;
        Fn10006250(1);
        int msg;
        switch (g_ts.blink6b4) {
        case 10:
            msg = g_api->Rand(4) + 0x4f98;
            break;
        case 11:
            msg = g_api->Rand(4) + 0x4f9c;
            break;
        case 12:
            msg = g_api->Rand(4) + 0x4fa0;
            break;
        case 13:
            msg = g_api->Rand(4) + 0x4fa4;
            break;
        case 14:
            msg = g_api->Rand(4) + 0x4fa8;
            break;
        default:
            return;
        }
        g_api->Fn148(0);
        if (g_ts.obj338[0x14c / 4] < 0x5a)
            msg = 0;
        g_api->Fn134(0xd32);
        g_api->Fn134(0xd28);
        g_obj->v48(5, 0x4e85, 0, 0, 0, msg, 0, 4, (int)Fn10006340, 1, 0x1000);
        g_obj->v48(5, 0x4e86, 0, 0, 0, 0, 0, 1, (int)Fn10006340, 2, 0x8000);
        g_obj->v48(4, 0, 0, 0, 0, 0, 0, 1, (int)Fn10006340, 3, 0);
        if (ball) {
            int t = g_obj->v64();
            g_api->Fn5c(ball, (float)t);
        }
    }
}

// Start the ride for zone blink6b4: 10 inverted coaster, 11..14 the Fn100070c0..Fn100080b0 modes.
// FUNCTION: TBL6MAIN 0x100069d0
void Fn100069d0()
{
    g_ts.v69c = 1;
    g_ts.v6ac++;
    Fn10006250(1);
    switch (g_ts.blink6b4) {
    case 10:
        if (!TestFlag(6))
            Fn10006bd0();
        break;
    case 11:
        if (!TestFlag(7))
            Fn100070c0();
        break;
    case 12:
        if (!TestFlag(8))
            Fn10007620();
        break;
    case 13:
        if (!TestFlag(9))
            Fn10007a80();
        break;
    case 14:
        if (!TestFlag(10))
            Fn100080b0();
        break;
    }
}

// FUNCTION: TBL6MAIN 0x10006a80
void Fn10006a80()
{
    Fn10006180();
}

// Per-frame: light ride mode on flag 11, and switch zones once no ball is inside one.
// FUNCTION: TBL6MAIN 0x10006a90
void Fn10006a90()
{
    if (TestFlag(11)) {
        if (g_ts.flag767) {
            ClearFlag(11);
        } else if (Fn10006bc0() && !g_ts.flag767) {
            ClearFlag(11);
            SetMode(1);
            g_api->Fnb8(200, 0x4b, 5000, 0x32);
            g_obj->v58(5, 0x4e7f, 3, 0);
            g_api->PlaySound13c(g_api->Rand(3) ? 6 : 7, 0, -1);
        }
    }
    if (g_ts.cur6b8 != g_ts.blink6b4 && (g_ts.flags & 0x7c0) == 0 && !AnyBallInZone() && g_ts.v6a0 == 0) {
        if (g_ts.blink6b4 != -1) {
            int c = g_ts.cur6b8;
            Fn10006410(-1, false);
            g_ts.cur6b8 = c;
        } else {
            Fn10006410(g_ts.cur6b8, false);
        }
    }
    if (g_ts.v69c == 3 && g_ts.v6a0 == 0)
        Fn10006810(0);
}

// FUNCTION: TBL6MAIN 0x10006bc0
bool Fn10006bc0()
{
    return !Fn10006000();
}

// Zone 10 ride (InvertedCoaster.tba), flag 6; 30 s timer, scores start at 50,000.
// FUNCTION: TBL6MAIN 0x10006bd0
void Fn10006bd0()
{
    g_ts.v734 = 0;
    SetFlag(6);
    g_ts.flag32c = 0;
    Fn10001870();
    g_api->Fn148(0);
    g_ts.v6bc = g_api->LoadSound("InvertedCoaster.tba");
    g_api->Fn154(g_data15560, 1);
    if (!Fn100061f0()) {
        g_api->PlaySound13c(0x24, 0, -1);
        g_obj->v4c(2, 0x4e87, 0x4e88, 0, 0x4f5f, 0, 0, 0);
    }
    // Ride over: hide the timer; otherwise (re)start the 30 s ride timer and show it.
    // DECOMP: a flag set in each arm and a second if on it (jump-threaded), v80 in both arms.
    bool done;
    if (Fn100061f0()) {
        done = true;
        g_obj->v78(-1);
    } else {
        done = false;
        SetTimer(&g_ts.timer6b0, 30.0f, Fn10006d00);
        g_obj->v78(g_ts.timer6b0);
    }
    if (done) {
        g_obj->v7c(0);
        g_obj->v80(0);
    } else {
        g_obj->v7c(1);
        g_obj->v80(0);
    }
    g_ts.v6c8 = 50000;
    Fn10006e00();
    g_api->Fn148(0xfa5);
}

// FUNCTION: TBL6MAIN 0x10006d00
void Fn10006d00()
{
    Fn10006290();
}

// End the zone 10 ride; enough hits (g_tbl1556c[obj338[0x54/4]]) lights target 10.
// FUNCTION: TBL6MAIN 0x10006d10
void Fn10006d10()
{
    if (TestFlag(6)) {
        ClearFlag(6);
        Fn10001870();
        if (Fn10006dc0() && g_ts.v734 >= g_tbl1556c[g_ts.obj338[0x54 / 4]])
            HitTarget(10);
        g_api->Fn148(0);
        g_api->FreeSound(&g_ts.v6bc, 2);
        g_api->Fn154(g_data15560, 0);
        g_obj->v60();
        g_obj->v7c(0);
        g_obj->v78(-1);
        Fn10006150();
        Do148();
    }
}

// More than 10 s since t3d0 (or clock went backwards)?
// FUNCTION: TBL6MAIN 0x10006dc0
bool Fn10006dc0()
{
    float t = g_api->GetTime();
    if (t < g_ts.t3d0 || g_ts.t3d0 + 10.0 <= t)
        return true;
    return false;
}

// Start the coaster animation, picking one of two directions (v6c4 1/2) at random.
// FUNCTION: TBL6MAIN 0x10006e00
void Fn10006e00()
{
    g_ts.v6c4 = g_api->GetState(2) ? 1 : 2;
    g_ts.flag6cc = 0;
    g_ts.v6c0 = g_api->Fn110(g_ts.v6bc, g_ts.v6c4, 0x3c, 0, 0x900000, 0x20, 0, (AnimCb)Fn10006e80, 0, 6, 0, 0, 1);
    g_api->Fn130(0xd5a, 0, 100, 0, 0, -1);
}

// Coaster animation callback (type 0 = loop done, 3 = hit). A ball hit inside the car's angle
// window bounces back and scores v6c8, which doubles per hit up to 400,000.
// FUNCTION: TBL6MAIN 0x10006e80
bool Fn10006e80(int type, TblHit* hit, PBBall* ball)
{
    if (TestFlag(6)) {
        if (type == 0) {
            if (!g_ts.flag6cc)
                g_ts.v6c8 = 50000;
            g_ts.v6c0 = 0;
            if (!Fn10006140()) {
                Fn10006e00();
                return true;
            }
        } else if (type == 3 && !g_ts.flag6cc) {
            if ((g_ts.v6c4 == 1 && (hit->angle18 < 0x5a || hit->angle18 > 0x91)) ||
                (g_ts.v6c4 == 2 && (hit->angle18 < 0x55 || hit->angle18 > 0x8e)))
                return true;
            Vec3 v;
            v.x = ball->vx * -1.0f;
            v.y = -2.0f;
            v.z = 0.0f;
            g_api->SetVelocity(ball, v.x, v.y, v.z);
            g_ts.flag6cc = 1;
            g_api->Fn130(0xd55, 0, 100, 0, 0, -1);
            g_api->PlaySound13c(0x25, 0, -1);
            g_api->AddScore(g_ts.v6c8);
            g_obj->v48(4, 0x4e89, 0, 0x4e3e, g_ts.v6c8, 0, 0, (g_ts.flags & 0x30000) ? 1 : 2, 0, 0, 0x48);
            g_api->Fn110(g_ts.v6bc, 3, 0x3c, 0, 0, 0, 1, 0, 0, 0, 0, 0, 1);
            g_ts.v6c8 *= 2;
            if (g_ts.v6c8 > 400000)
                g_ts.v6c8 = 400000;
            Fn10009bd0(ball->vel, 1.0f);
            Fn10008dd0(-1);
            g_ts.v734++;
        }
    }
    return true;
}
