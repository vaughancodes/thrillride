#!/usr/bin/env python3
"""edgegrid.py - automated "dead edge" grid search for one function (waves 38-39 lever).

A dead edge emits no code but survives long enough to change block layout / CSE / register
allocation (compiler_rules.md Wave 38/39 notes). This tool inserts such edges systematically into
ONE function, compiles every variant in parallel (scratch copies only), scores each with verify.py's
score (0.5 mnemonic + 0.5 full-instruction similarity) and reports the best.

Usage (from the repo root):
  .venv/bin/python tools/edgegrid.py src/pinball/pbgrid.cpp 0x4071b0                 # full run
  .venv/bin/python tools/edgegrid.py SRC ADDR --budget 1800 --jobs 8 --pairs 10      # time-boxed
  .venv/bin/python tools/edgegrid.py SRC ADDR --phases a,b                           # singles only
  .venv/bin/python tools/edgegrid.py SRC ADDR --list                                 # positions/stores, no compile
  .venv/bin/python tools/edgegrid.py SRC ADDR --show 'a:12>30'                       # print one variant's source
  .venv/bin/python tools/edgegrid.py SRC ADDR --apply 'a:12>30+a:31>31'              # write it into SRC (src/ only)
  scratch copies:  tools/edgegrid.py scratch/x.cpp ADDR --flags-from src/<dir>/x.cpp

Variant ids (positions = body line numbers P printed by --list; an edge at P is written at the START of
line P, i.e. before that statement, so line numbers and __LINE__ never move):
  a:S>L        `if (0) goto EG_x;` before line S, label `EG_x:;` before line L (S == L: label first =
               self back edge; `a:S>L/f` = goto first, a forward edge to the next statement)
  b:K>L        known-false re-test appended to global store line K (`g = e; if (g != e) goto EG_x;`),
               label before line L. Only stores to non-local, non-member names with literal/identifier
               values (no calls, no float literals) - check the type (float vs double!) before applying.
  X+Y          two edges (pair phases).
Phases (in order; --budget stops submitting new compiles when used up; results are cached, so a rerun
continues where the last one stopped):
  a   every (S, L) `if (0) goto` pair over all statement boundaries
  b   every global-store re-test x every label position
  w   compact pairs: two `if (0)` edges whose four endpoints lie within --window adjacent boundaries
      (the GridCheckBall shape: neither edge alone moves the score)
  p   second edge (a and b kinds, full grid, nearest first) on top of the --pairs best single variants
Variants that fail to compile (C2362 goto past an initialised declaration, ...) are skipped.
By default the OTHER annotated functions of the file are stripped from the scratch copy (5-10x faster
compiles); the baseline is compiled both ways and stripping is only used if the target's bytes agree.
Top results are re-scored on the full (unstripped) file before reporting. Output: --out dir (default
scratchpad/edgegrid/<addr>/): cache.jsonl, results.json, report.txt, best_<n>.cpp (full files).
Never writes into src/ except with --apply (and refuses functions flagged equiv-checked in config/symbols.csv).
"""
import argparse
import concurrent.futures as cf
import difflib
import hashlib
import json
import os
import re
import sys
import time
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import verify  # noqa: E402

ROOT = verify.ROOT


# ---------------------------------------------------------------- source scanning
def code_mask(text):
    """Per-char kind: 'c' code, 's' string/char literal, ' ' comment."""
    out = []
    i, n = 0, len(text)
    while i < n:
        c = text[i]
        if text.startswith("//", i):
            j = text.find("\n", i)
            j = n if j < 0 else j
            out.extend(" " * (j - i))
            i = j
        elif text.startswith("/*", i):
            j = text.find("*/", i + 2)
            j = n if j < 0 else j + 2
            out.extend(ch if ch == "\n" else " " for ch in text[i:j])
            i = j
        elif c in "\"'":
            j = i + 1
            while j < n and text[j] != c:
                j += 2 if text[j] == "\\" else 1
            j = min(j + 1, n)
            out.extend("s" * (j - i))
            i = j
        else:
            out.append("c")
            i += 1
    return "".join(out)


def find_body(text, mask, start):
    """(open, close) char offsets of the first {...} body after `start` (braces in code only)."""
    i = start
    paren = 0
    while i < len(text):
        if mask[i] == "c":
            ch = text[i]
            if ch == "(":
                paren += 1
            elif ch == ")":
                paren -= 1
            elif ch == "{" and paren == 0:
                break
            elif ch == ";" and paren == 0:  # a declaration, not a definition
                return None
        i += 1
    else:
        return None
    o, depth = i, 0
    while i < len(text):
        if mask[i] == "c":
            if text[i] == "{":
                depth += 1
            elif text[i] == "}":
                depth -= 1
                if depth == 0:
                    return o, i
        i += 1
    return None


SRC_FILE = [None]   # repo-relative file whose config/symbols.csv rows describe the texts scanned


def functions(text, mask):
    """[(addr, sig_line_start, sig_start, (open, close), is_checked)] for the functions
    config/symbols.csv puts in SRC_FILE, located in text."""
    if not SRC_FILE[0]:
        return []
    return [(s.addr, s.start, s.sig, (s.open, s.close), s.checked)
            for s in verify.symbols.sites(text, SRC_FILE[0]) if s.open is not None]


LABEL_LINE = re.compile(r"^\s*(case\b.*|default\s*|[A-Za-z_]\w*\s*):\s*$")


class Func:
    """Line-level model of one function body: valid boundary positions, global stores."""

    def __init__(self, text, addr):
        self.text = text
        mask = code_mask(text)
        self.mask = mask
        fl = [f for f in functions(text, mask) if f[0] == addr]
        if not fl:
            sys.exit(f"{addr:#x} is not a function of {SRC_FILE[0] or 'this file'} (config/symbols.csv)")
        _, self.ann, self.sig, body, self.checked = fl[0]
        if not body:
            sys.exit(f"no body found for {addr:#x}")
        self.open, self.close = body
        self.lines = text.split("\n")
        starts, o = [], 0
        for ln in self.lines:
            starts.append(o)
            o += len(ln) + 1
        self.starts = starts
        lo = text.count("\n", 0, self.open) + 1      # first line after the `{` line
        hi = text.count("\n", 0, self.close)         # the closing `}` line
        self.first, self.last = lo, hi
        sig = text[self.sig:self.open]
        self.params = set(re.findall(r"([A-Za-z_]\w*)\s*(?:,|\)|=|\[)", sig[sig.find("("):]))
        self.positions = self._positions()
        self.stores = self._stores()

    def code(self, i):
        """Code-only text of line i (comments blanked, strings kept)."""
        s = self.starts[i]
        ln = self.lines[i]
        return "".join(ch if self.mask[s + k] != " " else " " for k, ch in enumerate(ln))

    def _positions(self):
        """Body line numbers before which a statement may be inserted."""
        text, mask = self.text, self.mask
        # state at each char: paren depth and brace stack (True = block, False = aggregate)
        state = {}
        paren, stack, last = 0, [], ""
        i = self.open
        line = text.count("\n", 0, i)
        for i in range(self.open, self.close + 1):
            ch = text[i]
            if ch == "\n":
                line += 1
                state[line] = (paren, list(stack), last)
                continue
            if mask[i] != "c":
                if mask[i] == "s":
                    last = '"'
                continue
            if ch.isspace():
                continue
            if ch == "(":
                paren += 1
            elif ch == ")":
                paren -= 1
            elif ch == "{":
                stack.append(last not in ("=", ","))
                if len(stack) > 1 and not stack[-2]:
                    stack[-1] = False
            elif ch == "}":
                if stack:
                    stack.pop()
            last = ch if not (ch.isalnum() or ch == "_") else "w"
        out = []
        prev_code = "{"
        prev_line = ""
        for ln in range(self.first, self.last + 1):
            c = self.code(ln).strip()
            if not c or c.startswith("#"):
                continue
            st = state.get(ln)
            ok = st is not None and st[0] == 0 and st[1] and all(st[1])
            if ok:
                if prev_code.endswith((";", "{", "}")):
                    pass
                elif prev_code.endswith(":") and LABEL_LINE.match(prev_line):
                    pass
                else:
                    ok = False
            if ok and re.match(r"(else|catch)\b", c):
                ok = False
            if ok and re.match(r"while\b", c) and c.endswith(";") and prev_code.endswith("}"):
                ok = False  # do { } \n while (x);
            if ok:
                out.append(ln)
            prev_code, prev_line = c, c
        return out

    def _stores(self):
        """[(line, lhs, rhs)] single-line stores to global (non-local, non-member) names."""
        body = "\n".join(self.code(i) for i in range(self.first, self.last))
        kw = {"return", "delete", "goto", "else", "case", "new", "sizeof", "throw", "if", "while", "for", "switch"}
        decl = set()
        for m in re.finditer(r"\b(?:const\s+)?(?:unsigned\s+|signed\s+)?([A-Za-z_]\w*)(?:\s*[\*&]+\s*|\s+)"
                             r"([A-Za-z_]\w*)\s*(?=[=;,\[\)])", body):
            if m.group(1) in kw:
                continue
            decl.add(m.group(2))
            # further declarators of the same declaration: `int a, *b = 0, c;`
            depth, j = 0, m.end()
            while j < len(body) and not (body[j] == ";" and depth == 0) and depth >= 0:
                ch = body[j]
                if ch in "([{":
                    depth += 1
                elif ch in ")]}":
                    depth -= 1
                elif ch == "," and depth == 0:
                    d = re.match(r",\s*[\*&]*\s*([A-Za-z_]\w*)\s*(?=[=;,\[])", body[j:])
                    if d:
                        decl.add(d.group(1))
                j += 1
        out = []
        pat = re.compile(r"^\s*([A-Za-z_]\w*)((?:\.\w+|\[\s*\d+\s*\])*)\s*=(?!=)\s*([^;]+);\s*$")
        for ln in range(self.first, self.last):
            c = self.code(ln)
            m = pat.match(c)
            if not m:
                continue
            root, rest, rhs = m.group(1), m.group(2), m.group(3).strip()
            if root in decl or root in self.params or root.startswith("m_") or root == "this":
                continue
            if root in ("return", "case", "goto", "delete", "if", "else"):
                continue
            if re.search(r"[A-Za-z_]\w*\s*\(", rhs) or re.search(r"\+\+|--|[^=!<>]=[^=]|->|\*", rhs):
                if not re.fullmatch(r"\(\s*[A-Za-z_][\w\s\*]*\)\s*-?\w+", rhs):  # allow a cast of a literal/name
                    continue
            if re.search(r"\d\.\d|\.\d|\d+\.?\d*[fF]\b|\d[eE][+-]?\d", re.sub(r"0[xX][0-9a-fA-F]+", "0", rhs)):
                continue  # float literal: rounding / NaN make the re-test unsafe
            if re.search(r"\b%s\b" % re.escape(root), rhs):
                continue
            if re.search(r"[\[\]]", rhs) and not re.fullmatch(r"[\w\.]+(\[\s*\d+\s*\])?", rhs):
                continue
            out.append((ln, root + rest, rhs))
        return out

    def split_candidates(self):
        """[(line, new_text)]: `T a = e;` -> `T a; a = e;` and `for (T i = 0; ..` -> `T i; for (i = 0; ..`
        on the same line, so gotos may jump past them (C2362). The runner keeps only splits that leave
        the target's bytes unchanged."""
        kw = {"return", "delete", "goto", "else", "case", "new", "const", "static", "throw", "typedef"}

        def declarators(lst):
            parts, depth, cur = [], 0, ""
            for ch in lst:
                if ch in "([{":
                    depth += 1
                elif ch in ")]}":
                    depth -= 1
                if ch == "," and depth == 0:
                    parts.append(cur)
                    cur = ""
                else:
                    cur += ch
            parts.append(cur)
            out = []
            for p in parts:
                m = re.fullmatch(r"\s*(\**)\s*([A-Za-z_]\w*)\s*(?:=\s*(.+?))?\s*", p)
                if not m:
                    return None
                out.append((m.group(1), m.group(2), m.group(3)))
            return out

        out = []
        typ = r"((?:unsigned\s+|signed\s+)?[A-Za-z_]\w*(?:\s*\*+)?)"
        for ln in self.positions:
            t = self.lines[ln]
            c = self.code(ln)
            tail = t[len(c.rstrip()):]
            body = t[:len(c.rstrip())]
            m = re.fullmatch(r"(\s*)" + typ + r"\s+([^;]+);", body)
            if m and m.group(2).split()[0] not in kw and "(" not in m.group(2):
                ds = declarators(m.group(3))
                if ds and any(d[2] for d in ds) and not re.search(r"[\[&]", m.group(3).split("=")[0]):
                    decl = m.group(1) + m.group(2) + " " + ", ".join(st + n for st, n, _ in ds) + ";"
                    asg = "".join(f" {n} = {e};" for _, n, e in ds if e)
                    out.append((ln, decl + asg + tail))
                continue
            m = re.fullmatch(r"(\s*)for\s*\(\s*" + typ + r"\s+([^;]+);(.*)", body)
            if m and m.group(2).split()[0] not in kw:
                ds = declarators(m.group(3))
                if ds:
                    decl = m.group(1) + m.group(2) + " " + ", ".join(st + n for st, n, _ in ds) + "; "
                    init = ", ".join(f"{n} = {e}" for _, n, e in ds if e)
                    out.append((ln, decl + "for (" + init + ";" + m.group(4) + tail))
        return out

    # ------------------------------------------------------------ variant construction
    def build(self, vid):
        """Return the full file text for variant id `vid` (see module doc)."""
        edges = [e for e in vid.split("+") if e and e != "base"]
        pre = {}    # line -> list of (order, text)
        post = {}   # line -> list of text appended
        for k, e in enumerate(edges):
            lab = f"EG_{chr(ord('A') + k)}"
            m = re.fullmatch(r"([ab]):(\d+)>(\d+)(/f)?", e)
            if not m:
                raise ValueError(f"bad edge id {e!r}")
            kind, s, l, fwd = m.group(1), int(m.group(2)), int(m.group(3)), bool(m.group(4))
            if l not in self.positions:
                raise ValueError(f"label line {l} is not a boundary")
            if kind == "a":
                if s not in self.positions:
                    raise ValueError(f"source line {s} is not a boundary")
                goto = f"if (0) goto {lab}; "
                if fwd and s == l:
                    pre.setdefault(s, []).append((1, goto))
                    pre.setdefault(l, []).append((2, f"{lab}:; "))
                else:
                    pre.setdefault(l, []).append((0, f"{lab}:; "))
                    pre.setdefault(s, []).append((1, goto))
            else:
                st = [x for x in self.stores if x[0] == s]
                if not st:
                    raise ValueError(f"line {s} is not a global store")
                _, lhs, rhs = st[0]
                post.setdefault(s, []).append(f" if ({lhs} != {rhs}) goto {lab};")
                pre.setdefault(l, []).append((0, f"{lab}:; "))
        lines = list(self.lines)
        for ln in set(pre) | set(post):
            t = lines[ln]
            if ln in post:
                c = self.code(ln)
                body = t[:len(c.rstrip())]
                tail = t[len(c.rstrip()):]
                ind = len(body) - len(body.lstrip())
                stmt = body.lstrip() + "".join(post[ln])
                if self._needs_braces(ln):
                    stmt = "{ " + stmt + " }"
                t = body[:ind] + stmt + tail
            if ln in pre:
                ind = len(t) - len(t.lstrip())
                add = "".join(x for _, x in sorted(pre[ln], key=lambda y: y[0]))
                t = t[:ind] + add + t[ind:]
            lines[ln] = t
        return "\n".join(lines)

    def _needs_braces(self, ln):
        prev = ""
        for i in range(ln - 1, self.first - 2, -1):
            c = self.code(i).strip()
            if c and not c.startswith("#"):
                prev = c
                break
        return prev.endswith(")") or re.search(r"\b(else|do)$", prev) is not None

    def fn_text(self, full):
        """Text of the target function inside a built file (for cache keys / diffs)."""
        a = self.starts[self.text.count("\n", 0, self.sig)]
        b = self.starts[self.last] + len(self.lines[self.last])
        fl = full.split("\n")
        return "\n".join(fl[self.text.count("\n", 0, self.sig):self.last + 1]), (a, b)

    def describe(self, vid):
        out = []
        for e in vid.split("+"):
            m = re.fullmatch(r"([ab]):(\d+)>(\d+)(/f)?", e)
            if not m:
                continue
            s, l = int(m.group(2)), int(m.group(3))
            sl = self.code(s).strip()[:60]
            ll = self.code(l).strip()[:60]
            if m.group(1) == "a":
                out.append(f"if(0) goto before L{s} [{sl}] -> label before L{l} [{ll}]" + (" (goto first)" if m.group(4) else ""))
            else:
                out.append(f"re-test after store L{s} [{sl}] -> label before L{l} [{ll}]")
        return " ; ".join(out)


def strip_others(text, addr):
    """Remove the bodies of all other annotated functions (line count kept). Free functions become
    declarations (callers may need them); qualified members are dropped (declared in their class)."""
    mask = code_mask(text)
    cuts = []
    fl = functions(text, mask)
    keep = {f[3] for f in fl if f[0] == addr}
    seen = set()
    for a, ann, sig, body, _ in fl:
        # body-less annotations (folded / SYMBOL-only) resolve to the next definition: dedupe by body
        if a == addr or not body or body in keep or body in seen:
            continue
        seen.add(body)
        o, c = body
        head = text[sig:o]
        hcode = "".join(ch for ch, k in zip(head, mask[sig:o]) if k != " ")
        if "template" in hcode or "operator" in hcode:
            continue
        qualified = "::" in hcode.split("(")[0]
        repl_head = "" if qualified else re.sub(r"\)\s*:[^{]*$", ")", hcode.rstrip()) + ";"
        if not qualified and re.search(r"=\s*[^,)]", hcode.split("(", 1)[-1]):
            continue  # default arguments: leave the definition alone
        if repl_head and "static" in hcode.split("(")[0] and "inline" not in hcode.split("(")[0]:
            pass
        region = text[sig:c + 1]
        new = repl_head.replace("\n", " ") + "\n" * region.count("\n")
        cuts.append((sig, c + 1, new))
    out, last = [], 0
    for s, e, n in sorted(cuts):
        out.append(text[last:s])
        out.append(n)
        last = e
    out.append(text[last:])
    return "".join(out)


# ---------------------------------------------------------------- compile + score (workers)
_PE = {}
_ORIG = {}


def _pe(mod):
    if mod not in _PE:
        import pefile
        pe = pefile.PE(str(ROOT / "orig" / "game" / verify.MODFILES[mod]))
        rel = set()
        for blk in getattr(pe, "DIRECTORY_ENTRY_BASERELOC", []):
            for e in blk.entries:
                if e.type:
                    rel.add(e.rva)
        _PE[mod] = (pe, pe.OPTIONAL_HEADER.ImageBase, rel)
    return _PE[mod]


def _orig_bytes(mod, addr, n):
    pe, base, _ = _pe(mod)
    return pe.get_data(addr - base, n)


def _orig_relocs(mod, addr, n):
    _, base, rel = _pe(mod)
    rva = addr - base
    out = set()
    for r in range(rva, rva + n):
        if r in rel:
            out.update(range(r - rva, r - rva + 4))
    return out


class _TimedSubprocess:
    """Stands in for `subprocess` inside verify.compile_one: some dead-edge shapes send cl.exe's
    optimiser into an endless loop, so every compile gets a timeout (counted as a failed compile)."""
    import subprocess as _sp
    timeout = 30.0

    def run(self, *a, **kw):
        kw.setdefault("timeout", self.timeout)
        try:
            return self._sp.run(*a, **kw)
        except self._sp.TimeoutExpired:
            return self._sp.CompletedProcess(a[0] if a else kw.get("args"), 1, "", "edgegrid: compile timeout")

    def __getattr__(self, k):
        return getattr(self._sp, k)


def _init(flags_from, outdir, timeout=30.0):
    _TimedSubprocess.timeout = timeout
    verify.subprocess = _TimedSubprocess()
    verify.FLAGS_FROM_CLI = flags_from
    verify.original_bytes = _orig_bytes
    verify.original_relocs = _orig_relocs
    global _OUT
    _OUT = outdir


def ndiff(a, b):
    sm = difflib.SequenceMatcher(None, a, b, autojunk=False)
    return sum(max(i2 - i1, j2 - j1) for op, i1, i2, j1, j2 in sm.get_opcodes() if op != "equal")


def compile_score(full_text, mod, addr, name):
    """Compile a full scratch file, score the target. -> (status, score, ndiff, bytes_sha) or None."""
    d = Path(_OUT) / "w"
    d.mkdir(parents=True, exist_ok=True)
    p = d / f"v{os.getpid()}.cpp"
    p.write_text(full_text)
    obj = None
    try:
        import io
        import contextlib
        buf = io.StringIO()
        with contextlib.redirect_stdout(buf):
            obj = verify.compile_one(p, verify.find_msvc())
        if not obj:
            return None
        funcs = verify.coff_functions(obj)
    finally:
        if obj and Path(obj).exists():
            pass
    hit = [k for k in funcs if verify.sym_matches(k, name)]
    if len(hit) != 1:
        return None
    body, rel = funcs[hit[0]]
    st, sc = verify.score(mod, addr, body, rel)
    tb = body.rstrip(b"\x90\xcc") or body
    orig = _orig_bytes(mod, addr, len(tb))
    orl = _orig_relocs(mod, addr, len(tb))
    rl = {r for r in rel if r < len(tb)}
    a1 = bytes(0 if i in rl else x for i, x in enumerate(tb))
    um = rl | orl  # ndiff: union mask, so relocated operands never count as differences
    a2 = bytes(0 if i in um else x for i, x in enumerate(tb))
    b2 = bytes(0 if i in um else x for i, x in enumerate(orig))
    nd = ndiff(verify.instructions(a2), verify.instructions(b2))
    return st, sc, nd, hashlib.sha1(a1).hexdigest()[:12]


# ---------------------------------------------------------------- driver
def sha(s):
    return hashlib.sha1(s.encode(errors="replace")).hexdigest()


class Runner:
    def __init__(self, args):
        self.args = args
        self.src = Path(args.src).resolve()
        SRC_FILE[0] = verify.symbol_file_of(self.src)
        self.addr = int(args.addr, 16)
        self.text = self.src.read_text(errors="replace")
        self.F = Func(self.text, self.addr)
        ann = {a: (m, n) for m, a, n in verify.annotated(self.src)}
        if self.addr not in ann:
            sys.exit("address not annotated")
        self.mod, self.name = ann[self.addr]
        self.flags_from = args.flags_from or str(verify.origin_for(self.src, strict=False) or "")
        if not self.flags_from:
            sys.exit("pass --flags-from for scratch copies")
        self.out = Path(args.out or ROOT / "scratchpad" / "edgegrid" / f"{self.addr:#x}")
        self.out.mkdir(parents=True, exist_ok=True)
        self.cache = {}
        self.cpath = self.out / "cache.jsonl"
        if self.cpath.exists():
            for ln in self.cpath.read_text().splitlines():
                try:
                    k, v = json.loads(ln)
                    self.cache[k] = v
                except ValueError:
                    pass
        self.results = {}   # vid -> (status, score, nd, bsha)
        self.t0 = time.time()
        self.pool = cf.ProcessPoolExecutor(args.jobs, initializer=_init,
                                           initargs=(self.flags_from, str(self.out)))
        _init(self.flags_from, str(self.out))
        self.ctx = sha(json.dumps([verify.flags_for(self.src), str(verify.find_msvc())]))
        self.strip = False
        self.sigline = self.text.count("\n", 0, self.F.sig)

    def prepare(self, full_text):
        if not self.strip:
            return full_text
        fl = full_text.split("\n")
        a, b = self.sigline, self.F.last + 1
        return "\n".join(self.strip_lines[:a] + fl[a:b] + self.strip_lines[b:])

    def key(self, full):
        rest = self.text[:self.F.sig] + self.text[self.F.close:]
        return sha(self.ctx + str(self.strip) + sha(rest) + full[self.F.starts[self.text.count('\n', 0, self.F.sig)]:])

    def baseline(self):
        full = self.text
        b_full = compile_score(full, self.mod, self.addr, self.name)
        if not b_full:
            sys.exit("baseline does not compile")
        self.base = b_full
        self.splits = []
        if not self.args.no_split:
            self.try_splits(b_full)
            full = self.text
        if not self.args.no_strip:
            s = strip_others(full, self.addr)
            self.strip_lines = s.split("\n")
            assert len(self.strip_lines) == len(self.F.lines)
            b_s = compile_score(s, self.mod, self.addr, self.name)
            if b_s and b_s[3] == b_full[3]:
                t = time.time(); compile_score(s, self.mod, self.addr, self.name); ts = time.time() - t
                t = time.time(); compile_score(full, self.mod, self.addr, self.name); tf = time.time() - t
                self.strip = True
                print(f"strip mode on (target bytes identical; {ts:.2f}s vs {tf:.2f}s per compile)", flush=True)
            else:
                print("strip mode OFF (stripped baseline differs or fails)", flush=True)
        print(f"baseline {b_full[0]} {b_full[1]:.3f} ndiff={b_full[2]}", flush=True)
        self.results["base"] = list(b_full)

    def try_splits(self, b_full):
        cands = self.F.split_candidates()
        if not cands:
            return
        def with_(reps):
            ls = list(self.F.lines)
            for ln, t in reps:
                ls[ln] = t
            return "\n".join(ls)
        futs = [self.pool.submit(compile_score, with_([c]), self.mod, self.addr, self.name) for c in cands]
        ok = [c for c, f in zip(cands, futs) if (r := f.result()) and r[3] == b_full[3]]
        while ok:
            r = compile_score(with_(ok), self.mod, self.addr, self.name)
            if r and r[3] == b_full[3]:
                break
            ok = ok[:-1]  # combined splits interact: drop from the end until the bytes agree
        print(f"declaration splits: {len(ok)}/{len(cands)} keep the target bytes"
              + "".join(f"\n    L{ln}: {t.strip()}" for ln, t in ok), flush=True)
        if ok:
            self.splits = ok
            self.text = with_(ok)
            self.F = Func(self.text, self.addr)

    def over(self):
        return self.args.budget and time.time() - self.t0 > self.args.budget

    def run(self, vids, phase):
        vids = [v for v in vids if v not in self.results]
        todo, futs = [], {}
        hits = 0
        for v in vids:
            try:
                full = self.F.build(v)
            except ValueError:
                continue
            k = self.key(full)
            if k in self.cache:
                self.results[v] = self.cache[k]
                hits += 1
                continue
            todo.append((v, full, k))
        print(f"[{phase}] {len(vids)} variants, {hits} cached, {len(todo)} to compile "
              f"(t={time.time() - self.t0:.0f}s)", flush=True)
        done = 0
        it = iter(todo)
        cf_out = open(self.cpath, "a")
        pending = set()
        stopped = False
        best = max((r[1] for r in self.results.values() if r), default=0)

        def submit():
            nonlocal stopped
            if self.over():
                stopped = True
                return False
            try:
                v, full, k = next(it)
            except StopIteration:
                return False
            f = self.pool.submit(compile_score, self.prepare(full), self.mod, self.addr, self.name)
            futs[f] = (v, k)
            pending.add(f)
            return True

        for _ in range(self.args.jobs * 3):
            if not submit():
                break
        while pending:
            dn, _ = cf.wait(pending, return_when=cf.FIRST_COMPLETED)
            for f in dn:
                pending.discard(f)
                v, k = futs.pop(f)
                try:
                    r = f.result()
                except Exception as e:  # noqa: BLE001
                    r = None
                    print("worker error", v, e, flush=True)
                r = list(r) if r else None
                self.results[v] = r
                self.cache[k] = r
                cf_out.write(json.dumps([k, r]) + "\n")
                done += 1
                if r and r[1] > best:
                    best = r[1]
                    print(f"  new best {r[0]} {r[1]:.3f} nd={r[2]}  {v}  {self.F.describe(v)}", flush=True)
                if r and r[0] == "match":
                    print(f"  *** MATCH {v}", flush=True)
                submit()
            if done % 500 == 0 and done:
                print(f"  {done}/{len(todo)} (t={time.time() - self.t0:.0f}s)", flush=True)
                cf_out.flush()
        cf_out.close()
        if stopped:
            print(f"[{phase}] budget reached after {done} compiles", flush=True)
        return not stopped

    def ranked(self, pred=lambda v: True):
        base = self.results["base"]
        seen = set()
        out = []
        for v, r in sorted(((v, r) for v, r in self.results.items() if r and v != "base" and pred(v)),
                           key=lambda x: (-x[1][1], x[1][2], x[0].count("+"), x[0])):
            if r[3] == base[3] or r[3] in seen:
                continue
            seen.add(r[3])
            out.append((v, r))
        return out


def gen_singles(F, kinds):
    P = F.positions
    out = []
    if "a" in kinds:
        for s in P:
            for l in P:
                out.append(f"a:{s}>{l}")
                if s == l:
                    out.append(f"a:{s}>{l}/f")
    if "b" in kinds:
        for (s, _, _) in F.stores:
            for l in P:
                out.append(f"b:{s}>{l}")
    return out


def gen_window(F, w):
    P = F.positions
    out = []
    for i in range(len(P)):
        win = P[i:i + w]
        edges = [f"a:{s}>{l}" for s in win for l in win] + [f"a:{s}>{s}/f" for s in win]
        for x in range(len(edges)):
            for y in range(x + 1, len(edges)):
                out.append(edges[x] + "+" + edges[y])
    return list(dict.fromkeys(out))


def gen_pairs(F, seeds):
    out = []
    P = F.positions
    for seed in seeds:
        e = re.fullmatch(r"[ab]:(\d+)>(\d+)(/f)?", seed)
        s1, l1 = int(e.group(1)), int(e.group(2))
        cand = []
        for s in P:
            for l in P:
                d = min(abs(s - s1), abs(s - l1)) + min(abs(l - s1), abs(l - l1))
                cand.append((d, f"a:{s}>{l}"))
        for (s, _, _) in F.stores:
            for l in P:
                d = min(abs(s - s1), abs(s - l1)) + min(abs(l - s1), abs(l - l1))
                cand.append((d, f"b:{s}>{l}"))
        cand.sort()
        out.extend(seed + "+" + v for _, v in cand if v != seed)
    # interleave seeds by distance rank so a budget cut keeps the nearest pairs of every seed
    per = len(out) // max(len(seeds), 1)
    inter = []
    for k in range(per):
        for j in range(len(seeds)):
            inter.append(out[j * per + k])
    return inter


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("src")
    ap.add_argument("addr")
    ap.add_argument("--jobs", type=int, default=8)
    ap.add_argument("--budget", type=float, default=0, help="seconds (0 = no limit)")
    ap.add_argument("--phases", default="a,b,w,p")
    ap.add_argument("--pairs", type=int, default=10, help="K seeds for phase p")
    ap.add_argument("--window", type=int, default=2)
    ap.add_argument("--top", type=int, default=15)
    ap.add_argument("--out")
    ap.add_argument("--flags-from")
    ap.add_argument("--no-strip", action="store_true")
    ap.add_argument("--no-split", action="store_true", help="do not split `T a = e;` declarations")
    ap.add_argument("--list", action="store_true")
    ap.add_argument("--show")
    ap.add_argument("--apply")
    ap.add_argument("--with-splits", action="store_true", help="--apply: also write the run's declaration splits")
    args = ap.parse_args()
    if args.list or args.show or args.apply:
        src = Path(args.src).resolve()
        SRC_FILE[0] = verify.symbol_file_of(src)
        F = Func(src.read_text(errors="replace"), int(args.addr, 16))
        if args.list:
            for ln in range(F.first, F.last + 1):
                mark = "P" if ln in F.positions else " "
                st = "S" if any(s[0] == ln for s in F.stores) else " "
                print(f"{ln:5d} {mark}{st} {F.lines[ln]}")
            print(f"{len(F.positions)} positions, {len(F.stores)} global stores:",
                  [(s[0], s[1], s[2]) for s in F.stores])
            return
        if args.show:
            full = F.build(args.show)
            print(F.fn_text(full)[0])
            print("//", F.describe(args.show))
            return
        if args.apply:
            if not verify.in_src(src):
                sys.exit("--apply only writes src/ files")
            if F.checked:
                sys.exit("function is flagged equiv-checked: refusing")
            if args.with_splits:
                rj = Path(args.out or ROOT / "scratchpad" / "edgegrid" / f"{int(args.addr, 16):#x}") / "results.json"
                ls = list(F.lines)
                splits = json.loads(rj.read_text()).get("splits", [])
                for ln, t in splits:
                    ls[ln] = t
                F = Func("\n".join(ls), int(args.addr, 16))
            full = F.build(args.apply)
            ls = full.split("\n")
            edges = [b.strip() for a, b in zip(F.lines, ls) if a != b and "goto EG_" in b]
            src.write_text("\n".join(ls))
            # why the code has these gotos goes to config/notes/<file>.md, not into the source
            row = next((r for r in verify.symbols.functions_in(SRC_FILE[0]) if r["address"] == int(args.addr, 16)), None)
            verify.symbols.add_note(SRC_FILE[0], f"dead edge(s) (no code) found by tools/edgegrid.py ({args.apply}): "
                                    + "; ".join(f"`{e}`" for e in edges)
                                    + ("; declarations split so the gotos may cross them" if args.with_splits else ""), row)
            print(f"applied {args.apply} to {src}: {F.describe(args.apply)}")
            return
    R = Runner(args)
    F = R.F
    if F.checked:
        sys.exit("function is flagged equiv-checked: not touching it")
    print(f"{R.name} {R.addr:#x}: {len(F.positions)} boundaries, {len(F.stores)} global stores", flush=True)
    R.baseline()
    F = R.F
    phases = args.phases.split(",")
    try:
        if "a" in phases or "b" in phases:
            R.run(gen_singles(F, [p for p in phases if p in "ab"]), "singles")
        if "w" in phases and not R.over():
            R.run(gen_window(F, args.window), "window pairs")
        if "p" in phases and not R.over():
            seeds = [v for v, _ in R.ranked(lambda v: "+" not in v)[:args.pairs]]
            if seeds:
                R.run(gen_pairs(F, seeds), f"pairs on {len(seeds)} seeds")
    finally:
        report(R)
        R.pool.shutdown(cancel_futures=True)


def report(R):
    F = R.F
    base = R.results["base"]
    top = R.ranked()[:R.args.top]
    # re-score the top results on the full (unstripped) file
    lines = []
    final = []
    for n, (v, r) in enumerate(top):
        full = F.build(v)
        rf = compile_score(full, R.mod, R.addr, R.name) if R.strip else r
        rf = list(rf) if rf else r
        final.append((v, rf))
        (R.out / f"best_{n}.cpp").write_text(full)
    nb = sum(1 for v, r in R.results.items() if r and v != "base")
    nf = sum(1 for v, r in R.results.items() if r is None)
    same = sum(1 for v, r in R.results.items() if r and v != "base" and r[3] == base[3])
    lines.append(f"{R.name} {R.addr:#x} ({R.src.relative_to(ROOT) if R.src.is_relative_to(ROOT) else R.src})")
    lines.append(f"baseline {base[0]} {base[1]:.3f} ndiff={base[2]}; {nb} variants compiled, {same} byte-identical "
                 f"to baseline, {nf} failed to compile; {len(F.positions)} boundaries, {len(F.stores)} stores; "
                 f"{time.time() - R.t0:.0f}s")
    for n, (v, r) in enumerate(final):
        lines.append(f"{n:2d} {r[0]:5s} {r[1]:.3f} ({r[1] - base[1]:+.3f}) nd={r[2]:<4d} {v:22s} {F.describe(v)}")
        bl, vl = F.lines, F.build(v).split("\n")
        for i in range(F.first, F.last + 1):
            if bl[i] != vl[i]:
                lines.append(f"      L{i}: {vl[i].strip()}")
    txt = "\n".join(lines)
    print(txt)
    (R.out / "report.txt").write_text(txt + "\n")
    (R.out / "results.json").write_text(json.dumps(
        {"base": base, "splits": R.splits, "top": final, "all": {v: r for v, r in R.results.items()}}, indent=0))


if __name__ == "__main__":
    main()
