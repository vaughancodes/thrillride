#!/usr/bin/env bash
# Export Ghidra C pseudocode for every game function: build/ghidra_c/<Binary>/<addr>.c
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
GHIDRA="${THRILLRIDE_GHIDRA_HOME:-$(ls -d "$HOME"/tools/ghidra/ghidra_*_PUBLIC | sort | tail -1)}"
for B in "$@"; do
  EXT=dll; [[ $B == Pinball ]] && EXT=exe
  "$GHIDRA/support/analyzeHeadless" "$ROOT/ghidra" thrillride -process "$B.$EXT" -noanalysis -readOnly \
    -scriptPath "$ROOT/tools/ghidra_scripts" -postScript DecompileFunctions.java \
    "$ROOT/build/ghidra_c/$B.list" "$ROOT/build/ghidra_c/$B" >"$ROOT/ghidra/decompile_$B.log" 2>&1
  echo "$B: $(ls "$ROOT/build/ghidra_c/$B" | wc -l) files"
done
