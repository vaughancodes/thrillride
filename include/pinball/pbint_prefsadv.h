// Declarations used only by pbintprefsadv.cpp (pbint package).
#ifndef PBINT_PREFSADV_H
#define PBINT_PREFSADV_H

#include "pinball/pbint.h"
#include "pinball/pbint_screens.h"

// Whole settings block as stored at 0x0047b610 (0x340 bytes, copied with rep movsd).
struct PrefsBlock {
    DWORD d[0xd0];
};

extern bool g_prefsChanged;                 // 0x00478390 (pbintprefs.cpp)
void __fastcall InitPrefsItems();                    // 0x00411030
int __stdcall PrefsAdvProc(HWND hwnd, int msg, int id, int p4);  // 0x00410500 (pbintprefs.cpp)
void __fastcall SaveSettings(bool all);     // 0x00412ed0
void __fastcall DrawRectText(TBRect* r, const char* text, TBFont* font, TBBuffer* buf, int bgId, int align, int shadow); // 0x00413de0
extern int g_curBitDepth;       // 0x0047b760
extern int g_curAudioDepth;     // 0x0047b764


// Animated image as used by the intro animations (same object as TBAnimRes).
class TBAnimSeq {
public:
    virtual void Release();                                    // slot 0
    void Draw(int frame, int x, int y, int flags);             // 0x00431680
    int NumFrames(int seq);                                    // 0x004317b0
    void Load(int id);                                         // 0x00431970
    void Unload(int id);                                       // 0x00431a30
};
void TBPauseInput();                        // 0x004376c0
void __fastcall PBWaitForSounds();          // 0x0042e6d0
void __fastcall PBPlayMovie(const char* name);  // 0x0042e700
void __fastcall TBSound_Stop(int id);       // 0x00441210
void __fastcall TBSound_Load(int id);       // 0x00441290
void __fastcall TBSound_Unload(int id);     // 0x004412b0
extern bool g_introRunning;                 // 0x00478394

#endif
