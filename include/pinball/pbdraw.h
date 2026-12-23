#ifndef PBDRAW_H
#define PBDRAW_H

#include "pinball/pbdraw_tb.h"
#include "pinball/pbscore.h"

struct PBBall               // 0xf0 bytes; owned by another package, only fields used here
{
    char pad00[0x78];
    int active;             // 0x78
    int type;               // 0x7c
    char pad80[0xac - 0x80];
    TBRect rect;            // 0xac
    TBRect prevRect;        // 0xbc
    char padcc[0xf0 - 0xcc];
};

// Globals from other files (provisional names; address in name where unknown)
extern int g_curTime;              // 0x004893f4
extern PBBall* g_balls;            // 0x0047bb58
extern TBAnim* g_obstructionAnim;       // 0x0047bb74
extern TBAnim* g_ambientAnim;       // 0x0047bb78
extern TBAnim* g_lightAnim;       // 0x0047bb7c
extern TBAnim* g_flipperAnim;       // 0x0047bb80
extern TBAnim* g_sparkleAnim;      // 0x0047bb88
extern char g_tilted;          // 0x0047bb95
extern char g_sparklesOn;          // 0x0047c0bc

struct PBDrawItem           // 0x2c bytes, 500 of them
{
    TBRect rect;            // 0x00
    PBBall* ball;           // 0x10
    TBImageList* images;    // 0x14
    TBAnim* anim;           // 0x18
    int frame;              // 0x1c
    int key;                // 0x20  z * 1024 + insertion index
    int z;                  // 0x24
    unsigned int flags;     // 0x28
};

struct PBObject             // 100 bytes, table object
{
    char pad[0x54];
    int animId;             // 0x54
    int baseFrame;          // 0x58
    int numFrames;          // 0x5c
    char pad60[100 - 0x60];
};

struct PBView               // 0x00489408 points at one (table description)
{
    int numObjects;         // 0x00
    int numVerts;           // 0x04 (pbcore.h PBTable)
    int verts;              // 0x08 Vec3*
    PBObject* objects;      // 0x0c
    char pad10[0x2c - 0x10];
    int width;              // 0x2c
    int height;             // 0x30
    TBRect rect;            // 0x34
};
struct PBOptions            // 0x0048974c
{
    char pad[0xd];
    char noDraw;            // 0x0d
};
#include "pinball/pbtabledesc.h"   // TableDesc* g_tableDLL (0x0048940c)

// g_scoreBoard (0x00489438, ScoreBoardContainer): pinball/pbscore.h
struct PBFlipperDraw { TBRect rect; char pad[0x114 - 0x10]; char dirty; };
extern PBFlipperDraw** g_flippers;     // 0x004769f8
extern int g_numFlippers;               // 0x0047bb68
extern int g_tbBitmapOption;               // 0x00489b04

struct PBMask               // per-frame list of set pixels: count (x,y) byte pairs
{
    int count;
    char* pts;
};
extern PBMask* g_ballMask;         // 0x00479b6c
extern int g_ballMaskCount;        // 0x00479b70
extern PBMask* g_ballAnti;         // 0x00479b74
extern int g_ballAntiCount;        // 0x00479b78

// other packages
void __fastcall TBFatal(const char* msg, bool a);                  // 0x0042e4d0
const char* __fastcall PBGetString(int id);                       // 0x00429c80
TBRect* __fastcall PBDrawText(TBBuffer* buf, int a, int x, int y, const char* text,
                              const char* font, int flags);       // 0x004099d0
void __cdecl TBError(const char* fmt, ...);                        // 0x00402040
TBImageList* __fastcall TBLoadImages(const char* name, int a);     // 0x00433630
unsigned int __fastcall TBMapColor(TBBuffer* buf, unsigned int rgb); // 0x0042e1d0

extern PBObject* g_objects;        // 0x00489414
extern TBBuffer* g_backBuf;        // 0x00489428
extern TBBuffer* g_frontBuf;       // 0x00489424
extern PBView* g_view;             // 0x00489408
extern PBOptions* g_map;       // 0x0048974c
extern PBBall* g_curBall;          // 0x0047c3a0

extern int g_sinTable[];           // 0x00466a18
extern int g_bitDepth;             // 0x0047b754
extern short* g_zBuffer;           // 0x0047b128
extern unsigned char g_remap[256]; // 0x00478538
extern int g_detailLevel; // 0x0047b75c
extern int g_antiAlias;            // 0x0047b66c
extern TBImageList* g_ballImages;  // 0x0047bb84               // 0x0047b75c
extern TBRect g_drawRect;          // 0x00479600
extern PBDrawItem* g_drawItems;    // 0x00478638
extern int g_drawCount;            // 0x00479b68

void __fastcall PBDraw_Init();
void __fastcall PBDraw_Free();   // 0x00415c50
void __fastcall PBDraw_AddImage(TBRect* r, int z, TBImageList* images, int frame, unsigned int flags);
void __fastcall PBDraw_AddAnim(TBRect* r, int z, TBAnim* anim, int frame, unsigned int flags);
void __fastcall PBDraw_Reset();
int __cdecl PBDraw_Compare(const void* a, const void* b);
void __fastcall PBDraw_Flush();   // 0x00415dc0
void __fastcall PBDraw_Dirty(TBBuffer* buf, int x, int y, int w, int h, bool clip, unsigned int restore);
bool __fastcall PBDraw_ClipToBall(PBBall* ball);
void __fastcall PBDraw_Restore(TBRect* r, unsigned int flags);
void __fastcall PBDraw_BallShadow(PBBall* ball, int frame, int z);
void __fastcall PBDraw_Ball(PBBall* ball, int frame, int z);
void __fastcall PBDraw_DirtyFlipper(int i, TBRect* r);
void __fastcall PBDraw_LoadBackground(const char* name);
void __fastcall PBDraw_Message(int id);
void __fastcall PBDraw_Light(int seq, int frame, bool erase);
void __fastcall PBDraw_BuildRemap(TBPalette* pal);   // 0x004169a0
void __fastcall PBDraw_LoadBallAnti();
void __fastcall PBDraw_FreeBallAnti();
void __fastcall PBDraw_LoadBallMask();
void __fastcall PBDraw_FreeBallMask();
void __fastcall PBDraw_Reflect(TBImage* img, int frame, int x, int y, int unused);
TBImage* __fastcall PBDraw_Reflect16(TBImage* img, int frame, int x, int y);
void __fastcall PBDraw_AntiAlias16(TBBuffer* buf, int frame, int x, int y, int z);
void __fastcall PBDraw_AntiAlias(TBBuffer* buf, int frame, int x, int y, int z);

void __fastcall DirtyFlippersInRect(TBRect* r);  // 0x00404770 (pbflip)
// 0x00416720
void __fastcall PBDraw_Frame(int frame, TBAnim* anim, unsigned int flags, int x, int y, int z);

#endif
