#!/bin/sh
# story.sh - the story jobs in res/djinterp/tools/dawk/ext/story against
# stories built to the layout the Articulate driver assumes.
#
# relink_audio.awk runs over test_dhost_story's fixture: three slides in
# scene-list order, 1.1 Welcome, 1.2 Objectives & Goals and 2.1 Summary, the
# last holding a second audio file a layout shares.
#
# place_audio.awk runs over its course with layers (--course), the form a
# Storyline 3 course has: 1.1 Welcome, a clip at 1 s in 6 s; 1.2 Two clips,
# at 1 s and 3.5 s in 7 s; 1.3 No audio, in 5 s; 2.1 Layers, a clip and the
# layers "Correct" and "Try again", a clip each; 2.2 Music, a music bed a
# layout shares. Its narration is MP3 frames of silence (--silence), each its
# true length.
#
# Each case runs a script over a folder of files and checks what it prints,
# its status, and, when it writes, what it wrote.
#
#   sh tests/djinterp/tools/dawk/ext/story/story.sh [build/dawk] [build/test_dhost_story]
DAWK=${1:-build/dawk}
STORY=${2:-build/test_dhost_story}
SCRIPT=res/djinterp/tools/dawk/ext/story/relink_audio.awk
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
pass=0
fail=0

# run NAME STATUS PATTERN [variables...]: the script over $work/audio must
# exit with STATUS and print a line matching PATTERN
run() {
    name=$1
    want=$2
    pattern=$3
    shift 3
    out=$(cd "$work" && "$DAWK" -x story -T audio -f "$OLDPWD/$SCRIPT" \
                              -v story=course.story "$@" 2>&1)
    got=$?
    if [ "$got" = "$want" ] && printf '%s\n' "$out" | grep -q -- "$pattern"
    then
        pass=$((pass + 1))
    else
        fail=$((fail + 1))
        echo "FAIL $name (status $got, wanted $want; wanted a line like"
        echo "     '$pattern')"
        printf '%s\n' "$out" | sed 's/^/    /'
    fi
}

# fresh: an empty audio folder and an untouched story
fresh() {
    rm -rf "$work/audio" "$work"/*.story
    mkdir -p "$work/audio/sub"
    "$STORY" --fixture "$work/course.story" || { echo "FAIL fixture"; exit 1; }
}

rule='^filename_[0-9]+\.mp3$'

fresh
printf 'ID3 two\n' > "$work/audio/filename_02.mp3"
printf 'ID3 three\n' > "$work/audio/sub/filename_03.mp3"
printf 'not audio\n' > "$work/audio/readme.txt"
run 'a dry run shows the plan' 0 \
    'slide 2 (1.2 Objectives & Goals) <- audio/filename_02.mp3' -v rule="$rule"
run '...and writes nothing' 0 'dry run: nothing written' -v rule="$rule"
[ -f "$work/course.relinked.story" ] && { echo "FAIL a dry run wrote"; fail=$((fail + 1)); }
run 'apply writes the new story' 0 'wrote course.relinked.story' \
    -v rule="$rule" -v apply=1
if [ "$("$STORY" --part "$work/course.relinked.story" story/media/BBBB.mp3)" = "ID3 two" ] &&
   [ "$("$STORY" --part "$work/course.relinked.story" story/media/CCCC.mp3)" = "ID3 three" ]
then
    pass=$((pass + 1))
else
    fail=$((fail + 1))
    echo "FAIL the written story does not hold the new audio"
fi
run '-v out names the new story' 0 'wrote mine.story' \
    -v rule="$rule" -v apply=1 -v out=mine.story
run 'the story is never written over itself' 2 'will not save over' \
    -v rule="$rule" -v apply=1 -v out=course.story

fresh
printf 'x\n' > "$work/audio/filename_09.mp3"
printf 'ID3 two\n' > "$work/audio/filename_02.mp3"
run 'a number past the story has no slide' 1 'no slide 09' \
    -v rule="$rule" -v apply=1
[ -f "$work/course.relinked.story" ] && { echo "FAIL a refused run wrote"; fail=$((fail + 1)); }

fresh
printf 'x\n' > "$work/audio/filename_2.mp3"
printf 'x\n' > "$work/audio/filename_02.mp3"
run 'two files for one slide are refused' 1 'already takes' -v rule="$rule"

fresh
printf 'RIFF\n' > "$work/audio/filename_01.wav"
run 'a .wav cannot replace an .mp3' 1 'cannot replace .mp3' \
    -v rule='^filename_[0-9]+\.(mp3|wav)$'

fresh
printf 'x\n' > "$work/audio/filename_03.mp3"
run 'audio a layout shares is refused' 1 'would change them all' \
    -v rule="$rule" -v audio=2
printf 'x\n' > "$work/audio/filename_02.mp3"
run 'a slide with no second audio is skipped' 0 'has no audio 2' \
    -v rule='^filename_02\.mp3$' -v audio=2

fresh
printf 'x\n' > "$work/audio/VO_2.1_take3.mp3"
run 'a group can give S.N' 0 'slide 3 (2.1 Summary)' \
    -v rule='^VO_([0-9]+\.[0-9]+)_' -v group=1
rm "$work/audio/VO_2.1_take3.mp3"
printf 'x\n' > "$work/audio/Summary.mp3"
run 'a group can give a name' 0 'slide 3 (2.1 Summary)' \
    -v rule='^(Summary)\.mp3$' -v group=1

run 'a rule is required' 2 'are required'


# place_audio.awk ------------------------------------------------------------
PLACE=res/djinterp/tools/dawk/ext/story/place_audio.awk

# place NAME STATUS PATTERN [variables...]: place_audio.awk over
# $work/narration must exit with STATUS and print a line matching PATTERN
place() {
    name=$1
    want=$2
    pattern=$3
    shift 3
    out=$(cd "$work" && "$DAWK" -x story -T narration -f "$OLDPWD/$PLACE" \
                              -v story=layers.story "$@" 2>&1)
    got=$?
    if [ "$got" = "$want" ] && printf '%s\n' "$out" | grep -q -- "$pattern"
    then
        pass=$((pass + 1))
    else
        fail=$((fail + 1))
        echo "FAIL $name (status $got, wanted $want; wanted a line like"
        echo "     '$pattern')"
        printf '%s\n' "$out" | sed 's/^/    /'
    fi
}

# course: an empty narration folder and an untouched course
course() {
    rm -rf "$work/narration" "$work"/*.story
    mkdir -p "$work/narration"
    "$STORY" --course "$work/layers.story" || { echo "FAIL course"; exit 1; }
}

# silence NAME FRAMES [TITLE]: MP3 frames of silence in the narration folder,
# an ID3v1 tag naming TITLE, NAME by default; a frame is 1152 samples at 44.1
# kHz
silence() {
    "$STORY" --silence "$work/narration/$1" "$2" "${3:-$1}" ||
        { echo "FAIL silence $1"; exit 1; }
}

# read_back NAME WANT PROGRAM: a dawk program over the course written must
# print WANT
read_back() {
    got=$(cd "$work" && "$DAWK" -x story "$3" 2>&1)
    if [ "$got" = "$2" ]; then
        pass=$((pass + 1))
    else
        fail=$((fail + 1))
        echo "FAIL $1 (got '$got', wanted '$2')"
    fi
}

# nothing_written NAME: no new course was written
nothing_written() {
    if [ -f "$work/layers.relinked.story" ]; then
        fail=$((fail + 1))
        echo "FAIL $1: a course was written"
    else
        pass=$((pass + 1))
    fi
}

course
silence S01_D01_B01.mp3 200
silence S01_D02_B03.mp3 77
silence S01_D03_B01.mp3 115
silence S02_D01_Layer_Correct_01.mp3 150
printf 'PK not a sheet\n' > "$work/narration/notes.xlsx"
place 'a clip that is there is replaced, its timeline grown' 0 \
    'replace 1.1 base clip 1: NARR_welcome.mp3 (4.2 s) <- narration/S01_D01_B01.mp3 (5.2 s); timeline 6.0 s -> 6.2 s'
place 'one that is not is added where the last ends' 0 \
    'add 1.2 base clip 3: narration/S01_D02_B03.mp3 (2.0 s) at 6.6 s; timeline 7.0 s -> 8.8 s'
place '...or at the start, on a slide with none' 0 \
    'add 1.3 base clip 1: narration/S01_D03_B01.mp3 (3.0 s) at 0.0 s$'
place 'a layer'"'"'s file is skipped by default' 0 \
    'skipped narration/S02_D01_Layer_Correct_01.mp3: it is for a layer, "Correct"'
place 'a file the names do not follow is skipped' 0 \
    'skipped narration/notes.xlsx: its name does not follow the rule'
place 'the files are counted' 0 \
    '^3 named: 1 to replace, 2 to add, 0 refused, 0 with nowhere to go, 2 skipped$'
place 'a dry run writes nothing' 0 \
    'dry run: nothing written; -v apply=1 writes layers.relinked.story'
nothing_written 'a dry run'
place 'apply writes the new course beside the old' 0 \
    'wrote layers.relinked.story' -v apply=1
read_back 'the new course holds every change' '1 5224 6250 3 8750 1 3004' \
    'BEGIN { story_open("layers.relinked.story")
             print story_sounds(1, 0), story_sound_length(1, 0, 1),
                   story_layer_length(1, 0), story_sounds(2, 0),
                   story_layer_length(2, 0), story_sounds(3, 0),
                   story_sound_length(3, 0, 1) }'
read_back 'the old course is as it was' '4205 2 0' \
    'BEGIN { story_open("layers.story")
             print story_sound_length(1, 0, 1), story_sounds(2, 0),
                   story_sounds(3, 0) }'
place '-v out names the new course' 0 'wrote mine.story' \
    -v apply=1 -v out=mine.story

course
silence S01_D03_B01.mp3 115
place 'start places a slide'"'"'s first clip' 0 \
    'add 1.3 base clip 1: narration/S01_D03_B01.mp3 (3.0 s) at 1.5 s' \
    -v start=1500

course
silence S01_D02_B01.mp3 150
place 'a clip that now runs into the next is flagged' 0 \
    'overlap narration/S01_D02_B01.mp3: it now ends at 4.9 s, after the next clip starts, at 3.5 s'

course
silence S02_D02_B01.mp3 300
place 'a clip a layout shares is refused' 1 \
    'refused narration/S02_D02_B01.mp3: .*used 2 times in the package'
place '...and nothing is written' 1 'nothing written: fix or remove' \
    -v apply=1
nothing_written 'a refused run'

course
silence S03_D01_B01.mp3 100
silence S01_D01_B01.mp3 200
place 'a slide the course does not have is said' 1 \
    'no slide narration/S03_D01_B01.mp3: the story has no slide 3.1'
place 'partial writes the rest' 1 'wrote layers.relinked.story' \
    -v apply=1 -v partial=1
read_back '...and the rest is placed' '5224' \
    'BEGIN { story_open("layers.relinked.story")
             print story_sound_length(1, 0, 1) }'

course
silence S01_D01_B01.mp3 200
silence S01_D01_B001.mp3 210
place 'two files for one clip: the first by name is placed' 1 \
    'replace 1.1 base clip 1: NARR_welcome.mp3 (4.2 s) <- narration/S01_D01_B001.mp3'
place '...and the second refused' 1 \
    'refused narration/S01_D01_B01.mp3: it names the same clip as narration/S01_D01_B001.mp3'

course
silence S01_D01_B01.mp3 96 NARR_two_1.mp3
place 'audio the course holds already is refused' 1 \
    'refused narration/S01_D01_B01.mp3: .*holds this audio already'

course
silence S02_D01_Layer_Correct_01.mp3 150
silence S02_D01_Layer_try-again_02.mp3 77
silence S02_D01_Layer_Wrong_01.mp3 50
place 'layers=1 places a layer'"'"'s file' 1 \
    'replace 2.1 layer "Correct" clip 1: NARR_correct.mp3 (2.4 s) <- narration/S02_D01_Layer_Correct_01.mp3 (3.9 s)' \
    -v layers=1
place '...a layer named loosely, the clip after its last' 1 \
    'add 2.1 layer "try-again" clip 2: narration/S02_D01_Layer_try-again_02.mp3 (2.0 s) at 3.4 s; timeline 5.0 s -> 5.5 s' \
    -v layers=1
place '...and a layer the slide does not have is said' 1 \
    'no layer narration/S02_D01_Layer_Wrong_01.mp3: slide 2.1 has no layer named "Wrong"; its layers: "Correct", "Try again"' \
    -v layers=1

course
silence VO_1-2_take1.mp3 150
place 'a pattern of one'"'"'s own, its groups named' 0 \
    'replace 1.2 base clip 1: NARR_two_1.mp3' \
    -v rule='^VO_([0-9]+)-([0-9]+)_take([0-9]+)\.mp3$' -v scene=1 \
    -v slide=2 -v layer=0 -v clip=3

course
silence S01_D01_B01.mp3 200
tab=$(printf '\t')
place 'tsv prints a file'"'"'s twelve fields' 0 \
    "^replace${tab}narration/S01_D01_B01.mp3${tab}1.1${tab}${tab}1${tab}NARR_welcome.mp3${tab}4205${tab}5224${tab}1000${tab}6000${tab}6250${tab}\$" \
    -v tsv=1
place '...and its closing line' 0 "^end${tab}dry run: nothing written" \
    -v tsv=1

place 'a story is required' 2 'is required' -v story=
place 'a story that cannot be read stops the run' 2 '^place_audio: ' \
    -v story=nothing.story

echo
echo "story: $pass passed, $fail failed"
[ "$fail" -eq 0 ]
