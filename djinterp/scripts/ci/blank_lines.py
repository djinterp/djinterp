#!/usr/bin/env python3
#*******************************************************************************
# djinterp [ci]                                                  blank_lines.py
#
# The guides' rule for empty lines (ruled 2026.12.10): in a C or C++ file, two
# empty lines together in four places only, where there are exactly two:
#   1. the two empty "*" lines before the banner's fields, its
#      "* requires:" line (ruled 2026.12.20), or "* path:" where none is;
#   2. after the #include section, before what follows it;
#   3. before a section's opening //==== delimiter, never after its closing;
#   4. before the #endif that ends a file, a header's guard most often
#      (ruled 2026.12.20); two are put there where there were none. A
#      generated file keeps its generator's ending until the generator
#      writes this one.
# Everywhere else a run of empty lines becomes one, and a run of empty "*"
# lines in the banner becomes one; empty lines at a file's start or end go,
# so a file ends with its last line's own newline.
# A raw string's lines are never touched, nor test data read byte for byte
# (fixtures, expected output, corpora, and dawk's test tree). check_style.py
# reports a file this would change as E.
#
#   usage:   python3 scripts/ci/blank_lines.py [--fix] [--stats] ROOT [PATH...]
#   options: --fix      rewrite each file that breaks the rule
#            --stats    counts by folder in place of the list
#   PATH defaults to inc, src, tests and build/cmake/config/testing, the
# tests' runners. A file named as a PATH is held to the walk's own test: one
# of another kind, or test data, is left as it is, so a zip's whole list of
# files can be given. Without --fix it lists each file it would change and
# exits 1 if there is any.
#*******************************************************************************
import os
import re
import sys

EXTENSIONS = ('.h', '.hpp', '.c', '.cpp', '.inl', '.tpp')
# data a test or a tool reads byte for byte, as check_hyphens.py has it
DATA_PARTS = ('/fixtures/', '/fixture/', '/expected/', '/golden/', '/corpus/',
              '/data/', '/samples/', '/testdata/')
SECTION = re.compile(r'^//={70,}$')
ENDIF = re.compile(r'^\s*#\s*endif\b')
# a generated file's mark, as check_style.py reads it
GENERATED = re.compile(r'(auto-?generated|generated (by|from|with)\b|'
                       r'do not (edit|modify)|made by GNU Bison)', re.I)
INCLUDE = re.compile(r'^\s*#\s*include\b')
DIRECTIVE = re.compile(r'^\s*#\s*(if|ifdef|ifndef|elif|else|endif|define|'
                       r'undef|pragma|error|warning|include)\b')
RAW_OPEN = re.compile(r'(?:u8|u|U|L)?R"([^()\\\s]{0,16})\(')


def raw_lines(lines):
    """The indices of lines inside a raw string, its first and last
    excepted."""
    inside = set()
    i = 0
    while i < len(lines):
        found = None
        for m in RAW_OPEN.finditer(lines[i]):
            # a raw string closed on the same line holds no lines
            close = ')' + m.group(1) + '"'
            if lines[i].find(close, m.end()) < 0:
                found = close
                break
        if found is None:
            i += 1
            continue
        j = i + 1
        while j < len(lines) and found not in lines[j]:
            inside.add(j)
            j += 1
        i = j + 1
    return inside


def include_end(lines):
    """The index of the last line of the include section: the first run of
    preprocessor lines and comments, with blank lines, that holds an
    #include; None where there is none."""
    last = None
    seen = False
    for i, line in enumerate(lines):
        text = line.strip()
        if (last == i - 1) and lines[i - 1].rstrip().endswith('\\'):
            # a directive's line continued, as a long #if's condition is
            last = i
            continue
        if INCLUDE.match(line):
            seen = True
            last = i
            continue
        if not seen:
            continue
        if text == '':
            continue
        if DIRECTIVE.match(line):
            # a conditional include's #if, #else and #endif belong to it
            if re.match(r'^\s*#\s*(if|ifdef|ifndef|elif|else|endif)\b', line):
                last = i
                continue
            break
        if text.startswith('//') and last == i - 1 and \
                line.index('//') == lines[i - 1].find('//') > 0:
            # an include's summary, continued on the next line
            last = i
            continue
        if text.startswith('//'):
            # a comment heading a group of includes, as // std
            nxt = next((k for k in range(i + 1, len(lines))
                        if lines[k].strip()), None)
            if nxt is not None and (INCLUDE.match(lines[nxt]) or
                                    DIRECTIVE.match(lines[nxt])):
                continue
            break
        break
    return last


def banner_close(lines):
    """The index of the banner's closing line, or -1."""
    if not lines or not lines[0].startswith('/*****'):
        return -1
    for i, line in enumerate(lines[:80]):
        if line.startswith('*****') and line.endswith('/'):
            return i
    return -1


def fix(text):
    """The text with its blank lines as the rules say, and a count of the
    runs changed."""
    lines = text.split('\n')
    final_newline = (lines[-1] == '')
    if final_newline:
        lines = lines[:-1]
    raw = raw_lines(lines)
    close = banner_close(lines)
    after_includes = include_end(lines)
    final_endif = len(lines) - 1
    while (final_endif >= 0) and (lines[final_endif].strip() == ''):
        final_endif -= 1
    if (final_endif < 0) or (final_endif in raw) or \
            not ENDIF.match(lines[final_endif]) or \
            GENERATED.search(text[:3000]):
        final_endif = None
    out = []
    changed = 0
    i = 0
    while i < len(lines):
        line = lines[i]
        # the banner's empty "*" lines
        if 0 < i < close and line.strip() == '*':
            j = i
            while j < close and lines[j].strip() == '*':
                j += 1
            want = 2 if lines[j].startswith(('* requires:', '* path:')) \
                else 1
            if j - i != want:
                changed += 1
            out.extend(['*'] * want)
            i = j
            continue
        if line.strip() != '' or i in raw:
            out.append(line)
            i += 1
            continue
        j = i
        while (j < len(lines)) and (lines[j].strip() == '') and \
                (j not in raw):
            j += 1
        run = j - i
        if (j >= len(lines)) or (i == 0):
            # empty lines at the very start or end go
            want = 0
        elif (SECTION.match(lines[j])) and (j + 2 < len(lines)) and \
                (SECTION.match(lines[j + 2])):
            # a section banner's opening line
            want = 2
        elif (after_includes is not None) and (i == after_includes + 1):
            want = 2
        elif (j == final_endif):
            # 4. before the #endif that ends the file
            want = 2
        else:
            want = 1
        if run != want:
            changed += 1
        out.extend([''] * want)
        i = j
    # 4. the #endif that ends the file, where no empty line came before it
    last = len(out) - 1
    if (final_endif is not None) and (last > 0) and \
            ENDIF.match(out[last]) and out[last - 1].strip():
        changed += 1
        out[last:last] = ['', '']
    result = '\n'.join(out) + ('\n' if final_newline else '')
    return result, changed


# folders whose every file is a test's data: dawk's checker and fixer read
# them, and compare what they print, lines and columns, byte for byte
DATA_ROOTS = ('tests/dawk/',)


def is_data(path):
    """Whether a path is test data, read byte for byte."""
    path = path.replace(os.sep, '/')
    return (path.startswith(DATA_ROOTS) or
            any(p in '/' + path for p in DATA_PARTS))


def files(root, paths):
    """Every source file under the paths, relative to root; a path that
    names a file is taken only where the walk would take it."""
    for path in paths:
        full = os.path.join(root, path)
        if os.path.isfile(full):
            rel = os.path.relpath(full, root)
            # another kind of file, or test data read byte for byte
            if rel.endswith(EXTENSIONS) and not is_data(rel):
                yield rel
            continue
        for folder, subfolders, names in os.walk(full):
            subfolders[:] = sorted(d for d in subfolders
                                   if d not in ('.git', 'bin', 'build'))
            for name in sorted(names):
                rel = os.path.relpath(os.path.join(folder, name), root)
                if name.endswith(EXTENSIONS) and \
                        not is_data(rel):
                    yield rel


def main(argv):
    write = '--fix' in argv
    stats = '--stats' in argv
    args = [a for a in argv if not a.startswith('--')]
    root = args[0]
    paths = args[1:] or ['inc', 'src', 'tests', 'build/cmake/config/testing']
    total_files = 0
    total_runs = 0
    by_area = {}
    for path in files(root, paths):
        full = os.path.join(root, path)
        data = open(full, 'rb').read()
        crlf = b'\r\n' in data
        text = data.decode('utf-8', 'surrogateescape').replace('\r\n', '\n')
        result, changed = fix(text)
        if not changed:
            continue
        total_files += 1
        total_runs += changed
        parts = path.split('/')
        area = '/'.join(parts[:4]) if parts[1:2] == ['djinterp'] \
            else '/'.join(parts[:2])
        by_area.setdefault(area, [0, 0])
        by_area[area][0] += 1
        by_area[area][1] += changed
        if write:
            if crlf:
                result = result.replace('\n', '\r\n')
            open(full, 'wb').write(result.encode('utf-8', 'surrogateescape'))
        elif not stats:
            print('%s: %d runs' % (path, changed))
    if stats:
        for area in sorted(by_area, key=lambda a: -by_area[a][0]):
            print('%6d files %7d runs  %s' % (by_area[area][0],
                                              by_area[area][1], area))
    print('blank_lines: %d files, %d runs %s' %
          (total_files, total_runs, 'fixed' if write else 'to fix'))
    return 1 if (total_files and not write) else 0


if __name__ == '__main__':
    sys.exit(main(sys.argv[1:]))
