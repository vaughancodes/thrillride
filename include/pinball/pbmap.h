// Overhead debug map of the loaded table (Pinball.exe, src/pinball/pbmap.cpp).
// One instance (0x10 bytes) lives at g_map (other headers call it g_map/g_map)
// while m_enabled the normal playfield drawing is skipped and the table's wire geometry, flipper
// outlines and balls are drawn instead; arrows + Ctrl/Alt/T zoom, pan and move the camera target.
#ifndef PBMAP_H
#define PBMAP_H

#include "pinball/pbcore.h"
#include "pinball/tbbuffer.h"

class PBMap {
public:
    PBMap();
    void Redraw();
    void DrawWire(int index, int onlyPoly);
    void DrawCircle(Vec3 c, float* radius, unsigned int color, Vec3* screen);
    void DrawLine(Vec3 a, Vec3 b, unsigned int color);
    void Update();
    void DrawBalls();
    void DrawFlippers();
    void Pan(int up, int down, int left, int right);
    void Zoom(int up, int down, int left, int right);
    void MoveTarget(int up, int down, int left, int right);

    TBBuffer* m_buf;         // +0x00
    PBTable* m_table;        // +0x04
    int m_selected;          // +0x08 wire drawn highlighted (-1 none)
    char m_showNormals;      // +0x0c
    char m_enabled;          // +0x0d
    char m_dirty;            // +0x0e full redraw needed
    char pad0f;
};

extern PBMap* g_map;

#endif
