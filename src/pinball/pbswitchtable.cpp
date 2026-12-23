// pbswitchtable.cpp: switch between table variants (D:\PB\GAME\SOURCE\pbswitchtable.cpp).
// One function: fade out, unload the current table's anims/palette, mount the new
// variant's resource volume, reload, and fade back in.
#include <string.h>
#include "pinball/pbsys.h"

#define PBSWITCH_FILE "D:\\PB\\GAME\\SOURCE\\pbswitchtable.cpp"

#include "pinball/pbcore.h"         // PBTable g_table, PBWire
#include "pinball/pbanim.h"         // PBAnimSlot, TBAnim, TBBuffer
#include "pinball/tbbuffer_types.h" // TBPalette

extern TBBuffer* g_backBuf;          // 0x00489428
extern TBBuffer* g_frontBuf;         // 0x00489424
extern TBPalette* g_tablePal;        // 0x00489418
#include "pinball/pbplayer.h"        // PBPlayer, g_curPlayerRec
extern TBAnim* g_obstructionAnim;    // 0x0047bb74 <table>1.TBA (obstructions)
extern TBAnim* g_ambientAnim; // 0x0047bb78 <table>4.TBA (ambients)
extern TBAnim* g_lightAnim; // 0x0047bb7c <table>3.TBA (lights)
extern int g_bitDepth;               // 0x0047b754

void __fastcall ResetFlippers(bool both, bool current);          // 0x004044e0
void __fastcall DirtyAllFlippers();                               // 0x004045c0
void __fastcall PBDraw_Reset();                                   // 0x00415d90
void __fastcall PBDraw_LoadBackground(const char* name);          // 0x00416590
void __fastcall PBDraw_Restore(TBRect* r, unsigned int flags);    // 0x00416810
void __fastcall PBDraw_SetPalette(TBPalette* pal);                    // 0x004169a0
void __fastcall PBLight_DrawAll();                                // 0x00417e60
void __fastcall PBInit_MountVolume(const char* path, int bpp, int priority);   // 0x00426bc0
void __fastcall PBInit_SetAmbient(int id);                        // 0x00427c80
void __fastcall SetFadeImage(int which, TBBuffer* img);         // 0x0042ca50
void __fastcall PBFadeScreen(TBBuffer* surf, bool unused, float speed);   // 0x0042cb90
void __fastcall PBGetTableFilename(char* out, const char* suffix);         // 0x0042d2d0
void __fastcall PBFadePalette(TBBuffer* buf, TBPalette* pal, int first, int count, int from,
                              int to, int step, int r, int g, int b);      // 0x0042dcc0
void __fastcall PBRemapPalette(TBBuffer* buf, TBPalette* pal);        // 0x0042de90
int __fastcall TBFile_RemoveVolumes(int priority);                // 0x004326b0

// name = variant suffix appended to the table base name ("" = the base table, which fades
// through white instead of black). Mounts "<table><name>" and, for a variant, also "<table>C".
// FUNCTION: PINBALL 0x0042d7d0
void __fastcall PBSwitchTable(const char* name)
{
    char path[80];
    ResetFlippers(true, true);
    SetFadeImage(1, g_backBuf);        // snapshot for the cross-fade at the end
    PBRemapPalette(g_backBuf, g_tablePal);
    if (*name)
        PBFadePalette(g_backBuf, g_tablePal, 10, 0xec, 0, 0x100, 0x20, 0, 0, 0);   // entries 10..245 to black
    else
        PBFadePalette(g_backBuf, g_tablePal, 10, 0xec, 0, 0x100, 0x20, 0xff, 0xff, 0xff);
    PBInit_SetAmbient(0);
    TBSound_Stop(-1);
    PBDraw_Reset();
    for (int i = 1; i < 128; i++) {      // drop every anim slot the table loaded (slot 0 unused)
        PBAnimSlot* s = PBAnim_GetSlot(i);
        if (s->id && (s->flags & 0x4000000)) {
            s->anim->Unload(TBANIM_ALL);
            s->anim->Remove();
        }
        memset(s, 0, sizeof(PBAnimSlot));
    }
    for (int j = 1; j < g_table->m_numWires; j++)
        g_table->m_wires[j].m_animId = 0;
    PBAnim_FlushDeferred(true);
    if (g_obstructionAnim) {
        g_obstructionAnim->Unload(TBANIM_ALL);
        if (!g_obstructionAnim->Remove())
            PBError("Failed to free obstructions", false);
    }
    if (g_lightAnim) {
        g_lightAnim->Unload(TBANIM_ALL);
        if (!g_lightAnim->Remove())
            PBError("Failed to free lights", false);
    }
    if (g_flipperAnim) {
        g_flipperAnim->Unload(TBANIM_ALL);
        if (!g_flipperAnim->Remove())
            PBError("Failed to free flippers", false);
    }
    if (g_ambientAnim) {
        g_ambientAnim->Unload(TBANIM_ALL);
        if (!g_ambientAnim->Remove())
            PBError("Failed to free ambients", false);
    }
    g_obstructionAnim = 0;
    g_lightAnim = 0;
    g_flipperAnim = 0;
    g_ambientAnim = 0;
    TBFile_RemoveVolumes(0x7b);          // 0x7b: priority of the table's .tbv volumes
    PBInit_MountVolume(PBFormat("%s%s", g_curPlayerRec->table, name), g_bitDepth, 0x7b);
    if (*name)
        PBInit_MountVolume(PBFormat("%s%s", g_curPlayerRec->table, "C"), g_bitDepth, 0x7b);
    PBGetTableFilename(path, PBFormat("%s.PAL", name));
    if (g_tablePal)
        delete g_tablePal;
    g_tablePal = new TBPalette(path, false);
#line 210
    PBAssert(g_tablePal != 0, true, PBSWITCH_FILE, __LINE__, "Invalid game resource file. Please re-install Pinball.");
    PBDraw_SetPalette(g_tablePal);
    PBGetTableFilename(path, PBFormat("%s1.TBA", name));
    g_obstructionAnim = TBLoadAnim(path, 0);
    // anim sets 1-3 are required; 4 (ambients) is optional
#line 216
    PBAssert(g_obstructionAnim != 0, true, PBSWITCH_FILE, __LINE__, "Invalid game resource file. Please re-install Pinball.");
    g_obstructionAnim->Load(TBANIM_ALL);
    PBGetTableFilename(path, PBFormat("%s2.TBA", name));
    g_flipperAnim = TBLoadAnim(path, 0);
#line 221
    PBAssert(g_flipperAnim != 0, true, PBSWITCH_FILE, __LINE__, "Invalid game resource file. Please re-install Pinball.");
    g_flipperAnim->Load(TBANIM_ALL);
    PBGetTableFilename(path, PBFormat("%s3.TBA", name));
    g_lightAnim = TBLoadAnim(path, 0);
#line 226
    PBAssert(g_lightAnim != 0, true, PBSWITCH_FILE, __LINE__, "Invalid game resource file. Please re-install Pinball.");
    g_lightAnim->Load(TBANIM_ALL);
    PBGetTableFilename(path, PBFormat("%s4.TBA", name));
    g_ambientAnim = TBLoadAnim(path, 0);
    if (g_ambientAnim)
        g_ambientAnim->Load(TBANIM_ALL);
    TBBuffer::SetCurrent(g_backBuf);
    PBGetTableFilename(path, PBFormat("%s.TBB", name));
    TBBuffer::SetCurrent(g_frontBuf);
    PBDraw_LoadBackground(path);
    PBLight_DrawAll();
    TBBuffer::SetCurrent(g_backBuf);
    TBRect r(0, 0, g_tbCurBuffer->width, g_tbCurBuffer->height);
    PBDraw_Restore(&r, 4);               // redraw the whole screen into the back buffer
    ResetFlippers(true, true);
    SetFadeImage(2, g_tbCurBuffer);
    PBFadeScreen(g_tbCurBuffer, false, 8.0f); // alpha step 8 of 256 per frame
    if (*name)
        PBFadePalette(g_backBuf, g_tablePal, 10, 0xec, 0x100, 0, -0x20, 0, 0, 0);
    else
        PBFadePalette(g_backBuf, g_tablePal, 10, 0xec, 0x100, 0, -0x20, 0xff, 0xff, 0xff);
    DirtyAllFlippers();
}
