#!/bin/sh
# units.sh ROOT [stack] [elicit] [sheet] [files] [lr] | ROOT own: the C units a
# program that uses desc compiles, one path a line, from the djinterp tree
# at ROOT: desc's own, named one by one (its folder may hold units that are
# not desc's), then the djinterp
# units they use (the symbol table, the arena and the memory it draws on, the
# UTF-8 decoder and encoder, and text's codec with the sinks it writes
# through, which emoji, the source reader and filesys call), and the units
# of parse and parsegen that step 5's parser (desc_glr.c), desc's frontend
# to parsegen (desc_lr.c) and its sums
# (desc_calc.c) use: grammars, lowering, LR tables and counterexamples, the
# generalized parser, its forest and k-best, parse's expression core (its
# parser, signatures and terms), the pool, sink and sets they stand on, and
# ABNF, its checker, reader and analysis, which the readers of packs
# (desc_pack.c) are made with.
# With "stack", the stack machine's as well: min_stack, its desc binding and
# its node. With "elicit", the word form (desc_elicit.c) and English's and
# French's questions (desc_en_elicit_data.c, desc_fr_elicit_data.c; DS127
# A), which a program that never asks about a word does not link. With
# "sheet", dawk's style sheet told in sentences (dss_desc.c, dss_desc_data.c;
# DS100 A), which needs none of dawk. With "files", the units of the tree's portable forms a probe that reads or
# writes a file calls (DS81 A): string_fn's bounded copies and the memory
# they use, and filesys's stream opener, with dio's fault hook it asks,
# which needs POSIX's fdopen: build
# them with -D_XOPEN_SOURCE=700, as djinterp's own
# scripts build filesys. "lr" is taken and says nothing more: the frontend is in
# every list, as the parser is, which reads every session (DS8 A). With
# "own", only the units desc's tree holds: its own, the word form's, its
# parser and frontend, and the stack's and the sheet's bindings. Every build of desc outside CMake takes its list from here; the
# CMake lists under build/cmake/config/testing/djinterp/{c,cpp}/desc name the
# same units.
R=${1:?usage: units.sh ROOT [stack] [elicit] [sheet] [files] [lr] | ROOT own}
shift
STACK=0
ELICIT=0
SHEET=0
FILES=0
OWN=0
for a in "$@"; do
    case $a in
        stack)  STACK=1 ;;
        elicit) ELICIT=1 ;;
        sheet)  SHEET=1 ;;
        files)  FILES=1 ;;
        lr)     ;;
        own)    OWN=1 ;;
        *)      echo "usage: units.sh ROOT [stack] [elicit] [sheet]" \
                     "[files] [lr] | ROOT own" >&2
                exit 2 ;;
    esac
done
C="$R/src/djinterp/c"
for u in desc_session.c desc_clarify.c desc_en.c desc_en_data.c \
         desc_fr.c desc_fr_data.c \
         desc_grammar.c desc_lexicon.c desc_read.c desc_rules.c desc_say.c \
         desc_term.c desc_text.c desc_ties.c desc_glr.c desc_lr.c \
         desc_calc.c desc_pack.c desc_specs_data.c desc_frames.c \
         desc_logic.c desc_logic_form.c desc_logic_say.c \
         desc_object.c; do
    echo "$C/desc/$u"
done
if [ $OWN = 1 ] || [ $ELICIT = 1 ]; then
    for u in desc_elicit.c desc_en_elicit_data.c desc_fr_elicit_data.c; do
        echo "$C/desc/$u"
    done
fi
if [ $OWN = 1 ] || [ $SHEET = 1 ]; then
    for u in dss_desc.c dss_desc_data.c; do
        echo "$R/src/djinterp/tools/dawk/$u"
    done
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
echo "$C/text/unicode/utf.c"
echo "$C/util/sink_common.c"
if [ $STACK = 1 ]; then
    echo "$C/container/stack/min_stack.c"
    echo "$C/container/stack/min_stack_desc.c"
    echo "$C/container/stack/min_stack_desc_data.c"
    echo "$C/container/node/linked_node.c"
fi
for u in charset diagnostic pool storage expr/parse expr/signature \
         expr/term; do
    echo "$R/src/djinterp/modules/parse/c/$u.c"
done
for u in compose grammar identity lower lr_automaton lr_example \
         lr_grammar lr_ielr lr_io lr_tables termset glr forest kbest \
         abnf abnf_check abnf_reader abnf_utf8 analysis; do
    echo "$R/src/djinterp/modules/parsegen/c/$u.c"
done
if [ $FILES = 1 ]; then
    for u in string_fn.c memory/dmemory.c filesys/file_open.c \
             filesys/file_common.c dio.c; do
        echo "$C/$u"
    done
fi
