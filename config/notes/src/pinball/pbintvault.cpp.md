# Matching notes: src/pinball/pbintvault.cpp

Moved out of the source (decompilation notes, not the original developers' comments).
Addresses: config/symbols.csv.

## VaultProc (PINBALL 0x00411f80)
- address comment removed (0x004330c0, 0x004330e0): `#include "toolbox/tbstring.h"   // TBMemAlloc (0x004330c0, flags&1 = zeroed), TBMemFree (0x004330e0)`

## DetectBitDepth (PINBALL 0x00412550)
- before `double speed = 0.0;`: the original keeps 0.0 in the slot and reloads it on the !p path (fld at the join); a plain read lets the compiler fold that test away, so the !p arm of the compare reads the slot through a volatile lvalue (stand-in; the p arm stays in st0).

## DrawRectText (PINBALL 0x00413de0)
- at `int x;`: unset for other align values, as in the original

## UpdateWhole
- address comment removed (0x00408f80): `// Same as TBBuffer::UpdateAll (0x00408f80), inlined here.`

## PlayAmbient (PINBALL 0x00415100)
- address comment removed (0x0048940c): `#include "pinball/pbtabledesc.h"   // TableDesc* g_tableDLL (0x0048940c)`
