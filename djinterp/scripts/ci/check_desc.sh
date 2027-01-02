#!/bin/sh
# check_desc.sh DJINTERP [WORK] [PROTOTYPE]: every gate desc is held to,
# on a fresh copy of a djinterp checkout with desc's tree (the tree this
# script is in) laid over it; one line per gate. With PROTOTYPE, the folder
# that holds the prototype's baseline/ and oracle/, it also checks that the
# engine reads as prototype B did, but for the changes meant.
D=${1:?usage: check_desc.sh DJINTERP [WORK] [PROTOTYPE]}
W=${2:-/tmp/desc-gates}
X=${3:-}
[ -n "$X" ] && X=$(cd "$X" && pwd)
P=$(cd "$(dirname "$0")/../.." && pwd)
H="$P/tests/djinterp/c/desc/probe"
E="$P/tests/djinterp/c/desc/example"
rm -rf "$W" && mkdir -p "$W/new" "$W/old" "$W/out"
cp -a "$D/." "$W/new/" && cp -a "$P/." "$W/new/"
[ -n "$X" ] && cp -a "$D/." "$W/old/" && cp -a "$X/baseline/." "$W/old/"
N="$W/new"
cd "$W/out"
say() { printf '%-28s %s\n' "$1" "$2"; }
# the last line a command prints, and FAIL with its status when it exits
# otherwise than 0, so that no gate passes on its last line alone
last() { "$@" > "$W/last.txt" 2>&1; s=$?; tail -1 "$W/last.txt";
         [ $s -eq 0 ] || printf ' FAIL (exit %s)' "$s"; }
# a suite's count of checks, " checks: N (0 failed)", or " no count" when it
# printed none, and FAIL with its status when it exits otherwise than 0: a
# suite that stops (a sanitizer's report) fails its gate
checks() { "$@" > "$W/checks.txt" 2>&1; s=$?;
           c=$(grep checks: "$W/checks.txt" | tr -s ' ');
           printf '%s' "${c:- no count}";
           [ $s -eq 0 ] || printf ' FAIL (exit %s)' "$s"; }

# desc's generator, desc_gen (DS52 A), built here from the tree, then held
# to the made files and to the fixture's layout made by hand, its C++
# layout to codes past 7 (DS130 A), a verb of a language other than
# English to frames of its own (DS129 B), and each of its words to a
# concept (DS136 B)
"$N/tests/djinterp/tools/desc_gen/build.sh" "$N" ./desc_gen > "$W/desc_gen.txt" 2>&1
say "generator built" "warnings $(grep -cE "warning|error" "$W/desc_gen.txt")"
say "generator up to date" "$(./desc_gen --root "$N" --check > /dev/null && echo pass || echo FAIL)"
say "generator self-test" "$(last ./desc_gen --root "$N" --selftest)"
say "generator, codes past 7" "$(last sh "$N/tests/djinterp/tools/desc_gen/wide.sh" "$N" ./desc_gen "$W/wide")"
say "generator, own frames" "$(last sh "$N/tests/djinterp/tools/desc_gen/frames.sh" "$N" ./desc_gen "$W/frames")"
say "generator, names once" "$(last sh "$N/tests/djinterp/tools/desc_gen/names.sh" "$N" ./desc_gen "$W/names")"
say "generator, concepts" "$(last sh "$N/tests/djinterp/tools/desc_gen/concepts.sh" "$N" ./desc_gen "$W/concepts")"
say "ABNF specs" "$(cd "$N" && last python3 -I scripts/ci/check_desc_abnf.py)"
say "ABNF self-test" "$(cd "$N" && last python3 -I scripts/ci/check_desc_abnf.py --selftest)"
say "ABNF readers" "$(last python3 -I "$H/abnf_differential.py" "$N")"

for cc in gcc clang; do for std in c99 c11 c17 c2x; do
    rm -f desc_session_tests desc_talk
    w=$("$H/build.sh" "$N" $cc $std g++ c++17 2>&1 | grep -cE "warning|error")
    r=$(checks ./desc_session_tests)
    t=$(./desc_talk < "$H/english.txt" | cmp -s - "$H/english.expected" && echo same || echo DIFFERS)
    f=$(./desc_talk --lang fr < "$H/french.txt" | cmp -s - "$H/french.expected" && echo same || echo DIFFERS)
    say "C $cc $std" "warnings $w;$r; transcript $t, French's $f"
done; done

# step 4's gate: English's grammars as LR tables, every conflict declared
say "LR tables (step 4)" "IELR(1) $(./desc_conflicts | grep -cE '^(fr\.)?(core|stack): pass') of 4 pass; LALR(1) $(./desc_conflicts --lalr | grep -cE '^(fr\.)?(core|stack): pass') of 4 pass"

# step 7's gate: each pack in desc's tree, made as a session loads it, held
# to its specs, the set it makes checked and its corpus read, its stamp the
# set's (desc_pack)
gcc -std=c99 -O2 -D_XOPEN_SOURCE=700 -I"$N/inc" "$H/desc_pack.c" $("$H/units.sh" "$N" files) -o desc_pack -lm > /dev/null 2>&1
k=$(ls "$N"/res/desc/*/*.pack | wc -l)
say "packs (step 7)" "$(./desc_pack "$N"/res/desc/*/*.pack > packs.txt 2>&1; s=$?; echo "$(grep -c ': pass' packs.txt) of $k pass"; [ $s -eq 0 ] || printf ' FAIL (exit %s)' "$s")"

# L23 A's gate: every lexicon's glosses in words a lexicon has, as the word
# form holds a gloss typed to (d_desc_elicit_gloss; DS35 D)
gcc -std=c99 -O2 -D_XOPEN_SOURCE=700 -I"$N/inc" "$H/desc_glosses.c" $("$H/units.sh" "$N" elicit files) -o desc_glosses -lm > /dev/null 2>&1
say "glosses (L23 A)" "$(last ./desc_glosses "$N"/res/desc/en/*.lex); French's $(last ./desc_glosses --lang fr "$N"/res/desc/fr/*.lex | sed 's/^glosses: //')"

# step 5's gate: the corpus, read by step 5's parser, and again by the chart
# reader it replaced, kept as its oracle, every sentence to the same meanings
# in the same order; where neither reads, where each stopped and what each
# said (the parser says why itself, DS8 A)
gcc -std=c99 -O2 -D_XOPEN_SOURCE=700 -I"$N/inc" "$H/corpus.c" $("$H/units.sh" "$N" stack files) -o corpus -lm > /dev/null 2>&1
c=$(./corpus --stack --oracle < "$H/corpus.txt" 2>&1)
say "corpus (step 5)" "$(echo "$c" | grep -oE '^[0-9]+ of [0-9]+ sentences' | sed 's/sentences/pass/'); $(echo "$c" | grep -c '^ORACLE') differ from the chart reader"
say "oracle (step 5)" "$(echo "$c" | grep '^oracle:' | sed 's/^oracle: //')"
c=$(./corpus --lang fr --stack --oracle < "$H/corpus_fr.txt" 2>&1)
say "French corpus (DS120)" "$(echo "$c" | grep -oE '^[0-9]+ of [0-9]+ sentences' | sed 's/sentences/pass/'); $(echo "$c" | grep -c '^ORACLE') differ from the chart reader"

# L19 A: the gate on reading time, the corpus at -O2, each sentence its
# fastest of 50 readings, held to this machine's last record
# (DESC_TIME_RECORD, by default in ~/.djinterp); more than 20% over fails
R=${DESC_TIME_RECORD:-$HOME/.djinterp/desc_time_$(uname -n).txt}
mkdir -p "$(dirname "$R")"
gcc -std=c99 -O2 -D_XOPEN_SOURCE=700 -I"$N/inc" "$H/desc_time.c" $("$H/units.sh" "$N" stack files) -o desc_time -lm > /dev/null 2>&1
say "reading time (L19)" "$(./desc_time --stack "$R" < "$H/corpus.txt" 2>&1)"

"$H/cxx_ladder.sh" "$N" | while read -r l; do say "C++" "$l"; done

mkdir -p asan && cd asan
S="-fsanitize=address,undefined -fno-omit-frame-pointer -fno-sanitize-recover=all"
w=$("$H/build.sh" "$N" gcc c99 g++ c++17 "$S" 2>&1 | grep -cE "warning|error")
gcc -std=c99 -O1 -g $S -D_XOPEN_SOURCE=700 -I"$N/inc" "$H/corpus.c" $("$H/units.sh" "$N" stack files) -o corpus -lm > /dev/null 2>&1
say "ASan+UBSan" "warnings $w; C$(checks ./desc_session_tests); C++$(checks ./desc_session_tests_cpp); talk $(./desc_talk < "$H/english.txt" 2>&1 | cmp -s - "$H/english.expected" && echo same || echo DIFFERS); LR $(./desc_conflicts --declared > lr.txt 2>&1 && echo pass || echo FAIL); corpus $(./corpus --stack < "$H/corpus.txt" > corpus.txt 2>&1 && echo pass || echo FAIL)"
cd ..

# the feature word 64 bits wide (L10 A): a build and its tests; and the knob
# refused narrower than a built language, or of another width
mkdir -p w64 && cd w64
w=$("$H/build.sh" "$N" gcc c99 g++ c++98 "-DD_CFG_DESC_FEATURE_BITS=64" 2>&1 | grep -cE "warning|error")
w2=$("$H/build.sh" "$N" clang c99 clang++ c++98 "-DD_CFG_DESC_FEATURE_BITS=64" 2>&1 | grep -cE "warning|error")
say "feature word 64 bits" "warnings $w and $w2 (gcc, clang); C$(checks ./desc_session_tests); C++$(checks ./desc_session_tests_cpp); talk $(./desc_talk < "$H/english.txt" 2>&1 | cmp -s - "$H/english.expected" && echo same || echo DIFFERS)"
cd ..
printf '#include "djinterp/c/desc/desc_session.h"\nint main(void) { return (int)sizeof(dj_desc_features); }\n' > width.c
k=""; for b in 32 64 16 48; do gcc -std=c99 -fsyntax-only -I"$N/inc" -DD_CFG_DESC_FEATURE_BITS=$b width.c 2>/dev/null && k="$k $b:builds" || k="$k $b:refused"; done
say "feature word knob" "$k"

# a small reading budget, which djinterp's arena holds the reading to (its
# max_bytes): a sentence past it stops with D_DESC_BUDGET, and the next
# reads (the other tests, whose sentences need more, are not counted here)
mkdir -p budget && cd budget
w=$("$H/build.sh" "$N" gcc c99 g++ c++98 "-DD_CFG_DESC_BUDGET=262144" 2>&1 | grep -cE "warning|error")
say "budget 256 KiB" "warnings $w; $(./desc_session_tests 2>&1 | grep -m1 -oE '\[(PASS|FAIL)\] a reading past its budget[a-z ,]*')"
cd ..

# the minimum working example: built by gcc and clang, its transcript as meant
mkdir -p mwe && cd mwe
w=$("$E/build.sh" "$N" gcc c99 2>&1 | grep -cE "warning|error")
t1=$(./tally < "$E/tally.txt" 2>&1 | cmp -s - "$E/tally.expected" && echo same || echo DIFFERS)
w2=$("$E/build.sh" "$N" clang c99 2>&1 | grep -cE "warning|error")
t2=$(./tally < "$E/tally.txt" 2>&1 | cmp -s - "$E/tally.expected" && echo same || echo DIFFERS)
say "example (tally)" "warnings $w and $w2 (gcc, clang); transcript $t1 and $t2"
cd ..

f=0; for u in $("$H/units.sh" "$N" own); do
    gcc -std=c99 -pedantic -Wall -Wextra -Werror -DD_CFG_DESC_ENGLISH=0 -I"$N/inc" -c "$u" -o off.o 2>/dev/null || f=$((f+1)); done
say "English switched off" "$f units fail"
f=0; for u in $("$H/units.sh" "$N" own); do
    gcc -std=c99 -pedantic -Wall -Wextra -Werror -DD_CFG_DESC_FRENCH=0 -I"$N/inc" -c "$u" -o off.o 2>/dev/null || f=$((f+1)); done
say "French switched off" "$f units fail"

say "negative compiles" "$("$P/tests/djinterp/cpp/desc/negative/negative.sh" "$N" g++ c++98 c++20 > neg_g.txt && "$P/tests/djinterp/cpp/desc/negative/negative.sh" "$N" clang++ c++98 c++20 > neg_c.txt && echo "all as meant ($(cat neg_g.txt neg_c.txt | wc -l) builds)" || echo WRONG)"

U=$(cd "$P" && find inc src -type f \( -name "*.h" -o -name "*.c" -o -name "*.hpp" -o -name "*.cpp" \) | sort | tr '\n' ' ')
say "ladder (C and C++)" "$(cd "$N" && last python3 scripts/ci/ladder.py --lang both --jobs 8 $U)"
F=$(cd "$P" && find inc src tests build -type f \( -name "*.h" -o -name "*.c" -o -name "*.hpp" -o -name "*.cpp" \) | sort | tr '\n' ' ')
say "check_style" "$(cd "$N" && last python3 scripts/ci/check_style.py $F)"
say "check_style warnings" "$(cd "$N" && python3 scripts/ci/check_style.py $F 2>&1 | grep -E '^ +T ' | sed -E 's/.*(W [0-9]+).*(F [0-9]+).*/\1 (lines over 80), \2 (functions over 100 lines)/')"
say "check_stdint_includes" "$(cd "$N" && last python3 scripts/ci/check_stdint_includes.py $F)"
A=$(cd "$P" && find . -type f | sed 's|^\./||' | sort | tr '\n' ' ')
say "file kinds" "$(cd "$N" && last python3 scripts/ci/check_file_kinds.py $A)"
# the tree's files at the paths they have in djinterp's, as the check reads a
# lane's zip against its copies at HEAD (D in a git tree)
(cd "$P" && rm -f "$W/desc_tree.zip" && zip -qr "$W/desc_tree.zip" .)
say "lane names" "$(cd "$D" && last python3 scripts/ci/check_lane_names.py --zip "$W/desc_tree.zip")"

mkdir -p cmb && cd cmb
cmake -G Ninja -DBUILD_TESTING=ON "$N/build/cmake/config" > cfg.log 2>&1 && ninja djinterp_tests_desc > build.log 2>&1
say "CMake + CTest" "$(ctest -L '^desc$' 2>&1 | grep 'tests passed')"
cd ..

# the djinterp program, its route to desc's djin (DS39 A) and the form's
# runs (DS38 B) among its own: ctest's count of runs passed and the build's
# warnings, and FAIL with ctest's status when it exits otherwise than 0
runs() { ctest > ctest.log 2>&1; s=$?;
         printf '%s; warnings %s' "$(grep 'tests passed' ctest.log)" \
                "$(grep -c 'warning:' build.log)";
         [ $s -eq 0 ] || printf ' FAIL (exit %s)' "$s"; }
mkdir -p prog && cd prog
cmake -G Ninja "$N/build/cmake/config/djinterp/tools/djinterp" \
      > cfg.log 2>&1 && ninja > build.log 2>&1
say "the program's runs" "$(runs)"
cd ..

if [ -n "$X" ]; then
    "$X/oracle/check.sh" "$W/old" "$N" | while read -r l; do say "equivalence" "$l"; done
fi
