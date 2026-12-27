#!/usr/bin/env python3
#*******************************************************************************
# djinterp [ci]                                                   check_style.py
#
# The style guides' measurable rules, checked over the tree's C and C++
# files: the ones a machine can decide, so that no review has to.
#   Errors, which fail a run:
#     T  a tab character, anywhere
#     S  whitespace at the end of a line
#     U  not valid UTF-8, or a byte-order mark
#     X  a character two columns wide (East Asian Wide or Fullwidth)
#     B  the banner: its rules, its title line (the file's own name on
#        character 80), its fields at character 14, its path (the file's own),
#        its dates (YYYY.MM.DD, ending on character 80, and neither later than
#        the day the check runs: revised: records a revision made, not one to
#        come), its requires: line above path: (ruled 2026.12.20), the two
#        blank lines before the fields; its tag, the one its path derives
#        (ruled 2026.11.17, its language dropped by decision 102 of
#        2026.12.11): [<module>], the first folder under the c or cpp folder
#        without modules/ or core/, util/ as utility, or, in a nested module's
#        folder, the nested module (rulings 51 and 52: a folder below modules/
#        declared by its manifest under build/cmake/djinterp/modules/,
#        [net.http.http3]); env, tools/ (every tool, and inc/ui) and config/'s
#        own files their own module; a file directly in a language folder, the
#        framework's root among them, [core], and re_std [re_std]; tests and
#        runners as their subject's path
#     G  a header's include guard: missing, or not the one its path derives
#        (djinterp's headers: DJINTERP_, then C_ for the C tree and nothing for
#        the C++ tree, CONFIG_ and C_ or CPP_ for config/, the folders without
#        modules/, the stem, _H or _HPP; the roots DJINTERP and DJINTERP_CPP;
#        re_std's: RE_STD_, C_ for its C tree, its path with the extension;
#        inc/ui's: DJINTERP_UI_ and its path (ruled 2026.11.17);
#        then, by ruling #71, each repeated run of words merged, as
#        DJINTERP_C_TEST_TEST_COMMON_H to DJINTERP_C_TEST_COMMON_H, unless
#        that is another header's guard, merged or not, when all are kept);
#        its #define carrying 1, and its #endif naming it
#     A file in a module's folder (modules/<module>/c/, cpp/, env/ or
#     config/, under each root, since the module move of 2026.12.03)
#     derives its tag and its guard from the place it had before the
#     move (c/modules/<module>/, env/<module>/, ...), so that neither
#     changed: [net], DJINTERP_C_NET_HTTP_H
#     R  an include of djinterp.h or djinterp.hpp whose comment is not
#        "// framework root" (a source's own header says
#        "// corresponding header")
#     V  a header's (under inc/) variadic macro defined outside env's pair,
#        D_ENV_PP_VARIADIC_QUIET_BEGIN to D_ENV_PP_VARIADIC_QUIET_END, so
#        that a pedantic C++98 or C90 build warns about it (ruled
#        2026.11.17: every header that defines one quiets its own)
#     O  a boolean expression broken over lines whose operators do not stand
#        two spaces after their widest member, or an #if member that is
#        defined() alone in parentheses of its own (ruled 2026.12.15);
#        bool_operators.py --fix mends them. Its folders only, as E's
#     N  a banner's OPTIONS or CONFIGURATION section that says None but
#        does not open with its sentence (ruled 2026.12.15): OPTIONS's
#        "None: nothing in this header is chosen at run time.",
#        CONFIGURATION's "None: no knob of its own changes it."; anything
#        more follows as sentences of its own
#     E  empty lines the guides do not allow (ruled 2026.12.10): two
#        together but before the banner's path: line, after the includes
#        and before a section's opening delimiter, or any at the file's
#        start or end; blank_lines.py --fix mends them. Its folders only
#        (inc, src, tests and the tests' runners); test data is left out
#     Q  a table of contents entry that names more than one symbol (ruled
#        2026.12.20): one a line, the others beneath the first in its
#        column; toc_symbols.py --fix splits them
#     Y  an x-macro (a #define whose continued lines are rows calling its
#        parameter) whose brief does not take the category x-macro: or
#        does not show its row, as X(...) (ruled 2026.12.20)
#   Warnings, which are counted and shown but do not fail a run:
#     K  a boolean group bool_operators.py cannot align without breaking a
#        line anew: one that would pass 80 characters, or reach its
#        backslash; a hand breaks it
#     W  a line over 80 characters (the limit is a target: a long path or
#        string may pass it), but a row of an X-macro's table: the guides
#        keep a table of one macro's calls one row a line, each row's
#        arguments on it (ruled 2026.12.08)
#     C  an #include without a trailing comment
#     F  a function body over 100 lines (ruling cli a), unless the body is
#        constant data (ruling E8): its first line is the comment
#        "// constant data: exempt from the 100-line limit", and each of its
#        statements is a static or const declaration or a return; a test
#        (a file under tests/, or a runner under build/cmake/config/testing/)
#        is exempt (ruled 2026.11.11)
#     M  an include guard with every segment kept where ruling #71 merges
#        them: still accepted, while the tree's headers move
#     H  a header under inc/ whose banner lacks HOW TO USE, OPTIONS or
#        CONFIGURATION, each a heading over its own row of dashes, in that
#        order (ruled 2026.11.17: every header carries them). The punch
#        list tracks it: a count above its line is shown, and does not
#        fail a run
#     P  a header under inc/ that defines an options type (a name ending
#        in _options, or in _options and a floating type, _flt, _dbl or
#        _ldbl, or in Options) though its own name is not <stem>_options:
#        a record named for one (dj_test_desc_options_record) is not; the
#        guides put a
#        header's options in a file of their own where another file reads
#        them, a caller fills them with an init function and defaults, they
#        are run-time settings, or they have a twin (ruled 2026.12.20)
#     L  a banner whose OPTIONS or CONFIGURATION names more than five knobs
#        or options: past five, it names the family and where it lives under
#        config/ (ruled 2026.12.20)
#   Generated files (a banner or first lines that say so, Bison's "made by
# GNU Bison" among them) are left out, as the guides exempt them.
#   Most files met the rules when the guides were written, and some do not
# yet. --known holds a run to a punch list of counts, one per file and error
# code: an error count above its line fails the run, and a count below it is
# reported so that the line can come down. --write-known records a run's
# error counts as the list.
#
#   usage:   python3 scripts/ci/check_style.py [options] [path ...]
#   options: --changed REV        only the files changed since REV (and the
#                                 new ones git does not track yet)
#            --known FILE         the punch list a run is held to
#            --write-known FILE   write this run's counts as the list
#            --show N             lines shown per file and code (default 3;
#                                 0 shows them all); a summary line counts
#                                 the ones left out
#            --warnings           list the files with warnings too, not only
#                                 the totals
#            --tree DIR           the tree to check (default: the one this
#                                 script is in)
#            --today YYYY.MM.DD   the day no banner's date may pass (default:
#                                 the day it is now at UTC+14, the latest
#                                 day anywhere, so that no zone's today is
#                                 refused)
#   paths:   files or folders under the tree's root; default every folder
#            that holds C or C++: build/, inc/, res/, scripts/, src/ and
#            tests/, so that a whole run reads every file --changed can
#            (and the punch list holds every file a change can bring)
#   exit:    0 when no error count rose (or, without --known, there is no
#            error); 1 otherwise; 2 when the run could not start
#
#
# path:      /scripts/ci/check_style.py
# link(s):   TBA
# author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.05
#                                                            revised: 2026.12.26
#*******************************************************************************
import argparse
import collections
import datetime
import os
import re
import subprocess
import sys
import importlib.util
import unicodedata

TREE = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(
    __file__))))
EXTENSIONS = ('.h', '.c', '.hpp', '.cpp')
# the folders a whole run reads: every one of the tree's that holds C or C++
ROOTS = ('build', 'inc', 'res', 'scripts', 'src', 'tests')
ERRORS = 'TSUXBGRVENOQY'
WARNINGS = 'WCFMHKPL'
# warnings the punch list tracks: one above its line is shown, not failed
TRACKED = 'H'
SECTIONS = ('HOW TO USE', 'OPTIONS', 'CONFIGURATION')
# the sentence a section with nothing to say opens with (ruled 2026.12.15)
NONE_LEAD = {
    'OPTIONS': 'None: nothing in this header is chosen at run time.',
    'CONFIGURATION': 'None: no knob of its own changes it.',
}
GENERATED = re.compile(r'(auto-?generated|generated (by|from|with)\b|'
                       r'do not (edit|modify)|made by GNU Bison)', re.I)
RULE_OPEN = '/' + '*' * 79
RULE_CLOSE = '*' * 79 + '/'
TITLE = re.compile(r'^\* djinterp (\[[^\]]*\](?:\[[^\]]*\])?) +(\S+)$')
# a one-bracket tag that isn't the derived one is accepted until the tree's
# banners are converted by banner_tags.py (2026.11.20), then refused
DATE = re.compile(r'^\d{4}\.\d{2}\.\d{2}$')
# the latest day it is anywhere now: a banner's date past it is a day to come
TODAY = (datetime.datetime.now(datetime.timezone.utc) +
         datetime.timedelta(hours=14)).strftime('%Y.%m.%d')
INCLUDE = re.compile(r'^\s*#\s*include\s*([<"])([^>"]+)[>"](.*)$')
GUARD = re.compile(r'^\s*#\s*ifndef\s+(\w+)\s*$')
MACRO = re.compile(r'^\s*#\s*define\s+(\w+)\(([^)]*)\)')
QUIET_BEGIN = 'D_ENV_PP_VARIADIC_QUIET_BEGIN'
QUIET_END = 'D_ENV_PP_VARIADIC_QUIET_END'
OPENER = re.compile(r'^\s*(namespace\b|extern\s+"C"|class\b|struct\b|'
                    r'union\b|enum\b)')


def rel(path):
    """A path as the tree names it: relative to its root, with slashes."""
    return os.path.relpath(path, TREE).replace(os.sep, '/')


_NESTED = {}


def declared_modules():
    """The nested modules the tree declares (rulings 51 and 52): one
    manifest each under build/cmake/djinterp/modules/, named by its path
    (net/http/http3.cmake declares net.http.http3)."""
    if TREE not in _NESTED:
        names = set()
        root = os.path.join(TREE, 'build', 'cmake', 'djinterp', 'modules')
        for folder, _, files in os.walk(root):
            for name in files:
                if name.endswith('.cmake'):
                    path = os.path.relpath(os.path.join(folder, name), root)
                    names.add(path[:-len('.cmake')].replace(os.sep, '.'))
        _NESTED[TREE] = names
    return _NESTED[TREE]


def nested_module(parts):
    """The deepest declared module a folder below modules/ lies in, its
    parts the folders from its top-level module down; the top-level
    module where none is declared."""
    name = parts[0]
    declared = declared_modules()
    for part in parts[1:4]:
        if name + '.' + part not in declared:
            break
        name += '.' + part
    return name


# the module move (2026.12.03): a module's folder under each root, now and
# before it, so that a moved file derives the tag and guard it had
_MODULE_ROOTS = ('inc/djinterp', 'src/djinterp', 'tests/djinterp',
                 'docs/djinterp', 'build/cmake/config/testing/djinterp')
_MODULE_FORMS = (('modules/%s/c/', 'c/modules/%s/'),
                 ('modules/%s/cpp/', 'cpp/modules/%s/'),
                 ('modules/%s/config/c/', 'config/c/modules/%s/'),
                 ('modules/%s/config/cpp/', 'config/cpp/modules/%s/'),
                 ('modules/%s/config/env/', 'config/env/%s/'),
                 ('modules/%s/env/', 'env/%s/'))
_DEFAULTS = ('inc/djinterp/modules/test/config/cpp/defaults/',
             'inc/djinterp/config/cpp/defaults/test/')


def unmoved(path):
    """A path in a module's folder as it was before the module move, and
    any other path as it is."""
    if path.startswith(_DEFAULTS[0]):
        return _DEFAULTS[1] + path[len(_DEFAULTS[0]):]
    for root in _MODULE_ROOTS:
        head = root + '/modules/'
        if not path.startswith(head):
            continue
        module = path[len(head):].split('/', 1)[0]
        for now, then in _MODULE_FORMS:
            now = root + '/' + now % module
            if path.startswith(now):
                return root + '/' + then % module + path[len(now):]
    return path


def path_guard(path):
    """The include guard a header's path derives with every segment kept, or
    None where the path is outside the trees the guides cover."""
    parts = unmoved(path).split('/')
    stem, extension = os.path.splitext(parts[-1])

    if parts[:2] == ['inc', 're_std']:
        folders = parts[2:-1]
        out = ['RE_STD']
        if folders and folders[0] in ('c', 'cpp'):
            if folders[0] == 'c':
                out.append('C')
            folders = folders[1:]
        guard = '_'.join(out + folders + [parts[-1]])
        return re.sub(r'[^A-Za-z0-9]+', '_', guard).upper()
    if parts[:2] == ['inc', 'ui']:
        # the tools' interface tree (ruled 2026.11.17): DJINTERP_UI_, then
        # its path, as a tool's own headers under inc/djinterp/tools/ are
        guard = '_'.join(['DJINTERP'] + parts[1:-1] +
                         [stem, extension[1:]])
        return re.sub(r'[^A-Za-z0-9]+', '_', guard).upper()
    if parts[:2] != ['inc', 'djinterp']:
        return None
    if parts[2:] == ['c', 'djinterp.h']:
        return 'DJINTERP'
    if parts[2:] == ['cpp', 'djinterp.hpp']:
        return 'DJINTERP_CPP'

    folders = parts[2:-1]
    out = ['DJINTERP']
    if folders and folders[0] == 'config':
        out.append('CONFIG')
        folders = folders[1:]
    if folders and folders[0] in ('c', 'cpp'):
        if folders[0] == 'c' or out[-1] == 'CONFIG':
            out.append(folders[0].upper())
        folders = folders[1:]
        # the structural folder right under a language tree adds nothing
        if folders and folders[0] in ('modules', 'core'):
            folders = folders[1:]
    suffix = extension[1:].upper()
    guard = '_'.join(out + folders + [stem, suffix])
    return re.sub(r'[^A-Za-z0-9]+', '_', guard).upper()


def merge_repeats(guard):
    """A guard with each run of words that repeats the run before it merged
    into one (ruling #71): DJINTERP_C_TEST_TEST_COMMON_H is
    DJINTERP_C_TEST_COMMON_H, and a run of two or three words merges the same
    way."""
    words = guard.split('_')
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
    return '_'.join(words)


GUARDS = None


def guard_index():
    """Every header's guard in the tree, merged, with the headers that would
    take it, and every guard with its segments kept: what decides whether a
    merge collides. Built once, from inc/."""
    global GUARDS
    if GUARDS is None:
        merged = collections.defaultdict(set)
        kept = set()
        for directory, _, entries in os.walk(os.path.join(TREE, 'inc')):
            for entry in entries:
                if not entry.endswith(('.h', '.hpp')):
                    continue
                path = rel(os.path.join(directory, entry))
                full = path_guard(path)
                if full:
                    merged[merge_repeats(full)].add(path)
                    kept.add(full)
        GUARDS = (merged, kept)
    return GUARDS


def derive_guard(path):
    """The include guard a header's path derives (ruling #71): path_guard's,
    its repeated segments merged, unless the merged guard is another header's,
    merged or not; then every segment is kept. None where path_guard has
    none."""
    full = path_guard(path)
    if full is None:
        return None
    merged = merge_repeats(full)
    if merged == full:
        return full
    takers, kept = guard_index()
    if (takers.get(merged, set()) - {path}) or merged in kept:
        return full
    return merged


def derive_tag(path):
    """The banner tag a file's path derives (ruled 2026.11.17; decision 102
    of 2026.12.11 dropped its language), or None where the path is outside
    the trees the rule covers."""
    parts = unmoved(path).split('/')
    extension = os.path.splitext(parts[-1])[1]
    if extension not in EXTENSIONS:
        return None
    folders = parts[:-1]
    if folders[:4] == ['build', 'cmake', 'config', 'testing']:
        folders = folders[4:]
    elif folders[:1] in (['inc'], ['src'], ['tests']):
        folders = folders[1:]
    else:
        return None
    # tests outside djinterp/ that mirror a subject's path
    if folders[:1] in (['unintegrated'], ['bench']):
        folders = folders[1:]
    if not folders:
        return None
    top = folders[0]
    if top == 're_std':
        return '[re_std]'
    if top in ('ui', 'dawk'):
        return '[tools]'
    if top == 'parse':
        return '[parse]'
    if top == 'util':
        return '[utility]'
    if top == 'djinterp':
        folders = folders[1:]
    elif top not in ('c', 'cpp'):
        return None
    if not folders:
        return '[core]'
    if folders[0] == 'config':
        folders = folders[1:]
        if not folders or folders[0] not in ('c', 'cpp', 'env', 'tools'):
            return '[config]'
    if folders[0] == 'tools':
        return '[tools]'
    if folders[0] == 'env':
        return '[env]'
    if folders[0] not in ('c', 'cpp'):
        return None
    rest = folders[1:]
    below_modules = rest[:1] == ['modules']
    while rest and rest[0] in ('modules', 'core'):
        rest = rest[1:]
    if not rest:
        return '[core]'
    module = 'utility' if rest[0] == 'util' else rest[0]
    if below_modules:
        module = nested_module(rest)
    return '[%s]' % module


def check_banner(path, lines, report):
    """The banner's fixed template."""
    if not lines or lines[0] != RULE_OPEN:
        report('B', 1, 'the banner does not open with / and 79 *')
        return
    try:
        close = lines.index(RULE_CLOSE)
    except ValueError:
        report('B', 1, 'the banner does not close with 79 * and /')
        return

    banner = lines[:close + 1]
    title = TITLE.match(banner[1]) if len(banner) > 1 else None
    if not title:
        report('B', 2, 'the title line is not "* djinterp [tag] <file>"')
    elif title.group(2) != os.path.basename(path):
        report('B', 2, 'the title names %s' % title.group(2))
    elif len(banner[1]) != 80 and not (
            len(banner[1]) > 80 and
            banner[1] == '* djinterp %s %s' % (title.group(1),
                                               title.group(2))):
        # past 80 only where the tag and the name can't both fit, with one
        # space between them
        report('B', 2, 'the file name ends on character %d, not 80' %
               len(banner[1]))
    if title:
        tag, want = title.group(1), derive_tag(path)
        if want is not None and tag != want:
            report('B', 2, 'the tag is %s; the path derives %s' % (tag, want))

    fields = {}
    for number, line in enumerate(banner, 1):
        for name in ('path:', 'link(s):', 'author(s):'):
            if line.startswith('* ' + name):
                fields[name] = (number, line)
    for name in ('path:', 'link(s):', 'author(s):'):
        if name not in fields:
            report('B', 1, 'no %s field' % name)
            continue
        number, line = fields[name]
        if len(line) < 14 or line[13] == ' ' or line[12] != ' ':
            report('B', number, '%s value does not begin on character 14' %
                   name)
    if 'path:' in fields:
        number, line = fields['path:']
        if line[13:].strip() != '/' + path:
            report('B', number, 'the path is %s, not /%s' % (
                line[13:].strip(), path))
        first = check_requires(path, banner, number, report)
        if (first < 4 or banner[first - 2] != '*' or
                banner[first - 3] != '*'):
            report('B', first, 'two blank * lines do not precede the '
                   'fields')
    if 'author(s):' in fields:
        number, line = fields['author(s):']
        created = re.search(r'created: (\S+)$', line)
        if not created or len(line) != 80:
            report('B', number, 'created: does not end on character 80')
        elif not DATE.match(created.group(1)):
            report('B', number, 'created: %s is not YYYY.MM.DD' %
                   created.group(1))
        elif created.group(1) > TODAY:
            report('B', number, 'created: %s is later than today, %s' %
                   (created.group(1), TODAY))
        revised = banner[number] if number < len(banner) else ''
        match = re.match(r'^\* +revised: (\S+)$', revised)
        if not match or len(revised) != 80:
            report('B', number + 1, 'revised: does not end on character 80 '
                   'beneath created:')
        elif not DATE.match(match.group(1)):
            report('B', number + 1, 'revised: %s is not YYYY.MM.DD' %
                   match.group(1))
        elif match.group(1) > TODAY:
            report('B', number + 1, 'revised: %s is later than today, %s' %
                   (match.group(1), TODAY))


LEVEL = r'(?:C(?:99|11|17|23)|C\+\+(?:98|11|14|17|20|23|26))'
LEVEL_RANGE = re.compile(r'^(' + LEVEL + r')(?: {1,3}<--> (' + LEVEL +
                         r'))?(, or)?$')
C_LEVELS = ['C99', 'C11', 'C17', 'C23']
CPP_LEVELS = ['C++98', 'C++11', 'C++14', 'C++17', 'C++20', 'C++23', 'C++26']


def check_requires(path, banner, path_number, report):
    """The requires: field (ruled 2026.12.20), on the line or two above
    path:: the C levels first, then the C++ ones after ", or", each a level
    or "low <--> high", values on character 14. Returns the number of the
    fields' first line."""
    above = banner[path_number - 2] if path_number >= 2 else ''
    two = banner[path_number - 3] if path_number >= 3 else ''
    if above.startswith('* requires:'):
        values = [(path_number - 1, above)]
    elif two.startswith('* requires:') and re.match(r'^\* {12}\S', above):
        values = [(path_number - 2, two), (path_number - 1, above)]
    else:
        report('B', path_number, 'no requires: field above path:')
        return path_number
    langs = []
    for k, (number, line) in enumerate(values):
        if len(line) < 14 or line[13] == ' ' or line[12] != ' ':
            report('B', number, 'requires: value does not begin on '
                   'character 14')
            continue
        match = LEVEL_RANGE.match(line[13:])
        if not match:
            report('B', number, 'requires: %s is not a level or "low <--> '
                   'high"' % line[13:])
            continue
        low, high, more = match.groups()
        order = C_LEVELS if low in C_LEVELS else CPP_LEVELS
        if high and (high not in order or
                     order.index(high) <= order.index(low)):
            report('B', number, 'requires: %s <--> %s is not a rising '
                   'range of one language' % (low, high))
        if bool(more) != (k + 1 < len(values)):
            report('B', number, 'requires: ", or" ends every line but the '
                   'last')
        langs.append('c' if order is C_LEVELS else 'cpp')
    if langs == ['cpp', 'c']:
        report('B', values[0][0], 'requires: names C before C++')
    if path.endswith('.c') and 'cpp' in langs:
        report('B', values[0][0], 'requires: a C source names C++ levels')
    if path.endswith(('.cpp', '.hpp')) and 'c' in langs:
        report('B', values[0][0], 'requires: a C++ file names C levels')
    return values[0][0]


def check_sections(lines, report):
    """A header's banner: HOW TO USE, OPTIONS and CONFIGURATION, each over
    its row of dashes, in that order."""
    if not lines or lines[0] != RULE_OPEN or RULE_CLOSE not in lines:
        return
    banner = lines[:lines.index(RULE_CLOSE)]
    found = []
    for number in range(len(banner) - 1):
        heading = banner[number][2:] if banner[number].startswith('* ') \
            else ''
        if (heading in SECTIONS and
                banner[number + 1] == '* ' + '-' * len(heading)):
            found.append(heading)
    if found != list(SECTIONS):
        missing = [name for name in SECTIONS if name not in found]
        report('H', 1, 'the banner lacks %s' % ', '.join(missing)
               if missing else 'the banner\'s sections are out of order')


def check_none(lines, report):
    """A banner's OPTIONS and CONFIGURATION: one that says None opens with
    its sentence, NONE_LEAD's, and anything more follows it."""
    if not lines or lines[0] != RULE_OPEN or RULE_CLOSE not in lines:
        return
    close = lines.index(RULE_CLOSE)
    for number in range(close - 1):
        heading = lines[number][2:] if lines[number].startswith('* ') else ''
        if (heading not in NONE_LEAD or
                lines[number + 1] != '* ' + '-' * len(heading)):
            continue
        body = []
        for line in lines[number + 2:close]:
            if line == '*' or line.startswith('* path:'):
                break
            body.append(line[1:].strip())
        text = ' '.join(body)
        lead = NONE_LEAD[heading]
        if (text.startswith('None') and
                not (text == lead or text.startswith(lead + ' '))):
            report('N', number + 3,
                   '%s says None but does not open with "%s"' % (heading,
                                                                lead))


def check_guard(path, lines, report):
    """A header's guard: present, derived, defined to 1, closed by name."""
    want = derive_guard(path)
    if want is None:
        return
    found = None
    for number, line in enumerate(lines, 1):
        match = GUARD.match(line)
        if match:
            found = (number, match.group(1))
            break
        if line.startswith('#') and not line.startswith('#ifndef'):
            break
    if not found:
        report('G', 1, 'no include guard (want %s)' % want)
        return
    number, guard = found
    full = path_guard(path)
    if guard == full and full != want:
        report('M', number, 'the guard is %s; ruling #71 merges it to %s' % (
            guard, want))
    elif guard != want:
        report('G', number, 'the guard is %s; its path derives %s' % (
            guard, want))
    following = lines[number] if number < len(lines) else ''
    if not re.match(r'^\s*#\s*define\s+%s\s+1\s*$' % re.escape(guard),
                    following):
        report('G', number + 1, 'the guard is not defined to 1 on the next '
               'line')
    closing = [n for n, line in enumerate(lines, 1) if line.strip()]
    last = lines[closing[-1] - 1] if closing else ''
    if not re.match(r'^\s*#\s*endif\s+//\s*%s\s*$' % re.escape(guard), last):
        report('G', closing[-1] if closing else 1,
               'the last line is not "#endif  // %s"' % guard)


def check_variadic(lines, report):
    """A header's variadic macros: each defined between env's pair."""
    quiet = False
    number = 0
    while number < len(lines):
        start = number + 1
        line = lines[number]
        while line.endswith('\\') and number + 1 < len(lines):
            number += 1
            line = line[:-1] + ' ' + lines[number]
        number += 1
        stripped = line.strip()
        if stripped == QUIET_BEGIN:
            quiet = True
        elif stripped == QUIET_END:
            quiet = False
        else:
            match = MACRO.match(line)
            if match and '...' in match.group(2) and not quiet:
                report('V', start, '%s is variadic, outside %s and %s' % (
                    match.group(1), QUIET_BEGIN, QUIET_END))


def check_includes(path, lines, report):
    """Include comments, and the framework root's own summary."""
    stem = os.path.splitext(os.path.basename(path))[0]
    for number, line in enumerate(lines, 1):
        match = INCLUDE.match(line)
        if not match:
            continue
        target, rest = match.group(2), match.group(3)
        comment = rest.strip()
        if not comment.startswith('//'):
            report('C', number, 'no comment on #include %s' % target)
            continue
        name = os.path.basename(target)
        if name in ('djinterp.h', 'djinterp.hpp'):
            own = (os.path.splitext(name)[0] == stem and
                   path.endswith(('.c', '.cpp')))
            want = '// corresponding header' if own else '// framework root'
            if comment != want:
                report('R', number, 'the include of %s says "%s", not "%s"' % (
                    name, comment, want))


def is_test(path):
    """Whether a path is a test: a file under tests/, or a runner under
    build/cmake/config/testing/. A test's functions have no length limit
    (ruled 2026.11.11)."""
    return (path.startswith('tests/') or
            path.startswith('build/cmake/config/testing/'))


def is_test_data(path):
    """Whether a path is in a data folder under tests/: a test's input, such
    as a lexer's corpus, keeps its language's extension but is not code."""
    return path.startswith('tests/') and '/data/' in path


CONSTANT_DATA = '// constant data: exempt from the 100-line limit'


def is_constant_data(body):
    """Whether a function body holds only constant data: each statement at
    its top level is a static or const declaration or a return.
    Preprocessor lines, comments, strings and characters are left out."""
    text = '\n'.join(line for line in body
                     if not line.lstrip().startswith('#'))
    text = re.sub(r'/\*.*?\*/', ' ', text, flags=re.S)
    text = re.sub(r'//[^\n]*', ' ', text)
    text = re.sub(r'"(\\.|[^"\\\n])*"', '""', text)
    text = re.sub(r"'(\\.|[^'\\\n])*'", "''", text)
    statements, depth, current = [], 0, []
    for character in text:
        if character in '{(':
            depth += 1
        elif character in '})':
            depth -= 1
        if character == ';' and depth == 0:
            statements.append(''.join(current).strip())
            current = []
        else:
            current.append(character)
    if ''.join(current).strip():
        return False
    return bool(statements) and all(
        re.match(r'(static|const|return)\b', statement)
        for statement in statements)


def check_functions(lines, report):
    """Function bodies over 100 lines: a { alone at the start of a line to a
    } alone at the start of one, where the { does not open a namespace, a
    type or an extern block."""
    start = None
    for number, line in enumerate(lines, 1):
        if line == '{' and start is None:
            before = ''
            for back in range(number - 2, -1, -1):
                if lines[back].strip():
                    before = lines[back]
                    break
            if not OPENER.match(before):
                start = number
        elif start is not None and re.match(r'^\}\s*(//.*)?$', line):
            length = number - start - 1
            if length > 100:
                body = lines[start:number - 1]
                marked = [entry.strip() for entry in body if entry.strip()]
                if marked and marked[0] == CONSTANT_DATA:
                    if not is_constant_data(body):
                        report('F', start, 'a function body of %d lines, '
                               'marked as constant data but with other '
                               'statements' % length)
                else:
                    report('F', start, 'a function body of %d lines' % length)
            start = None
        elif start is not None and line.startswith('};'):
            start = None


TABLE_DEFINE = re.compile(r'^\s*#\s*define\s+\w+\(\s*(\w+)\s*[,)]')


def table_rows(lines):
    """The numbers of the lines that are rows of an X-macro's table: in a
    #define whose first parameter is X, each continued line that calls X,
    and the #define's own line, which the rows' backslashes pad.
    """
    rows = set()
    index = 0
    while index < len(lines):
        match = TABLE_DEFINE.match(lines[index])
        if not match or not lines[index].rstrip().endswith('\\'):
            index += 1
            continue
        call = re.compile(r'^\s*' + re.escape(match.group(1)) + r'\s*\(')
        define = index + 1
        index += 1
        while index < len(lines):
            if call.match(lines[index]):
                rows.add(index + 1)
                rows.add(define)
            if not lines[index].rstrip().endswith('\\'):
                break
            index += 1
        index += 1
    return rows


def load_toc_symbols():
    """scripts/ci/toc_symbols.py, loaded by path as blank_lines.py is."""
    here = os.path.dirname(os.path.abspath(__file__))
    spec = importlib.util.spec_from_file_location(
        'toc_symbols', os.path.join(here, 'toc_symbols.py'))
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    return module


def check_toc(lines, report):
    """Q: one symbol a line in a table of contents."""
    if not any(line.strip() == 'TABLE OF CONTENTS' for line in lines[:120]):
        return
    _, count, found = TOC_SYMBOLS.fix('\n'.join(lines))
    for number, entry in found:
        report('Q', number, 'the entry names more than one symbol: %s' %
               entry[:60])


XMACRO_DEFINE = re.compile(r'^\s*#\s*define\s+(\w+)\(([^)]*)\)\s*\\\s*$')


def check_xmacros(lines, report):
    """Y: an x-macro's brief takes the category x-macro and shows its
    row."""
    for index, line in enumerate(lines):
        match = XMACRO_DEFINE.match(line)
        if not match:
            continue
        params = [p.strip() for p in match.group(2).split(',') if p.strip()]
        rows = 0
        caller = None
        follow = index + 1
        while follow < len(lines):
            row = re.match(r'^\s+(\w+)\s*\(', lines[follow])
            if not row or row.group(1) not in params:
                break
            caller = caller or row.group(1)
            rows += 1
            if not lines[follow].rstrip().endswith('\\'):
                break
            follow += 1
        if rows < 2:
            continue
        back = index - 1
        while back >= 0 and lines[back].startswith('//'):
            back -= 1
        comment = lines[back + 1:index]
        brief = next((c for c in comment if re.match(r'^//\s{3}[\w -]+:', c)),
                     None)
        if brief is None:
            continue
        if not re.match(r'^//\s{3}x-macros?:', brief):
            report('Y', index + 1, '%s is an x-macro; its brief says %s' %
                   (match.group(1), brief[5:].split(':')[0]))
        elif not re.search(re.escape(caller) + r'\(', ' '.join(comment)):
            report('Y', index + 1, "%s's brief does not show its row, %s(...)"
                   % (match.group(1), caller))


OPTIONS_TYPE = re.compile(r'^(?:typedef\s+)?(?:struct|class)\s+'
                          r'(dj_\w*_options(?:_(?:flt|dbl|ldbl))?|D\w*Options)'
                          r'\s*(?:\{|$|:|final)')


def check_options_type(path, lines, report):
    """P: an options type defined in a header that is not its options
    file."""
    if not path.startswith('inc/') or 'option' in os.path.basename(path):
        return
    for number, line in enumerate(lines, 1):
        match = OPTIONS_TYPE.match(line)
        if match and not match.group(1).startswith('dj_option'):
            following = lines[number] if number < len(lines) else ''
            if line.rstrip().endswith('{') or following.strip() == '{' or \
                    ':' in line or 'final' in line:
                report('P', number, '%s belongs in an options file' %
                       match.group(1))


def check_banner_lists(lines, report):
    """L: at most five knobs and five options in a banner's sections."""
    if not lines or lines[0] != RULE_OPEN or RULE_CLOSE not in lines:
        return
    banner = lines[:lines.index(RULE_CLOSE)]
    for name, pattern in (('CONFIGURATION',
                           r'\bD_CFG_\w+|\bRE_STD_CFG_\w+'),
                          ('OPTIONS', r'(?<![\w-])--[a-z][\w-]*')):
        if '* ' + name not in banner:
            continue
        start = banner.index('* ' + name)
        text = []
        for line in banner[start + 2:]:
            if re.match(r'^\* [A-Z][A-Z ]+$', line) or \
                    line.startswith(('* requires:', '* path:')):
                break
            text.append(line)
        names = set(re.findall(pattern, ' '.join(text)))
        if len(names) > 5:
            report('L', start + 1, '%s names %d; past five, name the family '
                   'and where it lives' % (name, len(names)))


def load_blank_lines():
    """scripts/ci/blank_lines.py, loaded by path: under python -I a script's
    own folder is not on the import path."""
    here = os.path.dirname(os.path.abspath(__file__))
    spec = importlib.util.spec_from_file_location(
        'blank_lines', os.path.join(here, 'blank_lines.py'))
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    return module


BLANK_LINES = load_blank_lines()
TOC_SYMBOLS = load_toc_symbols()


def load_bool_operators():
    """scripts/ci/bool_operators.py, loaded by path as blank_lines.py is."""
    here = os.path.dirname(os.path.abspath(__file__))
    spec = importlib.util.spec_from_file_location(
        'bool_operators', os.path.join(here, 'bool_operators.py'))
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    return module


BOOL_OPERATORS = load_bool_operators()


def check_empty_lines(path, lines, report):
    """E: where blank_lines.py would change the file, the first line it
    would change."""
    if BLANK_LINES.is_data(path) or not path.startswith(
            ('inc/', 'src/', 'tests/', 'build/cmake/config/testing/')):
        return
    text = '\n'.join(lines) + '\n'
    fixed, changed = BLANK_LINES.fix(text)
    if not changed:
        return
    new = fixed.split('\n')
    number = next((i for i, (a, b) in enumerate(zip(lines, new), 1)
                   if a != b), min(len(lines), len(new)))
    report('E', number, '%d runs of empty lines the guides do not allow' %
           changed)


def check_operators(path, lines, report):
    """O: where bool_operators.py would change the file, the first line it
    would change; K: each group it would leave for a hand."""
    if BOOL_OPERATORS.is_data(path) or not path.startswith(
            ('inc/', 'src/', 'tests/', 'build/cmake/config/testing/')):
        return
    text = '\n'.join(lines)
    fixed, changed, left = BOOL_OPERATORS.align(text)
    for number, why in left:
        report('K', number, 'a boolean group left for a hand: %s' % why)
    if fixed == text:
        return
    new = fixed.split('\n')
    number = next((i for i, (a, b) in enumerate(zip(lines, new), 1)
                   if a != b), min(len(lines), len(new)))
    report('O', number, '%d lines of boolean operators the guides do not '
           'allow' % changed)


def check_file(path):
    """Every check over one file: {code: [(line, message), ...]}."""
    found = collections.defaultdict(list)

    def report(code, number, message):
        found[code].append((number, message))

    with open(os.path.join(TREE, path), 'rb') as handle:
        data = handle.read()
    if data.startswith(b'\xef\xbb\xbf'):
        report('U', 1, 'a byte-order mark')
        data = data[3:]
    try:
        text = data.decode('utf-8')
    except UnicodeDecodeError as error:
        report('U', data[:error.start].count(b'\n') + 1, 'not valid UTF-8')
        text = data.decode('utf-8', 'replace')
    lines = text.replace('\r\n', '\n').split('\n')
    if lines and lines[-1] == '':
        lines.pop()
    head = '\n'.join(lines[:14])
    if GENERATED.search(head):
        return None

    rows = table_rows(lines)
    for number, line in enumerate(lines, 1):
        if '\t' in line:
            report('T', number, 'a tab')
        if line != line.rstrip():
            report('S', number, 'trailing whitespace')
        if len(line) > 80 and number not in rows:
            report('W', number, '%d characters' % len(line))
        for character in line:
            if (ord(character) > 0x7f and
                    unicodedata.east_asian_width(character) in ('W', 'F')):
                report('X', number, 'U+%04X is two columns wide' %
                       ord(character))
                break
    check_banner(path, lines, report)
    check_none(lines, report)
    check_banner_lists(lines, report)
    check_toc(lines, report)
    check_xmacros(lines, report)
    if path.endswith(('.h', '.hpp')):
        check_options_type(path, lines, report)
    if path.endswith(BLANK_LINES.EXTENSIONS):
        check_empty_lines(path, lines, report)
    if path.endswith(BOOL_OPERATORS.EXTENSIONS):
        check_operators(path, lines, report)
    if path.endswith(('.h', '.hpp')):
        check_guard(path, lines, report)
        # the library's headers: a test's header is built at C++11 and
        # later only, where a variadic macro is standard
        if path.startswith('inc/'):
            check_variadic(lines, report)
            check_sections(lines, report)
    check_includes(path, lines, report)
    if not is_test(path):
        check_functions(lines, report)
    return found


def collect(paths, changed):
    """The files to check."""
    if changed:
        result = subprocess.run(['git', 'diff', '--name-only', '--relative',
                                 changed, '--', '.'], cwd=TREE,
                                stdout=subprocess.PIPE,
                                stderr=subprocess.PIPE,
                                universal_newlines=True)
        if result.returncode != 0:
            sys.exit('check_style.py: git diff %s: %s' % (
                changed, result.stderr.strip()))
        names = result.stdout.splitlines()
        result = subprocess.run(['git', 'ls-files', '--others',
                                 '--exclude-standard', '--', '.'], cwd=TREE,
                                stdout=subprocess.PIPE,
                                stderr=subprocess.PIPE,
                                universal_newlines=True)
        names += result.stdout.splitlines()
        return sorted(set(name for name in names
                          if name.endswith(EXTENSIONS) and
                          not is_test_data(name) and
                          os.path.isfile(os.path.join(TREE, name))))
    files = []
    for item in paths or ROOTS:
        full = os.path.join(TREE, item)
        if os.path.isfile(full):
            if full.endswith(EXTENSIONS):
                files.append(rel(full))
            continue
        for directory, names, entries in os.walk(full):
            names.sort()
            if is_test_data(rel(directory) + '/'):
                continue
            for entry in sorted(entries):
                if entry.endswith(EXTENSIONS):
                    files.append(rel(os.path.join(directory, entry)))
    return files


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument('paths', nargs='*')
    parser.add_argument('--changed')
    parser.add_argument('--known')
    parser.add_argument('--write-known')
    parser.add_argument('--show', type=int, default=3)
    parser.add_argument('--warnings', action='store_true')
    parser.add_argument('--tree')
    parser.add_argument('--today')
    options = parser.parse_args()

    global TREE, TODAY
    if options.tree:
        TREE = os.path.abspath(options.tree)
    if options.today:
        if not DATE.match(options.today):
            print('check_style: --today %s is not YYYY.MM.DD' % options.today)
            return 2
        TODAY = options.today

    files = collect(options.paths, options.changed)
    counts = {}
    details = {}
    generated = 0
    for path in files:
        found = check_file(path)
        if found is None:
            generated += 1
            continue
        for code, items in found.items():
            counts[(path, code)] = len(items)
            details[(path, code)] = items

    known = {}
    if options.known:
        with open(options.known, encoding='utf-8') as handle:
            for line in handle:
                fields = line.rstrip('\r\n').split('\t')
                if len(fields) == 3 and not fields[0].startswith('#'):
                    known[(fields[0], fields[1])] = int(fields[2])

    totals = collections.Counter()
    for (path, code), count in counts.items():
        totals[code] += count
    print('djinterp style: %d files (%d generated, left out)' % (
        len(files), generated))
    print('  ' + '   '.join('%s %d' % (code, totals[code])
                            for code in ERRORS + WARNINGS))

    failed = 0
    checked = set(files)
    for (path, code), count in sorted(counts.items()):
        allowed = known.get((path, code), 0) if options.known else 0
        if count <= allowed:
            continue
        if code in ERRORS:
            failed += 1
            tag = 'FAIL'
        elif options.warnings or (options.known and code in TRACKED):
            tag = 'warn'
        else:
            continue
        print('%s %s %s: %d%s' % (tag, path, code, count,
                                  (' (the punch list has %d)' % allowed)
                                  if allowed else ''))
        listed = details[(path, code)]
        shown = listed if options.show <= 0 else listed[:options.show]
        for number, message in shown:
            print('       %d: %s' % (number, message))
        if len(listed) > len(shown):
            print('       and %d more (--show 0 lists them all)' % (
                len(listed) - len(shown)))
    if options.known:
        for (path, code), allowed in sorted(known.items()):
            if path in checked and counts.get((path, code), 0) < allowed:
                print('FIXED %s %s: %d, the punch list has %d; lower it' % (
                    path, code, counts.get((path, code), 0), allowed))
    print('check_style: %d files with an error count%s' % (
        failed, ' above the punch list' if options.known else ''))

    if options.write_known:
        with open(options.write_known, 'w', encoding='utf-8',
                  newline='\n') as handle:
            handle.write('# djinterp style punch list: file<TAB>code<TAB>'
                         'count, written by scripts/ci/check_style.py '
                         '--write-known\n')
            # errors, and the warnings the list tracks; another warning
            # fails nothing and is tracked by nothing, so it needs no line
            for (path, code), count in sorted(counts.items()):
                if code in ERRORS or code in TRACKED:
                    handle.write('%s\t%s\t%d\n' % (path, code, count))
    return 1 if failed else 0


if __name__ == '__main__':
    sys.exit(main())
