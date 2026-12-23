// Declarations used only by pbinthigh/pbinthint/pbintmain (pbint package).
#ifndef PBINT_SCREENS_H
#define PBINT_SCREENS_H

#include "pinball/pbint.h"

int __fastcall TBTextCount(UINT base);                         // 0x00437420
bool __fastcall GetScoreLine(char* out, int net, int idx);     // 0x0040b070
void __fastcall SetMainMarquee(const char* text, const char* font); // 0x0040df50

void __fastcall TBRedrawItem(int id);                         // 0x00440100
void __fastcall SetButtonFrame(int id, int frame);             // 0x00414190
void __fastcall DrawScoreText(int id, __int64 score, TBFont* font, bool blankZero, int align); // 0x0040c8e0
extern TBBuffer* g_marqueeBuf;  // 0x00477f60
extern int g_marqueePos;        // 0x00477f64


// Animated image resource (TBLoadAnim 0x00431100); slot 0 releases it.
class TBAnimRes {
public:
    virtual void Release();                                    // slot 0
    void Draw(int frame, int x, int y, int flags);             // 0x00431680
    int NumFrames(int seq);                                    // 0x004317b0
    int FindSequence(int seq);                                 // 0x00431760
};
TBAnimRes* __fastcall TBLoadAnim(const char* name, void* unused); // 0x00431100

void PBPauseTimers();                                          // 0x00429570
void __fastcall TBSetCursor(int a, int b);                     // 0x00437980
void __fastcall TBHotspotDispatch(UINT minGroup);              // 0x004383c0
void __fastcall TBHotspotRedraw(int a, int b);                       // 0x00438730
void __fastcall DrawWallpaper(TBInterface* ifc);               // 0x004139f0
void __fastcall HandleDialogKeys();                                       // 0x00413960
int __fastcall SetScreenHook(int v);                               // 0x004149c0
void UpdateMenuBar();                                          // 0x00414fe0
void __fastcall CreateButton(int id, const char* text, TBFont* font, int palette, UINT x); // 0x00413ff0
void __fastcall BuildMarquee(int net);                         // 0x0040b190
void __fastcall SetMarquee(const char* text, const char* font); // 0x0040b290
void __fastcall PBFadeScreen(TBBuffer* buf, bool out, float speed); // 0x0042cb90
void __fastcall PBReadControls(bool a);                        // 0x004296c0
void __fastcall PBInit_UpdateSound();                               // 0x00427b20
void __fastcall PBQuit();                                      // 0x00429130
extern int g_exitCode;            // 0x004893f8
extern bool g_fullScreen;           // 0x0047b741 (full screen)
extern HWND g_hwnd;             // 0x0048941c
extern TBWinBuffer* g_backBuf; // 0x00489428
extern TBBuffer* g_overlayBuf;  // 0x00489430
extern TBPalette* g_shellPal;   // 0x00489448

// ---- hint screen (pbinthint.cpp) ----
struct TBFrame { int m[5]; };                                  // 0x14 per image frame
class TBImageRes : public TBResource {                         // loaded via TBLoadImage
public:
    int m_04[6];
    int count;              // +0x1c
    int m_20[2];
    TBFrame* frames;        // +0x28
    int m_2c[3];
    TBPoint* pos;           // +0x38
};
void __fastcall PBInit_MountVolume(const char* path, int bpp, int priority); // 0x00426bc0
int __fastcall TBRemoveVolumes(int priority);                  // 0x004326b0
void* __fastcall ResLoad(const char* name, bool complain);     // 0x0042c080
void __fastcall ResFree(void* p);                              // 0x0042c1c0
TBBuffer* __fastcall TBGetLiveMouse(int* x, int* y);           // 0x004378e0
void __fastcall PBFixDecimalPoint(char* s);                    // 0x0042e6a0
void __fastcall PBWaitForSounds();                             // 0x0042e6d0
void __fastcall PBInit_FlushMusic();                                   // 0x00427ea0
void __fastcall PBQueueMusic(int a, int b, int c);             // 0x00427ec0
void __fastcall HintParseLine(const char* line, int* v);       // 0x0040d2a0
void __fastcall HintGetPixel(BYTE* bmp, int x, int y, UINT* r, UINT* g, UINT* b); // 0x0040d300
void __fastcall HintDarken(TBBuffer* buf, int x, int y, int w, int h); // 0x0040d380
extern int g_demoTime;            // 0x0047c054
extern HWND g_tbHwnd;           // 0x00489b28

// ---- main menu (pbintmain.cpp) ----
void InitShell();                                              // 0x00413770
bool __fastcall PBLoadGame();                                  // 0x00425fc0
bool __fastcall PBCheckCD(const char* volume, bool ask);       // 0x0042ea90
void __fastcall BuildMainMarquee();                                     // 0x0040e040
void __fastcall UpdateMainMarquee();                                    // 0x0040e2b0
extern TBPoint g_mouse;         // 0x0048a9d0
extern bool g_demoMode;           // 0x0047c052
extern bool g_noAttract;           // 0x0046f69b
extern TBFont* g_font20;        // 0x004783b8
extern TBFont* g_font24;       // 0x004783c0

#endif
