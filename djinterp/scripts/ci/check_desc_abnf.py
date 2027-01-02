#!/usr/bin/env python3
#*******************************************************************************
# djinterp [ci][desc]                                         check_desc_abnf.py
#
# Checks desc's data files against their ABNF specs (res/abnf/desc/desc_*.abnf):
# every file under res/desc/, and the generator's fixture under
# scripts/desc_gen_fixture/, must match the spec for its kind, whole.
#   It reads ABNF as RFC 5234 gives it, with RFC 7405's %s"" and %i"", and
# matches as ABNF means it: an alternation is unordered, so a match is any
# way through the rules, found by trying every one (each rule's ends at each
# place kept, so no place is tried twice). A rule that reaches itself before
# reading anything is refused. Terminal values are Unicode code points.
#   It also checks the specs: every rule a spec names is defined, every rule is
# reached from the spec's first, and a rule that two specs both define is
# defined the same way in each.
#   Until parsegen has a C family that can run a grammar, this is desc's
# reader of its specs; it stands in for the ABNF reader parse_abnf.h declares.
#
#   usage:   python3 -I scripts/ci/check_desc_abnf.py [--tree DIR] [--selftest]
#                                                    [--spec NAME FILE ...]
#            --tree      the tree whose res/ and scripts/ are checked; the
#                        default is this script's
#            --selftest  checks scripts/ci/check_desc_abnf_cases.txt: each
#                        case's text matches its spec or does not, as the
#                        case says
#            --spec      checks FILEs against one spec (gram, lex, term, ...)
#   exit:    0 when everything matches; 1 when anything does not
#
#
# path:      /scripts/ci/check_desc_abnf.py
# link(s):   TBA
# author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.30
#                                                            revised: 2026.12.27
#*******************************************************************************

import argparse
import bisect
import os
import re
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
SPECS = "res/abnf/desc"
SPEC_NAMES = ["term", "gram", "lex", "dims", "language", "rules", "lists",
              "msg", "pack", "corpus", "logic", "elicit", "concepts"]
CASES = "scripts/ci/check_desc_abnf_cases.txt"


class Bad(Exception):
    """a spec's fault, or a file's: where, and what."""


# ============================================================================
# 1.  READING ABNF
# ============================================================================
#
# A node is a tuple: ("alt", [nodes]), ("cat", [nodes]), ("rep", lo, hi,
# node) with hi None for no bound, ("ref", name), ("str", text, sensitive),
# ("rng", lo, hi), ("prose", text). Rule names are kept lower-cased, as RFC
# 5234 matches them.

CORE = """
ALPHA  = %x41-5A / %x61-7A
BIT    = "0" / "1"
CHAR   = %x01-7F
CR     = %x0D
CRLF   = CR LF
CTL    = %x00-1F / %x7F
DIGIT  = %x30-39
DQUOTE = %x22
HEXDIG = DIGIT / "A" / "B" / "C" / "D" / "E" / "F"
HTAB   = %x09
LF     = %x0A
LWSP   = *(WSP / CRLF WSP)
OCTET  = %x00-FF
SP     = %x20
VCHAR  = %x21-7E
WSP    = SP / HTAB
"""


def strip_comments(text, where):
    """each line of an ABNF text without its comment (; to the line's end,
    outside "..." and <...>): [(number, text, indented)]. RFC 5234 has only
    white space and visible ASCII in a spec, comments too."""
    out = []
    for number, line in enumerate(text.split("\n"), 1):
        line = line.rstrip("\r")
        for c in line:
            if not (c == "\t" or " " <= c <= "~"):
                raise Bad("%s:%d: a character ABNF does not have: %r"
                          % (where, number, c))
        indented = line[:1] in (" ", "\t")
        quote, i = None, 0
        while i < len(line):
            c = line[i]
            if quote:
                if c == quote:
                    quote = None
            elif c == '"':
                quote = '"'
            elif c == "<":
                quote = ">"
            elif c == ";":
                line = line[:i]
                break
            i += 1
        if quote:
            raise Bad("%s:%d: an unended %s" % (where, number,
                      "quote" if quote == '"' else "prose value"))
        out.append((number, line.rstrip(), indented))
    return out


def rule_texts(text, where):
    """an ABNF text's rules: [(line, name, "=" or "=/", elements)]. A rule
    goes on over the lines after it that begin with white space, comment
    lines among them; a line at the margin, blank or a comment, ends it."""
    rules, open_ = [], False
    for number, line, indented in strip_comments(text, where):
        if not line.strip():
            open_ = open_ and indented
            continue
        if indented:
            if not open_:
                raise Bad("%s:%d: carries on no rule" % (where, number))
            rules[-1][3] += " " + line.strip()
            continue
        m = re.match(r"^([A-Za-z][A-Za-z0-9-]*)\s*(=/|=)\s*(.*)$", line)
        if not m:
            raise Bad("%s:%d: not a rule" % (where, number))
        rules.append([number, m.group(1).lower(), m.group(2), m.group(3)])
        open_ = True
    return rules


TOKEN = re.compile(r"""
    (?P<space>\s+)
  | (?P<rep>\d*\*\d*|\d+)(?=[^\s/)\]])
  | (?P<name>[A-Za-z][A-Za-z0-9-]*)
  | (?P<str>%[sSiI]?"[^"]*"|"[^"]*")
  | (?P<num>%[xX][0-9A-Fa-f]+(?:-[0-9A-Fa-f]+|(?:\.[0-9A-Fa-f]+)+)?
           |%[dD][0-9]+(?:-[0-9]+|(?:\.[0-9]+)+)?
           |%[bB][01]+(?:-[01]+|(?:\.[01]+)+)?)
  | (?P<prose><[^>]*>)
  | (?P<punct>[/()\[\]])
""", re.X)


def tokens(text, where):
    out, i = [], 0
    while i < len(text):
        m = TOKEN.match(text, i)
        if not m:
            raise Bad("%s: cannot read %r" % (where, text[i:i + 20]))
        if m.lastgroup != "space":
            out.append((m.lastgroup, m.group(m.lastgroup)))
        i = m.end()
    return out


def number_value(text):
    """%x41-5A, %d65, %b1.0: a range ("rng") or a string of code points."""
    base = {"x": 16, "d": 10, "b": 2}[text[1].lower()]
    body = text[2:]
    if "-" in body:
        lo, hi = body.split("-")
        return ("rng", int(lo, base), int(hi, base))
    points = [int(p, base) for p in body.split(".")]
    if len(points) == 1:
        return ("rng", points[0], points[0])
    return ("cat", [("rng", p, p) for p in points])


class Elements:
    """a rule's elements, read by RFC 5234's rules for them."""

    def __init__(self, text, where):
        self.t = tokens(text, where)
        self.i = 0
        self.where = where

    def peek(self):
        return self.t[self.i] if self.i < len(self.t) else (None, None)

    def take(self, kind=None, value=None):
        k, v = self.peek()
        if (kind and k != kind) or (value and v != value):
            raise Bad("%s: expected %s, found %s" % (self.where,
                      value or kind, v or "the end"))
        self.i += 1
        return v

    def whole(self):
        node = self.alternation()
        if self.i != len(self.t):
            raise Bad("%s: left over: %s" % (self.where, self.t[self.i][1]))
        return node

    def alternation(self):
        items = [self.concatenation()]
        while self.peek() == ("punct", "/"):
            self.take()
            items.append(self.concatenation())
        return items[0] if len(items) == 1 else ("alt", items)

    def concatenation(self):
        items = [self.repetition()]
        while self.peek()[0] in ("rep", "name", "str", "num", "prose") or \
                self.peek() in (("punct", "("), ("punct", "[")):
            items.append(self.repetition())
        return items[0] if len(items) == 1 else ("cat", items)

    def repetition(self):
        if self.peek()[0] == "rep":
            r = self.take()
            if "*" in r:
                lo, hi = r.split("*")
                lo = int(lo) if lo else 0
                hi = int(hi) if hi else None
            else:
                lo = hi = int(r)
            return ("rep", lo, hi, self.element())
        return self.element()

    def element(self):
        k, v = self.peek()
        if k == "name":
            self.take()
            return ("ref", v.lower())
        if k == "str":
            self.take()
            sensitive = v[0] == "%" and v[1] in "sS"
            return ("str", v[v.index('"') + 1:-1], sensitive)
        if k == "num":
            self.take()
            return number_value(v)
        if k == "prose":
            self.take()
            return ("prose", v[1:-1])
        if (k, v) == ("punct", "("):
            self.take()
            node = self.alternation()
            self.take("punct", ")")
            return node
        if (k, v) == ("punct", "["):
            self.take()
            node = self.alternation()
            self.take("punct", "]")
            return ("rep", 0, 1, node)
        raise Bad("%s: expected an element, found %s" % (self.where,
                                                        v or "the end"))


class Grammar:
    """an ABNF spec: its rules, in order, the first its start."""

    def __init__(self, text, where):
        self.where = where
        self.rules = {}
        self.order = []
        for number, name, how, body in rule_texts(text, where):
            node = Elements(body, "%s:%d" % (where, number)).whole()
            if how == "=":
                if name in self.rules:
                    raise Bad("%s:%d: %s is defined twice" % (where, number,
                                                              name))
                self.rules[name] = node
                self.order.append(name)
            else:
                if name not in self.rules:
                    raise Bad("%s:%d: =/ adds to %s, which is not defined"
                              % (where, number, name))
                old = self.rules[name]
                alts = old[1] if old[0] == "alt" else [old]
                more = node[1] if node[0] == "alt" else [node]
                self.rules[name] = ("alt", alts + more)
        if not self.order:
            raise Bad("%s: no rules" % where)
        for number, name, how, body in rule_texts(CORE, "core"):
            if name not in self.rules:
                self.rules[name] = Elements(body, "core").whole()
        self.check()

    def refs(self, node, out):
        if node[0] == "ref":
            out.add(node[1])
        elif node[0] in ("alt", "cat"):
            for n in node[1]:
                self.refs(n, out)
        elif node[0] == "rep":
            self.refs(node[3], out)
        return out

    def check(self):
        for name in list(self.rules):
            for r in self.refs(self.rules[name], set()):
                if r not in self.rules:
                    raise Bad("%s: %s names %s, which is not defined"
                              % (self.where, name, r))
        reached, todo = set(), [self.order[0]]
        while todo:
            name = todo.pop()
            if name in reached:
                continue
            reached.add(name)
            todo.extend(self.refs(self.rules[name], set()))
        unused = [n for n in self.order if n not in reached]
        if unused:
            raise Bad("%s: not reached from %s: %s" % (self.where,
                      self.order[0], ", ".join(unused)))


# ============================================================================
# 2.  MATCHING
# ============================================================================

EMPTY = frozenset()
ASCII_LOWER = dict((c, c + 32) for c in range(0x41, 0x5B))


def merge(spans):
    spans = sorted(spans)
    out = []
    for lo, hi in spans:
        if out and lo <= out[-1][1] + 1:
            out[-1] = (out[-1][0], max(out[-1][1], hi))
        else:
            out.append((lo, hi))
    return out


class Matcher:
    """a grammar compiled to match a text: rule(pos) is the set of places a
    match of the rule from pos can end."""

    def __init__(self, grammar):
        self.g = grammar
        self.classes = {}
        self.compiled = {}
        for name in grammar.rules:
            self.char_class(("ref", name), set())

    # a rule that is one character of a set is matched as one
    def char_class(self, node, seen):
        kind = node[0]
        if kind == "rng":
            return [(node[1], node[2])]
        if kind == "str" and len(node[1]) == 1:
            c = node[1]
            if node[2] or c.lower() == c.upper():
                return [(ord(c), ord(c))]
            return merge([(ord(c.lower()),) * 2, (ord(c.upper()),) * 2])
        if kind == "alt":
            spans = []
            for n in node[1]:
                s = self.char_class(n, seen)
                if s is None:
                    return None
                spans += s
            return merge(spans)
        if kind == "ref":
            name = node[1]
            if name in self.classes:
                return self.classes[name]
            if name in seen:
                return None
            s = self.char_class(self.g.rules[name], seen | {name})
            self.classes[name] = s
            return s
        return None

    def match(self, start, text):
        """the places a match of rule start from 0 can end, and how far the
        match got: (ends, furthest, expected)."""
        run = Run(self, text)
        f = run.compile(("ref", start), top=True)
        ends = f(0)
        return ends, run.far, sorted(run.expected)


class Run:
    def __init__(self, matcher, text):
        self.m = matcher
        self.text = text
        self.n = len(text)
        self.memo = {}
        self.active = set()
        self.far = 0
        self.expected = set()
        self.fns = {}

    def fail(self, pos, what):
        if pos > self.far:
            self.far, self.expected = pos, {what}
        elif pos == self.far:
            self.expected.add(what)

    def compile(self, node, top=False, name=None):
        key = (id(node), top)
        if key in self.fns:
            return self.fns[key]
        f = self._compile(node, top, name)
        self.fns[key] = f
        return f

    def _compile(self, node, top, name):
        kind = node[0]
        if kind == "ref" and not top:
            spans = self.m.classes.get(node[1])
            if spans is not None:
                return self.one(spans, node[1])
            return self.ref(node[1])
        if kind == "ref":
            return self.compile(self.m.g.rules[node[1]], top=top,
                                name=node[1])
        if kind == "rng":
            return self.one([(node[1], node[2])], "%%x%X-%X" % node[1:])
        if kind == "str":
            return self.string(node[1], node[2])
        if kind == "alt":
            spans = self.m.char_class(node, set())
            if spans is not None:
                return self.one(spans, name or "a character")
            fs = [self.compile(n) for n in node[1]]

            def alt(pos):
                out = set()
                for f in fs:
                    out |= f(pos)
                return out
            return alt
        if kind == "cat":
            fs = [self.compile(n) for n in node[1]]

            def cat(pos):
                at = {pos}
                for f in fs:
                    nxt = set()
                    for p in at:
                        nxt |= f(p)
                    if not nxt:
                        return EMPTY
                    at = nxt
                return at
            return cat
        if kind == "rep":
            return self.rep(node[1], node[2], node[3], top)
        if kind == "prose":
            raise Bad("a prose value cannot be matched: <%s>" % node[1])
        raise Bad("no such node: %r" % (node,))

    def one(self, spans, what):
        los = [lo for lo, _ in spans]
        text, n = self.text, self.n

        def has(c):
            o = ord(c)
            i = bisect.bisect_right(los, o) - 1
            return i >= 0 and o <= spans[i][1]

        def one(pos):
            if pos < n and has(text[pos]):
                return {pos + 1}
            self.fail(pos, what)
            return EMPTY
        one.has = has
        return one

    def string(self, s, sensitive):
        text, n, size = self.text, self.n, len(s)
        low = s if sensitive else s.translate(ASCII_LOWER)
        what = '"%s"' % s

        def string(pos):
            got = text[pos:pos + size]
            if (got if sensitive else got.translate(ASCII_LOWER)) == low:
                return {pos + size}
            self.fail(pos, what)
            return EMPTY
        return string

    def rep(self, lo, hi, node, top):
        f = self.compile(node)
        has = getattr(f, "has", None)
        if has is not None:
            return self.run_of(lo, hi, has, f)

        def rep(pos):
            out = set()
            at = {pos}
            count = 0
            seen = set()
            while at:
                if count >= lo:
                    at -= seen
                    seen |= at
                    out |= at
                if hi is not None and count >= hi:
                    break
                nxt = set()
                for p in at:
                    nxt |= f(p)
                count += 1
                if top and len(nxt) == 1:
                    self.purge(min(nxt))
                at = nxt
            return out
        return rep

    def run_of(self, lo, hi, has, f):
        """a repetition of one character of a set: every length the run
        allows."""
        text, n = self.text, self.n

        def run(pos):
            end = pos
            while end < n and (hi is None or end - pos < hi) and \
                    has(text[end]):
                end += 1
            if end - pos < lo:
                f(end)
                return EMPTY
            if end < n:
                f(end)
            return set(range(pos + lo, end + 1))
        return run

    def ref(self, name):
        node = self.m.g.rules[name]
        memo, active = self.memo, self.active
        inner = []

        def ref(pos):
            at = memo.get(pos)
            if at is not None and name in at:
                return at[name]
            if (name, pos) in active:
                raise Bad("%s reaches itself before reading anything"
                          % name)
            if not inner:
                inner.append(self.compile(node, name=name))
            active.add((name, pos))
            try:
                out = frozenset(inner[0](pos))
            finally:
                active.discard((name, pos))
            memo.setdefault(pos, {})[name] = out
            return out
        return ref

    def purge(self, below):
        dead = [p for p in self.memo if p < below]
        for p in dead:
            del self.memo[p]


# ============================================================================
# 3.  THE SPECS AND THE FILES
# ============================================================================

def load_specs(tree):
    specs = {}
    for name in SPEC_NAMES:
        path = os.path.join(tree, SPECS, "desc_%s.abnf" % name)
        with open(path, encoding="utf-8") as f:
            g = Grammar(f.read(), os.path.relpath(path, tree))
        specs[name] = (g, Matcher(g))
    return specs


def drift(specs):
    """rules that two specs define, defined differently."""
    seen, out = {}, []
    for name in SPEC_NAMES:
        g = specs[name][0]
        for rule in g.order:
            node = g.rules[rule]
            if rule in seen and seen[rule][1] != node:
                out.append("%s: desc_%s.abnf and desc_%s.abnf define it "
                           "differently" % (rule, seen[rule][0], name))
            seen.setdefault(rule, (name, node))
    return out


def kind_of(path):
    """the spec a data file is checked against, or None."""
    base = os.path.basename(path)
    if base == "features.dims":
        return "dims"
    if base == "language.def":
        return "language"
    if base == "elicit.def":
        return "elicit"
    if base == "morphology.rules":
        return "rules"
    ext = os.path.splitext(base)[1]
    return {".def": "lists", ".lex": "lex", ".gram": "gram",
            ".msg": "msg", ".pack": "pack", ".corpus": "corpus",
            ".logic": "logic",
            ".concepts": "concepts"}.get(ext)


def where(text, pos):
    line = text.count("\n", 0, pos) + 1
    start = text.rfind("\n", 0, pos) + 1
    end = text.find("\n", pos)
    return line, pos - start + 1, text[start:end if end >= 0 else None]


def check_text(specs, kind, text):
    """None when text matches the spec whole; else (line, column, the line,
    what was expected there)."""
    g, m = specs[kind]
    ends, far, expected = m.match(g.order[0], text)
    if len(text) in ends:
        return None
    pos = max(far, max(ends) if ends else 0)
    line, col, shown = where(text, pos)
    return line, col, shown, expected


def data_files(tree):
    out = []
    for top in ("res/desc", "scripts/desc_gen_fixture"):
        for folder, dirs, files in os.walk(os.path.join(tree, top)):
            dirs.sort()
            for f in sorted(files):
                out.append(os.path.relpath(os.path.join(folder, f), tree))
    return out


def report(path, kind, fault):
    if fault is None:
        print("ok    %-44s desc_%s.abnf" % (path, kind))
        return 0
    line, col, shown, expected = fault
    print("FAIL  %s:%d:%d: does not match desc_%s.abnf" % (path, line, col,
                                                             kind))
    print("        %s" % shown)
    print("        %s^" % (" " * (col - 1)))
    if expected:
        print("        expected: %s" % ", ".join(expected[:12]))
    return 1


def check_tree(tree, specs):
    failed, count = 0, 0
    for path in data_files(tree):
        kind = kind_of(path)
        if kind is None:
            if path.startswith("res/desc/"):
                print("FAIL  %s: no spec for this kind of file" % path)
                failed += 1
            continue
        with open(os.path.join(tree, path), encoding="utf-8") as f:
            text = f.read()
        count += 1
        failed += report(path, kind, check_text(specs, kind, text))
    return failed, count


def read_cases(path):
    """the self-test's cases: [(line, spec, verdict, what, text)]."""
    cases, current = [], None
    with open(path, encoding="utf-8") as f:
        lines = f.read().split("\n")
    if lines and lines[-1] == "":
        lines.pop()
    for number, line in enumerate(lines, 1):
        m = re.match(r"^=== (\w+) (ok|no): (.*)$", line)
        if m:
            if m.group(1) not in SPEC_NAMES:
                raise Bad("%s:%d: no spec %s" % (path, number, m.group(1)))
            current = [number, m.group(1), m.group(2), m.group(3), ""]
            cases.append(current)
        elif line.startswith("==="):
            raise Bad("%s:%d: === SPEC ok|no: what" % (path, number))
        elif current is not None:
            current[4] += line + "\n"
    return cases


def selftest(tree, specs):
    path = os.path.join(tree, CASES)
    failed = 0
    cases = read_cases(path)
    for number, kind, verdict, what, text in cases:
        fault = check_text(specs, kind, text)
        if (fault is None) != (verdict == "ok"):
            failed += 1
            print("FAIL  %s:%d: %s %s: %s" % (CASES, number, kind, verdict,
                                             what))
            if fault:
                print("        line %d, column %d: %s" % fault[:3])
                print("        expected: %s" % ", ".join(fault[3][:12]))
    print("selftest: %d of %d cases as meant" % (len(cases) - failed,
                                                 len(cases)))
    return failed


def main(argv):
    sys.setrecursionlimit(20000)
    p = argparse.ArgumentParser(description="desc's files against their "
                                "ABNF specs")
    p.add_argument("--tree", default=os.path.dirname(os.path.dirname(HERE)))
    p.add_argument("--selftest", action="store_true")
    p.add_argument("--spec", nargs="+", metavar=("NAME", "FILE"))
    a = p.parse_args(argv)
    tree = os.path.abspath(a.tree)
    try:
        specs = load_specs(tree)
    except (Bad, OSError) as e:
        print("FAIL  %s" % e)
        return 1
    faults = drift(specs)
    for d in faults:
        print("FAIL  drift: %s" % d)
    failed = len(faults)
    if a.selftest:
        try:
            failed += selftest(tree, specs)
        except Bad as e:
            print("FAIL  %s" % e)
            return 1
        return 1 if failed else 0
    if a.spec:
        kind, files = a.spec[0], a.spec[1:]
        if kind not in specs:
            print("FAIL  no spec %s" % kind)
            return 1
        for path in files:
            with open(path, encoding="utf-8") as f:
                failed += report(path, kind, check_text(specs, kind,
                                                        f.read()))
        return 1 if failed else 0
    bad, count = check_tree(tree, specs)
    failed += bad
    differ = len(set(d.split(":")[0] for d in faults))
    print("abnf: %d of %d files match their specs; %d specs, %d rules shared, "
          "%s" % (count - bad, count, len(specs), shared_count(specs),
                  "%d of them defined differently" % differ if differ
                  else "each the same in every spec"))
    return 1 if failed else 0


def shared_count(specs):
    names = {}
    for name in SPEC_NAMES:
        for rule in specs[name][0].order:
            names[rule] = names.get(rule, 0) + 1
    return sum(1 for n in names.values() if n > 1)


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
