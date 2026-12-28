#!/usr/bin/env python3
#*******************************************************************************
# djinterp [ci]                                               check_umbrellas.py
#
# Each of re_std's umbrella headers brings in its whole folder. A header that
# stands for a module, <optional>'s or <functional>'s, promises everything the
# module has; one added later and not named there is missing from it without a
# word, until a program that includes the umbrella does not compile.
#   An umbrella is a header without an extension, or one of the few with one
# that say so (NAMED). It passes when every header of its folder is among what
# it includes, itself or through another; and those of other folders that have
# what std has in this header too (ELSEWHERE).
#   What an umbrella leaves out on purpose is listed here with why (LEFT_OUT).
#
#   usage:   python3 scripts/ci/check_umbrellas.py [--tree DIR]
#   options: --tree DIR   the tree (default: the one this script is in)
#   exit:    0 when every umbrella covers its folder; 1 when one does not
#
#
# path:      /scripts/ci/check_umbrellas.py
# link(s):   TBA
# author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.22
#                                                            revised: 2026.12.27
#*******************************************************************************
import argparse
import os
import re
import sys

INCLUDE = re.compile(r'^\s*#\s*include\s+"([^"]+)"', re.M)

# the umbrellas that have an extension
NAMED = {
    'functional':  'functional.hpp',
    'memory':      'memory.hpp',
    'numeric':     'numeric.hpp',
    'type_traits': 'type_traits.hpp',
    'utility':     'utility.hpp',
}

# what an umbrella does not bring in, by folder; the headers that only one of
# these brings in are left out with it
LEFT_OUT = {
    # << and parse, which ask a stream's locale and bring <locale> in; and the
    # time zones, which bring <string> and the reading of files
    'chrono':  {'chrono_ostream.hpp', 'chrono_parse.hpp',
                'time_zones.hpp'},
    # the workings of <=> below the names std has
    'compare': {'synth_three_way.hpp'},
    # the overloads that take a std::locale: it brings <locale> in, so it is
    # asked for
    'format':  {'format_locale.hpp'},
    # what the containers ask of an allocator and do with their elements, and
    # what the container adaptors share, which is theirs to include; a pointer
    # for several threads, <chrono>'s and <memory_resource>'s; and an older name
    # of what iterator_traits says
    'memory':  {'atomic_pointer.hpp', 'container_adaptor.hpp', 'container_elements.hpp',
                'container_handle.hpp', 'container_memory.hpp',
                'container_nodes.hpp', 'container_ordered.hpp',
                'container_pairs.hpp', 'container_tree.hpp',
                'iter_value.hpp'},
    # the iterator of the containers whose elements are in one piece, which is
    # theirs to include
    'iterator': {'pointer_iterator.hpp'},
    # those that take a std::ostream, which bring <locale> in too
    'print':   {'print_ostream.hpp'},
    # older paths of what is <iterator>'s, or in a header of another name: they
    # forward to it
    'ranges':  {'basic_const_iterator.hpp', 'iter_move.hpp',
                'range_common_reference.hpp', 'unreachable_sentinel_t.hpp'},
    # older paths of what says that span is a view, which ranges knows by itself
    'span':    {'span_range_opt_in.hpp', 'span_range_traits.hpp'},
    # what the holders of a value or an error ask of a type: theirs to include
    'type_traits': {'binds_temporary.hpp', 'converts_from_any.hpp'},
    # an older path of intcmp.hpp, which it forwards to; and what those holders
    # are made of, or the algorithms move with
    'utility': {'as_bool.hpp', 'cmp.hpp', 'made_by_call.hpp', 'moved.hpp',
                'special_members.hpp'},
}

# what std has in a header, and re_std in the folder of another one
ELSEWHERE = {
    'functional':  {'compare/compare_three_way.hpp'},
    'type_traits': {'functional/unwrap_ref_decay.hpp',
                    'functional/unwrap_reference.hpp'},
    'utility':     {'optional/in_place.hpp', 'tuple/ignore.hpp',
                    'tuple/pair_get.hpp', 'tuple/pair_tuple_element.hpp',
                    'tuple/pair_tuple_size.hpp', 'variant/monostate.hpp'},
}

# std's headers that bring begin, end, size and the rest of their family, as
# <iterator> does; a folder that is not here yet is not asked
RANGE_ACCESS = {'array', 'deque', 'flat_map', 'flat_set', 'forward_list',
                'inplace_vector', 'list', 'map', 'regex', 'set', 'span',
                'string', 'string_view', 'unordered_map', 'unordered_set',
                'valarray', 'vector'}


def closure(path, seen):
    """Every header `path` includes by name, itself among them."""
    path = os.path.normpath(path)
    if path in seen or not os.path.isfile(path):
        return seen
    seen.add(path)
    with open(path, encoding='utf-8') as file:
        text = file.read()
    for name in INCLUDE.findall(text):
        closure(os.path.join(os.path.dirname(path), name), seen)
    return seen


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--tree', default=os.path.join(
        os.path.dirname(os.path.abspath(__file__)), '..', '..'))
    root = os.path.join(parser.parse_args().tree, 'inc', 're_std', 'cpp')

    umbrellas = 0
    missing = 0
    for folder in sorted(os.listdir(root)):
        where = os.path.join(root, folder)
        if not os.path.isdir(where):
            continue
        headers = [name for name in os.listdir(where)
                   if name.endswith('.hpp')]
        tops = [name for name in sorted(os.listdir(where)) if '.' not in name]
        if folder in NAMED:
            tops.append(NAMED[folder])
        aside = set()
        for name in LEFT_OUT.get(folder, ()):
            closure(os.path.join(where, name), aside)
        for top in tops:
            umbrellas += 1
            covered = aside | closure(os.path.join(where, top), set())
            wanted = [name for name in sorted(headers) if name != top]
            wanted += [os.path.join('..', name)
                       for name in sorted(ELSEWHERE.get(folder, ()))]
            if folder in RANGE_ACCESS:
                wanted.append(os.path.join('..', 'iterator',
                                           'range_access.hpp'))
            for name in wanted:
                if os.path.normpath(os.path.join(where, name)) not in covered:
                    missing += 1
                    print('FAIL inc/re_std/cpp/%s/%s: %s is not in it'
                          % (folder, top, name))

    print('check_umbrellas: %d umbrellas, %d headers missing'
          % (umbrellas, missing))
    return 1 if missing or not umbrellas else 0


if __name__ == '__main__':
    sys.exit(main())
