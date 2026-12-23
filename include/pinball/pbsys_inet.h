// pbinetscore.cpp (0x00429c00-0x0042c080): WON online scores, login / new-account
// screens and the hover-description popup window.  Owned by the pbsys package.
// Builds on pbint.h (Toolbox interface re-declarations); do not include pbsys.h with it.
#ifndef PBSYS_INET_H
#define PBSYS_INET_H

#include "pinball/pbint.h"
#include "pinball/pbint_entry.h"

// Base Toolbox random class (vtable 0x00467670); named apart from pbint.h's TBRandom view.
class TBRandomBase {
public:
    virtual ~TBRandomBase() {}
    virtual void Seed() {}
    virtual void Warmup(unsigned int n);
    virtual unsigned int Range(unsigned int lo, unsigned int hi);
    virtual unsigned int Rand(unsigned int n);
    virtual unsigned int Next() = 0;
    virtual float NextFloat() = 0;
    virtual int Chance(int num, unsigned int den);
};

// Park-Miller generator (vtable 0x0046764c, toolbox2/tbrandom2.h); inline ctor seeds it.
class TBRandomMultiplitive : public TBRandomBase {
public:
    TBRandomMultiplitive() { Seed(); }
    virtual void Seed();                        // 0x0044d560
    virtual void Warmup(unsigned int n);
    virtual unsigned int Range(unsigned int lo, unsigned int hi);
    virtual unsigned int Rand(unsigned int n);
    virtual unsigned int Next();
    virtual float NextFloat();
    virtual int Chance(int num, unsigned int den);
    int m_seed;  // +0x04
};

// Global game state block at 0x0047bb68 (other packages extern single fields of it).
struct PBGameState {
    char m_00[0x5c];
    TBRandomMultiplitive m_rand[64];    // +0x5c
};
extern PBGameState g_gameState;         // 0x0047bb68

// WON client (see pbsys_won.h, owned by the WON package; re-declared here so this header
// can sit on top of pbint.h).  Only the members used by pbinetscore.
struct PBWonProduct { int a, b, c, d; };
struct PBWonTable;
class PBWon {
public:
    int Init(const PBWonProduct* product, const char* community, const char* dirServers,
             const char* keyFile);                                      // 0x00430a10
    int Shutdown();                                                     // 0x00430d80
    int CreateAccount(const char* user, const char* pw, const char* profile); // 0x00430e40
    char m_00[0x2a4];
};
class PBWonScores {
public:
    PBWonScores();                                                      // 0x00430530
    ~PBWonScores();                                                     // 0x00430540
    int Exchange(const char* user, const char* pw, PBWonTable* in, PBWonTable* out); // 0x00430550
    const char* GetErrorText(int err);   // 0x00430960 (pbsys_won.h: void ShowError) - returns text
    PBWon m_won;                                                        // +0x000
};

extern const PBWonProduct g_wonProduct;  // 0x00467690
extern const char* g_wonCommunity;      // 0x00472d0c "3DUltraPinball"
extern char g_wonDirServers[];          // 0x0047b7c0
extern char g_wonKeyFile[];             // 0x0047b888
extern char g_loginName[0x28];          // 0x0047b770
extern char g_loginPass[0x28];          // 0x0047b798

// Window buffer with its real ctor (pbint.h's TBWinBuffer has none declared).
class PBWinBuffer : public TBWinBuffer {
public:
    PBWinBuffer(int w, int h, int depth, int flag);     // 0x00439250
    // sizeof(TBWinBuffer) is already 0x7c with pbint.h's layout
};

// TBInterfaceEx / TBI(ui) (0x004390a0 ReleaseAnim) come from pbint_entry.h.

extern PBWinBuffer* g_inetBuf;          // 0x00489454
extern TBPalette* g_inetPal;            // 0x00489458
extern TBInterface* g_curInterface;     // 0x00489b1c
extern void* g_tbDialogHwnd; // 0x00489b38
extern TBFont* g_font20;                // 0x004783b8
extern int g_demoTime; // 0x0047c054

void __fastcall PauseGame(bool on);                                             // 0x0042d340
void __fastcall CreateButton(int id, const char* text, TBFont* font, int palette, UINT x); // 0x00413ff0
void __fastcall TBSetEditText(int id, const char* text, int maxLen);            // 0x0043de20
char* __fastcall TBGetEditText(int id);                                         // 0x0043ddc0
bool __fastcall TBHotspotCapture(unsigned int id, int arg);                     // 0x00438920
void __fastcall PBStub(int id);                                          // 0x00424ef0 (empty, folded)
void __fastcall PBWaitForSounds();                                              // 0x0042e6d0
LRESULT CALLBACK PBInet_LoginProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp);   // 0x0042a400
LRESULT CALLBACK PBInet_NewAccountProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp); // 0x0042aa70

int __fastcall PBInet_NewAccountDialog(char* name, int nameLen, char* pass, int passLen,
                                       char* email, int emailLen);             // 0x0042a680
void __fastcall TBSetCursor(int a, int b);
                                      // 0x00437980
void __fastcall PBInet_HandleDialogKeys();                                               // 0x0042aba0
int __fastcall PBInet_LoginDialog(char* name, int nameLen, char* pass, int passLen);   // 0x0042a0b0
bool __fastcall PBInet_NewAccount(char* name, int nameLen, char* pass, int passLen, PBWonScores* won); // 0x0042a550

#endif

// ---- nudge / tilt (0x0042ac20-0x0042af70) ----
struct PBBall {                         // 0xf0 bytes, array of 16 at *g_balls
    float x, y;                         // +0x00
    char m_08[0x78 - 0x08];
    int active;                         // +0x78
    char m_7c[0xf0 - 0x7c];
};
extern PBBall* g_balls;                 // 0x0047bb58
extern PBBall* g_curBall;               // 0x0047c3a0
class PBTiltLayers {                    // g_scoreBoard 0x00489438 (scoreboard / layer manager), only slots used
public:
    virtual void V00(); virtual void V04(); virtual void V08(); virtual void V0c();
    virtual void V10(); virtual void V14(); virtual void V18(); virtual void V1c();
    virtual void V20(); virtual void V24(); virtual void V28(); virtual void V2c();
    virtual void V30(); virtual void V34(); virtual void V38(); virtual void V3c();
    virtual void V40();
    virtual void Play(int a, int id, int b, int c);    // +0x44
    virtual void V48(); virtual void V4c(); virtual void V50(); virtual void V54();
    virtual void V58();
    virtual void Stop(int a);                           // +0x5c
};
extern PBTiltLayers* g_tiltLayers;      // 0x00489438
#include "pinball/pbtabledesc.h"   // TableDesc* g_tableDLL (0x0048940c)
extern TBBuffer* g_backBuf;            // 0x00489428
extern char g_gameOver; // 0x0047bb93
extern char g_tilted;                   // 0x0047bb95
extern int g_tiltWarnTimer; // 0x0047bb98
extern int g_tiltWarnings;              // 0x0047bb9c
extern int g_tiltTime;                  // 0x0047bba0
extern int g_btnLeftNudge;              // 0x0047bbb4
extern int g_btnRightNudge;             // 0x0047bbb8
extern int g_btnCenterNudge;                // 0x0047bbbc
extern int g_maxTiltWarnings;           // 0x0047c074
extern int g_curTime;                   // 0x004893f4
extern int g_nudgeLeft;                 // 0x00489460
extern int g_nudgeAmount;               // 0x00489464
extern int g_nudgeUp;                   // 0x00489468
extern int g_nudgeRight;                // 0x0048946c
extern int g_canNudge;                  // 0x00489470
extern char g_viewShaken;               // 0x0048945c
extern char g_fullScreen; // 0x0047b741
extern char g_menuShown; // 0x0046e1ac
extern char g_demoMode; // 0x0047c052

void __fastcall PBLight_Suspend();                                   // 0x00417b90
void __fastcall PBQueueMusic(int a, int b, int c);             // 0x00427ec0
void __fastcall PBTilt();                                      // 0x0042ac20
void __fastcall PBNudgeUpdate();                               // 0x0042ac90
void __fastcall PBNudgeUp();                                   // 0x0042ace0
void __fastcall PBNudgeLeft();                                 // 0x0042ad60
void __fastcall PBNudgeRight();                                // 0x0042ade0
void __fastcall PBCheckTilt();                                 // 0x0042ae60
int __fastcall PBNudgeRandom();                                // 0x0042af10
void __fastcall PBShakeView(int x, int y);                     // 0x0042af30
void __fastcall PBMoveBalls(int dx, int dy);                   // 0x0042af70

// ---- ball serve / launch indicator (0x0042afc0-0x0042b2e0) ----
struct PBIVec3 {
    float x, y, z;
    PBIVec3() {}
    PBIVec3(float ax, float ay, float az) : x(ax), y(ay), z(az) {}
};
inline PBIVec3 operator*(PBIVec3 v, float k) { return PBIVec3(v.x * k, v.y * k, v.z * k); }
struct PBIBall { PBIVec3 pos; char m_0c[0x7c - 0x0c]; int m_7c; };
struct PBIAnimSlot { char m_00[0x34]; void* user; };
typedef bool (__cdecl* PBIAnimCallback)(int event, PBIAnimSlot* slot, void* data);
class PBIAnim {
public:
    int FindSequence(int seq);                                   // 0x00431760
};
extern PBIAnim* g_obstructionAnim;            // 0x0047bb74
#include "pinball/pbplayer.h"        // PBPlayer, g_curPlayerRec
struct PBITable { char m_00[0x1c]; PBIVec3 launchDir; };
extern PBITable* g_table;               // 0x00489408
extern char g_serveAllowed;             // 0x00472d60
extern char g_endOfBall; // 0x0047bb90
extern char g_paused; // 0x0047bb91
extern char g_newBall; // 0x0047bb94
extern char g_forceLaunch; // 0x0047c050
extern int g_btnPlunger;                 // 0x0047bba8
extern char g_plungerPulled; // 0x0048947c
extern char g_plungerAnimDone; // 0x0048947d
extern int g_serveBlink;                // 0x00489474
extern int g_serveFrame;                // 0x00489478
extern int g_serveState;                // 0x00489480
extern UINT g_plungerWait;              // 0x00489484
extern int g_plungerStart;              // 0x00472d64
void __fastcall PBObj_StopAnim(int i);                           // 0x00417fd0
bool __cdecl PBObj_AnimDone(int event, PBIAnimSlot* s, void* data);      // 0x004180d0
void __fastcall TBSoundStop(int id);                             // 0x00441210
void __fastcall PBPlunger_Update(bool reset);                    // 0x0042b300
void __fastcall PBPlunger_Launch(float power);                   // 0x0042b500
bool __fastcall PBLaunchBall(int arg);                           // 0x0042b630
int CountBalls();                                                // 0x00402820
bool HasFreeSavedBall();                                         // 0x00402850
PBIBall* NewBall();                                              // 0x004023e0
void __fastcall PBDraw_Frame2(int frame, PBIAnim* anim, unsigned int flags, int x, int y, int z); // 0x00416720
void __fastcall PBDraw_Light(int seq, int frame, bool erase);     // 0x00416960
void __fastcall PBObj_StartAnim(int i, int seq, int fps, int loops, unsigned int flags,
                                unsigned int drawFlags, int z, PBIAnimCallback cb, void* user,
                                int margin, int x, int y, int step);   // 0x00417ef0
void __cdecl PBObj_ShowLast(int i);                              // 0x00418070
bool __cdecl PBServe_AnimDone2(int event, PBIAnimSlot* s, void* data);   // 0x0042afc0
void __fastcall PBServe_Update(bool reset);                      // 0x0042aff0
void __fastcall PBServe_Start();                                 // 0x0042b260
bool __cdecl PBServe_AnimDone(int event, PBIAnimSlot* s, void* data);    // 0x0042b2b0
void __fastcall PBServe_Stop();                                  // 0x0042b2e0

void __fastcall PBServe_Disable();                               // 0x0042b700
void __fastcall PBServe_Enable();                                // 0x0042b710

// ---- hover description popup ("DescriptWindow", 0x0042b720-0x0042c080) ----
// Hotspot object (same layout as TBItem / pbint_entry.h TBHotspot, 0x50 bytes) with an
// out-of-line ctor (0x0040a7a0) and an empty out-of-line dtor (folded into 0x00402040).
class PBDescHotspot {
public:
    PBDescHotspot();                    // 0x0040a7a0
    ~PBDescHotspot();                   // 0x00402040 (empty, folded)
    void* vtbl;
    int rect[4];        // +0x04
    void* next;         // +0x14
    void* prev;         // +0x18
    void* link;         // +0x1c
    int id;             // +0x20
    int type;           // +0x24
    int group;          // +0x28
    int cursor;         // +0x2c
    UINT flags;         // +0x30
    int dirty;          // +0x34
    int tabOrder;       // +0x38
    void* buffer;       // +0x3c
    void* draw;         // +0x40
    void* click;        // +0x44
    void* action;       // +0x48
    void* focus;        // +0x4c
};
struct PBDescript {
    static PBDescHotspot s_hotspot;     // 0x00489490 (guard byte 0x00489488)
};
class PBDescText { public: virtual void Release(); };   // TBText (TBLoadText result)
extern int g_descRefs;                  // 0x004894e4
extern TBFont* g_descFont;              // 0x004894f0
extern PBDescText* g_descText;          // 0x00489508
extern HINSTANCE g_hInstance;           // 0x00489da0
extern HBRUSH g_bgBrush;                // 0x00489b08
int __fastcall TBHotspotAdd(PBDescHotspot* h);                   // 0x00438080
void* __fastcall TBHotspotRemove(unsigned int id, unsigned int group); // 0x004381b0
UINT __fastcall PBDescript_Idle(TBItem* item, UINT msg);          // 0x0042b8d0 (hotspot click/idle proc)
void __fastcall PBDescript_Hide();                               // 0x0042bbf0
void __fastcall PBDescript_Draw(TBItem* item);                   // 0x0042bc30
LRESULT CALLBACK PBDescript_WndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp); // 0x0042bf40
struct PBMouseBuf {                     // TBBuffer / TBWinBuffer view
    void* vtbl;
    int valid;                          // +0x04 (2: window buffer)
    char m_08[0x3c - 0x08];
    int originX, originY;               // +0x3c, +0x40
    char m_44[0x60 - 0x44];
    HWND hwnd;                          // +0x60
};
struct PBIPoint { int x, y; };
extern PBIPoint g_tbMouse;              // 0x0048a9d0 (TBInput::s_mouse)
extern PBMouseBuf* g_tbMouseWnd;        // 0x0048aa0c
extern int g_tbMouseRight; // 0x0048aa04
extern HWND g_descWnd;                  // 0x004894e0
extern int g_descDuration;              // 0x004894e8
extern TBItem* g_descItem;              // 0x004894f4
extern int g_descLastId;                // 0x004894f8
extern int g_descCurId;                 // 0x004894fc
extern char* g_descStr;                 // 0x00489500
extern DWORD g_descTime;                // 0x00489504
extern int g_descPending;               // 0x0048950c
TBItem* __fastcall TBHotspotCollect(TBItem* from, UINT group, UINT flags);  // 0x00438880
void __fastcall TBGetMouse(PBMouseBuf* buf, int* x, int* y);     // 0x004376e0
int __fastcall TBHotspotRedraw(UINT id, UINT group);             // 0x00438730
extern TBWinBuffer* g_descBuf;          // 0x004894ec
LRESULT CALLBACK TBDefWindowProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp); // 0x00434af0
extern HWND g_tbHwnd;                   // 0x00489b28
// Window buffer created on an existing window (ctor 0x004392c0).
class PBDescWinBuf : public TBWinBuffer {
public:
    PBDescWinBuf(HWND wnd, int bits, int alloc);    // 0x004392c0
};
// TBFontTextControl view (vtable 0x004668ac; base TBTextControl ctor 0x0043e620, vtable 0x00467948).
class PBDescTCBase : public TBDtorBase {
public:
    PBDescTCBase(const char* text, unsigned int flags);                     // 0x0043e620
    virtual int MeasureWord(const char* s, int* w, int* h, int raw);
    virtual int GetTextWidth(const char* s, unsigned int len, int raw);
    virtual int GetTextHeight(const char* s, unsigned int len);
    virtual void Draw();                                                    // 0x0043e6f0
    virtual void DrawString(const char* s, int x, int y, unsigned int len);
    int GetExtent(int* w, int* h);                                          // 0x0043ecc0
    int x, y, w, h;         // +0x04
    const char* text;       // +0x14
    unsigned int flags;     // +0x18
    int skipLines;          // +0x1c lines skipped before drawing (TBTextControl)
};
class PBDescTC : public PBDescTCBase {
public:
    PBDescTC() : PBDescTCBase(0, 7) { font = 0; }
    virtual int GetTextWidth(const char* s, unsigned int len, int raw);     // 0x0043e2f0
    virtual int GetTextHeight(const char* s, unsigned int len);             // 0x0043e3c0
    virtual void DrawString(const char* s, int x, int y, unsigned int len);
    TBFont* font;           // +0x20
};
