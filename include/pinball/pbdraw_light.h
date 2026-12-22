// Playfield lights (0x00417680-0x00417e90). Source file name unknown (no assert strings);
// split out of the pbdraw.cpp range as src/pinball/pblight.cpp.
#ifndef PBDRAW_LIGHT_H
#define PBDRAW_LIGHT_H

struct PBLight;
typedef int (__cdecl *PBLightCallback)(PBLight* l);

struct PBLight              // 0x20 bytes
{
    int index;              // 0x00
    char on;                // 0x04
    char blinking;          // 0x05
    char hidden;            // 0x06
    char attract;           // 0x07
    char endState;          // 0x08
    char frames;            // 0x09
    char bank;              // 0x0a
    int baseFrame;          // 0x0c
    int period;             // 0x10
    int nextTime;           // 0x14
    int endTime;            // 0x18
    PBLightCallback cb;     // 0x1c
};

struct PBLightState         // 0x00479ba0, cleared as a whole (0x327 dwords)
{
    PBLight lights[80];     // 0x479ba0
    int count;              // 0x47a5a0
    int tick;               // 0x47a5a4
    int suspended;          // 0x47a5a8
    int attract;            // 0x47a5ac
    int* attractDelay;      // 0x47a5b0
    int xs[80];             // 0x47a5b4
    int ys[80];             // 0x47a6f4
    int handle;             // 0x47a834
    int attractTime;        // 0x47a838
};

extern PBLightState g_lt;    // 0x00479ba0
extern PBLight g_nullLight;  // 0x00479b80

void __fastcall PBLight_Init();
PBLight* __fastcall PBLight_Get(int i);
void __fastcall PBLight_Draw(PBLight* l);
void __fastcall PBLight_DrawState(PBLight* l, unsigned char state);
void __fastcall PBLight_Shift(int dt);
void __fastcall PBLight_Update();
void __fastcall PBLight_On(int from, int to);
void __fastcall PBLight_Off(int from, int to);
void __fastcall PBLight_Blink(int i, int period, int duration, char endState, PBLightCallback cb);
char __fastcall PBLight_IsBlinking(int i);
void __fastcall PBLight_Stop(int i);
void __fastcall PBLight_Show(int from, int to);
void __fastcall PBLight_SetVisible(int i, bool show);
void __fastcall PBLight_Layout();
void __fastcall PBLight_SetFrames(int i, int n);
void __fastcall PBLight_SetBank(int i, int bank);
int __fastcall PBLight_GetBank(int i);
void __fastcall PBLight_DrawRange(int from, int to, char state);
void __fastcall PBLight_Suspend();
void __fastcall PBLight_Resume();
void __fastcall PBLight_Reset(int n);

void __fastcall PBLight_CalcPositions();
void __fastcall PBLight_AttractDone();
void __fastcall PBLight_StartAttract(int mode);
void __fastcall PBLight_DrawAll();

typedef void (__fastcall *PBTimerFunc)();
int __fastcall PBTimerAdd(float secs, PBTimerFunc f); // 0x00428b20
void __fastcall PBFreeHandle(int h);   // 0x00428c90 (pbtimer?)
extern char g_lightsDisabled;          // 0x0046f69c

#endif
