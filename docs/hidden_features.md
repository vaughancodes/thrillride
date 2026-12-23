# Hidden and unreachable features — 3D Ultra Pinball: Thrillride

How sure each finding is: **high** = read in matched or near-matched source and checked against the
Ghidra cross-references in `build/ghidra_c/`; **medium** = the code path is clear but nobody has
run it; **low** = inferred.
The typed cheat codes are already covered in `tools/dashboard/cheats.html`. They are only
mentioned here where this research adds something new.

Settings registry key: `HKLM\Software\Sierra On-Line\3D Ultra Pinball ThrillRide\Settings`. On
Vista and later without admin rights, Windows redirects it to
`HKCU\Software\Classes\VirtualStore\MACHINE\...`.

## Reachable secrets

### Idle attract-mode demo game
- **Trigger:** leave the main menu for 55 s without moving the mouse.
- **Effect:** a game starts in auto-play (the same mode as the `GO` cheat). The New Game screen
  presses PLAY by itself after 5 s if the mouse still hasn't moved. Message boxes close
  themselves after 5 s. "Play again?" is skipped. Pressing a flipper key, or moving the mouse on
  New Game, hands control back.
- **Source:** `src/pinball/pbintmain.cpp:105-116` (MainMenu, idle timer `g_demoTime`, sets
  `g_demoMode`); `src/pinball/pbintnewgame.cpp:112-122` (auto-PLAY);
  `src/pinball/pbintentry.cpp:400,527-530` (box timeout);
  `src/pinball/pbinit.cpp:594` (play-again skipped); `src/pinball/pbtimer.cpp:341,808-830`
  (fake inputs, 0x00429a10).
- **Confidence:** high. A global that is never set (`g_noAttract`, 0x0046f69b) would turn it off;
  see the debug switches below.

### Custom Message goes into the main-menu marquee
- **Trigger:** Advanced Prefs → "Custom Message" (registry `Attract Message`, up to 0x27 chars).
- **Effect:** the text is put first in the scrolling main-menu marquee, before one of ten random
  greetings (text ids 12001-12010 in MARQUEE.TBT) and the high-score and filler lines.
- **Source:** `src/pinball/pbintmain.cpp:309-319` (BuildMainMarquee 0x0040e040).
  **Naming bug in the decomp:** the global it reads is declared there as
  `extern char g_loginName[]; // 0x0047b671`. 0x0047b671 is really `g_prefs.attractMsg`
  (0x0047b610+0x61). The real `g_loginName` is at 0x0047b770 (`include/pinball/pbint_vault.h:18`).
  The WON login name is never shown in the marquee.
- **Confidence:** high.

### Which cheats block high scores, and which don't
- Codes that return 3 set `g_cheated`/`g_noHighScores` (`src/pinball/pbsupt.cpp:491-495`), and
  `CheckHighScore` then refuses every record for that game
  (`src/pinball/pbintentry.cpp:745-756`, 0x0040a8b0). That covers every main-table ride, mode
  and award code, and the Tbl6A/Tbl6B codes.
- Codes that return 2 do **not** block records: `GO`, `ASSERT1-3`, `MOO`, `GOTMILK` and `FWERK`
  (`src/tbl6main/part1.cpp:2163-2200`; `src/pinball/pbsupt.cpp:527-556`). So the cow, the
  chocolate-milk waterfall and the extra fireworks are purely cosmetic and leave the game legal.
- A game loaded from a save file also never records high scores: the loader sets `g_noHighScores`
  (`src/pinball/pbsave.cpp:178`).
- **Confidence:** high.

### Auto-play games can probably enter the high-score table
- **Trigger:** type `!GO` (or let the idle demo run) and let the game run to game over.
- **Effect:** nothing in `CheckHighScore` checks `g_demoMode`. Its "You got a high score!" boxes go
  through GenericInterface, which closes itself in auto-play. A record therefore looks likely to
  be saved under the current player name. Only the high-score screen afterwards is skipped
  (`src/pinball/pbtimer.cpp:238-241`).
- **Confidence:** medium. The call site of `CheckHighScore` was not traced and this was not tested.

### F1 and Pause keys during play
- F1 opens the ReadMe/help pause (message 40128). P and Pause both toggle pause.
- **Source:** `src/pinball/pbintvault.cpp:1248-1268` (HandleGameKey 0x00415070).
- **Confidence:** high. These are not secret, but the manual barely mentions them.

## Hidden settings (registry / Pinball.ini)

Two passes were made over every key that LoadSettings (0x00412640) reads:
- which ones have a Preferences/Advanced item (`src/pinball/pbintprefs.cpp:276-450`, items
  16004-16026);
- who reads each value: the host reads `g_prefs` (0x0047b610); the table DLLs read the
  copy at 0x0047c05c through `PBApi_GetSettings` (`src/pinball/pbtblapi.cpp:111`), which Tbl6Main
  keeps in `g_ts.options`.

| Key | In the UI? | Who uses it / effect | Confidence |
|---|---|---|---|
| **Logic Divisor** (default 11, min 2) | **No** | Game speed. PBPlayGame runs one logic and physics step for every `Logic Divisor` ms of real time (at most 5 a frame). Smaller values make the ball and table run faster, larger values give slow motion. Table timers seem to run on wall-clock time, so the timing balance changes too. `src/pinball/pbtimer.cpp:354` (0x00428f00, global 0x0047b76c), `src/pinball/pbintvault.cpp:302-305`. **Best hidden setting.** | high (code); effect on timers: medium |
| **Novice Mode Time** (default 0) | **No** | Loaded and saved (`pbintvault.cpp:268,349`, `g_prefs+0x58` = 0x0047b668), but no code in the exe or any table DLL reads it. Its label string "Novice Mode Time" is still in the Advanced Prefs label pool, between "Mode Difficulty" and "Multiplayer Timer Limit" (file offset 0x6fdb4, VA 0x0046fdb4), and nothing references it. This is a **cut Advanced Prefs option**, probably a beginner-friendly timer. Setting it has no effect. | high |
| **DefaultTable** | No | Copied into `g_defaultTable` (0x0047ba54). Nothing else reads it, and it is never saved. The table is always the built-in `TBL6MAIN`; see `$USE_DIALOG$` below. Dead. | high |
| **PBDEFAULTTST** | No | `LoadSettings(true)` would read from `HKCU\Software\Dynamix\PBDEFAULTTST` (TBRegistry's default root, `src/toolbox/tbreg.cpp:53-56`). Both callers pass `false` (`pbinit.cpp:122`, `pbintvault.cpp:402`). A developer test-defaults key. Unreachable. | high |
| LoginName / Password | Through the WON login dialog | Used for the WON internet high-score login (`src/pinball/pbinetscore.cpp:61-79`). The password is stored **in plain text** in the registry. The WON servers are gone. | high |
| Tournament Play | Yes (16014) | `g_gameSettings+0x34` = `g_gameTournament`. In multiplayer, each player gets their own 16 seeded RNG streams, so every player sees the same random sequence (`src/pinball/pbtblapi.cpp:140-149`). | high |
| Attract Message | Yes (16012, "Custom Message") | Shown in the marquee (see above). | high |
| Euro Format | Yes (16013) | Score number format. | high |
| Difficulty Mode | Yes (16022, 0-4) | Index into about 15 per-difficulty threshold tables in Tbl6Main (`src/tbl6main/part2.cpp:11,85,224,...`), and the Tbl6A cars to win / Tbl6B shots to win (`kDiffCars`, `kDiffHits`). **Not bounds-checked:** registry values above 4 or below 0 read the neighbouring data as thresholds. On Tbl6B, difficulty 4 (`9999`) means only reaching the station wins. | high |
| Multiball Frequency | Yes (16021) | Tbl6Main lock limits. Bounds-checked (`part1.cpp:1314`, `part2.cpp:797,983`). | high |
| Extra Ball Percent | Yes (16018: Default/15-40) | Percent chance that an orbit or ramp ladder step gives an extra ball instead of points (`part1.cpp:225-232`). The registry accepts any value: **100 always gives the extra ball**, 0 never does. | high |
| Ball Saves / Ball Save Time | Yes (16016/16017) | Drain handler and ball-save timer (`part1.cpp:1134-1145`, `options[0x10]`). The registry accepts values beyond the UI's 5 saves and 30 s. | high |
| Kickback Setting / Memory | Yes (16019/16020) | Gate and outlane lamp behaviour (`part1.cpp:687-700,796-802,1947`). | high |
| Number of Balls | Yes (1-10) | The registry accepts up to **16** (`pbintvault.cpp:246-248` clamps only above 16). | high |
| DetailLevel | Graphics detail | Also read by Tbl6Main as `options[0x14c/4]`: at 25, 50 and 75 or more it spawns more decorative objects, at 50 or more extra effects, and above 89 more again (`part1.cpp:520-545,1632,2787`). Ambient sounds need 50 or more (`pbintvault.cpp:1286`). | high |
| Bit Depth / Audio Depth | Graphics/Sound Quality | -1 = auto-detect with a memset benchmark (`pbintvault.cpp:190-211`). Holding Shift at start-up forces 8-bit. | high |
| Use Shift Keys, Gamepad, C1-C4, key codes, Player1-4Name | Yes (key config / new-game screen) | Nothing hidden. | high |
| Pinball.ini `[WONNET] DIRSERVER` / `PUBLICKEY` | No (ini file) | WON directory servers and key file. You could point these at a revived server. `[GENERAL]` is empty and nothing reads it. | high |

## Unreachable or debug-only

### Leftover command-line switches (the parser was removed)
`PBInit` still rewrites `/x` arguments to `-x` (`src/pinball/pbinit.cpp:123-126`), but nothing
reads `g_argv` (0x004900ac) after that. The only other references are CRT start-up. A block of
flags in initialised .data at **0x0046f690-0x0046f69e** looks like the old switch targets. Each
one is zero in the file and only ever read:

| Address | Name in decomp | What it would do if set |
|---|---|---|
| 0x0046f690 | `g_tableArg` | Points at the shared empty string 0x00477f68, so the table is always `TBL6MAIN`. If it held `"$USE_DIALOG$"`, starting a game would open a "Pinball Tables (*.dll)" file dialog and load **any table DLL** (`src/pinball/pbsave.cpp:56-66,253-262`, PBTableFileDialog 0x00426360). A developer table loader, dead in retail. |
| 0x0046f69a | `g_noInput` | Skip DirectInput set-up (`pbinit.cpp:138`). |
| 0x0046f69b | `g_noAttract` | Turn off the idle attract demo (`pbintmain.cpp:108`). |
| 0x0046f69c | `g_lightsDisabled` | Never draw playfield lamps (`src/pinball/pblight.cpp:36,44`). |
| 0x0046f69e | `g_disableMMX` | Force the non-MMX blenders (`src/pinball/pbblend.cpp:131,243`). |

Confidence: high that these are never written. That they came from command-line switches is an
inference (medium), but the layout and the `/`→`-` rewrite point that way.

### Developer wireframe map (PBMap)
Already known: `m_enabled` is never set. Nothing new to add.

### ASSERT1-3
Already documented: they trigger PBError and PBAssert test dialogs. The text strings are
"This is PBError() Non Fatal/Fatal", "ReleaseBuildError() Non Fatal/Fatal" and
"General Assert error!" (`src/pinball/pbsupt.cpp:535-556`). They return 2, so they don't block
high scores; but the fatal ones quit the game anyway.

### Cut "Novice Mode Time" preference
See the table above. The label survives, but there is no menu item and no code reads the value.

### Leftover diagnostic strings in Pinball.exe
None of these appear in normal play:
- "Invalid version for 3dtable file!"
- "Logic revision number doesn't match 3DTable, recompile dll!"
- "Failed to find 'common' bitmap table!"
- "TBBuffer::Draw(Bitmap) : Drawing to 16 bit buffer with a 8 bit bitmap that has no remap table."
- "SetClipRect, rect bigger than buffer size…"
- "Invalid Animation Id in ScoreBoardContainer::GetAnimationFlags"
- "Slide effect can only handle %d letters"

They are developer error paths for bad data or a mismatched table DLL. A modder could trigger
them with an edited DLL or data, but a player can't. WONDLL.dll keeps its build paths
(`C:\Dynamix\Pb\Libs\WonnetDLL\...`). Confidence: high that they are error-only. Not every
xref was checked.

## Dead ends checked
- **Date and time easter eggs:** none. No binary imports GetLocalTime, GetSystemTime, `time` or
  `localtime` (import strings checked in Pinball.exe and Tbl6*.dll). Only `timeGetTime` (RNG
  seeds, timers) and `GetMessageTime` are used. WONDLL's `%m/%d/%Y` is network logging.
- **Name-based behaviour:** none found. Player names and LoginName are only shown or sent to
  WON. No code compares names (GetUserName and GetComputerName are not imported either).
- **Hidden key handlers:** the only in-game keys are P, Pause, F1, Esc (end-game menu,
  `pbtimer.cpp:347`), `!`+code+Enter (cheats), and the configured flipper, nudge and plunger
  keys. Arrows, Shift and Ctrl in the credits are already known. List-box Home, End, PgUp and
  PgDn are ordinary UI. No F2-F12 handlers.
- **Player-record "show cheats" byte:** the Tbl6Main cheat handler gates some confirmation
  messages on `GetPlayer14()[0x58]` (`part1.cpp:2168`). That byte is really the host's "hold
  multiplier" flag (`src/pinball/pbsupt.cpp:261-300`, set and cleared through the table API).
  It is not a secret option.
- **Tbl6A/Tbl6B:** no secret shots. Tbl6A has one cheat for a 180 s ball lock and one that drops
  every target; Tbl6B has one for a 180 s timer (already listed). In Tbl6B, a flipper press
  during the end-of-build track replay skips to the end (`src/tbl6b/tbl6b.cpp:364`), a little-known
  but normal feature.
- **Tbl6Main award ladders:** the orbit ladder (`part1.cpp:963-1050`) gives awards at 5, 15, 30,
  45, 60 and 75 orbits, then every 15 more. Every 30 after 75 is a special award (b2, msg
  0x4ec8), the others are 1,000,000. The ramp-5 ladder and the trap awards work the same way.
  All of this is reachable in normal play and none of it looks secret. Orbit and ramp combo
  awards (2 s windows `v35c..v36c`) only pay out in single-ball play (`part1.cpp:198-203`).
- **Unused text ids:** not checked. There is no TBT text-table extractor in `tools/` yet. That
  would be the next place to look for cut messages.
