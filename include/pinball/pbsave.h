// pbsave.h: table selection, saved games and the file dialogs (pbsave.cpp, 0x00425bb0-0x00426420).
// Name of the unit unknown. Shares the game-state declarations of pbtblapi.h.
#ifndef PBSAVE_H
#define PBSAVE_H

#include "pinball/pbtblapi.h"
#include "pinball/pbscore.h"

extern int g_exitCode;                 // 0x004893f8 (pbsys.h g_exitCode)
extern int g_curTime;                  // 0x004893f4
extern bool g_restoredGame; // 0x0047c051 current game was loaded from a save
extern bool g_needRedraw; // 0x0047bb92
extern char* g_tableArg;               // 0x0046f690: table name from the command line / "$USE_DIALOG$"
extern char g_savePath[];              // 0x0047c3a4 (MAX_PATH)
// g_scoreBoard (0x00489438): pinball/pbscore.h
void __fastcall PlayTimer(int a);      // 0x0040a860
void __fastcall EnableJoysticks();           // 0x00408470
void __fastcall NewGame();           // 0x0040e750 (player setup screen)
void __fastcall PBUpdateMenu();           // 0x00429570
void __fastcall AttachWindowBuffer();           // 0x004144f0
void __fastcall PBLight_Reset(int n);  // 0x00417c60
void __fastcall PBPauseClocks(bool a); // 0x0042d340
void __fastcall SetFlippersVisible(bool a);     // 0x004044c0
void __fastcall PBGame_FreeBuffers();           // 0x004266f0 (pbgame.cpp)
char* __fastcall TBFileName(char* path);   // 0x0044aac0 (provisional: file part of a path)
void __fastcall PBApi_SetTable(const char* name, int mode, int b);   // 0x004259e0
void __fastcall PBApi_NewGame();       // 0x00425a40

bool __fastcall PBTableSelected();     // 0x00425bb0
bool __fastcall PBSaveGame();          // 0x00425df0
bool __fastcall PBLoadGame();          // 0x00425fc0
bool __fastcall PBGameFileDialog(bool save);   // 0x00426260
bool __fastcall PBTableFileDialog();   // 0x00426360

// TBFile (include/supt/supt.h) seen through its stream vtable (slot 0 Read, slot 1 Write).
class PBSaveFile {
public:
    PBSaveFile();                                    // 0x00432630
    ~PBSaveFile();                                   // 0x00432680
    virtual int Read(void* buf, int size);
    virtual int Write(const void* buf, int size);
    bool Open(const char* name, const char* mode);   // 0x004328c0
    void Close();                                    // 0x00432cc0
    char m_data[0x18];
};
inline int GetInt(PBSaveFile* f) { int v; f->Read(&v, 4); return v; }
inline void PutInt(PBSaveFile* f, int v) { f->Write(&v, 4); }
bool __fastcall PBGame_SaveBuffers(PBSaveFile* s);   // 0x00426590 (pbgame.cpp)
bool __fastcall PBGame_LoadBuffers(PBSaveFile* s);   // 0x00426620
void __fastcall PBError(const char* msg, bool fatal);  // 0x0042e4d0
#include "pinball/pbtabledesc.h"   // TableDesc* g_tableDLL (0x0048940c)
#define PBSAVE_MAGIC 0x6081968
#define PBSAVE_VERSION 6000
#define PBSAVE_END 0x10011966

extern struct HWND__* g_hWnd;         // 0x0048941c
extern struct HINSTANCE__* g_hInst;   // 0x00489da0
extern char g_tbProgramDir[];              // 0x00489b48 (initial dialog directory)

#endif
