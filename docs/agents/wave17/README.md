# Wave 17 (targeted leads from wave 16; 4 decomp agents + 1 tools agent)

Read docs/agents/BRIEF.md (all rules; incl. all "Wave 14/15/16 idioms"), then your section. Own only
your files. Budget ~25 min / ~60 tool calls. Permuter max 60 s --jobs 2. Scratch copies of a src
file need THRILLRIDE_FLAGS set to that folder's flags from config/flags.json (toolbox* = no /GX).
If the usage guard pauses you, stop with files at a verified state. End: verify owned files vs HEAD
(git show HEAD:path), no match lost / no score below HEAD. Report matches, score changes, files.

## A  DrawCircle (pbmap)          files: src/pinball/pbmap.cpp (+ a local rect struct inside it if needed)
PINBALL 0x42f1e0 PBMap::DrawCircle 0.911. Wave 16 lead (docs/agents/pbcore.md "Wave 16 (physics)"):
`int x=(int)s0.x; int y=(int)s0.y; int rr=(int)*radius; TBRect r(x,y,rr,rr);` reproduces the whole
tail register map but TBRect's dtor adds an EH frame. Find the rect type pbmap.cpp really used: a
rect with that 4-int ctor and NO dtor (check which rect classes/ctors exist in include/, the
original's other callers of the same drawing call, and whether a ctor-only struct gets the same code).

## B  AddSystemColors + operator== (tbpalette)   files: src/toolbox/tbpalette.cpp
PINBALL 0x43a0d0 (0.874): with `start` declared before GetPaletteEntries every instruction lines up;
only {start,shadow} vs highlight stack slots are swapped (docs/agents/toolbox1.md Wave 16). Slot
order follows reference counts (BRIEF wave 14 idiom 1) – add/remove references to change it.
PINBALL 0x43a070 operator== (equiv 0.986): latch increment order; not yet permuted – run it.

## C  ~EffectSequence + SlideEffect::Step + FillRect (draw)   files: src/pinball/pbfx.cpp, src/pinball/tbbuffer_draw.cpp, include/pinball/pbscore.h (ListIter ctor only; rebuild every file that includes it and verify none regress)
Leads in docs/agents/pbdraw.md "Wave 16 (draw)": ListIter ctor is ~EffectSequence's lever; the
"no temp for a reused difference" lever on SlideEffect::Step (`int d = next - mid`) and FillRect's
clip block (`w += x - e.left`), each followed by a zero-init order sweep.

## D  Fn1000c8f0 + UpdateLamps (tables)   files: src/tbl6main/part2.cpp, src/tbl6a/tbl6a.cpp
TBL6MAIN 0x1000c8f0 (0.929): the case 7..11 else-arm must not END with the v18438 store (the
unfaithful `v18438[i]=fr; fr=0;` gives 0.936). Find a faithful form (docs/agents/tbl6main2.md Wave 16).
TBL6A 0x10002240 UpdateLamps (0.990): latch keeps rects ptr in esi where original uses ecx
(docs/agents/tbl6ab.md Wave 16); try the struct-array view (lamp/want/tick at -8/0/+8).
