// pbtblapi.h: game-side services used by the table code (0x00424fa0-0x00425bb0) and the
// saved-game / file-dialog code (pbsave.cpp, 0x00425bb0-0x00426420). Names provisional.
#ifndef PBTBLAPI_H
#define PBTBLAPI_H

#include <stddef.h>
#include <string.h>

// ---- globals ----
struct PBBallObj;
extern PBBallObj* g_curBall;      // 0x0047c3a0
extern char* g_balls;             // 0x0047bb58 (0xf0 each)
extern int g_47bb68;              // zone count
extern char* g_489414;            // light array (100 each)
extern int g_47b754, g_47b758;    // display depth/mode
extern int g_47c1a0, g_47c1a4;
extern char g_47c05c[];           // 0x340-byte game state block (copy of 0x0047b610)

class TBRandom2 { public: unsigned int Next(int range); };   // 0x00433440 (TBRandom in pbsys.h)
extern TBRandom2 g_rand;              // 0x00489a18
class PBRng { public: virtual void v0(); virtual void v4(); virtual void Seed(unsigned int s);
    virtual void vc(); virtual int Next(int range); int m_state; };    // per-player per-channel generators
// PBRng objects are 8 bytes (vptr + state), stored inline. Declared as raw storage here: with
// the complete type MSVC devirtualizes the call, the original goes through the vtable.
struct PBRngStore { int vptr, state; };
extern PBRngStore g_playerRng[4][16];  // 0x0047bbc4
extern int g_47c090;                  // networked/synced random flag
extern int g_numPlayers;              // 0x0047bdc4
extern int g_curPlayer;               // 0x0047bdc8
struct PBZone { char pad[0xe4]; float f0e4; char pad2[0x114 - 0xe8]; char dirty; };
extern PBZone** g_zones;              // 0x004769f8
struct PBGameInfo { char pad[0x59]; bool f59; };
extern PBGameInfo* g_gameInfo;        // 0x00489434
void __fastcall PBQueueMusic(int a, int b, int c);   // 0x00427ec0
int __fastcall PBAnim_Find(int id);   // 0x00415820

struct PBVec3 {
    float x, y, z;
    PBVec3() {}
    PBVec3(float ax, float ay, float az) { x = ax; y = ay; z = az; }
    PBVec3 operator+(PBVec3 o) const { PBVec3 r; r.x = o.x + x; r.y = o.y + y; r.z = o.z + z; return r; }
    PBVec3 operator*(double s) const { return PBVec3(x * s, y * s, z * s); }
    PBVec3 operator*(float s) const { return PBVec3(x * s, y * s, z * s); }
};
struct PBTableDesc { int f00, f04; PBVec3* verts; };   // g_489408 (pbdraw.h PBView)
extern PBTableDesc* g_tableDesc;       // 0x00489408
struct PBPoly { unsigned short idx[6]; };              // 0xffff-terminated vertex list
// 0x004254f0 is called with the light index in ecx and a hidden return pointer on the stack,
// i.e. like a thiscall member returning a struct; modelled as a member of a dummy class.
class PBLightIndex { public: PBVec3 Center(); };
struct PBLightObj { char pad[0x24]; int numPolys; PBPoly* polys; };

// ---- other packages (provisional names) ----
int __fastcall TBPumpMessages(int a, int b);     // 0x00435ae0
void __fastcall PBQuit();                        // 0x00429130
void __fastcall TBSoundIdle();                   // 0x004375d0
void __fastcall TB_4383c0(int a);                // 0x004383c0
void __fastcall TB_438730(int a, int b);         // 0x00438730
extern bool g_47bb91;                            // paused / in menu
void __fastcall PB_429520();                     // 0x00429520
void __fastcall PB_415dc0();                     // 0x00415dc0
void __fastcall PBInetScore_42b300(bool a);      // 0x0042b300
void __fastcall PBFlip_406ff0(unsigned int t);   // 0x00406ff0
void __fastcall PB_429a10();                     // 0x00429a10
void __fastcall PB_415100();                     // 0x00415100
void __fastcall PBLight_Update();                // 0x00417790
void __fastcall PB_428ab0();                     // 0x00428ab0
void __fastcall PBObjAnim_Update();              // 0x00417e90
void __fastcall PB_402e40();                     // 0x00402e40
void __fastcall PB_4045f0();                     // 0x004045f0
void __fastcall PBAnim_UpdateAll();              // 0x00415220
void __fastcall PBSparkle_UpdateAll();           // 0x004158f0
void __fastcall PB_426cf0();                     // 0x00426cf0
bool __fastcall PBApi_ReloadTable();             // 0x00425a20
void __fastcall PB_42ac90();                     // 0x0042ac90
void __fastcall PB_42f4c0(int opts);             // 0x0042f4c0
extern int g_48974c;                             // options
void __fastcall PBInit_427b20();                 // 0x00427b20
void __fastcall PB_402410();                     // 0x00402410
void __fastcall TBSound_Load(int id);            // 0x00441290
void __fastcall TBSound_Unload(int id);          // 0x004412b0
class TBAnim2 {
public:
    int FindSequence(int seq);                   // 0x00431760
    int NumFrames(int seq);                      // 0x004317b0
    void SetId(int id);                          // 0x00431970
};
TBAnim2* __fastcall TBLoadAnim2(const char* name, void* x);   // 0x00431100
void __fastcall PBAnim_DeferRelease2(TBAnim2* a, int count);  // 0x004158b0
void __fastcall PBDraw_Frame2(int frame, TBAnim2* anim, unsigned int flags, int x, int y, int z); // 0x00416720
extern TBAnim2* g_anim47bb74;
extern TBAnim2* g_anim47bb78;
extern TBAnim2* g_anim47bb7c;
extern TBAnim2* g_anim47bb80;
struct PBAnimSlot2 { TBAnim2* anim; int id; int seq; int f0c, f10; int baseFrame; int frame;
    int f1c, f20, f24, f28, f2c, f30, f34; int x, y, z; unsigned int drawFlags; };
PBAnimSlot2* __fastcall PBAnim_GetSlot2(int id);  // 0x004151f0
void __fastcall PBAnim_Stop2(int id);             // 0x00415790
void __fastcall PBDraw_AddAnim2(void* r, int z, TBAnim2* a, int frame, unsigned int flags); // 0x00415c70
class ScoreBoardContainer;                           // pinball/pbscore.h
extern ScoreBoardContainer* g_scoreBoard;           // 0x00489438

// ---- game / player state (0x0047bb58.. block, owner pbsys) ----
struct PBPlayerRec {            // 0xa0 bytes, 4 at 0x0047bdd0; g_gameInfo points at the current one
    int f00, f04, f08, f0c, f10;
    char table[0x20];           // +0x14 table name
    char name[0x20];            // +0x34 player name
    int f54;
    bool f58, f59;
    char pad5a[2];
    int f5c;
    int f60, f64, f68, f6c, f70, f74, f78, f7c;
    int f80;                    // +0x80 load mode (1 = from saved game, 2 = new)
    int f84, f88, f8c, f90, f94, f98, f9c;
};
extern PBPlayerRec g_players[4];        // 0x0047bdd0
extern PBPlayerRec* g_curPlayerRec;     // 0x00489434 (same as g_gameInfo)
struct PBSettings { char pad[0x2a0]; char names[4][0x28]; char pad2[0x340 - 0x340]; };
extern PBSettings g_settings;           // 0x0047b610 (pbint.h PBPrefs, 0x340 bytes)
extern PBSettings g_gameSettings;       // 0x0047c05c (copy used by the running game)
extern int g_47c06c;                    // = g_gameSettings + 0x10 (numBalls)
extern int g_tableLoadMode;             // 0x0047bb6c (-1 none, 1 saved game, 2 new)
extern int g_47bb70;
extern int g_47bb8c, g_47bb98, g_47bba4, g_47c058;
extern bool g_47bb90, g_47bb93, g_47bb94, g_47bbc0, g_47bbc2, g_47bbc3, g_47c050;
class TBRandom3 { public: void Seed(unsigned int s); };   // 0x00433410
extern TBRandom3 g_randSeed;            // 0x00489a18
char* __fastcall TBStrCpy(char* dst, const char* src);   // 0x00433110
void __fastcall PB_402800();            // 0x00402800
void __fastcall PB_427ea0();            // 0x00427ea0
void __fastcall PB_427d70();            // 0x00427d70
void __fastcall PB_415ba0();            // 0x00415ba0
void __fastcall PB_418000();            // 0x00418000
bool __fastcall PBInit_LoadTable();     // 0x00428020

// ---- 0x004258b0 ----
class TBFontRes { public: virtual void Release(); };       // TBFont (pbint.h)
TBFontRes* __fastcall TBLoadFont(const char* name);         // 0x00435d90
class TBDrawBuf {                                            // TBBuffer (tbbuffer.h)
public:
    virtual void v00(); virtual void v04(); virtual void v08(); virtual void v0c();
    virtual void v10(); virtual void v14(); virtual void v18(); virtual void v1c();
    virtual void v20(); virtual void v24(); virtual void v28(); virtual void v2c();
    virtual void v30(); virtual void v34(); virtual void v38(); virtual void v3c();
    virtual void v40();
    virtual void AddDirty(int x, int y, int w, int h, int a);   // +0x44
    static TBDrawBuf* __fastcall SetCurrent(TBDrawBuf* b);      // 0x00418db0
    unsigned int SetColor(unsigned int c);                       // 0x0041acc0
};
extern TBDrawBuf* g_backBuf2;                                    // 0x00489428
unsigned int __fastcall TBMapColor2(TBDrawBuf* b, unsigned int rgb);   // 0x0042e1d0
const char* __fastcall PBGetString(int id);                      // 0x00429c80
extern TBFontRes* g_msgFont;                                     // 0x0047b1c4

// ---- 0x00424fa0 (Tbl6aRaft.h) ----
class RaftBuffer {                       // TBBuffer (tbbuffer.h), 0x60 bytes
public:
    RaftBuffer(int w, int h, int depth, int alloc);   // 0x00418a30
    virtual ~RaftBuffer();
    char pad[0x5c];
};
struct RaftImage { short w, h; short xs, ys; char* bits; int f0c, f10; };   // TBImage, 0x14
struct RaftPoint { int x, y; RaftPoint() {} ~RaftPoint() {} };
class RaftImages {                       // TBImageList
public:
    virtual void Release();
    int f04, f08, f0c, f10, f14, f18;
    int count;          // +0x1c
    int f20, f24;
    RaftImage* images;  // +0x28
    int f2c, f30, f34;
    RaftPoint* hot;     // +0x38
};
RaftImages* __fastcall TBLoadImages2(const char* name, int a);   // 0x00433630
class PBCamera { public: int Project(PBVec3* p); };   // 0x00401ed0
struct PBTableDesc2 { char pad[0x50]; PBCamera* camera; };
extern PBTableDesc2* g_tableDesc2;       // 0x00489408
struct RaftRect { int x, y, w, h; RaftRect(int ax, int ay, int aw, int ah) { x = ax; y = ay; w = aw; h = ah; } ~RaftRect() {} };
void __fastcall PBDraw_AddImage2(RaftRect* r, int z, RaftImages* images, int frame, unsigned int flags); // 0x00415c70
struct RaftObj { char pad[8]; float frame; char pad2[0x28 - 0xc]; PBVec3 pos; };
extern RaftImages* g_raftImg;            // 0x0047b1b8
extern RaftImages* g_raftImgA;           // 0x0047b1bc
extern RaftBuffer* g_raftBuf;            // 0x0047b1c0
extern RaftBuffer* g_47b148;
extern int g_detail;                     // 0x0047c1a8
struct RaftOffset { int x, y; };
extern RaftOffset g_raftOffset[12];       // 0x00467370
bool __fastcall PBAssert(bool cond, bool fatal, const char* file, int line, const char* msg);  // 0x0042e390

#endif
