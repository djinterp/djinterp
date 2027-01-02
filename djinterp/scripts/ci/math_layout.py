#!/usr/bin/env python3
#*******************************************************************************
# djinterp [ci]                                                   math_layout.py
#
# The layout of math's C core (decided 2026.12.05, decisions 163 to 169):
# its headers in nine submodules, a folder each under math/c/, as
# scripts/gen_c_math/layout.py's table has them, and its C tests in the same
# folders under tests/djinterp/modules/math/c/. No header forwards from its
# old path (167): this script rewrites the paths instead, in this tree or in
# another one that includes math's C headers.
#   --map prints the map, one line a file: its old path, a tab, its new one
# (headers, then tests). --rewrite rewrites, in the files named (by default
# every C and C++ file under inc/, src/ and tests/, and the text files under
# scripts/ci/ and docs/), every quoted include that finds a moved header or
# was written from a moved test's old folder, worked out again from both
# files' places, its trailing comment kept in its column where there is room;
# and every other mention of a moved file's path from the root. --move moves
# the C tests (git mv) and rewrites them; run it once, in this tree.
#   usage:   python3 scripts/ci/math_layout.py --map
#            python3 scripts/ci/math_layout.py --rewrite [--tree DIR]
#                                                       [PATH ...]
#            python3 scripts/ci/math_layout.py --move
#            (--tree: the tree whose files are rewritten, by default this
#            one; the layout is always this tree's)
#   exit:    0 done; 1 a problem, said; 2 the run could not start
#
#
# path:      /scripts/ci/math_layout.py
# link(s):   TBA
# author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.05
#                                                            revised: 2026.12.26
#*******************************************************************************

import os
import posixpath
import re
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
SELF_TREE = os.path.normpath(os.path.join(HERE, "..", ".."))
sys.path.insert(0, os.path.join(SELF_TREE, "scripts"))
from gen_c_math import layout  # noqa: E402

MATH_C = "inc/djinterp/modules/math/c"
TESTS_C = "tests/djinterp/modules/math/c"

# the header a test is named for, where its name is not the header's
TEST_SUBJECT = {"t_compensated.c": "matrix.h", "t_complex.c":
                "complex_number.h", "t_value_boxed.c": "value.h"}


# math/c/'s headers before the move (chunk 78's tree)
OLD_HEADERS = (
    "big_float.h", "circular.h", "complex_arith.h", "complex_cpp.h",
    "complex_functions.h", "complex_kernels_lib.h", "complex_kernels_pure.h",
    "complex_matrix.h", "complex_matrix_cpp.h", "complex_matrix_d.h",
    "complex_matrix_d_eigensystem.h", "complex_matrix_f.h",
    "complex_matrix_f_eigensystem.h", "complex_matrix_ld.h",
    "complex_matrix_ld_eigensystem.h", "complex_number.h", "coord.h",
    "coord_cpp.h", "coord_d.h", "coord_f.h", "coord_ld.h", "dd.h",
    "decimal.h", "decomp.h", "decomp_cpp.h", "decomp_d.h",
    "decomp_d_eigensystem.h", "decomp_d_eigensystem_pure.h", "decomp_f.h",
    "decomp_f_eigensystem.h", "decomp_f_eigensystem_pure.h", "decomp_ld.h",
    "decomp_ld_eigensystem.h", "decomp_ld_eigensystem_pure.h", "elementary.h",
    "exponential.h", "exponential_cpp.h", "exponential_d.h",
    "exponential_d_log.h", "exponential_f.h", "exponential_kernels.h",
    "exponential_ld.h", "float_order.h", "hyperbolic.h", "interval.h",
    "interval_float.h", "isect.h", "literal.h", "math_common.h", "matrix.h",
    "matrix_cpp.h", "matrix_d.h", "matrix_f.h", "matrix_ld.h",
    "nearest_integer.h", "plane.h", "power.h", "quaternion.h",
    "quaternion_cpp.h", "quaternion_d.h", "quaternion_f.h",
    "quaternion_kernels.h", "quaternion_ld.h", "rational.h", "remainder.h",
    "scalar.h", "self_test.h", "stumpff.h", "tangent.h", "value.h",
    "value_wide.h", "vector.h", "vector_cpp.h", "vector_d.h", "vector_f.h",
    "vector_ld.h", "wide.h",
)
# the old headers the splits took apart: an include of one finds its
# umbrella
SPLIT_INTO = {"complex_arith.h": "complex_number.h",
              "complex_kernels_lib.h": "complex_number.h",
              "complex_functions.h": "complex_number.h"}


def header_map():
    """{old path: new path} from the root, for every header that moved"""
    out = {}
    for old in OLD_HEADERS:
        out[MATH_C + "/" + old] = layout.path_of(SPLIT_INTO.get(old, old))
    return out


def test_map(tree):
    """{old path: new path} for the C tests, each into its subject's
    folder; the shared references stay"""
    out = {}
    folder = os.path.join(tree, TESTS_C)
    if not os.path.isdir(folder):
        return out
    for entry in sorted(os.listdir(folder)):
        if not (entry.startswith("t_") and entry.endswith(".c")):
            continue
        subject = TEST_SUBJECT.get(entry, entry[2:-2] + ".h")
        subject = layout.RENAMED.get(subject, subject)
        if subject not in layout.WHERE:
            raise SystemExit("math_layout: no header for " + entry)
        sub = layout.WHERE[subject]
        out[TESTS_C + "/" + entry] = posixpath.join(TESTS_C, sub, entry)
    return out


INCLUDE = re.compile(r'(?m)^(\s*#\s*include\s+)"([^"]+)"([^\n]*)$')


def rewrite_text(text, old_path, new_path, moved):
    """the text of a file that was at old_path and is at new_path, each
    quoted include worked out again, and each mention of a moved path"""
    old_dir = posixpath.dirname(old_path)
    new_dir = posixpath.dirname(new_path)

    def one(m):
        lead, inc, rest = m.group(1), m.group(2), m.group(3)
        target = posixpath.normpath(posixpath.join(old_dir, inc))
        target = moved.get(target, target)
        if target == posixpath.normpath(posixpath.join(new_dir, inc)):
            return m.group(0)
        rel = posixpath.relpath(target, new_dir)
        new = rel if rel.startswith("../") else "./" + rel
        head = '%s"%s"' % (lead, new)
        comment = rest.lstrip()
        if not comment:
            return head + rest.rstrip()
        column = len(lead) + len(inc) + 2 + (len(rest) - len(comment))
        return head + " " * max(column - len(head), 2) + comment
    before = text
    text = INCLUDE.sub(one, text)
    text = layout.align(text, [i for i, (x, y) in enumerate(
        zip(before.split("\n"), text.split("\n"))) if x != y])
    if moved:
        # a mention of a moved file's path, from the root or from any folder
        # above modules/ (an include path's, another tree's): its tail from
        # modules/ on, mapped
        tails = {}
        for old, new in moved.items():
            if "/modules/" in old and old != new:
                tails[old[old.index("modules/"):]] = new[new.index("modules/"):]
        if tails:
            rx = re.compile(r"(?<![\w])(" + "|".join(
                map(re.escape, sorted(tails, key=len, reverse=True))) +
                r")(?![\w./])")
            text = rx.sub(lambda m: tails[m.group(1)], text)
    return text


def files_of(tree, paths):
    if paths:
        for p in paths:
            full = os.path.join(tree, p)
            if os.path.isdir(full):
                for d, _, es in os.walk(full):
                    for e in sorted(es):
                        yield os.path.relpath(os.path.join(d, e), tree)
            else:
                yield p
        return
    for root, exts in (("inc", (".h", ".hpp", ".c", ".cpp", ".inl")),
                       ("src", (".h", ".hpp", ".c", ".cpp")),
                       ("tests", (".h", ".hpp", ".c", ".cpp")),
                       ("scripts/ci", (".txt", ".sh", ".py")),
                       ("docs", (".html", ".md"))):
        for d, _, es in os.walk(os.path.join(tree, root)):
            for e in sorted(es):
                if e.endswith(exts):
                    yield os.path.relpath(os.path.join(d, e), tree)


def rewrite(tree, paths, back):
    """rewrite the files; back maps a file's new path to its old one"""
    moved = dict(header_map())
    moved.update({v: v for v in back})  # a moved test is where it is
    moved.update({o: n for n, o in back.items()})
    changed = 0
    for rel in files_of(tree, paths):
        rel = rel.replace(os.sep, "/")
        if rel.endswith("math_layout.py") or "/gen_c_math/" in rel:
            continue
        full = os.path.join(tree, rel)
        try:
            with open(full, encoding="utf-8", newline="") as f:
                text = f.read()
        except (UnicodeDecodeError, FileNotFoundError):
            continue
        if rel.startswith(MATH_C + "/") and "GENERATED" in text[:3000]:
            continue  # the generator writes its own (layout.includes)
        new = rewrite_text(text, back.get(rel, rel), rel, moved)
        if new != text:
            with open(full, "w", encoding="utf-8", newline="") as f:
                f.write(new)
            changed += 1
            print("rewrote " + rel)
    return changed


def main(argv):
    tree = SELF_TREE
    if "--tree" in argv:
        tree = os.path.abspath(argv[argv.index("--tree") + 1])
    paths = [a for a in argv if not a.startswith("--") and
             (argv.index(a) == 0 or argv[argv.index(a) - 1] != "--tree")]
    if "--map" in argv:
        for old, new in sorted(header_map().items()):
            print("%s\t%s" % (old, new))
        for old, new in sorted(test_map(tree).items()):
            print("%s\t%s" % (old, new))
        return 0
    if "--move" in argv:
        tests = test_map(tree)
        for old, new in tests.items():
            os.makedirs(os.path.join(tree, posixpath.dirname(new)),
                        exist_ok=True)
            subprocess.check_call(["git", "mv", old, new], cwd=tree)
        back = {n: o for o, n in tests.items()}
        # the hand-written headers, moved with the generated ones: their
        # includes were written from math/c/
        for old, new in header_map().items():
            if os.path.exists(os.path.join(tree, new)) and \
                    not os.path.exists(os.path.join(tree, old)):
                back[new] = old
        rewrite(tree, [], back)
        return 0
    if "--rewrite" in argv:
        rewrite(tree, paths, {})
        return 0
    print(__doc__ or "usage: see the banner", file=sys.stderr)
    return 2


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
