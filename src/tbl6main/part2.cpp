// Tbl6Main.dll, second half (0x10007000-0x1000dbfc): the timed feature modes of the main table.
// Each mode is a bit in g_ts.flags and follows the same pattern: a Start function (set the flag,
// load the mode's .tba, Fn154(idlist, 1), show the intro message, start the timer), an End
// function (clear the flag, usually award the mode lamp via HitTarget if the hit count reached
// the per-difficulty goal, free sounds, restore lamps), a per-frame update, and the Collide_*
// hooks that the table's collision objects call by export name.
//   flags bit 1  kiss tower        bit 2  bumper cars      bit 5  falcon
//   bit 7..10    Thr2..Thr5 modes (30 s timer in timer6b0)
//   bit 12       speed meter (score4a0 shots, val4b0 meter)    bit 13 lamp hunt on sub-table "B"
//   bit 14       hide and seek     bit 15 LightsOut        bit 16/17 ramp 2 / ramp 3 modes
// Difficulty-indexed tables are read with g_ts.obj338[0x54 / 4] as the index.
#include <math.h>
#include "tbl6main.h"

// DECOMP: part 2 was built seeing InBox (0x100010c0) declared as returning bool (it tests al),
// DECOMP: while its definition returns int (mov eax,1).
typedef bool (*InBoxBool)(Box* b, PBBall* ball);

// Flag-6 feature: when the outer state (v69c) reaches 2, stop its sound/anim and finish.
// FUNCTION: TBL6MAIN 0x10007060
void Fn10007060()
{
    if (TestFlag(6)) {
        if (Fn10006140()) {
            if (g_ts.v6c0 != 0)
                g_api->Fn104(g_ts.v6c0);
            if (g_ts.v6bc != 0)
                g_api->Fn124(g_ts.v6bc, 3, 0, -1);
            g_ts.v6c0 = 0;
            Fn10006d10();
        }
    }
}

// Thr2 mode (flag 7) start. During the ramp-2 mode (Fn100061f0) the intro is
// skipped and the mode runs without a timer.
// FUNCTION: TBL6MAIN 0x100070c0
void Fn100070c0()
{
    g_ts.v18738 = 0;
    SetFlag(7);
    g_ts.flag32c = 0;
    Fn10001870();
    g_api->Fn148(0);
    g_api->Fn154(g_15580, 1);
    if (!Fn100061f0()) {
        g_api->PlaySound13c(0x3b, 0, -1);
        g_api->PlaySound13c(0x3c, 0, -1);
        g_api->Fnc0();
        g_api->Fnb8(0x59, 0xb1, 5000, 0x32);
        g_api->Fnb8(0x82, 0xb1, 5000, 0x32);
        g_obj->v4c(2, 0x4e8a, 0x4e8b, 0, 0x4f61, 0, 0, 0);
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
    g_ts.v186d4 = 50000;
    g_ts.v186d0 = -1;
    g_api->Fn148(0xfa5);
}

// Thr2 end: award lamp 0xb if enough hits and the ramp-2 mode did not end in
// the last 10 s (Fn10006dc0).
// FUNCTION: TBL6MAIN 0x10007230
void Fn10007230()
{
    if (TestFlag(7)) {
        ClearFlag(7);
        Fn10001870();
        if (Fn10006dc0() && g_ts.v18738 >= g_1558c[g_ts.obj338[0x54 / 4]])
            HitTarget(0xb);
        g_api->Fn148(0);
        Fn10006150();
        g_api->Fn154(g_15580, 0);
        g_obj->v60();
        g_obj->v7c(0);
        g_obj->v78(-1);
        Do148();
    }
}

// Thr2 target hit. Hitting a different target than last time adds 50000 to the value (cap
// 400000); the same target again resets it to 50000. Only balls moving with vy <= 0 count.
// FUNCTION: TBL6MAIN 0x100072d0
void Fn100072d0(PBBall* ball)
{
    if (TestFlag(7)) {
        Vec3 v = ball->vel;
        if (v.y <= 0.0f) {
            float f = ClampF((float)sqrt(v.y * v.y) * 8.0f, 200.0f, 500.0f);
            int score;
            if (ball->id6c == g_ts.v186d0 || g_ts.v186d0 <= 0) {
                score = 50000;
            } else {
                score = g_ts.v186d4 += 50000;
                if (score <= 400000)
                    goto done;
                score = 400000;
            }
            g_ts.v186d4 = score;
        done:
            g_ts.v186d0 = ball->id6c;
            g_api->AddScore(score);
            g_obj->v54(5, 0x4e3e, score, 2, 0x12);
            PlayStateSound();
            Fn10009bd0(ball->vel, 1.0f);
            Fn10008dd0(-1);
            g_ts.v18738++;
            switch (ball->id6c) {
            case 0x40:
                g_api->Fn8c(ball, 0x42, ClampF(f, 200.0f, 400.0f), 4.0f);
                g_api->Fn130(0xd5b, 0, 100, 0, 0, -1);
                break;
            case 0x41:
                g_api->Fn8c(ball, 0x43, ClampF(f, 200.0f, 300.0f), 6.0f);
                g_api->Fn130(0xd5c, 0, 100, 0, 0, -1);
                break;
            }
        }
    }
}

// Thr2 per-frame: poll the timer, end the mode once v69c == 2.
// FUNCTION: TBL6MAIN 0x10007510
void Fn10007510()
{
    if (TestFlag(7)) {
        if (g_ts.timer6b0 != 0)
            g_api->TimerLeft(g_ts.timer6b0);
        if (Fn10006140())
            Fn10007230();
    }
}

// FUNCTION: TBL6MAIN 0x10007550
extern "C" void Collide_Thr2_Targ(PBBall* ball)
{
    Fn100072d0(ball);
}

// FUNCTION: TBL6MAIN 0x10007560
extern "C" void Collide_Thr2_Spline1(PBBall* ball)
{
    if (ball->dirE8 == 1) {
        Collide_Falcon_Wall(ball);
        g_api->SetVelocity(ball, 0.0f, 0.0f, 0.0f);
        g_api->Fnc0();
        g_api->Fnb8(0x82, 0xb1, 2000, 0x32);
    }
}

// FUNCTION: TBL6MAIN 0x100075c0
extern "C" void Collide_Thr2_Spline2(PBBall* ball)
{
    if (ball->dirE8 == 1) {
        Collide_Falcon_Wall(ball);
        g_api->SetVelocity(ball, 0.0f, 0.0f, 0.0f);
        g_api->Fnc0();
        g_api->Fnb8(0x59, 0xb1, 2000, 0x32);
    }
}

// Thr3 mode (flag 8) start; same shape as Fn100070c0.
// FUNCTION: TBL6MAIN 0x10007620
void Fn10007620()
{
    SetFlag(8);
    g_ts.v1873c = 0;
    g_ts.flag32c = 0;
    Fn10001870();
    g_api->Fn148(0);
    g_api->Fn154(g_155a0, 1);
    if (!Fn100061f0()) {
        g_api->PlaySound13c(0x40, 0, -1);
        g_api->Fnc0();
        g_api->Fnb8(0x69, 0xb5, 5000, 0x32);
        g_obj->v4c(2, 0x4e8d, 0x4e8e, 0, 0x4f65, 0, 0, 0);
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
    g_ts.v186d8 = 0;
    g_ts.v186e0 = 0;
    g_ts.v186dc = 50000;
    g_api->Fn148(0xfa5);
}

// FUNCTION: TBL6MAIN 0x10007760
void Fn10007760()
{
    if (TestFlag(8)) {
        ClearFlag(8);
        Fn10001870();
        if (Fn10006dc0() && g_ts.v1873c >= g_155a8[g_ts.obj338[0x54 / 4]])
            HitTarget(0xc);
        g_api->Fn148(0);
        g_api->Fn154(g_155a0, 0);
        g_obj->v60();
        g_obj->v7c(0);
        g_obj->v78(-1);
        Fn10006150();
        Do148();
    }
}

// Thr3 target: a hit only scores when the kick speed f exceeds 280. The value doubles per
// scoring hit (cap 51200000) and falls back to 50000 3.5 s after the last spline pass.
// FUNCTION: TBL6MAIN 0x10007800
void Fn10007800(PBBall* ball)
{
    if (TestFlag(8)) {
        Vec3 v = ball->vel;
        if (v.y < 0.0f) {
            float f = ClampF((float)sqrt(v.y * v.y) * 7.0f, 0.0f, 400.0f);
            g_api->Fn8c(ball, 0x47, f, 6.0f);
            if (f > 280.0f) {
                int score = g_ts.v186dc;
                g_api->AddScore(score);
                g_obj->v54(5, 0x4e3e, score, 2, 0x12);
                g_api->Fn130(0xd62, 0, 100, 0, 0, -1);
                PlayStateSound();
                if (g_ts.v186d8 != 0)
                    g_api->KillTimer(g_ts.v186d8);
                g_ts.v186d8 = 0;
                g_ts.v186dc *= 2;
                if (g_ts.v186dc > 51200000)
                    g_ts.v186dc = 51200000;
                Fn10009bd0(ball->vel, 1.0f);
                Fn10008dd0(-1);
                g_ts.v1873c++;
            }
        }
    }
}

// Thr3 spline pass (backwards): speech once, camera, restart the 3.5 s value-reset timer.
// FUNCTION: TBL6MAIN 0x10007980
void Fn10007980()
{
    if (g_ts.v186e0 == 0 && !Fn100061f0())
        g_api->PlaySound13c(0x41, 0, -1);
    g_ts.v186e0 = 1;
    g_api->Fnc0();
    g_api->Fnb8(0x69, 0xb5, 3000, 0x32);
    if (g_ts.v186d8 != 0)
        g_api->KillTimer(g_ts.v186d8);
    g_ts.v186d8 = g_api->CreateTimer(3.5f, Fn10007a10);
}

// FUNCTION: TBL6MAIN 0x10007a10
void Fn10007a10()
{
    g_ts.v186d8 = 0;
    g_ts.v186dc = 50000;
}

// FUNCTION: TBL6MAIN 0x10007a30
void Fn10007a30()
{
    if (TestFlag(8) && Fn10006140())
        Fn10007760();
}

// FUNCTION: TBL6MAIN 0x10007a50
extern "C" void Collide_Thr3_Targ(PBBall* ball)
{
    Fn10007800(ball);
}

// FUNCTION: TBL6MAIN 0x10007a60
extern "C" void Collide_Thr3_Spline(PBBall* ball)
{
    if (ball->dirE8 == -1)
        Fn10007980();
}

// Thr4 mode (flag 9) start: three spline cameras.
// FUNCTION: TBL6MAIN 0x10007a80
void Fn10007a80()
{
    g_ts.v18740 = 0;
    SetFlag(9);
    g_ts.flag32c = 0;
    Fn10001870();
    g_api->Fn148(0);
    g_api->Fn154(g_155bc, 1);
    if (!Fn100061f0()) {
        g_api->PlaySound13c(0x42, 0, -1);
        g_api->PlaySound13c(0x43, 0, -1);
        g_api->Fnc0();
        g_api->Fnb8(0x59, 0xaa, 5000, 0x32);
        g_api->Fnb8(0x78, 0xaa, 5000, 0x32);
        g_api->Fnb8(0x95, 0xaa, 5000, 0x32);
        g_obj->v4c(2, 0x4e90, 0x4e91, 0, 0x4f67, 0, 0, 0);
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
    g_ts.v186e4 = 1;
    g_ts.v186e8 = -1;
    g_api->Fn148(0xfa5);
}

// FUNCTION: TBL6MAIN 0x10007c10
void Fn10007c10()
{
    if (TestFlag(9)) {
        ClearFlag(9);
        Fn10001870();
        if (Fn10006dc0() && g_ts.v18740 >= g_155d0[g_ts.obj338[0x54 / 4]])
            HitTarget(0xd);
        g_api->Fn148(0);
        g_api->Fn154(g_155bc, 0);
        g_obj->v60();
        g_obj->v7c(0);
        g_obj->v78(-1);
        Fn10006150();
        Do148();
    }
}

// FUNCTION: TBL6MAIN 0x10007cb0
void Fn10007cb0()
{
    if (TestFlag(9) && Fn10006140())
        Fn10007c10();
}

// Thr4 target idx: hitting the same target twice in a row doubles the multiplier (cap 256),
// any other target resets it to 1. Score = g_thr4Score[idx] * multiplier, capped at 400000.
// FUNCTION: TBL6MAIN 0x10007cd0
void Fn10007cd0(int idx, PBBall* ball)
{
    // The target's flag entry is bound at entry, before the mode test: that is what loads idx
    // into esi in the entry block.
    const int& flag = g_thr4Flag[idx];
    if (TestFlag(9)) {
        Fn10009bd0(ball->vel, 1.0f);
        Fn10008dd0(-1);
        g_ts.v18740++;
        g_api->Fn8c(ball, g_thr4Id[idx], g_thr4A[idx], g_thr4B[idx]);
        g_api->Fn130(0xd74, 0, 100, 0, 0, -1);
        g_api->Fn130(g_thr4Snd[idx], 0, 100, 0, 0, g_thr4SndArg[idx]);
        if (idx == g_ts.v186e8) {
            g_ts.v186e4 *= 2;
            if (g_ts.v186e4 > 256)
                g_ts.v186e4 = 256;
        } else {
            g_ts.v186e4 = 1;
        }
        g_ts.v186e8 = idx;
        int score = g_thr4Score[idx] * g_ts.v186e4;
        if (score > 400000)
            score = 400000;
        PlayStateSound();
        g_api->AddScore(score);
        g_obj->v48(4, 0x4e92 + (bool)(flag > 1), 0, 0x4e3e, score, 0, 0,
                       (g_ts.flags & 0x30000) ? 1 : 2, 0, 0, 0x48);
    }
}

// FUNCTION: TBL6MAIN 0x10007e30
extern "C" void Collide_Thr4_Targ(PBBall* ball)
{
    Fn10007cd0(ball->id6c, ball);
}

// FUNCTION: TBL6MAIN 0x10007e50
extern "C" void Collide_Thr4_Spline1_Start(PBBall* ball)
{
    if (ball->dirE8 == 1)
        g_api->Fn8c(ball, 0x50, 275.0f, 3.0f);
}

// FUNCTION: TBL6MAIN 0x10007e80
extern "C" void Collide_Thr4_Spline2_Start(PBBall* ball)
{
    if (ball->dirE8 == 1)
        g_api->Fn8c(ball, 0x52, 325.0f, 3.0f);
}

// FUNCTION: TBL6MAIN 0x10007eb0
extern "C" void Collide_Thr4_Spline3_Start(PBBall* ball)
{
    if (ball->dirE8 == 1)
        g_api->Fn8c(ball, 0x54, 200.0f, 3.0f);
}

// FUNCTION: TBL6MAIN 0x10007ee0
extern "C" void Collide_Thr4_Spline1_End(PBBall* ball)
{
    if (ball->dirE8 == 1) {
        Vec3 v = ball->vel;
        if ((float)sqrt(v.x * v.x + v.y * v.y + v.z * v.z) > 50.0f)
            ball->vel = ScaleTo(ball->vel, 50.0f);
        Fn10007fb0(ball, 0x140, 0x1e, 0x14, 0x32);
        g_api->Fnb8(0x59, 0xaa, 5000, 0x32);
    }
}

// Kick the ball off a spline end at a random heading of a + Rand(b) + b/2 degrees.
// c..d is a speed range, but the speed is computed and then not used: SetVelocity gets the
// unit direction.
// FUNCTION: TBL6MAIN 0x10007fb0
void Fn10007fb0(PBBall* ball, int a, int b, int c, int d)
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
    if (ball->dirE8 == 1)
        g_api->Fnb8(0x78, 0xaa, 5000, 0x32);
}

// FUNCTION: TBL6MAIN 0x10008070
extern "C" void Collide_Thr4_Spline3_End(PBBall* ball)
{
    if (ball->dirE8 == 1) {
        Fn10007fb0(ball, 0xfa, 0x1e, 0x14, 0x32);
        g_api->Fnb8(0x95, 0xaa, 5000, 0x32);
    }
}

// Thr5 mode (flag 10) start: also starts the TZ2Amb.tba ambience.
// FUNCTION: TBL6MAIN 0x100080b0
void Fn100080b0()
{
    g_ts.v18744 = 0;
    SetFlag(10);
    g_ts.flag32c = 0;
    Fn10001870();
    g_api->Fn148(0);
    g_api->Fn154(g_15638, 1);
    if (g_ts.v186f0 == 0)
        Fn100082e0(true);
    if (!Fn100061f0()) {
        g_api->PlaySound13c(0x44, 0, -1);
        g_api->Fnc0();
        g_api->Fnb8(0x78, 0xa0, 5000, 0x32);
        g_obj->v4c(2, 0x4e94, 0x4e95, 0, 0x4f68, 0, 0, 0);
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
    Fn10008200();
    g_ts.v186fc = 0;
    g_api->Fn148(0xfa5);
}

// FUNCTION: TBL6MAIN 0x10008200
void Fn10008200()
{
    g_ts.v186f4 = 0;
    g_ts.v186f8 = 50000;
}

// FUNCTION: TBL6MAIN 0x10008220
void Fn10008220()
{
    if (TestFlag(10)) {
        ClearFlag(10);
        Fn10001870();
        if (Fn10006dc0() && g_ts.v18744 >= g_15644[g_ts.obj338[0x54 / 4]])
            HitTarget(0xe);
        g_api->Fn148(0);
        Fn100082e0(false);
        g_api->Fn154(g_15638, 0);
        g_api->FreeSound(&g_ts.v186ec, 2);
        g_obj->v60();
        g_obj->v7c(0);
        g_obj->v78(-1);
        Fn10006150();
        Do148();
    }
}

// Thr5 ambience on/off (TZ2Amb.tba in v186ec, playing handle in v186f0).
// FUNCTION: TBL6MAIN 0x100082e0
void Fn100082e0(bool on)
{
    if (g_ts.v186f0 != 0)
        g_api->Fn104(g_ts.v186f0);
    g_ts.v186f0 = 0;
    if (!on) {
        if (g_ts.v186ec != 0)
            g_api->Fn124(g_ts.v186ec, 2, 0, -1);
        g_api->FreeSound(&g_ts.v186ec, 2);
    } else {
        if (g_ts.v186ec == 0)
            g_ts.v186ec = g_api->LoadSound("TZ2Amb.tba");
        g_ts.v186f0 = g_api->PlaySound(g_ts.v186ec, 1, 0x1e, -1, 0x200000, 0, -1, 0, 0, 0, 0, 0, 1);
    }
}

// Thr5 target hit: value doubles per hit (cap 51200000), reset 3.5 s after the spline end.
// FUNCTION: TBL6MAIN 0x10008390
void Fn10008390(PBBall* ball)
{
    if (TestFlag(10)) {
        Fn10009bd0(ball->vel, 2.0f);
        Fn10008dd0(-1);
        g_ts.v18744++;
        g_api->Fn8c(ball, 0x56, 100.0f, 0.5f);
        int score = g_ts.v186f8;
        PlayStateSound();
        g_api->Fn130(0xd5e, 0, 100, 0, 0, -1);
        g_api->AddScore(score);
        g_obj->v54(5, 0x4e3e, score, 2, 0x12);
        if (g_ts.v186f4 != 0)
            g_api->KillTimer(g_ts.v186f4);
        g_ts.v186f4 = 0;
        g_ts.v186f8 *= 2;
        if (g_ts.v186f8 > 51200000)
            g_ts.v186f8 = 51200000;
    }
}

// FUNCTION: TBL6MAIN 0x10008480
void Fn10008480()
{
    if (TestFlag(10) && Fn10006140())
        Fn10008220();
}

// FUNCTION: TBL6MAIN 0x100084a0
extern "C" void Collide_Thr5_Targ(PBBall* ball)
{
    Fn10008390(ball);
}

// FUNCTION: TBL6MAIN 0x100084b0
extern "C" void Collide_Thr5_Spline_Start(PBBall* ball)
{
    if (ball->dirE8 == 1)
        g_api->Fn8c(ball, 0x57, 250.0f, 7.0f);
}

// FUNCTION: TBL6MAIN 0x100084e0
extern "C" void Collide_Thr5_Spline_End(PBBall* ball)
{
    if (ball->dirE8 == 1) {
        if (g_ts.v186f4 != 0)
            g_api->KillTimer(g_ts.v186f4);
        g_ts.v186f4 = g_api->CreateTimer(3.5f, Fn10008200);
        if (g_ts.v186fc == 0 && !Fn100061f0())
            g_api->PlaySound13c(0x41, 0, -1);
        g_ts.v186fc = 1;
        g_api->Fnc0();
        g_api->Fnb8(0x78, 0xa0, 3000, 0x32);
        g_api->SetVelocity(ball, 0.0f, 0.0f, 0.0f);
    }
    if (ball->dirE8 == 0 && ball->vd8 != ball->vec) {
        ball->vec = ball->vd8;
        switch (ball->vd8) {
        case 0x15:
            g_api->Fn130(0xd5d, 0, 100, 0, 0, -1);
            break;
        case 0x21:
            g_api->PlaySound(g_ts.v186ec, 2, 0x14, 0, 0, 0, -1, 0, 0, 0, 0, 0, 1);
            break;
        }
    }
}

// Ramp 2 / ramp 3 ambience: load Ramp2a..c.tba and Ramp3a..c.tba for the current ramp
// level (0..2) and hand over from the old one (Fn124). force = unload both (mode reset).
// FUNCTION: TBL6MAIN 0x10008600
void Fn10008600(bool force)
{
    int old3 = g_ts.v183a0;
    int old2 = g_ts.v1839c;
    int a = g_ts.v18380;
    if (a > 2)
        a = 2;
    int b = g_ts.v18384 > 2 ? 2 : g_ts.v18384;
    if (a != g_ts.v1838c || force) {
        g_api->FreeSound(&g_ts.v1839c, 2);
        g_ts.v1838c = -1;
    }
    if (b != g_ts.v18390 || force) {
        g_api->FreeSound(&g_ts.v183a0, 2);
        g_ts.v18390 = -1;
    }
    if (!force) {
        char buf[32];
        if (a != g_ts.v1838c) {
            sprintf(buf, "Ramp2%c.tba", a + 'a');
            g_ts.v1839c = g_api->LoadSound(buf);
            g_ts.v1838c = a;
            if (old2 != 0)
                g_api->Fn124(old2, -1, g_ts.v1839c, -1);
        }
        if (b != g_ts.v18390) {
            sprintf(buf, "Ramp3%c.tba", b + 'a');
            g_ts.v183a0 = g_api->LoadSound(buf);
            g_ts.v18390 = b;
            if (old3 != 0)
                g_api->Fn124(old3, -1, g_ts.v183a0, -1);
        }
    } else {
        g_ts.v18394 = 0;
        g_ts.v18398 = 0;
    }
}

// Jackpot build-up: ids 0xc..0x11 add 10000 to v1837c while flags bit 16 or 17 is set.
// FUNCTION: TBL6MAIN 0x10008760
void Fn10008760(int id)
{
    switch (id) {
    case 0xc:
    case 0xd:
    case 0xe:
        if (g_ts.flags & 0x30000) {
            g_ts.v1837c += 10000;
            g_obj->v54(4, 0x4eb9, g_ts.v1837c, 1, 2);
        }
        break;
    case 0xf:
    case 0x10:
    case 0x11:
        if (g_ts.flags & 0x30000) {
            g_ts.v1837c += 10000;
            g_obj->v54(4, 0x4eb9, g_ts.v1837c, 1, 2);
        }
        break;
    }
}

// Sound callback of the ramp-2 sound (type 0 = finished). Type 3 with the ball at
// v60 == 2 / vd4 == 0x28 counts a ramp-2 shot.
// FUNCTION: TBL6MAIN 0x100087d0
bool Fn100087d0(int type, TblHit* hit, PBBall* ball)
{
    if (type == 2 || type == 1) {
        if (hit->angle18 > 0xbe && g_ts.blink6b4 == 0xd && !TestFlag(13) && !TestFlag(15))
            g_api->SetDigit(1, 0x1fe, 0, 0, 1, 0, 0);
    } else if (type == 3) {
        if (ball->v60 == 2 && ball->vd4 == 0x28) {
            int ang = hit->angle18;
            if (ang <= 0x96 || ang >= 0xeb) {
                Fn10008d70();
                g_api->Fn48(ball);
                Fn10004350(0, 1.0f, 1);
                return true;
            }
        }
    } else if (type == 0) {
        g_ts.v18394 = 0;
        return true;
    }
    return true;
}

// Ramp-2 mode (flag 16) start, after three ramp-2 levels.
// FUNCTION: TBL6MAIN 0x100088a0
void Fn100088a0()
{
    g_api->Fn148(0);
    g_ts.v1875c = 0;
    SetFlag(16);
    Fn10001870();
    g_ts.flag32c = 0;
    g_ts.v18380 = 0;
    Fn100089a0();
    g_api->Fn58(0, 0, 0);
    g_api->Fn58(0, 0, 0);
    g_api->PlaySound13c(0xf, 0, -1);
    Fn10001890();
    Fn10008600(false);
    g_api->Fn154(g_15658, 1);
    g_obj->v4c(2, 0x4eb1, 0x4eb2, 0, 0x4f78, 0, 0, 0);
    Fn10006200();
    for (int i = 0; g_15660[i] != 0; i++)
        g_api->Fn168(g_15660[i]);
    g_api->Fn148(0xfaa);
}

// Shared ramp-mode message, sound and timer340 (obj338[0x40 / 4] + 5 seconds).
// FUNCTION: TBL6MAIN 0x100089a0
void Fn100089a0()
{
    g_obj->v58(5, 0x4eb0, 2, 0x2000);
    g_api->Fn130(0xce5, 0, 100, 0, 0, 400);
    StartTimer340((float)(g_ts.obj338[0x40 / 4] + 5));
}

// Ramp-2 mode end: reaching the goal sets v18388; t3d0 records the end time.
// FUNCTION: TBL6MAIN 0x10008a00
void Fn10008a00()
{
    if (TestFlag(16)) {
        ClearFlag(16);
        Fn10001870();
        g_obj->v60();
        g_api->Fn154(g_15658, 0);
        if (g_ts.v1875c >= g_1566c[g_ts.obj338[0x54 / 4]])
            g_ts.v18388 = 1;
        Fn10008ac0();
        for (int i = 0; g_15660[i] != 0; i++) {
            int id = g_15660[i];
            g_api->Fn168(id);
            g_api->Fn174(id, 0);
        }
        g_ts.t3d0 = g_api->GetTime();
        Fn10006230();
        Fn10001890();
        Do148();
    }
}

// Both ramp modes completed: light letter 5.
// FUNCTION: TBL6MAIN 0x10008ac0
void Fn10008ac0()
{
    if (g_ts.v18388 && g_ts.v18389) {
        LightLetter(5, 1, 0);
        g_ts.v18389 = 0;
        g_ts.v18388 = 0;
    }
}

// Ramp-2 per-frame: random ramp sound (1 in g_15680[level]) and the mode start check;
// during the mode, blink its lamps.
// FUNCTION: TBL6MAIN 0x10008af0
void Fn10008af0()
{
    if (!TestFlag(16)) {
        int lvl = g_ts.obj338[0x50 / 4];
        int n = (lvl >= 0 && lvl < 3) ? g_15680[lvl] : g_15680[0];
        if (g_ts.v18394 == 0 && g_ts.v1839c != 0 && !TestFlag2(13) && !TestFlag2(15) && !TestFlag(5)
            && g_api->Rand(n) == 1)
            g_ts.v18394 = g_api->PlaySound(g_ts.v1839c, 1, 0x14, 0, 0x900000, 0x20, 2, Fn100087d0, 0, 1, 0, 0, 1);
        if (g_ts.v18380 >= 3 && Fn10008c80()) {
            g_api->PlaySound13c(0xe, 0, -1);
            g_ts.flag32c = 1;
            g_api->CreateTimer(3.0f, Fn100088a0);
            StartTimer340(8.0f);
        }
    } else {
        for (int i = 0; g_15660[i] != 0; i++) {
            int id = g_15660[i];
            if (!g_api->Fn16c(id))
                g_api->Blink(id, g_api->Random(200, 250, -1), 0, 1, 0);
            if (g_api->Fn178(id) != 1)
                g_api->Fn174(id, 1);
        }
    }
}

// true when no other mode is running (same list as Fn10006000 minus flag 12 and v69c).
// FUNCTION: TBL6MAIN 0x10008c80
bool Fn10008c80()
{
    if (g_ts.flag32c)
        return false;
    char* pl = g_api->GetPlayer14();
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
void Fn10008d70()
{
    if (!TestFlag(5)) {
        g_ts.v18380++;
        g_api->Fn130(0xce4, 0, 100, 0, 0, -1);
        if (g_ts.v18380 <= 3)
            g_obj->v54(5, 0x4ebd, g_ts.v18380, 2, 0x12);
        Fn10008600(false);
    }
}

// Ramp-2 mode jackpot: id -1 (a Thr mode hit) x2, 0x26 x1, 0x2f x3 times v1837c.
// FUNCTION: TBL6MAIN 0x10008dd0
void Fn10008dd0(int id)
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
        g_api->PlaySound13c(lamp, 0, -1);
        int score = g_ts.v1837c * mult;
        g_api->Fn130(0xe13, 0, 100, 0, 0, -1);
        g_api->AddScore(score);
        g_ts.v1875c += mult;
        g_obj->v48(4, msg, 0, 0x4e3e, score, 0, 0, (g_ts.flags & 0x30000) ? 1 : 2, 0, 0, 0x48);
    }
}

// Sound callback of the ramp-3 sound; type 3 with vd4 == 0x2b counts a ramp-3 shot.
// FUNCTION: TBL6MAIN 0x10008eb0
bool Fn10008eb0(int type, TblHit* hit, PBBall* ball)
{
    if (type == 3) {
        if (ball->v60 == 2 && ball->vd4 == 0x2b) {
            Fn10009260();
            g_api->Fn48(ball);
            Fn10004350(0, 1.0f, 1);
            return true;
        }
    } else if (type == 0) {
        g_ts.v18398 = 0;
        return true;
    }
    return true;
}

// Ramp-3 mode (flag 17) start: ball lock with Ramp4M.tba.
// FUNCTION: TBL6MAIN 0x10008f00
void Fn10008f00()
{
    g_api->Fn148(0);
    g_ts.v18760 = 0;
    SetFlag(17);
    Fn10001870();
    g_ts.flag32c = 0;
    Fn100061c0();
    g_ts.v18384 = 0;
    g_ts.v183a8 = 0;
    Fn100089a0();
    g_api->Fn58(0, 0, 0);
    g_api->Fn58(0, 0, 0);
    g_api->PlaySound13c(0x13, 0, -1);
    g_ts.v183a4 = g_api->LoadSound("Ramp4M.tba");
    g_api->Fn154(g_1568c, 1);
    g_api->Fn128(g_ts.v18398);
    Fn10001890();
    Fn10008600(false);
    g_obj->v4c(2, 0x4eb3, 0x4eb4, 0, 0x4f79, 0, 0, 0);
    g_api->Fn148(0xfaa);
}

// Ramp-3 mode end: reaching the goal sets v18389.
// FUNCTION: TBL6MAIN 0x10009000
void Fn10009000()
{
    if (TestFlag(17)) {
        ClearFlag(17);
        Fn10001870();
        g_obj->v60();
        if (g_ts.v183a8 != 0)
            g_api->Fn104(g_ts.v183a8);
        g_api->FreeSound(&g_ts.v183a4, 2);
        g_api->Fn154(g_1568c, 0);
        if (g_ts.v18760 >= g_156a4[g_ts.obj338[0x54 / 4]])
            g_ts.v18389 = 1;
        Fn10008ac0();
        for (int i = 0; g_15698[i] != 0; i++) {
            int id = g_15698[i];
            g_api->Fn168(id);
            g_api->Fn174(id, 0);
        }
        Fn10001890();
        Do148();
    }
}

// Ramp-3 per-frame; same shape as Fn10008af0.
// FUNCTION: TBL6MAIN 0x100090d0
void Fn100090d0()
{
    if (!TestFlag(17)) {
        int lvl = g_ts.obj338[0x50 / 4];
        int n = (lvl >= 0 && lvl < 3) ? g_156b8[lvl] : g_156b8[0];
        if (g_ts.v18398 == 0 && g_ts.v183a0 != 0 && !TestFlag2(13) && !TestFlag2(15) && !TestFlag(5)
            && g_api->Rand(n) == 1)
            g_ts.v18398 = g_api->PlaySound(g_ts.v183a0, 1, 0x14, 0, 0x100000, 0, 2, Fn10008eb0, 0, 1, 0, 0, 1);
        if (g_ts.v18384 >= 3 && Fn10008c80()) {
            g_api->PlaySound13c(0xe, 0, -1);
            g_ts.flag32c = 1;
            g_api->CreateTimer(3.0f, Fn10008f00);
            StartTimer340(8.0f);
        }
    } else {
        for (int i = 0; g_15698[i] != 0; i++) {
            int id = g_15698[i];
            if (!g_api->Fn16c(id))
                g_api->Blink(id, g_api->Random(200, 250, -1), 0, 1, 0);
            if (g_api->Fn178(id) != 1)
                g_api->Fn174(id, 1);
        }
    }
}

// A ramp-3 shot: raise the ramp-3 level.
// FUNCTION: TBL6MAIN 0x10009260
void Fn10009260()
{
    if (!TestFlag(5)) {
        g_ts.v18384++;
        g_api->Fn130(0xce4, 0, 100, 0, 0, -1);
        if (g_ts.v18384 <= 3)
            g_obj->v54(5, 0x4ebd, g_ts.v18384, 2, 0x12);
        Fn10008600(false);
    }
}

// Count locked balls (4 lock slots in v183ac/v183bc). *firstFree = first empty slot or -1.
// FUNCTION: TBL6MAIN 0x100092c0
int Fn100092c0(int* firstFree)
{
    int n = 0;
    if (firstFree == 0)
        firstFree = &g_1883c;
    *firstFree = -1;
    if (TestFlag(17)) {
        for (int i = 0; i < 4; i++) {
            if (g_ts.v183ac[i] != 0)
                n++;
            else if (*firstFree < 0)
                *firstFree = i;
        }
    }
    return n;
}

// Ramp-3 jackpot: v1837c x1/x2/x3 by the number of locked balls.
// FUNCTION: TBL6MAIN 0x10009310
void Fn10009310()
{
    if (TestFlag(17)) {
        int mult, lamp, msg;
        switch (Fn100092c0(0)) {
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
        g_api->PlaySound13c(lamp, 0, -1);
        g_ts.v18760 += mult;
        int score = g_ts.v1837c * mult;
        g_api->Fn130(0xe13, 0, 100, 0, 0, -1);
        g_api->AddScore(score);
        g_obj->v48(4, msg, 0, 0x4e3e, score, 0, 0, 1, 0, 0, 0x48);
    }
}

// Lock a ball: park it off-table at (12000, 10000, 380) for 15 s. Three locked balls
// pay a x4 jackpot and release them all.
// FUNCTION: TBL6MAIN 0x100093f0
void Fn100093f0(PBBall* ball)
{
    if (TestFlag(17)) {
        g_api->Fn130(0xce4, 0, 100, 0, 0, -1);
        int slot = 0;
        Fn100092c0(&slot);
        if (slot >= 0) {
            g_api->Fn5c(ball, 150.0f);
            g_api->Fn60(ball, 150.0f);
            g_api->SetVelocity(ball, 0.0f, 0.0f, 0.0f);
            g_api->SetPosition(ball, 12000.0f, 10000.0f, 380.0f); // lock position
            g_ts.v183ac[slot] = g_api->CreateTimerArg2(15.0f, Fn10009600, slot);
            g_ts.v183bc[slot] = ball;
        }
        int n = Fn100092c0(0);
        if (n >= 3) {
            g_api->PlaySound13c(0x16, 0, -1);
            g_api->Fn130(0xe13, 0, 100, 0, 0, -1);
            int score = g_ts.v1837c * 4;
            g_api->AddScore(score);
            g_obj->v48(4, 0x4eb8, 0, 0x4e3e, score, 0, 0, 1, 0, 0, 0x48);
            for (int i = 0; i < 4; i++)
                Fn10009600(i);
        } else if (n >= 1) {
            g_api->PlaySound13c(n == 1 ? 0x14 : 0x15, 0, -1);
            g_obj->v48(5, n == 1 ? 0x4eba : 0x4ebb, 0, 0, 0, 0, 0, 1, 0, 0, 0);
            int vol = GetPlayer144() != 8 ? 30 : 15;
            if (g_ts.v183a8 != 0)
                g_api->Fn104(g_ts.v183a8);
            g_ts.v183a8 = g_api->PlaySound(g_ts.v183a4, n, vol, 0, 0, 0, 0x20c, 0, 0, 0, 0, 0, 1);
        }
    }
}

// Timer callback: release the ball in lock slot `slot` back onto the table.
// FUNCTION: TBL6MAIN 0x10009600
void Fn10009600(int slot)
{
    int t = g_ts.v183ac[slot];
    if (t != 0) {
        g_ts.v183ac[slot] = 0;
        PBBall* ball = g_ts.v183bc[slot];
        g_ts.v183bc[slot] = 0;
        g_api->Fn8c(ball, 0x2e, (float)(slot * 25 + 150), 6.0f);
        g_api->Fn5c(ball, 0.0f);
        g_api->Fn60(ball, 0.0f);
    }
}

// Speed-meter mode (flag 12) start: 10 shots (score4a0) to fill the meter (val4b0).
// FUNCTION: TBL6MAIN 0x10009680
void Fn10009680()
{
    g_ts.v1874c = 0;
    SetFlag(12);
    Fn10001870();
    g_ts.flag32c = 0;
    Fn100061c0();
    g_api->Fn148(0);
    g_api->Fn154(g_156c4, 1);
    g_api->PlaySound13c(0x27, 0, -1);
    g_api->PlaySound13c(0x28, 0, -1);
    g_obj->v4c(2, 0x4eca, 0x4ecb, 0, 0x4f69, 0, 0, 0);
    g_ts.score4a0 = 10;
    g_ts.v184bc = 0;
    Fn10009cc0();
    g_obj->v74(g_ts.score4a0);
    g_obj->v80(2);
    g_obj->v7c(1);
    g_api->Fn148(0xfa6);
}

// Speed-meter end. The next start waits for score49c <= 0; it is reset to 50 + 5 per lamp hunt played.
// FUNCTION: TBL6MAIN 0x10009770
void Fn10009770()
{
    if (TestFlag(12)) {
        ClearFlag(12);
        Fn10001870();
        for (int i = 0; g_156dc[i] != 0; i++)
            g_api->Fn168(g_156dc[i]);
        Fn10001890();
        g_api->Fn154(g_156c4, 0);
        g_ts.score4a0 = 10;
        g_ts.val4b0 = 0.0f;
        g_ts.score49c = g_ts.v184f8 * 5 + 50;
        g_obj->v60();
        g_obj->v80(0);
        g_obj->v7c(0);
        g_obj->v78(-1);
        Fn10006230();
        if (g_ts.v184ac != 0)
            g_api->KillTimer(g_ts.v184ac);
        g_ts.v184ac = 0;
        Do148();
    }
}

// Same check as Fn10008c80 (no other mode running).
// FUNCTION: TBL6MAIN 0x10009860
bool Fn10009860()
{
    if (g_ts.flag32c)
        return false;
    char* pl = g_api->GetPlayer14();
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
void Fn10009950()
{
    if (!TestFlag(12)) {
        if (g_ts.score49c <= 0 && Fn10009860())
            Fn10009680();
    } else {
        if (g_ts.v184ac == 0) {
            g_ts.val4b0 -= 0.1f;
            if (g_ts.val4b0 < 0.0f)
                g_ts.val4b0 = 0.0f;
        }
        if (g_ts.score4a0 >= 0 && g_ts.score4a0 != g_ts.v184bc)
            g_obj->v74(g_ts.score4a0);
        for (int i = 0; g_156dc[i] != 0; i++) {
            int id = g_156dc[i];
            if (!g_api->Fn16c(id))
                g_api->Blink(id, g_api->Random(200, 250, -1), 0, 1, 0);
        }
    }
}

// Ten meter fills: end the mode and arm the lamp hunt (flags2 bit 13).
// FUNCTION: TBL6MAIN 0x10009a30
void Fn10009a30()
{
    g_ts.v184a4 = 0;
    g_ts.flags2 |= 1 << 13;
    Fn10009770();
    g_api->CreateTimer(5.0f, Fn10009b90);
    int lamp = 0x27;
    for (int t = 0x249; t <= 0x2d0; t += 15) {
        g_api->LampOff(lamp, -1);
        g_api->Blink(lamp, t, 4000, 0, 0);
        lamp++;
    }
}

// One meter fill: advance the fill count (lamps 0x27..0x30).
// FUNCTION: TBL6MAIN 0x10009ab0
void Fn10009ab0(bool show)
{
    g_ts.v184a8++;
    g_ts.v184a4++;
    g_api->Fn30(0, 0, 1, 0);
    g_api->Fn130(0xd46, 0, 100, 0, 0, -1);
    if (show) {
        int msg = 0;
        if (g_ts.v184a4 >= 1 && g_ts.v184a4 <= 10)
            msg = g_156ec[g_ts.v184a4];
        g_obj->v4c(5, 0x4ece, 0, 0, msg, 0, 2, 0);
    }
    if (g_ts.v184a4 < 10) {
        int lamp = g_ts.v184a4 + 0x26;
        if (lamp < 0x27)
            lamp = 0x27;
        else if (lamp > 0x30)
            lamp = 0x30;
        g_api->LampOn(lamp, -1);
        g_api->Blink(lamp, 100, 2000, 1, 0);
    } else {
        Fn10009a30();
    }
}

// FUNCTION: TBL6MAIN 0x10009b90
void Fn10009b90()
{
    int last = g_ts.v184a4 + 0x26;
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
void Fn10009bd0(Vec3 v, float scale)
{
    if (TestFlag(12)) {
        Fn10009cc0();
        int n = (int)((float)sqrt(v.z * v.z + v.y * v.y + v.x * v.x) * scale * 0.2f);
        g_ts.val4b0 += ClampI(n, 25, 90);
        g_api->Fn130(0xd47 + g_api->Rand(5), 0, 100, 0, 0, -1);
        if (g_ts.val4b0 > 100.0f) {
            g_ts.val4b0 = 0.0f;
            g_api->AddScore(100000);
            Fn10009ab0(true);
        }
        if (--g_ts.score4a0 <= 0)
            Fn10009770();
    }
}

// FUNCTION: TBL6MAIN 0x10009cc0
void Fn10009cc0()
{
    if (g_ts.v184ac != 0)
        g_api->KillTimer(g_ts.v184ac);
    g_ts.v184ac = g_api->CreateTimer(15.0f, Fn10009d00);
}

// FUNCTION: TBL6MAIN 0x10009d00
void Fn10009d00()
{
    g_ts.v184ac = 0;
}

// FUNCTION: TBL6MAIN 0x10009d10
void Fn10009d10()
{
    g_obj->v60();
    g_obj->v5c(-1);
    g_obj->v7c(0);
    g_obj->v78(-1);
    g_obj->v4c(2, 0x4ecf, 0x4ed0, 0, 0x4f70, 0, 0, 0);
}

// Blink period for the hide-and-seek lamp: 50 per second left, clamped to 50..250.
// FUNCTION: TBL6MAIN 0x10009d70
int Fn10009d70()
{
    int t = 0;
    if (g_ts.v184d0 != 0)
        t = g_api->TimerLeft(g_ts.v184d0);
    t *= 50;
    if (t < 50)
        return 50;
    if (t > 250)
        return 250;
    return t;
}

// FUNCTION: TBL6MAIN 0x10009db0
bool Fn10009db0(int type, TblHit* hit, PBBall* ball)
{
    if (type == 0)
        g_ts.v184dc = 0;
    return true;
}

// FUNCTION: TBL6MAIN 0x10009dd0
bool Fn10009dd0(int type, TblHit* hit, PBBall* ball)
{
    if (type == 0)
        g_ts.v184c8 = 0;
    return true;
}

// Hide and seek (flag 14) start, with HideSeek.tba.
// FUNCTION: TBL6MAIN 0x10009df0
void Fn10009df0()
{
    g_ts.v18754 = 0;
    SetFlag(14);
    Fn10001870();
    g_ts.flag32c = 0;
    Fn100061c0();
    g_api->Fn148(0);
    g_ts.v184c0 = g_api->LoadSound("HideSeek.tba");
    g_api->Fn154(g_15824, 1);
    g_api->Fn5c(0, 9.0f);
    Fn10009ec0();
    Fn10009f00();
    g_ts.v184dc = 1;
    g_api->PlaySound(g_ts.v184c0, 1, 0x1e, 0, 0, 0x20, 0, Fn10009db0, 0, 0, 0, 0, 1);
    g_api->Fn148(0xfa9);
}

// FUNCTION: TBL6MAIN 0x10009ec0
void Fn10009ec0()
{
    g_ts.v184d0 = 0;
    g_ts.v184cc = 100000;
    Fn10009d10();
    g_api->Fn168(0x39);
    g_api->Fn174(0x39, 0);
}

// FUNCTION: TBL6MAIN 0x10009f00
void Fn10009f00()
{
    g_ts.v184c4 = 0;
    g_ts.v184d4 = 0;
}

// FUNCTION: TBL6MAIN 0x10009f10
void Fn10009f10()
{
    if (TestFlag(14)) {
        ClearFlag(14);
        Fn10001870();
        if (g_ts.v184c8 != 0)
            g_api->Fn104(g_ts.v184c8);
        g_api->Fnc0();
        SetTimer(&g_ts.v184d0, -1.0f, 0);
        g_api->Fn168(0x39);
        g_api->Fn174(0x39, 0);
        g_api->FreeSound(&g_ts.v184c0, 400);
        g_api->Fn154(g_15824, 0);
        g_obj->v60();
        g_obj->v7c(0);
        g_obj->v78(-1);
        Do148();
    }
}

// Hide and seek per-frame: 1 in 50 frames pick a hiding spot (1..6, or 7 when the
// player byte 0x59 is set). The spot stays for 18 s; a ball inside its box finds it.
// FUNCTION: TBL6MAIN 0x10009fe0
void Fn10009fe0()
{
    if (!TestFlag(14)) {
        if (TestFlag2(14) && Fn10006bc0()) {
            g_ts.flags2 &= ~(1 << 14);
            Fn10009df0();
        }
        return;
    }
    if (g_ts.v184dc)
        return;
    if (g_ts.v184c4 == 0 && g_ts.v184d0 == 0 && g_api->Rand(50) == 1) {
        g_ts.v184c4 = g_api->Rand(6) + 1;
        char* pl = g_api->GetPlayer14();
        if (pl[0x59]) {
            g_ts.v184c4 = 7;
            pl[0x59] = 0;
        }
        g_ts.v184e0 = g_hideBox[g_ts.v184c4 - 1]; // world-space box of the spot
        g_ts.v184d4 = g_api->CreateTimer(18.0f, Fn10009f00);
        g_ts.v184c8 = g_api->PlaySound(g_ts.v184c0, g_ts.v184c4 + 1, 0xc, 2, 0, 0, g_hideSnd[g_ts.v184c4 - 1],
                                   Fn10009dd0, 0, 0, 0, 0, 1);
        g_api->PlaySound13c(0x4b, 0, -1);
        if (g_ts.v184c4 == 7)
            g_api->Fn130(0xd4e, 0, 100, 0, 0, -1);
        else
            g_api->Fn130(0xd4d, 0, 100, 0, 0, -1);
        g_api->Fnc0();
        Vec2 lamp = g_hideLamp[g_ts.v184c4 - 1];
        if (lamp.x > 0.0f)
            g_ts.v184d8 = g_api->Fnb8((int)lamp.x, (int)lamp.y, 15000, 0x32);
    }
    if (g_ts.v184c4 != 0) {
        for (int i = 0; i < 16; i++) {
            PBBall* ball = g_api->GetBallN(i);
            if (ball->v78 && ((InBoxBool)InBox)(&g_ts.v184e0, ball))
                Fn1000a200(ball);
        }
    }
}

// Spot found: 15 s to hit the target (Fn1000a350) for the current value.
// FUNCTION: TBL6MAIN 0x1000a200
void Fn1000a200(PBBall* ball)
{
    if (g_ts.v184d0 == 0) {
        g_ts.v184d0 = g_api->CreateTimer(15.0f, Fn10009ec0);
        if (g_ts.v184c8 != 0)
            g_api->Fn108(g_ts.v184c8);
        g_api->PlaySound13c(0x4c, 0, -1);
        g_api->Fn130(0xcfe, 0, 100, 0, 0, -1);
        g_api->AddScore(50000);
        g_api->Fnc0();
        g_api->Fnb8(0x17c, 0x88, 15000, 0x32);
        g_obj->v60();
        g_obj->v5c(-1);
        g_obj->v34(2, 0x4ecf, 0, 0x4ed1, g_ts.v184cc, g_15804[g_ts.v184c4], 0, 0, 0, 0, 0x48);
        g_obj->v78(g_ts.v184d0);
        g_obj->v7c(1);
        g_obj->v80(0);
        g_api->Fn174(0x39, 1);
        g_api->Blink(0x39, 100, 0, 1, Fn10009d70);
    }
}

// Hide-and-seek target: pays v184cc (then +100000, cap 1000000) while the find timer runs,
// else 10 points.
// FUNCTION: TBL6MAIN 0x1000a350
void Fn1000a350(PBBall* ball)
{
    if (g_ts.v184d0 != 0) {
        g_api->KillTimer(g_ts.v184d0);
        g_ts.v184d0 = 0;
        g_api->Fn168(0x39);
        g_api->Fn174(0x39, 0);
        Fn10009d10();
        g_api->Fnc0();
        g_api->PlaySound13c(0x4d, 0, -1);
        g_api->Fn130(0xd4c, 0, 100, 0, 0, -1);
        g_api->AddScore(g_ts.v184cc);
        g_api->Fn5c(ball, 1.0f);
        g_obj->v4c(5, 0x4ed3, g_ts.v184cc, 0, 0, 0, 2, 0x12);
        g_ts.v184cc = ClampI(g_ts.v184cc + 100000, 0, 1000000);
    } else {
        g_api->PlaySound13c(0x4a, 0, -1);
        g_api->Fn130(0xd76, 0, 100, 0, 0, -1);
        g_api->AddScore(10);
        g_api->Fn5c(ball, 2.0f);
        g_obj->v58(4, 0x4ed2, 2, 0);
    }
}

// true when a mode may start: a ball is in play and no mode is running.
// FUNCTION: TBL6MAIN 0x1000a4b0
bool Fn1000a4b0()
{
    if (g_api->NumBalls() < 1)
        return false;
    return !Fn10006000();
}

// Lamp-hunt timer expired (state 3).
// FUNCTION: TBL6MAIN 0x1000a4d0
void Fn1000a4d0()
{
    if (g_ts.v184fc == 0)
        g_ts.v184fc = 3;
    g_ts.v18500 = 0;
}

// FUNCTION: TBL6MAIN 0x1000a4f0
void Fn1000a4f0()
{
    g_ts.v184fc = 2;
}

// Lamp-hunt blink period: 20 per second left, clamped to 50..500.
// FUNCTION: TBL6MAIN 0x1000a500
int Fn1000a500()
{
    int t = 0;
    if (g_ts.v18500 != 0)
        t = g_api->TimerLeft(g_ts.v18500);
    t *= 20;
    if (t < 50)
        return 50;
    if (t > 500)
        return 500;
    return t;
}

// FUNCTION: TBL6MAIN 0x1000a540
void Fn1000a540()
{
    g_api->Fn5c(0, 300.0f);
    g_api->Fn60(0, 300.0f);
}

// Park every active ball at (i - 6840, 20400, 380), stopped. Used around sub-table switches.
// FUNCTION: TBL6MAIN 0x1000a560
void Fn1000a560()
{
    for (int i = 0; i < 16; i++) {
        PBBall* ball = g_api->GetBallN(i);
        if (ball->v78) {
            g_api->Fn5c(ball, 0.0f);
            g_api->Fn60(ball, 0.0f);
            g_api->SetPosition(ball, (float)(i - 6840), 20400.0f, 380.0f);
            g_api->SetVelocity(ball, 0.0f, 0.0f, 0.0f);
        }
    }
}

// Lamp hunt (flag 13) start: switch to sub-table "B", 30 s to hit each lamp in g_1583c.
// FUNCTION: TBL6MAIN 0x1000a5e0
void Fn1000a5e0()
{
    g_ts.v18750 = 0;
    SetFlag(13);
    Fn10001870();
    g_ts.flag32c = 0;
    Fn100061c0();
    g_api->Fn148(0);
    InitSub("B");
    g_api->Fn154(g_1585c, 1);
    g_api->PlaySound13c(0x45, 0, -1);
    g_api->PlaySound13c(0x46, 0, -1);
    g_obj->v4c(2, 0x4ed4, 0x4ed5, 0, 0x4f69, 0, 0, 0);
    g_ts.v184fc = 0;
    g_ts.v18500 = g_api->CreateTimer(30.0f, Fn1000a4d0);
    g_ts.v18504 = g_ts.obj338[0x14c / 4] / 2 + 30;
    g_ts.v18508 = 1500 / (g_ts.obj338[0x14c / 4] + 50);
    g_obj->v78(g_ts.v18500);
    g_obj->v7c(1);
    g_obj->v80(0);
    Fn1000a560();
    memset(g_ts.v1850c, 0, sizeof(g_ts.v1850c));
    g_api->Fn148(0xfab);
}

// Lamp hunt end: light letter 4 and go back to the saved sub-table (g_187cc).
// FUNCTION: TBL6MAIN 0x1000a740
void Fn1000a740()
{
    if (TestFlag(13)) {
        ClearFlag(13);
        Fn10001870();
        g_api->Fn148(0);
        g_ts.v184f8++;
        LightLetter(4, 1, 0);
        for (int i = 0; g_1583c[i] != 0; i++) {
            int id = g_1583c[i];
            g_api->Fn168(id);
            g_api->Fn174(id, 0);
        }
        Fn1000a560();
        g_api->Fn154(g_1585c, 0);
        InitSub(g_187cc);
        g_obj->v60();
        g_obj->v7c(0);
        g_obj->v78(-1);
        Do148();
    }
}

// Lamp hunt per-frame. v184fc: 0 hunting, 1 all lit (random effects, Fn1000a9f0),
// 2 effects done, 3 time out. Also arms the mode at random (1 in 500) when v18548 is set.
// FUNCTION: TBL6MAIN 0x1000a820
void Fn1000a820()
{
    if (!TestFlag(13)) {
        if (g_ts.v18548 != 0 && g_api->Rand(500) == 1)
            g_ts.flags2 |= 1 << 13;
        if (TestFlag2(13) && Fn1000a4b0()) {
            g_ts.flags2 &= ~(1 << 13);
            g_ts.flag32c = 1;
            g_api->Fn130(0xcf0, 0, 100, 0, 0, -1);
            g_api->Fn190(3);
            g_api->CreateTimer(6.0f, Fn1000a5e0);
            StartTimer340(11.0f);
        }
        return;
    }
    switch (g_ts.v184fc) {
    case 0: {
        for (int i = 0; g_1583c[i] != 0; i++) {
            int id = g_1583c[i];
            if (!g_api->Fn16c(id)) {
                g_api->Fn174(id, g_ts.v1850c[id] == 0);
                g_api->Blink(id, g_api->Random(100, 300, -1), 0, 1, Fn1000a500);
            }
        }
        break;
    }
    case 1:
        if (g_ts.v18504 != 0 && g_api->Rand(g_ts.v18508) == 0) {
            Fn1000a9f0();
            if (--g_ts.v18504 == 0)
                g_api->CreateTimer(4.0f, Fn1000a4f0);
        }
        break;
    case 2:
        if (g_ts.v1854c == 0)
            Fn1000a740();
        break;
    case 3:
        if (g_ts.v1854c == 0)
            Fn1000a740();
        break;
    }
}

// Random effect: entry n + 3 (n = 0..11) of handle 4 at a random x/y offset, plus one of the
// sounds 0xd50..0xd54.
// FUNCTION: TBL6MAIN 0x1000a9f0
void Fn1000a9f0()
{
    int n = g_api->Rand(12);
    int x = 0;
    int y = 0;
    switch (n) {
    case 0:
        switch (g_api->Rand(3)) {
        case 0:
            x = g_api->Random(0, 450, -1);
            break;
        case 1:
            y = g_api->Random(0, 300, -1);
            break;
        case 2:
            x = g_api->Random(350, 450, -1);
            y = g_api->Random(0, 300, -1);
            break;
        }
        break;
    case 1:
        x = 0;
        y = g_api->Random(-50, 250, -1);
        break;
    case 2:
        switch (g_api->Rand(3)) {
        case 0:
            x = g_api->Random(-50, 450, -1);
            break;
        case 1:
            y = g_api->Random(0, 325, -1);
            break;
        case 2:
            x = g_api->Random(350, 450, -1);
            y = g_api->Random(0, 325, -1);
            break;
        }
        break;
    case 3:
        switch (g_api->Rand(3)) {
        case 0:
            x = g_api->Random(-250, -150, -1);
            break;
        case 1:
            x = g_api->Random(100, 250, -1);
            break;
        case 2:
            y = g_api->Random(-125, -50, -1);
            break;
        }
        break;
    case 4:
        switch (g_api->Rand(3)) {
        case 0:
            x = g_api->Random(-125, 0, -1);
            break;
        case 1:
            x = g_api->Random(325, 450, -1);
            break;
        case 2:
            y = g_api->Random(-375, 0, -1);
            break;
        }
        break;
    case 5:
        switch (g_api->Rand(3)) {
        case 0:
            x = g_api->Random(-50, 0, -1);
            break;
        case 1:
            x = g_api->Random(375, 500, -1);
            break;
        case 2:
            y = g_api->Random(-350, 25, -1);
            break;
        }
        break;
    case 6:
        switch (g_api->Rand(3)) {
        case 0:
            x = g_api->Random(-100, 0, -1);
            break;
        case 1:
            x = g_api->Random(350, 475, -1);
            break;
        case 2:
            y = g_api->Random(-325, 25, -1);
            break;
        }
        break;
    case 7:
        switch (g_api->Rand(3)) {
        case 0:
            x = g_api->Random(-150, 0, -1);
            break;
        case 1:
            x = g_api->Random(325, 450, -1);
            break;
        case 2:
            y = g_api->Random(-300, 50, -1);
            break;
        }
        break;
    case 8:
        switch (g_api->Rand(3)) {
        case 0:
            x = g_api->Random(-50, 400, -1);
            y = g_api->Random(-50, 0, -1);
            break;
        case 1:
            x = g_api->Random(300, 400, -1);
            y = g_api->Random(0, 300, -1);
            break;
        case 2:
            y = g_api->Random(-50, 0, -1); // overwritten on the next line
            y = g_api->Random(0, 300, -1);
            break;
        }
        break;
    case 9:
        switch (g_api->Rand(3)) {
        case 0:
            x = g_api->Random(-100, 350, -1);
            break;
        case 1:
            x = g_api->Random(250, 350, -1);
            y = g_api->Random(0, 300, -1);
            break;
        case 2:
            x = g_api->Random(-100, -50, -1);
            y = g_api->Random(0, 300, -1);
            break;
        }
        break;
    case 10:
        x = g_api->Random(-100, 350, -1);
        break;
    case 11:
        x = g_api->Random(-150, 400, -1);
        break;
    }
    g_api->Fn130(0xd50 + g_api->Rand(5), g_api->Rand(150) - 75, 100, 0, 0, -1);
    g_api->PlaySound(4, n + 3, 0x1e, 0, 0, 0x20, 1, 0, 0, 0, x, y, 1);
}

// Lamp hunt: id was hit. New lamp: 250000, timer back to 30 s; repeat lamp: 100000 and
// +10 s (cap 30). All lamps lit pays 1000000 and moves to state 1.
// FUNCTION: TBL6MAIN 0x1000aec0
void Fn1000aec0(int id)
{
    Fn1000baa0(id);
    if (!TestFlag(13) || g_ts.v18500 == 0 || g_ts.v184fc != 0)
        return;
    bool found = false;
    for (int i = 0; g_1583c[i] != 0; i++) {
        if (id == g_1583c[i])
            found = true;
    }
    if (!found)
        return;
    int left = g_api->TimerLeft(g_ts.v18500);
    g_api->KillTimer(g_ts.v18500);
    g_ts.v18500 = 0;
    if (g_ts.v1850c[id]) {
        g_ts.v18500 = g_api->CreateTimer((float)ClampI(left + 10, 0, 30), Fn1000a4d0);
        int n = 0;
        for (i = 0; g_1583c[i] != 0; i++) {
            if (!g_ts.v1850c[g_1583c[i]])
                n++;
        }
        g_api->AddScore(100000);
        g_obj->v48(4, 0x4e3e, 100000, 0x4ed6 + (bool)(n != 1), n, 0, 0, 1, 0, 0, 0x5a);
        g_api->Fn130(0xd78, 0, 100, 0, 0, -1);
    } else {
        g_ts.v18500 = g_api->CreateTimer(30.0f, Fn1000a4d0);
        g_ts.v1850c[id] = 1;
        g_api->Fn174(id, 0);
        int n = 0;
        int total = 0;
        for (i = 0; g_1583c[i] != 0; i++) {
            total++;
            if (!g_ts.v1850c[g_1583c[i]])
                n++;
        }
        g_api->AddScore(250000);
        g_api->Fn130(0xd77, 0, 100, 0, 0, -1);
        if (n > 0)
            g_obj->v48(4, 0x4e3e, 250000, 0x4ed6 + (bool)(n != 1), n, 0, 0, 2, 0, 0, 0x5a);
        if (n == 0) {
            g_api->AddScore(1000000);
            g_obj->v5c(-1);
            g_obj->v54(5, 0x4e3e, 1000000, 2, 0x12);
            g_api->Fn148(0);
            g_api->Fn130(0xcf0, 0, 100, 0, 0, -1);
            g_ts.v184fc = 1;
            g_api->KillTimer(g_ts.v18500);
            g_ts.v18500 = 0;
            Fn1000a540();
            g_obj->v7c(0);
            g_obj->v78(-1);
            for (i = 0; g_1583c[i] != 0; i++) {
                int lamp = g_1583c[i];
                g_api->Fn168(lamp);
                g_api->Fn174(lamp, 0);
            }
        } else if (n == 1) {
            g_api->PlaySound13c(0x49, 0, -1);
        } else if (n <= total / 2 && n + 1 > total / 2) {
            g_api->PlaySound13c(0x48, 0, -1);
        } else {
            g_api->PlaySound13c(0x47, 0, -1);
        }
    }
    if (g_ts.v18500 != 0)
        g_obj->v78(g_ts.v18500);
}

// LightsOut light positions: x, y and the hit radius in z (1.75 * 768 world units).
// DECOMP: static initializer of g_17248 (0x10017248): $E2 (0x1000b220) jumps to $E1.
// FUNCTION: TBL6MAIN 0x1000b220
// SYMBOL: _$E2
// FUNCTION: TBL6MAIN 0x1000b230
// SYMBOL: _$E1
extern const float g_158f4; // 0x100158f4 = 1.75f (DECOMP: extern so the multiply is not folded)
Vec3 g_17248[10] = {
    {-16512.0f, 16742.400390625f, g_158f4 * 768.0f},
    {-14415.3603515625f, 15552.0f, g_158f4 * 768.0f},
    {-7011.83984375f, 14092.80078125f, g_158f4 * 768.0f},
    {-4646.400390625f, 14784.0f, g_158f4 * 768.0f},
    {-3072.0f, 14891.51953125f, g_158f4 * 768.0f},
    {1067.52001953125f, 15989.759765625f, g_158f4 * 768.0f},
    {768.0f, 13808.6396484375f, g_158f4 * 768.0f},
    {2526.719970703125f, 15014.3994140625f, g_158f4 * 768.0f},
    {4070.400146484375f, 13785.6005859375f, g_158f4 * 768.0f},
    {6405.1201171875f, 13248.0f, g_158f4 * 768.0f},
};

// LightsOut status message: number of lights still on.
// FUNCTION: TBL6MAIN 0x1000b330
void Fn1000b330()
{
    int n = 0;
    for (int i = 0; i < 10; i++) {
        if (g_ts.v18558[i] == 0)
            n++;
    }
    g_obj->v4c(2, 0x4ed8, 0x4ed9, 0, 0x4f86 + n, 0, 0, 0);
}

extern const int g_1587c[]; // 0x1001587c id list {0xcf2,0xd02,0xd50,0xd51,..}

// LightsOut (flag 15) start: sub-table "B", LOUTF%02d.flx overlay, 10 lights on.
// FUNCTION: TBL6MAIN 0x1000b370
void Fn1000b370()
{
    SetFlag(15);
    g_ts.v18758 = 0;
    Fn10001870();
    g_ts.flag32c = 0;
    g_api->Fn148(0);
    InitSub("B");
    g_ts.v18550 = g_api->LoadSound("LightsOut.tba");
    g_api->Fne4("LOUTF%02d.flx", -1);
    g_api->Fn154(g_1587c, 1);
    g_ts.v18554 = 1;
    memset(g_ts.v18558, 0, sizeof(g_ts.v18558));
    memset(g_ts.v18580, 0, sizeof(g_ts.v18580));
    memset(g_ts.v185a8, 0, sizeof(g_ts.v185a8));
    memset(g_ts.v185dc, 0, sizeof(g_ts.v185dc));
    memset(g_ts.v1850c, 0, sizeof(g_ts.v1850c));
    Fn10001890();
    SetMode(1);
    Fn10006250(1);
    Fn1000a560();
    g_ts.v18504 = 0;
    g_ts.v18508 = 1500 / (g_ts.obj338[0x14c / 4] + 50);
    g_obj->v5c(-1);
    Fn1000b330();
    g_api->PlaySound13c(0x4e, 0, -1);
    g_api->PlaySound13c(0x4f, 0, -1);
    g_api->Fn148(4004);
}

// FUNCTION: TBL6MAIN 0x1000b4d0
void Fn1000b4d0()
{
    if (TestFlag(15)) {
        ClearFlag(15);
        Fn10001870();
        g_api->Fn148(0);
        for (int i = 0; g_1583c[i] != 0; i++) {
            int lamp = g_1583c[i];
            g_api->Fn168(lamp);
            g_api->Fn174(lamp, 0);
        }
        g_api->Fn154(g_1587c, 0);
        g_api->FreeSound(&g_ts.v18550, 2);
        g_api->Fne4(0, 0);
        InitSub(g_187cc);
        Fn1000a560();
        g_ts.v185d4 = 0;
        SetMode(0);
        g_api->Fn30(0, 0, 0, 1);
        g_obj->v60();
        Do148();
    }
}

extern const int g_158cc[]; // 0x100158cc flx frame by light (-1 = none)

// Light idx put out by a ball: 100000, starts its fade (v18558 1..6, then -1).
// FUNCTION: TBL6MAIN 0x1000b5c0
void Fn1000b5c0(int idx)
{
    if (TestFlag(15) && g_ts.v18558[idx] == 0) {
        g_ts.v18558[idx] = 1;
        int n = 0;
        for (int i = 0; i < 10; i++)
            n += g_ts.v18558[i] == 0;
        if (g_158cc[idx] >= 0)
            g_api->Fne4(g_187cc, g_158cc[idx]);
        g_api->Fn130(0xcf2, 0, 100, 0, 0, -1);
        if (n == 1)
            g_api->PlaySound13c(0x52, 0, -1);
        else if (n == 5)
            g_api->PlaySound13c(0x51, 0, -1);
        else
            g_api->PlaySound13c(0x50, 0, -1);
        g_api->AddScore(100000);
        g_obj->v48(4, 0x4e3e, 100000, 0x4edc + (bool)(n != 1), n, 0, 0, 2, 0, 0, 0x5a);
        Fn1000b330();
    }
}

extern const int g_158a4[]; // 0x100158a4 flx frame per light

// LightsOut per-frame. Armed when all six letters are lit. v18554: 1 put lights out
// (ball within radius z of a light), 2 all out, 3 lamp collection as in the lamp hunt;
// ends when one ball or fewer is left.
// FUNCTION: TBL6MAIN 0x1000b6c0
void Fn1000b6c0()
{
    if (!TestFlag(15)) {
        if (AllEqual(g_ts.letters, 6, 1) && Fn1000a4b0()) {
            memset(g_ts.letters, 0, 6);
            Fn10001890();
            g_ts.flag32c = 1;
            g_api->Fn130(0xcf0, 0, 100, 0, 0, -1);
            g_api->Fn190(3);
            g_api->CreateTimer(6.0f, Fn1000b370);
            StartTimer340(11.0f);
        }
        return;
    }
    int i;
    for (i = 0; i < 10; i++) {
        if (g_ts.v18580[i]) {
            g_api->SetDigit(g_ts.v18550, i + 1, 1, 0x10, -1, 0, 0);
            g_ts.v18580[i] = 0;
        }
    }
    switch (g_ts.v18554) {
    case 1: {
        for (int b = 0; b < 16; b++) {
            PBBall* ball = g_api->GetBallN(b);
            if (ball->v78) {
                for (i = 0; i < 10; i++) {
                    Vec3 c = g_17248[i];
                    float dx = c.x - ball->px;
                    float dy = c.y - ball->py;
                    if ((float)sqrt(dx * dx + dy * dy) < c.z)
                        Fn1000b5c0(i);
                }
            }
        }
        bool done = true;
        // Lights are numbered from 1 (n); the arrays are indexed by n - 1.
        for (int j = 0; j < 10; j++) {
            int n = j + 1;
            int v = g_ts.v18558[n - 1];
            int fr = g_158a4[n - 1];
            if (v == 0) {
                g_api->SetDigit(g_ts.v18550, n, 1, 0, 99999, 0, 0);
                g_api->SetDigit(g_ts.v18550, n, 0, 0, fr, 0, 0);
                g_ts.v18580[n - 1] = 1;
                done = false;
            } else if (v > 6) {
                g_ts.v18558[n - 1] = -1;
            } else if (v > 0) {
                g_ts.v18580[n - 1] = 1;
                done = false;
                g_api->SetDigit(g_ts.v18550, n, g_ts.v18558[n - 1] + 1, 0, fr, 0, 0);
                if (++g_ts.v185a8[n - 1] > 10) {
                    g_ts.v185a8[n - 1] = 0;
                    g_ts.v18558[n - 1]++;
                }
            }
        }
        if (done)
            g_ts.v18554 = 2;
        break;
    }
    case 2:
        g_api->Fne8();
        g_ts.v18554 = 3;
        g_api->Fn58(0, 0, 0);
        g_api->Fn58(0, 0, 0);
        g_obj->v60();
        g_obj->v38(2, 0x4ed8, 0x4eda, 0, 0x4f86, 0, 0, 0);
        g_api->Fn148(0xfab);
        break;
    case 3:
        for (i = 0; g_1583c[i] != 0; i++) {
            int id = g_1583c[i];
            if (!g_api->Fn16c(id)) {
                g_api->Fn174(id, g_ts.v1850c[id] == 0);
                g_api->Blink(id, g_api->Random(200, 0x118, -1), 0, 1, 0);
            }
        }
        if (g_ts.v18504 != 0 && g_api->Rand(g_ts.v18508) == 0) {
            Fn1000a9f0();
            g_ts.v18504--;
        }
        if (g_api->NumBalls() <= 1 && !g_api->Fn50())
            Fn1000b4d0();
        break;
    }
}

// FUNCTION: TBL6MAIN 0x1000ba70
bool Fn1000ba70()
{
    if (!TestFlag(15))
        return false;
    if (g_ts.v18558[0] == 0)
        return true;
    if (g_ts.v18558[1])
        return false;
    return true;
}

extern "C" void Collide_Kissing_Tower(PBBall* ball);


// LightsOut state 3: lamp id hit; all lamps pays v185d0 * 100000 and restarts the set.
// FUNCTION: TBL6MAIN 0x1000baa0
void Fn1000baa0(int id)
{
    if (TestFlag(15) && g_ts.v18554 == 3) {
        bool found = false;
        int i;
        for (i = 0; g_1583c[i] != 0; i++) {
            if (id == g_1583c[i])
                found = true;
        }
        if (found) {
            char was = g_ts.v1850c[id];
            g_ts.v1850c[id] = 1;
            g_api->Fn174(id, 0);
            int left = 0;
            int total = 0;
            for (i = 0; g_1583c[i] != 0; i++) {
                total++;
                if (!g_ts.v1850c[g_1583c[i]])
                    left++;
            }
            if (was) {
                int score = g_ts.v185d0 * 5000;
                g_api->AddScore(score);
                g_api->Fn130(0xd78, 0, 100, 0, 0, -1);
                g_obj->v34(4, 0x4e3e, score, 0x4ed6 + (bool)(left != 1), left, 0, 0, 1, 0, 0, 0x5a);
            } else if (left > 0) {
                int score = g_ts.v185d0 * 5000;
                g_api->AddScore(score);
                g_api->Fn130(0xd77, 0, 100, 0, 0, -1);
                if (left == 1)
                    g_api->PlaySound13c(0x52, 0, -1);
                else if (left <= total / 2 && left + 1 > total / 2)
                    g_api->PlaySound13c(0x51, 0, -1);
                g_obj->v34(4, 0x4e3e, score, 0x4ed6 + (bool)(left != 1), left, 0, 0, 2, 0, 0, 0x5a);
            } else {
                int score = g_ts.v185d0 * 100000;
                g_api->AddScore(score);
                g_api->Fn130(0xd77, 0, 100, 0, 0, -1);
                g_api->PlaySound13c(0x16, 0, -1);
                g_obj->v34(5, 0x4ebe, score, 0, 0, 0, 0, 2, 0, 0, 0x12);
                memset(g_ts.v1850c, 0, sizeof(g_ts.v1850c));
                for (i = 0; g_1583c[i] != 0; i++)
                    g_api->Fn168(g_1583c[i]);
                g_ts.v18504 = g_ts.obj338[0x14c / 4] / 5 + 15;
            }
        }
    }
}

// FUNCTION: TBL6MAIN 0x1000bd00
extern "C" void Collide_Kissing_Tower(PBBall* ball)
{
    Fn1000c050();
}

// Kiss tower: (re)start the 10 s no-hit timer that lowers the tower one level.
// FUNCTION: TBL6MAIN 0x1000bd10
void Fn1000bd10()
{
    if (g_ts.v183f8 != 0)
        g_api->KillTimer(g_ts.v183f8);
    g_ts.v183f8 = 0;
    if (TestFlag(1) && g_ts.v183e8 >= 0)
        g_ts.v183f8 = g_api->CreateTimer(10.0f, Fn1000bd70);
}

// FUNCTION: TBL6MAIN 0x1000bd70
void Fn1000bd70()
{
    g_ts.v183f8 = 0;
    if (g_ts.v183e4 != 0) {
        g_ts.v183e8--;
        bool over = g_ts.v183e8 == -1 && !g_ts.v183dc;
        if (over) {
            g_api->Fn130(0xd43, 0, 100, 0, 0, -1);
        } else {
            g_api->Fn130(0xd41, 0, 100, 0, 0, -1);
            g_api->PlaySound13c(0x1f, 0, -1);
        }
    }
    Fn1000bd10();
}

extern const int g_15958[];  // 0x10015958 id list
extern const int g_15964[];  // 0x10015964 >0-terminated id list
extern int g_172c0[];        // 0x100172c0 kiss tower intro sounds [3]
extern const int g_159c4[];  // 0x100159c4 kisses needed, by difficulty

// Kiss tower (flag 1) start. v183e0 is the animation state: 1 intro, 2 outro (ends the
// mode), 3 idle at level v183ec, 4 rising, 5 falling. v183e8 is the target level (-1..6).
// FUNCTION: TBL6MAIN 0x1000bdf0
void Fn1000bdf0()
{
    SetFlag(1);
    g_ts.v18720 = 0;
    Fn10001870();
    g_ts.flag32c = 0;
    Fn100061c0();
    g_api->Fn148(0);
    g_ts.v183fc = 99999;
    g_ts.v183f8 = 0;
    g_ts.v183e4 = 0;
    g_ts.v183f0 = 0;
    g_ts.v183e8 = 0;
    g_ts.v183ec = 0;
    g_ts.v183f4 = -1;
    g_ts.v183dc = 0;
    g_ts.v183e0 = 1;
    g_ts.snd3d8 = g_api->LoadSound("KissTower.tba");
    g_api->Fn154(g_15958, 1);
    for (int i = 0; g_15964[i] > 0; i++)
        g_api->Fn17c(g_15964[i], false);
    g_api->Fn3c(0x3c, -1);
    g_api->PlaySound13c(g_172c0[g_api->Rand(3)], 0, -1);
    g_obj->v4c(2, 0x4ea3, 0x4ea4, 0, 0x4f60, 0, 0, 0);
    g_api->Fn148(4002);
}

// FUNCTION: TBL6MAIN 0x1000bf20
void Fn1000bf20()
{
    if (TestFlag(1)) {
        ClearFlag(1);
        Fn10001870();
        if (g_ts.v18720 >= g_159c4[g_ts.obj338[0x54 / 4]] || g_ts.v183dc)
            HitTarget(5);
        CycleBlink34c(1);
        g_api->Fn38(0x3c, -1);
        g_api->FreeSound(&g_ts.snd3d8, 2);
        g_api->Fn154(g_15958, 0);
        g_obj->v60();
        Do148();
        Fn1000bd10();
        for (int i = 0; g_15964[i] > 0; i++)
            g_api->Fn17c(g_15964[i], true);
        Fn10001890();
    }
}

// Kiss tower drop: send the tower all the way down.
// FUNCTION: TBL6MAIN 0x1000bff0
void Fn1000bff0()
{
    if (TestFlag(1) && g_ts.v183e0 != 2) {
        g_ts.v183f0 = 0;
        g_ts.v183e8 = -1;
        g_ts.v183e0 = 5;
        g_api->Fn130(0xd43, 0, 100, 0, 0, -1);
        Fn1000bd10();
    }
}

// Kiss tower hit: raise the target level (max 6), score (25 + 5 * level) * 1000.
// FUNCTION: TBL6MAIN 0x1000c050
void Fn1000c050()
{
    if (!TestFlag(1) || g_ts.v183dc || g_ts.v183e8 < 0)
        return;
    g_ts.v183e4++;
    Fn1000bd10();
    if (g_ts.v183e8 > g_ts.v183ec)
        return;
    if (g_ts.v183e0 == 3) {
        g_ts.v183f0 = 0;
        g_ts.v183fc = 0;
    }
    if (++g_ts.v183e8 > 6)
        g_ts.v183e8 = 6;
    switch (g_ts.v183e8) {
    case 0:
    case 1:
    case 2:
    case 4:
        g_api->PlaySound13c(0x20, 0, -1);
        break;
    case 3:
        g_api->PlaySound13c(0x48, 0, -1);
        break;
    case 5:
        g_api->PlaySound13c(0x52, 0, -1);
        break;
    }
    int score = (g_ts.v183e8 * 5 + 25) * 1000;
    g_api->AddScore(score);
    g_api->Fn130(0xd42, 0, 100, 0, 0, -1);
    g_ts.v18720++;
    if (g_ts.v183e8 < 6)
        g_obj->v48(4, 0x4ea6, 0, 0x4e3e, score, 0, 0, 2, 0, 0, 0x48);
}

extern const int g_15a88[]; // 0x10015a88 first collision id of each bumper car [4] (5 ids each)

// Animation frame range: frames start .. start + count - 1.

struct Span { int start, count; };
extern Span g_158f8[];  // 0x100158f8 kiss tower idle frame spans, by level
extern Span g_15928[];  // 0x10015928 kiss tower frame spans

// Kiss tower per-frame: step the tower animation (one frame every 3..6 updates) and draw
// frame v183f4 through SetDigit on the KissTower.tba object.
// FUNCTION: TBL6MAIN 0x1000c1a0
void Fn1000c1a0()
{
    if (!TestFlag(1)) {
        if (g_ts.v183f4 >= 0) {
            g_api->Fn88(3);
            g_api->SetDigit(g_ts.snd3d8, 1, 0xf8, 0x10, 0x1ba, 0, 0);
            g_ts.v183f4 = -1;
        }
        return;
    }
    if (g_ts.v183f4 >= 0)
        g_api->SetDigit(g_ts.snd3d8, 1, 0xf8, 0x10, 0x1ba, 0, 0);
    g_api->Fn88(3);
    switch (g_ts.v183e0) {
    case 1:
        if (++g_ts.v183fc > 4) {
            g_ts.v183fc = 0;
            g_ts.v183f4 = g_ts.v183f0++ + g_15928[0].start;
            if (g_ts.v183f0 >= g_15928[0].count) {
                g_ts.v183f0 = 0;
                g_ts.v183e0 = 3;
            }
        }
        break;
    case 2:
        if (++g_ts.v183fc > 4) {
            g_ts.v183fc = 0;
            g_ts.v183f4 = g_15928[0].count - g_ts.v183f0 + g_15928[0].start - 1;
            g_ts.v183f0++;
            if (g_ts.v183f0 >= g_15928[0].count)
                Fn1000bf20();
        }
        break;
    case 3: {
        int ec = g_ts.v183ec;
        if (++g_ts.v183fc > 2) {
            Span* s = &g_158f8[ec];
            g_ts.v183fc = 0;
            g_ts.v183f4 = s->start + g_ts.v183f0++;
            g_ts.v183f0 %= s->count;
        }
        if (g_ts.v183f0 == 0) {
            if (g_ts.v183e8 < ec) {
                g_ts.v183e0 = ec <= 0 ? 2 : 5;
            } else if (g_ts.v183e8 > ec) {
                g_ts.v183e0 = 4;
                if (ec >= 5) {
                    g_ts.v183ec = 5;
                    g_ts.v183e0 = 5;
                    g_ts.v183dc = 1;
                    g_ts.v183e8 = -1;
                    g_api->Fn130(0xd44, 0, 100, 0, 0, -1);
                    g_api->AddScore(100000);
                    g_api->PlaySound13c(g_api->Rand(2) ? 0x1c : 0x21, 0, -1);
                    g_obj->v48(4, 0x4ea5, 0, 0x4e3e, 100000, 0, 0, 2, 0, 0, 0x48);
                    Fn1000bd10();
                }
            }
        }
        break;
    }
    case 4:
        if (++g_ts.v183fc > 5) {
            g_ts.v183fc = 0;
            Span* s = &g_15928[g_ts.v183ec + 1];
            g_ts.v183f4 = s->start + g_ts.v183f0;
            g_ts.v183f0++;
            if (g_ts.v183f0 >= s->count) {
                g_ts.v183f0 = 0;
                g_ts.v183ec++;
                if (g_ts.v183e8 == g_ts.v183ec)
                    g_ts.v183e0 = 3;
            }
        }
        break;
    case 5:
        if (++g_ts.v183fc > (g_ts.v183e8 >= 0 ? 5 : 2)) {
            g_ts.v183fc = 0;
            Span* s = &g_15928[g_ts.v183ec];
            g_ts.v183f4 = s->count - g_ts.v183f0 + s->start - 1;
            g_ts.v183f0++;
            if (g_ts.v183f0 >= s->count) {
                g_ts.v183f0 = 0;
                if (--g_ts.v183ec < 0)
                    g_ts.v183ec = 0;
                if (g_ts.v183e8 >= g_ts.v183ec)
                    g_ts.v183e0 = 3;
                if (g_ts.v183e8 < 0 && g_ts.v183ec == 0)
                    g_ts.v183e0 = 2;
            }
        }
        break;
    }
    if (g_ts.v183f4 < g_15928[0].start)
        g_api->SetDigit(g_ts.snd3d8, 1, 0, 0, 0x1ba, 0, 0);
    g_api->SetDigit(g_ts.snd3d8, 1, g_ts.v183f4, 0, 0x1b9, 0, 0);
}

// Bumper car hit: each of the 4 cars owns 5 consecutive collision ids.
// FUNCTION: TBL6MAIN 0x1000c590
extern "C" void Collide_Kickbcar(PBBall* ball)
{
    for (int i = 0; i < 4; i++) {
        if (ball->id6c >= g_15a88[i] && ball->id6c < g_15a88[i] + 5) {
            Fn1000cbe0(i);
            return;
        }
    }
}

// Bumper cars over (time up, or all cars done): state 1 -> 2.
// FUNCTION: TBL6MAIN 0x1000c5d0
void Fn1000c5d0()
{
    if (g_ts.v18404 == 1)
        g_ts.v18404 = 2;
}

extern const int g_15a98[]; // 0x10015a98 id list
extern const int g_159d8[]; // 0x100159d8 >0-terminated id list

// Bumper cars (flag 2) start, 45.9 s timer. Per car: v18408 state, v18418 anim index,
// v18438 frame, v18428 frame-delay counter, v18448 colour / hit level 0..5.
// FUNCTION: TBL6MAIN 0x1000c5f0
void Fn1000c5f0()
{
    SetFlag(2);
    g_ts.v18724 = 0;
    Fn10001870();
    g_ts.flag32c = 0;
    Fn100061c0();
    g_api->Fn148(0);
    g_ts.snd400 = g_api->LoadSound("BumperCars.tba");
    g_api->Fn154(g_15a98, 1);
    g_api->PlaySound13c(0x29, 0, -1);
    g_obj->v90(0, 0, 0, 0);
    g_obj->v4c(3, 0x4ea7, 0, 0, 0x4f51, 0, 0, 0);
    g_ts.v18458 = 0;
    g_ts.v18404 = 1;
    g_ts.v1845c = 0;
    g_ts.v18408[3] = 0;
    g_ts.v18408[2] = 0;
    g_ts.v18408[1] = 0;
    g_ts.v18408[0] = 0;
    g_ts.v18438[3] = -1;
    g_ts.v18438[2] = -1;
    g_ts.v18438[1] = -1;
    g_ts.v18438[0] = -1;
    g_ts.v18418[3] = -1;
    g_ts.v18418[2] = -1;
    g_ts.v18418[1] = -1;
    g_ts.v18418[0] = -1;
    g_ts.v18428[3] = -1;
    g_ts.v18428[2] = -1;
    g_ts.v18428[1] = -1;
    g_ts.v18428[0] = -1;
    g_ts.v18448[3] = 0;
    g_ts.v18448[2] = 0;
    g_ts.v18448[1] = 0;
    g_ts.v18448[0] = 0;
    g_ts.t18460 = 0;
    Fn1000ce60();
    for (int i = 0; g_159d8[i] > 0; i++)
        g_api->Fn17c(g_159d8[i], false);
    g_ts.v18458 = g_api->CreateTimer(45.900001525878906f, Fn1000c7d0);
    g_obj->v90(0, 0, 0, 0);
    g_obj->v78(g_ts.v18458);
    g_obj->v7c(1);
    g_obj->v80(0);
    g_api->Fn148(4012);
}

// FUNCTION: TBL6MAIN 0x1000c7d0
void Fn1000c7d0()
{
    g_ts.v18458 = 0;
    g_api->PlaySound13c(0x2c, 0, -1);
    g_api->Fn130(0xd79, 0, 100, 0, 0, -1);
    Fn1000c5d0();
}

extern const int g_15abc[]; // 0x10015abc bumper cars needed, by difficulty

// FUNCTION: TBL6MAIN 0x1000c810
void Fn1000c810()
{
    if (TestFlag(2)) {
        ClearFlag(2);
        Fn10001870();
        g_obj->v60();
        g_obj->v7c(0);
        g_obj->v78(-1);
        if (g_ts.v18724 >= g_15abc[g_ts.obj338[0x54 / 4]] || g_ts.v1845c)
            HitTarget(6);
        CycleBlink34c(1);
        g_api->FreeSound(&g_ts.snd400, 2);
        g_api->Fn154(g_15a98, 0);
        Fn1000ce60();
        for (int i = 0; g_159d8[i] > 0; i++)
            g_api->Fn17c(g_159d8[i], true);
        Fn10001890();
        Do148();
    }
}

extern const int g_15a38[4][5]; // 0x10015a38 bumper car colours

// Bumper cars per-frame. Car states: 0/1 intro animation, 7..11 waiting, 12..16 hit animation
// (back to 7..11), 2..6 exit animation once v18404 == 2, 17 gone. All cars at 11 = success (v1845c).
// FUNCTION: TBL6MAIN 0x1000c8f0
void Fn1000c8f0()
{
    int i;
    if (!TestFlag(2)) {
        for (i = 0; i < 4; i++) {
            int fr = g_ts.v18438[i];
            if (fr >= 0 && g_ts.v18418[i] >= 0) {
                g_api->SetDigit(g_ts.snd400, g_ts.v18418[i], fr, 0x10, -1, 0, 0);
                g_ts.v18408[i] = 0;
                g_ts.v18438[i] = -1;
                g_ts.v18418[i] = -1;
            }
        }
        return;
    }
    bool busy = false;
    g_obj->v90(g_ts.v18448[0], g_ts.v18448[1], g_ts.v18448[2], g_ts.v18448[3]);
    for (i = 0; i < 4; i++) {
        // The two references are what bases the loop pointer on v18438 (esi) as in the original.
        int& state = g_ts.v18408[i];
        int& frame = g_ts.v18438[i];
        int fr = frame;
        int st = state;
        int dg = g_ts.v18418[i];
        if (fr >= 0 && dg > 0)
            g_api->SetDigit(g_ts.snd400, dg, fr, 0x10, -1, 0, 0);
        switch (state) {
        case 0:
            st = 1;
            dg = i * 10 + 6;
            fr = 0;
            break;
        case 1:
            if (g_ts.v18428[i]++ >= 8) {
                g_ts.v18428[i] = 0;
                if (fr++ >= 4) {
                    st = 7;
                    dg = i * 10 + 1;
                    fr = 0;
                }
            }
            break;
        case 7: case 8: case 9: case 10: case 11:
            if (g_ts.v18404 == 2) {
                int d = state - 7;
                st = d + 2;
                dg = i * 10 + d + 6;
                state = st;
                g_ts.v18418[i] = dg;
                fr = d ? 1 : 4;
                frame = fr;
            } else {
                fr = 0;
                frame = fr;
            }
            break;
        case 12: case 13: case 14: case 15: case 16:
            if (g_ts.v18428[i]++ > 2) {
                g_ts.v18428[i] = 0;
                if (fr++ >= 0x16) {
                    st = ClampInt(state - 4, 7, 11);
                    dg = i * 10 + st - 6;
                    fr = 0;
                }
            }
            break;
        case 2: case 3: case 4: case 5: case 6:
            if (g_ts.v18428[i]++ > 6) {
                g_ts.v18428[i] = 0;
                if (fr-- < 0)
                    st = 17;
            }
            break;
        case 17:
            g_ts.v18418[i] = -1;
            dg = -1;
            fr = -1;
            frame = fr;
            break;
        }
        state = st;
        frame = fr;
        g_ts.v18418[i] = dg;
        if (frame >= 0 && dg > 0)
            g_api->SetDigit(g_ts.snd400, dg, frame, 0x20, g_15a38[i][g_ts.v18448[i]], 0, 0);
        if (state != 17)
            busy = true;
    }
    if (g_ts.v18404 == 2) {
        if (busy)
            return;
        Fn1000c810();
    }
    if (g_ts.v18404 == 1) {
        bool all = true;
        for (i = 0; i < 4; i++) {
            if (g_ts.v18408[i] != 11)
                all = false;
        }
        if (all) {
            g_api->PlaySound13c(0x39, 0, -1);
            g_api->Fn130(0xcf6, 0, 100, 0, 0, -1);
            Fn1000c5d0();
            g_ts.v1845c = 1;
        }
    }
}

// Bumper car `car` hit while waiting: 10000..50000 by state, starts its hit animation.
// DECOMP: the original's switch default (state changed under GetTime) goes straight to the exit
// with no -1 ever stored: an `if (st < 0) return;` the compiler threads into the dispatch.
// FUNCTION: TBL6MAIN 0x1000cbe0
void Fn1000cbe0(int car)
{
    if (TestFlag(2) && g_ts.v18404 != 2) {
        int& state = g_ts.v18408[car];
        int* frame = &g_ts.v18438[car];
        if (state >= 7 && state <= 11) {
            g_api->GetTime();
            g_ts.v18724++;
            int st = -1;
            switch (state) {
            case 7:
                g_api->AddScore(10000);
                g_api->Fn130(0xcee, 0, 100, 0, 0, -1);
                st = 12;
                g_ts.v18448[car] = 1;
                break;
            case 8:
                g_api->AddScore(20000);
                g_api->Fn130(0xcee, 0, 100, 0, 0, -1);
                st = 13;
                g_ts.v18448[car] = 2;
                break;
            case 9:
                g_api->AddScore(30000);
                g_api->Fn130(0xcee, 0, 100, 0, 0, -1);
                st = 14;
                g_ts.v18448[car] = 3;
                break;
            case 10:
                g_api->AddScore(40000);
                g_api->Fn130(0xcee, 0, 100, 0, 0, -1);
                st = 15;
                g_ts.v18448[car] = 4;
                break;
            case 11:
                if (g_ts.v18448[car] == 4) {
                    g_api->AddScore(50000);
                    g_api->Fn130(0xcee, 0, 100, 0, 0, -1);
                    st = 16;
                    g_ts.v18448[car] = 5;
                    break;
                }
                g_api->AddScore(10000);
                g_api->Fn130(0xd42, 0, 100, 0, 0, -1);
                g_ts.v18448[car] = 5;
                return;
            }
            if (st < 0)
                return;
            float t = g_api->GetTime();
            if (g_ts.t18460 + 2.5 < t) {
                g_ts.t18460 = t;
                g_api->PlaySound13c(g_api->Rand(2) ? 0x2a : 0x2b, 0, -1);
            }
            if (st >= 0) {
                state = st;
                g_ts.v18418[car] = st - 11 + car * 10;
                *frame = 0;
            }
        }
    }
}

// Bumper car lamps 0x59..0x6c: light each car's current colour.
// FUNCTION: TBL6MAIN 0x1000ce60
void Fn1000ce60()
{
    for (int i = 0x59; i <= 0x6c; i++)
        g_api->Fn38(i, -1);
    if (TestFlag(2) && g_ts.v18404 != 2) {
        for (int c = 0; c < 4; c++) {
            int id = g_ts.v18448[c] + g_15a88[c];
            g_api->Fn3c(id, -1);
            char* obj = g_api->GetObj10(id);
            *(float*)(obj + 0x38) = 0.6f;
            *(float*)(obj + 0x3c) = 0.3f;
        }
    }
}

// FUNCTION: TBL6MAIN 0x1000cee0
extern "C" void Collide_Falcon_Flat_Rollover_Target(PBBall* ball)
{
    Fn1000d370(ball);
}

extern const int g_15cc0[]; // 0x10015cc0 id list
extern const int g_15cd0[]; // 0x10015cd0 id list (hard)
extern const int g_15ad0[]; // 0x10015ad0 >0-terminated id list

// Falcon (flag 5) start, Falcon.tba. v1846c stage: 0 intro, 1 outro, 2 wind-up, 3 live.
// The extra id list g_15cd0 is used when obj338[0x14c / 4] >= 90.
// FUNCTION: TBL6MAIN 0x1000cef0
void Fn1000cef0()
{
    SetFlag(5);
    g_ts.v18730 = 0;
    Fn10001870();
    g_ts.flag32c = 0;
    Fn100061c0();
    g_api->Fn148(0);
    g_api->Fn154(g_15cc0, 1);
    if (g_ts.obj338[0x14c / 4] >= 0x5a)
        g_api->Fn154(g_15cd0, 1);
    g_ts.snd468 = g_api->LoadSound("Falcon.tba");
    g_ts.v1846c = 0;
    g_ts.v18470 = 0;
    g_ts.v18474 = 0;
    g_ts.v18478 = 0;
    g_ts.v1847c = 0;
    g_ts.v18498 = 0;
    memset(g_ts.v18480, 0, sizeof(g_ts.v18480));
    g_api->Fn54();
    Fn10004350(1, 1.0f, true);
    g_api->Fn58(0, 0, 2);
    g_api->Fn58(0, 0, 3);
    StartTimer340((float)(g_ts.obj338[0x40 / 4] + 5));
    g_api->PlaySound13c(0x35, 0, -1);
    g_api->PlaySound13c(0x36, 0, -1);
    g_obj->v4c(2, 0x4eae, 0x4eaf, 0, 0x4f52, 0, 0, 0);
    for (int i = 0; g_15ad0[i] > 0; i++)
        g_api->Fn17c(g_15ad0[i], false);
    g_api->Fn3c(0x3d, -1);
    g_api->Fn3c(0x3e, -1);
    g_api->Fnc4();
    Fn1000d1e0();
    g_api->Fn148(4003);
}

extern const int g_15ce0[]; // 0x10015ce0 falcon hits needed, by difficulty
extern float g_172d0[4];    // 0x100172d0 light position {1280, 17000, 380}
extern float g_172e0[4];    // 0x100172e0 light params {1, 20, 0}

// Falcon end; the goal is g_15ce0 hits by difficulty.
// FUNCTION: TBL6MAIN 0x1000d0c0
void Fn1000d0c0()
{
    if (TestFlag(5)) {
        ClearFlag(5);
        Fn10001870();
        g_obj->v60();
        g_api->Fnc8();
        if (g_ts.v18730 >= g_15ce0[g_ts.obj338[0x54 / 4]])
            HitTarget(9);
        CycleBlink34c(1);
        g_api->Fn38(0x3d, -1);
        g_api->Fn38(0x3e, -1);
        g_api->Fn154(g_15cc0, 0);
        if (g_ts.obj338[0x14c / 4] >= 0x5a)
            g_api->Fn154(g_15cd0, 1);
        g_api->FreeSound(&g_ts.snd468, 2);
        Fn1000d1e0();
        Do148();
        for (int i = 0; g_15ad0[i] > 0; i++)
            g_api->Fn17c(g_15ad0[i], true);
        Fn10001890();
        g_api->Fn58(g_172d0, g_172e0, 0);
    }
}

extern const int g_15cf4[]; // 0x10015cf4 falcon timer seconds, by difficulty

// Falcon: restart the idle timer (seconds by difficulty).
// FUNCTION: TBL6MAIN 0x1000d1e0
void Fn1000d1e0()
{
    if (g_ts.v18470 != 0)
        g_api->KillTimer(g_ts.v18470);
    g_ts.v18470 = 0;
    if (TestFlag(5))
    {
        int secs = g_15cf4[g_ts.obj338[0x54 / 4]];
        g_ts.v18470 = g_api->CreateTimer((float)secs, Fn1000d250);
    }
}

// Falcon idle timeout: clear one caught target (v18480).
// FUNCTION: TBL6MAIN 0x1000d250
void Fn1000d250()
{
    g_ts.v18470 = 0;
    if (TestFlag(5) && g_ts.v1846c == 3 && g_ts.v18498 == 0) {
        Fn1000d1e0();
        for (int i = 0; i < 3; i++) {
            int* p = &g_ts.v18480[i];
            if (*p != 0) {
                g_api->Fn130(0xd68, 0, 100, 0, 0, -1);
                g_api->PlaySound13c(0x3a, 0, -1);
                g_api->Fn58(g_172d0, g_172e0, *p & 7);
                *p = 0;
                return;
            }
        }
    }
}

// Falcon: start the outro (stage 1).
// FUNCTION: TBL6MAIN 0x1000d2f0
void Fn1000d2f0()
{
    if (TestFlag(5) && g_ts.v18498 == 0 && g_ts.v1846c != 1) {
        g_ts.v1846c = 1;
        g_ts.v18498 = 1;
        g_ts.v18478 = 0;
        g_ts.v18474 = 0;
        g_api->Fn130(0xd43, 0, 100, 0, 0, -1);
        g_api->Fn58(g_172d0, g_172e0, 0);
    }
}

extern const int g_15b30[]; // 0x10015b30 falcon target id by stage (0 = any)

// Falcon rollover hit (target number in ball->v7c). (&v1847c)[id] is v18480[id - 1].
// The wanted target pays 200000, any target 100000 when none is wanted (g_15b30 0);
// a wrong target pays 25000 and bounces the ball back down.
// DECOMP: a `hit` flag set in each arm and tested after the chain (not a return in the wrong arm)
// makes the cross-jump keep the first arm's copy of the shared v54 tail, as in the original.
// FUNCTION: TBL6MAIN 0x1000d370
void Fn1000d370(PBBall* ball)
{
    if (TestFlag(5) && g_ts.v18498 == 0) {
        Fn1000d1e0();
        if (g_ts.v1846c == 3) {
            int want = g_15b30[g_ts.v18474];
            int id = ball->v7c;
            bool hit;
            if (want == 0) {
                (&g_ts.v1847c)[id] = id;
                g_ts.v18730++;
                g_api->Fn130(0xd73, 0, 100, 0, 0, -1);
                g_api->AddScore(100000);
                g_obj->v54(4, 0x4e3e, 100000, 2, 0x12);
                hit = true;
            } else if (want == id) {
                (&g_ts.v1847c)[id] = id;
                g_ts.v18730++;
                g_api->Fn130(0xd73, 0, 100, 0, 0, -1);
                g_api->AddScore(200000);
                g_obj->v54(4, 0x4e3e, 200000, 2, 0x12);
                hit = true;
            } else {
                g_api->Fn130(0xd73, 0, 100, 0, 0, -1);
                g_api->AddScore(25000);
                g_obj->v54(4, 0x4e3e, 25000, 2, 0x12);
                float vx = ball->vx * 0.3333333432674408f;
                float vy = ball->vy * 0.25f;
                if (vy > 0.0f)
                    vy *= -1.0f;
                g_api->SetVelocity(ball, vx, vy, 0);
                hit = false;
            }
            if (!hit)
                return;
            g_api->Fn48(ball);
            int n = 0;
            for (int i = 0; i < 3; i++)
                n += g_ts.v18480[i] != 0;
            if (n == 1)
                g_api->PlaySound13c(0x37, 0, -1);
            else if (g_api->NumBalls() == 0)
                g_api->PlaySound13c(0x39, 0, -1);
            else
                g_api->PlaySound13c(0x38, 0, -1);
        }
    }
}

// Screen rectangle handed to TblApi::Fn12c.
// DECOMP: user-declared empty dtor: the original keeps an EH state for it.
struct TblRect {
    int a, b, c, d;
    TblRect(int a_, int b_, int c_, int d_) { a = a_; b = b_; c = c_; d = d_; }
    ~TblRect() {}
};

// Falcon per-frame: animate the falcon by stage (SetDigit on Falcon.tba), random sounds when
// obj338[0x14c / 4] >= 90. When the last ball drains in stage 3, three caught lights pay 500000.
// FUNCTION: TBL6MAIN 0x1000d580
void Fn1000d580()
{
    if (g_ts.v1847c) {
        TblRect r(0x183, 9, 0x13f, 0x17a);
        g_api->Fn12c(&r);
        g_api->Fn88(3);
        g_ts.v1847c = 0;
    }
    if (!TestFlag(5))
        return;
    if (g_ts.obj338[0x14c / 4] >= 0x5a && g_api->Rand(20) == 1 && !g_api->Fn140()
        && !g_api->Fn138(0xd6a) && !g_api->Fn138(0xd6b) && !g_api->Fn138(0xd72))
        g_api->Fn130(g_api->Rand(3) + 0xd6a, 0, 100, 0, 0, -1);
    g_ts.v1847c = 1;
    switch (g_ts.v1846c) {
    case 0:
        g_api->SetDigit(g_ts.snd468, 2, g_ts.v18474, 0, 0x1ba, 0, 0);
        if (++g_ts.v18478 > 6) {
            g_ts.v18478 = 0;
            if (++g_ts.v18474 >= 5) {
                g_ts.v1846c = 2;
                g_ts.v18474 = 0;
            }
        }
        break;
    case 1:
        g_api->SetDigit(g_ts.snd468, 8, 4 - g_ts.v18474, 0, 0x1ba, 0, 0);
        if (++g_ts.v18478 > 6) {
            g_ts.v18478 = 0;
            if (++g_ts.v18474 >= 5) {
                Fn1000d0c0();
                return;
            }
        }
        break;
    case 2: {
        int t = 2;
        int n = 0x32;
        if (GetPlayer144() == 8) {
            t = 3;
            n = 0x22;
        }
        g_api->SetDigit(g_ts.snd468, 1, 0, 0, 0x1ba, 0, 0);
        g_api->SetDigit(g_ts.snd468, 3, g_ts.v18474, 0, 0x1b9, 0, 0);
        if (++g_ts.v18478 > t) {
            g_ts.v18478 = 0;
            if (++g_ts.v18474 >= n) {
                g_ts.v1846c = 3;
                g_ts.v18474 = 0;
                Fn1000d1e0();
                return;
            }
        }
        break;
    }
    case 3: {
        int f = g_ts.v18474;
        if (GetPlayer144() == 8)
            f /= 2;
        g_api->SetDigit(g_ts.snd468, 1, 0, 0, 0x1ba, 0, 0);
        g_api->SetDigit(g_ts.snd468, 4, f, 0, 0x1b9, 0, 0);
        int k = g_15b30[g_ts.v18474]; // wanted target this frame
        g_api->SetDigit(g_ts.snd468, 1, k + 1, 0, 0x1b8, 0, 0);
        g_api->SetDigit(g_ts.snd468, 1, k + 5, 0, 0x1b8, 0, 0);
        int i;
        for (i = 0; i < 3; i++) {
            if (g_ts.v18480[i])
                g_api->SetDigit(g_ts.snd468, i + 5, f, 0, 0x1b7, 0, 0);
        }
        if (++g_ts.v18478 > 1) {
            g_ts.v18478 = 0;
            if (++g_ts.v18474 >= 100)
                g_ts.v18474 = 0;
        }
        if (g_api->NumBalls() == 0 && !g_api->Fn50() && g_ts.v18498 == 0) {
            int n = 0;
            for (i = 0; i < 3; i++)
                n += g_ts.v18480[i] != 0;
            g_ts.v18498 = 99999;
            if (n >= 3) {
                g_api->Fn130(0xd69, 0, 100, 0, 0, -1);
                g_api->AddScore(500000);
                g_obj->v54(4, 0x4e3e, 500000, 3, 0x12);
            } else {
                g_api->Fn130(0xd69, 0, 100, 0, 0, -1);
            }
        }
        if (g_ts.v18498 != 0) {
            if (++g_ts.v18498 > 100 && g_ts.v18474 == 1) {
                g_ts.v1846c = 1;
                g_ts.v18474 = 0;
            }
        }
        break;
    }
    }
}
