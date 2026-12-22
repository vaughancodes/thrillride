// pbtblapi.cpp (name unknown): game services called by the table code, 0x00424fa0-0x00425bb0.
// 0x00424fa0 comes from an included header "..\Tbl6A\Tbl6aRaft.h" (assert path).
// Mostly one-line accessors handed to the table DLLs (balls, lights, zones, player record,
// random numbers, sounds, anims), plus PBApi_Idle (one game tick for table-driven loops)
// and the new-game reset.
// DECOMP: the #line below pins __LINE__ for the raft assert: between it and the assert, only
// end-of-line comments.
#include <windows.h>
#include <stdio.h>
#include "pinball/pbtblapi.h"
#include "toolbox/tbtextctl.h"


#line 0x3b1 "D:\\PB\\GAME\\Source\\..\\Tbl6A\\Tbl6aRaft.h"
// FUNCTION: PINBALL 0x00424fa0
void __fastcall PBRaft_Event(int event, RaftObj* obj)   // 1 = free, 2 = load, else draw obj
{
    if (event == 1) {
        if (g_raftImg)
            g_raftImg->Release();
        g_raftImg = 0;
        if (g_raftImgA)
            g_raftImgA->Release();
        g_raftImgA = 0;
        if (g_raftBuf)
            delete g_raftBuf;
        g_raftBuf = 0;
        g_47b148 = 0;
        return;
    }
    if (event == 2) {
        g_raftBuf = new RaftBuffer(0x80, 0x80, g_47b754, 1);
        PBAssert(g_raftBuf != 0, true, __FILE__, __LINE__, 0);
        g_47b148 = g_raftBuf;
        if (!g_raftImg)
            g_raftImg = TBLoadImages2("RAFT.TBB", 0x52);
        if (g_detail >= 99 && !g_raftImgA)            // extra overlay layer, top detail only
            g_raftImgA = TBLoadImages2("RAFTA.TBB", 0x52);
        return;
    }
    if (!g_raftImg || !g_raftImg->images)
        return;
    PBVec3 p = obj->pos;
    PBTableDesc2* td = g_tableDesc2;   // DECOMP: named local: the load waits for the p copy (eax)
    if (!td->camera->Project(&p))
        return;
    p.z -= 10.0f;                        // sort just in front of its position
    // 800x600 screen split into 4x3 cells of 200 px; each cell has its own 60-frame
    // set rendered for that viewing angle, with a per-cell offset in g_raftOffset.
    int t = (int)p.y;
    int y = t < 0 ? 0 : (t > 599 ? 599 : t);
    t = (int)p.x;
    int x = t < 0 ? 0 : (t > 799 ? 799 : t);
    int cell = x / 200 + (y / 200) * 4;
    RaftOffset off = g_raftOffset[cell];
    int frame = (int)obj->frame % 60 + cell * 60;
    RaftImages* img = g_raftImg;
    RaftImage* im = &img->images[frame];
    RaftPoint hot = img->hot[frame];
    {
        int w = im->w;               // DECOMP: w/h locals + im before hot: original register use
        int h = im->h;
        RaftRect r((int)(hot.x + p.x - off.x), (int)(hot.y + p.y - off.y), w, h);
        PBDraw_AddImage2(&r, (int)p.z, img, frame, 0);
    }
    if (g_detail >= 99) {            // DECOMP: nested (img loaded after the detail test)
        img = g_raftImgA;
        if (img && img->images && frame < img->count) {
            // DECOMP: im2 read through g_raftImgA (== img): the original reloads images for it instead
            // of reusing the test's load; im2 bound before hot2 and w named after it (load order).
            RaftImage* im2 = &g_raftImgA->images[frame];
            RaftPoint hot2 = img->hot[frame];
            int w2 = im2->w;
            RaftRect r((int)(hot2.x + p.x - off.x), (int)(hot2.y + p.y - off.y), w2, im2->h);
            PBDraw_AddImage2(&r, (int)p.z, img, frame, 0x480);
        }
    }
}

// --- accessors for the table DLL (g_balls is 16 entries of 0xf0, lights 100 bytes each) ---

// FUNCTION: PINBALL 0x00425340
PBBallObj* __fastcall PBApi_GetCurBall()
{
    return g_curBall;
}

// FUNCTION: PINBALL 0x00425350
char* __fastcall PBApi_GetBall(int i)
{
    return g_balls + i * 0xf0;
}

// FUNCTION: PINBALL 0x00425370
PBBallObj* __fastcall PBApi_SetCurBall(PBBallObj* b)
{
    return g_curBall = b;
}

// FUNCTION: PINBALL 0x00425380
int* __fastcall PBApi_GetZoneCount()
{
    return &g_47bb68;
}

// FUNCTION: PINBALL 0x00425390
char* __fastcall PBApi_GetLight(int i)
{
    return g_489414 + i * 100;
}

// Refreshes two display fields (bpp at 0x47b754 and 0x47b758) in the shared block before
// handing it out.
// FUNCTION: PINBALL 0x004253a0
char* __fastcall PBApi_GetState()
{
    g_47c1a0 = g_47b754;
    g_47c1a4 = g_47b758;
    return g_47c05c;
}

// FUNCTION: PINBALL 0x004253c0
char* __fastcall PBApi_GetLightRect(int i)
{
    char* l = PBApi_GetLight(i);
    if (l)
        return l + 0x2c;                 // screen rect inside the light record
    return 0;
}

// FUNCTION: PINBALL 0x004253d0
void __fastcall PBApi_Zero(void* p, size_t n)
{
    if (p)
        memset(p, 0, n);
}

// FUNCTION: PINBALL 0x004253f0
unsigned int __fastcall PBApi_Random(int range)
{
    return g_rand.Next(range);
}

// Random int in [lo, hi]. With g_47c090 set in a multi-player game, chan (0-15) selects a
// per-player generator, so each player gets their own sequence; otherwise the global one.
// FUNCTION: PINBALL 0x00425400
int __fastcall PBApi_RandomRange(int lo, int hi, int chan)
{
    int n = hi - lo + 1;
    if (n <= 0)
        return 0;
    if (chan >= 0 && g_47c090 && g_numPlayers >= 2 && g_curPlayer >= 0 && g_curPlayer < 4 && chan < 16)
        return ((PBRng*)&g_playerRng[g_curPlayer][chan])->Next(n) + lo;
    return g_rand.Next(n) + lo;
}

// FUNCTION: PINBALL 0x00425470
PBZone* __fastcall PBApi_GetZone(int i)
{
    return g_zones[i];
}

class PBFlipper : public PBZone {   // pbcore.h
public:
    void SetAngle(float a);         // 0x00404c80
};

// Table API +0x84: zone i as a flipper, its collision outline re-rotated to the current angle (+0xe4).
// FUNCTION: PINBALL 0x00425480
PBFlipper* __fastcall PBApi_GetFlipper(int i)
{
    PBFlipper* f = (PBFlipper*)PBApi_GetZone(i);
    f->SetAngle(f->f0e4);
    return f;
}

// FUNCTION: PINBALL 0x004254a0
void __fastcall PBApi_DirtyZone(int i)
{
    g_zones[i]->dirty = 1;
}

// FUNCTION: PINBALL 0x004254b0
void __fastcall PBApi_SetGameFlag(bool v)
{
    g_gameInfo->f59 = v;
}

// FUNCTION: PINBALL 0x004254c0
PBGameInfo* __fastcall PBApi_GetGameInfo()
{
    return g_gameInfo;
}

// FUNCTION: PINBALL 0x004254d0
void __fastcall PBApi_QueueMusic(int a, int b, int unused)
{
    PBQueueMusic(a, b, -1);
}

// Anim slot for id, as a 0-based index (-1 = none).
// FUNCTION: PINBALL 0x004254e0
int __fastcall PBApi_FindAnim(int id)
{
    return PBAnim_Find(id) - 1;
}

// Average of all vertices of the light's polygons (polygon vertex lists end at 0xffff).
// `this` is really the light index, not an object.
// DECOMP: field-by-field zero init of c (not the ctor) fixes the fadd operand order; the scale is a
// float operator* (MSVC keeps 1/count unrounded on the x87 stack, as the original does).
// FUNCTION: PINBALL 0x004254f0
PBVec3 PBLightIndex::Center()
{
    int i = (int)this;
    PBVec3 c;
    c.x = 0;
    c.y = 0;
    c.z = 0;
    PBLightObj* l = (PBLightObj*)PBApi_GetLight(i);
    int count = 0;
    if (l->numPolys > 0) {
        PBPoly* p = l->polys;
        int n = l->numPolys;
        do {
            for (int k = 0; p->idx[k] != 0xffff; k++) {
                count++;
                c = c + g_tableDesc->verts[p->idx[k]];
            }
            p++;
        } while (--n);
        if (count)
            c = c * (float)(1.0 / count);
    }
    return c;
}

// One frame of the game for code that loops on its own (table animations, waits): pump
// messages (quit if the window closed), then either the paused path (g_47bb91) or the full
// update: physics, timers, lights, anims, drawing. Table reload requests are handled here.
// FUNCTION: PINBALL 0x00425630
void __fastcall PBApi_Idle(int a)
{
    if (!TBPumpMessages(a, 0))
        PBQuit();
    TBSoundIdle();
    TB_4383c0(0);
    TB_438730(0, 0);
    if (g_47bb91) {
        PB_429520();
        PB_415dc0();
        return;
    }
    PBInetScore_42b300(false);
    PBFlip_406ff0(1);
    PB_429a10();
    PB_415100();
    PBLight_Update();
    PB_428ab0();
    PBObjAnim_Update();
    PB_402e40();
    PB_4045f0();
    PB_429520();
    PBAnim_UpdateAll();
    PBSparkle_UpdateAll();
    PB_426cf0();
    if (!PBApi_ReloadTable()) {
        PB_42ac90();
        PB_42f4c0(g_48974c);
        PB_415dc0();
        PBInit_427b20();
        PB_402410();
    }
}

// FUNCTION: PINBALL 0x004256e0
void __fastcall PBApi_LoadSound(int id, int load)
{
    if (load)
        TBSound_Load(id);
    else
        TBSound_Unload(id);
}

// FUNCTION: PINBALL 0x004256f0
void __fastcall PBApi_LoadSounds(int* ids, int load)
{
    if (ids && *ids) {
        do {
            if (load)
                TBSound_Load(*ids);
            else
                TBSound_Unload(*ids);
        } while (*++ids);
    }
}

// FUNCTION: PINBALL 0x00425720
TBAnim2* __fastcall PBApi_LoadAnim(const char* name)
{
    TBAnim2* a = TBLoadAnim2(name, 0);
    if (a)
        a->SetId(0x1e61);
    return a;
}

// Release is deferred (count frames) so anything still drawing the anim this frame is safe.
// FUNCTION: PINBALL 0x00425740
void __fastcall PBApi_FreeAnim(TBAnim2** pa, int count)
{
    if (pa && *pa) {
        PBAnim_DeferRelease2(*pa, count);
        *pa = 0;
    }
}

// which: 1-4 = the table's anim sets (<table>1..4.TBA: obstructions, flippers, lights,
// ambients), anything else is a TBAnim2* itself. Draws frame of sequence seq; false if out
// of range.
// FUNCTION: PINBALL 0x00425760
bool __fastcall PBApi_DrawFrame(int which, int seq, int frame, unsigned int flags, int z, int x, int y)
{
    TBAnim2* a = (TBAnim2*)which;
    switch (which) {
    case 0:
        return false;
    case 1:
        a = g_anim47bb74;
        break;
    case 2:
        a = g_anim47bb80;
        break;
    case 3:
        a = g_anim47bb7c;
        break;
    case 4:
        a = g_anim47bb78;
        break;
    }
    if (!a)
        return false;
    int first = a->FindSequence(seq);
    if (frame >= a->NumFrames(seq))
        return false;
    PBDraw_Frame2(frame + first, a, flags, x, y, z);
    return true;
}

// FUNCTION: PINBALL 0x00425800
void __fastcall PBApi_AddDraw(void* r)
{
    PBDraw_AddAnim2(r, 0, 0, 0, 0x10);
}

// Retarget every playing slot that uses anim (and seq, if > 0) to newAnim/newSeq; a null
// newAnim stops those slots instead.
// FUNCTION: PINBALL 0x00425810
void __fastcall PBApi_ReplaceAnim(TBAnim2* anim, int seq, TBAnim2* newAnim, int newSeq)
{
    if (anim) {
        for (int i = 1; i < 0x80; i++) {
            PBAnimSlot2* s = PBAnim_GetSlot2(i);
            if (s->anim == anim && (seq <= 0 || s->seq == seq)) {
                if (newAnim)
                    s->anim = newAnim;
                else
                    PBAnim_Stop2(i);
                if (newSeq > 0)
                    s->seq = newSeq;
            }
        }
    }
}

// FUNCTION: PINBALL 0x00425870
void __fastcall PBApi_RedrawAnim(int id)
{
    if (id) {
        PBAnimSlot2* s = PBAnim_GetSlot2(id);
        if (s)
            PBDraw_Frame2(s->frame + s->baseFrame, s->anim, 0x10, s->x, s->y, s->z);
    }
}

// FUNCTION: PINBALL 0x004258a0
ScoreBoardContainer* __fastcall PBApi_GetScoreBoard()
{
    return g_scoreBoard;
}

// Draw the "paused" text into the back buffer (on = highlight colour); on < 0 frees the font.
// FUNCTION: PINBALL 0x004258b0
void __fastcall PBApi_ShowPaused(int on)
{
    if (on < 0) {
        if (g_msgFont)
            g_msgFont->Release();
        g_msgFont = 0;
        return;
    }
    if (!g_msgFont && !(g_msgFont = TBLoadFont("VerdanaB18.tbf")))
        return;
    TBDrawBuf* buf = g_backBuf2;
    TBDrawBuf::SetCurrent(buf);
    buf->SetColor(TBMapColor2(buf, on ? 0x16f7bed : 0x17fffff));
    TBFontTextControl t(0, 7, 0);
    t.m_font = (TBFontView*)g_msgFont;
    t.x = 0x122;                         // 290,170 217x32: centred horizontally on the 800 px screen
    t.y = 0xaa;
    t.w = 0xd9;
    t.h = 0x20;
    t.m_text = PBGetString(0x4f30);
    t.m_flags = 0x26;
    t.Draw();
    buf->AddDirty(t.x, t.y, t.w, t.h, 1);
}

// Request a table change; the load happens on the next PBApi_ReloadTable (from PBApi_Idle
// or the main loop). mode is also stored in the player record (+0x80).
// FUNCTION: PINBALL 0x004259e0
void __fastcall PBApi_SetTable(const char* name, int mode, int b)
{
    PB_427ea0();
    PB_427d70();
    g_tableLoadMode = mode;
    g_47bb70 = b;
    TBStrCpy(g_curPlayerRec->table, name);
    g_curPlayerRec->f80 = mode;
}

// FUNCTION: PINBALL 0x00425a20
bool __fastcall PBApi_ReloadTable()
{
    if (g_tableLoadMode) {
        PB_415ba0();
        PB_418000();
        PBInit_LoadTable();
        return true;
    }
    return false;
}

// Reset every player record for a new game and reseed the random generators.
// DECOMP: the RNG loop walks one pointer through all players' sets (the original's back edge skips
// the pointer init); earlier source reseeded player 0's set every time.
// DECOMP: the original reaches these globals as members of ONE object (the game-state block
// 0x0047bb58..0x0047c39c): MSVC's alias analysis then treats the settings copy, the player-record
// stores and the numPlayers/numBalls loads as may-alias, which is what fixes the load order of
// g_numPlayers (after the copy) and g_47c06c (after the first four record stores). The separate
// externs in pbtblapi.h name the same addresses; this view starts at g_47bb8c.
// DECOMP (wave 37): the numBalls load sits after the first four record stores but before the f88
// store, and f88 goes between the two sprintf pushes. Reproduced by (1) reading numBalls through the
// separate g_gameSettings symbol (p-> stores, which point into g_gameBlock, do not block it), (2) a
// volatile f64 store as a barrier that pins the load after the first four stores, (3) f88 written by
// name (g_gameBlock.players[i]) so it may-aliases the later p-> stores and is scheduled ahead of push
// ecx and the f00 store. The original's form of the barrier is unknown.
struct PBGameBlock {                 // 0x0047bb8c
    int f8c;                         // g_47bb8c
    bool b90; char p91[2]; bool b93; // g_47bb90, g_47bb93
    bool b94; char p95[3];           // g_47bb94
    int f98;                         // g_47bb98
    char p9c[8];
    int fa4;                         // g_47bba4
    char pa8[0x18];
    bool c0; char c1; bool c2; bool c3;   // g_47bbc0..c3
    PBRngStore rng[4][16];           // g_playerRng 0x0047bbc4
    int numPlayers;                  // g_numPlayers 0x0047bdc4
    int curPlayer;                   // g_curPlayer 0x0047bdc8
    char pdcc[4];
    PBPlayerRec players[4];          // g_players 0x0047bdd0
    bool c050; char p051[7];         // g_47c050
    int c058;                        // g_47c058
    PBSettings settings;             // g_gameSettings 0x0047c05c (+0x10 = g_47c06c)
};
extern PBGameBlock g_gameBlock;

// FUNCTION: PINBALL 0x00425a40
void __fastcall PBApi_NewGame()
{
    PB_402800();
    g_gameBlock.settings = g_settings;
    g_gameBlock.curPlayer = 0;
    g_curPlayerRec = g_gameBlock.players;
    for (int i = 0; i < g_gameBlock.numPlayers; i++) {
        PBPlayerRec* p = &g_gameBlock.players[i];
        p->f68 = 0;
        p->f60 = 0;
        p->f6c = 0;
        *(volatile int*)&p->f64 = 0;            // DECOMP: stand-in scheduling barrier (see above)
        g_gameBlock.players[i].f88 = 0;
        p->f00 = *(int*)&g_gameSettings.pad[0x10];
        p->f70 = 0;
        p->f74 = 0;
        p->f78 = 0;
        p->f04 = 0;
        p->f08 = 0;
        p->f7c = 0;
        p->f54 = 1;
        p->f58 = 0;
        p->f59 = 0;
        p->f80 = 2;
        p->f0c = 0;
        p->f10 = 0;
        p->f8c = 0;
        p->f90 = 0;
        p->f94 = 0;
        p->f98 = 0;
        p->f9c = 0;
        sprintf(p->name, g_settings.names[i]);   // DECOMP: 0x0045a06e = sprintf
    }
    g_randSeed.Seed(timeGetTime() % 1000);
    unsigned int t = timeGetTime() & 0x1fffffff;
    for (int n = 0; n < g_gameBlock.numPlayers; n++) {   // reseed every player's 16 generators
        for (int j = 0; j < 16; j++)
            ((PBRng*)&g_gameBlock.rng[n][j])->Seed(t);
    }
    g_gameBlock.f98 = 0;
    g_gameBlock.b90 = 0;
    g_gameBlock.b93 = 0;
    g_gameBlock.c050 = 0;
    g_gameBlock.c2 = 0;
    g_gameBlock.c0 = 0;
    g_gameBlock.c3 = 0;
    g_gameBlock.b94 = 1;
    g_gameBlock.f8c = 2;
    g_gameBlock.c058 = 4000;                     // current ambient sound (pbsys notes)
    g_gameBlock.fa4 = -1;
}
