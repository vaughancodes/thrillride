# Tools agent 2: faster permuter + permuter fixes (owns tools/permute.py, tools/permute_regs.py, tools/verify.py)

Context: 8 cores; the wave-18 pass ran 4 shards x --jobs 2 (cores saturated) and averaged ~13 compiles/s
per job (2355 variants / 90 s / 2 jobs). Every compile is a whole .cpp (up to 3030 lines:
src/tbl6main/part2.cpp) through cl.exe under wibo, with a per-worker PCH for the headers.
Three wave-18 agents are still running and may invoke tools/permute.py at any moment: develop in
copies (tools/permute_next.py etc.) and swap them in atomically (os.replace) only at the end, after
tests pass. Never touch src/ or include/. Commit nothing.

Goal: maximise useful variants/second. MEASURE before/after on 3 targets of different file sizes
(e.g. PINBALL:0x0043f7a0 tbbutton.cpp, PINBALL:0x00407fc0 pbgrid.cpp, TBL6MAIN:0x1000c8f0 part2.cpp)
using --file on scratch copies. Ideas, in the order I expect payoff — verify each:
1. Function-isolated compile: for the variant, replace every OTHER function body in the TU with a
   declaration (keep globals, statics, inline/static helpers and anything the target references;
   keep vtable-affecting class definitions). Must produce identical target bytes + relocs: prove it by
   isolating each of the ~70 current non-matching functions AND ~50 random matching ones and comparing
   the target's bytes/relocs/score to the full-file compile. Fall back to full-file per function if any
   mismatch. Also respect files using __LINE__/#line (see CLAUDE.md list) – keep line numbers stable.
2. Batch compiles: one cl.exe invocation compiling N variant files (`cl /c v1.cpp v2.cpp ...`) to
   amortise process/wibo/DLL start-up. Measure N = 4/8/16.
3. Put the scratch/obj/PCH dirs on tmpfs (/dev/shm/thrillride-permute-<pid>) if IO shows up.
4. Dedup: hash the normalised variant text and skip already-compiled variants (per run, and a
   persistent cache keyed by (target, text hash) -> score so re-runs skip known variants).
5. Auto-parallelism: --jobs default = number of free cores; when running several targets, schedule
   targets across all cores instead of shards.
Fixes (required):
a. permute_regs.py treats plain assignments as movable declarations (seen: `m_dirty = 1;` ->
   `m_dirty; y = 1;`, `stop = p;` -> `stop; p = p;`, dropped `m_type = 0xc;` in a case, `(void)n->x`
   outside n's scope, swapped call order, writing `x =` for `tx =`). Make declaration detection strict
   (type-name required, never a member access or existing variable), never drop statements, never
   reorder calls or statements with side effects, never move a read above the write it depends on.
   Add a behaviour guard: reject any variant whose multiset of statements-with-calls changes order.
b. --file on a scratch copy whose name differs from its src/ file silently falls back to /GX flags:
   make that an ERROR unless --flags-from/FLAGS-FROM is given.
c. Two runs on the same function clobber build/permute/<MOD>_<addr>.best.cpp: include the run's file
   name/pid in the output name (keep the old name as a symlink to the latest).
Validation: the permuter must still rediscover TBClipSpans 0x41b4b0 and PBTable::Free 0x401540 from
their pre-fix text (as in wave 17), and a full-tree verify must be unchanged. Report: speedup per
idea (compiles/s before/after on each target), what was kept, fixes, validation. Document usage in
BRIEF.md "## Tools (wave 18)".
