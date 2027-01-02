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
#   Two more of the guides' words on such a group are read apart, since the
# tree does not keep them everywhere yet: its conditions start in one
# column (starts), and the operator of a group of one follows its member
# after one space (lone). --conditions reads them, and mends them with
# --fix; check_style.py counts them as J and Z.
#   A group that cannot meet the rule without breaking a line anew - one
# that would pass 80 characters, or reach its backslash - is left as it is
# and listed, for a hand to break. check_style.py reports a file this would
# change as O. Test data read byte for byte is never touched, nor a
# generated file, whose generator answers for it.
#
#   usage:   python3 scripts/ci/bool_operators.py [--fix] [--stats]
#                                                 [--conditions] ROOT
#                                                 [PATH...]
#   options: --fix          rewrite each file that breaks the rule
#            --stats        counts by folder in place of the list
#            --conditions   also the column a group's conditions start in,
#                           and a lone operator's one space
#   PATH defaults to the folders tree_rules.py names, as blank_lines.py's
# does. Without --fix it lists each file it would change, and each group it
# cannot, and exits 1 if there is a file to change.
#   As a module: align(text) gives the text with the rule applied, and the
# groups left; gen_c_math writes its headers through it. starts(text) and
# lone(text) list what --conditions reads, and align_conditions(text) mends
# both.
#
#
# path:      /scripts/ci/bool_operators.py
# link(s):   TBA
# author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.15
#                                                            revised: 2026.12.31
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
# what a condition starts after, at its depth, beside its parenthesis
SEPARATORS = (',', ';', '?', ':', '=', 'return')
# what a template's closing bracket stands before, beside a name
AFTER_TEMPLATE = ('::', '(', ')', ',', '>', '>>', '{', ';', '&', '*', '...',
                  '&&', '||', '=', ':', '==', '!=', '?', ']')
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


def code_tokens(text):
    """The tokens but white space and comments: (text, line, column,
    whether it is a literal, the number of the directive it is in, 0 for
    none), lines and columns counted from 0."""
    found = []
    line = 0
    base = 0
    directives = 0
    inside = 0
    at_start = True
    for m in TOKEN.finditer(text):
        kind = m.lastgroup
        token = m.group()
        if kind in ('nl', 'cont'):
            line += 1
            base = m.end()
            if kind == 'nl':
                at_start = True
                inside = 0
            continue
        if kind not in ('ws', 'lc', 'bc'):
            if at_start and token == '#':
                directives += 1
                inside = directives
            at_start = False
            found.append((token, line, m.start() - base,
                          kind in ('str', 'chr', 'raw'), inside))
        breaks = token.count('\n')
        if breaks:
            line += breaks
            base = m.start() + token.rfind('\n') + 1
    return found


def is_name(token):
    """Whether a token is a name."""
    return token[0].isalpha() or token[0] == '_'


def touches(before, after):
    """Whether a token stands right after another, with no space."""
    return (before[1] == after[1] and
            before[2] + len(before[0]) == after[2])


def template_end(tokens, start):
    """The pairs of brackets from the < at start to its >, where they hold
    a template's arguments: no ; && or || stands between them at their
    depth, and what follows the > can follow a template's. Else none."""
    pairs = []
    stack = [start]
    depth = 0
    for index in range(start + 1, len(tokens)):
        token, _, _, literal, _ = tokens[index]
        if literal:
            continue
        if token in ('(', '[', '{'):
            depth += 1
        elif token in (')', ']', '}'):
            if depth == 0:
                return []
            depth -= 1
        elif depth:
            continue
        elif token == '<' and is_name(tokens[index - 1][0]):
            stack.append(index)
        elif token in ('>', '>>'):
            for _ in token:
                if stack:
                    pairs.append((stack.pop(), index))
            if not stack:
                after = (tokens[index + 1][0] if index + 1 < len(tokens)
                         else ';')
                return (pairs if after in AFTER_TEMPLATE or is_name(after)
                        else [])
        elif token in (';', '||') or (
                token == '&&' and
                not touches(tokens[index - 1], tokens[index])):
            return []
    return []


def template_brackets(tokens):
    """The indices of the < and > that hold a template's arguments."""
    held = set()
    for index in range(1, len(tokens)):
        token, _, _, literal, _ = tokens[index]
        if (token == '<' and not literal and index not in held and
                not tokens[index - 1][3] and is_name(tokens[index - 1][0])):
            for pair in template_end(tokens, index):
                held.update(pair)
    return held


class Frame:
    """An open bracket, and the conditions read in it since the last thing
    that starts one: the token each starts at, and whether an operator that
    ended its line stands before the next."""

    def __init__(self, bracket):
        self.bracket = bracket
        self.first = None
        self.later = []
        self.broken = False

    def group(self, end):
        """The conditions as a group, or None where there is none: the
        tokens they start at, and the one after the last's end."""
        if (self.bracket == '(' and self.first is not None and self.later):
            return [self.first] + self.later, end
        return None


def conditions(text):
    """Each group of conditions that operators ending lines join, at one
    depth of one parenthesis, with the tokens they are given in. A group's
    first condition starts after its parenthesis, or after the comma, the
    semicolon, the question mark, the colon or the = before it there."""
    tokens = code_tokens(text)
    held = template_brackets(tokens)
    found = []
    code = [Frame('')]
    stack = code
    directive = 0

    def close(frame, end):
        group = frame.group(end)
        if group:
            found.append(group)

    for index, (token, line, _, literal, inside) in enumerate(tokens):
        if inside != directive:
            if directive:
                for frame in stack:
                    close(frame, index)
            directive = inside
            stack = [Frame('(')] if inside else code
        if index in held:
            for _ in token:
                if token == '<':
                    stack.append(Frame('<'))
                elif len(stack) > 1 and stack[-1].bracket == '<':
                    stack.pop()
            continue
        top = stack[-1]
        if (not literal and token in SEPARATORS and top.bracket != '<'):
            close(top, index)
            stack[-1] = Frame(top.bracket)
            continue
        if (inside and token in ('#', 'if', 'elif') and len(stack) == 1 and
                top.first is None):
            continue
        if not literal and token in ('&&', '||'):
            # with no space before it, a reference's, not an operator
            if not touches(tokens[index - 1], tokens[index]):
                top.broken = (index + 1 < len(tokens) and
                              tokens[index + 1][1] != line)
            continue
        if not literal and token in (')', ']', '}'):
            while len(stack) > 1 and stack[-1].bracket == '<':
                stack.pop()
            if len(stack) > 1:
                close(stack.pop(), index)
            continue
        if top.first is None:
            top.first = index
        elif top.broken:
            top.later.append(index)
        top.broken = False
        if not literal and token in ('(', '[', '{'):
            stack.append(Frame(token))
    for frame in stack:
        close(frame, len(tokens))
    return tokens, found


def starts(text):
    """The conditions that do not start in the column of their group's
    first: [(line, column, the first's column), ...], counted from 1."""
    if not ENDS.search(text):
        return []
    tokens, found = conditions(text)
    return sorted((tokens[start][1] + 1, tokens[start][2] + 1,
                   tokens[group[0]][2] + 1)
                  for group, _ in found for start in group[1:]
                  if tokens[start][2] != tokens[group[0]][2])


def shift(line, by):
    """A line moved by so many columns, its continuation's backslash kept
    where it is; None where it cannot be."""
    body = line[:-1].rstrip() if line.endswith('\\') else line
    if not body.strip():
        return line
    margin = len(body) - len(body.lstrip(' ')) + by
    if margin < 0 or body.lstrip().startswith('#'):
        return None
    new = ' ' * margin + body.lstrip(' ')
    if line.endswith('\\'):
        if len(new) + 1 > len(line) - 1:
            return None
        return new.ljust(len(line) - 1) + '\\'
    if len(new) > WIDTH and len(new) > len(line):
        return None
    return new


def move_condition(text):
    """The text with one condition more in its group's column, outermost
    groups first, or None where none can move."""
    tokens, found = conditions(text)
    lines = text.split('\n')
    _, _, before = align(text, bare=False)
    for group, end in sorted(found):
        column = tokens[group[0]][2]
        for place, start in enumerate(group[1:], 1):
            line = tokens[start][1]
            by = column - tokens[start][2]
            if not by:
                continue
            if place + 1 < len(group):
                last = tokens[group[place + 1]][1] - 1
            else:
                last = tokens[min(end, len(tokens) - 1)][1]
            moved = [shift(lines[k], by) for k in range(line, last + 1)]
            if None in moved:
                continue
            new = '\n'.join(lines[:line] + moved + lines[last + 1:])
            new, _, left = align(new, bare=False)
            if len(left) <= len(before):
                return new
    return None


def lone(text, write=False):
    """The operators that are their group's only one to end a line and do
    not follow their member after one space, by line, counted from 1; with
    write, the text with them moved, and those lines."""
    if not ENDS.search(text):
        return (text, []) if write else []
    found, closes, begins = operators(text)
    groups = collections.defaultdict(list)
    for line, (column, group) in found.items():
        groups[group].append((line, column))
    lines = text.split('\n')
    off = []
    for (_, paren), rows in groups.items():
        if len(rows) != 1 or paren is None:
            continue
        line, column = rows[0]
        end = len(lines[line][:column].rstrip())
        if column == end + 1:
            continue
        # the group's closing parenthesis in the operator's column is a row
        # of its own, and the two keep it
        if paren in closes:
            place, at = line_of(begins, closes[paren])
            if (place > line and at == column and
                    lines[place][:at].endswith('  ')):
                continue
        # an operator with a line to itself has no member there to follow: it
        # is off, and which line it belongs on is a hand's to say
        if write and not end:
            continue
        off.append(line + 1)
        if write:
            lines[line] = move_operator(lines[line], end, end + 1, column)
    return ('\n'.join(lines), off) if write else sorted(off)


def align_conditions(text):
    """The text with each group's conditions in one column where every line
    of them can move there, and each lone operator one space after its
    member; and the count moved."""
    text, off = lone(text, write=True)
    moved = len(off)
    while ENDS.search(text):
        new = move_condition(text)
        if new is None:
            break
        text = new
        moved += 1
    return text, moved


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
    more = '--conditions' in argv
    args = [a for a in argv if not a.startswith('--')]
    if not args:
        sys.stderr.write('usage: bool_operators.py [--fix] [--stats] '
                         '[--conditions] ROOT [PATH...]\n')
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
        if more:
            result, moved = align_conditions(result)
            changed += moved
            left += [(line, 'a condition starts at %d, its group at %d' %
                      (column, want))
                     for line, column, want in starts(result)]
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
