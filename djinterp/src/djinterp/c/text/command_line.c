/*******************************************************************************
* djinterp [text]                                                 command_line.c
*
*   The three sets of rules, each a reading of the line a byte at a time into
* the word under way. A word under way has begun once a byte or a pair of
* quotes is read for it, and is ended at a separator or the line's end; one
* that never began, as whitespace alone makes none, is never ended. A refusal
* from the caller's words stops the reading there.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/c/text/command_line.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.19
*                                                            revised: 2026.12.21
*******************************************************************************/
#include "../../../../inc/djinterp/c/text/command_line.h"  // corresponding header

// std
#include <string.h>  // strchr


//==============================================================================
// FILE-LOCAL DEFINITIONS
//==============================================================================

// dj_internal_command_line_safe
//   constant: the bytes besides ASCII letters and digits that no POSIX shell
// reads specially anywhere in a word - Python's shlex.quote leaves a word of
// these, letters and digits as it is.
static const char dj_internal_command_line_safe[] = "@%+=:,./-_";

// dj_internal_command_line_word
//   struct: the word under way: where the words go, whether it has begun, and
// whether the caller refused a piece of it.
struct dj_internal_command_line_word
{
    struct dj_command_line_words out;
    bool                         begun;
    bool                         refused;
};

/**
 * @brief Takes bytes into the word under way, which they begin.
 *
 * @param[in,out] _word    the word.
 * @param[in]     _bytes   the bytes.
 * @param[in]     _length  how many; 0 only begins it.
 */
static void
d_internal_command_line_take(
    struct dj_internal_command_line_word* _word,
    const char*                           _bytes,
    size_t                                _length
)
{
    _word->begun = true;

    // bytes the caller has not refused before
    if ( (_length > 0u) &&
         (!_word->refused) )
    {
        _word->refused = (_word->out.take(_word->out.context,
                                          _bytes,
                                          _length) == 0);
    }

    return;
}

/**
 * @brief Takes a byte a number of times into the word under way.
 *
 * @param[in,out] _word   the word.
 * @param[in]     _c      the byte.
 * @param[in]     _count  how many times.
 */
static void
d_internal_command_line_repeat(
    struct dj_internal_command_line_word* _word,
    char                                  _c,
    size_t                                _count
)
{
    // one at a time
    for (size_t index = 0u; index < _count; ++index)
    {
        d_internal_command_line_take(_word,
                                     &_c,
                                     1u);
    }

    return;
}

/**
 * @brief Ends the word under way, once it has begun.
 *
 * @param[in,out] _word  the word.
 * @return D_COMMAND_LINE_OK, or D_COMMAND_LINE_REFUSED when the caller refused
 *         a piece of it or its end.
 */
static int
d_internal_command_line_end(
    struct dj_internal_command_line_word* _word
)
{
    // a word that has begun is ended
    if ( (_word->begun) &&
         (!_word->refused) )
    {
        _word->refused = (_word->out.end(_word->out.context) == 0);
    }

    _word->begun = false;

    return (_word->refused) ? D_COMMAND_LINE_REFUSED : D_COMMAND_LINE_OK;
}

/**
 * @brief Whether a byte is one of the C locale's six spaces.
 *
 * @param[in] _c  the byte.
 * @return true for space, tab, line feed, vertical tab, form feed or carriage
 *         return.
 */
static bool
d_internal_command_line_space(
    char _c
)
{
    return ( (_c == ' ')   ||
             (_c == '\t')  ||
             (_c == '\n')  ||
             (_c == '\v')  ||
             (_c == '\f')  ||
             (_c == '\r') );
}


//==============================================================================
// FILE-LOCAL DEFINITIONS: A POSIX SHELL'S RULES
//==============================================================================

/**
 * @brief Reads a backslash outside quotes, as a POSIX shell does.
 *
 * @param[in]     _line  the line.
 * @param[in,out] _at    the backslash's place, moved past what it governs.
 * @param[in,out] _word  the word under way.
 *
 * The byte after it taken as it is, or, a line break, dropped with it; with
 * nothing after it, the backslash itself, as dash and bash take one.
 */
static void
d_internal_command_line_posix_escape(
    struct dj_pack_text                   _line,
    size_t*                               _at,
    struct dj_internal_command_line_word* _word
)
{
    const size_t next = *_at + 1u;

    // nothing to escape
    if (next >= _line.length)
    {
        d_internal_command_line_take(_word,
                                     "\\",
                                     1u);
        *_at = next;

        return;
    }

    // a line break joins the lines
    if (_line.data[next] != '\n')
    {
        d_internal_command_line_take(_word,
                                     _line.data + next,
                                     1u);
    }

    *_at = next + 1u;

    return;
}

/**
 * @brief Reads single quotes, as a POSIX shell does: every byte up to the
 *        next one, as it is.
 *
 * @param[in]     _line  the line.
 * @param[in,out] _at    the opening quote's place, moved past the closing one.
 * @param[in,out] _word  the word under way.
 * @return D_COMMAND_LINE_OK, or D_COMMAND_LINE_UNCLOSED_SINGLE.
 */
static int
d_internal_command_line_posix_single(
    struct dj_pack_text                   _line,
    size_t*                               _at,
    struct dj_internal_command_line_word* _word
)
{
    const size_t start = *_at + 1u;
    const size_t close = d_pack_text_find(_line,
                                          '\'',
                                          start);

    // the quote never closes
    if (close == D_PACK_TEXT_NPOS)
    {
        return D_COMMAND_LINE_UNCLOSED_SINGLE;
    }

    d_internal_command_line_take(_word,
                                 _line.data + start,
                                 close - start);
    *_at = close + 1u;

    return D_COMMAND_LINE_OK;
}

/**
 * @brief Whether a backslash within double quotes escapes a byte, as a POSIX
 *        shell reads one.
 *
 * @param[in] _c  the byte after the backslash.
 * @return true for `$`, a backquote, `"`, a backslash or a line break.
 */
static bool
d_internal_command_line_posix_special(
    char _c
)
{
    return ( (_c == '$')   ||
             (_c == '`')   ||
             (_c == '"')   ||
             (_c == '\\')  ||
             (_c == '\n') );
}

/**
 * @brief Reads double quotes, as a POSIX shell does.
 *
 * @param[in]     _line  the line.
 * @param[in,out] _at    the opening quote's place, moved past the closing one.
 * @param[in,out] _word  the word under way.
 * @return D_COMMAND_LINE_OK, or D_COMMAND_LINE_UNCLOSED_DOUBLE.
 *
 * Every byte up to the next unescaped quote: a backslash before `$`, a
 * backquote, `"` or a backslash dropped and the byte kept, one before a line
 * break dropped with it, and any other kept.
 */
static int
d_internal_command_line_posix_double(
    struct dj_pack_text                   _line,
    size_t*                               _at,
    struct dj_internal_command_line_word* _word
)
{
    size_t at = *_at + 1u;

    d_internal_command_line_take(_word,
                                 NULL,
                                 0u);

    // up to the closing quote
    while ( (at < _line.length) &&
            (_line.data[at] != '"') )
    {
        const char next = ((at + 1u) < _line.length)
                          ? _line.data[at + 1u]
                          : '\0';

        // an escape the quotes honour, or any other byte
        if ( (_line.data[at] == '\\') &&
             (d_internal_command_line_posix_special(next)) )
        {
            // a line break is dropped with its backslash
            if (next != '\n')
            {
                d_internal_command_line_take(_word,
                                             _line.data + at + 1u,
                                             1u);
            }

            at += 2u;
        }
        else
        {
            d_internal_command_line_take(_word,
                                         _line.data + at,
                                         1u);
            at++;
        }
    }

    // the quote never closes
    if (at >= _line.length)
    {
        return D_COMMAND_LINE_UNCLOSED_DOUBLE;
    }

    *_at = at + 1u;

    return D_COMMAND_LINE_OK;
}

/**
 * @brief Whether a byte separates a POSIX shell's words.
 *
 * @param[in] _c  the byte.
 * @return true for a space, a tab or a line feed; a carriage return, a
 *         vertical tab or a form feed is an ordinary byte, as the shells read
 *         one.
 */
static bool
d_internal_command_line_posix_blank(
    char _c
)
{
    return ( (_c == ' ')   ||
             (_c == '\t')  ||
             (_c == '\n') );
}

/**
 * @brief Splits a line into a POSIX shell's words, without expansions.
 *
 * @param[in]     _line  the line.
 * @param[in,out] _word  the word under way, and where the words go.
 * @return a dj_command_line_status.
 *
 * A step at a time: a blank ends the word under way; a backslash, a single
 * quote or a double quote reads what it governs; any other byte is taken;
 * then the last word.
 */
static int
d_internal_command_line_posix(
    struct dj_pack_text                   _line,
    struct dj_internal_command_line_word* _word
)
{
    size_t at     = 0u;
    int    status = D_COMMAND_LINE_OK;

    // a step at a time, until the line or the caller ends it
    while ( (status == D_COMMAND_LINE_OK)  &&
            (!_word->refused)              &&
            (at < _line.length) )
    {
        const char c = _line.data[at];

        // what the byte governs, by its kind
        if (c == '\\')
        {
            d_internal_command_line_posix_escape(_line,
                                                 &at,
                                                 _word);
        }
        else if (c == '\'')
        {
            status = d_internal_command_line_posix_single(_line,
                                                          &at,
                                                          _word);
        }
        else if (c == '"')
        {
            status = d_internal_command_line_posix_double(_line,
                                                          &at,
                                                          _word);
        }
        else if (d_internal_command_line_posix_blank(c))
        {
            status = d_internal_command_line_end(_word);
            at++;
        }
        else
        {
            d_internal_command_line_take(_word,
                                         _line.data + at,
                                         1u);
            at++;
        }
    }

    return (status == D_COMMAND_LINE_OK)
           ? d_internal_command_line_end(_word)
           : status;
}


//==============================================================================
// FILE-LOCAL DEFINITIONS: THE C RUNTIME'S RULES
//==============================================================================

/**
 * @brief Whether a byte outside quotes separates the C runtime's arguments.
 *
 * @param[in] _c            the byte.
 * @param[in] _line_breaks  whether line breaks separate too.
 * @return true for a space or a tab, and with line breaks for `\\n` and
 *         `\\r`.
 */
static bool
d_internal_command_line_windows_separates(
    char _c,
    bool _line_breaks
)
{
    return ( (_c == ' ')   ||
             (_c == '\t')  ||
             ( (_line_breaks) &&
               ( (_c == '\n') ||
                 (_c == '\r') ) ) );
}

/**
 * @brief Reads a program's name, as the C runtime does.
 *
 * @param[in]     _line         the line.
 * @param[in]     _line_breaks  whether line breaks separate.
 * @param[out]    _at           receives the place after the name.
 * @param[in,out] _word         the word under way.
 * @return a dj_command_line_status.
 *
 * Up to a separator outside quotes, every quote dropped and every backslash
 * an ordinary byte; the name is a word even when it is empty.
 */
static int
d_internal_command_line_windows_name(
    struct dj_pack_text                   _line,
    bool                                  _line_breaks,
    size_t*                               _at,
    struct dj_internal_command_line_word* _word
)
{
    size_t at        = 0u;
    bool   in_quotes = false;

    d_internal_command_line_take(_word,
                                 NULL,
                                 0u);

    // up to a separator outside quotes
    while (at < _line.length)
    {
        const char c = _line.data[at];

        at++;

        // a quote opens or closes; a separator ends the name
        if (c == '"')
        {
            in_quotes = !in_quotes;
        }
        else if ( (!in_quotes) &&
                  (d_internal_command_line_windows_separates(c,
                                                             _line_breaks)) )
        {
            break;
        }
        else
        {
            d_internal_command_line_take(_word,
                                         _line.data + at - 1u,
                                         1u);
        }
    }

    *_at = at;

    return d_internal_command_line_end(_word);
}

/**
 * @brief Reads a quote after an even run of backslashes, as the C runtime
 *        does.
 *
 * @param[in]     _line       the line.
 * @param[in,out] _at         the quote's place, moved past it.
 * @param[in,out] _in_quotes  whether the reading is within quotes.
 * @param[in,out] _word       the word under way.
 *
 * Two quotes within quotes are one quote, and the quotes stay open, as the
 * runtime since Visual C++ 2008 reads them; any other quote opens or closes.
 */
static void
d_internal_command_line_windows_quote(
    struct dj_pack_text                   _line,
    size_t*                               _at,
    bool*                                 _in_quotes,
    struct dj_internal_command_line_word* _word
)
{
    const size_t next = *_at + 1u;

    // two quotes within quotes are one
    if ( (*_in_quotes)          &&
         (next < _line.length)  &&
         (_line.data[next] == '"') )
    {
        d_internal_command_line_take(_word,
                                     "\"",
                                     1u);
        *_at = next + 1u;

        return;
    }

    *_in_quotes = !(*_in_quotes);
    *_at        = next;

    return;
}

/**
 * @brief Reads one argument, as the C runtime does.
 *
 * @param[in]     _line         the line.
 * @param[in]     _line_breaks  whether line breaks separate.
 * @param[in,out] _at           the argument's place, moved past it.
 * @param[in,out] _word         the word under way.
 * @return a dj_command_line_status.
 *
 * A run of backslashes, then the byte after it: before a quote, half the run
 * and, for an even run, the quote read as a quote, for an odd run kept; at a
 * separator outside quotes, or the end, the argument ends; else the run and
 * the byte kept.
 */
static int
d_internal_command_line_windows_argument(
    struct dj_pack_text                   _line,
    bool                                  _line_breaks,
    size_t*                               _at,
    struct dj_internal_command_line_word* _word
)
{
    size_t at        = *_at;
    bool   in_quotes = false;

    d_internal_command_line_take(_word,
                                 NULL,
                                 0u);

    // a run of backslashes, then the byte after it
    while (at < _line.length)
    {
        const size_t run   = d_pack_text_run(_line,
                                             at,
                                             '\\');
        const bool   quote = ( ((at + run) < _line.length) &&
                               (_line.data[at + run] == '"') );

        at += run;
        d_internal_command_line_repeat(_word,
                                       '\\',
                                       (quote) ? (run / 2u) : run);

        // an even run's quote, the end, a separator, or a byte to take
        if ( (quote) &&
             ((run % 2u) == 0u) )
        {
            d_internal_command_line_windows_quote(_line,
                                                  &at,
                                                  &in_quotes,
                                                  _word);
        }
        else if ( (at >= _line.length) ||
                  ( (!in_quotes) &&
                    (d_internal_command_line_windows_separates(
                         _line.data[at],
                         _line_breaks)) ) )
        {
            break;
        }
        else
        {
            d_internal_command_line_take(_word,
                                         _line.data + at,
                                         1u);
            at++;
        }
    }

    *_at = at;

    return d_internal_command_line_end(_word);
}

/**
 * @brief Splits a line into the C runtime's arguments.
 *
 * @param[in]     _line   the line.
 * @param[in]     _flags  D_COMMAND_LINE_PROGRAM_NAME and
 *                        D_COMMAND_LINE_LINE_BREAKS.
 * @param[in,out] _word   the word under way, and where the words go.
 * @return a dj_command_line_status.
 *
 * The program's name first when the line holds one, then each argument after
 * the separators before it.
 */
static int
d_internal_command_line_windows(
    struct dj_pack_text                   _line,
    unsigned                              _flags,
    struct dj_internal_command_line_word* _word
)
{
    const bool line_breaks = ((_flags & D_COMMAND_LINE_LINE_BREAKS) != 0u);
    size_t     at          = 0u;
    int        status      = ((_flags & D_COMMAND_LINE_PROGRAM_NAME) != 0u)
                             ? d_internal_command_line_windows_name(_line,
                                                                    line_breaks,
                                                                    &at,
                                                                    _word)
                             : D_COMMAND_LINE_OK;

    // each argument, after the separators before it
    while ( (status == D_COMMAND_LINE_OK) &&
            (at < _line.length) )
    {
        // a separator before an argument, or the argument
        if (d_internal_command_line_windows_separates(_line.data[at],
                                                      line_breaks))
        {
            at++;
        }
        else
        {
            status = d_internal_command_line_windows_argument(_line,
                                                              line_breaks,
                                                              &at,
                                                              _word);
        }
    }

    return status;
}


//==============================================================================
// FILE-LOCAL DEFINITIONS: GNU'S RULES
//==============================================================================

/**
 * @brief Reads one byte of a GNU argument that no backslash governs.
 *
 * @param[in,out] _word   the word under way.
 * @param[in]     _line   the line.
 * @param[in]     _at     the byte's place.
 * @param[in]     _quote  the quote open, or NUL for none.
 * @return the quote open after the byte.
 */
static char
d_internal_command_line_gnu_byte(
    struct dj_internal_command_line_word* _word,
    struct dj_pack_text                   _line,
    size_t                                _at,
    char                                  _quote
)
{
    const char c = _line.data[_at];

    // a quote opens
    if ( (_quote == '\0') &&
         ( (c == '\'') ||
           (c == '"') ) )
    {
        return c;
    }

    // the quote open closes
    if ( (_quote != '\0') &&
         (c == _quote) )
    {
        return '\0';
    }

    d_internal_command_line_take(_word,
                                 _line.data + _at,
                                 1u);

    return _quote;
}

/**
 * @brief Reads one GNU argument.
 *
 * @param[in]     _line  the line.
 * @param[in,out] _at    the argument's place, moved past it.
 * @param[in,out] _word  the word under way.
 * @return a dj_command_line_status.
 *
 * Up to whitespace outside quotes; a backslash takes the next byte, inside
 * quotes as outside; a quote never closed runs to the end, as buildargv
 * reads it.
 */
static int
d_internal_command_line_gnu_argument(
    struct dj_pack_text                   _line,
    size_t*                               _at,
    struct dj_internal_command_line_word* _word
)
{
    size_t at    = *_at;
    char   quote = '\0';

    d_internal_command_line_take(_word,
                                 NULL,
                                 0u);

    // up to whitespace outside quotes
    while ( (at < _line.length)                                 &&
            ( (quote != '\0') ||
              (!d_internal_command_line_space(_line.data[at])) ) )
    {
        // a backslash takes the next byte, if there is one
        if (_line.data[at] == '\\')
        {
            // the byte after it, where there is one
            if ((at + 1u) < _line.length)
            {
                d_internal_command_line_take(_word,
                                             _line.data + at + 1u,
                                             1u);
            }

            at += 2u;
        }
        else
        {
            quote = d_internal_command_line_gnu_byte(_word,
                                                     _line,
                                                     at,
                                                     quote);
            at++;
        }
    }

    *_at = (at < _line.length) ? at : _line.length;

    return d_internal_command_line_end(_word);
}

/**
 * @brief Splits text into GNU's arguments, as buildargv reads a response
 *        file.
 *
 * @param[in]     _line  the text.
 * @param[in,out] _word  the word under way, and where the words go.
 * @return a dj_command_line_status.
 */
static int
d_internal_command_line_gnu(
    struct dj_pack_text                   _line,
    struct dj_internal_command_line_word* _word
)
{
    size_t at     = 0u;
    int    status = D_COMMAND_LINE_OK;

    // each argument, after the whitespace before it
    while ( (status == D_COMMAND_LINE_OK) &&
            (at < _line.length) )
    {
        // whitespace before an argument, or the argument
        if (d_internal_command_line_space(_line.data[at]))
        {
            at++;
        }
        else
        {
            status = d_internal_command_line_gnu_argument(_line,
                                                          &at,
                                                          _word);
        }
    }

    return status;
}


//==============================================================================
// FILE-LOCAL DEFINITIONS: QUOTING
//==============================================================================

/**
 * @brief Whether a set of rules reads a byte specially anywhere in a word.
 *
 * @param[in] _c      the byte.
 * @param[in] _style  a dj_command_line_style.
 * @return true where it does: see d_command_line_needs_quotes.
 */
static bool
d_internal_command_line_special(
    char _c,
    int  _style
)
{
    // anything a shell might read specially
    if (_style == D_COMMAND_LINE_POSIX)
    {
        const bool alphanumeric = ( ( (_c >= 'a') &&
                                      (_c <= 'z') )  ||
                                    ( (_c >= 'A') &&
                                      (_c <= 'Z') )  ||
                                    ( (_c >= '0') &&
                                      (_c <= '9') ) );

        return ( (!alphanumeric) &&
                 ( (_c == '\0') ||
                   (strchr(dj_internal_command_line_safe,
                           _c) == NULL) ) );
    }

    // the C runtime's separators and its quote
    if (_style == D_COMMAND_LINE_WINDOWS)
    {
        return ( (d_internal_command_line_windows_separates(_c,
                                                            true)) ||
                 (_c == '"') );
    }

    return ( (d_internal_command_line_space(_c))  ||
             (_c == '\'')                         ||
             (_c == '"')                          ||
             (_c == '\\') );
}

/**
 * @brief Writes bytes through the sink.
 *
 * @param[in]     _sink     the sink.
 * @param[in]     _bytes    the bytes.
 * @param[in]     _length   how many.
 * @param[in,out] _refused  set when the sink refuses; nothing more is written
 *                          once it is.
 */
static void
d_internal_command_line_write(
    struct dj_pack_sink _sink,
    const char*         _bytes,
    size_t              _length,
    bool*               _refused
)
{
    // nothing more once the sink has refused
    if ( (!*_refused) &&
         (_length > 0u) )
    {
        *_refused = (d_sink_emit(_sink,
                                 _bytes,
                                 _length) != 1);
    }

    return;
}

/**
 * @brief Writes a backslash a number of times.
 *
 * @param[in]     _sink     the sink.
 * @param[in]     _count    how many.
 * @param[in,out] _refused  as d_internal_command_line_write takes it.
 */
static void
d_internal_command_line_backslashes(
    struct dj_pack_sink _sink,
    size_t              _count,
    bool*               _refused
)
{
    // one at a time
    for (size_t index = 0u; index < _count; ++index)
    {
        d_internal_command_line_write(_sink,
                                      "\\",
                                      1u,
                                      _refused);
    }

    return;
}

/**
 * @brief Writes a word in POSIX's quoting: in single quotes, each single
 *        quote in it written `'\''`.
 *
 * @param[in]     _sink     the sink.
 * @param[in]     _word     the word.
 * @param[in,out] _refused  as d_internal_command_line_write takes it.
 */
static void
d_internal_command_line_quote_posix(
    struct dj_pack_sink _sink,
    struct dj_pack_text _word,
    bool*               _refused
)
{
    d_internal_command_line_write(_sink,
                                  "'",
                                  1u,
                                  _refused);

    // each byte, the quotes closed around a single quote
    for (size_t at = 0u; at < _word.length; ++at)
    {
        // a single quote, or any other byte
        if (_word.data[at] == '\'')
        {
            d_internal_command_line_write(_sink,
                                          "'\\''",
                                          4u,
                                          _refused);
        }
        else
        {
            d_internal_command_line_write(_sink,
                                          _word.data + at,
                                          1u,
                                          _refused);
        }
    }

    d_internal_command_line_write(_sink,
                                  "'",
                                  1u,
                                  _refused);

    return;
}

/**
 * @brief Writes a word in the C runtime's quoting.
 *
 * @param[in]     _sink     the sink.
 * @param[in]     _word     the word.
 * @param[in,out] _refused  as d_internal_command_line_write takes it.
 *
 * In double quotes: a run of backslashes doubled before a double quote,
 * which is then escaped, and before the closing quote; any other run left as
 * it is.
 */
static void
d_internal_command_line_quote_windows(
    struct dj_pack_sink _sink,
    struct dj_pack_text _word,
    bool*               _refused
)
{
    size_t at = 0u;

    d_internal_command_line_write(_sink,
                                  "\"",
                                  1u,
                                  _refused);

    // a run of backslashes, then the byte after it
    while (at < _word.length)
    {
        const size_t run   = d_pack_text_run(_word,
                                             at,
                                             '\\');
        const bool   end   = ((at + run) >= _word.length);
        const bool   quote = ( (!end) &&
                               (_word.data[at + run] == '"') );

        // the run, doubled where a quote follows it
        d_internal_command_line_backslashes(_sink,
                                            ( (end) ||
                                              (quote) )
                                            ? (2u * run)
                                            : run,
                                            _refused);
        at += run;

        // a quote escaped, or any other byte as it is
        if (quote)
        {
            d_internal_command_line_write(_sink,
                                          "\\\"",
                                          2u,
                                          _refused);
        }
        else if (!end)
        {
            d_internal_command_line_write(_sink,
                                          _word.data + at,
                                          1u,
                                          _refused);
        }

        // past the byte, or, after a run at the end, past the word
        at++;
    }

    d_internal_command_line_write(_sink,
                                  "\"",
                                  1u,
                                  _refused);

    return;
}

/**
 * @brief Writes a word in GNU's quoting: each special byte after a
 *        backslash, an empty word as two single quotes.
 *
 * @param[in]     _sink     the sink.
 * @param[in]     _word     the word.
 * @param[in,out] _refused  as d_internal_command_line_write takes it.
 */
static void
d_internal_command_line_quote_gnu(
    struct dj_pack_sink _sink,
    struct dj_pack_text _word,
    bool*               _refused
)
{
    // an empty word
    if (_word.length == 0u)
    {
        d_internal_command_line_write(_sink,
                                      "''",
                                      2u,
                                      _refused);

        return;
    }

    // each byte, a special one escaped
    for (size_t at = 0u; at < _word.length; ++at)
    {
        // a backslash before a special byte
        if (d_internal_command_line_special(_word.data[at],
                                            D_COMMAND_LINE_GNU))
        {
            d_internal_command_line_write(_sink,
                                          "\\",
                                          1u,
                                          _refused);
        }

        d_internal_command_line_write(_sink,
                                      _word.data + at,
                                      1u,
                                      _refused);
    }

    return;
}

/**
 * @brief Whether a value is one of the three styles.
 *
 * @param[in] _style  the value.
 * @return true when it is.
 */
static bool
d_internal_command_line_known(
    int _style
)
{
    return ( (_style == D_COMMAND_LINE_POSIX)    ||
             (_style == D_COMMAND_LINE_WINDOWS)  ||
             (_style == D_COMMAND_LINE_GNU) );
}


//==============================================================================
// 2.  SPLITTING
//==============================================================================

/*
d_command_line_split
  The parameters checked, then the rules of the style read the line.
*/
int
d_command_line_split(
    const char*                  _line,
    size_t                       _length,
    int                          _style,
    unsigned                     _flags,
    struct dj_command_line_words _words
)
{
    // validate the parameters
    if ( ( (!_line) &&
           (_length > 0u) )  ||
         (!_words.take)      ||
         (!_words.end)       ||
         (!d_internal_command_line_known(_style)) )
    {
        return D_COMMAND_LINE_BAD_ARGUMENT;
    }

    const struct dj_pack_text            line = d_pack_text_from_span(
                                                    (_line != NULL) ? _line : "",
                                                    _length);
    struct dj_internal_command_line_word word = { _words,
                                                  false,
                                                  false };

    // each style by its own rules
    if (_style == D_COMMAND_LINE_POSIX)
    {
        return d_internal_command_line_posix(line,
                                             &word);
    }

    // the C runtime's
    if (_style == D_COMMAND_LINE_WINDOWS)
    {
        return d_internal_command_line_windows(line,
                                               _flags,
                                               &word);
    }

    return d_internal_command_line_gnu(line,
                                       &word);
}


//==============================================================================
// 3.  QUOTING
//==============================================================================

/*
d_command_line_needs_quotes
  An empty word, or one with a byte its rules read specially.
*/
bool
d_command_line_needs_quotes(
    const char* _word,
    size_t      _length,
    int         _style
)
{
    // an empty word always needs them
    if ( (!_word) ||
         (_length == 0u) )
    {
        return true;
    }

    // any byte its rules read specially
    for (size_t at = 0u; at < _length; ++at)
    {
        if (d_internal_command_line_special(_word[at],
                                            _style))
        {
            return true;
        }
    }

    return false;
}

/*
d_command_line_quote
  As it is where the rules leave it alone and quotes are not asked for;
otherwise by the style's quoting.
*/
int
d_command_line_quote(
    struct dj_pack_sink _sink,
    const char*         _word,
    size_t              _length,
    int                 _style,
    unsigned            _flags
)
{
    // validate the parameters
    if ( ( (!_word) &&
           (_length > 0u) )  ||
         (!d_internal_command_line_known(_style)) )
    {
        return D_COMMAND_LINE_BAD_ARGUMENT;
    }

    const struct dj_pack_text word    = d_pack_text_from_span(
                                            (_word != NULL) ? _word : "",
                                            _length);
    bool                      refused = false;

    // a word the rules leave alone, where quotes are not asked for
    if ( ((_flags & D_COMMAND_LINE_ALWAYS_QUOTE) == 0u) &&
         (!d_command_line_needs_quotes(word.data,
                                       word.length,
                                       _style)) )
    {
        d_internal_command_line_write(_sink,
                                      word.data,
                                      word.length,
                                      &refused);
    }
    else if (_style == D_COMMAND_LINE_POSIX)
    {
        d_internal_command_line_quote_posix(_sink,
                                            word,
                                            &refused);
    }
    else if (_style == D_COMMAND_LINE_WINDOWS)
    {
        d_internal_command_line_quote_windows(_sink,
                                              word,
                                              &refused);
    }
    else
    {
        d_internal_command_line_quote_gnu(_sink,
                                          word,
                                          &refused);
    }

    return (refused) ? D_COMMAND_LINE_REFUSED : D_COMMAND_LINE_OK;
}
