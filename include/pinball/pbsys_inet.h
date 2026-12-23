// pbinetscore.cpp: WON online scores, login / new-account
// screens and the hover-description popup window.  Owned by the pbsys package.
// Builds on pbint.h (Toolbox interface re-declarations); do not include pbsys.h with it.
#ifndef PBSYS_INET_H
#define PBSYS_INET_H

#include "pinball/pbint.h"
#include "pinball/pbint_entry.h"

// Base Toolbox random class; named apart from pbint.h's TBRandom view.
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

// Park-Miller generator (toolbox2/tbrandom2.h); inline ctor seeds it.
class TBRandomMultiplitive : public TBRandomBase {
public:
    TBRandomMultiplitive() { Seed(); }
    virtual void Seed();
    virtual void Warmup(unsigned int n);
    virtual unsigned int Range(unsigned int lo, unsigned int hi);
    virtual unsigned int Rand(unsigned int n);
    virtual unsigned int Next();
    virtual float NextFloat();
    virtual int Chance(int num, unsigned int den);
    int m_seed;  // +0x04
};

// Global game state block at g_gameState (other packages extern single fields of it).
struct PBGameState {
    char m_00[0x5c];
    TBRandomMultiplitive m_rand[64];    // +0x5c
};
extern PBGameState g_gameState;

// WON client (see pbsys_won.h, owned by the WON package; re-declared here so this header
// can sit on top of pbint.h).  Only the members used by pbinetscore.
struct PBWonProduct { int a, b, c, d; };
struct PBWonTable;
class PBWon {
public:
    int Init(const PBWonProduct* product, const char* community, const char* dirServers,
             const char* keyFile);
    int Shutdown();
    int CreateAccount(const char* user, const char* pw, const char* profile);
    char m_00[0x2a4];
};
class PBWonScores {
public:
    PBWonScores();
    ~PBWonScores();
    int Exchange(const char* user, const char* pw, PBWonTable* in, PBWonTable* out);
    const char* GetErrorText(int err);   // (pbsys_won.h: void ShowError) - returns text
    PBWon m_won;                                                        // +0x000
};

extern const PBWonProduct g_wonProduct;
extern const char* g_wonCommunity;      // "3DUltraPinball"
extern char g_wonDirServers[];
extern char g_wonKeyFile[];
extern char g_loginName[0x28];
extern char g_loginPass[0x28];

// Window buffer with its real ctor (pbint.h's TBWinBuffer has none declared).
class PBWinBuffer : public TBWinBuffer {
public:
    PBWinBuffer(int w, int h, int depth, int flag);
    // sizeof(TBWinBuffer) is already 0x7c with pbint.h's layout
};

// TBInterfaceEx / TBI(ui) (TBInterface::LoadAnim ReleaseAnim) come from pbint_entry.h.

extern PBWinBuffer* g_inetBuf;
extern TBPalette* g_inetPal;
extern TBInterface* g_curInterface;
extern void* g_tbDialogHwnd;
extern TBFont* g_font20;
extern int g_demoTime;

void __fastcall PauseGame(bool on);
void __fastcall CreateButton(int id, const char* text, TBFont* font, int palette, UINT x);
void __fastcall TBSetEditText(int id, const char* text, int maxLen);
char* __fastcall TBGetEditText(int id);
bool __fastcall TBHotspotCapture(unsigned int id, int arg);
void __fastcall PBStub(int id);                                          // empty, folded
void __fastcall PBWaitForSounds();
LRESULT CALLBACK PBInet_LoginProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp);
LRESULT CALLBACK PBInet_NewAccountProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp);

int __fastcall PBInet_NewAccountDialog(char* name, int nameLen, char* pass, int passLen,
                                       char* email, int emailLen);
void __fastcall TBSetCursor(int a, int b);
                                      // TBInput::SetCursor
void __fastcall PBInet_HandleDialogKeys();
int __fastcall PBInet_LoginDialog(char* name, int nameLen, char* pass, int passLen);
bool __fastcall PBInet_NewAccount(char* name, int nameLen, char* pass, int passLen, PBWonScores* won);

#endif

// ---- nudge / tilt ----
struct PBBall {                         // 0xf0 bytes, array of 16 at *g_balls
    float x, y;                         // +0x00
    char m_08[0x78 - 0x08];
    int active;                         // +0x78
    char m_7c[0xf0 - 0x7c];
};
extern PBBall* g_balls;
extern PBBall* g_curBall;
class PBTiltLayers {                    // g_scoreBoard (scoreboard / layer manager), only slots used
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
extern PBTiltLayers* g_tiltLayers;
#include "pinball/pbtabledesc.h"   // TableDesc* g_tableDLL
extern TBBuffer* g_backBuf;
extern char g_gameOver;
extern char g_tilted;
extern int g_tiltWarnTimer;
extern int g_tiltWarnings;
extern int g_tiltTime;
extern int g_btnLeftNudge;
extern int g_btnRightNudge;
extern int g_btnCenterNudge;
extern int g_maxTiltWarnings;
extern int g_curTime;
extern int g_nudgeLeft;
extern int g_nudgeAmount;
extern int g_nudgeUp;
extern int g_nudgeRight;
extern int g_canNudge;
extern char g_viewShaken;
extern char g_fullScreen;
extern char g_menuShown;
extern char g_demoMode;

void __fastcall PBLight_Suspend();
void __fastcall PBQueueMusic(int a, int b, int c);
void __fastcall PBTilt();
void __fastcall PBNudgeUpdate();
void __fastcall PBNudgeUp();
void __fastcall PBNudgeLeft();
void __fastcall PBNudgeRight();
void __fastcall PBCheckTilt();
int __fastcall PBNudgeRandom();
void __fastcall PBShakeView(int x, int y);
void __fastcall PBMoveBalls(int dx, int dy);

// ---- ball serve / launch indicator ----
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
    int FindSequence(int seq);
};
extern PBIAnim* g_obstructionAnim;
#include "pinball/pbplayer.h"        // PBPlayer, g_curPlayerRec
struct PBITable { char m_00[0x1c]; PBIVec3 launchDir; };
extern PBITable* g_table;
extern char g_serveAllowed;
extern char g_endOfBall;
extern char g_paused;
extern char g_newBall;
extern char g_forceLaunch;
extern int g_btnPlunger;
extern char g_plungerPulled;
extern char g_plungerAnimDone;
extern int g_serveBlink;
extern int g_serveFrame;
extern int g_serveState;
extern UINT g_plungerWait;
extern int g_plungerStart;
void __fastcall PBObj_StopAnim(int i);
bool __cdecl PBObj_AnimDone(int event, PBIAnimSlot* s, void* data);
void __fastcall TBSoundStop(int id);
void __fastcall PBPlunger_Update(bool reset);
void __fastcall PBPlunger_Launch(float power);
bool __fastcall PBLaunchBall(int arg);
int CountBalls();
bool HasFreeSavedBall();
PBIBall* NewBall();
void __fastcall PBDraw_Frame2(int frame, PBIAnim* anim, unsigned int flags, int x, int y, int z);
void __fastcall PBDraw_Light(int seq, int frame, bool erase);
void __fastcall PBObj_StartAnim(int i, int seq, int fps, int loops, unsigned int flags,
                                unsigned int drawFlags, int z, PBIAnimCallback cb, void* user,
                                int margin, int x, int y, int step);
void __cdecl PBObj_ShowLast(int i);
bool __cdecl PBServe_AnimDone2(int event, PBIAnimSlot* s, void* data);
void __fastcall PBServe_Update(bool reset);
void __fastcall PBServe_Start();
bool __cdecl PBServe_AnimDone(int event, PBIAnimSlot* s, void* data);
void __fastcall PBServe_Stop();

void __fastcall PBServe_Disable();
void __fastcall PBServe_Enable();

// ---- hover description popup ("DescriptWindow") ----
// Hotspot object (same layout as TBItem / pbint_entry.h TBHotspot, 0x50 bytes) with an
// out-of-line ctor (PBDescHotspot::PBDescHotspot) and an empty out-of-line dtor (folded into NullStub).
class PBDescHotspot {
public:
    PBDescHotspot();
    ~PBDescHotspot();                   // empty, folded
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
    static PBDescHotspot s_hotspot;     // guard byte
};
class PBDescText { public: virtual void Release(); };   // TBText (TBLoadText result)
extern int g_descRefs;
extern TBFont* g_descFont;
extern PBDescText* g_descText;
extern HINSTANCE g_hInstance;
extern HBRUSH g_bgBrush;
int __fastcall TBHotspotAdd(PBDescHotspot* h);
void* __fastcall TBHotspotRemove(unsigned int id, unsigned int group);
UINT __fastcall PBDescript_Idle(TBItem* item, UINT msg);          // hotspot click/idle proc
void __fastcall PBDescript_Hide();
void __fastcall PBDescript_Draw(TBItem* item);
LRESULT CALLBACK PBDescript_WndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp);
struct PBMouseBuf {                     // TBBuffer / TBWinBuffer view
    void* vtbl;
    int valid;                          // +0x04 (2: window buffer)
    char m_08[0x3c - 0x08];
    int originX, originY;               // +0x3c, +0x40
    char m_44[0x60 - 0x44];
    HWND hwnd;                          // +0x60
};
struct PBIPoint { int x, y; };
extern PBIPoint g_tbMouse;              // TBInput::s_mouse
extern PBMouseBuf* g_tbMouseWnd;
extern int g_tbMouseRight;
extern HWND g_descWnd;
extern int g_descDuration;
extern TBItem* g_descItem;
extern int g_descLastId;
extern int g_descCurId;
extern char* g_descStr;
extern DWORD g_descTime;
extern int g_descPending;
TBItem* __fastcall TBHotspotCollect(TBItem* from, UINT group, UINT flags);
void __fastcall TBGetMouse(PBMouseBuf* buf, int* x, int* y);
int __fastcall TBHotspotRedraw(UINT id, UINT group);
extern TBWinBuffer* g_descBuf;
LRESULT CALLBACK TBDefWindowProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp);
extern HWND g_tbHwnd;
// Window buffer created on an existing window (ctor PBDescWinBuf::PBDescWinBuf).
class PBDescWinBuf : public TBWinBuffer {
public:
    PBDescWinBuf(HWND wnd, int bits, int alloc);
};
// TBFontTextControl view (base TBTextControl ctor PBDescTCBase::PBDescTCBase).
class PBDescTCBase : public TBDtorBase {
public:
    PBDescTCBase(const char* text, unsigned int flags);
    virtual int MeasureWord(const char* s, int* w, int* h, int raw);
    virtual int GetTextWidth(const char* s, unsigned int len, int raw);
    virtual int GetTextHeight(const char* s, unsigned int len);
    virtual void Draw();
    virtual void DrawString(const char* s, int x, int y, unsigned int len);
    int GetExtent(int* w, int* h);
    int x, y, w, h;         // +0x04
    const char* text;       // +0x14
    unsigned int flags;     // +0x18
    int skipLines;          // +0x1c lines skipped before drawing (TBTextControl)
};
class PBDescTC : public PBDescTCBase {
public:
    PBDescTC() : PBDescTCBase(0, 7) { font = 0; }
    virtual int GetTextWidth(const char* s, unsigned int len, int raw);
    virtual int GetTextHeight(const char* s, unsigned int len);
    virtual void DrawString(const char* s, int x, int y, unsigned int len);
    TBFont* font;           // +0x20
};
