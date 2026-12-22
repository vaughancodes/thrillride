// TBWindow: the application's main/child windows. All static (no vtable); fastcall.
#ifndef TOOLBOX_TBWINDOW_H
#define TOOLBOX_TBWINDOW_H

#include <windows.h>

class TBWindow {
public:
    // Single-instance check: activates an existing window of the class, returns TRUE if one
    // was found (or the mutex wait timed out).
    static BOOL __fastcall IsAlreadyRunning(const char* className);   // 0x4339b0
    static HWND __fastcall CreateParent(const char* title, WNDPROC proc, DWORD style,
                                        int x, int y, int w, int h);  // 0x433a50
    static HWND __fastcall CreateChild(const char* title, WNDPROC proc, DWORD style,
                                       int x, int y, int w, int h);   // 0x433d90
    static const char* s_className;  // 0x489b2c (one-shot class name override)
    static HWND s_parent;            // 0x489b28
    static int s_showCmd;            // 0x489b44
    static HCURSOR s_cursor;         // 0x489b3c
    static HBRUSH s_background;      // 0x489b08
    static HACCEL s_accel;           // 0x489b14
    static const char* s_menuName;   // 0x4734fc = "ProgramMenu"
    static const char* s_accelName;  // 0x473500 = "ProgramMenu"
    static const char* s_iconName;   // 0x473504 = "ApplicationIcon"
    static const char* s_childIconName; // 0x473508 = "ChildIcon"
    static UINT s_classStyle;        // 0x47350c = 0x1008
    static BOOL s_mustRegister;      // 0x473510 = 1
};

#define TB_CENTER (-7777)  // x/y value meaning "center on screen"

LRESULT CALLBACK TBParentWndProc(HWND, UINT, WPARAM, LPARAM);  // 0x434100

#endif
