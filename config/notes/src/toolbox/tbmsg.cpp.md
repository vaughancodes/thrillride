# Matching notes: src/toolbox/tbmsg.cpp

Moved out of the source (decompilation notes, not the original developers' comments).
Addresses: config/symbols.csv.

## TBStrings::Remove (PINBALL 0x004373c0)
- address comment removed (0x0048aa30): `void (*g_tbInputHook2)();               // 0x48aa30`

## TBStrings::Get (PINBALL 0x00437440)
- before `if (*s == '\\') {`: the escape letter itself is not skipped, so "\\n" gives a newline followed by 'n' (as in the original). the copy is written in both arms (tail-merged by the compiler); one shared copy after the if gives the char a single web and the registers rotate.
