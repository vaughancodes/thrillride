// Declarations used only by pbintvault.cpp (pbint package, F4).
#ifndef PBINT_VAULT_H
#define PBINT_VAULT_H

#include "pinball/pbint.h"

void __fastcall TBStrCpy(char* dst, const char* src);          // 0x00433110
char* __fastcall TBGetIniString(const char* section, const char* key, const char* def,
                                const char* file);             // 0x00441c70
bool __fastcall CanRunWindowed(int depth);                     // 0x004135c0
void __fastcall DetectBitDepth();                                         // 0x00412550

extern char g_gameDir[];         // 0x004892e8
extern char g_cdPath[];         // 0x0047b950
extern char g_tbProgramDir[];      // 0x00489b48
extern char g_emptyStr3[];      // 0x0048944c
extern char g_defaultTable[];   // 0x0047ba54
extern char g_loginName[];      // 0x0047b770
extern char g_password[];       // 0x0047b798
extern char g_dirServer[];      // 0x0047b7c0
extern char g_publicKey[];      // 0x0047b888
extern char g_playerNames[4][0x28]; // 0x0047b8b0
extern int g_winX, g_winY, g_winW, g_winH;  // 0x0047b744..0x0047b750
extern int g_audioDepth;        // 0x0047b758
extern int g_curBitDepth;       // 0x0047b760
extern int g_curAudioDepth;     // 0x0047b764
extern int g_isFullScreen;      // 0x0047b768
extern int g_logicDivisor;      // 0x0047b76c

// DirectDraw full-screen buffer (size 0x70).
class TBDDBuffer {
public:
    TBDDBuffer(int w, int h, int depth, int flag);    // 0x0041bc10
    virtual ~TBDDBuffer();
    int SetDisplayMode(int w, int h, int depth);       // 0x0041c020
    char m_04[0x6c];
};
extern TBDDBuffer* g_ddBuffer;  // 0x0048942c
void __fastcall PBUpdateMenu();   // 0x00429570 (menu refresh)

#endif
