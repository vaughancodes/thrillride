// Declarations used only by pbintnewgame.cpp / pbintprefs.cpp / pbintprefsadv.cpp (pbint package).
#ifndef PBINT_PREFS_H
#define PBINT_PREFS_H

#include "pinball/pbint.h"

// Key / joystick configuration (inside g_prefs)
extern int g_keyCenterNudge;
extern int g_keyLeftNudge;
extern int g_keyRightNudge;
extern int g_keyLeft;
extern int g_keyRight;
extern int g_keyPlunger;
extern int g_useJoystick;
extern int g_joyButtons[2][6];
extern bool g_useShiftKeys;

// Pinball / Toolbox helpers (other packages)
int __fastcall TBPumpMessages(int a, int b);
bool KeyboardOk();
bool __fastcall JoyButton(int stick, int button);
TBRect* __fastcall PBPrompt(TBBuffer* buf, int style, int x, int y, const char* text, const char* font, int flags);

// pbintvault.cpp
void __fastcall SetButtonFrame(int id, int frame);
UINT __fastcall GetButtonFrame(int id);
void __fastcall DrawItemText(const char* text, int id, TBFont* font, TBBuffer* buf, int align, int shadow);
void __fastcall DrawRectText(TBRect* r, const char* text, TBFont* font, TBBuffer* buf, int bgId, int align, int shadow);
void __fastcall CreateButton(int id, const char* text, TBFont* font, int palette, UINT x);

// pbintnewgame.cpp
extern TBRect g_promptRect;
extern int* g_keyPtrs[6];
void __fastcall UpdateKeyPrefs();
void __fastcall ShowKeyPrompt(int which);
void CheckKeyPrompt();

// pbintprefs.cpp
extern TBWinBuffer* g_prefsBuf;
extern TBFont* g_prefsFont;
extern TBFont* g_prefsFont2;
void __fastcall PrefsCommand(int id);
extern int g_keyItem;
extern int g_keyPressed;
extern TBFont* g_font24;            // pbintvault

// New game screen (pbintnewgame.cpp, NewGame) and other shell helpers
void __fastcall TBSetCursor(int a, int b);
void __fastcall TBHotspotDispatch(UINT minGroup);
void __fastcall TBHotspotRedraw(int a, int b);
bool __fastcall TBHotspotCapture(UINT id, int arg);
void __fastcall TBSetEditText(int id, const char* text, int maxLen);
char* __fastcall TBGetEditText(int id);
void __fastcall PBStub(int id);                          // empty, folded
void __fastcall DrawWallpaper(TBInterface* ifc);
void __fastcall HandleDialogKeys();
int __fastcall SetScreenHook(int v);
void UpdateMenuBar();
void UpdatePlayerButtons();
void __fastcall PBFadeScreen2(float speed, TBBuffer* buf, bool out); // float first: regs load before the push
void __fastcall PBReadControls(bool a);
void __fastcall PBInit_UpdateSound();
void __fastcall PBUpdateMenu();
void __fastcall PBQuit();
bool PBLoadGame();
class TBInterfaceEx2 { public: void ReleaseAnim(); };          // TBInterface
extern int g_exitCode;                // app state
extern bool g_fullScreen;               // full screen
extern HWND g_hwnd;
extern HWND g_tbHwnd;
extern TBWinBuffer* g_backBuf;
extern TBBuffer* g_overlayBuf;
extern TBPalette* g_shellPal;
extern TBPoint g_mouse;             // TBMsg::s_mouse
extern int g_numPlayers;
extern char g_playerNames[4][0x28];
extern char g_playerName[4][0xa0];      // players, name first
extern bool g_demoMode;
extern DWORD g_demoTime;
extern TBFont* g_font22;
extern bool g_playerButtonsDirty;

// Prefs screen (pbintprefs.cpp PrefsScreen)
struct PBPrefsData { DWORD d[0xd0]; };      // whole settings block (0x340 bytes)
extern PBPrefsData g_prefsSave;
extern int g_prefsExit;
extern int g_prefsWindowed;
extern TBFont* g_font28;
extern int g_tbMouseRight;
extern int g_isFullScreen;
UINT __fastcall PrefsValueClick(TBItem* item, UINT flags);  // pbintnewgame.cpp
UINT __fastcall PrefsSliderClick(TBItem* item, UINT flags); // pbintnewgame.cpp
LRESULT CALLBACK PrefsKeyProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp); // pbintnewgame.cpp
bool IsWinNT();
void __fastcall HideMenuBar();
void __fastcall ShowWindowed();
bool __fastcall PrefsScreen();
#endif
