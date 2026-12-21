/*******************************************************************************
* djinterp [tools]                                                  checks_cli.c
*
* The command line, by transcript: each command a transcript holds is run in
* a work directory of its own, with what it reads on standard input, and
* what it writes on standard output and on standard error, and the status it
* exits with, must be what the transcript says - every line, in order, and
* nothing more.
*   A transcript is lines of text, each starting with what it is:
*
*     # TEXT        a comment; so is a line with nothing on it
*     $ COMMAND     a command: bitwisedom or bitwisedom-gen and its arguments,
*                   split as CMake's UNIX_COMMAND splits them, quotes and all
*     < TEXT        a line of the command's standard input
*     > TEXT        a line of its standard output; `>` alone, an empty one
*     ! TEXT        a line of its standard error; `!` alone, an empty one
*     ? STATUS      the status it exits with; 0 when the command says none
*     = NAME=VALUE  an environment variable it runs with
*     + NAME        a file made in the work directory, before the command
*                   after it, of the `| TEXT` lines that follow
*
* The lines after a command, up to the next command or file, are its. The
* terminal is said to be 80 columns wide, so help is wrapped as the
* transcript has it, whatever runs the test. The work directory is the
* programs' home too - XDG_CONFIG_HOME, HOME and APPDATA - so that the
* user's settings file they read is the transcript's own,
* `djinterp/settings` there, made with `+`, and never the user's; and the
* variables of bitwisedom's own settings are unset unless `=` sets them. A
* path in the work directory that a program writes is compared as relative,
* the directory's own path dropped.
*   In the update mode, a command that differs has its `>`, `!` and `?`
* lines replaced with what it did, where its first of them stood - or after
* its input, when it had none - and its comments, its input and every other
* command left as they are; the transcript is written back with its own line
* ends, and the test fails, noted "updated", so that no run that updated
* passes. Each command is still compared: one that differs is not a failed
* check of its own, since the update is.
*
*
* requires:  C99 <--> C23
* path:      /tests/djinterp/tools/bitwisedom/checks_cli.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.06
*                                                            revised: 2026.12.21
*******************************************************************************/
#include "./checks.h"  // corresponding header
// std
#include <stdbool.h>  // bool
#include <stddef.h>   // size_t
#include <stdio.h>    // snprintf
#include <stdlib.h>   // calloc, malloc, free
#include <string.h>   // memcmp, strcmp, strlen
// djinterp
#include "../../../../inc/djinterp/c/filesys/file_dir.h"   // work directories
#include "../../../../inc/djinterp/c/filesys/file_io.h"    // d_file_read_all,
                                                           // d_file_write_all
#include "../../../../inc/djinterp/c/filesys/file_path.h"  // d_path_dirname


// D_TESTS_BITWISEDOM_CLI_COLUMNS
//   constant: the width the terminal is said to have, as COLUMNS.
#define D_TESTS_BITWISEDOM_CLI_COLUMNS "COLUMNS=80"

// D_TESTS_BITWISEDOM_CLI_NAME_MAX
//   constant: the room a check's name is written into; a longer one is cut.
#define D_TESTS_BITWISEDOM_CLI_NAME_MAX 160

// D_TESTS_BITWISEDOM_CLI_SET_MAX
//   constant: the most variables a command runs with, the four every
// command has included.
#define D_TESTS_BITWISEDOM_CLI_SET_MAX 32

// dj_internal_tests_bitwisedom_cli_unset
//   constant: the variables of bitwisedom's own settings, unset for every
// command unless `=` sets them.
static const char* const dj_internal_tests_bitwisedom_cli_unset[] =
{
    "DJINTERP_BITWISEDOM_KEYS",
    "BITWISEDOM_BITWISEDOM_KEYS",
    "DJINTERP_BITWISEDOM_SHEETS",
    "BITWISEDOM_BITWISEDOM_SHEETS",
    NULL
};

// dj_tests_bitwisedom_line
//   struct: one line of a transcript: where it starts in the text, line end
// aside, and how long it is.
struct dj_tests_bitwisedom_line
{
    const char* text;
    size_t      length;
};

// dj_tests_bitwisedom_item
//   struct: a command or a file of a transcript: its first line, the index
// past its last, and, for a command, what it did.
struct dj_tests_bitwisedom_item
{
    size_t                          first;     // its `$` or `+` line
    size_t                          end;       // past its last line
    bool                            command;   // a `$`, not a `+`
    bool                            differs;   // what it did is not what
                                               // the transcript says
    int                             status;    // the status it exited with
    struct dj_tests_bitwisedom_text output;    // its standard output, the
                                               // work directory dropped
    struct dj_tests_bitwisedom_text error;     // its standard error, so too
};

// dj_tests_bitwisedom_transcript
//   struct: a transcript read: its text with every CR before an LF taken
// out, its lines, its items, and what its runs share.
struct dj_tests_bitwisedom_transcript
{
    const char*                      path;     // the transcript
    const char*                      work;     // the work directory
    char*                            text;     // its text, LFs only
    bool                             crlf;     // whether it had CRLFs
    bool                             last;     // whether it ended with one
    struct dj_tests_bitwisedom_line* lines;    // its lines
    size_t                           count;    // how many
    struct dj_tests_bitwisedom_item* items;    // its commands and files
    size_t                           items_n;  // how many
};


//==============================================================================
// 1.  READING A TRANSCRIPT
//==============================================================================

/**
 * @brief Says what a line is: its first byte, or a space for an empty one.
 *
 * @param[in] _line  the line.
 * @return the kind.
 */
static
char
d_internal_bitwisedom_cli_kind(
    const struct dj_tests_bitwisedom_line* _line
)
{
    return (_line->length == 0u) ? ' ' : _line->text[0];
}

/**
 * @brief Adds a line's text after its kind and the space after that, then
 *        a newline, to a text.
 *
 * @param[in,out] _text  the text.
 * @param[in]     _line  the line.
 * @return whether there was memory for it.
 */
static
bool
d_internal_bitwisedom_cli_rest(
    struct dj_tests_bitwisedom_text*       _text,
    const struct dj_tests_bitwisedom_line* _line
)
{
    const size_t skip = (_line->length > 2u) ? 2u : _line->length;

    return ( (d_tests_bitwisedom_text_add(_text,
                                          _line->text + skip,
                                          _line->length - skip)) &&
             (d_tests_bitwisedom_text_add(_text,
                                          "\n",
                                          1u)) );
}

/**
 * @brief Reads a transcript: its text, its lines and its items.
 *
 * @param[in,out] _transcript  the transcript, its path set; the rest
 *                             filled.
 * @return whether it was read, and there was memory for it; a failure is a
 *         failed check, noted.
 *
 * The CR of each CRLF is taken out in place, and whether there was one kept
 * for the update. A command's items run to the next `$` or `+`; a file's to
 * the first line after it that is no `|`.
 */
static
bool
d_internal_bitwisedom_cli_read(
    struct dj_tests_bitwisedom_transcript* _transcript
)
{
    size_t size = 0u;

    _transcript->text = (char*)d_file_read_all(_transcript->path,
                                               &size);

    const bool found = (_transcript->text != NULL);

    // the transcript unread: nothing to run
    if (!d_test_suite_require(found,
                              "the transcript was read",
                              __FILE__,
                              __LINE__))
    {
        (void)d_test_suite_note_current("cannot read %s",
                                        _transcript->path);

        return false;
    }

    size_t kept = 0u;

    // each CR before an LF taken out
    for (size_t at = 0u; at < size; ++at)
    {
        // a CR before an LF: left out
        if ( (_transcript->text[at] == '\r')  &&
             (at + 1u < size)                 &&
             (_transcript->text[at + 1u] == '\n') )
        {
            _transcript->crlf = true;

            continue;
        }

        _transcript->text[kept++] = _transcript->text[at];
    }

    _transcript->text[kept] = '\0';
    _transcript->last       = ( (kept > 0u) &&
                                (_transcript->text[kept - 1u] == '\n') );

    // room for every line, as many as there are LFs and one more
    size_t lines = 1u;

    // one more for each LF
    for (size_t at = 0u; at < kept; ++at)
    {
        lines += (_transcript->text[at] == '\n') ? 1u : 0u;
    }

    _transcript->lines = (struct dj_tests_bitwisedom_line*)
        calloc(lines,
               sizeof(*_transcript->lines));
    _transcript->items = (struct dj_tests_bitwisedom_item*)
        calloc(lines,
               sizeof(*_transcript->items));

    // no memory for them
    if ( (_transcript->lines == NULL) ||
         (_transcript->items == NULL) )
    {
        return d_test_suite_require(false,
                                    "memory for the transcript's lines",
                                    __FILE__,
                                    __LINE__);
    }

    size_t start = 0u;

    // the lines: each up to its LF, and the last up to the end if no LF
    // ends it
    for (size_t at = 0u; at <= kept; ++at)
    {
        // the end, with nothing after the last LF: no line more
        if ( (at == kept) &&
             (start == kept) )
        {
            break;
        }

        // a line's end: the line kept, and the next started
        if ( (at == kept) ||
             (_transcript->text[at] == '\n') )
        {
            _transcript->lines[_transcript->count].text   =
                _transcript->text + start;
            _transcript->lines[_transcript->count].length = at - start;
            ++_transcript->count;
            start = at + 1u;
        }
    }

    // the items: a `$` or a `+` starts one
    for (size_t at = 0u; at < _transcript->count; ++at)
    {
        const char kind =
            d_internal_bitwisedom_cli_kind(&_transcript->lines[at]);

        // a line that starts no item: passed over
        if ( (kind != '$') &&
             (kind != '+') )
        {
            continue;
        }

        struct dj_tests_bitwisedom_item* const item =
            &_transcript->items[_transcript->items_n++];

        item->first   = at;
        item->command = (kind == '$');
        item->end     = at + 1u;

        // a file: its `|` lines; a command: up to the next `$` or `+`
        while (item->end < _transcript->count)
        {
            const char next =
                d_internal_bitwisedom_cli_kind(&_transcript->lines[item->end]);

            // a file ends at its first line that is not `|`
            if ( (!item->command) &&
                 (next != '|') )
            {
                break;
            }

            // a command ends at the next command or file
            if ( (item->command) &&
                 ( (next == '$') ||
                   (next == '+') ) )
            {
                break;
            }

            ++item->end;
        }
    }

    return true;
}

/**
 * @brief Gives a transcript's memory back.
 *
 * @param[in,out] _transcript  the transcript.
 */
static
void
d_internal_bitwisedom_cli_release(
    struct dj_tests_bitwisedom_transcript* _transcript
)
{
    // each command's output
    for (size_t at = 0u; at < _transcript->items_n; ++at)
    {
        d_tests_bitwisedom_text_free(&_transcript->items[at].output);
        d_tests_bitwisedom_text_free(&_transcript->items[at].error);
    }

    D_CFG_FILE_FREE(_transcript->text);
    free(_transcript->lines);
    free(_transcript->items);

    return;
}


//==============================================================================
// 2.  RUNNING A TRANSCRIPT
//==============================================================================

/**
 * @brief Splits a command into its words, as CMake's UNIX_COMMAND splits
 *        one.
 *
 * @param[in]  _command  the command.
 * @param[in]  _length   its length.
 * @param[out] _storage  receives the words, each ended by a NUL.
 * @param[out] _starts   receives where each word starts in `_storage`; room
 *                       for D_TESTS_BITWISEDOM_WORDS_MAX.
 * @return how many words; 0 for none, too many, or no memory.
 *
 * Words are separated by blanks outside quotes. A single quote keeps every
 * byte to the next one as it is; a double quote keeps every byte to the next
 * one, a backslash taking the byte after it as it is; outside quotes, a
 * backslash takes the byte after it as it is too. A pair of quotes with
 * nothing between them is an empty word.
 */
static
size_t
d_internal_bitwisedom_cli_split(
    const char*                      _command,
    size_t                           _length,
    struct dj_tests_bitwisedom_text* _storage,
    size_t*                          _starts
)
{
    size_t count   = 0u;
    char   quote   = '\0';
    bool   in_word = false;
    bool   held    = true;

    // each byte, by the quote it is in
    for (size_t at = 0u;
         ( (held) &&
           (at <= _length) );
         ++at)
    {
        const char byte  = (at < _length) ? _command[at] : '\0';
        const bool blank = ( (byte == ' ')   ||
                             (byte == '\t')  ||
                             (byte == '\0') );

        // a word ends at a blank outside quotes, or at the end
        if ( (quote == '\0') &&
             (blank) )
        {
            // a word open: it ends here
            if (in_word)
            {
                held    = d_tests_bitwisedom_text_add(_storage,
                                                      "",
                                                      1u);
                in_word = false;
            }

            continue;
        }

        // a word starts here
        if (!in_word)
        {
            // no room for another word
            if (count == D_TESTS_BITWISEDOM_WORDS_MAX)
            {
                return 0u;
            }

            _starts[count++] = _storage->length;
            in_word          = true;
        }

        // a quote opened or closed, a backslash's byte, or a byte
        if ( (quote == '\0') &&
             ( (byte == '\'') ||
               (byte == '"') ) )
        {
            quote = byte;
        }
        else if (byte == quote)
        {
            quote = '\0';
        }
        else if ( (byte == '\\')   &&
                  (quote != '\'')  &&
                  (at + 1u < _length) )
        {
            ++at;
            held = d_tests_bitwisedom_text_add(_storage,
                                               _command + at,
                                               1u);
        }
        else
        {
            held = d_tests_bitwisedom_text_add(_storage,
                                               &byte,
                                               1u);
        }
    }

    return (held) ? count : 0u;
}

/**
 * @brief Writes a file of a transcript in the work directory: its `|`
 *        lines, each with its newline.
 *
 * @param[in] _transcript  the transcript.
 * @param[in] _item        the file.
 * @return whether it was written; a failure is a failed check, noted.
 */
static
bool
d_internal_bitwisedom_cli_file(
    const struct dj_tests_bitwisedom_transcript* _transcript,
    const struct dj_tests_bitwisedom_item*       _item
)
{
    struct dj_tests_bitwisedom_text path = {0};
    struct dj_tests_bitwisedom_text text = {0};
    const struct dj_tests_bitwisedom_line* const name =
        &_transcript->lines[_item->first];
    bool                            held = true;

    // its path: the work directory, then its name
    held = ( (d_tests_bitwisedom_text_add(&path,
                                          _transcript->work,
                                          strlen(_transcript->work)))  &&
             (d_tests_bitwisedom_text_add(&path,
                                          "/",
                                          1u))                         &&
             (name->length > 2u)                                       &&
             (d_tests_bitwisedom_text_add(&path,
                                          name->text + 2,
                                          name->length - 2u)) );

    // its text, a line at a time
    for (size_t at = _item->first + 1u;
         ( (held) &&
           (at < _item->end) );
         ++at)
    {
        held = d_internal_bitwisedom_cli_rest(&text,
                                              &_transcript->lines[at]);
    }

    // its directory, then itself
    if (held)
    {
        char* const directory = (char*)malloc(path.length + 2u);

        held = ( (directory != NULL)                         &&
                 (d_path_dirname(path.data,
                                 directory,
                                 path.length + 2u) != NULL)  &&
                 (d_dir_create_parents(directory,
                                       0755u) == 0)          &&
                 (d_file_write_all(path.data,
                                   text.data,
                                   text.length) == 0) );
        free(directory);
    }

    (void)d_test_suite_require(held,
                               "a transcript's file was written",
                               __FILE__,
                               __LINE__);

    // not written: the note says which
    if (!held)
    {
        (void)d_test_suite_note_current("%s:%lu: cannot write %s",
                                        _transcript->path,
                                        (unsigned long)(_item->first + 1u),
                                        (path.data == NULL) ? "" : path.data);
    }

    d_tests_bitwisedom_text_free(&path);
    d_tests_bitwisedom_text_free(&text);

    return held;
}

/**
 * @brief Reads what a command wrote to one of its files, with the work
 *        directory's path dropped wherever it stands before a `/`.
 *
 * @param[in]  _path  the file.
 * @param[in]  _work  the work directory.
 * @param[out] _text  receives what it wrote, with every CR before an LF
 *                    taken out.
 * @return whether it was read, and there was memory for it.
 */
static
bool
d_internal_bitwisedom_cli_written(
    const char*                      _path,
    const char*                      _work,
    struct dj_tests_bitwisedom_text* _text
)
{
    struct dj_tests_bitwisedom_text prefix = {0};
    size_t                          size   = 0u;
    char* const                     bytes  = (char*)d_file_read_all(_path,
                                                                    &size);
    bool                            held   = (bytes != NULL);

    // the prefix dropped: the work directory, then a slash
    held = ( (held)                                        &&
             (d_tests_bitwisedom_text_add(&prefix,
                                          _work,
                                          strlen(_work)))  &&
             (d_tests_bitwisedom_text_add(&prefix,
                                          "/",
                                          1u)) );

    // nothing yet is the empty text, not a NULL one
    held = ( (held) &&
             (d_tests_bitwisedom_text_add(_text,
                                          "",
                                          0u)) );

    // each byte, the prefix dropped where it stands, and a CR before an LF
    for (size_t at = 0u;
         ( (held) &&
           (at < size) ); )
    {
        // the work directory's prefix: dropped
        if ( (size - at >= prefix.length) &&
             (memcmp(bytes + at,
                     prefix.data,
                     prefix.length) == 0) )
        {
            at += prefix.length;

            continue;
        }

        // any byte but a CR before an LF: kept
        if ( (bytes[at] != '\r')  ||
             (at + 1u == size)    ||
             (bytes[at + 1u] != '\n') )
        {
            held = d_tests_bitwisedom_text_add(_text,
                                               bytes + at,
                                               1u);
        }

        ++at;
    }

    D_CFG_FILE_FREE(bytes);
    d_tests_bitwisedom_text_free(&prefix);

    return held;
}

/**
 * @brief Runs a command of a transcript, and compares what it did with what
 *        the transcript says.
 *
 * @param[in,out] _transcript  the transcript.
 * @param[in,out] _item        the command; what it did is kept in it.
 * @param[in]     _updating    whether the update mode is on: a difference
 *                             is kept for the update, not checked.
 * @return whether it did as the transcript says.
 */
static
bool
d_internal_bitwisedom_cli_command(
    struct dj_tests_bitwisedom_transcript* _transcript,
    struct dj_tests_bitwisedom_item*       _item,
    bool                                   _updating
)
{
    struct dj_tests_bitwisedom_text words    = {0};
    struct dj_tests_bitwisedom_text input    = {0};
    struct dj_tests_bitwisedom_text want_out = {0};
    struct dj_tests_bitwisedom_text want_err = {0};
    struct dj_tests_bitwisedom_text home     = {0};
    struct dj_tests_bitwisedom_text files    = {0};
    struct dj_tests_bitwisedom_run  run      = {0};

    size_t      starts[D_TESTS_BITWISEDOM_WORDS_MAX]     = {0};
    const char* argv[D_TESTS_BITWISEDOM_WORDS_MAX + 1u]  = {0};
    const char* set[D_TESTS_BITWISEDOM_CLI_SET_MAX + 1u] = {0};
    char        want_status[32]                          = "0";
    char        name[D_TESTS_BITWISEDOM_CLI_NAME_MAX]    = {0};

    const struct dj_tests_bitwisedom_line* const line =
        &_transcript->lines[_item->first];
    size_t                                       sets    = 0u;
    bool                                         held    = true;
    int                                          started = -1;

    // its words: a program the transcripts run, then its arguments
    const size_t count = d_internal_bitwisedom_cli_split(line->text + 2,
                                                         (line->length > 2u)
                                                             ? line->length - 2u
                                                             : 0u,
                                                         &words,
                                                         starts);

    (void)snprintf(name,
                   sizeof(name),
                   "%s:%lu: %.*s",
                   _transcript->path,
                   (unsigned long)(_item->first + 1u),
                   (int)line->length,
                   line->text);

    // its program, by the path the runner was given, and its arguments
    if (count > 0u)
    {
        const char* const program = words.data + starts[0];

        argv[0] = (strcmp(program,
                          "bitwisedom") == 0)
                      ? d_tests_bitwisedom_value("BITWISEDOM")
                  : (strcmp(program,
                            "bitwisedom-gen") == 0)
                      ? d_tests_bitwisedom_value("BITWISEDOM_GEN")
                      : NULL;

        // its arguments, after it
        for (size_t at = 1u; at < count; ++at)
        {
            argv[at] = words.data + starts[at];
        }
    }

    const bool known = (argv[0] != NULL);

    // a program the transcripts do not run: the command fails
    if (!d_test_suite_require(known,
                              "the command is one the transcripts run",
                              __FILE__,
                              __LINE__))
    {
        (void)d_test_suite_note_current("%s",
                                        name);
        d_tests_bitwisedom_text_free(&words);

        return false;
    }

    // the home every command has, and the width
    held = ( (d_tests_bitwisedom_text_add(&home,
                                          "XDG_CONFIG_HOME=",
                                          16u))                        &&
             (d_tests_bitwisedom_text_add(&home,
                                          _transcript->work,
                                          strlen(_transcript->work)))  &&
             (d_tests_bitwisedom_text_add(&home,
                                          "\nHOME=",
                                          6u))                         &&
             (d_tests_bitwisedom_text_add(&home,
                                          _transcript->work,
                                          strlen(_transcript->work)))  &&
             (d_tests_bitwisedom_text_add(&home,
                                          "\nAPPDATA=",
                                          9u))                         &&
             (d_tests_bitwisedom_text_add(&home,
                                          _transcript->work,
                                          strlen(_transcript->work))) );

    // the three, each its own string
    for (size_t at = 0u;
         ( (held) &&
           (at < home.length) );
         ++at)
    {
        // a line's start: a variable to set
        if ( (at == 0u) ||
             (home.data[at - 1u] == '\0') )
        {
            set[sets++] = home.data + at;
        }

        // a line's end: its string ended
        if (home.data[at] == '\n')
        {
            home.data[at] = '\0';
        }
    }

    set[sets++] = D_TESTS_BITWISEDOM_CLI_COLUMNS;

    // its lines: input, what it should write and exit with, its variables
    for (size_t at = _item->first + 1u;
         ( (held) &&
           (at < _item->end) );
         ++at)
    {
        const struct dj_tests_bitwisedom_line* const each =
            &_transcript->lines[at];
        const char                                   kind =
            d_internal_bitwisedom_cli_kind(each);

        switch (kind)
        {
            // what it reads, writes and exits with
            case '<':
                held = d_internal_bitwisedom_cli_rest(&input,
                                                      each);
                break;

            case '>':
                held = d_internal_bitwisedom_cli_rest(&want_out,
                                                      each);
                break;

            case '!':
                held = d_internal_bitwisedom_cli_rest(&want_err,
                                                      each);
                break;

            case '?':
                (void)snprintf(want_status,
                               sizeof(want_status),
                               "%.*s",
                               (each->length > 2u)
                                   ? (int)(each->length - 2u)
                                   : 0,
                               each->text + 2);
                break;

            // a variable, its text a NUL-ended string of its own
            case '=':
                // no room, or no variable: the command fails
                if ( (sets == D_TESTS_BITWISEDOM_CLI_SET_MAX) ||
                     (each->length <= 2u) )
                {
                    held = false;
                    break;
                }

                set[sets++] = each->text + 2;
                ((char*)each->text)[each->length] = '\0';
                break;

            // a comment
            case '#':
            case ' ':
                break;

            default:
                held = d_test_suite_require(false,
                                            "every line is one a "
                                            "transcript holds",
                                            __FILE__,
                                            __LINE__);
                (void)d_test_suite_note_current("%s:%lu: %.*s",
                                                _transcript->path,
                                                (unsigned long)(at + 1u),
                                                (int)each->length,
                                                each->text);
                break;
        }
    }

    // where it reads and writes: files beside the work directory
    const size_t base = files.length;

    held = ( (held)                                                    &&
             (d_tests_bitwisedom_text_add(&files,
                                          _transcript->work,
                                          strlen(_transcript->work)))  &&
             (d_tests_bitwisedom_text_add(&files,
                                          ".stdin",
                                          7u))                         &&
             (d_tests_bitwisedom_text_add(&files,
                                          _transcript->work,
                                          strlen(_transcript->work)))  &&
             (d_tests_bitwisedom_text_add(&files,
                                          ".stdout",
                                          8u))                         &&
             (d_tests_bitwisedom_text_add(&files,
                                          _transcript->work,
                                          strlen(_transcript->work)))  &&
             (d_tests_bitwisedom_text_add(&files,
                                          ".stderr",
                                          8u)) );

    const char* const in_path  = files.data + base;
    const char* const out_path = (held)
                                     ? in_path + strlen(in_path) + 1u
                                     : NULL;
    const char* const err_path = (held)
                                     ? out_path + strlen(out_path) + 1u
                                     : NULL;

    // its input written, then the run
    held = ( (held) &&
             (d_file_write_all(in_path,
                               input.data,
                               input.length) == 0) );

    // the program started, reading and writing its files
    if (held)
    {
        run.prefix = d_tests_bitwisedom_value("EMULATOR");
        run.argv   = argv;
        run.work   = _transcript->work;
        run.input  = in_path;
        run.output = out_path;
        run.error  = err_path;
        run.set    = set;
        run.unset  = dj_internal_tests_bitwisedom_cli_unset;

        started = d_tests_bitwisedom_run(&run,
                                         &_item->status);
    }

    held = ( (held)                                               &&
             (started == 0)                                       &&
             (d_internal_bitwisedom_cli_written(out_path,
                                                _transcript->work,
                                                &_item->output))  &&
             (d_internal_bitwisedom_cli_written(err_path,
                                                _transcript->work,
                                                &_item->error)) );

    // it did not run: nothing to compare
    if (!d_test_suite_require(held,
                              "the command ran",
                              __FILE__,
                              __LINE__))
    {
        (void)d_test_suite_note_current("%s",
                                        name);
    }

    char said_status[32] = {0};

    (void)snprintf(said_status,
                   sizeof(said_status),
                   "%d",
                   _item->status);

    // what it did against what the transcript says
    _item->differs = ( (held) &&
                       ( (_item->output.length != want_out.length)  ||
                         (_item->error.length != want_err.length)   ||
                         (strcmp(said_status,
                                 want_status) != 0)                 ||
                         (memcmp(_item->output.data,
                                 (want_out.data == NULL) ? "" : want_out.data,
                                 want_out.length) != 0)             ||
                         (memcmp(_item->error.data,
                                 (want_err.data == NULL) ? "" : want_err.data,
                                 want_err.length) != 0) ) );

    // compared, unless the update rewrites it
    if ( (held) &&
         ( (!_updating) ||
           (!_item->differs) ) )
    {
        char check[D_TESTS_BITWISEDOM_CLI_NAME_MAX + 32] = {0};

        (void)snprintf(check,
                       sizeof(check),
                       "%s: standard output",
                       name);

        // its standard output, as the transcript's
        if (!D_TEST_CHECK_TEXT(NULL,
                               check,
                               d_test_text_buffer(_item->output.data,
                                                  _item->output.length),
                               d_test_text_buffer(want_out.data,
                                                  want_out.length)))
        {
            held = false;
        }

        (void)snprintf(check,
                       sizeof(check),
                       "%s: standard error",
                       name);

        // its standard error, as the transcript's
        if (!D_TEST_CHECK_TEXT(NULL,
                               check,
                               d_test_text_buffer(_item->error.data,
                                                  _item->error.length),
                               d_test_text_buffer(want_err.data,
                                                  want_err.length)))
        {
            held = false;
        }

        (void)snprintf(check,
                       sizeof(check),
                       "%s: status",
                       name);

        // its status, as the transcript's
        if (!D_TEST_CHECK_TEXT(NULL,
                               check,
                               d_test_text_cstr(said_status),
                               d_test_text_cstr(want_status)))
        {
            held = false;
        }
    }

    d_tests_bitwisedom_text_free(&words);
    d_tests_bitwisedom_text_free(&input);
    d_tests_bitwisedom_text_free(&want_out);
    d_tests_bitwisedom_text_free(&want_err);
    d_tests_bitwisedom_text_free(&home);
    d_tests_bitwisedom_text_free(&files);

    return held;
}


//==============================================================================
// 3.  UPDATING A TRANSCRIPT
//==============================================================================

/**
 * @brief Adds lines of one kind to a transcript's text: each line of what a
 *        command wrote, after its kind.
 *
 * @param[in,out] _out      the transcript's text.
 * @param[in]     _kind     the kind: `>` or `!`.
 * @param[in]     _written  what the command wrote.
 * @param[in]     _end      the line end the transcript has.
 * @return whether there was memory for them.
 *
 * An empty line is the kind alone. Bytes after the last newline, which a
 * transcript cannot hold, are written as a line of their own.
 */
static
bool
d_internal_bitwisedom_cli_put(
    struct dj_tests_bitwisedom_text*       _out,
    char                                   _kind,
    const struct dj_tests_bitwisedom_text* _written,
    const char*                            _end
)
{
    size_t start = 0u;
    bool   held  = true;

    // each line, up to its newline
    for (size_t at = 0u;
         ( (held) &&
           (at < _written->length) );
         ++at)
    {
        const bool ends = ( (_written->data[at] == '\n') ||
                            (at + 1u == _written->length) );

        // not a line's end yet
        if (!ends)
        {
            continue;
        }

        const size_t stop = (_written->data[at] == '\n') ? at : at + 1u;

        held = ( (d_tests_bitwisedom_text_add(_out,
                                              &_kind,
                                              1u))                    &&
                 ( (stop == start) ||
                   ( (d_tests_bitwisedom_text_add(_out,
                                                  " ",
                                                  1u)) &&
                     (d_tests_bitwisedom_text_add(_out,
                                                  _written->data + start,
                                                  stop - start)) ) )  &&
                 (d_tests_bitwisedom_text_add(_out,
                                              _end,
                                              strlen(_end))) );
        start = at + 1u;
    }

    return held;
}

/**
 * @brief Adds a command's new output lines to a transcript's text.
 *
 * @param[in,out] _out        the transcript's text.
 * @param[in]     _item       the command.
 * @param[in]     _said       whether it had a `?` line.
 * @param[in]     _end        the line end the transcript has.
 * @return whether there was memory for them.
 */
static
bool
d_internal_bitwisedom_cli_outputs(
    struct dj_tests_bitwisedom_text*       _out,
    const struct dj_tests_bitwisedom_item* _item,
    bool                                   _said,
    const char*                            _end
)
{
    char status[48] = {0};

    (void)snprintf(status,
                   sizeof(status),
                   "? %d%s",
                   _item->status,
                   _end);

    return ( (d_internal_bitwisedom_cli_put(_out,
                                            '>',
                                            &_item->output,
                                            _end))  &&
             (d_internal_bitwisedom_cli_put(_out,
                                            '!',
                                            &_item->error,
                                            _end))  &&
             ( ( (_item->status == 0) &&
                 (!_said) ) ||
               (d_tests_bitwisedom_text_add(_out,
                                            status,
                                            strlen(status))) ) );
}

/**
 * @brief Writes a transcript back with each command that differs given what
 *        it did, and says so.
 *
 * @param[in] _transcript  the transcript, run.
 * @return whether it was written; either way the check fails, noted
 *         "updated" when it was.
 *
 * A command that differs has its `>`, `!` and `?` lines left out, and what
 * it did put where the first of them stood; with none, after its last
 * `$`, `<` or `=` line, ahead of any comment that follows. Every other line
 * is written as it was.
 */
static
bool
d_internal_bitwisedom_cli_update(
    const struct dj_tests_bitwisedom_transcript* _transcript
)
{
    struct dj_tests_bitwisedom_text out  = {0};
    const char* const               end  = (_transcript->crlf) ? "\r\n" : "\n";
    bool                            held = true;
    size_t                          next = 0u;

    // each item, and the lines before it as they are
    for (size_t at = 0u;
         ( (held) &&
           (at <= _transcript->items_n) );
         ++at)
    {
        const struct dj_tests_bitwisedom_item* const item =
            (at < _transcript->items_n) ? &_transcript->items[at] : NULL;
        const size_t                                 stop =
            (item == NULL) ? _transcript->count : item->end;
        size_t                                       place = stop;
        bool                                         said  = false;

        // where a command that differs takes its new lines
        if ( (item != NULL)   &&
             (item->command)  &&
             (item->differs) )
        {
            size_t after = item->first + 1u;

            // each line of the command's
            for (size_t each = item->first + 1u; each < item->end; ++each)
            {
                const char kind =
                    d_internal_bitwisedom_cli_kind(&_transcript->lines[each]);

                // an output line: the first one is the place
                if ( (kind == '>')  ||
                     (kind == '!')  ||
                     (kind == '?') )
                {
                    place = (place == stop) ? each : place;
                    said  = ( (said) ||
                              (kind == '?') );
                }

                // input or a variable: the place, failing an output line, is
                // after it
                if ( (kind == '<') ||
                     (kind == '=') )
                {
                    after = each + 1u;
                }
            }

            place = (place == stop) ? after : place;
        }

        // the lines, the command's old output left out and its new put in
        for (size_t each = next;
             ( (held) &&
               (each < stop) );
             ++each)
        {
            const struct dj_tests_bitwisedom_line* const line =
                &_transcript->lines[each];
            const char                                   kind =
                d_internal_bitwisedom_cli_kind(line);
            const bool                                   ours =
                ( (item != NULL)   &&
                  (item->command)  &&
                  (item->differs)  &&
                  (each > item->first) );

            // the place: the new output lines
            if ( (ours) &&
                 (each == place) )
            {
                held = d_internal_bitwisedom_cli_outputs(&out,
                                                         item,
                                                         said,
                                                         end);
            }

            // an old output line: left out
            if ( (ours) &&
                 ( (kind == '>')  ||
                   (kind == '!')  ||
                   (kind == '?') ) )
            {
                continue;
            }

            held = ( (held)                                       &&
                     (d_tests_bitwisedom_text_add(&out,
                                                  line->text,
                                                  line->length))  &&
                     ( ( (each + 1u == _transcript->count) &&
                         (!_transcript->last) ) ||
                       (d_tests_bitwisedom_text_add(&out,
                                                    end,
                                                    strlen(end))) ) );
        }

        // new lines that go at the end of the command
        if ( (held)           &&
             (item != NULL)   &&
             (item->command)  &&
             (item->differs)  &&
             (place == stop) )
        {
            held = d_internal_bitwisedom_cli_outputs(&out,
                                                     item,
                                                     said,
                                                     end);
        }

        next = stop;
    }

    held = ( (held) &&
             (d_file_write_all(_transcript->path,
                               out.data,
                               out.length) == 0) );
    d_tests_bitwisedom_text_free(&out);

    // a failed check either way: updated, or not written
    if (held)
    {
        return d_test_suite_check_updated(NULL,
                                          "the transcript",
                                          _transcript->path);
    }

    (void)d_test_suite_require(false,
                               "the updated transcript was written",
                               __FILE__,
                               __LINE__);
    (void)d_test_suite_note_current("cannot write %s",
                                    _transcript->path);

    return false;
}


//==============================================================================
// 4.  THE CHECK
//==============================================================================

/*
d_tests_bitwisedom_cli
  The work directory is made afresh; then each command and file in order,
every command run whatever came before it.
  Tests the following:
  - each command's standard output, standard error and exit status are the
    transcript's
  - a file the transcript writes is in place for the commands after it
*/
bool
d_tests_bitwisedom_cli(void)
{
    struct dj_tests_bitwisedom_transcript transcript = {0};
    const bool                            updating   =
        d_test_suite_updating(NULL);
    bool                                  ready      = true;
    bool                                  held       = true;
    bool                                  changed    = false;
    size_t                                commands   = 0u;

    transcript.path = d_tests_bitwisedom_value("TRANSCRIPT");
    transcript.work = d_tests_bitwisedom_value("WORK");

    // the work directory, empty
    ready = ( (d_dir_remove_all(transcript.work) == 0) &&
              (d_dir_create_parents(transcript.work,
                                    0755u) == 0) );
    ready = d_test_suite_require(ready,
                                 "the work directory was made",
                                 __FILE__,
                                 __LINE__);

    ready = ( (ready) &&
              (d_internal_bitwisedom_cli_read(&transcript)) );
    held  = ready;

    // each command run, and each file written, in order
    for (size_t at = 0u;
         ( (ready) &&
           (at < transcript.items_n) );
         ++at)
    {
        struct dj_tests_bitwisedom_item* const item = &transcript.items[at];

        // a file: written before the commands after it
        if (!item->command)
        {
            // not written: the check fails, and the commands still run
            if (!d_internal_bitwisedom_cli_file(&transcript,
                                                item))
            {
                held = false;
            }

            continue;
        }

        ++commands;

        // a command: run and compared
        if (!d_internal_bitwisedom_cli_command(&transcript,
                                               item,
                                               updating))
        {
            held = false;
        }

        // it differs: the update has a command to rewrite
        if (item->differs)
        {
            changed = true;
        }
    }

    // the transcript rewritten, where the update mode is on and it differs
    if ( (updating) &&
         (changed) )
    {
        // not rewritten: the check fails
        if (!d_internal_bitwisedom_cli_update(&transcript))
        {
            held = false;
        }
    }

    (void)d_test_suite_note_current("%lu commands, %s",
                                    (unsigned long)commands,
                                    transcript.path);
    d_internal_bitwisedom_cli_release(&transcript);

    return held;
}
