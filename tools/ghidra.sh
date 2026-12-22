#!/usr/bin/env bash
# Import a PE from orig/ into the headless Ghidra project, run auto-analysis, and export
# its function list to config/functions/<name>.csv (consumed by tools/progress.py).
#   tools/ghidra.sh orig/Thrillride.exe [--reanalyze]
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
GHIDRA="${THRILLRIDE_GHIDRA_HOME:-$(ls -d "$HOME"/tools/ghidra/ghidra_*_PUBLIC | sort | tail -1)}"
BIN="$(realpath "$1")"; NAME="$(basename "$BIN")"
mkdir -p "$ROOT/ghidra" "$ROOT/config/functions"
OUT="$ROOT/config/functions/${NAME%.*}.csv"
if [[ "${2:-}" == "--reanalyze" ]] || ! ls "$ROOT/ghidra/thrillride.rep" >/dev/null 2>&1 || \
   ! grep -rqs "$NAME" "$ROOT/ghidra/thrillride.rep" ; then
  "$GHIDRA/support/analyzeHeadless" "$ROOT/ghidra" thrillride -import "$BIN" -overwrite \
     -scriptPath "$ROOT/tools/ghidra_scripts" -postScript ExportFunctions.java "$OUT" \
     >"$ROOT/ghidra/import_${NAME%.*}.log" 2>&1
else
  "$GHIDRA/support/analyzeHeadless" "$ROOT/ghidra" thrillride -process "$NAME" -noanalysis \
     -scriptPath "$ROOT/tools/ghidra_scripts" -postScript ExportFunctions.java "$OUT" \
     >"$ROOT/ghidra/export_${NAME%.*}.log" 2>&1
fi
echo "$(($(wc -l <"$OUT") - 1)) functions -> ${OUT#$ROOT/}"
