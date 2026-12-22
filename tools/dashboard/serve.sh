#!/usr/bin/env bash
# Local dashboard on http://<host>:8486 (rebuild data.json first).
cd "$(dirname "$0")" && ../../.venv/bin/python build.py && exec python3 -m http.server "${PORT:-8486}" --bind 0.0.0.0
