#!/usr/bin/env python3
#*******************************************************************************
# djinterp [re_std]                                               write_pages.py
#
# Writes re_std's two reference pages, re_std_modules.html and
# re_std_compatibility.html, from what is recorded elsewhere: the catalogue
# (docs/re_std/cpp/data/*.json) and a measurement (measure_re_std.py --json).
# A page nobody writes by hand cannot fall behind the code it describes.
#   A row's floor is the catalogue's secondary_min. What the measurement adds
# is each umbrella's reach and the headers' count. The two are not checked
# against each other here, since a probe covers several rows: read the
# measurement's own output for a floor that its probes contradict.
#
#   usage:   python3 -I scripts/re_std/write_pages.py MEASUREMENT [options]
#   options: --tree DIR   the tree (default: the one this script is in)
#            --out DIR    where the pages go (default: docs/re_std)
#            --date DATE  the date the pages carry (default: today)
#            --revision R the commit measured (default: git's, in the tree)
#   needs:   pandoc, which made the tree's other pages
#   exit:    0 when both pages were written; 2 when they could not be
#
#
# path:      /scripts/re_std/write_pages.py
# link(s):   TBA
# author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.21
#                                                            revised: 2026.12.21
#*******************************************************************************
import argparse
import collections
import datetime
import glob
import json
import os
import shutil
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
LEVELS = ['C++98', 'C++11', 'C++14', 'C++17', 'C++20', 'C++23', 'C++26',
          'C++29']
MEASURED = 'Measured '
# the module's folder, where it is not the header's name
FOLDERS = {'stdexcept': 'stdexception'}


def cell(text):
    """A table cell: one line, its bars and angle brackets kept as text."""
    text = ' '.join(str(text).split())

    return text.replace('|', '\\|').replace('<', '&lt;').replace('*', '\\*')


def read_catalogue(data):
    """Each header's catalogue, by its file's name."""
    found = collections.OrderedDict()
    for path in sorted(glob.glob(os.path.join(data, '*.json'))):
        name = os.path.basename(path)[:-5]
        if not name.startswith('_'):
            with open(path, encoding='utf-8') as handle:
                found[name] = json.load(handle)

    return found


def floors(symbols, shown):
    """How many rows start at each of the levels shown, as cells."""
    counts = collections.Counter(symbol['secondary_min']
                                 for symbol in symbols)

    return ' | '.join(str(counts[level] or '') for level in shown)


def measured_notes(symbol):
    """What a row's notes say was measured, without the plain floors."""
    notes = symbol.get('notes') or ''
    parts = notes.split(MEASURED)[1:]
    said = [part.split(': ', 1)[1].strip() for part in parts
            if ': ' in part]
    dull = ('works at C++98.', 'works from C++11.', 'absent at C++98.',
            'present from C++11.')

    return ' '.join(part for part in said
                    if part not in dull).replace('<', '&lt;')


def modules_page(catalogue, found, stamp):
    """The modules page, in Markdown."""
    umbrellas = found['umbrellas']['modules']
    files = sorted(set(result['file'] for result in found['headers']))
    count = collections.Counter(name.split('/')[1] for name in files
                                if name.startswith('cpp/'))
    headers = sum(name.endswith('.hpp') for name in files
                  if name.startswith('cpp/'))
    rows = [symbol for unit in catalogue.values()
            for symbol in unit['symbols']]
    works = sum(symbol['secondary_min'] is not None for symbol in rows)
    noted = sum(symbol['secondary_min'] is not None
                and bool(measured_notes(symbol)) for symbol in rows)
    starts = set(symbol['secondary_min'] for symbol in rows)
    shown = [level for level in LEVELS if level in starts]
    lines = ['# re_std modules', '', stamp, '',
             '%d headers in %d modules, and %d umbrellas without an '
             'extension. %d of %d catalogued rows work, %d of them at C++98.'
             % (headers, len(count), sum(count.values()) - headers, works,
                len(rows), sum(symbol['secondary_min'] == 'C++98'
                               for symbol in rows)), '',
             'A row is a facility, or a family of them. It **works** when it '
             'can be used from its floor up, if not in every way: %d of the '
             'rows that work have a note, for a fault or a difference from '
             'std, and [the last section](#where-a-facility-differs-from-'
             'std) gives it. The columns by level count the rows that start '
             'there. *Umbrella* is the file that brings in the whole module, '
             'and *reaches* is how many of the module\'s other headers it '
             'brings in at C++98, C++11 and C++20.' % noted, '',
             '| Header | Works | Noted | %s | Umbrella, under `cpp/` | '
             'Reaches |' % ' | '.join(level[3:] for level in shown),
             '|---|---|---|%s---|---|' % ('--:|' * len(shown))]
    named = set()
    for name, unit in catalogue.items():
        folder = FOLDERS.get(name, name)
        named.add(folder)
        symbols = unit['symbols']
        own = umbrellas.get(folder)
        place, reach = 'none', ''
        if own:
            place = '`%s/%s`' % (folder, own.get('umbrella', folder))
            reach = 'does not compile'
            if own['compiles']:
                reach = '%s of %d' % (
                    ' / '.join(str(own['reached'].get(level))
                               for level in ('c++98', 'c++11', 'c++20')),
                    own['headers'])
        lines.append('| `<%s>` | %d of %d | %s | %s | %s | %s |'
                     % (name,
                        sum(symbol['secondary_min'] is not None
                            for symbol in symbols), len(symbols),
                        sum(symbol['secondary_min'] is not None
                            and bool(measured_notes(symbol))
                            for symbol in symbols) or '',
                        floors(symbols, shown), place, reach))
    bare = [name for name in sorted(count) if name not in named]
    if bare:
        lines += ['', 'In the tree and not catalogued: %s.'
                  % ', '.join('`%s/` (%d)' % (name, count[name])
                              for name in bare)]

    lines += ['', '## Headers no umbrella brings in', '',
              'Include these by their own names.', '',
              '| Module | Headers |', '|---|---|']
    for name in sorted(count):
        own = umbrellas.get(name)
        if own is None:
            lines.append('| `%s/` | all %d: the module has no umbrella |'
                         % (name, count[name]))
        elif own['never']:
            lines.append('| `%s/` | %s |'
                         % (name, ', '.join('`%s`' % header
                                            for header in own['never'])))

    lines += ['', '## Where a facility differs from std', '',
              'From the rows\' notes. A row that does not work is marked '
              '**does not work**.', '']
    for name, unit in catalogue.items():
        entries = []
        for symbol in unit['symbols']:
            said = measured_notes(symbol)
            if said:
                entries.append((said, symbol['secondary_min'] is None,
                                symbol['name']))
        if not entries:
            continue
        lines += ['### `<%s>`' % name, '']
        groups = collections.OrderedDict()
        for said, broken, title in entries:
            groups.setdefault((said, broken), []).append(title)
        for (said, broken), titles in groups.items():
            lines.append('- %s%s: %s'
                         % (', '.join('`%s`' % title for title in titles),
                            ' (**does not work**)' if broken else '', said))
        lines.append('')

    return '\n'.join(lines) + '\n'


def compatibility_page(catalogue, stamp):
    """The compatibility page, in Markdown."""
    lines = ['# re_std compatibility reference', '', stamp, '',
             'Every catalogued row, with the level std has it from, the level '
             're_std has it from, and the same for use in a constant '
             'expression. A dash is never. A floor below std\'s is a '
             'back-port; **bold** marks it. Compilers and libraries: GCC 13.3 '
             'and Clang 18.1, on libstdc++ 13. MSVC has no mode below C++14 '
             'and was not measured.', '',
             'What a row does differently from std is on '
             '[the modules page](re_std_modules.html#where-a-facility-'
             'differs-from-std). Why a floor is not C++98 is in the '
             'catalogue\'s `failure_reason` and on the workbook\'s Coverage '
             'Failures sheet.', '']
    for name, unit in catalogue.items():
        lines += ['## `<%s>`' % name, '',
                  '| Symbol | std | re_std | std constexpr | re_std '
                  'constexpr |', '|---|---|---|---|---|']
        for symbol in unit['symbols']:
            first, own = symbol['primary_in'], symbol['secondary_min']
            ahead = (own and (not first or
                              LEVELS.index(own) < LEVELS.index(first)))
            lines.append('| %s | %s | %s | %s | %s |'
                         % (cell(symbol['name']), first or '-',
                            '**%s**' % own if ahead else own or '-',
                            symbol['constexpr_in_primary'] or '-',
                            symbol['constexpr_in_secondary'] or '-'))
        lines.append('')

    return '\n'.join(lines) + '\n'


def write_html(text, title, target):
    """Turns a page's Markdown into HTML with pandoc, as the tree's are."""
    subprocess.run(['pandoc', '-f', 'gfm', '-t', 'html5', '-s', '--metadata',
                    'pagetitle=' + title, '-V', 'maxwidth=60em', '-o',
                    target], input=text, text=True, check=True)


def main():
    """Reads the catalogue and the measurement, and writes both pages."""
    parser = argparse.ArgumentParser(description='Write re_std\'s pages.')
    parser.add_argument('measurement')
    parser.add_argument('--tree', default=os.path.join(HERE, '..', '..'))
    parser.add_argument('--out')
    parser.add_argument('--date',
                        default=datetime.date.today().isoformat())
    parser.add_argument('--revision')
    options = parser.parse_args()
    docs = os.path.join(options.tree, 'docs', 're_std')
    out = options.out or docs

    if not shutil.which('pandoc'):
        print('write_pages: pandoc is not installed', file=sys.stderr)

        return 2

    revision = options.revision or subprocess.run(
        ['git', '-C', options.tree, 'rev-parse', '--short=9', 'HEAD'],
        capture_output=True, text=True, check=False).stdout.strip()
    with open(options.measurement, encoding='utf-8') as handle:
        found = json.load(handle)
    stamp = ('> **Generated** by `scripts/re_std/write_pages.py` on %s, from '
             'the catalogue and a measurement of %s. Do not edit it by hand.'
             % (options.date, revision or 'the tree'))
    catalogue = read_catalogue(os.path.join(docs, 'cpp', 'data'))
    write_html(modules_page(catalogue, found, stamp), 're_std modules',
               os.path.join(out, 're_std_modules.html'))
    write_html(compatibility_page(catalogue, stamp),
               're_std compatibility reference',
               os.path.join(out, 're_std_compatibility.html'))
    print('write_pages: 2 pages, %d modules' % len(catalogue))

    return 0


if __name__ == '__main__':
    sys.exit(main())
