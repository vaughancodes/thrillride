# Matching notes: src/toolbox/tbwindow.cpp

Moved out of the source (decompilation notes, not the original developers' comments).
Addresses: config/symbols.csv.

## TBDialogBox (PINBALL 0x00433fd0)
- address comment removed (0x00435830): `int h);                     // 0x435830`

## TBParentWndProc (PINBALL 0x00434100)
- before `LRESULT CALLBACK TBParentWndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)`: every case that ends in DefWindowProcA breaks to the one call after the switch (the compiler duplicates it per case); with per-case `return DefWindowProcA(...)` the global register choice was wrong (the original keeps msg/wParam/hwnd in ebx/ebp/edi). Scroll cases each call TBWindowScroll and break to `return 0`. WM_SETCURSOR has its own TBInputOnMessage call (not a goto to the input case): the compiler cross-jumps it into the input block after register allocation, but its lParam temp still advanced the scratch-register round-robin (compiler_rules.md wave 27 F1/F2), which fixes ACTIVATEAPP/COMMAND/SYSCOMMAND.
