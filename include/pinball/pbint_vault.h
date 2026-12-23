// Declarations used only by pbintvault.cpp (pbint package, F4).
#ifndef PBINT_VAULT_H
#define PBINT_VAULT_H

#include "pinball/pbint.h"

char* __fastcall TBStrCpy(char* dst, const char* src);
char* __fastcall TBGetIniString(const char* section, const char* key, const char* def,
                                const char* file);
bool __fastcall CanRunWindowed(int depth);
void __fastcall DetectBitDepth();

extern char g_gameDir[];
extern char g_cdPath[];
extern char g_tbProgramDir[];
extern char g_emptyStr3[];
extern char g_defaultTable[];
extern char g_loginName[];
extern char g_password[];
extern char g_dirServer[];
extern char g_publicKey[];
extern char g_playerNames[4][0x28];
extern int g_winX, g_winY, g_winW, g_winH;
extern int g_audioDepth;
extern int g_curBitDepth;
extern int g_curAudioDepth;
extern int g_isFullScreen;
extern int g_logicDivisor;

// DirectDraw full-screen buffer (size 0x70).
class TBDDBuffer {
public:
    TBDDBuffer(int w, int h, int depth, int flag);
    virtual ~TBDDBuffer();
    int SetDisplayMode(int w, int h, int depth);
    char m_04[0x6c];
};
extern TBDDBuffer* g_ddBuffer;
void __fastcall PBUpdateMenu();   // menu refresh

#endif
