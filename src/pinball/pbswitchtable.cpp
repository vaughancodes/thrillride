// pbswitchtable.cpp: switch between table variants (D:\PB\GAME\SOURCE\pbswitchtable.cpp).
// One function: fade out, unload the current table's anims/palette, mount the new
// variant's resource volume, reload, and fade back in.
#include <string.h>
#include "pinball/pbsys.h"

#define PBSWITCH_FILE "D:\\PB\\GAME\\SOURCE\\pbswitchtable.cpp"

struct PBRect {
    int x, y, w, h;
    PBRect(int ax, int ay, int aw, int ah) { x = ax; y = ay; w = aw; h = ah; }
    ~PBRect() {}
};
class PBBitmap;                      // TBBuffer (pbdraw)
class PBPal {                        // TBPalette, 0x804 bytes
public:
    PBPal(const char* name, bool apply);   // 0x00439ca0
    ~PBPal() {}
    char data[0x804];
};
class PBRes {                        // TBAnim as a TBResource
public:
    virtual bool Release();
    void Unload(unsigned int frame);     // 0x00431a30
    void SetId(int id);                  // 0x00431970
};
struct PBSlot {                      // PBAnimSlot (pbanim.h), 0x48 bytes
    PBRes* anim;                     // 0x00
    int id;                          // 0x04
    char pad08[0x24 - 8];
    unsigned int flags;              // 0x24
    char pad28[0x48 - 0x28];
};
struct PBWire { char pad[0x54]; int animId; char pad58[100 - 0x58]; };   // pinball/pbcore.h, 100 bytes
struct PBTable { int numWires; int numVerts; void* verts; PBWire* wires; };   // pinball/pbcore.h

extern PBBitmap* g_backBuf;          // 0x00489428
extern PBBitmap* g_frontBuf;         // 0x00489424
extern PBBitmap* g_tbCurBuffer;      // 0x0047b120
extern PBPal* g_tablePal;            // 0x00489418
extern PBTable* g_table;             // 0x00489408
#include "pinball/pbplayer.h"        // PBPlayer, g_curPlayerRec
extern PBRes* g_obstructionAnim;     // 0x0047bb74 <table>1.TBA (obstructions)
extern PBRes* g_ambientAnim; // 0x0047bb78 <table>4.TBA (ambients)
extern PBRes* g_lightAnim; // 0x0047bb7c <table>3.TBA (lights)
extern PBRes* g_flipperAnim;         // 0x0047bb80 <table>2.TBA (flippers)
extern int g_bitDepth;               // 0x0047b754
struct PBScreenRect { char pad[0x30]; int w; int h; };

void __fastcall ResetFlippers(bool both, bool current);          // 0x004044e0
void __fastcall DirtyAllFlippers();                               // 0x004045c0
PBSlot* __fastcall PBAnim_GetSlot(int id);                        // 0x004151f0
void __fastcall PBAnim_FlushDeferred(bool force);                 // 0x00415860
void __fastcall PBDraw_Reset();                                   // 0x00415d90
void __fastcall PBDraw_LoadBackground(const char* name);          // 0x00416590
void __fastcall PBDraw_Restore(PBRect* r, unsigned int flags);    // 0x00416810
void __fastcall PBDraw_SetPalette(PBPal* pal);                    // 0x004169a0
void __fastcall PBLight_DrawAll();                                // 0x00417e60
PBBitmap* __fastcall TBSetCurrentBuffer(PBBitmap* buf);           // 0x00418db0
void __fastcall PBInit_MountVolume(const char* path, int bpp, int priority);   // 0x00426bc0
void __fastcall PBInit_SetAmbient(int id);                        // 0x00427c80
void __fastcall SetFadeImage(int which, PBBitmap* img);         // 0x0042ca50
void __fastcall PBFadeScreen(PBBitmap* surf, bool unused, float speed);   // 0x0042cb90
void __fastcall PBGetTableFilename(char* out, const char* suffix);         // 0x0042d2d0
void __fastcall PBFadePalette(PBBitmap* buf, PBPal* pal, int first, int count, int from,
                              int to, int step, int r, int g, int b);      // 0x0042dcc0
void __fastcall PBRemapPalette(PBBitmap* buf, PBPal* pal);        // 0x0042de90
PBRes* __fastcall PBAnim_Load(const char* name, void* x);        // 0x00431100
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
        PBSlot* s = PBAnim_GetSlot(i);
        if (s->id && (s->flags & 0x4000000)) {
            s->anim->Unload(0x1e61);     // 0x1e61: resource id used for all table anims
            s->anim->Release();
        }
        memset(s, 0, sizeof(PBSlot));
    }
    for (int j = 1; j < g_table->numWires; j++)
        g_table->wires[j].animId = 0;
    PBAnim_FlushDeferred(true);
    if (g_obstructionAnim) {
        g_obstructionAnim->Unload(0x1e61);
        if (!g_obstructionAnim->Release())
            PBError("Failed to free obstructions", false);
    }
    if (g_lightAnim) {
        g_lightAnim->Unload(0x1e61);
        if (!g_lightAnim->Release())
            PBError("Failed to free lights", false);
    }
    if (g_flipperAnim) {
        g_flipperAnim->Unload(0x1e61);
        if (!g_flipperAnim->Release())
            PBError("Failed to free flippers", false);
    }
    if (g_ambientAnim) {
        g_ambientAnim->Unload(0x1e61);
        if (!g_ambientAnim->Release())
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
    g_tablePal = new PBPal(path, false);
#line 210
    PBAssert(g_tablePal != 0, true, PBSWITCH_FILE, __LINE__, "Invalid game resource file. Please re-install Pinball.");
    PBDraw_SetPalette(g_tablePal);
    PBGetTableFilename(path, PBFormat("%s1.TBA", name));
    g_obstructionAnim = PBAnim_Load(path, 0);
    // anim sets 1-3 are required; 4 (ambients) is optional
#line 216
    PBAssert(g_obstructionAnim != 0, true, PBSWITCH_FILE, __LINE__, "Invalid game resource file. Please re-install Pinball.");
    g_obstructionAnim->SetId(0x1e61);
    PBGetTableFilename(path, PBFormat("%s2.TBA", name));
    g_flipperAnim = PBAnim_Load(path, 0);
#line 221
    PBAssert(g_flipperAnim != 0, true, PBSWITCH_FILE, __LINE__, "Invalid game resource file. Please re-install Pinball.");
    g_flipperAnim->SetId(0x1e61);
    PBGetTableFilename(path, PBFormat("%s3.TBA", name));
    g_lightAnim = PBAnim_Load(path, 0);
#line 226
    PBAssert(g_lightAnim != 0, true, PBSWITCH_FILE, __LINE__, "Invalid game resource file. Please re-install Pinball.");
    g_lightAnim->SetId(0x1e61);
    PBGetTableFilename(path, PBFormat("%s4.TBA", name));
    g_ambientAnim = PBAnim_Load(path, 0);
    if (g_ambientAnim)
        g_ambientAnim->SetId(0x1e61);
    TBSetCurrentBuffer(g_backBuf);
    PBGetTableFilename(path, PBFormat("%s.TBB", name));
    TBSetCurrentBuffer(g_frontBuf);
    PBDraw_LoadBackground(path);
    PBLight_DrawAll();
    TBSetCurrentBuffer(g_backBuf);
    PBRect r(0, 0, ((PBScreenRect*)g_tbCurBuffer)->w, ((PBScreenRect*)g_tbCurBuffer)->h);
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
