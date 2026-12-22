# tools/edgegrid.py results (dead-edge grid, wave 40)

Tool: `tools/edgegrid.py SRC ADDR [--budget S] [--phases a,b,w,p]`. Usage is in the module docstring.
Phases: (a) `if (0) goto L;` at every statement boundary x label L at every boundary, (b) known-false
re-test after each single-line global store x every label, (w) compact pairs (two edges, all four endpoints
within 3 adjacent boundaries), (p) a second edge over the full grid on the top-10 single variants
(nearest first). Scored with verify.py's score. Variants are cached in scratchpad/edgegrid/<addr>/.
Speed-ups: the other annotated functions are stripped from the scratch copy (checked on the baseline:
target bytes must stay the same). `T a = e;` / `for (T i = 0;` are split on the same line (`T a; a = e;`)
when that leaves the target's bytes unchanged, so gotos may cross them (fewer C2362 failures). Each compile
has a 30 s timeout: some edge pairs send cl.exe's optimiser into an endless loop (seen in UpdateFrame).
Throughput is 60-300 compiles/s at -P8, so a 100-boundary function's full single grid takes about 4 min.

Caveat: stripped and full scores can differ slightly even when the baseline bytes agree (Update: a:159>130
scored 0.906 stripped, 0.908 full). The report re-scores the top 15 on the full file, so the reported
numbers are full-file numbers.

## Per function (budget 1500 s each unless noted)

| function | baseline | best single | best pair | result |
|---|---|---|---|---|
| GridCheckBall 0x4071b0 (pbgrid.cpp) | 0.913 (HEAD 0.920 with the wave-39 pair removed) | 0.946 equiv `a:327>297` | **1.000** | **MATCH, applied** |
| TBIListBox::Update 0x4541f0 (tbilistbox.cpp) | 0.891 | 0.908 `a:159>130` | 0.908 (no pair beats the single) | **applied, 0.891 -> 0.908** |
| TBEditNotify 0x44f780 (tbedit.cpp) | 0.973 | 0.973 | 0.976 `a:331>266+a:243>288` | not applied (see below) |
| PBWonScores::Exchange 0x430550 (pbwon.cpp) | 0.996 | 0.996 (nothing above baseline; best other 0.993) | 0.996 | no gain (run without decl splits) |
| TBFont::DrawString 0x436200 (tbfont.cpp) | 0.963 | 0.963 (best other 0.958) | 0.963 | no gain |
| IntroAnim2 0x411b90 (pbintprefsadv.cpp) | 0.796 | 0.796 | 0.796 | no gain (80k variants) |
| UpdateMainMarquee 0x40e2b0 (pbintmain.cpp) | 0.906 | 0.906 (best other 0.881) | 0.906 | no gain (full grid, no splits; with splits singles: also none) |
| UpdateScoreMarquee 0x40bb10 (pbinthigh.cpp) | 0.902 | 0.902 (best other 0.877) | 0.902 | no gain (full grid, no splits) |
| TBIPushButton::UpdateFrame 0x440c70 (tbpushbtn.cpp) | 0.817 | 0.817 (8050 singles + window pairs, max 0.817) | not reached (run stopped by a cl.exe hang, then wrap-up) | no gain |
| TBIListBox::vDraw 0x4548b0 (tbilistbox.cpp) | equiv 0.991 | 0.991 | 0.991 | no gain (45k variants) |

"best single = baseline" means no variant scored above the baseline; many variants are byte-identical to it
(1-12k per function) or worse.

### GridCheckBall 0x4071b0: MATCH
Found from the wave-39 base with its `edge`/`edgeDone` pair removed (scratchpad/edgegrid/gcb/). The window
phase found the 0.920 pair again (`a:323>324+a:324>323`, the same shape as wave 39's pair around EdgeTest),
which was the sanity check. The pair phase then found many 1.000 pairs, all built on the single
`a:326>292` (0.944): a back edge from the end of the `if (BallPlaneHit())` block into the end of the `&=`
(trigger reset) arm. The second edge can be any of several. The applied one is `a:326>292+a:292>329`:
```
                obj->m_flags &= ~g_47bb5c;
            reset:
                if (0) goto next;
            } else if ...
            ...
                    if (0) goto reset;      // last statement of the BallPlaneHit block
                }
        ...
        next:;                              // last statement of the switch
        }
```
The wave-39 pair was removed. All 18 other functions in pbgrid.cpp keep their HEAD status and score.

### TBIListBox::Update 0x4541f0: 0.891 -> 0.908 (applied)
`if (0) goto dragStart;` right before `TBListColumn& next = m_columns[g_tbListDragColumn + 1];` (drag arm),
with `dragStart:` before the drag-start arm's `s_dragMouse = g_tbListMouse.x;`. This is a back edge, so it
needs no declaration split. Second edges add nothing at full-file scoring (best pairs 0.908). The 0.904
single `b:149>130` (re-test of `s_dragMouse = 0` into the same label) points the same way. All other
functions in tbilistbox.cpp (incl. vDraw 0.991 equiv) keep their HEAD status and score.

### TBEditNotify 0x44f780
Stopped at 1270 s at wrap-up (73k variants, pair phase about 75% done). No single beats 0.973. Best pair 0.976:
a back edge from the end of the EN_KILLFOCUS block to `return (LRESULT)g_tbEditBrush;` (WM_CTLCOLOREDIT)
plus a forward edge from before `switch (msg)` to a `return 0;`. NOT applied: it needs 9 declaration splits
(the gotos cross `hdc`/`id`/`item` initialisers, C2362 otherwise), and its instruction-diff count against
the original doubles (ndiff 65 -> 140), so the +0.003 is a quirk of the score, not real progress.

## Takeaways for future agents
- Pairs matter: GridCheckBall's winning single (0.944) does nothing like the final result on its own,
  and the wave-39 pair (0.920) was a local optimum. Run phase p before concluding.
- No-gain functions here (Exchange, DrawString, IntroAnim2, both marquees, UpdateFrame, vDraw) had their
  full single grid plus 10-seed pair grids (budget-limited) with no score movement: the dead-edge lever
  does not reach their residues (as waves 38-39 diagnosed for Exchange, the marquees and UpdateFrame).
  Don't send agents to them for layout edges. Exchange and the marquees ran before declaration splitting
  was added. A rerun with splits (`tools/edgegrid.py SRC ADDR`, cached) would test the about 30% of
  variants that failed with C2362.
- Byte-identical results are common (1-12k per function). Only variants with new bytes are ranked.
