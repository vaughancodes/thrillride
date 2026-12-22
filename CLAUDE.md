# 3D Ultra Pinball: Thrillride — matching decomp (PC, 2000)

Goal: C++ source that rebuilds the retail binaries byte-for-byte with the original toolchain.

## Layout
- `orig/Thrillride.iso` (sha1 30a65499…), extracted to `orig/disc/`; targets copied to `orig/game/`. Never modify.
- `config/binaries.json` (tools/identify.py), `config/functions/<Bin>.csv` (tools/ghidra.sh),
  `config/segments.json` (address range -> unit + kind game/middleware/library).
- `src/<unit>/*.cpp`, `include/` — the decomp. `build/` — generated (obj, verify.json, progress.json, ghidra_c/).
- `ghidra/thrillride.gpr` — headless Ghidra project with all 5 binaries analysed.
- `tools/dashboard/` — index.html + data.json; artifact slug 352d36e7-b4c6-4acd-bc0a-dab041086520.

## Toolchain (from Rich headers)
Game C++: MSVC 6.0 `cl` 12.00.8447, linker 6.00.8447; static CRT built with 12.00.8168 (VC6 RTM).
Run cl.exe under `wibo` (../thug2/tools/wibo). Default compiler: `tools/compilers/toolchains/msvc-6.00-8447`
(the game's own: c2.dll 12.00.8447). Fallback/compare: `tools/compilers/MSVC600/VC98` (SP6) and the other
toolchains via $THRILLRIDE_MSVC.
Original source paths: `D:\PB\GAME\Source\pb*.cpp`, `...\SOURCE\Supt\{Crypt,ResOpen}.cpp`.

## Annotating functions (reccmp style; progress.py + verify.py read these)
    // FUNCTION: PINBALL 0x00401000
    // STATUS: WIP
    void PB3D::Load(...) { ... }
Module names: PINBALL, TBL6MAIN, TBL6A, TBL6B, WONDLL (binary name upper-cased; TOOLBOX functions
live in Pinball.exe so they use PINBALL). Functions in one .cpp must be in original address order.

## Rules for agents
Never run git stash/checkout/reset/restore: agents share one worktree. Baselines via `git show HEAD:path`.

## Workflow
1. `tools/ghidra_decompile.sh <Bin>` -> build/ghidra_c/<Bin>/<addr>.c pseudocode to start from.
2. Write C++ in src/, annotate, `.venv/bin/python tools/verify.py src/x.cpp` until `match`.
3. `.venv/bin/python tools/dashboard/build.py` then republish data.json to the artifact
   (publish_files, slug above, patch mode, only data.json).

Never publish decompiled source, pseudocode or game data in the dashboard: statistics and names only.
