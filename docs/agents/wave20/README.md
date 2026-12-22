# Wave 20: compiler-behaviour investigations (3 agents)

Goal: instead of rewording one function at a time, find out WHAT in the source makes MSVC 6 (c2.dll
12.00.8447, tools/compilers/toolchains/msvc-6.00-8447) choose a given layout / register / schedule, using
small standalone test files, then apply the rule to every function in your category.

Read CLAUDE.md, docs/agents/BRIEF.md (rules, all idioms incl. Wave 19, Tools wave 17/18), then your
section. Budget ~45 min / ~90 tool calls. Work in scratchpad/w20_<cat>/ with tiny .cpp test cases
compiled by the real toolchain (wibo ../thug2/tools/wibo; flags as in config/flags.json; disassemble with
llvm-objdump or tools/udiff.py). Bisect: start from a reduced copy of a real stuck function, shrink it
while the odd choice persists, then vary one thing at a time until you know the trigger. Write the
findings as rules with minimal examples to docs/agents/compiler_rules.md (create; append your section).
Then apply them to your category's functions in src/ (owned files below) – behaviour-identical only,
`// DECOMP:` on stand-ins, verify owned files vs HEAD at the end (no match lost, no score below HEAD).
No git stash/checkout/reset/restore, no commits. If a fix needs a shared header, test that every file
including it still verifies, or leave a patch in scratchpad + say so.

## A: Vec3 copy vs x87 scheduling     owned: src/pinball/pb3d.cpp, pbgrid.cpp, pbmap.cpp, pbphys.cpp, pbflip.cpp
Functions: camera SetPos/SetTarget/Zoom (pb3d), PointInPolygon 0x403820, ClosestPoints 0x406c80,
PBCollision::Resolve, PBMap::DrawCircle 0x42f1e0. One integer mov of a Vec3 copy sits one x87
instruction earlier/later than the original (often vs an fsubp). Ruled out: c2 8168/8447/8799/8966,
/G3–/G5 /Gs /Ox, a Vec3::operator= (much worse), many rewordings (see BRIEF Wave 16–19 physics).
Ideas: how MSVC's scheduler orders an integer struct copy against pending x87 ops — struct size/
alignment, copy through int temps vs struct assignment, aggregate vs member-wise, the order the copy's
source fields were last written, `const Vec3&` vs value params, inline-function boundaries (the copy
inside vs outside an inline helper), volatile-free barriers like a call.

## B: block layout & loop strength-reduction base     owned: src/tbl6main/part1.cpp, part2.cpp, src/tbl6a/tbl6a.cpp, src/pinball/pbinit.cpp, src/pinball/pbwon.cpp (PBPlunger_Update lives in src/pinball/pbinetscore.cpp, owned by C: for it, leave a tested patch in scratchpad and report it)
Functions: MysteryAward 0x10003620 (blocks before vs after the shared loop), Fn1000c8f0 (loop pointer
based on v18428 not v18438), SetTableMusic 0x427fd0 (exit block mid-function), PBPlunger_Update 0x42b300
(inline vs out-of-line test), UpdateLamps 0x10002240 (latch increment order / reload rotation),
Fn10007cd0 (early idx load), Exchange 0x430550 (late `size = 4` store kept in memory).
Ideas: how MSVC orders basic blocks (source order of if/else/switch arms, which successor falls
through, loop rotation, return duplication); how it picks the base array for strength reduction (count
of real loads/stores per array in the loop, first/last reference, array address order, element size);
what keeps a local in memory vs a register (address taken, number of references, live across calls).

## C: register rotation / allocation     owned: src/toolbox/*.cpp, src/toolbox2/*.cpp, src/pinball/pbint*.cpp, src/pinball/pbinetscore.cpp, src/supt/crypt.cpp
Functions: TBStrings::Get 0x437440, TBVolume::Hash 0x432450, TBParentWndProc 0x434100, TBIPushButton ctor
0x440500 (this/&m_push esi<->edi), CreditsScroll 0x408600 (ebx/edi), GenericProc 0x409d20 (case 102
eax/ecx), NewAccountDialog 0x42a680, ReadPacked 0x457f30, DrawItem 0x4535b0 (-1 kept in ebx), and others
whose notes say "register rotation". Ideas: MSVC's register allocation order (eax/ecx/edx temps, then
ebx/esi/edi/ebp by ... what? first use? use count? loop weight? declaration order?). Build a tiny test
that reproduces an esi<->edi swap and find the rule (reference counts incl. merged stores, loop-weighted
counts, order of first definition, parameters vs locals, this pointer treatment, live ranges spanning
calls). Wave 14–19 idioms show reference counts matter; make it precise.
