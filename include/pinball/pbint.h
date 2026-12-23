// Interface screens (pbint*.cpp), reconstructed. Owned by the pbint package.
// Toolbox types here are local re-declarations (names guessed from assert strings).
#ifndef PBINT_H
#define PBINT_H

#include <windows.h>

// Toolbox rectangle (has a user-declared dtor, so locals get EH states).
struct TBRect {
    int x, y, w, h;
    TBRect() { x = 0; y = 0; w = 0; h = 0; }
    TBRect(int ax, int ay, int aw, int ah) { x = ax; y = ay; w = aw; h = ah; }
    ~TBRect() {}
};

// Toolbox point (user-declared empty dtor, like TBRect).
struct TBPoint {
    int x, y;
    TBPoint(int ax, int ay) { x = ax; y = ay; }
    ~TBPoint() {}
};

class TBPalette;

// Toolbox drawing buffer (ctor 0x00418a30, size 0x60).
class TBBuffer {
public:
    TBBuffer(int w, int h, int depth, int flag);       // 0x00418a30
    virtual ~TBBuffer();                                // slot 0
    virtual void Update(TBRect* r);                     // slot 1
    virtual void V08();
    virtual void V0c();
    virtual void V10(int a);                            // slot 4
    virtual void SetPalette(TBPalette* pal);            // slot 5
    virtual void Blit(void* src, int x, int y, int flags); // slot 6 (+0x18)
    virtual void FillRect(TBRect* r);                   // slot 7
    virtual void V20();
    virtual void V24();
    virtual void V28();
    virtual void V2c();
    virtual void V30();
    virtual void V34();
    virtual void V38();
    virtual void V3c();
    virtual void Present(TBRect* r, int flag);          // slot 16
    virtual void PresentXY(int x, int y, int w, int h, int flag); // slot 17 (+0x44)
    virtual void V48(int a);                            // slot 18 (+0x48), flip/present
    void UpdateAll();                                   // 0x00408f80
    void SetOrigin(int x, int y);                       // 0x0041af40
    void DrawImage(short* img);                         // 0x0041b060
    void SetClipRect(int x, int y, int w, int h);       // 0x0041abf0
    void SetClipRect(TBRect* r);                        // 0x0041aa90
    void GetClipRect(TBRect* r);                        // 0x0041a920
    UINT SetColor(UINT c);                              // 0x0041acc0
    UINT SetFlags(UINT f);                              // 0x0041ae50
    UINT ClearFlags(UINT f);                            // 0x0041aed0
    void Clear(UINT c);                                 // 0x0041afc0
    void SetLinked(TBBuffer* b);                        // 0x00418de0
    void DrawLine(const TBRect& r);                     // 0x0041a500 (x1,y1,x2,y2 in a TBRect)
    void Plot(const TBPoint& p);                        // 0x0041a7e0
    bool GetPixel(int x, int y);                        // 0x0041af60
    void DrawText(const char* s, int x, int y);         // 0x0041a870
    class TBFont* SetFont(class TBFont* f);             // 0x0041af20

    int m_04;
    int m_08;
    BYTE* m_bits;       // +0x0c
    void* m_palette;    // +0x10
    int m_14[(0x2c - 0x14) / 4];
    int m_pitch;        // +0x2c
    int m_width;        // +0x30
    int m_height;       // +0x34
    int m_bpp;          // +0x38 bytes per pixel
    int m_3c[2];
    UINT m_color;       // +0x44
    UINT m_flags;       // +0x48
    int m_4c[(0x60 - 0x4c) / 4];
};

UINT __fastcall TBMapColor(TBBuffer* buf, UINT rgb);    // 0x0042e1d0
void __fastcall TBSetColorRGB(TBBuffer* buf, UINT rgb); // 0x0042e270

// Window-backed buffer (ctor 0x00439250, size 0x7c).
class TBWinBuffer : public TBBuffer {
public:
    TBWinBuffer(int w, int h, int depth, int flag);     // 0x00439250
    void SetWindow(HWND hwnd);                          // 0x00439620
    int m_60[(0x7c - 0x60) / 4];
};
TBBuffer* __fastcall TBSetCurrentBuffer(TBBuffer* buf); // 0x00418db0

extern int g_bitDepth;          // 0x0047b754
extern TBBuffer* g_tbCurBuffer;   // 0x0047b120



// ---- Toolbox file (vtable 0x00467728, size 0x1c) ----
class TBFile {
public:
    TBFile();                                           // 0x00432630
    virtual ~TBFile();                                  // 0x00432680
    bool Open(const char* name, const char* mode);      // 0x004328c0
    void Close();                                       // 0x00432cc0
    int m_04[6];
};

bool __fastcall CryptWrite(TBFile* f, void* buf, int size, bool crypt); // 0x0042c350
bool __fastcall CryptRead(TBFile* f, void* buf, int size, bool crypt);  // 0x0042c480

void __fastcall TBError(bool fatal, bool minimize, const char* file, int line, const char* msg); // 0x0042e390
void __fastcall TBMessage(const char* msg, bool fatal);                // 0x0042e4d0
char* __fastcall GetString(int id);                                    // 0x00429c80

// ---- High score tables (pbintentry.cpp) ----
struct PlayTimes {          // 0x10, g_playTimes 0x00476e70
    DWORD start;
    DWORD a;
    DWORD b;
    int rnd;
    PlayTimes() { start = 0; a = 0; b = 0; rnd = 0; }
};

struct HighScore {          // 0x60
    HighScore(int a = 0, int b = 0);  // 0x00430340
    __int64 score;          // +0x00
    PlayTimes times;        // +0x08
    int level;              // +0x18 balls per game (BALLS column)
    short lightsOut;        // +0x1c LIGHTS OUT column (player +0x7c)
    short rank;             // +0x1e drawn in the RANK column
    char name[0x28];        // +0x20
    char extra[0x18];       // +0x48
};

struct HighCount {          // 0x44
    UINT count;              // +0x00
    char name[0x28];        // +0x04
    char extra[0x18];       // +0x2c
};

struct HighScoreTable {     // 0x850
    // 0x004303d0
    HighScoreTable(int c0 = 0, const char* n0 = 0, const char* x0 = 0, int c1 = 0,
                   const char* n2 = 0, const char* x2 = 0, int c2 = 0, const char* n1 = 0,
                   const char* x1 = 0);
    HighScore cat[4][5];    // +0x000 [easy/medium/hard/custom][rank 0..4]
    HighCount ext[3];       // +0x780 most brass rings, ride photos, thrill points
};

extern PlayTimes g_playTimes;           // 0x00476e70
extern HighScoreTable g_highScores;     // 0x00476e88 local scores
extern HighScoreTable g_highScores2;    // 0x004776e0 net (world) scores
#include "pinball/pbrandom.h"        // TBRandom g_random (0x00489a18)

#include "pinball/pbplayer.h"        // PBPlayer (player record passed to the high score check)

char* __fastcall FormatNumber(__int64 v, char* buf = 0, UINT size = 0); // 0x0042e590 (ecx=buf, edx=size, v on stack)
int __fastcall GenericInterface(const char* text, const char* button, const char* button2, const char* button3,
                                const char* font, int flags);           // 0x004094c0
int GetTableIndex();                                                    // 0x00413720

void LoadHighScores();
void SaveHighScores();
void __fastcall ClearHighScores();
void SortHighScores();
void ResetHighScores();

extern bool g_restoredGame; // 0x0047c051
extern bool g_cheated; // 0x0047bbc0
extern bool g_noHighScores; // 0x0047bbc2
extern bool g_newHighScore; // 0x0047bbc3
extern int g_gameNumBalls; // 0x0047c06c

// ---- Toolbox resources (RTTI: TBResource, TBFont) ----
class TBResource {
public:
    virtual void Release();     // slot 0
    short* GetFrame(int n);     // 0x00433790
    int AddRef(int delta);      // 0x0043eef0
};

class TBBuffer;
class TBFont : public TBResource {
public:
    int TextWidth(const char* text, int len, int flag);                 // 0x00436120
    int TextHeight(const char* text, int len);                          // 0x004361b0
    void DrawText(TBBuffer* buf, const char* text, int x, int y, int color); // 0x00436200
};

TBFont* __fastcall TBLoadFont(const char* name);    // 0x00435d90
TBResource* __fastcall TBLoadImage(const char* name, UINT flags);  // 0x00433630

// Interface screen (vtable 0x0046681c, size 0x34, ctor 0x00438ab0).
class TBInterface {
public:
    TBInterface();                                  // 0x00438ab0
    ~TBInterface() { Close(); }
    virtual void V00();
    int Load(const char* tbi, int flags);           // 0x00438d00 (returns int: test eax)
    void SetBuffer(TBBuffer* buf);                  // 0x00439110
    void Close();                                   // 0x00439040
    void Show();                                    // 0x004390a0
    void SetPos(int x, int y);                      // 0x004390c0
    int m_04;
    int m_08;
    TBBuffer* m_buffer;     // +0x0c
    int m_10;
    int m_14;
    int m_18;
    int m_width;            // +0x1c
    int m_height;           // +0x20
    TBRect m_rect;          // +0x24 (its dtor gives "delete tbi" an EH state)
};

// Palette (size 0x804).
class TBPalette {
public:
    TBPalette(const char* name, bool apply);    // 0x00439ca0
    char m_00[0x804];
};

// Toolbox text box (ctor 0x0043e620, vtable 0x00467948).
// Empty base with a user dtor: gives TBTextBox/PBText a non-trivial but empty implicit dtor
// (static instances' atexit stubs jmp to the folded `ret` at 0x00402040; locals get EH states).
// Probably x,y,w,h is really a TBRect member; this models it without renaming the fields.
struct TBDtorBase { ~TBDtorBase() {} };
class TBTextBox : public TBDtorBase {
public:
    TBTextBox(const char* text, int format);    // 0x0043e620
    virtual void V00();
    virtual void V04();
    virtual void V08();
    virtual void Draw();                        // slot 3
    int GetExtent(int* w, int* h);              // 0x0043ecc0
    int x, y, w, h;         // +0x04
    const char* text;       // +0x14
    int format;             // +0x18
    int skipLines;          // +0x1c (TBTextControl::m_skipLines)
};

// Interface text box with font (vtable 0x004668ac, size 0x24; out-of-line ctor 0x0040a780).
class PBText : public TBTextBox {
public:
    PBText(TBFont* f = 0) : TBTextBox(0, 7) { font = f; }
    virtual void V00();
    TBFont* font;           // +0x20
};

void __fastcall InitDescript();                          // 0x0042b770
void FreeDescript();                            // 0x0042b870
void __fastcall SetFadeImage(int which, TBResource* img);   // 0x0042ca50

char* __cdecl TBSprintf(const char* fmt, ...);                         // 0x0042e4b0

void* __fastcall TBLoadText(UINT base, const char* file, UINT flags);  // 0x00437100
bool __fastcall TBFreeText(UINT base);                                 // 0x004373c0
char* __fastcall TBGetText(UINT id);                                   // 0x00437440

// ---- Settings (g_prefs 0x0047b610) ----
struct PBPrefs {
    bool music;         // +0x00
    bool sound;         // +0x01
    bool voice;         // +0x02
    char m_03;
    int musicVol;       // +0x04
    int soundVol;       // +0x08
    int voiceVol;       // +0x0c
    int numBalls;       // +0x10
    int timeLimit;      // +0x14
    int tiltWarning;    // +0x18
    int extraBalls;     // +0x1c
    int extraPerBall;   // +0x20
    int replayAt[4];    // +0x24
    int tournament;     // +0x34
    bool euroFormat;    // +0x38
    int ballSaves;      // +0x3c
    int ballSaveTime;   // +0x40
    int extraBallPct;   // +0x44
    int kickback;       // +0x48
    int kickbackMem;    // +0x4c
    int multiball;      // +0x50
    int difficulty;     // +0x54
    int noviceTime;     // +0x58
    int ghostBall;      // +0x5c
    bool bullseye;      // +0x60
    char attractMsg[0x53]; // +0x61
    int nudgeCenterKey; // +0xb4
    int nudgeLeftKey;   // +0xb8
    int nudgeRightKey;  // +0xbc
    int flipLeftKey;    // +0xc0
    int flipRightKey;   // +0xc4
    int plungerKey;     // +0xc8
    int gamepad;        // +0xcc
    int padMap[4][6];   // +0xd0 ("C1".."C4" = "%d,%d,%d,%d,%d,%d")
    bool useShiftKeys;  // +0x130
    bool fullScreen;    // +0x131 (0x0047b741); g_winX.. at +0x134 are separate globals
    char m_132[2];
    int winRect[4];     // +0x134 (same storage as g_winX..g_winH)
    int bitDepth;       // +0x144 (same storage as g_bitDepth)
    int audioDepth;     // +0x148 (same storage as g_audioDepth)
};

// Difficulty presets (0x004668d8, 0x38 each).
struct PrefsPreset {
    int numBalls;
    int ballSaves;
    int ballSaveTime;
    int extraBallPct;
    int kickback;
    int kickbackMem;
    int multiball;
    int difficulty;
    int extraBalls;
    int extraPerBall;
    int replayAt[4];
};
extern const PrefsPreset g_presets[];

// ---- Toolbox registry wrapper (size 0x3f0) ----
class TBRegistry {
public:
    TBRegistry(const char* path);                                       // 0x00441640
    ~TBRegistry();                                                      // 0x00424ef0 (empty, folded)
    void Close();                                                       // 0x00424ef0
    int GetInt(const char* sub, const char* name, int def);             // 0x00441800
    char* GetString(const char* sub, const char* name, const char* def); // 0x00441850
    void SetInt(const char* sub, const char* name, int value);          // 0x00441a10
    void SetString(const char* sub, const char* name, const char* value); // 0x00441a50
    char m_00[0x3f0];
};
// g_registry (0x004783b0) is file-static in pbintvault.cpp

void __fastcall LoadSettings(bool defaults);    // 0x00412640
extern PBPrefs g_prefs;
extern int g_detailLevel;     // 0x0047b75c

// ---- Toolbox interface items ----
struct TBItem;
class TBFont;
typedef UINT (__fastcall *TBItemFn)(TBItem* item, UINT flags);
class TBImage {
public:
    void Draw(int frame, int x, int y, int flags);      // 0x00431680
};
struct TBItemBg {
    int m_00[4];
    TBImage* image;     // +0x10
};

class TBItem {
public:
    virtual void V00();
    virtual void V04();
    virtual void V08();
    virtual void V0c();
    virtual void V10();
    virtual void SetTextLeft(int a, int b, int c);      // slot 5
    virtual void SetTextRight(int a, int b, int c);     // slot 6
    TBRect rect;        // +0x04 (plain copy; see TBGetItemRect)
    TBItem* next;       // +0x14
    TBItem* prev;       // +0x18
    TBItem* link;       // +0x1c filtered list (TBHotspotCollect)
    int id;             // +0x20
    int type;           // +0x24 button type; the generic box buttons keep their hover/press state here
    int group;          // +0x28
    int cursor;         // +0x2c
    UINT flags;         // +0x30
    int dirty;          // +0x34
    int tabOrder;       // +0x38
    TBBuffer* buffer;   // +0x3c
    void* draw;         // +0x40
    TBItemFn click;     // +0x44
    void* action;       // +0x48
    void* focus;        // +0x4c
    TBItemBg* bg;       // +0x50
    int anim;           // +0x54 animation sequence id (TBIButton)
    const char* text;   // +0x58
    UINT style;         // +0x5c (bits 0-1 align, 2+ frame; prefs buttons: enabled)
    TBFont* font;       // +0x60
    int state;          // +0x64
};
TBItem* __fastcall TBFindItem(int id, int group);                      // 0x004382b0
TBItem* __fastcall TBGetButton(int id);                                // 0x0043fe00
bool __fastcall TBGetItemRect(int id, TBRect* r);                      // 0x00440310
TBImage* __fastcall TBGetItemImage(int id);                            // 0x00440490
int __fastcall TBSetItemDirty(int dirty, int id, int group);           // 0x00438380
UINT __fastcall TBClearItemFlags(UINT flags, int id, int group);       // 0x00438330
int __fastcall TBSetItemOn(int id, int on);                            // 0x004410b0
UINT __fastcall TBSetItemFlags(UINT flags, int id, int group);         // 0x004382e0
void __fastcall TBSetItemProcs(int id, void* draw, TBItemFn click, int x); // 0x00438a20
void __fastcall TBPlaySound(UINT id, int a, int vol, bool b, bool c, int d); // 0x00427cb0
extern char g_emptyStr[];       // 0x00477f68
UINT __fastcall TBHiliteItem(UINT id, bool on);                       // 0x0043f1a0
UINT __fastcall TBKeyToItem(int key, UINT mods);                       // 0x0043f360
TBItem* __fastcall TBFindDefaultItem(TBItem* list);                    // 0x004388d0
int __fastcall TBEndDialog(int a, int b);                              // 0x00435ae0
void TBFlushInput();                                                   // 0x004375d0
extern TBItem* g_focusItem;     // 0x0048aa70
extern TBItem* g_itemList;      // 0x0048aa64
extern int g_tbKeyCode;           // 0x0048aa14
extern UINT g_tbKeyMods;          // 0x0048aa2c
extern int g_tbMouseLeft;      // 0x0048aa00
void __fastcall TBSetItemValue(UINT id, int value);                    // 0x004404b0

void __fastcall DrawBoxText(const char* text, int id, TBFont* font, TBBuffer* buf, int align, int shadow); // 0x0040b380
extern TBBuffer* g_hsBuffer;    // 0x00477f38

int __fastcall HighScoreScreen();      // 0x0040b590
int __fastcall NetScoreScreen();      // 0x0040c010

#endif
