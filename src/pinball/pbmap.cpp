// pbmap.cpp (name unknown): overhead debug map of the table geometry.
// Draws the table's wires/polygons, flipper outlines and balls as wireframe through the table camera,
// with arrow-key camera controls. Colours passed to SetColor are 0x10000 | RGB555 (TBBuffer matches
// them to the nearest palette entry in 8-bit mode).
#include <windows.h>
#include <string.h>
#include "pinball/pbmap.h"

extern TBBuffer* g_frontBuf;        // 0x00489424
extern TBBuffer* g_backBuf;         // 0x00489428


static const float kMoveStep = 100.0f;    // 0x004676f0  world units per key repeat (x4 with Shift)

static inline Vec3 CrossR(Vec3 a, Vec3 b)
{
    return MakeVec3(b.z * a.y - b.y * a.z, b.x * a.z - b.z * a.x, b.y * a.x - b.x * a.y);
}

// Every projection goes through the table's camera.
// DECOMP: a helper taking the table, not m_table->m_camera->WorldToScreen() inline: the original
// loads m_table into eax and the camera into ecx at every call (DrawWire/DrawFlippers/DrawLine).
static inline int ToScreen(PBTable* t, Vec3& v)
{
    return t->m_camera->WorldToScreen(v);
}

static inline bool KeyDown(int vk)
{
    return (GetAsyncKeyState(vk) & 0x8000) || (GetKeyState(vk) & 0x8000);
}

// FUNCTION: PINBALL 0x0042ebf0
PBMap::PBMap()
{
    memset(this, 0, sizeof(*this));
}

// Full redraw: every wire, a line from the ball start along the table's +0x1c direction, and a
// circle at the camera target.
// FUNCTION: PINBALL 0x0042ec10
void PBMap::Redraw()
{
    if (!m_buf)
        return;
    m_buf->Clear(0);
    m_buf->ClearFlags(8);
    for (int i = 0; i < m_table->m_numWires; i++)
        DrawWire(i, -1);
    // 1000-unit line from the ball start along the table's +0x1c vector
    PBTable* t = m_table;
    Vec3* s = &t->m_ballStart;
    DrawLine(*s, *s + t->m_launchDir * 1000.0f, 0x17fe0);
    float r = 50.0f;
    DrawCircle(m_table->m_camera->m_target, &r, 0x16c42, 0);
}

// Draws wire `index`: its polyline through m_verts, then its polygons. onlyPoly != -1 draws just
// that polygon. Colour by wire type (+0x20); the selected wire is highlighted.
// FUNCTION: PINBALL 0x0042ed50
void PBMap::DrawWire(int index, int onlyPoly)
{
    int i;
    PBWire* w = &m_table->m_wires[index];
    if (index == m_selected) {
        m_buf->SetColor(0x1085b);
    } else {
        switch (w->m_type) {
        case 3:
            m_buf->SetColor(0x17042);
            break;
        case 1:
        case 2:
            m_buf->SetColor(0x10b7c);
            break;
        case 4:
            m_buf->SetColor(0x10b82);
            break;
        case 5:
            m_buf->SetColor(0x14200);
            break;
        case 6:
            m_buf->SetColor(0x109e2);
            break;
        case 7:
            m_buf->SetColor(0x17e10);
            break;
        default:
            m_buf->SetColor(0x1739c);
            break;
        }
    }

    for (i = 0; i < w->m_numPoints - 1; i++) {
        int k = i + w->m_firstPoint;
        Vec3 a = m_table->m_verts[k];
        Vec3 b = m_table->m_verts[k + 1];
        if (ToScreen(m_table, a) && ToScreen(m_table, b)) {
            TBRect r((int)a.x, (int)a.y, (int)b.x, (int)b.y);
            m_buf->DrawLine(&r);
        }
    }

    for (i = 0; i < w->m_numPts; i++) {
        // poly record: 6 ushorts, vertex indices terminated by 0xffff; [5] indexes the normal
        unsigned short* poly = (unsigned short*)w->m_polys + i * 6;
        if (onlyPoly != -1 && i != onlyPoly)
            continue;
        Vec3 first = m_table->m_verts[poly[0]];
        Vec3 pts[8];
        int n;
        if (poly[0] != 0xffff) {
            n = 0;
            do {
                Vec3 v = m_table->m_verts[poly[n]];
                if (ToScreen(m_table, v))
                    pts[n] = v;
                n++;
            } while (poly[n] != 0xffff);
        }
        for (n = 1; poly[n] != 0xffff; n++) {
            TBRect r((int)pts[n].x, (int)pts[n].y, (int)pts[n - 1].x, (int)pts[n - 1].y);
            m_buf->DrawLine(&r);
        }
        {
            TBRect r((int)pts[n - 1].x, (int)pts[n - 1].y, (int)pts[0].x, (int)pts[0].y);
            m_buf->DrawLine(&r);
        }
        if (m_showNormals) {
            // normal drawn as a line from the first vertex
            Vec3 nrm = m_table->m_verts[poly[5]];
            first = nrm + first;
            if (ToScreen(m_table, first)) {
                TBRect r((int)first.x, (int)first.y, (int)pts[0].x, (int)pts[0].y);
                m_buf->DrawLine(&r);
            }
        }
        if (onlyPoly != -1)
            return;
    }
}

// DECOMP: DrawCircle's rect: a ctor that converts the floats itself and NO dtor (the original has
// no EH frame, so not TBRect). Built as a temporary and copied (`r = MapRect(...)`): the copy keeps
// the three _ftol results in edi/ebx/eax until after the push, as in the original; direct init or
// plain stores write each result at once. The member copy ctor's h-before-w order is the original's
// store order.
struct MapRect {
    int x, y, w, h;
    MapRect(float ax, float ay, float r) { x = (int)ax; y = (int)ay; w = h = (int)r; }
    MapRect(const MapRect& o) { x = o.x; y = o.y; h = o.h; w = o.w; }
};

// Projects a world-space circle. *radius is the world radius on entry and the screen radius on
// return; the radius is measured along a vector perpendicular to the view direction and camera up.
// Optional *screen receives the projected centre. Nothing drawn if either point is off-camera.
// FUNCTION: PINBALL 0x0042f1e0
// EQUIV-CHECKED: same instructions; independent reorders (A1) with consistent esp offsets. Revisit at the end.
void PBMap::DrawCircle(Vec3 c, float* radius, unsigned int color, Vec3* screen)
{
    m_buf->SetColor(color);
    Vec3 s = c;
    if (!ToScreen(m_table, s))
        return;
    // DECOMP: the original copies s.x as an int dword (kept in a register for the final
    // *screen copy) after y/z; this bit copy is the closest spelling found. Remaining residue
    // (0.958): three fsubp one slot late in the cross product and the s.z store of `c + ...`
    // (pb3d's one-slot fsubp scheduling shape).
    Vec3 s0;
    s0.y = s.y;
    s0.z = s.z;
    *(int*)&s0.x = *(int*)&s.x;
    PBCamera* cam = m_table->m_camera;
    s = c + ScaleTo((c - cam->m_pos).CrossM(cam->m_up), *radius);
    if (!ToScreen(m_table, s))
        return;
    float rad = (float)(fabs(s.x - s0.x) + 0.5);
    *radius = rad;
    if (*radius >= 1.0f) {
        MapRect r = MapRect(s0.x, s0.y, *radius);
        m_buf->DrawEllipse((TBRect*)&r);
    }
    if (screen)
        *screen = s0;
}

// FUNCTION: PINBALL 0x0042f3d0
void PBMap::DrawLine(Vec3 a, Vec3 b, unsigned int color)
{
    m_buf->SetColor(color);
    Vec3 pa = a;
    Vec3 pb = b;
    if (!ToScreen(m_table, pa))
        return;
    if (!ToScreen(m_table, pb))
        return;
    m_buf->DrawLine(&TBRect((int)pa.x, (int)pa.y, (int)pb.x, (int)pb.y));
}

// Per-frame entry. Ctrl+arrows zoom, Alt+arrows pan, T+arrows move the camera target (Shift = faster).
// When dirty: full redraw into the front buffer; otherwise only flippers and balls are drawn over
// the back buffer, with their previous rects invalidated.
// FUNCTION: PINBALL 0x0042f4c0
void PBMap::Update()
{
    if (!m_enabled) {
        m_dirty = 1;
        return;
    }
    if (KeyDown(VK_UP) || KeyDown(VK_DOWN) || KeyDown(VK_LEFT) || KeyDown(VK_RIGHT)) {
        if (m_table && KeyDown(VK_CONTROL)) {
            Zoom(KeyDown(VK_UP), KeyDown(VK_DOWN), KeyDown(VK_LEFT), KeyDown(VK_RIGHT));
            m_dirty = 1;
        } else if (m_table && KeyDown(VK_MENU)) {
            Pan(KeyDown(VK_UP), KeyDown(VK_DOWN), KeyDown(VK_LEFT), KeyDown(VK_RIGHT));
            m_dirty = 1;
        } else if (m_table && KeyDown('T')) {
            MoveTarget(KeyDown(VK_UP), KeyDown(VK_DOWN), KeyDown(VK_LEFT), KeyDown(VK_RIGHT));
            m_dirty = 1;
        }
    }
    if (m_dirty) {
        m_dirty = 0;
        m_selected = -1;
        g_backBuf->Clear(0);
        g_frontBuf->SetLinked(g_backBuf);
        g_frontBuf->Clear(0);
        g_frontBuf->SetFlags(0x10);
        g_map->m_buf = g_frontBuf;
        g_map->m_table = g_table;
        g_map->Redraw();
        g_frontBuf->Present(1);
        g_backBuf->UpdateAll();
    } else {
        g_map->m_buf = g_backBuf;
        g_map->m_table = g_table;
        g_backBuf->SetFlags(0x10);
        g_backBuf->ResetClip();
        g_map->DrawFlippers();
        g_map->DrawBalls();
        g_backBuf->Present(1);
    }
}

// Balls use a fixed 380-unit radius; the ball's +0xac..+0xb8 rect remembers the last screen bounds
// so it can be invalidated next frame. Colour differs by ball state.
// FUNCTION: PINBALL 0x0042f870
void PBMap::DrawBalls()
{
    for (int i = 0; i < PB_MAX_BALLS; i++) {
        PBBall* b = &g_balls[i];
        if (b->m_active) {
            float r = 380.0f;
            g_frontBuf->Invalidate(&b->m_rect);
            Vec3 s;
            DrawCircle(b->m_pos, &r, b->m_state ? 0x17c42 : 0x17c5f, &s);
            b->m_rect.x = (int)(s.x - r);
            b->m_rect.y = (int)(s.y - r);
            b->m_rect.w = b->m_rect.h = (int)(r + r + 1.0f);
        } else if (b->m_rect.x && b->m_rect.y) {
            g_frontBuf->Invalidate(&b->m_rect);
            b->m_rect.y = 0;
            b->m_rect.x = 0;
        }
    }
}

// Draws each flipper's current pivot and tip circles and its two edge segments, at the pivot's z,
// and accumulates the screen bounds into the flipper's m_rect for next frame's invalidate.
// FUNCTION: PINBALL 0x0042f980
void PBMap::DrawFlippers()
{
    if (!m_enabled)
        return;
    g_backBuf->SetColor(0x16ca5);
    for (int i = 0; i < g_numFlippers; i++) {
        PBFlipper* f = g_flippers[i];
        if (f->m_rect.w) {
            TBRect r(f->m_rect.x, f->m_rect.y, f->m_rect.w, f->m_rect.h);
            g_frontBuf->Invalidate(&r);
        } else {
            f->m_rect.y = 999;   // start the min bounds high
            f->m_rect.x = 999;
        }
        Vec3 p;
        p.x = f->m_curPivotC.c.x;
        p.y = f->m_curPivotC.c.y;
        p.z = f->m_pivot.z;
        float r = f->m_curPivotC.r;
        int maxX = -999;
        int maxY = -999;
        Vec3 s;
        DrawCircle(p, &r, 0x16ca5, &s);
        if (s.x - r < f->m_rect.x)
            f->m_rect.x = (int)(s.x - r);
        if (s.x + r > maxX)
            maxX = (int)(s.x + r);
        if (s.y - r < f->m_rect.y)
            f->m_rect.y = (int)(s.y - r);
        if (s.y + r > maxY)
            maxY = (int)(s.y + r);

        p.x = f->m_curTipC.c.x;
        p.y = f->m_curTipC.c.y;
        p.z = f->m_pivot.z;
        r = f->m_curTipC.r;
        DrawCircle(p, &r, 0x16ca5, &s);
        if (s.x - r < f->m_rect.x)
            f->m_rect.x = (int)(s.x - r);
        if (s.x + r > maxX)
            maxX = (int)(s.x + r);
        if (s.y - r < f->m_rect.y)
            f->m_rect.y = (int)(s.y - r);
        if (s.y + r > maxY)
            maxY = (int)(s.y + r);

        p.x = f->m_curSeg1.a.x;
        p.y = f->m_curSeg1.a.y;
        p.z = f->m_pivot.z;
        if (!ToScreen(m_table, p))
            return;
        Vec3 a = p;
        p.x = f->m_curSeg1.b.x;
        p.y = f->m_curSeg1.b.y;
        p.z = f->m_pivot.z;
        if (!ToScreen(m_table, p))
            return;
        Vec3 b = p;
        {
            TBRect l((int)a.x, (int)a.y, (int)b.x, (int)b.y);
            g_backBuf->DrawLine(&l);
        }
        if (a.x - r < f->m_rect.x)
            f->m_rect.x = (int)(a.x - r);
        if (b.x - r < f->m_rect.x)
            f->m_rect.x = (int)(b.x - r);
        if (a.x + r > maxX)
            maxX = (int)(a.x + r);
        if (b.x + r > maxX)
            maxX = (int)(b.x + r);
        if (a.y - r < f->m_rect.y)
            f->m_rect.y = (int)(a.y - r);
        if (b.y - r < f->m_rect.y)
            f->m_rect.y = (int)(b.y - r);
        if (a.y + r > maxY)
            maxY = (int)(a.y + r);
        if (b.y + r > maxY)
            maxY = (int)(b.y + r);

        p.x = f->m_curSeg2.a.x;
        p.y = f->m_curSeg2.a.y;
        p.z = f->m_pivot.z;
        if (!ToScreen(m_table, p))
            return;
        a = p;
        p.x = f->m_curSeg2.b.x;
        p.y = f->m_curSeg2.b.y;
        p.z = f->m_pivot.z;
        if (!ToScreen(m_table, p))
            return;
        b = p;
        {
            TBRect l((int)a.x, (int)a.y, (int)b.x, (int)b.y);
            g_backBuf->DrawLine(&l);
        }
        if (a.x - r < f->m_rect.x)
            f->m_rect.x = (int)(a.x - r);
        if (b.x - r < f->m_rect.x)
            f->m_rect.x = (int)(b.x - r);
        if (a.x + r > maxX)
            maxX = (int)(a.x + r);
        if (b.x + r > maxX)
            maxX = (int)(b.x + r);
        if (a.y - r < f->m_rect.y)
            f->m_rect.y = (int)(a.y - r);
        if (b.y - r < f->m_rect.y)
            f->m_rect.y = (int)(b.y - r);
        if (a.y + r > maxY)
            maxY = (int)(a.y + r);
        if (b.y + r > maxY)
            maxY = (int)(b.y + r);

        f->m_rect.w = maxX - f->m_rect.x;
        f->m_rect.h = maxY - f->m_rect.y;
    }
}

// FUNCTION: PINBALL 0x00430060
void PBMap::Pan(int up, int down, int left, int right)
{
    Vec3 pos = m_table->m_camera->m_pos;
    float step = kMoveStep;
    if (KeyDown(VK_SHIFT))
        step *= 4.0f;
    if (up) {
        pos.y += step;
        m_table->m_camera->SetPos(pos);
        g_map->Redraw();
    } else if (down) {
        pos.y -= step;
        m_table->m_camera->SetPos(pos);
        g_map->Redraw();
    }
    if (right) {
        pos.x += step;
    } else if (left) {
        pos.x -= step;
    } else {
        return;
    }
    m_table->m_camera->SetPos(pos);
    g_map->Redraw();
}

// Scales the camera zoom by 1.05 (up) or 0.95 (down) per call, 1.2/0.8 with Shift; left/right unused.
// FUNCTION: PINBALL 0x00430170
void PBMap::Zoom(int up, int down, int left, int right)
{
    float k = 0.05f;
    if (KeyDown(VK_SHIFT))
        k = 0.2f;
    if (up)
        k = k + 1.0f;
    else if (down)
        k = 1.0f - k;
    else
        return;
    m_table->m_camera->Zoom(k);
    g_map->Redraw();
}

// FUNCTION: PINBALL 0x004301f0
void PBMap::MoveTarget(int up, int down, int left, int right)
{
    Vec3 t = m_table->m_camera->m_target;
    float step = kMoveStep;
    if (KeyDown(VK_SHIFT))
        step *= 4.0f;
    if (up) {
        t.y += step;
        m_table->m_camera->SetTarget(t);
        g_map->Redraw();
    }
    if (down) {
        t.y -= step;
        m_table->m_camera->SetTarget(t);
        g_map->Redraw();
    }
    if (right) {
        t.x += step;
        m_table->m_camera->SetTarget(t);
        g_map->Redraw();
    }
    if (left) {
        t.x -= step;
        m_table->m_camera->SetTarget(t);
        g_map->Redraw();
    }
}
