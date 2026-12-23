// pbsave.cpp (name unknown): table selection, saved games and the Win32 file dialogs,
// 0x00425bb0-0x00426420. Followed by pbgame.cpp (0x00426420).
//
// Save file layout (all little-endian ints, written through TBFile's stream vtable):
//   PBSAVE_MAGIC, PBSAVE_VERSION (6000), numPlayers, curPlayer, loaded-from-save flag,
//   game settings block (0x340 bytes), 4 player records (4 x 0xa0), the pbgame.cpp memory
//   buffers (count, then size/id/data each), PBSAVE_END.
// PBPauseClocks(true/false) brackets anything modal (dialogs, loading) so the game clocks
// are shifted by the time spent there.
#include <windows.h>
#include <commdlg.h>
#include <stdio.h>
#include "pinball/pbsave.h"

// Runs after the table/player selection screens. Exit code 6 restarts the current table;
// otherwise picks the table (command line, "$USE_DIALOG$" -> file dialog, default TBL6MAIN),
// starts a new game and loads it. Returns false if no table is to be loaded.
// FUNCTION: PINBALL 0x00425bb0
bool __fastcall PBTableSelected()
{
    g_gameSettings = g_settings;    // the running game uses a copy of the options
    g_restoredGame = 0;
    PlayTimer(2);
    EnableJoysticks();
    if (g_exitCode == 6)
        goto restart;
    if (g_exitCode != 5) {
        g_numPlayers = 1;
        NewGame();                // player setup screen
    }
    if (g_exitCode == 6) {
restart:
        g_gameStartMode = 2;
        PBUpdateMenu();                // refresh menu check/enable states
        g_exitCode = 0;
        AttachWindowBuffer();
        PBAnim_Shutdown();
        PBObj_StopAll();
        PBLight_Reset(0x50);
        g_needRedraw = 0;
        PBPauseClocks(false);
        g_exitCode = 0;
        g_curTime = timeGetTime();
        PBPauseClocks(true);
        PBInit_LoadTable();
        PBPauseClocks(false);
        g_scoreBoard->Layout();
        SetFlippersVisible(true);
        g_gameOver = 0;
        g_cheated = 0;
        g_newHighScore = 0;
        return true;
    }
    if (g_tableLoadMode == -1)
        return false;
    const char* name = g_tableArg;
    if (strcmp(name, "$USE_DIALOG$") == 0) {
        if (!PBTableFileDialog())
            return true;
        TBStrCpy(g_savePath, TBFileName(g_savePath));
        char* dot = strrchr(g_savePath, '.');
        if (dot)
            *dot = 0;
        name = g_savePath;          // DLL base name without extension
    } else if (strlen(name) == 0) {
        name = "TBL6MAIN";
    }
    PBApi_SetTable(name, 2, 0);
    for (int i = 0; i < g_numPlayers; i++)
        TBStrCpy(g_players[i].table, name);
    if (g_tableLoadMode == -1)      // PBApi_SetTable may refuse the table
        return false;
    g_gameStartMode = 2;
    PBUpdateMenu();
    g_needRedraw = 0;
    PBPauseClocks(false);
    g_exitCode = 0;
    AttachWindowBuffer();
    PBAnim_Shutdown();
    PBObj_StopAll();
    PBGame_FreeBuffers();                    // drop saved-game buffers from the previous game
    PBLight_Reset(0x50);
    g_curTime = timeGetTime();
    PBApi_NewGame();
    PBPauseClocks(true);
    PBInit_LoadTable();
    PBPauseClocks(false);
    g_scoreBoard->Layout();
    return true;
}

// Asks for a file name and writes the save file (layout above). The table DLL gets OnSave first
// so it can stash its state in the pbgame.cpp buffers.
// FUNCTION: PINBALL 0x00425df0
bool __fastcall PBSaveGame()
{
    PBPauseClocks(true);
    if (!PBGameFileDialog(true)) {
        PBPauseClocks(false);
        return false;
    }
    PBPauseClocks(false);
    int magic;                      // DECOMP: function scope: its store lands before the vtable load
    PBSaveFile* f = new PBSaveFile;
    if (!f->Open(g_savePath, "wb")) {
        PBError("Unable to create game file.", false);
    } else {
        if (g_tableDLL->Save)
            g_tableDLL->Save();
        magic = PBSAVE_MAGIC;
        f->Write(&magic, 4);
        PutInt(f, PBSAVE_VERSION);
        PutInt(f, g_numPlayers);
        PutInt(f, g_curPlayer);
        PutInt(f, g_restoredGame);
        f->Write(&g_gameSettings, 0x340);
        f->Write(g_players, 0x280);
        if (!PBGame_SaveBuffers(f)) {
            PBError("Unable to save game.", false);
            f->Close();
        } else {
            int end = PBSAVE_END;
            f->Write(&end, 4);
            f->Close();
            delete f;
            return true;
        }
    }
    delete f;
    return false;
}

// Reads a save file back into the settings/player globals and switches to the saved player's
// table (load mode 1). A bad buffer block or end marker is a fatal error.
// FUNCTION: PINBALL 0x00425fc0
bool __fastcall PBLoadGame()
{
    PBPauseClocks(true);
    if (!PBGameFileDialog(false)) {
        PBPauseClocks(false);
        return false;
    }
    PBPauseClocks(false);
    PBSaveFile* f = new PBSaveFile;
    if (!f->Open(g_savePath, "rb")) {
        PBError("Unable to open saved game.", false);
        delete f;
        return false;
    }
    int magic = 0;
    if (f->Read(&magic, 4) != 4 || magic != PBSAVE_MAGIC) {
        PBError("Invalid saved game.", false);
        f->Close();
        delete f;
        return false;
    }
    // DECOMP: one block-scoped `v` per read, and the scoped `end`, give the original stack slots
    {
        int v;
        f->Read(&v, 4);
        if (v != PBSAVE_VERSION) {
            PBError("Invalid saved game.", false);
            f->Close();
            delete f;
            return false;
        }
        g_tableLoadMode = 1;
        g_tableStartParam = 0;
    }
    {
        int v;
        f->Read(&v, 4);
        g_numPlayers = v;
    }
    {
        int v;
        f->Read(&v, 4);
        g_noHighScores = 1;
        g_curPlayer = v;
    }
    {
        int v;
        f->Read(&v, 4);
        g_restoredGame = v != 0;
    }
    f->Read(&g_gameSettings, 0x340);
    f->Read(g_players, 0x280);
    if (!PBGame_LoadBuffers(f)) {
        f->Close();
        delete f;
        PBError("Unable to load saved game.", true);
        return false;
    }
    {
        int end = 0;
        if (f->Read(&end, 4) == 4 && end == PBSAVE_END) {
            f->Close();
            delete f;
            g_curPlayerRec = &g_players[g_curPlayer];
            PBApi_SetTable(g_curPlayerRec->table, 1, 0);
            PBPauseClocks(false);
            return true;
        }
        f->Close();
        delete f;
        PBError("Unable to load saved game.", true);
        return false;
    }
}

// Common file dialog for "*.sav" files; fills g_savePath. Returns false if cancelled.
// FUNCTION: PINBALL 0x00426260
bool __fastcall PBGameFileDialog(bool save)
{
    if (save)
        TBStrCpy(g_savePath, "Pinball Game.sav");
    else
        sprintf(g_savePath, "*.%s", "sav");
    OPENFILENAME ofn;
    memset(&ofn, 0, sizeof(ofn));
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = g_hWnd;
    ofn.hInstance = g_hInst;
    ofn.lpstrFilter = "Pinball Games\0*.sav\0";
    ofn.lpstrCustomFilter = 0;
    ofn.nMaxCustFilter = 0;
    ofn.nFilterIndex = 1;
    ofn.lpstrFile = g_savePath;
    ofn.nMaxFile = MAX_PATH;
    ofn.lpstrFileTitle = 0;
    ofn.nMaxFileTitle = 0;
    ofn.lpstrInitialDir = g_tbProgramDir;
    ofn.lpstrTitle = "Pinball Games";
    ofn.Flags = 0x880e;   // NOREADONLYRETURN | PATHMUSTEXIST | NOCHANGEDIR | HIDEREADONLY | OVERWRITEPROMPT
    ofn.nFileOffset = 0;
    ofn.nFileExtension = 0;
    ofn.lpstrDefExt = "sav";
    ofn.lCustData = 0;
    ofn.lpfnHook = 0;
    ofn.lpTemplateName = 0;
    if (save) {
        if (GetSaveFileName(&ofn))
            return true;
    } else {
        if (GetOpenFileName(&ofn))
            return true;
    }
    return false;
}

// Lets the user pick a table DLL; fills g_savePath. Returns false if cancelled.
// FUNCTION: PINBALL 0x00426360
bool __fastcall PBTableFileDialog()
{
    TBStrCpy(g_savePath, "*.DLL");
    OPENFILENAME ofn;
    memset(&ofn, 0, sizeof(ofn));
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = g_hWnd;
    ofn.hInstance = g_hInst;
    ofn.lpstrFilter = "Pinball Tables\0*.dll\0";
    ofn.lpstrCustomFilter = 0;
    ofn.nMaxCustFilter = 0;
    ofn.nFilterIndex = 1;
    ofn.lpstrFile = g_savePath;
    ofn.nMaxFile = MAX_PATH;
    ofn.lpstrFileTitle = 0;
    ofn.nMaxFileTitle = 0;
    ofn.lpstrInitialDir = g_tbProgramDir;
    ofn.lpstrTitle = "Pinball Tables";
    ofn.Flags = 0x880e;   // NOREADONLYRETURN | PATHMUSTEXIST | NOCHANGEDIR | HIDEREADONLY | OVERWRITEPROMPT
    ofn.nFileOffset = 0;
    ofn.nFileExtension = 0;
    ofn.lpstrDefExt = "DLL";
    ofn.lCustData = 0;
    ofn.lpfnHook = 0;
    ofn.lpTemplateName = 0;
    return GetOpenFileName(&ofn) ? true : false;
}
