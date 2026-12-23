#!/usr/bin/env python3
"""One-shot (run December 2026): take the tooling metadata out of src/ and include/ once
config/symbols.csv holds it. Kept for the record; running it again changes nothing.

  .venv/bin/python tools/strip_annotations.py [--dry] [--recipes] [file ...]

Per file:
  * deletes `// FUNCTION:`, `// STATUS:`, `// SYMBOL:`, `// EQUIV-CHECKED:` lines (all in symbols.csv)
  * moves `// DECOMP:` notes (with their continuation lines) and the description comments of
    compiler-generated functions (which have no definition left to sit above) to
    config/notes/<file>.md, under the function they belong to
  * removes every address from the remaining comments: an address of the declared thing itself is
    dropped, any other address becomes the name the symbol file has for it (or is dropped); the
    original line goes to the notes file when the symbol file has no row with that address for
    the file (so nothing is lost). Comments left empty are removed.
  * --recipes: applies the same line rewrite to the `old` texts of port/recipes/*.json, so they
    still match the stripped source (their `new` texts are the port's and are left alone).
Field offsets (`+0x20`), sizes and other small numbers stay.
"""
import json
import re
import sys
from collections import defaultdict
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT / "tools"))
import symbols  # noqa: E402

TAG = re.compile(r"^\s*//\s*(FUNCTION|STATUS|SYMBOL|EQUIV-CHECKED):")
DECOMP = re.compile(r"//\s*DECOMP:\s?")
DECOMP_ANY = re.compile(r"(?://\s*|\(\s*|--\s*)?DECOMP(?:\s*\([^)]*\))?:\s?")
ADDR = re.compile(r"(?<![\w+])0x(0{0,2}4[0-9a-fA-F]{5}|10[0-9a-fA-F]{6})(?![\w])")
RANGE = re.compile(r"0x(?:0{0,2}4[0-9a-fA-F]{5}|10[0-9a-fA-F]{6})\s*(?:-|\.\.|to)\s*"
                   r"0x(?:0{0,2}4[0-9a-fA-F]{5}|10[0-9a-fA-F]{6})(?:\+|\.\.)?|0x(?:0{0,2}4[0-9a-fA-F]{5}|10[0-9a-fA-F]{6})(?:\+|\.\.)(?![\w(])")
LINE_MACROS = ["__LINE__"]
for _p in list((ROOT / "include").rglob("*.h")) + list((ROOT / "src").rglob("*.h")) + list((ROOT / "src").rglob("*.cpp")):
    for _m in re.finditer(r"^\s*#\s*define\s+(\w+)\b.*__LINE__", _p.read_text(errors="replace"), re.M):
        LINE_MACROS.append(_m.group(1))
LINE_USE = re.compile(r"\b(?:%s)\b" % "|".join(sorted(set(LINE_MACROS))))
DLL_UNITS = {"tbl6main": "TBL6MAIN", "tbl6a": "TBL6A", "tbl6b": "TBL6B"}


def comment_start(line, mask_line):
    """Index of the `//` that starts a comment on this line (not inside a string), else -1."""
    i = 0
    while True:
        i = line.find("//", i)
        if i < 0:
            return -1
        if mask_line[i:i + 2].strip() == "":
            return i
        i += 2


def code_only(line, mask_line):
    cs = comment_start(line, mask_line)
    return (line[:cs] if cs >= 0 else line).strip()


def module_of(rel, addr):
    if addr < 0x10000000:
        return "PINBALL"
    parts = rel.split("/")
    if parts[0] == "src" and parts[1] in DLL_UNITS:
        return DLL_UNITS[parts[1]]
    stem = Path(rel).stem.lower()
    return DLL_UNITS.get(stem)


class Names:
    def __init__(self, rows):
        self.by_addr = defaultdict(list)
        self.file_addrs = defaultdict(set)
        for r in rows:
            if r["address"] is None:
                continue
            self.by_addr[(r["module"], r["address"])].append(r)
            self.by_addr[(None, r["address"])].append(r)
            self.file_addrs[r["file"]].add(r["address"])

    def name(self, rel, addr):
        mod = module_of(rel, addr)
        rs = self.by_addr.get((mod, addr)) or ([] if mod else self.by_addr.get((None, addr), []))
        rs = [r for r in rs if "generated" not in r["flags"] and not re.search(r"[0-9a-f]{6}", r["name"])]
        if not rs:
            return None
        same = [r for r in rs if r["file"] == rel]
        pool = same or rs
        for kind in ("function", "global", "static", "vtable", "decl"):
            ns = sorted({r["name"] for r in pool if r["kind"] == kind})
            if len(ns) == 1:
                return ns[0] if kind != "vtable" else ns[0] + " vtable"
            if ns:
                return None   # several names for one address: say nothing rather than pick one
        return None


def declared_names(code):
    return set(re.findall(r"[A-Za-z_~][\w:~]*", code))


def rewrite_comment(com, rel, code, names, line_names):
    """Comment text (after `//`) without addresses. Returns (new text, uncaptured addresses)."""
    dm = re.match(r"^(\s*)(-{3,})\s*(.*?)\s*(-{3,})?\s*$", com)
    if dm:   # "// ---- section (0x...) ----": rewrite the title, drop the divider if nothing is left
        inner, lost = rewrite_comment(dm.group(3), rel, code, names, line_names)
        return (f"{dm.group(2)} {inner}" + (f" {dm.group(4)}" if dm.group(4) else "")) if inner else "", lost
    lost = []
    txt = com

    def addr_val(s):
        return int(s, 16)

    # ranges first: (0x0041bc10-0x0041c4a0)
    def rng(m):
        for a in ADDR.findall(m.group(0)):
            if addr_val(a) not in names.file_addrs[rel]:
                lost.append(addr_val(a))
        return ""
    txt = RANGE.sub(lambda m: (rng(m), "\0")[1], txt)

    def one(m):
        a = addr_val(m.group(1))
        nm = names.name(rel, a)
        mine = nm is not None and nm.split("::")[-1] in line_names
        if a not in names.file_addrs[rel]:
            lost.append(a)
        # a name only in comments of their own (prose); on a code line the address just goes
        if mine or code.strip() or nm is None:
            return "\0"
        if nm.split("::")[-1] not in txt:
            return nm
        return "\0"
    txt = ADDR.sub(one, txt)
    if "\0" not in txt:
        return txt.strip(), lost
    # tidy only around the removed addresses (\0): words that only introduced the address go too
    txt = re.sub(r"(?:\b(?:at|in|via|through|from|of|by|is|vtable|vtbl|ctor|dtor|sdd|table|see|address|addr|code|range)"
                 r"|=)?[ \t]*\0", "\0", txt)
    txt = re.sub(r"\0(?:[ \t]*(?:/|\.\.|,|;|and)[ \t]*\0)+", "\0", txt)   # lists of removed addresses
    txt = re.sub(r",[ \t]*\0[ \t]*,", ",", txt)                                 # "a, 0x..., b" -> "a, b"
    txt = re.sub(r"\([ \t]*\0[ \t]*\)", "", txt)                             # "(0x...)"
    txt = re.sub(r"\([ \t]*\0[ \t]*[,;:][ \t]*", "(", txt)                    # "(0x..., foo" -> "(foo"
    txt = re.sub(r"[ \t]*[,;:]?[ \t]*\0[ \t]*\)", ")", txt)                    # "foo, 0x...)" -> "foo)"
    txt = re.sub(r"^[ \t]*\0[ \t]*[,;:.\-]*[ \t]*", "", txt)                  # leading address (+ separator)
    txt = re.sub(r"[ \t]*[,;:]?[ \t]*\0[ \t]*$", "", txt)                       # trailing address
    txt = re.sub(r"[ \t]*\0[ \t]*([,;:.])", r"\1", txt)
    txt = re.sub(r"[ \t]*\0", "", txt)
    txt = re.sub(r"\([ \t]*\)", "", txt)
    txt = re.sub(r"[ \t]{2,}", " ", txt)
    txt = re.sub(r"\s+([,;:.)])(?=\s|$)", r"\1", txt)
    txt = re.sub(r"^\s*[,;:.\-]+\s*", "", txt)
    txt = re.sub(r"\s*[,;:]\s*$", "", txt)
    txt = re.sub(r",\.", ".", txt)
    txt = re.sub(r"(?:^|\s+)//\s*$", "", txt)      # an inner `// 0x...` left as a bare `//`
    txt = re.sub(r"^\s*//\s*", "", txt)
    txt = txt.strip()
    if re.fullmatch(r"\([^()]*\)", txt):   # only a parenthesis left: "(mirrored)" -> "mirrored"
        txt = txt[1:-1].strip()
    return txt, lost


def strip_text(text, rel, names, rows_of_file):
    """(new text, notes) for one file."""
    lines = text.split("\n")
    mask = symbols.code_mask(text).split("\n")
    defs = symbols.definitions(text)
    gen_addrs = {r["address"] for r in rows_of_file if "generated" in r["flags"]}

    def context(i):
        """The function a line belongs to: enclosing definition, else the next one below."""
        for d in defs:
            first = d.line
            last = text.count("\n", 0, d.close) if d.close is not None else first
            if first <= i <= last:
                return d.name, first
        nxt = [d for d in defs if d.line > i]
        return (nxt[0].name, nxt[0].line) if nxt else (None, None)

    notes = []   # (context name, def line, kind, quoted code, text)
    drop = set()
    newl = {}
    # 1. tags, DECOMP blocks, comments that only described a compiler-generated function
    i = 0
    while i < len(lines):
        s = lines[i].strip()
        if TAG.match(lines[i]):
            j = i
            group = []
            while j < len(lines) and TAG.match(lines[j]):
                group.append(j)
                j += 1
            addrs = [int(m.group(1), 16) for k in group for m in [re.search(r"FUNCTION:\s*\w+\s+0x([0-9a-fA-F]+)", lines[k])] if m]
            for k in group:
                sm = re.match(r"\s*//\s*STATUS:\s*(.*)", lines[k])
                if sm and sm.group(1).strip().lower() not in ("wip", "match", "equiv"):
                    c = context(k)
                    notes.append((c[0], c[1], "status", None, "STATUS: " + sm.group(1).strip()))
                drop.add(k)
            # a comment block above annotations of compiler-generated functions only, followed by a
            # blank line: it described those functions and has nothing to sit above any more
            if addrs and all(a in gen_addrs for a in addrs) and (j >= len(lines) or not lines[j].strip()
                                                                  or TAG.match(lines[j]) or lines[j].strip().startswith("//")):
                k = i - 1
                block = []
                while k >= 0 and lines[k].strip().startswith("//") and k not in drop:
                    block.append(k)
                    k -= 1
                if block and not (j < len(lines) and lines[j].strip().startswith("//") and not TAG.match(lines[j])):
                    for b in sorted(block):
                        drop.add(b)
                    c = context(i)
                    txt = " ".join(re.sub(r"^\s*//\s?", "", lines[b]).strip() for b in sorted(block))
                    txt = DECOMP.sub("", txt)
                    notes.append((c[0], c[1], "generated", None,
                                  f"(compiler-generated {', '.join(f'{a:#010x}' for a in addrs)}) " + txt))
            i = j
            continue
        cs = comment_start(lines[i], mask[i])
        if cs >= 0:
            com = lines[i][cs:]
            dm = DECOMP_ANY.search(com)
            if dm:
                code = lines[i][:cs]
                body = [com[dm.end():].strip()]
                if dm.group().startswith("(") and body[0].endswith(")"):
                    body[0] = body[0][:-1]
                pre = com[:dm.start()].rstrip()
                if pre in ("", "/"):
                    pre = ""
                if not code.strip():
                    # whole-line note: take the continuation lines (comments, until one ends a sentence)
                    j = i + 1
                    while (j < len(lines) and lines[j].strip().startswith("//") and not TAG.match(lines[j])
                           and (re.match(r"\s*//\s*DECOMP:", lines[j])
                                or not re.search(r"[.!?]\)?`?$", body[-1]))):
                        body.append(re.sub(r"^\s*//\s*(?:DECOMP:\s?)?", "", lines[j]).strip())
                        drop.add(j)
                        j += 1
                    c = context(i)
                    nxt = next((code_only(lines[k], mask[k]) for k in range(j, min(j + 40, len(lines)))
                                if lines[k].strip() and not lines[k].strip().startswith("//")), "")
                    notes.append((c[0], c[1], "above", nxt, " ".join(body)))
                    if pre.strip() and pre.strip() != "//":
                        newl[i] = lines[i][:cs] + pre
                    else:
                        drop.add(i)
                    i = j
                    continue
                c = context(i)
                notes.append((c[0], c[1], "at", code.strip(), " ".join(body)))
                newl[i] = (code + (pre if pre.strip() not in ("", "//") else "")).rstrip()
        i += 1
    # 2. addresses in what is left
    lost_lines = []
    for i, line in enumerate(lines):
        if i in drop:
            continue
        cur = newl.get(i, line)
        cs = comment_start(cur, (mask[i] + " " * len(cur))[:len(cur)]) if i not in newl else comment_start(cur, symbols.code_mask(cur))
        if cs < 0:
            continue
        code, com = cur[:cs], cur[cs + 2:]
        if not ADDR.search(com):
            continue
        new, lost = rewrite_comment(com, rel, code, names, declared_names(code))
        if lost:
            lost_lines.append((i, line.strip(), lost))
        if new:
            sep = " " if not com.startswith(" ") else " "
            newl[i] = code + "//" + sep + new if code.strip() else code + "// " + new
        elif code.strip():
            newl[i] = code.rstrip()
        else:
            drop.add(i)
    for i, line_, lost in lost_lines:
        line_ = line_.strip()
        c = context(i)
        notes.append((c[0], c[1], "address", line_, ", ".join(f"{a:#010x}" for a in lost)))
    # __LINE__ (asserts) must not move: a line deleted above a __LINE__ use that no `#line` resets
    # in between becomes an empty line instead
    keep_count = set()
    sensitive = False
    for i in range(len(lines) - 1, -1, -1):
        if LINE_USE.search(mask[i]):
            sensitive = True
        if re.match(r"\s*#\s*line\b", lines[i]):
            sensitive = False
        if sensitive and i in drop:
            keep_count.add(i)
    # keep the layout: where deleted lines sat between two blank lines, keep only one of them
    res = []
    gap = False
    for i, line in enumerate(lines):
        if i in keep_count:
            res.append("")
            gap = False
            continue
        if i in drop:
            gap = True
            continue
        line = newl.get(i, line)
        if gap and not line.strip() and res and not res[-1].strip():
            gap = False
            continue
        gap = False
        res.append(line)
    return "\n".join(res), notes


def note_md(rel, notes, rows):
    by_name = defaultdict(list)
    for r in rows:
        by_name[r["name"]].append(r)
    groups = defaultdict(list)
    order = []
    for n in notes:
        key = (n[0], n[1])
        if key not in groups:
            order.append(key)
        groups[key].append(n)
    md = [f"# Matching notes: {rel}", "",
          "Moved out of the source (decompilation notes, not the original developers' comments).",
          "Addresses: config/symbols.csv.", ""]
    for key in sorted(order, key=lambda k: (k[1] is None, k[1] or 0)):
        name = key[0]
        rs = by_name.get(name, [])
        where = ", ".join(f"{r['module']} {r['address']:#010x}" for r in rs if r["file"] == rel and r["kind"] == "function")
        md.append(f"## {name or '(file scope)'}" + (f" ({where})" if where else ""))
        for _, _, kind, code, txt in groups[key]:
            if kind == "at":
                md.append(f"- at `{code}`: {txt}")
            elif kind == "above":
                md.append(f"- before `{code[:100]}`: {txt}" if code else f"- {txt}")
            elif kind == "address":
                md.append(f"- address comment removed ({txt}): `{code}`")
            else:
                md.append(f"- {txt}")
        md.append("")
    return "\n".join(md)


def files_to_strip(args):
    if args:
        return [Path(a).resolve() for a in args]
    return sorted([p for p in (ROOT / "src").rglob("*") if p.suffix in (".cpp", ".h")] +
                  [p for p in (ROOT / "include").rglob("*.h")])


def main():
    argv = sys.argv[1:]
    dry = "--dry" in argv
    recipes = "--recipes" in argv
    args = [a for a in argv if not a.startswith("--")]
    rows = symbols.load()
    if not rows:
        sys.exit("config/symbols.csv is empty: run tools/extract_symbols.py first")
    names = Names(rows)
    per_file = defaultdict(list)
    for r in rows:
        per_file[r["file"]].append(r)
    changed = 0
    for p in files_to_strip(args):
        rel = symbols.rel(p)
        text = p.read_text(errors="replace")
        new, notes = strip_text(text, rel, names, per_file.get(rel, []))
        if new == text:
            continue
        changed += 1
        if dry:
            print(f"would change {rel} ({len(notes)} notes)")
            continue
        p.write_text(new)
        if notes:
            np = ROOT / "config" / "notes" / (rel + ".md")
            np.parent.mkdir(parents=True, exist_ok=True)
            np.write_text(note_md(rel, notes, per_file.get(rel, [])))
    print(f"{changed} files {'would change' if dry else 'changed'}")
    if recipes:
        for rc in sorted((ROOT / "port" / "recipes").glob("*.json")):
            j = json.loads(rc.read_text())
            rel = j.get("file") or rc.stem.replace("__", "/")
            src = (ROOT / rel)
            if not src.exists():
                continue
            cur = src.read_text(errors="replace")
            new_pairs, bad = [], []
            for old, newtxt in j["replace"]:
                if cur.count(old) == 1:
                    new_pairs.append([old, newtxt])
                    continue
                o2, _ = strip_text(old, rel, names, per_file.get(rel, []))
                fm = re.fullmatch(r"//\s*FUNCTION:\s*(\w+)\s+0x([0-9a-fA-F]+)\n?", old)
                if fm:   # anchored on an annotation: anchor on the function's signature line instead
                    a = int(fm.group(2), 16)
                    st = next((x for x in symbols.sites(cur, rel) if x.addr == a and x.start is not None), None)
                    if st:
                        sig = cur[st.start:cur.index("\n", st.start) + 1]
                        o2 = sig if old.endswith("\n") else sig[:-1]
                        newtxt = newtxt.replace(old, o2)
                # the port's text keeps its own comments, minus annotation lines (symbols.csv has them)
                newtxt = "".join(l for l in newtxt.splitlines(True) if not TAG.match(l))
                done = False
                for pre, post in (("", ""), ("\n", ""), ("", "\n"), ("\n", "\n")):
                    if o2.strip() and cur.count(pre + o2 + post) == 1:
                        new_pairs.append([pre + o2 + post, pre + newtxt + post])
                        done = True
                        break
                if not done:
                    bad.append(old[:80])
                    new_pairs.append([old, newtxt])
            if bad:
                print(f"recipe {rc.name}: {len(bad)} old texts no longer match: {bad}")
            if new_pairs != j["replace"] and not dry:
                j["replace"] = new_pairs
                raw = rc.read_text()
                out = raw
                for (o0, n0), (o1, n1) in zip(json.loads(raw)["replace"], new_pairs):
                    for a, b in ((o0, o1), (n0, n1)):
                        if a == b:
                            continue
                        ea, eb = json.dumps(a, ensure_ascii=False), json.dumps(b, ensure_ascii=False)
                        if out.count(ea) == 1:
                            out = out.replace(ea, eb)
                        else:
                            out = None
                            break
                    if out is None:
                        break
                if out is None or json.loads(out)["replace"] != new_pairs:   # keep the layout when possible
                    j["replace"] = new_pairs
                    out = json.dumps(j, indent=1, ensure_ascii=False) + ("\n" if raw.endswith("\n") else "")
                rc.write_text(out)
                print(f"recipe {rc.name}: old texts updated")


if __name__ == "__main__":
    main()
