/*******************************************************************************
* djinterp [test]                                                 test_pattern.c
*
* Patterns (test_pattern.h): a text checked against a script of directives,
* as LLVM's FileCheck checks one. The patterns are read into directives and
* each is judged well formed before any is matched; the labels are found
* first and cut the text into pieces; each piece's directives are then met
* in turn, a pattern built into a POSIX extended regular expression
* (c/util/dregex.h) as it is reached, so that a variable it uses holds what
* an earlier match gave it. A pattern matches within one line: each line is
* searched on its own.
*   A failure keeps where it happened and the text's line nearest what was
* wanted, by the edit distance between the line and the pattern's own text,
* its regexes and variables left out; the check shows that line beside the
* pattern.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/modules/test/c/test_pattern.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.27
*                                                            revised: 2026.12.28
*******************************************************************************/
#include "../../../../../inc/djinterp/modules/test/c/test_pattern.h"  // corresponding header
// std
#include <stdarg.h>  // va_list, va_start, va_end
#include <stdio.h>   // snprintf, vsnprintf
#include <stdlib.h>  // malloc, calloc, realloc, free
#include <string.h>  // memchr, memcmp, memcpy, memset, strchr, strlen
// djinterp
#include "../../../../../inc/djinterp/c/dckdint.h"          // d_ckd_add
#include "../../../../../inc/djinterp/c/filesys/file_io.h"  // d_file_read_all
#include "../../../../../inc/djinterp/c/string_fn.h"        // d_strerror_r
#include "../../../../../inc/djinterp/c/util/dregex.h"      // d_regex_*
#include "../../../../../inc/djinterp/config/c/filesys/cfg_file_common.h"  // FREE
#include "../../../../../inc/djinterp/modules/test/c/test_fault.h"  // bypass


/*
TABLE OF CONTENTS
=================
1.  THE PIECES
    ----------
    1.  Limits
    2.  Bytes that grow
    3.  The text's lines
2.  THE DIRECTIVES
    --------------
    1.  A run and its faults
    2.  Reading the patterns
3.  A PATTERN AS A REGULAR EXPRESSION
    ---------------------------------
4.  SEARCHING
    ---------
    1.  A region's lines
    2.  The nearest line
5.  THE DIRECTIVES IN TURN
    ----------------------
    1.  Variables
    2.  Each kind
    3.  A piece of the text
6.  NAMES
    -----
7.  MATCHING
    --------
8.  CHECKS
    ------
*/


//==============================================================================
// 1.  THE PIECES
//==============================================================================

// 1.1    Limits
//------------------------------------------------------------------------------
// D_INTERNAL_TEST_PATTERN_NEAR
//   constant: the bytes of a line and of a pattern's own text that the
// nearest line is judged by.
#define D_INTERNAL_TEST_PATTERN_NEAR        96

// D_INTERNAL_TEST_PATTERN_NEAR_LINES
//   constant: the lines a search's nearest line is chosen among.
#define D_INTERNAL_TEST_PATTERN_NEAR_LINES  4096

// D_INTERNAL_TEST_PATTERN_COUNT_MAX
//   constant: the largest n a CHECK-COUNT-n may ask for.
#define D_INTERNAL_TEST_PATTERN_COUNT_MAX   1000000

// D_INTERNAL_TEST_PATTERN_SHOWN
//   constant: the bytes of a line a failure's values show.
#define D_INTERNAL_TEST_PATTERN_SHOWN       160

// D_INTERNAL_TEST_PATTERN_NAME
//   constant: the room for a directive's name, NUL included.
#define D_INTERNAL_TEST_PATTERN_NAME        64

// 1.2    Bytes that grow
//------------------------------------------------------------------------------
// dj_internal_test_pattern_bytes
//   struct: bytes that grow as they are put, NUL-terminated; failed once
// memory ran out, and then nothing more is put.
struct dj_internal_test_pattern_bytes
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
 * @param[in]     _bytes   what to put.
 * @param[in]     _length  how many.
 */
static
void
d_internal_test_pattern_put(
    struct dj_internal_test_pattern_bytes* _out,
    const char*                            _bytes,
    size_t                                 _length
)
{
    size_t need = 0;

    // a failed buffer takes nothing more; the room needed, its terminator
    // counted, must be representable
    if ( (_out->failed)        ||
         (d_ckd_add(&need,
                    _out->length,
                    _length))  ||
         (d_ckd_add(&need,
                    need,
                    (size_t)1)) )
    {
        _out->failed = true;

        return;
    }

    // too small: double until it holds the need
    if (need > _out->capacity)
    {
        size_t grown = (_out->capacity) ? _out->capacity : (size_t)64;

        while (grown < need)
        {
            // the doubling must be representable
            if (d_ckd_add(&grown,
                          grown,
                          grown))
            {
                _out->failed = true;

                return;
            }
        }

        char* const bytes = (char*)realloc(_out->bytes,
                                           grown);

        // realloc failed: what was put stays, and the buffer fails
        if (!bytes)
        {
            _out->failed = true;

            return;
        }

        _out->bytes    = bytes;
        _out->capacity = grown;
    }

    // the bytes, then the terminator
    if (_length)
    {
        memcpy(_out->bytes + _out->length,
               _bytes,
               _length);
    }

    _out->length             += _length;
    _out->bytes[_out->length] = '\0';

    return;
}

/**
 * @brief Puts a NUL-terminated string at the end.
 *
 * @param[in,out] _out   the bytes.
 * @param[in]     _text  the string.
 */
static
void
d_internal_test_pattern_puts(
    struct dj_internal_test_pattern_bytes* _out,
    const char*                            _text
)
{
    d_internal_test_pattern_put(_out,
                                _text,
                                strlen(_text));

    return;
}

// 1.3    The text's lines
//------------------------------------------------------------------------------
// dj_internal_test_pattern_lines
//   struct: a text's lines: where each starts and where its bytes end, a
// carriage return before its newline left out. A newline that ends the text
// ends its last line; no empty line follows it.
struct dj_internal_test_pattern_lines
{
    const char* text;
    size_t      length;
    size_t*     starts;
    size_t*     ends;
    size_t      count;
};

/**
 * @brief Finds a text's lines.
 *
 * @param[out] _lines   the lines; freed by d_internal_test_pattern_lines_free.
 * @param[in]  _text    the text.
 * @param[in]  _length  its length.
 * @return `false` when memory ran out.
 */
static
bool
d_internal_test_pattern_lines(
    struct dj_internal_test_pattern_lines* _lines,
    const char*                            _text,
    size_t                                 _length
)
{
    size_t count = 0;
    size_t start = 0;

    memset(_lines,
           0,
           sizeof(*_lines));
    _lines->text   = _text;
    _lines->length = _length;

    // count them: each newline ends one, and bytes after the last make one
    for (size_t i = 0; i < _length; i++)
    {
        count += (_text[i] == '\n');
    }

    count += ( (_length) &&
               (_text[_length - 1] != '\n') );

    // no lines: nothing to hold
    if (!count)
    {
        return true;
    }

    _lines->starts = (size_t*)calloc(count,
                                     sizeof(size_t));
    _lines->ends   = (size_t*)calloc(count,
                                     sizeof(size_t));

    // no memory for either: none
    if ( (!_lines->starts) ||
         (!_lines->ends) )
    {
        free(_lines->starts);
        free(_lines->ends);
        _lines->starts = NULL;
        _lines->ends   = NULL;

        return false;
    }

    // each line: from its start to its newline, a carriage return dropped
    for (size_t i = 0; i < _length; i++)
    {
        if ( (_text[i] == '\n') ||
             (i + 1 == _length) )
        {
            size_t end = (_text[i] == '\n') ? i : (i + 1);

            if ( (end > start) &&
                 (_text[end - 1] == '\r') )
            {
                end--;
            }

            _lines->starts[_lines->count] = start;
            _lines->ends[_lines->count]   = end;
            _lines->count++;
            start = i + 1;
        }
    }

    return true;
}

/**
 * @brief Frees a text's lines.
 *
 * @param[in,out] _lines  the lines.
 */
static
void
d_internal_test_pattern_lines_free(
    struct dj_internal_test_pattern_lines* _lines
)
{
    free(_lines->starts);
    free(_lines->ends);
    _lines->starts = NULL;
    _lines->ends   = NULL;
    _lines->count  = 0;

    return;
}

/**
 * @brief The line a byte of the text is on.
 *
 * @param[in] _lines   the lines.
 * @param[in] _offset  the byte's offset; a newline is its line's.
 * @return the line's index; the count of lines for an offset past the last
 *         line and its newline.
 */
static
size_t
d_internal_test_pattern_line_at(
    const struct dj_internal_test_pattern_lines* _lines,
    size_t                                       _offset
)
{
    size_t low  = 0;
    size_t high = _lines->count;

    // the first line whose start is past the offset
    while (low < high)
    {
        const size_t middle = low + ( (high - low) / 2 );

        if (_lines->starts[middle] <= _offset)
        {
            low = middle + 1;
        }
        else
        {
            high = middle;
        }
    }

    // past the text, or no lines at all
    if ( (!low) ||
         (_offset >= _lines->length) )
    {
        return (_lines->count && (_offset < _lines->length)) ? 0
                                                             : _lines->count;
    }

    return low - 1;
}

/**
 * @brief A line's number as the faults say it, from 1; 0 for the text's
 *        end.
 *
 * @param[in] _lines   the lines.
 * @param[in] _offset  a byte's offset.
 * @return the number.
 */
static
size_t
d_internal_test_pattern_number(
    const struct dj_internal_test_pattern_lines* _lines,
    size_t                                       _offset
)
{
    const size_t line = d_internal_test_pattern_line_at(_lines,
                                                        _offset);

    return (line < _lines->count) ? (line + 1) : 0;
}


//==============================================================================
// 2.  THE DIRECTIVES
//==============================================================================

// 2.1    A run and its faults
//------------------------------------------------------------------------------
// dj_internal_test_pattern_directive
//   struct: one directive: its kind, COUNT's n, its line in the patterns, its
// pattern, and its line from the prefix on, as written.
struct dj_internal_test_pattern_directive
{
    int         kind;
    size_t      count;
    size_t      line;
    const char* pattern;
    size_t      length;
    const char* written;
    size_t      written_length;
};

// dj_internal_test_pattern_var
//   struct: a variable: its name, in the patterns, and the value it holds.
struct dj_internal_test_pattern_var
{
    const char* name;
    size_t      name_length;
    char*       value;
    size_t      value_length;
};

// dj_internal_test_pattern_run
//   struct: one match of a text against its patterns: the text's lines, the
// directives, the variables defined so far, the options and the result.
struct dj_internal_test_pattern_run
{
    struct dj_internal_test_pattern_lines      lines;
    struct dj_internal_test_pattern_directive* directives;
    size_t                                     count;
    struct dj_internal_test_pattern_var*       vars;
    size_t                                     var_count;
    const char*                                prefix;
    size_t                                     prefix_length;
    bool                                       strict;
    bool                                       whole_lines;
    struct dj_test_pattern_result*             result;
};

/**
 * @brief Sets the result's outcome and words, as vsnprintf writes them.
 *
 * @param[in,out] _run      the run.
 * @param[in]     _outcome  D_TEST_PATTERN_*.
 * @param[in]     _format   a printf format.
 * @return `false`, for the caller to return.
 */
static
bool
d_internal_test_pattern_fault(
    struct dj_internal_test_pattern_run* _run,
    int                                  _outcome,
    const char*                          _format,
    ...
) D_FORMAT_PRINTF(3, 4);

/*
d_internal_test_pattern_fault
  vsnprintf cuts the words to the result's room, and ends them with a NUL.
*/
static
bool
d_internal_test_pattern_fault(
    struct dj_internal_test_pattern_run* _run,
    int                                  _outcome,
    const char*                          _format,
    ...
)
{
    va_list args;

    _run->result->outcome = _outcome;

    va_start(args,
             _format);
    (void)vsnprintf(_run->result->why,
                    sizeof(_run->result->why),
                    _format,
                    args);
    va_end(args);

    return false;
}

/**
 * @brief Marks a directive the one at fault, and names it.
 *
 * @param[in,out] _run        the run.
 * @param[in]     _directive  the directive.
 * @param[out]    _name       receives its name, D_INTERNAL_TEST_PATTERN_NAME
 *                            bytes.
 * @return `_name`.
 */
static
const char*
d_internal_test_pattern_blame(
    struct dj_internal_test_pattern_run*             _run,
    const struct dj_internal_test_pattern_directive* _directive,
    char*                                            _name
)
{
    _run->result->kind         = _directive->kind;
    _run->result->pattern_line = _directive->line;

    return d_test_pattern_name(_directive->kind,
                               _run->prefix,
                               _directive->count,
                               _name,
                               D_INTERNAL_TEST_PATTERN_NAME);
}

// 2.2    Reading the patterns
//------------------------------------------------------------------------------
/**
 * @brief Whether a byte belongs in a word, as a prefix's neighbour.
 *
 * @param[in] _c  the byte.
 * @return `true` for a letter, a digit, '_' or '-'.
 */
static
bool
d_internal_test_pattern_word(
    char _c
)
{
    return ( ( (_c >= 'a') && (_c <= 'z') )  ||
             ( (_c >= 'A') && (_c <= 'Z') )  ||
             ( (_c >= '0') && (_c <= '9') )  ||
             (_c == '_')                     ||
             (_c == '-') );
}

/**
 * @brief Reads the word after a prefix's dash as a directive's kind.
 *
 * @param[in]  _word    the word, up to its colon.
 * @param[in]  _length  its length.
 * @param[out] _count   COUNT's n; 0 for one not in range.
 * @return the kind, or D_TEST_PATTERN_NONE for a word that is no directive.
 */
static
int
d_internal_test_pattern_kind(
    const char* _word,
    size_t      _length,
    size_t*     _count
)
{
    static const char* const words[] = { "NEXT", "SAME", "NOT", "DAG",
                                         "EMPTY", "LABEL" };
    static const int         kinds[] = { D_TEST_PATTERN_NEXT,
                                         D_TEST_PATTERN_SAME,
                                         D_TEST_PATTERN_NOT,
                                         D_TEST_PATTERN_DAG,
                                         D_TEST_PATTERN_EMPTY,
                                         D_TEST_PATTERN_LABEL };
    size_t                   n       = 0;

    *_count = 1;

    // the plain words
    for (size_t i = 0; i < (sizeof(words) / sizeof(words[0])); i++)
    {
        if ( (strlen(words[i]) == _length) &&
             (memcmp(words[i],
                     _word,
                     _length) == 0) )
        {
            return kinds[i];
        }
    }

    // anything but COUNT-n is no directive
    if ( (_length <= 6) ||
         (memcmp(_word,
                 "COUNT-",
                 6) != 0) )
    {
        return D_TEST_PATTERN_NONE;
    }

    // n, in decimal, while it stays in range
    for (size_t i = 6; i < _length; i++)
    {
        if ( (_word[i] < '0') ||
             (_word[i] > '9') )
        {
            return D_TEST_PATTERN_NONE;
        }

        if (n <= D_INTERNAL_TEST_PATTERN_COUNT_MAX)
        {
            n = (n * 10u) + (size_t)(_word[i] - '0');
        }
    }

    *_count = (n <= D_INTERNAL_TEST_PATTERN_COUNT_MAX) ? n : 0;

    return D_TEST_PATTERN_COUNT;
}

/**
 * @brief Where a prefix begins a directive in a line: PREFIX: or
 *        PREFIX-WORD:, the prefix a word of its own.
 *
 * @param[in]  _run     the run.
 * @param[in]  _line    the line, without its newline.
 * @param[in]  _length  its length.
 * @param[in]  _at      where the prefix stands.
 * @param[out] _colon   receives the colon's place.
 * @return 1 for a directive there, 0 for none.
 */
static
int
d_internal_test_pattern_begins(
    const struct dj_internal_test_pattern_run* _run,
    const char*                                _line,
    size_t                                     _length,
    size_t                                     _at,
    size_t*                                    _colon
)
{
    const size_t after = _at + _run->prefix_length;
    size_t       end   = after + 1;

    // the prefix, a word of its own, with a colon or a dash after it
    if ( (memcmp(_line + _at,
                 _run->prefix,
                 _run->prefix_length) != 0)                  ||
         ( (_at > 0) &&
           (d_internal_test_pattern_word(_line[_at - 1])) )  ||
         (after >= _length)                                  ||
         ( (_line[after] != ':') &&
           (_line[after] != '-') ) )
    {
        return 0;
    }

    // PREFIX:
    if (_line[after] == ':')
    {
        *_colon = after;

        return 1;
    }

    // PREFIX-WORD:, its word ending at the colon
    while ( (end < _length) &&
            (d_internal_test_pattern_word(_line[end])) )
    {
        end++;
    }

    // a word with no colon after it is prose
    if ( (end >= _length)     ||
         (_line[end] != ':')  ||
         (end == after + 1) )
    {
        return 0;
    }

    *_colon = end;

    return 1;
}

/**
 * @brief Reads a line's directive, the first a prefix there begins.
 *
 * @param[in,out] _run     the run; a fault set on its result.
 * @param[in]     _line    the line, without its newline.
 * @param[in]     _length  its length.
 * @param[in]     _number  its number in the patterns.
 * @param[out]    _out     receives the directive.
 * @return 1 for a directive, 0 for none, -1 for a fault.
 */
static
int
d_internal_test_pattern_directive(
    struct dj_internal_test_pattern_run*       _run,
    const char*                                _line,
    size_t                                     _length,
    size_t                                     _number,
    struct dj_internal_test_pattern_directive* _out
)
{
    const size_t p     = _run->prefix_length;
    size_t       colon = 0;
    size_t       at    = 0;

    // the first place a directive begins
    for (at = 0; (at + p) <= _length; at++)
    {
        if (d_internal_test_pattern_begins(_run,
                                           _line,
                                           _length,
                                           at,
                                           &colon))
        {
            break;
        }
    }

    // none in the line
    if ( (at + p) > _length )
    {
        return 0;
    }

    _out->kind  = D_TEST_PATTERN_CHECK;
    _out->count = 1;
    _out->line  = _number;

    // PREFIX-WORD: names its kind
    if (colon > (at + p))
    {
        _out->kind = d_internal_test_pattern_kind(_line + at + p + 1,
                                                  colon - (at + p + 1),
                                                  &_out->count);

        // a word that is no directive's
        if (_out->kind == D_TEST_PATTERN_NONE)
        {
            _run->result->pattern_line = _number;
            (void)d_internal_test_pattern_fault(_run,
                                                D_TEST_PATTERN_BAD,
                                                "line %zu of the patterns: "
                                                "%.*s is no directive",
                                                _number,
                                                (int)(colon - at),
                                                _line + at);

            return -1;
        }
    }

    size_t start = colon + 1;
    size_t stop  = _length;

    // the pattern: the rest of the line, its spaces trimmed
    while ( (start < stop) &&
            ( (_line[start] == ' ') ||
              (_line[start] == '\t') ) )
    {
        start++;
    }

    while ( (stop > start) &&
            ( (_line[stop - 1] == ' ') ||
              (_line[stop - 1] == '\t') ) )
    {
        stop--;
    }

    _out->pattern        = _line + start;
    _out->length         = stop - start;
    _out->written        = _line + at;
    _out->written_length = stop - at;

    return 1;
}

/**
 * @brief Whether a pattern uses or defines a variable.
 *
 * @param[in] _directive  the directive.
 * @return `true` when its pattern holds [[.
 */
static
bool
d_internal_test_pattern_has_var(
    const struct dj_internal_test_pattern_directive* _directive
)
{
    for (size_t i = 0; (i + 1) < _directive->length; i++)
    {
        if ( (_directive->pattern[i] == '[') &&
             (_directive->pattern[i + 1] == '[') )
        {
            return true;
        }
    }

    return false;
}

/**
 * @brief Says why a directive cannot stand as written, if it cannot.
 *
 * @param[in,out] _run        the run.
 * @param[in]     _directive  the directive.
 * @param[in]     _matched    whether a match comes before it in its piece.
 * @return `false` with the fault set when it cannot.
 */
static
bool
d_internal_test_pattern_well_formed(
    struct dj_internal_test_pattern_run*             _run,
    const struct dj_internal_test_pattern_directive* _directive,
    bool                                             _matched
)
{
    // filled before it is read
    char         name[D_INTERNAL_TEST_PATTERN_NAME];
    const size_t line = _directive->line;
    const int    kind = _directive->kind;

    (void)d_internal_test_pattern_blame(_run,
                                        _directive,
                                        name);

    // a count of 0, or past the most
    if ( (kind == D_TEST_PATTERN_COUNT) &&
         (_directive->count == 0) )
    {
        return d_internal_test_pattern_fault(_run,
                                             D_TEST_PATTERN_BAD,
                                             "line %zu of the patterns: a "
                                             "count of 0, or past %d",
                                             line,
                                             D_INTERNAL_TEST_PATTERN_COUNT_MAX);
    }

    // EMPTY takes no pattern; every other kind takes one
    if ( (kind == D_TEST_PATTERN_EMPTY) &&
         (_directive->length) )
    {
        return d_internal_test_pattern_fault(_run,
                                             D_TEST_PATTERN_BAD,
                                             "line %zu of the patterns: %s "
                                             "holds a pattern, and takes none",
                                             line,
                                             name);
    }

    if ( (kind != D_TEST_PATTERN_EMPTY) &&
         (!_directive->length) )
    {
        return d_internal_test_pattern_fault(_run,
                                             D_TEST_PATTERN_BAD,
                                             "line %zu of the patterns: %s "
                                             "holds no pattern",
                                             line,
                                             name);
    }

    // NEXT, SAME and EMPTY go by the match before them
    if ( ( (kind == D_TEST_PATTERN_NEXT)  ||
           (kind == D_TEST_PATTERN_SAME)  ||
           (kind == D_TEST_PATTERN_EMPTY) ) &&
         (!_matched) )
    {
        return d_internal_test_pattern_fault(_run,
                                             D_TEST_PATTERN_BAD,
                                             "line %zu of the patterns: %s "
                                             "with no match before it",
                                             line,
                                             name);
    }

    // a label stands alone: no variable in it
    if ( (kind == D_TEST_PATTERN_LABEL) &&
         (d_internal_test_pattern_has_var(_directive)) )
    {
        return d_internal_test_pattern_fault(_run,
                                             D_TEST_PATTERN_BAD,
                                             "line %zu of the patterns: %s "
                                             "defines or uses a variable, "
                                             "which a label cannot",
                                             line,
                                             name);
    }

    _run->result->kind         = D_TEST_PATTERN_NONE;
    _run->result->pattern_line = 0;

    return true;
}

/**
 * @brief Reads the patterns into directives, each judged well formed.
 *
 * @param[in,out] _run       the run.
 * @param[in]     _patterns  the patterns.
 * @param[in]     _length    their length.
 * @return `false` with the fault set when they cannot be read.
 */
static
bool
d_internal_test_pattern_read(
    struct dj_internal_test_pattern_run* _run,
    const char*                          _patterns,
    size_t                               _length
)
{
    size_t lines   = 1;
    size_t start   = 0;
    size_t number  = 0;
    bool   matched = false;

    for (size_t i = 0; i < _length; i++)
    {
        lines += (_patterns[i] == '\n');
    }

    _run->directives = (struct dj_internal_test_pattern_directive*)
                           calloc(lines,
                                  sizeof(*_run->directives));

    // no memory for them
    if (!_run->directives)
    {
        return d_internal_test_pattern_fault(_run,
                                             D_TEST_PATTERN_NO_MEMORY,
                                             "memory ran out");
    }

    // each line, its newline and a carriage return before it dropped
    for (size_t i = 0; i <= _length; i++)
    {
        if ( (i < _length) &&
             (_patterns[i] != '\n') )
        {
            continue;
        }

        size_t end = i;

        number++;

        if ( (end > start) &&
             (_patterns[end - 1] == '\r') )
        {
            end--;
        }

        struct dj_internal_test_pattern_directive* const directive =
            &_run->directives[_run->count];
        const int got = d_internal_test_pattern_directive(_run,
                                                          _patterns + start,
                                                          end - start,
                                                          number,
                                                          directive);

        start = i + 1;

        // a fault, or a line with no directive
        if (got < 0)
        {
            return false;
        }

        if (!got)
        {
            continue;
        }

        // a label is a match its piece's directives follow
        matched = ( (matched) ||
                    (directive->kind == D_TEST_PATTERN_LABEL) );

        if (!d_internal_test_pattern_well_formed(_run,
                                                 directive,
                                                 matched))
        {
            return false;
        }

        matched = ( (matched)                                  ||
                    (directive->kind == D_TEST_PATTERN_CHECK)  ||
                    (directive->kind == D_TEST_PATTERN_COUNT)  ||
                    (directive->kind == D_TEST_PATTERN_DAG) );
        _run->count++;
    }

    // patterns with no directive check nothing, which is a mistake
    if (!_run->count)
    {
        return d_internal_test_pattern_fault(_run,
                                             D_TEST_PATTERN_BAD,
                                             "the patterns hold no %s "
                                             "directive",
                                             _run->prefix);
    }

    return true;
}


//==============================================================================
// 3.  A PATTERN AS A REGULAR EXPRESSION
//==============================================================================

// dj_internal_test_pattern_built
//   struct: a directive's pattern built: its regex, how many groups it has,
// and the group each name it defines takes.
struct dj_internal_test_pattern_built
{
    struct dj_regex* regex;
    size_t           groups;
    size_t           defs;
    const char*      def_name[D_REGEX_GROUP_MAX];
    size_t           def_length[D_REGEX_GROUP_MAX];
    size_t           def_group[D_REGEX_GROUP_MAX];
};

/**
 * @brief Puts text that matches itself, its regex's special bytes escaped;
 *        a run of spaces and tabs as any run of them, unless `_strict`.
 *
 * @param[in,out] _out     the regex being built.
 * @param[in]     _text    the text.
 * @param[in]     _length  its length.
 * @param[in]     _strict  whether a space matches itself alone.
 */
static
void
d_internal_test_pattern_literal(
    struct dj_internal_test_pattern_bytes* _out,
    const char*                            _text,
    size_t                                 _length,
    bool                                   _strict
)
{
    for (size_t i = 0; i < _length; i++)
    {
        const char c = _text[i];

        // a run of spaces and tabs, as any run of them
        if ( (!_strict) &&
             ( (c == ' ') ||
               (c == '\t') ) )
        {
            while ( ( (i + 1) < _length ) &&
                    ( (_text[i + 1] == ' ') ||
                      (_text[i + 1] == '\t') ) )
            {
                i++;
            }

            d_internal_test_pattern_puts(_out,
                                         "[ \t]+");

            continue;
        }

        // a byte the regex reads otherwise, escaped
        if ( (c != '\0') &&
             (strchr(".[]()*+?{}|^$\\",
                     c) != NULL) )
        {
            d_internal_test_pattern_put(_out,
                                        "\\",
                                        1);
        }

        d_internal_test_pattern_put(_out,
                                    &c,
                                    1);
    }

    return;
}

/**
 * @brief Where a [[...]] ends: the first ]] outside its brackets, a
 *        backslash escaping the byte after it.
 *
 * @param[in] _text    the pattern.
 * @param[in] _from    the byte after its [[.
 * @param[in] _length  the pattern's length.
 * @return the place of its ]]; `_length` for none.
 */
static
size_t
d_internal_test_pattern_close(
    const char* _text,
    size_t      _from,
    size_t      _length
)
{
    size_t depth = 0;

    for (size_t i = _from; i < _length; i++)
    {
        if (_text[i] == '\\')
        {
            i++;
        }
        else if (_text[i] == '[')
        {
            depth++;
        }
        else if ( (_text[i] == ']') &&
                  (depth) )
        {
            depth--;
        }
        else if ( (_text[i] == ']')      &&
                  ( (i + 1) < _length )  &&
                  (_text[i + 1] == ']') )
        {
            return i;
        }
    }

    return _length;
}

/**
 * @brief How many groups a regex has, compiled alone.
 *
 * @param[in,out] _run        the run; a fault set on its result.
 * @param[in]     _directive  the directive it is in.
 * @param[in]     _regex      the regex.
 * @param[in]     _length     its length.
 * @param[out]    _groups     receives the count.
 * @return `false` with the fault set when it does not compile.
 */
static
bool
d_internal_test_pattern_groups(
    struct dj_internal_test_pattern_run*             _run,
    const struct dj_internal_test_pattern_directive* _directive,
    const char*                                      _regex,
    size_t                                           _length,
    size_t*                                          _groups
)
{
    struct dj_internal_test_pattern_bytes alone  = { NULL, 0, 0, false };
    enum dj_regex_status                  status = D_REGEX_OK;

    d_internal_test_pattern_put(&alone,
                                _regex,
                                _length);

    struct dj_regex* const regex = (alone.failed) ? NULL
                                                  : d_regex_compile(
                                                        alone.bytes,
                                                        &status);

    free(alone.bytes);

    // compiled: count, and let go
    if (regex)
    {
        *_groups = d_regex_group_count(regex);
        d_regex_free(regex);

        return true;
    }

    _run->result->pattern_line = _directive->line;
    _run->result->kind         = _directive->kind;

    return d_internal_test_pattern_fault(_run,
                                         ( (alone.failed) ||
                                           (status == D_REGEX_ERR_MEMORY) )
                                             ? D_TEST_PATTERN_NO_MEMORY
                                             : D_TEST_PATTERN_BAD,
                                         "line %zu of the patterns: the "
                                         "regex %.*s: %s",
                                         _directive->line,
                                         (int)_length,
                                         _regex,
                                         d_regex_status_text(status));
}

/**
 * @brief Whether a name is one: a letter or _, then letters, digits and _.
 *
 * @param[in] _name    the name.
 * @param[in] _length  its length.
 * @return `true` when it is.
 */
static
bool
d_internal_test_pattern_name_ok(
    const char* _name,
    size_t      _length
)
{
    // a letter or _ first
    if ( (!_length) ||
         ( (_name[0] >= '0') &&
           (_name[0] <= '9') ) )
    {
        return false;
    }

    for (size_t i = 0; i < _length; i++)
    {
        if ( (!d_internal_test_pattern_word(_name[i])) ||
             (_name[i] == '-') )
        {
            return false;
        }
    }

    return true;
}

/**
 * @brief The variable a name names, if one is defined.
 *
 * @param[in] _run     the run.
 * @param[in] _name    the name.
 * @param[in] _length  its length.
 * @return the variable, or `NULL`.
 */
static
struct dj_internal_test_pattern_var*
d_internal_test_pattern_var(
    const struct dj_internal_test_pattern_run* _run,
    const char*                                _name,
    size_t                                     _length
)
{
    for (size_t i = 0; i < _run->var_count; i++)
    {
        if ( (_run->vars[i].name_length == _length) &&
             (memcmp(_run->vars[i].name,
                     _name,
                     _length) == 0) )
        {
            return &_run->vars[i];
        }
    }

    return NULL;
}

/**
 * @brief Builds a [[NAME]] or [[NAME:regex]] into the regex.
 *
 * @param[in,out] _run        the run.
 * @param[in]     _directive  its directive.
 * @param[in]     _inside     what stands between [[ and ]].
 * @param[in]     _length     its length.
 * @param[in,out] _built      the pattern built so far.
 * @param[in,out] _out        the regex being built.
 * @return `false` with the fault set when it cannot be built.
 */
static
bool
d_internal_test_pattern_build_var(
    struct dj_internal_test_pattern_run*             _run,
    const struct dj_internal_test_pattern_directive* _directive,
    const char*                                      _inside,
    size_t                                           _length,
    struct dj_internal_test_pattern_built*           _built,
    struct dj_internal_test_pattern_bytes*           _out
)
{
    const char* const colon = (const char*)memchr(_inside,
                                                  ':',
                                                  _length);
    const size_t      name  = (colon) ? (size_t)(colon - _inside) : _length;
    size_t            inner = 0;

    // a name that is not one
    if (!d_internal_test_pattern_name_ok(_inside,
                                         name))
    {
        return d_internal_test_pattern_fault(_run,
                                             D_TEST_PATTERN_BAD,
                                             "line %zu of the patterns: "
                                             "[[%.*s]]: a name is a letter "
                                             "or _, then letters, digits and "
                                             "_",
                                             _directive->line,
                                             (int)_length,
                                             _inside);
    }

    // [[NAME]]: what it holds, matching itself
    if (!colon)
    {
        const struct dj_internal_test_pattern_var* const var =
            d_internal_test_pattern_var(_run,
                                        _inside,
                                        name);

        if (!var)
        {
            return d_internal_test_pattern_fault(_run,
                                                 D_TEST_PATTERN_BAD,
                                                 "line %zu of the patterns: "
                                                 "[[%.*s]], which no "
                                                 "directive before it "
                                                 "defines",
                                                 _directive->line,
                                                 (int)name,
                                                 _inside);
        }

        d_internal_test_pattern_literal(_out,
                                        var->value,
                                        var->value_length,
                                        true);

        return true;
    }

    // a NOT holds when nothing matches, so it can give nothing
    if (_directive->kind == D_TEST_PATTERN_NOT)
    {
        return d_internal_test_pattern_fault(_run,
                                             D_TEST_PATTERN_BAD,
                                             "line %zu of the patterns: "
                                             "[[%.*s]] defines a variable in "
                                             "a pattern that must not match",
                                             _directive->line,
                                             (int)_length,
                                             _inside);
    }

    // [[NAME:regex]]: the regex, a group the name takes
    if (!d_internal_test_pattern_groups(_run,
                                        _directive,
                                        colon + 1,
                                        _length - name - 1,
                                        &inner))
    {
        return false;
    }

    _built->def_name[_built->defs]   = _inside;
    _built->def_length[_built->defs] = name;
    _built->def_group[_built->defs]  = _built->groups + 1;
    _built->defs                    += (_built->defs < D_REGEX_GROUP_MAX);
    _built->groups                  += 1 + inner;
    d_internal_test_pattern_puts(_out,
                                 "(");
    d_internal_test_pattern_put(_out,
                                colon + 1,
                                _length - name - 1);
    d_internal_test_pattern_puts(_out,
                                 ")");

    return true;
}

/**
 * @brief Builds a {{regex}} into the regex, a group of its own.
 *
 * @param[in,out] _run        the run.
 * @param[in]     _directive  its directive.
 * @param[in,out] _at         where its {{ stands; moved past its }}.
 * @param[in,out] _built      the pattern built so far.
 * @param[in,out] _out        the regex being built.
 * @return `false` with the fault set when it cannot be built.
 */
static
bool
d_internal_test_pattern_build_regex(
    struct dj_internal_test_pattern_run*             _run,
    const struct dj_internal_test_pattern_directive* _directive,
    size_t*                                          _at,
    struct dj_internal_test_pattern_built*           _built,
    struct dj_internal_test_pattern_bytes*           _out
)
{
    const char* const p     = _directive->pattern;
    const size_t      n     = _directive->length;
    const size_t      from  = *_at + 2;
    size_t            end   = from;
    size_t            inner = 0;

    // its }}: the first after it
    while ( ( (end + 1) < n ) &&
            ( (p[end] != '}') ||
              (p[end + 1] != '}') ) )
    {
        end++;
    }

    // {{ with no }}: the rest is no regex
    if ( (end + 1) >= n )
    {
        return d_internal_test_pattern_fault(_run,
                                             D_TEST_PATTERN_BAD,
                                             "line %zu of the patterns: {{ "
                                             "with no }} after it",
                                             _directive->line);
    }

    // a regex that does not compile alone
    if (!d_internal_test_pattern_groups(_run,
                                        _directive,
                                        p + from,
                                        end - from,
                                        &inner))
    {
        return false;
    }

    _built->groups += 1 + inner;
    d_internal_test_pattern_puts(_out,
                                 "(");
    d_internal_test_pattern_put(_out,
                                p + from,
                                end - from);
    d_internal_test_pattern_puts(_out,
                                 ")");
    *_at = end + 2;

    return true;
}

/**
 * @brief Builds a [[...]] into the regex: a variable used, or one defined.
 *
 * @param[in,out] _run        the run.
 * @param[in]     _directive  its directive.
 * @param[in,out] _at         where its [[ stands; moved past its ]].
 * @param[in,out] _built      the pattern built so far.
 * @param[in,out] _out        the regex being built.
 * @return `false` with the fault set when it cannot be built.
 */
static
bool
d_internal_test_pattern_build_brackets(
    struct dj_internal_test_pattern_run*             _run,
    const struct dj_internal_test_pattern_directive* _directive,
    size_t*                                          _at,
    struct dj_internal_test_pattern_built*           _built,
    struct dj_internal_test_pattern_bytes*           _out
)
{
    const char* const p    = _directive->pattern;
    const size_t      n    = _directive->length;
    const size_t      from = *_at + 2;
    const size_t      end  = d_internal_test_pattern_close(p,
                                                           from,
                                                           n);

    // [[ with no ]]
    if (end >= n)
    {
        return d_internal_test_pattern_fault(_run,
                                             D_TEST_PATTERN_BAD,
                                             "line %zu of the patterns: [[ "
                                             "with no ]] after it",
                                             _directive->line);
    }

    *_at = end + 2;

    return d_internal_test_pattern_build_var(_run,
                                             _directive,
                                             p + from,
                                             end - from,
                                             _built,
                                             _out);
}

/**
 * @brief Where a run of a pattern's text ends: at the next {{ or [[, or a
 *        NUL, or the pattern's end.
 *
 * @param[in] _p     the pattern.
 * @param[in] _n     its length.
 * @param[in] _from  where the text begins.
 * @return the byte after the run.
 */
static
size_t
d_internal_test_pattern_text_end(
    const char* _p,
    size_t      _n,
    size_t      _from
)
{
    size_t end = _from + 1;

    while ( (end < _n)         &&
            (_p[end] != '\0')  &&
            ( ( (end + 1) >= _n ) ||
              ( ( (_p[end] != '{') || (_p[end + 1] != '{') ) &&
                ( (_p[end] != '[') || (_p[end + 1] != '[') ) ) ) )
    {
        end++;
    }

    return end;
}

/**
 * @brief Compiles a pattern's regex once it is built, or says why it
 *        cannot be.
 *
 * @param[in,out] _run        the run.
 * @param[in]     _directive  its directive.
 * @param[in,out] _built      the pattern built; receives the regex.
 * @param[in]     _out        the regex's text.
 * @return `false` with the fault set when it cannot be compiled.
 */
static
bool
d_internal_test_pattern_compile(
    struct dj_internal_test_pattern_run*             _run,
    const struct dj_internal_test_pattern_directive* _directive,
    struct dj_internal_test_pattern_built*           _built,
    const struct dj_internal_test_pattern_bytes*     _out
)
{
    enum dj_regex_status status = D_REGEX_OK;

    // the groups past what one regex holds
    if (_built->groups > D_REGEX_GROUP_MAX)
    {
        return d_internal_test_pattern_fault(_run,
                                             D_TEST_PATTERN_BAD,
                                             "line %zu of the patterns: more "
                                             "than %d groups in one pattern",
                                             _directive->line,
                                             D_REGEX_GROUP_MAX);
    }

    // the regex's text, which memory may not have held
    if (_out->failed)
    {
        return d_internal_test_pattern_fault(_run,
                                             D_TEST_PATTERN_NO_MEMORY,
                                             "memory ran out");
    }

    _built->regex = d_regex_compile(_out->bytes,
                                    &status);

    // compiled, or why not
    if (!_built->regex)
    {
        return d_internal_test_pattern_fault(_run,
                                             (status == D_REGEX_ERR_MEMORY)
                                                 ? D_TEST_PATTERN_NO_MEMORY
                                                 : D_TEST_PATTERN_BAD,
                                             "line %zu of the patterns: "
                                             "%.*s: %s",
                                             _directive->line,
                                             (int)_directive->length,
                                             _directive->pattern,
                                             d_regex_status_text(status));
    }

    return true;
}

/**
 * @brief Builds a directive's pattern into its regex, its variables' values
 *        as they stand.
 *
 * @param[in,out] _run        the run.
 * @param[in]     _directive  the directive.
 * @param[out]    _built      receives the regex; d_regex_free frees it.
 * @return `false` with the fault set when it cannot be built.
 */
static
bool
d_internal_test_pattern_build(
    struct dj_internal_test_pattern_run*             _run,
    const struct dj_internal_test_pattern_directive* _directive,
    struct dj_internal_test_pattern_built*           _built
)
{
    struct dj_internal_test_pattern_bytes out   = { NULL, 0, 0, false };
    const char* const                     p     = _directive->pattern;
    const size_t                          n     = _directive->length;
    const bool                            loose = ( (_run->whole_lines) &&
                                                    (!_run->strict) );
    bool                                  ok    = true;

    memset(_built,
           0,
           sizeof(*_built));
    d_internal_test_pattern_puts(&out,
                                 (_run->whole_lines) ? "^" : "");
    d_internal_test_pattern_puts(&out,
                                 (loose) ? "[ \t]*" : "");

    // each piece: a {{regex}}, a [[variable]], or a run of text
    for (size_t i = 0; (ok) && (i < n); )
    {
        const bool two = ( (i + 1) < n );

        // a NUL ends a regex's text, so no pattern may hold one
        if (p[i] == '\0')
        {
            ok = d_internal_test_pattern_fault(_run,
                                               D_TEST_PATTERN_BAD,
                                               "line %zu of the patterns: a "
                                               "NUL byte",
                                               _directive->line);
        }
        else if ( (two)          &&
                  (p[i] == '{')  &&
                  (p[i + 1] == '{') )
        {
            ok = d_internal_test_pattern_build_regex(_run,
                                                     _directive,
                                                     &i,
                                                     _built,
                                                     &out);
        }
        else if ( (two)          &&
                  (p[i] == '[')  &&
                  (p[i + 1] == '[') )
        {
            ok = d_internal_test_pattern_build_brackets(_run,
                                                        _directive,
                                                        &i,
                                                        _built,
                                                        &out);
        }
        else
        {
            const size_t end = d_internal_test_pattern_text_end(p,
                                                                n,
                                                                i);

            d_internal_test_pattern_literal(&out,
                                            p + i,
                                            end - i,
                                            _run->strict);
            i = end;
        }
    }

    // the end of a whole line, then the regex
    d_internal_test_pattern_puts(&out,
                                 (loose) ? "[ \t]*" : "");
    d_internal_test_pattern_puts(&out,
                                 (_run->whole_lines) ? "$" : "");
    ok = ( (ok) &&
           (d_internal_test_pattern_compile(_run,
                                            _directive,
                                            _built,
                                            &out)) );
    free(out.bytes);

    // a fault names the directive it is in
    if (!ok)
    {
        _run->result->pattern_line = _directive->line;
        _run->result->kind         = _directive->kind;
    }

    return ok;
}


//==============================================================================
// 4.  SEARCHING
//==============================================================================

// 4.1    A region's lines
//------------------------------------------------------------------------------
// dj_internal_test_pattern_seen
//   struct: a directive's pattern built and its first match in a region:
// where it starts and ends in the text, its line, and its groups' extents
// within that line, until its variables are defined.
struct dj_internal_test_pattern_seen
{
    struct dj_internal_test_pattern_built built;
    struct dj_regex_match                 groups[D_REGEX_GROUP_MAX + 1];
    size_t                                start;
    size_t                                end;
    size_t                                line;
};

/**
 * @brief Finds a built pattern's first match in a region of the text, each
 *        line searched on its own, the region's ends cutting the lines they
 *        fall in. An empty region holds no match.
 *
 * @param[in,out] _run        the run; a fault set on its result.
 * @param[in]     _directive  the directive the pattern is.
 * @param[in]     _from       the region's first byte.
 * @param[in]     _to         the byte after its last.
 * @param[in,out] _seen       the pattern built; receives the match.
 * @return 1 for a match, 0 for none, -1 for a fault.
 */
static
int
d_internal_test_pattern_find(
    struct dj_internal_test_pattern_run*             _run,
    const struct dj_internal_test_pattern_directive* _directive,
    size_t                                           _from,
    size_t                                           _to,
    struct dj_internal_test_pattern_seen*            _seen
)
{
    const struct dj_internal_test_pattern_lines* const lines = &_run->lines;
    const size_t want = _seen->built.groups + 1;

    // an empty region, or one past the text
    if (_from >= _to)
    {
        return 0;
    }

    for (size_t line = d_internal_test_pattern_line_at(lines,
                                                       _from);
         line < lines->count;
         line++)
    {
        const size_t start  = lines->starts[line];
        const size_t stop   = (lines->ends[line] < _to) ? lines->ends[line]
                                                        : _to;
        const size_t at     = (_from > start) ? (_from - start) : 0;
        struct dj_regex_match whole = { 0, 0 };
        bool                  hit   = false;

        // past the region's end; or `_from` past this line's bytes
        if (start >= _to)
        {
            break;
        }

        if ( (stop < start) ||
             (at > (stop - start)) )
        {
            continue;
        }

        // with groups, when the pattern defines a name
        if (_seen->built.defs)
        {
            const enum dj_regex_status status =
                d_regex_search_groups(_seen->built.regex,
                                      lines->text + start,
                                      stop - start,
                                      at,
                                      _seen->groups,
                                      want);

            // memory, or a budget the groups' pass ran past
            if (status != D_REGEX_OK)
            {
                _run->result->kind         = _directive->kind;
                _run->result->pattern_line = _directive->line;

                return (d_internal_test_pattern_fault(_run,
                            (status == D_REGEX_ERR_MEMORY)
                                ? D_TEST_PATTERN_NO_MEMORY
                                : D_TEST_PATTERN_BAD,
                            "line %zu of the patterns: %s, as the regex's "
                            "groups were found",
                            _directive->line,
                            d_regex_status_text(status))) ? 0 : -1;
            }

            hit   = (_seen->groups[0].start != D_REGEX_NO_MATCH);
            whole = _seen->groups[0];
        }
        else
        {
            hit = d_regex_search(_seen->built.regex,
                                 lines->text + start,
                                 stop - start,
                                 at,
                                 &whole);
        }

        // the first match: where it is in the text
        if (hit)
        {
            _seen->start = start + whole.start;
            _seen->end   = _seen->start + whole.length;
            _seen->line  = line;

            return 1;
        }
    }

    return 0;
}

// 4.2    The nearest line
//------------------------------------------------------------------------------
/**
 * @brief A pattern's own text, its regexes and variables left out and a run
 *        of spaces one space: what a line near it is judged against.
 *
 * @param[in]  _directive  the directive.
 * @param[out] _out        receives it, D_INTERNAL_TEST_PATTERN_NEAR bytes.
 * @return its length.
 */
static
size_t
d_internal_test_pattern_own(
    const struct dj_internal_test_pattern_directive* _directive,
    char*                                            _out
)
{
    const char* const p = _directive->pattern;
    const size_t      n = _directive->length;
    size_t            got = 0;

    for (size_t i = 0; (i < n) && (got < D_INTERNAL_TEST_PATTERN_NEAR); )
    {
        // a regex: passed over, to its }}
        if ( ( (i + 1) < n )  &&
             (p[i] == '{')    &&
             (p[i + 1] == '{') )
        {
            i += 2;

            while ( ( (i + 1) < n ) &&
                    ( (p[i] != '}') ||
                      (p[i + 1] != '}') ) )
            {
                i++;
            }

            i += 2;

            continue;
        }

        // a variable: passed over, to its ]]
        if ( ( (i + 1) < n )  &&
             (p[i] == '[')    &&
             (p[i + 1] == '[') )
        {
            i = d_internal_test_pattern_close(p,
                                              i + 2,
                                              n) + 2;

            continue;
        }

        // a run of spaces, one
        if ( (p[i] == ' ') ||
             (p[i] == '\t') )
        {
            if ( (got) &&
                 (_out[got - 1] != ' ') )
            {
                _out[got++] = ' ';
            }

            i++;

            continue;
        }

        _out[got++] = p[i++];
    }

    return got;
}

/**
 * @brief The edit distance between two texts, each cut to
 *        D_INTERNAL_TEST_PATTERN_NEAR bytes.
 *
 * @param[in] _a         one text.
 * @param[in] _a_length  its length.
 * @param[in] _b         the other.
 * @param[in] _b_length  its length.
 * @return the fewest bytes put in, taken out or changed to make one the
 *         other.
 */
static
size_t
d_internal_test_pattern_distance(
    const char* _a,
    size_t      _a_length,
    const char* _b,
    size_t      _b_length
)
{
    size_t       row[D_INTERNAL_TEST_PATTERN_NEAR + 1];
    size_t       next[D_INTERNAL_TEST_PATTERN_NEAR + 1];
    const size_t a = (_a_length < D_INTERNAL_TEST_PATTERN_NEAR)
                         ? _a_length
                         : D_INTERNAL_TEST_PATTERN_NEAR;
    const size_t b = (_b_length < D_INTERNAL_TEST_PATTERN_NEAR)
                         ? _b_length
                         : D_INTERNAL_TEST_PATTERN_NEAR;

    for (size_t j = 0; j <= b; j++)
    {
        row[j] = j;
    }

    // a row for each byte of the one, over the bytes of the other
    for (size_t i = 1; i <= a; i++)
    {
        next[0] = i;

        for (size_t j = 1; j <= b; j++)
        {
            const size_t changed = row[j - 1] + (_a[i - 1] != _b[j - 1]);
            const size_t put     = next[j - 1] + 1;
            const size_t taken   = row[j] + 1;
            size_t       best    = (changed < put) ? changed : put;

            next[j] = (taken < best) ? taken : best;
        }

        memcpy(row,
               next,
               (b + 1) * sizeof(size_t));
    }

    return row[b];
}

/**
 * @brief The line of a region nearest what a directive wanted, by the edit
 *        distance between the line, its spaces trimmed, and the pattern's
 *        own text; the region's first line for a pattern all regex.
 *
 * @param[in] _run        the run.
 * @param[in] _directive  the directive.
 * @param[in] _from       the region's first byte.
 * @param[in] _to         the byte after its last.
 * @return the line's number, from 1; 0 for a region with no line.
 */
static
size_t
d_internal_test_pattern_near(
    const struct dj_internal_test_pattern_run*       _run,
    const struct dj_internal_test_pattern_directive* _directive,
    size_t                                           _from,
    size_t                                           _to
)
{
    const struct dj_internal_test_pattern_lines* const lines = &_run->lines;
    char         own[D_INTERNAL_TEST_PATTERN_NEAR];  // filled before it is read
    const size_t first     = d_internal_test_pattern_line_at(lines,
                                                             _from);
    const size_t own_size  = d_internal_test_pattern_own(_directive,
                                                         own);
    size_t       best      = (size_t)-1;
    size_t       best_line = 0;

    // no line, or nothing to judge one by
    if (first >= lines->count)
    {
        return 0;
    }

    if (!own_size)
    {
        return first + 1;
    }

    for (size_t line = first, seen = 0;
         (line < lines->count) && (seen < D_INTERNAL_TEST_PATTERN_NEAR_LINES);
         line++, seen++)
    {
        size_t s = ( (line == first) &&
                     (_from > lines->starts[line]) ) ? _from
                                                     : lines->starts[line];
        size_t e = (lines->ends[line] < _to) ? lines->ends[line] : _to;

        // past the region
        if ( (lines->starts[line] >= _to) &&
             (line != first) )
        {
            break;
        }

        e = (e < s) ? s : e;

        // the line's spaces trimmed
        while ( (s < e) &&
                ( (lines->text[s] == ' ') ||
                  (lines->text[s] == '\t') ) )
        {
            s++;
        }

        while ( (e > s) &&
                ( (lines->text[e - 1] == ' ') ||
                  (lines->text[e - 1] == '\t') ) )
        {
            e--;
        }

        const size_t d = d_internal_test_pattern_distance(own,
                                                          own_size,
                                                          lines->text + s,
                                                          e - s);

        if (d < best)
        {
            best      = d;
            best_line = line + 1;
        }

        if (!best)
        {
            break;
        }
    }

    return best_line;
}


//==============================================================================
// 5.  THE DIRECTIVES IN TURN
//==============================================================================

// 5.1    Variables
//------------------------------------------------------------------------------
/**
 * @brief Defines a variable, or gives one defined before a new value.
 *
 * @param[in,out] _run         the run.
 * @param[in]     _directive   the directive that defines it.
 * @param[in]     _name        its name.
 * @param[in]     _length      the name's length.
 * @param[in]     _value       its value.
 * @param[in]     _value_size  the value's length.
 * @return `false` with the fault set when it cannot be.
 */
static
bool
d_internal_test_pattern_define(
    struct dj_internal_test_pattern_run*             _run,
    const struct dj_internal_test_pattern_directive* _directive,
    const char*                                      _name,
    size_t                                           _length,
    const char*                                      _value,
    size_t                                           _value_size
)
{
    struct dj_internal_test_pattern_var* var =
        d_internal_test_pattern_var(_run,
                                    _name,
                                    _length);
    char* const copy = (char*)malloc(_value_size + 1);

    // no memory for the value
    if (!copy)
    {
        return d_internal_test_pattern_fault(_run,
                                             D_TEST_PATTERN_NO_MEMORY,
                                             "memory ran out");
    }

    // a new name, while there is room for one
    if (!var)
    {
        if (_run->var_count >= (size_t)D_CFG_TEST_PATTERN_VARIABLES)
        {
            free(copy);
            _run->result->kind         = _directive->kind;
            _run->result->pattern_line = _directive->line;

            return d_internal_test_pattern_fault(_run,
                                                 D_TEST_PATTERN_BAD,
                                                 "line %zu of the patterns: "
                                                 "more variables than the %d "
                                                 "a check may define",
                                                 _directive->line,
                                                 D_CFG_TEST_PATTERN_VARIABLES);
        }

        var              = &_run->vars[_run->var_count++];
        var->name        = _name;
        var->name_length = _length;
        var->value       = NULL;
    }

    if (_value_size)
    {
        memcpy(copy,
               _value,
               _value_size);
    }

    copy[_value_size] = '\0';
    free(var->value);
    var->value        = copy;
    var->value_length = _value_size;

    return true;
}

/**
 * @brief Builds a directive's pattern and finds its first match in a
 *        region; its variables wait for d_internal_test_pattern_keep.
 *
 * @param[in,out] _run        the run.
 * @param[in]     _directive  the directive.
 * @param[in]     _from       the region's first byte.
 * @param[in]     _to         the byte after its last.
 * @param[out]    _seen       receives the pattern and its match; let go by
 *                            d_internal_test_pattern_keep or _release.
 * @return 1 for a match, 0 for none, -1 for a fault.
 */
static
int
d_internal_test_pattern_seek(
    struct dj_internal_test_pattern_run*             _run,
    const struct dj_internal_test_pattern_directive* _directive,
    size_t                                           _from,
    size_t                                           _to,
    struct dj_internal_test_pattern_seen*            _seen
)
{
    memset(_seen,
           0,
           sizeof(*_seen));

    // a pattern that cannot be built
    if (!d_internal_test_pattern_build(_run,
                                       _directive,
                                       &_seen->built))
    {
        return -1;
    }

    return d_internal_test_pattern_find(_run,
                                        _directive,
                                        _from,
                                        _to,
                                        _seen);
}

/**
 * @brief Lets a seen pattern go.
 *
 * @param[in,out] _seen  the pattern.
 */
static
void
d_internal_test_pattern_release(
    struct dj_internal_test_pattern_seen* _seen
)
{
    d_regex_free(_seen->built.regex);
    _seen->built.regex = NULL;

    return;
}

/**
 * @brief Defines what a match's groups give the names its pattern defines,
 *        and lets the pattern go.
 *
 * @param[in,out] _run        the run.
 * @param[in]     _directive  the directive.
 * @param[in,out] _seen       the pattern and its match.
 * @return `false` with the fault set when a name cannot be defined.
 */
static
bool
d_internal_test_pattern_keep(
    struct dj_internal_test_pattern_run*             _run,
    const struct dj_internal_test_pattern_directive* _directive,
    struct dj_internal_test_pattern_seen*            _seen
)
{
    const char* const line = _run->lines.text +
                             _run->lines.starts[_seen->line];
    bool              ok   = true;

    for (size_t k = 0; (ok) && (k < _seen->built.defs); k++)
    {
        const struct dj_regex_match group =
            _seen->groups[_seen->built.def_group[k]];
        const bool took = (group.start != D_REGEX_NO_MATCH);

        ok = d_internal_test_pattern_define(_run,
                                            _directive,
                                            _seen->built.def_name[k],
                                            _seen->built.def_length[k],
                                            (took) ? (line + group.start)
                                                   : "",
                                            (took) ? group.length : 0);
    }

    d_internal_test_pattern_release(_seen);

    return ok;
}

// 5.2    Each kind
//------------------------------------------------------------------------------
// dj_internal_test_pattern_place
//   struct: where a piece's directives stand: where the next search starts,
// the last match's end, and that match's line; whether there is one; the
// piece's end; and the NOT directives waiting for the next match.
struct dj_internal_test_pattern_place
{
    size_t from;
    size_t line;
    bool   matched;
    size_t to;
    size_t nots;
    size_t not_count;
};

/**
 * @brief Fails a directive that found no match from where its search began.
 *
 * @param[in,out] _run        the run.
 * @param[in]     _directive  the directive.
 * @param[in]     _from       where its search began.
 * @param[in]     _to         where its region ended.
 * @param[in]     _also       words to add after the fault's; may be "".
 * @return `false`.
 */
static
bool
d_internal_test_pattern_missing(
    struct dj_internal_test_pattern_run*             _run,
    const struct dj_internal_test_pattern_directive* _directive,
    size_t                                           _from,
    size_t                                           _to,
    const char*                                      _also
)
{
    char name[D_INTERNAL_TEST_PATTERN_NAME];  // filled before it is read

    (void)d_internal_test_pattern_blame(_run,
                                        _directive,
                                        name);
    _run->result->from_line = d_internal_test_pattern_number(&_run->lines,
                                                             _from);
    _run->result->near_line = d_internal_test_pattern_near(_run,
                                                           _directive,
                                                           _from,
                                                           _to);

    // the text ended before the search began
    if (!_run->result->from_line)
    {
        return d_internal_test_pattern_fault(_run,
                                             D_TEST_PATTERN_FAILED,
                                             "%s, line %zu of the patterns, "
                                             "finds the text ended",
                                             name,
                                             _directive->line);
    }

    return d_internal_test_pattern_fault(_run,
                                         D_TEST_PATTERN_FAILED,
                                         "%s, line %zu of the patterns, "
                                         "matches nothing in the text from "
                                         "line %zu on%s",
                                         name,
                                         _directive->line,
                                         _run->result->from_line,
                                         _also);
}

/**
 * @brief Holds the NOT directives waiting, over the region from the last
 *        match to the next: a match of any fails.
 *
 * @param[in,out] _run    the run.
 * @param[in,out] _place  where the piece stands; its NOTs are done after.
 * @param[in]     _to     the next match's start, or the piece's end.
 * @return `false` with the fault set when one matched, or could not be
 *         built.
 */
static
bool
d_internal_test_pattern_nots(
    struct dj_internal_test_pattern_run*   _run,
    struct dj_internal_test_pattern_place* _place,
    size_t                                 _to
)
{
    struct dj_internal_test_pattern_seen seen;  // filled before it is read
    // filled before it is read
    char                                 name[D_INTERNAL_TEST_PATTERN_NAME];

    for (size_t k = 0; k < _place->not_count; k++)
    {
        const struct dj_internal_test_pattern_directive* const directive =
            &_run->directives[_place->nots + k];
        const int got = d_internal_test_pattern_seek(_run,
                                                     directive,
                                                     _place->from,
                                                     _to,
                                                     &seen);

        d_internal_test_pattern_release(&seen);

        // a fault, or a match where none may be
        if (got < 0)
        {
            return false;
        }

        if (got)
        {
            (void)d_internal_test_pattern_blame(_run,
                                                directive,
                                                name);
            _run->result->from_line  = d_internal_test_pattern_number(
                                           &_run->lines,
                                           _place->from);
            _run->result->found_line = seen.line + 1;

            return d_internal_test_pattern_fault(_run,
                                                 D_TEST_PATTERN_FAILED,
                                                 "%s, line %zu of the "
                                                 "patterns, matches line %zu "
                                                 "of the text",
                                                 name,
                                                 directive->line,
                                                 seen.line + 1);
        }

        _run->result->held++;
    }

    _place->not_count = 0;

    return true;
}

/**
 * @brief Moves a piece's place past a match that held.
 *
 * @param[in,out] _run    the run.
 * @param[in,out] _place  where the piece stands.
 * @param[in]     _end    the match's end.
 * @param[in]     _line   its line.
 */
static
void
d_internal_test_pattern_moved(
    struct dj_internal_test_pattern_run*   _run,
    struct dj_internal_test_pattern_place* _place,
    size_t                                 _end,
    size_t                                 _line
)
{
    _place->from    = _end;
    _place->line    = _line;
    _place->matched = true;
    _run->result->held++;

    return;
}

/**
 * @brief Meets a CHECK: its first match after the last; or one round of a
 *        COUNT.
 *
 * @param[in,out] _run        the run.
 * @param[in,out] _place      where the piece stands.
 * @param[in]     _directive  the directive.
 * @param[in]     _nots       whether the NOTs waiting are held before it.
 * @param[out]    _missing    receives whether it found no match, when it
 *                            failed so; may be `NULL`, and then a miss
 *                            fails it as a CHECK's.
 * @return `false` with the fault set when it failed.
 */
static
bool
d_internal_test_pattern_check_one(
    struct dj_internal_test_pattern_run*             _run,
    struct dj_internal_test_pattern_place*           _place,
    const struct dj_internal_test_pattern_directive* _directive,
    bool                                             _nots,
    bool*                                            _missing
)
{
    struct dj_internal_test_pattern_seen seen;  // filled before it is read
    const int got = d_internal_test_pattern_seek(_run,
                                                 _directive,
                                                 _place->from,
                                                 _place->to,
                                                 &seen);

    // a fault, or no match
    if (got <= 0)
    {
        d_internal_test_pattern_release(&seen);

        if ( (!got) &&
             (_missing) )
        {
            *_missing = true;

            return false;
        }

        return (got < 0) ? false
                         : d_internal_test_pattern_missing(_run,
                                                           _directive,
                                                           _place->from,
                                                           _place->to,
                                                           "");
    }

    // the NOTs before it, then what it defines
    if ( ( (_nots) &&
           (!d_internal_test_pattern_nots(_run,
                                          _place,
                                          seen.start)) ) ||
         (!d_internal_test_pattern_keep(_run,
                                        _directive,
                                        &seen)) )
    {
        d_internal_test_pattern_release(&seen);

        return false;
    }

    d_internal_test_pattern_moved(_run,
                                  _place,
                                  seen.end,
                                  seen.line);

    return true;
}

/**
 * @brief Meets a COUNT-n: n matches, each after the one before.
 *
 * @param[in,out] _run        the run.
 * @param[in,out] _place      where the piece stands.
 * @param[in]     _directive  the directive.
 * @return `false` with the fault set when it failed.
 */
static
bool
d_internal_test_pattern_count(
    struct dj_internal_test_pattern_run*             _run,
    struct dj_internal_test_pattern_place*           _place,
    const struct dj_internal_test_pattern_directive* _directive
)
{
    // filled before it is read
    char         name[D_INTERNAL_TEST_PATTERN_NAME];
    const size_t began = _place->from;

    for (size_t k = 0; k < _directive->count; k++)
    {
        bool missing = false;

        if (d_internal_test_pattern_check_one(_run,
                                              _place,
                                              _directive,
                                              (k == 0),
                                              &missing))
        {
            continue;
        }

        // the first missing is a CHECK's miss; a later one, too few
        if ( (!missing) ||
             (k == 0) )
        {
            return (missing) ? d_internal_test_pattern_missing(_run,
                                                               _directive,
                                                               began,
                                                               _place->to,
                                                               "")
                             : false;
        }

        // the rounds that matched are no directive that held
        _run->result->held -= k;
        (void)d_internal_test_pattern_blame(_run,
                                            _directive,
                                            name);
        _run->result->from_line = d_internal_test_pattern_number(
                                      &_run->lines,
                                      began);
        _run->result->near_line = d_internal_test_pattern_near(_run,
                                                               _directive,
                                                               _place->from,
                                                               _place->to);

        return d_internal_test_pattern_fault(_run,
                                             D_TEST_PATTERN_FAILED,
                                             "%s, line %zu of the patterns, "
                                             "matches %zu times in the text "
                                             "from line %zu on, not %zu",
                                             name,
                                             _directive->line,
                                             k,
                                             _run->result->from_line,
                                             _directive->count);
    }

    // a COUNT is one directive, however many its matches
    _run->result->held -= (_directive->count - 1);

    return true;
}

/**
 * @brief Meets a NEXT, or a SAME: its first match after the last must be on
 *        the line after the last match's, or on that line.
 *
 * @param[in,out] _run        the run.
 * @param[in,out] _place      where the piece stands.
 * @param[in]     _directive  the directive.
 * @return `false` with the fault set when it failed.
 */
static
bool
d_internal_test_pattern_next(
    struct dj_internal_test_pattern_run*             _run,
    struct dj_internal_test_pattern_place*           _place,
    const struct dj_internal_test_pattern_directive* _directive
)
{
    struct dj_internal_test_pattern_seen seen;  // filled before it is read
    // filled before it is read
    char         name[D_INTERNAL_TEST_PATTERN_NAME];
    const bool   same   = (_directive->kind == D_TEST_PATTERN_SAME);
    const size_t wanted = (same) ? _place->line : (_place->line + 1);
    const int    got    = d_internal_test_pattern_seek(_run,
                                                       _directive,
                                                       _place->from,
                                                       _place->to,
                                                       &seen);

    // a fault, or no match at all
    if (got <= 0)
    {
        d_internal_test_pattern_release(&seen);

        return (got < 0) ? false
                         : d_internal_test_pattern_missing(_run,
                                                           _directive,
                                                           _place->from,
                                                           _place->to,
                                                           "");
    }

    // a match on another line than the one it wants
    if (seen.line != wanted)
    {
        d_internal_test_pattern_release(&seen);
        (void)d_internal_test_pattern_blame(_run,
                                            _directive,
                                            name);
        _run->result->from_line  = _place->line + 1;
        _run->result->found_line = seen.line + 1;
        _run->result->near_line  = (wanted < _run->lines.count) ? (wanted + 1)
                                                                : 0;

        return d_internal_test_pattern_fault(_run,
                                             D_TEST_PATTERN_FAILED,
                                             (same)
                                                 ? "%s, line %zu of the "
                                                   "patterns, matches line "
                                                   "%zu of the text, not "
                                                   "line %zu, where the "
                                                   "match before it is"
                                                 : (seen.line == _place->line)
                                                     ? "%s, line %zu of the "
                                                       "patterns, matches on "
                                                       "line %zu of the text, "
                                                       "the line of the match "
                                                       "before it, not on the "
                                                       "next, line %zu"
                                                     : "%s, line %zu of the "
                                                       "patterns, matches line "
                                                       "%zu of the text, not "
                                                       "the next line, %zu",
                                             name,
                                             _directive->line,
                                             seen.line + 1,
                                             wanted + 1);
    }

    // the NOTs before it, then what it defines
    if ( (!d_internal_test_pattern_nots(_run,
                                        _place,
                                        seen.start)) ||
         (!d_internal_test_pattern_keep(_run,
                                        _directive,
                                        &seen)) )
    {
        d_internal_test_pattern_release(&seen);

        return false;
    }

    d_internal_test_pattern_moved(_run,
                                  _place,
                                  seen.end,
                                  seen.line);

    return true;
}

/**
 * @brief Meets an EMPTY: the line after the last match's is empty.
 *
 * @param[in,out] _run        the run.
 * @param[in,out] _place      where the piece stands.
 * @param[in]     _directive  the directive.
 * @return `false` with the fault set when it failed.
 */
static
bool
d_internal_test_pattern_empty(
    struct dj_internal_test_pattern_run*             _run,
    struct dj_internal_test_pattern_place*           _place,
    const struct dj_internal_test_pattern_directive* _directive
)
{
    // filled before it is read
    char         name[D_INTERNAL_TEST_PATTERN_NAME];
    const size_t next = _place->line + 1;

    // no line after it, in the text or the piece
    if ( (next >= _run->lines.count) ||
         (_run->lines.starts[next] >= _place->to) )
    {
        (void)d_internal_test_pattern_blame(_run,
                                            _directive,
                                            name);
        _run->result->from_line = _place->line + 1;

        return d_internal_test_pattern_fault(_run,
                                             D_TEST_PATTERN_FAILED,
                                             "%s, line %zu of the patterns: "
                                             "no line follows line %zu of "
                                             "the text",
                                             name,
                                             _directive->line,
                                             _place->line + 1);
    }

    // a line with bytes on it
    if (_run->lines.ends[next] != _run->lines.starts[next])
    {
        (void)d_internal_test_pattern_blame(_run,
                                            _directive,
                                            name);
        _run->result->from_line = _place->line + 1;
        _run->result->near_line = next + 1;

        return d_internal_test_pattern_fault(_run,
                                             D_TEST_PATTERN_FAILED,
                                             "%s, line %zu of the patterns: "
                                             "line %zu of the text is not "
                                             "empty",
                                             name,
                                             _directive->line,
                                             next + 1);
    }

    // the NOTs before it
    if (!d_internal_test_pattern_nots(_run,
                                      _place,
                                      _run->lines.starts[next]))
    {
        return false;
    }

    d_internal_test_pattern_moved(_run,
                                  _place,
                                  _run->lines.starts[next],
                                  next);

    return true;
}

/**
 * @brief Whether a match overlaps one of a run's matches already taken.
 *
 * @param[in] _taken  the run's matches.
 * @param[in] _count  how many.
 * @param[in] _seen   the match.
 * @return the one it overlaps, or `NULL`.
 */
static
const struct dj_internal_test_pattern_seen*
d_internal_test_pattern_overlap(
    const struct dj_internal_test_pattern_seen* _taken,
    size_t                                      _count,
    const struct dj_internal_test_pattern_seen* _seen
)
{
    for (size_t k = 0; k < _count; k++)
    {
        if ( (_seen->start < _taken[k].end) &&
             (_taken[k].start < _seen->end) )
        {
            return &_taken[k];
        }
    }

    return NULL;
}

/**
 * @brief Finds one DAG of a run: its first match after the last match
 *        before the run that overlaps none of the run's taken.
 *
 * @param[in,out] _run        the run.
 * @param[in]     _place      where the piece stands.
 * @param[in]     _directive  the directive.
 * @param[in]     _taken      the run's matches so far.
 * @param[in]     _count      how many.
 * @param[out]    _seen       receives its match.
 * @return `false` with the fault set when it failed.
 */
static
bool
d_internal_test_pattern_dag_one(
    struct dj_internal_test_pattern_run*             _run,
    const struct dj_internal_test_pattern_place*     _place,
    const struct dj_internal_test_pattern_directive* _directive,
    const struct dj_internal_test_pattern_seen*      _taken,
    size_t                                           _count,
    struct dj_internal_test_pattern_seen*            _seen
)
{
    size_t from    = _place->from;
    bool   skipped = false;

    for (;;)
    {
        const int got = d_internal_test_pattern_seek(_run,
                                                     _directive,
                                                     from,
                                                     _place->to,
                                                     _seen);
        const struct dj_internal_test_pattern_seen* const over =
            (got > 0) ? d_internal_test_pattern_overlap(_taken,
                                                        _count,
                                                        _seen)
                      : NULL;

        // a fault, or no match left
        if (got <= 0)
        {
            d_internal_test_pattern_release(_seen);

            return (got < 0) ? false
                             : d_internal_test_pattern_missing(
                                   _run,
                                   _directive,
                                   _place->from,
                                   _place->to,
                                   (skipped) ? ", but where its run's other "
                                               "matches are"
                                             : "");
        }

        // a match free of the others: what it defines, and it is taken
        if (!over)
        {
            return d_internal_test_pattern_keep(_run,
                                                _directive,
                                                _seen);
        }

        // taken already: search again past it
        d_internal_test_pattern_release(_seen);
        skipped = true;
        from    = (over->end > from) ? over->end : (from + 1);
    }
}

/**
 * @brief Meets a run of DAGs: each matches after the last match before the
 *        run, in any order, no two overlapping; the NOTs waiting hold before
 *        the earliest, and the next directive goes on after the farthest.
 *
 * @param[in,out] _run    the run.
 * @param[in,out] _place  where the piece stands.
 * @param[in]     _first  the run's first directive.
 * @param[in]     _last   the one after its last.
 * @return `false` with the fault set when one failed.
 */
static
bool
d_internal_test_pattern_dag(
    struct dj_internal_test_pattern_run*   _run,
    struct dj_internal_test_pattern_place* _place,
    size_t                                 _first,
    size_t                                 _last
)
{
    struct dj_internal_test_pattern_seen* const taken =
        (struct dj_internal_test_pattern_seen*)calloc(_last - _first,
                                                      sizeof(*taken));
    size_t earliest = (size_t)-1;
    size_t farthest = _place->from;
    size_t line     = _place->line;
    bool   ok       = (taken != NULL);

    // no memory for the run's matches
    if (!ok)
    {
        return d_internal_test_pattern_fault(_run,
                                             D_TEST_PATTERN_NO_MEMORY,
                                             "memory ran out");
    }

    for (size_t i = _first; (ok) && (i < _last); i++)
    {
        struct dj_internal_test_pattern_seen* const seen =
            &taken[i - _first];

        ok = d_internal_test_pattern_dag_one(_run,
                                             _place,
                                             &_run->directives[i],
                                             taken,
                                             i - _first,
                                             seen);

        // the earliest start and the farthest end
        if (ok)
        {
            earliest = (seen->start < earliest) ? seen->start : earliest;

            if (seen->end >= farthest)
            {
                farthest = seen->end;
                line     = seen->line;
            }

            _run->result->held++;
        }
    }

    // the NOTs waiting, before the run
    ok = ( (ok) &&
           (d_internal_test_pattern_nots(_run,
                                         _place,
                                         earliest)) );
    free(taken);

    // the place goes on after the farthest, the run's held counted already
    if (ok)
    {
        _place->from    = farthest;
        _place->line    = line;
        _place->matched = true;
    }

    return ok;
}

// 5.3    A piece of the text
//------------------------------------------------------------------------------
/**
 * @brief Meets a piece's directives in turn, then the NOTs left waiting
 *        to the piece's end.
 *
 * @param[in,out] _run    the run.
 * @param[in]     _first  the piece's first directive.
 * @param[in]     _last   the one after its last.
 * @param[in,out] _place  where the piece stands.
 * @return `false` with the fault set when one failed.
 */
static
bool
d_internal_test_pattern_piece(
    struct dj_internal_test_pattern_run*   _run,
    size_t                                 _first,
    size_t                                 _last,
    struct dj_internal_test_pattern_place* _place
)
{
    for (size_t i = _first; i < _last; )
    {
        const struct dj_internal_test_pattern_directive* const directive =
            &_run->directives[i];
        size_t next = i + 1;
        bool   ok   = true;

        switch (directive->kind)
        {
            // a NOT waits for the next match
            case D_TEST_PATTERN_NOT:
                _place->nots      = (_place->not_count) ? _place->nots : i;
                _place->not_count++;
                break;

            // a run of DAGs, together
            case D_TEST_PATTERN_DAG:
                while ( (next < _last) &&
                        (_run->directives[next].kind == D_TEST_PATTERN_DAG) )
                {
                    next++;
                }

                ok = d_internal_test_pattern_dag(_run,
                                                 _place,
                                                 i,
                                                 next);
                break;

            case D_TEST_PATTERN_NEXT:
            case D_TEST_PATTERN_SAME:
                ok = d_internal_test_pattern_next(_run,
                                                  _place,
                                                  directive);
                break;

            case D_TEST_PATTERN_EMPTY:
                ok = d_internal_test_pattern_empty(_run,
                                                   _place,
                                                   directive);
                break;

            case D_TEST_PATTERN_COUNT:
                ok = d_internal_test_pattern_count(_run,
                                                   _place,
                                                   directive);
                break;

            default:
                ok = d_internal_test_pattern_check_one(_run,
                                                       _place,
                                                       directive,
                                                       true,
                                                       NULL);
                break;
        }

        if (!ok)
        {
            return false;
        }

        i = next;
    }

    return d_internal_test_pattern_nots(_run,
                                        _place,
                                        _place->to);
}

/**
 * @brief Finds the labels, in order from the text's start, then meets each
 *        piece they cut: the one before the first, and the one each begins.
 *
 * @param[in,out] _run  the run.
 * @return `false` with the fault set when a directive failed.
 */
static
bool
d_internal_test_pattern_pieces(
    struct dj_internal_test_pattern_run* _run
)
{
    struct dj_internal_test_pattern_place place  = { 0, 0, false, 0, 0, 0 };
    struct dj_internal_test_pattern_seen  seen;  // filled before it is read
    size_t                                labels = 0;
    size_t                                from   = 0;
    size_t*                               at     = NULL;
    bool                                  ok     = true;

    for (size_t i = 0; i < _run->count; i++)
    {
        labels += (_run->directives[i].kind == D_TEST_PATTERN_LABEL);
    }

    // where each label matched: its start, end and line, three a label
    at = (size_t*)calloc((labels * 3) + 1,
                         sizeof(size_t));

    if (!at)
    {
        return d_internal_test_pattern_fault(_run,
                                             D_TEST_PATTERN_NO_MEMORY,
                                             "memory ran out");
    }

    // the labels first, each after the one before
    for (size_t i = 0, k = 0; (ok) && (i < _run->count); i++)
    {
        const struct dj_internal_test_pattern_directive* const label =
            &_run->directives[i];
        int got = 0;

        if (label->kind != D_TEST_PATTERN_LABEL)
        {
            continue;
        }

        got = d_internal_test_pattern_seek(_run,
                                           label,
                                           from,
                                           _run->lines.length,
                                           &seen);
        d_internal_test_pattern_release(&seen);
        ok  = (got > 0) ||
              ( (got == 0) &&
                (d_internal_test_pattern_missing(_run,
                                                 label,
                                                 from,
                                                 _run->lines.length,
                                                 "")) );

        if (ok)
        {
            at[(k * 3)]     = seen.start;
            at[(k * 3) + 1] = seen.end;
            at[(k * 3) + 2] = seen.line;
            from            = seen.end;
            k++;
        }
    }

    // each piece: the first to the first label, then each label's
    for (size_t i = 0, k = 0; (ok) && (i <= _run->count); k++)
    {
        size_t last = i;

        while ( (last < _run->count) &&
                (_run->directives[last].kind != D_TEST_PATTERN_LABEL) )
        {
            last++;
        }

        place.to        = (k < labels) ? at[k * 3] : _run->lines.length;
        place.not_count = 0;
        ok              = d_internal_test_pattern_piece(_run,
                                                        i,
                                                        last,
                                                        &place);

        // the label that begins the next piece is its first match
        if ( (!ok) ||
             (last >= _run->count) )
        {
            break;
        }

        place.from    = at[(k * 3) + 1];
        place.line    = at[(k * 3) + 2];
        place.matched = true;
        _run->result->held++;
        i             = last + 1;
    }

    free(at);

    return ok;
}


//==============================================================================
// 6.  NAMES
//==============================================================================

/*
d_test_pattern_name
  The prefix, and the kind's word after a dash, as the patterns write it.
*/
const char*
d_test_pattern_name(
    int         _kind,
    const char* _prefix,
    size_t      _count,
    char*       _buffer,
    size_t      _size
)
{
    static const char* const words[] = { "", "-NEXT", "-SAME", "-NOT",
                                         "-DAG", "-EMPTY", "-COUNT-",
                                         "-LABEL" };
    const char* const        prefix  = ( (_prefix) &&
                                         (_prefix[0]) )
                                           ? _prefix
                                           : D_CFG_TEST_PATTERN_PREFIX;

    // parameter validation
    if ( (!_buffer) ||
         (!_size) )
    {
        return "";
    }

    _buffer[0] = '\0';

    // a kind not listed has no name
    if ( (_kind < D_TEST_PATTERN_CHECK) ||
         (_kind > D_TEST_PATTERN_LABEL) )
    {
        return _buffer;
    }

    // COUNT-n holds its n
    if (_kind == D_TEST_PATTERN_COUNT)
    {
        (void)snprintf(_buffer,
                       _size,
                       "%s-COUNT-%zu",
                       prefix,
                       _count);

        return _buffer;
    }

    (void)snprintf(_buffer,
                   _size,
                   "%s%s",
                   prefix,
                   words[_kind]);

    return _buffer;
}


//==============================================================================
// 7.  MATCHING
//==============================================================================

/**
 * @brief Whether a prefix is one: a word of letters, digits, _ and -.
 *
 * @param[in] _prefix  the prefix.
 * @return `true` when it is.
 */
static
bool
d_internal_test_pattern_prefix_ok(
    const char* _prefix
)
{
    // an empty prefix would begin a directive everywhere
    if (!_prefix[0])
    {
        return false;
    }

    for (size_t i = 0; _prefix[i]; i++)
    {
        if (!d_internal_test_pattern_word(_prefix[i]))
        {
            return false;
        }
    }

    return true;
}

/*
d_test_pattern_match
  The patterns are read and judged first, so patterns that cannot be read
fail whatever the text; then the labels and the pieces they cut.
*/
bool
d_test_pattern_match(
    const char*                           _text,
    size_t                                _text_length,
    const char*                           _patterns,
    size_t                                _patterns_length,
    const struct dj_test_pattern_options* _options,
    struct dj_test_pattern_result*        _result
)
{
    struct dj_test_pattern_result       local;  // filled before it is read
    struct dj_test_pattern_options      knobs;  // filled before it is read
    struct dj_internal_test_pattern_run run;    // filled before it is read
    bool                                held = false;

    memset(&run,
           0,
           sizeof(run));
    run.result = (_result) ? _result : &local;
    memset(run.result,
           0,
           sizeof(*run.result));
    run.result->outcome = D_TEST_PATTERN_HELD;
    run.result->kind    = D_TEST_PATTERN_NONE;

    // the knobs' options, where none are given
    if (!_options)
    {
        d_test_pattern_options_init(&knobs);
        _options = &knobs;
    }

    run.prefix        = ( (_options->prefix) &&
                          (_options->prefix[0]) )
                            ? _options->prefix
                            : D_CFG_TEST_PATTERN_PREFIX;
    run.prefix_length = strlen(run.prefix);
    run.strict        = _options->strict;
    run.whole_lines   = _options->whole_lines;

    // no text, or no patterns, or a prefix that is no word
    if ( ( (!_text) && (_text_length) ) ||
         ( (!_patterns) && (_patterns_length) ) )
    {
        return d_internal_test_pattern_fault(&run,
                                             D_TEST_PATTERN_NO_TEXT,
                                             (!_patterns) ? "no patterns"
                                                          : "no text");
    }

    if (!d_internal_test_pattern_prefix_ok(run.prefix))
    {
        return d_internal_test_pattern_fault(&run,
                                             D_TEST_PATTERN_BAD,
                                             "the prefix %s is no word",
                                             run.prefix);
    }

    run.vars = (struct dj_internal_test_pattern_var*)
                   calloc((size_t)D_CFG_TEST_PATTERN_VARIABLES,
                          sizeof(*run.vars));

    // the text's lines and the variables' room
    if ( (!run.vars) ||
         (!d_internal_test_pattern_lines(&run.lines,
                                         (_text) ? _text : "",
                                         _text_length)) )
    {
        free(run.vars);

        return d_internal_test_pattern_fault(&run,
                                             D_TEST_PATTERN_NO_MEMORY,
                                             "memory ran out");
    }

    // the patterns read, then met
    held = ( (d_internal_test_pattern_read(&run,
                                           (_patterns) ? _patterns : "",
                                           _patterns_length)) &&
             (d_internal_test_pattern_pieces(&run)) );

    for (size_t i = 0; i < run.var_count; i++)
    {
        free(run.vars[i].value);
    }

    free(run.vars);
    free(run.directives);
    d_internal_test_pattern_lines_free(&run.lines);

    return held;
}


//==============================================================================
// 8.  CHECKS
//==============================================================================

// dj_internal_test_pattern_had
//   struct: one side of a check: its bytes, which are owned when read from a
// file, or why there are none.
struct dj_internal_test_pattern_had
{
    const char* bytes;
    size_t      length;
    void*       owned;
    bool        ok;
    int         error;
};

/**
 * @brief Has one side of a check: its bytes in memory, or its file read
 *        past any fault a test armed.
 *
 * @param[out] _had   the side.
 * @param[in]  _text  what the caller gave.
 */
static
void
d_internal_test_pattern_have(
    struct dj_internal_test_pattern_had* _had,
    struct dj_test_text                  _text
)
{
    size_t size = 0;

    memset(_had,
           0,
           sizeof(*_had));

    // bytes in memory are read where they are
    if (_text.text)
    {
        _had->bytes  = _text.text;
        _had->length = _text.length;
        _had->ok     = true;

        return;
    }

    // no bytes and no file: no text
    if (!_text.path)
    {
        return;
    }

    d_test_faults_bypass(true);
    errno = 0;
    _had->owned = d_file_read_all(_text.path,
                                  &size);
    _had->error = errno;
    d_test_faults_bypass(false);

    // read whole, or why not
    if (_had->owned)
    {
        _had->bytes  = (const char*)_had->owned;
        _had->length = size;
        _had->ok     = true;
        _had->error  = 0;
    }

    return;
}

/**
 * @brief Says why a side of a check could not be had.
 *
 * @param[out] _result  the result.
 * @param[in]  _had     the side.
 * @param[in]  _what    "text" or "patterns".
 * @param[in]  _whose   "text's" or "patterns'".
 * @param[in]  _path    its file, or `NULL`.
 */
static
void
d_internal_test_pattern_unhad(
    struct dj_test_pattern_result*             _result,
    const struct dj_internal_test_pattern_had* _had,
    const char*                                _what,
    const char*                                _whose,
    const char*                                _path
)
{
    char reason[96] = "";

    _result->outcome = D_TEST_PATTERN_NO_TEXT;
    _result->kind    = D_TEST_PATTERN_NONE;

    // no file: nothing given
    if (!_path)
    {
        (void)snprintf(_result->why,
                       sizeof(_result->why),
                       "no %s",
                       _what);

        return;
    }

    if (d_strerror_r(_had->error,
                     reason,
                     sizeof(reason)) != 0)
    {
        (void)snprintf(reason,
                       sizeof(reason),
                       "error %d",
                       _had->error);
    }

    (void)snprintf(_result->why,
                   sizeof(_result->why),
                   "the %s file %s could not be read: %s",
                   _whose,
                   _path,
                   reason);

    return;
}

/**
 * @brief A line of a text, by its number, a carriage return before its
 *        newline left out.
 *
 * @param[in]  _bytes   the text.
 * @param[in]  _length  its length.
 * @param[in]  _number  the line's number, from 1.
 * @param[out] _size    receives the line's length.
 * @return the line's first byte, or `NULL` for a line the text lacks.
 */
static
const char*
d_internal_test_pattern_line_of(
    const char* _bytes,
    size_t      _length,
    size_t      _number,
    size_t*     _size
)
{
    size_t start = 0;
    size_t line  = 1;

    // to the line's start
    for (size_t i = 0; (i < _length) && (line < _number); i++)
    {
        if (_bytes[i] == '\n')
        {
            line++;
            start = i + 1;
        }
    }

    // a line the text lacks
    if ( (!_number)         ||
         (line != _number)  ||
         (start >= _length) )
    {
        return NULL;
    }

    size_t end = start;

    while ( (end < _length) &&
            (_bytes[end] != '\n') )
    {
        end++;
    }

    if ( (end > start) &&
         (_bytes[end - 1] == '\r') )
    {
        end--;
    }

    *_size = end - start;

    return _bytes + start;
}

/**
 * @brief Shows a piece of text as a check shows a string: quoted, escaped,
 *        cut to D_INTERNAL_TEST_PATTERN_SHOWN bytes.
 *
 * @param[in]  _bytes   the piece.
 * @param[in]  _length  its length.
 * @param[out] _out     receives it.
 * @param[in]  _size    its size.
 */
static
void
d_internal_test_pattern_show(
    const char* _bytes,
    size_t      _length,
    char*       _out,
    size_t      _size
)
{
    // filled before it is read
    char                   piece[D_INTERNAL_TEST_PATTERN_SHOWN + 1];
    struct dj_test_operand value;  // filled before it is read
    const size_t           n = (_length < D_INTERNAL_TEST_PATTERN_SHOWN)
                                   ? _length
                                   : D_INTERNAL_TEST_PATTERN_SHOWN;

    memset(&value,
           0,
           sizeof(value));

    if (n)
    {
        memcpy(piece,
               _bytes,
               n);
    }

    piece[n]   = '\0';
    value.kind = D_TEST_VALUE_STR;
    value.as.s = piece;

    if (d_test_value_text(&value,
                          _out,
                          _size) < 0)
    {
        _out[0] = '\0';
    }

    return;
}

// dj_internal_test_pattern_shown
//   struct: a failed check's values, and the room their texts take.
struct dj_internal_test_pattern_shown
{
    struct dj_test_check_values values;
    char                        left_text[96];
    char                        right_text[128];
    char                        left[(D_INTERNAL_TEST_PATTERN_SHOWN * 4) + 8];
    char                        right[(D_INTERNAL_TEST_PATTERN_SHOWN * 4) + 8];
};

/**
 * @brief Reads a line of the patterns' directive again, as the match read
 *        it, for its pattern and its name.
 *
 * @param[in]  _options    how the patterns were read; `NULL` is the knobs'.
 * @param[in]  _line       the line.
 * @param[in]  _size       its length.
 * @param[in]  _number     its number.
 * @param[out] _directive  receives the directive.
 * @return its prefix, or `NULL` for a line with no directive.
 */
static
const char*
d_internal_test_pattern_reread(
    const struct dj_test_pattern_options*      _options,
    const char*                                _line,
    size_t                                     _size,
    size_t                                     _number,
    struct dj_internal_test_pattern_directive* _directive
)
{
    struct dj_internal_test_pattern_run run;      // filled before it is read
    struct dj_test_pattern_result       scratch;  // filled before it is read

    memset(&run,
           0,
           sizeof(run));
    run.result        = &scratch;
    run.prefix        = ( (_options)          &&
                          (_options->prefix)  &&
                          (_options->prefix[0]) )
                            ? _options->prefix
                            : D_CFG_TEST_PATTERN_PREFIX;
    run.prefix_length = strlen(run.prefix);

    return (d_internal_test_pattern_directive(&run,
                                              _line,
                                              _size,
                                              _number,
                                              _directive) == 1) ? run.prefix
                                                                : NULL;
}

/**
 * @brief A failed check's values: the text's line nearest what was wanted,
 *        or where the directive matched when that was the fault, beside the
 *        directive's pattern; for patterns that could not be read, their
 *        line at fault.
 *
 * @param[out] _shown     receives the values.
 * @param[in]  _result    how the match went.
 * @param[in]  _text      the text.
 * @param[in]  _patterns  the patterns.
 * @param[in]  _options   how they were read; `NULL` is the knobs'.
 * @return `false` when there is nothing to show.
 */
static
bool
d_internal_test_pattern_values(
    struct dj_internal_test_pattern_shown*      _shown,
    const struct dj_test_pattern_result*        _result,
    const struct dj_internal_test_pattern_had*  _text,
    const struct dj_internal_test_pattern_had*  _patterns,
    const struct dj_test_pattern_options*       _options
)
{
    // filled before it is read
    struct dj_internal_test_pattern_directive directive;
    // filled before it is read
    char         name[D_INTERNAL_TEST_PATTERN_NAME];
    size_t       size    = 0;
    const size_t shown   = (_result->near_line) ? _result->near_line
                         : (_result->found_line) ? _result->found_line
                                                 : _result->from_line;
    const char*  pattern = d_internal_test_pattern_line_of(
                               _patterns->bytes,
                               _patterns->length,
                               _result->pattern_line,
                               &size);
    const char*  prefix  = NULL;

    memset(_shown,
           0,
           sizeof(*_shown));
    _shown->values.op   = D_TEST_OP_NONE;
    _shown->values.kind = D_TEST_VALUE_STR;

    // no line of the patterns to show
    if (!pattern)
    {
        return false;
    }

    // patterns that could not be read: their line at fault, alone
    if (_result->outcome != D_TEST_PATTERN_FAILED)
    {
        (void)snprintf(_shown->left_text,
                       sizeof(_shown->left_text),
                       "line %zu of the patterns",
                       _result->pattern_line);
        d_internal_test_pattern_show(pattern,
                                     size,
                                     _shown->left,
                                     sizeof(_shown->left));
        _shown->values.left_text = _shown->left_text;
        _shown->values.left      = _shown->left;

        return true;
    }

    // the directive's pattern, read as the match read it
    prefix = d_internal_test_pattern_reread(_options,
                                            pattern,
                                            size,
                                            _result->pattern_line,
                                            &directive);

    if (!prefix)
    {
        return false;
    }

    (void)d_test_pattern_name(_result->kind,
                              prefix,
                              directive.count,
                              name,
                              sizeof(name));
    (void)snprintf(_shown->right_text,
                   sizeof(_shown->right_text),
                   "%s, line %zu of the patterns",
                   name,
                   _result->pattern_line);
    d_internal_test_pattern_show(directive.pattern,
                                 directive.length,
                                 _shown->right,
                                 sizeof(_shown->right));

    const char* const line = d_internal_test_pattern_line_of(_text->bytes,
                                                             _text->length,
                                                             shown,
                                                             &size);

    // no line of the text: the pattern alone
    if (!line)
    {
        _shown->values.left_text = _shown->right_text;
        _shown->values.left      = _shown->right;

        return true;
    }

    (void)snprintf(_shown->left_text,
                   sizeof(_shown->left_text),
                   "line %zu of the text",
                   shown);
    d_internal_test_pattern_show(line,
                                 size,
                                 _shown->left,
                                 sizeof(_shown->left));
    _shown->values.left_text  = _shown->left_text;
    _shown->values.left       = _shown->left;
    _shown->values.right_text = _shown->right_text;
    _shown->values.right      = _shown->right;

    return true;
}

/*
d_test_pattern_check
  The check's text is the text's name, "matches", the patterns as written,
and a failure's fault after a colon; its values, when the run keeps them,
the line nearest the fault beside the pattern.
*/
bool
d_test_pattern_check(
    struct dj_test_suite*                 _suite,
    const char*                           _name,
    struct dj_test_text                   _text,
    struct dj_test_text                   _patterns,
    const struct dj_test_pattern_options* _options,
    const char*                           _text_text,
    const char*                           _patterns_text,
    const char*                           _file,
    int                                   _line
)
{
    struct dj_test_pattern_result         result;    // filled before it is read
    struct dj_internal_test_pattern_had   text;      // filled before it is read
    struct dj_internal_test_pattern_had   patterns;  // filled before it is read
    struct dj_internal_test_pattern_bytes said  = { NULL, 0, 0, false };
    struct dj_internal_test_pattern_shown shown;  // filled before it is read
    bool                                  held  = false;
    bool                                  shows = false;

    memset(&result,
           0,
           sizeof(result));
    d_internal_test_pattern_have(&text,
                                 _text);
    d_internal_test_pattern_have(&patterns,
                                 _patterns);

    // both sides had: matched; otherwise, which could not be
    if ( (text.ok) &&
         (patterns.ok) )
    {
        held = d_test_pattern_match(text.bytes,
                                    text.length,
                                    patterns.bytes,
                                    patterns.length,
                                    _options,
                                    &result);
    }
    else
    {
        d_internal_test_pattern_unhad(&result,
                                      (text.ok) ? &patterns : &text,
                                      (text.ok) ? "patterns" : "text",
                                      (text.ok) ? "patterns'" : "text's",
                                      (text.ok) ? _patterns.path
                                                : _text.path);
    }

    // the check's text
    d_internal_test_pattern_puts(&said,
                                 (_name)      ? _name
                                 : (_text_text) ? _text_text
                                                : "text");
    d_internal_test_pattern_puts(&said,
                                 " matches ");
    d_internal_test_pattern_puts(&said,
                                 (_patterns_text) ? _patterns_text
                                                  : "patterns");

    if (!held)
    {
        d_internal_test_pattern_puts(&said,
                                     ": ");
        d_internal_test_pattern_puts(&said,
                                     result.why);
    }

    // the values beneath a failure, when the run keeps them
    shows = ( (!held)                             &&
              (text.ok)                           &&
              (patterns.ok)                       &&
              (d_test_suite_wants_values(_suite,
                                         false))  &&
              (d_internal_test_pattern_values(&shown,
                                              &result,
                                              &text,
                                              &patterns,
                                              _options)) );

    const bool recorded = d_test_suite_check_values(
                              _suite,
                              held,
                              (said.failed) ? "a text matches its patterns: "
                                              "memory ran out for the words"
                                            : said.bytes,
                              (shows) ? &shown.values : NULL,
                              _file,
                              _line);

    free(said.bytes);
    D_CFG_FILE_FREE(text.owned);
    D_CFG_FILE_FREE(patterns.owned);

    return recorded;
}
