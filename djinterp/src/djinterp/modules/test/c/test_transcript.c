/*******************************************************************************
* djinterp [test]                                              test_transcript.c
*
* Transcripts (test_transcript.h): a file of commands and the output each
* should print, run by a shell as one test. The file is read into its lines
* and judged well formed before any command runs: each output line's marks
* read, its escapes decoded, its regex compiled. The commands are written
* into one script, each followed by a line that gives, after a mark of the
* check's own, the command's number and its status; the shell runs it in a
* directory of the check's own, through the process pipe (file_pipe.h), and
* what it printed is cut at the marks into each command's output.
*   A command's lines are matched against what it printed, line for line;
* where they differ, the two are aligned by their longest common run, so a
* line that still matches is shown, and written back, as it was written, and
* the rest as it was printed, escaped where a line could not be read back
* plainly.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/modules/test/c/test_transcript.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.27
*                                                            revised: 2026.12.28
*******************************************************************************/
#include "../../../../../inc/djinterp/modules/test/c/test_transcript.h"  // corresponding header
// std
#include <errno.h>   // errno, EEXIST, EINTR
#include <stdarg.h>  // va_list, va_start, va_end
#include <stdio.h>   // FILE, fread, ferror, clearerr, snprintf, vsnprintf
#include <stdlib.h>  // malloc, calloc, realloc, free, qsort
#include <string.h>  // memchr, memcmp, memcpy, strchr, strcmp, strlen
#include <time.h>    // time, clock
// djinterp
#include "../../../../../inc/djinterp/c/dstdlib.h"            // d_getenv_dup
#include "../../../../../inc/djinterp/c/filesys/file_dir.h"   // d_dir_*
#include "../../../../../inc/djinterp/c/filesys/file_io.h"    // d_file_read_all
#include "../../../../../inc/djinterp/c/filesys/file_pipe.h"  // d_pipe_*
#include "../../../../../inc/djinterp/c/filesys/file_stat.h"  // d_file_is_regular
#include "../../../../../inc/djinterp/c/string_fn.h"          // d_strerror_r
#include "../../../../../inc/djinterp/c/util/dregex.h"        // d_regex_*
#include "../../../../../inc/djinterp/config/c/filesys/cfg_file_common.h"  // FREE
#include "../../../../../inc/djinterp/modules/test/c/test_fault.h"     // bypass
#include "../../../../../inc/djinterp/modules/test/c/test_scope.h"     // temp dir
#include "../../../../../inc/djinterp/modules/test/c/test_snapshot.h"  // modes


/*
TABLE OF CONTENTS
=================
1.  THE PIECES
    ----------
    1.  Limits
    2.  Bytes that grow
    3.  Paths
2.  READING A TRANSCRIPT
    --------------------
    1.  Its lines
    2.  An output line
    3.  The whole
3.  THE SHELL
    ---------
4.  RUNNING
    -------
    1.  The script
    2.  A directory of its own
    3.  The pipe
5.  MATCHING
    --------
    1.  A line
    2.  What a command printed
    3.  Aligning
    4.  A line printed, written
6.  SETTLING
    --------
    1.  Each command
    2.  The transcript written again
    3.  The checks
7.  THE CHECK
    ---------
8.  A FOLDER OF TRANSCRIPTS
    -----------------------
*/


//==============================================================================
// 1.  THE PIECES
//==============================================================================

// 1.1    Limits
//------------------------------------------------------------------------------
// D_INTERNAL_TEST_TRANSCRIPT_LABEL
//   constant: the bytes of a command's first line its check's name shows.
#define D_INTERNAL_TEST_TRANSCRIPT_LABEL       96

// D_INTERNAL_TEST_TRANSCRIPT_OUTPUT_MAX
//   constant: the bytes of the shell's output kept; past them it is read and
// dropped, and the check says so.
#define D_INTERNAL_TEST_TRANSCRIPT_OUTPUT_MAX  ((size_t)64u << 20)

// D_INTERNAL_TEST_TRANSCRIPT_ALIGN_MAX
//   constant: the cells one command's alignment may take; past them its
// lines are matched by their places.
#define D_INTERNAL_TEST_TRANSCRIPT_ALIGN_MAX   ((size_t)1u << 20)

// D_INTERNAL_TEST_TRANSCRIPT_PATH
//   constant: the room for a path.
#define D_INTERNAL_TEST_TRANSCRIPT_PATH        1024

// D_INTERNAL_TEST_TRANSCRIPT_DIRS
//   constant: the directories transcript-1 to transcript-N a check tries in
// its scope's own directory before it gives up.
#define D_INTERNAL_TEST_TRANSCRIPT_DIRS        1000u

// D_INTERNAL_TEST_TRANSCRIPT_WHY
//   constant: the room for a reason.
#define D_INTERNAL_TEST_TRANSCRIPT_WHY         320

// D_INTERNAL_TEST_TRANSCRIPT_SHELL
//   constant: the room for a shell's text.
#define D_INTERNAL_TEST_TRANSCRIPT_SHELL       260

// D_INTERNAL_TEST_TRANSCRIPT_NONE
//   constant: no line, no offset.
#define D_INTERNAL_TEST_TRANSCRIPT_NONE        ((size_t)-1)

// 1.2    Bytes that grow
//------------------------------------------------------------------------------
// dj_internal_test_transcript_bytes
//   struct: bytes that grow as they are put, NUL-terminated; failed once
// memory ran out, and then nothing more is put.
struct dj_internal_test_transcript_bytes
{
    char*  bytes;
    size_t length;
    size_t capacity;
    bool   failed;
};

/**
 * @brief Puts bytes at the end, NUL-terminated after them.
 *
 * @param[in,out] _out     the bytes.
 * @param[in]     _bytes   what to put; may be `NULL` when `_length` is 0.
 * @param[in]     _length  how many.
 */
static
void
d_internal_test_transcript_put(
    struct dj_internal_test_transcript_bytes* _out,
    const char*                               _bytes,
    size_t                                    _length
)
{
    // nothing more once memory ran out, or past what size_t holds
    if ( (_out->failed) ||
         (_length > ((size_t)-1) - _out->length - 1u) )
    {
        _out->failed = true;

        return;
    }

    // room for them and the NUL
    if (_out->length + _length + 1u > _out->capacity)
    {
        size_t capacity = (_out->capacity) ? _out->capacity : 256u;

        while (capacity < _out->length + _length + 1u)
        {
            // doubling would pass size_t: no room
            if (capacity > ((size_t)-1) / 2u)
            {
                _out->failed = true;

                return;
            }

            capacity *= 2u;
        }

        char* const grown = (char*)realloc(_out->bytes,
                                           capacity);

        // no memory
        if (!grown)
        {
            _out->failed = true;

            return;
        }

        _out->bytes    = grown;
        _out->capacity = capacity;
    }

    // the bytes, then the NUL
    if (_length)
    {
        memcpy(_out->bytes + _out->length,
               _bytes,
               _length);
    }

    _out->length              += _length;
    _out->bytes[_out->length]  = '\0';

    return;
}

#if D_FILE_PIPE_IS_AVAILABLE
/**
 * @brief Puts a terminated text at the end.
 *
 * @param[in,out] _out   the bytes.
 * @param[in]     _text  the text.
 */
static
void
d_internal_test_transcript_put_text(
    struct dj_internal_test_transcript_bytes* _out,
    const char*                               _text
)
{
    d_internal_test_transcript_put(_out,
                                   _text,
                                   strlen(_text));

    return;
}

/**
 * @brief Puts a number at the end, in decimal.
 *
 * @param[in,out] _out     the bytes.
 * @param[in]     _number  the number.
 */
static
void
d_internal_test_transcript_put_number(
    struct dj_internal_test_transcript_bytes* _out,
    size_t                                    _number
)
{
    char digits[32] = {0};

    (void)snprintf(digits,
                   sizeof(digits),
                   "%zu",
                   _number);
    d_internal_test_transcript_put_text(_out,
                                        digits);

    return;
}
#endif  // D_FILE_PIPE_IS_AVAILABLE

// 1.3    Paths
//------------------------------------------------------------------------------
/**
 * @brief Whether a path is absolute, by either system's spelling: from a
 *        root, a share, or a drive's root.
 *
 * @param[in] _path  the path.
 * @return `true` when absolute.
 */
static
bool
d_internal_test_transcript_absolute(
    const char* _path
)
{
    const bool drive = ( ( ( (_path[0] >= 'A') &&
                             (_path[0] <= 'Z') ) ||
                           ( (_path[0] >= 'a') &&
                             (_path[0] <= 'z') ) ) &&
                         (_path[1] == ':') );

    return ( (_path[0] == '/')   ||
             (_path[0] == '\\')  ||
             ( (drive) &&
               ( (_path[2] == '/') ||
                 (_path[2] == '\\') ) ) );
}

/**
 * @brief Where a path's last separator is, by either system's spelling.
 *
 * @param[in] _path  the path.
 * @return its offset, or D_INTERNAL_TEST_TRANSCRIPT_NONE for none.
 */
static
size_t
d_internal_test_transcript_last_separator(
    const char* _path
)
{
    size_t last = D_INTERNAL_TEST_TRANSCRIPT_NONE;

    for (size_t i = 0u; _path[i] != '\0'; ++i)
    {
        // a separator, of either system
        if ( (_path[i] == '/') ||
             (_path[i] == '\\') )
        {
            last = i;
        }
    }

    return last;
}

/**
 * @brief A path's directory: up to its last separator, the root's own kept
 *        (/, C:\), or "." for a path with none.
 *
 * @param[in]  _path  the path.
 * @param[out] _out   receives the directory, terminated.
 * @param[in]  _size  its room.
 * @return `true` when it fits.
 */
static
bool
d_internal_test_transcript_dir_of(
    const char* _path,
    char*       _out,
    size_t      _size
)
{
    const size_t last   = d_internal_test_transcript_last_separator(_path);
    size_t       length = 0u;

    // no separator: the working directory
    if (last == D_INTERNAL_TEST_TRANSCRIPT_NONE)
    {
        return (snprintf(_out,
                         _size,
                         ".") == 1);
    }

    // the root's separator stays, as does a drive's
    length = (last == 0u)                         ? 1u
           : ( (last == 2u) && (_path[1] == ':') ) ? 3u
                                                  : last;

    // no room
    if (length + 1u > _size)
    {
        return false;
    }

    memcpy(_out,
           _path,
           length);
    _out[length] = '\0';

    return true;
}

/**
 * @brief A transcript's path: as it is when absolute or when no source names
 *        it, else read from the source's directory.
 *
 * @param[in]  _path  the transcript, as named.
 * @param[in]  _file  the source that names it; may be `NULL`.
 * @param[out] _out   receives the path, terminated.
 * @param[in]  _size  its room.
 * @return `true` when it fits.
 */
static
bool
d_internal_test_transcript_resolve(
    const char* _path,
    const char* _file,
    char*       _out,
    size_t      _size
)
{
    char dir[D_INTERNAL_TEST_TRANSCRIPT_PATH] = {0};

    // as it is
    if ( (!_file)                                      ||
         (d_internal_test_transcript_absolute(_path))  ||
         (d_internal_test_transcript_last_separator(_file) ==
          D_INTERNAL_TEST_TRANSCRIPT_NONE) )
    {
        return (snprintf(_out,
                         _size,
                         "%s",
                         _path) < (int)_size);
    }

    // in the source's directory
    return ( (d_internal_test_transcript_dir_of(_file,
                                                dir,
                                                sizeof(dir))) &&
             (d_dir_entry_path(_out,
                               _size,
                               dir,
                               _path) != NULL) );
}

#if D_FILE_PIPE_IS_AVAILABLE
/**
 * @brief A path made absolute, from the working directory where it is not.
 *
 * @param[in]  _path  the path.
 * @param[out] _out   receives it, terminated.
 * @param[in]  _size  its room.
 * @return `true` when it fits.
 */
static
bool
d_internal_test_transcript_made_absolute(
    const char* _path,
    char*       _out,
    size_t      _size
)
{
    char here[D_INTERNAL_TEST_TRANSCRIPT_PATH] = {0};

    // absolute already
    if (d_internal_test_transcript_absolute(_path))
    {
        return (snprintf(_out,
                         _size,
                         "%s",
                         _path) < (int)_size);
    }

    return ( (d_dir_get_current(here,
                                sizeof(here)) != NULL) &&
             (d_dir_entry_path(_out,
                               _size,
                               here,
                               _path) != NULL) );
}
#endif  // D_FILE_PIPE_IS_AVAILABLE


//==============================================================================
// 2.  READING A TRANSCRIPT
//==============================================================================

// 2.1    Its lines
//------------------------------------------------------------------------------
// D_INTERNAL_TEST_TRANSCRIPT_PROSE
//   constant: a line of prose, kept as it is.
#define D_INTERNAL_TEST_TRANSCRIPT_PROSE    0

// D_INTERNAL_TEST_TRANSCRIPT_COMMAND
//   constant: "  $ ", a command.
#define D_INTERNAL_TEST_TRANSCRIPT_COMMAND  1

// D_INTERNAL_TEST_TRANSCRIPT_MORE
//   constant: "  > " right after a command, which goes on with it.
#define D_INTERNAL_TEST_TRANSCRIPT_MORE     2

// D_INTERNAL_TEST_TRANSCRIPT_OUTPUT
//   constant: "  ", a line a command should print.
#define D_INTERNAL_TEST_TRANSCRIPT_OUTPUT   3

// D_INTERNAL_TEST_TRANSCRIPT_EXACT
//   constant: an output line matched as it stands.
#define D_INTERNAL_TEST_TRANSCRIPT_EXACT    0

// D_INTERNAL_TEST_TRANSCRIPT_RE
//   constant: (re), a regular expression the whole line matches.
#define D_INTERNAL_TEST_TRANSCRIPT_RE       1

// D_INTERNAL_TEST_TRANSCRIPT_GLOB
//   constant: (glob), * any run, ? any one character, \ the next itself.
#define D_INTERNAL_TEST_TRANSCRIPT_GLOB     2

// D_INTERNAL_TEST_TRANSCRIPT_ESC
//   constant: (esc), a line with escapes.
#define D_INTERNAL_TEST_TRANSCRIPT_ESC      3

// dj_internal_test_transcript_line
//   struct: a line of a transcript, its newline and any carriage return
// before it left out; an output line's body (after its two spaces, its
// marks left out), how it matches, and what that needs.
struct dj_internal_test_transcript_line
{
    const char*      bytes;    // the line
    size_t           length;
    size_t           number;   // from 1
    int              kind;     // D_INTERNAL_TEST_TRANSCRIPT_PROSE etc.
    const char*      body;     // an output line's, its marks left out
    size_t           body_length;
    int              how;      // D_INTERNAL_TEST_TRANSCRIPT_EXACT etc.
    bool             no_eol;   // (no-eol): no newline ends the line
    struct dj_regex* regex;    // (re)'s, compiled
    char*            decoded;  // (esc)'s bytes
    size_t           decoded_length;
};

// dj_internal_test_transcript_command
//   struct: a command, by its lines: its own, the lines that go on with it,
// then its output lines.
struct dj_internal_test_transcript_command
{
    size_t first;    // its line's index
    size_t lines;    // its lines, itself and what goes on with it
    size_t output;   // its first output line's index
    size_t outputs;  // its output lines
};

// dj_internal_test_transcript
//   struct: a transcript read: its bytes, its lines and commands, and, for
// one that is not well formed, the line at fault and why.
struct dj_internal_test_transcript
{
    void*                                       owned;   // the file's bytes
    struct dj_internal_test_transcript_line*    lines;
    size_t                                      line_count;
    struct dj_internal_test_transcript_command* commands;
    size_t                                      command_count;
    bool                                        crlf;    // \r\n ends a line
    bool                                        bad;     // not well formed
    bool                                        unread;  // not read at all
    size_t                                      bad_line;  // from 1; 0 none
    char why[D_INTERNAL_TEST_TRANSCRIPT_WHY];  // why it is not well formed
};

/**
 * @brief Says why a transcript is not well formed, at a line.
 *
 * @param[in,out] _t        the transcript.
 * @param[in]     _line     the line at fault, from 1; 0 for none.
 * @param[in]     _format   a printf format.
 * @param[in]     ...       its arguments.
 * @return `false`, so a reader can return it.
 */
static
bool
d_internal_test_transcript_fault(
    struct dj_internal_test_transcript* _t,
    size_t                              _line,
    const char*                         _format,
    ...
) D_FORMAT_PRINTF(3, 4);

/*
d_internal_test_transcript_fault
  The first fault is kept: one met after it would come of it.
*/
static
bool
d_internal_test_transcript_fault(
    struct dj_internal_test_transcript* _t,
    size_t                              _line,
    const char*                         _format,
    ...
)
{
    va_list args;

    // the first fault stands
    if (_t->bad)
    {
        return false;
    }

    _t->bad      = true;
    _t->bad_line = _line;
    va_start(args,
             _format);
    (void)vsnprintf(_t->why,
                    sizeof(_t->why),
                    _format,
                    args);
    va_end(args);

    return false;
}

/**
 * @brief Whether a line begins with bytes.
 *
 * @param[in] _line    the line.
 * @param[in] _what    the bytes.
 * @param[in] _length  how many.
 * @return `true` when it does.
 */
static
bool
d_internal_test_transcript_begins(
    const struct dj_internal_test_transcript_line* _line,
    const char*                                    _what,
    size_t                                         _length
)
{
    return ( (_line->length >= _length) &&
             (memcmp(_line->bytes,
                     _what,
                     _length) == 0) );
}

/**
 * @brief Cuts a transcript's bytes into lines: each newline ends one, and
 *        bytes after the last make one more; a carriage return before a
 *        newline is left out, and the first line's says the file's lines
 *        end in \r\n.
 *
 * @param[in,out] _t      the transcript.
 * @param[in]     _bytes  its bytes.
 * @param[in]     _size   how many.
 * @return `true`, or `false` when out of memory.
 */
static
bool
d_internal_test_transcript_cut(
    struct dj_internal_test_transcript* _t,
    const char*                         _bytes,
    size_t                              _size
)
{
    size_t count = 0u;
    size_t start = 0u;

    // the lines: a newline ends each, and bytes after the last make one
    for (size_t i = 0u; i < _size; ++i)
    {
        count += (_bytes[i] == '\n') ? 1u : 0u;
    }

    count += ( (_size > 0u) &&
               (_bytes[_size - 1u] != '\n') ) ? 1u : 0u;

    // none: an empty file, which holds no command
    if (count == 0u)
    {
        return true;
    }

    _t->lines = (struct dj_internal_test_transcript_line*)calloc(
                    count,
                    sizeof(*_t->lines));

    // no memory
    if (!_t->lines)
    {
        return false;
    }

    for (size_t i = 0u; i <= _size; ++i)
    {
        // a line's end: a newline, or the bytes' end after a line begun
        if ( ( (i < _size) &&
               (_bytes[i] != '\n') ) ||
             ( (i == _size) &&
               (start == _size) ) )
        {
            continue;
        }

        size_t length = i - start;

        // a carriage return before the newline
        if ( (i < _size)    &&
             (length > 0u)  &&
             (_bytes[start + length - 1u] == '\r') )
        {
            --length;
            _t->crlf = (_t->line_count == 0u) ? true : _t->crlf;
        }

        _t->lines[_t->line_count].bytes  = _bytes + start;
        _t->lines[_t->line_count].length = length;
        _t->lines[_t->line_count].number = _t->line_count + 1u;
        ++_t->line_count;
        start = i + 1u;
    }

    return true;
}

/**
 * @brief Gives each line its kind and makes the commands: a command, the
 *        lines that go on with it, its output; anything else prose.
 *
 * @param[in,out] _t  the transcript, its lines cut.
 * @return `true`, or `false` when out of memory or output stands with no
 *         command before it.
 */
static
bool
d_internal_test_transcript_kinds(
    struct dj_internal_test_transcript* _t
)
{
    struct dj_internal_test_transcript_command* command  = NULL;
    size_t                                      count    = 0u;
    int                                         previous =
        D_INTERNAL_TEST_TRANSCRIPT_PROSE;

    for (size_t i = 0u; i < _t->line_count; ++i)
    {
        count += (d_internal_test_transcript_begins(&_t->lines[i],
                                                    "  $ ",
                                                    4u)) ? 1u : 0u;
    }

    // none: a transcript that holds no command
    if (count == 0u)
    {
        return d_internal_test_transcript_fault(_t,
                                                0u,
                                                "the transcript holds no "
                                                "command, a line of two "
                                                "spaces and \"$ \"");
    }

    _t->commands = (struct dj_internal_test_transcript_command*)calloc(
                       count,
                       sizeof(*_t->commands));

    // no memory
    if (!_t->commands)
    {
        return false;
    }

    for (size_t i = 0u; i < _t->line_count; ++i)
    {
        struct dj_internal_test_transcript_line* const line = &_t->lines[i];
        const bool                                     after =
            ( (previous == D_INTERNAL_TEST_TRANSCRIPT_COMMAND) ||
              (previous == D_INTERNAL_TEST_TRANSCRIPT_MORE) );

        // a command
        if (d_internal_test_transcript_begins(line,
                                              "  $ ",
                                              4u))
        {
            command          = &_t->commands[_t->command_count++];
            command->first   = i;
            command->lines   = 1u;
            command->output  = i + 1u;
            line->kind       = D_INTERNAL_TEST_TRANSCRIPT_COMMAND;
        }
        // a line that goes on with it
        else if ( (after) &&
                  ( (d_internal_test_transcript_begins(line,
                                                       "  > ",
                                                       4u)) ||
                    ( (line->length == 3u) &&
                      (d_internal_test_transcript_begins(line,
                                                         "  >",
                                                         3u)) ) ) )
        {
            ++command->lines;
            command->output = i + 1u;
            line->kind      = D_INTERNAL_TEST_TRANSCRIPT_MORE;
        }
        // its output
        else if (d_internal_test_transcript_begins(line,
                                                   "  ",
                                                   2u))
        {
            // no command before it
            if (previous == D_INTERNAL_TEST_TRANSCRIPT_PROSE)
            {
                return d_internal_test_transcript_fault(
                           _t,
                           line->number,
                           "line %zu of the transcript: output with no "
                           "command before it",
                           line->number);
            }

            ++command->outputs;
            line->kind = D_INTERNAL_TEST_TRANSCRIPT_OUTPUT;
        }
        else
        {
            line->kind = D_INTERNAL_TEST_TRANSCRIPT_PROSE;
        }

        previous = line->kind;
    }

    return true;
}

// 2.2    An output line
//------------------------------------------------------------------------------
/**
 * @brief Whether bytes end with others.
 *
 * @param[in] _bytes   the bytes.
 * @param[in] _length  how many.
 * @param[in] _what    the end, terminated.
 * @return `true` when they do.
 */
static
bool
d_internal_test_transcript_ends(
    const char* _bytes,
    size_t      _length,
    const char* _what
)
{
    const size_t length = strlen(_what);

    return ( (_length >= length) &&
             (memcmp(_bytes + _length - length,
                     _what,
                     length) == 0) );
}

/**
 * @brief Reads an output line's marks from its end, at most one of (re),
 *        (glob) and (esc) and one (no-eol), in either order.
 *
 * @param[in,out] _line  the output line.
 */
static
void
d_internal_test_transcript_marks(
    struct dj_internal_test_transcript_line* _line
)
{
    static const char* const marks[3]  = { " (re)", " (glob)", " (esc)" };
    static const int         hows[3]   = { D_INTERNAL_TEST_TRANSCRIPT_RE,
                                           D_INTERNAL_TEST_TRANSCRIPT_GLOB,
                                           D_INTERNAL_TEST_TRANSCRIPT_ESC };
    size_t                   length    = _line->length - 2u;
    bool                     read      = true;

    _line->body = _line->bytes + 2u;
    _line->how  = D_INTERNAL_TEST_TRANSCRIPT_EXACT;

    for (int round = 0; ( (read) && (round < 2) ); ++round)
    {
        read = false;

        // (no-eol), once
        if ( (!_line->no_eol) &&
             (d_internal_test_transcript_ends(_line->body,
                                              length,
                                              " (no-eol)")) )
        {
            _line->no_eol  = true;
            length        -= 9u;
            read           = true;

            continue;
        }

        // one of the others, once
        for (int k = 0; ( (!read)  &&
                          (k < 3)  &&
                          (_line->how == D_INTERNAL_TEST_TRANSCRIPT_EXACT) );
             ++k)
        {
            if (d_internal_test_transcript_ends(_line->body,
                                                length,
                                                marks[k]))
            {
                _line->how  = hows[k];
                length     -= strlen(marks[k]);
                read        = true;
            }
        }
    }

    _line->body_length = length;

    return;
}

/**
 * @brief A hex digit's value.
 *
 * @param[in] _c  the character.
 * @return 0 to 15, or -1 for no hex digit.
 */
static
int
d_internal_test_transcript_hex(
    char _c
)
{
    return ( (_c >= '0') && (_c <= '9') ) ? (_c - '0')
         : ( (_c >= 'a') && (_c <= 'f') ) ? (_c - 'a' + 10)
         : ( (_c >= 'A') && (_c <= 'F') ) ? (_c - 'A' + 10)
                                          : -1;
}

/**
 * @brief One escape's byte, the backslash at `*_at`: \\, \', \", \a, \b,
 *        \f, \n, \r, \t, \v, \xHH and one to three octal digits, as
 *        Python's string-escape reads them, which cram writes.
 *
 * @param[in]     _body    the bytes.
 * @param[in]     _length  how many.
 * @param[in,out] _at      the backslash; left at the escape's last byte.
 * @param[out]    _byte    receives the byte.
 * @return `true`, or `false` for an escape it cannot read.
 */
static
bool
d_internal_test_transcript_escape(
    const char* _body,
    size_t      _length,
    size_t*     _at,
    char*       _byte
)
{
    static const char named[]  = "\\\\''\"\"a\ab\bf\fn\nr\rt\tv\v";
    const size_t      i        = *_at + 1u;

    // a backslash last
    if (i >= _length)
    {
        return false;
    }

    // a named one
    for (size_t k = 0u; named[k] != '\0'; k += 2u)
    {
        if (_body[i] == named[k])
        {
            *_byte = named[k + 1u];
            *_at   = i;

            return true;
        }
    }

    // two hex digits
    if (_body[i] == 'x')
    {
        const int high = (i + 1u < _length)
                             ? d_internal_test_transcript_hex(_body[i + 1u])
                             : -1;
        const int low  = (i + 2u < _length)
                             ? d_internal_test_transcript_hex(_body[i + 2u])
                             : -1;

        *_byte = (char)(unsigned char)(high * 16 + low);
        *_at   = i + 2u;

        return ( (high >= 0) &&
                 (low >= 0) );
    }

    // one to three octal digits, no more than a byte
    unsigned value  = 0u;
    size_t   digits = 0u;

    while ( (digits < 3u)               &&
            (i + digits < _length)      &&
            (_body[i + digits] >= '0')  &&
            (_body[i + digits] <= '7') )
    {
        value = value * 8u + (unsigned)(_body[i + digits] - '0');
        ++digits;
    }

    *_byte = (char)(unsigned char)value;
    *_at   = i + digits - 1u;

    return ( (digits > 0u) &&
             (value <= 255u) );
}

/**
 * @brief Judges an output line: its marks read, its escapes decoded, its
 *        regex compiled.
 *
 * @param[in,out] _t     the transcript.
 * @param[in,out] _line  the output line.
 * @return `true`, or `false` when it is not well formed or out of memory.
 */
static
bool
d_internal_test_transcript_judge_line(
    struct dj_internal_test_transcript*      _t,
    struct dj_internal_test_transcript_line* _line
)
{
    d_internal_test_transcript_marks(_line);

    // escapes, decoded
    if (_line->how == D_INTERNAL_TEST_TRANSCRIPT_ESC)
    {
        _line->decoded = (char*)malloc(_line->body_length + 1u);

        // no memory
        if (!_line->decoded)
        {
            return false;
        }

        for (size_t i = 0u; i < _line->body_length; ++i)
        {
            const size_t at = i;
            char         c  = _line->body[i];

            // an escape it cannot read
            if ( (c == '\\') &&
                 (!d_internal_test_transcript_escape(_line->body,
                                                     _line->body_length,
                                                     &i,
                                                     &c)) )
            {
                return d_internal_test_transcript_fault(
                           _t,
                           _line->number,
                           "line %zu of the transcript: %.*s is no escape",
                           _line->number,
                           (int)((_line->body_length - at < 4u)
                                     ? _line->body_length - at
                                     : 4u),
                           _line->body + at);
            }

            _line->decoded[_line->decoded_length++] = c;
        }
    }

    // a regex, compiled
    if (_line->how == D_INTERNAL_TEST_TRANSCRIPT_RE)
    {
        struct dj_internal_test_transcript_bytes alone  = { NULL, 0, 0,
                                                            false };
        enum dj_regex_status                     status = D_REGEX_OK;

        d_internal_test_transcript_put(&alone,
                                       _line->body,
                                       _line->body_length);
        _line->regex = (alone.failed) ? NULL
                                      : d_regex_compile(alone.bytes,
                                                        &status);
        free(alone.bytes);

        // it does not compile
        if (!_line->regex)
        {
            return ( (!alone.failed)                 &&
                     (status != D_REGEX_ERR_MEMORY)  &&
                     (d_internal_test_transcript_fault(
                          _t,
                          _line->number,
                          "line %zu of the transcript: the regex %.*s: %s",
                          _line->number,
                          (int)_line->body_length,
                          _line->body,
                          d_regex_status_text(status))) );
        }
    }

    return true;
}

// 2.3    The whole
//------------------------------------------------------------------------------
/**
 * @brief Lets a transcript go: its regexes, its decoded lines, its lines,
 *        its commands and its bytes.
 *
 * @param[in,out] _t  the transcript.
 */
static
void
d_internal_test_transcript_free(
    struct dj_internal_test_transcript* _t
)
{
    for (size_t i = 0u; i < _t->line_count; ++i)
    {
        d_regex_free(_t->lines[i].regex);
        free(_t->lines[i].decoded);
    }

    free(_t->lines);
    free(_t->commands);
    D_CFG_FILE_FREE(_t->owned);
    memset(_t,
           0,
           sizeof(*_t));

    return;
}

/**
 * @brief Reads a transcript and judges it: its lines cut and given their
 *        kinds, each output line read.
 *
 * @param[out] _t     the transcript; unread, bad, or ready to run.
 * @param[in]  _path  its file.
 * @return `true` when it is ready to run.
 */
static
bool
d_internal_test_transcript_read(
    struct dj_internal_test_transcript* _t,
    const char*                         _path
)
{
    size_t size  = 0u;
    char   reason[96] = {0};

    memset(_t,
           0,
           sizeof(*_t));
    d_test_faults_bypass(true);
    errno     = 0;
    _t->owned = d_file_read_all(_path,
                                &size);
    d_test_faults_bypass(false);

    // not read: why
    if (!_t->owned)
    {
        const int error = errno;

        if (d_strerror_r(error,
                         reason,
                         sizeof(reason)) != 0)
        {
            (void)snprintf(reason,
                           sizeof(reason),
                           "error %d",
                           error);
        }

        _t->unread = true;
        (void)snprintf(_t->why,
                       sizeof(_t->why),
                       "the transcript %s could not be read: %s",
                       _path,
                       reason);

        return false;
    }

    // its lines and their kinds, then each output line
    if ( (!d_internal_test_transcript_cut(_t,
                                          (const char*)_t->owned,
                                          size)) ||
         (!d_internal_test_transcript_kinds(_t)) )
    {
        return ( (!_t->bad) &&
                 (d_internal_test_transcript_fault(_t,
                                                   0u,
                                                   "no memory")) );
    }

    for (size_t i = 0u; i < _t->line_count; ++i)
    {
        // an output line that is not well formed, or no memory
        if ( (_t->lines[i].kind == D_INTERNAL_TEST_TRANSCRIPT_OUTPUT) &&
             (!d_internal_test_transcript_judge_line(_t,
                                                     &_t->lines[i])) )
        {
            return ( (!_t->bad) &&
                     (d_internal_test_transcript_fault(_t,
                                                       0u,
                                                       "no memory")) );
        }
    }

    return true;
}


//==============================================================================
// 3.  THE SHELL
//==============================================================================

/**
 * @brief Whether the system has a sh: POSIX's always; Windows' where a
 *        sh.exe stands in a directory of the PATH.
 *
 * @return `true` when it has one.
 */
static
bool
d_internal_test_transcript_has_sh(void)
{
#if defined(_WIN32)
    char* path  = NULL;
    bool  found = false;

    // no PATH: no sh
    if ( (d_getenv_dup("PATH",
                       &path) != 0) ||
         (!path) )
    {
        return false;
    }

    for (const char* entry = path; ( (!found) && (entry) ); )
    {
        const char* const end    = strchr(entry,
                                          ';');
        const size_t      length = (end) ? (size_t)(end - entry)
                                         : strlen(entry);
        char              file[D_INTERNAL_TEST_TRANSCRIPT_PATH] = {0};

        // a directory that fits, with sh.exe in it
        if ( (length > 0u) &&
             (length < sizeof(file)) )
        {
            memcpy(file,
                   entry,
                   length);
            found = ( (d_dir_entry_path(file,
                                        sizeof(file),
                                        file,
                                        "sh.exe") != NULL) &&
                      (d_file_is_regular(file) != 0) );
        }

        entry = (end) ? end + 1 : NULL;
    }

    free(path);

    return found;
#else
    return true;
#endif  // _WIN32
}

/*
d_test_transcript_shell
  POSIX has a sh by its standard; Windows has one where a toolchain put
sh.exe on the PATH (Git's, MSYS2's, Cygwin's), and cmd always.
*/
size_t
d_test_transcript_shell(
    const char* _shell,
    char*       _out,
    size_t      _size
)
{
    const char* const shell = ( (_shell) &&
                                (_shell[0] != '\0') )
                                  ? _shell
                            : (d_internal_test_transcript_has_sh()) ? "sh"
                                                                    : "cmd";
    size_t            length = strlen(shell);

    // no room
    if ( (!_out) ||
         (_size == 0u) )
    {
        return 0u;
    }

    length = (length < _size) ? length : _size - 1u;
    memcpy(_out,
           shell,
           length);
    _out[length] = '\0';

    return length;
}

/*
d_test_transcript_dialect
  The program is the shell's first word, or what quotes hold; its name, in
any directory, with .exe dropped and in any case, says which.
*/
int
d_test_transcript_dialect(
    const char* _shell
)
{
    size_t start = 0u;
    size_t end   = 0u;

    // none: sh
    if (!_shell)
    {
        return D_TEST_TRANSCRIPT_DIALECT_SH;
    }

    while ( (_shell[start] == ' ') ||
            (_shell[start] == '\t') )
    {
        ++start;
    }

    // the program: what quotes hold, or the first word
    if (_shell[start] == '"')
    {
        ++start;

        for (end = start; ( (_shell[end] != '\0') &&
                            (_shell[end] != '"') ); ++end)
        {
        }
    }
    else
    {
        for (end = start; ( (_shell[end] != '\0')  &&
                            (_shell[end] != ' ')   &&
                            (_shell[end] != '\t') ); ++end)
        {
        }
    }

    // its name, past its directory
    for (size_t i = start; i < end; ++i)
    {
        start = ( (_shell[i] == '/') ||
                  (_shell[i] == '\\') ) ? i + 1u : start;
    }

    size_t      length = end - start;
    const char* name   = _shell + start;
    char        lower[4] = {0};

    // .exe dropped, in any case
    if ( (length > 4u)                          &&
         (name[length - 4u] == '.')             &&
         ( (name[length - 3u] | 0x20) == 'e' )  &&
         ( (name[length - 2u] | 0x20) == 'x' )  &&
         ( (name[length - 1u] | 0x20) == 'e' ) )
    {
        length -= 4u;
    }

    for (size_t i = 0u; ( (length == 3u) && (i < 3u) ); ++i)
    {
        lower[i] = (char)( ( (name[i] >= 'A') &&
                             (name[i] <= 'Z') ) ? (name[i] | 0x20)
                                                : name[i] );
    }

    return ( (length == 3u) &&
             (strcmp(lower,
                     "cmd") == 0) ) ? D_TEST_TRANSCRIPT_DIALECT_CMD
                                    : D_TEST_TRANSCRIPT_DIALECT_SH;
}

#if D_FILE_PIPE_IS_AVAILABLE
//==============================================================================
// 4.  RUNNING
//==============================================================================

// 4.1    The script
//------------------------------------------------------------------------------
// dj_internal_test_transcript_setting
//   struct: what a script sets before the commands: the transcript's place
// and name, the directory they start in, and the variables given.
struct dj_internal_test_transcript_setting
{
    int                dialect;  // D_TEST_TRANSCRIPT_DIALECT_*
    const char*        salt;     // the marks' own word
    const char*        testdir;  // the transcript's directory, absolute
    const char*        testfile; // its name
    const char*        work;     // where the commands start
    const char* const* env;      // NAME=VALUE texts, NULL after the last
};

/**
 * @brief Puts a text in single quotes for sh, each quote it holds closed,
 *        escaped and opened again.
 *
 * @param[in,out] _out     the bytes.
 * @param[in]     _text    the text.
 * @param[in]     _length  its length.
 */
static
void
d_internal_test_transcript_sh_quote(
    struct dj_internal_test_transcript_bytes* _out,
    const char*                               _text,
    size_t                                    _length
)
{
    d_internal_test_transcript_put_text(_out,
                                        "'");

    for (size_t i = 0u; i < _length; ++i)
    {
        // a quote: closed, escaped, opened
        if (_text[i] == '\'')
        {
            d_internal_test_transcript_put_text(_out,
                                                "'\\''");

            continue;
        }

        d_internal_test_transcript_put(_out,
                                       _text + i,
                                       1u);
    }

    d_internal_test_transcript_put_text(_out,
                                        "'");

    return;
}

/**
 * @brief Puts a variable's setting in the script's dialect: sh's
 *        NAME='VALUE'; export NAME, or cmd's set "NAME=VALUE" with each %
 *        doubled, so nothing in the value is expanded.
 *
 * @param[in,out] _out      the bytes.
 * @param[in]     _dialect  D_TEST_TRANSCRIPT_DIALECT_*.
 * @param[in]     _name     the name.
 * @param[in]     _length   its length.
 * @param[in]     _value    the value, terminated.
 */
static
void
d_internal_test_transcript_set(
    struct dj_internal_test_transcript_bytes* _out,
    int                                       _dialect,
    const char*                               _name,
    size_t                                    _length,
    const char*                               _value
)
{
    // sh: quoted, then exported
    if (_dialect == D_TEST_TRANSCRIPT_DIALECT_SH)
    {
        d_internal_test_transcript_put(_out,
                                       _name,
                                       _length);
        d_internal_test_transcript_put_text(_out,
                                            "=");
        d_internal_test_transcript_sh_quote(_out,
                                            _value,
                                            strlen(_value));
        d_internal_test_transcript_put_text(_out,
                                            "; export ");
        d_internal_test_transcript_put(_out,
                                       _name,
                                       _length);
        d_internal_test_transcript_put_text(_out,
                                            "\n");

        return;
    }

    // cmd: set "NAME=VALUE", each % doubled
    d_internal_test_transcript_put_text(_out,
                                        "set \"");
    d_internal_test_transcript_put(_out,
                                   _name,
                                   _length);
    d_internal_test_transcript_put_text(_out,
                                        "=");

    for (const char* c = _value; *c != '\0'; ++c)
    {
        d_internal_test_transcript_put(_out,
                                       (*c == '%') ? "%%" : c,
                                       (*c == '%') ? 2u : 1u);
    }

    d_internal_test_transcript_put_text(_out,
                                        "\"\r\n");

    return;
}

/**
 * @brief Whether a variable given is NAME=VALUE, its name a letter or _,
 *        then letters, digits and _.
 *
 * @param[in]  _text    the variable.
 * @param[out] _length  receives the name's length.
 * @return `true` when it is.
 */
static
bool
d_internal_test_transcript_variable(
    const char* _text,
    size_t*     _length
)
{
    size_t i = 0u;

    for (; ( (_text[i] == '_')                           ||
             ( (_text[i] >= 'A') && (_text[i] <= 'Z') )  ||
             ( (_text[i] >= 'a') && (_text[i] <= 'z') )  ||
             ( (i > 0u)           &&
               (_text[i] >= '0')  &&
               (_text[i] <= '9') ) ); ++i)
    {
    }

    *_length = i;

    return ( (i > 0u) &&
             (_text[i] == '=') );
}

/**
 * @brief Puts the script's head: the variables, then the directory the
 *        commands start in, then the start's mark.
 *
 * @param[in,out] _out      the bytes.
 * @param[in]     _setting  what it sets.
 * @param[out]    _why      receives why a variable given is refused.
 * @param[in]     _size     its room.
 * @return `true`, or `false` for a variable that is not NAME=VALUE.
 */
static
bool
d_internal_test_transcript_head(
    struct dj_internal_test_transcript_bytes*         _out,
    const struct dj_internal_test_transcript_setting* _setting,
    char*                                             _why,
    size_t                                            _size
)
{
    static const char* const fixed[7][2] = {
        { "TESTDIR",  NULL }, { "TESTFILE", NULL }, { "LC_ALL",   "C" },
        { "LANG",     "C" },  { "LANGUAGE", "C" },  { "TZ",       "GMT" },
        { "COLUMNS",  "80" } };
    const bool               sh          =
        (_setting->dialect == D_TEST_TRANSCRIPT_DIALECT_SH);

    d_internal_test_transcript_put_text(_out,
                                        (sh) ? "" : "@echo off\r\n");

    for (size_t k = 0u; k < 7u; ++k)
    {
        d_internal_test_transcript_set(_out,
                                       _setting->dialect,
                                       fixed[k][0],
                                       strlen(fixed[k][0]),
                                       (k == 0u) ? _setting->testdir
                                     : (k == 1u) ? _setting->testfile
                                                 : fixed[k][1]);
    }

    for (size_t k = 0u; ( (_setting->env) && (_setting->env[k]) ); ++k)
    {
        size_t length = 0u;

        // not NAME=VALUE
        if (!d_internal_test_transcript_variable(_setting->env[k],
                                                 &length))
        {
            (void)snprintf(_why,
                           _size,
                           "the variable %s given is not NAME=VALUE",
                           _setting->env[k]);

            return false;
        }

        d_internal_test_transcript_set(_out,
                                       _setting->dialect,
                                       _setting->env[k],
                                       length,
                                       _setting->env[k] + length + 1u);
    }

    // where the commands start, then the start's mark
    if (sh)
    {
        d_internal_test_transcript_put_text(_out,
                                            "unset CDPATH\ncd ");
        d_internal_test_transcript_sh_quote(_out,
                                            _setting->work,
                                            strlen(_setting->work));
        d_internal_test_transcript_put_text(_out,
                                            " || exit 1\necho \"");
    }
    else
    {
        d_internal_test_transcript_put_text(_out,
                                            "cd /d \"");
        d_internal_test_transcript_put_text(_out,
                                            _setting->work);
        d_internal_test_transcript_put_text(_out,
                                            "\" || exit /b 1\r\necho ");
    }

    d_internal_test_transcript_put_text(_out,
                                        _setting->salt);
    d_internal_test_transcript_put_text(_out,
                                        (sh) ? " 0 0\"\n" : " 0 0\r\n");

    return true;
}

/**
 * @brief Writes the script: its head, then each command's lines, each
 *        followed by its mark, which gives its number and its status.
 *
 * @param[out] _out      the bytes.
 * @param[in]  _t        the transcript.
 * @param[in]  _setting  what it sets.
 * @param[out] _why      receives why a variable given is refused.
 * @param[in]  _size     its room.
 * @return `true`, or `false` for a variable refused.
 */
static
bool
d_internal_test_transcript_script(
    struct dj_internal_test_transcript_bytes*         _out,
    const struct dj_internal_test_transcript*         _t,
    const struct dj_internal_test_transcript_setting* _setting,
    char*                                             _why,
    size_t                                            _size
)
{
    const bool sh = (_setting->dialect == D_TEST_TRANSCRIPT_DIALECT_SH);

    // the head
    if (!d_internal_test_transcript_head(_out,
                                         _setting,
                                         _why,
                                         _size))
    {
        return false;
    }

    for (size_t k = 0u; k < _t->command_count; ++k)
    {
        const struct dj_internal_test_transcript_command* const command =
            &_t->commands[k];

        // its lines, each after its "  $ " or "  > ", or a bare "  >"
        for (size_t i = 0u; i < command->lines; ++i)
        {
            const struct dj_internal_test_transcript_line* const line =
                &_t->lines[command->first + i];
            const size_t                                         skip =
                (line->length > 3u) ? 4u : 3u;

            d_internal_test_transcript_put(_out,
                                           line->bytes + skip,
                                           line->length - skip);
            d_internal_test_transcript_put_text(_out,
                                                (sh) ? "\n" : "\r\n");
        }

        // its mark: its number, then its status
        d_internal_test_transcript_put_text(_out,
                                            (sh) ? "echo \"" : "echo ");
        d_internal_test_transcript_put_text(_out,
                                            _setting->salt);
        d_internal_test_transcript_put_text(_out,
                                            " ");
        d_internal_test_transcript_put_number(_out,
                                              k + 1u);
        d_internal_test_transcript_put_text(_out,
                                            (sh) ? " $?\"\n"
                                                 : " %ERRORLEVEL%\r\n");
    }

    return true;
}

/**
 * @brief Makes the marks' own word: DTEST and sixteen hex digits from the
 *        time, the clock and where this call's frame and its transcript
 *        are, so neither another check's script nor a command's output
 *        holds it by chance.
 *
 * @param[in]  _t     the transcript.
 * @param[out] _salt  receives the word, terminated.
 * @param[in]  _size  its room, 22 bytes at least.
 */
static
void
d_internal_test_transcript_salt(
    const struct dj_internal_test_transcript* _t,
    char*                                     _salt,
    size_t                                    _size
)
{
    const time_t        now      = time(NULL);
    const clock_t       ticks    = clock();
    const void* const   places[2] = { (const void*)&now, (const void*)_t };
    unsigned long long  hash     = 14695981039346656037ull;
    // filled before it is read
    unsigned char       bytes[sizeof(now) + sizeof(ticks) + sizeof(places)];

    memcpy(bytes,
           &now,
           sizeof(now));
    memcpy(bytes + sizeof(now),
           &ticks,
           sizeof(ticks));
    memcpy(bytes + sizeof(now) + sizeof(ticks),
           places,
           sizeof(places));

    // FNV-1a over them
    for (size_t i = 0u; i < sizeof(bytes); ++i)
    {
        hash ^= bytes[i];
        hash *= 1099511628211ull;
    }

    (void)snprintf(_salt,
                   _size,
                   "DTEST%016llX",
                   hash);

    return;
}

// 4.2    A directory of its own
//------------------------------------------------------------------------------
/**
 * @brief Says an error's reason.
 *
 * @param[in]  _error  the errno value.
 * @param[out] _out    receives the reason.
 * @param[in]  _size   its room.
 * @return `_out`.
 */
static
const char*
d_internal_test_transcript_reason(
    int    _error,
    char*  _out,
    size_t _size
)
{
    if (d_strerror_r(_error,
                     _out,
                     _size) != 0)
    {
        (void)snprintf(_out,
                       _size,
                       "error %d",
                       _error);
    }

    return _out;
}

/**
 * @brief Makes the check's own directory, transcript-N in its scope's, and
 *        in it work, where the commands start.
 *
 * @param[out] _dir   receives the directory.
 * @param[out] _work  receives work's path.
 * @param[in]  _size  the room of each.
 * @param[out] _why   receives why it could not be made.
 * @param[in]  _room  its room.
 * @return `true` when both were made.
 */
static
bool
d_internal_test_transcript_scratch(
    char*  _dir,
    char*  _work,
    size_t _size,
    char*  _why,
    size_t _room
)
{
    char        reason[96] = {0};
    const char* base       = NULL;

    errno = 0;
    base  = d_test_temp_dir();

    // no directory of the test's own
    if (!base)
    {
        (void)snprintf(_why,
                       _room,
                       "no directory of the test's own: %s",
                       (errno) ? d_internal_test_transcript_reason(
                                     errno,
                                     reason,
                                     sizeof(reason))
                               : "outside a run");

        return false;
    }

    for (unsigned k = 1u; k <= D_INTERNAL_TEST_TRANSCRIPT_DIRS; ++k)
    {
        char name[32] = {0};

        (void)snprintf(name,
                       sizeof(name),
                       "transcript-%u",
                       k);
        errno = 0;

        // made: and work in it
        if ( (d_dir_entry_path(_dir,
                               _size,
                               base,
                               name) != NULL) &&
             (d_dir_create(_dir,
                           0700u) == 0) )
        {
            if ( (d_dir_entry_path(_work,
                                   _size,
                                   _dir,
                                   "work") != NULL) &&
                 (d_dir_create(_work,
                               0700u) == 0) )
            {
                return true;
            }

            break;
        }

        // taken: the next
        if (errno != EEXIST)
        {
            break;
        }
    }

    (void)snprintf(_why,
                   _room,
                   "no directory of its own could be made in %s: %s",
                   base,
                   d_internal_test_transcript_reason(errno,
                                                     reason,
                                                     sizeof(reason)));

    return false;
}

// 4.3    The pipe
//------------------------------------------------------------------------------
// D_INTERNAL_TEST_TRANSCRIPT_RAN
//   constant: a command whose mark came: it ran, and its status is its own.
#define D_INTERNAL_TEST_TRANSCRIPT_RAN      0

// D_INTERNAL_TEST_TRANSCRIPT_ENDED
//   constant: the command the shell ended in: its output is the rest, its
// status the shell's.
#define D_INTERNAL_TEST_TRANSCRIPT_ENDED    1

// D_INTERNAL_TEST_TRANSCRIPT_NOT_RUN
//   constant: a command after the one the shell ended in.
#define D_INTERNAL_TEST_TRANSCRIPT_NOT_RUN  2

// dj_internal_test_transcript_ran
//   struct: a command's run: where its output is in the shell's, its
// status, and how it went.
struct dj_internal_test_transcript_ran
{
    size_t start;
    size_t length;
    int    status;
    int    state;   // D_INTERNAL_TEST_TRANSCRIPT_RAN etc.
};

// D_INTERNAL_TEST_TRANSCRIPT_MODE
//   constant: how the pipe is read: as text on Windows, where cmd's line
// endings become newlines.
#if defined(_WIN32)
    #define D_INTERNAL_TEST_TRANSCRIPT_MODE  "rt"
#else
    #define D_INTERNAL_TEST_TRANSCRIPT_MODE  "r"
#endif  // _WIN32

// dj_internal_test_transcript_run
//   struct: the shell's run: what it printed, whether some was dropped, its
// status, whether the script began, and each command's run.
struct dj_internal_test_transcript_run
{
    struct dj_internal_test_transcript_bytes output;
    bool                                     cut;      // past the limit
    int                                      status;   // the shell's
    bool                                     started;  // the start's mark
    struct dj_internal_test_transcript_ran*  ran;
};

/**
 * @brief Writes the command line that runs the script: the shell, cmd's
 *        switches for cmd, the script quoted for the system's own shell,
 *        standard error with standard output, and nothing on standard
 *        input.
 *
 * @param[out] _out      the bytes.
 * @param[in]  _shell    the shell.
 * @param[in]  _dialect  D_TEST_TRANSCRIPT_DIALECT_*.
 * @param[in]  _script   the script's path.
 */
static
void
d_internal_test_transcript_command_line(
    struct dj_internal_test_transcript_bytes* _out,
    const char*                               _shell,
    int                                       _dialect,
    const char*                               _script
)
{
    d_internal_test_transcript_put_text(_out,
                                        _shell);
    d_internal_test_transcript_put_text(
        _out,
        (_dialect == D_TEST_TRANSCRIPT_DIALECT_CMD) ? " /d /c " : " ");
#if defined(_WIN32)
    d_internal_test_transcript_put_text(_out,
                                        "\"");
    d_internal_test_transcript_put_text(_out,
                                        _script);
    d_internal_test_transcript_put_text(_out,
                                        "\" 2>&1 <NUL");
#else
    d_internal_test_transcript_sh_quote(_out,
                                        _script,
                                        strlen(_script));
    d_internal_test_transcript_put_text(_out,
                                        " 2>&1 </dev/null");
#endif  // _WIN32

    return;
}

/**
 * @brief Runs the command line through the process pipe and keeps what it
 *        printed, up to the limit, reading on past an interruption.
 *
 * @param[in]  _line  the command line.
 * @param[out] _run   receives the output, and the shell's status.
 * @return 0, or the errno value when the pipe could not be opened.
 */
static
int
d_internal_test_transcript_pipe(
    const char*                             _line,
    struct dj_internal_test_transcript_run* _run
)
{
    char        chunk[4096] = {0};
    FILE* const pipe        = d_pipe_open(_line,
                                          D_INTERNAL_TEST_TRANSCRIPT_MODE);

    // not opened
    if (!pipe)
    {
        return (errno) ? errno : -1;
    }

    for (;;)
    {
        const size_t got  = fread(chunk,
                                  1u,
                                  sizeof(chunk),
                                  pipe);
        const size_t kept = _run->output.length;
        const size_t room = (kept < D_INTERNAL_TEST_TRANSCRIPT_OUTPUT_MAX)
                                ? D_INTERNAL_TEST_TRANSCRIPT_OUTPUT_MAX - kept
                                : 0u;

        // bytes: kept to the limit
        if (got > 0u)
        {
            _run->cut = (got > room) ? true : _run->cut;
            d_internal_test_transcript_put(&_run->output,
                                           chunk,
                                           (got < room) ? got : room);

            continue;
        }

        // interrupted: on
        if ( (ferror(pipe)) &&
             (errno == EINTR) )
        {
            clearerr(pipe);

            continue;
        }

        break;
    }

    _run->status = d_pipe_exit_code(d_pipe_close(pipe));

    return 0;
}

/**
 * @brief Finds bytes in others, from an offset.
 *
 * @param[in] _bytes   the bytes.
 * @param[in] _length  how many.
 * @param[in] _from    where to begin.
 * @param[in] _what    what to find, terminated.
 * @return where it begins, or D_INTERNAL_TEST_TRANSCRIPT_NONE.
 */
static
size_t
d_internal_test_transcript_find(
    const char* _bytes,
    size_t      _length,
    size_t      _from,
    const char* _what
)
{
    const size_t length = strlen(_what);

    for (size_t i = _from; i + length <= _length; ++i)
    {
        const char* const hit = (const char*)memchr(_bytes + i,
                                                    _what[0],
                                                    _length - length + 1u - i);

        // none left
        if (!hit)
        {
            break;
        }

        i = (size_t)(hit - _bytes);

        if (memcmp(hit,
                   _what,
                   length) == 0)
        {
            return i;
        }
    }

    return D_INTERNAL_TEST_TRANSCRIPT_NONE;
}

/**
 * @brief Reads a mark: after its word, a space, the command's number, a
 *        space, its status, then a newline, a carriage return allowed
 *        before it.
 *
 * @param[in]  _bytes   the shell's output.
 * @param[in]  _length  its length.
 * @param[in]  _at      where the mark's number begins, past its word.
 * @param[out] _number  receives the command's number.
 * @param[out] _status  receives its status.
 * @param[out] _next    receives where the line after it begins.
 * @return `true` when it is a mark.
 */
static
bool
d_internal_test_transcript_mark(
    const char* _bytes,
    size_t      _length,
    size_t      _at,
    size_t*     _number,
    int*        _status,
    size_t*     _next
)
{
    size_t    i        = _at;
    long long value    = 0;
    bool      negative = false;

    *_number = 0u;

    // " N"
    if ( (i >= _length)        ||
         (_bytes[i++] != ' ')  ||
         (i >= _length)        ||
         (_bytes[i] < '0')     ||
         (_bytes[i] > '9') )
    {
        return false;
    }

    for (; ( (i < _length) && (_bytes[i] >= '0') && (_bytes[i] <= '9') );
         ++i)
    {
        *_number = *_number * 10u + (size_t)(_bytes[i] - '0');
    }

    // " S", a sign allowed
    if ( (i >= _length) ||
         (_bytes[i++] != ' ') )
    {
        return false;
    }

    negative = ( (i < _length) &&
                 (_bytes[i] == '-') );
    i       += (negative) ? 1u : 0u;

    for (; ( (i < _length) && (_bytes[i] >= '0') && (_bytes[i] <= '9') &&
             (value < 100000000000LL) ); ++i)
    {
        value = value * 10 + (long long)(_bytes[i] - '0');
    }

    i += ( (i < _length) &&
           (_bytes[i] == '\r') ) ? 1u : 0u;
    *_status = (int)((negative) ? -value : value);
    *_next   = i + 1u;

    return ( (i < _length) &&
             (_bytes[i] == '\n') );
}

/**
 * @brief Cuts the shell's output at the marks: after the start's, each
 *        command's runs to its own; where a mark is missing, the shell
 *        ended in that command, and the rest did not run.
 *
 * @param[in,out] _run    the shell's run.
 * @param[in]     _count  the commands.
 * @param[in]     _salt   the marks' word.
 */
static
void
d_internal_test_transcript_marks_cut(
    struct dj_internal_test_transcript_run* _run,
    size_t                                  _count,
    const char*                             _salt
)
{
    const char* const bytes  = _run->output.bytes;
    const size_t      length = _run->output.length;
    const size_t      word   = strlen(_salt);
    size_t            at     = d_internal_test_transcript_find(bytes,
                                                               length,
                                                               0u,
                                                               _salt);
    size_t            number = 0u;
    size_t            next   = 0u;
    int               status = 0;

    // the start's mark, or the script never began
    _run->started = ( (at != D_INTERNAL_TEST_TRANSCRIPT_NONE)   &&
                      (d_internal_test_transcript_mark(bytes,
                                                       length,
                                                       at + word,
                                                       &number,
                                                       &status,
                                                       &next))  &&
                      (number == 0u) );

    for (size_t k = 0u; ( (_run->started) && (k < _count) ); ++k)
    {
        const size_t start = next;

        _run->ran[k].start = start;
        at                 = d_internal_test_transcript_find(bytes,
                                                             length,
                                                             start,
                                                             _salt);

        // its mark
        if ( (at != D_INTERNAL_TEST_TRANSCRIPT_NONE)   &&
             (d_internal_test_transcript_mark(bytes,
                                              length,
                                              at + word,
                                              &number,
                                              &status,
                                              &next))  &&
             (number == k + 1u) )
        {
            _run->ran[k].length = at - start;
            _run->ran[k].status = status;
            _run->ran[k].state  = D_INTERNAL_TEST_TRANSCRIPT_RAN;

            continue;
        }

        // the shell ended in it; the rest did not run
        _run->ran[k].length = length - start;
        _run->ran[k].status = _run->status;
        _run->ran[k].state  = D_INTERNAL_TEST_TRANSCRIPT_ENDED;

        for (size_t j = k + 1u; j < _count; ++j)
        {
            _run->ran[j].state = D_INTERNAL_TEST_TRANSCRIPT_NOT_RUN;
        }

        break;
    }

    return;
}


//==============================================================================
// 5.  MATCHING
//==============================================================================

// 5.1    A line
//------------------------------------------------------------------------------
// dj_internal_test_transcript_printed
//   struct: a line a command printed, its newline left out; or its status,
// [N], after its output.
struct dj_internal_test_transcript_printed
{
    const char* bytes;
    size_t      length;
    bool        no_eol;  // no newline ended it
};

/**
 * @brief The length of a valid UTF-8 sequence, overlong forms and
 *        surrogates refused.
 *
 * @param[in] _bytes   where it begins.
 * @param[in] _length  the bytes left.
 * @return its length, 1 to 4; 0 for none.
 */
static
size_t
d_internal_test_transcript_utf8(
    const unsigned char* _bytes,
    size_t               _length
)
{
    const unsigned char c    = (_length) ? _bytes[0] : 0u;
    const size_t        need = (c < 0x80u)                     ? 1u
                             : ( (c >= 0xC2u) && (c <= 0xDFu) ) ? 2u
                             : ( (c >= 0xE0u) && (c <= 0xEFu) ) ? 3u
                             : ( (c >= 0xF0u) && (c <= 0xF4u) ) ? 4u
                                                                : 0u;

    // none, or too few bytes
    if ( (_length == 0u)  ||
         (need == 0u)     ||
         (need > _length) )
    {
        return 0u;
    }

    for (size_t k = 1u; k < need; ++k)
    {
        // not a continuation
        if ((_bytes[k] & 0xC0u) != 0x80u)
        {
            return 0u;
        }
    }

    return ( ( (c == 0xE0u) && (_bytes[1] < 0xA0u) )  ||
             ( (c == 0xEDu) && (_bytes[1] > 0x9Fu) )  ||
             ( (c == 0xF0u) && (_bytes[1] < 0x90u) )  ||
             ( (c == 0xF4u) && (_bytes[1] > 0x8Fu) ) ) ? 0u : need;
}

/**
 * @brief Whether a glob matches a whole line: * any run of bytes, ? any
 *        one character, \ the next byte itself, anything else itself.
 *
 * @param[in] _glob    the glob.
 * @param[in] _length  its length.
 * @param[in] _line    the line.
 * @param[in] _size    its length.
 * @return `true` when it matches.
 */
static
bool
d_internal_test_transcript_glob(
    const char* _glob,
    size_t      _length,
    const char* _line,
    size_t      _size
)
{
    size_t g    = 0u;
    size_t s    = 0u;
    size_t star = D_INTERNAL_TEST_TRANSCRIPT_NONE;
    size_t mark = 0u;

    while (s < _size)
    {
        // a star: try nothing first, more as the rest fails
        if ( (g < _length) &&
             (_glob[g] == '*') )
        {
            star = g++;
            mark = s;

            continue;
        }

        // any one character
        if ( (g < _length) &&
             (_glob[g] == '?') )
        {
            const size_t n = d_internal_test_transcript_utf8(
                                 (const unsigned char*)_line + s,
                                 _size - s);

            s += (n) ? n : 1u;
            ++g;

            continue;
        }

        // a byte itself, or one a backslash escapes
        if (g < _length)
        {
            const bool   escaped = ( (_glob[g] == '\\') &&
                                     (g + 1u < _length) );
            const char   c       = _glob[g + ((escaped) ? 1u : 0u)];

            if (c == _line[s])
            {
                g += (escaped) ? 2u : 1u;
                ++s;

                continue;
            }
        }

        // no match here: the last star takes one byte more
        if (star == D_INTERNAL_TEST_TRANSCRIPT_NONE)
        {
            return false;
        }

        g = star + 1u;
        s = ++mark;
    }

    while ( (g < _length) &&
            (_glob[g] == '*') )
    {
        ++g;
    }

    return (g == _length);
}

/**
 * @brief Whether an output line matches a line printed: the same ending,
 *        and the bytes as its mark says.
 *
 * @param[in] _line     the output line.
 * @param[in] _printed  the line printed.
 * @return `true` when it matches.
 */
static
bool
d_internal_test_transcript_matches(
    const struct dj_internal_test_transcript_line*    _line,
    const struct dj_internal_test_transcript_printed* _printed
)
{
    size_t length = 0u;

    // a newline where the other has none
    if (_line->no_eol != _printed->no_eol)
    {
        return false;
    }

    switch (_line->how)
    {
        case D_INTERNAL_TEST_TRANSCRIPT_RE:
            return ( (d_regex_match_at(_line->regex,
                                       _printed->bytes,
                                       _printed->length,
                                       0u,
                                       &length)) &&
                     (length == _printed->length) );

        case D_INTERNAL_TEST_TRANSCRIPT_GLOB:
            return d_internal_test_transcript_glob(_line->body,
                                                   _line->body_length,
                                                   _printed->bytes,
                                                   _printed->length);

        case D_INTERNAL_TEST_TRANSCRIPT_ESC:
            return ( (_line->decoded_length == _printed->length) &&
                     ( (_printed->length == 0u) ||
                       (memcmp(_line->decoded,
                               _printed->bytes,
                               _printed->length) == 0) ) );

        default:
            return ( (_line->body_length == _printed->length) &&
                     ( (_printed->length == 0u) ||
                       (memcmp(_line->body,
                               _printed->bytes,
                               _printed->length) == 0) ) );
    }
}

// 5.2    What a command printed
//------------------------------------------------------------------------------
/**
 * @brief Cuts a command's output into lines, with its status, [N], after
 *        them where it is not 0.
 *
 * @param[in]  _output  the output.
 * @param[in]  _length  its length.
 * @param[in]  _status  the command's status.
 * @param[out] _text    receives [N]'s text; 24 bytes.
 * @param[out] _count   receives the lines.
 * @return the lines, the caller's to free; `NULL` when out of memory.
 */
static
struct dj_internal_test_transcript_printed*
d_internal_test_transcript_printed_lines(
    const char* _output,
    size_t      _length,
    int         _status,
    char*       _text,
    size_t*     _count
)
{
    struct dj_internal_test_transcript_printed* lines = NULL;
    size_t                                      count = 0u;
    size_t                                      start = 0u;

    for (size_t i = 0u; i < _length; ++i)
    {
        count += (_output[i] == '\n') ? 1u : 0u;
    }

    count += ( (_length > 0u) &&
               (_output[_length - 1u] != '\n') ) ? 1u : 0u;
    count += (_status != 0) ? 1u : 0u;
    lines  = (struct dj_internal_test_transcript_printed*)calloc(
                 (count) ? count : 1u,
                 sizeof(*lines));

    // no memory
    if (!lines)
    {
        return NULL;
    }

    *_count = 0u;

    for (size_t i = 0u; i <= _length; ++i)
    {
        // a line's end: a newline, or the end after bytes
        if ( ( (i < _length) &&
               (_output[i] != '\n') ) ||
             ( (i == _length) &&
               (start == _length) ) )
        {
            continue;
        }

        lines[*_count].bytes  = _output + start;
        lines[*_count].length = i - start;
        lines[*_count].no_eol = (i == _length);
        ++*_count;
        start = i + 1u;
    }

    // the status
    if (_status != 0)
    {
        (void)snprintf(_text,
                       24u,
                       "[%d]",
                       _status);
        lines[*_count].bytes  = _text;
        lines[*_count].length = strlen(_text);
        ++*_count;
    }

    return lines;
}

// 5.3    Aligning
//------------------------------------------------------------------------------
/**
 * @brief Aligns a command's output lines with what it printed: each line
 *        printed given the output line it matches, by their longest common
 *        run, or by their places where that would take too much room.
 *
 * @param[in]  _lines    the command's output lines.
 * @param[in]  _count    how many.
 * @param[in]  _printed  the lines printed.
 * @param[in]  _size     how many.
 * @param[out] _aligned  receives, for each line printed, its output line's
 *                       index, or D_INTERNAL_TEST_TRANSCRIPT_NONE.
 * @return `true` when every line matched its own, in order, and no more;
 *         `false` otherwise, or out of memory with `_aligned` by places.
 */
static
bool
d_internal_test_transcript_align(
    const struct dj_internal_test_transcript_line*    _lines,
    size_t                                            _count,
    const struct dj_internal_test_transcript_printed* _printed,
    size_t                                            _size,
    size_t*                                           _aligned
)
{
    const size_t width = _size + 1u;
    bool         held  = (_count == _size);
    uint32_t*    cells = NULL;

    // by places first: the line that holds goes no further
    for (size_t j = 0u; j < _size; ++j)
    {
        const bool same = ( (j < _count) &&
                            (d_internal_test_transcript_matches(
                                 &_lines[j],
                                 &_printed[j])) );

        _aligned[j] = (same) ? j : D_INTERNAL_TEST_TRANSCRIPT_NONE;
        held        = ( (held) && (same) );
    }

    // held, or too many cells for the run
    if ( (held) ||
         (_count + 1u > D_INTERNAL_TEST_TRANSCRIPT_ALIGN_MAX / width) )
    {
        return held;
    }

    cells = (uint32_t*)calloc((_count + 1u) * width,
                              sizeof(*cells));

    // no memory: by places
    if (!cells)
    {
        return false;
    }

    // each cell the longest run from its lines on
    for (size_t i = _count; i-- > 0u; )
    {
        for (size_t j = _size; j-- > 0u; )
        {
            const uint32_t down   = cells[(i + 1u) * width + j];
            const uint32_t across = cells[i * width + j + 1u];

            cells[i * width + j] =
                (d_internal_test_transcript_matches(&_lines[i],
                                                    &_printed[j]))
                    ? cells[(i + 1u) * width + j + 1u] + 1u
                    : ( (down > across) ? down : across );
        }
    }

    size_t i = 0u;
    size_t j = 0u;

    while (j < _size)
    {
        // matched here, on the longest run
        if ( (i < _count)                             &&
             (cells[i * width + j] ==
              cells[(i + 1u) * width + j + 1u] + 1u)  &&
             (d_internal_test_transcript_matches(&_lines[i],
                                                 &_printed[j])) )
        {
            _aligned[j++] = i++;
        }
        // an output line left behind
        else if ( (i < _count) &&
                  (cells[(i + 1u) * width + j] >= cells[i * width + j + 1u]) )
        {
            ++i;
        }
        // a line printed that nothing matched
        else
        {
            _aligned[j++] = D_INTERNAL_TEST_TRANSCRIPT_NONE;
        }
    }

    free(cells);

    return false;
}

// 5.4    A line printed, written
//------------------------------------------------------------------------------
/**
 * @brief Where a line's text ends in a mark it would be read for, so the
 *        mark's parenthesis is escaped: the offset of " (re)", " (glob)",
 *        " (esc)" or " (no-eol)" at its end.
 *
 * @param[in] _printed  the line printed.
 * @return the mark's offset, or D_INTERNAL_TEST_TRANSCRIPT_NONE.
 */
static
size_t
d_internal_test_transcript_marked(
    const struct dj_internal_test_transcript_printed* _printed
)
{
    static const char* const marks[4] = { " (re)", " (glob)", " (esc)",
                                          " (no-eol)" };

    for (size_t k = 0u; k < 4u; ++k)
    {
        if (d_internal_test_transcript_ends(_printed->bytes,
                                            _printed->length,
                                            marks[k]))
        {
            return _printed->length - strlen(marks[k]);
        }
    }

    return D_INTERNAL_TEST_TRANSCRIPT_NONE;
}

/**
 * @brief Whether a line printed must be escaped to be read back: a control
 *        byte, a tab, a byte of no valid UTF-8, a start that reads as a
 *        command or a line going on with one, or an end that reads as a
 *        mark.
 *
 * @param[in] _printed  the line printed.
 * @return `true` when it must.
 */
static
bool
d_internal_test_transcript_needs_escape(
    const struct dj_internal_test_transcript_printed* _printed
)
{
    const unsigned char* const bytes  =
        (const unsigned char*)_printed->bytes;
    const size_t               length = _printed->length;

    // read as a command, a line going on with one, or a mark
    if ( ( (length >= 2u)         &&
           ( (bytes[0] == '$') ||
             (bytes[0] == '>') )  &&
           (bytes[1] == ' ') )  ||
         ( (length == 1u) &&
           (bytes[0] == '>') )  ||
         (d_internal_test_transcript_marked(_printed) !=
          D_INTERNAL_TEST_TRANSCRIPT_NONE) )
    {
        return true;
    }

    for (size_t i = 0u; i < length; )
    {
        const size_t n = d_internal_test_transcript_utf8(bytes + i,
                                                         length - i);

        // a control byte, or none of UTF-8
        if ( (n == 0u)           ||
             (bytes[i] < 0x20u)  ||
             (bytes[i] == 0x7Fu) )
        {
            return true;
        }

        i += n;
    }

    return false;
}

/**
 * @brief Writes a line printed as an output line's body: as it stands, or
 *        escaped with (esc) after it, and (no-eol) before that where no
 *        newline ended it, the order cram writes them in.
 *
 * @param[in,out] _out      the bytes.
 * @param[in]     _printed  the line printed.
 */
static
void
d_internal_test_transcript_render(
    struct dj_internal_test_transcript_bytes*         _out,
    const struct dj_internal_test_transcript_printed* _printed
)
{
    const unsigned char* const bytes  =
        (const unsigned char*)_printed->bytes;
    const size_t               length = _printed->length;
    const size_t               mark   =
        d_internal_test_transcript_marked(_printed);
    const bool                 escape =
        d_internal_test_transcript_needs_escape(_printed);

    for (size_t i = 0u; ( (escape) && (i < length) ); )
    {
        const size_t n     = d_internal_test_transcript_utf8(bytes + i,
                                                             length - i);
        const bool   first = ( (i == 0u) &&
                               ( (bytes[0] == '$') ||
                                 (bytes[0] == '>') ) );
        char         hex[8] = {0};

        // a byte as hex: a control, one of no UTF-8, the start, a mark's (
        if ( (n == 0u)               ||
             ( (bytes[i] < 0x20u)  &&
               (bytes[i] != '\t')  &&
               (bytes[i] != '\r') )  ||
             (bytes[i] == 0x7Fu)     ||
             (first)                 ||
             ( (mark != D_INTERNAL_TEST_TRANSCRIPT_NONE) &&
               (i == mark + 1u) ) )
        {
            (void)snprintf(hex,
                           sizeof(hex),
                           "\\x%02x",
                           (unsigned)bytes[i]);
            d_internal_test_transcript_put_text(_out,
                                                hex);
            ++i;

            continue;
        }

        // by name, or as it stands
        d_internal_test_transcript_put(
            _out,
            (bytes[i] == '\\') ? "\\\\"
          : (bytes[i] == '\t') ? "\\t"
          : (bytes[i] == '\r') ? "\\r"
                               : (const char*)bytes + i,
            ( (bytes[i] == '\\')  ||
              (bytes[i] == '\t')  ||
              (bytes[i] == '\r') ) ? 2u : n);
        i += n;
    }

    // as it stands
    if (!escape)
    {
        d_internal_test_transcript_put(_out,
                                       _printed->bytes,
                                       length);
    }

    d_internal_test_transcript_put_text(_out,
                                        (_printed->no_eol) ? " (no-eol)"
                                                           : "");
    d_internal_test_transcript_put_text(_out,
                                        (escape) ? " (esc)" : "");

    return;
}


//==============================================================================
// 6.  SETTLING
//==============================================================================

// 6.1    Each command
//------------------------------------------------------------------------------
// dj_internal_test_transcript_judged
//   struct: a command judged: how it ran, whether it held, whether its lines
// are written again, and its lines as written and as printed, the lines that
// matched as written.
struct dj_internal_test_transcript_judged
{
    int                                      state;
    bool                                     held;
    bool                                     replace;
    struct dj_internal_test_transcript_bytes written;
    struct dj_internal_test_transcript_bytes printed;
};

/**
 * @brief Judges a command that ran: its lines matched against what it
 *        printed, and both written out, a line a newline.
 *
 * @param[out] _judged   the command judged.
 * @param[in]  _t        the transcript.
 * @param[in]  _command  the command.
 * @param[in]  _run      the shell's run.
 * @param[in]  _ran      the command's run.
 * @return `true`, or `false` when out of memory.
 */
static
bool
d_internal_test_transcript_judge(
    struct dj_internal_test_transcript_judged*        _judged,
    const struct dj_internal_test_transcript*         _t,
    const struct dj_internal_test_transcript_command* _command,
    const struct dj_internal_test_transcript_run*     _run,
    const struct dj_internal_test_transcript_ran*     _ran
)
{
    const struct dj_internal_test_transcript_line* const lines  =
        &_t->lines[_command->output];
    char                                                 status[24] = {0};
    size_t                                               count  = 0u;
    struct dj_internal_test_transcript_printed* const    printed =
        d_internal_test_transcript_printed_lines(
            _run->output.bytes + _ran->start,
            _ran->length,
            _ran->status,
            status,
            &count);
    size_t* const                                        aligned =
        (size_t*)calloc((count) ? count : 1u,
                        sizeof(*aligned));

    // no memory
    if ( (!printed) ||
         (!aligned) )
    {
        free(printed);
        free(aligned);

        return false;
    }

    _judged->held = d_internal_test_transcript_align(lines,
                                                     _command->outputs,
                                                     printed,
                                                     count,
                                                     aligned);

    // as written
    for (size_t i = 0u; i < _command->outputs; ++i)
    {
        d_internal_test_transcript_put(&_judged->written,
                                       lines[i].bytes + 2u,
                                       lines[i].length - 2u);
        d_internal_test_transcript_put_text(&_judged->written,
                                            "\n");
    }

    // as printed, a line that matched as written
    for (size_t j = 0u; j < count; ++j)
    {
        if (aligned[j] != D_INTERNAL_TEST_TRANSCRIPT_NONE)
        {
            d_internal_test_transcript_put(&_judged->printed,
                                           lines[aligned[j]].bytes + 2u,
                                           lines[aligned[j]].length - 2u);
        }
        else
        {
            d_internal_test_transcript_render(&_judged->printed,
                                              &printed[j]);
        }

        d_internal_test_transcript_put_text(&_judged->printed,
                                            "\n");
    }

    free(printed);
    free(aligned);

    // an empty text is still a text
    d_internal_test_transcript_put(&_judged->written,
                                   NULL,
                                   0u);
    d_internal_test_transcript_put(&_judged->printed,
                                   NULL,
                                   0u);

    return ( (!_judged->written.failed) &&
             (!_judged->printed.failed) );
}

// 6.2    The transcript written again
//------------------------------------------------------------------------------
/**
 * @brief Writes a transcript again: every line as it was, but each
 *        command's output lines whose replace is set, which become what it
 *        printed, a line that matched as written; each line ended as the
 *        file's first was.
 *
 * @param[out] _out     the bytes.
 * @param[in]  _t       the transcript.
 * @param[in]  _judged  its commands judged.
 */
static
void
d_internal_test_transcript_again(
    struct dj_internal_test_transcript_bytes*        _out,
    const struct dj_internal_test_transcript*        _t,
    const struct dj_internal_test_transcript_judged* _judged
)
{
    const char* const ending = (_t->crlf) ? "\r\n" : "\n";
    size_t            line   = 0u;

    for (size_t k = 0u; k <= _t->command_count; ++k)
    {
        const bool   last  = (k == _t->command_count);
        const size_t until = (last) ? _t->line_count
                                    : _t->commands[k].output;

        // the lines before its output, as they were
        for (; line < until; ++line)
        {
            d_internal_test_transcript_put(_out,
                                           _t->lines[line].bytes,
                                           _t->lines[line].length);
            d_internal_test_transcript_put_text(_out,
                                                ending);
        }

        // its output, as it was, or as printed
        if ( (last) ||
             (!_judged[k].replace) )
        {
            continue;
        }

        const struct dj_internal_test_transcript_bytes* const printed =
            &_judged[k].printed;

        for (size_t start = 0u; start < printed->length; )
        {
            const char* const end = (const char*)memchr(
                                        printed->bytes + start,
                                        '\n',
                                        printed->length - start);
            const size_t      cut = (end) ? (size_t)(end - printed->bytes)
                                          : printed->length;

            d_internal_test_transcript_put_text(_out,
                                                "  ");
            d_internal_test_transcript_put(_out,
                                           printed->bytes + start,
                                           cut - start);
            d_internal_test_transcript_put_text(_out,
                                                ending);
            start = cut + 1u;
        }

        line = _t->commands[k].output + _t->commands[k].outputs;
    }

    return;
}

/**
 * @brief Writes a file past any fault a test armed.
 *
 * @param[in] _path   the file.
 * @param[in] _bytes  what it holds.
 * @return 0, or the errno value.
 */
static
int
d_internal_test_transcript_write(
    const char*                                     _path,
    const struct dj_internal_test_transcript_bytes* _bytes
)
{
    int error = 0;

    d_test_faults_bypass(true);
    errno = 0;
    error = (d_file_write_all(_path,
                              _bytes->bytes,
                              _bytes->length) == 0)
                ? 0
                : ( (errno) ? errno : -1 );
    d_test_faults_bypass(false);

    return error;
}

// 6.3    The checks
//------------------------------------------------------------------------------
// dj_internal_test_transcript_settled
//   struct: how a run is settled: the suite, the transcript's file, the
// source that named it, the mode, and what was written.
struct dj_internal_test_transcript_settled
{
    struct dj_test_suite* suite;
    const char*           path;      // the transcript
    const char*           file;      // the source that names it
    int                   line;      // its line
    int                   mode;      // D_TEST_SNAPSHOT_*, --update folded in
    bool                  in_place;  // the transcript written again
    bool                  pending;   // NAME.t.new written
    char                  aside[D_INTERNAL_TEST_TRANSCRIPT_PATH + 8];
};

/**
 * @brief A command's check's name: its first line as written, cut where it
 *        is long, and " ..." where it goes on.
 *
 * @param[in]  _t        the transcript.
 * @param[in]  _command  the command.
 * @param[out] _out      receives the name.
 * @param[in]  _size     its room.
 */
static
void
d_internal_test_transcript_label(
    const struct dj_internal_test_transcript*         _t,
    const struct dj_internal_test_transcript_command* _command,
    char*                                             _out,
    size_t                                            _size
)
{
    const struct dj_internal_test_transcript_line* const line   =
        &_t->lines[_command->first];
    const size_t                                         length =
        line->length - 2u;
    const bool                                           more   =
        ( (length > D_INTERNAL_TEST_TRANSCRIPT_LABEL) ||
          (_command->lines > 1u) );

    (void)snprintf(_out,
                   _size,
                   "%.*s%s",
                   (int)((length > D_INTERNAL_TEST_TRANSCRIPT_LABEL)
                             ? D_INTERNAL_TEST_TRANSCRIPT_LABEL
                             : length),
                   line->bytes + 2u,
                   (more) ? " ..." : "");

    return;
}

/**
 * @brief Records a command's check: held; not run; written again or new,
 *        as the mode says; or failing with its lines beside what it
 *        printed.
 *
 * @param[in] _settled  how the run is settled.
 * @param[in] _t        the transcript.
 * @param[in] _k        the command's index.
 * @param[in] _judged   the command judged.
 * @param[in] _ended    the line of the command the shell ended in, or 0.
 * @param[in] _status   the shell's status.
 * @return whether the check held.
 */
static
bool
d_internal_test_transcript_record(
    const struct dj_internal_test_transcript_settled* _settled,
    const struct dj_internal_test_transcript*         _t,
    size_t                                            _k,
    const struct dj_internal_test_transcript_judged*  _judged,
    size_t                                            _ended,
    int                                               _status
)
{
    const struct dj_internal_test_transcript_command* const command =
        &_t->commands[_k];
    const int                                               line    =
        (int)_t->lines[command->first].number;
    const bool                                              aside   =
        ( (_judged->replace) &&
          (_settled->pending) );
    char label[D_INTERNAL_TEST_TRANSCRIPT_LABEL + 16]                 = {0};
    char named[sizeof(label) + D_INTERNAL_TEST_TRANSCRIPT_PATH + 32] = {0};
    char why[128]                                                    = {0};

    d_internal_test_transcript_label(_t,
                                     command,
                                     label,
                                     sizeof(label));

    // not run: the shell ended before it
    if (_judged->state == D_INTERNAL_TEST_TRANSCRIPT_NOT_RUN)
    {
        (void)snprintf(why,
                       sizeof(why),
                       "not run: the shell ended in line %zu's command, "
                       "with status %d",
                       _ended,
                       _status);

        return d_test_suite_check_msg(_settled->suite,
                                      false,
                                      label,
                                      why,
                                      _settled->path,
                                      line);
    }

    // held
    if (_judged->held)
    {
        return d_test_suite_check_msg(_settled->suite,
                                      true,
                                      label,
                                      NULL,
                                      _settled->path,
                                      line);
    }

    // written in place: updated, or new
    if ( (_judged->replace) &&
         (_settled->in_place) )
    {
        return (_settled->mode == D_TEST_SNAPSHOT_NEW)
                   ? d_test_suite_check_msg(_settled->suite,
                                            true,
                                            label,
                                            "written",
                                            _settled->path,
                                            line)
                   : d_test_suite_check_updated(_settled->suite,
                                                label,
                                                _settled->path);
    }

    // differs: its lines beside what it printed
    (void)snprintf(named,
                   sizeof(named),
                   "%s%s%s",
                   label,
                   (aside) ? ", pending " : "",
                   (aside) ? _settled->aside : "");

    return d_test_suite_check_text_at(
               _settled->suite,
               named,
               d_test_text_buffer(_judged->printed.bytes,
                                  _judged->printed.length),
               d_test_text_buffer(_judged->written.bytes,
                                  _judged->written.length),
               _settled->path,
               line);
}

/**
 * @brief Writes what the mode asks: the transcript again in place, for
 *        rewrite and new, or beside itself as NAME.t.new, for pending.
 *
 * @param[in,out] _settled  how the run is settled; what was written set.
 * @param[in]     _t        the transcript.
 * @param[in]     _judged   its commands judged.
 * @return 0, or the errno value of a write that failed.
 */
static
int
d_internal_test_transcript_written(
    struct dj_internal_test_transcript_settled*      _settled,
    const struct dj_internal_test_transcript*        _t,
    const struct dj_internal_test_transcript_judged* _judged
)
{
    struct dj_internal_test_transcript_bytes again   = { NULL, 0, 0, false };
    const bool                               pending =
        (_settled->mode == D_TEST_SNAPSHOT_PENDING);
    bool                                     any     = false;
    int                                      error   = 0;

    for (size_t k = 0u; k < _t->command_count; ++k)
    {
        any = ( (any) || (_judged[k].replace) );
    }

    (void)snprintf(_settled->aside,
                   sizeof(_settled->aside),
                   "%s.new",
                   _settled->path);

    // nothing to write
    if (!any)
    {
        return 0;
    }

    d_internal_test_transcript_again(&again,
                                     _t,
                                     _judged);
    error = (again.failed) ? ENOMEM
                           : d_internal_test_transcript_write(
                                 (pending) ? _settled->aside
                                           : _settled->path,
                                 &again);
    _settled->in_place = ( (error == 0) && (!pending) );
    _settled->pending  = ( (error == 0) && (pending) );
    free(again.bytes);

    return error;
}

/**
 * @brief Records what went wrong beside the commands: a write the mode
 *        asked for that failed, and output past the limit, dropped.
 *
 * @param[in] _settled  how the run was settled.
 * @param[in] _error    the errno value of the write, or 0.
 * @param[in] _cut      whether output was dropped.
 * @return `true` when neither went wrong.
 */
static
bool
d_internal_test_transcript_said(
    const struct dj_internal_test_transcript_settled* _settled,
    int                                               _error,
    bool                                              _cut
)
{
    char why[D_INTERNAL_TEST_TRANSCRIPT_PATH + 160] = {0};
    char reason[96]                                 = {0};
    bool held                                       = true;

    // a write that failed
    if (_error != 0)
    {
        (void)snprintf(why,
                       sizeof(why),
                       "%s could not be written: %s",
                       (_settled->mode == D_TEST_SNAPSHOT_PENDING)
                           ? _settled->aside
                           : _settled->path,
                       d_internal_test_transcript_reason(_error,
                                                         reason,
                                                         sizeof(reason)));
        held = d_test_suite_check_msg(_settled->suite,
                                      false,
                                      "transcript",
                                      why,
                                      _settled->file,
                                      _settled->line);
    }

    // output past the limit, dropped
    if (_cut)
    {
        held = ( (d_test_suite_check_msg(_settled->suite,
                                         false,
                                         "transcript",
                                         "the shell printed more than 64 "
                                         "MiB; the rest was dropped",
                                         _settled->file,
                                         _settled->line)) &&
                 (held) );
    }

    return held;
}

/**
 * @brief Settles a run: each command that ran judged, what the mode asks
 *        written, each command's check recorded, and a write that failed
 *        and output past the limit said.
 *
 * @param[in,out] _settled  how the run is settled: its suite, its files and
 *                          its source's line set; the mode is found here.
 * @param[in]     _t        the transcript.
 * @param[in]     _run      the shell's run.
 * @param[out]    _judged   the commands judged, the caller's to free.
 * @return whether every check held.
 */
static
bool
d_internal_test_transcript_settle(
    struct dj_internal_test_transcript_settled*   _settled,
    const struct dj_internal_test_transcript*     _t,
    const struct dj_internal_test_transcript_run* _run,
    struct dj_internal_test_transcript_judged*    _judged
)
{
    const int snapshot = d_test_suite_snapshot_mode(_settled->suite);
    const int mode     = ( (snapshot == D_TEST_SNAPSHOT_CHECK) &&
                           (d_test_suite_updating(_settled->suite)) )
                             ? D_TEST_SNAPSHOT_REWRITE
                             : snapshot;
    size_t    ended    = 0u;
    bool      held     = true;
    int       error    = 0;

    _settled->mode = mode;

    for (size_t k = 0u; k < _t->command_count; ++k)
    {
        const struct dj_internal_test_transcript_command* const command =
            &_t->commands[k];

        _judged[k].state = _run->ran[k].state;
        ended            = (_run->ran[k].state ==
                            D_INTERNAL_TEST_TRANSCRIPT_ENDED)
                               ? _t->lines[command->first].number
                               : ended;

        // not run: nothing to judge
        if (_judged[k].state == D_INTERNAL_TEST_TRANSCRIPT_NOT_RUN)
        {
            continue;
        }

        // no memory
        if (!d_internal_test_transcript_judge(&_judged[k],
                                              _t,
                                              command,
                                              _run,
                                              &_run->ran[k]))
        {
            return d_test_suite_check_msg(_settled->suite,
                                          false,
                                          "transcript",
                                          "no memory",
                                          _settled->file,
                                          _settled->line);
        }

        _judged[k].replace = ( (!_judged[k].held) &&
                               ( (mode == D_TEST_SNAPSHOT_REWRITE)  ||
                                 (mode == D_TEST_SNAPSHOT_PENDING)  ||
                                 ( (mode == D_TEST_SNAPSHOT_NEW) &&
                                   (command->outputs == 0u) ) ) );
    }

    error = d_internal_test_transcript_written(_settled,
                                               _t,
                                               _judged);

    for (size_t k = 0u; k < _t->command_count; ++k)
    {
        held = ( (d_internal_test_transcript_record(_settled,
                                                    _t,
                                                    k,
                                                    &_judged[k],
                                                    ended,
                                                    _run->status)) &&
                 (held) );
    }

    return ( (d_internal_test_transcript_said(_settled,
                                              error,
                                              _run->cut)) &&
             (held) );
}


//==============================================================================
// 7.  THE CHECK
//==============================================================================
// dj_internal_test_transcript_places
//   struct: the paths a run takes: the check's own directory, work in it,
// the script beside work, the transcript's own path made absolute and its
// directory, and the shell.
struct dj_internal_test_transcript_places
{
    char dir[D_INTERNAL_TEST_TRANSCRIPT_PATH];
    char work[D_INTERNAL_TEST_TRANSCRIPT_PATH];
    char script[D_INTERNAL_TEST_TRANSCRIPT_PATH];
    char absolute[D_INTERNAL_TEST_TRANSCRIPT_PATH];
    char testdir[D_INTERNAL_TEST_TRANSCRIPT_PATH];
    char shell[D_INTERNAL_TEST_TRANSCRIPT_SHELL];
};

/**
 * @brief Names the run's places: the transcript's directory, absolute, and
 *        the check's own directory, made, with work in it.
 *
 * @param[out] _places  the places.
 * @param[in]  _path    the transcript.
 * @param[out] _why     receives why they could not be had.
 * @param[in]  _size    its room.
 * @return `true` when they were.
 */
static
bool
d_internal_test_transcript_places(
    struct dj_internal_test_transcript_places* _places,
    const char*                                _path,
    char*                                      _why,
    size_t                                     _size
)
{
    bool made = false;

    // the transcript's directory, absolute
    if ( (!d_internal_test_transcript_made_absolute(_path,
                                                    _places->absolute,
                                                    sizeof(
                                                        _places->absolute)))
         ||
         (!d_internal_test_transcript_dir_of(_places->absolute,
                                             _places->testdir,
                                             sizeof(_places->testdir))) )
    {
        (void)snprintf(_why,
                       _size,
                       "the directory of %s could not be named",
                       _path);

        return false;
    }

    // the check's own, past any fault a test armed
    d_test_faults_bypass(true);
    made = d_internal_test_transcript_scratch(_places->dir,
                                              _places->work,
                                              sizeof(_places->dir),
                                              _why,
                                              _size);
    d_test_faults_bypass(false);

    return made;
}

/**
 * @brief Prepares the run: the shell resolved, the check's own directory,
 *        the script written there, and the command line.
 *
 * @param[in]  _t       the transcript.
 * @param[in]  _path    its file.
 * @param[in]  _shell   the shell named, or `NULL`.
 * @param[in]  _env     the variables given, or `NULL`.
 * @param[out] _line    receives the command line.
 * @param[out] _salt    receives the marks' word; 24 bytes.
 * @param[out] _why     receives why it could not be prepared.
 * @param[in]  _size    its room.
 * @return `true` when prepared.
 */
static
bool
d_internal_test_transcript_prepare(
    const struct dj_internal_test_transcript* _t,
    const char*                               _path,
    const char*                               _shell,
    const char* const*                        _env,
    struct dj_internal_test_transcript_bytes* _line,
    char*                                     _salt,
    char*                                     _why,
    size_t                                    _size
)
{
    // filled before it is read
    struct dj_internal_test_transcript_places  places;
    struct dj_internal_test_transcript_bytes   text    = { NULL, 0, 0, false };
    // filled before it is read
    struct dj_internal_test_transcript_setting setting;
    const size_t                               last    =
        d_internal_test_transcript_last_separator(_path);
    int                                        error   = 0;
    char                                       reason[96] = {0};

    memset(&places,
           0,
           sizeof(places));
    (void)d_test_transcript_shell(_shell,
                                  places.shell,
                                  sizeof(places.shell));
    d_internal_test_transcript_salt(_t,
                                    _salt,
                                    24u);
    setting.dialect  = d_test_transcript_dialect(places.shell);
    setting.salt     = _salt;
    setting.testdir  = places.testdir;
    setting.testfile = (last == D_INTERNAL_TEST_TRANSCRIPT_NONE)
                           ? _path
                           : _path + last + 1u;
    setting.work     = places.work;
    setting.env      = _env;

    // the places, then the script, written beside work
    if ( (!d_internal_test_transcript_places(&places,
                                             _path,
                                             _why,
                                             _size)) ||
         (!d_internal_test_transcript_script(&text,
                                             _t,
                                             &setting,
                                             _why,
                                             _size)) )
    {
        free(text.bytes);

        return false;
    }

    error = ( (text.failed) ||
              (d_dir_entry_path(places.script,
                                sizeof(places.script),
                                places.dir,
                                (setting.dialect ==
                                 D_TEST_TRANSCRIPT_DIALECT_CMD)
                                    ? "run.cmd"
                                    : "run.sh") == NULL) )
                ? ENOMEM
                : d_internal_test_transcript_write(places.script,
                                                   &text);
    free(text.bytes);

    // not written
    if (error != 0)
    {
        (void)snprintf(_why,
                       _size,
                       "the script could not be written in %s: %s",
                       places.dir,
                       d_internal_test_transcript_reason(error,
                                                         reason,
                                                         sizeof(reason)));

        return false;
    }

    d_internal_test_transcript_command_line(_line,
                                            places.shell,
                                            setting.dialect,
                                            places.script);

    return (!_line->failed);
}

/**
 * @brief Records why the commands did not run: the shell could not be
 *        started, what it printed could not be kept, or it never began the
 *        script, with the first of what it printed.
 *
 * @param[in] _suite   the suite, or `NULL`.
 * @param[in] _run     the shell's run.
 * @param[in] _error   the errno value of a start that failed, or 0.
 * @param[in] _shell   the command line.
 * @param[in] _file    the source that names the transcript.
 * @param[in] _line    its line.
 * @return `false`, the check's result.
 */
static
bool
d_internal_test_transcript_unstarted(
    struct dj_test_suite*                         _suite,
    const struct dj_internal_test_transcript_run* _run,
    int                                           _error,
    const char*                                   _shell,
    const char*                                   _file,
    int                                           _line
)
{
    char         why[D_INTERNAL_TEST_TRANSCRIPT_WHY + 200] = {0};
    char         reason[96]                                = {0};
    char         shown[121]                                = {0};
    const size_t length = (_run->output.length < 120u) ? _run->output.length
                                                        : 120u;

    // what it printed first, a control byte a space
    for (size_t i = 0u; i < length; ++i)
    {
        const unsigned char c = (unsigned char)_run->output.bytes[i];

        shown[i] = ( (c < 0x20u) || (c == 0x7Fu) ) ? ' ' : (char)c;
    }

    if (_error != 0)
    {
        (void)snprintf(why,
                       sizeof(why),
                       "the shell could not be started (%s): %s",
                       _shell,
                       d_internal_test_transcript_reason(_error,
                                                         reason,
                                                         sizeof(reason)));
    }
    else if (_run->output.failed)
    {
        (void)snprintf(why,
                       sizeof(why),
                       "no memory for what the shell printed (%s)",
                       _shell);
    }
    else
    {
        (void)snprintf(why,
                       sizeof(why),
                       "the shell did not run the script (%s): status %d%s%s",
                       _shell,
                       _run->status,
                       (length) ? ", printing: " : "",
                       shown);
    }

    return d_test_suite_check_msg(_suite,
                                  false,
                                  "transcript",
                                  why,
                                  _file,
                                  _line);
}

/**
 * @brief Lets a run's memory go: its commands judged, their runs, what the
 *        shell printed and the command line.
 *
 * @param[in] _judged  the commands judged, or `NULL`.
 * @param[in] _count   how many.
 * @param[in] _run     the shell's run.
 * @param[in] _line    the command line.
 */
static
void
d_internal_test_transcript_let_go(
    struct dj_internal_test_transcript_judged* _judged,
    size_t                                     _count,
    struct dj_internal_test_transcript_run*    _run,
    struct dj_internal_test_transcript_bytes*  _line
)
{
    for (size_t k = 0u; ( (_judged) && (k < _count) ); ++k)
    {
        free(_judged[k].written.bytes);
        free(_judged[k].printed.bytes);
    }

    free(_judged);
    free(_run->ran);
    free(_run->output.bytes);
    free(_line->bytes);

    return;
}

/**
 * @brief Runs a transcript read and settles it: the shell run, its output
 *        cut at the marks, each command judged, what the mode asks
 *        written, and each command's check recorded.
 *
 * @param[in] _suite    the suite, or `NULL`.
 * @param[in] _t        the transcript.
 * @param[in] _path     its file.
 * @param[in] _options  its options, or `NULL`.
 * @param[in] _file     the source that names it.
 * @param[in] _line     its line.
 * @return whether every command held.
 */
static
bool
d_internal_test_transcript_run(
    struct dj_test_suite*                     _suite,
    const struct dj_internal_test_transcript* _t,
    const char*                               _path,
    const struct dj_test_transcript_options*  _options,
    const char*                               _file,
    int                                       _line
)
{
    struct dj_internal_test_transcript_bytes   line    = { NULL, 0, 0, false };
    struct dj_internal_test_transcript_run     run;  // filled before it is read
    // filled before it is read
    struct dj_internal_test_transcript_settled settled;
    struct dj_internal_test_transcript_judged* judged  = NULL;
    char                                       salt[24] = {0};
    char why[D_INTERNAL_TEST_TRANSCRIPT_WHY]            = {0};
    const char* const                          shell   =
        ( (_options)         &&
          (_options->shell)  &&
          (_options->shell[0] != '\0') ) ? _options->shell
                                         : d_test_suite_transcript_shell(
                                               _suite);
    bool                                       held    = false;
    int                                        error   = 0;

    memset(&run,
           0,
           sizeof(run));
    memset(&settled,
           0,
           sizeof(settled));

    // prepared: the directory, the script, the command line
    if (!d_internal_test_transcript_prepare(_t,
                                            _path,
                                            shell,
                                            (_options) ? _options->env : NULL,
                                            &line,
                                            salt,
                                            why,
                                            sizeof(why)))
    {
        free(line.bytes);

        return d_test_suite_check_msg(_suite,
                                      false,
                                      "transcript",
                                      (why[0]) ? why : "no memory",
                                      _file,
                                      _line);
    }

    run.ran = (struct dj_internal_test_transcript_ran*)calloc(
                  _t->command_count,
                  sizeof(*run.ran));
    judged  = (struct dj_internal_test_transcript_judged*)calloc(
                  _t->command_count,
                  sizeof(*judged));
    d_test_faults_bypass(true);
    errno = 0;
    error = ( (run.ran) &&
              (judged) ) ? d_internal_test_transcript_pipe(line.bytes,
                                                           &run)
                         : ENOMEM;
    d_test_faults_bypass(false);

    // cut at the marks
    if ( (error == 0) &&
         (!run.output.failed) )
    {
        d_internal_test_transcript_marks_cut(&run,
                                             _t->command_count,
                                             salt);
    }

    // not started, or settled
    if ( (error != 0)         ||
         (run.output.failed)  ||
         (!run.started) )
    {
        held = d_internal_test_transcript_unstarted(_suite,
                                                    &run,
                                                    error,
                                                    line.bytes,
                                                    _file,
                                                    _line);
    }
    else
    {
        settled.suite = _suite;
        settled.path  = _path;
        settled.file  = _file;
        settled.line  = _line;
        held          = d_internal_test_transcript_settle(&settled,
                                                          _t,
                                                          &run,
                                                          judged);
    }

    d_internal_test_transcript_let_go(judged,
                                      _t->command_count,
                                      &run,
                                      &line);

    return held;
}
#endif  // D_FILE_PIPE_IS_AVAILABLE

/**
 * @brief Skips the test a check is made in: its suite's, or the one being
 *        run.
 *
 * @param[in,out] _suite   the suite, or `NULL`.
 * @param[in]     _reason  why.
 */
static
void
d_internal_test_transcript_skip(
    struct dj_test_suite* _suite,
    const char*           _reason
)
{
    if (_suite)
    {
        (void)d_test_suite_skip(_suite,
                                _reason);

        return;
    }

    d_test_suite_skip_current(_reason);

    return;
}

/*
d_test_transcript_check
  The transcript is read and judged before anything runs, so one that is not
well formed fails in every build; a build without process pipes then skips
the test.
*/
bool
d_test_transcript_check(
    struct dj_test_suite*                    _suite,
    const char*                              _path,
    const struct dj_test_transcript_options* _options,
    const char*                              _file,
    int                                      _line
)
{
    char                               path[D_INTERNAL_TEST_TRANSCRIPT_PATH] =
        {0};
    struct dj_internal_test_transcript t;  // filled before it is read
    bool                               held = false;

    memset(&t,
           0,
           sizeof(t));

    // no transcript named, or a path too long
    if ( (!_path)            ||
         (_path[0] == '\0')  ||
         (!d_internal_test_transcript_resolve(_path,
                                              _file,
                                              path,
                                              sizeof(path))) )
    {
        return d_test_suite_check_msg(_suite,
                                      false,
                                      "transcript",
                                      ( (_path) &&
                                        (_path[0] != '\0') )
                                          ? "its path is too long"
                                          : "no transcript named",
                                      _file,
                                      _line);
    }

    // read and judged: why not, at its line where it has one
    if (!d_internal_test_transcript_read(&t,
                                         path))
    {
        const bool at_line = ( (!t.unread) &&
                               (t.bad_line > 0u) );

        held = d_test_suite_check_msg(_suite,
                                      false,
                                      "transcript",
                                      t.why,
                                      (at_line) ? path : _file,
                                      (at_line) ? (int)t.bad_line : _line);
        d_internal_test_transcript_free(&t);

        return held;
    }

#if D_FILE_PIPE_IS_AVAILABLE
    held = d_internal_test_transcript_run(_suite,
                                          &t,
                                          path,
                                          _options,
                                          _file,
                                          _line);
#else
    (void)_options;
    d_internal_test_transcript_skip(_suite,
                                    "this build has no process pipes to run "
                                    "a shell through");
    held = true;
#endif  // D_FILE_PIPE_IS_AVAILABLE

    d_internal_test_transcript_free(&t);

    return held;
}


//==============================================================================
// 8.  A FOLDER OF TRANSCRIPTS
//==============================================================================

/**
 * @brief Orders two names by their bytes, for qsort.
 *
 * @param[in] _a  a name's place.
 * @param[in] _b  another's.
 * @return as strcmp's.
 */
static
int
d_internal_test_transcripts_order(
    const void* _a,
    const void* _b
)
{
    return strcmp(*(const char* const*)_a,
                  *(const char* const*)_b);
}

/**
 * @brief Lets a listing go.
 *
 * @param[in] _names  the names, or `NULL`.
 * @param[in] _count  how many.
 */
static
void
d_internal_test_transcripts_forget(
    char** _names,
    size_t _count
)
{
    for (size_t i = 0u; ( (_names) && (i < _count) ); ++i)
    {
        free(_names[i]);
    }

    free(_names);

    return;
}

/**
 * @brief Keeps one name of a listing, the list grown as it needs.
 *
 * @param[in,out] _names  the names.
 * @param[in,out] _count  how many.
 * @param[in,out] _room   the list's room.
 * @param[in]     _name   the name.
 * @return `true`, or `false` when out of memory.
 */
static
bool
d_internal_test_transcripts_keep(
    char***     _names,
    size_t*     _count,
    size_t*     _room,
    const char* _name
)
{
    const size_t length = strlen(_name);

    // the list grown
    if (*_count == *_room)
    {
        const size_t room  = (*_room) ? *_room * 2u : 16u;
        char** const grown = (char**)realloc(*_names,
                                             room * sizeof(**_names));

        // no memory
        if (!grown)
        {
            return false;
        }

        *_names = grown;
        *_room  = room;
    }

    (*_names)[*_count] = (char*)malloc(length + 1u);

    // no memory
    if (!(*_names)[*_count])
    {
        return false;
    }

    memcpy((*_names)[*_count],
           _name,
           length + 1u);
    ++*_count;

    return true;
}

/**
 * @brief Lists a folder's transcripts: the names of its regular files that
 *        end in .t and do not begin with a dot, in their bytes' order, read
 *        past any fault a test armed.
 *
 * @param[in]  _set    the folder.
 * @param[out] _names  receives the names, each and the list the caller's to
 *                     let go (d_internal_test_transcripts_forget).
 * @param[out] _count  receives how many.
 * @return 0, or the errno value when the folder could not be read.
 */
static
int
d_internal_test_transcripts_list(
    const struct dj_test_transcripts* _set,
    char***                           _names,
    size_t*                           _count
)
{
    char             dir[D_INTERNAL_TEST_TRANSCRIPT_PATH]  = {0};
    char             path[D_INTERNAL_TEST_TRANSCRIPT_PATH] = {0};
    struct dj_dir_t* handle                                = NULL;
    size_t           room                                  = 0u;
    int              error                                 = 0;

    *_names = NULL;
    *_count = 0u;

    // no folder, or its path too long
    if ( (!_set)       ||
         (!_set->dir)  ||
         (!d_internal_test_transcript_resolve(_set->dir,
                                              _set->file,
                                              dir,
                                              sizeof(dir))) )
    {
        return EINVAL;
    }

    d_test_faults_bypass(true);
    errno  = 0;
    handle = d_dir_open(dir);
    error  = (handle) ? 0 : ( (errno) ? errno : ENOENT );

    for (const char* name = NULL; ( (handle) && (error == 0) ); )
    {
        uint8_t      type   = DT_UNKNOWN;
        size_t       length = 0u;

        name = d_dir_read_name(handle,
                               &type);

        // the end
        if (!name)
        {
            break;
        }

        length = strlen(name);

        // a transcript: NAME.t, not hidden, a regular file
        if ( (length < 3u)        ||
             (name[0] == '.')     ||
             (strcmp(name + length - 2u,
                     ".t") != 0)  ||
             ( (type != DT_REG) &&
               ( (d_dir_entry_path(path,
                                   sizeof(path),
                                   dir,
                                   name) == NULL) ||
                 (d_file_is_regular(path) == 0) ) ) )
        {
            continue;
        }

        error = (d_internal_test_transcripts_keep(_names,
                                                  _count,
                                                  &room,
                                                  name)) ? 0 : ENOMEM;
    }

    // closed, then sorted, or let go
    if (handle)
    {
        (void)d_dir_close(handle);
    }

    d_test_faults_bypass(false);

    if (error != 0)
    {
        d_internal_test_transcripts_forget(*_names,
                                           *_count);
        *_names = NULL;
        *_count = 0u;

        return error;
    }

    if (*_count > 1u)
    {
        qsort(*_names,
              *_count,
              sizeof(**_names),
              &d_internal_test_transcripts_order);
    }

    return 0;
}

/*
d_test_transcripts_count
  Listed each time it is asked: a folder that cannot be read is one case,
which fails saying why.
*/
size_t
d_test_transcripts_count(
    const void* _source
)
{
    char**    names = NULL;
    size_t    count = 0u;
    const int error = d_internal_test_transcripts_list(
                          (const struct dj_test_transcripts*)_source,
                          &names,
                          &count);

    d_internal_test_transcripts_forget(names,
                                       count);

    return (error != 0) ? 1u : count;
}

/*
d_test_transcripts_at
  Listed again, so no case is kept between calls; a folder that cannot be
read gives its one case, "".
*/
const void*
d_test_transcripts_at(
    const void* _source,
    size_t      _index,
    void*       _scratch,
    size_t      _size
)
{
    char**      names  = NULL;
    size_t      count  = 0u;
    char* const out    = (char*)_scratch;
    const void* result = NULL;
    const int   error  = d_internal_test_transcripts_list(
                             (const struct dj_test_transcripts*)_source,
                             &names,
                             &count);

    // no room
    if ( (!out) ||
         (_size == 0u) )
    {
        d_internal_test_transcripts_forget(names,
                                           count);

        return NULL;
    }

    // the folder's one case, or the transcript's name where it fits
    if ( (error != 0) &&
         (_index == 0u) )
    {
        out[0] = '\0';
        result = out;
    }
    else if ( (error == 0)      &&
              (_index < count)  &&
              (strlen(names[_index]) < _size) )
    {
        memcpy(out,
               names[_index],
               strlen(names[_index]) + 1u);
        result = out;
    }

    d_internal_test_transcripts_forget(names,
                                       count);

    return result;
}

/*
d_test_transcripts_name
  The file's name, its .t left out; "none" for the case of a folder that
cannot be read.
*/
int
d_test_transcripts_name(
    const void* _source,
    const void* _case,
    size_t      _index,
    char*       _buffer,
    size_t      _size
)
{
    const char* const name   = (const char*)_case;
    size_t            length = 0u;

    (void)_source;
    (void)_index;

    // the folder's one case
    if ( (!name) ||
         (name[0] == '\0') )
    {
        return snprintf(_buffer,
                        _size,
                        "none");
    }

    length  = strlen(name);
    length -= ( (length > 2u) &&
                (strcmp(name + length - 2u,
                        ".t") == 0) ) ? 2u : 0u;

    return snprintf(_buffer,
                    _size,
                    "%.*s",
                    (int)length,
                    name);
}

/*
d_test_transcripts_check
  A case is its transcript, in the folder; no case is the folder's own: why
it could not be read, or that it holds none.
*/
bool
d_test_transcripts_check(
    struct dj_test_suite*                    _suite,
    const struct dj_test_transcripts*        _set,
    const char*                              _name,
    const struct dj_test_transcript_options* _options,
    int                                      _line
)
{
    char              path[D_INTERNAL_TEST_TRANSCRIPT_PATH] = {0};
    char              why[D_INTERNAL_TEST_TRANSCRIPT_WHY]   = {0};
    char              reason[96]                            = {0};
    const char* const file  = (_set) ? _set->file : NULL;
    const char* const dir   = ( (_set) && (_set->dir) ) ? _set->dir
                                                         : "(none)";
    char**            names = NULL;
    size_t            count = 0u;
    int               error = 0;

    // a case: its transcript, in the folder
    if ( (_name)             &&
         (_name[0] != '\0')  &&
         (_set)              &&
         (_set->dir) )
    {
        return (d_dir_entry_path(path,
                                 sizeof(path),
                                 _set->dir,
                                 _name) != NULL)
                   ? d_test_transcript_check(_suite,
                                             path,
                                             _options,
                                             file,
                                             _line)
                   : d_test_suite_check_msg(_suite,
                                            false,
                                            "transcript",
                                            "its path is too long",
                                            file,
                                            _line);
    }

    // none: why the folder could not be read, or that it holds none
    error = d_internal_test_transcripts_list(_set,
                                             &names,
                                             &count);
    d_internal_test_transcripts_forget(names,
                                       count);

    if (error == 0)
    {
        (void)snprintf(why,
                       sizeof(why),
                       "the folder %s holds no transcript",
                       dir);
        d_internal_test_transcript_skip(_suite,
                                        why);

        return true;
    }

    (void)snprintf(why,
                   sizeof(why),
                   "the folder %s could not be read: %s",
                   dir,
                   (error == EINVAL)
                       ? "no folder, or its path too long"
                       : ( (d_strerror_r(error,
                                         reason,
                                         sizeof(reason)) == 0)
                               ? reason
                               : "an error" ));

    return d_test_suite_check_msg(_suite,
                                  false,
                                  "transcripts",
                                  why,
                                  file,
                                  _line);
}
