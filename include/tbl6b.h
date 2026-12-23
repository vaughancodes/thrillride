// Tbl6B.dll (Thrillride table, part B: shots record track pieces that are replayed as a ride), reconstructed.
#ifndef TBL6B_H
#define TBL6B_H

#include "tblapi.h"

// Saved/restored game state, registered with the game via TblApi::Zero (0x3ef4 bytes).
struct TblStateB {
    TblOptions* opts;   // +0x00
    int mode;           // +0x04 0 building, 1 build time over, 2 station hit, 3 replay, 4 done
    char started;       // +0x08
    int timer;          // +0x0c game timer (ball lock while running)
    int endTimer;       // +0x10 30.9 s build timer -> StartReplay
    int refreshTimer;   // +0x14
    int outCount;       // +0x18
    char tilt;          // +0x1c
    char lightsOn;      // +0x1d
    char stationHit;    // +0x1e
    int animSpeed;      // +0x20 track-piece animation speed (15, 30 on table 16)
    int newShotCount;   // +0x24 shots that differed from the previous one
    int frame;          // +0x28
    int lastLight;      // +0x2c light (1..8) of the last shot
    int light[8];       // +0x30 per shot light: 0 on, 1/2 off, 3 last shot
    int hits;           // +0x50
    int launchState;    // +0x54 1 from TableStart, 2 on a later LaunchBall, 3 once the ball is fired
    int anim;           // +0x58
    int lastHit;        // +0x5c object id of the previous shot
    int mult;           // +0x60 score multiplier (x2 per repeated shot)
    int streak;         // +0x64
    int pieceCount;     // +0x68 entries in pieces
    int playIdx;        // +0x6c next pieces entry to play
    int playingPiece;   // +0x70
    int pieces[4000];   // +0x74 recorded track-piece animation ids
};

#endif
