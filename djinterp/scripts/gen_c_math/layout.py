"""gen_c_math.layout - where each of math's C headers lives, its include
guard, its includes as paths, and the umbrellas (2026.12.05, decisions 163
to 169).

One module of scripts/gen_c_math_float.py, which runs them all; see it.

The C headers live in nine submodules, a folder each under math/c/ (163,
165): core, precision, real, complex, linear_algebra, quaternion, geometry,
number and interval, with subfolders in real (exponential, trigonometric)
and linear_algebra (vector, matrix, decomp, complex_matrix). The generator's
texts include a math header by its name alone, "./<name>", and a knob's
header as "../config/c/<name>", as when every header sat in math/c/; where()
gives each header its folder, and includes() turns those lines into paths
from the header's own folder. The hand-written headers live by the same
table, and scripts/ci/math_layout.py rewrites any other file's includes by
it. A header's guard derives from its path, as check_style.py's rule G has
it (guard_of)."""

import posixpath
import re

# the folder of each header under math/c/, by its name: a name is unique
# across the folders, so a text can include a header by its name alone
FOLDERS = {
    "core": ["math_common.h", "float_order.h", "exact_arithmetic.h",
             "sqrt.h", "scalar.h", "nearest_integer.h", "remainder.h"],
    "precision": ["dd.h", "fixed_point.h", "big_float.h",
                  "big_functions.h", "exact_sum.h"],
    "real": ["elementary.h", "elementary_cpp.h", "power.h", "hyperbolic.h",
             "stumpff.h", "self_test.h", "power_kernels.h", "power_f.h",
             "power_dbl.h", "power_ldbl.h", "power_cpp.h"],
    "real/exponential": ["exponential.h", "exponential_kernels.h",
                         "exponential_f.h", "exponential_dbl.h",
                         "exponential_dbl_log.h", "exponential_ldbl.h",
                         "exponential_cpp.h"],
    "real/trigonometric": ["circular.h", "tangent.h",
                           "trigonometric_kernels.h", "asin_acos.h",
                           "sin_cos.h", "reduction.h",
                           "reduction_options.h", "wrap.h",
                           "sin_table.h", "sin_cos_dbl.h", "tan_dbl.h",
                           "circular_cpp.h"],
    "complex": ["complex_number.h", "complex_types.h", "complex_arith_f.h",
                "complex_arith_dbl.h", "complex_arith_ldbl.h", "complex_big.h",
                "complex_kernels_pure.h", "complex_kernels_pure_powers.h",
                "complex_kernels_pure_functions.h",
                "complex_kernels_pure_functions_dbl.h"] +
               ["complex_kernels_lib_%s.h" % s for s in ("f", "dbl", "ldbl")] +
               ["complex_functions_%s.h" % s
                for s in ("f", "dbl", "ldbl", "c99")] + ["complex_cpp.h"],
    "linear_algebra/vector": ["vector.h", "vector_f.h", "vector_dbl.h",
                              "vector_ldbl.h", "vector_cpp.h"],
    "linear_algebra/matrix": ["matrix.h", "matrix_f.h", "matrix_dbl.h",
                              "matrix_ldbl.h", "matrix_cpp.h"],
    "linear_algebra/decomp": [
        "decomp.h", "decomp_cpp.h"] + [
        "decomp_%s%s.h" % (s, p) for s in ("f", "dbl", "ldbl")
        for p in ("", "_hessenberg_pure", "_eigensystem_pure",
                  "_hessenberg", "_eigensystem")],
    "linear_algebra/complex_matrix": [
        "complex_matrix.h", "complex_matrix_cpp.h"] + [
        "complex_matrix_%s%s.h" % (s, p) for s in ("f", "dbl", "ldbl")
        for p in ("", "_eigensystem_pure", "_eigensystem")],
    "quaternion": ["quaternion.h", "quaternion_kernels.h",
                   "quaternion_functions.h", "quaternion_big.h",
                   "quaternion_kernels_dbl.h", "quaternion_functions_dbl.h",
                   "quaternion_f.h",
                   "quaternion_dbl.h", "quaternion_ldbl.h", "quaternion_cpp.h"],
    "geometry": ["coord.h", "coord_kernels.h", "coord_big.h",
                 "coord_kernels_dbl.h", "coord_f.h", "coord_dbl.h",
                 "coord_ldbl.h", "coord_cpp.h"] + [
                 "%s%s.h" % (stem, part) for stem in ("plane", "isect")
                 for part in ("", "_kernels", "_f", "_dbl", "_ldbl", "_cpp")],
    "number": ["rational.h", "decimal.h", "wide.h", "literal.h", "value.h",
               "value_wide.h"],
    "interval": ["interval.h", "interval_float.h"] +
                ["interval_float_%s.h" % s for s in ("f", "dbl", "ldbl", "cpp")],
}

# the files' names before the move, where the move renamed them: a file's
# family as its names', _dbl and _ldbl (166)
RENAMED = {}
for _stem in ("exponential", "vector", "matrix", "decomp", "complex_matrix",
              "quaternion", "coord"):
    for _old, _new in (("d", "dbl"), ("ld", "ldbl")):
        RENAMED["%s_%s.h" % (_stem, _old)] = "%s_%s.h" % (_stem, _new)
for _stem in ("decomp", "complex_matrix"):
    for _old, _new in (("d", "dbl"), ("ld", "ldbl")):
        RENAMED["%s_%s_eigensystem.h" % (_stem, _old)] = (
            "%s_%s_eigensystem.h" % (_stem, _new))
for _old, _new in (("d", "dbl"), ("ld", "ldbl")):
    RENAMED["decomp_%s_eigensystem_pure.h" % _old] = (
        "decomp_%s_eigensystem_pure.h" % _new)
RENAMED["exponential_d_log.h"] = "exponential_dbl_log.h"

# the umbrellas (169): each includes its folder's headers and the
# umbrellas below it; dmath.h every submodule
UMBRELLAS = {
    "dmath.h": ("", "every submodule of math's C core", [
        "core.h", "precision.h", "real.h", "complex_number.h",
        "linear_algebra.h", "quaternion.h", "geometry.h", "number.h",
        "interval.h", "interval_float.h"]),
    "core.h": ("core", "the core: the module's macros, the order of a "
               "floating-point type's values, exact sums and products, the "
               "square root, sign, least and greatest, rounding to integers, "
               "remainders", [
                   "math_common.h", "float_order.h", "exact_arithmetic.h",
                   "sqrt.h", "scalar.h", "nearest_integer.h", "remainder.h"]),
    "precision.h": ("precision", "arithmetic past double: double-double, "
                    "the fixed point, the big float and the elementary "
                    "functions in it, and exact sums of products",
                    ["dd.h", "fixed_point.h", "big_float.h",
                     "big_functions.h", "exact_sum.h"]),
    "real.h": ("real", "the real elementary functions: square root, "
               "exponentials and logarithms, the circular functions and "
               "their inverses, hyperbolic functions, powers and roots, the "
               "Stumpff functions, and the double family's self-test", [
                   "elementary.h", "exponential.h", "circular.h",
                   "tangent.h", "hyperbolic.h", "power.h", "stumpff.h",
                   "self_test.h"]),
    "linear_algebra.h": ("linear_algebra", "linear algebra: vectors, "
                         "matrices, decompositions and complex matrices", [
                             "vector.h", "matrix.h", "decomp.h",
                             "complex_matrix.h"]),
    "geometry.h": ("geometry", "geometry: coordinate systems, planes and "
                   "ray intersections", ["coord.h", "plane.h", "isect.h"]),
    "number.h": ("number", "exact and boxed numbers: the rational, the "
                 "decimal, the wide integer, literals and the generic "
                 "value", ["rational.h", "decimal.h", "wide.h", "literal.h",
                           "value.h", "value_wide.h"]),
}
for _name, (_folder, _, _) in UMBRELLAS.items():
    FOLDERS.setdefault(_folder, [])
    FOLDERS[_folder] = FOLDERS[_folder] + [_name]

WHERE = {}
for _folder, _names in FOLDERS.items():
    for _name in _names:
        assert _name not in WHERE, _name
        WHERE[_name] = _folder

# math/c/, from the root
CORE = "inc/djinterp/modules/math/c"


def where(name):
    """a header's path under math/c/, by its name or its name before the
    move"""
    name = RENAMED.get(name, name)
    folder = WHERE[name]
    return posixpath.join(folder, name) if folder else name


def path_of(name):
    """a header's path from the root"""
    return CORE + "/" + where(name)


def _merge_repeats(words):
    """check_style.py's merge_repeats (ruling #71), on a list of words"""
    merged = True
    while merged:
        merged = False
        for size in (3, 2, 1):
            for start in range(len(words) - 2 * size + 1):
                if (words[start:start + size] ==
                        words[start + size:start + 2 * size]):
                    del words[start + size:start + 2 * size]
                    merged = True
                    break
            if merged:
                break
    return words


def _guard_words(name):
    rel = where(name)
    folders = rel.split("/")[:-1]
    stem = posixpath.splitext(posixpath.basename(rel))[0]
    words = ["DJINTERP", "C", "MATH"] + folders + [stem, "H"]
    return re.sub(r"[^A-Za-z0-9]+", "_", "_".join(words)).upper()


def guard_of(name):
    """a header's include guard, as check_style.py derives it from its
    path: DJINTERP_C_MATH_, its folders, its stem, _H, each repeated run of
    words merged unless that is another header's guard"""
    full = _guard_words(name)
    merged = "_".join(_merge_repeats(full.split("_")))
    if merged != full:
        others = set()
        for other in WHERE:
            if other != RENAMED.get(name, name):
                g = _guard_words(other)
                others |= {g, "_".join(_merge_repeats(g.split("_")))}
        if merged in others:
            return full
    return merged


INCLUDE = re.compile(r'(?m)^(\s*#\s*include\s+)"([^"]+)"([^\n]*)$')


def relative(target, folder):
    """target (a path under math/) from folder (a path under math/), as a
    quoted include writes it: ./ before a path that does not climb"""
    rel = posixpath.relpath(target, folder)
    return rel if rel.startswith("../") else "./" + rel


def include_path(include, old_folder, new_folder):
    """a quoted include's path, written in a file of old_folder (under
    math/), as it is from new_folder once the math headers are where where()
    puts them"""
    target = posixpath.normpath(posixpath.join(old_folder, include))
    head, base = posixpath.split(target)
    if head.startswith("c") and (head == "c" or head.startswith("c/")):
        key = RENAMED.get(base, base)
        if key in WHERE:
            target = "c/" + where(key)
    return relative(target, new_folder)


INCLUDE_LINE = re.compile(r'^(\s*#\s*include\s+"[^"]+")(\s+)(//.*)$')
MORE_LINE = re.compile(r'^(\s+)(//.*)$')


def align(text, changed):
    """each block of consecutive commented include lines, with the comment
    lines that continue them, that holds a changed line (changed: the lines'
    numbers) with its comments in one column again: the block's first
    column, or two after its longest include where that is further right"""
    lines = text.split("\n")
    k = 0
    while k < len(lines):
        if not INCLUDE_LINE.match(lines[k]):
            k += 1
            continue
        end = k + 1
        while end < len(lines) and (INCLUDE_LINE.match(lines[end]) or
                                    MORE_LINE.match(lines[end])):
            end += 1
        if any(k <= c < end for c in changed):
            heads = [INCLUDE_LINE.match(l) for l in lines[k:end]]
            first = len(heads[0].group(1)) + len(heads[0].group(2))
            column = max([first] + [len(m.group(1)) + 2 for m in heads if m])
            for i in range(k, end):
                m = INCLUDE_LINE.match(lines[i])
                if m:
                    lines[i] = m.group(1).ljust(column) + m.group(3)
                else:
                    lines[i] = " " * column + MORE_LINE.match(lines[i]).group(2)
        k = end
    return "\n".join(lines)


def includes(name, text, old_folder="c"):
    """the text of header <name> with each quoted include written from the
    header's own folder; a line's trailing comment keeps its column where
    the path still leaves it room, and is two spaces after it otherwise"""
    new_folder = posixpath.dirname("c/" + where(name))

    def one(m):
        lead, inc, rest = m.group(1), m.group(2), m.group(3)
        new = include_path(inc, old_folder, new_folder)
        if new == inc:
            return m.group(0)
        head = '%s"%s"' % (lead, new)
        comment = rest.lstrip()
        if not comment:
            return head + rest.rstrip()
        column = len(lead) + len(inc) + 2 + (len(rest) - len(comment))
        pad = max(column - len(head), 2)
        return head + " " * pad + comment
    out = INCLUDE.sub(one, text)
    changed = [i for i, (x, y) in enumerate(zip(text.split("\n"),
                                                out.split("\n"))) if x != y]
    return align(out, changed)


def umbrella(name, banner):
    """the text of umbrella <name>: its banner (from banner(), given its
    name, its lines and its sections) and its includes"""
    folder, what, members = UMBRELLAS[name]
    guard = guard_of(name)
    lines = [
        "Every header of %s: one include for all of it." % what
        if name != "dmath.h" else
        "Every header of math's C core: one include for all of it, each "
        "submodule through its own umbrella.",
        "",
        "  The C core is nine submodules, a folder each: core, precision, "
        "real, complex, linear_algebra, quaternion, geometry, number and "
        "interval (decided 2026.12.05). This header holds includes alone.",
        "  GENERATED by scripts/gen_c_math_float.py: edit the generator, not",
        "this file.",
    ]
    sections = (
        "Include it from C or C++ in place of its headers one by one; each "
        "header's own banner says what it gives.",
        "None: nothing in this header is chosen at run time. Each header's "
        "options are its own.",
        "None: no knob of its own changes it. Each header's knobs are its "
        "own.",
    )
    width = max(len(m) for m in members)
    body = "".join(
        '#include "%s"\n' % include_path("./" + m, "c",
                                         posixpath.dirname("c/" + where(name)))
        for m in members)
    return (banner(name, lines, sections=sections) + "\n\n" +
            "#ifndef %s\n#define %s 1\n\n" % (guard, guard) + body +
            "\n#endif  // %s\n" % guard)
