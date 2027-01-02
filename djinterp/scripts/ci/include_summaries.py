#!/usr/bin/env python3
#*******************************************************************************
# djinterp [ci]                                             include_summaries.py
#
# The guides' two rules for the summaries of a group of #include lines, the
# ones a machine can decide.
#   One column: the summaries of a group stand in one column wherever one
# column keeps every line of the group within 80 characters. An include that
# the group's column would push past 80 takes its comment two spaces after
# its own path, and the group's other comments keep their column. A
# summary's further lines stand under its first.
#   Whole items: a summary continues between its items, never inside one. An
# item is a part of the summary at its top level: what a parenthesis, a
# square bracket or a template's angle brackets hold belongs to its item. So
# a line of a summary that goes on ends in a comma, a semicolon, a colon, a
# slash or a plus, after "and" or "or" with a comma before it, or in a dash
# with a space before it, with no bracket open.
#   A group is a run of #include lines; an #include without a summary is in
# its group and has no say in the column (check_style.py's C counts it).
# Where a group's column serves and is wider than it need be, it stays.
# Test data read byte for byte is never touched, nor a generated file.
#
#   usage:   python3 scripts/ci/include_summaries.py [--fix] [--stats] ROOT
#                                                    [PATH...]
#   options: --fix      set each group's summaries in their column; a
#                       divided summary is listed, for a hand
#            --stats    counts by folder in place of the list
#   PATH defaults to the folders tree_rules.py names, as blank_lines.py's
# does. Without --fix it lists each file it would change and each summary
# that is divided, and exits 1 if there is one of either.
#   As a module: align(text) gives the text with the first rule applied and
# the lines it moved, and divided(text) the summaries that break the second;
# check_style.py reports them as I and D.
#
#
# path:      /scripts/ci/include_summaries.py
# link(s):   TBA
# author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.28
#                                                            revised: 2026.12.28
#*******************************************************************************
import collections
import os
import re
import sys

# the scripts beside this one, whose folder python -I leaves out
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import blank_lines
import tree_rules

GENERATED = re.compile(r'(auto-?generated|generated (by|from|with)\b|'
                       r'do not (edit|modify)|made by GNU Bison)', re.I)
INCLUDE = re.compile(r'^(\s*#\s*include\s+[<"][^>"]+[>"])(\s*)(//.*)?$')
# what may end a line of a summary that goes on
SEPARATORS = (',', ';', ':', '/', '+', ' -', ', and', ', or')
WIDTH = 80
GAP = 2


def indent(line):
    """How many spaces a line starts with."""
    return len(line) - len(line.lstrip(' '))


def groups(lines):
    """Each group of #include lines, as its includes with a summary:
    (line, directive, spaces, summary, the lines the summary goes on
    over), lines counted from 0. A summary goes on over the lines right
    after it that hold a comment alone, past the end of its directive."""
    number = 0
    while number < len(lines):
        if not INCLUDE.match(lines[number]):
            number += 1
            continue
        group = []
        while number < len(lines):
            match = INCLUDE.match(lines[number])
            if not match:
                break
            directive, spaces, summary = match.groups()
            first = number
            number += 1
            more = []
            while (summary and number < len(lines) and
                   lines[number].lstrip().startswith('//') and
                   indent(lines[number]) >= len(directive)):
                more.append(number)
                number += 1
            if summary:
                group.append((first, directive, spaces, summary, more))
        yield group


def widths(entry, lines):
    """The lengths of a summary's lines, their indentation left out."""
    return [len(entry[3].rstrip())] + [len(lines[number].strip())
                                       for number in entry[4]]


def column_of(group, lines):
    """The column a group's summaries stand in, and the entries that stand
    in it: every one the column keeps within 80. The column is two spaces
    after the widest directive of those, or the one most of them stand in
    where that one is past it and serves as well."""
    kept = list(group)
    while True:
        column = max(len(entry[1]) for entry in kept) + GAP
        still = [entry for entry in kept
                 if column + max(widths(entry, lines)) <= WIDTH]
        if not still:
            return None, []
        if len(still) == len(kept):
            break
        kept = still
    used = collections.Counter(len(entry[1]) + len(entry[2])
                               for entry in kept)
    most = max(used.items(), key=lambda item: (item[1], -item[0]))[0]
    if (most > column and
            all(most + max(widths(entry, lines)) <= WIDTH
                for entry in kept)):
        column = most
    return column, kept


def align(text):
    """The text with each group's summaries in their column, and the lines
    whose summary moved, counted from 1."""
    if '#' not in text:
        return text, []
    lines = text.split('\n')
    moved = []
    for group in groups(lines):
        column, kept = (column_of(group, lines) if len(group) > 1
                        else (None, []))
        for entry in group:
            number, directive, spaces, summary, more = entry
            own = len(directive) + GAP
            if entry in kept:
                place = column
            elif column is not None or len(spaces) < GAP:
                place = own
            elif (len(directive) + len(spaces) +
                  max(widths(entry, lines)) > WIDTH):
                place = own
            else:
                place = len(directive) + len(spaces)
            new = directive + ' ' * (place - len(directive)) + summary
            changed = new != lines[number]
            lines[number] = new
            for further in more:
                new = ' ' * place + lines[further].lstrip(' ')
                changed = changed or new != lines[further]
                lines[further] = new
            if changed:
                moved.append(number + 1)
    return '\n'.join(lines), moved


def open_brackets(text):
    """How many brackets a text leaves open; a < is one only after a name,
    a template's."""
    depth = 0
    for index, character in enumerate(text):
        if (character in '([' or
                (character == '<' and index > 0 and
                 (text[index - 1].isalnum() or text[index - 1] == '_'))):
            depth += 1
        elif character in ')]>' and depth > 0:
            depth -= 1
    return depth


def divided(text):
    """The summaries that go on inside an item: [(line, the text before the
    break), ...], lines counted from 1."""
    lines = text.split('\n')
    found = []
    for group in groups(lines):
        for number, _, _, summary, more in group:
            so_far = summary[2:].strip()
            for further in more:
                if (not so_far.endswith(SEPARATORS) or
                        open_brackets(so_far)):
                    found.append((number + 1, so_far))
                    break
                so_far += ' ' + lines[further].strip()[2:].strip()
    return found


def main(argv):
    write = '--fix' in argv
    stats = '--stats' in argv
    args = [a for a in argv if not a.startswith('--')]
    if not args:
        sys.stderr.write('usage: include_summaries.py [--fix] [--stats] ROOT '
                         '[PATH...]\n')
        return 2
    root = args[0]
    paths = args[1:] or tree_rules.CODE
    total_files = 0
    total_lines = 0
    total_divided = 0
    by_area = {}
    for path in blank_lines.files(root, paths):
        full = os.path.join(root, path)
        with open(full, 'rb') as handle:
            data = handle.read()
        crlf = b'\r\n' in data
        text = data.decode('utf-8', 'surrogateescape').replace('\r\n', '\n')
        if GENERATED.search('\n'.join(text.split('\n')[:14])):
            continue
        result, moved = align(text)
        inside = divided(text)
        total_divided += len(inside)
        parts = path.split('/')
        area = '/'.join(parts[:4]) if parts[1:2] == ['djinterp'] \
            else '/'.join(parts[:2])
        if moved or inside:
            counts = by_area.setdefault(area, [0, 0, 0])
            counts[0] += 1 if moved else 0
            counts[1] += len(moved)
            counts[2] += len(inside)
        if not stats:
            for line, summary in inside:
                print('%s:%d: divided after "%s"' % (path, line,
                                                     summary[-40:]))
        if not moved:
            continue
        total_files += 1
        total_lines += len(moved)
        if write:
            if crlf:
                result = result.replace('\n', '\r\n')
            with open(full, 'wb') as handle:
                handle.write(result.encode('utf-8', 'surrogateescape'))
        elif not stats:
            print('%s: %d summaries out of their column' % (path, len(moved)))
    if stats:
        for area in sorted(by_area, key=lambda a: -by_area[a][1]):
            print('%6d files %7d summaries %6d divided  %s' % (
                tuple(by_area[area]) + (area,)))
    print('include_summaries: %d files, %d summaries %s; %d divided, left '
          'for a hand' % (total_files, total_lines,
                          'moved' if write else 'to move', total_divided))
    return 1 if (total_divided or (total_files and not write)) else 0


if __name__ == '__main__':
    sys.exit(main(sys.argv[1:]))
