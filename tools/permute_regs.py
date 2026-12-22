"""Register-allocation mutations for tools/permute.py --regs.

Each m_*(body, rnd) takes the function body text (from its opening '{' to the matching '}') and
returns a rewritten body or None. They aim at what moves MSVC6's register/stack-slot choices without
changing behaviour (see BRIEF.md wave 12-16 idioms): source reference weight ((void)x), temps
(split a reused temp / introduce one), declaration order and scope of locals, reference locals for
member arrays, derived loop counters, and zero-init order/chaining. Every variant is compiled and
scored; one that does not compile is dropped, so the rewrites only need to be plausible, not
type-checked. A match found this way is still a source change: read it before keeping it.

CTX["sig"] is set by permute.py to the function's signature text (for parameter names/types).
"""
import re
from functools import lru_cache
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
CTX = {"sig": ""}

IDENT = r"[A-Za-z_]\w*"
ATOM = rf"(?:{IDENT}(?:(?:->|\.){IDENT}|\[[^\[\]]+\])*|\d+(?:\.\d*)?f?|0x[0-9a-fA-F]+)"
CONST = r"(?:-?\d+(?:\.\d*)?f?|-?0x[0-9a-fA-F]+|true|false|NULL|0L)"
BUILTIN = {"int", "unsigned", "signed", "long", "short", "char", "bool", "float", "double",
           "BOOL", "DWORD", "WORD", "BYTE", "UINT", "LONG"}
KEYWORDS = {"return", "delete", "else", "goto", "case", "default", "if", "while", "for", "do",
            "switch", "break", "continue", "new", "sizeof", "throw", "typedef", "using"}
SEP = r"(?:[ \t]+\**[ \t]*|[ \t]*\*+[ \t]*)"  # between a type and a declared name (never empty)
DECL = re.compile(rf"^([ \t]*)((?:unsigned[ \t]+|signed[ \t]+)?{IDENT}(?:::{IDENT})*)({SEP})({IDENT})[ \t]*(?:=[ \t]*([^;\n]+))?;[ \t]*$", re.M)
WRITE = lambda v: re.compile(rf"(?<![\w.>]){re.escape(v)}\s*(?:=(?!=)|\+\+|--|[-+*/&|^%]=|<<=|>>=)|(?:\+\+|--)\s*{re.escape(v)}\b|&\s*{re.escape(v)}\b(?!\s*[&)])")


# ---------------------------------------------------------------- structure helpers


def blocks(body):
    """[(open, close)] index pairs of every {...} in body (strings/comments skipped)."""
    out, st, k, n = [], [], 0, len(body)
    while k < n:
        if body.startswith("//", k):
            e = body.find("\n", k)
            k = n if e < 0 else e
            continue
        if body.startswith("/*", k):
            e = body.find("*/", k)
            k = n if e < 0 else e + 2
            continue
        c = body[k]
        if c in "\"'":
            k += 1
            while k < n and body[k] != c:
                k += 2 if body[k] == "\\" else 1
        elif c == "{":
            st.append(k)
        elif c == "}" and st:
            out.append((st.pop(), k))
        k += 1
    return out


def stack_at(bl, pos):
    return sorted(o for o, c in bl if o < pos <= c)


def enclosing(bl, pos):
    s = [(o, c) for o, c in bl if o < pos <= c]
    return max(s) if s else None


def comment_spans(body):
    return [(m.start(), m.end()) for m in re.finditer(r"//[^\n]*|/\*.*?\*/", body, re.S)]


def in_comment(spans, pos):
    return any(a <= pos < b for a, b in spans)


def uses(body, v, start=0, end=None):
    cs = comment_spans(body)
    return [m for m in re.finditer(rf"(?<![\w.>]){re.escape(v)}\b(?!\s*::)", body[:end] if end else body)
            if m.start() >= start and not in_comment(cs, m.start())]


def typed_names(body):
    """{name: type} for parameters and simple local declarations (type includes '*'s)."""
    out = {}
    sig = CTX.get("sig", "")
    m = re.search(r"\(([^()]*)\)\s*(?:const\s*)?$", sig.strip())
    if m:
        for p in m.group(1).split(","):
            pm = re.match(rf"\s*(?:const\s+)?((?:unsigned\s+|signed\s+)?{IDENT}(?:::{IDENT})*)\s*(\**)\s*&?\s*({IDENT})\s*$", p)
            if pm and pm.group(1) not in KEYWORDS:
                out[pm.group(3)] = pm.group(1) + pm.group(2)
    for d in DECL.finditer(body):
        if d.group(2) not in KEYWORDS:
            out.setdefault(d.group(4), d.group(2) + d.group(3).replace(" ", "").replace("\t", ""))
    return out


def line_bounds(body, pos):
    a = body.rfind("\n", 0, pos) + 1
    b = body.find("\n", pos)
    return a, (len(body) if b < 0 else b)


def stmt_line_starts(body):
    """Start offsets of lines that are a complete simple statement (end with ';', balanced parens)."""
    out, off = [], 0
    for ln in body.split("\n"):
        t = ln.strip()
        if t.endswith(";") and ln.count("(") == ln.count(")") and not t.startswith(("for", "}")) \
                and "{" not in t and "}" not in t:
            out.append(off)
        off += len(ln) + 1
    return out


def indent_of(body, pos):
    a, _ = line_bounds(body, pos)
    return re.match(r"[ \t]*", body[a:]).group(0)


def after_ctl(body, pos):
    """Is the line at pos the unbraced body of an if/else/for/while (so it must not be split, removed,
    or preceded by an inserted statement)?"""
    a = line_bounds(body, pos)[0]
    prev = body[:a].rstrip()
    pl = prev[prev.rfind("\n") + 1:].strip()
    return bool(re.match(r"(\}\s*)?(if|else|for|while)\b", pl)) and not pl.endswith(("{", ";", "}"))


def pure(expr):
    return not re.search(r"\w\s*\(|\+\+|--|(?<![=!<>])=(?!=)", expr)


# ---------------------------------------------------------------- mutations


def m_void_ref(body, rnd):
    """Add a no-code `(void)x;` reference (a local, parameter or field read), or remove one."""
    voids = list(re.finditer(r"^[ \t]*\(void\)[^;\n]*;[ \t]*\n", body, re.M))
    voids = [m for m in voids if not after_ctl(body, m.start())]
    if voids and rnd.random() < 0.3:
        m = rnd.choice(voids)
        return body[:m.start()] + body[m.end():]
    names = list(typed_names(body))
    fields = list({m.group(0) for m in re.finditer(rf"\b{IDENT}(?:->|\.){IDENT}\b(?!\s*\()", body)})
    pool = names + fields
    if not pool:
        return None
    x = rnd.choice(pool)
    first = re.search(rf"(?<![\w.>]){re.escape(x)}\b", body)
    lo = first.end() if first else 0
    # stay inside the block where x (or the object of a field read) is first seen: a block-local
    # pointer is out of scope after its block
    blk = enclosing(blocks(body), lo) or (0, len(body))
    starts = [s for s in stmt_line_starts(body) if s >= line_bounds(body, lo)[0] and blk[0] < s < blk[1]
              and not after_ctl(body, s)]
    if not starts:
        return None
    s = rnd.choice(starts)
    _, e = line_bounds(body, s)
    return body[:e + 1] + f"{indent_of(body, s)}(void){x};\n" + body[e + 1:]


def m_split_temp(body, rnd):
    """Drop a temp and write its (side-effect-free) expression at each use: `int d = a - b; if (d > 0)
    s = d;` -> `if (a - b > 0) s = a - b;`. A later plain reassignment of the temp becomes a fresh
    declaration in its own block. Uses inside a block (loop) that holds the reassignment but not the
    definition are never rewritten."""
    bl = blocks(body)
    cands = []
    for m in DECL.finditer(body):
        if m.group(2) in KEYWORDS or not m.group(5) or "[" in m.group(4):
            continue
        cands.append(("decl", m))
    for m in re.finditer(rf"^([ \t]*)({IDENT})\s*=(?!=)\s*([^;]+);[ \t]*$", body, re.M):
        cands.append(("asg", m))
    rnd.shuffle(cands)
    for kind, m in cands[:12]:
        if kind == "decl":
            typ, v, expr = m.group(2) + m.group(3).strip(), m.group(4), m.group(5).strip()
        else:
            typ, v, expr = None, m.group(2), m.group(3).strip()
        if not pure(expr) or re.search(rf"(?<![\w.>]){re.escape(v)}\b", expr) or after_ctl(body, m.start()):
            continue
        if kind == "asg" and v not in typed_names(body):
            continue  # a member/global: its stored value is visible to callees and after return
        blk = enclosing(bl, m.start())
        if not blk:
            continue
        # region: up to the next write of v, else the end of the defining block
        w = WRITE(v).search(body, m.end())
        end = blk[1]
        reasg = None
        if w and w.start() < end:
            end = w.start()
            reasg = w
        if reasg is not None and not re.match(rf"{re.escape(v)}\s*=(?!=)", body[reasg.start():]):
            continue  # compound write / ++ / address taken: needs the old value
        if kind == "asg" and (not reasg or enclosing(bl, reasg.start()) != blk):
            continue  # removing a plain assignment is only safe when it is overwritten in the same block
        us = uses(body, v, m.end(), end)
        if not us:
            continue
        span = code_only(body[m.end():us[-1].start()])
        if re.search(r"\b(case|default)\b[^;:]*:", span) or re.search(r"\bgoto\b", span):
            continue  # a use reachable from another switch case / label sees another value
        # a use inside a loop that does not hold the definition: operands written anywhere in the loop
        # (even after the use) change the value on the next iteration
        loops = [b for b in bl if not (b[0] < m.start() <= b[1]) and any(b[0] < u.start() <= b[1] for u in us)
                 and re.match(r"[ \t]*(?:\}\s*)?(for|while|do)\b", body[line_bounds(body, b[0])[0]:])]
        if loops:
            continue
        inner = [b for b in bl if reasg and b[0] < reasg.start() <= b[1] and not (b[0] < m.start() <= b[1])]
        if any(b[0] < u.start() <= b[1] for u in us for b in inner):
            continue
        ops = set(re.findall(rf"(?<![\w.>]){IDENT}", expr)) - KEYWORDS
        seg = body[m.end():us[-1].start()]
        if any(WRITE(o).search(seg) for o in ops):
            continue
        if re.search(r"->|\.|\[|\*", expr) and re.search(r"\w\s*\(", seg):
            continue  # a call could change memory the expression reads
        rep = expr if re.fullmatch(ATOM, expr) else f"({expr})"
        # Keep the reassignment's own statement; give it a declaration if v's declaration goes away.
        out = body
        if reasg is not None and kind == "decl":
            rm = re.match(rf"{re.escape(v)}\s*=(?!=)", body[reasg.start():])
            if not rm:
                continue
            out = out[:reasg.start()] + f"{typ} " + out[reasg.start():]
        elif kind == "decl" and uses(body, v, end):
            continue  # v read after the defining block's end?? (should not happen) - be safe
        for u in reversed(us):
            out = out[:u.start()] + rep + out[u.end():]
        a, e = line_bounds(out, m.start())
        out = out[:a] + out[e + 1:]
        return out
    return None


def m_intro_temp(body, rnd):
    """Introduce a temp for an expression written at least twice: `if (a - b > 0) s = a - b;` ->
    `int t = a - b; if (t > 0) s = t;` (operands: typed locals/params or constants)."""
    tn = typed_names(body)
    pat = re.compile(rf"(?<![\w.>\])])({IDENT}|\d+)\s*([-+*&|^]|<<|>>)\s*({IDENT}|\d+)(?![\w(\[.]|->)")
    groups = {}
    for m in pat.finditer(body):
        a, op, b = m.groups()
        if not all(x.isdigit() or x in tn for x in (a, b)) or (a.isdigit() and b.isdigit()):
            continue
        groups.setdefault(f"{a} {op} {b}", []).append(m)
    multi = [(k, v) for k, v in groups.items() if len(v) >= 2]
    if not multi:
        return None
    key, ms = rnd.choice(multi)
    a, op, b = ms[0].groups()
    types = [tn.get(x, "int") for x in (a, b)]
    if any("*" in t for t in types):
        return None
    typ = "double" if "double" in types else "float" if "float" in types else \
        "unsigned int" if any(t.startswith("unsigned") for t in types) else "int"
    bl = blocks(body)
    blk = enclosing(bl, ms[0].start())
    first_line = line_bounds(body, ms[0].start())[0]
    if after_ctl(body, first_line):
        return None
    if first_line not in stmt_line_starts(body) and not re.match(r"[ \t]*(if|while|return)\b", body[first_line:]):
        return None
    reps = []
    for m in ms:
        if not (blk[0] < m.start() <= blk[1]):
            break
        if any(WRITE(x).search(body, ms[0].start(), m.start()) for x in (a, b) if not x.isdigit()):
            break
        reps.append(m)
    if len(reps) < 2:
        return None
    if re.search(r"\b(for|while|do|case|default|goto)\b", code_only(body[first_line:reps[-1].end()])):
        return None  # a loop condition / later iteration would see the value from before the loop
    t = "t_" + re.sub(r"\W", "", a)[:6] + str(rnd.randrange(100))
    out = body
    for m in reversed(reps):
        before = out[:m.start()].rstrip()
        after = out[m.end():].lstrip()
        tight = before[-1:] in "*/%" or before.endswith(("-", "<<", ">>")) or after[:1] in "*/%"
        if tight:
            return None
        out = out[:m.start()] + t + out[m.end():]
    ind = indent_of(body, first_line)
    return out[:first_line] + f"{ind}{typ} {t} = {key};\n" + out[first_line:]


def _const_lines(body):
    """Lines that are a constant init (`[T] x = K;`, `x.f = K;`) or a bare declaration `T x;`."""
    out = []
    for m in re.finditer(rf"^([ \t]*)(?:((?:unsigned[ \t]+|signed[ \t]+)?{IDENT}){SEP})?({ATOM})[ \t]*=[ \t]*{CONST}[ \t]*;[ \t]*$", body, re.M):
        if m.group(2) in KEYWORDS:
            continue
        base = re.match(IDENT, m.group(3)).group(0)
        if (not m.group(2) and base not in typed_names(body)) or re.search(rf"&\s*{re.escape(base)}\b", body):
            continue  # a member/global, or an address-taken local: a call in between could read it
        out.append((m.start(), m.end(), base, m.group(1)))
    for m in re.finditer(rf"^([ \t]*)((?:unsigned[ \t]+|signed[ \t]+)?{IDENT}){SEP}({IDENT})[ \t]*;[ \t]*$", body, re.M):
        if m.group(2) not in KEYWORDS:
            out.append((m.start(), m.end(), m.group(3), m.group(1)))
    return out


def m_decl_move(body, rnd):
    """Move a constant init / bare declaration to another spot among the simple statements around it
    (never across a line that mentions the variable or across a brace): zero-init order sweeps and
    declaration-order moves."""
    cl = _const_lines(body)
    if not cl:
        return None
    s, e, base, ind = rnd.choice(cl)
    lines = body.split("\n")
    offs, o = [], 0
    for ln in lines:
        offs.append(o)
        o += len(ln) + 1
    li = offs.index(s)

    def ok(k):
        ln = lines[k]
        t = ln.strip()
        return (ln.startswith(ind) and not ln[len(ind):len(ind) + 1].isspace() and t.endswith(";")
                and "{" not in t and "}" not in t and not re.match(r"(return|break|continue|goto|case|default)\b", t)
                and not re.search(rf"(?<![\w.>]){re.escape(base)}\b", ln)
                and not re.match(r"\s*(if|else|for|while)\b", lines[k - 1] if k > 0 else ""))
    lo = li
    while lo - 1 > 0 and ok(lo - 1):
        lo -= 1
    hi = li
    while hi + 1 < len(lines) - 1 and ok(hi + 1):
        hi += 1
    if re.match(r"\s*(if|else|for|while)\b", lines[li - 1] if li > 0 else ""):
        return None
    targets = [k for k in range(lo, hi + 1) if k != li]
    if not targets:
        return None
    k = rnd.choice(targets)
    ln = lines.pop(li)
    lines.insert(k, ln)
    return "\n".join(lines)


def m_chain_zero(body, rnd):
    """`a = b = 0;` <-> `a = 0; b = 0;` (either order)."""
    opts = []
    for m in re.finditer(rf"^([ \t]*)({ATOM})\s*=\s*({ATOM})\s*=\s*({CONST})\s*;", body, re.M):
        i, a, b, k = m.groups()
        if after_ctl(body, m.start()):
            continue
        opts.append((m, f"{i}{a} = {k};\n{i}{b} = {k};" if rnd.random() < 0.5 else f"{i}{b} = {k};\n{i}{a} = {k};"))
    for m in re.finditer(rf"^([ \t]*)({ATOM})\s*=\s*(-?\d+|0x[0-9a-fA-F]+)\s*;[ \t]*\n\1({ATOM})\s*=\s*\3\s*;", body, re.M):
        i, a, k, b = m.groups()
        if after_ctl(body, m.start()):
            continue
        if typed_names(body).get(a, "").split("*")[0] in KEYWORDS:
            continue
        opts.append((m, f"{i}{a} = {b} = {k};" if rnd.random() < 0.5 else f"{i}{b} = {a} = {k};"))
    if not opts:
        return None
    m, r = rnd.choice(opts)
    return body[:m.start()] + r + body[m.end():]


def m_scope_move(body, rnd):
    """Hoist a block-local declaration to function scope (`T x = e;` -> `x = e;` + `T x;` at the top),
    or sink a function-scope bare declaration into the innermost block holding all its uses."""
    bl = blocks(body)
    top = min(bl)[0] if bl else None
    if top is None:
        return None
    opts = []
    for m in DECL.finditer(body):
        typ, star, v, init = m.group(2), m.group(3).strip(), m.group(4), m.group(5)
        if typ in KEYWORDS or (typ not in BUILTIN and not star and typ.split()[-1] not in BUILTIN):
            continue
        st = stack_at(bl, m.start())
        if len(st) >= 2:
            opts.append(("hoist", m, typ + (" " + star if star else ""), v, init))
        elif len(st) == 1 and init is None:
            opts.append(("sink", m, typ + (" " + star if star else ""), v, init))
    rnd.shuffle(opts)
    for kind, m, typ, v, init in opts:
        if kind == "hoist":
            ind = m.group(1)
            rep = f"{ind}{v} = {init.strip()};" if init else None
            out = body[:m.start()] + (rep + body[m.end():] if rep else body[m.end() + 1:])
            nl = out.find("\n", top) + 1
            return out[:nl] + f"    {typ} {v};\n" + out[nl:]
        us = uses(body, v, m.end())
        if not us:
            continue
        stacks = [stack_at(bl, u.start()) for u in us]
        common = stacks[0]
        for s in stacks[1:]:
            k = 0
            while k < min(len(common), len(s)) and common[k] == s[k]:
                k += 1
            common = common[:k]
        if len(common) < 2:
            continue
        blk_open = common[-1]
        first = body[us[0].start():]
        if not re.match(rf"{re.escape(v)}\s*=(?!=)", first) or stack_at(bl, us[0].start()) != common \
                or after_ctl(body, us[0].start()):
            continue  # the first use must be an unconditional assignment in that block
        out = body[:m.start()] + body[m.end() + 1:]
        shift = len(body) - len(out)
        bo = blk_open - shift if blk_open > m.start() else blk_open
        nl = out.find("\n", bo) + 1
        ind = indent_of(out, us[0].start() - shift)
        return out[:nl] + f"{ind}{typ} {v};\n" + out[nl:]
    return None


_MEMBER_TYPES = None


def member_types():
    """{member name: set(pointer types)} from include/**.h declarations like `PBWire* m_wires;`."""
    global _MEMBER_TYPES
    if _MEMBER_TYPES is None:
        _MEMBER_TYPES = {}
        pat = re.compile(rf"^\s*((?:unsigned\s+|signed\s+|struct\s+|class\s+)?{IDENT}(?:::{IDENT})*)\s*(\*+)\s*({IDENT})\s*;", re.M)
        for h in (ROOT / "include").rglob("*.h"):
            for m in pat.finditer(h.read_text(errors="replace")):
                if m.group(1).split()[-1] not in KEYWORDS:
                    _MEMBER_TYPES.setdefault(m.group(3), set()).add(m.group(1).split()[-1] + m.group(2))
    return _MEMBER_TYPES


def m_ref_local(body, rnd):
    """Read a member array through a reference local: `m_wires[i].x` -> `PBWire*& w = m_wires; ... w[i].x`
    (declared before the first use's statement or before an enclosing loop header)."""
    mt = member_types()
    opts = []
    cs = comment_spans(body)
    for m in re.finditer(rf"(?<![\w.>])((?:{IDENT}(?:->|\.))?({IDENT}))\s*\[", body):
        mem = m.group(2)
        if mem in mt and not in_comment(cs, m.start()) and mem not in typed_names(body) and \
                not re.search(rf"\b{IDENT}[ \t*&]+{re.escape(mem)}\s*[\[=;,)]", body):  # not a local
            opts.append(m)
    if not opts:
        return None
    m = rnd.choice(opts)
    full, mem = m.group(1), m.group(2)
    typ = rnd.choice(sorted(mt[mem]))
    bl = blocks(body)
    ls = line_bounds(body, m.start())[0]
    while after_ctl(body, ls):  # unbraced loop/if body: declare above its header instead
        ls = line_bounds(body, ls - 1)[0]
    spots = [ls]
    for o, c in bl:
        if o < m.start() <= c:
            hl = line_bounds(body, o)[0]
            if re.match(r"[ \t]*(for|while|do)\b", body[hl:]):
                spots.append(hl)
    spots = [x for x in spots if not after_ctl(body, x)]
    if not spots:
        return None
    spot = rnd.choice(spots)
    blk = enclosing(bl, spot) or (0, len(body))
    region_end = blk[1]
    if "->" in full or "." in full:
        obj = re.match(IDENT, full).group(0)
        if WRITE(obj).search(body, spot, region_end):
            return None
    name = "r_" + mem.lstrip("m_")[:8]
    seg = body[spot:region_end]
    seg2 = "\n".join(re.sub(rf"(?<![\w.>]){re.escape(full)}(?=\s*\[)", name, ln.split("//")[0]) +
                     (ln[len(ln.split("//")[0]):]) for ln in seg.split("\n"))
    if seg2 == seg:
        return None
    ind = indent_of(body, spot)
    return body[:spot] + f"{ind}{typ}& {name} = {full};\n" + seg2 + body[region_end:]


def m_index_shift(body, rnd):
    """n-1 index rewrite in a counted loop: `for (i = 0; ..; i++) { a[i] ... }` ->
    `{ int n_ = i + 1; a[n_ - 1] ... }` for some of the `[i]` subscripts."""
    opts = []
    for m in re.finditer(rf"\bfor\s*\(([^;]*);([^;]*);\s*(?:({IDENT})\+\+|\+\+({IDENT}))\s*\)\s*\{{", body):
        i = m.group(3) or m.group(4)
        opts.append((m, i))
    if not opts:
        return None
    m, i = rnd.choice(opts)
    o = m.end() - 1
    c = next((cc for oo, cc in blocks(body) if oo == o), None)
    if c is None:
        return None
    inner = body[o + 1:c]
    if WRITE(i).search(inner):
        return None
    subs = list(re.finditer(rf"\[\s*{re.escape(i)}\s*\]", inner))
    if not subs:
        return None
    pick = [s for s in subs if rnd.random() < 0.6] or [rnd.choice(subs)]
    n = "n_" + i
    for s in reversed(pick):
        inner = inner[:s.start()] + f"[{n} - 1]" + inner[s.end():]
    nl = inner.find("\n") + 1
    ind = indent_of(body, line_bounds(body, o)[0]) + "    "
    inner = inner[:nl] + f"{ind}int {n} = {i} + 1;\n" + inner[nl:]
    return body[:o + 1] + inner + body[c:]


REG_MUTATIONS = [(m_void_ref, 3), (m_split_temp, 3), (m_intro_temp, 2), (m_decl_move, 5), (m_chain_zero, 2),
                 (m_scope_move, 2), (m_ref_local, 2), (m_index_shift, 1)]


# ---------------------------------------------------------------- behaviour safety
#
# The rewrites are regex-based, so permute.py checks every variant against its parent with guard()
# before compiling it, and the statement-moving mutations ask independent() first. Both are
# deliberately conservative: a rejected variant costs nothing, a wrong one costs an agent's time.

NOTCALL = KEYWORDS | {"sizeof", "catch", "__asm", "_asm", "defined", "operator"}
CALL = re.compile(rf"(?<![\w$])((?:{IDENT}\s*(?:->|\.|::)\s*)*{IDENT})\s*\(")
LV = rf"\*?\s*{IDENT}(?:\s*(?:->|\.)\s*{IDENT}|\s*\[[^\[\]]*\])*"
ASSIGN = re.compile(rf"(?<![\w.>\]])({LV})\s*(?:[-+*/%&|^]|<<|>>)?=(?!=)")
INCDEC = re.compile(rf"(?:(?<![\w.>\]])({LV})\s*(?:\+\+|--))|(?:(?:\+\+|--)\s*({LV}))")
TYPE_HEAD = re.compile(rf"^\s*(?:const\s+|static\s+|register\s+|volatile\s+)*(?:unsigned\s+|signed\s+)?({IDENT}(?:::{IDENT})*)\s*[*&\s]")


_LITERAL = re.compile(r"//[^\n]*|/\*.*?\*/|\"(?:\\.|[^\"\\\n])*\"|'(?:\\.|[^'\\\n])*'", re.S)


def _blank_lit(m):
    t = m.group(0)
    if t[0] in "\"'":
        return t[0] + " " * (len(t) - 2) + t[-1] if len(t) >= 2 else t
    return re.sub(r"[^\n]", " ", t)


@lru_cache(maxsize=512)
def code_only(text):
    """text with comments and string/char literals blanked (same length, newlines kept)."""
    return _LITERAL.sub(_blank_lit, text)


@lru_cache(maxsize=512)
def _calls(text):
    return tuple(calls_(text))


def calls(text):
    return list(_calls(text))


def calls_(text):
    """Called names in textual order (methods as `p->f`, casts and keywords excluded)."""
    c = code_only(text)
    out = []
    for m in CALL.finditer(c):
        name = re.sub(r"\s+", "", m.group(1))
        last = re.split(r"->|\.|::", name)[-1]
        if last in NOTCALL or last in BUILTIN:
            continue
        out.append(name)
    out += ["new"] * len(re.findall(r"\bnew\b", c)) + ["delete"] * len(re.findall(r"\bdelete\b", c))
    return out


def has_call(text):
    return bool(calls(text))


def _norm_lv(s, aliases=None):
    s = re.sub(r"\s+", "", s)
    s = re.sub(r"\[[^\[\]]*\]", "[]", s)
    if aliases:
        base = re.match(rf"\*?({IDENT})", s)
        if base and base.group(1) in aliases:
            s = s[:base.start(1)] + aliases[base.group(1)] + s[base.end(1):]
    return s


def writes(text, aliases=None):
    return list(_writes(text, tuple(sorted((aliases or {}).items()))))


@lru_cache(maxsize=512)
def _writes(text, aliases):
    aliases = dict(aliases)
    """Multiset (sorted list) of written lvalues: assignment targets (`a = b = 0` gives a and b),
    compound assignments, ++/--, with subscripts normalised to [] and reference locals resolved."""
    c = code_only(text)
    out = [_norm_lv(m.group(1), aliases) for m in ASSIGN.finditer(c)]
    for m in INCDEC.finditer(c):
        out.append(_norm_lv(m.group(1) or m.group(2), aliases))
    return tuple(sorted(x for x in out if re.match(rf"\*?{IDENT}", x) and x.lstrip("*").split("[")[0] not in KEYWORDS))


def ref_aliases(text):
    """{r: full} for reference locals `T& r = full;` (m_ref_local) so `r[i] = x` counts as `full[]`."""
    return {m.group(1): re.sub(r"\s+", "", m.group(2))
            for m in re.finditer(rf"{IDENT}\s*\**\s*&\s*({IDENT})\s*=\s*({IDENT}(?:\s*(?:->|\.)\s*{IDENT})*)\s*;", text)}


def _idents(text):
    return set(re.findall(rf"(?<![\w.>]){IDENT}", code_only(text))) - KEYWORDS - BUILTIN


def _field(acc):
    """Last field name of an access path (`p->a.b` -> b, `m_x` -> m_x); None for [] or * accesses."""
    if acc.startswith("*") or acc.endswith("]"):
        return None
    return re.split(r"->|\.", acc)[-1]


def _may_alias(x, y):
    if x == y:
        return True
    fx, fy = _field(x), _field(y)
    if fx is not None and fy is not None and fx != fy:
        return False  # different named fields / different globals
    return True


def effects(stmt, locals_):
    """(local vars written, memory locations written, memory locations read, identifiers, opaque)."""
    c = code_only(stmt)
    wl, wm = set(), set()
    for lv in writes(stmt):
        base = re.match(rf"\*?({IDENT})", lv).group(1)
        if lv == base and base in locals_:
            wl.add(base)
        else:
            wm.add(lv)
    for m in re.finditer(rf"&\s*({IDENT})\b(?!\s*[&)(])", c):  # address taken: treat as written
        wl.add(m.group(1))
    rm = set()
    for m in re.finditer(rf"\*?\s*{IDENT}(?:\s*(?:->|\.)\s*{IDENT}|\s*\[[^\[\]]*\])+|\*\s*{IDENT}", c):
        rm.add(_norm_lv(m.group(0)))
    ids = _idents(stmt)
    for i in ids:
        if i not in locals_:
            rm.add(i)  # member / global read
    opaque = bool(calls(stmt)) or bool(re.search(r"\b(return|break|continue|goto|case|default|throw|asm|__asm|volatile)\b|^\s*\w+\s*:(?!:)", c))
    return wl, wm, rm, ids, opaque


def unalias(stmt, aliases):
    """Write reference locals (`T*& r = m_arr;`) as what they refer to, for dependence checks."""
    for r, full in aliases.items():
        stmt = re.sub(rf"(?<![\w.>]){re.escape(r)}\b", full, stmt)
    return stmt


def independent(s1, s2, locals_=None, aliases=None):
    """May two simple statements be swapped without changing behaviour? No calls / control flow in
    either; no variable written by one is mentioned by the other; no memory written by one may
    alias memory the other reads or writes (different named fields never alias, anything through a
    subscript or `*` may); a declaration never crosses a mention of its name."""
    if aliases:
        s1, s2 = unalias(s1, aliases), unalias(s2, aliases)
    if locals_ is None:
        locals_ = set(typed_names(s1 + "\n" + s2))
    a, b = effects(s1, locals_), effects(s2, locals_)
    if a[4] or b[4]:
        return False
    for (wl1, wm1, rm1, ids1, _), (wl2, wm2, rm2, ids2, _) in ((a, b), (b, a)):
        if wl1 & ids2:
            return False
        for w in wm1:
            base = re.match(rf"\*?({IDENT})", w).group(1)
            if base in ids2 and base in locals_ and base in wl2:
                return False
            if any(_may_alias(w, y) for y in wm2 | rm2):
                return False
    d1, d2 = DECL.search(s1), DECL.search(s2)
    for d, other in ((d1, s2), (d2, s1)):
        if d and d.group(2) not in KEYWORDS and re.search(rf"(?<![\w.>]){re.escape(d.group(4))}\b", other):
            return False
    return True


HEADER = re.compile(r"^\s*(?:\}\s*)?(?:else\s+if|if|else|for|while)\b")


def unbraced_bodies(body):
    """[(header line, the statement line it controls)] for every brace-less if/else/for/while."""
    lines = code_only(body).split("\n")
    raw = body.split("\n")
    out = []
    for i, ln in enumerate(lines):
        t = ln.strip()
        if not HEADER.match(ln) or t.endswith(("{", ";")):
            continue
        if re.match(r"^\s*(?:\}\s*)?(?:else\s+if|if|for|while)\b", ln):
            # header must be complete on this line (balanced parens) to know where it ends
            if ln.count("(") != ln.count(")"):
                continue
        j = i + 1
        while j < len(lines) and not lines[j].strip():
            j += 1
        if j < len(lines) and not lines[j].strip().startswith("{"):
            out.append((" ".join(raw[i].split()), " ".join(raw[j].split())))
    return out


def guard(old, new, strict=True):
    """Reject a variant (False) whose rewrite visibly changed behaviour:
    - a statement was inserted directly under, or moved into/out of, a brace-less if/else/for/while;
    - (strict, --regs) the sequence of calls changed (order, count or nesting), or a write to a
      member/global/memory location or to a still-present variable was dropped or added."""
    ob, nb = unbraced_bodies(old), unbraced_bodies(new)
    if len(ob) == len(nb):
        olines = {" ".join(l.split()) for l in old.split("\n")}
        nlines = {" ".join(l.split()) for l in new.split("\n")}
        for (oh, os_), (nh, ns) in zip(ob, nb):
            if oh == nh and os_ != ns and (os_ in nlines or ns in olines or ns.startswith("(void)")):
                return False
    elif any(ns.startswith("(void)") for _, ns in nb):
        return False
    if not strict:
        return True
    if calls(old) != calls(new):
        return False
    # the mis-split `stop = p;` -> `stop; p = p;` shapes: a bare-name statement or a self-assignment
    bare = re.compile(rf"^[ \t]*{IDENT}[ \t]*;[ \t]*$|(?<![\w.>])({IDENT})\s*=\s*\1\s*;", re.M)
    if len(bare.findall(code_only(new))) > len(bare.findall(code_only(old))):
        return False
    refdecl = re.compile(rf"{IDENT}\s*\**\s*&\s*{IDENT}\s*=\s*{IDENT}(?:\s*(?:->|\.)\s*{IDENT})*\s*;")
    wo = writes(refdecl.sub(";", old), ref_aliases(old))
    wn = writes(refdecl.sub(";", new), ref_aliases(new))
    if wo != wn:
        loc = set(typed_names(old)) | set(typed_names(new))
        io, inn = _idents(old), _idents(new)
        from collections import Counter
        co, cn = Counter(wo), Counter(wn)
        for lv in set(co) | set(cn):
            if co[lv] == cn[lv]:
                continue
            base = re.match(rf"\*?({IDENT})", lv).group(1)
            plain = lv == base
            # a temp that exists on one side only (split / introduced / inlined) may come and go, and
            # a local's own writes move between declaration and assignment (split_temp, hoist/sink)
            if plain and (base not in io or base not in inn or base in loc):
                continue
            return False
    return True
