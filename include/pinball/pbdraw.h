#ifndef PBDRAW_H
#define PBDRAW_H

#include "pinball/pbdraw_tb.h"
#include "pinball/pbscore.h"
#include "pinball/pbmap.h"     // PBMap g_map; pbcore.h: PBBall, PBWire, PBTable g_table, PBFlipper g_flippers


// Globals from other files (provisional names; address in name where unknown)
extern int g_curTime;
extern TBAnim* g_obstructionAnim;
extern TBAnim* g_ambientAnim;
extern TBAnim* g_lightAnim;
extern TBAnim* g_flipperAnim;
extern TBAnim* g_sparkleAnim;
extern bool g_tilted;
extern char g_sparklesOn;

struct PBDrawItem           // 0x2c bytes, 500 of them
{
    TBRect rect;            // 0x00
    PBBall* ball;           // 0x10
    TBBitmapTable* images;    // 0x14
    TBAnim* anim;           // 0x18
    int frame;              // 0x1c
    int key;                // 0x20  z * 1024 + insertion index
    int z;                  // 0x24
    unsigned int flags;     // 0x28
};

#include "pinball/pbtabledesc.h"   // TableDesc* g_tableDLL

// g_scoreBoard (ScoreBoardContainer): pinball/pbscore.h
extern int g_numFlippers;
extern unsigned int g_tbBitmapOption;      // TBBitmapTable::Load flags (TBSetBitmapOption)

struct PBMask               // per-frame list of set pixels: count (x,y) byte pairs
{
    int count;
    char* pts;
};
extern PBMask* g_ballMask;
extern int g_ballMaskCount;
extern PBMask* g_ballAnti;
extern int g_ballAntiCount;

// other packages
void __fastcall TBFatal(const char* msg, bool a);
const char* __fastcall PBGetString(int id);
TBRect* __fastcall PBDrawText(TBBuffer* buf, int a, int x, int y, const char* text,
                              const char* font, int flags);
void __cdecl TBError(const char* fmt, ...);
unsigned int __fastcall TBMapColor(TBBuffer* buf, unsigned int rgb);

extern TBBuffer* g_backBuf;
extern TBBuffer* g_frontBuf;
extern PBWire* g_objects;

extern int g_sinTable[];
extern int g_bitDepth;
extern short* g_zBuffer;
extern unsigned char g_remap[256];
extern int g_detailLevel;
extern int g_antiAlias;
extern TBBitmapTable* g_ballImages;
extern TBRect g_drawRect;
extern PBDrawItem* g_drawItems;
extern int g_drawCount;

void __fastcall PBDraw_Init();
void __fastcall PBDraw_Free();
void __fastcall PBDraw_AddImage(TBRect* r, int z, TBBitmapTable* images, int frame, unsigned int flags);
void __fastcall PBDraw_AddAnim(TBRect* r, int z, TBAnim* anim, int frame, unsigned int flags);
void __fastcall PBDraw_Reset();
int __cdecl PBDraw_Compare(const void* a, const void* b);
void __fastcall PBDraw_Flush();
void __fastcall PBDraw_Dirty(TBBuffer* buf, int x, int y, int w, int h, bool clip, unsigned int restore);
bool __fastcall PBDraw_ClipToBall(PBBall* ball);
void __fastcall PBDraw_Restore(TBRect* r, unsigned int flags);
void __fastcall PBDraw_BallShadow(PBBall* ball, int frame, int z);
void __fastcall PBDraw_Ball(PBBall* ball, int frame, int z);
void __fastcall PBDraw_DirtyFlipper(int i, TBRect* r);
void __fastcall PBDraw_LoadBackground(const char* name);
void __fastcall PBDraw_Message(int id);
void __fastcall PBDraw_Light(int seq, int frame, bool erase);
void __fastcall PBDraw_BuildRemap(TBPalette* pal);
void __fastcall PBDraw_LoadBallAnti();
void __fastcall PBDraw_FreeBallAnti();
void __fastcall PBDraw_LoadBallMask();
void __fastcall PBDraw_FreeBallMask();
void __fastcall PBDraw_Reflect(TBBitmap* img, int frame, int x, int y, int unused);
TBBitmap* __fastcall PBDraw_Reflect16(TBBitmap* img, int frame, int x, int y);
void __fastcall PBDraw_AntiAlias16(TBBuffer* buf, int frame, int x, int y, int z);
void __fastcall PBDraw_AntiAlias(TBBuffer* buf, int frame, int x, int y, int z);

void __fastcall DirtyFlippersInRect(TBRect* r);  // pbflip
// PBDraw_Frame
void __fastcall PBDraw_Frame(int frame, TBAnim* anim, unsigned int flags, int x, int y, int z);

#endif
