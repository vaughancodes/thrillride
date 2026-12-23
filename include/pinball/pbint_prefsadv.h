// Declarations used only by pbintprefsadv.cpp (pbint package).
#ifndef PBINT_PREFSADV_H
#define PBINT_PREFSADV_H

#include "pinball/pbint.h"
#include "pinball/pbint_screens.h"

// Whole settings block as stored (0x340 bytes, copied with rep movsd).
struct PrefsBlock {
    DWORD d[0xd0];
};

extern bool g_prefsChanged;                 // pbintprefs.cpp
void __fastcall InitPrefsItems();
int __stdcall PrefsAdvProc(HWND hwnd, int msg, int id, int p4);  // pbintprefs.cpp
void __fastcall SaveSettings(bool all);
void __fastcall DrawRectText(TBRect* r, const char* text, TBFont* font, TBBuffer* buf, int bgId, int align, int shadow);
extern int g_curBitDepth;
extern int g_curAudioDepth;


// Animated image as used by the intro animations (same object as TBAnimRes).
class TBAnimSeq {
public:
    virtual void Release();                                    // slot 0
    void Draw(int frame, int x, int y, int flags);
    int NumFrames(int seq);
    void Load(int id);
    void Unload(int id);
};
void TBPauseInput();
void __fastcall PBWaitForSounds();
void __fastcall PBPlayMovie(const char* name);
void __fastcall TBSound_Stop(int id);
void __fastcall TBSound_Load(int id);
void __fastcall TBSound_Unload(int id);
extern bool g_introRunning;

#endif
