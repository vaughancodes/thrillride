// pbsupt.cpp: table-info accessors, light flag helpers, cheat-code matching, misc support.
// Most of this works on the current player record (g_curPlayerRec): score and stats are kept twice,
// once negated, so a memory poke can be detected (PBSupt_ScoreValid). Also the screen
// cross-fade (PBFadeScreen) and the pause/resume clock shift.
#include <windows.h>
#include <stdlib.h>
#include <ctype.h>
#include "pinball/pbsys.h"

#define PBSUPT_FILE "D:\\PB\\GAME\\SOURCE\\pbsupt.cpp"

extern int g_bitDepth; // 0x0047b754 screen bpp?
extern int g_detailLevel; // 0x0047b75c

// True when the display/machine is good enough for the 16-bit cross-fade effects.
// FUNCTION: PINBALL 0x0042ca30
int __fastcall PBSupt_HighColor()
{
    if (g_bitDepth >= 15 && g_detailLevel >= 25)
        return 1;
    return 0;
}

struct PBRect {
    int x, y, w, h;
    PBRect(int ax, int ay, int aw, int ah) { x = ax; y = ay; w = aw; h = ah; }
    ~PBRect() {}
};
// TBBuffer (pinball/tbbuffer.h; ctor-copy 0x00418b30, 0x60 bytes).
class PBBitmap {
public:
    PBBitmap(PBBitmap* src, int flag);
    virtual ~PBBitmap();                                   // +0x00
    virtual void Invalidate(PBRect* r);                    // +0x04
    virtual void Lock(int a);                              // +0x08
    virtual void Unlock(int a);                            // +0x0c
    virtual void RealizePalette(int a);                    // +0x10
    virtual void SetPalette(int a);                        // +0x14
    virtual void DrawBitmap(void* bmp, int x, int y, int flags);   // +0x18
    virtual void FillRect(PBRect* r);                      // +0x1c
    virtual int GetDC();                                   // +0x20
    virtual void ReleaseDC(int dc);                        // +0x24
    virtual int GetWindow();                               // +0x28
    virtual void Paint(int wnd, int dc);                   // +0x2c
    virtual int GetPixelFormat();                          // +0x30
    virtual void SetPixelFormat(int v);                    // +0x34
    virtual void Copy(PBRect* src, PBBitmap* dst, PBRect* dstRect);   // +0x38
    virtual void RemoveDirty(PBRect* r, bool clip);        // +0x3c
    virtual void AddDirtyRect(PBRect* r, bool clip);       // +0x40
    virtual void AddDirty(int x, int y, int w, int h, bool clip);     // +0x44
    virtual void Present(bool clear);                      // +0x48
    char pad04[0x0c - 4];
    char* m_bits;                    // +0x0c
    char pad10[0x2c - 0x10];
    int m_pitch;                     // +0x2c
    int m_w;                         // +0x30
    int m_h;                         // +0x34
    char pad38[0x60 - 0x38];
};
static PBBitmap* s_fadeFrom;          // 0x00489518 fade source copy
static PBBitmap* s_fadeTo;          // 0x0048951c fade target copy

// Snapshot img for the next PBFadeScreen: which 1 = the screen being faded from (only kept in
// high colour), 2 = the screen being faded to. img 0 just frees the snapshot.
// FUNCTION: PINBALL 0x0042ca50
void __fastcall SetFadeImage(int which, PBBitmap* img)
{
    switch (which) {
    case 1:
        if (s_fadeFrom)
            delete s_fadeFrom;
        s_fadeFrom = 0;
        if (!img)
            return;
        if (!(char)PBSupt_HighColor())
            return;
        s_fadeFrom = new PBBitmap(img, 1);
        {
            PBRect r(0, 0, img->m_w, img->m_h);
            img->Copy(&r, s_fadeFrom, &r);
        }
        break;
    case 2:
        if (s_fadeTo)
            delete s_fadeTo;
        s_fadeTo = 0;
        if (!img)
            return;
        s_fadeTo = new PBBitmap(img, 1);
        PBRect toRect(0, 0, img->m_w, img->m_h);   // DECOMP: case scope, not a block: own frame slot
        img->Copy(&toRect, s_fadeTo, &toRect);
        break;
    }
}

typedef void (__fastcall* BlendFn)(const void* a, const void* b, void* dst, int n, int alpha);
BlendFn __fastcall GetBlendFunc(int alpha, int bpp, int flags);   // 0x0042c730 (pbblend)
void __fastcall TBSetCursor(int a, int b);                        // 0x00437980
void __fastcall PBSupt_Emms();
extern int g_fadeBpp; // 0x00472d68 blend bpp
extern bool g_usingMMX;              // 0x00489514

// Cross-fade surf from snapshot 1 to snapshot 2, then free both. speed <= 0 picks a speed from
// g_detailLevel; higher speed = bigger alpha steps (alpha runs 0..256). Without high colour (or
// snapshot 1) it just blits snapshot 2.
// FUNCTION: PINBALL 0x0042cb90
void __fastcall PBFadeScreen(PBBitmap* surf, bool unused, float speed)
{
    if (speed <= 0.0f) {
        if (g_detailLevel < 25)
            speed = 0.25f;
        else if (g_detailLevel < 50)
            speed = 0.5f;
        else {
            speed = 1.0f;
            if (g_detailLevel >= 100)
                speed = 2.0f;
        }
    }
    if (s_fadeFrom && s_fadeTo && surf && (char)PBSupt_HighColor()) {
        int w = surf->m_w;
        int h = surf->m_h;
        TBSetCursor(-5, -1);         // hide the cursor during the fade
        int step;
        if (speed >= 16.0f)
            step = 4;
        else if (speed >= 8.0f)
            step = 8;
        else if (speed >= 4.0f)
            step = 16;
        else if (speed >= 2.0f)
            step = 32;
        else if (speed >= 1.0f)
            step = 64;
        else
            step = 128;
        for (int alpha = 0; alpha <= 256; alpha += step) {
            if (!alpha)
                continue;
            BlendFn fn[2];
            fn[0] = fn[1] = GetBlendFunc(alpha, g_fadeBpp, step >= 64 ? 2 : 0);
            if (step >= 32)              // coarse steps: odd rows lag half a step to smooth it out
                fn[1] = GetBlendFunc(alpha - step / 2, g_fadeBpp, 0);
            surf->Lock(0);
            for (int y = 0; y < h; y++)
                fn[y % 2](s_fadeTo->m_bits + s_fadeTo->m_pitch * y,
                          s_fadeFrom->m_bits + s_fadeFrom->m_pitch * y,
                          surf->m_bits + surf->m_pitch * y, w, alpha);
            if (g_usingMMX)
                PBSupt_Emms();           // MMX blenders leave the FPU in MMX state
            surf->Unlock(0);
            surf->AddDirty(0, 0, w, h, 1);
            surf->Present(1);
            TBPumpMessages(-0x22, 0);    // keep Windows responsive between frames
        }
        TBSetCursor(0, -1);
    } else if (s_fadeTo && surf) {
        int w = surf->m_w;
        int h = surf->m_h;
        PBRect r(0, 0, w, h);
        s_fadeTo->Copy(&r, surf, &r);
        surf->AddDirty(0, 0, w, h, 1);
        surf->Present(1);
    }
    SetFadeImage(1, 0);
    SetFadeImage(2, 0);
    if (g_usingMMX)
        PBSupt_Emms();
}

// FUNCTION: PINBALL 0x0042ce60
void __fastcall PBSupt_Emms()
{
    __asm emms
}

#include "pinball/pbplayer.h"        // PBPlayer, g_curPlayerRec

// Player has an extra ball waiting (+0x04, bumped by PBAwardExtraBall).
// FUNCTION: PINBALL 0x0042ce70
BOOL __fastcall PBHasExtraBall()
{
    return g_curPlayerRec->extraBalls > 0;
}

// Anti-tamper: every stat must equal minus its shadow copy.
// FUNCTION: PINBALL 0x0042ce90
bool __fastcall PBSupt_ScoreValid(PBPlayer* s)
{
    if (s->score == -s->negScore && s->brassRings == -s->negBrassRings && s->ridePhotos == -s->negRidePhotos
        && s->thrillPoints == -s->negThrillPoints && s->lightsOut == -s->negLightsOut)
        return true;
    return false;
}

extern bool g_tilted; // 0x0047bb95 scoring disabled (tilt?)
static int s_scoreThresholds[4];     // 0x0047b634
void __fastcall PBAwardExtraBall(int show, bool checkLimit);

// Add points (doubled while double scoring is on) and award an extra ball for each
// non-zero threshold the score just crossed. Returns the points actually added.
// FUNCTION: PINBALL 0x0042cf00
unsigned int __fastcall PBAddScore(unsigned int pts)
{
    if (g_tilted)
        return 0;
    if (g_curPlayerRec->doubleScoring)
        pts += pts;
    __int64 old = g_curPlayerRec->score;
    g_curPlayerRec->score += pts;
    g_curPlayerRec->negScore -= pts;
    for (int i = 0; i < 4; i++) {
        if (s_scoreThresholds[i]) {
            if (g_curPlayerRec->score >= s_scoreThresholds[i] && old < s_scoreThresholds[i])
                PBAwardExtraBall(1, true);
        }
    }
    return pts;
}

// FUNCTION: PINBALL 0x0042cfc0
void __fastcall PBAddStats(int a, int b, int c, int d)
{
    g_curPlayerRec->brassRings += a;
    g_curPlayerRec->ridePhotos += b;
    g_curPlayerRec->thrillPoints += c;
    g_curPlayerRec->lightsOut += d;
    g_curPlayerRec->negBrassRings -= a;
    g_curPlayerRec->negRidePhotos -= b;
    g_curPlayerRec->negThrillPoints -= c;
    g_curPlayerRec->negLightsOut -= d;
}

// FUNCTION: PINBALL 0x0042d060
void __fastcall PBAddBonus(unsigned int n)
{
    if (!g_tilted)
        g_curPlayerRec->bonus += n;
}

// +0x54 is a counter capped at 0x400; +0x58 holds it (PBResetBonusMultiplier resets it to 1 unless held).
// FUNCTION: PINBALL 0x0042d090
void __fastcall PBAddBonusMultiplier()
{
    if (g_curPlayerRec->bonusMult < 0x400)
        g_curPlayerRec->bonusMult++;
}

// FUNCTION: PINBALL 0x0042d0b0
void __fastcall PBResetBonusMultiplier()
{
    if (!g_curPlayerRec->bonusMultHeld)
        g_curPlayerRec->bonusMult = 1;
}

// FUNCTION: PINBALL 0x0042d0d0
int __fastcall PBGetBonusMultiplier()
{
    return g_curPlayerRec->bonusMult;
}

// FUNCTION: PINBALL 0x0042d0e0
void __fastcall PBReleaseBonusMultiplier()
{
    g_curPlayerRec->bonusMultHeld = false;
}

// FUNCTION: PINBALL 0x0042d0f0
void __fastcall PBHoldBonusMultiplier()
{
    g_curPlayerRec->bonusMultHeld = true;
}

// FUNCTION: PINBALL 0x0042d100
bool __fastcall PBBonusMultiplierHeld()
{
    return g_curPlayerRec->bonusMultHeld;
}

struct PBLightInfo {                 // 100 bytes
    char pad00[0x50];
    unsigned int flags;              // +0x50
    char pad54[100 - 0x54];
};
extern PBLightInfo* g_objects; // 0x00489414

// Light flag 0x1000000 on lights first..last (last < 0 = just first).
// FUNCTION: PINBALL 0x0042d110
void __fastcall PBSupt_ClearLightFlag(int first, int last)
{
    if (first < 0)
        return;
    if (last < 0)
        last = first;
    for (int i = first; i <= last; i++)
        g_objects[i].flags &= ~0x1000000;
}

// FUNCTION: PINBALL 0x0042d150
void __fastcall PBSupt_SetLightFlag(int first, int last)
{
    if (first < 0)
        return;
    if (last < 0)
        last = first;
    for (int i = first; i <= last; i++)
        g_objects[i].flags |= 0x1000000;
}

extern int g_gameExtraBalls; // 0x0047c078
extern int g_gameExtraPerBall; // 0x0047c07c

// Extra-ball limit check: false once the per-game (g_gameExtraBalls) or second (g_gameExtraPerBall, if > 0)
// limit is reached.
// FUNCTION: PINBALL 0x0042d190
bool __fastcall PBCanAwardExtraBall()
{
    if (g_curPlayerRec->extraBallsGame >= g_gameExtraBalls)
        return false;
    if (g_curPlayerRec->extraBallsThisBall >= g_gameExtraPerBall && g_gameExtraPerBall > 0)
        return false;
    return true;
}

void __fastcall PBLight_StartAttract(int a);

void __fastcall PBPlaySound(int id, int pan, int volPct, bool b1, bool b2, int delay);   // 0x00427cb0
void __fastcall PBQueueMusic(int track, int mode, int slot);    // 0x00427ec0
void __fastcall PBLight_On(int from, int to);                   // 0x00417910

// show: scoreboard message, sound, music and light from the table DLL's extra-ball settings.
// FUNCTION: PINBALL 0x0042d1c0
void __fastcall PBAwardExtraBall(int show, bool checkLimit)
{
    if (checkLimit && !PBCanAwardExtraBall())
        return;
    if (show) {
        PBLight_StartAttract(3);
        g_scoreBoard->Interrupt3T(5, 0x4e25, 0, 0, 0x4f66, 0, 3, 0x1000);
        PBPlaySound(g_tableDLL->extraBallSound, 0, 100, false, false, -1);
        PBQueueMusic(g_tableDLL->extraBallMusic, 2, -1);
        if (g_tableDLL->extraBallLamp >= 0)
            PBLight_On(g_tableDLL->extraBallLamp, -1);
    }
    g_curPlayerRec->extraBalls++;
    g_curPlayerRec->extraBallsGame++;
    g_curPlayerRec->extraBallsThisBall++;
}

// FUNCTION: PINBALL 0x0042d270
void __fastcall PBAwardContinue(int play)
{
    if (g_numPlayers > 1)
        return;
    if (play && g_scoreBoard) {
        PBLight_StartAttract(3);
        g_scoreBoard->Interrupt1(5, 0x4e22, 2, 0);
    }
    g_curPlayerRec->continues++;
    if (g_curPlayerRec->continues > 99)
        g_curPlayerRec->continues = 99;
}

struct PBBall {                      // 0xf0 bytes (g_balls, 16 entries)
    char pad00[0x70];
    int time;                        // +0x70
    char pad74[0x78 - 0x74];
    int active;                      // +0x78
    char pad7c[0xf0 - 0x7c];
};
extern PBBall* g_balls; // 0x0047bb58
class PBTable;
extern PBTable* g_table;             // 0x00489408 (pinball/pbcore.h)
static unsigned int s_pauseStart;    // 0x00489520
static unsigned int s_pauseEnd;      // 0x00489524
void __fastcall PBTimer_Adjust(int delta);   // 0x00428a80
void __fastcall PBStub(int a);            // 0x00424ef0 (DECOMP: empty, ICF-folded)
void __fastcall PBLight_Shift(int dt);       // 0x00417750

// pause = true records the start time; false shifts every running clock (timers, lights, ball
// timers) forward by the paused time so nothing expires while paused.
// FUNCTION: PINBALL 0x0042d340
void __fastcall PBPauseClocks(bool pause)
{
    if (pause) {
        if (!s_pauseStart)
            s_pauseStart = timeGetTime();
        return;
    }
    if (!s_pauseStart || g_paused || g_needRedraw)
        return;
    s_pauseEnd = timeGetTime();
    if (g_table) {
        int dt = s_pauseEnd - s_pauseStart;
        PBTimer_Adjust(dt);
        PBStub(dt);
        PBLight_Shift(dt);
        for (int i = 0; i < 16; i++) {
            if (g_balls[i].active && g_balls[i].time)
                g_balls[i].time += dt;
        }
    }
    s_pauseEnd = 0;
    s_pauseStart = 0;
}

// out = current table base name + suffix.
// FUNCTION: PINBALL 0x0042d2d0
void __fastcall PBGetTableFilename(char* out, const char* suffix)
{
    if (!out) {
        PBError("GetTableFilename - received NULL!", false);
        return;
    }
    TBStrCpy(out, g_curPlayerRec->table);
    TBStrCat(out, suffix);
}

// FUNCTION: PINBALL 0x0042d310
void __fastcall PBIntToStr(int n, char* out)
{
    char buf[40];
    itoa(n, buf, 10);
    TBStrCpy(out, buf);
}

static char s_cheatBuf[0x41] = "";    // 0x0046f6a2 ([0] is a separator; typed code at +1)
extern char g_emptyStr[];              // 0x00477f68 empty message
extern bool g_cheated; // 0x0047bbc0
extern bool g_noHighScores; // 0x0047bbc2
bool __fastcall PBMatchCode(const char* typed, const char* code);
const char* __fastcall PBGetString(int id);     // 0x00429c80 (pbinetscore)
typedef int (__cdecl* PBCheatFn)(const char* code, int* sound, int* msg, char** str);

int __fastcall PBCheckCheat(const char* code, int* sound, int* msg, char** str);

// Keyboard hook for cheat codes. '!' (when start is set) begins a code, further chars are
// appended (max 63), Enter submits it: built-in codes first, then the table DLL's OnCheat.
// Result 0 = unknown code, 1/2/3 = accepted (3 also sets g_cheated/g_noHighScores); the callee may
// override the sound and message.
// FUNCTION: PINBALL 0x0042d400
void __fastcall PBCheatKey(int ch, int vk, bool resetIdle, bool start)
{
    if (vk == 13 && strlen(s_cheatBuf) != 0) {
        int sound = 0;
        int msg = 0;
        char* str = 0;
        s_cheatBuf[0] = 0;               // drop the leading '!'; code text starts at +1
        int r = PBCheckCheat(s_cheatBuf + 1, &sound, &msg, &str);
        if (!r && g_tableDLL && g_tableDLL->Cheat)
            r = g_tableDLL->Cheat(s_cheatBuf + 1, &sound, &msg, &str);
        switch (r) {
        case 0:
            if (!sound)
                sound = 0xbeb;
            if (!str && !msg)
                str = (char*)PBGetString(0x4f31);
            break;
        case 1:
            if (!sound)
                sound = 0xbec;
            if (!str && !msg)
                str = (char*)PBGetString(0x4f32);
            break;
        case 2:
            if (!sound)
                sound = 0xbea;
            if (!str && !msg)
                str = (char*)PBGetString(0x4f33);
            break;
        case 3:
            if (!sound)
                sound = 0xbea;
            if (!str && !msg)
                str = (char*)PBGetString(0x4f34);
            g_cheated = true;
            g_noHighScores = true;
            break;
        }
        if (sound > 0)
            PBPlaySound(sound, 0, 100, false, false, -1);
        if (msg > 0)
            PBMessageBox(PBGetString(msg), "OK", 0, 0, "VerdanaB18.TBF", 0x27);
        if (str && *str)
            PBMessageBox(str, "OK", 0, 0, "VerdanaB18.TBF", 0x27);
        return;
    }
    if (!ch)
        return;
    unsigned int len = strlen(s_cheatBuf);
    if (ch != '!' || !start) {
        if (!len)
            return;
        if (ch != '!')
            goto append;
    }
    s_cheatBuf[0] = 0;
append:
    if (len < 0x3f)
        strcat(s_cheatBuf, PBFormat("%c", ch));
    if (resetIdle) {
        g_tbKeyChar = 0;
        g_tbKeyCode = 0;
    }
}

// Built-in codes. The literals are padded: only every other char counts (see PBMatchCode),
// so "g$O1" is GO and "A_S_S_E_R_T_1_" is ASSERT1. ASSERT1-3 test the error paths.
// FUNCTION: PINBALL 0x0042d650
int __fastcall PBCheckCheat(const char* code, int* sound, int* msg, char** str)
{
    if (PBMatchCode(code, "g$O1")) {
        *sound = 0xbea;
        *str = g_emptyStr;
        g_demoMode = true;
        return 2;
    }
    if (PBMatchCode(code, "A_S_S_E_R_T_1_")) {
        *sound = 0xbea;
        *str = g_emptyStr;
        PBError("This is PBError() Non Fatal", false);
        PBError("This is PBError() Fatal", true);
        return 2;
    }
    if (PBMatchCode(code, "A_S_S_E_R_T_2_")) {
        *sound = 0xbea;
        *str = g_emptyStr;
        PBError("ReleaseBuildError() Non Fatal", false);
        PBError("ReleaseBuildError() Fatal", true);
        return 2;
    }
    if (PBMatchCode(code, "A_S_S_E_R_T_3_")) {
        *sound = 0xbea;
        *str = g_emptyStr;
#line 709
        PBAssert(false, true, PBSUPT_FILE, __LINE__, "General Assert error!");
        return 2;
    }
    return 0;
}

// Case-insensitive compare of typed against code[0], code[2], code[4]... (code is twice as long).
// FUNCTION: PINBALL 0x0042d760
bool __fastcall PBMatchCode(const char* typed, const char* code)
{
    int len = strlen(typed);
    if (len != (int)strlen(code) / 2)
        return false;
    while (len > 0) {
        if (toupper(*typed) != toupper(*code))
            return false;
        len--;
        typed++;
        code += 2;
    }
    return true;
}
