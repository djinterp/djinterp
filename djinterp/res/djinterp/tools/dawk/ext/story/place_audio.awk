# place_audio.awk -- put each audio file on the slide, the layer and in the
# place its name gives: replacing the clip there, or adding it after the
# clips before it.
#
#   dawk -x story -T <audio folder> -f place_audio.awk \
#        -v story=<course.story> [-v apply=1]
#
# A name says the scene, the slide, the layer and which clip on it; by
# default it is named as S02_D04_B01.mp3 - scene 2, slide 4, the first clip
# of the base layer - or S02_D04_Layer_stress_01.mp3, the first clip of the
# layer named stress. A layer's name is matched as Storyline has it, then by
# its number, then with case, accents and the marks between words set aside,
# so bonnes-pratiques names "Bonnes pratiques". The clips of a layer are
# counted in the order they start: the second clip is the one that starts
# second. A clip that is there is replaced, and plays as long as its new
# audio; one that is not is added where the layer's clips end, or at `start`
# on a layer with none. A layer whose clips now run past its end is made
# long enough, and what it shows to its end is shown to the new end.
# Files are placed in the order of the scenes, the slides, the layers and
# the clips their names give, so a slide's first clip is placed before its
# second.
#
#   story    the .story file. It is read, and never written.
#   apply    1 to write the new story. Without it the run only shows what it
#            would do - every change is still made, in memory, so what it
#            shows is what applying would do.
#   out      where the new story goes: <story> with .relinked.story for
#            .story by default.
#   rule     how a name is read: an extended regular expression whose groups
#            hold the scene, the slide, the layer and the clip.
#   scene, slide, layer
#            the groups of the rule holding the scene, the slide and the
#            layer's name; a layer group that matched nothing is the base
#            layer.
#   clip     the groups that can hold the clip's number, the first that
#            matched giving it; none gives 1.
#   start    where, in milliseconds, a clip added to a layer with no clips
#            starts; 0 by default.
#   layers   1 to place the files a name gives a layer other than the base
#            one; by default they are skipped, said so, since a course's
#            layers are not always named as its files call them.
#   partial  1 to write the new story even when some files could not be
#            placed, leaving them out.
#   tsv      1 to print each file's line as tab-separated fields, for a
#            program to read: what, file, slide, layer, clip, the clip it
#            replaces, its length before, the length now, where it starts,
#            the layer's timeline before and after, and why.
#
# Nothing is written unless every file the rule names has a slide, a layer
# and a place, and was accepted - a file of another kind than the audio it
# would replace, audio the story holds already, or a clip shared with
# another slide is refused - or `partial` says to write without them. Exit
# status: 0 when all is well, 1 when something was refused or had nowhere
# to go, 2 when the story could not be read or written.

BEGIN {
    fatal = 0

    # the story is required
    if (story == "") {
        print "place_audio: -v story=<file.story> is required" > "/dev/stderr"
        fatal = 2
        exit fatal
    }

    slides = story_open(story)

    # a story that cannot be read stops the run
    if (slides < 0) {
        print "place_audio: " story_error() > "/dev/stderr"
        fatal = 2
        exit fatal
    }

    # the client's names: S02_D04_B01.mp3, S02_D04_Layer_name_01.mp3
    if (rule == "") {
        rule  = "^S([0-9]+)_D([0-9]+)_(B([0-9]+)|Layer_(.+)_([0-9]+))" \
                "\\.[mM][pP]3$"
        scene = 1
        slide = 2
        layer = 5
        clip  = "4 6"
    }

    if (out == "") {
        out = story
        if (!sub(/\.[sS][tT][oO][rR][yY]$/, ".relinked.story", out))
            out = out ".relinked.story"
    }

    scene  = (scene == "") ? 1 : scene + 0
    slide  = (slide == "") ? 2 : slide + 0
    layer  = (layer == "") ? 0 : layer + 0
    start  = (start == "") ? 0 : start + 0
    groups = split(clip, clip_group, " ")
    named  = skipped = 0

    if (!tsv)
        printf "story: %s, %d slides\n", story, slides
}

# each path is a file; one the rule names is kept, to be placed in order
{
    path = $0
    s    = story_match(rule, path, scene)

    # a name the rule does not read is not a clip
    if (s == "") {
        tell("skipped", path, "", "", "", "", "", "", "", "", "",
             "its name does not follow the rule")
        skipped++
        next
    }

    d = story_match(rule, path, slide)
    l = (layer > 0) ? story_match(rule, path, layer) : ""
    c = ""

    # a file for a layer over the base waits, unless layers are asked for
    if ((l != "") && !layers) {
        tell("skipped", path, "", l, "", "", "", "", "", "", "",
             "it is for a layer, \"" l "\"; layers are left for now " \
             "(-v layers=1 places them)")
        skipped++
        next
    }

    for (g = 1; (c == "") && (g <= groups); g++)
        c = story_match(rule, path, clip_group[g])

    named++
    file_of[named]  = path
    scene_of[named] = s + 0
    slide_of[named] = d + 0
    layer_of[named] = l
    clip_of[named]  = (c == "") ? 1 : c + 0

    # the order to place them in: scene, slide, the base before the
    # layers, the layer, the clip
    key_of[named] = sprintf("%06d %06d %s %06d", s + 0, d + 0,
                            (l == "") ? "0" : "1" l, clip_of[named])
}

END {
    # a run that never opened its story has nothing to report
    if (fatal)
        exit fatal

    sort_by_key()
    replaced = added = refused = homeless = 0

    for (at = 1; at <= named; at++)
        place(order[at])

    if (!tsv)
        printf "%d named: %d %s, %d %s, %d refused, %d with nowhere to " \
               "go, %d skipped\n", named, replaced,
               (apply ? "replaced" : "to replace"), added,
               (apply ? "added" : "to add"), refused, homeless, skipped

    show_notes()

    # anything refused or homeless leaves the story as it was, unless told
    if ((refused || homeless) && !partial) {
        say("nothing written: fix or remove the files above and run again, " \
            "or -v partial=1 to write without them")
        exit 1
    }

    if (!apply) {
        if (replaced || added)
            say("dry run: nothing written; -v apply=1 writes " out)
        exit (refused || homeless) ? 1 : 0
    }

    if (!replaced && !added) {
        say("nothing to write")
        exit (refused || homeless) ? 1 : 0
    }

    # the new story goes beside the old, never over it
    if (story_save(out) < 0) {
        print "place_audio: " story_error() > "/dev/stderr"
        exit 2
    }

    say("wrote " out)
    exit (refused || homeless) ? 1 : 0
}

# place puts the file numbered f where its name says
function place(f,    path, n, l, key, k, count, target, old, length_was,
               begin, result, now, timeline, next_at) {
    path  = file_of[f]
    key   = scene_of[f] "." slide_of[f]
    n     = story_slide(key)

    # a slide the story does not have
    if (!n) {
        tell("no slide", path, key, layer_of[f], clip_of[f], "", "", "", "",
             "", "", "the story has no slide " key)
        homeless++
        return
    }

    l     = (layer_of[f] == "") ? 0 : story_layer(n, layer_of[f])

    # a layer the slide does not have
    if (l < 0) {
        tell("no layer", path, key, layer_of[f], clip_of[f], "", "", "", "",
             "", "", "slide " key " has no layer named \"" layer_of[f] \
             "\"; its layers: " layer_names(n))
        homeless++
        return
    }

    # two files for one clip is a choice this script will not make
    if ((n SUBSEP l SUBSEP clip_of[f]) in taken) {
        tell("refused", path, key, layer_of[f], clip_of[f], "", "", "", "",
             "", "", "it names the same clip as " \
             taken[n, l, clip_of[f]])
        refused++
        return
    }

    taken[n, l, clip_of[f]] = path
    count    = rank_sounds(n, l)
    timeline = story_layer_length(n, l)

    # a clip that is there is replaced
    if (clip_of[f] <= count) {
        target     = rank[clip_of[f]]
        old        = story_sound_name(n, l, target)
        length_was = story_sound_length(n, l, target)
        begin      = story_sound_start(n, l, target)
        result     = story_replace_sound(n, l, target, path)

        if (result < 0) {
            tell("refused", path, key, layer_of[f], clip_of[f], old, "", "",
                 "", "", "", story_error())
            refused++
            return
        }

        now = story_sound_length(n, l, target)
        tell("replace", path, key, layer_of[f], clip_of[f], old, length_was,
             now, begin, timeline, story_layer_length(n, l), "")
        replaced++

        # the clip after it, if this one now runs into it
        next_at = (clip_of[f] < count) \
                  ? story_sound_start(n, l, rank[clip_of[f] + 1]) : -1
        if ((next_at >= 0) && (begin + now > next_at))
            tell("overlap", path, key, layer_of[f], clip_of[f], "", "", now,
                 begin, "", "", sprintf("it now ends at %.1f s, after the " \
                 "next clip starts, at %.1f s", (begin + now) / 1000,
                 next_at / 1000))
        return
    }

    # one that is not is added, after the layer's clips
    begin  = (count > 0) ? last_end : start
    result = story_add_audio(n, l, path, begin)

    if (result < 0) {
        tell("refused", path, key, layer_of[f], clip_of[f], "", "", "", "",
             "", "", story_error())
        refused++
        return
    }

    k = story_sounds(n, l)
    tell("add", path, key, layer_of[f], count + 1, "", "",
         story_sound_length(n, l, k), begin, timeline,
         story_layer_length(n, l),
         (clip_of[f] > count + 1) \
             ? sprintf("named clip %d; the layer had %d, so it is clip %d",
                       clip_of[f], count, count + 1) : "")
    added++
}

# rank_sounds puts the sounds of layer l of slide n in rank[], by the order
# they start in, and the end of the last to end in last_end; their count
function rank_sounds(n, l,    count, k, j, moving, begins, end) {
    count    = story_sounds(n, l)
    last_end = 0
    for (k = 1; k <= count; k++) {
        rank[k] = k
        end     = story_sound_start(n, l, k) + story_sound_length(n, l, k)
        if (end > last_end)
            last_end = end
    }

    # insertion, by start, the slide's order between two that start at once
    for (k = 2; k <= count; k++) {
        moving = rank[k]
        begins = story_sound_start(n, l, moving)
        for (j = k - 1;
             (j >= 1) && (story_sound_start(n, l, rank[j]) > begins); j--)
            rank[j + 1] = rank[j]
        rank[j + 1] = moving
    }

    return count
}

# sort_by_key puts the files' numbers in order[], by their keys
function sort_by_key(    k, j, moving) {
    for (k = 1; k <= named; k++)
        order[k] = k
    for (k = 2; k <= named; k++) {
        moving = order[k]
        for (j = k - 1; (j >= 1) && (key_of[order[j]] > key_of[moving]); j--)
            order[j + 1] = order[j]
        order[j + 1] = moving
    }
}

# layer_names says the names of slide n's layers, for a name not found
function layer_names(n,    k, names) {
    names = ""
    for (k = 1; k <= story_layers(n); k++)
        names = names ((k > 1) ? ", " : "") "\"" story_layer_name(n, k) "\""
    return (names == "") ? "none" : names
}

# tell prints a file's line: in words, or as tab-separated fields, the
# layer's name as it is there, "" for the base layer
function tell(what, path, key, layer, clip, old, was, now, begin, before,
              after, why,    where) {
    if (tsv) {
        printf "%s\t%s\t%s\t%s\t%s\t%s\t%s\t%s\t%s\t%s\t%s\t%s\n", what,
               path, key, layer, clip, old, was, now, begin, before, after,
               why
        return
    }

    where = (layer == "") ? "base" : "layer \"" layer "\""

    if (what == "replace")
        printf "  replace %s %s clip %d: %s (%.1f s) <- %s (%.1f s)%s\n",
               key, where, clip, old, was / 1000, path, now / 1000,
               grown(before, after)
    else if (what == "add")
        printf "  add %s %s clip %d: %s (%.1f s) at %.1f s%s%s\n", key,
               where, clip, path, now / 1000, begin / 1000,
               grown(before, after), (why == "") ? "" : "; " why
    else
        printf "  %s %s: %s\n", what, path, why
}

# grown says a timeline made longer
function grown(before, after) {
    return (after > before) \
           ? sprintf("; timeline %.1f s -> %.1f s", before / 1000,
                     after / 1000) : ""
}

# say prints a closing line, as a field of its own when tab-separated
function say(line) {
    if (tsv)
        printf "end\t%s\n", line
    else
        print line
}

# show_notes prints what the driver noted of the story, a line at a time
function show_notes(    notes, lines, at, line_of, form) {
    notes = story_notes()
    lines = split(notes, line_of, "\n")
    form  = tsv ? "note\t%s\n" : "note: %s\n"
    for (at = 1; at <= lines; at++)
        if (line_of[at] != "")
            printf form, line_of[at]
}
