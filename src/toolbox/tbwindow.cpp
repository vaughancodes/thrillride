// TBWindow: the app's windows. One parent (main) window, optional child/popup windows and
// modal dialogs that show a TBInterface. The stock window and dialog procs below route all
// input to TBInput, paint by asking every TBBuffer to blit itself into the window, keep the
// game palette realized, and stop/suspend sound when the app loses activation.
// Positions passed in describe the client area; TB_CENTER centres on the screen (parent,
// dialogs) or on the parent's client area (children).
#include <stdio.h>
#include "toolbox/tbwindow.h"
#include "toolbox/tbstring.h"
#include "toolbox/tbextern.h"
#include "toolbox/tbwinbuf.h"
#include <mmsystem.h>

extern HINSTANCE g_tbInstance;  // 0x489da0

const char* TBWindow::s_className;
HWND TBWindow::s_parent;
int TBWindow::s_showCmd;
HCURSOR TBWindow::s_cursor;
HBRUSH TBWindow::s_background;
HACCEL TBWindow::s_accel;
const char* TBWindow::s_menuName = "ProgramMenu";
const char* TBWindow::s_accelName = "ProgramMenu";
const char* TBWindow::s_iconName = "ApplicationIcon";
const char* TBWindow::s_childIconName = "ChildIcon";
UINT TBWindow::s_classStyle = 0x1008;           // CS_BYTEALIGNCLIENT | CS_DBLCLKS
BOOL TBWindow::s_mustRegister = TRUE;

// Single-instance check through a mutex named after the window class; if another copy is
// running, its window is brought to the front. TRUE means "already running, exit".
// FUNCTION: PINBALL 0x004339b0
BOOL __fastcall TBWindow::IsAlreadyRunning(const char* className)
{
    BOOL found = FALSE;
    if (!className)
        className = "Toolbox";
    else
        s_className = className;
    HANDLE mutex = CreateMutexA(0, FALSE, className);
    if (WaitForSingleObject(mutex, 10000) == WAIT_TIMEOUT) {
        found = TRUE;
    } else {
        HWND wnd = FindWindowA(className, 0);
        if (wnd) {
            HWND popup = GetLastActivePopup(wnd);
            BringWindowToTop(wnd);
            if (IsIconic(popup))
                ShowWindow(popup, SW_RESTORE);
            else
                SetForegroundWindow(popup);
            found = TRUE;
        }
    }
    ReleaseMutex(mutex);
    return found;
}

// FUNCTION: PINBALL 0x00433a50
HWND __fastcall TBWindow::CreateParent(const char* title, WNDPROC proc, DWORD style, int x, int y,
                                       int w, int h)
{
    int extraW;
    int frame;
    int extraH;
    if (s_parent) {
        TBError("TBWindow::CreateParent: Only one parent window can be created!");
        return 0;
    }
    if (!proc)
        proc = TBParentWndProc;
    style &= 0xf9ffefff;
    if (!style)
        style = 0x10ff0000;         // WS_VISIBLE | WS_OVERLAPPEDWINDOW
    if (style & WS_MAXIMIZE)
        s_showCmd = SW_MAXIMIZE;
    if (style & WS_MINIMIZE)
        s_showCmd = SW_MINIMIZE;
    style |= 0x6001000;             // always WS_CLIPSIBLINGS | WS_CLIPCHILDREN
    extraW = 0;
    extraH = 0;
    int cx = w ? w : GetSystemMetrics(SM_CXSCREEN);   // client size, 0 = full screen
    int cy = h ? h : GetSystemMetrics(SM_CYSCREEN);
    if ((style & WS_CAPTION) == WS_CAPTION) {
        extraH = GetSystemMetrics(SM_CYCAPTION);
        if (y != TB_CENTER)
            y -= extraH;
    }
    if (style & WS_THICKFRAME) {
        frame = GetSystemMetrics(SM_CXFRAME);
        extraW = frame * 2;
        if (x != TB_CENTER)
            x -= frame;
        frame = GetSystemMetrics(SM_CYFRAME);
        extraH += frame * 2;
        if (y != TB_CENTER)
            y -= frame;
    } else if (style & WS_DLGFRAME) {
        frame = GetSystemMetrics(SM_CXDLGFRAME);
        extraW = frame * 2;
        if (x != TB_CENTER)
            x -= frame;
        frame = GetSystemMetrics(SM_CYDLGFRAME);
        extraH += frame * 2;
        if (y != TB_CENTER)
            y -= frame;
    } else if (style & WS_BORDER) {
        frame = GetSystemMetrics(SM_CXBORDER);
        extraW = frame * 2;
        if (x != TB_CENTER)
            x -= frame;
        frame = GetSystemMetrics(SM_CYBORDER);
        extraH += frame * 2;
        if (y != TB_CENTER)
            y -= frame;
    }
    // Grow the window by caption, frame and menu so the client area is w x h at (x, y).
    if (s_menuName) {
        HMENU menu = LoadMenuA(g_tbInstance, s_menuName);
        if (menu) {
            DestroyMenu(menu);
            int mh = GetSystemMetrics(SM_CYMENU);
            extraH += mh;
            if (y != TB_CENTER)
                y -= mh;
        }
    }
    w = cx + extraW;                // w is the outer window width from here on
    int height = cy + extraH;
    if (x == TB_CENTER)
        x = (GetSystemMetrics(SM_CXSCREEN) - w) / 2;
    if (y == TB_CENTER)
        y = (GetSystemMetrics(SM_CYSCREEN) - height) / 2;
    char className[40];
    if (s_className) {
        TBStrCpy(className, s_className);
        s_className = 0;
    } else {
        sprintf(className, "Sierra%p", proc);   // one class per window proc
    }
    WNDCLASSA wc;
    wc.style = s_classStyle;
    wc.lpfnWndProc = proc;
    wc.cbClsExtra = 0;
    wc.cbWndExtra = 0;
    wc.hInstance = g_tbInstance;
    wc.hIcon = LoadIconA(g_tbInstance, s_iconName);
    wc.hCursor = s_cursor ? s_cursor : LoadCursorA(0, IDC_ARROW);
    wc.hbrBackground = s_background;
    wc.lpszMenuName = s_menuName;
    wc.lpszClassName = className;
    if (!RegisterClassA(&wc) && s_mustRegister)
        return 0;
    s_mustRegister = FALSE;
    s_parent = CreateWindowExA(0, className, title ? title : "", style, x, y, w, height, 0, 0,
                               g_tbInstance, 0);
    if (!s_parent)
        return 0;
    if (s_accelName)
        s_accel = LoadAcceleratorsA(g_tbInstance, s_accelName);
    SetScrollRange(s_parent, SB_HORZ, 0, 0, FALSE);
    SetScrollRange(s_parent, SB_VERT, 0, 0, FALSE);
    ShowWindow(s_parent, s_showCmd);
    return s_parent;
}

LRESULT CALLBACK TBChildWndProc(HWND, UINT, WPARAM, LPARAM);  // 0x434af0

// Child window (or a popup, if style has WS_POPUP) of the parent; default style is a visible
// captioned window with a system menu.
// FUNCTION: PINBALL 0x00433d90
HWND __fastcall TBWindow::CreateChild(const char* title, WNDPROC proc, DWORD style, int x, int y,
                                      int w, int h)
{
    if (!s_parent) {
        TBError("TBWindow::CreateChild:  A parent window must be created first!");
        return 0;
    }
    if (!proc)
        proc = TBChildWndProc;
    DWORD popup = style & WS_POPUP;
    style &= 0x39ffefff;
    if (!style)
        style = 0x10c80000;
    style |= 0x6001000;
    if (popup)
        style |= WS_POPUP;
    else
        style |= WS_CHILD;
    RECT rc;
    GetClientRect(s_parent, &rc);
    if (popup)
        ClientToScreen(s_parent, (LPPOINT)&rc);
    if (x == TB_CENTER)
        x = (rc.right - w) / 2 + rc.left;
    if (y == TB_CENTER)
        y = (rc.bottom - h) / 2 + rc.top;
    rc.left = x;
    rc.top = y;
    rc.right = x + w;
    rc.bottom = y + h;
    AdjustWindowRect(&rc, style, FALSE);
    x = rc.left;
    y = rc.top;
    w = rc.right - rc.left;
    h = rc.bottom - rc.top;
    char className[40];
    sprintf(className, "Sierra%p", proc);
    WNDCLASSA wc;
    wc.lpfnWndProc = proc;
    wc.style = s_classStyle;
    wc.cbClsExtra = 0;
    wc.cbWndExtra = 0;
    wc.hInstance = g_tbInstance;
    wc.hIcon = s_childIconName ? LoadIconA(g_tbInstance, s_childIconName) : 0;
    wc.hCursor = s_cursor ? s_cursor : LoadCursorA(0, IDC_ARROW);
    wc.hbrBackground = s_background;
    wc.lpszMenuName = 0;
    wc.lpszClassName = className;
    RegisterClassA(&wc);
    HWND wnd = CreateWindowExA(0, className, title ? title : "", style, x, y, w, h, s_parent, 0,
                               g_tbInstance, 0);
    if (!wnd)
        return 0;
    SetScrollRange(wnd, SB_HORZ, 0, 0, FALSE);
    SetScrollRange(wnd, SB_VERT, 0, 0, FALSE);
    SendMessageA(wnd, WM_NCACTIVATE, TRUE, 0);
    BringWindowToTop(wnd);
    if (style & WS_VISIBLE)
        ShowWindow(wnd, SW_SHOWNORMAL);
    return wnd;
}

class TBInterface;
struct TBDialogInterface {   // view of TBInterface: +0xc TBBuffer* (w +0x30, h +0x34)
    void* vt;
    int m_id, m_pad08;
    TBBuffer* m_buffer;
};
DLGTEMPLATE* __fastcall TBMakeDialogTemplate(const char* title, DWORD style, int x, int y, int w,
                                             int h);                     // 0x435830
void __fastcall TBSetCursor(unsigned int cursor, unsigned int group);   // 0x437980
BOOL CALLBACK ToolboxDefaultDialogProc(HWND, UINT, WPARAM, LPARAM);     // 0x434b50
extern HWND g_tbDialog;                  // 0x489b10
TBDialogInterface* g_tbDialogInterface;  // 0x489b1c
extern char g_tbEmptyString[];           // 0x477f68 (zero, in .bss)

// Runs a modal dialog the size of the interface's buffer. The dialog proc gets the interface
// through g_tbDialogInterface; nested dialogs use the current dialog as owner. Returns the
// EndDialog value (a hotspot id when a button closed it; see ToolboxDefaultDialogProc).
// FUNCTION: PINBALL 0x00433fd0
INT_PTR __fastcall TBDialogBox(TBDialogInterface* itf, DLGPROC proc, DWORD style, int x, int y)
{
    if (!itf || !itf->m_buffer)
        return 0;
    if (!proc)
        proc = ToolboxDefaultDialogProc;
    int w = itf->m_buffer->m_width;
    int h = itf->m_buffer->m_height;
    if (x == TB_CENTER)
        x = (GetSystemMetrics(SM_CXSCREEN) - w) / 2;
    if (y == TB_CENTER)
        y = (GetSystemMetrics(SM_CYSCREEN) - h) / 2;
    DLGTEMPLATE* t = TBMakeDialogTemplate(g_tbEmptyString, style, x, y, w, h);
    if (!t)
        return 0;
    TBSetCursor(0, (unsigned int)-1);
    HWND parent = g_tbDialog;
    TBDialogInterface* old = g_tbDialogInterface;
    g_tbDialogInterface = itf;
    if (!parent)
        parent = TBWindow::s_parent;
    INT_PTR r = DialogBoxIndirectParamA(g_tbInstance, t, parent, proc, 0);
    g_tbDialog = parent != TBWindow::s_parent ? parent : 0;
    g_tbDialogInterface = old;
    TBMemFree(t);
    return r;
}

// Destroys wnd and detaches every window buffer that was drawing into it.
// FUNCTION: PINBALL 0x004340d0
void __fastcall TBWindowDestroy(HWND wnd)
{
    if (wnd)
        DestroyWindow(wnd);
    TBWinBuffer* b;
    while ((b = TBWinBuffer::Find(wnd)) != 0)
        b->SetWindow(0);
}

void __fastcall TBWindowScroll(HWND hwnd, unsigned int flags, int dx, int dy);            // 0x435310
BOOL __fastcall TBWindowOnSize(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam);       // 0x435500
BOOL __fastcall TBWindowOnMinMax(HWND hwnd, UINT msg, WPARAM wParam, MINMAXINFO* mmi);   // 0x435740
void __fastcall TBInputOnMessage(HWND wnd, UINT msg, WPARAM wp, LPARAM lp);              // 0x437af0
LRESULT CALLBACK TBEditNotify(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp);                // 0x44f780
void __fastcall TBAviStopAll();                                                          // 0x44e2f0
void __fastcall PBPause(int msgId);                                                      // 0x429320 (game)
void __fastcall TBSound_Stop(unsigned int id);                                           // 0x441210
int __fastcall TBSound_Suspend(unsigned int id, int on);                                 // 0x441320
extern HWND g_tbActiveChild;    // 0x489b38
extern HPALETTE g_tbHPalette;   // 0x489b0c

// Toolbox private messages (WM_USER + 0x2000...). 0x2400 is what TBHotspot::OnAction sends.
#define TB_WM_GETDATA 0x2400
#define TB_WM_SCROLL  0x2401
#define TB_WM_FORWARD 0x2402

// Default proc for the parent and (via TBChildWndProc) child windows.
// DECOMP: every case that ends in DefWindowProcA breaks to the one call after the switch (the
// compiler duplicates it per case); with per-case `return DefWindowProcA(...)` the global register
// choice was wrong (the original keeps msg/wParam/hwnd in ebx/ebp/edi). Scroll cases each call TBWindowScroll and
// break to `return 0`. WM_SETCURSOR has its own TBInputOnMessage call (not a goto to the input case):
// the compiler cross-jumps it into the input block after register allocation, but its lParam temp still
// advanced the scratch-register round-robin (compiler_rules.md wave 27 F1/F2), which fixes ACTIVATEAPP/COMMAND/SYSCOMMAND.
// FUNCTION: PINBALL 0x00434100
LRESULT CALLBACK TBParentWndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    RECT rc;
    PAINTSTRUCT ps;
    switch (msg) {
    case WM_DESTROY: {
        TBWinBuffer* b = TBWinBuffer::Find(hwnd);
        while (b) {
            b->SetWindow(0);
            b = TBWinBuffer::Find(hwnd);
        }
        if (hwnd == TBWindow::s_parent) {   // main window gone: quit the app
            PostQuitMessage(0);
            TBWindow::s_parent = 0;
            return 0;
        }
        if (g_tbActiveChild == hwnd)
            g_tbActiveChild = 0;
        HWND next = GetWindow(hwnd, GW_HWNDNEXT);
        if (TBWindow::s_parent && next) {
            BringWindowToTop(next);
            b = TBWinBuffer::Find(next);
            if (b)
                b->RealizePalette(0);
        }
        break;
    }
    case WM_PAINT: {
        HDC dc = BeginPaint(hwnd, &ps);
        TBBuffer* b = g_tbCurBuffer;
        while (b) {
            b->Paint(hwnd, dc);
            b = b->m_next;
            if (b == g_tbCurBuffer)
                break;
        }
        EndPaint(hwnd, &ps);
        break;
    }
    case WM_NCHITTEST: {
        LRESULT r = DefWindowProcA(hwnd, msg, wParam, lParam);
        if (!(GetWindowLongA(hwnd, GWL_STYLE) & WS_SYSMENU) && r == HTCLOSE)  // no close box without a system menu
            r = 0;
        return r;
    }
    case WM_GETMINMAXINFO:
        if (TBWindowOnMinMax(hwnd, msg, wParam, (MINMAXINFO*)lParam))
            return 0;
        break;
    case WM_SIZE:
        if (TBWindowOnSize(hwnd, msg, wParam, lParam))
            return 0;
        break;
    case WM_SETCURSOR:
        if (g_tbDialog)
            ToolboxDefaultDialogProc(g_tbDialog, msg, wParam, lParam);
        else
            TBInputOnMessage(hwnd, msg, wParam, lParam);   // own copy: cross-jumped into the input case
        break;
    case WM_ACTIVATEAPP: {          // resume sound on activation; stop movies and sound when switched away
        for (HWND w = GetWindow(hwnd, GW_CHILD); w; w = GetWindow(w, GW_HWNDNEXT))
            SendMessageA(w, WM_ACTIVATE, wParam, lParam);
        if (wParam) {
            TBSound_Suspend((unsigned int)-1, 0);
        } else {
            TBAviStopAll();
            TBSound_Stop((unsigned int)-1);
            TBSound_Suspend((unsigned int)-1, 1);
        }
        break;
    }
    case WM_COMMAND:
        TBEditNotify(hwnd, msg, wParam, lParam);
        PBPause(wParam);            // menu/accelerator commands go to the game
        break;
    case WM_SYSCOMMAND:
        if (wParam == SC_MAXIMIZE) {
            TBWinBuffer* b = TBWinBuffer::Find(hwnd);
            GetClientRect(hwnd, &rc);
            if (b && !(b->m_flags & 0x40) && rc.right >= b->m_width && rc.bottom >= b->m_height)
                return 0;           // already shows the whole (non-stretching) buffer
        }
        break;
    case WM_VSCROLL: {
        GetClientRect(hwnd, &rc);
        switch (LOWORD(wParam)) {
        case SB_TOP:
            TBWindowScroll(hwnd, 8, 0, 0);
            break;
        case SB_BOTTOM:
            TBWindowScroll(hwnd, 8, 0, 777777);   // "past the end", clamped by TBWindowScroll
            break;
        case SB_LINEUP:
            TBWindowScroll(hwnd, 2, 0, -16);
            break;
        case SB_LINEDOWN:
            TBWindowScroll(hwnd, 2, 0, 16);
            break;
        case SB_PAGEUP:
            TBWindowScroll(hwnd, 2, 0, -rc.bottom);
            break;
        case SB_PAGEDOWN:
            TBWindowScroll(hwnd, 2, 0, rc.bottom);
            break;
        case SB_THUMBPOSITION:
        case SB_THUMBTRACK:
            TBWindowScroll(hwnd, 8, 0, HIWORD(wParam));
            break;
        }
        return 0;
    }
    case WM_HSCROLL:
        GetClientRect(hwnd, &rc);
        switch (LOWORD(wParam)) {
        case SB_LEFT:
            TBWindowScroll(hwnd, 4, 0, 0);
            return 0;
        case SB_RIGHT:
            TBWindowScroll(hwnd, 4, 777777, 0);
            return 0;
        case SB_LINELEFT:
            TBWindowScroll(hwnd, 1, -16, 0);
            return 0;
        case SB_LINERIGHT:
            TBWindowScroll(hwnd, 1, 16, 0);
            return 0;
        case SB_PAGELEFT:
            TBWindowScroll(hwnd, 1, -rc.bottom, 0);
            return 0;
        case SB_PAGERIGHT:
            TBWindowScroll(hwnd, 1, rc.bottom, 0);
            return 0;
        case SB_THUMBPOSITION:
        case SB_THUMBTRACK:
            TBWindowScroll(hwnd, 4, HIWORD(wParam), 0);
            break;
        }
        return 0;
    case WM_ENTERIDLE:
        if (!wParam && (HWND)lParam != hwnd)
            PostMessageA((HWND)lParam, msg, wParam, lParam);
        break;
    case WM_CTLCOLOREDIT: {
        LRESULT r = TBEditNotify(hwnd, msg, wParam, lParam);
        if (r)
            return r;
        break;
    }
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
    case WM_MBUTTONDBLCLK: {        // a click raises the window and realizes its palette, then falls into input
        BringWindowToTop(hwnd);
        TBWinBuffer* b = TBWinBuffer::Find(hwnd);
        if (b)
            b->RealizePalette(0);
    }
    case WM_NCMOUSEMOVE:
    case WM_NCLBUTTONUP:
    case WM_NCRBUTTONUP:
    case WM_NCMBUTTONUP:
    case WM_KEYDOWN:
    case WM_KEYUP:
    case WM_CHAR:
    case WM_SYSKEYDOWN:
    case WM_SYSKEYUP:
    case WM_SYSCHAR:
    case WM_MOUSEMOVE:
    case WM_LBUTTONUP:
    case WM_RBUTTONUP:
    case WM_MBUTTONUP:
        TBInputOnMessage(hwnd, msg, wParam, lParam);
        break;
    case WM_PALETTECHANGED:
        if ((HWND)wParam == hwnd)
            break;
    case WM_QUERYNEWPALETTE: {
        HDC dc = GetDC(hwnd);
        if (g_tbHPalette)
            SelectPalette(dc, g_tbHPalette, FALSE);
        if (RealizePalette(dc)) {
            InvalidateRect(hwnd, 0, FALSE);
            for (HWND w = GetWindow(hwnd, GW_CHILD); w; w = GetWindow(w, GW_HWNDNEXT))
                InvalidateRect(w, 0, FALSE);
        }
        ReleaseDC(hwnd, dc);
        return 1;
    }
    default:
        break;
    case TB_WM_FORWARD:             // pass on to the active Toolbox dialog/child
        if (g_tbActiveChild)
            return SendMessageA(g_tbActiveChild, TB_WM_FORWARD, wParam, lParam);
        return 0;
    case TB_WM_SCROLL:              // wParam = TBWindowScroll flags, lParam = x | y << 16
        TBWindowScroll(hwnd, wParam, LOWORD(lParam), HIWORD(lParam));
        return 0;
    case TB_WM_GETDATA:
        return lParam;
    }
    return DefWindowProcA(hwnd, msg, wParam, lParam);
}

// Child windows: draw the caption active/inactive with WM_ACTIVATE, else as the parent.
// FUNCTION: PINBALL 0x00434af0
LRESULT CALLBACK TBChildWndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    if (msg != WM_ACTIVATE)
        return TBParentWndProc(hwnd, msg, wParam, lParam);
    SendMessageA(hwnd, WM_NCACTIVATE, wParam == WA_ACTIVE, 0);
    return DefWindowProcA(hwnd, WM_ACTIVATE, wParam, lParam);
}

LRESULT CALLBACK TBStubDialogProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam);  // 0x435930
void __fastcall TBHotspotDispatch(unsigned int minGroup);                  // 0x4383c0
int __fastcall TBHotspotRedraw(unsigned int id, unsigned int group);       // 0x438730
void TBInputUpdate();                                                      // 0x4375d0 (TBInput::Update)
extern unsigned int g_tbInterfaceNextId;  // 0x48aa88
static DWORD s_idleTime;                  // 0x489b30

#define TB_WM_ENDDIALOG 0x2400      // same number as a hotspot action: a button click ends the dialog
#define TB_WM_IDLE      0x2403

// Dialog proc for TBDialogBox. The dialog's window buffer is the interface's buffer; while
// the dialog loop is idle (WM_ENTERIDLE) the Toolbox frame is run at most every 50 ms:
// input snapshot, hotspot dispatch for the dialog's interface and above, redraw, dirty-rect
// flush. Enter/Escape (without Alt) end the dialog with 1/2.
// FUNCTION: PINBALL 0x00434b50
BOOL CALLBACK ToolboxDefaultDialogProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    BOOL result = TRUE;
    RECT rc;
    POINT pt;
    PAINTSTRUCT ps;
    switch (msg) {
    case WM_DESTROY: {
        TBWinBuffer* b = TBWinBuffer::Find(hwnd);
        while (b) {
            b->SetWindow(0);
            b = TBWinBuffer::Find(hwnd);
        }
        if (g_tbActiveChild == hwnd)
            g_tbActiveChild = 0;
        HWND w = GetTopWindow(GetParent(hwnd));
        if (w) {
            BringWindowToTop(w);
            while (w) {
                b = TBWinBuffer::Find(w);
                if (b && b->m_palette) {
                    b->RealizePalette(0);
                    break;
                }
                w = GetWindow(w, GW_HWNDNEXT);
            }
        }
        break;
    }
    case WM_CLOSE:
        if (GetWindowLongA(hwnd, GWL_STYLE) & WS_SYSMENU)
            EndDialog(hwnd, wParam);
        break;
    case WM_ACTIVATE:
        g_tbActiveChild = hwnd;
        break;
    case WM_ERASEBKGND:
        if (g_tbDialogInterface)
            return TRUE;            // the buffer covers the whole client area
        break;
    case WM_PAINT: {
        HDC dc = BeginPaint(hwnd, &ps);
        TBBuffer* b = g_tbCurBuffer;
        while (b) {
            b->Paint(hwnd, dc);
            b = b->m_next;
            if (b == g_tbCurBuffer)
                break;
        }
        EndPaint(hwnd, &ps);
        result = FALSE;
        break;
    }
    case WM_SETCURSOR: {
        TBInputOnMessage(hwnd, WM_SETCURSOR, wParam, lParam);
        GetCursorPos(&pt);
        ScreenToClient(hwnd, &pt);
        UINT mouseMsg = (UINT)lParam >> 16;
        if (mouseMsg == WM_MOUSEMOVE || (short)lParam < 1)
            TBInputOnMessage(hwnd, mouseMsg, 0, MAKELONG(pt.x, pt.y));
        }
        result = FALSE;
        break;
    case WM_GETDLGCODE:
        return DLGC_WANTALLKEYS;
    case WM_SYSKEYDOWN:
        if (!(lParam & 0x20000000) && wParam == VK_RETURN) {    // bit 29: Alt held
            SendMessageA(hwnd, TB_WM_ENDDIALOG, 1, 0);
            return TRUE;
        }
        if (!(lParam & 0x20000000) && wParam == VK_ESCAPE) {
            SendMessageA(hwnd, TB_WM_ENDDIALOG, 2, 0);
            return TRUE;
        }
    case WM_NCMOUSEMOVE:
    case WM_NCLBUTTONDOWN:
    case WM_NCLBUTTONUP:
    case WM_NCLBUTTONDBLCLK:
    case WM_NCRBUTTONDOWN:
    case WM_NCRBUTTONUP:
    case WM_NCRBUTTONDBLCLK:
    case WM_NCMBUTTONDOWN:
    case WM_NCMBUTTONUP:
    case WM_NCMBUTTONDBLCLK:
    case WM_KEYDOWN:
    case WM_KEYUP:
    case WM_CHAR:
    case WM_SYSKEYUP:
    case WM_SYSCHAR:
        TBInputOnMessage(hwnd, msg, wParam, lParam);
        return FALSE;
    case WM_INITDIALOG: {
        // Subclass the dialog (old proc kept in a window property). A dialog needs at least one
        // control, so an invisible 1x1 STATIC "StubWnd" is added when the template has none.
        SetFocus(hwnd);
        LONG old = GetWindowLongA(hwnd, GWL_WNDPROC);
        ATOM atom = AddAtomA("ToolboxDefaultDialogProc");
        if (SetPropA(hwnd, MAKEINTATOM(atom), (HANDLE)old))
            SetWindowLongA(hwnd, GWL_WNDPROC, (LONG)TBStubDialogProc);
        if (!GetWindow(hwnd, GW_CHILD)) {
            HWND stub = CreateWindowExA(0, "STATIC", g_tbEmptyString, WS_CHILD, 0, 0, 1, 1, hwnd, 0,
                                        g_tbInstance, 0);
            if (SetPropA(stub, MAKEINTATOM(atom), (HANDLE)GetWindowLongA(stub, GWL_WNDPROC)))
                SetWindowLongA(stub, GWL_WNDPROC, (LONG)TBStubDialogProc);
            SetPropA(hwnd, MAKEINTATOM(AddAtomA("StubWnd")), stub);
            PostMessageA(hwnd, WM_ACTIVATE, 0, 0);
        }
        TBBuffer* buf;
        if (g_tbDialogInterface && (buf = g_tbDialogInterface->m_buffer) != 0 && buf->m_type == 2) {
            buf->SetFlags(0x10);
            ((TBWinBuffer*)buf)->SetWindow(hwnd);
            buf->Clear(0);
            // Resize around the centre so the client area matches the buffer exactly.
            GetClientRect(hwnd, &rc);
            int dw = buf->m_width - rc.right + rc.left;
            int dh = buf->m_height - rc.bottom + rc.top;
            GetWindowRect(hwnd, &rc);
            rc.left -= dw / 2;
            rc.top -= dh / 2;
            rc.right += dw - dw / 2;
            rc.bottom += dh - dh / 2;
            MoveWindow(hwnd, rc.left, rc.top, rc.right - rc.left, rc.bottom - rc.top, TRUE);
        }
        g_tbDialog = hwnd;
        return TRUE;
    }
    case WM_ENTERIDLE:
        if (wParam)
            break;
        if ((HWND)lParam != hwnd) {
            PostMessageA((HWND)lParam, msg, 0, lParam);
            break;
        }
        if (timeGetTime() >= s_idleTime) {
            s_idleTime = timeGetTime() + 50;
            TBInputUpdate();
            SendMessageA(hwnd, TB_WM_IDLE, 0, 0);
        }
        break;
    case WM_COMMAND:
    case WM_CTLCOLOREDIT:
        result = TBEditNotify(hwnd, msg, wParam, lParam);
        break;
    case WM_MOUSEMOVE:
    case WM_LBUTTONDOWN:
    case WM_LBUTTONUP:
    case WM_LBUTTONDBLCLK:
    case WM_RBUTTONDOWN:
    case WM_RBUTTONUP:
    case WM_RBUTTONDBLCLK:
    case WM_MBUTTONDOWN:
    case WM_MBUTTONUP:
    case WM_MBUTTONDBLCLK:
        TBInputOnMessage(hwnd, msg, wParam, lParam);
        result = FALSE;
        break;
    case WM_PALETTECHANGED:
        if ((HWND)wParam == hwnd)
            break;
    case WM_QUERYNEWPALETTE: {
        HDC dc = GetDC(hwnd);
        if (g_tbHPalette)
            SelectPalette(dc, g_tbHPalette, FALSE);
        if (RealizePalette(dc)) {
            InvalidateRect(hwnd, 0, FALSE);
            HWND w;
            for (w = GetWindow(hwnd, GW_CHILD); w; w = GetWindow(w, GW_HWNDNEXT))
                InvalidateRect(w, 0, FALSE);
            InvalidateRect(TBWindow::s_parent, 0, FALSE);
            for (w = GetWindow(TBWindow::s_parent, GW_CHILD); w; w = GetWindow(w, GW_HWNDNEXT))
                InvalidateRect(w, 0, FALSE);
        }
        ReleaseDC(hwnd, dc);
        break;
    }
    case TB_WM_ENDDIALOG:
        EndDialog(hwnd, wParam);
        return lParam;
    case TB_WM_IDLE: {
        TBWinBuffer* b = TBWinBuffer::Find(hwnd);
        if (b) {
            TBHotspotDispatch(g_tbDialogInterface ? g_tbDialogInterface->m_id : g_tbInterfaceNextId);
            if (IsWindowVisible(hwnd)) {
                TBHotspotRedraw(0, 0);
                if (b->m_dirty) {
                    b->m_dirty->Flush(b);
                    b->m_dirty->Clear();
                }
            }
        }
        break;
    }
    default:
        result = FALSE;
        break;
    }
    return result;
}
