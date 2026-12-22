// pblight.cpp (name unknown): playfield light table, 0x00417680-0x00417e90.
// Split out of the pbdraw.cpp address range; see docs/agents/pbdraw.md.
//
// Up to 80 lamps, each drawn from the shared light anim (g_anim47bb7c). A lamp owns `frames`
// off/on frame pairs ("banks") laid out back to back: frame = baseFrame + bank*2 + on.
// Lamps can be steady on/off, blink (optionally for a fixed time, then settle on endState, with
// a callback that may change the period each toggle), or be hidden. The "attract" sweep
// suspends normal lamp state and runs a timed wave across the table, then restores it.
// All times are g_curTime milliseconds.
#include <string.h>
#include "pinball/pbdraw.h"
#include "pinball/pbdraw_light.h"

PBLight g_nullLight;    // 0x00479b80  zeroed dummy for out-of-range indices
PBLightState g_lt;      // 0x00479ba0  whole light table, cleared with one memset by Reset

// FUNCTION: PINBALL 0x00417680
void __fastcall PBLight_Init()
{
    PBLight_Reset(80);
}

// Never returns NULL: a bad index gets a freshly zeroed dummy lamp.
// FUNCTION: PINBALL 0x00417690
PBLight* __fastcall PBLight_Get(int i)
{
    if (i >= 0 && i < 80 && i < g_lt.count)
        return &g_lt.lights[i];
    memset(&g_nullLight, 0, sizeof(g_nullLight));
    return &g_nullLight;
}

// FUNCTION: PINBALL 0x004176d0
void __fastcall PBLight_Draw(PBLight* l)
{
    if (!g_lightsDisabled)
        PBDraw_Frame((unsigned char)l->on + l->bank * 2 + l->baseFrame, g_anim47bb7c, 0xa4, 0, 0, 0);
}

// Draws the lamp in an explicit state (0 = off frame, 1 = on frame) without changing l->on.
// FUNCTION: PINBALL 0x00417710
void __fastcall PBLight_DrawState(PBLight* l, unsigned char state)
{
    if (!g_lightsDisabled)
        PBDraw_Frame(l->baseFrame + l->bank * 2 + state, g_anim47bb7c, 0xa4, 0, 0, 0);
}

// Pushes every running blink time forward by dt ms (used when the game resumes from a pause).
// FUNCTION: PINBALL 0x00417750
void __fastcall PBLight_Shift(int dt)
{
    for (int i = 0; i < g_lt.count; i++) {
        PBLight* l = PBLight_Get(i);
        if (l->nextTime) {
            l->nextTime += dt;
            if (l->endTime)
                l->endTime += dt;
        }
    }
}

// Per-frame lamp update: toggles blinking lamps when due, or during the attract sweep redraws
// one lamp in eight per frame (staggered by index) from its position-based delay.
// FUNCTION: PINBALL 0x00417790
void __fastcall PBLight_Update()
{
    int now = g_curTime;
    g_lt.tick++;
    for (int i = 0; i < g_lt.count; i++) {
        PBLight* l = PBLight_Get(i);
        if (!g_lt.attract) {
            if (l->blinking && !l->hidden && l->nextTime < now) {
                if (l->endTime && l->endTime < now) {
                    l->blinking = 0;
                    PBLight_DrawState(l, l->endState);
                    l->on = l->endState;
                } else {
                    l->on = !l->on;
                    if (l->cb)
                        l->period = l->cb(l);
                    l->nextTime = l->period + now;
                    PBLight_Draw(l);
                }
            }
        } else if (((g_lt.tick + i) & 7) == 0) {
            int v;
            char state;
            if (g_lt.attractTime - g_curTime < 1000) {   // last second of the sweep
                v = (g_lt.attractDelay[i] / 10 - g_curTime / 35) & 0xf;
                state = (char)7 > v;
            } else {
                v = (g_curTime / -20 - g_lt.attractDelay[i] / 10) & 0x1f;
                state = (char)13 > v;
            }
            if (state != l->attract) {
                l->attract = state;
                PBLight_DrawState(l, state);
            }
        }
    }
}

// Table API +0x158: is lamp i lit.
// FUNCTION: PINBALL 0x00417900
char __fastcall PBLight_IsOn(int i)
{
    return PBLight_Get(i)->on;
}

// from..to inclusive (to < 0 means just `from`), clipped to the lamp count. Same for Off/Show/DrawRange.
// FUNCTION: PINBALL 0x00417910
void __fastcall PBLight_On(int from, int to)
{
    if (from < 0)
        return;
    if (to < 0)
        to = from;
    if (to >= g_lt.count)
        to = g_lt.count - 1;
    for (int i = from; i <= to; i++) {
        PBLight* l = PBLight_Get(i);
        if (!l->on) {
            l->on = 1;
            if (!l->hidden)
                PBLight_Draw(l);
        }
    }
}

// FUNCTION: PINBALL 0x00417960
void __fastcall PBLight_Off(int from, int to)
{
    if (from < 0)
        return;
    if (to < 0)
        to = from;
    if (to >= g_lt.count)
        to = g_lt.count - 1;
    for (int i = from; i <= to; i++) {
        PBLight* l = PBLight_Get(i);
        l->blinking = 0;
        if (l->on) {
            l->on = 0;
            if (!l->hidden)
                PBLight_Draw(l);
        }
    }
}

// Starts blinking with `period` ms per toggle; after `duration` ms (0 = forever) it stops in
// endState. cb, if set, returns the next period on every toggle.
// FUNCTION: PINBALL 0x004179b0
void __fastcall PBLight_Blink(int i, int period, int duration, char endState, PBLightCallback cb)
{
    PBLight* l = PBLight_Get(i);
    l->blinking = 1;
    l->on = 1;
    l->nextTime = g_curTime + period;
    l->period = period;
    l->endState = endState;
    l->cb = cb;
    if (duration)
        l->endTime = g_curTime + duration;
    else
        l->endTime = 0;
    if (!l->hidden)
        PBLight_Draw(l);
}

// FUNCTION: PINBALL 0x00417a10
char __fastcall PBLight_IsBlinking(int i)
{
    return PBLight_Get(i)->blinking;
}

// FUNCTION: PINBALL 0x00417a20
void __fastcall PBLight_Stop(int i)
{
    PBLight* l = PBLight_Get(i);
    l->blinking = 0;
    l->on = 0;
    l->period = 0;
    l->nextTime = 0;
    l->endTime = 0;
    l->endState = 0;
    l->cb = 0;
    if (!l->hidden)
        PBLight_Draw(l);
}

// FUNCTION: PINBALL 0x00417a50
void __fastcall PBLight_Show(int from, int to)
{
    if (from < 0)
        return;
    if (to < 0)
        to = from;
    if (to >= g_lt.count)
        to = g_lt.count - 1;
    for (int i = from; i <= to; i++) {
        PBLight* l = PBLight_Get(i);
        l->hidden = 0;
        PBLight_Draw(l);
    }
}

// Recomputes each lamp's first frame in the light anim from the per-lamp bank counts.
// FUNCTION: PINBALL 0x00417a90
void __fastcall PBLight_Layout()
{
    int frame = 0;
    for (int i = 0; i < g_lt.count; i++) {
        PBLight* l = PBLight_Get(i);
        l->baseFrame = frame;
        frame += l->frames * 2;
    }
}

// FUNCTION: PINBALL 0x00417ac0
void __fastcall PBLight_SetVisible(int i, bool show)
{
    PBLight* l = PBLight_Get(i);
    if (show) {
        l->hidden = 0;
        PBLight_Draw(l);
    } else {
        PBLight_DrawState(l, 0);
        l->hidden = 1;
    }
}

// FUNCTION: PINBALL 0x00417af0
void __fastcall PBLight_SetFrames(int i, int n)
{
    PBLight_Get(i)->frames = n;
    PBLight_Layout();
}

// FUNCTION: PINBALL 0x00417b10
void __fastcall PBLight_SetBank(int i, int bank)
{
    PBLight* l = PBLight_Get(i);
    l->bank = bank;
    PBLight_Draw(l);
}

// FUNCTION: PINBALL 0x00417b30
int __fastcall PBLight_GetBank(int i)
{
    return PBLight_Get(i)->bank;
}

// FUNCTION: PINBALL 0x00417b40
void __fastcall PBLight_DrawRange(int from, int to, char state)
{
    if (from < 0)
        return;
    if (to < 0)
        to = from;
    if (to >= g_lt.count)
        to = g_lt.count - 1;
    for (int i = from; i <= to; i++) {
        PBLight* l = PBLight_Get(i);
        if (!l->hidden)
            PBLight_DrawState(l, state);
    }
}

// Draws every lamp off and hides it (lamp state is kept); also cancels a running attract sweep.
// suspended: 1 = by this call, 2 = by an attract sweep.
// FUNCTION: PINBALL 0x00417b90
void __fastcall PBLight_Suspend()
{
    if (g_lt.suspended == 1)
        return;
    for (int i = 0; i < g_lt.count; i++) {
        PBLight* l = PBLight_Get(i);
        PBLight_DrawState(l, 0);
        l->hidden = 1;
    }
    g_lt.suspended = 1;
    if (g_lt.attract) {
        if (g_lt.handle)
            PBFreeHandle(g_lt.handle);
        g_lt.handle = 0;
        g_lt.attract = 0;
    }
}

// FUNCTION: PINBALL 0x00417c10
void __fastcall PBLight_Resume()
{
    if (g_lt.attract)
        return;
    for (int i = 0; i < g_lt.count; i++) {
        PBLight* l = PBLight_Get(i);
        if (l->hidden) {
            l->hidden = 0;
            PBLight_Draw(l);
        }
    }
    g_lt.suspended = 0;
}

// FUNCTION: PINBALL 0x00417c60
void __fastcall PBLight_Reset(int n)
{
    if (g_lt.handle)
        PBFreeHandle(g_lt.handle);
    memset(&g_lt, 0, sizeof(g_lt));
    g_lt.count = n;
    for (int i = 0; i < g_lt.count; i++) {
        PBLight* l = PBLight_Get(i);
        l->frames = 1;
        l->index = i;
    }
    PBLight_Layout();
}

// Caches each lamp's on-screen centre as the attract sweep delays. Note xs[] receives the
// centre y and ys[] the centre x.
// FUNCTION: PINBALL 0x00417cb0
void __fastcall PBLight_CalcPositions()
{
    TBRect r;
    for (int i = 0; i < g_lt.count; i++) {
        PBLight* l = PBLight_Get(i);
        g_anim47bb7c->GetFrameRect(l->baseFrame, &r);
        g_lt.xs[i] = r.h / 2 + r.y;
        g_lt.ys[i] = r.w / 2 + r.x;
    }
}

// Timer callback at the end of the attract sweep: puts the lamps back.
// FUNCTION: PINBALL 0x00417d50
void __fastcall PBLight_AttractDone()
{
    g_lt.attract = 0;
    if (g_lt.suspended == 2)
        PBLight_Resume();
    g_lt.attractDelay = 0;
    g_lt.handle = 0;
    g_lt.suspended = 0;
}

// mode 1/3 sweep by xs[], 2 by ys[], 0 cancels. The sweep runs 2.5 s (1 s for mode 3).
// FUNCTION: PINBALL 0x00417d80
void __fastcall PBLight_StartAttract(int mode)
{
    if (g_lt.suspended)
        return;
    switch (mode) {
    case 1:
    case 3:
        g_lt.attractDelay = g_lt.xs;
        break;
    case 2:
        g_lt.attractDelay = g_lt.ys;
        break;
    case 0:
        g_lt.attractDelay = 0;
        g_lt.attract = 0;
        return;
    }
    PBLight_Suspend();
    g_lt.attract = mode;
    int ms = (mode != 3 ? 1500 : 0) + 1000;
    g_lt.suspended = 2;
    g_lt.attractTime = g_curTime + ms;
    g_lt.handle = PBTimerAdd(ms * 0.001f, PBLight_AttractDone);
    for (int i = 0; i < g_lt.count; i++)
        PBLight_Get(i)->attract = 0;
}

// FUNCTION: PINBALL 0x00417e60
void __fastcall PBLight_DrawAll()
{
    for (int i = 0; i < g_lt.count; i++)
        PBLight_Draw(PBLight_Get(i));
}
