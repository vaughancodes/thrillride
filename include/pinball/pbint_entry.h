// Declarations used only by pbintcred.cpp / pbintentry.cpp (pbint package, fork F1).
#ifndef PBINT_ENTRY_H
#define PBINT_ENTRY_H

#include "pinball/pbint.h"

// Toolbox dialog helpers.
LRESULT CALLBACK TBDefDlgProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp);      // 0x00434b50
typedef LRESULT (CALLBACK* TBDlgProc)(HWND, UINT, WPARAM, LPARAM);
int __fastcall TBDoDialog(TBInterface* tbi, TBDlgProc proc, int a, int x, int y); // 0x00433fd0
void __fastcall PBInit_UpdateSound();                                                // 0x00427b20
extern int g_tbKeyChar;        // 0x0048aa24

// Interface hotspot base (vtable 0x004668c4, size 0x50). Toolbox2 calls it TBHotspot.
class TBHotspot {
public:
    TBHotspot();                                    // 0x0040a7a0 (out of line, pbintentry.cpp)
    virtual void Draw();                            // 0x00424ef0
    virtual UINT Handle(UINT flags);                // 0x00438a50
    virtual LRESULT Notify(LPARAM l);               // 0x00438a70
    virtual int V0c(int a);                         // 0x00455270
    TBRect rect;        // +0x04
    int m_14[15];       // +0x14
};

// Interface/dialog support (names follow include/pinball/pbsys_inet.h).
void __fastcall PauseGame(bool on);                                             // 0x0042d340
void __fastcall CreateButton(int id, const char* text, TBFont* font, int palette, UINT x); // 0x00413ff0
void __fastcall TBSetEditText(int id, const char* text, int maxLen);            // 0x0043de20
char* __fastcall TBGetEditText(int id);                                         // 0x0043ddc0
bool __fastcall TBHotspotCapture(unsigned int id, int arg);                     // 0x00438920
void __fastcall PBStub(int id);                                          // 0x00424ef0 (empty, folded)
void __fastcall PBWaitForSounds();                                              // 0x0042e6d0
class TBInterfaceEx {
public:
    void ReleaseAnim();                 // 0x004390a0
};
#define TBI(p) ((TBInterfaceEx*)(p))
extern TBInterface* g_curInterface;     // 0x00489b1c
extern void* g_tbDialogHwnd;                  // 0x00489b38
extern TBFont* g_font20;                // 0x004783b8
extern int g_demoTime;                    // 0x0047c054

void __fastcall LoadGenericRes(const char* font, int n);  // 0x00409c00
void __fastcall FreeGenericRes();                                      // 0x00409c80
struct GenArea {
    int m_00, m_04; int x, y, w, h;
    int m_18; int bw, bh, by;   // +0x18 button size / y
    int bx1[1]; int bx2[2]; int bx3[3];  // +0x28 button x for 1/2/3 buttons
};  // = GenBoxDef (0x00466828, 0x40 each)
extern int g_mouseValid;        // 0x0048a9fc
extern TBBuffer* g_mouseBuffer; // 0x0048aa28
extern int g_mouseX;            // 0x0048aa38
extern int g_mouseY;            // 0x0048aa3c
extern TBWinBuffer* g_genericBuf;
extern TBResource* g_genericImg;
extern TBFont* g_genericFont;
extern TBFont* g_genericFont20;
extern TBHotspot g_genBtn1, g_genBtn2, g_genBtn3;

#endif
