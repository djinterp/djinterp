#!/usr/bin/env python3
#*******************************************************************************
# djinterp [ci]                                               bool_operators.py
#
# The guides' rule for a boolean expression broken over lines (ruled
# 2026.12.15): the && and || that end the lines of one parenthesized group
# stand in one column, exactly two spaces after the widest of the group's
# members, a member being the text before its operator on its line. A
# group of one operator aligns with nothing and is left as it is. Only a
# parenthesis makes a group: an operator whose innermost open bracket is a
# brace or a square bracket, as the && that close two statements in one
# function, stands in none and is left as it is too. Where the group's
# closing parenthesis stands in the operators' column, it is one of the
# column's rows: its member counts, and it moves with them. In an #if or
# #elif, a member that is defined(X) or !defined(X) alone takes no
# parentheses of its own, and a continuation's backslash keeps its column.
#   A group that cannot meet the rule without breaking a line anew - one
# that would pass 80 characters, or reach its backslash - is left as it is
# and listed, for a hand to break. check_style.py reports a file this would
# change as O. Test data read byte for byte is never touched, nor a
# generated file, whose generator answers for it.
#
#   usage:   python3 scripts/ci/bool_operators.py [--fix] [--stats] ROOT
#                                                 [PATH...]
#   options: --fix      rewrite each file that breaks the rule
#            --stats    counts by folder in place of the list
#   PATH defaults to inc, src, tests and build/cmake/config/testing, as
# blank_lines.py's does. Without --fix it lists each file it would change,
# and each group it cannot, and exits 1 if there is a file to change.
#   As a module: align(text) gives the text with the rule applied, and the
# groups left; gen_c_math writes its headers through it.
#
#
# path:      /scripts/ci/bool_operators.py
# link(s):   TBA
# author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.15
#                                                            revised: 2026.12.28
#*******************************************************************************
import collections
import os
import re
import sys

# the scripts beside this one, whose folder python -I leaves out
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import tree_rules

# test data read byte for byte, as blank_lines.py has it
DATA_PARTS = ('/fixtures/', '/fixture/', '/expected/', '/golden/', '/corpus/',
              '/data/', '/samples/', '/testdata/')
GENERATED = re.compile(r'(auto-?generated|generated (by|from|with)\b|'
                       r'do not (edit|modify)|made by GNU Bison)', re.I)
TOKEN = re.compile(r'''
    (?P<ws>[ \t\f\v]+)
  | (?P<cont>\\\n)
  | (?P<nl>\n)
  | (?P<lc>//[^\n]*)
  | (?P<bc>/\*.*?\*/)
  | (?P<raw>(?:u8|u|U|L)?R"(?P<d>[^ ()\\\t\v\f\n]{0,16})\(.*?\)(?P=d)")
  | (?P<str>(?:u8|u|U|L)?"(?:\\.|[^"\\\n])*")
  | (?P<chr>(?:u8|u|U|L)?'(?:\\.|[^'\\\n])*')
  | (?P<num>\.?\d(?:[eEpP][+-]|[\w.']|)*)
  | (?P<id>[A-Za-z_]\w*)
  | (?P<punct><=>|\.\.\.|<<=|>>=|->\*|::|\+\+|--|<<|>>|<=|>=|==|!=|&&|\|\||
                \+=|-=|\*=|/=|%=|&=|\^=|\|=|->|\.\*|\#\#|.)
''', re.S | re.X)
# a member that is defined(X) or !defined(X) alone, in its own parentheses
BARE = re.compile(r'\(\s*(!?\s*defined\s*\(\s*\w+\s*\))\s*\)')
CONDITION = re.compile(r'^\s*#\s*(if|elif)\b')
# a line that ends with an operator, before any backslash
ENDS = re.compile(r'(&&|\|\|)[ \t]*\\?[ \t]*$', re.M)
WIDTH = 80
GAP = 2
PASSES = 8


def is_data(path):
    """Whether a path is test data, read byte for byte."""
    path = path.replace(os.sep, '/')
    return (path.startswith(tree_rules.DATA_ROOTS) or
            any(part in '/' + path for part in DATA_PARTS))


def line_of(starts, offset):
    """The 0-based line and column of an offset, by the lines' starts."""
    low = 0
    high = len(starts) - 1
    while low < high:
        middle = (low + high + 1) // 2
        if starts[middle] <= offset:
            low = middle
        else:
            high = middle - 1
    return low, offset - starts[low]


def bare_defined(lines):
    """Drops the parentheses around a member of an #if or #elif that is
    defined(X) or !defined(X) alone, in place; a continuation keeps its
    backslash's column. The count dropped."""
    count = 0
    i = 0
    while i < len(lines):
        if not CONDITION.match(lines[i]):
            i += 1
            continue
        j = i
        while True:
            new = BARE.sub(r'\1', lines[j])
            if new != lines[j]:
                count += len(BARE.findall(lines[j]))
                if lines[j].endswith('\\') and new.endswith('\\'):
                    new = (new[:-1].rstrip().ljust(len(lines[j]) - 1) +
                           '\\')
                lines[j] = new
            if (not lines[j].rstrip().endswith('\\') or
                    j + 1 >= len(lines)):
                break
            j += 1
        i = j + 1
    return count


def operators(text):
    """The lines that end with && or ||: {line: (column, group)}, a group
    being the directive or the code it is in and its innermost open
    parenthesis; with where each parenthesis closes, and the lines'
    starts."""
    starts = [0] + [m.end() for m in re.finditer(r'\n', text)]
    last = {}
    code = []
    directive_stack = []
    in_directive = False
    at_start = True
    directive = 0
    closes = {}
    for m in TOKEN.finditer(text):
        kind = m.lastgroup
        if kind in ('ws', 'cont', 'lc', 'bc'):
            continue
        if kind == 'nl':
            if in_directive:
                in_directive = False
                directive_stack = []
            at_start = True
            continue
        token = m.group()
        if at_start and token == '#':
            in_directive = True
            directive += 1
        at_start = False
        stack = directive_stack if in_directive else code
        if token in ('(', '[', '{'):
            stack.append(m.start())
        elif token in (')', ']', '}') and stack:
            closes[stack.pop()] = m.start()
        place = ('directive', directive) if in_directive else ('code', 0)
        line, column = line_of(starts, m.start())
        inner = stack[-1] if stack else None
        if inner is not None and text[inner] != '(':
            # a brace or a square bracket makes no group: an operator
            # whose innermost open bracket is one stands in none
            last[line] = (token, column, None)
        else:
            last[line] = (token, column, (place, inner))
    found = {line: (column, group)
             for line, (token, column, group) in last.items()
             if token in ('&&', '||') and group is not None}
    return found, closes, starts


def paren_row(lines, members_end, group_lines, found, closes, starts, paren):
    """The closing parenthesis's row, where it stands in the operators'
    column: (line, column, its member's end), or None."""
    if paren is None:
        return None
    line, column = line_of(starts, closes[paren])
    usual = collections.Counter(found[ln][0] for ln in group_lines)
    usual = usual.most_common(1)[0][0]
    before = lines[line][:column]
    if (line > group_lines[-1] and column == usual and
            before.endswith('  ') and before.strip()):
        return line, column, len(before.rstrip())
    return None


def move_row(text, end, target, column):
    """A parenthesis row's line with its parenthesis at target; an item
    after it padded into a column keeps that column. None where the line
    cannot hold it."""
    head = text[:end] + ' ' * (target - end)
    tail = text[column:]
    if tail.rstrip().endswith('\\') and len(text) > column + 1:
        body = head + tail.split()[0]
        slash = len(text) - 1
        if len(body) + 1 > slash:
            return None
        return body.ljust(slash) + '\\'
    m = re.search(r'^(\S+)( {2,})(\S)', tail)
    if m:
        lead = head + m.group(1)
        new = (lead + ' ' * max(1, column + m.start(3) - len(lead)) +
               tail[m.start(3):])
    else:
        new = head + tail
    if len(new) > WIDTH and len(new) > len(text):
        return None
    return new


def move_operator(text, end, target, column):
    """An operator's line with its operator at target. None where the line
    cannot hold it."""
    op = text[column:column + 2]
    rest = text[column + 2:]
    if rest == ' \\':
        # a backslash one space after its operator stays so
        new = text[:end] + ' ' * (target - end) + op + ' \\'
    elif rest.strip() == '\\':
        slash = len(text) - 1
        if target + 3 > slash:
            return None
        return (text[:end] + ' ' * (target - end) + op +
                ' ' * (slash - target - 2) + '\\')
    else:
        new = text[:end] + ' ' * (target - end) + op + rest
    if len(new) > WIDTH and len(new) > len(text):
        return None
    return new


def one_pass(lines, left):
    """One pass over every group, innermost first; a group whose lines an
    inner one changed in this pass waits for the next. Lines changed, and
    groups put off."""
    found, closes, starts = operators('\n'.join(lines))
    groups = collections.defaultdict(list)
    for line, (column, group) in found.items():
        groups[group].append(line)
    changed = set()
    later = 0

    def inner_first(item):
        paren = item[0][1]
        return -(paren if paren is not None else -1)

    for group, group_lines in sorted(groups.items(), key=inner_first):
        group_lines.sort()
        place, paren = group
        if len(group_lines) < 2:
            continue
        # a group at the top level is a directive's alone
        if paren is None and place[0] != 'directive':
            continue
        if paren is not None and paren not in closes:
            left.append((group_lines[0], 'its parenthesis does not close'))
            continue
        ends = []
        for line in group_lines:
            column = found[line][0]
            end = len(lines[line][:column].rstrip())
            if end == column:
                # no space before it: a reference's &&, not an operator
                ends = None
                break
            ends.append(end)
        if ends is None:
            continue
        row = paren_row(lines, ends, group_lines, found, closes, starts,
                        paren)
        target = max(ends + ([row[2]] if row else [])) + GAP
        new = {}
        if row:
            moved = move_row(lines[row[0]], row[2], target, row[1])
            if moved is None:
                left.append((group_lines[0], 'its parenthesis cannot move '
                             'to column %d' % (target + 1)))
                continue
            new[row[0]] = moved
        for line, end in zip(group_lines, ends):
            moved = move_operator(lines[line], end, target, found[line][0])
            if moved is None:
                new = None
                break
            new[line] = moved
        if new is None:
            left.append((group_lines[0], 'its operators cannot move to '
                         'column %d' % (target + 1)))
            continue
        touched = set(line for line, text in new.items()
                      if text != lines[line])
        if touched & changed:
            later += 1
            continue
        for line in touched:
            lines[line] = new[line]
        changed |= touched
    return len(changed), later


def align(text, bare=True):
    """The text with the rule applied, the lines changed, and the groups
    left: [(line, reason), ...], lines counted from 1."""
    # nothing to do where no line ends with an operator and no member of an
    # #if is a parenthesized defined()
    if not ENDS.search(text) and not (bare and BARE.search(text)):
        return text, 0, []
    lines = text.split('\n')
    changed = bare_defined(lines) if bare else 0
    left = []
    for _ in range(PASSES):
        left = []
        step, later = one_pass(lines, left)
        changed += step
        if not step and not later:
            break
    return '\n'.join(lines), changed, [(line + 1, why) for line, why in left]


def files(root, paths):
    """Every source file under the paths, relative to root, that is not
    test data; a path that names a file is taken only where the walk would
    take it."""
    for path in paths:
        full = os.path.join(root, path)
        if os.path.isfile(full):
            rel = os.path.relpath(full, root)
            if tree_rules.is_code(rel) and not is_data(rel):
                yield rel
            continue
        for folder, subfolders, names in os.walk(full):
            subfolders[:] = sorted(d for d in subfolders
                                   if d not in ('.git', 'bin', 'build'))
            for name in sorted(names):
                rel = os.path.relpath(os.path.join(folder, name), root)
                if tree_rules.is_code(rel) and not is_data(rel):
                    yield rel


def main(argv):
    write = '--fix' in argv
    stats = '--stats' in argv
    args = [a for a in argv if not a.startswith('--')]
    if not args:
        sys.stderr.write('usage: bool_operators.py [--fix] [--stats] ROOT '
                         '[PATH...]\n')
        return 2
    root = args[0]
    paths = args[1:] or tree_rules.CODE
    total_files = 0
    total_lines = 0
    total_left = 0
    by_area = {}
    for path in files(root, paths):
        full = os.path.join(root, path)
        data = open(full, 'rb').read()
        crlf = b'\r\n' in data
        text = data.decode('utf-8', 'surrogateescape').replace('\r\n', '\n')
        if GENERATED.search('\n'.join(text.split('\n')[:14])):
            continue
        result, changed, left = align(text)
        total_left += len(left)
        if not stats:
            for line, why in left:
                print('%s:%d: left: %s' % (path, line, why))
        if result == text:
            continue
        total_files += 1
        total_lines += changed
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
            print('%s: %d lines' % (path, changed))
    if stats:
        for area in sorted(by_area, key=lambda a: -by_area[a][0]):
            print('%6d files %7d lines  %s' % (by_area[area][0],
                                               by_area[area][1], area))
    print('bool_operators: %d files, %d lines %s; %d groups left for a hand' %
          (total_files, total_lines, 'fixed' if write else 'to fix',
           total_left))
    return 1 if (total_files and not write) else 0


if __name__ == '__main__':
    sys.exit(main(sys.argv[1:]))
