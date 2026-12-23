// pbtblapi.cpp (name unknown): game services called by the table code.
// PBRaft_Event comes from an included header "..\Tbl6A\Tbl6aRaft.h" (assert path).
// Mostly one-line accessors handed to the table DLLs (balls, lights, zones, player record,
// random numbers, sounds, anims), plus PBApi_Idle (one game tick for table-driven loops)
// and the new-game reset.
#include <windows.h>
#include <stdio.h>
#include "pinball/pbtblapi.h"
#include "toolbox/tbtextctl.h"


#line 0x3b1 "D:\\PB\\GAME\\Source\\..\\Tbl6A\\Tbl6aRaft.h"

void __fastcall PBRaft_Event(int event, RaftObj* obj)   // 1 = free, 2 = load, else draw obj
{
    if (event == 1) {
        if (g_raftImg)
            g_raftImg->Remove();
        g_raftImg = 0;
        if (g_raftImgA)
            g_raftImgA->Remove();
        g_raftImgA = 0;
        if (g_raftBuf)
            delete g_raftBuf;
        g_raftBuf = 0;
        g_raftCurBuf = 0;
        return;
    }
    if (event == 2) {
        g_raftBuf = new TBBuffer(0x80, 0x80, g_bitDepth, 1);
        PBAssert(g_raftBuf != 0, true, __FILE__, __LINE__, 0);
        g_raftCurBuf = g_raftBuf;
        if (!g_raftImg)
            g_raftImg = TBBitmapTable::Load("RAFT.TBB", 0x52);
        if (g_detail >= 99 && !g_raftImgA)            // extra overlay layer, top detail only
            g_raftImgA = TBBitmapTable::Load("RAFTA.TBB", 0x52);
        return;
    }
    if (!g_raftImg || !g_raftImg->m_bitmaps)
        return;
    Vec3 p = obj->pos;
    PBTable* td = g_table;
    if (!td->m_camera->WorldToScreen(p))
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
    TBBitmapTable* img = g_raftImg;
    TBBitmap* im = &img->m_bitmaps[frame];
    TBPoint hot = img->m_rel[frame];
    {
        int w = im->width;
        int h = im->height;
        TBRect r((int)(hot.x + p.x - off.x), (int)(hot.y + p.y - off.y), w, h);
        PBDraw_AddImage(&r, (int)p.z, img, frame, 0);
    }
    if (g_detail >= 99) {
        img = g_raftImgA;
        if (img && img->m_bitmaps && frame < img->m_count) {
            TBBitmap* im2 = &g_raftImgA->m_bitmaps[frame];
            TBPoint hot2 = img->m_rel[frame];
            int w2 = im2->width;
            TBRect r((int)(hot2.x + p.x - off.x), (int)(hot2.y + p.y - off.y), w2, im2->height);
            PBDraw_AddImage(&r, (int)p.z, img, frame, 0x480);
        }
    }
}

// --- accessors for the table DLL (g_balls is 16 entries of 0xf0, lights 100 bytes each) ---

PBBall* __fastcall PBApi_GetCurBall()
{
    return g_curBall;
}

PBBall* __fastcall PBApi_GetBall(int i)
{
    return &g_balls[i];
}

PBBall* __fastcall PBApi_SetCurBall(PBBall* b)
{
    return g_curBall = b;
}

int* __fastcall PBApi_GetGame()
{
    return &g_numFlippers;
}

PBWire* __fastcall PBApi_GetObject(int i)
{
    return &g_objects[i];
}

// Refreshes two display fields (bpp at g_bitDepth and g_audioDepth) in the shared block before
// handing it out.
char* __fastcall PBApi_GetSettings()
{
    g_gameBitDepth = g_bitDepth;
    g_gameAudioDepth = g_audioDepth;
    return (char*)&g_gameSettings;
}

Vec3* __fastcall PBApi_GetObjectRect(int i)
{
    PBWire* l = PBApi_GetObject(i);
    if (l)
        return &l->m_pos;                // screen position (converted at load)
    return 0;
}

void __fastcall PBApi_Zero(void* p, size_t n)
{
    if (p)
        memset(p, 0, n);
}

unsigned int __fastcall PBApi_Random(int range)
{
    return g_random.Rand(range);
}

// Random int in [lo, hi]. With g_gameTournament set in a multi-player game, chan (0-15) selects a
// per-player generator, so each player gets their own sequence; otherwise the global one.
int __fastcall PBApi_RandomRange(int lo, int hi, int chan)
{
    int n = hi - lo + 1;
    if (n <= 0)
        return 0;
    if (chan >= 0 && g_gameTournament && g_numPlayers >= 2 && g_curPlayer >= 0 && g_curPlayer < 4 && chan < 16)
        return ((PBRng*)&g_playerRng[g_curPlayer][chan])->Rand(n) + lo;
    return g_random.Rand(n) + lo;
}

PBFlipper* __fastcall PBApi_GetFlipper(int i)
{
    return g_flippers[i];
}

// Table API +0x84: zone i as a flipper, its collision outline re-rotated to the current angle (+0xe4).
PBFlipper* __fastcall PBApi_GetFlipperShape(int i)
{
    PBFlipper* f = PBApi_GetFlipper(i);
    f->SetAngle(f->m_angle);
    return f;
}

void __fastcall PBApi_DirtyFlipper(int i)
{
    g_flippers[i]->m_dirty = 1;
}

void __fastcall PBApi_SetDoubleScoring(bool v)
{
    g_curPlayerRec->doubleScoring = v;
}

PBPlayer* __fastcall PBApi_GetCurPlayer()
{
    return g_curPlayerRec;
}

void __fastcall PBApi_QueueMusic(int a, int b, int unused)
{
    PBQueueMusic(a, b, -1);
}

// Anim slot for id, as a 0-based index (-1 = none).
int __fastcall PBApi_FindAnim(int id)
{
    return PBAnim_Find(id) - 1;
}

// Average of all vertices of the light's polygons (polygon vertex lists end at 0xffff).
// `this` is really the light index, not an object.
Vec3 PBLightIndex::Center()
{
    int i = (int)this;
    Vec3 c;
    c.x = 0;
    c.y = 0;
    c.z = 0;
    PBWire* l = PBApi_GetObject(i);
    int count = 0;
    if (l->m_numPts > 0) {
        PBPoly* p = (PBPoly*)l->m_polys;
        int n = l->m_numPts;
        do {
            for (int k = 0; p->idx[k] != 0xffff; k++) {
                count++;
                c = g_table->m_verts[p->idx[k]] + c;
            }
            p++;
        } while (--n);
        if (count)
            c = c * (float)(1.0 / count);
    }
    return c;
}

// One frame of the game for code that loops on its own (table animations, waits): pump
// messages (quit if the window closed), then either the paused path (g_paused) or the full
// update: physics, timers, lights, anims, drawing. Table reload requests are handled here.
void __fastcall PBApi_Idle(int a)
{
    if (!TBPumpMessages(a, 0))
        PBQuit();
    TBSoundIdle();
    TBHotspotDispatch(0);
    TBHotspotRedraw(0, 0);
    if (g_paused) {
        PBUpdateCursor();
        PBDraw_Flush();
        return;
    }
    PBPlunger_Update(false);
    PhysicsSteps(1);
    PBAutoPlay();
    PlayAmbient();
    PBLight_Update();
    PBTimer_Update();
    PBObjAnim_Update();
    DrawBalls();
    DrawFlippers();
    PBUpdateCursor();
    PBAnim_UpdateAll();
    PBSparkle_UpdateAll();
    PBInit_EndBall();
    if (!PBApi_ReloadTable()) {
        PBNudgeUpdate();
        g_map->Update();
        PBDraw_Flush();
        PBInit_UpdateSound();
        RestoreSavedBall();
    }
}

void __fastcall PBApi_LoadSound(int id, int load)
{
    if (load)
        TBSound_Load(id);
    else
        TBSound_Unload(id);
}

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

TBAnim* __fastcall PBApi_LoadAnim(const char* name)
{
    TBAnim* a = TBLoadAnim(name, 0);
    if (a)
        a->Load(TBANIM_ALL);
    return a;
}

// Release is deferred (count frames) so anything still drawing the anim this frame is safe.
void __fastcall PBApi_FreeAnim(TBAnim** pa, int count)
{
    if (pa && *pa) {
        PBAnim_DeferRelease(*pa, count);
        *pa = 0;
    }
}

// which: 1-4 = the table's anim sets (<table>1..4.TBA: obstructions, flippers, lights,
// ambients), anything else is a TBAnim* itself. Draws frame of sequence seq; false if out
// of range.
bool __fastcall PBApi_DrawFrame(int which, int seq, int frame, unsigned int flags, int z, int x, int y)
{
    TBAnim* a = (TBAnim*)which;
    switch (which) {
    case 0:
        return false;
    case 1:
        a = g_obstructionAnim;
        break;
    case 2:
        a = g_flipperAnim;
        break;
    case 3:
        a = g_lightAnim;
        break;
    case 4:
        a = g_ambientAnim;
        break;
    }
    if (!a)
        return false;
    int first = a->FindSequence(seq);
    if (frame >= a->SequenceLength(seq))
        return false;
    PBDraw_Frame(frame + first, a, flags, x, y, z);
    return true;
}

void __fastcall PBApi_AddDraw(void* r)
{
    PBDraw_AddAnim((TBRect*)r, 0, 0, 0, 0x10);
}

// Retarget every playing slot that uses anim (and seq, if > 0) to newAnim/newSeq; a null
// newAnim stops those slots instead.
void __fastcall PBApi_ReplaceAnim(TBAnim* anim, int seq, TBAnim* newAnim, int newSeq)
{
    if (anim) {
        for (int i = 1; i < 0x80; i++) {
            PBAnimSlot* s = PBAnim_GetSlot(i);
            if (s->anim == anim && (seq <= 0 || s->seq == seq)) {
                if (newAnim)
                    s->anim = newAnim;
                else
                    PBAnim_Stop(i);
                if (newSeq > 0)
                    s->seq = newSeq;
            }
        }
    }
}

void __fastcall PBApi_RedrawAnim(int id)
{
    if (id) {
        PBAnimSlot* s = PBAnim_GetSlot(id);
        if (s)
            PBDraw_Frame(s->frame + s->baseFrame, s->anim, 0x10, s->x, s->y, s->z);
    }
}

ScoreBoardContainer* __fastcall PBApi_GetScoreBoard()
{
    return g_scoreBoard;
}

// Draw the "paused" text into the back buffer (on = highlight colour); on < 0 frees the font.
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
    TBBuffer* buf = g_backBuf;
    TBBuffer::SetCurrent(buf);
    buf->SetColor(TBMapColor(buf, on ? 0x16f7bed : 0x17fffff));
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
void __fastcall PBApi_SetTable(const char* name, int mode, int b)
{
    PBInit_FlushMusic();
    PBInit_ClearQueuedSounds();
    g_tableLoadMode = mode;
    g_tableStartParam = b;
    TBStrCpy(g_curPlayerRec->table, name);
    g_curPlayerRec->loadMode = mode;
}

bool __fastcall PBApi_ReloadTable()
{
    if (g_tableLoadMode) {
        PBAnim_Shutdown();
        PBObj_StopAll();
        PBInit_LoadTable();
        return true;
    }
    return false;
}

// Reset every player record for a new game and reseed the random generators.
// The original's form of the barrier is unknown.
struct PBGameBlock {
    int gameStartMode;               // g_gameStartMode
    bool endOfBall; char pad91[2]; bool gameOver;   // g_endOfBall, g_gameOver
    bool newBall; char pad95[3];     // g_newBall
    int tiltWarnTimer;               // g_tiltWarnTimer
    char pad9c[8];
    int lastTurnPlayer;              // g_lastTurnPlayer
    char padA8[0x18];
    bool cheated; char padC1; bool noHighScores; bool newHighScore;   // g_cheated
    PBRngStore rng[4][16];           // g_playerRng
    int numPlayers;                  // g_numPlayers
    int curPlayer;                   // g_curPlayer
    char pdcc[4];
    PBPlayer players[4];             // g_players
    bool forceLaunch; char pad051[7];   // g_forceLaunch
    int ambientSound;                // g_ambientSound
    PBSettings settings;             // g_gameSettings (+0x10 = g_gameNumBalls)
};
extern PBGameBlock g_gameBlock;

void __fastcall PBApi_NewGame()
{
    ClearBalls();
    g_gameBlock.settings = g_settings;
    g_gameBlock.curPlayer = 0;
    g_curPlayerRec = g_gameBlock.players;
    for (int i = 0; i < g_gameBlock.numPlayers; i++) {
        PBPlayer* p = &g_gameBlock.players[i];
        ((int*)&p->score)[0] = 0;
        ((int*)&p->bonus)[0] = 0;
        ((int*)&p->score)[1] = 0;
        *(volatile int*)&((int*)&p->bonus)[1] = 0;
        ((int*)&g_gameBlock.players[i].negScore)[0] = 0;
        p->ballsLeft = *(int*)&g_gameSettings.pad[0x10];
        p->brassRings = 0;
        p->ridePhotos = 0;
        p->thrillPoints = 0;
        p->extraBalls = 0;
        p->continues = 0;
        p->lightsOut = 0;
        p->bonusMult = 1;
        p->bonusMultHeld = 0;
        p->doubleScoring = 0;
        p->loadMode = 2;
        p->extraBallsGame = 0;
        p->extraBallsThisBall = 0;
        ((int*)&p->negScore)[1] = 0;
        p->negBrassRings = 0;
        p->negRidePhotos = 0;
        p->negThrillPoints = 0;
        p->negLightsOut = 0;
        sprintf(p->name, g_settings.names[i]);
    }
    g_random.Warmup(timeGetTime() % 1000);
    unsigned int t = timeGetTime() & 0x1fffffff;
    for (int n = 0; n < g_gameBlock.numPlayers; n++) {   // reseed every player's 16 generators
        for (int j = 0; j < 16; j++)
            ((PBRng*)&g_gameBlock.rng[n][j])->Warmup(t);
    }
    g_gameBlock.tiltWarnTimer = 0;
    g_gameBlock.endOfBall = 0;
    g_gameBlock.gameOver = 0;
    g_gameBlock.forceLaunch = 0;
    g_gameBlock.noHighScores = 0;
    g_gameBlock.cheated = 0;
    g_gameBlock.newHighScore = 0;
    g_gameBlock.newBall = 1;
    g_gameBlock.gameStartMode = 2;
    g_gameBlock.ambientSound = 4000;                     // current ambient sound (pbsys notes)
    g_gameBlock.lastTurnPlayer = -1;
}
