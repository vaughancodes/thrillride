// pbsave.h: table selection, saved games and the file dialogs (pbsave.cpp).
// Name of the unit unknown. Shares the game-state declarations of pbtblapi.h.
#ifndef PBSAVE_H
#define PBSAVE_H

#include "pinball/pbtblapi.h"
#include "pinball/pbscore.h"

extern int g_exitCode;                 // pbsys.h g_exitCode
extern int g_curTime;
extern bool g_restoredGame; // current game was loaded from a save
extern bool g_needRedraw;
extern char* g_tableArg;               // table name from the command line / "$USE_DIALOG$"
extern char g_savePath[];              // MAX_PATH
// g_scoreBoard: pinball/pbscore.h
void __fastcall PlayTimer(int a);
void __fastcall EnableJoysticks();
void __fastcall NewGame();           // player setup screen
void __fastcall PBUpdateMenu();
void __fastcall AttachWindowBuffer();
void __fastcall PBLight_Reset(int n);
void __fastcall PBPauseClocks(bool a);
void __fastcall SetFlippersVisible(bool a);
void __fastcall PBGame_FreeBuffers();           // pbgame.cpp
char* __fastcall TBFileName(char* path);   // provisional: file part of a path
void __fastcall PBApi_SetTable(const char* name, int mode, int b);
void __fastcall PBApi_NewGame();

bool __fastcall PBTableSelected();
bool __fastcall PBSaveGame();
bool __fastcall PBLoadGame();
bool __fastcall PBGameFileDialog(bool save);
bool __fastcall PBTableFileDialog();

// TBFile (include/supt/supt.h) seen through its stream vtable (slot 0 Read, slot 1 Write).
class PBSaveFile {
public:
    PBSaveFile();
    ~PBSaveFile();
    virtual int Read(void* buf, int size);
    virtual int Write(const void* buf, int size);
    bool Open(const char* name, const char* mode);
    void Close();
    char m_data[0x18];
};
inline int GetInt(PBSaveFile* f) { int v; f->Read(&v, 4); return v; }
inline void PutInt(PBSaveFile* f, int v) { f->Write(&v, 4); }
bool __fastcall PBGame_SaveBuffers(PBSaveFile* s);   // pbgame.cpp
bool __fastcall PBGame_LoadBuffers(PBSaveFile* s);
void __fastcall PBError(const char* msg, bool fatal);
#include "pinball/pbtabledesc.h"   // TableDesc* g_tableDLL
#define PBSAVE_MAGIC 0x6081968
#define PBSAVE_VERSION 6000
#define PBSAVE_END 0x10011966

extern struct HWND__* g_hWnd;
extern struct HINSTANCE__* g_hInst;
extern char g_tbProgramDir[];              // initial dialog directory

#endif
