// pbinetscore.cpp: WON online high scores, login / new-account screens, hover descriptions.
// The same range also holds the tilt/nudge logic, ball serving and the plunger.
// Original: D:\PB\GAME\SOURCE\pbinetscore.cpp, 0x00429c00-0x0042c080.
#include <string.h>
#include "pinball/pbsys_inet.h"

// DECOMP: Static initializer for g_gameState (compiler-generated).
// FUNCTION: PINBALL 0x00429c00
// SYMBOL: _$E5
// FUNCTION: PINBALL 0x00429c10
// SYMBOL: _$E2
// FUNCTION: PINBALL 0x00429c20
// SYMBOL: _$E4
// FUNCTION: PINBALL 0x00429c30
// SYMBOL: _$E3
PBGameState g_gameState;                // 0x0047bb68

// FUNCTION: PINBALL 0x00429c40
// SYMBOL: ??1PBGameState@@QAE@XZ

// FUNCTION: PINBALL 0x00429c60
// SYMBOL: ??0PBGameState@@QAE@XZ

extern char* g_strings[];               // 0x0045d1f0

// Built-in string table lookup.
// FUNCTION: PINBALL 0x00429c80
char* __fastcall GetString(int id)
{
    return g_strings[id];
}

// FUNCTION: PINBALL 0x00429c90
// SYMBOL: ??0TBRandomMultiplitive@@QAE@XZ

// FUNCTION: PINBALL 0x00429ce0
// SYMBOL: ??1TBRandomMultiplitive@@UAE@XZ

// FUNCTION: PINBALL 0x00429cf0
// SYMBOL: ??_GTBRandomMultiplitive@@UAEPAXI@Z


// Sends the local table (in) to the WON score server and receives the world table (out).
// Logs in first, offering to create an account if no login name is stored; login errors
// -18/-19 offer another try. Returns true if the exchange succeeded.
// FUNCTION: PINBALL 0x00429d10
bool __fastcall PBInet_Connect(PBWonTable* in, PBWonTable* out)
{
    bool ok = false;
    PBWonScores won;
    char msg[1024];
    TBSetCursor(-5, -1);
    int err = won.m_won.Init(&g_wonProduct, g_wonCommunity, g_wonDirServers, g_wonKeyFile);
    TBSetCursor(0, -1);
    if (err != 1) {
        strcpy(msg, "Unable to initialize Wonnet connection.\n");
        strcat(msg, won.GetErrorText(err));
        GenericInterface(msg, "OK", 0, 0, "VerdanaB18.TBF", 0x27);
        return false;
    }
    if (!g_loginName[0]
        && GenericInterface("Do you want to create a new WONNET account?", "YES", "NO", 0, "VerdanaB18.TBF", 0x27) == 1
        && !PBInet_NewAccount(g_loginName, 0x28, g_loginPass, 0x28, &won))
        goto done;
    for (;;) {
        int r = PBInet_LoginDialog(g_loginName, 0x28, g_loginPass, 0x28);
        if (r == 2) {
            if (!PBInet_NewAccount(g_loginName, 0x28, g_loginPass, 0x28, &won)) {
                ok = false;
                break;
            }
            continue;
        }
        if (r == 0) {
            ok = false;
            break;
        }
        TBSetCursor(-5, -1);
        int res = won.Exchange(g_loginName, g_loginPass, in, out);
        TBSetCursor(0, -1);
        switch (res) {
        case -19:
        case -18:
            strcpy(msg, "Error - ");
            strcat(msg, won.GetErrorText(res));
            strcat(msg, "\n");
            strcat(msg, "\nTry login again?");
            if (!GenericInterface(msg, "YES", "NO", 0, "VerdanaB18.TBF", 0x27)) {
                ok = false;
                goto done;
            }
            continue;
        case 1:
            ok = true;
            goto done;
        }
        strcpy(msg, "Unable to update Internet scores.\n");
        strcat(msg, won.GetErrorText(res));
        GenericInterface(msg, "OK", 0, 0, "VerdanaB18.TBF", 0x27);
        ok = false;
        break;
    }
done:
    won.m_won.Shutdown();
    return ok;
}

// Login box ("Login.tbi"). Returns 1 OK (name/pass updated), 0 cancel, 2 NEW ACCOUNT.
// FUNCTION: PINBALL 0x0042a0b0
int __fastcall PBInet_LoginDialog(char* name, int nameLen, char* pass, int passLen)
{
    PauseGame(true);
    TBItem* focus = g_focusItem;
    void* saved38 = g_tbDialogHwnd;
    TBInterface* savedUI = g_curInterface;
    g_focusItem = 0;
    TBInterface* ui = new TBInterface;
    if (!ui->Load("Login.tbi", 0))
        TBError(false, true, "D:\\PB\\GAME\\SOURCE\\pbinetscore.cpp", 212, 0);
    TBI(ui)->ReleaseAnim();
    g_inetBuf = new PBWinBuffer(ui->m_width, ui->m_height, g_bitDepth, 1);
    TBBuffer* prevBuf = TBSetCurrentBuffer(g_inetBuf);
    g_inetBuf->SetFlags(0x10);
    g_inetPal = new TBPalette("COMMON.PAL", false);
    g_inetBuf->SetPalette(g_inetPal);
    ui->SetBuffer(g_inetBuf);
    g_curInterface = ui;
    CreateButton(0x5dc1, "WONNET LOGIN", g_font20, 0, 0);
    CreateButton(0x5dc6, "OK", g_font20, 0, 0);
    CreateButton(0x5dc7, "Cancel", g_font20, 0, 0);
    CreateButton(0x5dc8, "NEW ACCOUNT", g_font20, 0, 0);
    CreateButton(0x5dc2, "Login Name", g_font20, 0, 0);
    CreateButton(0x5dc4, "Password", g_font20, 0, 0);
    TBSetEditText(0x5dc3, name, nameLen - 1);
    TBSetEditText(0x5dc5, pass, passLen - 1);
    TBHotspotCapture(0x5dc3, 0);
    PBStub(0x5dc3);
    PBStub(0x5dc5);
    PBWaitForSounds();
    int r = TBDoDialog(ui, PBInet_LoginProc, 0, -7777, -7777);
    if (r == 1) {
        strcpy(name, TBGetEditText(0x5dc3));
        strcpy(pass, TBGetEditText(0x5dc5));
    }
    g_tbDialogHwnd = saved38;
    g_curInterface = savedUI;
    g_focusItem = focus;
    TBSetCurrentBuffer(prevBuf);
    if (ui)
        delete ui;
    if (g_inetBuf)
        delete g_inetBuf;
    if (g_inetPal)
        delete g_inetPal;
    g_inetPal = 0;
    PauseGame(false);
    g_demoTime = 0;
    return r;
}

// FUNCTION: PINBALL 0x0042a400
LRESULT CALLBACK PBInet_LoginProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp)
{
    switch (msg) {
    case WM_INITDIALOG:
        TBDefDlgProc(hwnd, WM_INITDIALOG, wp, lp);
        g_inetBuf->SetWindow(hwnd);
        TBFlushInput();
        return 0;
    case WM_ENTERIDLE:
        TBDefDlgProc(hwnd, WM_ENTERIDLE, wp, lp);
        switch (g_tbKeyCode) {
        case 13:
            EndDialog(hwnd, 1);
            break;
        case 27:
            EndDialog(hwnd, 0);
            break;
        }
        PBInit_UpdateSound();
        return 1;
    case 0x2400:
        switch (wp) {
        case 0x5dc6:
            TBPlaySound(0xbcb, 0, 100, false, false, -1);
            EndDialog(hwnd, 1);
            break;
        case 0x5dc7:
            TBPlaySound(0xbcb, 0, 100, false, false, -1);
            EndDialog(hwnd, 0);
            break;
        case 0x5dc8:
            TBPlaySound(0xbcb, 0, 100, false, false, -1);
            EndDialog(hwnd, 2);
            break;
        }
        return lp;
    case 0x2403:
        PBInet_HandleDialogKeys();
        break;
    }
    return TBDefDlgProc(hwnd, msg, wp, lp);
}

// Asks for a new account and creates it on the server; on success copies the new name and
// password out. Note the password copy is limited by nameLen, not passLen.
// FUNCTION: PINBALL 0x0042a550
bool __fastcall PBInet_NewAccount(char* name, int nameLen, char* pass, int passLen, PBWonScores* won)
{
    char newPass[40];
    char newName[40];
    char email[40];
    char msg[1024];
    bool ok = false;
    newName[0] = 0;
    newPass[0] = 0;
    email[0] = 0;
    if (newName && newPass
        && PBInet_NewAccountDialog(newName, nameLen, newPass, passLen, email, 40) == 1) {
        int res = won->m_won.CreateAccount(newName, newPass, email);
        if (res == 1) {
            strncpy(name, newName, nameLen);
            strncpy(pass, newPass, nameLen);
            ok = true;
        } else {
            strcpy(msg, "Unable to create account.\n");
            strncat(msg, won->GetErrorText(res), 100);
            GenericInterface(msg, "OK", 0, 0, "VerdanaB18.TBF", 0x27);
        }
    }
    return ok;
}

// New account form ("NewAcct.tbi"), preceded by the COPPA age check. Returns 1 on OK.
// FUNCTION: PINBALL 0x0042a680
int __fastcall PBInet_NewAccountDialog(char* name, int nameLen, char* pass, int passLen,
                                       char* email, int emailLen)
{
    int r;
    if (!GenericInterface("Are you age 13 or over?", "YES", "NO", 0, "VerdanaB18.TBF", 0x27)) {
        GenericInterface("We do not collect information from children under the age of 13.\n\n"
                         "You must not use this feature.", "OK", 0, 0, "VerdanaB18.TBF", 0x27);
        return 0;
    }
    GenericInterface("The EMail address field in the next form is optional and may be left blank.  "
                     "It would be used only to notify winners of future contests.\n\n"
                     "In compliance with the Child On-Line Privacy Protection Act (COPPA), we do not "
                     "collect this information from children under the age of 13.",
                     "OK", 0, 0, "VerdanaB18.TBF", 0x27);
    PauseGame(true);
    TBItem* focus = g_focusItem;
    void* saved38 = g_tbDialogHwnd;
    TBInterface* savedUI = g_curInterface;
    g_focusItem = 0;
    TBInterface* ui = new TBInterface;
    if (!ui->Load("NewAcct.tbi", 0))
        TBError(false, true, "D:\\PB\\GAME\\SOURCE\\pbinetscore.cpp", 378, 0);
    TBI(ui)->ReleaseAnim();
    g_inetBuf = new PBWinBuffer(ui->m_width, ui->m_height, g_bitDepth, 1);
    TBBuffer* prevBuf = TBSetCurrentBuffer(g_inetBuf);
    g_inetBuf->SetFlags(0x10);
    g_inetPal = new TBPalette("COMMON.PAL", false);
    g_inetBuf->SetPalette(g_inetPal);
    ui->SetBuffer(g_inetBuf);
    g_curInterface = ui;
    CreateButton(0x59dd, "CREATE NEW ACCOUNT", g_font20, 0, 0);
    CreateButton(0x59d9, "OK", g_font20, 0, 0);
    CreateButton(0x59da, "Cancel", g_font20, 0, 0);
    CreateButton(0x59db, "Login Name", g_font20, 0, 0);
    CreateButton(0x59dc, "Password", g_font20, 0, 0);
    CreateButton(0x59de, "Email Address", g_font20, 0, 0);
    TBSetEditText(0x59df, name, nameLen - 1);
    TBSetEditText(0x59e0, pass, passLen - 1);
    TBSetEditText(0x59e1, email, emailLen - 1);
    TBHotspotCapture(0x59df, 0);
    PBStub(0x59df);
    PBStub(0x59e0);
    PBStub(0x59e1);
    PBWaitForSounds();
    r = TBDoDialog(ui, PBInet_NewAccountProc, 0, -7777, -7777);
    if (r == 1) {
        r = 1;  // DECOMP: redundant store (known value): one more ref gives r ebp over pass
        strcpy(name, TBGetEditText(0x59df));
        strcpy(pass, TBGetEditText(0x59e0));
        strcpy(email, TBGetEditText(0x59e1));
    }
    g_tbDialogHwnd = saved38;
    g_curInterface = savedUI;
    g_focusItem = focus;
    TBSetCurrentBuffer(prevBuf);
    if (ui)
        delete ui;
    if (g_inetBuf)
        delete g_inetBuf;
    if (g_inetPal)
        delete g_inetPal;
    g_inetPal = 0;
    PauseGame(false);
    g_demoTime = 0;
    return r;
}

// FUNCTION: PINBALL 0x0042aa70
LRESULT CALLBACK PBInet_NewAccountProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp)
{
    switch (msg) {
    case WM_INITDIALOG:
        TBDefDlgProc(hwnd, WM_INITDIALOG, wp, lp);
        g_inetBuf->SetWindow(hwnd);
        TBFlushInput();
        return 0;
    case WM_ENTERIDLE:
        TBDefDlgProc(hwnd, WM_ENTERIDLE, wp, lp);
        switch (g_tbKeyCode) {
        case 13:
            EndDialog(hwnd, 1);
            break;
        case 27:
            EndDialog(hwnd, 0);
            break;
        }
        PBInit_UpdateSound();
        return 1;
    case 0x2400:
        switch (wp) {
        case 0x59d9:
            TBPlaySound(0xbcb, 0, 100, false, false, -1);
            EndDialog(hwnd, 1);
            break;
        case 0x59da:
            TBPlaySound(0xbcb, 0, 100, false, false, -1);
            EndDialog(hwnd, 0);
            break;
        }
        return lp;
    case 0x2403:
        PBInet_HandleDialogKeys();
        break;
    }
    return TBDefDlgProc(hwnd, msg, wp, lp);
}

// Idle key handling for the login dialogs; HandleDialogKeys without the TBEndDialog call.
// FUNCTION: PINBALL 0x0042aba0
void __fastcall PBInet_HandleDialogKeys()
{
    if (g_focusItem && (g_focusItem->flags & 0x80))
        TBHiliteItem(g_focusItem->id, false);
    int key = g_tbKeyCode;
    if (key == 13)
        key = 13;       // no-op kept by the original (empty `jne` after the compare), as in 0x413960
    UINT id = TBKeyToItem(key, g_tbKeyMods | 0x400);
    TBItem* def = TBFindDefaultItem(g_itemList);
    if (key != 13 || !def || !(def->flags & 0x80))
        TBHiliteItem(id, true);
    if (id && (key == 13 || key == 27)) {
        TBFlushInput();
        g_tbMouseLeft = 2;
    }
}

// Tilt: plays the tilt layer animation, sound and music cue and tells the table DLL.
// FUNCTION: PINBALL 0x0042ac20
void __fastcall PBTilt()
{
    g_tilted = 1;
    g_tiltWarnTimer = 0;
    g_tiltLayers->Stop(-1);
    g_tiltLayers->Play(5, 0x4e21, 3, 0);
    PBLight_Suspend();
    TBPlaySound(0xbc5, 0, 100, false, false, -1);
    PBQueueMusic(0x5d, 2, -1);
    if (g_tableDLL->Tilt)
        g_tableDLL->Tilt();
}

// Per-tick nudge handling. A nudge pushes all balls by a random 50..99 units and shakes the view,
// then 5 ticks later moves them back by the same amount.
// FUNCTION: PINBALL 0x0042ac90
void __fastcall PBNudgeUpdate()
{
    g_canNudge = CountBalls();
    PBNudgeUp();
    PBNudgeLeft();
    PBNudgeRight();
    if (g_viewShaken) {
        g_backBuf->PresentXY(0, 0, g_backBuf->m_width, g_backBuf->m_height, 0);
        g_viewShaken = 0;
    }
}

// FUNCTION: PINBALL 0x0042ace0
void __fastcall PBNudgeUp()
{
    if (!g_tilted && !g_nudgeUp) {
        if (g_btnCenterNudge) {
            PBCheckTilt();
            if (!g_tilted) {
                PBMoveBalls(0, -PBNudgeRandom());
                PBShakeView(0, 1);
                g_nudgeUp = 5;
            }
        }
    } else if (g_nudgeUp) {
        if (--g_nudgeUp == 0) {
            PBMoveBalls(0, g_nudgeAmount);
            PBShakeView(0, 0);
        }
    }
}

// FUNCTION: PINBALL 0x0042ad60
void __fastcall PBNudgeLeft()
{
    if (!g_nudgeLeft) {
        if (!g_tilted && g_btnLeftNudge) {
            PBCheckTilt();
            if (!g_tilted) {
                PBMoveBalls(PBNudgeRandom(), 0);
                PBShakeView(-1, 0);
                g_nudgeLeft = 5;
            }
        }
    } else if (--g_nudgeLeft == 0) {
        PBMoveBalls(-g_nudgeAmount, 0);
        PBShakeView(0, 0);
    }
}

// FUNCTION: PINBALL 0x0042ade0
void __fastcall PBNudgeRight()
{
    if (!g_nudgeRight) {
        if (!g_tilted && g_btnRightNudge) {
            PBCheckTilt();
            if (!g_tilted) {
                PBMoveBalls(-PBNudgeRandom(), 0);
                PBShakeView(1, 0);
                g_nudgeRight = 5;
            }
        }
    } else if (--g_nudgeRight == 0) {
        PBMoveBalls(g_nudgeAmount, 0);
        PBShakeView(0, 0);
    }
}

// Called on every nudge. The first nudge opens a window of 1500-2000ms (random); each further
// nudge inside it is a warning, and more than g_maxTiltWarnings tilts the table.
// Ignored when no ball is in play.
// FUNCTION: PINBALL 0x0042ae60
void __fastcall PBCheckTilt()
{
    if (g_tilted || g_gameOver || !g_canNudge)
        return;
    if (!g_tiltTime) {
        g_tiltWarnings = 1;
        g_tiltTime = g_curTime;
        return;
    }
    UINT r = g_random.Rand(500);
    if ((UINT)(g_curTime - g_tiltTime) > r + 1500) {
        g_tiltTime = 0;
        return;
    }
    if (g_tiltWarnings++ > g_maxTiltWarnings) {
        PBTilt();
        return;
    }
    g_tiltWarnTimer = 50;
    PBQueueMusic(0x5c, 1, -1);
}

// Picks and remembers the nudge distance (50..99) so the ball can be moved back later.
// FUNCTION: PINBALL 0x0042af10
int __fastcall PBNudgeRandom()
{
    return g_nudgeAmount = g_random.Rand(50) + 50;
}

// Offsets the table view by (x,y) pixels to show a nudge; (0,0) restores it. Skipped in
// full screen while the menu bar is shown (g_menuShown = g_menuShown) and when g_demoMode is set.
// FUNCTION: PINBALL 0x0042af30
void __fastcall PBShakeView(int x, int y)
{
    if ((!g_fullScreen || !g_menuShown) && g_backBuf && !g_demoMode) {
        g_backBuf->SetOrigin(x, y);
        g_viewShaken = 1;
    }
}

// Shifts every active ball (16 slots) by dx,dy.
// FUNCTION: PINBALL 0x0042af70
void __fastcall PBMoveBalls(int dx, int dy)
{
    for (int i = 0; i < 16; i++) {
        g_curBall = &g_balls[i];
        if (g_curBall->active) {
            g_curBall->x = dx + g_curBall->x;
            g_curBall->y = dy + g_curBall->y;
        }
    }
}

// FUNCTION: PINBALL 0x0042afc0
bool __cdecl PBServe_AnimDone2(int event, PBIAnimSlot* s, void* data)
{
    if (event == 0) {
        PBObj_ShowLast((int)s->user);
        g_plungerAnimDone = 1;
    }
    return 1;
}

// Automatic serve (table DLL serve mode 1). g_serveState: 0 idle, 1 serve anim playing,
// 2 ready. The serve light blinks every 20 ticks while a ball can be served; pressing launch
// fires the ball at medium power. Extra balls are used up before regular balls.
// FUNCTION: PINBALL 0x0042aff0
void __fastcall PBServe_Update(bool reset)
{
    if (reset) {
        g_plungerPulled = 0;
        g_plungerAnimDone = 0;
        g_serveState = 0;
        g_serveBlink = 0;
        g_serveFrame = -1;
        PBServe_Start();
        return;
    }
    bool haveBall = g_curPlayerRec->extraBalls || g_curPlayerRec->ballsLeft;
    bool canServe = !CountBalls() && !HasFreeSavedBall() && haveBall && g_serveAllowed
                    && !g_paused && !g_endOfBall;
    g_serveBlink++;
    int frame = 2;                      // 2 = off, 0/1 = blink
    if (canServe)
        frame = (g_serveBlink / 20) % 2 == 0;
    if (frame != g_serveFrame) {
        int base = g_obstructionAnim->FindSequence(1);
        PBDraw_Frame2(base + frame, g_obstructionAnim, 0x84, 0, 0, 0);
        g_serveFrame = frame;
    }
    if (g_paused || g_endOfBall)
        return;
    if (g_serveState == 0) {
        if (canServe)
            PBServe_Start();
    } else if (g_serveState == 2) {
        bool pressed = g_serveAllowed && g_btnPlunger;
        if (g_forceLaunch)
            g_forceLaunch = 0;
        else if (!pressed)
            return;
        if (!canServe)
            return;
        if (g_tilted) {
            g_tiltLayers->Stop(-1);
            g_tilted = 0;
        }
        if (!CountBalls() && !HasFreeSavedBall()) {
            if (g_curPlayerRec->extraBalls) {
                g_curPlayerRec->extraBalls--;
                g_newBall = 1;
            } else if (g_curPlayerRec->ballsLeft) {
                g_curPlayerRec->ballsLeft--;
            }
            g_curPlayerRec->extraBallsThisBall = 0;
        }
        if (g_tableDLL->tableNum == 1)
            PBServe_Stop();
        float k = (g_tableDLL->launchMax + g_tableDLL->launchMin) * 0.5f;
        PBIBall* b = NewBall();
        if (b)
            b->pos = g_table->launchDir * k;
        TBPlaySound(g_tableDLL->launchSound, 0, 100, false, false, -1);
    }
}

// FUNCTION: PINBALL 0x0042b260
void __fastcall PBServe_Start()
{
    g_serveState = 1;
    TBPlaySound(0xcea, 0, 100, false, false, -1);
    PBObj_StartAnim(2, 1, 12, 0, 0, 0x84, 0, PBServe_AnimDone, 0, 0, 0, 0, 1);
}

// FUNCTION: PINBALL 0x0042b2b0
bool __cdecl PBServe_AnimDone(int event, PBIAnimSlot* s, void* data)
{
    if (event == 0) {
        PBObj_ShowLast((int)s->user);
        g_serveState = 2;
    }
    return 1;
}

// FUNCTION: PINBALL 0x0042b2e0
void __fastcall PBServe_Stop()
{
    g_serveState = 0;
    PBDraw_Light(2, 0, true);
}

// Plunger (any other serve mode): hold launch to pull back, release to fire. Power runs from
// launchMin to launchMax over 2s of hold. Held longer than 2.5s, the plunger lets go without
// launching and is locked for 2s.
// FUNCTION: PINBALL 0x0042b300
void __fastcall PBPlunger_Update(bool reset)
{
    if (g_tableDLL->tableNum == 1) {
        PBServe_Update(reset);
        return;
    }
    if (reset) {
        g_plungerPulled = 0;
        g_plungerAnimDone = 0;
        g_serveState = 0;
        return;
    }
    if (g_plungerWait) {
        if (g_plungerWait > (UINT)g_curTime)
            return;
        g_plungerWait = 0;
    }
    if (g_paused || g_endOfBall)
        return;
    bool pressed = g_serveAllowed && g_btnPlunger;
    if (g_forceLaunch) {                     // forced launch
        pressed = true;
        g_forceLaunch = 0;
    } else if (!pressed) {
        goto np;                        // DECOMP: stand-in; places the !pressed re-test block before the held/release chain
    }
    if (!g_plungerPulled) {
        if (!CountBalls() && !HasFreeSavedBall()
            && (g_curPlayerRec->extraBalls || g_curPlayerRec->ballsLeft)) {
            PBObj_StartAnim(1, 1, 20, 0, 0, 0, 0, PBServe_AnimDone2, 0, 0, 0, 0, 1);
            TBPlaySound(g_tableDLL->plungerSound, 0, 100, false, false, -1);
            g_plungerPulled = 1;
            if (g_tilted) {
                g_tiltLayers->Stop(-1);
                g_tilted = 0;
            }
            g_plungerStart = g_curTime;
        }
        return;
    }
np:
    if (!g_plungerPulled)
        return;
    if (!pressed) {
        UINT held = g_curTime - g_plungerStart;
        g_plungerPulled = 0;
        PBObj_StopAnim(1);
        TBSoundStop(g_tableDLL->plungerSound);
        PBPlunger_Launch((g_tableDLL->launchMax - g_tableDLL->launchMin) * held * 0.0005f
                         + g_tableDLL->launchMin);
        g_plungerStart = 0;
    } else if ((UINT)(g_curTime - g_plungerStart) > 2500) {
        PBObj_StartAnim(1, 2, 20, 0, 0, 0, 0, PBObj_AnimDone, 0, 0, 0, 0, 1);
        g_plungerPulled = 0;
        g_plungerStart = 0;
        g_plungerAnimDone = 0;
        g_plungerWait = g_curTime + 2000;
    }
}

// Fires a new ball up the launch lane with the given power (clamped to the DLL's range).
// FUNCTION: PINBALL 0x0042b500
void __fastcall PBPlunger_Launch(float power)
{
    if (power < g_tableDLL->launchMin)
        power = g_tableDLL->launchMin;
    else if (power > g_tableDLL->launchMax)
        power = g_tableDLL->launchMax;
    if (g_plungerAnimDone)
        PBObj_StartAnim(1, 2, 20, 0, 0, 0, 0, PBObj_AnimDone, 0, 0, 0, 0, 1);
    g_plungerAnimDone = 0;
    if (!CountBalls() && !HasFreeSavedBall()) {
        if (g_curPlayerRec->extraBalls) {
            g_curPlayerRec->extraBalls--;
            g_newBall = 1;
        } else if (g_curPlayerRec->ballsLeft) {
            g_curPlayerRec->ballsLeft--;
        }
        g_curPlayerRec->extraBallsThisBall = 0;
    }
    PBIBall* b = NewBall();
    if (b)
        b->pos = g_table->launchDir * power;
    TBPlaySound(g_tableDLL->launchSound, 0, 100, false, false, -1);
}

// Launches a ball at full power, tagging it with arg (ball +0x7c). In serve mode it starts the
// serve instead if needed and returns false while that is in progress. Does nothing (returns
// true) while tilted.
// FUNCTION: PINBALL 0x0042b630
bool __fastcall PBLaunchBall(int arg)
{
    if (g_tilted)
        return true;
    if (g_tableDLL->tableNum == 1) {
        if (g_serveState == 1)
            return false;
        if (g_serveState == 0) {
            PBServe_Start();
            return false;
        }
        PBServe_Stop();
    }
    PBIBall* b = NewBall();
    if (b) {
        b->pos = g_table->launchDir * g_tableDLL->launchMax;
        b->m_7c = arg;
        TBPlaySound(g_tableDLL->launchSound, 0, 100, false, false, -1);
        return true;
    }
    return false;
}

// FUNCTION: PINBALL 0x0042b700
void __fastcall PBServe_Disable()
{
    g_serveAllowed = 0;
}

// FUNCTION: PINBALL 0x0042b710
void __fastcall PBServe_Enable()
{
    g_serveAllowed = 1;
}

// FUNCTION: PINBALL 0x0042b720
// SYMBOL: _$E11
// FUNCTION: PINBALL 0x0042b730
// SYMBOL: _$E7
// FUNCTION: PINBALL 0x0042b740
// SYMBOL: _$E10
// FUNCTION: PINBALL 0x0042b750
// SYMBOL: _$E8
PBDescHotspot PBDescript::s_hotspot;

// Hover descriptions ("tooltips"): DESCRIPT.TBT lines are "<item id> <text>". When the mouse
// rests on an item that has one, a small popup window shows the text after 1s.
// Reference counted; the first call loads the font/text and registers the popup window class.
// FUNCTION: PINBALL 0x0042b770
void __fastcall InitDescript()
{
    if (g_descRefs++ == 0) {
        g_descFont = TBLoadFont("DESCRIPT.TBF");
        g_descText = (PBDescText*)TBLoadText(20000, "DESCRIPT.TBT", 0);
        PBDescript::s_hotspot.flags = 1;
        PBDescript::s_hotspot.group = 0xfffa;   // its click proc polls the mouse
        PBDescript::s_hotspot.id = 0xfe63;
        PBDescript::s_hotspot.draw = PBDescript_Draw;
        PBDescript::s_hotspot.click = PBDescript_Idle;
        PBDescript::s_hotspot.next = 0;
        PBDescript::s_hotspot.m_18[0] = 0;
        TBHotspotAdd(&PBDescript::s_hotspot);
        WNDCLASS wc;
        memset(&wc, 0, sizeof(wc));
        wc.style = 0x1008;              // CS_BYTEALIGNCLIENT | CS_DBLCLKS
        wc.lpfnWndProc = PBDescript_WndProc;
        wc.cbClsExtra = 0;
        wc.cbWndExtra = 0;
        wc.hInstance = g_hInstance;
        wc.hIcon = 0;
        wc.hCursor = LoadCursor(0, IDC_ARROW);
        wc.lpszMenuName = 0;
        wc.hbrBackground = g_bgBrush;
        wc.lpszClassName = "DescriptWindow";
        RegisterClass(&wc);
    }
}

// FUNCTION: PINBALL 0x0042b870
void FreeDescript()
{
    if (g_descRefs && --g_descRefs == 0) {
        TBHotspotRemove(PBDescript::s_hotspot.id, 0);
        if (g_descFont)
            g_descFont->Release();
        g_descFont = 0;
        if (g_descText)
            g_descText->Release();
        g_descText = 0;
        PBDescript_Hide();
    }
}

// Polled every frame through the hotspot: finds the item under the mouse and its description,
// starts the 1s delay when it changes, and hides the popup after (len*5 + 250)*20 ms or when
// the mouse moves to another item.
// FUNCTION: PINBALL 0x0042b8d0
UINT __fastcall PBDescript_Idle(TBItem* self, UINT msg)
{
    PBMouseBuf* buf = 0;
    int x = 0;
    int y = 0;
    if (!g_descText)
        return 0;
    TBItem* h;
    if (!g_tbMouseLeft && !g_tbMouseRight) {
        g_descStr = 0;
        h = TBHotspotCollect(g_itemList, 0, 0);
        if (!g_tbMouseWnd && g_descLastId) {
            TBItem* f = TBFindItem(g_descLastId, 0);
            if (f && f == g_descItem) {
                buf = (PBMouseBuf*)g_descItem->buffer;
                TBGetMouse(buf, &x, &y);
            }
        } else {
            buf = g_tbMouseWnd;
            POINT pt;
            GetCursorPos(&pt);
            if (buf && buf->valid == 2) {   // mouse over a child window: convert to its coordinates
                pt.x += buf->originX;
                pt.y += buf->originY;
                ScreenToClient(buf->hwnd, &pt);
                x = pt.x;
                y = pt.y;
            } else {
                x = g_tbMouse.x;
                y = g_tbMouse.y;
            }
        }
        for (; h; h = (TBItem*)h->m_18[1]) {
            if (!(h->flags & 4) && buf == (PBMouseBuf*)h->buffer
                && x >= h->rect.x && x < h->rect.x + h->rect.w
                && y >= h->rect.y && y < h->rect.y + h->rect.h) {
                int hid = h->id;
                char* s = TBGetText(20000);
                if (s) {
                    UINT n = 20000;
                    while (s) {
                        int v = 0;
                        // leading decimal item id, then whitespace, then the text
                        while (*s >= '0' && *s <= '9') {
                            v = v * 10 + *s - '0';
                            s++;
                        }
                        if (v == hid && v != 0) {
                            while (*s > 0 && *s <= ' ')
                                s++;
                            if (*s) {
                                g_descStr = s;
                                break;
                            }
                        }
                        s = TBGetText(++n);
                    }
                }
                if (g_descStr)
                    break;
            }
        }
    } else {
        h = 0;
    }
    int id = h ? h->id : 0;
    if (g_descCurId) {
        if (g_descCurId != id) {
            g_descItem = 0;
            g_descLastId = 0;
            g_descCurId = 0;
            if (g_descWnd)
                PBDescript_Hide();
            g_descPending = 0;
            return 0;
        }
    } else if (id) {
        g_descItem = h;
        g_descLastId = h ? h->id : 0;
        g_descCurId = id;
        g_descTime = timeGetTime();
        int len = g_descStr ? strlen(g_descStr) : 0;
        g_descPending = 1;
        g_descDuration = (len * 5 + 250) * 20;
        return 0;
    }
    DWORD now = timeGetTime();
    int dt = (int)(now - g_descTime) >= 0 ? now - g_descTime : g_descTime - now;
    if (g_descWnd) {
        if (dt >= g_descDuration) {
            PBDescript_Hide();
            return 0;
        }
    } else if (g_descPending && dt >= 1000) {
        g_descPending = 0;
        g_descTime = timeGetTime();
        int len = g_descStr ? strlen(g_descStr) : 0;
        g_descDuration = (len * 5 + 250) * 20;
        TBHotspotRedraw(0xfe63, 0);     // -> PBDescript_Draw opens the popup
    }
    return 0;
}

// FUNCTION: PINBALL 0x0042bbf0
void __fastcall PBDescript_Hide()
{
    if (g_descWnd)
        DestroyWindow(g_descWnd);
    g_descWnd = 0;
    if (g_descBuf)
        delete g_descBuf;
    g_descBuf = 0;
    PBDescript::s_hotspot.buffer = 0;
}

// Opens the popup: black text on yellow, at most 500 pixels wide, grown a line at a time until
// the text fits. Placed below-right of the mouse, flipped to the other side at screen edges.
// FUNCTION: PINBALL 0x0042bc30
void __fastcall PBDescript_Draw(TBItem* item)
{
    if (g_descWnd)
        return;
    if (!g_descStr) {
        g_descStr = 0;
        return;
    }
    PBMouseBuf* buf = 0;
    if (g_descLastId) {
        TBItem* f = TBFindItem(g_descLastId, 0);
        if (!f)
            return;
        buf = (PBMouseBuf*)f->buffer;
    }
    HWND hwnd = buf->hwnd;
    PBDescTC tc;
    tc.font = g_descFont;
    tc.text = g_descStr;
    int lineH = tc.GetTextHeight(tc.text, -1);
    int width = tc.GetTextWidth(tc.text, -1, 1) + 10;
    int height = lineH + 8;
    if (width > 500)
        width = 500;
    tc.y = -2;
    tc.x = 0;
    tc.w = width;
    tc.h = height;
    tc.m_1c = 0;
    tc.flags = 7;
    for (;;) {
        int w = 0;
        int h = 0;
        tc.GetExtent(&w, &h);
        if (h < tc.h && w < tc.w)
            break;
        height += lineH;
        tc.h = height;
    }
    POINT pt;
    pt.x = g_tbMouse.x + 10;
    pt.y = g_tbMouse.y + 20;
    pt.x -= buf->originX;
    pt.y -= buf->originY;
    POINT br;
    br.x = pt.x + width;
    br.y = pt.y + height;
    ClientToScreen(hwnd, &br);
    int sw = GetSystemMetrics(SM_CXSCREEN);
    int sh = GetSystemMetrics(SM_CYSCREEN);
    if (br.x > sw)
        pt.x += -20 - width;
    if (br.y > sh)
        pt.y += -40 - height;
    ClientToScreen(hwnd, &pt);
    pt.x = pt.x < 0 ? 0 : pt.x;
    pt.y = pt.y < 0 ? 0 : pt.y;
    GetActiveWindow();
    // 0x80880000 = WS_POPUP | WS_BORDER | WS_SYSMENU
    g_descWnd = CreateWindowEx(0, "DescriptWindow", g_emptyStr, 0x80880000, pt.x, pt.y,
                               width, height, g_tbHwnd, 0, g_hInstance, 0);
    if (g_descWnd) {
        g_descBuf = new PBDescWinBuf(g_descWnd, 16, 1);
        item->rect.x = pt.x;
        item->rect.y = pt.y;
        item->rect.w = width;
        item->rect.h = height;
        item->buffer = g_descBuf;
        TBBuffer* prev = TBSetCurrentBuffer(g_descBuf);
        g_descBuf->SetFlags(0x10);
        g_descBuf->Clear(TBMapColor(g_descBuf, 0x17fe0bd));
        g_descBuf->SetColor(TBMapColor(g_descBuf, 0x1000000));
        tc.Draw();
        TBSetCurrentBuffer(prev);
        ShowWindow(g_descWnd, SW_SHOWNOACTIVATE);
    }
}

// Popup window proc: activation and mouse button messages go straight to DefWindowProc,
// everything else to the Toolbox handler.
// FUNCTION: PINBALL 0x0042bf40
LRESULT CALLBACK PBDescript_WndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp)
{
    switch (msg) {
    case WM_DESTROY:
    case WM_ACTIVATE:
    case WM_NCACTIVATE:
    case WM_NCLBUTTONDOWN:
    case WM_NCLBUTTONDBLCLK:
    case WM_NCRBUTTONDOWN:
    case WM_NCRBUTTONDBLCLK:
    case WM_NCMBUTTONDOWN:
    case WM_NCMBUTTONDBLCLK:
    case WM_LBUTTONDOWN:
    case WM_LBUTTONDBLCLK:
    case WM_RBUTTONDOWN:
    case WM_RBUTTONDBLCLK:
    case WM_MBUTTONDOWN:
    case WM_MBUTTONDBLCLK:
        return DefWindowProc(hwnd, msg, wp, lp);
    }
    return TBDefWindowProc(hwnd, msg, wp, lp);
}
