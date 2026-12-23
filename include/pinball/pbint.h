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

// Toolbox drawing buffer (ctor TBBuffer::TBBuffer, size 0x60).
class TBBuffer {
public:
    TBBuffer(int w, int h, int depth, int flag);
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
    void UpdateAll();
    void SetOrigin(int x, int y);
    void DrawImage(short* img);
    void SetClipRect(int x, int y, int w, int h);
    void SetClipRect(TBRect* r);
    void GetClipRect(TBRect* r);
    UINT SetColor(UINT c);
    UINT SetFlags(UINT f);
    UINT ClearFlags(UINT f);
    void Clear(UINT c);
    void SetLinked(TBBuffer* b);
    void DrawLine(const TBRect& r);                     // x1,y1,x2,y2 in a TBRect
    void Plot(const TBPoint& p);
    bool GetPixel(int x, int y);
    void DrawText(const char* s, int x, int y);
    class TBFont* SetFont(class TBFont* f);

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

UINT __fastcall TBMapColor(TBBuffer* buf, UINT rgb);
void __fastcall TBSetColorRGB(TBBuffer* buf, UINT rgb);

// Window-backed buffer (ctor TBWinBuffer::TBWinBuffer, size 0x7c).
class TBWinBuffer : public TBBuffer {
public:
    TBWinBuffer(int w, int h, int depth, int flag);
    void SetWindow(HWND hwnd);
    int m_60[(0x7c - 0x60) / 4];
};
TBBuffer* __fastcall TBSetCurrentBuffer(TBBuffer* buf);

extern int g_bitDepth;
extern TBBuffer* g_tbCurBuffer;



// ---- Toolbox file (size 0x1c) ----
class TBFile {
public:
    TBFile();
    virtual ~TBFile();
    bool Open(const char* name, const char* mode);
    void Close();
    int m_04[6];
};

bool __fastcall CryptWrite(TBFile* f, void* buf, int size, bool crypt);
bool __fastcall CryptRead(TBFile* f, void* buf, int size, bool crypt);

void __fastcall TBError(bool fatal, bool minimize, const char* file, int line, const char* msg);
void __fastcall TBMessage(const char* msg, bool fatal);
char* __fastcall GetString(int id);

// ---- High score tables (pbintentry.cpp) ----
struct PlayTimes {          // 0x10, g_playTimes
    DWORD start;
    DWORD a;
    DWORD b;
    int rnd;
    PlayTimes() { start = 0; a = 0; b = 0; rnd = 0; }
};

struct HighScore {          // 0x60
    HighScore(int a = 0, int b = 0);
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
    // PBWonTable::PBWonTable
    HighScoreTable(int c0 = 0, const char* n0 = 0, const char* x0 = 0, int c1 = 0,
                   const char* n2 = 0, const char* x2 = 0, int c2 = 0, const char* n1 = 0,
                   const char* x1 = 0);
    HighScore cat[4][5];    // +0x000 [easy/medium/hard/custom][rank 0..4]
    HighCount ext[3];       // +0x780 most brass rings, ride photos, thrill points
};

extern PlayTimes g_playTimes;
extern HighScoreTable g_highScores;     // local scores
extern HighScoreTable g_highScores2;    // net (world) scores
#include "pinball/pbrandom.h"        // TBRandom g_random

#include "pinball/pbplayer.h"        // PBPlayer (player record passed to the high score check)

char* __fastcall FormatNumber(__int64 v, char* buf = 0, UINT size = 0); // ecx=buf, edx=size, v on stack
int __fastcall GenericInterface(const char* text, const char* button, const char* button2, const char* button3,
                                const char* font, int flags);
int GetTableIndex();

void LoadHighScores();
void SaveHighScores();
void __fastcall ClearHighScores();
void SortHighScores();
void ResetHighScores();

extern bool g_restoredGame;
extern bool g_cheated;
extern bool g_noHighScores;
extern bool g_newHighScore;
extern int g_gameNumBalls;

// ---- Toolbox resources (RTTI: TBResource, TBFont) ----
class TBResource {
public:
    virtual void Release();     // slot 0
    short* GetFrame(int n);
    int AddRef(int delta);
};

class TBBuffer;
class TBFont : public TBResource {
public:
    int TextWidth(const char* text, int len, int flag);
    int TextHeight(const char* text, int len);
    void DrawText(TBBuffer* buf, const char* text, int x, int y, int color);
};

TBFont* __fastcall TBLoadFont(const char* name);
TBResource* __fastcall TBLoadImage(const char* name, UINT flags);

// Interface screen (size 0x34, ctor TBInterface::TBInterface).
class TBInterface {
public:
    TBInterface();
    ~TBInterface() { Close(); }
    virtual void V00();
    int Load(const char* tbi, int flags);           // returns int: test eax
    void SetBuffer(TBBuffer* buf);
    void Close();
    void Show();
    void SetPos(int x, int y);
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
    TBPalette(const char* name, bool apply);
    char m_00[0x804];
};

// Toolbox text box (ctor TBTextBox::TBTextBox).
// Empty base with a user dtor: gives TBTextBox/PBText a non-trivial but empty implicit dtor
// (static instances' atexit stubs jmp to the folded `ret` at NullStub; locals get EH states).
// Probably x,y,w,h is really a TBRect member; this models it without renaming the fields.
struct TBDtorBase { ~TBDtorBase() {} };
class TBTextBox : public TBDtorBase {
public:
    TBTextBox(const char* text, int format);
    virtual void V00();
    virtual void V04();
    virtual void V08();
    virtual void Draw();                        // slot 3
    int GetExtent(int* w, int* h);
    int x, y, w, h;         // +0x04
    const char* text;       // +0x14
    int format;             // +0x18
    int skipLines;          // +0x1c (TBTextControl::m_skipLines)
};

// Interface text box with font (size 0x24; out-of-line).
class PBText : public TBTextBox {
public:
    PBText(TBFont* f = 0) : TBTextBox(0, 7) { font = f; }
    virtual void V00();
    TBFont* font;           // +0x20
};

void __fastcall InitDescript();
void FreeDescript();
void __fastcall SetFadeImage(int which, TBResource* img);

char* __cdecl TBSprintf(const char* fmt, ...);

void* __fastcall TBLoadText(UINT base, const char* file, UINT flags);
bool __fastcall TBFreeText(UINT base);
char* __fastcall TBGetText(UINT id);

// ---- Settings (g_prefs) ----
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
    bool fullScreen;    // +0x131; g_winX.. at +0x134 are separate globals
    char m_132[2];
    int winRect[4];     // +0x134 (same storage as g_winX..g_winH)
    int bitDepth;       // +0x144 (same storage as g_bitDepth)
    int audioDepth;     // +0x148 (same storage as g_audioDepth)
};

// Difficulty presets (0x38 each).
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
    TBRegistry(const char* path);
    ~TBRegistry();                                                      // empty, folded
    void Close();
    int GetInt(const char* sub, const char* name, int def);
    char* GetString(const char* sub, const char* name, const char* def);
    void SetInt(const char* sub, const char* name, int value);
    void SetString(const char* sub, const char* name, const char* value);
    char m_00[0x3f0];
};
// g_registry is file-static in pbintvault.cpp

void __fastcall LoadSettings(bool defaults);
extern PBPrefs g_prefs;
extern int g_detailLevel;

// ---- Toolbox interface items ----
struct TBItem;
class TBFont;
typedef UINT (__fastcall *TBItemFn)(TBItem* item, UINT flags);
class TBImage {
public:
    void Draw(int frame, int x, int y, int flags);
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
TBItem* __fastcall TBFindItem(int id, int group);
TBItem* __fastcall TBGetButton(int id);
bool __fastcall TBGetItemRect(int id, TBRect* r);
TBImage* __fastcall TBGetItemImage(int id);
int __fastcall TBSetItemDirty(int dirty, int id, int group);
UINT __fastcall TBClearItemFlags(UINT flags, int id, int group);
int __fastcall TBSetItemOn(int id, int on);
UINT __fastcall TBSetItemFlags(UINT flags, int id, int group);
void __fastcall TBSetItemProcs(int id, void* draw, TBItemFn click, int x);
void __fastcall TBPlaySound(UINT id, int a, int vol, bool b, bool c, int d);
extern char g_emptyStr[];
UINT __fastcall TBHiliteItem(UINT id, bool on);
UINT __fastcall TBKeyToItem(int key, UINT mods);
TBItem* __fastcall TBFindDefaultItem(TBItem* list);
int __fastcall TBEndDialog(int a, int b);
void TBFlushInput();
extern TBItem* g_focusItem;
extern TBItem* g_itemList;
extern int g_tbKeyCode;
extern UINT g_tbKeyMods;
extern int g_tbMouseLeft;
void __fastcall TBSetItemValue(UINT id, int value);

void __fastcall DrawBoxText(const char* text, int id, TBFont* font, TBBuffer* buf, int align, int shadow);
extern TBBuffer* g_hsBuffer;

int __fastcall HighScoreScreen();
int __fastcall NetScoreScreen();

#endif
