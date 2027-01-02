"""gen_c_math.common - what every header's text shares: the folder, the families, the banner, a template's instantiation, the C++ overloads, the no-fusing pragma and the parameters' alignment (S439).

One module of scripts/gen_c_math_float.py, which runs them all; see it."""
import os
import re
import textwrap
import sys

from .in_double import by_kernel

ROOT = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", ".."))

# the folder every header is written to, from the root
CORE = "inc/djinterp/modules/math/c"

FAMILIES = [
    # suffix, type, <float.h> prefix, name in prose
    ("f",  "float",       "FLT",  "float"),
    ("d",  "double",      "DBL",  "double"),
    ("ld", "long double", "LDBL", "long double"),
]

DATE = "2026.10.04"


# the three sections every banner carries under its description (ruled
# 2026.11.17; chunk 62, S474)
SECTION_HEADS = ("HOW TO USE", "OPTIONS", "CONFIGURATION")


def banner_sections(texts):
    """the three sections' lines, before banner() prefixes each with "* ":
    a heading over its dashes, then the text indented two on its first
    line, so that the banner's lines run to 79."""
    assert len(texts) == len(SECTION_HEADS)
    out = []
    for head, text in zip(SECTION_HEADS, texts):
        out += ["", head, "-" * len(head)]
        out += textwrap.wrap(" ".join(text.split()), width=77,
                             initial_indent="  ", break_long_words=False,
                             break_on_hyphens=False)
    return out


def banner(filename, lines, created_on=DATE, revised_on=DATE,
           sections=None):
    """the standard header banner, its fixed geometry included; sections
    are the three sections' texts, by default banner_sections.SECTIONS's
    for the file, which must have them."""
    from .banner_sections import SECTIONS
    if sections is None:
        if filename not in SECTIONS:
            raise SystemExit("gen_c_math: %s has no banner sections "
                             "(banner_sections.py)" % filename)
        sections = SECTIONS[filename]
    lines = list(lines) + banner_sections(sections)
    from .layout import path_of
    path = "/" + path_of(filename)
    title = "* djinterp [math]"
    head = title + " " * (80 - len(title) - len(filename)) + filename
    body = "\n".join(("*" + (" " + l if l else "")).rstrip() for l in lines)
    author = "* author(s): Samuel 'teer' Neal-Blim"
    created = "created: " + created_on
    revised = "revised: " + revised_on
    return "\n".join([
        "/" + "*" * 79,
        head,
        "*",
        body,
        "*",
        "*",
        "* path:      " + path,
        "* link(s):   TBA",
        author + " " * (80 - len(author) - len(created)) + created,
        "*" + " " * (80 - 1 - len(revised)) + revised,
        "*" * 79 + "/",
    ])


# Every name of a family takes its family last (2026.11.28, S534, as the
# owner ruled it): _f, _dbl or _ldbl - d_math_exp_dbl, d_math_exp_f,
# d_math_exp_ldbl, struct dj_complex_dbl, D_INTERNAL_MATH_LN_BITS_DBL.
# The templates write d_math_@S@_exp for all three (d_math_d_exp for
# double), and this pass moves the family to the end wherever a text names
# one, in any family's text and in a name built by hand (family_name); then
# the module's short words go whole (S535, S537, S538): vec as vector, mat
# as matrix, cmat as complex_matrix, cplx as complex, quat as quaternion,
# eigen as eigensystem. A file's name keeps its family (exponential_dbl.h).
FAMILY_TAG = {"f": "f", "d": "dbl", "ld": "ldbl"}
FAMILY_INFIX = re.compile(
    r"\b(d|dj)_(internal_)?(math|vec|mat|quat|coord|isect|plane|decomp|cplx|"
    r"cmat|interval)_(f|d|ld)_(\w+)")
FAMILY_END = re.compile(r"\b(dj_(?:cplx|interval))_(f|d|ld)\b")
FAMILY_MACRO = re.compile(r"\bD_INTERNAL_MATH_(F|D|LD)_(\w+)")
WORDS = {"cmat": "complex_matrix", "mat": "matrix", "cplx": "complex",
         "quat": "quaternion", "vec": "vector", "eigen": "eigensystem"}
MODULE_NAME = re.compile(r"\b(?:d|dj|D|DJINTERP)_\w+")


def whole_words(name):
    """a name with the module's short words whole: d_cmat_eigen as
    d_complex_matrix_eigensystem, D_TESTS_CPLX_CALL as
    D_TESTS_COMPLEX_CALL."""
    out = []
    for token in name.split("_"):
        word = WORDS.get(token.lower())
        out.append(token if word is None else
                   (word.upper() if token.isupper() else word))
    return "_".join(out)


def final_names(text):
    """text with every family's names in their final form (S534) and the
    module's words whole (S535, S537, S538); a text already so is kept."""
    text = FAMILY_INFIX.sub(
        lambda m: (m.group(1) + "_" + (m.group(2) or "") + m.group(3) + "_" +
                   m.group(5) + "_" + FAMILY_TAG[m.group(4)]), text)
    text = FAMILY_END.sub(
        lambda m: m.group(1) + "_" + FAMILY_TAG[m.group(2)], text)
    text = FAMILY_MACRO.sub(
        lambda m: ("D_INTERNAL_MATH_" + m.group(2) + "_" +
                   FAMILY_TAG[m.group(1).lower()].upper()), text)
    return MODULE_NAME.sub(lambda m: whole_words(m.group(0)), text)


def family_name(prefix, suffix, rest):
    """a kernel's name in one family, in the templates' form, which
    final_names finishes: prefix "d_math_", rest "exp" give d_math_f_exp,
    d_math_d_exp and d_math_ld_exp, then d_math_exp_f, d_math_exp_dbl and
    d_math_exp_ldbl."""
    return prefix + suffix + "_" + rest


def base_name(name):
    """a spec's double name without its family: d_math_exp_dbl as
    d_math_exp, the name its C++ overloads share (S519)."""
    assert name.endswith("_dbl"), name
    return name[:-len("_dbl")]


def tagged(base, suffix, extra=""):
    """a family's kernel from a spec's base: d_math_exp, "f" as
    d_math_exp_f; with extra "_c", d_math_exp_c_f."""
    return base + extra + "_" + FAMILY_TAG[suffix]


def instantiate(template, suffix, ctype, prefix, prose, work=False):
    """one family's text: the template with its placeholders filled, every
    name in its final form; with work, float's and double's kernels, which it
    names in long double, those of the working type (S833)."""
    out = template
    for key, value in (
        ("@T@", ctype),
        ("@S@", suffix),
        ("@TAG@", FAMILY_TAG[suffix]),
        ("@NAME@", prose),
        ("@P@", prefix + "_MANT_DIG"),
        ("@PFX@", prefix),
        ("@EMIN@", prefix + "_MIN_EXP"),
        ("@EMAX@", prefix + "_MAX_EXP"),
        ("@MIN@", prefix + "_MIN"),
        ("@MAX@", prefix + "_MAX"),
        ("@EPS@", prefix + "_EPSILON"),
        ("@DIG@", prefix + "_DIG"),
        # where Dekker's products lose nothing, and a quotient's steps, as
        # complex_number.h's d_internal_cplx_@S@_safe and _settled have them
        ("@SAFELOW@", {"float": "4e-12f", "double": "1e-137",
                       "long double": "1e-137L"}[ctype]),
        ("@SAFEHIGH@", {"float": "1e12f", "double": "1e138",
                        "long double": "1e138L"}[ctype]),
        ("@LEAST@", {"float": "4e-30f", "double": "1e-290",
                     "long double": "1e-290L"}[ctype]),
        ("@LEASTSUM@", {"float": "2e-23f", "double": "1e-275",
                        "long double": "1e-275L"}[ctype]),
        # how small beside its terms a sum of products is taken exactly, and
        # by how much of itself a quotient's low part may be off for that, in
        # units of @EPS@ (S817)
        ("@CANCEL@", {"float": "0.015625f", "double": "0.0000152587890625",
                      "long double": "0.0000152587890625L"}[ctype]),
        ("@DOUBT@", {"float": "2048.0f", "double": "2097152.0",
                     "long double": "2097152.0L"}[ctype]),
        ("@PRINTF@", "L" if ctype == "long double" else ""),
        ("@SCANF@", {"float": "", "double": "l", "long double": "L"}[ctype]),
    ):
        out = out.replace(key, value)
    out = final_names(out)

    # what it keeps in long double, between marks: what hands on to the
    # functions in 256 bits
    pieces = re.split(r"@LONG\{@\n(.*?)@\}LONG@\n", out, flags=re.S)
    if work and (ctype != "long double"):
        pieces[::2] = [by_kernel(piece) for piece in pieces[::2]]
    out = "".join(pieces)
    # the same of a part of the template, between marks; and long double by
    # name in a comment of either
    out = re.sub(r"@WORK\{@\n(.*?)@\}WORK@\n",
                 lambda m: (m.group(1) if ctype == "long double"
                            else by_kernel(m.group(1))), out, flags=re.S)
    return out.replace("long_double", "long double")


def by_knob(specs):
    """one family's plain names of functions that have an _exact and a _fast
    form, as templates: each (what it returns, its name with @S@ where the
    family goes, its parameters, each a type and a name), D_CFG_MATH_GEOMETRY
    picking the form (2026.12.31)."""
    out = []
    for returns, name, params in specs:
        wide = max(len(t) for t, _ in params) + 1
        listed = ",\n".join("    %s%s" % (t.ljust(wide), n)
                            for t, n in params)
        given = ", ".join(n for _, n in params)
        calls = []
        for form in ("_fast", "_exact"):
            call = "    return %s%s(" % (name, form)
            text = call + given + ");"
            if len(text) > 76:
                text = "\n".join(textwrap.wrap(
                    given + ");", 79, initial_indent=" " * 8,
                    subsequent_indent=" " * 8))
                text = call + "\n" + text
            calls.append(text)
        out.append("""// %s
//   %s_exact, or, where D_CFG_MATH_GEOMETRY says so,
// %s_fast.
D_CONSTEXPR_CPP14_INLINE %s
%s(
%s
)
{
#if (D_CFG_MATH_GEOMETRY == D_CFG_MATH_GEOMETRY_FAST)
%s
#else
%s
#endif
}
""" % ((name,) * 3 + (returns, name, listed) + tuple(calls)))
    return "\n".join(out)


# -----------------------------------------------------------------------------
# C++ overloads
# -----------------------------------------------------------------------------
# Compiled as C++, each generated header also names every family's kernels
# by the kernel's name without its family - d_interval_contains(core, value)
# for d_interval_contains_f, d_interval_contains_dbl and
# d_interval_contains_ldbl - chosen by argument type: what lets one C++
# template serve every floating-point type without a macro (S519).

def overload(qual, ret, name, target, params):
    """one C++ overload forwarding to a family's kernel, in the house form."""
    width = max(len(t) for t, _ in params) if params else 0
    lines = [qual + " " + ret, name + "("]
    for i, (ptype, pname) in enumerate(params):
        sep = "," if i + 1 < len(params) else ""
        lines.append("    " + ptype.ljust(width) + " " + pname + sep)
    lines.append(")")
    lines.append("{")
    args = ", ".join(p for _, p in params)
    call = "    return " + target + "(" + args + ");"
    if len(call) > 80:
        call = "    return " + target + "(" + (",\n" + " " * (len("    return " + target + "("))).join(p for _, p in params) + ");"
    lines.append(call)
    lines.append("}")
    return "\n".join(lines)


def overload_section(title, specs, families=("f", "d", "ld"), elsewhere=()):
    """the C++-only section: every spec, for each of <families>; a spec in
    <elsewhere> without its double overload, which the header that holds
    the double kernel gives (circular.h, the double sin, cos and tan)."""
    out = ["", "", "#ifdef __cplusplus", "",
           "//" + "=" * 78,
           "// " + title,
           "//" + "=" * 78,
           "// C++ only: every family's kernels above under one name, the kernel's",
           "// own without its family, chosen by argument type, so a C++ template",
           "// serves float, double and long double alike (S519).", "", ""]
    if tuple(families) == ("d",):
        out[-5:-2] = ["// C++ only: the double kernels above under the names every family",
                      "// shares, the kernel's own without its family; elementary.h and",
                      "// tangent.h give the float and long double ones (S519)."]
    for suffix, ctype, prefix, prose in FAMILIES:
        if suffix not in families:
            continue
        for qual, ret, name, params in specs:
            if suffix == "d" and name in elsewhere:
                continue
            r = ret.replace("@T@", ctype).replace("@S@", suffix)
            ps = [(t.replace("@T@", ctype).replace("@S@", suffix), n) for t, n in params]
            # d_vector_add forwards to d_vector_add_f, d_vector_add_dbl and
            # d_vector_add_ldbl; d_math_next_up_dbl to d_math_next_up_ldbl
            base = base_name(name)
            out.append(overload(qual, final_names(r), base,
                                tagged(base, suffix),
                                [(final_names(t), n) for t, n in ps]))
            out.append("")
    out.append("#endif  // __cplusplus")
    return "\n".join(out)


# the one names test constant evaluation where math_common.h's
# D_MATH_CONSTANT_EVALUATION says they may: from C++20, but in a testing
# build that strips constexpr (S648)
AUTO_IF = "#if D_MATH_CONSTANT_EVALUATION"


def auto_section(title, specs, exact_specs):
    """the C++-only section: each kernel with two bodies under one name for
    every family and level (_auto: its name at run time, the pure body in
    constant evaluation from C++20), then a template for any other element
    type, through double. specs: (ret, name, [(type, param, length)]);
    exact_specs, the one-form kernels: the template only."""
    out = ["", "", "#ifdef __cplusplus", "",
           "//" + "=" * 78,
           "// " + title,
           "//" + "=" * 78,
           "// C++ only. Each kernel with two bodies under one name, _auto, for every",
           "// family and level: at run time its one name, which calls the body the",
           "// program's D_CFG_MATH_LIBRARY picks, and from C++20 the pure body when",
           "// std::is_constant_evaluated says so, but in a testing build that strips",
           "// constexpr, where it is the run-time name alone (math_common.h's",
           "// D_MATH_CONSTANT_EVALUATION). Then, for an element type no family holds,",
           "// a template through double - the subframework's generic path - for the",
           "// _auto names and for the exact one-form kernels alike.", "",
           AUTO_IF,
           "    #include <type_traits>  // std::is_constant_evaluated",
           "#endif", "", ""]

    def decl(ret, name, ps, constexpr_kw):
        lines = [constexpr_kw + " " + ret, name + "("]
        width = max(len(t) for t, _ in ps)
        for i, (t, n) in enumerate(ps):
            lines.append("    " + t.ljust(width) + " " + n + ("," if i + 1 < len(ps) else ""))
        lines.append(") D_NOEXCEPT")
        return lines

    for suffix, ctype, prefix, prose in FAMILIES:
        for ret, name, params in specs:
            r = ret.replace("@T@", ctype)
            ps = [(t.replace("@T@", ctype), n) for t, n, _ in params]
            base = base_name(name)
            target = tagged(base, suffix)
            target_c = tagged(base, suffix, "_c")
            args = ", ".join(n for _, n in ps)
            auto_name = base + "_auto"
            ret_kw = "return " if r != "void" else ""
            out.append(AUTO_IF)
            out += decl(r, auto_name, ps, "constexpr")
            out.append("{")
            if r == "void":
                out += ["    if (std::is_constant_evaluated())", "    {",
                        "        " + target_c + "(" + args + ");", "    }",
                        "    else", "    {",
                        "        " + target + "(" + args + ");", "    }", "",
                        "    return;"]
            else:
                out += ["    if (std::is_constant_evaluated())", "    {",
                        "        return " + target_c + "(" + args + ");", "    }", "",
                        "    return " + target + "(" + args + ");"]
            out.append("}")
            out.append("#else")
            out += decl(r, auto_name, ps, "inline")
            out.append("{")
            out.append("    " + ret_kw + target + "(" + args + ");")
            if r == "void":
                out += ["", "    return;"]
            out.append("}")
            out.append("#endif  // D_MATH_CONSTANT_EVALUATION")
            out.append("")

    def through_double(ret, name, call_name, params, constexpr_kw):
        r = ret.replace("@T@", "Type")
        ps = [(t.replace("@T@", "Type"), n) for t, n, _ in params]
        lines = ["template<typename Type>"] + decl(r, name, ps, constexpr_kw)
        lines.append("{")
        call_args = []
        writes = []
        for t, n, length in params:
            local = "d" + n
            if length is None:
                lines.append("    const double " + local + " = static_cast<double>(" + n + ");")
            elif t.startswith("const"):
                elems = ", ".join("static_cast<double>(" + n + "[" + str(k) + "])" for k in range(length))
                lines.append("    const double " + local + "[" + str(length) + "] = { " + elems + " };")
            else:
                zeros = ", ".join("0.0" for _ in range(length))
                lines.append("    double       " + local + "[" + str(length) + "] = { " + zeros + " };")
                writes.append((n, local, length))
            call_args.append(local)
        call = call_name + "(" + ", ".join(call_args) + ")"
        if r == "void":
            lines.append("")
            lines.append("    " + call + ";")
            for n, local, length in writes:
                for k in range(length):
                    lines.append("    " + n + "[" + str(k) + "] = static_cast<Type>(" + local + "[" + str(k) + "]);")
            lines += ["", "    return;"]
        else:
            lines.append("")
            lines.append("    return static_cast<Type>(" + call + ");")
        lines.append("}")
        return lines

    out.append("// for any other element type, through double")
    # d_coord_X_auto<Type> through the double overload d_coord_X_auto; an
    # exact kernel's template, d_coord_X<Type>, through d_coord_X_dbl
    for ret, name, params in specs:
        base = base_name(name)
        out += through_double(ret, base + "_auto", base + "_auto", params,
                              "D_CONSTEXPR_CPP20")
        out.append("")
    for ret, name, params in exact_specs:
        out += through_double(ret, base_name(name), name, params,
                              "D_CONSTEXPR_CPP14")
        out.append("")
    out.append("#endif  // __cplusplus")
    return "\n".join(out)


FLOAT_ORDER_OVERLOADS = [
    ("D_CONSTEXPR_CPP14_INLINE", "@T@", "d_math_next_up_dbl", [("@T@", "_x")]),
    ("D_CONSTEXPR_CPP14_INLINE", "@T@", "d_math_next_down_dbl", [("@T@", "_x")]),
    ("D_CONSTEXPR_CPP14_INLINE", "dj_math_umax", "d_math_steps_dbl", [("@T@", "_from"), ("@T@", "_to")]),
    ("D_CONSTEXPR_CPP14_INLINE", "@T@", "d_math_advance_dbl", [("@T@", "_from"), ("dj_math_umax", "_steps")]),
]

IV = "struct dj_interval_@S@"
INTERVAL_FLOAT_OVERLOADS = [
    ("D_CONSTEXPR_CPP14_INLINE", IV, "d_interval_make_dbl", [("@T@", "_lower"), ("@T@", "_upper"), ("unsigned", "_bounds"), ("@T@", "_step")]),
    ("D_CONSTEXPR_CPP14_INLINE", "bool", "d_interval_is_valid_dbl", [(IV, "_interval")]),
    ("D_CONSTEXPR_CPP14_INLINE", "bool", "d_interval_is_discrete_dbl", [(IV, "_interval")]),
    ("D_CONSTEXPR_CPP14_INLINE", "bool", "d_interval_is_empty_dbl", [(IV, "_interval")]),
    ("D_CONSTEXPR_CPP14_INLINE", "@T@", "d_interval_inclusive_lower_dbl", [(IV, "_interval")]),
    ("D_CONSTEXPR_CPP14_INLINE", "@T@", "d_interval_inclusive_upper_dbl", [(IV, "_interval")]),
    ("D_CONSTEXPR_CPP14_INLINE", "@T@", "d_interval_first_dbl", [(IV, "_interval")]),
    ("D_CONSTEXPR_CPP14_INLINE", "@T@", "d_interval_last_dbl", [(IV, "_interval")]),
    ("D_CONSTEXPR_CPP14_INLINE", "dj_math_umax", "d_interval_count_dbl", [(IV, "_interval")]),
    ("D_CONSTEXPR_CPP14_INLINE", "@T@", "d_interval_at_dbl", [(IV, "_interval"), ("dj_math_umax", "_index")]),
    ("D_CONSTEXPR_CPP14_INLINE", "bool", "d_interval_contains_in_range_dbl", [(IV, "_interval"), ("@T@", "_value")]),
    ("D_CONSTEXPR_CPP14_INLINE", "bool", "d_interval_contains_dbl", [(IV, "_interval"), ("@T@", "_value")]),
    ("D_CONSTEXPR_CPP14_INLINE", "@T@", "d_interval_clamp_dbl", [(IV, "_interval"), ("@T@", "_value")]),
    ("D_CONSTEXPR_CPP14_INLINE", "@T@", "d_interval_clamp_nearest_dbl", [(IV, "_interval"), ("@T@", "_value")]),
    ("D_CONSTEXPR_CPP14_INLINE", "dj_math_umax", "d_interval_index_of_dbl", [(IV, "_interval"), ("@T@", "_value")]),
    ("D_CONSTEXPR_CPP14_INLINE", "bool", "d_interval_overlaps_dbl", [(IV, "_left"), (IV, "_right")]),
    ("D_CONSTEXPR_CPP14_INLINE", "bool", "d_interval_overlaps_continuous_dbl", [(IV, "_left"), (IV, "_right")]),
    ("D_CONSTEXPR_CPP14_INLINE", "bool", "d_interval_intersects_dbl", [(IV, "_left"), (IV, "_right")]),
    ("D_CONSTEXPR_CPP14_INLINE", "struct dj_math_ratio", "d_interval_normalize_terms_dbl", [(IV, "_interval"), ("@T@", "_value")]),
    ("D_CONSTEXPR_CPP14_INLINE", "struct dj_math_ratio", "d_interval_normalize_effective_terms_dbl", [(IV, "_interval"), ("@T@", "_value")]),
    ("D_CONSTEXPR_CPP14_INLINE", "struct dj_math_ratio", "d_interval_normalize_discrete_terms_dbl", [(IV, "_interval"), ("@T@", "_value")]),
    ("D_INLINE", "size_t", "d_interval_format_dbl", [("char*", "_buffer"), ("size_t", "_capacity"), (IV, "_interval")]),
]


NO_CONTRACT_OPEN = """
// no multiply and add fused by the compiler in this header, where it can be
// told; the including file's state is restored at the end (math_common.h,
// section 5.3)
#if D_MATH_PRAGMA_NO_CONTRACT
    #pragma float_control(push)
    #pragma STDC FP_CONTRACT OFF
#endif  // D_MATH_PRAGMA_NO_CONTRACT
"""

NO_CONTRACT_CLOSE = """
// the including file's own fusing again
#if D_MATH_PRAGMA_NO_CONTRACT
    #pragma float_control(pop)
#endif  // D_MATH_PRAGMA_NO_CONTRACT

"""


def align_params(text):
    """each parameter list written one parameter a line - a function's name
    and its "(" alone on a line, a ")" closing it at the margin - with its
    names in one column, one space past its longest type, as the owner
    aligned complex_matrix.h's on 2026.11.21 (S435): the templates align them for the
    placeholders, so each family's types and suffixes shift them. A list
    holding a comment, a function pointer or a default is left as it is."""
    import re
    lines = text.split("\n")
    head = re.compile(r"^[A-Za-z_]\w*\($")
    param = re.compile(r"^    (\S.*?)\s+(\**[A-Za-z_]\w*(?:\[[^\]]*\])*)(,?)$")
    out = []
    i = 0
    while i < len(lines):
        out.append(lines[i])
        if not head.match(lines[i]):
            i += 1
            continue
        j = i + 1
        while (j < len(lines)) and lines[j].startswith("    "):
            j += 1
        block = lines[i + 1:j]
        closing = (j < len(lines)) and lines[j].startswith(")")
        parts = [param.match(l) for l in block]
        if ((not block) or (not closing) or (None in parts) or
                any(("//" in l) or ("/*" in l) or ("(" in l) or ("=" in l)
                    for l in block)):
            i += 1
            continue
        width = max(len(m.group(1)) for m in parts)
        for m in parts:
            out.append("    " + m.group(1).ljust(width) + " " + m.group(2) +
                       m.group(3))
        i = j
    return "\n".join(out)


def no_contract(text):
    """clang's no-fusing pragma, saved and restored, around a header's body:
    after its includes, before its last #endif."""
    first = text.index("\n//====")
    last = text.rindex("\n#endif  // DJINTERP_C_MATH_")
    body = text[first:last].rstrip("\n") + "\n"
    return (text[:first].rstrip("\n") + "\n" + NO_CONTRACT_OPEN + "\n" +
            body + NO_CONTRACT_CLOSE + text[last:].lstrip("\n"))
