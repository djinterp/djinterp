#!/usr/bin/env python3
#*******************************************************************************
# djinterp [ci]                                                  toc_symbols.py
#
# The guides' rule for a table of contents (ruled 2026.12.20): an entry names
# one symbol a line. An entry that names two or more (joined by "/", "," or
# "and") keeps the first on its numbered line and puts each other beneath it,
# in the first name's column; a suffix written alone (_PLATFORM after
# RE_STD_..._AUTO) takes the longest stem of the first name that makes a name
# the file holds, and an entry with none is left. Only an item's entry is read,
# or a subsection's whose names all hold an underscore: a title's words stay.
# check_style.py reports a file this would change as Q.
#
#   usage:   python3 scripts/ci/toc_symbols.py [--fix] [--list] ROOT [PATH...]
#   options: --fix   rewrite each file's entries
#            --list  print each entry it would split
#   PATH defaults to the folders tree_rules.py names, the library's and the
# tests'.
#*******************************************************************************
import os, re, subprocess, sys

# the scripts beside this one, whose folder python -I leaves out
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import tree_rules

ITEM = re.compile(r'^(\s+)(\d+\.\s+)(\S.*?)\s*$')
SYM = r'[A-Za-z_][\w:]*(?:<[^<>]*>)?(?:\(\))?(?:\[\])?\*?'
PARTS = re.compile(r'^' + SYM + r'(?:(?:\s*/\s*|,\s+|,?\s+and\s+|\s*,\s*)' +
                   SYM + r')+$')
SPLIT = re.compile(r'\s*/\s*|,?\s+and\s+|\s*,\s*')

def is_symbolish(p):
    # a symbol, not a prose word: an underscore, a capital past the first
    # letter, a scope, or a call's parentheses
    return (bool(re.search(r'_|[A-Z].*[A-Z]|::|\(\)|^[a-z]+[A-Z]', p)) or
            p.isupper())

def joined(first, suffix, text):
    # the suffix on the longest stem of FIRST that makes a name of TEXT's, or
    # None where no stem does
    stem = first
    while '_' in stem.strip('_'):
        stem = stem.rsplit('_', 1)[0]
        if re.search(r'(?<!\w)' + re.escape(stem + suffix) + r'(?!\w)', text):
            return stem + suffix
    return None

def fix(text):
    lines = text.split('\n')
    out = []
    inside = False
    n = 0
    found = []
    for i, l in enumerate(lines):
        if l.strip() == 'TABLE OF CONTENTS':
            inside = True
        elif inside and l.strip().startswith('*/'):
            inside = False
        m = ITEM.match(l) if inside else None
        if m and PARTS.match(m.group(3)):
            parts = [p for p in SPLIT.split(m.group(3)) if p]
            # a suffix written alone (_PLATFORM after RE_STD_..._AUTO) takes
            # the first name's stem, as the file has it
            for k in range(1, len(parts)):
                if parts[k].startswith('_') and '_' in parts[0].strip('_'):
                    parts[k] = joined(parts[0], parts[k], text)
            deep = len(m.group(1)) >= 9
            if len(parts) > 1 and all(parts) and \
                    all(is_symbolish(p) for p in parts) and \
                    (deep or all('_' in p for p in parts)):
                col = len(m.group(1)) + len(m.group(2))
                out.append(m.group(1) + m.group(2) + parts[0])
                for p in parts[1:]:
                    out.append(' ' * col + p)
                n += 1
                found.append((i + 1, m.group(3)))
                continue
        out.append(l)
    return '\n'.join(out), n, found

def main(argv):
    write = '--fix' in argv; lst = '--list' in argv
    args = [a for a in argv if not a.startswith('--')]
    root = args[0]
    paths = args[1:] or tree_rules.CODE
    files = subprocess.run(['git', '-C', root, 'ls-files'] + list(paths),
                           capture_output=True, text=True).stdout.split()
    tf = tn = 0
    for f in files:
        if not tree_rules.is_code(f):
            continue
        full = os.path.join(root, f)
        data = open(full, 'rb').read()
        crlf = b'\r\n' in data
        text = data.decode('utf-8', 'surrogateescape').replace('\r\n', '\n')
        if 'TABLE OF CONTENTS' not in text: continue
        new, n, found = fix(text)
        if not n: continue
        tf += 1; tn += n
        if lst:
            for ln, t in found: print('%s:%d: %s' % (f, ln, t))
        if write:
            if crlf: new = new.replace('\n', '\r\n')
            open(full, 'wb').write(new.encode('utf-8', 'surrogateescape'))
    print('toc_symbols: %d entries in %d files %s' %
          (tn, tf, 'split' if write else 'to split'))
    return 1 if tn and not write else 0

if __name__ == '__main__':
    sys.exit(main(sys.argv[1:]))
