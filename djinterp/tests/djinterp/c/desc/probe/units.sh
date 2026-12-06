#!/bin/sh
# units.sh ROOT [stack] [lr] | ROOT own: the C units a program that uses desc
# compiles, one path a line, from the djinterp tree at ROOT: desc's own, named
# one by one (its folder may hold units that are not desc's), then the
# djinterp units they use (the symbol table, the arena and the memory it
# draws on, the UTF-8 decoder and encoder). With "stack", the stack
# machine's as well: min_stack, its desc binding and its node. With "lr",
# desc's frontend to parsegen (desc_lr.c, desc_lr.h) and the units of parse
# and parsegen it uses: grammars, lowering, LR tables and counterexamples,
# and the pool, sink and sets they stand on. With "own", only the units desc's
# tree holds: its own, its frontend, and the stack binding's. Every build of
# desc outside CMake takes its list from here; the CMake lists under
# build/cmake/config/testing/djinterp/{c,cpp}/desc name the same units.
R=${1:?usage: units.sh ROOT [stack] [lr] | ROOT own}
shift
STACK=0
LR=0
OWN=0
for a in "$@"; do
    case $a in
        stack) STACK=1 ;;
        lr)    LR=1 ;;
        own)   OWN=1 ;;
        *)     echo "usage: units.sh ROOT [stack] [lr] | ROOT own" >&2
               exit 2 ;;
    esac
done
C="$R/src/djinterp/c"
for u in desc_session.c desc_en.c desc_en_data.c desc_grammar.c \
         desc_lexicon.c desc_read.c desc_rules.c desc_say.c \
         desc_term.c desc_text.c desc_ties.c; do
    echo "$C/desc/$u"
done
if [ $OWN = 1 ] || [ $LR = 1 ]; then
    echo "$C/desc/desc_lr.c"
fi
if [ $OWN = 1 ]; then
    for u in min_stack_desc.c min_stack_desc_data.c; do
        echo "$C/container/stack/$u"
    done
    exit 0
fi
for u in text/text_intern.c \
         memory/arena.c memory/mem_source.c memory/mem_common.c \
         text/symbol/emoji/emoji.c; do
    echo "$C/$u"
done
echo "$R/src/djinterp/modules/parse/c/source/source_reader.c"
if [ $STACK = 1 ]; then
    echo "$C/container/stack/min_stack.c"
    echo "$C/container/stack/min_stack_desc.c"
    echo "$C/container/stack/min_stack_desc_data.c"
    echo "$C/container/node/linked_node.c"
fi
if [ $LR = 1 ]; then
    for u in charset diagnostic pool storage; do
        echo "$R/src/djinterp/modules/parse/c/$u.c"
    done
    for u in compose grammar identity lower lr_automaton lr_example \
             lr_grammar lr_ielr lr_io lr_tables termset; do
        echo "$R/src/djinterp/modules/parsegen/c/$u.c"
    done
fi
