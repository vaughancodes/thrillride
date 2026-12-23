// pbtabledesc.h: the table DLL's description block as Pinball.exe reads it. InitTable() hands
// back a pointer to it (g_tableDLL, 0x0048940c). Same layout and field names as TableDesc in
// include/tbl6main.h / tbl6a.h / tbl6b.h (the DLL side).
#ifndef PINBALL_PBTABLEDESC_H
#define PINBALL_PBTABLEDESC_H

class PBBall;
struct TableDesc {
    int tableNum;           // +0x00 1 = main table (pull-back plunger, auto serve), 2 Tbl6A, 3 Tbl6B
    int animCycle;          // +0x04
    int numLights;          // +0x08 lamps PBLight_Reset gets at table start
    unsigned numAmbients;   // +0x0c variants in <table>4.TBA played at random (PlayAmbient)
    int param10;            // +0x10 not read by Pinball.exe
    int launchSound;        // +0x14 plunger launch sound
    int plungerSound;       // +0x18 plays while the plunger is pulled back
    float launchMin;        // +0x1c launch power at the shortest pull
    float launchMax;        // +0x20 launch power at the full pull
    void (__cdecl* Start)(int mode, int param);                        // +0x24 TableStart
    void (__cdecl* NewBall)(PBBall* b);                                // +0x28 TableNewBall
    void (__cdecl* Save)();                                            // +0x2c SaveTableState
    void (__cdecl* Tilt)();                                            // +0x30 TableTilt
    void (__cdecl* Update)();                                          // +0x34 TableUpdate (per frame)
    void (__cdecl* End)();                                             // +0x38 TableEnd
    int (__cdecl* Cheat)(const char* code, int* sound, int* msg, char** str); // +0x3c TableCheat
    void (__cdecl* Sounds)(int on);                                    // +0x40 TableSounds (table music on/off)
    void (__cdecl* FlipperKey)(int side);                              // +0x44
    void* Query;                                                       // +0x48 TableQuery
    void (__cdecl* BallStuck)(PBBall* b);                              // +0x4c TableBallStuck
    int param50;            // +0x50 not read by Pinball.exe
    int music;              // +0x54 default ambient loop (4000.. stream)
    int maxSavedBalls;      // +0x58
    int extraBallSound;     // +0x5c
    int extraBallLamp;      // +0x60 (-1 none)
    int extraBallMusic;     // +0x64
    int revision;           // +0x68 logic revision, must equal the .PIN file's
};
extern TableDesc* g_tableDLL;        // 0x0048940c

#endif
