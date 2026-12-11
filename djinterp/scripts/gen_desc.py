#!/usr/bin/env python3
"""gen_desc.py -- make desc's data into C and C++.

desc's languages are data first: res/desc/ holds them as text, and this
script makes that text the tables the engine reads and the types the C++ face
checks. It reads

  res/desc/features.dims          the feature dimensions every language
                                    draws on
  res/desc/<tag>/language.def     a language: its profile, the dimensions
                                    and values it uses, its forms, its
                                    orthography, and the functions that hold
                                    what tables cannot (number words)
  res/desc/<tag>/morphology.rules its regular forms, and the lemma an
                                    unknown form would have
  res/desc/<tag>/<name>.def       lists its functions read (articles.def)
  res/desc/<tag>/elicit.def       the word form's questions (desc_elicit.h)
  res/desc/<tag>/messages.msg     the engine's sentences, in the language
  res/desc/<tag>/core.lex, .gram  its core words and constructions
  res/desc/<tag>/<domain>.lex, .gram, .msg
                                    a module's words, constructions and
                                    sentences (container.stack)

and writes, for the languages it finds,

  inc/djinterp/c/desc/desc_layout.h      the feature layout: each
                                             dimension's place, each
                                             language's word
  inc/djinterp/cpp/desc/desc_layout.hpp  the same, as types
  src/djinterp/c/desc/desc_<tag>_data.c  a language, whole
  src/djinterp/c/desc/desc_<tag>_elicit_data.c
                                             its word-form questions
  inc/djinterp/cpp/desc/desc_<tag>_grammar.hpp
                                             its constructions, as handles
  and each module's data (MODULES below).

THE LAYOUT. A dimension sits at one place, coded one way, in every language
that has it; dimensions are placed most common first (the most languages,
then the registry's rank), those that the same languages share together; a
field never crosses an octet; and two dimensions no one language has both may
share bits, so a language's word holds only octets of its own. A dimension is
as wide as the largest code a built language uses of it.

  usage:  python3 -I scripts/gen_desc.py [--check] [--report] [--selftest]
          --check     writes nothing; reports each file that differs from
                      what would be written, and exits 1 if any does
          --report    prints the layout: each language's octets, and the bits
                      it holds, leaves unused and sees of others'
          --selftest  lays out the three-language fixture under
                      scripts/gen_desc_fixture/ and checks it against the
                      layout made by hand for English, French and Latin
"""
import os
import re
import sys

ROOT = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)),
                                     ".."))
RES = "res/desc"
# ELICIT: the file of a language's word-form questions, not a lists file
ELICIT = "elicit.def"
SPECS_DIR = "res/abnf/desc"
CREATED = "2026.11.25"
REVISED = "2026.11.25"
AUTHOR = "Samuel 'teer' Neal-Blim"
ME = "scripts/gen_desc.py"

# a module's data: its domain (the files' stem), where its C goes, its C names'
# prefix, its sentences' constants' prefix, the language it is written in
# first (whose sentences name the rest), its C++ grammar header and namespace
MODULES = [
    {
        "domain":   "container.stack",
        "c":        "src/djinterp/c/container/stack/min_stack_desc_data",
        "prefix":   "dj_internal_min_stack",
        "says":     "D_INTERNAL_MIN_STACK_SAY",
        "first":    "en",
        "hpp":      "inc/djinterp/cpp/container/stack/"
                    "min_stack_desc_grammar.hpp",
        "ns":       "stack",
        "what":     "min_stack",
    },
]

CATEGORIES = ["noun", "name", "pronoun", "verb", "aux", "adj", "adv", "det",
              "prep", "conj", "wh", "filler", "unit", "particle", "modal",
              "op"]
FLAGS = {"an": 0x0001, "a": 0x0002, "invariant": 0x0004,
         "plural-only": 0x0008, "mass": 0x0010, "the": 0x0020,
         "double": 0x0040, "function": 0x0080, "spelled": 0x0100,
         "aspirate": 0x0200}
ORDERS = ["svo", "sov", "vso", "vos", "ovs", "osv"]
HOOKS = {"article": "article", "number-read": "number_read",
         "number-write": "number_write", "inflect": "inflect",
         "lemma": "lemma"}


class Bad(Exception):
    """a data file's fault: where, and what."""


# ============================================================================
# 1.  READING TEXT
# ============================================================================

def tokens(text, where):
    """a line's words: runs of non-space, or "quoted" (\\" and \\\\ escaped)."""
    out, i, n = [], 0, len(text)
    while i < n:
        c = text[i]
        if c.isspace():
            i += 1
        elif c == '"':
            j, s = i + 1, ""
            while j < n and text[j] != '"':
                if text[j] == "\\" and j + 1 < n:
                    j += 1
                s += text[j]
                j += 1
            if j >= n:
                raise Bad("%s: an unended quote" % where)
            out.append(Quoted(s))
            i = j + 1
        else:
            j = i
            while j < n and not text[j].isspace():
                j += 1
            if '"' in text[i:j]:
                raise Bad("%s: a quote inside a word" % where)
            out.append(text[i:j])
            i = j
    return out


class Quoted(str):
    """a quoted word."""
    def __new__(cls, text):
        s = str.__new__(cls, text)
        s.text = text
        return s


def strip_comment(line):
    """a line without its comment: a # at its start or after a space,
    outside quotes (in which \\" is a quote, as tokens reads them)."""
    quoted, escaped = False, False
    for i, c in enumerate(line):
        if escaped:
            escaped = False
        elif quoted and c == "\\":
            escaped = True
        elif c == '"':
            quoted = not quoted
        elif c == "#" and not quoted and (i == 0 or line[i - 1].isspace()):
            return line[:i].rstrip()
    return line.rstrip()


def logical(path):
    """a data file's lines, (number, text), comments and blank lines gone; a
    line that starts with a space continues the one before it."""
    with open(path, encoding="utf-8") as f:
        raw = f.read().split("\n")
    out = []
    for number, line in enumerate(raw, 1):
        bare = strip_comment(line)
        if not bare.strip():
            continue
        if line[:1].isspace() and out:
            out[-1] = (out[-1][0], out[-1][1] + " " + bare.strip())
        else:
            out.append((number, bare))
    return out


def text_lines(path):
    """a .lex or .gram file's lines as they are, blank ones gone: the
    engine reads them at run time, comments and all."""
    with open(path, encoding="utf-8") as f:
        return [l.rstrip() for l in f.read().split("\n") if l.strip()]


# ============================================================================
# 2.  THE DATA
# ============================================================================

def read_dims(path):
    """features.dims: [{name, rank, values: [(code, value, ident)]}]."""
    dims, seen = [], {}
    for number, line in logical(path):
        where = "%s:%d" % (os.path.relpath(path, ROOT), number)
        m = re.match(r"^dimension\s+([a-z]+)\s+rank=(\d+)\s*:\s*(.*)$", line)
        if not m:
            raise Bad("%s: not a dimension line" % where)
        values = []
        for field in m.group(3).split():
            v = re.match(r"^(\d+)=([a-z0-9]+)(?:/([a-z]+))?$", field)
            if not v:
                raise Bad("%s: not a value: %s" % (where, field))
            code, value = int(v.group(1)), v.group(2)
            if value in seen:
                raise Bad("%s: %s is %s's already" % (where, value,
                                                     seen[value]))
            seen[value] = m.group(1)
            values.append((code, value, (v.group(3) or value).upper()))
        if sorted(c for c, _, _ in values) != list(range(1, len(values) + 1)):
            raise Bad("%s: codes run 1, 2, 3 ..." % where)
        dims.append({"name": m.group(1), "rank": int(m.group(2)),
                     "values": values})
    return dims


def read_language(folder, dims):
    """language.def: the language, as a dict."""
    path = os.path.join(folder, "language.def")
    lang = {"forms": [], "features": {}, "hooks": {}, "ordinals": [],
            "contractions": [],
            "profile": {"order": "svo", "adjectives": "before",
                        "adpositions": "before", "articles": "yes",
                        "serial-comma": "no", "group": ",", "decimal": ".",
                        "number-flags": []},
            "space-before": "", "space": " "}
    by_name = dict((d["name"], d) for d in dims)
    for number, line in logical(path):
        where = "%s:%d" % (os.path.relpath(path, ROOT), number)
        t = tokens(line, where)
        key, rest = t[0], t[1:]
        if not rest:
            raise Bad("%s: %s with nothing after it" % (where, key))
        if key == "language":
            if len(rest) < 2:
                raise Bad("%s: language TAG NAME" % where)
            lang["tag"], lang["name"] = rest[0], " ".join(rest[1:])
        elif key in lang["profile"]:
            lang["profile"][key] = profile_value(key, rest, where)
        elif key == "features":
            for field in rest:
                d, _, values = field.partition("=")
                if d not in by_name:
                    raise Bad("%s: no dimension %s" % (where, d))
                codes = dict((v, c) for c, v, _ in by_name[d]["values"])
                for v in values.split(","):
                    if v not in codes:
                        raise Bad("%s: %s has no value %s" % (where, d, v))
                lang["features"][d] = values.split(",")
        elif key == "form":
            if len(rest) != 4 or rest[0] not in CATEGORIES or \
                    not re.match(r"^\d+$", rest[1]):
                raise Bad("%s: form CATEGORY SLOT NAME FEATURES" % where)
            lang["forms"].append((rest[0], int(rest[1]),
                                  "" if rest[2] == "-" else rest[2],
                                  "" if rest[3] == "-" else rest[3]))
        elif key == "ordinals":
            lang["ordinals"] = list(rest)
        elif key == "contraction":
            if len(rest) < 2 or not all(isinstance(r, Quoted) for r in rest):
                raise Bad("%s: contraction \"FORM\" \"WORDS\" ..." % where)
            form = rest[0].text
            if form != form.lower() or " " in form or not form:
                raise Bad("%s: a contraction is one word in small letters: "
                          "%s" % (where, form))
            if form in [f for f, _ in lang["contractions"]]:
                raise Bad("%s: %s is a contraction already" % (where, form))
            ways = [r.text for r in rest[1:]]
            for w in ways:
                if not w.strip() or w != " ".join(w.split()):
                    raise Bad("%s: not a run of words: \"%s\"" % (where, w))
            if len(set(ways)) != len(ways):
                raise Bad("%s: %s is read the same way twice" % (where, form))
            lang["contractions"].append((form, ways))
        elif key in ("space-before", "space"):
            if len(rest) != 1:
                raise Bad("%s: %s takes one word" % (where, key))
            lang[key] = rest[0].text if isinstance(rest[0], Quoted) else rest[0]
        elif key == "hook":
            if len(rest) != 2 or rest[0] not in HOOKS:
                raise Bad("%s: no hook %s" % (where, " ".join(rest)))
            if not re.match(r"^[A-Za-z_][A-Za-z0-9_]*$", rest[1]):
                raise Bad("%s: not a C name: %s" % (where, rest[1]))
            lang["hooks"][HOOKS[rest[0]]] = rest[1]
        else:
            raise Bad("%s: not a key: %s" % (where, key))
    if "tag" not in lang:
        raise Bad("%s: no language line" % path)
    if lang["tag"] != os.path.basename(folder):
        raise Bad("%s: its tag is not its folder's" % path)
    return lang


PROFILE = {"order": ORDERS, "adjectives": ["before", "after"],
           "adpositions": ["before", "after"], "articles": ["yes", "no"],
           "serial-comma": ["yes", "no"]}


def profile_value(key, rest, where):
    """a profile line's value: number-flags' words, or the one word of any
    other, one the engine has a name for where it has names."""
    if key == "number-flags":
        return list(rest)
    if len(rest) != 1:
        raise Bad("%s: %s takes one word" % (where, key))
    if key in PROFILE and rest[0] not in PROFILE[key]:
        raise Bad("%s: %s is one of %s" % (where, key,
                                           ", ".join(PROFILE[key])))
    return rest[0]


def read_rules(path, lang):
    """morphology.rules: its classes, lists, heads and rules."""
    slots = {}
    for category, slot, name, _ in lang["forms"]:
        slots[(category, name or "base")] = slot
    m = {"classes": [], "lists": {}, "heads": {}, "rules": []}
    for number, line in logical(path):
        where = "%s:%d" % (os.path.relpath(path, ROOT), number)
        if line.startswith("class "):
            c = re.match(r"^class\s+([A-Z])\s*=\s*(.*)$", line)
            if not c:
                raise Bad("%s: class X = letters" % where)
            words = c.group(2).split()
            letters, complement = "", False
            for w in words:
                if w.startswith("!"):
                    complement = True
                    base = [k for k in m["classes"] if k[0] == w[1:]]
                    if not base or base[0][2]:
                        raise Bad("%s: !%s names no plain class" % (where,
                                                                    w[1:]))
                    letters += base[0][1]
                else:
                    letters += w
            m["classes"].append((c.group(1), letters, complement))
        elif line.startswith("list "):
            c = re.match(r"^list\s+([a-z]+)\s*=\s*(.*)$", line)
            if not c:
                raise Bad("%s: list name = words" % where)
            m["lists"][c.group(1)] = c.group(2).split()
        elif line.startswith("head "):
            c = re.match(r'^head\s+([a-z]+)\s*=\s*before\s+"([^"]*)"\s*\|\s*'
                         r'last$', line)
            if not c:
                raise Bad('%s: head CATEGORY = before "TEXT" | last' % where)
            m["heads"][c.group(1)] = c.group(2)
        else:
            c = re.match(r"^(lemma\s+)?(.*?)\s*:\s*(.*?)\s*=>\s*(.*)$", line)
            if not c:
                raise Bad("%s: not a rule" % where)
            reverse = bool(c.group(1))
            targets = []
            for target in c.group(2).split(","):
                cat, _, form = target.strip().partition(" ")
                if (cat, form) not in slots:
                    raise Bad("%s: %s has no form %s" % (where, cat, form))
                targets.append((cat, slots[(cat, form)]))
            tests = [rule_test(w, where, m, slots, targets)
                     for w in c.group(3).split()]
            steps = [rule_step(w, where, slots, targets)
                     for w in c.group(4).split()]
            if not steps:
                raise Bad("%s: a rule with nothing to do" % where)
            for cat, slot in targets:
                m["rules"].append({"category": cat, "form": slot,
                                   "reverse": reverse, "tests": tests,
                                   "steps": steps, "line": number})
    return m


def pattern(text, m, where):
    """an ends= pattern: letters, and a class as [X], a byte below 32."""
    out, i = "", 0
    while i < len(text):
        if text[i] == "[":
            j = text.find("]", i)
            if j < 0:
                raise Bad("%s: an unclosed [ in %s" % (where, text))
            names = [k[0] for k in m["classes"]]
            if text[i + 1:j] not in names:
                raise Bad("%s: no class %s" % (where, text[i + 1:j]))
            out += chr(names.index(text[i + 1:j]) + 1)
            i = j + 1
        else:
            out += text[i]
            i += 1
    return out


def rule_test(word, where, m, slots, targets):
    neg = word.startswith("!")
    w = word[1:] if neg else word
    if w == "capital":
        return {"kind": "CAPITAL", "negate": neg}
    k = re.match(r"^(ends|in|flag|listed)=(.*)$|^(groups)=(\d+)$", w)
    s = re.match(r"^size(>=|>|<)(\d+)$", w)
    if s:
        kind = {">=": "SIZE_GE", ">": "SIZE_GT", "<": "SIZE_LT"}[s.group(1)]
        return {"kind": kind, "negate": neg, "number": int(s.group(2))}
    if not k:
        raise Bad("%s: not a condition: %s" % (where, word))
    key, value = k.group(1, 2) if k.group(1) else k.group(3, 4)
    if key == "ends":
        return {"kind": "ENDS", "negate": neg,
                "texts": [pattern(p, m, where) for p in value.split("|")]}
    if key == "in":
        if value not in m["lists"]:
            raise Bad("%s: no list %s" % (where, value))
        return {"kind": "IN", "negate": neg, "list": value}
    if key == "flag":
        bits = 0
        for f in value.split("|"):
            if f not in FLAGS:
                raise Bad("%s: no flag %s" % (where, f))
            bits |= FLAGS[f]
        return {"kind": "FLAG", "negate": neg, "number": bits,
                "names": value.split("|")}
    if key == "listed":
        cat = targets[0][0]
        if (cat, value) not in slots:
            raise Bad("%s: %s has no form %s" % (where, cat, value))
        return {"kind": "LISTED", "negate": neg, "number": slots[(cat, value)]}
    names = [c[0] for c in m["classes"]]
    if "V" not in names:
        raise Bad("%s: groups= counts class V, and there is none" % where)
    return {"kind": "GROUPS", "negate": neg, "number": int(value),
            "class": names.index("V") + 1}


def rule_step(word, where, slots, targets):
    if word == "keep":
        return {"kind": "KEEP"}
    if word == "none":
        return {"kind": "NONE"}
    if word == "+@":
        return {"kind": "DOUBLE"}
    if re.match(r"^-\d+$", word):
        return {"kind": "DROP", "number": int(word[1:])}
    if word.startswith("+"):
        return {"kind": "ADD", "text": word[1:]}
    k = re.match(r"^(=|as=)([a-z]+)$", word)
    if k:
        cat = targets[0][0]
        if (cat, k.group(2)) not in slots:
            raise Bad("%s: %s has no form %s" % (where, cat, k.group(2)))
        return {"kind": "LISTED" if k.group(1) == "=" else "AS",
                "number": slots[(cat, k.group(2))]}
    raise Bad("%s: not an action: %s" % (where, word))


def read_lists(path):
    """a .def of lists: [(name, words)], in order."""
    out = []
    for number, line in logical(path):
        t = tokens(line, "%s:%d" % (os.path.relpath(path, ROOT), number))
        out.append((t[0], [str(x.text if isinstance(x, Quoted) else x)
                           for x in t[1:]]))
    return out


def read_messages(path):
    """a .msg: [(key, text)], in order, each key once."""
    out = []
    for number, line in logical(path):
        where = "%s:%d" % (os.path.relpath(path, ROOT), number)
        m = re.match(r"^([a-z][a-z0-9-]*)\s*=\s?(.*)$", line)
        if not m:
            raise Bad("%s: key = text" % where)
        value = m.group(2).strip()
        if value.startswith('"'):
            t = tokens(value, where)
            if len(t) != 1 or not isinstance(t[0], Quoted):
                raise Bad("%s: a quoted value, alone" % where)
            value = t[0].text
        if m.group(1) in [k for k, _ in out]:
            raise Bad("%s: %s twice" % (where, m.group(1)))
        out.append((m.group(1), value))
    return out


def engine_messages():
    """the engine's messages' names, in order, from desc_language.h."""
    path = os.path.join(ROOT, "inc/djinterp/c/desc/desc_language.h")
    with open(path, encoding="utf-8") as f:
        found = re.findall(r"#define D_DESC_MESSAGE_([A-Z_]+)\s+(\d+)u",
                           f.read())
    names = [n.lower().replace("_", "-") for n, i in sorted(
             found, key=lambda x: int(x[1]))]
    return names


def gram_uncomment(line):
    """a .gram line without the comment after it: from a # after white space
    and outside quotes, as desc_grammar.c reads it. In the meaning, after
    "=>", a backslash in a quote takes the character after it; a pattern's
    quoted word has no escapes."""
    quoted, meaning, i = False, False, 0
    while i < len(line):
        c = line[i]
        if quoted:
            if c == "\\" and meaning and i + 1 < len(line):
                i += 1
            elif c == '"':
                quoted = False
        elif c == '"':
            quoted = True
        elif line.startswith("=>", i):
            meaning = True
        elif c == "#" and i > 0 and line[i - 1] in " \t":
            return line[:i].rstrip(" \t")
        i += 1
    return line


def constructions(lines):
    """a .gram's constructions: [(category, name, line)], each line without
    its comment. An expect line (DS3 A: "expect A B on W... # why") is none:
    it goes into the pack with the other lines, and desc_grammar.c reads it
    for step 4's frontend."""
    out = []
    for line in lines:
        if re.match(r"^(expect|open)[ \t]", line):
            continue
        m = re.match(r"^([A-Z][A-Z0-9]*)\s+([a-z][a-z0-9.\-]*)\b(.*)$", line)
        if m:
            out.append((m.group(1), m.group(2),
                        gram_uncomment(line).strip()))
    return out


# ============================================================================
# 3.  THE LAYOUT
# ============================================================================

def lay_out(dims, langs):
    """every dimension a built language has, placed: {name: (shift, width,
    languages)}; and each language's word: {tag: {...}}."""
    users = dict((d["name"], sorted(t for t in langs
                                    if d["name"] in langs[t]["features"]))
                 for d in dims)
    present = [d for d in dims if users[d["name"]]]
    width = {}
    for d in present:
        codes = dict((v, c) for c, v, _ in d["values"])
        top = max(codes[v] for t in users[d["name"]]
                  for v in langs[t]["features"][d["name"]])
        width[d["name"]] = top.bit_length()

    def group_key(d):
        same = [e for e in present if users[e["name"]] == users[d["name"]]]
        return (-len(users[d["name"]]), min(e["rank"] for e in same),
                d["rank"])

    placed = {}
    for d in sorted(present, key=group_key):
        name, w, mine = d["name"], width[d["name"]], set(users[d["name"]])
        taken = 0
        for other, (shift, ow, theirs) in placed.items():
            if mine & set(theirs):
                taken |= ((1 << ow) - 1) << shift
        shift = 0
        while True:
            field = ((1 << w) - 1) << shift
            if (shift // 8) == ((shift + w - 1) // 8) and not taken & field:
                break
            shift += 1
        placed[name] = (shift, w, users[name])

    words = {}
    for t in langs:
        fields = hi = 0
        for name, (shift, w, who) in placed.items():
            if t in who:
                fields |= ((1 << w) - 1) << shift
                hi |= 1 << (shift + w - 1)
        octets = max(1, (fields.bit_length() + 7) // 8)
        span = (1 << (8 * octets)) - 1
        foreign = 0
        for name, (shift, w, who) in placed.items():
            if t not in who:
                foreign |= (((1 << w) - 1) << shift) & span
        if fields.bit_length() > FEATURE_BITS_MOST:
            raise Bad("%s's features need %d bits; desc's feature word "
                      "holds at most %d (D_CFG_DESC_FEATURE_BITS)"
                      % (langs[t]["name"], fields.bit_length(),
                         FEATURE_BITS_MOST))
        words[t] = {"fields": fields, "hi": hi, "lo": fields & ~hi,
                    "octets": octets, "unused": span & ~fields & ~foreign,
                    "foreign": foreign & ~fields,
                    "bits": fields.bit_length()}
    return placed, words


# the widths the engine's feature word may have (D_CFG_DESC_FEATURE_BITS)
FEATURE_BITS_MOST = 64


def word_type(octets):
    """the narrowest unsigned type that holds a word of so many octets."""
    return {1: "uint8_t", 2: "uint16_t", 3: "uint32_t",
            4: "uint32_t"}.get(octets, "uint64_t")


def report(dims, placed, words, langs):
    out = []
    for t in sorted(words, key=lambda x: (x != "en", x)):
        w = words[t]
        out.append("%s (%s): %d octet%s, fields 0x%X, high 0x%X, low 0x%X"
                   % (t, langs[t]["name"], w["octets"],
                      "" if w["octets"] == 1 else "s", w["fields"], w["hi"],
                      w["lo"]))
        out.append("    unused bits %d (0x%X); others' bits seen %d (0x%X)"
                   % (bin(w["unused"]).count("1"), w["unused"],
                      bin(w["foreign"]).count("1"), w["foreign"]))
    for d in dims:
        if d["name"] in placed:
            shift, wd, who = placed[d["name"]]
            out.append("  %-9s bits %2d-%-2d  %s" % (d["name"], shift,
                                                     shift + wd - 1,
                                                     " ".join(who)))
    return "\n".join(out)


# ============================================================================
# 4.  WRITING C
# ============================================================================

def tag_of(path):
    parts = path.split("/")
    lang = "c" if parts[-1].endswith((".h", ".c")) else "cpp"
    folders = parts[1:-1]
    if folders[:1] == ["djinterp"]:
        folders = folders[1:]
    if folders[:1] in (["c"], ["cpp"]):
        lang = folders[0]
        folders = folders[1:]
    return "[%s][%s]" % (lang, folders[0]) if folders else "[%s]" % lang


def banner(path, paragraphs):
    """djinterp's banner, its geometry included."""
    import textwrap
    name = os.path.basename(path)
    head = "* djinterp %s " % tag_of(path)
    body = []
    for i, para in enumerate(paragraphs):
        if i:
            body.append("*")
        lines = textwrap.wrap(" ".join(para.split()), 78,
                              initial_indent="   ", break_on_hyphens=False)
        body += ["* " + l if k else "*" + l for k, l in enumerate(lines)]
    created = "* author(s): " + AUTHOR
    created += ("created: " + CREATED).rjust(80 - len(created))
    return "\n".join(["/" + "*" * 79, head + name.rjust(80 - len(head)), "*"] +
                     body + ["*", "*", "* path:      /" + path,
                             "* link(s):   TBA", created,
                             "*" + ("revised: " + REVISED).rjust(79),
                             "*" * 79 + "/"])


def generated(sources):
    return ("GENERATED by %s from %s: edit those and run it again, not this "
            "file." % (ME, sources))


def c_string(text):
    """a C string literal of UTF-8 text: ASCII, each other byte (and each
    byte below 32) a hex escape; a hex digit after one starts a new
    literal, which C joins."""
    out, after_hex = "", False
    for byte in text.encode("utf-8"):
        c = chr(byte)
        if byte >= 127 or byte < 32:
            out += "\\x%02X" % byte
            after_hex = True
            continue
        if after_hex and c in "0123456789abcdefABCDEF":
            out += '" "'
        after_hex = False
        out += ("\\" + c) if c in ("\\", '"') else c
    return '"' + out + '"'


def c_strings(items, indent="    ", width=79):
    """string literals, each followed by a comma, packed into lines."""
    out, line = [], indent
    for item in items:
        lit = (c_string(item) if item is not None else "NULL") + ","
        if len(line) + len(lit) + 1 > width and line.strip():
            out.append(line.rstrip())
            line = indent
        line += lit + " "
    if line.strip():
        out.append(line.rstrip())
    return out


def ident(text):
    return re.sub(r"[^A-Za-z0-9]", "_", text)


def hexu(value, digits=8):
    """a feature constant: 32 bits as 0x...u, wider through UINT64_C, which
    only a build with a 64-bit feature word reaches."""
    if value > 0xFFFFFFFF:
        return "UINT64_C(0x%016X)" % value
    return "0x%0*Xu" % (digits, value)


def write_layout_h(dims, placed, words, langs):
    out_path = "inc/djinterp/c/desc/desc_layout.h"
    built = sorted(langs, key=lambda t: (t != "en", t))
    lines = [banner(out_path, [
        "desc's feature layout: where each grammatical dimension sits in "
        "a word's features, and each language's word. A dimension sits at "
        "one place, coded one way, in every language that has it; the "
        "commonest are placed first, at the word's low octets; and a "
        "language's word is the octets that hold its own dimensions. A "
        "dimension no built language has is 0, as are its values, so code "
        "that names it compiles and finds it never said.",
        generated(RES + "/features.dims and each language's language.def")
        + " The layout is a function of the languages built "
        "(D_CFG_DESC_*): it is made for every language desc has.",
        "HOW TO USE", "desc_lexicon.h includes it; a word's dimension is "
        "D_DESC_FEATURE_<DIMENSION>, its values D_DESC_FEATURE_<VALUE>, "
        "and a language's word D_DESC_<TAG>_FIELDS with its high and low "
        "bits (D_DESC_AGREE). The engine holds every word in a "
        "dj_desc_features.", "OPTIONS", "None.", "CONFIGURATION",
        "D_CFG_DESC_FEATURE_BITS (cfg_desc_session.h), 32 or 64: the engine's "
        "word, by default the narrowest that holds each built language's "
        "(D_DESC_FEATURE_BITS_NEEDED); a build that sets it narrower is "
        "refused. The generator reads the languages under " + RES + ", and "
        "refuses a language whose word needs more than 64 bits."]),
        "",
        "#ifndef DJINTERP_C_DESC_LAYOUT_H",
        "#define DJINTERP_C_DESC_LAYOUT_H 1",
        "",
        "// re_std",
        '#include "../../../re_std/c/cstdint/dstdint.h"  '
        "// uint8_t ... uint64_t",
        "// djinterp",
        '#include "../../config/c/desc/cfg_desc_session.h"  '
        "// D_CFG_DESC_*",
        "",
        "",
        "/*",
        "THE LAYOUT, for " + ", ".join("%s (%s)" % (t, langs[t]["name"])
                                       for t in built),
        "",
    ] + report(dims, placed, words, langs).split("\n") + [
        "*/",
        "",
        "",
        "//" + "=" * 78,
        "// 1.  THE DIMENSIONS",
        "//" + "=" * 78,
        "",
        "// D_DESC_DIMENSION_*",
        "//   constants: each dimension's number, the registry's order; a "
        "language's",
        "// layout lists each one's bits by it (dj_desc_layout).",
    ]
    for i, d in enumerate(dims):
        lines.append("#define %-36s %2du" % ("D_DESC_DIMENSION_" +
                                             d["name"].upper(), i))
    lines.append("#define %-36s %2du" % ("D_DESC_DIMENSIONS", len(dims)))
    lines += ["", "// D_DESC_HAS_*",
              "//   constants: 1 when a built language has the dimension."]
    for d in dims:
        lines.append("#define %-36s %2d" % ("D_DESC_HAS_" +
                                            d["name"].upper(),
                                            1 if d["name"] in placed else 0))
    lines += ["", "", "//" + "=" * 78, "// 2.  WHERE THEY SIT",
              "//" + "=" * 78, "",
              "// D_DESC_FEATURE_*",
              "//   constants: each dimension's bits, then each of its values "
              "in them; a value",
              "// no built language's width reaches is left out, and a "
              "dimension no built",
              "// language has is 0 with all its values."]
    for d in dims:
        shift, w, who = placed.get(d["name"], (0, 0, []))
        mask = ((1 << w) - 1) << shift
        lines.append("")
        lines.append("// %s: %s" % (d["name"], ", ".join(who) if who
                                    else "no built language"))
        lines.append("#define %-36s %s" % ("D_DESC_FEATURE_" +
                                           d["name"].upper(), hexu(mask)))
        for code, value, cid in d["values"]:
            if w and code >= (1 << w):
                continue
            lines.append("#define     %-32s %s" % ("D_DESC_FEATURE_" + cid,
                                                  hexu(code << shift
                                                       if w else 0)))
    lines += ["", "", "//" + "=" * 78, "// 3.  EACH LANGUAGE'S WORD",
              "//" + "=" * 78, "",
              "// D_DESC_<TAG>_*, dj_desc_<tag>_features",
              "//   constants and types: a language's word: the bits its "
              "fields hold, each",
              "// field's high bit and the rest, its octets, and the "
              "narrowest type that holds",
              "// it."]
    for t in built:
        w = words[t]
        T = t.upper()
        typ = word_type(w["octets"])
        lines += ["", "// %s" % langs[t]["name"],
                  "#define %-36s %s" % ("D_DESC_%s_FIELDS" % T,
                                        hexu(w["fields"])),
                  "#define %-36s %s" % ("D_DESC_%s_HI" % T, hexu(w["hi"])),
                  "#define %-36s %s" % ("D_DESC_%s_LO" % T, hexu(w["lo"])),
                  "#define %-36s %du" % ("D_DESC_%s_OCTETS" % T,
                                         w["octets"]),
                  "#define %-36s %du" % ("D_DESC_%s_BITS" % T, w["bits"]),
                  "typedef %s dj_desc_%s_features;" % (typ, t)]
    lines += width_section(built, langs)
    lines += ["", "", "#endif  // DJINTERP_C_DESC_LAYOUT_H", ""]
    return out_path, "\n".join(lines)


def width_section(built, langs):
    """section 4 of desc_layout.h: the engine's feature word, as wide as
    D_CFG_DESC_FEATURE_BITS, by default the narrowest that holds every
    built language's word, and a build that sets it too narrow refused."""
    need = " || \\\n     ".join(
        "(D_CFG_DESC_%s && (D_DESC_%s_BITS > 32))"
        % (langs[t]["name"].upper(), t.upper()) for t in built)
    return [
        "", "", "//" + "=" * 78, "// 4.  THE ENGINE'S WORD", "//" + "=" * 78,
        "",
        "// D_DESC_FEATURE_BITS_NEEDED",
        "//   constant: the narrowest feature word, 32 or 64 bits, that "
        "holds every",
        "// built language's word (D_CFG_DESC_<LANGUAGE>): "
        "D_CFG_DESC_FEATURE_BITS's",
        "// default.",
        "#if " + need if need else "#if 0",
        "    #define D_DESC_FEATURE_BITS_NEEDED 64",
        "#else",
        "    #define D_DESC_FEATURE_BITS_NEEDED 32",
        "#endif",
        "",
        "#ifndef D_CFG_DESC_FEATURE_BITS",
        "    #define D_CFG_DESC_FEATURE_BITS D_DESC_FEATURE_BITS_NEEDED",
        "#endif",
        "",
        "#if (D_CFG_DESC_FEATURE_BITS != 32) && "
        "(D_CFG_DESC_FEATURE_BITS != 64)",
        "    #error \"D_CFG_DESC_FEATURE_BITS must be 32 or 64\"",
        "#endif",
        "#if (D_CFG_DESC_FEATURE_BITS < D_DESC_FEATURE_BITS_NEEDED)",
        "    #error \"D_CFG_DESC_FEATURE_BITS is narrower than a built "
        "language\"",
        "#endif",
        "#if (D_CFG_DESC_FEATURE_BITS == 64) && (RE_STD_HAS_INT64 != 1)",
        "    #error \"D_CFG_DESC_FEATURE_BITS 64 needs uint64_t\"",
        "#endif",
        "",
        "// dj_desc_features",
        "//   type: the engine's feature word, D_CFG_DESC_FEATURE_BITS "
        "wide: what",
        "// every entry, form, slot and agreement holds; a language's own "
        "word (above)",
        "// may be narrower.",
        "#if (D_CFG_DESC_FEATURE_BITS == 64)",
        "    typedef uint64_t dj_desc_features;",
        "#else",
        "    typedef uint32_t dj_desc_features;",
        "#endif"]


def names_table(t, dims, placed, langs):
    """a language's feature names: name, its dimension's bits, its value."""
    rows = []
    for d in dims:
        if d["name"] not in langs[t]["features"]:
            continue
        shift, w, _ = placed[d["name"]]
        for code, value, cid in d["values"]:
            if value in langs[t]["features"][d["name"]]:
                rows.append((value, "D_DESC_FEATURE_" + d["name"].upper(),
                             "D_DESC_FEATURE_" + cid))
    return rows


def features_c(spec, dims):
    """a form's features, named ("pres.3.sg"), as C."""
    if not spec:
        return "0u"
    by_value = {}
    for d in dims:
        for code, value, cid in d["values"]:
            by_value[value] = "D_DESC_FEATURE_" + cid
    return " | ".join(by_value[v] for v in spec.split("."))


TEST_KINDS = ["ENDS", "IN", "SIZE_GT", "SIZE_GE", "SIZE_LT", "FLAG",
              "LISTED", "CAPITAL", "GROUPS"]
STEP_KINDS = ["KEEP", "NONE", "DROP", "ADD", "DOUBLE", "LISTED", "AS"]


def write_pack_c(t, lang, dims, placed, words, rules, lists, messages, lex,
                 gram):
    out_path = "src/djinterp/c/desc/desc_%s_data.c" % t
    p = "dj_internal_desc_" + t
    knob = "D_CFG_DESC_" + lang["name"].upper()
    res = RES + "/" + t
    files = ["language.def", "morphology.rules"] + \
            [n + ".def" for n in sorted(lists)] + \
            ["messages.msg", "core.lex", "core.gram"]
    lines = [banner(out_path, [
        "desc's %s, whole: its profile, its feature layout, its "
        "forms and the rules that make them, the tables its functions read, "
        "its messages, and its core lexicon and grammar, as lines; and the "
        "language itself, dj_desc_%s, which names the functions that hold what "
        "tables cannot (desc_%s.c)." % (lang["name"], t, t),
        generated(res + "/ (" + ", ".join(files) + ")")]),
        '#include "./desc_%s_data.h"  // corresponding header' % t,
        '#include "../../../../inc/djinterp/c/desc/desc_%s.h"  '
        "// dj_desc_%s, its functions" % (t, t),
        "",
        "",
        "#if " + knob,
        "",
        "#include <stddef.h>  // NULL",
        "",
        "",
        "//" + "=" * 78,
        "// 1.  THE FEATURE LAYOUT",
        "//" + "=" * 78,
        "",
        "static const struct dj_desc_feature_name %s_feature_names[] =" % p,
        "{",
    ]
    for value, mask, cid in names_table(t, dims, placed, langs_all):
        lines.append("    { %-9s %s, %s }," % (c_string(value) + ",", mask,
                                               cid))
    lines += ["    { NULL, 0u, 0u }", "};", "",
              "static const struct dj_desc_layout %s_layout =" % p, "{",
              "    D_DESC_%s_FIELDS," % t.upper(),
              "    D_DESC_%s_HI," % t.upper(),
              "    D_DESC_%s_LO," % t.upper(), "    {"]
    for d in dims:
        has = d["name"] in lang["features"]
        lines.append("        %s,%s" % ("D_DESC_FEATURE_" + d["name"].upper()
                                        if has else "0u",
                                        "" if has else "  // " + d["name"]))
    lines += ["    },", "    %s_feature_names," % p,
              "    D_DESC_%s_OCTETS" % t.upper(), "};", "", "",
              "//" + "=" * 78, "// 2.  FORMS AND THEIR RULES",
              "//" + "=" * 78, "",
              "static const struct dj_desc_form_spec %s_forms[] =" % p, "{"]
    for cat, slot, name, spec in lang["forms"]:
        lines.append("    { D_DESC_CATEGORY_%s, %du, %s, %s }," % (
            cat.upper(), slot, features_c(spec, dims), c_string(name)))
    lines += ["    { 0u, 0u, 0u, NULL }", "};", ""]
    lines += rules_c(p, rules)
    lines += ["", "", "//" + "=" * 78, "// 3.  THE TABLES ITS FUNCTIONS READ",
              "//" + "=" * 78]
    for stem in sorted(lists):
        for name, words_ in lists[stem]:
            lines += ["", "const char* const %s_%s_%s[] =" % (p, ident(stem),
                                                              ident(name)),
                      "{"] + c_strings(words_ + [None]) + ["};"]
    if lang["number_words"]:
        lines += ["", "static const char* const %s_number_words[] =" % p,
                  "{"] + c_strings(lang["number_words"] + [None]) + ["};"]
    lines += ["", "static const char* const %s_ordinals[] =" % p, "{"] + \
        c_strings(lang["ordinals"] + [None]) + ["};"]
    lines += ["", "// contractions read, never written: each form, its ways, "
              "NULL", "static const char* const %s_readings[] =" % p, "{"]
    for form, ways in lang["contractions"]:
        lines += c_strings([form] + ways + [None])
    lines += c_strings([None]) + ["};"]
    lines += ["", "", "//" + "=" * 78, "// 4.  ITS MESSAGES",
              "//" + "=" * 78, "",
              "static const char* const %s_messages[D_DESC_MESSAGES] =" % p,
              "{"]
    for key, text in messages:
        lines += ["    // " + key, "    %s," % c_string(text)]
    lines += ["};", "", "", "//" + "=" * 78,
              "// 5.  ITS CORE LEXICON AND GRAMMAR, AS LINES",
              "//" + "=" * 78, "",
              "// lines, not one string: C99 promises a string literal of "
              "4,095 characters",
              "// and no more, and a grammar alone is longer",
              "static const char* const %s_lexicon[] =" % p, "{"]
    lines += ["    %s," % c_string(l) for l in lex] + ["    NULL", "};", "",
              "static const char* const %s_grammar[] =" % p, "{"]
    lines += ["    %s," % c_string(l) for l in gram] + ["    NULL", "};"]
    prof = lang["profile"]
    flags = " | ".join("D_DESC_%s_%s" % (t.upper(), ident(f).upper())
                       for f in prof["number-flags"]) or "0u"
    hook = lambda k: lang["hooks"].get(k, "NULL")
    lines += ["", "", "//" + "=" * 78, "// 6.  THE PACK", "//" + "=" * 78, "",
              "// dj_desc_%s_meta" % t,
              "//   constant: %s's class, based on a language's "
              "(desc_object.h)." % lang["name"],
              "const struct dj_desc_meta dj_desc_%s_meta =" % t, "{",
              "    %s," % c_string("dj_desc_" + t),
              "    &dj_desc_language_meta",
              "};", "",
              "const struct dj_desc_language dj_desc_%s =" % t, "{",
              "    D_DESC_OBJECT_INIT(&dj_desc_%s_meta)," % t,
              "    %s," % c_string(t),
              "    %s," % c_string(lang["name"]),
              "    {",
              "        D_DESC_ORDER_%s," % prof["order"].upper(),
              "        %du,  // adjectives %s the noun" % (
                  prof["adjectives"] == "after", prof["adjectives"]),
              "        %du,  // adpositions %s their noun phrase" % (
                  prof["adpositions"] == "after", prof["adpositions"]),
              "        %du,  // articles" % (prof["articles"] == "yes"),
              "        %du,  // a serial comma" % (
                  prof["serial-comma"] == "yes"),
              "        { 0u, 0u, 0u },",
              "        %s," % c_string(prof["group"]),
              "        %s" % c_string(prof["decimal"]),
              "    },",
              "    &%s_layout," % p,
              "    &%s_morphology," % p,
              "    %s," % hook("inflect"),
              "    %s," % hook("lemma"),
              "    %s," % hook("article"),
              "    %s," % hook("number_read"),
              "    %s," % hook("number_write"),
              "    %s," % flags,
              "    %s_forms," % p,
              "    { NULL, NULL, NULL, %s_ordinals, NULL, %s, %s," % (
                  p, c_string(lang["space-before"]), c_string(lang["space"])),
              "      %s_readings }," % p,
              "    %s_messages," % p,
              "    %s," % ("%s_number_words" % p if lang["number_words"]
                       else "NULL"),
              "    %s_lexicon," % p,
              "    %s_grammar," % p,
              "    NULL  // none in C; a C++ language's object (DLanguage)",
              "};", "", "#endif  // " + knob, ""]
    return out_path, "\n".join(lines)


def write_elicit_c(t, lang, path):
    """a language's word-form questions (elicit.def) as the lines
    desc_elicit.c reads, comments and blank lines left out: one unit of their
    own, so that a program that never asks about a word links none of it."""
    out_path = "src/djinterp/c/desc/desc_%s_elicit_data.c" % t
    knob = "D_CFG_DESC_" + lang["name"].upper()
    lines = [l for _, l in logical(path)]
    c = [banner(out_path, [
        "The word form's questions in %s (desc_elicit.h): elicit.def's "
        "lines, which d_desc_elicit_new reads." % lang["name"],
        generated(RES + "/%s/%s" % (t, ELICIT))]),
        "", '#include "../../../../inc/djinterp/c/desc/desc_%s.h"  '
        "// dj_desc_%s_elicit" % (t, t), "",
        "", "#if " + knob, "",
        "// dj_desc_%s_elicit" % t,
        "//   constant: elicit.def's lines, NULL-ended.",
        "const char* const dj_desc_%s_elicit[] =" % t, "{"]
    c += ["    %s," % c_string(l) for l in lines]
    c += ["    NULL", "};", "", "#endif  // " + knob, ""]
    return out_path, "\n".join(c)


def write_pack_h(t, lang, lists):
    """the tables a language's functions read, declared: desc_<tag>.c
    includes it."""
    out_path = "src/djinterp/c/desc/desc_%s_data.h" % t
    p = "dj_internal_desc_" + t
    guard = "DJINTERP_C_DESC_DESC_%s_DATA_H" % t.upper()
    lines = [banner(out_path, [
        "the tables desc's %s functions read (desc_%s.c), as "
        "desc_%s_data.c defines them: each a list of words, NULL-ended."
        % (lang["name"], t, t),
        generated("the .def files of " + RES + "/" + t)]),
        "", "#ifndef " + guard, "#define " + guard + " 1", ""]
    for stem in sorted(lists):
        lines.append("// %s.def" % stem)
        for name, words_ in lists[stem]:
            lines.append("extern const char* const %s_%s_%s[];" % (
                p, ident(stem), ident(name)))
        lines.append("")
    lines += ["", "#endif  // " + guard, ""]
    return out_path, "\n".join(lines)


def rules_c(p, m):
    """a morphology's tables: classes, lists, heads, tests, steps, rules and
    each form's span of them."""
    out = ["// letter classes: a pattern's byte k (1 to 31) is class k",
           "static const struct dj_desc_letter_class %s_classes[] =" % p,
           "{"]
    for name, letters, complement in m["classes"]:
        out.append("    { %s, %du },  // %s" % (c_string(letters), complement,
                                                name))
    out += ["    { NULL, 0u }", "};", ""]
    for name in sorted(m["lists"]):
        out += ["static const char* const %s_list_%s[] =" % (p, name), "{"] + \
            c_strings(m["lists"][name] + [None]) + ["};", ""]
    out += ["static const struct dj_desc_head %s_heads[] =" % p, "{"]
    for cat in sorted(m["heads"]):
        out.append("    { D_DESC_CATEGORY_%s, %s }," % (
            cat.upper(), c_string(m["heads"][cat])))
    out += ["    { 0u, NULL }", "};", ""]

    # each form's rules, in order, forms by category, slot and direction
    keyed = sorted(enumerate(m["rules"]),
                   key=lambda x: (CATEGORIES.index(x[1]["category"]),
                                  x[1]["form"], x[1]["reverse"], x[0]))
    # a line of several forms is one span of tests and steps, shared
    tests, steps, rows, spans = [], [], [], {}
    for _, r in keyed:
        key = id(r["tests"])
        if key not in spans:
            t0, s0 = len(tests), len(steps)
            for t in r["tests"]:
                if t["kind"] == "ENDS":
                    tests.append((t, "%s_ends_%d" % (p, len(tests))))
                elif t["kind"] == "IN":
                    tests.append((t, "%s_list_%s" % (p, t["list"])))
                else:
                    tests.append((t, "NULL"))
            steps += r["steps"]
            spans[key] = (t0, len(tests) - t0, s0, len(steps) - s0)
        rows.append((r,) + spans[key])
    for t, arg in tests:
        if t["kind"] == "ENDS":
            out += ["static const char* const %s[] =" % arg, "{"] + \
                c_strings(t["texts"] + [None]) + ["};"]
    out += ["", "static const struct dj_desc_rule_test %s_tests[] =" % p,
            "{"]
    for t, arg in tests:
        number = "%du" % t.get("number", 0)
        if t["kind"] == "FLAG":
            number = " | ".join("D_DESC_FLAG_" + ident(f).upper()
                                for f in t["names"])
        out.append("    { D_DESC_TEST_%s, %du, %s, %du, %s }," % (
            t["kind"], 1 if t["negate"] else 0, number,
            t.get("class", 0), arg))
    out += ["    { 0u, 0u, 0u, 0u, NULL }", "};", "",
            "static const struct dj_desc_rule_step %s_steps[] =" % p, "{"]
    for s in steps:
        out.append("    { D_DESC_STEP_%s, %du, %s }," % (
            s["kind"], s.get("number", 0),
            c_string(s["text"]) if "text" in s else "NULL"))
    out += ["    { 0u, 0u, NULL }", "};", "",
            "static const struct dj_desc_rule %s_rules[] =" % p, "{"]
    for r, t0, tn, s0, sn in rows:
        out.append("    { %3du, %du, %3du, %du },  // %s %d%s, line %d" % (
            t0, tn, s0, sn, r["category"], r["form"],
            " lemma" if r["reverse"] else "", r["line"]))
    out += ["    { 0u, 0u, 0u, 0u }", "};", ""]
    out += ["static const struct dj_desc_rule_set %s_rule_sets[] =" % p,
            "{"]
    i = 0
    while i < len(rows):
        r = rows[i][0]
        j = i
        while j < len(rows) and (rows[j][0]["category"], rows[j][0]["form"],
                                 rows[j][0]["reverse"]) == (
                                     r["category"], r["form"], r["reverse"]):
            j += 1
        out.append("    { D_DESC_CATEGORY_%s, %du, %du, %du, %du }," % (
            r["category"].upper(), r["form"], 1 if r["reverse"] else 0, i,
            j - i))
        i = j
    out += ["    { 0u, 0u, 0u, 0u, 0u }", "};", "",
            "static const struct dj_desc_morphology %s_morphology =" % p,
            "{", "    %s_classes," % p, "    %s_heads," % p,
            "    %s_rule_sets," % p, "    %s_rules," % p, "    %s_tests," % p,
            "    %s_steps" % p, "};"]
    return out


def pack_lines(folder, domain):
    """a module's pack as a session loads it (desc_pack.abnf's pack-file):
    its .pack's lines, each part it names ("lexicon container.stack.lex")
    put in its place as a part it holds, "== lexicon" and the file's
    lines."""
    out = []
    with open(os.path.join(folder, domain + ".pack"), encoding="utf-8") as f:
        source = f.read().split("\n")
    if source and source[-1] == "":
        source.pop()
    for line in source:
        m = re.match(r"^(lexicon|grammar|messages|corpus)[ \t]+"
                     r"([a-z0-9.\-]+)[ \t]*(#.*)?$", line)
        if not m:
            out.append(line)
            continue
        out.append("== " + m.group(1))
        with open(os.path.join(folder, m.group(2)), encoding="utf-8") as f:
            part = f.read().split("\n")
        if part and part[-1] == "":
            part.pop()
        out += part
    return out


def write_module(mod, langs, dims):
    """a module's data: its sentences' names and keys (the .h) and, for each
    language that has its pack, the pack it loads (desc_pack.h), its parts
    in it."""
    first = mod["first"]
    res = RES + "/%s/%s" % (first, mod["domain"])
    keys = [k for k, _ in read_messages(os.path.join(ROOT, res + ".msg"))]
    h_path = mod["c"] + ".h"
    c_path = mod["c"] + ".c"
    guard = "DJINTERP_C_" + ident(h_path[len("src/djinterp/c/"):]).upper()
    base = os.path.basename(mod["c"])
    tongue = "dj_internal_%s_tongue" % mod["what"]
    h = [banner(h_path, [
        "%s's pack in each language desc has, and the names of its "
        "sentences: the tables %s.c reads." % (
            mod["what"], base.replace("_data", "")),
        generated(RES + "/<tag>/" + mod["domain"] + ".pack and its parts")]),
        "",
        "#ifndef " + guard, "#define " + guard + " 1", "",
        "// std", "#include <stddef.h>  // size_t", "",
        "// %s_*" % mod["says"],
        "//   constants: what the module says besides what desc writes "
        "from terms, in",
        "// %s's order: each the index of its key." % mod["domain"]]
    for i, k in enumerate(keys):
        h.append("#define %-44s %2du" % (mod["says"] + "_" +
                                         ident(k).upper(), i))
    h += ["#define %-44s %2du" % (mod["says"] + "S", len(keys)), "",
          "// %s" % tongue,
          "//   struct: the module's pack in one language, found by its "
          "language's tag:",
          "// its lines, NULL-ended, each part in it (desc_pack.abnf's "
          "pack-file).",
          "struct " + tongue, "{",
          "    const char*        tag;",
          "    const char* const* pack;", "};", "",
          "// %s_tongues" % mod["prefix"],
          "//   constant: every built language's, ended by a NULL tag.",
          "extern const struct %s %s_tongues[];" % (tongue, mod["prefix"]),
          "",
          "// %s_keys" % mod["prefix"],
          "//   constant: each sentence's key in the pack's messages, by its "
          "constant.",
          "extern const char* const %s_keys[%sS];" % (mod["prefix"],
                                                    mod["says"]),
          "", "", "#endif  // " + guard, ""]
    c = [banner(c_path, [
        "%s's pack in each language desc has, its parts in it, and its "
        "sentences' keys." % mod["what"],
        generated(RES + "/<tag>/" + mod["domain"] + ".pack and its parts")]),
        '#include "./%s.h"  // corresponding header' % base,
        '#include "../../../../../inc/djinterp/config/c/desc/cfg_desc_session.h"'
        "  // D_CFG_DESC_*", ""]
    entries = []
    for t in sorted(langs, key=lambda x: (x != first, x)):
        folder = os.path.join(ROOT, RES, t)
        stem = os.path.join(folder, mod["domain"])
        if not os.path.exists(stem + ".pack"):
            continue
        msgs = read_messages(stem + ".msg")
        if [k for k, _ in msgs] != keys:
            raise Bad("%s.msg: its names are not %s's" % (
                os.path.relpath(stem, ROOT), first))
        knob = "D_CFG_DESC_" + langs[t]["name"].upper()
        lp = "%s_%s" % (mod["prefix"], t)
        c += ["", "#if " + knob, "static const char* const %s_pack[] =" %
              lp, "{"]
        c += ["    %s," % c_string(l) for l in pack_lines(folder,
                                                          mod["domain"])]
        c += ["    NULL", "};", "#endif  // " + knob]
        entries.append((t, knob, lp))
    c += ["", "const struct %s %s_tongues[] =" % (tongue, mod["prefix"]), "{"]
    for t, knob, lp in entries:
        c += ["#if " + knob, "    { %s, %s_pack }," % (c_string(t), lp),
              "#endif  // " + knob]
    c += ["    { NULL, NULL }", "};", "",
          "const char* const %s_keys[%sS] =" % (mod["prefix"], mod["says"]),
          "{"]
    c += c_strings(keys)
    c += ["};", ""]
    return [(h_path, "\n".join(h)), (c_path, "\n".join(c))]


# the specs whose readers hold a pack to them (L48 B, L49 A), each a format,
# the rule its file is, and its spec's file: the pack's own first, then its
# parts'
PACK_SPECS = [("pack", "pack-file", "desc_pack.abnf"),
              ("lex", "lex-file", "desc_lex.abnf"),
              ("gram", "gram-file", "desc_gram.abnf"),
              ("msg", "msg-file", "desc_msg.abnf"),
              ("corpus", "corpus-file", "desc_corpus.abnf")]


def write_specs():
    """the specs a session reads a pack by, as lines: each spec's every line
    but its comment lines (a line whose first mark is ;), which the readers
    made from them skip anyway."""
    base = "src/djinterp/c/desc/desc_specs_data"
    h_path, c_path = base + ".h", base + ".c"
    guard = "DJINTERP_C_DESC_DESC_SPECS_DATA_H"
    h = [banner(h_path, [
        "The ABNF specs a session holds a pack to (desc_pack.h): the pack's "
        "own and its parts', each as the lines of its text, which desc_pack.c "
        "makes a reader of when a pack's text is first read (L48 B, L49 A).",
        generated(SPECS_DIR + "/desc_{pack,lex,gram,msg,corpus}.abnf")]),
        "", "#ifndef " + guard, "#define " + guard + " 1", "",
        "// std", "#include <stddef.h>  // NULL", "",
        "// dj_internal_desc_spec",
        "//   struct: a spec: the format it is of, the rule a file of it is, "
        "and its",
        "// lines, NULL-ended.",
        "struct dj_internal_desc_spec", "{",
        "    const char*          format;",
        "    const char*          start;",
        "    const char* const*   lines;", "};", "",
        "// dj_internal_desc_specs",
        "//   constant: every spec a pack is read by, the pack's first, ended "
        "by a NULL",
        "// format.",
        "extern const struct dj_internal_desc_spec dj_internal_desc_specs[];",
        "", "", "#endif  // " + guard, ""]
    c = [banner(c_path, [
        "The ABNF specs a session holds a pack to, as lines.",
        generated(SPECS_DIR + "/desc_{pack,lex,gram,msg,corpus}.abnf")]),
        '#include "./desc_specs_data.h"  // corresponding header', ""]
    for fmt, start, name in PACK_SPECS:
        with open(os.path.join(ROOT, SPECS_DIR, name), encoding="utf-8") as f:
            lines = [l for l in f.read().split("\n") if not l.startswith(";")]
        while lines and not lines[-1].strip():
            lines.pop()
        c += ["// %s" % name,
              "static const char* const dj_internal_desc_spec_%s[] =" % fmt,
              "{"]
        c += ["    %s," % c_string(l) for l in lines]
        c += ["    NULL", "};", ""]
    c += ["const struct dj_internal_desc_spec dj_internal_desc_specs[] =", "{"]
    for fmt, start, name in PACK_SPECS:
        c.append("    { %s, %s, dj_internal_desc_spec_%s }," % (
            c_string(fmt), c_string(start), fmt))
    c += ["    { NULL, NULL, NULL }", "};", ""]
    return [(h_path, "\n".join(h)), (c_path, "\n".join(c))]


# ============================================================================
# 5.  WRITING C++
# ============================================================================

CPP_KEYWORDS = set("""alignas alignof and and_eq asm auto bitand bitor bool
break case catch char char8_t char16_t char32_t class compl concept const
consteval constexpr constinit const_cast continue co_await co_return co_yield
decltype default delete do double dynamic_cast else enum explicit export
extern false float for friend goto if inline int long mutable namespace new
noexcept not not_eq nullptr operator or or_eq private protected public
register reinterpret_cast requires return short signed sizeof static
static_assert static_cast struct switch template this thread_local throw true
try typedef typeid typename union unsigned using virtual void volatile
wchar_t while xor xor_eq""".split())


def cpp_name(text):
    """a C++ identifier for a name: its letters and digits, a keyword (case,
    and, new) with an underscore after it."""
    n = ident(text).lower()
    return n + "_" if n in CPP_KEYWORDS else n


def write_layout_hpp(dims, placed, words, langs):
    out_path = "inc/djinterp/cpp/desc/desc_layout.hpp"
    built = sorted(langs, key=lambda t: (t != "en", t))
    lines = [banner(out_path, [
        "desc's feature layout as types: a tag for each built language, "
        "a type for each dimension with its values, and the traits that say "
        "which dimensions and values a language has, its word's type and "
        "its fields, from which features<L> (desc_features.hpp) checks at "
        "compile time what a word of L can say.",
        generated(RES + "/features.dims and each language's language.def"),
        "HOW TO USE", "Include desc_features.hpp, which includes it.",
        "OPTIONS", "None.", "CONFIGURATION", "None."]),
        "",
        "#ifndef DJINTERP_DESC_LAYOUT_HPP",
        "#define DJINTERP_DESC_LAYOUT_HPP 1",
        "",
        "// djinterp",
        '#include "./desc_common.hpp"                 // NS_DESC',
        '#include "../../c/desc/desc_lexicon.h"  // D_DESC_FEATURE_*',
        "",
        "",
        "NS_DJINTERP",
        "NS_DESC",
        "",
        "",
        "//" + "=" * 78,
        "// 1.  THE DIMENSIONS",
        "//" + "=" * 78,
        "",
        "// each dimension: its number, its bits, where they start, and its "
        "values (code",
        "// 0, none, is every dimension's \"not said\")",
        "namespace dimension",
        "{",
    ]
    for i, d in enumerate(dims):
        shift, w, _ = placed.get(d["name"], (0, 0, []))
        lines += ["    struct %s" % cpp_name(d["name"]), "    {",
                  "        enum value", "        {",
                  "            none = 0,"]
        vals = [(c, cpp_name(cid)) for c, _, cid in d["values"]]
        for k, (code, n) in enumerate(vals):
            lines.append("            %s = %d%s" % (n, code,
                                                    "," if k + 1 < len(vals)
                                                    else ""))
        lines += ["        };", "",
                  "        static const unsigned id    = %du;" % i,
                  "        static const dj_desc_features mask  = %s;" % (
                      "D_DESC_FEATURE_" + d["name"].upper()),
                  "        static const unsigned shift = %du;" % shift,
                  "    };", ""]
    lines[-1:] = ["}  // namespace dimension", "",
                  "// dimension_of",
                  "//   struct: the dimension a value's type is of: "
                  "dimension_of<dimension::number::value>",
                  "// is dimension::number.",
                  "template<typename Value>",
                  "struct dimension_of;", ""]
    for d in dims:
        n = cpp_name(d["name"])
        lines += ["template<>",
                  "struct dimension_of<dimension::%s::value>" % n,
                  "{", "    typedef dimension::%s type;" % n, "};", ""]
    lines += ["", 
                  "//" + "=" * 78, "// 2.  THE LANGUAGES", "//" + "=" * 78, "",
                  "// lang::*",
                  "//   structs: desc's languages as types, each a tag: "
                  "features<lang::english>.",
                  "namespace lang",
                  "{"]
    for t in built:
        lines.append("    struct %s {};" % cpp_name(langs[t]["name"]))
    lines += ["}  // namespace lang"]
    lines += ["", "// language_traits",
              "//   struct: what a language's word is. Defined for a "
              "language desc has,",
              "// and for no other type.",
              "template<typename Language>",
              "struct language_traits;",
              "",
              "// has_dimension",
              "//   struct: whether a language's words say a dimension.",
              "template<typename Language,",
              "         typename Dimension>",
              "struct has_dimension",
              "{",
              "    static const bool value = false;",
              "};", ""]
    for t in built:
        w = words[t]
        name = cpp_name(langs[t]["name"])
        typ = word_type(w["octets"])
        uses = []
        for d in dims:
            bits = 0
            for code, value, _ in d["values"]:
                if value in langs[t]["features"].get(d["name"], []):
                    bits |= 1 << code
            uses.append(bits)
        lines += ["template<>", "struct language_traits<lang::%s>" % name,
                  "{",
                  "    typedef %s storage;" % typ, "",
                  "    static const char* tag() { return \"%s\"; }" % t,
                  "    static const char* name() { return \"%s\"; }" %
                  langs[t]["name"], "",
                  "    static const dj_desc_features fields = "
                  "D_DESC_%s_FIELDS;" % t.upper(),
                  "    static const dj_desc_features hi     = "
                  "D_DESC_%s_HI;" % t.upper(),
                  "    static const dj_desc_features lo     = "
                  "D_DESC_%s_LO;" % t.upper(),
                  "    static const unsigned octets = D_DESC_%s_OCTETS;" %
                  t.upper(), "",
                  "    // dimension_bits",
                  "    //   function: a dimension's bits in its words, by "
                  "D_DESC_DIMENSION_*;",
                  "    // 0 where it has none.",
                  "    static dj_desc_features",
                  "    dimension_bits(", "        unsigned _dimension", "    )",
                  "    {",
                  "        static const dj_desc_features bits[%d] = { %s };"
                  % (
                      len(dims), ", ".join(
                          ("D_DESC_FEATURE_" + d["name"].upper())
                          if d["name"] in langs[t]["features"] else "0u"
                          for d in dims)),
                  "",
                  "        return (_dimension < %du) ? bits[_dimension] : 0u;"
                  % len(dims),
                  "    }", "",
                  "    // uses",
                  "    //   function: whether its words use a value of a "
                  "dimension, by its",
                  "    // code; a bit per code, by dimension.",
                  "    static bool",
                  "    uses(", "        unsigned _dimension,",
                  "        unsigned _code", "    )", "    {",
                  "        static const uint8_t used[%d] = { %s };" % (
                      len(dims), ", ".join("0x%02Xu" % b for b in uses)),
                  "",
                  "        return (_dimension < %du) && (_code < 8u) &&" %
                  len(dims),
                  "               ((used[_dimension] >> _code) & 1u);",
                  "    }", "};", ""]
        for d in dims:
            if d["name"] in langs[t]["features"]:
                lines += ["template<>",
                          "struct has_dimension<lang::%s, dimension::%s>" % (
                              name, cpp_name(d["name"])),
                          "{", "    static const bool value = true;", "};",
                          ""]
    lines += ["", "NS_END  // desc", "NS_END  // djinterp", "", "",
              "#endif  // DJINTERP_DESC_LAYOUT_HPP", ""]
    return out_path, "\n".join(lines)


def write_grammar_hpp(out_path, guard, what, language, namespace, grams,
                      includes, sources):
    lines = [banner(out_path, [
        "%s as handles: each a construction's name and category, typed by "
        "its language, so that naming one that is not there, or one of "
        "another language's, is a compile error and not a preference that "
        "never applies." % what,
        generated(sources),
        "HOW TO USE", "DPreferences<lang::english> prefer(en::d_the); "
        "style.prefer(prefer).", "OPTIONS", "None.", "CONFIGURATION",
        "None."]),
        "",
        "#ifndef " + guard, "#define " + guard + " 1", "",
        "// djinterp"] + includes + [
        "", "", "NS_DJINTERP", "NS_DESC", ""] + [
        "namespace %s {" % n for n in namespace.split("::")] + [""]
    for category, name, line in grams:
        line = " ".join(line.split())
        lines.append("    // %s" % (line if len(line) <= 74 else
                                     line[:71] + "..."))
        lines.append("    static const DConstruction<lang::%s> %s = { \"%s\", "
                     "\"%s\" };" % (language, cpp_name(name.split(":")[-1]),
                                    name, category))
    lines += [""] + ["}  // namespace %s" % n for n in
                     reversed(namespace.split("::"))] + ["", "NS_END  // desc",
              "NS_END  // djinterp", "", "", "#endif  // " + guard, ""]
    return out_path, "\n".join(lines)


# ============================================================================
# 6.  ALL OF IT
# ============================================================================

langs_all = {}


def load(res_root):
    dims = read_dims(os.path.join(res_root, "features.dims"))
    langs = {}
    for t in sorted(os.listdir(res_root)):
        folder = os.path.join(res_root, t)
        if os.path.isfile(os.path.join(folder, "language.def")):
            langs[t] = read_language(folder, dims)
    return dims, langs


def everything():
    global langs_all
    res_root = os.path.join(ROOT, RES)
    dims, langs = load(res_root)
    langs_all = langs
    placed, words = lay_out(dims, langs)
    files = [write_layout_h(dims, placed, words, langs),
             write_layout_hpp(dims, placed, words, langs)]
    keys = engine_messages()
    for t, lang in sorted(langs.items()):
        folder = os.path.join(res_root, t)
        rules = read_rules(os.path.join(folder, "morphology.rules"), lang)
        lists = {}
        for f in sorted(os.listdir(folder)):
            if f.endswith(".def") and f not in ("language.def", ELICIT):
                lists[f[:-4]] = read_lists(os.path.join(folder, f))
        messages = read_messages(os.path.join(folder, "messages.msg"))
        if [k for k, _ in messages] != keys:
            missing = [k for k in keys if k not in dict(messages)]
            extra = [k for k, _ in messages if k not in keys]
            raise Bad("%s/%s/messages.msg: not the engine's messages in its "
                      "order (missing %s; not the engine's %s)" % (
                          RES, t, missing, extra))
        lex = text_lines(os.path.join(folder, "core.lex"))
        gram = text_lines(os.path.join(folder, "core.gram"))
        lang["number_words"] = number_words(lists)
        files.append(write_pack_c(t, lang, dims, placed, words, rules, lists,
                                  messages, lex, gram))
        files.append(write_pack_h(t, lang, lists))
        name = cpp_name(lang["name"])
        files.append(write_grammar_hpp(
            "inc/djinterp/cpp/desc/desc_%s_grammar.hpp" % t,
            "DJINTERP_DESC_%s_GRAMMAR_HPP" % t.upper(),
            "%s's core constructions (core.gram)" % lang["name"], name, t,
            constructions(gram),
            ['#include "./desc_layout.hpp"  // lang::%s' % name,
             '#include "./desc_style.hpp"   // DConstruction'],
            RES + "/%s/core.gram" % t))
    for t in sorted(langs):
        path = os.path.join(res_root, t, ELICIT)
        if os.path.isfile(path):
            files.append(write_elicit_c(t, langs[t], path))
    files += write_specs()
    for mod in MODULES:
        files += write_module(mod, langs, dims)
        first = mod["first"]
        stem = os.path.join(res_root, first, mod["domain"])
        files.append(write_grammar_hpp(
            mod["hpp"], "DJINTERP_" + ident(mod["hpp"].upper().replace(
                "INC/DJINTERP/CPP/", "")),
            "%s's %s constructions (%s.gram)" % (
                mod["what"], langs[first]["name"], mod["domain"]),
            cpp_name(langs[first]["name"]), "%s::%s" % (first, mod["ns"]),
            [(cat, mod["domain"] + ":" + name, line) for cat, name, line in
             constructions(text_lines(stem + ".gram"))],
            ['#include "../../desc/desc_layout.hpp"  // lang::%s' %
             cpp_name(langs[first]["name"]),
             '#include "../../desc/desc_style.hpp"   // DConstruction'],
            RES + "/%s/%s.gram" % (first, mod["domain"])))
    return dims, langs, placed, words, files


def number_words(lists):
    """the words suggestions may offer for a number: numbers.def's
    suggest list, or none."""
    return dict(lists.get("numbers", [])).get("suggest")


def selftest():
    """the fixture's layout is the one made by hand for three languages
    (proto/features): byte 0 shared; byte 1's low nibble French's and
    Latin's; its high nibble French's elision or Latin's case."""
    res_root = os.path.join(ROOT, "scripts", "gen_desc_fixture")
    dims, langs = load(res_root)
    placed, words = lay_out(dims, langs)
    want_dims = {"number": 0x0003, "person": 0x000C, "tense": 0x0030,
                 "verbform": 0x00C0, "mood": 0x0300, "gender": 0x0C00,
                 "shape": 0x1000, "case": 0x7000}
    want_words = {"en": (0x00FF, 0x00AA, 0x0055, 1),
                  "fr": (0x1FFF, 0x1AAA, 0x0555, 2),
                  "la": (0x7FFF, 0x4AAA, 0x3555, 2)}
    bad = 0
    for name, mask in want_dims.items():
        shift, w, _ = placed[name]
        got = ((1 << w) - 1) << shift
        if got != mask:
            print("selftest: %s at 0x%04X, not 0x%04X" % (name, got, mask))
            bad += 1
    for t, (f, hi, lo, octets) in want_words.items():
        w = words[t]
        if (w["fields"], w["hi"], w["lo"], w["octets"]) != (f, hi, lo,
                                                            octets):
            print("selftest: %s is 0x%X/0x%X/0x%X/%d" % (
                t, w["fields"], w["hi"], w["lo"], w["octets"]))
            bad += 1
    print(report(dims, placed, words, langs))
    print("selftest: %s" % ("the hand-made layout, exactly" if not bad
                            else "%d differences" % bad))
    return 1 if bad else 0


def main(argv):
    try:
        if "--selftest" in argv:
            return selftest()
        dims, langs, placed, words, files = everything()
    except Bad as e:
        print("gen_desc: " + str(e))
        return 2
    if "--report" in argv:
        print(report(dims, placed, words, langs))
        return 0
    status = 0
    for rel, text in files:
        path = os.path.join(ROOT, rel)
        if "--check" in argv:
            try:
                with open(path, encoding="utf-8") as f:
                    current = f.read()
            except FileNotFoundError:
                current = None
            if current != text:
                print("differs: " + rel)
                status = 1
            continue
        os.makedirs(os.path.dirname(path), exist_ok=True)
        with open(path, "w", encoding="utf-8", newline="\n") as f:
            f.write(text)
        print("wrote " + rel)
    return status


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
