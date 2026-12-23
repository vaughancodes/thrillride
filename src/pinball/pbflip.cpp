// pbflip.cpp - flippers.
// Each flipper is a 2D outline in the table plane: a pivot circle (r 270), a tip circle (r 140)
// 1893 units along x, and the two tangent segments joining them. NewFlipper builds it from the
// table file's flipper placements; UpdateFlippers swings it each physics step, stops it at any
// ball it would pass through and kicks that ball.
//
// Angles are in 1/256 turns (index into the 256-entry sin/cos tables), not degrees.
// Distances tested against 144400 (= 380^2) mean "within one ball radius of the outline".
// Slots: left flippers sit at odd indices of g_flippers, right ones at even, so a pair shares
// slots 2k/2k+1; slots 0/1 (the first pair) are the only ones that play flipper sounds.
#include <math.h>
#include "pinball/pbcore.h"

extern float g_sinTab[256];     // 0x004765f0
extern float g_cosTab[256];     // 0x00476070
// Shot deflection (1/256 turn) by hit position along the flipper, 21 steps from the pivot.
extern const PBFlipper::Timing kFlipperTiming;  // 0x00466440 {50 x4, 15 x4, 12 x2, 7 x6, 6 x4, 4}

// Builds a flipper at pos (from the table file) and puts it in the next free left/right slot.
// DECOMP: Vec3 by-value param (frame size), chained `float ax = f->m_seg1.a.x = ...` locals fixed
// DECOMP: most of it. Pivot circle as direct field stores (only c.x goes through the CSE'd
// DECOMP: &m_pivotC, as in the original); the tip circle through a `PBCircle* tc` taken before the
// DECOMP: x ternary (wave 10: gives the original's early `lea eax,&m_tipC`; Set() did too but was
// DECOMP: 0.996 wip). Wave 11: the slot choice as one if / else-if / else chain fixed the
// DECOMP: g_flippers store registers. Wave 12: tip c.y stored direct (`f->m_tipC.c.y`), r still
// DECOMP: through tc (all direct loses the early lea: 0.976), equiv 0.990 -> wip 0.996. Left: r store
// DECOMP: and setne order, a.x/b.y fst field / fstp local order (not the declaration form; all 16
// DECOMP: local/field-read combinations tried), px loaded before the m_baseFrame store. asin chosen by geometry (the
// DECOMP: _CI helper call is relocated, so asin/acos are indistinguishable).
// DECOMP: Wave 18 (--regs permuter): the tangent length as one inline expression (no dx/dy locals).
// DECOMP: Wave 33 (match): r stored through f right after c.y (as in the original) only keeps the early
// DECOMP: tc lea when the m_baseFrame choice is an if / else-if / else chain (not a ?: in the else arm)
// DECOMP: and the m_curTipC copy goes through tc; the r, px, py, tx read order gives the original's
// DECOMP: copy order (r's home before py's).
// FUNCTION: PINBALL 0x00404830
void __fastcall NewFlipper(char left, Vec3 pos)
{
    PBFlipper* f = (PBFlipper*)TBMemAlloc(sizeof(PBFlipper), 1);
    PBAssert(f != 0, true, "D:\\PB\\GAME\\Source\\pbflip.cpp", 321, "Ran out of memory or disk space.");
    f->m_pivot.x = pos.x;
    f->m_pivot.y = pos.y;
    f->m_pivot.z = pos.z + 380.0f;   // ball-centre height
    f->m_enabled = 1;
    f->m_ballMask = 0;
    f->m_shotPower = 20.0f;
    f->m_left = left;
    f->m_restAngle = (float)(left ? 23 : -23);   // about 32 degrees down
    f->m_upAngle = (float)(left ? -18 : 18);   // about 25 degrees up
    f->m_numFrames = 6.0f;   // swing positions 0..6 = sprite frames
    f->m_value = 0.0f;
    f->m_keyHeld = 0;
    f->m_unused104 = 0.4f;
    f->m_angle = ((f->m_numFrames - f->m_value) * f->m_restAngle + f->m_value * f->m_upAngle) / f->m_numFrames;   // lerp rest -> up by m_value
    f->m_pivotC.c.x = pos.x;
    f->m_pivotC.c.y = pos.y;
    f->m_pivotC.r = 270.0f;
    PBCircle* tc = &f->m_tipC;
    tc->c.x = left ? pos.x - 1893.0f : pos.x + 1893.0f;
    f->m_tipC.c.y = pos.y;
    f->m_tipC.r = 140.0f;
    f->m_isLeft = left != 0;
    f->m_lastFrame = -1;
    f->m_dirty = 0;
    f->m_rect.x = 0;
    f->m_rect.y = 0;
    f->m_rect.w = 0;
    f->m_rect.h = 0;
    f->m_depth = 0x1000;   // draw depth: behind everything until a ball passes over
    int n = g_numFlippers;
    if (left) {
        if (!(n & 1))
            n++;
        f->m_baseFrame = n * 7;
    } else if (n & 1) {
        f->m_baseFrame = n * 7 - 7;
    } else {
        f->m_baseFrame = n * 7;
    }

    float r = f->m_pivotC.r;
    float px = f->m_pivotC.c.x;
    float py = f->m_pivotC.c.y;
    float tx = f->m_tipC.c.x;
    f->m_tipC.rSq = 19600.0f;
    float d = tx - px;
    f->m_extent = (float)fabs(d) + 140.0f;
    float ty = f->m_tipC.c.y;
    f->m_pivotC.rSq = r * r;
    f->m_curPivotC = f->m_pivotC;
    f->m_curTipC = *tc;
    int i = (int)floor(64.0f - (float)asin((r - 140.0f) / d) * 40.743664f) % 256;   // tangent angle; 40.74 = 256 / 2pi, 64 = quarter turn
    float s = g_sinTab[i];
    float c = g_cosTab[i];
    float ax = f->m_seg1.a.x = c * r + px;   // seg1 = upper tangent, seg2 = its mirror in y
    float ay = f->m_seg1.a.y = s * r + py;
    float bx = f->m_seg1.b.x = c * 140.0f + tx;
    f->m_seg2.a.x = ax;
    float by = f->m_seg1.b.y = s * 140.0f + ty;
    f->m_seg2.a.y = py - s * r;
    f->m_seg2.b.x = bx;
    f->m_seg2.b.y = ty - s * 140.0f;
    float l = (ax - bx) * (ax - bx) + (ay - by) * (ay - by);
    f->m_seg1.lenSq = l;
    f->m_seg2.lenSq = l;
    f->m_curSeg1 = f->m_seg1;
    f->m_curSeg2 = f->m_seg2;
    f->SetAngle(f->m_restAngle);
    // left flippers take the odd slot of the current pair, right ones the even slot
    if (left && !(g_numFlippers & 1))
        g_flippers[g_numFlippers + 1] = f;
    else if (!left && (g_numFlippers & 1))
        g_flippers[g_numFlippers - 1] = f;
    else
        g_flippers[g_numFlippers] = f;
    f->m_timing = kFlipperTiming;
    g_numFlippers++;
}

// Room for 6 flipper pointers, plus the sin/cos tables (256 steps per turn).
// FUNCTION: PINBALL 0x00404ba0
void __fastcall InitFlippers()
{
    if (!g_flippers) {
        PBAssert((g_flippers = (PBFlipper**)TBMemAlloc(0x18, 0)) != 0, true, "D:\\PB\\GAME\\Source\\pbflip.cpp", 428, "Ran out of memory or disk space.");
    }
    for (unsigned i = 0; i < 256; i++) {
        float a = (float)(i & 0xff) * 0.024543693f;   // 2pi / 256
        g_sinTab[i] = (float)sin(a);
        g_cosTab[i] = (float)cos(a);
    }
}

// FUNCTION: PINBALL 0x00404c20
void FreeFlippers()
{
    for (int i = 0; i < g_numFlippers; i++) {
        if (g_flippers[i]) {
            TBMemFree(g_flippers[i]);
            g_flippers[i] = 0;
        }
    }
    g_numFlippers = 0;
}

// FUNCTION: PINBALL 0x00404c60
void ShutdownFlippers()
{
    if (g_flippers)
        TBMemFree(g_flippers);
    g_flippers = 0;
}

void __fastcall RotatePoint(Vec3* p, Vec3* pivot, float ang, Vec3* out);
bool __fastcall FlipperNearBall(PBFlipper* f, PBBall* b);

// Rotates the local outline about the pivot into the m_cur* copies used for collision.
// FUNCTION: PINBALL 0x00404c80
void PBFlipper::SetAngle(float a)
{
    RotatePoint(&m_pivotC.c, &m_pivot, a, &m_curPivotC.c);
    RotatePoint(&m_tipC.c, &m_pivot, a, &m_curTipC.c);
    RotatePoint(&m_seg1.a, &m_pivot, a, &m_curSeg1.a);
    RotatePoint(&m_seg1.b, &m_pivot, a, &m_curSeg1.b);
    RotatePoint(&m_seg2.a, &m_pivot, a, &m_curSeg2.a);
    RotatePoint(&m_seg2.b, &m_pivot, a, &m_curSeg2.b);
}

// 2D rotation of p about pivot by ang (1/256 turns, truncated to a table step); out->z untouched.
// FUNCTION: PINBALL 0x00404d00
void __fastcall RotatePoint(Vec3* p, Vec3* pivot, float ang, Vec3* out)
{
    float px = pivot->x;
    float py = pivot->y;
    float dx = p->x - px;
    float dy = p->y - py;
    if (ang < 0.0f)
        ang += 256.0f;
    int i = (int)floor(ang) & 0xff;
    float s = g_sinTab[i];
    float c = g_cosTab[i];
    out->x = c * dx - s * dy + px;
    out->y = s * dx + c * dy + py;
}

// False if a ball at p would overlap any nearby flipper.
// FUNCTION: PINBALL 0x00404d90
bool PBBall::FlipperAreaOk(Vec3 p)
{
    for (int i = 0; i < g_numFlippers; i++) {
        PBFlipper* f = g_flippers[i];
        if (FlipperNearBall(f, this)) {
            if (f->m_curSeg1.DistSq(p.x, p.y) < 144400.0f)
                return false;
            if (f->m_curSeg2.DistSq(p.x, p.y) < 144400.0f)
                return false;
            if (f->m_curPivotC.DistSq(p.x, p.y) < 144400.0f)
                return false;
            if (f->m_curTipC.DistSq(p.x, p.y) < 144400.0f)
                return false;
        }
    }
    return true;
}

// Squared distance from (px, py) to the circle's edge.
// FUNCTION: PINBALL 0x00404e50
float PBCircle::DistSq(float px, float py)
{
    float dx = px - c.x;
    float dy = py - c.y;
    float d = (float)sqrt(dx * dx + dy * dy) - r;
    return d * d;
}

// Squared distance from (px, py) to the segment (2D).
// FUNCTION: PINBALL 0x00404e80
float PBSegment::DistSq(float px, float py)
{
    float dx = px - a.x;
    float dy = py - a.y;
    Vec3 e;
    e.x = b.x - a.x;
    e.y = b.y - a.y;
    float t = e.x * dx + e.y * dy;
    if (t >= lenSq) {
        float qx = px - b.x;
        float qy = py - b.y;
        return qx * qx + qy * qy;
    }
    if (t > 0.0f) {
        t /= lenSq;
        e.x *= t;
        e.y *= t;
        dx -= e.x;
        dy -= e.y;
    }
    return dx * dx + dy * dy;
}

// Cheap reject: ball within a diameter of the flipper's height and within its reach + 1000 in x/y.
// FUNCTION: PINBALL 0x00404f30
bool __fastcall FlipperNearBall(PBFlipper* f, PBBall* b)
{
    if (b->m_pos.z + 380.0f >= f->m_pivot.z - 380.0f && b->m_pos.z - 380.0f <= f->m_pivot.z + 380.0f) {
        float dx = f->m_pivot.x - b->m_pos.x;
        float dy = f->m_pivot.y - b->m_pos.y;
        float r = f->m_extent + 1000.0f;
        if (dx * dx + dy * dy <= r * r)
            return true;
    }
    return false;
}

extern bool g_flippersHidden;   // 0x004769fc
extern bool g_tilted;             // 0x0047bb95
extern bool g_gameOver;             // 0x0047bb93
extern int g_btnLeft;       // 0x0047bbac
extern int g_btnRight;      // 0x0047bbb0

int __fastcall FlipperKey(int side);
float __fastcall FlipperDistSq(int idx, float px, float py);
bool __fastcall FlipperTouchesBall(PBFlipper* f, PBBall* b);
int __fastcall FlipperClosestBall(PBFlipper* f);
PBCollision* NewCollision();

// Ball distances measured at the start of each UpdateFlippers, before the flippers move.
float g_flipBallDist[6][PB_MAX_BALLS];  // 0x00476470 squared ball distance per flipper
int g_prevFlipKeyL;                     // 0x004769f0
int g_prevFlipKeyR;                     // 0x004769f4

// DECOMP: the whole function was built without optimisation (frame pointer, every local in memory).
#pragma optimize("", off)
// Per physics step: read the flipper keys (OnFlipperKey on each new press), then move each
// flipper's m_value toward up (+1.2/step) or rest (-1.5/step). A flipper that is resting at either
// end only queues contact collisions (bounce 0.35, object id -1 - index). A moving one tries the
// new angle and bisects back toward the last free angle up to 8 times if it would hit a ball;
// the ball it stopped at then gets the flipper's shot.
// FUNCTION: PINBALL 0x00404fb0
// DECOMP: Built with optimisation off (see pragma). /Od lays locals out in the order of the compiler's
// DECOMP: 16-bucket name hash (bucket 0 first, later declarations first within a bucket), so the local
// DECOMP: names were chosen to reproduce the original frame and are declared in reverse frame order.
// DECOMP: The temporaries (two per Vec3-returning call) need Vec3 to be a POD without constructors.
void UpdateFlippers()
{
    float dy;
    float power;
    float dx;
    float deltaY;
    float vlen;
    float deltaX;
    float l;
    Vec3 vAdd;
    float ratio;
    int nTilt;
    Vec3 toPt;
    int index;
    float prev;
    PBFlipper* pFlp;
    int rightCur;
    int leftCur;
    Vec3 touch;
    float fStep;
    PBBall* pBall;
    int k;
    int j;
    int bHit;
    int i;
    Vec3 center;
    float fGoodAngle;
    Vec3 off;
    float oldValue;
    float lenSq;
    float angle;
    int ballIdx;

    for (i = 0; i < g_numFlippers; i++) {
        g_flippers[i]->m_keyHeld = g_flippers[i]->m_enabled && FlipperKey(g_flippers[i]->m_isLeft) ? 1 : 0;
        for (k = 0; k < PB_MAX_BALLS; k++) {
            if (g_balls[k].m_active)
                g_flipBallDist[i][k] = FlipperDistSq(i, g_balls[k].m_pos.x, g_balls[k].m_pos.y);
        }
    }
    if (g_tableDLL->FlipperKey) {
        leftCur = FlipperKey(0);
        rightCur = FlipperKey(1);
        if (leftCur && !g_prevFlipKeyL)
            g_tableDLL->FlipperKey(-1);
        if (rightCur && !g_prevFlipKeyR)
            g_tableDLL->FlipperKey(1);
        g_prevFlipKeyL = leftCur;
        g_prevFlipKeyR = rightCur;
    }
    for (i = 0; i < g_numFlippers; i++) {
        pFlp = g_flippers[i];
        prev = pFlp->m_value;
        if (!pFlp->m_keyHeld)
            fStep = -1.0f;
        else
            fStep = 0.8f;   // times 1.5 below
        bHit = 0;
        oldValue = pFlp->m_value;
        pFlp->m_value = fStep * 1.5f + pFlp->m_value;
        if (pFlp->m_value < 0.0f)
            pFlp->m_value = 0.0f;
        if (pFlp->m_value > pFlp->m_numFrames)
            pFlp->m_value = pFlp->m_numFrames;
        fGoodAngle = pFlp->m_angle;
        if (pFlp->m_value == prev && (pFlp->m_value == 0.0f || pFlp->m_value == pFlp->m_numFrames)) {
            for (j = 0; j < PB_MAX_BALLS; j++) {
                pBall = &g_balls[j];
                if (pBall->m_active && FlipperTouchesBall(pFlp, pBall)) {
                    touch = FlipperNearest(pFlp, pBall->m_pos.x, pBall->m_pos.y);
                    touch.z = 380.0f;
                    center = pBall->m_pos - touch;
                    center = touch + center * (380.0f / Length(center));
                    g_curCollision->m_point = touch;
                    g_curCollision->m_centre = center;
                    pBall->m_hitVert = touch;
                    g_curCollision->m_vert = pBall->m_hitVert;
                    off = pBall->m_pos - center;
                    lenSq = off.x * off.x + off.y * off.y + off.z * off.z;
                    pBall->m_distSq = lenSq;
                    g_curCollision->m_time = lenSq;
                    g_curCollision->m_type = 2;
                    g_curCollision->m_offset = off;
                    g_curCollision->m_normal = off * -5.389474f;   // -2048 / 380
                    g_curCollision->m_obj = -i - 1;   // negative ids = flippers
                    g_curCollision->m_kick = 0;
                    g_curCollision->m_bounce = 0.35f;
                    g_curCollision->m_ball = pBall;
                    g_curCollision = NewCollision();
                    continue;
                }
            }
            continue;
        }
        angle = ((pFlp->m_numFrames - pFlp->m_value) * pFlp->m_restAngle + pFlp->m_upAngle * pFlp->m_value) / pFlp->m_numFrames;
        for (k = 0; k < 8; k++) {
            pFlp->SetAngle(angle);
            ballIdx = FlipperClosestBall(pFlp);
            if (ballIdx != -1) {
                bHit = 1;
                pBall = &g_balls[ballIdx];
                angle = (angle + fGoodAngle) / 2.0f;
                pFlp->m_value = (oldValue + pFlp->m_value) / 2.0f;
                continue;
            }
            fGoodAngle = angle;
        }
        if (pFlp->m_value != prev) {
            if (pFlp->m_value == pFlp->m_numFrames) {
                if (i < 2)
                    PBPlaySound(pFlp->m_left ? 0xbba : 0xbbc, 0, 100, false, false, -1);
            } else if (pFlp->m_value == 0.0f) {
                if (i < 2)
                    PBPlaySound(pFlp->m_left ? 0xbb9 : 0xbbb, 0, 100, false, false, -1);
            }
        }
        pFlp->m_angle = fGoodAngle;
        pFlp->SetAngle(fGoodAngle);
        if (bHit == 1) {
            touch = FlipperNearest(pFlp, pBall->m_pos.x, pBall->m_pos.y);
            touch.z = 0.0f;
            power = (vlen = (float)sqrt(g_flipBallDist[i][pBall->m_index])) / 100.0f;   // ball distance from the outline before the flipper moved
            if (!pFlp->m_keyHeld)
                power *= 0.25f;   // falling flipper: weak push
            dx = touch.x - pFlp->m_pivot.x;
            dy = touch.y - pFlp->m_pivot.y;
            l = (float)sqrt(dx * dx + dy * dy + 100.0f);
            power = 34.0f / l * pFlp->m_shotPower * power;   // weaker the farther from the pivot
            dx = pBall->m_pos.x - touch.x;
            dy = pBall->m_pos.y - touch.y;
            deltaX = dx * power;
            deltaY = dy * power;
            if (pFlp->m_keyHeld) {
                toPt.x = pBall->m_pos.x + pBall->m_vel.x + deltaX;
                toPt.y = pBall->m_pos.y + pBall->m_vel.y + deltaY;
            } else {
                toPt.x = pBall->m_pos.x - pBall->m_vel.x + deltaX;
                toPt.y = pBall->m_pos.y - pBall->m_vel.y + deltaY;
            }
            toPt.z = 0.0f;
            ratio = Length(touch - pFlp->m_pivot) / 1893.0f;   // 0 at the pivot, 1 at the tip centre
            index = (int)(ratio * 20.0f);
            nTilt = 0;
            if (index >= 0 && index < 21)
                nTilt = pFlp->m_timing.v[index];
            if (!pFlp->m_keyHeld) {
                vAdd = toPt - pBall->m_pos;
            } else {
                RotatePoint(&toPt, &touch, (float)(pFlp->m_left ? -nTilt : nTilt), &vAdd);
                vAdd = vAdd - pBall->m_pos;
            }
            pBall->m_vel.x *= 0.25;
            pBall->m_vel.y *= 0.25;
            pBall->m_vel.x += vAdd.x;
            pBall->m_vel.y += vAdd.y;
            pBall->m_hit = 1;
            pBall->LimitSpeed();
        }
    }
}
#pragma optimize("", on)

// Flipper button state for side (1 = right, else left); 0 while flippers are locked out.
// FUNCTION: PINBALL 0x00405f30
int __fastcall FlipperKey(int side)
{
    if (g_flippersHidden || g_tilted || g_gameOver)
        return 0;
    return side == 1 ? g_btnRight : g_btnLeft;
}

// Squared distance from (px, py) to the nearest part of flipper idx's outline.
// FUNCTION: PINBALL 0x00405f60
float __fastcall FlipperDistSq(int idx, float px, float py)
{
    PBFlipper* f = g_flippers[idx];
    float a = f->m_curSeg1.DistSq(px, py);
    float b = f->m_curSeg2.DistSq(px, py);
    float s = a < b ? a : b;
    float c = f->m_curPivotC.DistSq(px, py);
    float d = f->m_curTipC.DistSq(px, py);
    float e = c < d ? c : d;
    return s < e ? s : e;
}

// Will b's next position (pos + vel) touch the flipper? Also marks the ball as overlapping it.
// FUNCTION: PINBALL 0x00406000
bool __fastcall FlipperTouchesBall(PBFlipper* f, PBBall* b)
{
    if (FlipperNearBall(f, b)) {
        f->m_ballMask |= b->m_mask;
        if (f->m_curSeg1.DistSq(b->m_pos.x + b->m_vel.x, b->m_vel.y + b->m_pos.y) < 144400.0f)
            return true;
        if (f->m_curSeg2.DistSq(b->m_pos.x + b->m_vel.x, b->m_vel.y + b->m_pos.y) < 144400.0f)
            return true;
        if (f->m_curPivotC.DistSq(b->m_pos.x + b->m_vel.x, b->m_vel.y + b->m_pos.y) < 144400.0f)
            return true;
        if (f->m_curTipC.DistSq(b->m_pos.x + b->m_vel.x, b->m_vel.y + b->m_pos.y) < 144400.0f)
            return true;
    }
    return false;
}

// Index of the ball overlapping the flipper's current outline most deeply, or -1.
// FUNCTION: PINBALL 0x004060f0
int __fastcall FlipperClosestBall(PBFlipper* f)
{
    int best = -1;
    float bestD = 9180900.0f;   // 3030^2
    for (int i = 0; i < PB_MAX_BALLS; i++) {
        PBBall* b = &g_balls[i];
        if (b->m_active && FlipperNearBall(f, b)) {
            f->m_ballMask |= b->m_mask;
            float d = f->m_curSeg1.DistSq(b->m_pos.x, b->m_pos.y);
            if (d < 144400.0f && d < bestD) {
                bestD = d;
                best = i;
                continue;
            }
            d = f->m_curSeg2.DistSq(b->m_pos.x, b->m_pos.y);
            if (d < 144400.0f && d < bestD) {
                bestD = d;
                best = i;
                continue;
            }
            d = f->m_curPivotC.DistSq(b->m_pos.x, b->m_pos.y);
            if (d < 144400.0f && d < bestD) {
                bestD = d;
                best = i;
                continue;
            }
            d = f->m_curTipC.DistSq(b->m_pos.x, b->m_pos.y);
            if (d < 144400.0f && d < bestD) {
                bestD = d;
                best = i;
            }
        }
    }
    return best;
}

// FUNCTION: PINBALL 0x00406240
// DECOMP: __fastcall free functions, not members: a fastcall caller loads ecx (the flipper) before the
// DECOMP: hidden return pointer, which is what the callers here do.
Vec3 __fastcall FlipperNearest(PBFlipper* f, float px, float py)
{
    Vec3 r;
    float a = f->m_curSeg1.DistSq(px, py);
    float b = f->m_curSeg2.DistSq(px, py);
    float c = f->m_curPivotC.DistSq(px, py);
    float d = f->m_curTipC.DistSq(px, py);
    float s = a < b ? a : b;
    float e = c < d ? c : d;
    if (s < e) {
        if (a < b)
            r = SegmentNearest(&f->m_curSeg1, px, py);
        else
            r = SegmentNearest(&f->m_curSeg2, px, py);
    } else {
        if (c < d)
            r = CircleNearest(&f->m_curPivotC, px, py);
        else
            r = CircleNearest(&f->m_curTipC, px, py);
    }
    return r;
}

// FUNCTION: PINBALL 0x00406350
// DECOMP: The point-minus-start offset is a Vec3 (z unused): that is what keeps dx/dy on the FPU
// DECOMP: stack until t is formed.
Vec3 __fastcall SegmentNearest(PBSegment* s, float px, float py)
{
    Vec3 r;
    Vec3 d;
    d.x = px - s->a.x;
    d.y = py - s->a.y;
    r.x = s->b.x - s->a.x;
    r.y = s->b.y - s->a.y;
    float t = r.x * d.x + r.y * d.y;
    if (t >= s->lenSq) {
        r = s->b;
    } else if (t > 0.0f) {
        t /= s->lenSq;
        r.x *= t;
        r.y *= t;
        r.x += s->a.x;
        r.y += s->a.y;
    } else {
        r = s->a;
    }
    return r;
}

// Point on the circle's edge in the direction of (px, py).
// FUNCTION: PINBALL 0x00406410
Vec3 __fastcall CircleNearest(PBCircle* ci, float px, float py)
{
    Vec3 r;
    float dx = px - ci->c.x;
    float dy = py - ci->c.y;
    float k = (float)sqrt((dx * dx + dy * dy) / ci->rSq);
    r.x = dx / k + ci->c.x;
    r.y = dy / k + ci->c.y;
    return r;
}

// v scaled to length len; zero stays zero.
// FUNCTION: PINBALL 0x00406470
Vec3 __stdcall ScaleTo(Vec3 v, float len)
{
    Vec3 r;
    float l = (float)sqrt(v.x * v.x + v.y * v.y + v.z * v.z);
    if (l == 0.0f) {
        r.z = 0.0f;
        r.y = 0.0f;
        r.x = 0.0f;
    } else {
        r.x = v.x * len / l;
        r.y = v.y * len / l;
        r.z = v.z * len / l;
    }
    return r;
}

// 2D test: do segments a-b and c-d intersect (touching counts)?
// FUNCTION: PINBALL 0x00406510
// DECOMP: The side tests are dot products with the edge's 2D normal n = (dy, dx, 0): the z terms are
// DECOMP: folded away only after the z differences were kept, which is where the original's dead z
// DECOMP: stores come from (wave 24; plain `u.x * dy + u.y * dx` drops them).
int __fastcall SegmentsCross(Vec3* a, Vec3* b, Vec3* c, Vec3* d)
{
    Vec3 n = { b->y - a->y, a->x - b->x, 0.0f };
    Vec3 u = *a - *c;
    Vec3 v = *a - *d;
    float s1 = u.Dot(n);
    float s2 = v.Dot(n);
    if ((s1 >= 0.0f && s2 <= 0.0f) || (s1 <= 0.0f && s2 >= 0.0f)) {
        Vec3 m = { d->y - c->y, c->x - d->x, 0.0f };
        u = *c - *a;
        v = *c - *b;
        s1 = u.Dot(m);
        s2 = v.Dot(m);
        if ((s1 >= 0.0f && s2 <= 0.0f) || (s1 <= 0.0f && s2 >= 0.0f))
            return 1;
    }
    return 0;
}
