#!/usr/bin/env python3
"""abnf_differential.py: each ABNF self-test case against the reader that
reads its kind of file, beside the spec's verdict.

  python3 -I tests/djinterp/c/desc/probe/abnf_differential.py ROOT [--all]

ROOT is a djinterp tree with desc in it (overlay.sh, beside this, makes one).
The engine reads terms, grammars, lexicons, packs and their corpora, and a
language's questions for the word form, as desc_gen's logical lines
(abnf_readers.c, built here: a pack's parts by the readers parsegen makes
from the specs, which this holds to the self-test's own ABNF checker);
desc_gen reads the rest (desc_gen --read, built here with its build.sh).
A case agrees when the spec and
the reader give the same verdict; or the case is a "no" marked [reader takes
it] and the reader takes it, where the spec is stricter on purpose; or it is
an "ok" marked [a limit] and the reader refuses it, for a limit it counts
that ABNF does not. Anything else is listed, and the exit is 1. --all lists
every case.

A language.def case that names no language is read with "language en
English" before it, since the generator refuses a pack with none; a
morphology.rules case is read with English's language.def. Outside
djinterp's tree: a probe.
"""
import importlib.util
import os
import subprocess
import sys
import tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
sys.dont_write_bytecode = True


def load(path, name):
    spec = importlib.util.spec_from_file_location(name, path)
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    return module


def build(root, out, gen):
    units = subprocess.check_output(
        ["sh", os.path.join(HERE, "units.sh"), root,
         "elicit", "files"]).decode().split()
    re_std = subprocess.check_output(
        [sys.executable, "-I", os.path.join(root, "scripts", "ci",
                                            "re_std_root.py"),
         "--include"]).decode().strip()
    subprocess.check_call(["gcc", "-std=c99", "-O1", "-D_XOPEN_SOURCE=700",
                           "-I", os.path.join(root, "inc"), "-I", re_std,
                           os.path.join(HERE, "abnf_readers.c")] + units +
                          ["-o", out])
    subprocess.check_call(["sh", os.path.join(
        root, "tests/djinterp/tools/desc_gen/build.sh"), root, gen])


def gen_read(gen, root, kind, path):
    """desc_gen --read: taken, or refused and why after its place"""
    r = subprocess.run([gen, "--root", root, "--read", kind, path],
                       stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
    said = r.stdout.decode("utf-8", "replace").rstrip("\n")
    if r.returncode == 0:
        return True, said
    if r.returncode == 1 and said.startswith("refused: "):
        return False, "refused: %s" % said[9:].split(": ", 1)[-1]
    return False, "CRASHED: exit %d: %s" % (r.returncode, said)


def c_reader(binary, kind, text):
    r = subprocess.run([binary, kind], input=text.encode("utf-8"),
                       stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
    return r.returncode == 0, r.stdout.decode("utf-8", "replace").strip()


def elicit_lines(gen, root, text):
    """a language's questions as desc_gen makes them for the engine: their
    logical lines, one a line"""
    with tempfile.TemporaryDirectory() as t:
        path = os.path.join(t, "elicit.def")
        with open(path, "w", encoding="utf-8") as f:
            f.write(text)
        r = subprocess.run([gen, "--root", root, "--read", "elicit", path],
                           stdout=subprocess.PIPE)
        return r.stdout.decode("utf-8").rstrip("\n")


def gen_reader(gen, root, kind, text):
    with tempfile.TemporaryDirectory() as t:
        if kind == "language":
            tag = "en"
            lines = text.split("\n")
            named = [l.split() for l in lines if l.startswith("language")]
            if named and len(named[0]) > 1:
                tag = named[0][1]
            else:
                text = "language en English\n" + text
            folder = os.path.join(t, tag)
            os.makedirs(folder)
            with open(os.path.join(folder, "language.def"), "w") as f:
                f.write(text)
            return gen_read(gen, root, kind, folder)
        path = os.path.join(t, "case")
        with open(path, "w") as f:
            f.write(text)
        return gen_read(gen, root, kind, path)


def main(argv):
    if not argv:
        print(__doc__)
        return 2
    root = os.path.abspath(argv[0])
    show_all = "--all" in argv
    check = load(os.path.join(root, "scripts/ci/check_desc_abnf.py"), "check")
    sys.setrecursionlimit(20000)
    specs = check.load_specs(root)
    cases = check.read_cases(os.path.join(root, check.CASES))
    out = tempfile.mkdtemp()
    binary = os.path.join(out, "abnf_readers")
    gen = os.path.join(out, "desc_gen")
    build(root, binary, gen)
    wrong = stricter = limits = 0
    for number, kind, verdict, what, text in cases:
        spec_ok = check.check_text(specs, kind, text) is None
        if kind in ("term", "gram", "lex", "pack", "corpus"):
            reader_ok, said = c_reader(binary, kind, text)
        elif kind == "elicit":
            reader_ok, said = c_reader(binary, kind,
                                       elicit_lines(gen, root, text))
        else:
            reader_ok, said = gen_reader(gen, root, kind, text)
        meant = "[reader takes it]" in what
        limit = "[a limit]" in what
        if spec_ok == reader_ok and not (meant or limit):
            mark = "agree"
        elif meant and reader_ok and not spec_ok:
            mark = "stricter"
            stricter += 1
        elif limit and spec_ok and not reader_ok:
            mark = "limit"
            limits += 1
        else:
            mark = "DIFFER"
            wrong += 1
        if show_all or mark == "DIFFER" or said.startswith("CRASHED"):
            print("%-8s %-8s spec %-3s reader %-3s %s" % (
                mark, kind, "ok" if spec_ok else "no",
                "ok" if reader_ok else "no", what))
            if not reader_ok:
                print("%27s %s" % ("", said))
    print("differential: %d cases; %d agree, %d where the spec is stricter "
          "on purpose, %d limits the reader counts, %d that differ"
          % (len(cases), len(cases) - wrong - stricter - limits, stricter,
             limits, wrong))
    return 1 if wrong else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
