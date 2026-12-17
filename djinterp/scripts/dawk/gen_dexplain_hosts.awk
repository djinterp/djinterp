#*******************************************************************************
# djinterp [tools]                                       gen_dexplain_hosts.awk
#
# Writes dexplain_hosts.h, what the explainer says of each extension's host
# functions, from the extensions' own words: each function an extension
# registers, by the table in its dhost_*.c; its parameters and the sentence
# its definition's comment block gives it there; and the short phrase its
# dhost_*.h lists it with, where the header has one. Nothing is written by
# hand, so the explainer says of story_open exactly what dhost_story.c does.
#   Run with dawk itself, from the repository root:
#       build/dawk/dawk -f scripts/dawk/gen_dexplain_hosts.awk \
#           src/djinterp/tools/dawk/ext/*/dhost_*.c \
#           inc/djinterp/tools/dawk/ext/*/dhost_*.h \
#           > src/djinterp/tools/dawk/dexplain_hosts.h
#   The extension a function belongs to is its file's folder, which is what
# -x names: a function of msvs/dhost_sln.c is msvs's, which -x msvs installs.
#
# path:      /scripts/dawk/gen_dexplain_hosts.awk
# link(s):   TBA
# author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.03
#                                                            revised: 2026.12.08
#*******************************************************************************

BEGIN {
    # each byte above 0x7F escaped, so the table is ASCII whatever reads it
    for (code = 128; code < 256; code++)
        high[sprintf("%c", code)] = sprintf("\\x%02X", code)
    count = 0
}

# the extension a file belongs to: the folder it is in
function extension_of(path,    parts, n) {
    n = split(path, parts, "/")
    return (n >= 2) ? parts[n - 1] : "dawk"
}

# text with its runs of blanks made one, and none at either end
function tidy(text) {
    gsub(/[ \t]+/, " ", text)
    sub(/^ /, "", text)
    sub(/ $/, "", text)
    return text
}

# text as a C string's contents: backslash, quote and high bytes escaped
function c_text(text,    out, at, ch) {
    out = ""
    for (at = 1; at <= length(text); at++) {
        ch = substr(text, at, 1)
        if (ch == "\\")
            out = out "\\\\"
        else if (ch == "\"")
            out = out "\\\""
        else if (ch in high)
            out = out high[ch] "\"\""
        else
            out = out ch
    }
    return out
}

# a C string literal, broken after a blank into pieces that keep each line
# in 80 columns, or, with no blank to break at, where it must
function c_string(text, indent,    out, piece, room, cut) {
    text = c_text(text)
    if (text == "")
        return "\"\""
    room = 76 - indent
    out  = ""
    while (length(text) > room) {
        cut = room
        while ((cut > room / 2) && (substr(text, cut, 1) != " "))
            cut--
        if (substr(text, cut, 1) != " ")
            cut = room
        # never cut an escape apart
        while ((cut > 1) && (substr(text, cut, 1) == "\\"))
            cut--
        piece = substr(text, 1, cut)
        text  = substr(text, cut + 1)
        out   = out "\"" piece "\"\n" sprintf("%" indent "s", "")
    }
    return out "\"" text "\""
}

# the first sentence of a comment's text: up to the first full stop that
# ends a word, or all of it
function first_sentence(text,    at) {
    at = match(text, /[a-z0-9)'"]\. /)
    return (at > 0) ? substr(text, 1, RSTART + 1) : text
}

#-------------------------------------------------------------------------------
# a .c file: the registration table and the comment blocks
#-------------------------------------------------------------------------------

# a Windows checkout's CR LF ends a line as LF does
{
    sub(/\r$/, "")
}

FILENAME ~ /\.c$/ && /\{ *"[a-z_0-9]+", *[0-9]+u?, *[0-9]+u?, *[A-Za-z_0-9]+ *\}/ {
    line = $0
    sub(/^[^"]*"/, "", line)
    name = line
    sub(/".*/, "", name)
    sub(/^[^,]*, */, "", line)
    least = line
    sub(/u?,.*/, "", least)
    sub(/^[^,]*, */, "", line)
    most = line
    sub(/u?,.*/, "", most)
    if (!(name in registered)) {
        registered[name] = 1
        order[++count]   = name
        ext[name]        = extension_of(FILENAME)
        lo[name]         = least + 0
        hi[name]         = most + 0
    }
    next
}

# a contract, the form a host function's comment takes since each carries
# one: its @brief opens with the signatures it covers, name(args), then
# ": " and the sentence, set here with a capital as the older blocks had it
function take_brief(text,    names, sig, fname, fargs, n, i, each) {
    names = ""
    while (match(text, /^[a-z_0-9]+\([^)]*(\([^)]*\)[^)]*)*\)(, )?/)) {
        sig  = substr(text, 1, RLENGTH)
        text = substr(text, RLENGTH + 1)
        sub(/, $/, "", sig)
        fname = sig
        sub(/\(.*/, "", fname)
        fargs = sig
        sub(/^[^(]*\(/, "", fargs)
        sub(/\)$/, "", fargs)
        names = names " " fname
        if (!(fname in args))
            args[fname] = fargs
    }
    if ((names == "") || (substr(text, 1, 2) != ": "))
        return
    text = substr(text, 3)
    text = toupper(substr(text, 1, 1)) substr(text, 2)
    n = split(names, each, " ")
    for (i = 1; i <= n; i++)
        if (!(each[i] in doc))
            doc[each[i]] = tidy(text)
}

FILENAME ~ /\.c$/ && /^\/\*\*$/ {
    in_contract = 1
    brief       = ""
    briefing    = 0
    next
}

FILENAME ~ /\.c$/ && in_contract && /^ \*\// {
    in_contract = 0
    take_brief(brief)
    next
}

FILENAME ~ /\.c$/ && in_contract {
    # the @brief, and the lines under it that carry it on
    if ($0 ~ /^ \* @brief /) {
        brief    = substr($0, 11)
        briefing = 1
    }
    else if (briefing && ($0 ~ /^ \*  +[^ @]/)) {
        more = $0
        sub(/^ \* +/, "", more)
        brief = brief " " more
    }
    else
        briefing = 0
    next
}

FILENAME ~ /\.c$/ && /^\/\*$/ {
    in_block = 1
    names    = ""
    body     = ""
    taking   = 1
    next
}

FILENAME ~ /\.c$/ && in_block && /^\*\// {
    in_block = 0
    if (names != "") {
        n = split(names, each, " ")
        for (i = 1; i <= n; i++)
            if (!(each[i] in doc))
                doc[each[i]] = tidy(body)
    }
    next
}

FILENAME ~ /\.c$/ && in_block {
    # the block's first lines are signatures, name(args), several to a line
    if (taking && ($0 ~ /^[a-z_0-9]+\(/)) {
        rest = $0
        while (match(rest, /[a-z_0-9]+\([^)]*\)/)) {
            sig  = substr(rest, RSTART, RLENGTH)
            rest = substr(rest, RSTART + RLENGTH)
            fname = sig
            sub(/\(.*/, "", fname)
            fargs = sig
            sub(/^[^(]*\(/, "", fargs)
            sub(/\)$/, "", fargs)
            names = names " " fname
            if (!(fname in args))
                args[fname] = fargs
        }
        next
    }
    taking = 0
    # the text, until a heading such as Parameter(s): begins
    if ($0 ~ /^[A-Z][A-Za-z()]*:$/)
        stop_body = 1
    if ((names != "") && !stop_body)
        body = body " " $0
    next
}

FILENAME ~ /\.c$/ {
    stop_body = 0
    next
}

#-------------------------------------------------------------------------------
# a .h file: the listing beside d_host_*_install
#-------------------------------------------------------------------------------

FILENAME ~ /\.h$/ && /^\/\/   [a-z_0-9]+\(/ {
    text = substr($0, 6)
    sigs = text
    desc = ""
    # the signatures end where two blanks begin the phrase
    if (match(text, /\)  +/)) {
        sigs = substr(text, 1, RSTART)
        desc = substr(text, RSTART + RLENGTH)
    }
    last_names = ""
    had_phrase = (desc != "")
    rest = sigs
    while (match(rest, /[a-z_0-9]+\([^)]*(\([^)]*\)[^)]*)*\)/)) {
        sig  = substr(rest, RSTART, RLENGTH)
        rest = substr(rest, RSTART + RLENGTH)
        fname = sig
        sub(/\(.*/, "", fname)
        fargs = sig
        sub(/^[^(]*\(/, "", fargs)
        sub(/\)$/, "", fargs)
        last_names = last_names " " fname
        if (!(fname in hargs))
            hargs[fname] = fargs
        if (desc != "")
            phrase[fname] = tidy(desc)
    }
    next
}

# a deeper line goes on with the phrase of the line before: every name's
# there where the line had one, or else the last name's, whose fields a
# line of several names goes on to list
FILENAME ~ /\.h$/ && /^\/\/            +[^ ]/ && (last_names != "") {
    more = $0
    sub(/^\/\/ +/, "", more)
    n = split(last_names, each, " ")
    for (i = (had_phrase ? 1 : n); i <= n; i++)
        phrase[each[i]] = tidy(phrase[each[i]] " " more)
    next
}

FILENAME ~ /\.h$/ {
    last_names = ""
    next
}

#-------------------------------------------------------------------------------
# the table
#-------------------------------------------------------------------------------

END {
    print "/* Auto-generated. Do not edit by hand."
    print " * scripts/dawk/gen_dexplain_hosts.awk, run by dawk, from the host"
    print " * functions' registration tables and comment blocks in"
    print " * src/djinterp/tools/dawk/ext/<name>/dhost_<part>.c and the listings"
    print " * in inc/djinterp/tools/dawk/ext/<name>/dhost_<part>.h (" count
    print " * functions)."
    print " */"
    print "#ifndef DJINTERP_TOOLS_DAWK_DEXPLAIN_HOSTS_H"
    print "#define DJINTERP_TOOLS_DAWK_DEXPLAIN_HOSTS_H 1"
    print ""
    print "// dj_internal_host_doc"
    print "//   struct: one host function: the extension -x installs it with, its"
    print "//   name, the fewest and most arguments it takes, its parameters, the"
    print "//   phrase its header lists it with and its definition's sentence."
    print "struct dj_internal_host_doc"
    print "{"
    print "    const char* extension;"
    print "    const char* name;"
    print "    unsigned    least;"
    print "    unsigned    most;"
    print "    const char* params;"
    print "    const char* phrase;"
    print "    const char* sentence;"
    print "};"
    print ""
    print "static const struct dj_internal_host_doc dj_internal_host_docs[] ="
    print "{"
    for (k = 1; k <= count; k++) {
        name     = order[k]
        params   = (name in args) ? args[name] : ((name in hargs) ? hargs[name] : "")
        said     = (name in phrase) ? phrase[name] : ""
        sentence = (name in doc) ? doc[name] : ""
        if ((said == "") && (sentence != ""))
            said = first_sentence(sentence)
        printf "    { \"%s\", \"%s\", %du, %du,\n", ext[name], name, lo[name], hi[name]
        printf "      %s,\n", c_string(params, 6)
        printf "      %s,\n", c_string(said, 6)
        printf "      %s }%s\n", c_string(sentence, 6), (k < count) ? "," : ""
    }
    print "};"
    print ""
    print "#endif  // DJINTERP_TOOLS_DAWK_DEXPLAIN_HOSTS_H"
}
