#!/usr/bin/env python3
"""Recompute progress and write tools/dashboard/data.json for the dashboard page.
Only statistics, addresses and function names go in: never decompiled source or game data.
  .venv/bin/python tools/dashboard/build.py   then   tools/dashboard/publish (via Claude) or serve.sh"""
import json, sys
from pathlib import Path
HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE.parent))
import progress  # noqa: E402

TOOLCHAIN = {  # filled from Rich header analysis (tools/identify.py); refined as matching proves it
    "Pinball.exe": "MSVC 6.0 (cl 12.00.8447) C++",
    "Tbl6Main.dll": "MSVC 6.0 (cl 12.00.8168/8447)", "Tbl6A.dll": "MSVC 6.0 (cl 12.00.8168/8447)",
    "Tbl6B.dll": "MSVC 6.0 (cl 12.00.8168/8447)", "WONDLL.dll": "MSVC 6.0 RTM (WON.net SDK, third-party)",
}
d = progress.compute()
(HERE.parent.parent / "build" / "progress.json").write_text(json.dumps(d, indent=1))
progress.record_history(d)
for b in d["binaries"]:
    b["toolchain"] = TOOLCHAIN.get(b["path"])
# Pace: matched bytes per hour of wall-clock time, over the history so far.
import time as _t
h = progress.history()
pace = None
if len(h) >= 2:
    t0 = _t.mktime(_t.strptime(h[0]["t"], "%Y-%m-%d %H:%M:%S"))
    t1 = _t.mktime(_t.strptime(h[-1]["t"], "%Y-%m-%d %H:%M:%S"))
    hours = (t1 - t0) / 3600
    if hours > 0.1:
        rate = (h[-1]["match"] - h[0]["match"]) / hours
        left = d["overall"]["total"]["bytes"] - d["overall"]["match"]["bytes"]
        pace = {"bytes_per_hour": round(rate), "hours_left": round(left / rate, 1) if rate else None,
                "since": h[0]["t"]}
d["pace"] = pace
(HERE / "data.json").write_text(json.dumps({"progress": d, "history": progress.history()}, separators=(",", ":")))
print(f"data.json: {d['overall']['pct_match']:.2f}% matching, phase {d['phase']}")
