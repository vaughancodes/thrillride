// Overhead debug map of the loaded table (Pinball.exe 0x0042ebf0..0x00430340, src/pinball/pbmap.cpp).
// One instance (0x10 bytes) lives at g_map (0x0048974c, other headers call it g_options/g_48974c);
// while m_enabled the normal playfield drawing is skipped and the table's wire geometry, flipper
// outlines and balls are drawn instead; arrows + Ctrl/Alt/T zoom, pan and move the camera target.
#ifndef PBMAP_H
#define PBMAP_H

#include "pinball/pbcore.h"
#include "pinball/tbbuffer.h"

class PBMap {
public:
    PBMap();                                            // 0x0042ebf0
    void Redraw();                                      // 0x0042ec10
    void DrawWire(int index, int onlyPoly);             // 0x0042ed50
    void DrawCircle(Vec3 c, float* radius, unsigned int color, Vec3* screen);   // 0x0042f1e0
    void DrawLine(Vec3 a, Vec3 b, unsigned int color);  // 0x0042f3d0
    void Update();                                      // 0x0042f4c0
    void DrawBalls();                                   // 0x0042f870
    void DrawFlippers();                                // 0x0042f980
    void Pan(int up, int down, int left, int right);    // 0x00430060
    void Zoom(int up, int down, int left, int right);   // 0x00430170
    void MoveTarget(int up, int down, int left, int right);   // 0x004301f0

    TBBuffer* m_buf;         // +0x00
    PBTable* m_table;        // +0x04
    int m_selected;          // +0x08 wire drawn highlighted (-1 none)
    char m_showNormals;      // +0x0c
    char m_enabled;          // +0x0d
    char m_dirty;            // +0x0e full redraw needed
    char m_0f;
};

extern PBMap* g_map;         // 0x0048974c

#endif
