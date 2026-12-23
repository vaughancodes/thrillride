// Declarations used only by pbinthigh/pbinthint/pbintmain (pbint package).
#ifndef PBINT_SCREENS_H
#define PBINT_SCREENS_H

#include "pinball/pbint.h"

int __fastcall TBTextCount(UINT base);
bool __fastcall GetScoreLine(char* out, int net, int idx);
void __fastcall SetMainMarquee(const char* text, const char* font);

void __fastcall TBRedrawItem(int id);
void __fastcall SetButtonFrame(int id, int frame);
void __fastcall DrawScoreText(int id, __int64 score, TBFont* font, bool blankZero, int align);
extern TBBuffer* g_marqueeBuf;
extern int g_marqueePos;


// Animated image resource (TBLoadAnim); slot 0 releases it.
class TBAnimRes {
public:
    virtual void Release();                                    // slot 0
    void Draw(int frame, int x, int y, int flags);
    int NumFrames(int seq);
    int FindSequence(int seq);
};
TBAnimRes* __fastcall TBLoadAnim(const char* name, void* unused);

void PBPauseTimers();
void __fastcall TBSetCursor(int a, int b);
void __fastcall TBHotspotDispatch(UINT minGroup);
void __fastcall TBHotspotRedraw(int a, int b);
void __fastcall DrawWallpaper(TBInterface* ifc);
void __fastcall HandleDialogKeys();
int __fastcall SetScreenHook(int v);
void UpdateMenuBar();
void __fastcall CreateButton(int id, const char* text, TBFont* font, int palette, UINT x);
void __fastcall BuildMarquee(int net);
void __fastcall SetMarquee(const char* text, const char* font);
void __fastcall PBFadeScreen(TBBuffer* buf, bool out, float speed);
void __fastcall PBReadControls(bool a);
void __fastcall PBInit_UpdateSound();
void __fastcall PBQuit();
extern int g_exitCode;
extern bool g_fullScreen;           // full screen
extern HWND g_hwnd;
extern TBWinBuffer* g_backBuf;
extern TBBuffer* g_overlayBuf;
extern TBPalette* g_shellPal;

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
void __fastcall PBInit_MountVolume(const char* path, int bpp, int priority);
int __fastcall TBRemoveVolumes(int priority);
void* __fastcall ResLoad(const char* name, bool complain);
void __fastcall ResFree(void* p);
TBBuffer* __fastcall TBGetLiveMouse(int* x, int* y);
void __fastcall PBFixDecimalPoint(char* s);
void __fastcall PBWaitForSounds();
void __fastcall PBInit_FlushMusic();
void __fastcall PBQueueMusic(int a, int b, int c);
void __fastcall HintParseLine(const char* line, int* v);
void __fastcall HintGetPixel(BYTE* bmp, int x, int y, UINT* r, UINT* g, UINT* b);
void __fastcall HintDarken(TBBuffer* buf, int x, int y, int w, int h);
extern int g_demoTime;
extern HWND g_tbHwnd;

// ---- main menu (pbintmain.cpp) ----
void InitShell();
bool __fastcall PBLoadGame();
bool __fastcall PBCheckCD(const char* volume, bool ask);
void __fastcall BuildMainMarquee();
void __fastcall UpdateMainMarquee();
extern TBPoint g_mouse;
extern bool g_demoMode;
extern bool g_noAttract;
extern TBFont* g_font20;
extern TBFont* g_font24;

#endif
