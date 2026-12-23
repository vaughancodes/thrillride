// Tbl6A.dll (Thrillride table, part A: roller-coaster cars and rocks, the drop targets), reconstructed.
#ifndef TBL6A_H
#define TBL6A_H

#include "tblapi.h"

// One point of a coaster path (0x14 bytes).
struct PathPt {
    Vec3 pos;        // +0x00
    float weight;    // +0x0c (1.0 in all data)
    float len;       // +0x10 distance to the next point (computed at init)
};

// Coaster path (12 bytes), table at 0x10009428.
struct PathDef {
    int type;        // +0x00 0..7
    PathPt* pts;     // +0x04
    int count;       // +0x08
};

// Rock (drop target; table objects Rock_*, see Collide_Rock_) (0x28 bytes), array at 0x1000a578 indexed 1..15.
struct Rock {
    int pad00[2];
    Vec3 pos;        // +0x08
    int state;       // +0x14 1 = up
    int want;        // +0x18
    int obj;         // +0x1c table object id (index + 4)
    int raiseTimer;  // +0x20 timer that schedules the re-raise
    char raisePending; // +0x24
    char animating;  // +0x25 raise/drop animation playing
};

// Coaster car (0x40 bytes), array at 0x1000a230.
struct Car {
    char active;     // +0x00
    char moving;     // +0x01
    int track;       // +0x04
    float clock;     // +0x08 advanced by clockStep every frame
    float clockStep; // +0x0c
    PathDef* path;   // +0x10
    float segPos;    // +0x14
    float speed;     // +0x18
    int pad1c;
    double lastHit;  // +0x20
    Vec3 pos;        // +0x28
    Vec3 prevPos;    // +0x34

    bool Advance(float delta, float* rem);
    void HitBall(PBBall* ball);
    bool Blocked(int rock);
    void Update();
};

#endif
