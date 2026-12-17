"""gen_c_math.one_name - one name for each function (2026.11.28, S536):
the generator's last pass over every header's text, after final_names.

The templates still write a function's two forms, X_T (the plain form, the
C library's at run time where it has the function, as ruling 12 left each
one) and X_c_T (ours, the pure arithmetic, a constant expression from
C++14). This pass gives the public name X_T one function and the forms
internal names:
- ours, X_c_T, is d_internal_<module>_<rest>_pure_T (a name that was
  d_internal_ already keeps it, with _pure, or with _kernel_pure where its
  public twin is a pair too): what other kernels, and the C++ faces in a
  constant evaluation, call;
- the plain form's body is d_internal_<module>_<rest>_lib_T (or
  _kernel_lib);
- X_T calls one of them, as the knob D_CFG_MATH_LIBRARY says
  (math_common.h): 0, ours everywhere (D_MATH_OURS); 1, the library's
  wherever the body has it (D_MATH_LIBRARY_EVERYWHERE, which the four
  bodies that take ours where double is not evaluated wider honor);
  undefined, the body as ruling 12 left it. In C++ where
  D_MATH_CONSTANT_EVALUATED is defined, a constant evaluation gets ours
  whatever the knob, and X_T is a constant expression (D_MATH_FN_EITHER).
A _c name with no plain twin takes the plain name (X_c_T as X_T). The C++
overloads follow: X_c (every family's ours) is d_internal_..._pure, or X
where there was no plain form. The two _c types of the complex kernels
take their plain names; the hard work's, whose library twin is the same
struct, is defined once, in the pure file, which the library's file
includes."""

import re
import textwrap

DEF = re.compile(r"^(D_MATH_FN\w*|D_CONSTEXPR_CPP14_INLINE|D_INLINE) ([^\n]*)\n((?:d|dj)_\w+)\(([^{;]*?)\)\n"
                 r"\{\n(.*?)\n\}\n", re.S | re.M)
TAGGED_C = re.compile(r"^(.*)_c_(f|dbl|ldbl)$")
IDENT = re.compile(r"\b[A-Za-z_]\w*\b")
HEADER = re.compile(r"^// ((?:d|dj)_\w+)\n((?://[^\n]*\n)*?)"
                    r"((?:D_MATH_FN\w*|D_CONSTEXPR_CPP14_INLINE|D_INLINE) [^\n]*\n)((?:d|dj)_\w+)\(", re.M)
COMMENT = re.compile(r"//[^\n]*|/\*.*?\*/", re.S)
WRAPS = re.compile(r"^\s*(?:return )?((?:d|dj)_\w+)\([^;]*\);"
                   r"(?:\s*return;)?\s*$")
SHORT = re.compile(r"(?<![\w*])([a-z][a-z0-9_]*?)_c\b")
FORM = re.compile(r"(?<![\w*])_c (form|forms|form's|forms'|kernel|kernels|"
                  r"kernel's|root|function|functions)\b")
WIDE = re.compile(r"^#if !D_MATH_(FLT|DBL|LDBL)_EVAL_WIDE$", re.M)
STRUCT = re.compile(r"^// (dj_\w+)\n(?://[^\n]*\n)*?struct (dj_\w+)\n"
                    r"\{\n(.*?)\n\};\n\n?", re.S | re.M)


def internal(base, kind):
    """d_math_exp, "pure" as d_internal_math_exp_pure; a d_internal_ name
    keeps its prefix."""
    if base.startswith("d_internal_"):
        return base + "_" + kind
    assert base.startswith("d_"), base
    return "d_internal_" + base[len("d_"):] + "_" + kind


def args_of(params):
    """the names of a parameter list's parameters, in order."""
    params = " ".join(params.split())
    if params in ("", "void"):
        return []
    out = []
    for p in params.split(","):
        p = re.sub(r"\[[^\]]*\]", "", p).strip()
        out.append(re.findall(r"[A-Za-z_]\w*", p)[-1])
    return out


def doc(name, text):
    """a name's comment: its name, then the text, under 80 columns."""
    return (["// " + name] +
            textwrap.wrap(text, 80, initial_indent="//   ",
                          subsequent_indent="// ", break_long_words=False,
                          break_on_hyphens=False))


def dispatcher(ret, name, params, pure, lib):
    """X_T: ours or the library's body, as the knob says."""
    args = ", ".join(args_of(params))
    void = ret.strip() == "void"

    def call(fn):
        if void:
            return ["    %s(%s);" % (fn, args), "    return;"]
        return ["    return %s(%s);" % (fn, args)]
    lines = [""] + doc(name, "function: ours, %s, or the C library's body, "
                       "%s, as D_CFG_MATH_LIBRARY says (math_common.h); ours "
                       "in a C++ constant evaluation (S536)." % (pure, lib))
    lines += ["D_MATH_FN_EITHER %s" % ret,
             "%s(%s)" % (name, params),
             "{",
             "#if D_MATH_OURS"]
    lines += call(pure)
    lines += ["#else",
              "#ifdef D_MATH_CONSTANT_EVALUATED",
              "    if (D_MATH_CONSTANT_EVALUATED())",
              "    {"]
    lines += ["    " + l for l in call(pure)]
    lines += ["    }",
              "#endif  // D_MATH_CONSTANT_EVALUATED"]
    lines += call(lib)
    lines += ["#endif  // D_MATH_OURS", "}"]
    return "\n".join(lines) + "\n"


def tables(texts):
    """the pairs and the renames, from every header's definitions."""
    defined = set()
    for text in texts.values():
        defined.update(m.group(3) for m in DEF.finditer(text))
    pairs, rename = {}, {}
    paired = set()
    for name in defined:
        m = TAGGED_C.match(name)
        if m and m.group(1) + "_" + m.group(2) in defined:
            paired.add(m.group(1))
    for name in sorted(defined):
        m = TAGGED_C.match(name)
        if not m:
            continue
        base, tag = m.group(1), m.group(2)
        plain = base + "_" + tag
        if plain in defined:
            # an internal kernel whose public twin is a pair too (the long
            # double complex and quaternion kernels on the wider type, the
            # Schur form's): ..._kernel_pure_T, ..._kernel_lib_T
            kernel = (base.startswith("d_internal_") and
                      "d_" + base[len("d_internal_"):] in paired)
            pure = internal(base, "kernel_pure" if kernel else "pure")
            lib = internal(base, "kernel_lib" if kernel else "lib")
            pairs[plain] = (pure + "_" + tag, lib + "_" + tag)
            rename[name] = pairs[plain][0]
            rename[base + "_c"] = pure
            rename[base + "_c_"] = pure + "_"
        else:
            rename[name] = plain
            rename[base + "_c"] = base
            rename[base + "_c_"] = base + "_"
    # the complex kernels' two _c types
    every = set()
    for text in texts.values():
        every.update(re.findall(r"\b(dj_\w+_c_(?:f|dbl|ldbl))\b", text))
    for name in sorted(every):
        m = TAGGED_C.match(name)
        rename[name] = m.group(1) + "_" + m.group(2)
    twins = set(rename[n] for n in every) & structs(texts)
    clash = set(rename.values()) & (defined | structs(texts)) - set(rename)
    clash -= twins
    assert not clash, sorted(clash)[:5]
    news = list(rename.values()) + [lib for _, lib in pairs.values()]
    twice = sorted(n for n in set(news) if news.count(n) > 1)
    assert not twice, twice[:5]
    return pairs, rename, twins


def structs(texts):
    """the struct types the texts define."""
    out = set()
    for text in texts.values():
        out.update(m.group(2) for m in STRUCT.finditer(text))
    return out


def one_name(texts):
    """{file: text} with each function one name (S536)."""
    pairs, rename, twins = tables(texts)
    short = short_tables(texts, pairs)
    # a _c type whose plain twin is the same struct: the plain one goes
    bodies = {}
    for text in texts.values():
        for m in STRUCT.finditer(text):
            if rename.get(m.group(2)) in twins:
                bodies[rename[m.group(2)]] = m.group(3)
    for text in texts.values():
        for m in STRUCT.finditer(text):
            if m.group(2) in twins:
                assert m.group(3) == bodies[m.group(2)], m.group(2)
    texts = dict((file, STRUCT.sub(lambda m: "" if m.group(2) in twins
                                   else m.group(0), text))
                 for file, text in texts.items())
    out = {}
    for file, text in texts.items():
        def define(m):
            qual, ret, name, params, body = m.groups()
            if name not in pairs:
                # a C++ overload of a public name is what that name is
                call = WRAPS.match(body)
                if ( (qual == "D_INLINE") and call and
                     (call.group(1) in pairs) ):
                    return "D_MATH_FN_EITHER" + m.group(0)[len(qual):]
                return m.group(0)
            pure, lib = pairs[name]
            if WIDE.search(body):
                body = WIDE.sub(lambda w: w.group(0) +
                                " && !D_MATH_LIBRARY_EVERYWHERE", body)
                body = re.sub(r"^(#endif  // !D_MATH_(?:FLT|DBL|LDBL)"
                              r"_EVAL_WIDE)$",
                              r"\1 && !D_MATH_LIBRARY_EVERYWHERE", body,
                              flags=re.M)
            return ("%s %s\n%s(%s)\n{\n%s\n}\n" % (qual, ret, lib, params, body)
                    + dispatcher(ret, name, params, pure, lib))
        text = DEF.sub(define, text)

        # the plain form's comment heads its library body now
        def header(m):
            if pairs.get(m.group(1), (None, None))[1] != m.group(4):
                return m.group(0)
            return "// %s\n%s%s%s(" % (m.group(4), m.group(2), m.group(3),
                                       m.group(4))
        text = HEADER.sub(header, text)
        text = IDENT.sub(lambda m: rename.get(m.group(0), m.group(0)), text)
        out[file] = COMMENT.sub(lambda c: short_forms(c.group(0), short[file]),
                                text)
    return out


def stems(names, paired):
    """{short form: its new short form} of the _c names among names: a name
    past its prefix and module, exp of d_math_exp_c_dbl; ours as exp_pure,
    a _c name with no plain twin as exp."""
    out = {}
    for name in names:
        m = TAGGED_C.match(name)
        if not m:
            continue
        base = m.group(1)
        rest = base[len("d_internal_"):] if base.startswith("d_internal_") \
            else base[len("d_"):]
        stem = rest.split("_", 1)[1] if "_" in rest else rest
        new = stem + "_pure" if base in paired else stem
        out.setdefault(stem, set()).add(new)
    return out


def short_forms(comment, table):
    """a comment with its short _c forms, exp_c, as their new short forms,
    and "the _c form" as "the pure form"."""
    def one(m):
        new = table.get(m.group(1))
        return new if new else m.group(0)
    return FORM.sub(r"pure \1", SHORT.sub(one, comment))


def short_tables(texts, pairs):
    """{file: {exp: exp_pure, ...}}: a short form means the name of its own
    header first, then the math module's, then the one name anywhere."""
    paired = set(plain.rsplit("_", 1)[0] for plain in pairs)
    every, local = set(), {}
    for file, text in texts.items():
        local[file] = set(m.group(3) for m in DEF.finditer(text))
        every |= local[file]
    whole = stems(every, paired)
    math = stems([n for n in every if n.startswith(("d_math_",
                                                    "d_internal_math_"))],
                 paired)
    out = {}
    for file in texts:
        mine = stems(local[file], paired)
        table = {}
        for stem in set(whole) | set(mine):
            for pick in (mine, math, whole):
                if len(pick.get(stem, ())) == 1:
                    table[stem] = next(iter(pick[stem]))
                    break
        out[file] = table
    return out


def renames(texts):
    """the pass's renames, for the files the generator does not write."""
    return tables(texts)[1]
