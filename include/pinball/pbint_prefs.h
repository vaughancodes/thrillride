// Declarations used only by pbintnewgame.cpp / pbintprefs.cpp / pbintprefsadv.cpp (pbint package).
#ifndef PBINT_PREFS_H
#define PBINT_PREFS_H

#include "pinball/pbint.h"

// Key / joystick configuration (inside g_prefs, 0x0047b6c4..)
extern int g_keyCenterNudge;              // 0x0047b6c4
extern int g_keyLeftNudge;                // 0x0047b6c8
extern int g_keyRightNudge;               // 0x0047b6cc
extern int g_keyLeft;                // 0x0047b6d0
extern int g_keyRight;               // 0x0047b6d4
extern int g_keyPlunger;                // 0x0047b6d8
extern int g_useJoystick;            // 0x0047b6dc
extern int g_joyButtons[2][6];       // 0x0047b6e0
extern bool g_useShiftKeys;              // 0x0047b740

// Pinball / Toolbox helpers (other packages)
int __fastcall TBPumpMessages(int a, int b);                    // 0x00435ae0
bool KeyboardOk();                                              // 0x00408430
bool __fastcall JoyButton(int stick, int button);               // 0x004085c0
TBRect* __fastcall PBPrompt(TBBuffer* buf, int style, int x, int y, const char* text, const char* font, int flags); // 0x004099d0

// pbintvault.cpp
void __fastcall SetButtonFrame(int id, int frame);              // 0x00414190
UINT __fastcall GetButtonFrame(int id);                         // 0x004141c0
void __fastcall DrawItemText(const char* text, int id, TBFont* font, TBBuffer* buf, int align, int shadow); // 0x00413d60
void __fastcall DrawRectText(TBRect* r, const char* text, TBFont* font, TBBuffer* buf, int bgId, int align, int shadow); // 0x00413de0
void __fastcall CreateButton(int id, const char* text, TBFont* font, int palette, UINT x);   // 0x00413ff0

// pbintnewgame.cpp
extern TBRect g_promptRect;          // 0x00477ff8
extern int* g_keyPtrs[6];            // 0x0046dbd4
void __fastcall UpdateKeyPrefs();             // 0x0040edf0
void __fastcall ShowKeyPrompt(int which);   // 0x0040f920
void CheckKeyPrompt();               // 0x0040fb20

// pbintprefs.cpp
extern TBWinBuffer* g_prefsBuf;      // 0x0047834c
extern TBFont* g_prefsFont;          // 0x00478350
extern TBFont* g_prefsFont2;         // 0x00478354
void __fastcall PrefsCommand(int id);       // 0x0040f3c0
extern int g_keyItem;                // 0x00478360
extern int g_keyPressed;             // 0x00478364
extern TBFont* g_font24;            // 0x004783c0 (pbintvault)

// New game screen (pbintnewgame.cpp, 0x0040e750) and other shell helpers
void __fastcall TBSetCursor(int a, int b);                      // 0x00437980
void __fastcall TBHotspotDispatch(UINT minGroup);               // 0x004383c0
void __fastcall TBHotspotRedraw(int a, int b);                        // 0x00438730
bool __fastcall TBHotspotCapture(UINT id, int arg);             // 0x00438920
void __fastcall TBSetEditText(int id, const char* text, int maxLen); // 0x0043de20
char* __fastcall TBGetEditText(int id);                         // 0x0043ddc0
void __fastcall PBStub(int id);                          // 0x00424ef0 (empty, folded)
void __fastcall DrawWallpaper(TBInterface* ifc);                // 0x004139f0
void __fastcall HandleDialogKeys();                                        // 0x00413960
int __fastcall SetScreenHook(int v);                                // 0x004149c0
void UpdateMenuBar();                                           // 0x00414fe0
void UpdatePlayerButtons();                                     // 0x0040e630
void __fastcall PBFadeScreen2(float speed, TBBuffer* buf, bool out); // 0x0042cb90 (float first: regs load before the push)
void __fastcall PBReadControls(bool a);                         // 0x004296c0
void __fastcall PBInit_UpdateSound();                                // 0x00427b20
void __fastcall PBUpdateMenu();                               // 0x00429570
void __fastcall PBQuit();                                       // 0x00429130
bool PBLoadGame();                                            // 0x00425fc0
class TBInterfaceEx2 { public: void ReleaseAnim(); };          // 0x004390a0 (TBInterface)
extern int g_exitCode;                // 0x004893f8 (app state)
extern bool g_fullScreen;               // 0x0047b741 (full screen)
extern HWND g_hwnd;                 // 0x0048941c
extern HWND g_tbHwnd;               // 0x00489b28
extern TBWinBuffer* g_backBuf;    // 0x00489428
extern TBBuffer* g_overlayBuf;      // 0x00489430
extern TBPalette* g_shellPal;       // 0x00489448
extern TBPoint g_mouse;             // 0x0048a9d0 (TBMsg::s_mouse)
extern int g_numPlayers;            // 0x0047bdc4
extern char g_playerNames[4][0x28]; // 0x0047b8b0
extern char g_playerName[4][0xa0];      // 0x0047be04 (players, name first)
extern bool g_demoMode;               // 0x0047c052
extern DWORD g_demoTime;              // 0x0047c054
extern TBFont* g_font22;            // 0x004783bc
extern bool g_playerButtonsDirty;               // 0x0046db80

// Prefs screen (pbintprefs.cpp 0x0040fc60)
struct PBPrefsData { DWORD d[0xd0]; };      // whole settings block (0x340 bytes)
extern PBPrefsData g_prefsSave;             // 0x00478008
extern int g_prefsExit;                     // 0x0047835c
extern int g_prefsWindowed;                 // 0x00478368
extern TBFont* g_font28;                    // 0x004783c4
extern int g_tbMouseRight;                        // 0x0048aa04
extern int g_isFullScreen;                        // 0x0047b768
UINT __fastcall PrefsValueClick(TBItem* item, UINT flags);  // 0x0040fa60 (pbintnewgame.cpp)
UINT __fastcall PrefsSliderClick(TBItem* item, UINT flags); // 0x0040fab0 (pbintnewgame.cpp)
LRESULT CALLBACK PrefsKeyProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp); // 0x0040f8d0 (pbintnewgame.cpp)
bool IsWinNT();                             // 0x00410420
void __fastcall HideMenuBar();                        // 0x004146a0
void __fastcall ShowWindowed();                       // 0x00414890
bool __fastcall PrefsScreen();                       // 0x0040fc60
#endif
