// pbanim.cpp: sprite animation slots, deferred releases and sparkles.
// Original: D:\PB\GAME\SOURCE\pbanim.cpp, 0x00415190-0x00415bc0.
//
// A fixed pool of 128 animation slots (slot 0 is never handed out, so an id of 0 means "none").
// Each frame PBAnim_UpdateAll steps every live slot on the g_curTime millisecond clock and queues
// its current frame with PBDraw_Frame. Slots can watch for a ball over the sprite (ball-hit
// event), loop, ping-pong, and own their TBAnim (loaded by name), which is then released a couple
// of frames later through the deferred list rather than immediately.
// Sparkles are a separate 6-entry pool of looping effects using sequence 99 of g_sparkleAnim.
//
// Slot flags (PBAnimSlot::flags):
//   0x10000   draw the advancing frame with draw flag 8 as well
//   0x20000   don't redraw while waiting for the next frame
//   0x40000   on the last loop, draw the final frame with draw flag 4
//   0x80000   ball-hit test is wanted (forced on when a margin and callback are given)
//   0x100000  ball test against the whole frame rect (else just the frame centre)
//   0x200000  don't draw the old frame before advancing
//   0x400000  `anim` is a file name: load it, and own it (sets 0x6000000)
//   0x800000  call the callback on frame advance (1) and idle ticks (2)
//   0x2000000 call TBAnim::PlaySound for each frame shown
//   0x4000000 slot owns the TBAnim: deferred-release it when the slot ends
//   0x8000000 ping-pong: reverse direction at each end instead of wrapping
// A slot that ends or is stopped draws its last frame once more with draw flag 0x10.
#include "pinball/pbanim.h"
#include "pinball/pbdraw.h"

PBDeferredAnim g_deferred[32];   // 0x004783e8  owned TBAnims waiting to be released
PBAnimSlot g_nullSlot;           // 0x004784e8  zeroed dummy returned for bad ids
PBAnimSlot* g_anims;             // 0x00478530
PBSparkle* g_sparkles;           // 0x00478534

// FUNCTION: PINBALL 0x00415190
void __fastcall PBAnim_Init()
{
    if (!g_anims) {
        g_anims = (PBAnimSlot*)TBMemAlloc(sizeof(PBAnimSlot) * 128, 1);
#line 39
        PB_ASSERT(g_anims, "Ran out of memory or disk space.");
    }
}

// FUNCTION: PINBALL 0x004151d0
void __fastcall PBAnim_Free()
{
    if (g_anims) {
        TBMemFree(g_anims);
        g_anims = 0;
    }
}

// Never returns NULL: an out-of-range id gets a freshly zeroed dummy slot.
// FUNCTION: PINBALL 0x004151f0
PBAnimSlot* __fastcall PBAnim_GetSlot(int id)
{
    if (id >= 1 && id < 128)
        return &g_anims[id];
    memset(&g_nullSlot, 0, sizeof(g_nullSlot));
    return &g_nullSlot;
}

// FUNCTION: PINBALL 0x00415220
void __fastcall PBAnim_UpdateAll()
{
    for (int i = 1; i < 128; i++)
        PBAnim_Update(&g_anims[i]);
    PBAnim_FlushDeferred(false);
}

// Steps one slot. A ball touching the sprite (flags 0x180000) ends the slot unless the callback
// returns true for event 3; otherwise the frame advances once `delay` ms have passed.
// Callback events: 0 finished, 1 frame advanced, 2 idle tick, 3 ball hit (data = PBBall*).
// FUNCTION: PINBALL 0x00415250
void __fastcall PBAnim_Update(PBAnimSlot* s)
{
    if (s->id == 0)
        return;
    int now = g_curTime;
    TBAnim* anim = s->anim;
    if (s->flags & 0x180000) {
        TBRect r;
        anim->GetFrameRect(s->baseFrame + s->frame, &r);
        int x = r.x + s->x;
        int y = r.y + s->y;
        PBBall* ball;
        if (s->flags & 0x100000)
            ball = PBAnim_FindBall(x, y, r.w, r.h, s->margin);
        else
            ball = PBAnim_FindBall(x + r.w / 2, y + r.h / 2, 1, 1, s->margin);
        if (ball) {
            bool keep = false;      // DECOMP: a flag, not `!cb || !cb()`: gives `cmp al,bl`
            if (s->cb)
                keep = s->cb(3, s, ball);
            if (!keep) {
                PBDraw_Frame(s->baseFrame + s->frame, anim, 0x10, s->x, s->y, s->z);
                s->id = 0;
                return;
            }
        }
    }
    if (s->nextTime < now) {
        int frame = s->baseFrame + s->frame;
        if (!(s->flags & 0x200000))
            PBDraw_Frame(frame, anim, 0x10, s->x, s->y, s->z);
        if (s->flags & 0x2000000)
            anim->Unload(frame);
        s->frame += s->step;
        if (s->frame >= s->numFrames || s->frame < 0) {   // ran off either end (step may be negative)
            if (s->loops > 0)       // loops <= 0 on entry means "loop forever"
                s->loops--;
            if (s->loops == 0) {
                if (s->flags & 0x40000)
                    PBDraw_Frame(frame, anim, 4, s->x, s->y, s->z);
                if (s->flags & 0x4000000)
                    PBAnim_DeferRelease(anim, 2);
                if (s->cb)
                    s->cb(0, s, 0);
                s->id = 0;
                return;
            }
            if (s->flags & 0x8000000)
                s->step = -s->step;
            s->frame = s->step < 0 ? s->numFrames - 1 : 0;
        }
        unsigned int df = s->drawFlags;
        if (s->flags & 0x10000)
            df |= 8;
        PBDraw_Frame(s->baseFrame + s->frame, anim, df, s->x, s->y, s->z);
        s->nextTime = s->delay + now;
        if ((s->flags & 0x800000) && s->cb)
            s->cb(1, s, 0);
    } else {
        if (s->flags & 0x20000)
            return;
        PBDraw_Frame(s->frame + s->baseFrame, anim, s->drawFlags, s->x, s->y, s->z);
        if ((s->flags & 0x800000) && s->cb)
            s->cb(2, s, 0);
    }
}

// Returns the first active ball whose sprite centre is inside (x,y,w,h) grown by margin pixels.
// FUNCTION: PINBALL 0x00415500
PBBall* __fastcall PBAnim_FindBall(int x, int y, int w, int h, int margin)
{
    int left = x - margin;
    int top = y - margin;
    int right = x + w - 1 + margin;
    int bottom = y + h - 1 + margin;
    for (int i = 0; i < 16; i++) {
        PBBall* b = &g_balls[i];
        if (b->m_active) {
            int cx = b->m_rect.x + b->m_rect.w / 2;
            int cy = b->m_rect.h / 2 + b->m_rect.y;
            if (cx >= left && cy >= top && cx <= right && cy <= bottom)
                return b;
        }
    }
    return 0;
}

// FUNCTION: PINBALL 0x004155a0
int __fastcall PBAnim_Start(TBAnim* anim, int seq, int fps, int loops, unsigned int flags,
                            unsigned int drawFlags, int z)
{
    return PBAnim_StartEx(anim, seq, fps, loops, flags, drawFlags, z, 0, 0, 0, 0, 0, 1);
}

static inline PBAnimSlot* NewSlot(int& id)
{
    for (id = 1; id < 128; id++) {
        PBAnimSlot* s = &g_anims[id];
        if (!s->id) {
            memset(s, 0, sizeof(*s));
            return s;
        }
    }
    return 0;
}

// Starts an animation in a free slot and draws its first frame. `anim` may also be 1..4 for the
// shared table anims, or a file name with flag 0x400000. fps sets the per-frame delay
// (1000/fps ms); a negative step plays backwards from the last frame; z < 0 adds draw flag 0x80.
// Returns the slot id, or 0 if no slot / no anim / unknown sequence.
// FUNCTION: PINBALL 0x004155d0
int __fastcall PBAnim_StartEx(TBAnim* anim, int seq, int fps, int loops, unsigned int flags,
                              unsigned int drawFlags, int z, PBAnimCallback cb, void* user,
                              int margin, int x, int y, int step)
{
    PBAnimSlot* s;
    int id;
    s = NewSlot(id);
    if (!s)
        return 0;
    if (flags & 0x400000) {
        int old = TBSetLoadFlag(1);
        anim = TBLoadAnim((const char*)anim, 0);
        TBSetLoadFlag(old);
        flags |= 0x6000000;
    } else {
        switch ((int)anim) {
        case 1: anim = g_obstructionAnim; break;
        case 2: anim = g_flipperAnim; break;
        case 3: anim = g_lightAnim; break;
        case 4: anim = g_ambientAnim; break;
        }
    }
    if (!anim)
        return 0;
    s->anim = anim;
    s->baseFrame = anim->FindSequence(seq);
    if (s->baseFrame == -1) {
        s->anim = 0;
        return 0;
    }
    if (z < 0)
        drawFlags |= 0x80;
    if (margin > 0 && cb)
        flags |= flags | (0x80000);
    { s->numFrames = s->anim->SequenceLength(seq);  // DECOMP: braces only for codegen
    s->delay = 1000 / fps;
    s->seq = seq;
    s->nextTime = g_curTime + s->delay; }
    int frame = 0 > step ? s->numFrames - 1 : 0;
    s->drawFlags = drawFlags;
    s->step = step;
    s->loops = loops;
    s->flags = flags;
    s->cb = cb;
    s->flags = flags;
    s->user = user;
    s->margin = margin;
    s->z = z;
    s->x = x;
    s->frame = frame;
    s->y = y;
    PBDraw_Frame(frame + s->baseFrame, s->anim, (flags >> 13) & 8 | drawFlags, x, y, z);  // 0x10000 -> draw flag 8
    s->id = id;
    return id;
}

// FUNCTION: PINBALL 0x00415790
void __fastcall PBAnim_Stop(int id)
{
    PBAnimSlot* s = PBAnim_GetSlot(id);
    if (s->id) {
        PBDraw_Frame(s->baseFrame + s->frame, s->anim, 0x10, s->x, s->y, s->z);
        if (s->flags & 0x4000000)
            PBAnim_DeferRelease(s->anim, 2);
        s->id = 0;
    }
}

// FUNCTION: PINBALL 0x004157e0
void __fastcall PBAnim_ClearLoops(int id)
{
    PBAnim_GetSlot(id)->loops = 0;
}

// FUNCTION: PINBALL 0x004157f0
void __fastcall PBAnim_StopAll()
{
    if (g_anims) {
        for (int i = 1; i < 128; i++)
            PBAnim_Stop(i);
    }
}

// 1-based current frame, 0 for a bad id.
// FUNCTION: PINBALL 0x00415820
int __fastcall PBAnim_GetFrame(int id)
{
    if (id >= 1 && id < 128)
        return g_anims[id].frame + 1;
    return 0;
}

// FUNCTION: PINBALL 0x00415840
void __fastcall PBAnim_ClearDeferred()
{
    memset(g_deferred, 0, sizeof(g_deferred));
}

// Counts down the deferred list once per frame; force releases everything (shutdown).
// FUNCTION: PINBALL 0x00415860
void __fastcall PBAnim_FlushDeferred(bool force)
{
    PBDeferredAnim* d = g_deferred;
    for (int i = 32; i != 0; i--, d++) {
        if (d->anim) {
            if (--d->count <= 0 || force) {
                d->anim->Unload(0x1e61);
                d->anim->Remove();
                d->anim = 0;
            }
        }
    }
    if (force)
        PBAnim_ClearDeferred();
}

// Releases `anim` after `count` more calls to PBAnim_FlushDeferred (immediately if count <= 0).
// If all 32 entries are in use the anim is simply not released.
// FUNCTION: PINBALL 0x004158b0
void __fastcall PBAnim_DeferRelease(TBAnim* anim, int count)
{
    if (count <= 0) {
        anim->Unload(0x1e61);
        anim->Remove();
        return;
    }
    PBDeferredAnim* d = g_deferred;
    for (int i = 0; i < 32; i++, d++) {
        if (!d->anim) {
            d->anim = anim;
            d->count = count;
            return;
        }
    }
}

// Sparkle nextTime == 0 means the entry is free. Expired sparkles get a final 0x50 draw; live ones 0x48.
// FUNCTION: PINBALL 0x004158f0
void __fastcall PBSparkle_UpdateAll()
{
    int now = g_curTime;
    for (int i = 0; i < 6; i++) {
        PBSparkle* p = &g_sparkles[i];
        if (g_sparkles[i].nextTime) {
            if (p->endTime < now || g_tilted) {
                PBDraw_Frame(p->baseFrame + p->frame, g_sparkleAnim, 0x50, p->x, p->y, 0);
                p->nextTime = 0;
            } else {
                if (g_sparkles[i].nextTime < now) {
                    if (++p->frame >= p->numFrames)
                        p->frame = 0;
                    p->nextTime = p->delay + now;
                }
                PBDraw_Frame(p->baseFrame + p->frame, g_sparkleAnim, 0x48, p->x, p->y, 0);
            }
        }
    }
}

// Starts a sparkle centred on (x,y) for `duration` ms, `delay` ms per frame. Returns the sparkle
// index, or -1 if sparkles are off, the pool is full, or one is already at the same spot.
// FUNCTION: PINBALL 0x004159a0
int __fastcall PBSparkle_Start(int x, int y, int duration, int delay)
{
    if (!g_sparklesOn || g_tilted)
        return -1;
    int i;
    for (i = 0; i < 6; i++) {
        if (!g_sparkles[i].nextTime)
            break;
    }
    if (i >= 6)
        return -1;
    PBSparkle* p = &g_sparkles[i];
    p->baseFrame = g_sparkleAnim->FindSequence(99);
    if (p->baseFrame < 0)
        return -1;
    p->numFrames = g_sparkleAnim->SequenceLength(99);
    TBRect r;
    g_sparkleAnim->GetFrameRect(0, &r);
    int sx = x - r.w / 2;
    int sy = y - r.h / 2;
    for (int j = 0; j < 6; j++) {
        if (i != j && g_sparkles[j].nextTime && g_sparkles[j].x == sx && g_sparkles[j].y == sy) {
            p->nextTime = 0;
            return -1;
        }
    }
    p->frame = 0;
    p->x = sx;
    p->y = sy;
    p->delay = delay;
    p->nextTime = g_curTime + delay;
    p->endTime = g_curTime + duration;
    return i;
}

// FUNCTION: PINBALL 0x00415ae0
void __fastcall PBSparkle_Kill(int i)
{
    PBSparkle* p = &g_sparkles[i];
    if (p->nextTime) {
        PBDraw_Frame(p->baseFrame + p->frame, g_sparkleAnim, 0x50, p->x, p->y, 0);
        p->nextTime = 0;
    }
}

// FUNCTION: PINBALL 0x00415b20
void __fastcall PBSparkle_KillAll()
{
    if (g_sparkles) {
        for (int i = 0; i < 6; i++)
            PBSparkle_Kill(i);
    }
}

// FUNCTION: PINBALL 0x00415b40
void __fastcall PBSparkle_Init()
{
    if (!g_sparkles) {
        g_sparkles = (PBSparkle*)TBMemAlloc(sizeof(PBSparkle) * 6, 1);
#line 663
        PB_ASSERT(g_sparkles, "Ran out of memory or disk space.");
    }
}

// FUNCTION: PINBALL 0x00415b80
void __fastcall PBSparkle_Free()
{
    if (g_sparkles) {
        TBMemFree(g_sparkles);
        g_sparkles = 0;
    }
}

// FUNCTION: PINBALL 0x00415ba0
void __fastcall PBAnim_Shutdown()
{
    PBSparkle_KillAll();
    PBAnim_StopAll();
    PBAnim_FlushDeferred(true);
}
