# 3D Ultra Pinball: Thrillride — matching decompilation

A C++ reconstruction of *3D Ultra Pinball: Thrillride* (Sierra / Dynamix, 2000, Windows) that rebuilds the
retail binaries **byte for byte** with the original compiler.

**No game data, binaries or Microsoft tools are in this repository.** You need your own copy of the game.

## Status

| | functions | share |
|---|---|---|
| Byte-identical (matching) | 2,095 of 2,113 | 99.1% by count, 96.7% by code size |
| Matching or proven equivalent | 2,105 of 2,113 | 99.6% by count |

Covered binaries: `Pinball.exe` (game + the TOOLBOX engine), `Tbl6Main.dll` (the Thrillride table),
`Tbl6A.dll` / `Tbl6B.dll` (the Rapids and Virtual sub-tables). `WONDLL.dll` (the defunct WON online service) is
out of scope.

Ten functions are equivalent but not yet byte-identical; nine of those are flagged `equiv-checked` in
`config/symbols.csv` (same instructions, independently reordered by a compiler build difference). The remaining ones are documented in
`docs/agents/compiler_rules.md`.

## Layout

| path | what |
|---|---|
| `src/<unit>/*.cpp`, `include/` | the decompiled source, one unit per original module |
| `config/` | binary identification, function lists, address → unit segments, `symbols.csv` (every name → address) |
| `config/notes/` | decompilation notes per source file (why a function has the shape it has) |
| `tools/` | `verify.py` (build + compare per function), `progress.py`, `edgegrid.py`, permuter, Ghidra helpers, dashboard |
| `docs/agents/` | notes on MSVC 6 code generation learned while matching (`compiler_rules.md`, `BRIEF.md`) |

The source carries no addresses or tooling comments: `config/symbols.csv` maps each function (by its MSVC
decorated symbol in the compiled `.obj`), global, class static, function declaration and vtable to its module
and address, with the function's status (`match`/`equiv`/`wip`). For example:

```
module,address,kind,name,file,symbol,status,size,flags,note
PINBALL,0x00401000,function,PBTable::Load,src/pinball/pb3d.cpp,?Load@PBTable@@QAE_NPBD_N@Z,match,1341,,
```

Module names: `PINBALL`, `TBL6MAIN`, `TBL6A`, `TBL6B`. Functions in one `.cpp` stay in original address order
(`tools/sym.py check`). `tools/sym.py add <file> <Name> <0xADDR>` registers a new function.

## Building and verifying

Requirements (not included):

- the game disc image (`Thrillride.iso`, sha1 `30a65499d4353f16d7ef9f8adf8ef4c77feaf10a`), extracted to `orig/disc/`
  with the target binaries copied to `orig/game/` (`tools/identify.py` writes `config/binaries.json`);
- Microsoft Visual C++ 6.0 with the game's own compiler build, `cl` 12.00.8447 (`c2.dll` 12.00.8447), placed in
  `tools/compilers/toolchains/msvc-6.00-8447`;
- [wibo](https://github.com/decompals/wibo) to run `cl.exe` on Linux;
- Python 3 with the packages the tools import (a `.venv` in the repo root is assumed).

Flags: `/nologo /c /O2 /GX /W3 /MT` (TOOLBOX units: `/nologo /c /O2 /W3 /MT /DWIN32 /D_WINDOWS`, see `config/flags.json`).

```sh
.venv/bin/python tools/verify.py src/pinball/pb3d.cpp   # per-function match / equiv / wip with a score
.venv/bin/python tools/progress.py                      # overall progress
```

Ghidra is used for the starting pseudocode (`tools/ghidra.sh`, `tools/ghidra_decompile.sh`); the Ghidra project and
its output are not part of the repository.

## Legal

This project contains no original game code, data, art, audio or tools: only source written to reproduce the
behaviour and compiled output of the original, and tooling around it. *3D Ultra Pinball: Thrillride* and its
assets are the property of their respective owners. You must own the game to build or play anything here.
