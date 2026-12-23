// Tbl6Main.dll, first half: the main Thrillride table. The game loads the DLL and calls the
// exported InitTable, which hands us the TblApi callback table and gets back g_desc (the table's
// callbacks: init, per-frame update, save, cheat codes, ...). Everything else is reached through
// the exported Collide_<name> handlers (one per named collision object in the table file) and
// through timer/blink/anim callbacks. All per-game state lives in g_ts (see tbl6main.h) so the
// game can save/restore it in one block when we switch to the Tbl6A/Tbl6B sub-tables.
//
// g_ts.flags bits used here: 1..10 and 12..17 are "a mode is running" (see Is_Mode_Running);
// 6..10 are the five thrill-zone rides (zones 10..14); 11 = light the zone ride as soon as
// nothing else runs; 13/15 block several extras. Lamp and object ids are the table file's numbering.
#include <ctype.h>
#include <math.h>
#include <string.h>
#include "tbl6main.h"

TblApi* g_api;
ScoreBoardContainer* g_scoreBoard;
TableDesc g_desc; // 0x100187d0

unsigned int g_gaugeTick; // 0x100187c8
extern const int g_coasterGoal[];  // 0x1001556c
extern const char g_coasterSounds[]; // 0x10015560
extern const int g_dropFlash[];  // 0x100151e8
extern const char g_tableSounds[]; // 0x1001510c
extern Box g_stuckBoxes[4];        // 0x10015498
struct TrapAward { int msg, score, weight; };
extern TrapAward g_trapAwards[50];  // 0x10015240
extern const unsigned int g_mysteryLockChance[];  // 0x10015230 mystery thresholds [3]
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
int Get_Bit_Depth()
{
    return *(int*)(g_api->GetSettings() + 0x144);
}

// FUNCTION: TBL6MAIN 0x100011f0
void Timer_Ball_Save()
{
    g_ts.ballSaveTimer = 0;
    g_api->LampStop(0);
}

// Blink callback: lamp blink period follows the time left on ballSaveTimer (50..250).
// FUNCTION: TBL6MAIN 0x10001210
int Blink_Ball_Save()
{
    int v = 0;
    if (g_ts.ballSaveTimer)
        v = g_api->TimerLeft(g_ts.ballSaveTimer);
    v *= 50;
    return ClampInt(v, 50, 250);
}

// Start (or extend) ballSaveTimer and blink lamp 0 while it runs; ignored while tilted is set.
// FUNCTION: TBL6MAIN 0x10001250
void Start_Ball_Save(float secs)
{
    if (g_ts.ballSaveTimer) {
        if ((float)g_api->TimerLeft(g_ts.ballSaveTimer) >= secs)
            return;
        g_api->KillTimer(g_ts.ballSaveTimer);
        g_ts.ballSaveTimer = 0;
    }
    if (!g_ts.tilted) {
        g_api->Blink(0, 100, 0, 1, Blink_Ball_Save);
        g_ts.ballSaveTimer = g_api->CreateTimer(secs, Timer_Ball_Save);
        g_ts.ballSavesUsed = 0;
    }
}

// End of the 5 s jackpot window opened in TableNewBall (lamps 0x36/0x39); jackpotTimer is its timer.
// FUNCTION: TBL6MAIN 0x100012e0
void End_Jackpot_Window()
{
    if (g_ts.jackpotTimer) {
        g_ts.jackpotTimer = 0;
        g_api->LampStop(0x39);
        g_api->LampStop(0x36);
        g_api->SetLampBank(0x39, 0);
        g_api->SetLampBank(0x36, 0);
    }
}

// FUNCTION: TBL6MAIN 0x10001340
int Blink_Jackpot_Window()
{
    int v = 0;
    if (g_ts.jackpotTimer)
        v = g_api->TimerLeft(g_ts.jackpotTimer);
    v *= 50;
    return ClampInt(v, 50, 250);
}

// Timer callbacks that close short "combo" windows (ramp2Combo..ramp5Combo hold the timer handles).
// FUNCTION: TBL6MAIN 0x10001380
void Timer_Ramp2_Combo()
{
    g_ts.ramp2Combo = 0;
}

// FUNCTION: TBL6MAIN 0x10001390
void Timer_Trap1_Combo()
{
    g_ts.trap1Combo = 0;
}

// FUNCTION: TBL6MAIN 0x100013a0
void Timer_Ramp3_Combo()
{
    g_ts.ramp3Combo = 0;
}

// FUNCTION: TBL6MAIN 0x100013b0
void Timer_Trap2_Combo()
{
    g_ts.trap2Combo = 0;
}

// FUNCTION: TBL6MAIN 0x100013c0
void Timer_Ramp5_Combo()
{
    g_ts.ramp5Combo = 0;
}

// Single-ball play? The orbit/ramp combo awards are only given then.
// FUNCTION: TBL6MAIN 0x100013d0
bool Is_Single_Ball()
{
    return g_api->NumBalls() <= 1;
}

// AnimCb for the gate animations started in Update_Gates.
// FUNCTION: TBL6MAIN 0x100013f0
bool Anim_Gate(int a, char* obj)
{
    if (a == 0)
        g_api->ObjShowLast(*(int*)(obj + 0x34));
    return true;
}

// FUNCTION: TBL6MAIN 0x10001420
bool Check_Extra_Ball()
{
    bool r = g_api->CanAwardExtraBall();
    if (!r) {
        g_ts.extraBallLit = r;
        return false;
    }
    return true;
}

// Random roll against the player setting at options[0x44/4] (a percentage, 0..99).
// FUNCTION: TBL6MAIN 0x10001440
bool Roll_Extra_Ball()
{
    if (!g_api->CanAwardExtraBall())
        return false;
    return g_api->RandomRange(0, 0x63, 3) < g_ts.options[0x44 / 4];
}

// FUNCTION: TBL6MAIN 0x10001480
void Play_Hit_Speech()
{
    switch (g_api->RandUnsigned(4)) {
    case 0:
        g_api->QueueMusic(0x2a, 0, -1);
        return;
    case 1:
        g_api->QueueMusic(0x3d, 0, -1);
        return;
    case 2:
        g_api->QueueMusic(0x3e, 0, -1);
        return;
    case 3:
        g_api->QueueMusic(0x3f, 0, -1);
        return;
    }
}

// SetAmbient(0xfab) while flag 13 or 15 is running, else SetAmbient(0xfa1) (same id as g_desc.music).
// FUNCTION: TBL6MAIN 0x10001500
void Play_Table_Music()
{
    bool b = TestFlag(13) || TestFlag(15);
    if (b)
        g_api->SetAmbient(0xfab);
    else
        g_api->SetAmbient(0xfa1);
}

// Switch to the Tbl6A / Tbl6B sub-table. Our state is saved first so TableStart can reload it
// when we come back. If MusicBusy says the game is busy, retry in 2 s.
// FUNCTION: TBL6MAIN 0x10001540
void Go_Tbl6A()
{
    g_ts.modeStarting = 1;
    if (g_api->MusicBusy()) {
        g_api->SetBallTimer(0, 10.0f);
        g_api->SetBallTimer2(0, 10.0f);
        g_api->CreateTimer(2.0f, Go_Tbl6A);
        return;
    }
    SaveTableState();
    Init_Table_Reset("Tbl6A");
    g_scoreBoard->StopMode();
    g_scoreBoard->StopMessage(-1);
    g_api->EnableServe();
    g_api->SetTable("TBL6A", 2, 0);
}

// FUNCTION: TBL6MAIN 0x100015e0
void Go_Tbl6B()
{
    g_ts.modeStarting = 1;
    if (g_api->MusicBusy()) {
        g_api->SetBallTimer(0, 10.0f);
        g_api->SetBallTimer2(0, 10.0f);
        g_api->CreateTimer(2.0f, Go_Tbl6B);
        return;
    }
    SaveTableState();
    Init_Table_Reset("Tbl6B");
    g_scoreBoard->StopMode();
    g_scoreBoard->StopMessage(-1);
    g_api->EnableServe();
    g_api->SetTable("TBL6B", 2, 0);
}

// Two gauges on display 3 (SetDigit slots 2 and 3), stepped one unit per call towards their
// target (only every 6th call unless force). Slot 2: speedCountdown (speedShots while flag 12 is on),
// clamped 0..99, in half steps. Slot 3: speedMeter/5 clamped 0..19. shownCountdown/shownMeter = shown values.
// FUNCTION: TBL6MAIN 0x10001680
void Update_Gauges(bool force)
{
    if (g_gaugeTick++ % 6 == 0 || force) {
        int countdown = (g_ts.speedCountdown < 0 ? 0 : (g_ts.speedCountdown > 99 ? 99 : g_ts.speedCountdown)) * 2;
        int r = (int)(g_ts.speedMeter * 0.2f);
        int meter = r < 0 ? 0 : (r > 19 ? 19 : r);
        if (TestFlag(12))
            countdown = (g_ts.speedShots < 0 ? 0 : (g_ts.speedShots > 99 ? 99 : g_ts.speedShots)) * 2;
        if (force) {
            g_ts.shownCountdown = countdown - 1;
            g_ts.shownMeter = meter - 1;
        }
        if (countdown != g_ts.shownCountdown) {
            g_ts.shownCountdown += countdown > g_ts.shownCountdown ? 1 : -1;
            int v = g_ts.shownCountdown;
            g_api->DrawFrame(3, 2, v / 20 * 2 + 1, 0x84, -1, 0, 0);
            g_api->DrawFrame(3, 2, v % 20 + 0x16, 0x84, -1, 0, 0);
        }
        if (meter != g_ts.shownMeter) {
            g_ts.shownMeter += meter > g_ts.shownMeter ? 1 : -1;
            g_api->DrawFrame(3, 3, g_ts.shownMeter, 0x84, -1, 0, 0);
        }
    }
}


// FUNCTION: TBL6MAIN 0x100017f0
void Light_Extra_Ball()
{
    if (Check_Extra_Ball()) {
        g_ts.extraBallLit = 1;
        g_scoreBoard->Message4(5, 0x4e6a, 2, 0);
        g_api->PlaySound(0xe14, 0, 100, 0, 0, -1);
        Update_Lamps();
    }
}

// FUNCTION: TBL6MAIN 0x10001840
void Set_Lamp(int id, char on)
{
    if (on)
        g_api->LampOn(id, -1);
    else
        g_api->LampOff(id, -1);
}

// FUNCTION: TBL6MAIN 0x10001870
void Update_Trap2_Lamp()
{
    Set_Lamp(0x3a, Is_Ride_Ready() | g_ts.extraBallLit);
}

// Refresh every playfield lamp from g_ts: 9..14 letters, 0x13..0x16 lane/gate lamps,
// 0x17..0x25 the 15 target lamps (0x26 repeats target 4), plus the blinking current zone (curZone) and ride (rideSel).
// FUNCTION: TBL6MAIN 0x10001890
void Update_Lamps()
{
    int i;
    Check_Extra_Ball();
    Set_Lamp(2, g_ts.extraBallLit);
    Update_Trap2_Lamp();
    for (i = 9; i < 15; i++)
        Set_Lamp(i, g_ts.letters[i - 9]);
    for (i = 0x13; i < 0x17; i++)
        Set_Lamp(i, g_ts.laneLamps[i - 0x13]);
    for (i = 0x17; i < 0x26; i++) {
        g_api->LampStop(i);
        Set_Lamp(i, g_ts.targetLamps[i - 0x17]);
    }
    Set_Lamp(0x26, g_ts.targetLamps[0x1b - 0x17]);
    if (g_ts.curZone >= 0)
        g_api->Blink(g_ts.curZone + 0x17, 300, 0, 1, 0);
    if (g_ts.rideSel >= 0)
        g_api->Blink(g_ts.rideSel + 0x1c, 300, 0, 1, 0);
}

// Light letter i (lamp 9+i) and show the letters message with the lit-letter bitmask.
// FUNCTION: TBL6MAIN 0x10001960
void Light_Letter(int i, int, bool)
{
    if (!g_ts.letters[i]) {
        g_ts.letters[i] = 1;
        g_api->LampOn(i + 9, -1);
        g_api->Blink(i + 9, 100, 5000, 1, 0);
        g_api->PlaySound(0xd45, 0, 100, 0, 0, -1);
        unsigned int mask = 1 << (i + 8);
        for (int k = 0; k < 6; k++) {
            if (g_ts.letters[k])
                mask |= 1 << k;
        }
        g_scoreBoard->Message3T(6, i + 0x4e97, 0, 0, mask, 0, 2, 0);
    }
}

// Mark target lamp i; completing 5..9, 10..14 or all 15 lights letters 2, 1 and 0
// (all 15 also resets the bank).
// FUNCTION: TBL6MAIN 0x10001a10
void Light_Target(int i)
{
    g_ts.targetLamps[i] = 1;
    if (AllEqual(&g_ts.targetLamps[5], 5, 1))
        Light_Letter(2, 0, true);
    if (AllEqual(&g_ts.targetLamps[10], 5, 1))
        Light_Letter(1, 0, true);
    if (AllEqual(g_ts.targetLamps, 15, 1)) {
        Light_Letter(0, 0, true);
        memset(g_ts.targetLamps, 0, 15);
    }
    Update_Lamps();
}

// Move the ride selector (rideSel, 0..4) by d, skipping rides whose target lamp is lit.
// FUNCTION: TBL6MAIN 0x10001ab0
void Cycle_Ride(int d)
{
    int n = 5;
    int v = g_ts.rideSel;
    do {
        v += d;
        if (v < 0)
            v = 4;
        else if (v >= 5)
            v = 0;
        g_ts.rideSel = v;
    } while (g_ts.targetLamps[5 + v] && n-- > 0);
    Update_Lamps();
}

// Pick the next unlit zone 10..14 for nextZone.
// FUNCTION: TBL6MAIN 0x10001af0
void Next_Zone()
{
    if (g_ts.nextZone < 10 || g_ts.nextZone > 14)
        g_ts.nextZone = g_api->RandomRange(10, 14, 2);
    int n = 100;
    do {
        if (++g_ts.nextZone > 14)
            g_ts.nextZone = 10;
    } while (g_ts.targetLamps[g_ts.nextZone] && n-- > 0);
}

// FUNCTION: TBL6MAIN 0x10001b50
void Reset_Dropa_Lamps()
{
    for (int j = 0; j < 6; j++) {
        g_api->LampOff(j + 3, -1);
        g_api->Blink(j + 3, 0x113 + j * 5, 0, 1, 0);
    }
}

// m = 1 lights the thrill-zone ride (zoneRideLit, lamps 0x31/0x32), m = 0 unlights it.
// FUNCTION: TBL6MAIN 0x10001b90
void Set_Zone_Ride(int m)
{
    switch (m) {
    case 0: {
        bool r = Lights_Out_Holds_Zone();
        if (!r) {
            g_ts.zoneRideLit = r;
            ClearFlag(11);
            g_api->ShowObject(0x1c, -1);
            g_api->HideObject(0x1b, -1);
            g_api->LampOff(0x31, -1);
            g_api->LampOff(0x32, -1);
            g_api->LampStop(0x31);
            g_api->LampStop(0x32);
        }
        break;
    }
    case 1:
        ClearFlag(11);
        g_ts.zoneRideLit = 1;
        g_api->HideObject(0x1c, -1);
        g_api->ShowObject(0x1b, -1);
        if (!TestFlag(15)) {
            g_api->LampOn(0x31, -1);
            g_api->Blink(0x31, 200, 0, 1, 0);
            if (!TestFlag(16)) {
                g_api->LampOn(0x32, -1);
                g_api->Blink(0x32, 200, 0, 1, 0);
            }
            Set_Zone_Flippers(1);
        }
        break;
    }
}

// FUNCTION: TBL6MAIN 0x10001ce0
void Start_Effects()
{
    g_api->StartAnim(1, 0x1f7, 0xc, -1, 0x200000, 0, -1);
    g_api->StartAnim(1, 0x1f9, 0xc, -1, 0x200000, 0, -1);
}

// Common reset when (re)entering this table; name is the sub-table we came from ("" = none).
// FUNCTION: TBL6MAIN 0x10001d30
void Init_Table_Reset(const char* name)
{
    g_api->SetAmbient(0);
    g_ts.shownCountdown = -1;
    g_ts.shownMeter = -1;
    g_ts.leftGate = -1;
    g_ts.rightGate = -1;
    Load_Ramp_Sounds(true);
    g_api->ShadeMask(0, -1);
    if (*name) {
        g_ts.zoneAnimNum = 0;
        Set_Zone_Overlay(-1, 0, 1, 0);
        g_ts.zoneAnimState = 0;
    }
}

static const int s_vals[] = { 0, 80, 40, 120, 20, 60, 100, 140, -1 }; // -1 terminated, stored at obj+0x18

// Second half of entering the table. options[0x14c/4] (thresholds 25/50/75) sets how many 1000+i objects to spawn.
// FUNCTION: TBL6MAIN 0x10001da0
void Init_Table_Objects(const char* name)
{
    if (!*name) {
        Next_Zone();
    } else {
        int lvl = g_ts.options[0x14c / 4];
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
            int h = g_api->StartAnim(4, 1, 0xf, -1, 0, 0x20, i + 1000);
            if (h)
                *(int*)(g_api->GetAnim(h) + 0x18) = s_vals[i];
        }
        if (g_ts.options[0x14c / 4] > 0x4b)
            g_api->StartAnim(4, 2, 0xf, -1, 0, 0, 0);
    }
    Load_Ramp_Sounds(false);
    Update_Gauges(true);
    Update_Lamps();
    Update_Gates(0);
    Update_Fill_Lamps();
    Start_Effects();
}

// FUNCTION: TBL6MAIN 0x10001ea0
void Init_Table_Variant(const char* name)
{
    Init_Table_Reset(name);
    g_api->SwitchTable(name);
    Init_Table_Objects(name);
}

// Open/close the two gates (objects 10 and 11) from laneLamps[0] / laneLamps[3].
// which: 0 = both, 1 = left only, 2 = right only. leftGate/rightGate remember the last state (-1 = unknown).
// FUNCTION: TBL6MAIN 0x10001ed0
void Update_Gates(int which)
{
    if (which <= 0 || which == 1) {
        if (g_ts.laneLamps[0] && !g_ts.tilted) {
            g_api->ShowObject(10, -1);
            if (g_ts.leftGate != 0)
                g_api->ObjStartAnim(10, 1, 0x3c, 0, 0, 0, 0, Anim_Gate, 0, 0, 0, 0, 1);
            g_ts.leftGate = 0;
        } else {
            g_api->HideObject(10, -1);
            if (g_ts.leftGate != 1)
                g_api->ObjStartAnim(10, 2, 0x3c, 0, 0, 0, 0, Anim_Gate, 0, 0, 0, 0, 1);
            g_ts.leftGate = 1;
        }
    }
    if (which <= 0 || which == 2) {
        if (g_ts.laneLamps[3] && !g_ts.tilted) {
            g_api->ShowObject(11, -1);
            if (g_ts.rightGate != 0)
                g_api->ObjStartAnim(11, 1, 0x3c, 0, 0, 0, 0, Anim_Gate, 0, 0, 0, 0, 1);
            g_ts.rightGate = 0;
        } else {
            g_api->HideObject(11, -1);
            if (g_ts.rightGate != 1)
                g_api->ObjStartAnim(11, 2, 0x3c, 0, 0, 0, 0, Anim_Gate, 0, 0, 0, 0, 1);
            g_ts.rightGate = 1;
        }
    }
}

// FUNCTION: TBL6MAIN 0x10002050
void TableTilt()
{
    g_ts.tilted = 1;
    Timer_Ball_Save();
}

// Per-frame update (TableDesc::Update): run every mode's tick.
// FUNCTION: TBL6MAIN 0x10002060
void TableUpdate()
{
    Update_Gauges(false);
    Update_Kissing_Tower();
    Update_Bumper_Cars();
    Update_Falcon();
    Update_Coaster();
    Update_Thr2();
    Update_Thr3();
    Update_Thr4();
    Update_Thr5();
    Update_Speed_Meter();
    Update_Lamp_Hunt();
    Update_Hide_Seek();
    Update_Lights_Out();
    Update_Ramp2();
    Update_Ramp3();
    Update_Zones();
    Update_Unused();
}

// TableDesc::Save. The save key is (player+0x260 value + 1) << 16 | 1000.
// FUNCTION: TBL6MAIN 0x100020c0
void SaveTableState()
{
    char* p = g_api->GetGame();
    g_api->SaveState(&g_ts, sizeof(g_ts), (*(int*)(p + 0x260) + 1) << 16 | 1000);
}

// TableDesc::FlipperKey: rotate the four lane lamps (laneLamps[4..7] -> lamps 0xf..0x12) left/right.
// FUNCTION: TBL6MAIN 0x100020f0
void RotateLanes(int d)
{
    char t;
    if (d < 0) {
        t = g_ts.laneLamps[4];
        g_ts.laneLamps[4] = g_ts.laneLamps[5];
        g_ts.laneLamps[5] = g_ts.laneLamps[6];
        g_ts.laneLamps[6] = g_ts.laneLamps[7];
        g_ts.laneLamps[7] = t;
    } else if (d > 0) {
        t = g_ts.laneLamps[7];
        g_ts.laneLamps[7] = g_ts.laneLamps[6];
        g_ts.laneLamps[6] = g_ts.laneLamps[5];
        g_ts.laneLamps[5] = g_ts.laneLamps[4];
        g_ts.laneLamps[4] = t;
    }
    for (int i = 0xf; i < 0x13; i++) {
        g_api->LampOff(i, -1);
        if (g_ts.laneLamps[i - 0xf + 4])
            g_api->LampOn(i, -1);
    }
}

// FUNCTION: TBL6MAIN 0x10002190
void TableSounds(int a)
{
    g_api->LoadSounds(g_tableSounds, a);
}

// TableDesc::NewBall (ballCount counts the calls): restart the ball-save ballSaveTimer (options[0x10] secs),
// open the 5 s 0x36/0x39 jackpot window, and apply the gate setting options[0x12].
// FUNCTION: TBL6MAIN 0x100021b0
void TableNewBall()
{
    g_ts.ballSavesUsed = 0;
    bool first = g_ts.ballCount == 0;
    g_ts.ballCount++;
    if (g_ts.tilted)
        g_ts.tilted = 0;
    if (!g_api->HasExtraBall())
        g_api->LampOff(1, -1);
    else
        g_api->LampOn(1, -1);
    if (g_ts.ballSaveTimer == 0)
        Start_Ball_Save((float)g_ts.options[0x10]);
    if (g_ts.jackpotTimer == 0 && !TestFlag(13) && !TestFlag(15)) {
        g_api->SetLampBank(0x39, 1);
        g_api->SetLampBank(0x36, 1);
        g_api->Blink(0x39, 100, 0, 1, Blink_Jackpot_Window);
        g_api->Blink(0x36, 100, 0, 1, Blink_Jackpot_Window);
        g_ts.jackpotTimer = g_api->CreateTimer(5.0f, End_Jackpot_Window);
    }
    if (g_ts.options[0x12] == 1) {
        g_ts.laneLamps[3] = 1;
        g_ts.laneLamps[0] = 1;
        Update_Gates(0);
        Update_Lamps();
    }
    if (g_ts.options[0x12] == 0) {
        if (g_ts.options[0x13] == 0) {
            g_ts.laneLamps[3] = 0;
            g_ts.laneLamps[0] = 0;
        }
        Update_Gates(0);
        Update_Lamps();
    }
    if (!Is_Mode_Running() && !first)
        g_api->QueueMusic(g_api->RandUnsigned(3) + 2, 0, -1);
}

struct FlipperCfg { int d[21]; };  // 0x54 bytes, copied to flipper object +0x118
extern const FlipperCfg g_leftFlipperCfg;  // 0x10015164 left flipper settings
extern const FlipperCfg g_rightFlipperCfg;  // 0x100151b8 right flipper settings

struct FlipperObj { char pad[0x118]; FlipperCfg cfg; };

// TableDesc::Start: table init. mode 1 = coming back from a sub-table (reload the saved g_ts and
// clear all timers/sound handles, which are stale; sub 1/2 = returned from Tbl6A/Tbl6B and gets
// that ride's target), mode 2 = fresh start. Then common lamp/flipper setup.
// FUNCTION: TBL6MAIN 0x10002370
void TableStart(int mode, int sub)
{
    g_api->Zero(&g_ts, sizeof(g_ts));
    for (int i = 0x33; i <= 0x3a; i++) {
        g_api->SetLampFrames(i, 2);
        g_api->SetLampBank(i, 0);
    }
    char* pl = g_api->GetGame();
    g_ts.options = (int*)g_api->GetSettings();
    if (mode == 1) {
        g_api->LoadState(&g_ts, sizeof(g_ts), (*(int*)(pl + 0x260) + 1) << 16 | 1000);
        int zone = g_ts.curZone;
        g_ts.modeStarting = 0;
        g_ts.spareTimer1 = 0;
        g_ts.spareTimer2 = 0;
        g_ts.tilted = 0;
        g_ts.ballSaveTimer = 0;
        g_ts.timer1942 = 0;
        g_ts.ramp2Combo = 0;
        g_ts.trap1Combo = 0;
        g_ts.ramp3Combo = 0;
        g_ts.trap2Combo = 0;
        g_ts.ramp5Combo = 0;
        g_ts.jackpotTimer = 0;
        g_ts.ramp2SoundPlay = 0;
        g_ts.ramp3SoundPlay = 0;
        g_ts.ramp2Sound = 0;
        g_ts.ramp3Sound = 0;
        g_ts.lockAnim = 0;
        g_ts.lockAnimPlay = 0;
        g_ts.ramp2EndTime = 0;
        g_ts.kissTowerAnim = 0;
        g_ts.kissTowerTimer = 0;
        g_ts.bumperCarsAnim = 0;
        g_ts.bumperCarsTimer = 0;
        g_ts.lastCarSpeech = 0;
        g_ts.falconAnim = 0;
        g_ts.falconTimer = 0;
        g_ts.meterDrainTimer = 0;
        g_ts.shownCountdown = 0;
        g_ts.shownMeter = 0;
        g_ts.hideSeekAnim = 0;
        g_ts.hideSpotPlay = 0;
        g_ts.hideFindTimer = 0;
        g_ts.hideSpotTimer = 0;
        g_ts.hideCamera = 0;
        g_ts.lampHuntTimer = 0;
        g_ts.lightsOutAnim = 0;
        g_ts.coasterAnim = 0;
        g_ts.coasterPlay = 0;
        g_ts.thr3ResetTimer = 0;
        g_ts.thr3Value = 0;
        g_ts.thr5Ambience = 0;
        g_ts.thr5AmbiencePlay = 0;
        g_ts.thr5ResetTimer = 0;
        g_ts.lastOrbit = 0;
        g_ts.cfallAnim = 0;
        g_ts.zoneRideState = 0;
        g_ts.zoneAnimState = 0;
        g_ts.zoneAnimNum = 0;
        g_ts.zoneRideTimer = 0;
        g_ts.nextZone = zone;
        g_ts.curZone = -1;
        if (zone <= 0)
            Next_Zone();
        g_api->Zero(g_ts.lockTimer, sizeof(g_ts.lockTimer));
        g_api->Zero(g_ts.lockBall, sizeof(g_ts.lockBall));
        switch (sub) {
        case 1:
            Light_Target(7);
            Cycle_Ride(1);
            break;
        case 2:
            Light_Target(8);
            Cycle_Ride(1);
            break;
        }
    } else if (mode == 2) {
        g_api->LampOff(0, 0x3a);
        if (g_ts.options[0x54 / 4] <= 2)
            g_ts.rideLit = 1;
        if (g_ts.options[0x48 / 4] >= 1) {
            g_ts.laneLamps[3] = 1;
            g_ts.laneLamps[0] = 1;
        }
        if (g_ts.options[0x48 / 4] == 2) {
            g_ts.laneLamps[3] = 1;
            g_ts.laneLamps[2] = 1;
            g_ts.laneLamps[1] = 1;
            g_ts.laneLamps[0] = 1;
        }
        g_ts.speedCountdown = 50;
        g_ts.kissTowerFrame = -1;
        g_ts.nextZone = -1;
        g_ts.curZone = -1;
        g_ts.rideSel = g_api->Rand(5);
        Next_Zone();
        g_api->QueueMusic(1, 0, -1);
        g_ts.jackpotValue = 25000;
    }
    g_api->ShowObject(0x3c, -1);
    g_api->ShowObject(0x3d, -1);
    g_api->ShowObject(0x3e, -1);
    g_api->ShowObject(0x33, -1);
    g_api->ShowObject(0x32, -1);
    if (g_ts.options[0x54 / 4] > 0)
        g_api->ShowObject(0x73, -1);
    Update_Bumper_Car_Lamps();
    Select_Zone(g_ts.nextZone, true);
    g_api->EnableServe();
    g_api->DrawLampRange(0, 0x3a, 0);
    g_api->SetFlippersVisible(true);
    g_api->SetDoubleScoring(false);
    Reset_Dropa_Lamps();
    Update_Unused();
    Set_Zone_Ride(0);
    Cycle_Ride(1);
    RotateLanes(0);
    g_ts.leftGate = -1;
    g_ts.rightGate = -1;
    Load_Ramp_Sounds(true);
    Load_Ramp_Sounds(false);
    g_scoreBoard->ResetTimer();
    g_scoreBoard->SetTimerVisible(0);
    g_scoreBoard->SetTimerId(-1);
    g_scoreBoard->SetTimerFrame(0);
    g_scoreBoard->StopMode();
    g_scoreBoard->StopMessage(-1);
    if (!g_ts.introShown) {
        g_ts.introShown = 1;
        g_scoreBoard->Message3T(5, 0x4e73, 0, 0, 0x4f50, 0, 2, 0);
    }
    g_api->StartLampAttract(3);
    g_api->PlaySound(0xcf4, 0, 100, 0, 0, -1);
    Update_Gauges(true);
    Update_Lamps();
    Update_Gates(0);
    Update_Fill_Lamps();
    Start_Effects();
    if (!g_api->HasExtraBall())
        g_api->LampOff(1, -1);
    else
        g_api->LampOn(1, -1);
    char* flipper2 = g_api->GetFlipperShape(2);
    char* flipper3 = g_api->GetFlipperShape(3);
    *(int*)(flipper2 + 0xf0) = 0;
    *(float*)(flipper2 + 0xe4) = -42.0f;
    *(float*)(flipper2 + 0xec) = -42.0f;
    *(int*)(flipper3 + 0xf0) = 0;
    *(float*)(flipper3 + 0xe4) = 42.0f;
    *(float*)(flipper3 + 0xec) = 42.0f;
    g_api->GetFlipperShape(2);
    g_api->GetFlipperShape(3);
    FlipperObj* f = (FlipperObj*)g_api->GetFlipperShape(0);
    f->cfg = g_leftFlipperCfg;
    g_api->GetFlipperShape(0);
    f = (FlipperObj*)g_api->GetFlipperShape(1);
    f->cfg = g_rightFlipperCfg;
    g_api->GetFlipperShape(1);
}

// FUNCTION: TBL6MAIN 0x10002910
void Event_Jackpot()
{
    g_api->PlaySound(0xe12, 0, 100, 0, 0, -1);
    g_api->QueueMusic(5, 0, -1);
}

// Drop target bank A (ids 12..14, two drops each in dropaDown[]); lamps 3..8. While zoneRidesStarted <= 5 and
// options[0x54/4] <= 2 one hit drops both of a pair. All six: 25,000, flag 11, Add_Bonus_X(1).
// FUNCTION: TBL6MAIN 0x10002940
extern "C" void Collide_Dropa(PBBall* ball)
{
    int id = ball->m_hitObj;
    int i = id * 2 - 24;
    if (g_ts.dropaDown[i] && g_ts.dropaDown[i + 1]) {
        g_api->AddScore(10);
    } else if (g_ts.zoneRidesStarted <= 5 && g_ts.options[0x54 / 4] <= 2) {
        int lamp = i + 3;
        g_ts.dropaDown[i] = 1;
        g_ts.dropaDown[i + 1] = 1;
        g_api->AddScore(5000);
        g_api->LampStop(lamp);
        g_api->LampOn(lamp, -1);
        lamp++;
        g_api->LampStop(lamp);
        g_api->LampOn(lamp, -1);
    } else {
        i += g_ts.dropaDown[i] != 0;
        int lamp = i + 3;
        g_ts.dropaDown[i] = 1;
        g_api->AddScore(5000);
        g_api->LampStop(lamp);
        g_api->LampOn(lamp, -1);
    }
    g_api->PlaySound(0xd3b, 0, 100, 0, 0, -1);
    Build_Jackpot(id);
    g_api->ObjStartAnimSimple(ball->m_hitObj, 1, 0x1e, 0, g_dropFlash[id]);
    if (AllEqual(g_ts.dropaDown, 6, 1)) {
        memset(g_ts.dropaDown, 0, 6);
        Reset_Dropa_Lamps();
        SetFlag(11);
        g_ts.zoneLightHits = 0;
        g_api->AddScore(25000);
        g_api->PlaySound(0xd3c, 0, 100, 0, 0, 800);
        Add_Bonus_X(1, true);
    }
}

// Call AddBonusMultiplier n times and optionally show message 0x4e31 with the GetBonusMultiplier() count.
// FUNCTION: TBL6MAIN 0x10002ad0
void Add_Bonus_X(int n, bool b)
{
    for (; n > 0; n--)
        g_api->AddBonusMultiplier();
    if (b)
        g_scoreBoard->Message3T(4, 0x4e31, g_api->GetBonusMultiplier(), 0, 0, 0, 1, 0x12);
}

// Drop target bank B (ids 15..17).
// FUNCTION: TBL6MAIN 0x10002b20
extern "C" void Collide_Dropb(PBBall* ball)
{
    int id = ball->m_hitObj;
    char was = g_ts.dropbDown[id - 15];
    g_ts.dropbDown[id - 15] = 1;
    Build_Jackpot(id);
    g_api->AddScore(was ? 10 : 5000);
    g_api->PlaySound(0xd39, 0, 100, 0, 0, -1);
    g_api->ObjStartAnimSimple(ball->m_hitObj, 1, 0x1e, 0, g_dropFlash[id]);
    g_ts.speedCountdown -= 5;
    if (g_ts.speedCountdown <= 0)
        g_ts.speedCountdown = 0;
    if (AllEqual(g_ts.dropbDown, 3, 1)) {
        if (!g_ts.laneLamps[1] || !g_ts.laneLamps[2]) {
            g_scoreBoard->Message4(5, 0x4e78, 2, 0);
            g_ts.laneLamps[2] = 1;
            g_ts.laneLamps[1] = 1;
        }
        g_api->PlaySound(0xd3a, 0, 100, 0, 0, 400);
        g_ts.dropbDone = 1;
        memset(g_ts.dropbDown, 0, 3);
        Add_Bonus_X(1, true);
        Update_Lamps();
        g_ts.speedShots++;
    }
}

// Orbit award ladder on count orbitCount+add. quiet = only ask "is there an award at this count?"
// (used to find how many more orbits to the next one). Returns true if there is one.
// DECOMP: `r = true;` in every case (not once after the switch) keeps r a bool in bl to the end.
// FUNCTION: TBL6MAIN 0x10002c50
bool Check_Orbit_Award(bool quiet, int add)
{
    bool r = false;
    bool b1 = false;
    bool b2 = false;
    int score = 0;
    int msg = 0x4ec5;
    switch (g_ts.orbitCount + add - 5) {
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
            if (Roll_Extra_Ball()) {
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
            if (Can_Award_Mode()) {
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
            if (Roll_Extra_Ball()) {
                b1 = true;
                msg = 0x4ec6;
            } else {
                score = 750000;
            }
        }
        r = true;
        break;
    default:
        if (g_ts.orbitCount <= 0x4b)
            goto done;
        if ((g_ts.orbitCount - 0x4b) % 15 != 0)
            goto done;
        if (!quiet) {
            if (((g_ts.orbitCount - 0x4b) / 15) & 1) {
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
        g_scoreBoard->Message(4, 0x4ec4, 0, msg, score, 0x4f6c, 0, 2, 0, 0, 0x48);
        g_api->AddStats(1, 0, 0, 0);
        g_api->PlaySound(0xd36, 0, 100, 0, 0, -1);
        g_api->QueueMusic(0x19, 0, -1);
        if (score)
            g_api->AddScore(score);
        if (b2)
            Add_Meter_Fill(0);
        if (b1)
            Light_Extra_Ball();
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
        g_api->AddBonus(2000);
        if (!g_api->IsSoundPlaying(0xd32) && !(g_ts.flags & 0x30000) && !TestFlag(12))
            g_api->PlaySound(0xd32, 0, 100, 0, 0, -1);
        Light_Target(4);
        g_api->ObjStartAnimSimple(ball->m_hitObj, 1, 0xf, 0, 0x226);
        Hit_Lamp(ball->vx < 0.0f ? 0x37 : 0x38);
        if (g_ts.ramp2Combo && Is_Single_Ball()) {
            g_ts.trap1Combo = g_api->CreateTimer(2.0f, Timer_Trap1_Combo);
            g_api->StartSparkle(0x172, 0xb0, 0x6d6, 0x32);
        }
        if (g_ts.ramp3Combo && Is_Single_Ball()) {
            g_ts.trap2Combo = g_api->CreateTimer(2.0f, Timer_Trap2_Combo);
            g_ts.ramp5Combo = g_api->CreateTimer(2.0f, Timer_Ramp5_Combo);
            g_api->StartSparkle(0x199, 0xa0, 0x6d6, 0x32);
            g_api->StartSparkle(0x1ca, 0x8e, 0x6d6, 0x32);
        }
        if (Is_Zone_Ride_Lit() && !g_ts.ramp1Launched && !Is_Ramp2_Multiball()) {
            g_api->SetPosition(ball, -15500.0f, 20000.0f, 0.0f);
            g_api->SetVelocity(ball, -25.0f, -10.0f, 0.0f);
            Intro_Zone_Ride(ball);
        }
        g_ts.orbitCount++;
        if (!Check_Orbit_Award(false, 0)) {
            for (int i = 1; i < 100; i++) {
                if (Check_Orbit_Award(true, i)) {
                    if (!Is_Mode_Running())
                        g_scoreBoard->Message3T(4, (unsigned char)(i == 1) + 0x4ec2, i, 0, 0x4f7c, 0, 1, 0x12);
                    return;
                }
            }
        }
    }
}

// Orbit02..05: lastOrbitSensor = id of the last orbit sensor hit; 03/04 only act when it was 0x35.
// FUNCTION: TBL6MAIN 0x10003110
extern "C" void Collide_Orbit02(PBBall* ball)
{
    g_ts.lastOrbitSensor = ball->m_hitObj;
}

// FUNCTION: TBL6MAIN 0x10003120
extern "C" void Collide_Orbit03(PBBall* ball)
{
    if (g_ts.lastOrbitSensor == 0x35)
        Intro_Zone_Ride(ball);
    g_ts.lastOrbitSensor = ball->m_hitObj;
}

// FUNCTION: TBL6MAIN 0x10003150
extern "C" void Collide_Orbit04(PBBall* ball)
{
    if (g_ts.lastOrbitSensor == 0x35 && !Is_Ramp2_Multiball()) {
        g_api->SetBallTimer(ball, 1.0f);
        End_Zone_Ride();
        Set_Zone_Ride(0);
    }
    g_ts.lastOrbitSensor = ball->m_hitObj;
}

// FUNCTION: TBL6MAIN 0x100031b0
extern "C" void Collide_Orbit05(PBBall* ball)
{
    g_ts.ramp1Launched = 0;
}

// FUNCTION: TBL6MAIN 0x100031c0
extern "C" void Collide_Balltrap(PBBall* ball)
{
    g_api->SetPosition(ball, 6278.0f, 17945.0f, 380.0f);
    g_api->SetVelocity(ball, 0.0f, 0.0f, 0.0f);
}

// Ball drained. While the ball-save ballSaveTimer runs (and fewer than options[0x3c/4] saves were
// used, ballSavesUsed) the ball is relaunched instead.
// FUNCTION: TBL6MAIN 0x10003200
extern "C" void Collide_Ballout(PBBall* ball)
{
    ball->m_active = 0;
    g_api->PlaySound(0xbc4, 0, 100, 0, 0, -1);
    if (g_ts.ballSaveTimer) {
        if (!g_ts.tilted && ++g_ts.ballSavesUsed > g_ts.options[0x3c / 4]) {
            Timer_Ball_Save();
            if (g_ts.tilted)
                Timer_Ball_Save();
        }
        if (g_ts.ballSaveTimer && !g_ts.tilted) {
            Launch_Ball(ball->m_tag, 1.0f, true);
            g_api->QueueMusic(0x5b, 1, -1);
            g_scoreBoard->Interrupt3T(5, 0x4e3c, 0, 0, 0x4f6a, 0, 1, 0);
            return;
        }
    }
    if (!TestFlag(5)) {
        int n = g_api->NumBalls();
        if (n == 0) {
            End_Jackpot_Window();
            End_Modes();
            g_api->GetGame()[0x28] = 1;
            if (g_ts.timer1942) {
                g_api->SetDoubleScoring(false);
                g_api->KillTimer(g_ts.timer1942);
                g_ts.timer1942 = 0;
            }
        } else if (n > 1) {
            return;
        }
        if (!g_api->HasSavedBalls()) {
            End_Ramp2_Multiball();
            End_Ramp3_Multiball();
        }
    }
}

// FUNCTION: TBL6MAIN 0x10003350
extern "C" void Collide_Ballout01(PBBall* ball)
{
    if (!Is_Ramp2_Multiball()) {
        g_api->PlaySound(0xbc4, 0, 100, 0, 0, -1);
        g_api->SetBallTimer(ball, 1.0f);
        End_Zone_Ride();
        Set_Zone_Ride(0);
    }
}

// FUNCTION: TBL6MAIN 0x100033a0
extern "C" void Collide_Slingshotl(PBBall* ball)
{
    if (!g_ts.tilted && ball->m_kicked) {
        Cycle_Ride(-1);
        g_api->PlaySound(0xcee, 0, 100, 0, 0, -1);
        g_api->AddScore(100);
        g_api->ObjStartAnim(ball->m_hitObj, 1, 0x1e, 0, 0, 0x20, 0, 0, 0, 1, 0, 0, 1);
    }
}

// FUNCTION: TBL6MAIN 0x10003420
extern "C" void Collide_Slingshotr(PBBall* ball)
{
    if (!g_ts.tilted && ball->m_kicked) {
        Cycle_Ride(1);
        g_api->PlaySound(0xcee, 0, 100, 0, 0, -1);
        g_api->AddScore(100);
        g_api->ObjStartAnim(ball->m_hitObj, 1, 0x1e, 0, 0, 0x20, 0, 0, 0, 1, 0, 0, 1);
    }
}

// Message callback (passed to g_scoreBoard->Message with an event number): plays the matching sound.
// FUNCTION: TBL6MAIN 0x100034a0
void Message_Event(int ev)
{
    switch (ev) {
    case 1:
        switch (g_api->RandUnsigned(3)) {
        case 0:
        case 1:
            g_api->QueueMusic(0xc, 0, -1);
            return;
        case 2:
            g_api->QueueMusic(0xb, 0, -1);
            return;
        }
        return;
    case 2:
        g_api->PlaySound(0xd3e, 0, 100, 0, 0, -1);
        return;
    case 3:
        g_api->PlaySound(0xcec, 0, 100, 0, 0, -1);
        g_api->QueueMusic(0x1a, 0, -1);
        return;
    case 4:
        g_api->PlaySound(0xd3d, 0, 100, 0, 0, -1);
        g_api->PlaySound(0xd3f, 0, 100, 0, 0, 600);
        switch (g_api->RandUnsigned(4)) {
        case 0:
            g_api->QueueMusic(8, 0, -1);
            return;
        case 1:
        case 2:
            g_api->QueueMusic(9, 0, -1);
            return;
        case 3:
            g_api->QueueMusic(10, 0, -1);
            return;
        }
        return;
    case 5:
        g_api->PlaySound(0xd01, 0, 100, 0, 0, -1);
        return;
    }
}

// Random award, weighted by the case ranges of Random(0, 110). Awards that are not available now
// re-roll; after 1000 tries it falls back to 100,000 points.
// FUNCTION: TBL6MAIN 0x10003620
void Mystery_Award()
{
    int award = 0;
    int tries = 1000;
    int msg;
    int n;
    int k;
    g_scoreBoard->Message(5, 0x4e66, 0, 0, 0, 0, 0, 1, (int)Message_Event, 1, 0);
    for (;;) {
        unsigned int r = g_api->RandomRange(0, 0x6e, 1);
        if (--tries < 0)
            r = 0;
        switch (r) {
        case 0: case 1: case 2: case 3: case 4: case 5:
            goto award100k;
        case 6: case 7: case 8: case 9: case 10:
            goto award150k;
        case 11: case 12: case 13: case 14:
            goto award200k;
        case 15: case 16: case 17: case 18:
            goto award250k;
        case 19: case 20: case 21: case 22: case 23: case 24:
            goto jackpot25k;
        case 25: case 26: case 27: case 28: case 29:
            goto jackpot50k;
        case 30: case 31: case 32: case 33: case 34: case 35:
            if (!g_ts.laneLamps[1] || !g_ts.laneLamps[2])
                goto lightInlanes;
            break;
        case 36: case 37: case 38: case 39: case 40: case 41: case 42:
            goto bonusX1;
        case 43: case 44: case 45: case 46: case 47: case 48:
            goto bonusX2;
        case 49: case 50: case 51: case 52: case 53:
            goto bonusX3;
        case 54: case 55: case 56: case 57:
            goto bonusX4;
        case 58: case 59: case 60: case 61: case 62:
            if (Can_Start_Mode() && !TestFlag(11) && !g_ts.zoneRideLit)
                goto lightZoneRide;
            break;
        case 63: case 64: case 65: case 66:
            if (Can_Start_Speed_Meter())
                goto startSpeedMeter;
            break;
        case 67: case 68: case 69: case 70:
            if (!g_api->IsBonusMultiplierHeld())
                goto holdBonus;
            break;
        case 71: case 72: case 73: case 74: case 75: case 76: case 77: case 78: case 79: case 80:
            if (!g_ts.rideLit && !Is_Mode_Running())
                goto lightRide;
            break;
        case 81: case 82: case 83: case 84:
            if (!g_ts.laneLamps[0] || !g_ts.laneLamps[3])
                goto openGates;
            break;
        case 85: case 86: case 87: case 88: case 89: {
            int i = g_ts.options[0x50 / 4];
            unsigned int lim = (i >= 0 && i < 3) ? g_mysteryLockChance[i] : g_mysteryLockChance[0]; // indexed by options[0x50/4]
            if ((g_ts.flags & 0x30000) == 0 && g_api->RandUnsigned(100) < lim) {
                if (g_ts.ramp2Level < 2 && g_api->RandUnsigned(10) < 3) {
                    Advance_Ramp2();
                    return;
                }
                if (g_ts.ramp3Level < 2) {
                    Advance_Ramp3();
                    return;
                }
            }
            break;
        }
        case 90: case 91: case 92: case 93: case 94: case 95:
            if (g_ts.meterFills < 9 && !TestFlag(13) && !TestFlag2(13))
                goto meterFill1;
            break;
        case 96: case 97: case 98: case 99: case 100:
            if (g_ts.meterFills < 8 && !TestFlag(13) && !TestFlag2(13))
                goto meterFill2;
            break;
        case 101: case 102: case 103: case 104:
            if (g_ts.meterFills < 7 && !TestFlag(13) && !TestFlag2(13))
                goto meterFill3;
            break;
        case 105: case 106: case 107:
            if (g_ts.meterFills < 6 && !TestFlag(13) && !TestFlag2(13))
                goto meterFill4;
            break;
        case 108: case 109:
            if (g_ts.timer1942 == 0)
                goto start1942;
            break;
        case 110:
            if (!g_ts.extraBallLit && Roll_Extra_Ball())
                goto lightExtraBall;
            break;
        }
    }
award100k:
    g_api->AddScore(100000);
    msg = 0x4e3e;
    award = 100000;
    goto show;
award150k:
    g_api->AddScore(150000);
    msg = 0x4e3e;
    award = 150000;
    goto show;
award200k:
    g_api->AddScore(200000);
    msg = 0x4e3e;
    award = 200000;
    goto show;
award250k:
    g_api->AddScore(250000);
    msg = 0x4e3e;
    award = 250000;
    goto show;
jackpot25k:
    award = 25000;
    goto jackpot;
jackpot50k:
    award = 50000;
jackpot:
    msg = 0x4e6e;
    g_ts.jackpotValue += award;
    goto show;
lightInlanes:
    g_ts.laneLamps[2] = 1;
    g_ts.laneLamps[1] = 1;
    Update_Lamps();
    msg = 0x4e78;
    goto show;
bonusX1:
    n = 1;
bonusX:
    for (k = n; k > 0; k--)
        g_api->AddBonusMultiplier();
    g_scoreBoard->Message(4, 0x4e72, n, 0x4e31, g_api->GetBonusMultiplier(), 0, 0, 2, (int)Message_Event, 2, 0x5a);
    return;
bonusX2:
    n = 2;
    goto bonusX;
bonusX3:
    n = 3;
    goto bonusX;
bonusX4:
    n = 4;
    goto bonusX;
lightZoneRide:
    g_ts.zoneLightHits = 0;
    g_ts.flags |= 0x800;
    msg = 0x4e6b;
    goto show;
startSpeedMeter:
    g_ts.speedCountdown = 0;
    msg = 0x4e6f;
    goto show;
holdBonus:
    g_api->HoldBonusMultiplier();
    msg = 0x4e69;
    goto show;
lightRide:
    g_ts.rideLit = 1;
    if (!g_ts.rideLit) // DECOMP: dead re-test of the store (no code); its edge lays balls out after bonusX1 (wave 38)
        goto bonusX;
    Update_Lamps();
    msg = 0x4e6c;
    goto show;
openGates:
    g_ts.laneLamps[3] = 1;
    g_ts.laneLamps[0] = 1;
    Update_Lamps();
    Update_Gates(0);
    msg = 0x4e6d;
    goto show;
meterFill1:
    msg = 0x4e70;
    award = 1;
    Add_Meter_Fill(0);
    goto show;
meterFill2:
    msg = 0x4e71;
    award = 2;
    Add_Meter_Fill(0);
    Add_Meter_Fill(0);
    goto show;
meterFill3:
    msg = 0x4e71;
    award = 3;
    Add_Meter_Fill(0);
    Add_Meter_Fill(0);
    Add_Meter_Fill(0);
    goto show;
meterFill4:
    msg = 0x4e71;
    award = 4;
    Add_Meter_Fill(0);
    Add_Meter_Fill(0);
    Add_Meter_Fill(0);
    Add_Meter_Fill(0);
    goto show;
start1942:
    g_scoreBoard->Message(4, 0x4e67, 0x4e68, 0, 0, 0, 0, 3, (int)Message_Event, 2, 0);
    g_ts.timer1942 = g_api->CreateTimer(30.0f, Timer_1942);
    g_api->SetDoubleScoring(true);
    return;
lightExtraBall:
    g_ts.extraBallLit = 1;
    Update_Lamps();
    msg = 0x4e6a;
show:
    g_scoreBoard->Message(5, msg, award, 0, 0, 0, 0, 2, (int)Message_Event, 2, 0x12);
}

// timer1942 expired (30 s SetDoubleScoring mode started by Mystery_Award / the 1942 code).
// FUNCTION: TBL6MAIN 0x10003c40
void Timer_1942()
{
    g_api->SetDoubleScoring(false);
    g_ts.timer1942 = 0;
}

// Trap 1: picks one of the 50 g_trapAwards by weight, never repeating until all were given
// (trapAwardUsed). Hold time scales with g_scoreBoard->TotalTime(), cut to 60% in multiball.
// FUNCTION: TBL6MAIN 0x10003c60
extern "C" void Collide_Trap1(PBBall* ball)
{
    if (TestFlag(14)) {
        Hit_Hide_Seek_Trap(ball);
        return;
    }
    Hit_Lamp(0x39);
    if (g_ts.trap1Combo && Is_Single_Ball()) {
        g_api->AddScore(100000);
        g_scoreBoard->Message(4, 0x4e42, 0, 0x4e3e, 100000, 0, 0, 2, (int)Message_Event, 3, 0x48);
    }
    if (g_ts.jackpotTimer)
        Award_Jackpot((g_ts.trap1Jackpots++ * 5 + 25) * 2000);
    int total = 0;
    int i;
    for (i = 0; i < 50; i++) {
        if (!g_ts.trapAwardUsed[i])
            total += g_trapAwards[i].weight;
    }
    int r = g_api->RandomRange(0, total - 1, 0);
    TrapAward* sel = 0;
    for (i = 0; i < 50; i++) {
        if (!g_ts.trapAwardUsed[i]) {
            r -= g_trapAwards[i].weight;
            if (r < 0) {
                sel = &g_trapAwards[i];
                g_ts.trapAwardUsed[i] = 1;
                break;
            }
        }
    }
    g_api->AddScore(sel->score);
    g_ts.trapAwardCount++;
    if (Is_Mode_Running()) {
        g_scoreBoard->Message(4, sel->msg, 0, 0x4e3e, sel->score, 0, 0, 2, (int)Message_Event, 4, 0x48);
    } else {
        g_scoreBoard->Message(5, 0x4ede, 0, 0, 0, 0x4f70, 0, 2, (int)Message_Event, 5, 0x8000);
        g_scoreBoard->Message(7, sel->msg, 0, 0x4e3e, sel->score, 0, 0, 3, (int)Message_Event, 4, 0x48);
    }
    if (g_ts.dropbDone) {
        Mystery_Award();
        g_ts.dropbDone = 0;
    }
    int count = 0;
    for (i = 0; i < 50; i++) {
        if (g_ts.trapAwardUsed[i])
            count++;
    }
    if (++g_ts.trap1Count >= 10)
        Light_Letter(3, 0, true);
    if (count >= 50) {
        g_ts.flags2 |= 0x4000;
        memset(g_ts.trapAwardUsed, 0, 50);
    }
    int t = ClampInt(g_scoreBoard->TotalTime() - 3, 2, 12);
    if (g_api->NumBalls() > 1)
        t = t * 60 / 100;
    g_api->SetBallTimer(ball, (float)t);
    Update_Lamps();
}

// Jackpot: score plus four AddBonusMultiplier awards.
// FUNCTION: TBL6MAIN 0x10003ee0
void Award_Jackpot(int score)
{
    End_Jackpot_Window();
    g_api->AddScore(score);
    g_api->AddBonusMultiplier();
    g_api->AddBonusMultiplier();
    g_api->AddBonusMultiplier();
    g_api->AddBonusMultiplier();
    g_scoreBoard->Message(4, 0x4e3b, score, 0x4e31, g_api->GetBonusMultiplier(), 0x4f6d, 0, 2, (int)Event_Jackpot, 0, 0x5a);
}

// Timer callback (4 s after Trap2): start the ride chosen by rideSel.
// 0 kiss tower, 1 bumper cars, 2 Tbl6A, 3 Tbl6B, 4 falcon.
// FUNCTION: TBL6MAIN 0x10003f70
void Start_Ride(PBBall* ball)
{
    int m = g_ts.rideSel;
    g_ts.rideLit = 0;
    if (m < 0)
        return;
    switch (m) {
    case 0:
        g_ts.modeStarting = 0;
        Start_Kissing_Tower();
        return;
    case 1:
        g_api->SetPosition(ball, -6840.0f, 20400.0f, 380.0f);
        g_api->SetVelocity(ball, 0.0f, 0.0f, 0.0f);
        g_api->SetBallTimer(ball, 3.0f);
        g_ts.modeStarting = 0;
        Start_Bumper_Cars();
        return;
    case 2:
        Go_Tbl6A();
        return;
    case 3:
        Go_Tbl6B();
        return;
    case 4:
        g_ts.modeStarting = 0;
        Start_Falcon();
        return;
    }
}

// Trap 2: starts the ride selected by rideSel when it is lit (rideLit, Is_Ride_Ready).
// FUNCTION: TBL6MAIN 0x10004020
extern "C" void Collide_Trap2(PBBall* ball)
{
    g_api->AddScore(5000);
    g_api->PlaySound(0xd40, 0, 100, 0, 0, -1);
    if (g_ts.extraBallLit) {
        if (Check_Extra_Ball()) {
            g_api->AwardExtraBall(0x4e25, true);
            g_api->QueueMusic(0x22, 0, -1);
        }
        g_ts.extraBallLit = 0;
    }
    if (g_ts.trap2Combo && Is_Single_Ball()) {
        g_api->PlaySound(0xcf5, 0, 100, 0, 0, -1);
        g_api->AddScore(100000);
        g_api->QueueMusic(0x1a, 0, -1);
        g_scoreBoard->Message(4, 0x4e42, 0, 0x4e3e, 100000, 0, 0, 2, 0, 0, 0x48);
    }
    bool idle = true;
    if (Is_Ride_Ready()) {
        g_ts.modeStarting = 1;
        g_ts.rideLit = 0;
        idle = false;
        g_api->CreateTimerArg2(4.0f, (void (*)(int))Start_Ride, (int)ball);
        g_api->QueueMusic(0x23, 0, -1);
        g_api->PlaySound(0xcef, 0, 100, 0, 0, -1);
        g_api->StartLampAttract(3);
        g_scoreBoard->Message(5, 0x4e9d, 0, 0, 0, 0, 0, 4, 0, 0, 0x8000);
    }
    Update_Lamps();
    int t = ClampInt(g_scoreBoard->TotalTime(), 2, 12);
    if (g_api->NumBalls() > 1)
        t = t * 60 / 100;
    if (!idle && t < 4)
        t = 4;
    if (t > 0)
        g_api->SetBallTimer(ball, (float)t);
    Hit_Lamp(0x3a);
}

// FUNCTION: TBL6MAIN 0x10004230
extern "C" void Collide_Watersplash(PBBall* ball)
{
    if (g_ts.options[0x14c / 4] >= 50 && !TestFlag(13) && !TestFlag(15) && !g_ts.cfallAnim)
        g_api->StartAnimEx(4, 2, 0x1e, 0, 0, 0, 0x2bc, 0, 0, 0, 0, 0, 1);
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
    g_api->PutOnWire(ball, 0x25, s, 7.0f);
    g_ts.ramp1Launched = 1;
}

// FUNCTION: TBL6MAIN 0x10004330
extern "C" void Collide_Spline_Ball_Launch(PBBall* ball)
{
    if (ball->m_wireEnd == 1)
        Collide_Ramp1Target(ball);
}

// Relaunch the plunger ball on spline 0x74; t is scaled by 300 and clamped to 200..400.
// FUNCTION: TBL6MAIN 0x10004350
void Launch_Ball(int v, float t, bool snd)
{
    t = ClampF(t * 300.0f, 200.0f, 400.0f);
    PBBall* b = g_api->GetBall();
    b->m_tag = v;
    g_api->PutOnWire(b, 0x74, t, 4.0f);
    if (snd)
        g_api->PlaySound(0xceb, 0, 100, 0, 0, -1);
}

// FUNCTION: TBL6MAIN 0x100043e0
extern "C" void Collide_Ramp2(PBBall* ball)
{
    if (!g_api->IsSoundPlaying(0xd1e) && !g_api->IsSoundPlaying(0xd1f))
        g_api->PlaySound(0xd1e, 0, 100, 0, 0, -1);
}

// FUNCTION: TBL6MAIN 0x10004430
extern "C" void Collide_Ramp2_Target(PBBall* ball)
{
    Add_Speed(ball->vel, 1.0f);
    Hit_Lamp(0x33);
    Light_Target(0);
    Ramp2_Jackpot(0x26);
    if (!Is_Mode_Running())
        g_scoreBoard->Message(4, 0x4e74, 0, 0x4e3e, 25000, 0x4f78, 0, 1, 0, 0, 0x48);
    g_api->AddScore(25000);
    g_api->AddBonus(2000);
    if (!g_api->IsSoundPlaying(0xd1f))
        g_api->PlaySound(0xd1f, 0, 100, 0, 0, -1);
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
    g_api->PutOnWire(ball, 0x28, r, 5.0f);
}

// FUNCTION: TBL6MAIN 0x100045c0
extern "C" void Collide_Ramp2_Spline(PBBall* ball)
{
    if (ball->m_wireEnd == 1) {
        g_api->SetVelocity(ball, 0.0f, 0.0f, 0.0f);
        if (Is_Single_Ball())
            g_ts.ramp2Combo = g_api->CreateTimer(3.0f, Timer_Ramp2_Combo);
    }
}

// FUNCTION: TBL6MAIN 0x10004600
extern "C" void Collide_Ramp3_Target(PBBall* ball)
{
    Add_Speed(ball->vel, 1.0f);
    Hit_Lamp(0x34);
    Light_Target(1);
    Ramp3_Jackpot();
    if (!Is_Mode_Running())
        g_scoreBoard->Message(4, 0x4e75, 0, 0x4e3e, 25000, 0x4f79, 0, 1, 0, 0, 0x48);
    g_api->AddScore(25000);
    g_api->AddBonus(2000);
    g_api->PlaySound(g_api->RandUnsigned(3) + 0xd0c, 0, 100, 0, 0, -1);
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
    g_api->PutOnWire(ball, 0x2b, r, 6.0f);
}

// FUNCTION: TBL6MAIN 0x10004780
extern "C" void Collide_Ramp3_Spline(PBBall* ball)
{
    if (ball->m_wireEnd == 1) {
        g_api->SetVelocity(ball, 0.0f, 0.0f, 0.0f);
        if (Is_Single_Ball())
            g_ts.ramp3Combo = g_api->CreateTimer(3.0f, Timer_Ramp3_Combo);
    }
    if (ball->m_wireEnd == 0 && !TestFlag(13) && !TestFlag(15) && ball->m_wireSeg != ball->m_lastWireSeg) {
        int m;
        ball->m_lastWireSeg = ball->m_wireSeg;
        switch (ball->m_wireSeg) {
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
        g_api->StartAnimEx(4, m + 1, 0x1e, 0, 0, 0, 0x2bc, 0, 0, 0, 0, 0, 1);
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
    g_api->PutOnWire(ball, 0x2e, r, 6.0f);
    if (!TestFlag(13) && !TestFlag(15)) {
        int p = Get_Bit_Depth();
        g_api->ObjStartAnimSimple(0x2c, 1, p != 8 ? 0x1e : 0xf, 0, 0x20e);
    }
    Add_Speed(ball->vel, 1.0f);
    Hit_Lamp(0x35);
    Lock_Ball(ball);
    Light_Target(2);
    if (!Is_Mode_Running())
        g_scoreBoard->Message(4, 0x4e76, 0, 0x4e3e, 25000, 0x4f7a, 0, 1, 0, 0, 0x48);
    g_api->AddScore(25000);
    g_api->AddBonus(2000);
    if (!g_api->IsSoundPlaying(0xd28) && !g_api->IsSoundPlaying(0xd32) && !TestFlag(16) && !TestFlag(12))
        g_api->PlaySound(0xd28, 0, 100, 0, 0, -1);
}

// FUNCTION: TBL6MAIN 0x10004aa0
extern "C" void Collide_Ramp4_Spline(PBBall* ball)
{
    if (ball->m_wireEnd == 1)
        g_api->SetVelocity(ball, 0.0f, 0.0f, 0.0f);
}

// Ramp 5 award ladder on count ramp5Count+add; same quiet/return contract as Check_Orbit_Award.
// FUNCTION: TBL6MAIN 0x10004ac0
bool Check_Ramp5_Award(bool quiet, int add)
{
    bool ret = false;
    bool flag = false;
    int award = 0;
    // DECOMP: `ret = true;` in every case as in Check_Orbit_Award. The 1000000 award is ONE store (label
    // big in case 22, the other paths goto it): fewer award refs put msg in ebp and award on the stack.
    int msg = 0x4ec5;
    int i = 0;
    switch (g_ts.ramp5Count + add) {
    case 3:
        if (!quiet)
            award = 500000;
        ret = true;
        break;
    case 7:
        if (!quiet) {
            if (Can_Award_Mode()) {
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
                int r = g_api->RandUnsigned(6);
                if (!g_ts.letters[5] && g_api->RandUnsigned(100) < 0x32 && i == 0)
                    r = 5;
                if (!g_ts.letters[r]) {
                    Light_Letter(r, 1, false);
                    g_api->StartLampAttract(3);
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
            if (Roll_Extra_Ball()) {
                flag = true;
                msg = 0x4ec6;
            } else {
                goto big;
            }
        }
        ret = true;
        break;
    default:
        if (g_ts.ramp5Count <= 0x1b || (g_ts.ramp5Count - 0x1b) % 5 != 0)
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
            Light_Extra_Ball();
        g_scoreBoard->Message(4, 0x4ec1, 0, msg, award, 0x4f6e, 0, 2, 0, 0, 0x48);
        g_api->AddStats(0, 1, 0, 0);
        g_api->PlaySound(0xced, 0, 100, 0, 0, -1);
        g_api->QueueMusic(g_api->RandUnsigned(3) ? 0x17 : 0x18, 0, -1);
    }
done:
    return ret;
}

// FUNCTION: TBL6MAIN 0x10004d00
extern "C" void Collide_Ramp5Target(PBBall* ball)
{
    if (g_ts.jackpotTimer)
        Award_Jackpot((g_ts.ramp5Jackpots++ * 5 + 15) * 10000);
    if (g_ts.ramp5Combo && Is_Single_Ball()) {
        g_api->PlaySound(0xcf5, 0, 100, 0, 0, -1);
        g_api->AddScore(200000);
        g_api->QueueMusic(0x1a, 0, -1);
        g_scoreBoard->Message(4, 0x4e42, 0, 0x4e3e, 200000, 0, 0, 2, 0, 0, 0x48);
    }
    Ramp2_Jackpot(0x2f);
    Add_Speed(ball->vel, 2.0f);
    Hit_Lamp(0x36);
    g_api->PlaySound(0xd2e, 0, 100, 0, 0, -1);
    Vec3 v = ball->vel;
    float s = (float)sqrt(v.y * v.y + v.x * v.x) * 1.5f;
    if (s < 10.0f)
        s = 10.0f;
    else if (s > 350.0f)
        s = 350.0f;
    g_api->PutOnWire(ball, 0x31, s, 3.0f);
    if (s > 150.0f) {
        g_api->AddScore(25000);
        g_api->AddBonus(2000);
        Light_Target(3);
        g_ts.ramp5Count++;
        if (!Check_Ramp5_Award(false, 0)) {
            for (int i = 1; i < 100; i++) {
                if (Check_Ramp5_Award(true, i)) {
                    if (!Is_Mode_Running())
                        g_scoreBoard->Message3T(4, (bool)(i == 1) + 0x4ebf, i, 0, 0x4f6f, 0, 1, 0x12);
                    return;
                }
            }
        }
    }
}

// Inlane/outlane rollovers (ids 4..7 -> laneLamps[4..7]). A lit gate lamp moves across to
// the other lamp of its pair; options[0x12] == 2 keeps both lit. Gates follow 5 s later.
// FUNCTION: TBL6MAIN 0x10004f30
extern "C" void Collide_Rollovr(PBBall* ball)
{
    int i = ball->m_hitObj - 4;
    if (g_ts.tilted) {
        Update_Gates(0);
        return;
    }
    bool two = g_ts.options[0x12] == 2;
    char old0 = g_ts.laneLamps[0];
    char old3 = g_ts.laneLamps[3];
    switch (ball->m_hitObj - 4) {
    case 0:
        if (g_ts.laneLamps[0]) {
            if (!two)
                g_ts.laneLamps[0] = 0;
            if (!g_ts.laneLamps[1])
                g_ts.laneLamps[1] = 1;
        }
        if (!g_ts.laneLamps[4 + i])
            g_api->PlaySound(0xcf3, 0, 100, 0, 0, -1);
        break;
    case 1:
        if (g_ts.laneLamps[1]) {
            if (!g_ts.laneLamps[0])
                g_ts.laneLamps[0] = 1;
            if (!two)
                g_ts.laneLamps[1] = 0;
        }
        if (!g_ts.laneLamps[4 + i])
            g_api->PlaySound(0xcf3, 0, 100, 0, 0, -1);
        break;
    case 2:
        if (g_ts.laneLamps[2]) {
            if (!g_ts.laneLamps[3])
                g_ts.laneLamps[3] = 1;
            if (!two)
                g_ts.laneLamps[2] = 0;
        }
        if (!g_ts.laneLamps[4 + i])
            g_api->PlaySound(0xcf3, 0, 100, 0, 0, -1);
        break;
    case 3:
        if (g_ts.laneLamps[3]) {
            if (!two)
                g_ts.laneLamps[3] = 0;
            if (!g_ts.laneLamps[2])
                g_ts.laneLamps[2] = 1;
        }
        if (!g_ts.laneLamps[4 + i])
            g_api->PlaySound(0xcf3, 0, 100, 0, 0, -1);
        break;
    }
    if (old0 != g_ts.laneLamps[0])
        g_api->CreateTimerArg2(5.0f, Update_Gates, 1);
    if (old3 != g_ts.laneLamps[3])
        g_api->CreateTimerArg2(5.0f, Update_Gates, 2);
    g_api->AddScore(1000);
    g_ts.laneLamps[4 + i] = 1;
    if (AllEqual(&g_ts.laneLamps[4], 4, 1)) {
        *(int*)&g_ts.laneLamps[4] = 0; // clear all four lane lamps
        g_api->PlaySound(0xd38, 0, 100, 0, 0, -1);
        g_scoreBoard->Message4(4, 0x4e79, 2, 0);
        Add_Bonus_X(2, true);
        g_ts.rideLit = 1;
    }
    RotateLanes(0);
    Update_Lamps();
}

// Kickbacks 8 (left) and 9 (right): fire straight up from the outlane.
// FUNCTION: TBL6MAIN 0x10005120
extern "C" void Collide_Kickback(PBBall* ball)
{
    g_api->PlaySound(0xce9, 0, 100, 0, 0, -1);
    g_api->ObjStartAnimSimple(ball->m_hitObj, 1, 0x14, 0, 0);
    g_api->SetVelocity(ball, 0.0f, 250.0f, 0.0f);
    switch (ball->m_hitObj) {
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
        v = g_api->RandUnsigned(2) ? -70 : 70;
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
    ball->m_kicked = 1;
    ball->m_hitObj = 0x13;
    Collide_Slingshotr(ball);
}

// FUNCTION: TBL6MAIN 0x10005340
extern "C" void Collide_Flipper_Left_Floor_Target(PBBall* ball)
{
    g_api->SetPosition(ball, -2918.4f, 6144.0f, 0.0f);
    g_api->SetVelocity(ball, 60.0f, 60.0f, 0.0f);
    ball->m_kicked = 1;
    ball->m_hitObj = 0x12;
    Collide_Slingshotl(ball);
}

// TableDesc::End: table shutdown, free every sound we loaded.
// FUNCTION: TBL6MAIN 0x10005390
void TableEnd()
{
    Load_Ramp_Sounds(false);
    g_api->FreeAnim(&g_ts.ramp2Sound, 0);
    g_api->FreeAnim(&g_ts.ramp3Sound, 0);
    g_api->FreeAnim(&g_ts.lockAnim, 0);
    g_api->FreeAnim(&g_ts.kissTowerAnim, 0);
    g_api->FreeAnim(&g_ts.bumperCarsAnim, 0);
    g_api->FreeAnim(&g_ts.falconAnim, 0);
    g_api->FreeAnim(&g_ts.hideSeekAnim, 0);
    g_api->FreeAnim(&g_ts.lightsOutAnim, 0);
    g_api->FreeAnim(&g_ts.coasterAnim, 0);
    g_api->FreeAnim(&g_ts.thr5Ambience, 0);
    g_api->FreeAnim(&g_ts.cfallAnim, 0);
}

// TableDesc::BallStuck, per-ball check. m_stuck counts frames the ball has been stuck (30 per second):
// after 20 s it is moved out of the two g_stuckBoxes pockets, at 300/600/900 frames it gets a
// nudge, and past 0x546 frames (single ball) or 0xa8c frames it gets RemoveBall and a relaunch.
// FUNCTION: TBL6MAIN 0x10005460
void TableBallStuck(PBBall* ball)
{
    float t = ball->m_stuck * 0.033333335f;
    bool act = ball->m_active && !ball->m_parked;
    if (!act)
        return;
    if (t > 20.0f) {
        if (((InBoxBool)InBox)(&g_stuckBoxes[0], ball)) {
            g_api->SetPosition(ball, -5900.0f, 9000.0f, 0.0f);
            g_api->SetVelocity(ball, 0.0f, 0.0f, 0.0f);
        }
        if (((InBoxBool)InBox)(&g_stuckBoxes[1], ball)) {
            g_api->SetPosition(ball, 5900.0f, 9000.0f, 0.0f);
            g_api->SetVelocity(ball, 0.0f, 0.0f, 0.0f);
        }
    }
    if (((InBoxBool)InBox)(&g_stuckBoxes[2], ball) || ((InBoxBool)InBox)(&g_stuckBoxes[3], ball))
        return;
    int d = ball->m_stuck;
    if (d == 300) {
        Nudge_Ball((float*)ball, 50);
        return;
    }
    if (d == 600) {
        Nudge_Ball((float*)ball, 75);
        return;
    }
    if (d == 900) {
        Nudge_Ball((float*)ball, 100);
        return;
    }
    if ((d > 0x546 && g_api->NumBalls() <= 1) || ball->m_stuck > 0xa8c) {
        int v = ball->m_tag;
        g_api->RemoveBall(ball);
        Launch_Ball(v, 1.0f, true);
    }
}

// Random nudge: writes vx/vy of the ball (out) at n percent strength.
// FUNCTION: TBL6MAIN 0x100055c0
void Nudge_Ball(float* out, unsigned int n)
{
    out[0] = (float)((25 - g_api->RandUnsigned(0x32)) * n / 100);
    out[1] = (float)((g_api->RandUnsigned(0x32) + 50) * n / 100);
}

// FUNCTION: TBL6MAIN 0x10005640
extern "C" void Collide_Falcon_Wall(PBBall* ball)
{
}

// TableDesc::Query.
// FUNCTION: TBL6MAIN 0x10005650
int TableQuery()
{
    return 0;
}

// TableDesc::Cheat: cheat codes typed during play. Each string is the code with a junk char after
// every letter (see StrEqWide). Returns 0 = not ours, 1 = known but not allowed now,
// 2 = accepted, 3 = accepted (message only if the player's show-cheats byte +0x58 is set).
// FUNCTION: TBL6MAIN 0x10005660
int TableCheat(const char* cmd, int* snd, int unused, const char** msg)
{
    char show = g_api->GetGame()[0x58];
    if (StrEqWide(cmd, "S5p^i1l1l1sx")) { // SPILLS
        if (show)
            *msg = g_emptyStr;
        g_ts.speedCountdown = 0;
        return 3;
    }
    if (StrEqWide(cmd, "M5o0OF")) { // MOO
        *msg = g_emptyStr;
        g_api->GetGame()[0x59] = 1;
        return 2;
    }
    if (StrEqWide(cmd, "g/O#TTm1I1l1k)")) { // GOTMILK
        *msg = g_emptyStr;
        *snd = 0xd4e;
        if (g_ts.cfallAnim == 0) {
            g_ts.cfallAnim = g_api->LoadAnim("CFall.tba");
            g_api->StartSoundAnim(g_ts.cfallAnim, 1, 0xc, -1, 0xa00000, 0, 0x3e7, Sound_CFall, 0, 0, 0, 0, 1);
        }
        return 2;
    }
    if (StrEqWide(cmd, "F@wwE5r6K0")) { // FWERK
        *msg = g_emptyStr;
        if (!TestFlag(13))
            return 1;
        g_ts.lampHuntState = 1;
        g_ts.effectsLeft = 2500;
        return 2;
    }
    if (StrEqWide(cmd, "I1MaA5BCO0z^o#")) { // IMABOZO
        if (show)
            *msg = g_emptyStr;
        Start_Ball_Save(180.0f);
        return 3;
    }
    if (StrEqWide(cmd, "O0p6E&n+S5E!S5a MXE ")) { // OPENSESAME
        if (show)
            *msg = g_emptyStr;
        g_ts.zoneLightHits = 0;
        g_ts.flags |= 0x800;
        return 3;
    }
    if (StrEqWide(cmd, "t1O2N^yJ")) { // TONY
        if (g_ts.zoneRideState == 1)
            return 1;
        if (show)
            *msg = g_emptyStr;
        Set_Next_Zone(10);
        return 3;
    }
    if (StrEqWide(cmd, "Z$eNr5O3g?")) { // ZEROG
        if (g_ts.zoneRideState == 1)
            return 1;
        if (show)
            *msg = g_emptyStr;
        Set_Next_Zone(11);
        return 3;
    }
    if (StrEqWide(cmd, "SSSsSssSSs")) { // SSSSS
        if (g_ts.zoneRideState == 1)
            return 1;
        if (show)
            *msg = g_emptyStr;
        Set_Next_Zone(12);
        return 3;
    }
    if (StrEqWide(cmd, "I2m*D9I5ZZZZy@")) { // IMDIZZY
        if (g_ts.zoneRideState == 1)
            return 1;
        if (show)
            *msg = g_emptyStr;
        Set_Next_Zone(13);
        return 3;
    }
    if (StrEqWide(cmd, "M!O2O3n~")) { // MOON
        if (g_ts.zoneRideState == 1)
            return 1;
        if (show)
            *msg = g_emptyStr;
        Set_Next_Zone(14);
        return 3;
    }
    if (StrEqWide(cmd, "S5m#O1O2CDhi")) { // SMOOCH
        if (!Can_Start_Mode())
            return 1;
        if (show)
            *msg = g_emptyStr;
        Start_Kissing_Tower();
        return 3;
    }
    if (StrEqWide(cmd, "nJg4R3i1nJd9")) { // NGRIND
        if (!Can_Start_Mode())
            return 1;
        if (show)
            *msg = g_emptyStr;
        Start_Bumper_Cars();
        return 3;
    }
    if (StrEqWide(cmd, "FflxyxW5I1t)h(MWe$")) { // FLYWITHME
        if (!Can_Start_Mode())
            return 1;
        if (show)
            *msg = g_emptyStr;
        Start_Falcon();
        return 3;
    }
    if (StrEqWide(cmd, "c[o7O]L#i tY")) { // COOLIT
        if (Is_Mode_Running())
            return 1;
        if (show)
            *msg = g_emptyStr;
        Go_Tbl6A();
        return 3;
    }
    if (StrEqWide(cmd, "I1ftU{BDuxI2l*d i2TR")) { // IFUBUILDIT
        if (Is_Mode_Running())
            return 1;
        if (show)
            *msg = g_emptyStr;
        Go_Tbl6B();
        return 3;
    }
    if (StrEqWide(cmd, "ABf4t EDr DEaxR^kn")) { // AFTERDARK
        if (show)
            *msg = g_emptyStr;
        g_ts.flags2 |= 0x2000;
        return 3;
    }
    if (StrEqWide(cmd, "O1x9E nmffr EEEE")) { // OXENFREE
        if (show)
            *msg = g_emptyStr;
        g_ts.flags2 |= 0x4000;
        return 3;
    }
    if (StrEqWide(cmd, "EqDxi1S5o2N<")) { // EDISON
        if (show)
            *msg = g_emptyStr;
        memset(g_ts.letters, 1, 6);
        return 3;
    }
    if (StrEqWide(cmd, "n6I2G H>TRONWxL<")) { // NIGHTOWL
        if (show)
            *msg = g_emptyStr;
        g_ts.lampHuntHold = 1;
        return 3;
    }
    if (StrEqWide(cmd, "bRE#n+D|eTRX")) { // BENDER
        if (show)
            *msg = g_emptyStr;
        g_ts.laneLamps[3] = 1;
        g_ts.laneLamps[0] = 1;
        Update_Lamps();
        Update_Gates(0);
        return 3;
    }
    if (StrEqWide(cmd, "12904623")) { // 1942
        if (show)
            *msg = g_emptyStr;
        if (g_ts.timer1942 == 0) {
            g_scoreBoard->Message(4, 0x4e67, 0x4e68, 0, 0, 0, 0, 3, (int)Message_Event, 2, 0);
            g_ts.timer1942 = g_api->CreateTimer(30.0f, Timer_1942);
            g_api->SetDoubleScoring(true);
        }
        return 3;
    }
    if (StrEqWide(cmd, "e N5jxO0y$")) { // ENJOY
        if (show)
            *msg = g_emptyStr;
        g_ts.rideLit = 1;
        Update_Lamps();
        return 3;
    }
    if (StrEqWide(cmd, "m@O0r$EX")) { // MORE
        if (show)
            *msg = g_emptyStr;
        Light_Extra_Ball();
        return 3;
    }
    if (StrEqWide(cmd, "PRLXU3S415")) { // PLUS1
        if (show)
            *msg = g_emptyStr;
        Add_Bonus_X(1, true);
        return 3;
    }
    if (StrEqWide(cmd, "h0OXL1d#i1t=")) { // HOLDIT
        if (show)
            *msg = g_emptyStr;
        g_api->HoldBonusMultiplier();
        return 3;
    }
    if (StrEqWide(cmd, "TxP5l1i1V7E2S5")) { // TPLIVES
        if (show)
            *msg = g_emptyStr;
        g_api->AwardExtraBall(0x4e25, false);
        return 3;
    }
    if (StrEqWide(cmd, "G5I1mMm3E3")) { // GIMME
        if (show)
            *msg = g_emptyStr;
        Mystery_Award();
        return 3;
    }
    if (StrEqWide(cmd, "p6I1N*")) { // PIN
        for (int tries = 0; tries < 1000; tries++) {
            int r = g_api->Rand(6);
            if (!g_ts.letters[5] && g_api->RandUnsigned(100) < 50 && tries == 0)
                r = 5;
            if (!g_ts.letters[r]) {
                Light_Letter(r, 1, false);
                g_api->StartLampAttract(3);
                break;
            }
        }
        if (show)
            *msg = g_emptyStr;
        return 3;
    }
    if (StrEqWide(cmd, "L5o8C-kTr C@")) { // LOCKRC
        if (show)
            *msg = g_emptyStr;
        Advance_Ramp2();
        return 3;
    }
    if (StrEqWide(cmd, "L5o8C-kTLOFT")) { // LOCKLF
        if (show)
            *msg = g_emptyStr;
        Advance_Ramp3();
        return 3;
    }
    return 0;
}

// Sound callback for CFall.tba (GOTMILK): remaps event angle 0x49 to 0xd.
// FUNCTION: TBL6MAIN 0x10005e60
bool Sound_CFall(int type, TblHit* hit, PBBall* ball)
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
    g_scoreBoard = api->GetScoreBoard();
    g_desc.tableNum = 1;
    g_desc.animCycle = 6;
    g_desc.numLights = 0x3b;
    g_desc.numAmbients = 0;
    g_desc.reserved10 = 0;
    g_desc.launchSound = 0xceb;
    g_desc.plungerSound = 0;
    g_desc.launchMin = 1200.0f;
    g_desc.launchMax = 1200.0f;
    g_desc.Start = (void*)TableStart;
    g_desc.NewBall = (void*)TableNewBall;
    g_desc.Save = (void*)SaveTableState;
    g_desc.Tilt = (void*)TableTilt;
    g_desc.Update = (void*)TableUpdate;
    g_desc.End = (void*)TableEnd;
    g_desc.Cheat = (void*)TableCheat;
    g_desc.Sounds = (void*)TableSounds;
    g_desc.FlipperKey = (void*)RotateLanes;
    g_desc.Query = (void*)TableQuery;
    g_desc.BallStuck = (void*)TableBallStuck;
    g_desc.reserved50 = 0;
    g_desc.music = 0xfa1;
    g_desc.maxSavedBalls = 3;
    g_desc.extraBallSound = 0xe11;
    g_desc.extraBallLamp = 1;
    g_desc.extraBallMusic = 0;
    g_desc.revision = 0x2c;
    *out = &g_desc;
}

// End of ball: stop every running mode.
// FUNCTION: TBL6MAIN 0x10005fa0
void End_Modes()
{
    g_ts.modeStarting = 0;
    Drop_Kissing_Tower();
    Stop_Bumper_Cars();
    Stop_Falcon();
    Stop_Zone_Ride();
    End_Speed_Meter();
    End_Lights_Out();
    End_Hide_Seek();
    End_Lamp_Hunt();
    g_scoreBoard->StopMode();
    g_scoreBoard->SetTimerVisible(0);
    g_scoreBoard->SetTimerId(-1);
}

// Is anything running that must not be interrupted (zone ride in progress, sub-table switch
// pending, player busy bytes, or any mode flag)? Most new awards/modes check this first.
// FUNCTION: TBL6MAIN 0x10006000
bool Is_Mode_Running()
{
    if (g_ts.zoneRideState == 1)
        return true;
    if (g_ts.modeStarting)
        return true;
    char* p = g_api->GetGame();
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

// Trap ride lit (rideLit) and nothing else running.
// FUNCTION: TBL6MAIN 0x10006110
bool Is_Ride_Ready()
{
    if (!g_ts.rideLit)
        return false;
    return !Is_Mode_Running();
}

// FUNCTION: TBL6MAIN 0x10006130
bool Is_Zone_Ride_Lit()
{
    return g_ts.zoneRideLit;
}

// zoneRideState is the zone ride state: 0 idle, 1 running, 2 finished, 3 start the intro once the zone anim is done.
// FUNCTION: TBL6MAIN 0x10006140
bool Is_Zone_Ride_Done()
{
    return g_ts.zoneRideState == 2;
}

// FUNCTION: TBL6MAIN 0x10006150
void Reset_Zone_Ride()
{
    if (g_ts.zoneRideState == 2) {
        g_ts.zoneRideState = 0;
        Next_Zone();
    }
}

// FUNCTION: TBL6MAIN 0x10006170
void Set_Next_Zone(int v)
{
    g_ts.nextZone = v;
}

// FUNCTION: TBL6MAIN 0x10006180
void End_Zone_Ride()
{
    if (g_ts.zoneRideState == 1) {
        g_ts.zoneRideState = 2;
        SetTimer(&g_ts.zoneRideTimer, -1.0f, 0);
        memset(g_ts.dropaDown, 0, 6);
        Reset_Dropa_Lamps();
    }
}

// FUNCTION: TBL6MAIN 0x100061c0
void Unlight_Zone_Ride()
{
    if (g_ts.zoneRideLit) {
        Set_Zone_Ride(0);
        SetFlag(11);
        g_ts.zoneLightHits = 0;
    }
}

// FUNCTION: TBL6MAIN 0x100061f0
bool Is_Ramp2_Multiball()
{
    bool r = TestFlag(16);
    return r;
}

// FUNCTION: TBL6MAIN 0x10006200
void Open_Zone_Ride()
{
    Set_Zone_Ride(1);
    Set_Zone_Flippers(1);
    if (g_ts.zoneRideState != 1)
        Start_Zone_Ride();
}

// FUNCTION: TBL6MAIN 0x10006230
void Close_Zone_Ride()
{
    Set_Zone_Ride(0);
    Set_Zone_Flippers(0);
    End_Zone_Ride();
}

// Flag byte +0x116 on flipper objects 4 and 5.
// FUNCTION: TBL6MAIN 0x10006250
void Set_Zone_Flippers(int b)
{
    g_api->GetFlipper(4)[0x116] = (char)b;
    g_api->GetFlipper(5)[0x116] = (char)b;
}

// FUNCTION: TBL6MAIN 0x10006290
void Zone_Ride_Time_Up()
{
    Set_Zone_Flippers(0);
    g_scoreBoard->SetTimerVisible(0);
    g_scoreBoard->SetTimerId(-1);
    SetTimer(&g_ts.zoneRideTimer, -1.0f, 0);
    g_api->PlaySound(0xd79, 0, 100, 0, 0, -1);
}

// FUNCTION: TBL6MAIN 0x100062f0
void Set_Zone_Overlay(int a, const char* b, bool c, bool d)
{
    g_api->LoadArt(a, b, c, d);
    if (d) {
        g_ts.leftGate = -1;
        g_ts.rightGate = -1;
        Update_Gates(0);
        Update_Gauges(true);
    }
}

// Message callback for the zone ride intro; event 3 actually starts the ride.
// FUNCTION: TBL6MAIN 0x10006340
void Event_Zone_Intro(int ev)
{
    switch (ev) {
    case 1:
        g_api->PlaySound(0xcf1, 0, 100, 0, 0, -1);
        g_api->StartLampAttract(3);
        break;
    case 2:
        g_api->QueueMusic(0x26, 0, -1);
        break;
    case 3:
        Start_Zone_Ride();
        break;
    }
}

// Any active ball (m_state == 2) in one of the thrill-zone areas (m_wire = area id)?
// FUNCTION: TBL6MAIN 0x100063a0
bool Any_Ball_In_Zone()
{
    for (int i = 0; i < 16; i++) {
        PBBall* b = g_api->GetBallN(i);
        if (b->m_active && b->m_state == 2) {
            int z = b->m_wire;
            if (z == 0x42 || z == 0x43 || z == 0x47 || z == 0x4f || z == 0x50 || z == 0x51 ||
                z == 0x52 || z == 0x53 || z == 0x54 || z == 0x56 || z == 0x57)
                return true;
        }
    }
    return false;
}

// Select thrill zone 10..14 (-1 = none): ShowObject on every zone object, HideObject on this zone's,
// pick the TZ<n>.TBA animation (n = zoneAnimNum, 5 for any other zone) and play it.
// zoneAnimState is 1 while a zone animation plays, -1 while the "off" animation plays.
// DECOMP: one block-scoped buf per StartAnimEx path (same frame slot): a function-scope buf lets the
// DECOMP: compiler cross-jump the two StartAnimEx tails.
// FUNCTION: TBL6MAIN 0x10006410
void Select_Zone(int zone, bool b)
{
    g_ts.curZone = zone;
    g_ts.nextZone = zone;
    Update_Lamps();
    b = !b;
    g_api->ShowObject(0x40, -1);
    g_api->ShowObject(0x41, -1);
    g_api->ShowObject(0x44, -1);
    g_api->ShowObject(0x45, -1);
    g_api->ShowObject(0x46, -1);
    g_api->ShowObject(0x48, -1);
    g_api->ShowObject(0x49, -1);
    g_api->ShowObject(0x4a, -1);
    g_api->ShowObject(0x4b, -1);
    g_api->ShowObject(0x4c, -1);
    g_api->ShowObject(0x4d, -1);
    g_api->ShowObject(0x4e, -1);
    g_api->ShowObject(0x55, -1);
    g_api->ShowObject(0x58, -1);
    Update_Gates(0);
    switch (zone) {
    case 11:
        g_api->HideObject(0x40, -1);
        g_api->HideObject(0x41, -1);
        g_api->HideObject(0x44, -1);
        g_api->HideObject(0x45, -1);
        g_ts.zoneAnimNum = 4;
        break;
    case 12:
        g_api->HideObject(0x46, -1);
        g_api->HideObject(0x48, -1);
        g_ts.zoneAnimNum = 1;
        break;
    case 13:
        g_api->HideObject(0x49, -1);
        g_api->HideObject(0x4a, -1);
        g_api->HideObject(0x4b, -1);
        g_api->HideObject(0x4c, -1);
        g_api->HideObject(0x4d, -1);
        g_api->HideObject(0x4e, -1);
        g_ts.zoneAnimNum = 3;
        break;
    case 14:
        g_api->HideObject(0x55, -1);
        g_api->HideObject(0x58, -1);
        g_ts.zoneAnimNum = 2;
        break;
    case -1: {
        Set_Zone_Overlay(-1, 0, 1, true);
        g_ts.zoneAnimState = 0;
        if (g_ts.zoneAnimNum == 0)
            return;
        char buf[32];
        sprintf(buf, "TZ%d.TBA", g_ts.zoneAnimNum);
        g_ts.zoneAnimState = -1;
        g_ts.zoneAnimNum = 0;
        g_api->StartAnimEx((int)buf, 1, 0xf, 0, 0x440000, 0x20, 1, Anim_Zone, 0, 0, 0, 0, g_ts.zoneAnimState);
        return;
    }
    default:
        g_ts.zoneAnimNum = 5;
        break;
    }
    {
        char buf[32];
        sprintf(buf, "TZ%d.TBA", g_ts.zoneAnimNum);
        Set_Zone_Overlay(g_ts.zoneAnimNum - 1, "TZoneZ.bmx", b, true);
        g_ts.zoneAnimState = 1;
        g_api->StartAnimEx((int)buf, 1, 0xf, 0, 0x440000, 0x20, 1, Anim_Zone, 0, 0, 0, 0, g_ts.zoneAnimState);
    }
}

// AnimCb for TZ<n>.TBA: a == 0 finished, a == 1 a frame event.
// FUNCTION: TBL6MAIN 0x10006770
bool Anim_Zone(int a, char* obj)
{
    if (a == 1) {
        if (g_ts.zoneAnimNum == 5) {
            g_api->DirtyFlipper(2);
            g_api->DirtyFlipper(4);
            g_api->DirtyFlipper(5);
        }
    } else if (a == 0) {
        g_ts.zoneAnimState = a;
        if (g_ts.zoneAnimNum == 2)
            Play_Thr5_Ambience(true);
        g_api->DirtyFlipper(2);
        g_api->DirtyFlipper(4);
        g_api->DirtyFlipper(5);
    }
    return true;
}

// Start the intro for the current zone's ride (random message per zone); holds the ball meanwhile.
// FUNCTION: TBL6MAIN 0x10006810
void Intro_Zone_Ride(PBBall* ball)
{
    if (Can_Start_Mode()) {
        g_ts.zoneRideState = 1;
        Set_Zone_Flippers(1);
        int msg;
        switch (g_ts.curZone) {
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
        g_api->SetAmbient(0);
        if (g_ts.options[0x14c / 4] < 0x5a)
            msg = 0;
        g_api->StopSound(0xd32);
        g_api->StopSound(0xd28);
        g_scoreBoard->Message(5, 0x4e85, 0, 0, 0, msg, 0, 4, (int)Event_Zone_Intro, 1, 0x1000);
        g_scoreBoard->Message(5, 0x4e86, 0, 0, 0, 0, 0, 1, (int)Event_Zone_Intro, 2, 0x8000);
        g_scoreBoard->Message(4, 0, 0, 0, 0, 0, 0, 1, (int)Event_Zone_Intro, 3, 0);
        if (ball) {
            int t = g_scoreBoard->TotalTime();
            g_api->SetBallTimer(ball, (float)t);
        }
    }
}

// Start the ride for zone curZone: 10 inverted coaster, 11..14 the Start_Thr2..Start_Thr5 modes.
// FUNCTION: TBL6MAIN 0x100069d0
void Start_Zone_Ride()
{
    g_ts.zoneRideState = 1;
    g_ts.zoneRidesStarted++;
    Set_Zone_Flippers(1);
    switch (g_ts.curZone) {
    case 10:
        if (!TestFlag(6))
            Start_Coaster();
        break;
    case 11:
        if (!TestFlag(7))
            Start_Thr2();
        break;
    case 12:
        if (!TestFlag(8))
            Start_Thr3();
        break;
    case 13:
        if (!TestFlag(9))
            Start_Thr4();
        break;
    case 14:
        if (!TestFlag(10))
            Start_Thr5();
        break;
    }
}

// FUNCTION: TBL6MAIN 0x10006a80
void Stop_Zone_Ride()
{
    End_Zone_Ride();
}

// Per-frame: light ride mode on flag 11, and switch zones once no ball is inside one.
// FUNCTION: TBL6MAIN 0x10006a90
void Update_Zones()
{
    if (TestFlag(11)) {
        if (g_ts.zoneRideLit) {
            ClearFlag(11);
        } else if (Can_Start_Mode() && !g_ts.zoneRideLit) {
            ClearFlag(11);
            Set_Zone_Ride(1);
            g_api->StartSparkle(200, 0x4b, 5000, 0x32);
            g_scoreBoard->Message4(5, 0x4e7f, 3, 0);
            g_api->QueueMusic(g_api->Rand(3) ? 6 : 7, 0, -1);
        }
    }
    if (g_ts.nextZone != g_ts.curZone && (g_ts.flags & 0x7c0) == 0 && !Any_Ball_In_Zone() && g_ts.zoneAnimState == 0) {
        if (g_ts.curZone != -1) {
            int c = g_ts.nextZone;
            Select_Zone(-1, false);
            g_ts.nextZone = c;
        } else {
            Select_Zone(g_ts.nextZone, false);
        }
    }
    if (g_ts.zoneRideState == 3 && g_ts.zoneAnimState == 0)
        Intro_Zone_Ride(0);
}

// FUNCTION: TBL6MAIN 0x10006bc0
bool Can_Start_Mode()
{
    return !Is_Mode_Running();
}

// Zone 10 ride (InvertedCoaster.tba), flag 6; 30 s timer, scores start at 50,000.
// FUNCTION: TBL6MAIN 0x10006bd0
void Start_Coaster()
{
    g_ts.coasterHits = 0;
    SetFlag(6);
    g_ts.modeStarting = 0;
    Update_Trap2_Lamp();
    g_api->SetAmbient(0);
    g_ts.coasterAnim = g_api->LoadAnim("InvertedCoaster.tba");
    g_api->LoadSounds(g_coasterSounds, 1);
    if (!Is_Ramp2_Multiball()) {
        g_api->QueueMusic(0x24, 0, -1);
        g_scoreBoard->Message3T(2, 0x4e87, 0x4e88, 0, 0x4f5f, 0, 0, 0);
    }
    // Ride over: hide the timer; otherwise (re)start the 30 s ride timer and show it.
    // DECOMP: a flag set in each arm and a second if on it (jump-threaded), SetTimerFrame in both arms.
    bool done;
    if (Is_Ramp2_Multiball()) {
        done = true;
        g_scoreBoard->SetTimerId(-1);
    } else {
        done = false;
        SetTimer(&g_ts.zoneRideTimer, 30.0f, Timer_Zone_Ride);
        g_scoreBoard->SetTimerId(g_ts.zoneRideTimer);
    }
    if (done) {
        g_scoreBoard->SetTimerVisible(0);
        g_scoreBoard->SetTimerFrame(0);
    } else {
        g_scoreBoard->SetTimerVisible(1);
        g_scoreBoard->SetTimerFrame(0);
    }
    g_ts.coasterValue = 50000;
    Run_Coaster();
    g_api->SetAmbient(0xfa5);
}

// FUNCTION: TBL6MAIN 0x10006d00
void Timer_Zone_Ride()
{
    Zone_Ride_Time_Up();
}

// End the zone 10 ride; enough hits (g_coasterGoal[options[0x54/4]]) lights target 10.
// FUNCTION: TBL6MAIN 0x10006d10
void End_Coaster()
{
    if (TestFlag(6)) {
        ClearFlag(6);
        Update_Trap2_Lamp();
        if (Is_Ramp2_Cooled() && g_ts.coasterHits >= g_coasterGoal[g_ts.options[0x54 / 4]])
            Light_Target(10);
        g_api->SetAmbient(0);
        g_api->FreeAnim(&g_ts.coasterAnim, 2);
        g_api->LoadSounds(g_coasterSounds, 0);
        g_scoreBoard->StopMode();
        g_scoreBoard->SetTimerVisible(0);
        g_scoreBoard->SetTimerId(-1);
        Reset_Zone_Ride();
        Play_Table_Music();
    }
}

// More than 10 s since ramp2EndTime (or clock went backwards)?
// FUNCTION: TBL6MAIN 0x10006dc0
bool Is_Ramp2_Cooled()
{
    float t = g_api->GetTime();
    if (t < g_ts.ramp2EndTime || g_ts.ramp2EndTime + 10.0 <= t)
        return true;
    return false;
}

// Start the coaster animation, picking one of two directions (coasterDir 1/2) at random.
// FUNCTION: TBL6MAIN 0x10006e00
void Run_Coaster()
{
    g_ts.coasterDir = g_api->RandUnsigned(2) ? 1 : 2;
    g_ts.coasterHit = 0;
    g_ts.coasterPlay = g_api->StartAnimEx(g_ts.coasterAnim, g_ts.coasterDir, 0x3c, 0, 0x900000, 0x20, 0, (AnimCb)Anim_Coaster, 0, 6, 0, 0, 1);
    g_api->PlaySound(0xd5a, 0, 100, 0, 0, -1);
}

// Coaster animation callback (type 0 = loop done, 3 = hit). A ball hit inside the car's angle
// window bounces back and scores coasterValue, which doubles per hit up to 400,000.
// FUNCTION: TBL6MAIN 0x10006e80
bool Anim_Coaster(int type, TblHit* hit, PBBall* ball)
{
    if (TestFlag(6)) {
        if (type == 0) {
            if (!g_ts.coasterHit)
                g_ts.coasterValue = 50000;
            g_ts.coasterPlay = 0;
            if (!Is_Zone_Ride_Done()) {
                Run_Coaster();
                return true;
            }
        } else if (type == 3 && !g_ts.coasterHit) {
            if ((g_ts.coasterDir == 1 && (hit->angle18 < 0x5a || hit->angle18 > 0x91)) ||
                (g_ts.coasterDir == 2 && (hit->angle18 < 0x55 || hit->angle18 > 0x8e)))
                return true;
            Vec3 v;
            v.x = ball->vx * -1.0f;
            v.y = -2.0f;
            v.z = 0.0f;
            g_api->SetVelocity(ball, v.x, v.y, v.z);
            g_ts.coasterHit = 1;
            g_api->PlaySound(0xd55, 0, 100, 0, 0, -1);
            g_api->QueueMusic(0x25, 0, -1);
            g_api->AddScore(g_ts.coasterValue);
            g_scoreBoard->Message(4, 0x4e89, 0, 0x4e3e, g_ts.coasterValue, 0, 0, (g_ts.flags & 0x30000) ? 1 : 2, 0, 0, 0x48);
            g_api->StartAnimEx(g_ts.coasterAnim, 3, 0x3c, 0, 0, 0, 1, 0, 0, 0, 0, 0, 1);
            g_ts.coasterValue *= 2;
            if (g_ts.coasterValue > 400000)
                g_ts.coasterValue = 400000;
            Add_Speed(ball->vel, 1.0f);
            Ramp2_Jackpot(-1);
            g_ts.coasterHits++;
        }
    }
    return true;
}
