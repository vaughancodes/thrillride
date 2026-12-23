// TBWindow: the application's main/child windows. All static (no vtable); fastcall.
#ifndef TOOLBOX_TBWINDOW_H
#define TOOLBOX_TBWINDOW_H

#include <windows.h>

class TBWindow {
public:
    // Single-instance check: activates an existing window of the class, returns TRUE if one
    // was found (or the mutex wait timed out).
    static BOOL __fastcall IsAlreadyRunning(const char* className);
    static HWND __fastcall CreateParent(const char* title, WNDPROC proc, DWORD style,
                                        int x, int y, int w, int h);
    static HWND __fastcall CreateChild(const char* title, WNDPROC proc, DWORD style,
                                       int x, int y, int w, int h);
    static const char* s_className;  // one-shot class name override
    static HWND s_parent;
    static int s_showCmd;
    static HCURSOR s_cursor;
    static HBRUSH s_background;
    static HACCEL s_accel;
    static const char* s_menuName;   // = "ProgramMenu"
    static const char* s_accelName;  // = "ProgramMenu"
    static const char* s_iconName;   // = "ApplicationIcon"
    static const char* s_childIconName; // = "ChildIcon"
    static UINT s_classStyle;        // = 0x1008
    static BOOL s_mustRegister;      // = 1
};

#define TB_CENTER (-7777)  // x/y value meaning "center on screen"

LRESULT CALLBACK TBParentWndProc(HWND, UINT, WPARAM, LPARAM);

#endif
