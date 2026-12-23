#!/usr/bin/env python3
"""The symbol file: config/symbols.csv maps names in src/ and include/ to addresses in the original
binaries. Every tool that needs an address reads it from here, not from comments in the source.

Columns
  module   PINBALL | TBL6MAIN | TBL6A | TBL6B | WONDLL (binary name upper-cased)
  address  0x00401000 (8 hex digits)
  kind     function  a function defined in `file` (one row per definition; the same address can
                     have rows in two files when the linker folded identical functions)
           global    a file-scope variable declared or defined in `file` under `name`
           static    a static data member declared in a class body in `file` (name Class::member)
           decl      a function declared in `file` under `name` (a forward declaration that names a
                     function defined elsewhere, often under another name or signature)
           vtable    a class's vtable (name = class)
  name     the name as written in the source (qualified: TBBuffer::Blit, PBBall::~PBBall). For
           compiler-generated functions with no definition of their own (flag `generated`): the
           undecorated name ($E4, TBRandom::`scalar deleting dtor', TBArray<char>::Resize).
  file     repo-relative path (src/pinball/pb3d.cpp, include/tblapi.h)
  symbol   functions: the MSVC-decorated symbol in the compiled .obj (?Blit@TBBuffer@@QAEXH@Z,
           _Collide_Balltrap, _$E4). Unambiguous for overloads; verify.py scores exactly this symbol.
  status   functions: match | equiv | wip | stub (refreshed by verify.py from its last result)
  size     functions: bytes of the compiled function (verify.py)
  flags    `;`-separated: generated, equiv-checked, standin
  note     one line (e.g. the reason for equiv-checked). Longer notes: config/notes/<file>.md

Rules kept from the annotation days: functions in one .cpp are in original address order
(tools/sym.py check reports exceptions); one row per (file, kind, name, address).

Tools: tools/sym.py (add / rename / resync / flag / check / show). Notes on why code has a given
shape (matching tricks, stand-ins, dead edges): config/notes/<file>.md (add_note below). Library use:
    import symbols
    for r in symbols.functions_in("src/pinball/pb3d.cpp"): r["address"], r["symbol"]
    for s in symbols.sites(text, "src/pinball/pb3d.cpp"): s.addr, s.sig, s.open, s.close
"""
import contextlib
import csv
import fcntl
import io
import os
import re
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
CSV = Path(os.environ.get("THRILLRIDE_SYMBOLS_CSV", ROOT / "config" / "symbols.csv"))
FIELDS = ["module", "address", "kind", "name", "file", "symbol", "status", "size", "flags", "note"]
KINDS = ("function", "global", "static", "decl", "vtable")
MODULES = ("PINBALL", "TBL6MAIN", "TBL6A", "TBL6B", "WONDLL")
STATUSES = ("match", "equiv", "wip", "stub")


# ---------------------------------------------------------------- the file
def _row_in(r):
    r = {k: (r.get(k) or "").strip() for k in FIELDS}
    r["address"] = int(r["address"], 16) if r["address"] else None
    r["size"] = int(r["size"]) if r["size"] else None
    r["flags"] = set(f for f in r["flags"].split(";") if f)
    return r


def _row_out(r):
    o = dict(r)
    o["address"] = f"0x{r['address']:08x}" if r.get("address") is not None else ""
    o["size"] = str(r["size"]) if r.get("size") else ""
    o["flags"] = ";".join(sorted(r.get("flags") or ()))
    return {k: o.get(k) or "" for k in FIELDS}


_cache = {}


def load(path=None):
    """All rows (dicts; address/size int or None, flags a set). Cached per file mtime."""
    p = Path(path or CSV)
    try:
        st = p.stat()
    except FileNotFoundError:
        return []
    key = (str(p), st.st_mtime_ns, st.st_size)
    if key not in _cache:
        with p.open(newline="") as fh:
            _cache.clear()
            _cache[key] = [_row_in(r) for r in csv.DictReader(fh)]
    return _cache[key]


KIND_ORDER = {k: i for i, k in enumerate(KINDS)}


def sort_key(r):
    return (r["file"], KIND_ORDER.get(r["kind"], 9), r["address"] if r["address"] is not None else -1,
            r["module"], r["name"], r["symbol"])


def dumps(rows):
    buf = io.StringIO()
    w = csv.DictWriter(buf, FIELDS, lineterminator="\n")
    w.writeheader()
    for r in sorted(rows, key=sort_key):
        w.writerow(_row_out(r))
    return buf.getvalue()


def save(rows, path=None):
    p = Path(path or CSV)
    txt = dumps(rows)
    if p.exists() and p.read_text() == txt:
        return False
    tmp = p.with_name(p.name + f".tmp{os.getpid()}")
    tmp.write_text(txt)
    os.replace(tmp, p)
    return True


@contextlib.contextmanager
def locked(path=None):
    """Read-modify-write under an exclusive lock (parallel verify runs update status/size):
        with symbols.locked() as rows: ...mutate rows...   (saved on exit)"""
    p = Path(path or CSV)
    lk = p.with_name("." + p.name + ".lock")
    with open(lk, "w") as fh:
        fcntl.flock(fh, fcntl.LOCK_EX)
        try:
            rows = [dict(r, flags=set(r["flags"])) for r in load(p)]
            yield rows
            save(rows, p)
        finally:
            fcntl.flock(fh, fcntl.LOCK_UN)


def rel(path):
    """Repo-relative path string ('src/pinball/pb3d.cpp') of a path below ROOT, else str(path)."""
    p = Path(path).resolve()
    return str(p.relative_to(ROOT)) if p.is_relative_to(ROOT) else str(p)


def functions_in(file, path=None):
    """Function rows defined in `file`, in address order."""
    f = file if isinstance(file, str) and not os.path.isabs(file) else rel(file)
    return sorted((r for r in load(path) if r["kind"] == "function" and r["file"] == f),
                  key=lambda r: (r["address"], r["symbol"]))


def by_file(kind, path=None):
    """{file: [rows of that kind]}"""
    out = {}
    for r in load(path):
        if r["kind"] == kind:
            out.setdefault(r["file"], []).append(r)
    return out


# ---------------------------------------------------------------- matching notes
NOTES = ROOT / "config" / "notes"


def add_note(file, text, func=None):
    """Append a decompilation note (why the code has a given shape) to config/notes/<file>.md,
    under the function's heading (a row dict) or at file scope. Notes stay out of the source."""
    p = NOTES / (file + ".md")
    p.parent.mkdir(parents=True, exist_ok=True)
    md = p.read_text() if p.exists() else (f"# Matching notes: {file}\n\nMoved out of the source (decompilation "
                                           f"notes, not the original developers' comments).\n"
                                           f"Addresses: config/symbols.csv.\n")
    head = (f"## {func['name']} ({func['module']} {func['address']:#010x})" if func else "## (file scope)")
    lines = md.rstrip("\n").split("\n")
    if head in lines:
        i = lines.index(head) + 1
        while i < len(lines) and not lines[i].startswith("## "):
            i += 1
        while lines[i - 1] == "":
            i -= 1
        lines.insert(i, f"- {text}")
    else:
        lines += ["", head, f"- {text}"]
    p.write_text("\n".join(lines) + "\n")


# ---------------------------------------------------------------- locating definitions in source
def code_mask(text):
    """Text of the same length with comments, string/char literals and preprocessor lines blanked
    (newlines kept). Inline-asm blocks: `;` starts a comment."""
    out = list(text)
    i, n = 0, len(text)
    asm_depth = None   # brace depth at which an __asm { block opened
    depth = 0
    bol = True
    while i < n:
        c = text[i]
        if bol and c in " \t":
            i += 1
            continue
        if bol and c == "#":   # preprocessor line (with continuations)
            j = i
            while True:
                e = text.find("\n", j)
                e = n if e < 0 else e
                if e > 0 and text[e - 1] == "\\" and e < n:
                    j = e + 1
                    continue
                break
            for k in range(i, e):
                if out[k] != "\n":
                    out[k] = " "
            i = e
            continue
        bol = False
        if c == "\n":
            bol = True
            i += 1
            continue
        if text.startswith("//", i) or (asm_depth is not None and c == ";"):
            j = text.find("\n", i)
            j = n if j < 0 else j
            for k in range(i, j):
                out[k] = " "
            i = j
            continue
        if text.startswith("/*", i):
            j = text.find("*/", i + 2)
            j = n if j < 0 else j + 2
            for k in range(i, j):
                if out[k] != "\n":
                    out[k] = " "
            i = j
            continue
        if c in "\"'" and asm_depth is None:
            j = i + 1
            while j < n and text[j] != c and text[j] != "\n":
                j += 2 if text[j] == "\\" else 1
            j = min(j + 1, n)
            for k in range(i + 1, j - 1):
                out[k] = " "
            i = j
            continue
        if c == "_" and text.startswith("__asm", i) and (i == 0 or not (text[i - 1].isalnum() or text[i - 1] == "_")):
            j = i + 5
            while j < n and text[j] in " \t\r\n":
                j += 1
            if j < n and text[j] == "{":
                asm_depth = depth
            else:   # one-line __asm: a `;` on this line starts a comment
                e = text.find("\n", i)
                e = n if e < 0 else e
                s = text.find(";", i, e)
                if s >= 0:
                    for k in range(s, e):
                        out[k] = " "
                i = e
                continue
        if c == "{":
            depth += 1
        elif c == "}":
            depth -= 1
            if asm_depth is not None and depth == asm_depth:
                asm_depth = None
        i += 1
    return "".join(out)


NAME = re.compile(r"([A-Za-z_~][\w~]*(?:::[A-Za-z_~][\w~]*)*)\s*\(")
OPNAME = re.compile(r"((?:[A-Za-z_]\w*::)*operator\s*(?:\(\)|\[\]|new|delete|[^\s\w(]+))\s*\(")


def def_name(s):
    """Function name in a signature: verify.py's rule (first `name(`), plus `X::operator==(`."""
    m = OPNAME.search(s)
    if m:
        return re.sub(r"\boperator\s+(?=[^\w\s])", "operator", m.group(1))
    m = NAME.search(s)
    return m.group(1) if m else None
_DECLSPEC = re.compile(r"__declspec\s*\([^()]*\)")
_TRANSPARENT = re.compile(r'(?:\bextern\s+"[^"]*"|\bnamespace(?:\s+\w+)?)\s*$')


class Definition:
    __slots__ = ("name", "start", "sig", "open", "close", "line")

    def __init__(self, name, start, sig, open_, close, line):
        self.name, self.start, self.sig, self.open, self.close, self.line = name, start, sig, open_, close, line

    def __repr__(self):
        return f"<def {self.name} line {self.line + 1}>"


def definitions(text):
    """[Definition] of the out-of-class function definitions in text, in order: name as written
    before the parameter list (verify.py's rule: the first `name(` of the signature's first line),
    start = offset of the signature's line, sig = first code char, open/close = body braces."""
    mask = code_mask(text)
    out = []
    n = len(text)
    i = 0
    head_from = 0      # where the current top-level statement's text starts
    stack = []         # transparent blocks (extern "C" {, namespace {) we are inside
    while i < n:
        c = mask[i]
        if c == ";":
            head_from = i + 1
        elif c == "}":
            if stack:
                stack.pop()
            head_from = i + 1
        elif c == "{":
            head = mask[head_from:i]
            hs = _DECLSPEC.sub(lambda m: " " * len(m.group()), head)
            if _TRANSPARENT.search(hs.strip()):
                stack.append(i)
                head_from = i + 1
                i += 1
                continue
            close = _match(mask, i)
            st = hs.strip()
            is_fn = False
            if "(" in st and not re.search(r"^\s*(?:class|struct|union|enum)\b", st):
                # no '=' outside parentheses (array/aggregate initializers), ends like a signature
                depth = 0
                eq = False
                for ch in re.sub(r"\boperator\s*[^\s\w(]+", "operator", st):
                    if ch == "(":
                        depth += 1
                    elif ch == ")":
                        depth -= 1
                    elif ch == "=" and depth == 0:
                        eq = True
                        break
                is_fn = not eq
            if is_fn:
                k = head_from
                while k < i and mask[k] in " \t\r\n":
                    k += 1
                ls = text.rfind("\n", 0, k) + 1
                le = text.find("\n", k)
                le = i if le < 0 or le > i else le
                first = _DECLSPEC.sub(" ", mask[k:le])
                nm = def_name(first) or def_name(hs)
                if nm:
                    out.append(Definition(nm, ls, k, i, close, text.count("\n", 0, ls)))
            if close is None:
                break
            i = close + 1
            head_from = i
            continue
        i += 1
    return out


def _match(mask, i):
    depth = 0
    for k in range(i, len(mask)):
        if mask[k] == "{":
            depth += 1
        elif mask[k] == "}":
            depth -= 1
            if depth == 0:
                return k
    return None


class Site:
    """A function row located in a text: start (line start of the signature, or of the annotation
    block in annotated text), sig (signature start), open/close (body braces; None = no body)."""
    __slots__ = ("module", "addr", "name", "symbol", "checked", "row", "start", "sig", "open", "close")

    def __init__(self, **kw):
        for k in self.__slots__:
            setattr(self, k, kw.get(k))


def match_rows(rows, defs):
    """{id(row): Definition} for rows with a written definition: the k-th row (address order)
    named N is the k-th definition named N in the text."""
    by_name = {}
    for d in defs:
        by_name.setdefault(d.name, []).append(d)
    taken = {}
    out = {}
    for r in sorted(rows, key=lambda r: (r["address"], r["symbol"])):
        if "generated" in r["flags"]:
            continue
        lst = by_name.get(r["name"], [])
        k = taken.get(r["name"], 0)
        if k < len(lst):
            out[id(r)] = lst[k]
            taken[r["name"]] = k + 1
    return out


def sites(text, file, path=None):
    """[Site] for the function rows of `file` (repo-relative, the origin file for scratch copies),
    located in `text` (address order)."""
    rows = functions_in(file, path)
    m = match_rows(rows, definitions(text))
    res = []
    for r in rows:
        d = m.get(id(r))
        res.append(Site(module=r["module"], addr=r["address"], name=r["name"], symbol=r["symbol"],
                        checked="equiv-checked" in r["flags"], row=r,
                        start=d.start if d else None, sig=d.sig if d else None,
                        open=d.open if d else None, close=d.close if d else None))
    return res
