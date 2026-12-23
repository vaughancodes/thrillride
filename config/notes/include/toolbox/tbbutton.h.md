# Matching notes: include/toolbox/tbbutton.h

Moved out of the source (decompilation notes, not the original developers' comments).
Addresses: config/symbols.csv.

## (file scope)
- before `#ifndef TOOLBOX_TBBUTTON_H`: owned by toolbox1 (fork F3). Member names are stable: add, don't rename.
- before `#ifndef TBRECT_DEFINED`: kept as two declarations because MSVC's codegen in tbmsg.cpp / tbeditbtn.cpp moves when the game one's extra inline members (4-int ctor, Contains) are visible.
- before `struct TBIPushState {`: no ctor here: a memset ctor runs before the vptr store; the original stores the vptr first.
- address comment removed (0x00438380): `// Hotspot manager (list/find/flags, 0x438080-0x438380) is in the message-loop range; its`
- address comment removed (0x00431620): `class TBAnim;        // animation (0x431620..)`
- address comment removed (0x004668c4): `// vtable 0x4668c4, size 0x50. Base TBRect at +4.`
- address comment removed (0x00424ef0): `virtual void Draw() {}                                   // 0  (folded 0x424ef0)`
- address comment removed (0x00455270): `virtual int OnFocus(int how) { return 0; }               // 3  (folded 0x455270)`
- address comment removed (0x00467810): `// vtable 0x467810, size 0x84`
- address comment removed (0x00440600): `virtual ~TBIButton() {}                                  // 4  0x440600 (??_G)`
- address comment removed (0x00440440): `virtual void Enable(int on) {}                           // 8  (folded 0x440440; TBIScrollBar: Enable)`
- address comment removed (0x00455270): `virtual int GetInfo(int info) { return 0; }              // 9  (folded 0x455270; TBIScrollBar: GetInfo)`
- address comment removed (0x00467790): `// vtable 0x467790 (no overrides): type 0 / unknown types`
- address comment removed (0x00467964): `// vtable 0x467964, size 0x90 (types 1,2,3,5,6,7,0xc)`
- address comment removed (0x00438380): `// Hotspot manager (0x438080-0x438380, message-loop range)`
- address comment removed (0x00438a20): `TBHotspotEventFn ev, TBHotspotActionFn act); // 0x438a20`
