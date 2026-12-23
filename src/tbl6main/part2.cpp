// Tbl6Main.dll, second half (0x10007000-0x1000dbfc): the timed feature modes of the main table.
// Each mode is a bit in g_ts.flags and follows the same pattern: a Start function (set the flag,
// load the mode's .tba, LoadSounds(idlist, 1), show the intro message, start the timer), an End
// function (clear the flag, usually award the mode lamp via Light_Target if the hit count reached
// the per-difficulty goal, free sounds, restore lamps), a per-frame update, and the Collide_*
// hooks that the table's collision objects call by export name.
//   flags bit 1  kiss tower        bit 2  bumper cars      bit 5  falcon
//   bit 7..10    Thr2..Thr5 modes (30 s timer in zoneRideTimer)
//   bit 12       speed meter (speedShots shots, speedMeter meter)    bit 13 lamp hunt on sub-table "B"
//   bit 14       hide and seek     bit 15 LightsOut        bit 16/17 ramp 2 / ramp 3 modes
// Difficulty-indexed tables are read with g_ts.options[0x54 / 4] as the index.
#include <math.h>
#include "tbl6main.h"

// DECOMP: part 2 was built seeing InBox (0x100010c0) declared as returning bool (it tests al),
// DECOMP: while its definition returns int (mov eax,1).
typedef bool (*InBoxBool)(Box* b, PBBall* ball);

// Flag-6 feature: when the outer state (zoneRideState) reaches 2, stop its sound/anim and finish.
// FUNCTION: TBL6MAIN 0x10007060
void Update_Coaster()
{
    if (TestFlag(6)) {
        if (Is_Zone_Ride_Done()) {
            if (g_ts.coasterPlay != 0)
                g_api->StopAnim(g_ts.coasterPlay);
            if (g_ts.coasterAnim != 0)
                g_api->ReplaceAnim(g_ts.coasterAnim, 3, 0, -1);
            g_ts.coasterPlay = 0;
            End_Coaster();
        }
    }
}

// Thr2 mode (flag 7) start. During the ramp-2 mode (Is_Ramp2_Multiball) the intro is
// skipped and the mode runs without a timer.
// FUNCTION: TBL6MAIN 0x100070c0
void Start_Thr2()
{
    g_ts.thr2Hits = 0;
    SetFlag(7);
    g_ts.modeStarting = 0;
    Update_Trap2_Lamp();
    g_api->SetAmbient(0);
    g_api->LoadSounds(g_thr2Sounds, 1);
    if (!Is_Ramp2_Multiball()) {
        g_api->QueueMusic(0x3b, 0, -1);
        g_api->QueueMusic(0x3c, 0, -1);
        g_api->KillAllSparkles();
        g_api->StartSparkle(0x59, 0xb1, 5000, 0x32);
        g_api->StartSparkle(0x82, 0xb1, 5000, 0x32);
        g_scoreBoard->Message3T(2, 0x4e8a, 0x4e8b, 0, 0x4f61, 0, 0, 0);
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
    g_ts.thr2Value = 50000;
    g_ts.thr2LastTarg = -1;
    g_api->SetAmbient(0xfa5);
}

// Thr2 end: award lamp 0xb if enough hits and the ramp-2 mode did not end in
// the last 10 s (Is_Ramp2_Cooled).
// FUNCTION: TBL6MAIN 0x10007230
void End_Thr2()
{
    if (TestFlag(7)) {
        ClearFlag(7);
        Update_Trap2_Lamp();
        if (Is_Ramp2_Cooled() && g_ts.thr2Hits >= g_thr2Goal[g_ts.options[0x54 / 4]])
            Light_Target(0xb);
        g_api->SetAmbient(0);
        Reset_Zone_Ride();
        g_api->LoadSounds(g_thr2Sounds, 0);
        g_scoreBoard->StopMode();
        g_scoreBoard->SetTimerVisible(0);
        g_scoreBoard->SetTimerId(-1);
        Play_Table_Music();
    }
}

// Thr2 target hit. Hitting a different target than last time adds 50000 to the value (cap
// 400000); the same target again resets it to 50000. Only balls moving with vy <= 0 count.
// FUNCTION: TBL6MAIN 0x100072d0
void Hit_Thr2_Targ(PBBall* ball)
{
    if (TestFlag(7)) {
        Vec3 v = ball->vel;
        if (v.y <= 0.0f) {
            float f = ClampF((float)sqrt(v.y * v.y) * 8.0f, 200.0f, 500.0f);
            int score;
            if (ball->m_hitObj == g_ts.thr2LastTarg || g_ts.thr2LastTarg <= 0) {
                score = 50000;
            } else {
                score = g_ts.thr2Value += 50000;
                if (score <= 400000)
                    goto done;
                score = 400000;
            }
            g_ts.thr2Value = score;
        done:
            g_ts.thr2LastTarg = ball->m_hitObj;
            g_api->AddScore(score);
            g_scoreBoard->Message5(5, 0x4e3e, score, 2, 0x12);
            Play_Hit_Speech();
            Add_Speed(ball->vel, 1.0f);
            Ramp2_Jackpot(-1);
            g_ts.thr2Hits++;
            switch (ball->m_hitObj) {
            case 0x40:
                g_api->PutOnWire(ball, 0x42, ClampF(f, 200.0f, 400.0f), 4.0f);
                g_api->PlaySound(0xd5b, 0, 100, 0, 0, -1);
                break;
            case 0x41:
                g_api->PutOnWire(ball, 0x43, ClampF(f, 200.0f, 300.0f), 6.0f);
                g_api->PlaySound(0xd5c, 0, 100, 0, 0, -1);
                break;
            }
        }
    }
}

// Thr2 per-frame: poll the timer, end the mode once zoneRideState == 2.
// FUNCTION: TBL6MAIN 0x10007510
void Update_Thr2()
{
    if (TestFlag(7)) {
        if (g_ts.zoneRideTimer != 0)
            g_api->TimerLeft(g_ts.zoneRideTimer);
        if (Is_Zone_Ride_Done())
            End_Thr2();
    }
}

// FUNCTION: TBL6MAIN 0x10007550
extern "C" void Collide_Thr2_Targ(PBBall* ball)
{
    Hit_Thr2_Targ(ball);
}

// FUNCTION: TBL6MAIN 0x10007560
extern "C" void Collide_Thr2_Spline1(PBBall* ball)
{
    if (ball->m_wireEnd == 1) {
        Collide_Falcon_Wall(ball);
        g_api->SetVelocity(ball, 0.0f, 0.0f, 0.0f);
        g_api->KillAllSparkles();
        g_api->StartSparkle(0x82, 0xb1, 2000, 0x32);
    }
}

// FUNCTION: TBL6MAIN 0x100075c0
extern "C" void Collide_Thr2_Spline2(PBBall* ball)
{
    if (ball->m_wireEnd == 1) {
        Collide_Falcon_Wall(ball);
        g_api->SetVelocity(ball, 0.0f, 0.0f, 0.0f);
        g_api->KillAllSparkles();
        g_api->StartSparkle(0x59, 0xb1, 2000, 0x32);
    }
}

// Thr3 mode (flag 8) start; same shape as Start_Thr2.
// FUNCTION: TBL6MAIN 0x10007620
void Start_Thr3()
{
    SetFlag(8);
    g_ts.thr3Hits = 0;
    g_ts.modeStarting = 0;
    Update_Trap2_Lamp();
    g_api->SetAmbient(0);
    g_api->LoadSounds(g_thr3Sounds, 1);
    if (!Is_Ramp2_Multiball()) {
        g_api->QueueMusic(0x40, 0, -1);
        g_api->KillAllSparkles();
        g_api->StartSparkle(0x69, 0xb5, 5000, 0x32);
        g_scoreBoard->Message3T(2, 0x4e8d, 0x4e8e, 0, 0x4f65, 0, 0, 0);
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
    g_ts.thr3ResetTimer = 0;
    g_ts.thr3Spoken = 0;
    g_ts.thr3Value = 50000;
    g_api->SetAmbient(0xfa5);
}

// FUNCTION: TBL6MAIN 0x10007760
void End_Thr3()
{
    if (TestFlag(8)) {
        ClearFlag(8);
        Update_Trap2_Lamp();
        if (Is_Ramp2_Cooled() && g_ts.thr3Hits >= g_thr3Goal[g_ts.options[0x54 / 4]])
            Light_Target(0xc);
        g_api->SetAmbient(0);
        g_api->LoadSounds(g_thr3Sounds, 0);
        g_scoreBoard->StopMode();
        g_scoreBoard->SetTimerVisible(0);
        g_scoreBoard->SetTimerId(-1);
        Reset_Zone_Ride();
        Play_Table_Music();
    }
}

// Thr3 target: a hit only scores when the kick speed f exceeds 280. The value doubles per
// scoring hit (cap 51200000) and falls back to 50000 3.5 s after the last spline pass.
// FUNCTION: TBL6MAIN 0x10007800
void Hit_Thr3_Targ(PBBall* ball)
{
    if (TestFlag(8)) {
        Vec3 v = ball->vel;
        if (v.y < 0.0f) {
            float f = ClampF((float)sqrt(v.y * v.y) * 7.0f, 0.0f, 400.0f);
            g_api->PutOnWire(ball, 0x47, f, 6.0f);
            if (f > 280.0f) {
                int score = g_ts.thr3Value;
                g_api->AddScore(score);
                g_scoreBoard->Message5(5, 0x4e3e, score, 2, 0x12);
                g_api->PlaySound(0xd62, 0, 100, 0, 0, -1);
                Play_Hit_Speech();
                if (g_ts.thr3ResetTimer != 0)
                    g_api->KillTimer(g_ts.thr3ResetTimer);
                g_ts.thr3ResetTimer = 0;
                g_ts.thr3Value *= 2;
                if (g_ts.thr3Value > 51200000)
                    g_ts.thr3Value = 51200000;
                Add_Speed(ball->vel, 1.0f);
                Ramp2_Jackpot(-1);
                g_ts.thr3Hits++;
            }
        }
    }
}

// Thr3 spline pass (backwards): speech once, camera, restart the 3.5 s value-reset timer.
// FUNCTION: TBL6MAIN 0x10007980
void Pass_Thr3_Spline()
{
    if (g_ts.thr3Spoken == 0 && !Is_Ramp2_Multiball())
        g_api->QueueMusic(0x41, 0, -1);
    g_ts.thr3Spoken = 1;
    g_api->KillAllSparkles();
    g_api->StartSparkle(0x69, 0xb5, 3000, 0x32);
    if (g_ts.thr3ResetTimer != 0)
        g_api->KillTimer(g_ts.thr3ResetTimer);
    g_ts.thr3ResetTimer = g_api->CreateTimer(3.5f, Timer_Thr3_Value);
}

// FUNCTION: TBL6MAIN 0x10007a10
void Timer_Thr3_Value()
{
    g_ts.thr3ResetTimer = 0;
    g_ts.thr3Value = 50000;
}

// FUNCTION: TBL6MAIN 0x10007a30
void Update_Thr3()
{
    if (TestFlag(8) && Is_Zone_Ride_Done())
        End_Thr3();
}

// FUNCTION: TBL6MAIN 0x10007a50
extern "C" void Collide_Thr3_Targ(PBBall* ball)
{
    Hit_Thr3_Targ(ball);
}

// FUNCTION: TBL6MAIN 0x10007a60
extern "C" void Collide_Thr3_Spline(PBBall* ball)
{
    if (ball->m_wireEnd == -1)
        Pass_Thr3_Spline();
}

// Thr4 mode (flag 9) start: three spline cameras.
// FUNCTION: TBL6MAIN 0x10007a80
void Start_Thr4()
{
    g_ts.thr4Hits = 0;
    SetFlag(9);
    g_ts.modeStarting = 0;
    Update_Trap2_Lamp();
    g_api->SetAmbient(0);
    g_api->LoadSounds(g_thr4Sounds, 1);
    if (!Is_Ramp2_Multiball()) {
        g_api->QueueMusic(0x42, 0, -1);
        g_api->QueueMusic(0x43, 0, -1);
        g_api->KillAllSparkles();
        g_api->StartSparkle(0x59, 0xaa, 5000, 0x32);
        g_api->StartSparkle(0x78, 0xaa, 5000, 0x32);
        g_api->StartSparkle(0x95, 0xaa, 5000, 0x32);
        g_scoreBoard->Message3T(2, 0x4e90, 0x4e91, 0, 0x4f67, 0, 0, 0);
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
    g_ts.thr4Mult = 1;
    g_ts.thr4LastTarg = -1;
    g_api->SetAmbient(0xfa5);
}

// FUNCTION: TBL6MAIN 0x10007c10
void End_Thr4()
{
    if (TestFlag(9)) {
        ClearFlag(9);
        Update_Trap2_Lamp();
        if (Is_Ramp2_Cooled() && g_ts.thr4Hits >= g_thr4Goal[g_ts.options[0x54 / 4]])
            Light_Target(0xd);
        g_api->SetAmbient(0);
        g_api->LoadSounds(g_thr4Sounds, 0);
        g_scoreBoard->StopMode();
        g_scoreBoard->SetTimerVisible(0);
        g_scoreBoard->SetTimerId(-1);
        Reset_Zone_Ride();
        Play_Table_Music();
    }
}

// FUNCTION: TBL6MAIN 0x10007cb0
void Update_Thr4()
{
    if (TestFlag(9) && Is_Zone_Ride_Done())
        End_Thr4();
}

// Thr4 target idx: hitting the same target twice in a row doubles the multiplier (cap 256),
// any other target resets it to 1. Score = g_thr4Score[idx] * multiplier, capped at 400000.
// FUNCTION: TBL6MAIN 0x10007cd0
void Hit_Thr4_Targ(int idx, PBBall* ball)
{
    // The target's flag entry is bound at entry, before the mode test: that is what loads idx
    // into esi in the entry block.
    const int& flag = g_thr4Flag[idx];
    if (TestFlag(9)) {
        Add_Speed(ball->vel, 1.0f);
        Ramp2_Jackpot(-1);
        g_ts.thr4Hits++;
        g_api->PutOnWire(ball, g_thr4Id[idx], g_thr4Speed[idx], g_thr4Time[idx]);
        g_api->PlaySound(0xd74, 0, 100, 0, 0, -1);
        g_api->PlaySound(g_thr4Snd[idx], 0, 100, 0, 0, g_thr4SndArg[idx]);
        if (idx == g_ts.thr4LastTarg) {
            g_ts.thr4Mult *= 2;
            if (g_ts.thr4Mult > 256)
                g_ts.thr4Mult = 256;
        } else {
            g_ts.thr4Mult = 1;
        }
        g_ts.thr4LastTarg = idx;
        int score = g_thr4Score[idx] * g_ts.thr4Mult;
        if (score > 400000)
            score = 400000;
        Play_Hit_Speech();
        g_api->AddScore(score);
        g_scoreBoard->Message(4, 0x4e92 + (bool)(flag > 1), 0, 0x4e3e, score, 0, 0,
                       (g_ts.flags & 0x30000) ? 1 : 2, 0, 0, 0x48);
    }
}

// FUNCTION: TBL6MAIN 0x10007e30
extern "C" void Collide_Thr4_Targ(PBBall* ball)
{
    Hit_Thr4_Targ(ball->m_hitObj, ball);
}

// FUNCTION: TBL6MAIN 0x10007e50
extern "C" void Collide_Thr4_Spline1_Start(PBBall* ball)
{
    if (ball->m_wireEnd == 1)
        g_api->PutOnWire(ball, 0x50, 275.0f, 3.0f);
}

// FUNCTION: TBL6MAIN 0x10007e80
extern "C" void Collide_Thr4_Spline2_Start(PBBall* ball)
{
    if (ball->m_wireEnd == 1)
        g_api->PutOnWire(ball, 0x52, 325.0f, 3.0f);
}

// FUNCTION: TBL6MAIN 0x10007eb0
extern "C" void Collide_Thr4_Spline3_Start(PBBall* ball)
{
    if (ball->m_wireEnd == 1)
        g_api->PutOnWire(ball, 0x54, 200.0f, 3.0f);
}

// FUNCTION: TBL6MAIN 0x10007ee0
extern "C" void Collide_Thr4_Spline1_End(PBBall* ball)
{
    if (ball->m_wireEnd == 1) {
        Vec3 v = ball->vel;
        if ((float)sqrt(v.x * v.x + v.y * v.y + v.z * v.z) > 50.0f)
            ball->vel = ScaleTo(ball->vel, 50.0f);
        Kick_Ball(ball, 0x140, 0x1e, 0x14, 0x32);
        g_api->StartSparkle(0x59, 0xaa, 5000, 0x32);
    }
}

// Kick the ball off a spline end at a random heading of a + Rand(b) + b/2 degrees.
// c..d is a speed range, but the speed is computed and then not used: SetVelocity gets the
// unit direction.
// FUNCTION: TBL6MAIN 0x10007fb0
void Kick_Ball(PBBall* ball, int a, int b, int c, int d)
{
    int deg = a + g_api->Rand(b) + b / 2;
    float ang = deg * 0.017453292f; // degrees -> radians
    Vec3 dir;
    dir.x = (float)cos(ang);
    dir.y = (float)sin(ang);
    dir.z = 0.0f;
    float spd = (float)c;
    if (d - c > 0)
        spd += g_api->Rand((d - c) * 100) / 100.0f;
    g_api->SetVelocity(ball, dir.x, dir.y, dir.z);
}

// FUNCTION: TBL6MAIN 0x10008040
extern "C" void Collide_Thr4_Spline2_End(PBBall* ball)
{
    if (ball->m_wireEnd == 1)
        g_api->StartSparkle(0x78, 0xaa, 5000, 0x32);
}

// FUNCTION: TBL6MAIN 0x10008070
extern "C" void Collide_Thr4_Spline3_End(PBBall* ball)
{
    if (ball->m_wireEnd == 1) {
        Kick_Ball(ball, 0xfa, 0x1e, 0x14, 0x32);
        g_api->StartSparkle(0x95, 0xaa, 5000, 0x32);
    }
}

// Thr5 mode (flag 10) start: also starts the TZ2Amb.tba ambience.
// FUNCTION: TBL6MAIN 0x100080b0
void Start_Thr5()
{
    g_ts.thr5Hits = 0;
    SetFlag(10);
    g_ts.modeStarting = 0;
    Update_Trap2_Lamp();
    g_api->SetAmbient(0);
    g_api->LoadSounds(g_thr5Sounds, 1);
    if (g_ts.thr5AmbiencePlay == 0)
        Play_Thr5_Ambience(true);
    if (!Is_Ramp2_Multiball()) {
        g_api->QueueMusic(0x44, 0, -1);
        g_api->KillAllSparkles();
        g_api->StartSparkle(0x78, 0xa0, 5000, 0x32);
        g_scoreBoard->Message3T(2, 0x4e94, 0x4e95, 0, 0x4f68, 0, 0, 0);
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
    Timer_Thr5_Value();
    g_ts.thr5Spoken = 0;
    g_api->SetAmbient(0xfa5);
}

// FUNCTION: TBL6MAIN 0x10008200
void Timer_Thr5_Value()
{
    g_ts.thr5ResetTimer = 0;
    g_ts.thr5Value = 50000;
}

// FUNCTION: TBL6MAIN 0x10008220
void End_Thr5()
{
    if (TestFlag(10)) {
        ClearFlag(10);
        Update_Trap2_Lamp();
        if (Is_Ramp2_Cooled() && g_ts.thr5Hits >= g_thr5Goal[g_ts.options[0x54 / 4]])
            Light_Target(0xe);
        g_api->SetAmbient(0);
        Play_Thr5_Ambience(false);
        g_api->LoadSounds(g_thr5Sounds, 0);
        g_api->FreeAnim(&g_ts.thr5Ambience, 2);
        g_scoreBoard->StopMode();
        g_scoreBoard->SetTimerVisible(0);
        g_scoreBoard->SetTimerId(-1);
        Reset_Zone_Ride();
        Play_Table_Music();
    }
}

// Thr5 ambience on/off (TZ2Amb.tba in thr5Ambience, playing handle in thr5AmbiencePlay).
// FUNCTION: TBL6MAIN 0x100082e0
void Play_Thr5_Ambience(bool on)
{
    if (g_ts.thr5AmbiencePlay != 0)
        g_api->StopAnim(g_ts.thr5AmbiencePlay);
    g_ts.thr5AmbiencePlay = 0;
    if (!on) {
        if (g_ts.thr5Ambience != 0)
            g_api->ReplaceAnim(g_ts.thr5Ambience, 2, 0, -1);
        g_api->FreeAnim(&g_ts.thr5Ambience, 2);
    } else {
        if (g_ts.thr5Ambience == 0)
            g_ts.thr5Ambience = g_api->LoadAnim("TZ2Amb.tba");
        g_ts.thr5AmbiencePlay = g_api->StartSoundAnim(g_ts.thr5Ambience, 1, 0x1e, -1, 0x200000, 0, -1, 0, 0, 0, 0, 0, 1);
    }
}

// Thr5 target hit: value doubles per hit (cap 51200000), reset 3.5 s after the spline end.
// FUNCTION: TBL6MAIN 0x10008390
void Hit_Thr5_Targ(PBBall* ball)
{
    if (TestFlag(10)) {
        Add_Speed(ball->vel, 2.0f);
        Ramp2_Jackpot(-1);
        g_ts.thr5Hits++;
        g_api->PutOnWire(ball, 0x56, 100.0f, 0.5f);
        int score = g_ts.thr5Value;
        Play_Hit_Speech();
        g_api->PlaySound(0xd5e, 0, 100, 0, 0, -1);
        g_api->AddScore(score);
        g_scoreBoard->Message5(5, 0x4e3e, score, 2, 0x12);
        if (g_ts.thr5ResetTimer != 0)
            g_api->KillTimer(g_ts.thr5ResetTimer);
        g_ts.thr5ResetTimer = 0;
        g_ts.thr5Value *= 2;
        if (g_ts.thr5Value > 51200000)
            g_ts.thr5Value = 51200000;
    }
}

// FUNCTION: TBL6MAIN 0x10008480
void Update_Thr5()
{
    if (TestFlag(10) && Is_Zone_Ride_Done())
        End_Thr5();
}

// FUNCTION: TBL6MAIN 0x100084a0
extern "C" void Collide_Thr5_Targ(PBBall* ball)
{
    Hit_Thr5_Targ(ball);
}

// FUNCTION: TBL6MAIN 0x100084b0
extern "C" void Collide_Thr5_Spline_Start(PBBall* ball)
{
    if (ball->m_wireEnd == 1)
        g_api->PutOnWire(ball, 0x57, 250.0f, 7.0f);
}

// FUNCTION: TBL6MAIN 0x100084e0
extern "C" void Collide_Thr5_Spline_End(PBBall* ball)
{
    if (ball->m_wireEnd == 1) {
        if (g_ts.thr5ResetTimer != 0)
            g_api->KillTimer(g_ts.thr5ResetTimer);
        g_ts.thr5ResetTimer = g_api->CreateTimer(3.5f, Timer_Thr5_Value);
        if (g_ts.thr5Spoken == 0 && !Is_Ramp2_Multiball())
            g_api->QueueMusic(0x41, 0, -1);
        g_ts.thr5Spoken = 1;
        g_api->KillAllSparkles();
        g_api->StartSparkle(0x78, 0xa0, 3000, 0x32);
        g_api->SetVelocity(ball, 0.0f, 0.0f, 0.0f);
    }
    if (ball->m_wireEnd == 0 && ball->m_wireSeg != ball->m_lastWireSeg) {
        ball->m_lastWireSeg = ball->m_wireSeg;
        switch (ball->m_wireSeg) {
        case 0x15:
            g_api->PlaySound(0xd5d, 0, 100, 0, 0, -1);
            break;
        case 0x21:
            g_api->StartSoundAnim(g_ts.thr5Ambience, 2, 0x14, 0, 0, 0, -1, 0, 0, 0, 0, 0, 1);
            break;
        }
    }
}

// Ramp 2 / ramp 3 ambience: load Ramp2a..c.tba and Ramp3a..c.tba for the current ramp
// level (0..2) and hand over from the old one (ReplaceAnim). force = unload both (mode reset).
// FUNCTION: TBL6MAIN 0x10008600
void Load_Ramp_Sounds(bool force)
{
    int old3 = g_ts.ramp3Sound;
    int old2 = g_ts.ramp2Sound;
    int a = g_ts.ramp2Level;
    if (a > 2)
        a = 2;
    int b = g_ts.ramp3Level > 2 ? 2 : g_ts.ramp3Level;
    if (a != g_ts.ramp2SoundLevel || force) {
        g_api->FreeAnim(&g_ts.ramp2Sound, 2);
        g_ts.ramp2SoundLevel = -1;
    }
    if (b != g_ts.ramp3SoundLevel || force) {
        g_api->FreeAnim(&g_ts.ramp3Sound, 2);
        g_ts.ramp3SoundLevel = -1;
    }
    if (!force) {
        char buf[32];
        if (a != g_ts.ramp2SoundLevel) {
            sprintf(buf, "Ramp2%c.tba", a + 'a');
            g_ts.ramp2Sound = g_api->LoadAnim(buf);
            g_ts.ramp2SoundLevel = a;
            if (old2 != 0)
                g_api->ReplaceAnim(old2, -1, g_ts.ramp2Sound, -1);
        }
        if (b != g_ts.ramp3SoundLevel) {
            sprintf(buf, "Ramp3%c.tba", b + 'a');
            g_ts.ramp3Sound = g_api->LoadAnim(buf);
            g_ts.ramp3SoundLevel = b;
            if (old3 != 0)
                g_api->ReplaceAnim(old3, -1, g_ts.ramp3Sound, -1);
        }
    } else {
        g_ts.ramp2SoundPlay = 0;
        g_ts.ramp3SoundPlay = 0;
    }
}

// Jackpot build-up: ids 0xc..0x11 add 10000 to jackpotValue while flags bit 16 or 17 is set.
// FUNCTION: TBL6MAIN 0x10008760
void Build_Jackpot(int id)
{
    switch (id) {
    case 0xc:
    case 0xd:
    case 0xe:
        if (g_ts.flags & 0x30000) {
            g_ts.jackpotValue += 10000;
            g_scoreBoard->Message5(4, 0x4eb9, g_ts.jackpotValue, 1, 2);
        }
        break;
    case 0xf:
    case 0x10:
    case 0x11:
        if (g_ts.flags & 0x30000) {
            g_ts.jackpotValue += 10000;
            g_scoreBoard->Message5(4, 0x4eb9, g_ts.jackpotValue, 1, 2);
        }
        break;
    }
}

// Sound callback of the ramp-2 sound (type 0 = finished). Type 3 with the ball at
// m_state == 2 / m_wire == 0x28 counts a ramp-2 shot.
// FUNCTION: TBL6MAIN 0x100087d0
bool Sound_Ramp2(int type, TblHit* hit, PBBall* ball)
{
    if (type == 2 || type == 1) {
        if (hit->angle18 > 0xbe && g_ts.curZone == 0xd && !TestFlag(13) && !TestFlag(15))
            g_api->DrawFrame(1, 0x1fe, 0, 0, 1, 0, 0);
    } else if (type == 3) {
        if (ball->m_state == 2 && ball->m_wire == 0x28) {
            int ang = hit->angle18;
            if (ang <= 0x96 || ang >= 0xeb) {
                Advance_Ramp2();
                g_api->RemoveBall(ball);
                Launch_Ball(0, 1.0f, 1);
                return true;
            }
        }
    } else if (type == 0) {
        g_ts.ramp2SoundPlay = 0;
        return true;
    }
    return true;
}

// Ramp-2 mode (flag 16) start, after three ramp-2 levels.
// FUNCTION: TBL6MAIN 0x100088a0
void Start_Ramp2_Multiball()
{
    g_api->SetAmbient(0);
    g_ts.ramp2Jackpots = 0;
    SetFlag(16);
    Update_Trap2_Lamp();
    g_ts.modeStarting = 0;
    g_ts.ramp2Level = 0;
    Start_Multiball_Save();
    g_api->SaveBall(0, 0, 0);
    g_api->SaveBall(0, 0, 0);
    g_api->QueueMusic(0xf, 0, -1);
    Update_Lamps();
    Load_Ramp_Sounds(false);
    g_api->LoadSounds(g_ramp2Sounds, 1);
    g_scoreBoard->Message3T(2, 0x4eb1, 0x4eb2, 0, 0x4f78, 0, 0, 0);
    Open_Zone_Ride();
    for (int i = 0; g_ramp2Lamps[i] != 0; i++)
        g_api->LampStop(g_ramp2Lamps[i]);
    g_api->SetAmbient(0xfaa);
}

// Shared ramp-mode message, sound and ballSaveTimer (options[0x40 / 4] + 5 seconds).
// FUNCTION: TBL6MAIN 0x100089a0
void Start_Multiball_Save()
{
    g_scoreBoard->Message4(5, 0x4eb0, 2, 0x2000);
    g_api->PlaySound(0xce5, 0, 100, 0, 0, 400);
    Start_Ball_Save((float)(g_ts.options[0x40 / 4] + 5));
}

// Ramp-2 mode end: reaching the goal sets ramp2Done; ramp2EndTime records the end time.
// FUNCTION: TBL6MAIN 0x10008a00
void End_Ramp2_Multiball()
{
    if (TestFlag(16)) {
        ClearFlag(16);
        Update_Trap2_Lamp();
        g_scoreBoard->StopMode();
        g_api->LoadSounds(g_ramp2Sounds, 0);
        if (g_ts.ramp2Jackpots >= g_ramp2Goal[g_ts.options[0x54 / 4]])
            g_ts.ramp2Done = 1;
        Check_Multiballs_Done();
        for (int i = 0; g_ramp2Lamps[i] != 0; i++) {
            int id = g_ramp2Lamps[i];
            g_api->LampStop(id);
            g_api->SetLampBank(id, 0);
        }
        g_ts.ramp2EndTime = g_api->GetTime();
        Close_Zone_Ride();
        Update_Lamps();
        Play_Table_Music();
    }
}

// Both ramp modes completed: light letter 5.
// FUNCTION: TBL6MAIN 0x10008ac0
void Check_Multiballs_Done()
{
    if (g_ts.ramp2Done && g_ts.ramp3Done) {
        Light_Letter(5, 1, 0);
        g_ts.ramp3Done = 0;
        g_ts.ramp2Done = 0;
    }
}

// Ramp-2 per-frame: random ramp sound (1 in g_ramp2SoundChance[level]) and the mode start check;
// during the mode, blink its lamps.
// FUNCTION: TBL6MAIN 0x10008af0
void Update_Ramp2()
{
    if (!TestFlag(16)) {
        int lvl = g_ts.options[0x50 / 4];
        int n = (lvl >= 0 && lvl < 3) ? g_ramp2SoundChance[lvl] : g_ramp2SoundChance[0];
        if (g_ts.ramp2SoundPlay == 0 && g_ts.ramp2Sound != 0 && !TestFlag2(13) && !TestFlag2(15) && !TestFlag(5)
            && g_api->Rand(n) == 1)
            g_ts.ramp2SoundPlay = g_api->StartSoundAnim(g_ts.ramp2Sound, 1, 0x14, 0, 0x900000, 0x20, 2, Sound_Ramp2, 0, 1, 0, 0, 1);
        if (g_ts.ramp2Level >= 3 && Can_Start_Multiball()) {
            g_api->QueueMusic(0xe, 0, -1);
            g_ts.modeStarting = 1;
            g_api->CreateTimer(3.0f, Start_Ramp2_Multiball);
            Start_Ball_Save(8.0f);
        }
    } else {
        for (int i = 0; g_ramp2Lamps[i] != 0; i++) {
            int id = g_ramp2Lamps[i];
            if (!g_api->IsLampBlinking(id))
                g_api->Blink(id, g_api->RandomRange(200, 250, -1), 0, 1, 0);
            if (g_api->GetLampBank(id) != 1)
                g_api->SetLampBank(id, 1);
        }
    }
}

// true when no other mode is running (same list as Is_Mode_Running minus flag 12 and zoneRideState).
// FUNCTION: TBL6MAIN 0x10008c80
bool Can_Start_Multiball()
{
    if (g_ts.modeStarting)
        return false;
    char* pl = g_api->GetGame();
    if (pl[0x28])
        return false;
    if (pl[0x2b])
        return false;
    if (TestFlag(1))
        return false;
    if (TestFlag(2))
        return false;
    if (TestFlag(3))
        return false;
    if (TestFlag(4))
        return false;
    if (TestFlag(5))
        return false;
    if (TestFlag(6))
        return false;
    if (TestFlag(7))
        return false;
    if (TestFlag(8))
        return false;
    if (TestFlag(9))
        return false;
    if (TestFlag(10))
        return false;
    if (TestFlag(13))
        return false;
    if (TestFlag(14))
        return false;
    if (TestFlag(15))
        return false;
    if (TestFlag(16))
        return false;
    if (TestFlag(17))
        return false;
    return true;
}

// A ramp-2 shot: raise the ramp-2 level and update the ambience.
// FUNCTION: TBL6MAIN 0x10008d70
void Advance_Ramp2()
{
    if (!TestFlag(5)) {
        g_ts.ramp2Level++;
        g_api->PlaySound(0xce4, 0, 100, 0, 0, -1);
        if (g_ts.ramp2Level <= 3)
            g_scoreBoard->Message5(5, 0x4ebd, g_ts.ramp2Level, 2, 0x12);
        Load_Ramp_Sounds(false);
    }
}

// Ramp-2 mode jackpot: id -1 (a Thr mode hit) x2, 0x26 x1, 0x2f x3 times jackpotValue.
// FUNCTION: TBL6MAIN 0x10008dd0
void Ramp2_Jackpot(int id)
{
    if (TestFlag(16)) {
        int mult, lamp, msg;
        switch (id) {
        case -1:
            mult = 2;
            lamp = 0x11;
            msg = 0x4eb6;
            break;
        case 0x26:
            mult = 1;
            lamp = 0x10;
            msg = 0x4eb5;
            break;
        case 0x2f:
            mult = 3;
            lamp = 0x12;
            msg = 0x4eb7;
            break;
        default:
            return;
        }
        g_api->QueueMusic(lamp, 0, -1);
        int score = g_ts.jackpotValue * mult;
        g_api->PlaySound(0xe13, 0, 100, 0, 0, -1);
        g_api->AddScore(score);
        g_ts.ramp2Jackpots += mult;
        g_scoreBoard->Message(4, msg, 0, 0x4e3e, score, 0, 0, (g_ts.flags & 0x30000) ? 1 : 2, 0, 0, 0x48);
    }
}

// Sound callback of the ramp-3 sound; type 3 with m_wire == 0x2b counts a ramp-3 shot.
// FUNCTION: TBL6MAIN 0x10008eb0
bool Sound_Ramp3(int type, TblHit* hit, PBBall* ball)
{
    if (type == 3) {
        if (ball->m_state == 2 && ball->m_wire == 0x2b) {
            Advance_Ramp3();
            g_api->RemoveBall(ball);
            Launch_Ball(0, 1.0f, 1);
            return true;
        }
    } else if (type == 0) {
        g_ts.ramp3SoundPlay = 0;
        return true;
    }
    return true;
}

// Ramp-3 mode (flag 17) start: ball lock with Ramp4M.tba.
// FUNCTION: TBL6MAIN 0x10008f00
void Start_Ramp3_Multiball()
{
    g_api->SetAmbient(0);
    g_ts.ramp3Jackpots = 0;
    SetFlag(17);
    Update_Trap2_Lamp();
    g_ts.modeStarting = 0;
    Unlight_Zone_Ride();
    g_ts.ramp3Level = 0;
    g_ts.lockAnimPlay = 0;
    Start_Multiball_Save();
    g_api->SaveBall(0, 0, 0);
    g_api->SaveBall(0, 0, 0);
    g_api->QueueMusic(0x13, 0, -1);
    g_ts.lockAnim = g_api->LoadAnim("Ramp4M.tba");
    g_api->LoadSounds(g_ramp3Sounds, 1);
    g_api->RedrawAnim(g_ts.ramp3SoundPlay);
    Update_Lamps();
    Load_Ramp_Sounds(false);
    g_scoreBoard->Message3T(2, 0x4eb3, 0x4eb4, 0, 0x4f79, 0, 0, 0);
    g_api->SetAmbient(0xfaa);
}

// Ramp-3 mode end: reaching the goal sets ramp3Done.
// FUNCTION: TBL6MAIN 0x10009000
void End_Ramp3_Multiball()
{
    if (TestFlag(17)) {
        ClearFlag(17);
        Update_Trap2_Lamp();
        g_scoreBoard->StopMode();
        if (g_ts.lockAnimPlay != 0)
            g_api->StopAnim(g_ts.lockAnimPlay);
        g_api->FreeAnim(&g_ts.lockAnim, 2);
        g_api->LoadSounds(g_ramp3Sounds, 0);
        if (g_ts.ramp3Jackpots >= g_ramp3Goal[g_ts.options[0x54 / 4]])
            g_ts.ramp3Done = 1;
        Check_Multiballs_Done();
        for (int i = 0; g_ramp3Lamps[i] != 0; i++) {
            int id = g_ramp3Lamps[i];
            g_api->LampStop(id);
            g_api->SetLampBank(id, 0);
        }
        Update_Lamps();
        Play_Table_Music();
    }
}

// Ramp-3 per-frame; same shape as Update_Ramp2.
// FUNCTION: TBL6MAIN 0x100090d0
void Update_Ramp3()
{
    if (!TestFlag(17)) {
        int lvl = g_ts.options[0x50 / 4];
        int n = (lvl >= 0 && lvl < 3) ? g_ramp3SoundChance[lvl] : g_ramp3SoundChance[0];
        if (g_ts.ramp3SoundPlay == 0 && g_ts.ramp3Sound != 0 && !TestFlag2(13) && !TestFlag2(15) && !TestFlag(5)
            && g_api->Rand(n) == 1)
            g_ts.ramp3SoundPlay = g_api->StartSoundAnim(g_ts.ramp3Sound, 1, 0x14, 0, 0x100000, 0, 2, Sound_Ramp3, 0, 1, 0, 0, 1);
        if (g_ts.ramp3Level >= 3 && Can_Start_Multiball()) {
            g_api->QueueMusic(0xe, 0, -1);
            g_ts.modeStarting = 1;
            g_api->CreateTimer(3.0f, Start_Ramp3_Multiball);
            Start_Ball_Save(8.0f);
        }
    } else {
        for (int i = 0; g_ramp3Lamps[i] != 0; i++) {
            int id = g_ramp3Lamps[i];
            if (!g_api->IsLampBlinking(id))
                g_api->Blink(id, g_api->RandomRange(200, 250, -1), 0, 1, 0);
            if (g_api->GetLampBank(id) != 1)
                g_api->SetLampBank(id, 1);
        }
    }
}

// A ramp-3 shot: raise the ramp-3 level.
// FUNCTION: TBL6MAIN 0x10009260
void Advance_Ramp3()
{
    if (!TestFlag(5)) {
        g_ts.ramp3Level++;
        g_api->PlaySound(0xce4, 0, 100, 0, 0, -1);
        if (g_ts.ramp3Level <= 3)
            g_scoreBoard->Message5(5, 0x4ebd, g_ts.ramp3Level, 2, 0x12);
        Load_Ramp_Sounds(false);
    }
}

// Count locked balls (4 lock slots in lockTimer/lockBall). *firstFree = first empty slot or -1.
// FUNCTION: TBL6MAIN 0x100092c0
int Count_Locks(int* firstFree)
{
    int n = 0;
    if (firstFree == 0)
        firstFree = &g_noLockSlot;
    *firstFree = -1;
    if (TestFlag(17)) {
        for (int i = 0; i < 4; i++) {
            if (g_ts.lockTimer[i] != 0)
                n++;
            else if (*firstFree < 0)
                *firstFree = i;
        }
    }
    return n;
}

// Ramp-3 jackpot: jackpotValue x1/x2/x3 by the number of locked balls.
// FUNCTION: TBL6MAIN 0x10009310
void Ramp3_Jackpot()
{
    if (TestFlag(17)) {
        int mult, lamp, msg;
        switch (Count_Locks(0)) {
        case 0:
            mult = 1;
            lamp = 0x10;
            msg = 0x4eb5;
            break;
        case 1:
            mult = 2;
            lamp = 0x11;
            msg = 0x4eb6;
            break;
        case 2:
        case 3:
            mult = 3;
            lamp = 0x12;
            msg = 0x4eb7;
            break;
        default:
            mult = 1;
            lamp = 0x10;
            msg = 0x4eb5;
            break;
        }
        g_api->QueueMusic(lamp, 0, -1);
        g_ts.ramp3Jackpots += mult;
        int score = g_ts.jackpotValue * mult;
        g_api->PlaySound(0xe13, 0, 100, 0, 0, -1);
        g_api->AddScore(score);
        g_scoreBoard->Message(4, msg, 0, 0x4e3e, score, 0, 0, 1, 0, 0, 0x48);
    }
}

// Lock a ball: park it off-table at (12000, 10000, 380) for 15 s. Three locked balls
// pay a x4 jackpot and release them all.
// FUNCTION: TBL6MAIN 0x100093f0
void Lock_Ball(PBBall* ball)
{
    if (TestFlag(17)) {
        g_api->PlaySound(0xce4, 0, 100, 0, 0, -1);
        int slot = 0;
        Count_Locks(&slot);
        if (slot >= 0) {
            g_api->SetBallTimer(ball, 150.0f);
            g_api->SetBallTimer2(ball, 150.0f);
            g_api->SetVelocity(ball, 0.0f, 0.0f, 0.0f);
            g_api->SetPosition(ball, 12000.0f, 10000.0f, 380.0f); // lock position
            g_ts.lockTimer[slot] = g_api->CreateTimerArg2(15.0f, Timer_Release_Lock, slot);
            g_ts.lockBall[slot] = ball;
        }
        int n = Count_Locks(0);
        if (n >= 3) {
            g_api->QueueMusic(0x16, 0, -1);
            g_api->PlaySound(0xe13, 0, 100, 0, 0, -1);
            int score = g_ts.jackpotValue * 4;
            g_api->AddScore(score);
            g_scoreBoard->Message(4, 0x4eb8, 0, 0x4e3e, score, 0, 0, 1, 0, 0, 0x48);
            for (int i = 0; i < 4; i++)
                Timer_Release_Lock(i);
        } else if (n >= 1) {
            g_api->QueueMusic(n == 1 ? 0x14 : 0x15, 0, -1);
            g_scoreBoard->Message(5, n == 1 ? 0x4eba : 0x4ebb, 0, 0, 0, 0, 0, 1, 0, 0, 0);
            int vol = Get_Bit_Depth() != 8 ? 30 : 15;
            if (g_ts.lockAnimPlay != 0)
                g_api->StopAnim(g_ts.lockAnimPlay);
            g_ts.lockAnimPlay = g_api->StartSoundAnim(g_ts.lockAnim, n, vol, 0, 0, 0, 0x20c, 0, 0, 0, 0, 0, 1);
        }
    }
}

// Timer callback: release the ball in lock slot `slot` back onto the table.
// FUNCTION: TBL6MAIN 0x10009600
void Timer_Release_Lock(int slot)
{
    int t = g_ts.lockTimer[slot];
    if (t != 0) {
        g_ts.lockTimer[slot] = 0;
        PBBall* ball = g_ts.lockBall[slot];
        g_ts.lockBall[slot] = 0;
        g_api->PutOnWire(ball, 0x2e, (float)(slot * 25 + 150), 6.0f);
        g_api->SetBallTimer(ball, 0.0f);
        g_api->SetBallTimer2(ball, 0.0f);
    }
}

// Speed-meter mode (flag 12) start: 10 shots (speedShots) to fill the meter (speedMeter).
// FUNCTION: TBL6MAIN 0x10009680
void Start_Speed_Meter()
{
    g_ts.speedMeterHits = 0;
    SetFlag(12);
    Update_Trap2_Lamp();
    g_ts.modeStarting = 0;
    Unlight_Zone_Ride();
    g_api->SetAmbient(0);
    g_api->LoadSounds(g_speedMeterSounds, 1);
    g_api->QueueMusic(0x27, 0, -1);
    g_api->QueueMusic(0x28, 0, -1);
    g_scoreBoard->Message3T(2, 0x4eca, 0x4ecb, 0, 0x4f69, 0, 0, 0);
    g_ts.speedShots = 10;
    g_ts.shownShots = 0;
    Start_Meter_Drain();
    g_scoreBoard->SetTimerValue(g_ts.speedShots);
    g_scoreBoard->SetTimerFrame(2);
    g_scoreBoard->SetTimerVisible(1);
    g_api->SetAmbient(0xfa6);
}

// Speed-meter end. The next start waits for speedCountdown <= 0; it is reset to 50 + 5 per lamp hunt played.
// FUNCTION: TBL6MAIN 0x10009770
void End_Speed_Meter()
{
    if (TestFlag(12)) {
        ClearFlag(12);
        Update_Trap2_Lamp();
        for (int i = 0; g_speedMeterLamps[i] != 0; i++)
            g_api->LampStop(g_speedMeterLamps[i]);
        Update_Lamps();
        g_api->LoadSounds(g_speedMeterSounds, 0);
        g_ts.speedShots = 10;
        g_ts.speedMeter = 0.0f;
        g_ts.speedCountdown = g_ts.lampHuntsPlayed * 5 + 50;
        g_scoreBoard->StopMode();
        g_scoreBoard->SetTimerFrame(0);
        g_scoreBoard->SetTimerVisible(0);
        g_scoreBoard->SetTimerId(-1);
        Close_Zone_Ride();
        if (g_ts.meterDrainTimer != 0)
            g_api->KillTimer(g_ts.meterDrainTimer);
        g_ts.meterDrainTimer = 0;
        Play_Table_Music();
    }
}

// Same check as Can_Start_Multiball (no other mode running).
// FUNCTION: TBL6MAIN 0x10009860
bool Can_Start_Speed_Meter()
{
    if (g_ts.modeStarting)
        return false;
    char* pl = g_api->GetGame();
    if (pl[0x28])
        return false;
    if (pl[0x2b])
        return false;
    if (TestFlag(1))
        return false;
    if (TestFlag(2))
        return false;
    if (TestFlag(3))
        return false;
    if (TestFlag(4))
        return false;
    if (TestFlag(5))
        return false;
    if (TestFlag(6))
        return false;
    if (TestFlag(7))
        return false;
    if (TestFlag(8))
        return false;
    if (TestFlag(9))
        return false;
    if (TestFlag(10))
        return false;
    if (TestFlag(13))
        return false;
    if (TestFlag(14))
        return false;
    if (TestFlag(15))
        return false;
    if (TestFlag(16))
        return false;
    if (TestFlag(17))
        return false;
    return true;
}

// Speed-meter per-frame: the meter drains by 0.1 per frame when no shot was made for 15 s.
// FUNCTION: TBL6MAIN 0x10009950
void Update_Speed_Meter()
{
    if (!TestFlag(12)) {
        if (g_ts.speedCountdown <= 0 && Can_Start_Speed_Meter())
            Start_Speed_Meter();
    } else {
        if (g_ts.meterDrainTimer == 0) {
            g_ts.speedMeter -= 0.1f;
            if (g_ts.speedMeter < 0.0f)
                g_ts.speedMeter = 0.0f;
        }
        if (g_ts.speedShots >= 0 && g_ts.speedShots != g_ts.shownShots)
            g_scoreBoard->SetTimerValue(g_ts.speedShots);
        for (int i = 0; g_speedMeterLamps[i] != 0; i++) {
            int id = g_speedMeterLamps[i];
            if (!g_api->IsLampBlinking(id))
                g_api->Blink(id, g_api->RandomRange(200, 250, -1), 0, 1, 0);
        }
    }
}

// Ten meter fills: end the mode and arm the lamp hunt (flags2 bit 13).
// FUNCTION: TBL6MAIN 0x10009a30
void Complete_Speed_Meter()
{
    g_ts.meterFills = 0;
    g_ts.flags2 |= 1 << 13;
    End_Speed_Meter();
    g_api->CreateTimer(5.0f, Update_Fill_Lamps);
    int lamp = 0x27;
    for (int t = 0x249; t <= 0x2d0; t += 15) {
        g_api->LampOff(lamp, -1);
        g_api->Blink(lamp, t, 4000, 0, 0);
        lamp++;
    }
}

// One meter fill: advance the fill count (lamps 0x27..0x30).
// FUNCTION: TBL6MAIN 0x10009ab0
void Add_Meter_Fill(bool show)
{
    g_ts.totalMeterFills++;
    g_ts.meterFills++;
    g_api->AddStats(0, 0, 1, 0);
    g_api->PlaySound(0xd46, 0, 100, 0, 0, -1);
    if (show) {
        int msg = 0;
        if (g_ts.meterFills >= 1 && g_ts.meterFills <= 10)
            msg = g_meterFillMsg[g_ts.meterFills];
        g_scoreBoard->Message3T(5, 0x4ece, 0, 0, msg, 0, 2, 0);
    }
    if (g_ts.meterFills < 10) {
        int lamp = g_ts.meterFills + 0x26;
        if (lamp < 0x27)
            lamp = 0x27;
        else if (lamp > 0x30)
            lamp = 0x30;
        g_api->LampOn(lamp, -1);
        g_api->Blink(lamp, 100, 2000, 1, 0);
    } else {
        Complete_Speed_Meter();
    }
}

// FUNCTION: TBL6MAIN 0x10009b90
void Update_Fill_Lamps()
{
    int last = g_ts.meterFills + 0x26;
    for (int i = 0x27; i <= 0x30; i++) {
        if (i <= last)
            g_api->LampOn(i, -1);
        else
            g_api->LampOff(i, -1);
    }
}

// Speed-meter shot: add 0.2 * speed * scale (clamped 25..90) to the meter; over 100
// pays 100000 and counts a fill. Each call uses one of the 10 shots.
// FUNCTION: TBL6MAIN 0x10009bd0
void Add_Speed(Vec3 v, float scale)
{
    if (TestFlag(12)) {
        Start_Meter_Drain();
        int n = (int)((float)sqrt(v.z * v.z + v.y * v.y + v.x * v.x) * scale * 0.2f);
        g_ts.speedMeter += ClampI(n, 25, 90);
        g_api->PlaySound(0xd47 + g_api->Rand(5), 0, 100, 0, 0, -1);
        if (g_ts.speedMeter > 100.0f) {
            g_ts.speedMeter = 0.0f;
            g_api->AddScore(100000);
            Add_Meter_Fill(true);
        }
        if (--g_ts.speedShots <= 0)
            End_Speed_Meter();
    }
}

// FUNCTION: TBL6MAIN 0x10009cc0
void Start_Meter_Drain()
{
    if (g_ts.meterDrainTimer != 0)
        g_api->KillTimer(g_ts.meterDrainTimer);
    g_ts.meterDrainTimer = g_api->CreateTimer(15.0f, Timer_Meter_Drain);
}

// FUNCTION: TBL6MAIN 0x10009d00
void Timer_Meter_Drain()
{
    g_ts.meterDrainTimer = 0;
}

// FUNCTION: TBL6MAIN 0x10009d10
void Show_Hide_Seek()
{
    g_scoreBoard->StopMode();
    g_scoreBoard->StopMessage(-1);
    g_scoreBoard->SetTimerVisible(0);
    g_scoreBoard->SetTimerId(-1);
    g_scoreBoard->Message3T(2, 0x4ecf, 0x4ed0, 0, 0x4f70, 0, 0, 0);
}

// Blink period for the hide-and-seek lamp: 50 per second left, clamped to 50..250.
// FUNCTION: TBL6MAIN 0x10009d70
int Blink_Hide_Seek()
{
    int t = 0;
    if (g_ts.hideFindTimer != 0)
        t = g_api->TimerLeft(g_ts.hideFindTimer);
    t *= 50;
    if (t < 50)
        return 50;
    if (t > 250)
        return 250;
    return t;
}

// FUNCTION: TBL6MAIN 0x10009db0
bool Sound_Hide_Seek_Intro(int type, TblHit* hit, PBBall* ball)
{
    if (type == 0)
        g_ts.hideIntroPlaying = 0;
    return true;
}

// FUNCTION: TBL6MAIN 0x10009dd0
bool Sound_Hide_Spot(int type, TblHit* hit, PBBall* ball)
{
    if (type == 0)
        g_ts.hideSpotPlay = 0;
    return true;
}

// Hide and seek (flag 14) start, with HideSeek.tba.
// FUNCTION: TBL6MAIN 0x10009df0
void Start_Hide_Seek()
{
    g_ts.hideSeekHits = 0;
    SetFlag(14);
    Update_Trap2_Lamp();
    g_ts.modeStarting = 0;
    Unlight_Zone_Ride();
    g_api->SetAmbient(0);
    g_ts.hideSeekAnim = g_api->LoadAnim("HideSeek.tba");
    g_api->LoadSounds(g_hideSeekSounds, 1);
    g_api->SetBallTimer(0, 9.0f);
    Timer_Hide_Find();
    Timer_Hide_Spot();
    g_ts.hideIntroPlaying = 1;
    g_api->StartSoundAnim(g_ts.hideSeekAnim, 1, 0x1e, 0, 0, 0x20, 0, Sound_Hide_Seek_Intro, 0, 0, 0, 0, 1);
    g_api->SetAmbient(0xfa9);
}

// FUNCTION: TBL6MAIN 0x10009ec0
void Timer_Hide_Find()
{
    g_ts.hideFindTimer = 0;
    g_ts.hideValue = 100000;
    Show_Hide_Seek();
    g_api->LampStop(0x39);
    g_api->SetLampBank(0x39, 0);
}

// FUNCTION: TBL6MAIN 0x10009f00
void Timer_Hide_Spot()
{
    g_ts.hideSpot = 0;
    g_ts.hideSpotTimer = 0;
}

// FUNCTION: TBL6MAIN 0x10009f10
void End_Hide_Seek()
{
    if (TestFlag(14)) {
        ClearFlag(14);
        Update_Trap2_Lamp();
        if (g_ts.hideSpotPlay != 0)
            g_api->StopAnim(g_ts.hideSpotPlay);
        g_api->KillAllSparkles();
        SetTimer(&g_ts.hideFindTimer, -1.0f, 0);
        g_api->LampStop(0x39);
        g_api->SetLampBank(0x39, 0);
        g_api->FreeAnim(&g_ts.hideSeekAnim, 400);
        g_api->LoadSounds(g_hideSeekSounds, 0);
        g_scoreBoard->StopMode();
        g_scoreBoard->SetTimerVisible(0);
        g_scoreBoard->SetTimerId(-1);
        Play_Table_Music();
    }
}

// Hide and seek per-frame: 1 in 50 frames pick a hiding spot (1..6, or 7 when the
// player byte 0x59 is set). The spot stays for 18 s; a ball inside its box finds it.
// FUNCTION: TBL6MAIN 0x10009fe0
void Update_Hide_Seek()
{
    if (!TestFlag(14)) {
        if (TestFlag2(14) && Can_Start_Mode()) {
            g_ts.flags2 &= ~(1 << 14);
            Start_Hide_Seek();
        }
        return;
    }
    if (g_ts.hideIntroPlaying)
        return;
    if (g_ts.hideSpot == 0 && g_ts.hideFindTimer == 0 && g_api->Rand(50) == 1) {
        g_ts.hideSpot = g_api->Rand(6) + 1;
        char* pl = g_api->GetGame();
        if (pl[0x59]) {
            g_ts.hideSpot = 7;
            pl[0x59] = 0;
        }
        g_ts.hideBox = g_hideBox[g_ts.hideSpot - 1]; // world-space box of the spot
        g_ts.hideSpotTimer = g_api->CreateTimer(18.0f, Timer_Hide_Spot);
        g_ts.hideSpotPlay = g_api->StartSoundAnim(g_ts.hideSeekAnim, g_ts.hideSpot + 1, 0xc, 2, 0, 0, g_hideSnd[g_ts.hideSpot - 1],
                                   Sound_Hide_Spot, 0, 0, 0, 0, 1);
        g_api->QueueMusic(0x4b, 0, -1);
        if (g_ts.hideSpot == 7)
            g_api->PlaySound(0xd4e, 0, 100, 0, 0, -1);
        else
            g_api->PlaySound(0xd4d, 0, 100, 0, 0, -1);
        g_api->KillAllSparkles();
        Vec2 lamp = g_hideLamp[g_ts.hideSpot - 1];
        if (lamp.x > 0.0f)
            g_ts.hideCamera = g_api->StartSparkle((int)lamp.x, (int)lamp.y, 15000, 0x32);
    }
    if (g_ts.hideSpot != 0) {
        for (int i = 0; i < 16; i++) {
            PBBall* ball = g_api->GetBallN(i);
            if (ball->m_active && ((InBoxBool)InBox)(&g_ts.hideBox, ball))
                Find_Hide_Spot(ball);
        }
    }
}

// Spot found: 15 s to hit the target (Hit_Hide_Seek_Trap) for the current value.
// FUNCTION: TBL6MAIN 0x1000a200
void Find_Hide_Spot(PBBall* ball)
{
    if (g_ts.hideFindTimer == 0) {
        g_ts.hideFindTimer = g_api->CreateTimer(15.0f, Timer_Hide_Find);
        if (g_ts.hideSpotPlay != 0)
            g_api->ClearAnimLoops(g_ts.hideSpotPlay);
        g_api->QueueMusic(0x4c, 0, -1);
        g_api->PlaySound(0xcfe, 0, 100, 0, 0, -1);
        g_api->AddScore(50000);
        g_api->KillAllSparkles();
        g_api->StartSparkle(0x17c, 0x88, 15000, 0x32);
        g_scoreBoard->StopMode();
        g_scoreBoard->StopMessage(-1);
        g_scoreBoard->Interrupt(2, 0x4ecf, 0, 0x4ed1, g_ts.hideValue, g_hideSpotMsg[g_ts.hideSpot], 0, 0, 0, 0, 0x48);
        g_scoreBoard->SetTimerId(g_ts.hideFindTimer);
        g_scoreBoard->SetTimerVisible(1);
        g_scoreBoard->SetTimerFrame(0);
        g_api->SetLampBank(0x39, 1);
        g_api->Blink(0x39, 100, 0, 1, Blink_Hide_Seek);
    }
}

// Hide-and-seek target: pays hideValue (then +100000, cap 1000000) while the find timer runs,
// else 10 points.
// FUNCTION: TBL6MAIN 0x1000a350
void Hit_Hide_Seek_Trap(PBBall* ball)
{
    if (g_ts.hideFindTimer != 0) {
        g_api->KillTimer(g_ts.hideFindTimer);
        g_ts.hideFindTimer = 0;
        g_api->LampStop(0x39);
        g_api->SetLampBank(0x39, 0);
        Show_Hide_Seek();
        g_api->KillAllSparkles();
        g_api->QueueMusic(0x4d, 0, -1);
        g_api->PlaySound(0xd4c, 0, 100, 0, 0, -1);
        g_api->AddScore(g_ts.hideValue);
        g_api->SetBallTimer(ball, 1.0f);
        g_scoreBoard->Message3T(5, 0x4ed3, g_ts.hideValue, 0, 0, 0, 2, 0x12);
        g_ts.hideValue = ClampI(g_ts.hideValue + 100000, 0, 1000000);
    } else {
        g_api->QueueMusic(0x4a, 0, -1);
        g_api->PlaySound(0xd76, 0, 100, 0, 0, -1);
        g_api->AddScore(10);
        g_api->SetBallTimer(ball, 2.0f);
        g_scoreBoard->Message4(4, 0x4ed2, 2, 0);
    }
}

// true when a mode may start: a ball is in play and no mode is running.
// FUNCTION: TBL6MAIN 0x1000a4b0
bool Can_Award_Mode()
{
    if (g_api->NumBalls() < 1)
        return false;
    return !Is_Mode_Running();
}

// Lamp-hunt timer expired (state 3).
// FUNCTION: TBL6MAIN 0x1000a4d0
void Timer_Lamp_Hunt()
{
    if (g_ts.lampHuntState == 0)
        g_ts.lampHuntState = 3;
    g_ts.lampHuntTimer = 0;
}

// FUNCTION: TBL6MAIN 0x1000a4f0
void Timer_Lamp_Hunt_Effects()
{
    g_ts.lampHuntState = 2;
}

// Lamp-hunt blink period: 20 per second left, clamped to 50..500.
// FUNCTION: TBL6MAIN 0x1000a500
int Blink_Lamp_Hunt()
{
    int t = 0;
    if (g_ts.lampHuntTimer != 0)
        t = g_api->TimerLeft(g_ts.lampHuntTimer);
    t *= 20;
    if (t < 50)
        return 50;
    if (t > 500)
        return 500;
    return t;
}

// FUNCTION: TBL6MAIN 0x1000a540
void Hold_Balls()
{
    g_api->SetBallTimer(0, 300.0f);
    g_api->SetBallTimer2(0, 300.0f);
}

// Park every active ball at (i - 6840, 20400, 380), stopped. Used around sub-table switches.
// FUNCTION: TBL6MAIN 0x1000a560
void Park_Balls()
{
    for (int i = 0; i < 16; i++) {
        PBBall* ball = g_api->GetBallN(i);
        if (ball->m_active) {
            g_api->SetBallTimer(ball, 0.0f);
            g_api->SetBallTimer2(ball, 0.0f);
            g_api->SetPosition(ball, (float)(i - 6840), 20400.0f, 380.0f);
            g_api->SetVelocity(ball, 0.0f, 0.0f, 0.0f);
        }
    }
}

// Lamp hunt (flag 13) start: switch to sub-table "B", 30 s to hit each lamp in g_lampHuntLamps.
// FUNCTION: TBL6MAIN 0x1000a5e0
void Start_Lamp_Hunt()
{
    g_ts.lampHuntHits = 0;
    SetFlag(13);
    Update_Trap2_Lamp();
    g_ts.modeStarting = 0;
    Unlight_Zone_Ride();
    g_api->SetAmbient(0);
    Init_Table_Variant("B");
    g_api->LoadSounds(g_lampHuntSounds, 1);
    g_api->QueueMusic(0x45, 0, -1);
    g_api->QueueMusic(0x46, 0, -1);
    g_scoreBoard->Message3T(2, 0x4ed4, 0x4ed5, 0, 0x4f69, 0, 0, 0);
    g_ts.lampHuntState = 0;
    g_ts.lampHuntTimer = g_api->CreateTimer(30.0f, Timer_Lamp_Hunt);
    g_ts.effectsLeft = g_ts.options[0x14c / 4] / 2 + 30;
    g_ts.effectChance = 1500 / (g_ts.options[0x14c / 4] + 50);
    g_scoreBoard->SetTimerId(g_ts.lampHuntTimer);
    g_scoreBoard->SetTimerVisible(1);
    g_scoreBoard->SetTimerFrame(0);
    Park_Balls();
    memset(g_ts.lampHit, 0, sizeof(g_ts.lampHit));
    g_api->SetAmbient(0xfab);
}

// Lamp hunt end: light letter 4 and go back to the default table variant (g_emptyStr, "").
// FUNCTION: TBL6MAIN 0x1000a740
void End_Lamp_Hunt()
{
    if (TestFlag(13)) {
        ClearFlag(13);
        Update_Trap2_Lamp();
        g_api->SetAmbient(0);
        g_ts.lampHuntsPlayed++;
        Light_Letter(4, 1, 0);
        for (int i = 0; g_lampHuntLamps[i] != 0; i++) {
            int id = g_lampHuntLamps[i];
            g_api->LampStop(id);
            g_api->SetLampBank(id, 0);
        }
        Park_Balls();
        g_api->LoadSounds(g_lampHuntSounds, 0);
        Init_Table_Variant(g_emptyStr);
        g_scoreBoard->StopMode();
        g_scoreBoard->SetTimerVisible(0);
        g_scoreBoard->SetTimerId(-1);
        Play_Table_Music();
    }
}

// Lamp hunt per-frame. lampHuntState: 0 hunting, 1 all lit (random effects, Play_Random_Effect),
// 2 effects done, 3 time out. Also arms the mode at random (1 in 500) when autoLampHunt is set.
// FUNCTION: TBL6MAIN 0x1000a820
void Update_Lamp_Hunt()
{
    if (!TestFlag(13)) {
        if (g_ts.autoLampHunt != 0 && g_api->Rand(500) == 1)
            g_ts.flags2 |= 1 << 13;
        if (TestFlag2(13) && Can_Award_Mode()) {
            g_ts.flags2 &= ~(1 << 13);
            g_ts.modeStarting = 1;
            g_api->PlaySound(0xcf0, 0, 100, 0, 0, -1);
            g_api->StartLampAttract(3);
            g_api->CreateTimer(6.0f, Start_Lamp_Hunt);
            Start_Ball_Save(11.0f);
        }
        return;
    }
    switch (g_ts.lampHuntState) {
    case 0: {
        for (int i = 0; g_lampHuntLamps[i] != 0; i++) {
            int id = g_lampHuntLamps[i];
            if (!g_api->IsLampBlinking(id)) {
                g_api->SetLampBank(id, g_ts.lampHit[id] == 0);
                g_api->Blink(id, g_api->RandomRange(100, 300, -1), 0, 1, Blink_Lamp_Hunt);
            }
        }
        break;
    }
    case 1:
        if (g_ts.effectsLeft != 0 && g_api->Rand(g_ts.effectChance) == 0) {
            Play_Random_Effect();
            if (--g_ts.effectsLeft == 0)
                g_api->CreateTimer(4.0f, Timer_Lamp_Hunt_Effects);
        }
        break;
    case 2:
        if (g_ts.lampHuntHold == 0)
            End_Lamp_Hunt();
        break;
    case 3:
        if (g_ts.lampHuntHold == 0)
            End_Lamp_Hunt();
        break;
    }
}

// Random effect: entry n + 3 (n = 0..11) of handle 4 at a random x/y offset, plus one of the
// sounds 0xd50..0xd54.
// FUNCTION: TBL6MAIN 0x1000a9f0
void Play_Random_Effect()
{
    int n = g_api->Rand(12);
    int x = 0;
    int y = 0;
    switch (n) {
    case 0:
        switch (g_api->Rand(3)) {
        case 0:
            x = g_api->RandomRange(0, 450, -1);
            break;
        case 1:
            y = g_api->RandomRange(0, 300, -1);
            break;
        case 2:
            x = g_api->RandomRange(350, 450, -1);
            y = g_api->RandomRange(0, 300, -1);
            break;
        }
        break;
    case 1:
        x = 0;
        y = g_api->RandomRange(-50, 250, -1);
        break;
    case 2:
        switch (g_api->Rand(3)) {
        case 0:
            x = g_api->RandomRange(-50, 450, -1);
            break;
        case 1:
            y = g_api->RandomRange(0, 325, -1);
            break;
        case 2:
            x = g_api->RandomRange(350, 450, -1);
            y = g_api->RandomRange(0, 325, -1);
            break;
        }
        break;
    case 3:
        switch (g_api->Rand(3)) {
        case 0:
            x = g_api->RandomRange(-250, -150, -1);
            break;
        case 1:
            x = g_api->RandomRange(100, 250, -1);
            break;
        case 2:
            y = g_api->RandomRange(-125, -50, -1);
            break;
        }
        break;
    case 4:
        switch (g_api->Rand(3)) {
        case 0:
            x = g_api->RandomRange(-125, 0, -1);
            break;
        case 1:
            x = g_api->RandomRange(325, 450, -1);
            break;
        case 2:
            y = g_api->RandomRange(-375, 0, -1);
            break;
        }
        break;
    case 5:
        switch (g_api->Rand(3)) {
        case 0:
            x = g_api->RandomRange(-50, 0, -1);
            break;
        case 1:
            x = g_api->RandomRange(375, 500, -1);
            break;
        case 2:
            y = g_api->RandomRange(-350, 25, -1);
            break;
        }
        break;
    case 6:
        switch (g_api->Rand(3)) {
        case 0:
            x = g_api->RandomRange(-100, 0, -1);
            break;
        case 1:
            x = g_api->RandomRange(350, 475, -1);
            break;
        case 2:
            y = g_api->RandomRange(-325, 25, -1);
            break;
        }
        break;
    case 7:
        switch (g_api->Rand(3)) {
        case 0:
            x = g_api->RandomRange(-150, 0, -1);
            break;
        case 1:
            x = g_api->RandomRange(325, 450, -1);
            break;
        case 2:
            y = g_api->RandomRange(-300, 50, -1);
            break;
        }
        break;
    case 8:
        switch (g_api->Rand(3)) {
        case 0:
            x = g_api->RandomRange(-50, 400, -1);
            y = g_api->RandomRange(-50, 0, -1);
            break;
        case 1:
            x = g_api->RandomRange(300, 400, -1);
            y = g_api->RandomRange(0, 300, -1);
            break;
        case 2:
            y = g_api->RandomRange(-50, 0, -1); // overwritten on the next line
            y = g_api->RandomRange(0, 300, -1);
            break;
        }
        break;
    case 9:
        switch (g_api->Rand(3)) {
        case 0:
            x = g_api->RandomRange(-100, 350, -1);
            break;
        case 1:
            x = g_api->RandomRange(250, 350, -1);
            y = g_api->RandomRange(0, 300, -1);
            break;
        case 2:
            x = g_api->RandomRange(-100, -50, -1);
            y = g_api->RandomRange(0, 300, -1);
            break;
        }
        break;
    case 10:
        x = g_api->RandomRange(-100, 350, -1);
        break;
    case 11:
        x = g_api->RandomRange(-150, 400, -1);
        break;
    }
    g_api->PlaySound(0xd50 + g_api->Rand(5), g_api->Rand(150) - 75, 100, 0, 0, -1);
    g_api->StartSoundAnim(4, n + 3, 0x1e, 0, 0, 0x20, 1, 0, 0, 0, x, y, 1);
}

// Lamp hunt: id was hit. New lamp: 250000, timer back to 30 s; repeat lamp: 100000 and
// +10 s (cap 30). All lamps lit pays 1000000 and moves to state 1.
// FUNCTION: TBL6MAIN 0x1000aec0
void Hit_Lamp(int id)
{
    Hit_Lights_Out_Lamp(id);
    if (!TestFlag(13) || g_ts.lampHuntTimer == 0 || g_ts.lampHuntState != 0)
        return;
    bool found = false;
    for (int i = 0; g_lampHuntLamps[i] != 0; i++) {
        if (id == g_lampHuntLamps[i])
            found = true;
    }
    if (!found)
        return;
    int left = g_api->TimerLeft(g_ts.lampHuntTimer);
    g_api->KillTimer(g_ts.lampHuntTimer);
    g_ts.lampHuntTimer = 0;
    if (g_ts.lampHit[id]) {
        g_ts.lampHuntTimer = g_api->CreateTimer((float)ClampI(left + 10, 0, 30), Timer_Lamp_Hunt);
        int n = 0;
        for (i = 0; g_lampHuntLamps[i] != 0; i++) {
            if (!g_ts.lampHit[g_lampHuntLamps[i]])
                n++;
        }
        g_api->AddScore(100000);
        g_scoreBoard->Message(4, 0x4e3e, 100000, 0x4ed6 + (bool)(n != 1), n, 0, 0, 1, 0, 0, 0x5a);
        g_api->PlaySound(0xd78, 0, 100, 0, 0, -1);
    } else {
        g_ts.lampHuntTimer = g_api->CreateTimer(30.0f, Timer_Lamp_Hunt);
        g_ts.lampHit[id] = 1;
        g_api->SetLampBank(id, 0);
        int n = 0;
        int total = 0;
        for (i = 0; g_lampHuntLamps[i] != 0; i++) {
            total++;
            if (!g_ts.lampHit[g_lampHuntLamps[i]])
                n++;
        }
        g_api->AddScore(250000);
        g_api->PlaySound(0xd77, 0, 100, 0, 0, -1);
        if (n > 0)
            g_scoreBoard->Message(4, 0x4e3e, 250000, 0x4ed6 + (bool)(n != 1), n, 0, 0, 2, 0, 0, 0x5a);
        if (n == 0) {
            g_api->AddScore(1000000);
            g_scoreBoard->StopMessage(-1);
            g_scoreBoard->Message5(5, 0x4e3e, 1000000, 2, 0x12);
            g_api->SetAmbient(0);
            g_api->PlaySound(0xcf0, 0, 100, 0, 0, -1);
            g_ts.lampHuntState = 1;
            g_api->KillTimer(g_ts.lampHuntTimer);
            g_ts.lampHuntTimer = 0;
            Hold_Balls();
            g_scoreBoard->SetTimerVisible(0);
            g_scoreBoard->SetTimerId(-1);
            for (i = 0; g_lampHuntLamps[i] != 0; i++) {
                int lamp = g_lampHuntLamps[i];
                g_api->LampStop(lamp);
                g_api->SetLampBank(lamp, 0);
            }
        } else if (n == 1) {
            g_api->QueueMusic(0x49, 0, -1);
        } else if (n <= total / 2 && n + 1 > total / 2) {
            g_api->QueueMusic(0x48, 0, -1);
        } else {
            g_api->QueueMusic(0x47, 0, -1);
        }
    }
    if (g_ts.lampHuntTimer != 0)
        g_scoreBoard->SetTimerId(g_ts.lampHuntTimer);
}

// LightsOut light positions: x, y and the hit radius in z (1.75 * 768 world units).
// DECOMP: static initializer of g_lightPos (0x10017248): $E2 (0x1000b220) jumps to $E1.
// FUNCTION: TBL6MAIN 0x1000b220
// SYMBOL: _$E2
// FUNCTION: TBL6MAIN 0x1000b230
// SYMBOL: _$E1
extern const float g_lightRadius; // 0x100158f4 = 1.75f (DECOMP: extern so the multiply is not folded)
Vec3 g_lightPos[10] = {
    {-16512.0f, 16742.400390625f, g_lightRadius * 768.0f},
    {-14415.3603515625f, 15552.0f, g_lightRadius * 768.0f},
    {-7011.83984375f, 14092.80078125f, g_lightRadius * 768.0f},
    {-4646.400390625f, 14784.0f, g_lightRadius * 768.0f},
    {-3072.0f, 14891.51953125f, g_lightRadius * 768.0f},
    {1067.52001953125f, 15989.759765625f, g_lightRadius * 768.0f},
    {768.0f, 13808.6396484375f, g_lightRadius * 768.0f},
    {2526.719970703125f, 15014.3994140625f, g_lightRadius * 768.0f},
    {4070.400146484375f, 13785.6005859375f, g_lightRadius * 768.0f},
    {6405.1201171875f, 13248.0f, g_lightRadius * 768.0f},
};

// LightsOut status message: number of lights still on.
// FUNCTION: TBL6MAIN 0x1000b330
void Show_Lights_Out()
{
    int n = 0;
    for (int i = 0; i < 10; i++) {
        if (g_ts.lightFade[i] == 0)
            n++;
    }
    g_scoreBoard->Message3T(2, 0x4ed8, 0x4ed9, 0, 0x4f86 + n, 0, 0, 0);
}

extern const int g_lightsOutSounds[]; // 0x1001587c id list {0xcf2,0xd02,0xd50,0xd51,..}

// LightsOut (flag 15) start: sub-table "B", LOUTF%02d.flx overlay, 10 lights on.
// FUNCTION: TBL6MAIN 0x1000b370
void Start_Lights_Out()
{
    SetFlag(15);
    g_ts.lightsOutHits = 0;
    Update_Trap2_Lamp();
    g_ts.modeStarting = 0;
    g_api->SetAmbient(0);
    Init_Table_Variant("B");
    g_ts.lightsOutAnim = g_api->LoadAnim("LightsOut.tba");
    g_api->ShadeMask("LOUTF%02d.flx", -1);
    g_api->LoadSounds(g_lightsOutSounds, 1);
    g_ts.lightsOutState = 1;
    memset(g_ts.lightFade, 0, sizeof(g_ts.lightFade));
    memset(g_ts.lightRedraw, 0, sizeof(g_ts.lightRedraw));
    memset(g_ts.lightFadeDelay, 0, sizeof(g_ts.lightFadeDelay));
    memset(g_ts.lightsOutSpare, 0, sizeof(g_ts.lightsOutSpare));
    memset(g_ts.lampHit, 0, sizeof(g_ts.lampHit));
    Update_Lamps();
    Set_Zone_Ride(1);
    Set_Zone_Flippers(1);
    Park_Balls();
    g_ts.effectsLeft = 0;
    g_ts.effectChance = 1500 / (g_ts.options[0x14c / 4] + 50);
    g_scoreBoard->StopMessage(-1);
    Show_Lights_Out();
    g_api->QueueMusic(0x4e, 0, -1);
    g_api->QueueMusic(0x4f, 0, -1);
    g_api->SetAmbient(4004);
}

// FUNCTION: TBL6MAIN 0x1000b4d0
void End_Lights_Out()
{
    if (TestFlag(15)) {
        ClearFlag(15);
        Update_Trap2_Lamp();
        g_api->SetAmbient(0);
        for (int i = 0; g_lampHuntLamps[i] != 0; i++) {
            int lamp = g_lampHuntLamps[i];
            g_api->LampStop(lamp);
            g_api->SetLampBank(lamp, 0);
        }
        g_api->LoadSounds(g_lightsOutSounds, 0);
        g_api->FreeAnim(&g_ts.lightsOutAnim, 2);
        g_api->ShadeMask(0, 0);
        Init_Table_Variant(g_emptyStr);
        Park_Balls();
        g_ts.trap1Count = 0;
        Set_Zone_Ride(0);
        g_api->AddStats(0, 0, 0, 1);
        g_scoreBoard->StopMode();
        Play_Table_Music();
    }
}

extern const int g_lightOutFrame[]; // 0x100158cc flx frame by light (-1 = none)

// Light idx put out by a ball: 100000, starts its fade (lightFade 1..6, then -1).
// FUNCTION: TBL6MAIN 0x1000b5c0
void Put_Out_Light(int idx)
{
    if (TestFlag(15) && g_ts.lightFade[idx] == 0) {
        g_ts.lightFade[idx] = 1;
        int n = 0;
        for (int i = 0; i < 10; i++)
            n += g_ts.lightFade[i] == 0;
        if (g_lightOutFrame[idx] >= 0)
            g_api->ShadeMask(g_emptyStr, g_lightOutFrame[idx]);
        g_api->PlaySound(0xcf2, 0, 100, 0, 0, -1);
        if (n == 1)
            g_api->QueueMusic(0x52, 0, -1);
        else if (n == 5)
            g_api->QueueMusic(0x51, 0, -1);
        else
            g_api->QueueMusic(0x50, 0, -1);
        g_api->AddScore(100000);
        g_scoreBoard->Message(4, 0x4e3e, 100000, 0x4edc + (bool)(n != 1), n, 0, 0, 2, 0, 0, 0x5a);
        Show_Lights_Out();
    }
}

extern const int g_lightFrame[]; // 0x100158a4 flx frame per light

// LightsOut per-frame. Armed when all six letters are lit. lightsOutState: 1 put lights out
// (ball within radius z of a light), 2 all out, 3 lamp collection as in the lamp hunt;
// ends when one ball or fewer is left.
// FUNCTION: TBL6MAIN 0x1000b6c0
void Update_Lights_Out()
{
    if (!TestFlag(15)) {
        if (AllEqual(g_ts.letters, 6, 1) && Can_Award_Mode()) {
            memset(g_ts.letters, 0, 6);
            Update_Lamps();
            g_ts.modeStarting = 1;
            g_api->PlaySound(0xcf0, 0, 100, 0, 0, -1);
            g_api->StartLampAttract(3);
            g_api->CreateTimer(6.0f, Start_Lights_Out);
            Start_Ball_Save(11.0f);
        }
        return;
    }
    int i;
    for (i = 0; i < 10; i++) {
        if (g_ts.lightRedraw[i]) {
            g_api->DrawFrame(g_ts.lightsOutAnim, i + 1, 1, 0x10, -1, 0, 0);
            g_ts.lightRedraw[i] = 0;
        }
    }
    switch (g_ts.lightsOutState) {
    case 1: {
        for (int b = 0; b < 16; b++) {
            PBBall* ball = g_api->GetBallN(b);
            if (ball->m_active) {
                for (i = 0; i < 10; i++) {
                    Vec3 c = g_lightPos[i];
                    float dx = c.x - ball->px;
                    float dy = c.y - ball->py;
                    if ((float)sqrt(dx * dx + dy * dy) < c.z)
                        Put_Out_Light(i);
                }
            }
        }
        bool done = true;
        // Lights are numbered from 1 (n); the arrays are indexed by n - 1.
        for (int j = 0; j < 10; j++) {
            int n = j + 1;
            int v = g_ts.lightFade[n - 1];
            int fr = g_lightFrame[n - 1];
            if (v == 0) {
                g_api->DrawFrame(g_ts.lightsOutAnim, n, 1, 0, 99999, 0, 0);
                g_api->DrawFrame(g_ts.lightsOutAnim, n, 0, 0, fr, 0, 0);
                g_ts.lightRedraw[n - 1] = 1;
                done = false;
            } else if (v > 6) {
                g_ts.lightFade[n - 1] = -1;
            } else if (v > 0) {
                g_ts.lightRedraw[n - 1] = 1;
                done = false;
                g_api->DrawFrame(g_ts.lightsOutAnim, n, g_ts.lightFade[n - 1] + 1, 0, fr, 0, 0);
                if (++g_ts.lightFadeDelay[n - 1] > 10) {
                    g_ts.lightFadeDelay[n - 1] = 0;
                    g_ts.lightFade[n - 1]++;
                }
            }
        }
        if (done)
            g_ts.lightsOutState = 2;
        break;
    }
    case 2:
        g_api->ResetScreen();
        g_ts.lightsOutState = 3;
        g_api->SaveBall(0, 0, 0);
        g_api->SaveBall(0, 0, 0);
        g_scoreBoard->StopMode();
        g_scoreBoard->Interrupt3T(2, 0x4ed8, 0x4eda, 0, 0x4f86, 0, 0, 0);
        g_api->SetAmbient(0xfab);
        break;
    case 3:
        for (i = 0; g_lampHuntLamps[i] != 0; i++) {
            int id = g_lampHuntLamps[i];
            if (!g_api->IsLampBlinking(id)) {
                g_api->SetLampBank(id, g_ts.lampHit[id] == 0);
                g_api->Blink(id, g_api->RandomRange(200, 0x118, -1), 0, 1, 0);
            }
        }
        if (g_ts.effectsLeft != 0 && g_api->Rand(g_ts.effectChance) == 0) {
            Play_Random_Effect();
            g_ts.effectsLeft--;
        }
        if (g_api->NumBalls() <= 1 && !g_api->HasSavedBalls())
            End_Lights_Out();
        break;
    }
}

// FUNCTION: TBL6MAIN 0x1000ba70
bool Lights_Out_Holds_Zone()
{
    if (!TestFlag(15))
        return false;
    if (g_ts.lightFade[0] == 0)
        return true;
    if (g_ts.lightFade[1])
        return false;
    return true;
}

extern "C" void Collide_Kissing_Tower(PBBall* ball);


// LightsOut state 3: lamp id hit; all lamps pays trapAwardCount * 100000 and restarts the set.
// FUNCTION: TBL6MAIN 0x1000baa0
void Hit_Lights_Out_Lamp(int id)
{
    if (TestFlag(15) && g_ts.lightsOutState == 3) {
        bool found = false;
        int i;
        for (i = 0; g_lampHuntLamps[i] != 0; i++) {
            if (id == g_lampHuntLamps[i])
                found = true;
        }
        if (found) {
            char was = g_ts.lampHit[id];
            g_ts.lampHit[id] = 1;
            g_api->SetLampBank(id, 0);
            int left = 0;
            int total = 0;
            for (i = 0; g_lampHuntLamps[i] != 0; i++) {
                total++;
                if (!g_ts.lampHit[g_lampHuntLamps[i]])
                    left++;
            }
            if (was) {
                int score = g_ts.trapAwardCount * 5000;
                g_api->AddScore(score);
                g_api->PlaySound(0xd78, 0, 100, 0, 0, -1);
                g_scoreBoard->Interrupt(4, 0x4e3e, score, 0x4ed6 + (bool)(left != 1), left, 0, 0, 1, 0, 0, 0x5a);
            } else if (left > 0) {
                int score = g_ts.trapAwardCount * 5000;
                g_api->AddScore(score);
                g_api->PlaySound(0xd77, 0, 100, 0, 0, -1);
                if (left == 1)
                    g_api->QueueMusic(0x52, 0, -1);
                else if (left <= total / 2 && left + 1 > total / 2)
                    g_api->QueueMusic(0x51, 0, -1);
                g_scoreBoard->Interrupt(4, 0x4e3e, score, 0x4ed6 + (bool)(left != 1), left, 0, 0, 2, 0, 0, 0x5a);
            } else {
                int score = g_ts.trapAwardCount * 100000;
                g_api->AddScore(score);
                g_api->PlaySound(0xd77, 0, 100, 0, 0, -1);
                g_api->QueueMusic(0x16, 0, -1);
                g_scoreBoard->Interrupt(5, 0x4ebe, score, 0, 0, 0, 0, 2, 0, 0, 0x12);
                memset(g_ts.lampHit, 0, sizeof(g_ts.lampHit));
                for (i = 0; g_lampHuntLamps[i] != 0; i++)
                    g_api->LampStop(g_lampHuntLamps[i]);
                g_ts.effectsLeft = g_ts.options[0x14c / 4] / 5 + 15;
            }
        }
    }
}

// FUNCTION: TBL6MAIN 0x1000bd00
extern "C" void Collide_Kissing_Tower(PBBall* ball)
{
    Hit_Kissing_Tower();
}

// Kiss tower: (re)start the 10 s no-hit timer that lowers the tower one level.
// FUNCTION: TBL6MAIN 0x1000bd10
void Start_Kiss_Timer()
{
    if (g_ts.kissTowerTimer != 0)
        g_api->KillTimer(g_ts.kissTowerTimer);
    g_ts.kissTowerTimer = 0;
    if (TestFlag(1) && g_ts.kissTowerTarget >= 0)
        g_ts.kissTowerTimer = g_api->CreateTimer(10.0f, Timer_Kissing_Tower);
}

// FUNCTION: TBL6MAIN 0x1000bd70
void Timer_Kissing_Tower()
{
    g_ts.kissTowerTimer = 0;
    if (g_ts.kissTowerTouches != 0) {
        g_ts.kissTowerTarget--;
        bool over = g_ts.kissTowerTarget == -1 && !g_ts.kissTowerTop;
        if (over) {
            g_api->PlaySound(0xd43, 0, 100, 0, 0, -1);
        } else {
            g_api->PlaySound(0xd41, 0, 100, 0, 0, -1);
            g_api->QueueMusic(0x1f, 0, -1);
        }
    }
    Start_Kiss_Timer();
}

extern const int g_kissSounds[];  // 0x10015958 id list
extern const int g_kissObjects[];  // 0x10015964 >0-terminated id list
extern int g_kissIntroSpeech[];        // 0x100172c0 kiss tower intro sounds [3]
extern const int g_kissGoal[];  // 0x100159c4 kisses needed, by difficulty

// Kiss tower (flag 1) start. kissTowerState is the animation state: 1 intro, 2 outro (ends the
// mode), 3 idle at level kissTowerLevel, 4 rising, 5 falling. kissTowerTarget is the target level (-1..6).
// FUNCTION: TBL6MAIN 0x1000bdf0
void Start_Kissing_Tower()
{
    SetFlag(1);
    g_ts.kissHits = 0;
    Update_Trap2_Lamp();
    g_ts.modeStarting = 0;
    Unlight_Zone_Ride();
    g_api->SetAmbient(0);
    g_ts.kissTowerDelay = 99999;
    g_ts.kissTowerTimer = 0;
    g_ts.kissTowerTouches = 0;
    g_ts.kissTowerStep = 0;
    g_ts.kissTowerTarget = 0;
    g_ts.kissTowerLevel = 0;
    g_ts.kissTowerFrame = -1;
    g_ts.kissTowerTop = 0;
    g_ts.kissTowerState = 1;
    g_ts.kissTowerAnim = g_api->LoadAnim("KissTower.tba");
    g_api->LoadSounds(g_kissSounds, 1);
    for (int i = 0; g_kissObjects[i] > 0; i++)
        g_api->SetLampVisible(g_kissObjects[i], false);
    g_api->HideObject(0x3c, -1);
    g_api->QueueMusic(g_kissIntroSpeech[g_api->Rand(3)], 0, -1);
    g_scoreBoard->Message3T(2, 0x4ea3, 0x4ea4, 0, 0x4f60, 0, 0, 0);
    g_api->SetAmbient(4002);
}

// FUNCTION: TBL6MAIN 0x1000bf20
void End_Kissing_Tower()
{
    if (TestFlag(1)) {
        ClearFlag(1);
        Update_Trap2_Lamp();
        if (g_ts.kissHits >= g_kissGoal[g_ts.options[0x54 / 4]] || g_ts.kissTowerTop)
            Light_Target(5);
        Cycle_Ride(1);
        g_api->ShowObject(0x3c, -1);
        g_api->FreeAnim(&g_ts.kissTowerAnim, 2);
        g_api->LoadSounds(g_kissSounds, 0);
        g_scoreBoard->StopMode();
        Play_Table_Music();
        Start_Kiss_Timer();
        for (int i = 0; g_kissObjects[i] > 0; i++)
            g_api->SetLampVisible(g_kissObjects[i], true);
        Update_Lamps();
    }
}

// Kiss tower drop: send the tower all the way down.
// FUNCTION: TBL6MAIN 0x1000bff0
void Drop_Kissing_Tower()
{
    if (TestFlag(1) && g_ts.kissTowerState != 2) {
        g_ts.kissTowerStep = 0;
        g_ts.kissTowerTarget = -1;
        g_ts.kissTowerState = 5;
        g_api->PlaySound(0xd43, 0, 100, 0, 0, -1);
        Start_Kiss_Timer();
    }
}

// Kiss tower hit: raise the target level (max 6), score (25 + 5 * level) * 1000.
// FUNCTION: TBL6MAIN 0x1000c050
void Hit_Kissing_Tower()
{
    if (!TestFlag(1) || g_ts.kissTowerTop || g_ts.kissTowerTarget < 0)
        return;
    g_ts.kissTowerTouches++;
    Start_Kiss_Timer();
    if (g_ts.kissTowerTarget > g_ts.kissTowerLevel)
        return;
    if (g_ts.kissTowerState == 3) {
        g_ts.kissTowerStep = 0;
        g_ts.kissTowerDelay = 0;
    }
    if (++g_ts.kissTowerTarget > 6)
        g_ts.kissTowerTarget = 6;
    switch (g_ts.kissTowerTarget) {
    case 0:
    case 1:
    case 2:
    case 4:
        g_api->QueueMusic(0x20, 0, -1);
        break;
    case 3:
        g_api->QueueMusic(0x48, 0, -1);
        break;
    case 5:
        g_api->QueueMusic(0x52, 0, -1);
        break;
    }
    int score = (g_ts.kissTowerTarget * 5 + 25) * 1000;
    g_api->AddScore(score);
    g_api->PlaySound(0xd42, 0, 100, 0, 0, -1);
    g_ts.kissHits++;
    if (g_ts.kissTowerTarget < 6)
        g_scoreBoard->Message(4, 0x4ea6, 0, 0x4e3e, score, 0, 0, 2, 0, 0, 0x48);
}

extern const int g_carFirstId[]; // 0x10015a88 first collision id of each bumper car [4] (5 ids each)

// Animation frame range: frames start .. start + count - 1.

struct Span { int start, count; };
extern Span g_kissIdleSpans[];  // 0x100158f8 kiss tower idle frame spans, by level
extern Span g_kissSpans[];  // 0x10015928 kiss tower frame spans

// Kiss tower per-frame: step the tower animation (one frame every 3..6 updates) and draw
// frame kissTowerFrame through SetDigit on the KissTower.tba object.
// FUNCTION: TBL6MAIN 0x1000c1a0
void Update_Kissing_Tower()
{
    if (!TestFlag(1)) {
        if (g_ts.kissTowerFrame >= 0) {
            g_api->DirtyFlipper(3);
            g_api->DrawFrame(g_ts.kissTowerAnim, 1, 0xf8, 0x10, 0x1ba, 0, 0);
            g_ts.kissTowerFrame = -1;
        }
        return;
    }
    if (g_ts.kissTowerFrame >= 0)
        g_api->DrawFrame(g_ts.kissTowerAnim, 1, 0xf8, 0x10, 0x1ba, 0, 0);
    g_api->DirtyFlipper(3);
    switch (g_ts.kissTowerState) {
    case 1:
        if (++g_ts.kissTowerDelay > 4) {
            g_ts.kissTowerDelay = 0;
            g_ts.kissTowerFrame = g_ts.kissTowerStep++ + g_kissSpans[0].start;
            if (g_ts.kissTowerStep >= g_kissSpans[0].count) {
                g_ts.kissTowerStep = 0;
                g_ts.kissTowerState = 3;
            }
        }
        break;
    case 2:
        if (++g_ts.kissTowerDelay > 4) {
            g_ts.kissTowerDelay = 0;
            g_ts.kissTowerFrame = g_kissSpans[0].count - g_ts.kissTowerStep + g_kissSpans[0].start - 1;
            g_ts.kissTowerStep++;
            if (g_ts.kissTowerStep >= g_kissSpans[0].count)
                End_Kissing_Tower();
        }
        break;
    case 3: {
        int ec = g_ts.kissTowerLevel;
        if (++g_ts.kissTowerDelay > 2) {
            Span* s = &g_kissIdleSpans[ec];
            g_ts.kissTowerDelay = 0;
            g_ts.kissTowerFrame = s->start + g_ts.kissTowerStep++;
            g_ts.kissTowerStep %= s->count;
        }
        if (g_ts.kissTowerStep == 0) {
            if (g_ts.kissTowerTarget < ec) {
                g_ts.kissTowerState = ec <= 0 ? 2 : 5;
            } else if (g_ts.kissTowerTarget > ec) {
                g_ts.kissTowerState = 4;
                if (ec >= 5) {
                    g_ts.kissTowerLevel = 5;
                    g_ts.kissTowerState = 5;
                    g_ts.kissTowerTop = 1;
                    g_ts.kissTowerTarget = -1;
                    g_api->PlaySound(0xd44, 0, 100, 0, 0, -1);
                    g_api->AddScore(100000);
                    g_api->QueueMusic(g_api->Rand(2) ? 0x1c : 0x21, 0, -1);
                    g_scoreBoard->Message(4, 0x4ea5, 0, 0x4e3e, 100000, 0, 0, 2, 0, 0, 0x48);
                    Start_Kiss_Timer();
                }
            }
        }
        break;
    }
    case 4:
        if (++g_ts.kissTowerDelay > 5) {
            g_ts.kissTowerDelay = 0;
            Span* s = &g_kissSpans[g_ts.kissTowerLevel + 1];
            g_ts.kissTowerFrame = s->start + g_ts.kissTowerStep;
            g_ts.kissTowerStep++;
            if (g_ts.kissTowerStep >= s->count) {
                g_ts.kissTowerStep = 0;
                g_ts.kissTowerLevel++;
                if (g_ts.kissTowerTarget == g_ts.kissTowerLevel)
                    g_ts.kissTowerState = 3;
            }
        }
        break;
    case 5:
        if (++g_ts.kissTowerDelay > (g_ts.kissTowerTarget >= 0 ? 5 : 2)) {
            g_ts.kissTowerDelay = 0;
            Span* s = &g_kissSpans[g_ts.kissTowerLevel];
            g_ts.kissTowerFrame = s->count - g_ts.kissTowerStep + s->start - 1;
            g_ts.kissTowerStep++;
            if (g_ts.kissTowerStep >= s->count) {
                g_ts.kissTowerStep = 0;
                if (--g_ts.kissTowerLevel < 0)
                    g_ts.kissTowerLevel = 0;
                if (g_ts.kissTowerTarget >= g_ts.kissTowerLevel)
                    g_ts.kissTowerState = 3;
                if (g_ts.kissTowerTarget < 0 && g_ts.kissTowerLevel == 0)
                    g_ts.kissTowerState = 2;
            }
        }
        break;
    }
    if (g_ts.kissTowerFrame < g_kissSpans[0].start)
        g_api->DrawFrame(g_ts.kissTowerAnim, 1, 0, 0, 0x1ba, 0, 0);
    g_api->DrawFrame(g_ts.kissTowerAnim, 1, g_ts.kissTowerFrame, 0, 0x1b9, 0, 0);
}

// Bumper car hit: each of the 4 cars owns 5 consecutive collision ids.
// FUNCTION: TBL6MAIN 0x1000c590
extern "C" void Collide_Kickbcar(PBBall* ball)
{
    for (int i = 0; i < 4; i++) {
        if (ball->m_hitObj >= g_carFirstId[i] && ball->m_hitObj < g_carFirstId[i] + 5) {
            Hit_Bumper_Car(i);
            return;
        }
    }
}

// Bumper cars over (time up, or all cars done): state 1 -> 2.
// FUNCTION: TBL6MAIN 0x1000c5d0
void Stop_Bumper_Cars()
{
    if (g_ts.bumperCarsState == 1)
        g_ts.bumperCarsState = 2;
}

extern const int g_bumperCarSounds[]; // 0x10015a98 id list
extern const int g_bumperCarObjects[]; // 0x100159d8 >0-terminated id list

// Bumper cars (flag 2) start, 45.9 s timer. Per car: carState state, carSeq anim index,
// carFrame frame, carDelay frame-delay counter, carColor colour / hit level 0..5.
// FUNCTION: TBL6MAIN 0x1000c5f0
void Start_Bumper_Cars()
{
    SetFlag(2);
    g_ts.bumperCarHits = 0;
    Update_Trap2_Lamp();
    g_ts.modeStarting = 0;
    Unlight_Zone_Ride();
    g_api->SetAmbient(0);
    g_ts.bumperCarsAnim = g_api->LoadAnim("BumperCars.tba");
    g_api->LoadSounds(g_bumperCarSounds, 1);
    g_api->QueueMusic(0x29, 0, -1);
    g_scoreBoard->SetPendingBumps(0, 0, 0, 0);
    g_scoreBoard->Message3T(3, 0x4ea7, 0, 0, 0x4f51, 0, 0, 0);
    g_ts.bumperCarsTimer = 0;
    g_ts.bumperCarsState = 1;
    g_ts.bumperCarsCleared = 0;
    g_ts.carState[3] = 0;
    g_ts.carState[2] = 0;
    g_ts.carState[1] = 0;
    g_ts.carState[0] = 0;
    g_ts.carFrame[3] = -1;
    g_ts.carFrame[2] = -1;
    g_ts.carFrame[1] = -1;
    g_ts.carFrame[0] = -1;
    g_ts.carSeq[3] = -1;
    g_ts.carSeq[2] = -1;
    g_ts.carSeq[1] = -1;
    g_ts.carSeq[0] = -1;
    g_ts.carDelay[3] = -1;
    g_ts.carDelay[2] = -1;
    g_ts.carDelay[1] = -1;
    g_ts.carDelay[0] = -1;
    g_ts.carColor[3] = 0;
    g_ts.carColor[2] = 0;
    g_ts.carColor[1] = 0;
    g_ts.carColor[0] = 0;
    g_ts.lastCarSpeech = 0;
    Update_Bumper_Car_Lamps();
    for (int i = 0; g_bumperCarObjects[i] > 0; i++)
        g_api->SetLampVisible(g_bumperCarObjects[i], false);
    g_ts.bumperCarsTimer = g_api->CreateTimer(45.900001525878906f, Timer_Bumper_Cars);
    g_scoreBoard->SetPendingBumps(0, 0, 0, 0);
    g_scoreBoard->SetTimerId(g_ts.bumperCarsTimer);
    g_scoreBoard->SetTimerVisible(1);
    g_scoreBoard->SetTimerFrame(0);
    g_api->SetAmbient(4012);
}

// FUNCTION: TBL6MAIN 0x1000c7d0
void Timer_Bumper_Cars()
{
    g_ts.bumperCarsTimer = 0;
    g_api->QueueMusic(0x2c, 0, -1);
    g_api->PlaySound(0xd79, 0, 100, 0, 0, -1);
    Stop_Bumper_Cars();
}

extern const int g_bumperCarGoal[]; // 0x10015abc bumper cars needed, by difficulty

// FUNCTION: TBL6MAIN 0x1000c810
void End_Bumper_Cars()
{
    if (TestFlag(2)) {
        ClearFlag(2);
        Update_Trap2_Lamp();
        g_scoreBoard->StopMode();
        g_scoreBoard->SetTimerVisible(0);
        g_scoreBoard->SetTimerId(-1);
        if (g_ts.bumperCarHits >= g_bumperCarGoal[g_ts.options[0x54 / 4]] || g_ts.bumperCarsCleared)
            Light_Target(6);
        Cycle_Ride(1);
        g_api->FreeAnim(&g_ts.bumperCarsAnim, 2);
        g_api->LoadSounds(g_bumperCarSounds, 0);
        Update_Bumper_Car_Lamps();
        for (int i = 0; g_bumperCarObjects[i] > 0; i++)
            g_api->SetLampVisible(g_bumperCarObjects[i], true);
        Update_Lamps();
        Play_Table_Music();
    }
}

extern const int g_carColors[4][5]; // 0x10015a38 bumper car colours

// Bumper cars per-frame. Car states: 0/1 intro animation, 7..11 waiting, 12..16 hit animation
// (back to 7..11), 2..6 exit animation once bumperCarsState == 2, 17 gone. All cars at 11 = success (bumperCarsCleared).
// FUNCTION: TBL6MAIN 0x1000c8f0
void Update_Bumper_Cars()
{
    int i;
    if (!TestFlag(2)) {
        for (i = 0; i < 4; i++) {
            int fr = g_ts.carFrame[i];
            if (fr >= 0 && g_ts.carSeq[i] >= 0) {
                g_api->DrawFrame(g_ts.bumperCarsAnim, g_ts.carSeq[i], fr, 0x10, -1, 0, 0);
                g_ts.carState[i] = 0;
                g_ts.carFrame[i] = -1;
                g_ts.carSeq[i] = -1;
            }
        }
        return;
    }
    bool busy = false;
    g_scoreBoard->SetPendingBumps(g_ts.carColor[0], g_ts.carColor[1], g_ts.carColor[2], g_ts.carColor[3]);
    for (i = 0; i < 4; i++) {
        // The two references are what bases the loop pointer on carFrame (esi) as in the original.
        int& state = g_ts.carState[i];
        int& frame = g_ts.carFrame[i];
        int fr = frame;
        int st = state;
        int dg = g_ts.carSeq[i];
        if (fr >= 0 && dg > 0)
            g_api->DrawFrame(g_ts.bumperCarsAnim, dg, fr, 0x10, -1, 0, 0);
        switch (state) {
        case 0:
            st = 1;
            dg = i * 10 + 6;
            fr = 0;
            break;
        case 1:
            if (g_ts.carDelay[i]++ >= 8) {
                g_ts.carDelay[i] = 0;
                if (fr++ >= 4) {
                    st = 7;
                    dg = i * 10 + 1;
                    fr = 0;
                }
            }
            break;
        case 7: case 8: case 9: case 10: case 11:
            if (g_ts.bumperCarsState == 2) {
                int d = state - 7;
                st = d + 2;
                dg = i * 10 + d + 6;
                state = st;
                g_ts.carSeq[i] = dg;
                fr = d ? 1 : 4;
                frame = fr;
            } else {
                fr = 0;
                frame = fr;
            }
            break;
        case 12: case 13: case 14: case 15: case 16:
            if (g_ts.carDelay[i]++ > 2) {
                g_ts.carDelay[i] = 0;
                if (fr++ >= 0x16) {
                    st = ClampInt(state - 4, 7, 11);
                    dg = i * 10 + st - 6;
                    fr = 0;
                }
            }
            break;
        case 2: case 3: case 4: case 5: case 6:
            if (g_ts.carDelay[i]++ > 6) {
                g_ts.carDelay[i] = 0;
                if (fr-- < 0)
                    st = 17;
            }
            break;
        case 17:
            g_ts.carSeq[i] = -1;
            dg = -1;
            fr = -1;
            frame = fr;
            break;
        }
        state = st;
        frame = fr;
        g_ts.carSeq[i] = dg;
        if (frame >= 0 && dg > 0)
            g_api->DrawFrame(g_ts.bumperCarsAnim, dg, frame, 0x20, g_carColors[i][g_ts.carColor[i]], 0, 0);
        if (state != 17)
            busy = true;
    }
    if (g_ts.bumperCarsState == 2) {
        if (busy)
            return;
        End_Bumper_Cars();
    }
    if (g_ts.bumperCarsState == 1) {
        bool all = true;
        for (i = 0; i < 4; i++) {
            if (g_ts.carState[i] != 11)
                all = false;
        }
        if (all) {
            g_api->QueueMusic(0x39, 0, -1);
            g_api->PlaySound(0xcf6, 0, 100, 0, 0, -1);
            Stop_Bumper_Cars();
            g_ts.bumperCarsCleared = 1;
        }
    }
}

// Bumper car `car` hit while waiting: 10000..50000 by state, starts its hit animation.
// DECOMP: the original's switch default (state changed under GetTime) goes straight to the exit
// with no -1 ever stored: an `if (st < 0) return;` the compiler threads into the dispatch.
// FUNCTION: TBL6MAIN 0x1000cbe0
void Hit_Bumper_Car(int car)
{
    if (TestFlag(2) && g_ts.bumperCarsState != 2) {
        int& state = g_ts.carState[car];
        int* frame = &g_ts.carFrame[car];
        if (state >= 7 && state <= 11) {
            g_api->GetTime();
            g_ts.bumperCarHits++;
            int st = -1;
            switch (state) {
            case 7:
                g_api->AddScore(10000);
                g_api->PlaySound(0xcee, 0, 100, 0, 0, -1);
                st = 12;
                g_ts.carColor[car] = 1;
                break;
            case 8:
                g_api->AddScore(20000);
                g_api->PlaySound(0xcee, 0, 100, 0, 0, -1);
                st = 13;
                g_ts.carColor[car] = 2;
                break;
            case 9:
                g_api->AddScore(30000);
                g_api->PlaySound(0xcee, 0, 100, 0, 0, -1);
                st = 14;
                g_ts.carColor[car] = 3;
                break;
            case 10:
                g_api->AddScore(40000);
                g_api->PlaySound(0xcee, 0, 100, 0, 0, -1);
                st = 15;
                g_ts.carColor[car] = 4;
                break;
            case 11:
                if (g_ts.carColor[car] == 4) {
                    g_api->AddScore(50000);
                    g_api->PlaySound(0xcee, 0, 100, 0, 0, -1);
                    st = 16;
                    g_ts.carColor[car] = 5;
                    break;
                }
                g_api->AddScore(10000);
                g_api->PlaySound(0xd42, 0, 100, 0, 0, -1);
                g_ts.carColor[car] = 5;
                return;
            }
            if (st < 0)
                return;
            float t = g_api->GetTime();
            if (g_ts.lastCarSpeech + 2.5 < t) {
                g_ts.lastCarSpeech = t;
                g_api->QueueMusic(g_api->Rand(2) ? 0x2a : 0x2b, 0, -1);
            }
            if (st >= 0) {
                state = st;
                g_ts.carSeq[car] = st - 11 + car * 10;
                *frame = 0;
            }
        }
    }
}

// Bumper car lamps 0x59..0x6c: light each car's current colour.
// FUNCTION: TBL6MAIN 0x1000ce60
void Update_Bumper_Car_Lamps()
{
    for (int i = 0x59; i <= 0x6c; i++)
        g_api->ShowObject(i, -1);
    if (TestFlag(2) && g_ts.bumperCarsState != 2) {
        for (int c = 0; c < 4; c++) {
            int id = g_ts.carColor[c] + g_carFirstId[c];
            g_api->HideObject(id, -1);
            char* obj = g_api->GetObject(id);
            *(float*)(obj + 0x38) = 0.6f;
            *(float*)(obj + 0x3c) = 0.3f;
        }
    }
}

// FUNCTION: TBL6MAIN 0x1000cee0
extern "C" void Collide_Falcon_Flat_Rollover_Target(PBBall* ball)
{
    Hit_Falcon_Target(ball);
}

extern const int g_falconSounds[]; // 0x10015cc0 id list
extern const int g_falconSoundsHard[]; // 0x10015cd0 id list (hard)
extern const int g_falconObjects[]; // 0x10015ad0 >0-terminated id list

// Falcon (flag 5) start, Falcon.tba. falconStage stage: 0 intro, 1 outro, 2 wind-up, 3 live.
// The extra id list g_falconSoundsHard is used when options[0x14c / 4] >= 90.
// FUNCTION: TBL6MAIN 0x1000cef0
void Start_Falcon()
{
    SetFlag(5);
    g_ts.falconHits = 0;
    Update_Trap2_Lamp();
    g_ts.modeStarting = 0;
    Unlight_Zone_Ride();
    g_api->SetAmbient(0);
    g_api->LoadSounds(g_falconSounds, 1);
    if (g_ts.options[0x14c / 4] >= 0x5a)
        g_api->LoadSounds(g_falconSoundsHard, 1);
    g_ts.falconAnim = g_api->LoadAnim("Falcon.tba");
    g_ts.falconStage = 0;
    g_ts.falconTimer = 0;
    g_ts.falconFrame = 0;
    g_ts.falconDelay = 0;
    g_ts.falconRedraw = 0;
    g_ts.falconDrain = 0;
    memset(g_ts.falconCaught, 0, sizeof(g_ts.falconCaught));
    g_api->ClearBalls();
    Launch_Ball(1, 1.0f, true);
    g_api->SaveBall(0, 0, 2);
    g_api->SaveBall(0, 0, 3);
    Start_Ball_Save((float)(g_ts.options[0x40 / 4] + 5));
    g_api->QueueMusic(0x35, 0, -1);
    g_api->QueueMusic(0x36, 0, -1);
    g_scoreBoard->Message3T(2, 0x4eae, 0x4eaf, 0, 0x4f52, 0, 0, 0);
    for (int i = 0; g_falconObjects[i] > 0; i++)
        g_api->SetLampVisible(g_falconObjects[i], false);
    g_api->HideObject(0x3d, -1);
    g_api->HideObject(0x3e, -1);
    g_api->DisableServe();
    Start_Falcon_Timer();
    g_api->SetAmbient(4003);
}

extern const int g_falconGoal[]; // 0x10015ce0 falcon hits needed, by difficulty
extern float g_falconLightPos[4];    // 0x100172d0 light position {1280, 17000, 380}
extern float g_falconLightParams[4];    // 0x100172e0 light params {1, 20, 0}

// Falcon end; the goal is g_falconGoal hits by difficulty.
// FUNCTION: TBL6MAIN 0x1000d0c0
void End_Falcon()
{
    if (TestFlag(5)) {
        ClearFlag(5);
        Update_Trap2_Lamp();
        g_scoreBoard->StopMode();
        g_api->EnableServe();
        if (g_ts.falconHits >= g_falconGoal[g_ts.options[0x54 / 4]])
            Light_Target(9);
        Cycle_Ride(1);
        g_api->ShowObject(0x3d, -1);
        g_api->ShowObject(0x3e, -1);
        g_api->LoadSounds(g_falconSounds, 0);
        if (g_ts.options[0x14c / 4] >= 0x5a)
            g_api->LoadSounds(g_falconSoundsHard, 1);
        g_api->FreeAnim(&g_ts.falconAnim, 2);
        Start_Falcon_Timer();
        Play_Table_Music();
        for (int i = 0; g_falconObjects[i] > 0; i++)
            g_api->SetLampVisible(g_falconObjects[i], true);
        Update_Lamps();
        g_api->SaveBall(g_falconLightPos, g_falconLightParams, 0);
    }
}

extern const int g_falconTime[]; // 0x10015cf4 falcon timer seconds, by difficulty

// Falcon: restart the idle timer (seconds by difficulty).
// FUNCTION: TBL6MAIN 0x1000d1e0
void Start_Falcon_Timer()
{
    if (g_ts.falconTimer != 0)
        g_api->KillTimer(g_ts.falconTimer);
    g_ts.falconTimer = 0;
    if (TestFlag(5))
    {
        int secs = g_falconTime[g_ts.options[0x54 / 4]];
        g_ts.falconTimer = g_api->CreateTimer((float)secs, Timer_Falcon);
    }
}

// Falcon idle timeout: clear one caught target (falconCaught).
// FUNCTION: TBL6MAIN 0x1000d250
void Timer_Falcon()
{
    g_ts.falconTimer = 0;
    if (TestFlag(5) && g_ts.falconStage == 3 && g_ts.falconDrain == 0) {
        Start_Falcon_Timer();
        for (int i = 0; i < 3; i++) {
            int* p = &g_ts.falconCaught[i];
            if (*p != 0) {
                g_api->PlaySound(0xd68, 0, 100, 0, 0, -1);
                g_api->QueueMusic(0x3a, 0, -1);
                g_api->SaveBall(g_falconLightPos, g_falconLightParams, *p & 7);
                *p = 0;
                return;
            }
        }
    }
}

// Falcon: start the outro (stage 1).
// FUNCTION: TBL6MAIN 0x1000d2f0
void Stop_Falcon()
{
    if (TestFlag(5) && g_ts.falconDrain == 0 && g_ts.falconStage != 1) {
        g_ts.falconStage = 1;
        g_ts.falconDrain = 1;
        g_ts.falconDelay = 0;
        g_ts.falconFrame = 0;
        g_api->PlaySound(0xd43, 0, 100, 0, 0, -1);
        g_api->SaveBall(g_falconLightPos, g_falconLightParams, 0);
    }
}

extern const int g_falconWanted[]; // 0x10015b30 falcon target id by stage (0 = any)

// Falcon rollover hit (target number in ball->m_tag). (&falconRedraw)[id] is falconCaught[id - 1].
// The wanted target pays 200000, any target 100000 when none is wanted (g_falconWanted 0);
// a wrong target pays 25000 and bounces the ball back down.
// DECOMP: a `hit` flag set in each arm and tested after the chain (not a return in the wrong arm)
// makes the cross-jump keep the first arm's copy of the shared Message5 tail, as in the original.
// FUNCTION: TBL6MAIN 0x1000d370
void Hit_Falcon_Target(PBBall* ball)
{
    if (TestFlag(5) && g_ts.falconDrain == 0) {
        Start_Falcon_Timer();
        if (g_ts.falconStage == 3) {
            int want = g_falconWanted[g_ts.falconFrame];
            int id = ball->m_tag;
            bool hit;
            if (want == 0) {
                (&g_ts.falconRedraw)[id] = id;
                g_ts.falconHits++;
                g_api->PlaySound(0xd73, 0, 100, 0, 0, -1);
                g_api->AddScore(100000);
                g_scoreBoard->Message5(4, 0x4e3e, 100000, 2, 0x12);
                hit = true;
            } else if (want == id) {
                (&g_ts.falconRedraw)[id] = id;
                g_ts.falconHits++;
                g_api->PlaySound(0xd73, 0, 100, 0, 0, -1);
                g_api->AddScore(200000);
                g_scoreBoard->Message5(4, 0x4e3e, 200000, 2, 0x12);
                hit = true;
            } else {
                g_api->PlaySound(0xd73, 0, 100, 0, 0, -1);
                g_api->AddScore(25000);
                g_scoreBoard->Message5(4, 0x4e3e, 25000, 2, 0x12);
                float vx = ball->vx * 0.3333333432674408f;
                float vy = ball->vy * 0.25f;
                if (vy > 0.0f)
                    vy *= -1.0f;
                g_api->SetVelocity(ball, vx, vy, 0);
                hit = false;
            }
            if (!hit)
                return;
            g_api->RemoveBall(ball);
            int n = 0;
            for (int i = 0; i < 3; i++)
                n += g_ts.falconCaught[i] != 0;
            if (n == 1)
                g_api->QueueMusic(0x37, 0, -1);
            else if (g_api->NumBalls() == 0)
                g_api->QueueMusic(0x39, 0, -1);
            else
                g_api->QueueMusic(0x38, 0, -1);
        }
    }
}

// Screen rectangle handed to TblApi::AddDraw.
// DECOMP: user-declared empty dtor: the original keeps an EH state for it.
struct TblRect {
    int a, b, c, d;
    TblRect(int a_, int b_, int c_, int d_) { a = a_; b = b_; c = c_; d = d_; }
    ~TblRect() {}
};

// Falcon per-frame: animate the falcon by stage (SetDigit on Falcon.tba), random sounds when
// options[0x14c / 4] >= 90. When the last ball drains in stage 3, three caught lights pay 500000.
// FUNCTION: TBL6MAIN 0x1000d580
void Update_Falcon()
{
    if (g_ts.falconRedraw) {
        TblRect r(0x183, 9, 0x13f, 0x17a);
        g_api->AddDraw(&r);
        g_api->DirtyFlipper(3);
        g_ts.falconRedraw = 0;
    }
    if (!TestFlag(5))
        return;
    if (g_ts.options[0x14c / 4] >= 0x5a && g_api->Rand(20) == 1 && !g_api->MusicBusy()
        && !g_api->IsSoundPlaying(0xd6a) && !g_api->IsSoundPlaying(0xd6b) && !g_api->IsSoundPlaying(0xd72))
        g_api->PlaySound(g_api->Rand(3) + 0xd6a, 0, 100, 0, 0, -1);
    g_ts.falconRedraw = 1;
    switch (g_ts.falconStage) {
    case 0:
        g_api->DrawFrame(g_ts.falconAnim, 2, g_ts.falconFrame, 0, 0x1ba, 0, 0);
        if (++g_ts.falconDelay > 6) {
            g_ts.falconDelay = 0;
            if (++g_ts.falconFrame >= 5) {
                g_ts.falconStage = 2;
                g_ts.falconFrame = 0;
            }
        }
        break;
    case 1:
        g_api->DrawFrame(g_ts.falconAnim, 8, 4 - g_ts.falconFrame, 0, 0x1ba, 0, 0);
        if (++g_ts.falconDelay > 6) {
            g_ts.falconDelay = 0;
            if (++g_ts.falconFrame >= 5) {
                End_Falcon();
                return;
            }
        }
        break;
    case 2: {
        int t = 2;
        int n = 0x32;
        if (Get_Bit_Depth() == 8) {
            t = 3;
            n = 0x22;
        }
        g_api->DrawFrame(g_ts.falconAnim, 1, 0, 0, 0x1ba, 0, 0);
        g_api->DrawFrame(g_ts.falconAnim, 3, g_ts.falconFrame, 0, 0x1b9, 0, 0);
        if (++g_ts.falconDelay > t) {
            g_ts.falconDelay = 0;
            if (++g_ts.falconFrame >= n) {
                g_ts.falconStage = 3;
                g_ts.falconFrame = 0;
                Start_Falcon_Timer();
                return;
            }
        }
        break;
    }
    case 3: {
        int f = g_ts.falconFrame;
        if (Get_Bit_Depth() == 8)
            f /= 2;
        g_api->DrawFrame(g_ts.falconAnim, 1, 0, 0, 0x1ba, 0, 0);
        g_api->DrawFrame(g_ts.falconAnim, 4, f, 0, 0x1b9, 0, 0);
        int k = g_falconWanted[g_ts.falconFrame]; // wanted target this frame
        g_api->DrawFrame(g_ts.falconAnim, 1, k + 1, 0, 0x1b8, 0, 0);
        g_api->DrawFrame(g_ts.falconAnim, 1, k + 5, 0, 0x1b8, 0, 0);
        int i;
        for (i = 0; i < 3; i++) {
            if (g_ts.falconCaught[i])
                g_api->DrawFrame(g_ts.falconAnim, i + 5, f, 0, 0x1b7, 0, 0);
        }
        if (++g_ts.falconDelay > 1) {
            g_ts.falconDelay = 0;
            if (++g_ts.falconFrame >= 100)
                g_ts.falconFrame = 0;
        }
        if (g_api->NumBalls() == 0 && !g_api->HasSavedBalls() && g_ts.falconDrain == 0) {
            int n = 0;
            for (i = 0; i < 3; i++)
                n += g_ts.falconCaught[i] != 0;
            g_ts.falconDrain = 99999;
            if (n >= 3) {
                g_api->PlaySound(0xd69, 0, 100, 0, 0, -1);
                g_api->AddScore(500000);
                g_scoreBoard->Message5(4, 0x4e3e, 500000, 3, 0x12);
            } else {
                g_api->PlaySound(0xd69, 0, 100, 0, 0, -1);
            }
        }
        if (g_ts.falconDrain != 0) {
            if (++g_ts.falconDrain > 100 && g_ts.falconFrame == 1) {
                g_ts.falconStage = 1;
                g_ts.falconFrame = 0;
            }
        }
        break;
    }
    }
}
