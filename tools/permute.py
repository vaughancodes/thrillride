#!/usr/bin/env python3
"""Source permuter for near-miss functions: no LLM, just CPU.

Takes an annotated function (wip/equiv), applies random semantics-ish-preserving rewrites to its
body (statement/declaration order, commuted operands, flipped comparisons, if/else inversion,
for<->while, ++ forms, compound assignment, `x != 0` <-> `x`, ...), compiles each variant with the
real compiler and keeps whatever scores closer to the original bytes.

Only a variant that reaches an exact *match* is written back into src/ (a near-but-not-equal variant
may not be equivalent C, so it is just saved to build/permute/<MOD>_<addr>.<file>.<pid>.best.cpp for
a human or agent to look at; <MOD>_<addr>.best.cpp is a symlink to the latest run's).

Speed (wave 18): cl.exe gets a private TMP and PATH (a busy /tmp made every run ~70 ms slower);
each variant is compiled in a function-isolated TU (every other annotated body removed, line numbers
kept; used only when the base compiles to identical bytes + relocs both ways, and a match is
re-checked in the full file); mutation and scoring run in the workers; variants are deduplicated
(whitespace-normalised) per run and across runs in build/permute/cache.sqlite; scratch files live on
/dev/shm. Several targets run side by side (--per-target workers each). Every variant must pass
permute_regs.guard (no statement slipped under a brace-less if/else/for/while; with --regs also the
same call sequence and no dropped/added stores), and statement swaps/moves need
permute_regs.independent (no calls, no data dependence, no aliasing writes).

  .venv/bin/python tools/permute.py PINBALL:0x00401e30 [...] [--time 300] [--jobs N]   # N: free cores
  .venv/bin/python tools/permute.py --all [--min-score 0.8] [--time 120]   # every wip/equiv

  .venv/bin/python tools/permute.py --regs PINBALL:0x0041b4b0 --time 60 --jobs 2
        register-allocation mutations only (tools/permute_regs.py): (void)x refs, split/introduce
        temps, decl order / zero-init order, block-scope moves, T*& reference locals, n-1 indexes,
        chained zero inits; ranked by verify.py's register-aware score.
  .venv/bin/python tools/permute.py --file scratchpad/me/x.cpp [--flags-from src/<dir>/x.cpp] MOD:0xADDR
        permute a scratch copy instead of src/ (flags/include dir from its origin, see
        verify.origin_for; a match is written back into the scratch file, never into src/).

Compiler: $THRILLRIDE_MSVC as in verify.py (use the 8447 toolchain, the one in the Rich header).
"""
import argparse
import json
import os
import random
import re
import shutil
import subprocess
import sys
import tempfile
import time
from concurrent.futures import ProcessPoolExecutor
from difflib import SequenceMatcher
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import pefile  # noqa: E402
import verify as V  # noqa: E402
import permute_regs as PR  # noqa: E402

ROOT = V.ROOT
OUT = ROOT / "build" / "permute"

# ---------------------------------------------------------------- target / scoring


class Target:
    def __init__(self, mod, addr, size_hint):
        self.mod, self.addr = mod, addr
        pe = pefile.PE(str(ROOT / "orig" / "game" / V.MODFILES[mod]))
        rva = addr - pe.OPTIONAL_HEADER.ImageBase
        n = size_hint + 64
        self.orig = pe.get_data(rva, n)
        self.orelocs = set()
        for blk in getattr(pe, "DIRECTORY_ENTRY_BASERELOC", []):
            for e in blk.entries:
                if e.type and rva <= e.rva < rva + n:
                    self.orelocs.update(range(e.rva - rva, e.rva - rva + 4))

    def distance(self, body, relocs):
        """0 == match. Otherwise a positive number; smaller is closer. (Same value as distance_ref,
        with each byte string disassembled once by disasm_lite and the original's side cached: the
        scoring is per variant, so it has to keep up with ~10 ms compiles.)"""
        t = body.rstrip(b"\x90\xcc") or body
        n = len(t)
        orl = self.orelocs
        mask = {r for r in relocs if r < n} | orl
        a = bytes(0 if i in mask else x for i, x in enumerate(t))
        o = self.orig[:n]
        b = bytes(0 if i in mask else x for i, x in enumerate(o))
        if a == b and n <= len(self.orig):
            return 0.0
        ia = _lite(a)
        if not hasattr(self, "_ib"):
            ob = bytes(0 if i in orl else x for i, x in enumerate(self.orig))
            self._ib = _lite(ob)
            self._oo = {}
        ib = self._ib[:max(len(ia), 1) + 2][:len(ia) + 8]
        full = SequenceMatcher(None, [x[0] for x in ia], [x[0] for x in ib], autojunk=False).ratio()
        mn = SequenceMatcher(None, [x[1] for x in ia], [x[1] for x in ib], autojunk=False).ratio()
        fine = (1 - full) * 100 + (1 - mn) * 100 + 0.01
        # Rank by verify.py's own score first (what agents and the dashboard judge by), then by the
        # finer operand-level distance as a tie-break, so the two tools never disagree on "better".
        own = bytes(0 if i in relocs else x for i, x in enumerate(t))
        if n not in self._oo:
            if len(self._oo) > 64:
                self._oo.clear()
            oo = bytes(0 if i in orl else x for i, x in enumerate(self.orig[:n]))
            self._oo[n] = _close_parts(oo)
        v = min(_closeness(_close_parts(own), self._oo[n]), 0.999)
        return round((1 - v) * 1000 + fine * 0.01, 4)

    def distance_ref(self, body, relocs):
        """The original (slow) formulation of distance(), kept to test the fast one against."""
        t = body.rstrip(b"\x90\xcc") or body
        mask = {r for r in relocs if r < len(t)} | self.orelocs
        a = bytes(0 if i in mask else x for i, x in enumerate(t))
        o = self.orig[:len(t)]
        b = bytes(0 if i in mask else x for i, x in enumerate(o))
        if a == b and len(t) <= len(self.orig):
            return 0.0
        ia = [f"{i.mnemonic} {i.op_str}" for i in V.md.disasm(a, 0)]
        ob = bytes(0 if i in self.orelocs else x for i, x in enumerate(self.orig))
        ib = [f"{i.mnemonic} {i.op_str}" for i in V.md.disasm(ob, 0)][:len(ia) + 8]
        ib = ib[:max(len(ia), 1) + 2]
        full = SequenceMatcher(None, ia, ib, autojunk=False).ratio()
        mn = SequenceMatcher(None, [s.split()[0] for s in ia], [s.split()[0] for s in ib], autojunk=False).ratio()
        fine = (1 - full) * 100 + (1 - mn) * 100 + 0.01
        own = bytes(0 if i in relocs else x for i, x in enumerate(t))
        oo = bytes(0 if i in self.orelocs else x for i, x in enumerate(self.orig[:len(t)]))
        v = min(V.closeness(own, oo), 0.999)
        return round((1 - v) * 1000 + fine * 0.01, 4)


def _lite(b):
    """[(text, first word)]: text as f"{i.mnemonic} {i.op_str}" from md.disasm."""
    out = []
    for _, _, m, o in V.md.disasm_lite(b, 0):
        t = f"{m} {o}"
        out.append((t, t.split()[0]))
    return out


_BRANCH = ("call", "loop", "loope", "loopne", "jecxz")


def _close_parts(b):
    """(mnemonics, instructions) of b exactly as verify.mnemonics / verify.instructions give them."""
    mn, ins = [], []
    for _, _, m, o in V.md.disasm_lite(b, 0):
        mn.append(m)
        ins.append(m if m.startswith("j") or m in _BRANCH else m + " " + V._STACK.sub(r"[\1+N]", o))
    return mn, ins


def _closeness(pa, pb):
    """verify.closeness on precomputed _close_parts."""
    (ma, fa), (mb, fb) = pa, pb
    mn = 1.0 if ma == mb else SequenceMatcher(None, ma, mb, autojunk=False).ratio()
    full = SequenceMatcher(None, fa, fb, autojunk=False).ratio()
    return 0.5 * mn + 0.5 * full


# ---------------------------------------------------------------- source handling


def func_span(text, addr):
    """(start, body_open, end) char offsets of the function annotated with addr: start = annotation
    line, body_open = index of the '{' opening the body, end = index after matching '}'."""
    m = re.search(r"//\s*FUNCTION:\s*\w+\s+0x0*%x\b" % addr, text, re.I)
    if not m:
        return None
    i = m.start()
    # first '{' after the signature (skip comment lines)
    j = m.end()
    depth_paren = 0
    while j < len(text):
        c = text[j]
        if text.startswith("//", j):
            j = text.index("\n", j)
            continue
        if c == "(":
            depth_paren += 1
        elif c == ")":
            depth_paren -= 1
        elif c == "{" and depth_paren == 0:
            break
        elif c == ";" and depth_paren == 0:
            return None  # declaration only
        j += 1
    k = match_brace(text, j)
    return (i, j, k) if k else None


def match_brace(text, j):
    depth, k = 0, j
    n = len(text)
    while k < n:
        if text.startswith("//", k):
            k = text.find("\n", k)
            if k < 0:
                return None
            continue
        if text.startswith("/*", k):
            k = text.find("*/", k) + 2
            continue
        c = text[k]
        if c in "\"'":
            q = c
            k += 1
            while k < n and text[k] != q:
                k += 2 if text[k] == "\\" else 1
        elif c == "{":
            depth += 1
        elif c == "}":
            depth -= 1
            if depth == 0:
                return k + 1
        k += 1
    return None


# ---------------------------------------------------------------- mutations (text level)

IDENT = r"[A-Za-z_]\w*"
ATOM = rf"(?:{IDENT}(?:(?:->|\.){IDENT}|\[[^\[\]]+\])*|\d+(?:\.\d*)?f?|0x[0-9a-fA-F]+)"
COMMUT = ["+", "*", "&", "|", "^", "==", "!="]
FLIP = {"<": ">", ">": "<", "<=": ">=", ">=": "<="}


def stmt_lines(body):
    lines = body.split("\n")
    return lines, [i for i, l in enumerate(lines)
                   if l.strip().endswith(";") and not re.match(r"\s*(return|break|continue|goto|case|default)\b", l)
                   and l.count("(") == l.count(")")]


def _ctl_body(lines, k):
    """Is lines[k] the brace-less body of an if/else/for/while on the line before?"""
    if k == 0:
        return False
    pl = lines[k - 1].split("//")[0].strip()
    return bool(PR.HEADER.match(pl)) and not pl.endswith(("{", ";", "}"))


def m_swap_lines(body, rnd):
    """Swap two adjacent independent statements (PR.independent: no calls, no data dependence)."""
    lines, idx = stmt_lines(body)
    pairs = [(a, a + 1) for a in idx if a + 1 in idx and
             len(lines[a]) - len(lines[a].lstrip()) == len(lines[a + 1]) - len(lines[a + 1].lstrip())
             and not _ctl_body(lines, a) and not _ctl_body(lines, a + 1)]
    rnd.shuffle(pairs)
    loc = None
    for a, b in pairs[:6]:
        loc = loc if loc is not None else set(PR.typed_names(body))
        if PR.independent(lines[a], lines[b], loc, PR.ref_aliases(body)):
            lines[a], lines[b] = lines[b], lines[a]
            return "\n".join(lines)
    return None


def m_move_line(body, rnd):
    """Move a statement up/down by up to 3 lines within the same indentation run."""
    lines, idx = stmt_lines(body)
    if not idx:
        return None
    a = rnd.choice(idx)
    ind = len(lines[a]) - len(lines[a].lstrip())
    d = rnd.choice([-3, -2, 2, 3])
    b = a + d
    if not (0 <= b < len(lines)):
        return None
    lo, hi = min(a, b), max(a, b)
    for k in range(lo, hi + 1):
        if k not in idx or len(lines[k]) - len(lines[k].lstrip()) != ind or _ctl_body(lines, k):
            return None
    loc = set(PR.typed_names(body))
    al = PR.ref_aliases(body)
    if not all(PR.independent(lines[a], lines[k], loc, al) for k in range(lo, hi + 1) if k != a):
        return None
    l = lines.pop(a)
    lines.insert(b, l)
    return "\n".join(lines)


def _bounded(body, m):
    """Is the match a whole operand-level expression (no tighter-binding neighbours)?"""
    before = body[:m.start()].rstrip()
    after = body[m.end():].lstrip()
    okb = (not before) or before[-1] in "(,=;{?:" or before.endswith(("&&", "||", "return"))
    oka = (not after) or after[0] in "),;?:" or after.startswith(("&&", "||"))
    return okb and oka


def m_commute(body, rnd):
    op = rnd.choice(COMMUT)
    pat = re.compile(rf"(?<![\w\]\)>.])({ATOM})\s*{re.escape(op)}\s*({ATOM})(?![\w\[(.]|->)")
    ms = [m for m in pat.finditer(body) if _bounded(body, m)]
    if not ms:
        return None
    m = rnd.choice(ms)
    return body[:m.start()] + f"{m.group(2)} {op} {m.group(1)}" + body[m.end():]


def _split_top(expr, ops):
    """Split expr at top-level binary ops in `ops` -> [(sign, term)]; None if unsafe."""
    terms, depth, cur, sign = [], 0, "", "+"
    i = 0
    while i < len(expr):
        c = expr[i]
        if c in "([":
            depth += 1
        elif c in ")]":
            depth -= 1
        if depth == 0 and c in ops and i > 0 and expr[i - 1] not in "-+*/=<>!&|^(e" and \
                not (c == "-" and i + 1 < len(expr) and expr[i + 1] == ">") and cur.strip():
            terms.append((sign, cur.strip()))
            sign, cur = c, ""
        else:
            cur += c
        i += 1
    if cur.strip():
        terms.append((sign, cur.strip()))
    if any(re.search(r"[?:<>=!&|]|^\s*$", t) and not re.search(r"->", t) for _, t in terms):
        if any(re.search(r"[?<>=!&|]", t.replace("->", "")) for _, t in terms):
            return None
    return terms


def m_commute_terms(body, rnd):
    """Reorder top-level terms of a + / - sum (or factors of a * product) in an assignment RHS
    or a parenthesised group: `a*b + c*d + e*f` -> `c*d + a*b + e*f`."""
    spots = []
    for m in re.finditer(r"(?<![=!<>+\-*/&|^])=(?!=)\s*([^;]+);", body):
        spots.append((m.start(1), m.end(1)))
    for m in re.finditer(r"\(", body):
        e = _cond_end(body, m.start())
        if e and e - m.start() > 6:
            spots.append((m.start() + 1, e - 1))
    rnd.shuffle(spots)
    for s0, s1 in spots:
        expr = body[s0:s1]
        ops = rnd.choice(["+-", "*"])
        if ops == "*" and len(_split_top(expr, "+-") or []) != 1:
            continue  # only reorder factors of a pure product
        terms = _split_top(expr, ops)
        if not terms or len(terms) < 2:
            continue
        i = rnd.randrange(len(terms) - 1)
        a, b = terms[i], terms[i + 1]
        if ops == "*" and "/" in (a[0], b[0]):
            continue
        terms[i], terms[i + 1] = b, a
        out = ""
        for k, (sg, t) in enumerate(terms):
            if k == 0:
                out = t if sg in "+*" else f"-{t}" if ops == "+-" else None
                if out is None:
                    break
            else:
                out += f" {sg} {t}"
        if out is None:
            continue
        return body[:s0] + out + body[s1:]
    return None


def _sum_spots(body):
    spots = []
    for m in re.finditer(r"(?<![=!<>+\-*/&|^])=(?!=)\s*([^;]+);", body):
        spots.append((m.start(1), m.end(1)))
    for m in re.finditer(r"\(", body):
        e = _cond_end(body, m.start())
        if e and e - m.start() > 6:
            spots.append((m.start() + 1, e - 1))
    return spots


def _reverse_sum(expr):
    terms = _split_top(expr, "+-")
    if not terms or len(terms) < 3 and not (len(terms) == 2 and terms[1][0] == "+") or terms[0][0] != "+":
        return None
    if any(sg == "-" for sg, _ in terms[1:]):
        return None
    return " + ".join(t for _, t in reversed(terms))


def m_reverse_sums(body, rnd):
    """Reverse the term order of one sum, or (30%) of every non-nested sum in the function."""
    spots = _sum_spots(body)
    good = []
    for s0, s1 in spots:
        r = _reverse_sum(body[s0:s1])
        if r and r != body[s0:s1]:
            good.append((s0, s1, r))
    if not good:
        return None
    if rnd.random() < 0.3:
        good.sort()
        chosen, last = [], -1
        for g in good:  # non-overlapping, outermost first
            if g[0] >= last:
                chosen.append(g)
                last = g[1]
    else:
        chosen = [rnd.choice(good)]
    for s0, s1, r in sorted(chosen, reverse=True):
        body = body[:s0] + r + body[s1:]
    return body


def m_flip_cmp(body, rnd):
    pat = re.compile(rf"({ATOM})\s*(<=|>=|<|>)\s*({ATOM})(?![\w\[(.]|->)")
    ms = [m for m in pat.finditer(body) if not re.search(r"(template|<\s*$)", body[max(0, m.start() - 10):m.start()])]
    ms = [m for m in ms if "->" not in m.group(0).replace(m.group(1), "").replace(m.group(3), "")]
    if not ms:
        return None
    m = rnd.choice(ms)
    return body[:m.start()] + f"{m.group(3)} {FLIP[m.group(2)]} {m.group(1)}" + body[m.end():]


def m_zero_cmp(body, rnd):
    opts = []
    for m in re.finditer(rf"\b(if|while)\s*\(\s*({ATOM})\s*!=\s*0\s*\)", body):
        opts.append((m, f"{m.group(1)} ({m.group(2)})"))
    for m in re.finditer(rf"\b(if|while)\s*\(\s*({ATOM})\s*==\s*0\s*\)", body):
        opts.append((m, f"{m.group(1)} (!{m.group(2)})"))
    for m in re.finditer(rf"\b(if|while)\s*\(\s*!({ATOM})\s*\)", body):
        opts.append((m, f"{m.group(1)} ({m.group(2)} == 0)"))
    for m in re.finditer(rf"\b(if|while)\s*\(\s*({ATOM})\s*\)", body):
        opts.append((m, f"{m.group(1)} ({m.group(2)} != 0)"))
    if not opts:
        return None
    m, r = rnd.choice(opts)
    return body[:m.start()] + r + body[m.end():]


def m_incr(body, rnd):
    opts = []
    for m in re.finditer(rf"(?<![\w+])({ATOM})(\+\+|--)(?=\s*[;)])", body):
        opts.append((m, f"{m.group(2)}{m.group(1)}"))
    for m in re.finditer(rf"(\+\+|--)({ATOM})(?=\s*[;)])", body):
        opts.append((m, f"{m.group(2)} {m.group(1)[0]}= 1"))
    for m in re.finditer(rf"(?<![\w>.])({ATOM})\s*([+\-])=\s*1(?=\s*[;)])", body):
        opts.append((m, f"{m.group(1)}{m.group(2)*2}"))
    if not opts:
        return None
    m, r = rnd.choice(opts)
    return body[:m.start()] + r + body[m.end():]


def m_compound(body, rnd):
    opts = []
    for m in re.finditer(rf"(?<![\w>.])({ATOM})\s*([+\-*&|^]|<<|>>)=\s*([^;]+);", body):
        opts.append((m, f"{m.group(1)} = {m.group(1)} {m.group(2)} ({m.group(3)});"))
    for m in re.finditer(rf"(?<![\w>.])({ATOM})\s*=\s*\1\s*([+\-*&|^]|<<|>>)\s*([^;]+);", body):
        opts.append((m, f"{m.group(1)} {m.group(2)}= {m.group(3)};"))
    if not opts:
        return None
    m, r = rnd.choice(opts)
    return body[:m.start()] + r + body[m.end():]


def _cond_end(body, i):
    """i at '(' -> index after matching ')'."""
    d = 0
    for k in range(i, len(body)):
        if body[k] == "(":
            d += 1
        elif body[k] == ")":
            d -= 1
            if d == 0:
                return k + 1
    return None


def m_invert_if(body, rnd):
    ms = list(re.finditer(r"\bif\s*\(", body))
    rnd.shuffle(ms)
    for m in ms:
        ce = _cond_end(body, m.end() - 1)
        if not ce:
            continue
        rest = body[ce:]
        tb = re.match(r"\s*\{", rest)
        if not tb:
            continue
        t0 = ce + tb.end() - 1
        t1 = match_brace(body, t0)
        if not t1:
            continue
        em = re.match(r"\s*else\s*\{", body[t1:])
        if not em:
            continue
        e0 = t1 + em.end() - 1
        e1 = match_brace(body, e0)
        if not e1:
            continue
        cond = body[m.end():ce - 1]
        return (body[:m.start()] + f"if (!({cond})) " + body[e0:e1] + " else " + body[t0:t1] + body[e1:])
    return None


def m_for_while(body, rnd):
    ms = list(re.finditer(r"\bfor\s*\(", body))
    if not ms:
        return None
    m = rnd.choice(ms)
    ce = _cond_end(body, m.end() - 1)
    if not ce:
        return None
    hdr = body[m.end():ce - 1]
    parts = hdr.split(";")
    if len(parts) != 3:
        return None
    init, cond, step = (p.strip() for p in parts)
    tb = re.match(r"\s*\{", body[ce:])
    if not tb or "continue" in body[ce:ce + 4000][:0]:
        return None
    t0 = ce + tb.end() - 1
    t1 = match_brace(body, t0)
    if not t1 or re.search(r"\bcontinue\b", body[t0:t1]):
        return None
    inner = body[t0 + 1:t1 - 1]
    new = (f"{init + ';' if init else ''} while ({cond or '1'}) {{{inner}"
           f"{'    ' + step + ';' if step else ''}\n}}")
    if re.match(rf"\s*(int|unsigned|long|short|char)\s", init or ""):
        new = "{ " + new + " }"
    return body[:m.start()] + new + body[t1:]


def m_swap_and(body, rnd):
    pat = re.compile(rf"\(\s*([^()&|]+?)\s*(&&|\|\|)\s*([^()&|]+?)\s*\)")
    ms = list(pat.finditer(body))
    if not ms:
        return None
    m = rnd.choice(ms)
    return body[:m.start()] + f"({m.group(3)} {m.group(2)} {m.group(1)})" + body[m.end():]


def m_swap_decl_type(body, rnd):
    ms = list(re.finditer(r"^(\s*)(int|unsigned int|unsigned|long|short|unsigned short|char|unsigned char)(\s+\w)", body, re.M))
    if not ms:
        return None
    m = rnd.choice(ms)
    alt = {"int": ["long", "unsigned int"], "unsigned int": ["int", "unsigned long"], "unsigned": ["int"],
           "long": ["int"], "short": ["int"], "unsigned short": ["int", "unsigned int"],
           "char": ["int"], "unsigned char": ["int", "unsigned int"]}[m.group(2)]
    return body[:m.start(2)] + rnd.choice(alt) + body[m.end(2):]


def m_merge_split_decl(body, rnd):
    """`int a = x;` -> `int a; a = x;` (moves where init happens). Only a real declaration: a type
    name (never a variable, member or keyword) separated from the new name by blanks or `*`."""
    ms = list(PR.DECL.finditer(body))
    known = set(PR.typed_names(body)) | set(PR.member_types())
    ms = [m for m in ms if m.group(5) and m.group(2) not in PR.KEYWORDS and m.group(2) not in known
          and not m.group(2).startswith(("m_", "g_")) and not _ctl_body(body.split("\n"), body.count("\n", 0, m.start()))]
    if not ms:
        return None
    m = rnd.choice(ms)
    ind = m.group(1)
    return body[:m.start()] + f"{ind}{m.group(2)}{m.group(3)}{m.group(4)};\n{ind}{m.group(4)} = {m.group(5).strip()};" + body[m.end():]


TYPEW = r"(?:const\s+)?(?:unsigned\s+|signed\s+)?[A-Za-z_]\w*(?:\s*::\s*\w+)*"


def m_decl_list(body, rnd):
    """`int a, b, c;` -> reorder names, or split into separate declarations."""
    ms = list(re.finditer(rf"^(\s*)({TYPEW})\s+(\**\s*{IDENT}(?:\s*,\s*\**\s*{IDENT})+)\s*;", body, re.M))
    ms = [m for m in ms if m.group(2) not in ("return", "delete", "else", "goto")]
    if not ms:
        return None
    m = rnd.choice(ms)
    names = [n.strip() for n in m.group(3).split(",")]
    ind = m.group(1).lstrip("\n")
    if rnd.random() < 0.5:
        i = rnd.randrange(len(names) - 1)
        names[i], names[i + 1] = names[i + 1], names[i]
        new = f"{m.group(1)}{m.group(2)} {', '.join(names)};"
    else:
        new = m.group(1) + ("\n" + ind).join(f"{m.group(2)} {n};" for n in names)
    return body[:m.start()] + new + body[m.end():]


def m_join_decls(body, rnd):
    """Two adjacent `T a;` `T b;` -> `T a, b;` (or the reverse order)."""
    ms = list(re.finditer(rf"^(\s*)({TYPEW})\s+(\**{IDENT});\n\s*\2\s+(\**{IDENT});", body, re.M))
    if not ms:
        return None
    m = rnd.choice(ms)
    a, b = (m.group(3), m.group(4)) if rnd.random() < 0.5 else (m.group(4), m.group(3))
    return body[:m.start()] + f"{m.group(1)}{m.group(2)} {a}, {b};" + body[m.end():]


def m_inline_temp(body, rnd):
    """`T v = expr;` with v used exactly once afterwards -> substitute (expr). Only a side-effect-free
    expr (no call, ++, assignment), none of whose variables is written before the use, nothing
    written to memory in between if it reads memory, and never into a loop."""
    ms = list(re.finditer(rf"^[ \t]*{TYPEW}[ \t]+\**[ \t]*({IDENT})[ \t]*=[ \t]*([^;\n]+);[ \t]*\n", body, re.M))
    ms = [m for m in ms if re.match(rf"[ \t]*(?:const\s+)?(?:unsigned\s+|signed\s+)?({IDENT})", m.group(0)).group(1) not in PR.KEYWORDS]
    rnd.shuffle(ms)
    for m in ms:
        v = m.group(1)
        expr = m.group(2)
        if not PR.pure(expr) or PR.has_call(expr):
            continue
        rest = body[m.end():]
        uses = list(re.finditer(rf"(?<![\w.>]){v}\b", rest))
        if len(uses) != 1 or len(list(re.finditer(rf"(?<![\w.>]){v}\b", body[:m.start()]))):
            continue
        u = uses[0]
        if re.match(r"\s*(=[^=]|\+\+|--|[+\-*/&|^]=)", rest[u.end():]) or rest[:u.start()].rstrip().endswith("&"):
            continue
        between = rest[:u.start()] + rest[u.start():rest.find(";", u.start()) + 1 or len(rest)]
        if re.search(r"\b(for|while|do|goto|case|default)\b", PR.code_only(rest[:u.start()])):
            continue  # the use runs a different number of times, or on another path
        ops = PR._idents(expr)
        if any(PR.WRITE(o).search(rest[:u.start()]) for o in ops):
            continue
        reads_mem = re.search(r"->|\.|\[|\*", expr) or any(o not in PR.typed_names(body) for o in ops)
        if reads_mem and (PR.has_call(rest[:u.start()]) or
                          any(not re.fullmatch(IDENT, w) for w in PR.writes(between))):
            continue
        rest = rest[:u.start()] + f"({m.group(2).strip()})" + rest[u.end():]
        return body[:m.start()] + rest
    return None


def m_scope(body, rnd):
    """Wrap 2-4 consecutive same-indent statements in a { } block."""
    lines, idx = stmt_lines(body)
    if len(idx) < 2:
        return None
    a = rnd.choice(idx)
    ind = len(lines[a]) - len(lines[a].lstrip())
    n = rnd.randint(2, 4)
    run = [a]
    while len(run) < n and run[-1] + 1 in idx and len(lines[run[-1] + 1]) - len(lines[run[-1] + 1].lstrip()) == ind:
        run.append(run[-1] + 1)
    if len(run) < 2:
        return None
    sp = " " * ind
    lines[run[0]] = sp + "{ " + lines[run[0]].lstrip()
    lines[run[-1]] = lines[run[-1]] + " }"
    return "\n".join(lines)


def m_ptr_index(body, rnd):
    """`p[i]` <-> `*(p + i)`."""
    opts = []
    for m in re.finditer(rf"(?<![\w\].>])({IDENT})\[([^\[\]]+)\]", body):
        opts.append((m, f"*({m.group(1)} + {m.group(2)})"))
    for m in re.finditer(rf"\*\(\s*({IDENT})\s*\+\s*([^()]+?)\)", body):
        opts.append((m, f"{m.group(1)}[{m.group(2)}]"))
    if not opts:
        return None
    m, r = rnd.choice(opts)
    return body[:m.start()] + r + body[m.end():]


MUTATIONS = [(m_decl_list, 3), (m_join_decls, 2), (m_inline_temp, 2), (m_scope, 1), (m_ptr_index, 1), (m_reverse_sums, 2), (m_commute_terms, 4), (m_swap_lines, 4), (m_move_line, 3), (m_commute, 4), (m_flip_cmp, 2), (m_zero_cmp, 2),
             (m_incr, 1), (m_compound, 1), (m_invert_if, 2), (m_for_while, 1), (m_swap_and, 1),
             (m_swap_decl_type, 1), (m_merge_split_decl, 2)]


# --regs: the register mutations plus the existing ones that also mostly move allocation.
REGS_MUTATIONS = PR.REG_MUTATIONS + [(m_merge_split_decl, 2), (m_decl_list, 2), (m_join_decls, 1),
                                     (m_inline_temp, 1), (m_scope, 1), (m_swap_lines, 1), (m_move_line, 1)]
ACTIVE = MUTATIONS


def mutate(body, rnd):
    """One random rewrite that passes PR.guard (always the brace-less-body check; in --regs mode also
    the call-sequence and dropped/added-write checks)."""
    fns = [f for f, w in ACTIVE for _ in range(w)]
    strict = ACTIVE is REGS_MUTATIONS
    for _ in range(20):
        r = rnd.choice(fns)(body, rnd)
        if r and r != body and PR.guard(body, r, strict):
            return r
    return None


# ---------------------------------------------------------------- compile

INLINE_KW = re.compile(r"\b(inline|__inline|__forceinline|template)\b")


def _blank(t):
    """Same number of newlines as t (so __LINE__ and #line numbering below stay unchanged)."""
    return "\n" * t.count("\n")


def isolate(text, addr, path=None):
    """The TU with every OTHER annotated function's body removed, line numbers unchanged: an
    out-of-class member definition (`X::f(...) {...}`) is dropped (the class declares it), a free
    function keeps its signature as a declaration. Kept: inline/__inline/__forceinline/template
    functions, functions the target names (callees), anything not annotated (helpers, globals, class
    definitions). Returns None if nothing could be removed. Whether the target compiles to the same
    bytes is checked by the caller (permute() compiles the base both ways and falls back)."""
    tsp = func_span(text, addr)
    if not tsp:
        return None
    tbody = text[tsp[0]:tsp[2]]
    cuts = []
    for m in V.ANNOT.finditer(text):
        a = int(m.group(2), 16)
        if a == addr:
            continue
        sp = func_span(text, a)
        if not sp or sp[0] != m.start():
            continue
        start, b0, b1 = sp
        if b0 < tsp[2] and b1 > tsp[0]:
            continue  # overlaps the target (should not happen)
        sig_lines = [l for l in text[start:b0].split("\n") if not l.strip().startswith("//")]
        sig = " ".join(l.split("//")[0] for l in sig_lines).strip()
        if not sig or INLINE_KW.search(sig) or "#" in sig:
            continue
        nm = V.NAME.search(sig)
        if not nm:
            continue
        name = nm.group(1)
        if re.search(rf"\b{re.escape(name.split('::')[-1])}\b", tbody):
            continue  # a callee: its body can change the caller's code (e.g. EH/unwind layout)
        if "naked" in sig.lower() and "::" not in name:  # a naked declaration is an error: drop it entirely
            cuts.append((b0, b1, None, start))
            continue
        if "::" in name:  # member function (or namespace-qualified): the class has the declaration
            if not re.search(rf"\b{re.escape(name.split('::')[0])}\b", text[:start]):
                continue
            cuts.append((b0, b1, None, start))
            continue
        if not re.search(r"\)\s*(?:const\s*)?(?:throw\s*\(\s*\)\s*)?$", sig):
            continue  # an initializer `T x[] = {...}` or similar, not a function body
        if re.search(r"\bstatic\b", sig) and re.search(rf"\b{re.escape(name)}\b", tbody):
            continue  # static callee: a declaration without a definition does not compile
        cuts.append((b0, b1, ";", start))
    if not cuts:
        return None
    out, last = [], 0
    for b0, b1, rep, start in sorted(cuts):
        if rep is None:  # drop the whole definition (signature included), keep the annotation lines
            sig0 = text.index("\n", start) + 1
            while text[sig0:].lstrip(" \t").startswith("//"):
                sig0 = text.index("\n", sig0) + 1
            out.append(text[last:sig0] + _blank(text[sig0:b1]))
        else:
            out.append(text[last:b0] + rep + _blank(text[b0:b1]))
        last = b1
    out.append(text[last:])
    return "".join(out)


_W = {}
BATCH = 1      # variants per cl.exe run (see --batch)
PER_TASK = 8   # variants a worker derives and scores per task
_W_BASE = [str(OUT / "tmp")]  # scratch base dir (main process; tmpfs when available)


def _winit(msvc, srcdir, flags, base=None):
    _W["msvc"] = Path(msvc)
    base = Path(base) if base else OUT / "tmp"
    base.mkdir(parents=True, exist_ok=True)
    _W["tmp"] = Path(tempfile.mkdtemp(prefix="perm", dir=base))
    import atexit
    atexit.register(shutil.rmtree, _W["tmp"], True)  # each worker removes only its own dir
    _W["srcdir"] = srcdir
    _W["flags"] = flags


def _cl(args, timeout):
    msvc = _W["msvc"]
    rel = lambda p: os.path.relpath(p, ROOT).replace("/", "\\")
    if "cl" not in _W:
        binname = next(n for n in ("Bin", "BIN", "bin") if (msvc / n).exists())
        _W["cl"] = str(next(p for p in (msvc / binname).iterdir() if p.name.lower() == "cl.exe"))
        inc = next((p for p in msvc.iterdir() if p.name.lower() == "include"), msvc / "Include")
        # cl.exe looks for its temp files in %TMP% and searches %PATH%, and wibo lists every
        # directory it looks in: a busy /tmp (10k+ entries) and a long PATH made each run ~70 ms
        # slower than the compile itself. A private empty TMP and PATH = the compiler's BIN only.
        tdir = _W["tmp"] / "t"
        tdir.mkdir(exist_ok=True)
        _W["env"] = dict(os.environ, INCLUDE=f"{rel(inc)};include", TMP=str(tdir), TEMP=str(tdir),
                         PATH=str(msvc / binname))
    cmd = [str(V.WIBO), _W["cl"], *_W["flags"].split(), "/Iinclude", f"/I{rel(ROOT / _W['srcdir'])}", *args]
    try:
        return subprocess.run(cmd, capture_output=True, text=True, env=_W["env"], cwd=ROOT, timeout=timeout)
    except subprocess.TimeoutExpired:
        return None


def compile_batch(texts, symname):
    """[(body, relocs) or None] for each variant text, compiled by ONE cl.exe run (start-up of
    wibo/cl/c1xx/c2 is ~25 ms, a large share of a small TU's compile). Runs in a worker process."""
    tmp = _W["tmp"]
    rel = lambda p: os.path.relpath(p, ROOT).replace("/", "\\")
    # Precompiled header for everything up to the last #include (identical for every variant of a
    # file): ~2.5x faster compiles, byte-identical code. #line keeps __LINE__ unchanged.
    srcs, pch, prefix = [], tmp / "v.pch", None
    for i, text in enumerate(texts):
        lines = text.split("\n")
        inc = [k for k, l in enumerate(lines) if l.lstrip().startswith("#include")]
        if inc and not os.environ.get("PERMUTE_NO_PCH"):
            k = inc[-1] + 1
            p = "\n".join(lines[:k])
            if prefix is None:
                prefix = p
            if p == prefix:
                lines[k:k] = ["#pragma hdrstop", f"#line {k + 1}"]
                text = "\n".join(lines)
            else:
                return [r for t in texts for r in compile_batch([t], symname)] if len(texts) > 1 else [None]
        src = tmp / f"v{i}.cpp"
        src.write_text(text)
        obj = tmp / f"v{i}.obj"
        if obj.exists():
            obj.unlink()
        srcs.append((src, obj))
    out = [None] * len(texts)
    todo = list(range(len(texts)))
    if prefix is not None and _W.get("pch_prefix") != prefix:
        _W["pch_prefix"] = None
        src, obj = srcs[0]
        r = _cl(["/Yc", f"/Fp{rel(pch)}", f"/Fo{rel(obj)}", rel(src)], 60)
        if r is None or r.returncode or not obj.exists():
            out[0] = None
        else:
            _W["pch_prefix"] = prefix
            out[0] = _pick(obj, symname)
        todo = todo[1:]
        if _W.get("pch_prefix") is None:  # creating the PCH failed: no PCH for the rest of this batch
            return out[:1] + [r for t in texts[1:] for r in _compile_nopch([t], symname)]
    if todo:
        pchflags = ["/Yu", f"/Fp{rel(pch)}"] if prefix is not None else []
        _batch(todo, srcs, pchflags, symname, out)
    return out


ERRFILE = re.compile(r"\b(v\d+)\.cpp(?:\(\d+\))?\s*:\s*(?:fatal\s+)?error\b", re.I)


def _batch(idx, srcs, pchflags, symname, out):
    """Compile srcs[idx] in one cl run. With /Yu, a compile error leaves c1xx in a bad state: the
    files after the bad one get bogus errors (or worse, bogus code) and cl usually crashes before code
    generation, so nothing from that run is used except the objs of files BEFORE the first file named
    in an error, and only if cl did not crash. The bad file is dropped and the rest recompiled; each
    failing variant costs one extra cl run."""
    rel = lambda p: os.path.relpath(p, ROOT).replace("/", "\\")
    idx = list(idx)
    while idx:
        for i in idx:
            if srcs[i][1].exists():
                srcs[i][1].unlink()
        r = _cl([*pchflags, f"/Fo{rel(_W['tmp'])}\\", *(rel(srcs[i][0]) for i in idx)], 60 + 15 * len(idx))
        if r is not None and r.returncode == 0 and all(srcs[i][1].exists() for i in idx):
            for i in idx:
                out[i] = _pick(srcs[i][1], symname)
            return
        if len(idx) == 1:
            return
        names = {srcs[i][0].stem: k for k, i in enumerate(idx)}
        m = next((m for m in ERRFILE.finditer(r.stdout if r is not None else "") if m.group(1) in names), None)
        if m is None:  # no file named (crash, timeout): bisect
            h = len(idx) // 2
            _batch(idx[:h], srcs, pchflags, symname, out)
            _batch(idx[h:], srcs, pchflags, symname, out)
            return
        k = names[m.group(1)]
        good = idx[:k]
        if r.returncode > 0:  # an orderly error exit: the objs before the bad file are sound
            for i in good:
                if srcs[i][1].exists():
                    out[i] = _pick(srcs[i][1], symname)
            good = [i for i in good if out[i] is None and not srcs[i][1].exists()]
        idx = good + idx[k + 1:]


def _compile_nopch(texts, symname):
    out = []
    for i, text in enumerate(texts):
        src, obj = _W["tmp"] / f"n{i}.cpp", _W["tmp"] / f"n{i}.obj"
        src.write_text(text)
        if obj.exists():
            obj.unlink()
        rel = lambda p: os.path.relpath(p, ROOT).replace("/", "\\")
        r = _cl([f"/Fo{rel(obj)}", rel(src)], 60)
        out.append(_pick(obj, symname) if r is not None and obj.exists() else None)
    return out


def _pick(obj, symname):
    funcs = V.coff_functions(obj)
    hit = [k for k in funcs if V.sym_matches(k, symname)]
    return funcs[hit[0]] if len(hit) == 1 else None


def compile_variant(text, symname):
    """-> (body, relocs) or None. Runs in a worker process."""
    return compile_batch([text], symname)[0]


# ---------------------------------------------------------------- worker tasks


def norm_key(body):
    """Hash of a body with whitespace inside lines normalised (line count kept: __LINE__)."""
    import hashlib
    t = "\n".join(" ".join(l.split()) for l in body.split("\n"))
    return hashlib.sha1(t.encode()).hexdigest()[:20]


def _target(spec):
    tg = _W.setdefault("targets", {})
    if spec not in tg:
        tg[spec] = Target(*spec)
    return tg[spec]


def score_texts(texts, symname, spec):
    """[distance or None] for whole-TU texts (worker)."""
    tgt = _target(spec)
    return [tgt.distance(*r) if r else None for r in compile_batch(texts, symname)]


class Cache:
    """Persistent (target context, normalised body) -> distance, in build/permute/cache.sqlite, so
    re-runs and parallel workers never compile a known variant twice."""

    def __init__(self, path):
        import sqlite3
        self.db = sqlite3.connect(str(path), timeout=30, check_same_thread=False)
        self.db.execute("PRAGMA journal_mode=WAL")
        self.db.execute("CREATE TABLE IF NOT EXISTS v (ctx TEXT, h TEXT, d REAL, PRIMARY KEY (ctx, h))")
        self.db.commit()

    def get(self, ctx, h):
        r = self.db.execute("SELECT d FROM v WHERE ctx=? AND h=?", (ctx, h)).fetchone()
        return r and (r[0] if r[0] >= 0 else None), r is not None

    def put(self, ctx, rows):
        self.db.executemany("INSERT OR REPLACE INTO v VALUES (?,?,?)",
                            [(ctx, h, -1.0 if d is None else d) for h, d in rows])
        self.db.commit()


def explore(job):
    """Worker task: derive job['n'] fresh variants from the beam (mutations run here, not in the
    parent, which would otherwise be the bottleneck), compile them in one batch and score them.
    -> [(distance or None, key, body, cached)]."""
    global ACTIVE
    ACTIVE = REGS_MUTATIONS if job["mode"] == "regs" else MUTATIONS
    PR.CTX["sig"] = job["sig"]
    rnd = random.Random(job["seed"])
    seen = _W.setdefault("seen", {}).setdefault(job["ctx"], set())
    if job.get("cache") and "cache" not in _W:
        try:
            _W["cache"] = Cache(job["cache"])
        except Exception:
            _W["cache"] = None
    cache = _W.get("cache")
    beam = job["parents"]
    fresh, out = [], []
    for i in range(job["n"] * 6):
        if len(fresh) >= job["n"]:
            break
        src = beam[(job["rr"] + i) % len(beam)] if i < len(beam) and rnd.random() < 0.5 else \
            beam[min(int(rnd.expovariate(1.5)), len(beam) - 1)]
        bd = src
        for _ in range(rnd.choice([1, 1, 1, 2, 2, 3])):
            bd = mutate(bd, rnd) or bd
        if bd == src:
            continue
        h = norm_key(bd)
        if h in seen:
            continue
        seen.add(h)
        if cache is not None:
            d, hit = cache.get(job["ctx"], h)
            if hit:
                out.append((d, h, bd, True))
                continue
        fresh.append((h, bd))
    if fresh:
        ctxs = _W.setdefault("ctxs", {})
        if job["ctx"] not in ctxs:  # the TU text around the body: sent once through a file, not per task
            d = json.loads(Path(job["ctxfile"]).read_text())
            ctxs.clear()
            ctxs[job["ctx"]] = (d["pre"], d["post"])
        pre, post = ctxs[job["ctx"]]
        texts = [pre + bd + post for _, bd in fresh]
        ds = [d for i in range(0, len(texts), BATCH)
              for d in score_texts(texts[i:i + BATCH], job["sym"], job["spec"])]
        out += [(d, h, bd, False) for (h, bd), d in zip(fresh, ds)]
    return out


# ---------------------------------------------------------------- search


def minimize(base, best, run):
    """Revert every part of best back to base that is not needed for the match. run(bodies) ->
    [(distance, body)]. Line hunks first, then token hunks, greedily."""
    from difflib import SequenceMatcher as SM
    for split in (lambda t: t.splitlines(keepends=True), lambda t: re.findall(r"\s+|\w+|.", t, re.S)):
        changed = True
        while changed:
            changed = False
            A, B = split(base), split(best)
            ops = [o for o in SM(None, A, B, autojunk=False).get_opcodes() if o[0] != "equal"]
            cands = []
            for tag, i1, i2, j1, j2 in ops:
                cands.append("".join(B[:j1] + A[i1:i2] + B[j2:]))
            for d, bd in run(cands):
                if d == 0:
                    best, changed = bd, True
                    break
    return best


BEAM = 8
SEEDS = []
MODE = "default"
CACHE = None  # path of the sqlite variant cache (None: --no-cache)


def best_path(mod, a, srcfile):
    """build/permute/<MOD>_<addr>.<file stem>.<pid>.best.cpp, plus <MOD>_<addr>.best.cpp -> it."""
    OUT.mkdir(parents=True, exist_ok=True)
    stem = re.sub(r"[^\w.-]", "_", Path(srcfile).stem)
    p = OUT / f"{mod}_{a}.{stem}.{os.getpid()}.best.cpp"
    return p, OUT / f"{mod}_{a}.best.cpp"


def link_latest(target, link):
    tmp = link.with_name(link.name + f".{os.getpid()}.tmp")
    if tmp.is_symlink() or tmp.exists():
        tmp.unlink()
    os.symlink(target.name, tmp)
    os.replace(tmp, link)


def permute(key, info, pool, seconds, rnd, log):
    mod, a = key.split(":")
    addr = int(a, 16)
    srcpath = ROOT / info["file"]
    text = srcpath.read_text()
    sp = func_span(text, addr)
    if not sp:
        log(f"{key}: function span not found in {info['file']}")
        return None
    start, b0, b1 = sp
    pre, base_body, post = text[:b0], text[b0:b1], text[b1:]
    sig = text[start:b0]
    names = {ad: n for m_, ad, n in V.annotated(srcpath) if m_ == mod}
    symname = names.get(addr)
    spec = (mod, addr, info.get("size") or 4096)
    nj = pool._max_workers

    def runner(p_, q_):
        def run(bodies):
            texts = [p_ + bd + q_ for bd in bodies]
            futs = [pool.submit(score_texts, texts[i:i + BATCH], symname, spec) for i in range(0, len(texts), BATCH)]
            ds = [d for f in futs for d in f.result()]
            return list(zip(ds, bodies))
        return run

    run_full = runner(pre, post)
    # Function-isolated TU: other annotated bodies removed (identical target code, ~1/3 of the time on
    # big files). Used only if the base compiles to the same bytes + relocs both ways.
    iso_text = None if os.environ.get("PERMUTE_NO_ISOLATE") else isolate(text, addr)
    ipre, ipost = pre, post
    if iso_text is not None:
        isp = func_span(iso_text, addr)
        ipre, ipost = iso_text[:isp[1]], iso_text[isp[2]:]
        rf = pool.submit(compile_batch, [pre + base_body + post, ipre + base_body + ipost], symname).result()
        if rf[0] is None or rf[0] != rf[1]:
            log(f"{key}: isolated compile differs from the full file; compiling the whole file")
            ipre, ipost = pre, post
            iso_text = None
    run = runner(ipre, ipost)
    (d0, _), = run([base_body])
    if d0 is None:
        log(f"{key}: base does not compile here")
        return None
    if d0 == 0:
        log(f"{key}: already matches; nothing to do")
        return {"key": key, "file": info["file"], "start": 0.0, "best": 0.0, "tried": 0, "cached": 0,
                "seconds": 0, "isolated": iso_text is not None, "matched": True}
    import hashlib
    ctx = hashlib.sha1("\0".join([key, _flags_of(pool), str(V.find_msvc()), ipre, ipost]).encode()).hexdigest()[:24]
    cache = None
    if CACHE:
        try:
            cache = Cache(CACHE)
        except Exception as e:
            log(f"{key}: cache unavailable ({e})")
    best_d, best = d0, base_body
    # Beam search: keep the BEAM best distinct variants alive and branch from all of them, so a
    # promising change is never lost because a different branch looked better for a moment.
    beam = [(d0, base_body)]
    for sf in SEEDS:  # extra starting points (variants an agent saved), same function, any file
        st = Path(sf).read_text()
        ssp = func_span(st, addr)
        if ssp:
            (sd, sb), = run([st[ssp[1]:ssp[2]]])
            if sd is not None:
                beam.append((sd, sb))
                log(f"{key}: seed {sf}: {sd:.2f}")
                if sd < best_d:
                    best_d, best = sd, sb
    beam.sort(key=lambda x: x[0])
    seen = {norm_key(bd) for _, bd in beam}
    t_start = time.time()
    t_end = t_start + seconds
    tried = cached = 0
    rr = 0
    from concurrent.futures import wait, FIRST_COMPLETED
    inflight = set()
    ctxfile = Path(_W_BASE[0]) / f"ctx-{ctx}.json"
    ctxfile.parent.mkdir(parents=True, exist_ok=True)
    ctxfile.write_text(json.dumps({"pre": ipre, "post": ipost}))

    def submit():
        nonlocal rr
        rr += 1
        job = {"ctxfile": str(ctxfile), "sym": symname, "spec": spec, "parents": [b for _, b in beam],
               "n": PER_TASK, "seed": rnd.getrandbits(32), "mode": MODE, "sig": sig, "ctx": ctx, "rr": rr,
               "cache": str(CACHE) if CACHE else None}
        inflight.add(pool.submit(explore, job))

    idle = 0
    while (time.time() < t_end and best_d > 0) or inflight:
        while time.time() < t_end and best_d > 0 and len(inflight) < nj + 1:
            submit()
        if not inflight:
            break
        done, _ = wait(inflight, timeout=max(0.1, t_end - time.time()) if time.time() < t_end else None,
                       return_when=FIRST_COMPLETED)
        rows = []
        for f in done:
            inflight.discard(f)
            res = f.result()
            if not res:
                idle += 1
            for d, h, bd, was_cached in res:
                if h in seen:
                    continue
                seen.add(h)
                if was_cached:
                    cached += 1
                else:
                    tried += 1
                    rows.append((h, d))
                if d is None:
                    continue
                if d < best_d:
                    best_d, best = d, bd
                    log(f"{key}: {d0:.2f} -> {d:.2f} (try {tried})")
                if len(beam) < BEAM or d <= beam[-1][0]:
                    beam.append((d, bd))
                    beam.sort(key=lambda x: x[0])
                    del beam[BEAM:]
        if cache and rows:
            cache.put(ctx, rows)
        if idle > 50 and time.time() < t_end:
            log(f"{key}: no new variants left to try")
            t_end = 0
    if best_d == 0 and iso_text is not None:
        (df, _), = run_full([best])
        if df != 0:  # never happened in validation; keep the isolated result out of src/ just in case
            log(f"{key}: isolated match does not match in the full file ({df}); not written")
            best_d = df if df is not None else 1e9
    if best_d == 0 and best != base_body:
        best = minimize(base_body, best, run)
        if iso_text is not None:
            (df, _), = run_full([best])
            if df != 0:
                log(f"{key}: minimised body does not match in the full file; not written")
                best_d = df if df is not None else 1e9
    res = {"key": key, "file": info["file"], "start": d0, "best": best_d, "tried": tried, "cached": cached,
           "seconds": round(time.time() - t_start, 1), "isolated": iso_text is not None, "matched": best_d == 0}
    if best_d < d0:
        bp, link = best_path(mod, a, info["file"])
        bp.write_text(best)
        link_latest(bp, link)
        res["best_file"] = str(bp.relative_to(ROOT))
    if best_d == 0:
        # write back only if the file did not change underneath us (agents share the worktree)
        now = srcpath.read_text()
        if now == text:
            srcpath.write_text(pre + best + post)
            log(f"{key}: MATCH written to {info['file']}")
        else:
            nsp = func_span(now, addr)
            if nsp and now[nsp[1]:nsp[2]] == base_body:
                srcpath.write_text(now[:nsp[1]] + best + now[nsp[2]:])
                log(f"{key}: MATCH written to {info['file']} (file had other edits)")
            else:
                log(f"{key}: MATCH but function changed meanwhile; see build/permute/")
                res["matched"] = "conflict"
    return res


def _flags_of(pool):
    return getattr(pool, "_permute_flags", "")


def wip_list(min_score):
    files = {}
    vdir = ROOT / "build" / ("verify" + V.OUTTAG)
    for p in vdir.rglob("*.json"):
        src = "src/" + str(p.relative_to(vdir))[:-5]
        if not (ROOT / src).exists():
            continue  # stale result for a removed/renamed source file
        for k, v in json.loads(p.read_text()).items():
            if v.get("status") in ("wip", "equiv") and v.get("score", 0) >= min_score and "error" not in v:
                files[k] = {"file": src, "size": v.get("size"), "score": v["score"]}
    return files


def tidy(keys, jobs):
    """Minimise already-written permuter matches against the HEAD version of the function."""
    msvc = V.find_msvc()
    for k in keys:
        mod, a = k.split(":")
        addr = int(a, 16)
        hit = [p for p in (ROOT / "src").rglob("*.cpp") if re.search(r"FUNCTION:\s*%s\s+0x0*%x\b" % (mod, addr), p.read_text(), re.I)]
        if len(hit) != 1:
            print(k, "not found")
            continue
        srcpath = hit[0]
        rel = str(srcpath.relative_to(ROOT))
        text = srcpath.read_text()
        head = subprocess.run(["git", "show", f"HEAD:{rel}"], capture_output=True, text=True, cwd=ROOT).stdout
        sp, hp = func_span(text, addr), func_span(head, addr)
        pre, cur, post = text[:sp[1]], text[sp[1]:sp[2]], text[sp[2]:]
        base = head[hp[1]:hp[2]]
        names = {ad: n for m_, ad, n in V.annotated(srcpath) if m_ == mod}
        tgt = Target(mod, addr, 4096)
        with ProcessPoolExecutor(jobs, initializer=_winit,
                                 initargs=(str(msvc), str(srcpath.parent.relative_to(ROOT)), V.flags_for(srcpath))) as pool:
            def run(bodies):
                fs = [pool.submit(compile_variant, pre + b + post, names.get(addr)) for b in bodies]
                return [((tgt.distance(*r) if r else None), b) for b, r in zip(bodies, (f.result() for f in fs))]
            if run([cur])[0][0] != 0:
                print(k, "current body does not match; skipped")
                continue
            new = minimize(base, cur, run)
        srcpath.write_text(pre + new + post)
        print(k, f"tidied: {len(cur)} -> {len(new)} chars, diff vs HEAD now", sum(1 for x, y in zip(new.splitlines(), base.splitlines()) if x != y), "lines")


def free_cores():
    """Cores not busy right now (8 cores, load 5 -> 3), at least 1."""
    n = os.cpu_count() or 1
    try:
        load = os.getloadavg()[0]
    except OSError:
        load = 0
    return max(1, int(round(n - load)))


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("targets", nargs="*", help="MOD:0xADDR")
    ap.add_argument("--all", action="store_true")
    ap.add_argument("--min-score", type=float, default=0.0)
    ap.add_argument("--time", type=float, default=180, help="seconds per function")
    ap.add_argument("--jobs", type=int, default=None,
                    help="worker processes in total (default: free cores = cores - load average)")
    ap.add_argument("--seed", type=int, default=None)
    ap.add_argument("--beam", type=int, default=8, help="number of variants kept alive and branched from")
    ap.add_argument("--batch", type=int, default=1,
                    help="variants per cl.exe run (1..20). >1 only pays when nearly every variant compiles: "
                         "after an error cl must be rerun without the bad file")
    ap.add_argument("--per-target", type=int, default=2,
                    help="workers per function when several functions are given: functions run side by "
                         "side, --jobs/--per-target at a time")
    ap.add_argument("--no-cache", action="store_true", help="do not read/write build/permute/cache.sqlite")
    ap.add_argument("--seed-from", nargs="*", default=[], help="source files holding saved variants of the function to start from too")
    ap.add_argument("--resume", action="store_true", help="skip functions already in results.jsonl")
    ap.add_argument("--tidy", action="store_true",
                    help="for the given targets, minimise the diff of the current (matching) body against git HEAD")
    ap.add_argument("--skip", default="", help="comma-separated src path prefixes to skip")
    ap.add_argument("--regs", action="store_true", help="register-allocation mutations (tools/permute_regs.py)")
    ap.add_argument("--file", default=None, help="permute the target(s) in this file (e.g. a scratch copy) instead of src/")
    ap.add_argument("--flags-from", default=None, help="src/ file whose compile flags a --file scratch copy uses")
    a = ap.parse_args()
    global ACTIVE, MODE, BATCH, CACHE
    if a.regs:
        ACTIVE, MODE = REGS_MUTATIONS, "regs"
    BATCH = max(1, min(20, a.batch))  # cl.exe under wibo crashes on its second group of 20 files
    CACHE = None if a.no_cache else OUT / "cache.sqlite"
    if a.flags_from:
        V.FLAGS_FROM_CLI = a.flags_from
    jobs = a.jobs or free_cores()
    (OUT / "tmp").mkdir(parents=True, exist_ok=True)
    wl = wip_list(a.min_score)
    keys = list(wl) if a.all else [f"{t.split(':')[0].upper()}:{int(t.split(':')[1], 16):#010x}" for t in a.targets]
    skip = [s for s in a.skip.split(",") if s]
    if a.tidy:
        return tidy(keys, jobs)
    if a.resume and (OUT / "results.jsonl").exists():
        done = {json.loads(l)["key"] for l in (OUT / "results.jsonl").read_text().splitlines() if l.strip()}
        keys = [k for k in keys if k not in done]
    if a.file:
        fp = Path(a.file).resolve()
        if not fp.exists():
            sys.exit(f"error: {a.file} does not exist")
        if not V.in_src(fp) and not os.environ.get("THRILLRIDE_FLAGS") and V.origin_for(fp, strict=False) is None:
            sys.exit(f"error: {a.file} is outside src/ and no src/ origin was found for its compile flags. "
                     f"Pass --flags-from src/<folder>/x.cpp or add a `// FLAGS-FROM: src/<folder>/x.cpp` line.")
        rel = str(fp.relative_to(ROOT)) if fp.is_relative_to(ROOT) else str(fp)
        wl = {k: {"file": rel, "size": (wl.get(k) or {}).get("size"), "score": (wl.get(k) or {}).get("score", 0.5)}
              for k in keys}
    keys = [k for k in keys if k in wl and not any(wl[k]["file"].startswith(s) for s in skip)]
    # small, close functions first: they are the ones the permuter actually flips
    keys.sort(key=lambda k: (wl[k]["size"] or 9999) / max(wl[k]["score"], 0.05) ** 4)
    msvc = V.find_msvc()
    logf = (OUT / "log.txt").open("a")
    import threading
    lock = threading.Lock()

    def log(s):
        line = time.strftime("%H:%M:%S ") + s
        with lock:
            print(line, flush=True)
            logf.write(line + "\n")
            logf.flush()

    slots = max(1, min(len(keys), jobs // max(1, a.per_target))) if len(keys) > 1 else 1
    per = [jobs // slots + (1 if i < jobs % slots else 0) for i in range(slots)]
    log(f"permuting {len(keys)} functions with {msvc}, {a.time:.0f}s each, {jobs} workers "
        f"({slots} at a time), batch {BATCH}")
    global BEAM, SEEDS
    BEAM, SEEDS = max(1, a.beam), a.seed_from
    master = random.Random(a.seed)
    seeds = {k: master.getrandbits(64) for k in keys}
    shm = Path("/dev/shm")
    base = shm / f"thrillride-permute-{os.getpid()}" if shm.is_dir() and os.access(shm, os.W_OK) \
        and not os.environ.get("PERMUTE_NO_SHM") else OUT / "tmp"
    results = []
    queue = list(keys)
    import atexit
    if base != OUT / "tmp":
        atexit.register(shutil.rmtree, base, True)
    _W_BASE[0] = str(base)

    def slot(i):
        while True:
            with lock:
                if not queue:
                    return
                k = queue.pop(0)
            f = wl[k]["file"]
            org = V.origin_for(ROOT / f) or (ROOT / f)  # a scratch copy includes from its origin's folder
            srcdir = str(org.parent)
            flags = V.flags_for(ROOT / f)
            with ProcessPoolExecutor(per[i], initializer=_winit, initargs=(str(msvc), srcdir, flags, str(base))) as pool:
                pool._permute_flags = flags
                try:
                    r = permute(k, wl[k], pool, a.time, random.Random(seeds[k]), log)
                except Exception as e:  # never let one function kill an overnight run
                    import traceback
                    log(f"{k}: ERROR {type(e).__name__}: {e}\n{traceback.format_exc()}")
                    r = None
            if r:
                with lock:
                    results.append(r)
                    with (OUT / "results.jsonl").open("a") as rf:
                        rf.write(json.dumps(r) + "\n")
                log(f"{k}: done {r['start']:.2f} -> {r['best']:.2f}, {r['tried']} variants "
                    f"in {r['seconds']:.0f}s ({r['tried'] / max(r['seconds'], 1):.1f}/s, {r['cached']} cached), isolated={r['isolated']}, "
                    f"matched={r['matched']}")

    ths = [threading.Thread(target=slot, args=(i,)) for i in range(slots)]
    for t in ths:
        t.start()
    for t in ths:
        t.join()
    log(f"finished: {sum(1 for r in results if r['matched'] is True)} matched of {len(results)}")


if __name__ == "__main__":
    main()
