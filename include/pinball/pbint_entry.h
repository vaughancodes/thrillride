// Declarations used only by pbintcred.cpp / pbintentry.cpp (pbint package, fork F1).
#ifndef PBINT_ENTRY_H
#define PBINT_ENTRY_H

#include "pinball/pbint.h"

// Toolbox dialog helpers.
LRESULT CALLBACK TBDefDlgProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp);
typedef LRESULT (CALLBACK* TBDlgProc)(HWND, UINT, WPARAM, LPARAM);
int __fastcall TBDoDialog(TBInterface* tbi, TBDlgProc proc, int a, int x, int y);
void __fastcall PBInit_UpdateSound();
extern int g_tbKeyChar;

// Interface hotspot base (size 0x50). Toolbox2 calls it TBHotspot.
class TBHotspot {
public:
    TBHotspot();                                    // out of line, pbintentry.cpp
    virtual void Draw();
    virtual UINT Handle(UINT flags);
    virtual LRESULT Notify(LPARAM l);
    virtual int V0c(int a);
    TBRect rect;        // +0x04
    int m_14[15];       // +0x14
};

// Interface/dialog support (names follow include/pinball/pbsys_inet.h).
void __fastcall PauseGame(bool on);
void __fastcall CreateButton(int id, const char* text, TBFont* font, int palette, UINT x);
void __fastcall TBSetEditText(int id, const char* text, int maxLen);
char* __fastcall TBGetEditText(int id);
bool __fastcall TBHotspotCapture(unsigned int id, int arg);
void __fastcall PBStub(int id);                                          // empty, folded
void __fastcall PBWaitForSounds();
class TBInterfaceEx {
public:
    void ReleaseAnim();
};
#define TBI(p) ((TBInterfaceEx*)(p))
extern TBInterface* g_curInterface;
extern void* g_tbDialogHwnd;
extern TBFont* g_font20;
extern int g_demoTime;

void __fastcall LoadGenericRes(const char* font, int n);
void __fastcall FreeGenericRes();
struct GenArea {
    int m_00, m_04; int x, y, w, h;
    int m_18; int bw, bh, by;   // +0x18 button size / y
    int bx1[1]; int bx2[2]; int bx3[3];  // +0x28 button x for 1/2/3 buttons
};  // = GenBoxDef (0x40 each)
extern int g_mouseValid;
extern TBBuffer* g_mouseBuffer;
extern int g_mouseX;
extern int g_mouseY;
extern TBWinBuffer* g_genericBuf;
extern TBResource* g_genericImg;
extern TBFont* g_genericFont;
extern TBFont* g_genericFont20;
extern TBHotspot g_genBtn1, g_genBtn2, g_genBtn3;

#endif
