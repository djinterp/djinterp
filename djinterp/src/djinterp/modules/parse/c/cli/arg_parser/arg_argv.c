/*******************************************************************************
* djinterp [parse.cli]                                                arg_argv.c
*
* Splitting text into arguments and quoting words to survive a split,
* declared in arg_argv.h (2.1), and CLI11's split_up, close_sequence and
* remove_quotes, declared in arg_internal.h (8.3.3) with the check of a set
* of rules, which configuration files share.
*   Four sets of rules turn a line into words. A POSIX shell's, the C
* runtime's and GNU's are the core's (c/text/command_line.h), which builds
* each word here a piece at a time; CLI11's first cuts the line as split_up
* cuts it - a word that opens with a quote or a bracket running to its match
* - then strips each word's outer quotes. d_arg_quote_word writes a word
* that each set gives back unchanged, by the core's quoting for the three.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/modules/parse/c/cli/arg_parser/arg_argv.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.10.11
*                                                            revised: 2026.12.28
*******************************************************************************/
#include "../../../../../../../inc/djinterp/modules/parse/c/cli/arg_parser/arg_argv.h"  // corresponding header
// std
#include <stddef.h>  // size_t, NULL
#include <string.h>  // memchr, strchr
// djinterp
#include "../../../../../../../inc/djinterp/c/djinterp.h"  // framework root
#include "../../../../../../../inc/djinterp/c/text/command_line.h"  // d_command_line_split
#include "../../../../../../../inc/djinterp/c/util/sink_common.h"  // dj_pack_text
#include "../../../../../../../inc/djinterp/modules/parse/c/cli/arg_parser/arg_common.h"  // buffers, lists, statuses
#include "./arg_internal.h"  // spans, string lists, unescaping
// re_std
#include "../../../../../../../inc/re_std/c/cstdint/dstdint.h"  // uint32_t


//==============================================================================
// 1.  CLI11'S SPLIT_UP
//==============================================================================

// dj_internal_openers / dj_internal_closers
//   constant: CLI11's bracketChars and matchBracketChars, position for
// position: the double quote, whose escapes count; the single and back
// quotes, which close at the next one; and the four brackets, which nest.
static const char dj_internal_openers[] = "\"'`[(<{";
static const char dj_internal_closers[] = "\"'`])>}";

/**
 * @brief Finds a character among the openers or the closers.
 *
 * @param[in] _table  the openers or the closers.
 * @param[in] _c      the character.
 * @return its position in the table; -1 when it is not there, NUL among them.
 *
 * The position of a character among the openers or the closers, or -1; NUL
 * is neither, though strchr would find it.
 */
D_STATIC
int
d_internal_bracket_index(
    const char* _table,
    char        _c
)
{
    const char* const found = (_c != '\0')
                              ? strchr(_table,
                                       _c)
                              : NULL;

    return (found != NULL)
           ? (int)(found - _table)
           : -1;
}

/**
 * @brief Finds the quote that closes one, as CLI11's close_string_quote.
 *
 * @param[in] _text     the text.
 * @param[in] _start    where the opening quote is.
 * @param[in] _closure  the quote that closes it.
 * @return the closing quote's position, each character after a backslash
 *         skipped; the length, or one past it for a backslash that is last,
 *         when there is none.
 *
 * CLI11's close_string_quote: the position of the quote closing the one
 * opened at `_start`, each character after a backslash skipped - past the
 * end, by one, when a backslash is last - or the length.
 */
D_STATIC
size_t
d_internal_close_quote(
    struct dj_pack_text _text,
    size_t              _start,
    char                _closure
)
{
    size_t at = _start + 1u;

    // up to the closing quote, escaped characters skipped
    while ( (at < _text.length) &&
            (_text.data[at] != _closure) )
    {
        if (_text.data[at] == '\\')
        {
            at++;
        }

        at++;
    }

    return at;
}

/**
 * @brief Finds the quote that closes one, as CLI11's close_literal_quote.
 *
 * @param[in] _text     the text.
 * @param[in] _start    where the opening quote is, within the text.
 * @param[in] _closure  the quote that closes it.
 * @return the position of the next `_closure` after `_start`; the length when
 *         there is none.
 *
 * CLI11's close_literal_quote: the next `_closure` after `_start`, or the
 * length. `_start` is the opening quote's position, within the text, so that
 * the search - of nothing, after a quote that is last - stays within it.
 */
D_STATIC
size_t
d_internal_close_literal(
    struct dj_pack_text _text,
    size_t              _start,
    char                _closure
)
{
    const char* const found = (const char*)memchr(_text.data + _start + 1u,
                                                  (unsigned char)_closure,
                                                  _text.length - _start - 1u);

    return (found != NULL)
           ? (size_t)(found - _text.data)
           : _text.length;
}

/**
 * @brief Takes one character inside a bracketed sequence, as CLI11's
 *        close_sequence treats it.
 *
 * @param[in]     _text     the text.
 * @param[in]     _at       the character's place.
 * @param[in,out] _awaited  the closers awaited, which gain a bracket's; its
 *                          failure kept in it.
 * @return the position of the last character taken: a quote's closing one.
 *
 * One character inside a bracketed sequence, as CLI11's close_sequence
 * treats it: a quote skips to where it closes, and a bracket pushes its
 * closer onto the closers awaited. Returns the position of the last character
 * taken.
 */
D_STATIC
size_t
d_internal_skip_inner(
    struct dj_pack_text   _text,
    size_t                _at,
    struct dj_arg_buffer* _awaited
)
{
    const int kind = d_internal_bracket_index(dj_internal_openers,
                                              _text.data[_at]);

    // a double quote, whose escapes count
    if (kind == 0)
    {
        return d_internal_close_quote(_text,
                                      _at,
                                      _text.data[_at]);
    }

    // a single or back quote
    if ( (kind == 1) ||
         (kind == 2) )
    {
        return d_internal_close_literal(_text,
                                        _at,
                                        _text.data[_at]);
    }

    // a bracket, whose closer is awaited too
    if (kind > 2)
    {
        (void)d_arg_buffer_append_char(_awaited,
                                       dj_internal_closers[kind]);
    }

    return _at;
}

/**
 * @brief Finds the closer of a bracket, as CLI11's close_sequence.
 *
 * @param[in]  _text     the text.
 * @param[in]  _start    where the bracket is.
 * @param[in]  _closure  its closer.
 * @param[out] _end      receives where the sequence closes; the length when it
 *                       never does.
 * @return D_ARG_OK, or D_ARG_ERROR_OUT_OF_MEMORY when the stack of closers
 *         could not grow.
 *
 * CLI11's close_sequence for a bracket: the closers awaited kept on a
 * stack, innermost last, the sequence closing where the stack empties; the
 * length when it never does.
 */
D_STATIC
int
d_internal_close_brackets(
    struct dj_pack_text _text,
    size_t              _start,
    char                _closure,
    size_t*             _end
)
{
    struct dj_arg_buffer awaited = D_ARG_BUFFER_INIT;
    size_t               at      = _start + 1u;

    (void)d_arg_buffer_append_char(&awaited,
                                   _closure);
    *_end = _text.length;

    // each character, until the stack empties
    while ( (at < _text.length) &&
            (!awaited.failed) )
    {
        // the closer awaited last
        if (_text.data[at] == awaited.data[awaited.length - 1u])
        {
            d_arg_buffer_truncate(&awaited,
                                  awaited.length - 1u);

            if (awaited.length == 0u)
            {
                *_end = at;

                break;
            }
        }

        at = d_internal_skip_inner(_text,
                                   at,
                                   &awaited) + 1u;
    }

    const int status = (awaited.failed)
                       ? D_ARG_ERROR_OUT_OF_MEMORY
                       : D_ARG_OK;

    d_arg_buffer_release(&awaited);

    return status;
}

/*
d_arg_internal_close_sequence
  CLI11's close_sequence: a double quote closes as close_quote finds, a
single or back quote as close_literal finds, and a bracket as
close_brackets finds.
*/
int
d_arg_internal_close_sequence(
    struct dj_pack_text _text,
    size_t              _start,
    char                _closure,
    size_t*             _end
)
{
    const int kind = d_internal_bracket_index(dj_internal_closers,
                                              _closure);

    // a double quote
    if (kind == 0)
    {
        *_end = d_internal_close_quote(_text,
                                       _start,
                                       _closure);

        return D_ARG_OK;
    }

    // a single or back quote
    if (kind < 3)
    {
        *_end = d_internal_close_literal(_text,
                                         _start,
                                         _closure);

        return D_ARG_OK;
    }

    return d_internal_close_brackets(_text,
                                     _start,
                                     _closure,
                                     _end);
}

/**
 * @brief Tells whether a byte splits pieces, as CLI11's find_ws in split_up.
 *
 * @param[in] _c          the byte.
 * @param[in] _delimiter  the delimiter; NUL for whitespace.
 * @return `true` for whitespace when the delimiter is NUL, the delimiter
 *         otherwise; `false` for anything else.
 *
 * CLI11's find_ws in split_up: whitespace when the delimiter is NUL, the
 * delimiter otherwise.
 */
D_STATIC
bool
d_internal_is_split_point(
    char _c,
    char _delimiter
)
{
    return (_delimiter == '\0')
           ? d_arg_internal_is_space(_c)
           : (_c == _delimiter);
}

/**
 * @brief Takes a piece that opens with a quote or a bracket.
 *
 * @param[in]  _text       the text, opening with the quote or the bracket.
 * @param[in]  _delimiter  the delimiter; NUL for whitespace.
 * @param[out] _word       receives the piece, its closer with it; the rest of
 *                         the text when it never closes.
 * @param[out] _taken      receives how many bytes the piece takes: the byte
 *                         after the closer too when it is a split point or an
 *                         opener.
 * @return D_ARG_OK, or D_ARG_ERROR_OUT_OF_MEMORY.
 *
 * A word that opens with a quote or a bracket: up to and with its closer -
 * the rest of the text when it never closes - and the character after the
 * closer taken too when it is a split point or an opener, which would start a
 * sequence of its own.
 */
D_STATIC
int
d_internal_split_sequence(
    struct dj_pack_text  _text,
    char                 _delimiter,
    struct dj_pack_text* _word,
    size_t*              _taken
)
{
    const int kind   = d_internal_bracket_index(dj_internal_openers,
                                                _text.data[0]);
    size_t    end    = 0u;
    const int status = d_arg_internal_close_sequence(_text,
                                                     0u,
                                                     dj_internal_closers[kind],
                                                     &end);

    // a sequence that never closes is the rest of the text
    if (end >= _text.length)
    {
        *_word  = _text;
        *_taken = _text.length;

        return status;
    }

    const char   follow = ((end + 1u) < _text.length)
                          ? _text.data[end + 1u]
                          : '\0';
    const bool   skip   = ( (d_internal_is_split_point(follow,
                                                       _delimiter)) ||
                            (d_internal_bracket_index(dj_internal_openers,
                                                      follow) >= 0) );
    const size_t next   = end + (skip ? 2u : 1u);

    // the byte taken after the closer is one the text holds: NUL, standing
    // for none, is neither a split point nor an opener
    *_word  = d_arg_internal_span(_text.data,
                                  end + 1u);
    *_taken = next;

    return status;
}

/**
 * @brief Takes a piece up to the next split point.
 *
 * @param[in]  _text       the text.
 * @param[in]  _delimiter  the delimiter; NUL for whitespace.
 * @param[out] _word       receives the piece.
 * @param[out] _taken      receives how many bytes it takes, the split point
 *                         among them.
 *
 * Any other word: up to the next split point, which is taken with it.
 */
D_STATIC
void
d_internal_split_plain(
    struct dj_pack_text  _text,
    char                 _delimiter,
    struct dj_pack_text* _word,
    size_t*              _taken
)
{
    size_t at = 0u;

    // up to the next split point
    while ( (at < _text.length) &&
            (!d_internal_is_split_point(_text.data[at],
                                        _delimiter)) )
    {
        at++;
    }

    *_word  = d_arg_internal_span(_text.data,
                                  at);
    *_taken = (at < _text.length) ? (at + 1u) : _text.length;

    return;
}

/*
d_arg_internal_split_step
  One turn of CLI11's split_up over trimmed text that is not empty: the next
word, a sequence or a plain word, a span of the text; the rest after it
trimmed again.
*/
int
d_arg_internal_split_step(
    struct dj_pack_text* _rest,
    char                 _delimiter,
    struct dj_pack_text* _word
)
{
    size_t taken  = 0u;
    int    status = D_ARG_OK;

    // a sequence, or a plain word
    if (d_internal_bracket_index(dj_internal_openers,
                                 _rest->data[0]) >= 0)
    {
        status = d_internal_split_sequence(*_rest,
                                           _delimiter,
                                           _word,
                                           &taken);
    }
    else
    {
        d_internal_split_plain(*_rest,
                               _delimiter,
                               _word,
                               &taken);
    }

    *_rest = d_pack_text_trim(d_arg_internal_span(_rest->data + taken,
                                                  _rest->length - taken));

    return status;
}

/*
d_arg_internal_split_up
  CLI11's split_up over the trimmed text: one word at a time, each copied
into `_out`.
*/
int
d_arg_internal_split_up(
    struct dj_pack_text        _text,
    char                       _delimiter,
    struct dj_arg_string_list* _out
)
{
    struct dj_pack_text rest   = d_pack_text_trim(_text);
    int                 status = D_ARG_OK;

    // a word at a time
    while ( (status == D_ARG_OK) &&
            (rest.length > 0u) )
    {
        struct dj_pack_text word = d_arg_internal_span(rest.data,
                                                       0u);

        status = d_arg_internal_split_step(&rest,
                                           _delimiter,
                                           &word);
        status = (status == D_ARG_OK)
                 ? d_arg_internal_string_copy(_out,
                                              word,
                                              NULL)
                 : status;
    }

    return status;
}


//==============================================================================
// 2.  THE WORD UNDER WAY
//==============================================================================

/*
d_arg_internal_words_add
  The copy first, then, where asked, its span, to the word's length; a span
refused leaves the copy, which the split's failure cuts back.
*/
int
d_arg_internal_words_add(
    const struct dj_arg_internal_words* _words,
    struct dj_pack_text                 _word
)
{
    const char* copy   = NULL;
    const int   status = d_arg_internal_string_copy(_words->strings,
                                                    _word,
                                                    &copy);

    // the span, once the copy is kept
    return ( (status == D_ARG_OK)        &&
             (_words->spans != NULL) )
           ? d_arg_internal_text_push(_words->spans,
                                      d_arg_internal_span(copy,
                                                          _word.length))
           : status;
}

// dj_arg_internal_split_word
//   struct: what a split builds: where the words go, the bytes of the one
// under way, and whether it has begun - quotes with nothing between them
// begin a word that holds no bytes.
struct dj_arg_internal_split_word
{
    const struct dj_arg_internal_words* out;
    struct dj_arg_buffer                bytes;
    bool                                begun;
};

/**
 * @brief Takes bytes into the word under way, which they begin.
 *
 * @param[in,out] _word  the word, whose failed bytes the word's end reports.
 * @param[in]     _text  the bytes.
 *
 * Bytes of the word under way, which begin it, as d_internal_split_core_take
 * gives them.
 */
D_STATIC
void
d_internal_split_take_text(
    struct dj_arg_internal_split_word* _word,
    struct dj_pack_text                _text
)
{
    (void)d_arg_buffer_append_text(&_word->bytes,
                                   _text);
    _word->begun = true;

    return;
}

/**
 * @brief Stores the word under way, once it has begun, and empties it for the
 *        next.
 *
 * @param[in,out] _word  the word, and where the words go.
 * @return D_ARG_OK, or D_ARG_ERROR_OUT_OF_MEMORY when a byte was refused on the
 *         way or the word could not be stored.
 *
 * The word under way, once it has begun, stored where the words go; the
 * bytes then emptied for the next. A byte refused on the way is the failure.
 */
D_STATIC
int
d_internal_split_end(
    struct dj_arg_internal_split_word* _word
)
{
    int status = (_word->bytes.failed)
                 ? D_ARG_ERROR_OUT_OF_MEMORY
                 : D_ARG_OK;

    // a word that has begun is kept
    if ( (status == D_ARG_OK) &&
         (_word->begun) )
    {
        status = d_arg_internal_words_add(_word->out,
                                          d_arg_buffer_text(&_word->bytes));
    }

    d_arg_buffer_clear(&_word->bytes);
    _word->begun = false;

    return status;
}

/**
 * @brief Refuses text that breaks the rules, describing why.
 *
 * @param[in,out] _error        the buffer that gains the description; NULL for
 *                              none.
 * @param[in]     _description  the description.
 * @return D_ARG_ERROR_INVALID.
 *
 * Text that breaks the rules: described, where there is a buffer for it.
 */
D_STATIC
int
d_internal_split_refuse(
    struct dj_arg_buffer* _error,
    const char*           _description
)
{
    // described where asked
    if (_error != NULL)
    {
        (void)d_arg_buffer_append_cstr(_error,
                                       _description);
    }

    return D_ARG_ERROR_INVALID;
}


//==============================================================================
// 3.  THE CORE'S RULES
//==============================================================================

// dj_arg_internal_split_core
//   struct: what the core's split hands back to each word it makes: the word
// under way, and the status of the last word stored.
struct dj_arg_internal_split_core
{
    struct dj_arg_internal_split_word* word;
    int                                status;
};

/**
 * @brief The core's set of rules for a dj_arg_quoting value.
 *
 * @param[in] _quoting  D_ARG_QUOTING_POSIX, D_ARG_QUOTING_WINDOWS or
 *                      D_ARG_QUOTING_GNU.
 * @return the dj_command_line_style; D_COMMAND_LINE_GNU for any other.
 */
D_STATIC
int
d_internal_split_style(
    int _quoting
)
{
    int style = (int)D_COMMAND_LINE_GNU;

    // each named value, whatever the enum gives it
    if (_quoting == (int)D_ARG_QUOTING_POSIX)
    {
        style = (int)D_COMMAND_LINE_POSIX;
    }
    else if (_quoting == (int)D_ARG_QUOTING_WINDOWS)
    {
        style = (int)D_COMMAND_LINE_WINDOWS;
    }

    return style;
}

/**
 * @brief Takes bytes the core's split gives into the word under way.
 *
 * @param[in,out] _context  the dj_arg_internal_split_core.
 * @param[in]     _bytes    the bytes.
 * @param[in]     _length   how many.
 * @return nonzero while every byte so far was kept; 0 to stop the split.
 */
D_STATIC
int
d_internal_split_core_take(
    void*       _context,
    const char* _bytes,
    size_t      _length
)
{
    struct dj_arg_internal_split_core* const core =
        (struct dj_arg_internal_split_core*)_context;

    d_internal_split_take_text(core->word,
                               d_arg_internal_span(_bytes,
                                                   _length));

    return !core->word->bytes.failed;
}

/**
 * @brief Stores the word the core's split says is whole.
 *
 * @param[in,out] _context  the dj_arg_internal_split_core, whose status
 *                          gains the store's.
 * @return nonzero when the word was stored; 0 to stop the split.
 */
D_STATIC
int
d_internal_split_core_end(
    void* _context
)
{
    struct dj_arg_internal_split_core* const core =
        (struct dj_arg_internal_split_core*)_context;

    core->word->begun = true;
    core->status      = d_internal_split_end(core->word);

    return (core->status == D_ARG_OK);
}

/**
 * @brief Splits a line by a POSIX shell's, the C runtime's or GNU's rules,
 *        which the core's d_command_line_split keeps.
 *
 * @param[in]     _line     the line.
 * @param[in]     _quoting  D_ARG_QUOTING_POSIX, D_ARG_QUOTING_WINDOWS or
 *                          D_ARG_QUOTING_GNU.
 * @param[in]     _flags    the D_ARG_SPLIT_* switches; the C runtime's rules
 *                          read D_ARG_SPLIT_PROGRAM_NAME and
 *                          D_ARG_SPLIT_LINE_BREAKS.
 * @param[in,out] _word     the word under way, and where the words go.
 * @param[in,out] _error    the buffer that gains the description of a refusal;
 *                          NULL for none.
 * @return D_ARG_OK; D_ARG_ERROR_INVALID for a POSIX quote that is not closed;
 *         or D_ARG_ERROR_OUT_OF_MEMORY.
 */
D_STATIC
int
d_internal_split_core(
    struct dj_pack_text                _line,
    int                                _quoting,
    uint32_t                           _flags,
    struct dj_arg_internal_split_word* _word,
    struct dj_arg_buffer*              _error
)
{
    struct dj_arg_internal_split_core core    = { _word,
                                                  D_ARG_OK };
    struct dj_command_line_words      words   = { d_internal_split_core_take,
                                                  d_internal_split_core_end,
                                                  &core };
    const unsigned                    program =
        ((_flags & D_ARG_SPLIT_PROGRAM_NAME) != 0u)
        ? D_COMMAND_LINE_PROGRAM_NAME : 0u;
    const unsigned                    breaks  =
        ((_flags & D_ARG_SPLIT_LINE_BREAKS) != 0u)
        ? D_COMMAND_LINE_LINE_BREAKS : 0u;
    const int                         status  =
        d_command_line_split(_line.data,
                             _line.length,
                             d_internal_split_style(_quoting),
                             program | breaks,
                             words);

    // a quote left open, described; a word refused, as its store failed
    if (status == (int)D_COMMAND_LINE_UNCLOSED_SINGLE)
    {
        return d_internal_split_refuse(_error,
                                       "a single quote is not closed");
    }

    if (status == (int)D_COMMAND_LINE_UNCLOSED_DOUBLE)
    {
        return d_internal_split_refuse(_error,
                                       "a double quote is not closed");
    }

    // a byte refused before any word was stored
    if ( (status != (int)D_COMMAND_LINE_OK) &&
         (core.status == D_ARG_OK) )
    {
        return D_ARG_ERROR_OUT_OF_MEMORY;
    }

    return core.status;
}


//==============================================================================
// 4.  CLI11'S RULES
//==============================================================================

/**
 * @brief Finds the last of the bytes CLI11's escape_detect looks back for
 *        before a place.
 *
 * @param[in] _text  the text.
 * @param[in] _at    the place.
 * @return the last dash, slash, space or quote before `_at`; NUL when there is
 *         none.
 *
 * CLI11's find_last_of("-/ \\"'`", offset - 1) in escape_detect: the last of
 * those bytes before `_at`, or NUL when there is none.
 */
D_STATIC
char
d_internal_split_cli11_lead(
    const struct dj_arg_buffer* _text,
    size_t                      _at
)
{
    // back from the byte before
    for (size_t at = _at; at > 0u; --at)
    {
        const char c = _text->data[at - 1u];

        if ( (c == '-')  ||
             (c == '/')  ||
             (c == ' ')  ||
             (d_arg_internal_is_quote(c)) )
        {
            return c;
        }
    }

    return '\0';
}

/**
 * @brief Rewrites a trigger's places as CLI11's find_and_modify with
 *        escape_detect does.
 *
 * @param[in,out] _text     the text, each trigger that is the option's lead's
 *                          made a space.
 * @param[in]     _trigger  the trigger: `=`, or `:` for Windows-style options.
 *
 * CLI11's find_and_modify with escape_detect, for one trigger, `=` or `:`:
 * in order, each trigger after the first byte that a quote follows becomes a
 * space when the last dash, slash, space or quote before it is the option's
 * lead - `-` for `=`, `/` for `:` - so that the quoted value is a word of
 * its own.
 */
D_STATIC
void
d_internal_split_cli11_detect(
    struct dj_arg_buffer* _text,
    char                  _trigger
)
{
    const char lead = (_trigger == '=') ? '-' : '/';

    // each trigger after the first byte
    for (size_t at = 1u; at < _text->length; ++at)
    {
        const char next = ((at + 1u) < _text->length)
                          ? _text->data[at + 1u]
                          : '\0';

        if ( (_text->data[at] == _trigger)    &&
             (d_arg_internal_is_quote(next))  &&
             (d_internal_split_cli11_lead(_text,
                                          at) == lead) )
        {
            _text->data[at] = ' ';
        }
    }

    return;
}

/**
 * @brief Gives what CLI11's remove_quotes keeps of a word.
 *
 * @param[in] _word  the word.
 * @return the inside of a pair of the same quote around it; the word itself
 *         otherwise.
 *
 * What CLI11's remove_quotes keeps of a word: the inside of a pair of the
 * same quote around it, or the word itself.
 */
D_STATIC
struct dj_pack_text
d_internal_quotes_inner(
    struct dj_pack_text _word
)
{
    const char front = _word.data[0];
    const bool outer = ( (_word.length > 1u)                       &&
                         (front == _word.data[_word.length - 1u])  &&
                         (d_arg_internal_is_quote(front)) );

    return (outer)
           ? d_arg_internal_span(_word.data + 1u,
                                 _word.length - 2u)
           : _word;
}

/**
 * @brief Tells whether a word starts and ends with a double quote.
 *
 * @param[in] _word  the word.
 * @return `true` when it does; `false` otherwise.
 *
 * Whether a word starts and ends with a double quote, so that CLI11's
 * remove_quotes resolves its escapes once the quotes are gone.
 */
D_STATIC
bool
d_internal_quotes_double(
    struct dj_pack_text _word
)
{
    return ( (_word.data[0] == '"') &&
             (_word.data[_word.length - 1u] == '"') );
}

/*
d_arg_internal_remove_quotes_text
  CLI11's remove_quotes for one word of a vector, into a buffer, whatever
bytes the word resolves to: a word in double quotes loses them and then its
escapes, a malformed one breaking the rules; one in single quotes or
backquotes loses them alone; any other is kept as it is.
*/
int
d_arg_internal_remove_quotes_text(
    struct dj_pack_text   _word,
    struct dj_arg_buffer* _out,
    struct dj_arg_buffer* _error
)
{
    const struct dj_pack_text inner = d_internal_quotes_inner(_word);

    // a single-quoted or plain word
    if (!d_internal_quotes_double(_word))
    {
        return d_arg_buffer_append_text(_out,
                                        inner);
    }

    struct dj_arg_buffer message = D_ARG_BUFFER_INIT;
    int                  status  = d_arg_internal_unescape(inner,
                                                           _out,
                                                           &message);

    status = (status == D_ARG_ERROR_VALIDATION)
             ? d_internal_split_refuse(_error,
                                       (message.data != NULL)
                                       ? message.data
                                       : "")
             : status;
    d_arg_buffer_release(&message);

    return status;
}

/*
d_arg_internal_remove_quotes
  d_arg_internal_remove_quotes_text where the words go: a word that keeps
its bytes stored straight away, a double-quoted one resolved first.
*/
int
d_arg_internal_remove_quotes(
    struct dj_pack_text                 _word,
    const struct dj_arg_internal_words* _out,
    struct dj_arg_buffer*               _error
)
{
    // a single-quoted or plain word
    if (!d_internal_quotes_double(_word))
    {
        return d_arg_internal_words_add(_out,
                                        d_internal_quotes_inner(_word));
    }

    struct dj_arg_buffer resolved = D_ARG_BUFFER_INIT;
    int                  status   = d_arg_internal_remove_quotes_text(_word,
                                                                      &resolved,
                                                                      _error);

    status = (status == D_ARG_OK)
             ? d_arg_internal_words_add(_out,
                                        d_arg_buffer_text(&resolved))
             : status;
    d_arg_buffer_release(&resolved);

    return status;
}

/**
 * @brief Splits a command line as CLI11's parse(string) does.
 *
 * @param[in]     _line   the line.
 * @param[in]     _flags  the D_ARG_SPLIT_* switches: whether options are
 *                        Windows-style.
 * @param[in]     _out    where the words go.
 * @param[in,out] _error  the buffer that gains the description of a refusal;
 *                        NULL for none.
 * @return D_ARG_OK; D_ARG_ERROR_INVALID for a malformed escape; or
 *         D_ARG_ERROR_OUT_OF_MEMORY.
 *
 * CLI11's split of a command line in parse(string): the trimmed line's
 * triggers rewritten - `=`, and `:` for Windows-style options - then split
 * up a piece at a time, each piece losing its quotes as it comes. The pieces
 * stay spans of the line, so that a NUL byte in one is the piece's, as it is
 * a std::string's: a copy would end the piece there before its quotes are
 * found.
 */
D_STATIC
int
d_internal_split_cli11(
    struct dj_pack_text                 _line,
    uint32_t                            _flags,
    const struct dj_arg_internal_words* _out,
    struct dj_arg_buffer*               _error
)
{
    struct dj_arg_buffer text   = D_ARG_BUFFER_INIT;
    int                  status =
        d_arg_buffer_append_text(&text,
                                 d_pack_text_trim(_line));

    // the triggers
    if (status == D_ARG_OK)
    {
        d_internal_split_cli11_detect(&text,
                                      '=');

        if ((_flags & D_ARG_SPLIT_WINDOWS_STYLE) != 0u)
        {
            d_internal_split_cli11_detect(&text,
                                          ':');
        }
    }

    struct dj_pack_text rest = d_arg_buffer_text(&text);

    // each piece, its quotes removed: none is empty, the rest being trimmed
    // and a piece taking at least its first byte, so that CLI11's dropping
    // of empty pieces drops nothing here
    while ( (status == D_ARG_OK) &&
            (rest.length > 0u) )
    {
        struct dj_pack_text word = d_arg_internal_span(rest.data,
                                                       0u);

        status = d_arg_internal_split_step(&rest,
                                           '\0',
                                           &word);
        status = (status == D_ARG_OK)
                 ? d_arg_internal_remove_quotes(word,
                                                _out,
                                                _error)
                 : status;
    }

    d_arg_buffer_release(&text);

    return status;
}


//==============================================================================
// 5.  SPLITTING
//==============================================================================

/*
d_arg_internal_quoting_known
  Compares with each named value rather than a range, so the test holds whatever
values the enum gives them.
*/
bool
d_arg_internal_quoting_known(
    int _quoting
)
{
    return ( (_quoting == (int)D_ARG_QUOTING_POSIX)    ||
             (_quoting == (int)D_ARG_QUOTING_WINDOWS)  ||
             (_quoting == (int)D_ARG_QUOTING_CLI11)    ||
             (_quoting == (int)D_ARG_QUOTING_GNU) );
}

/**
 * @brief Splits a line by one set of rules.
 *
 * @param[in]     _line     the line.
 * @param[in]     _quoting  the dj_arg_quoting value.
 * @param[in]     _flags    the D_ARG_SPLIT_* switches.
 * @param[in,out] _word     the word under way, and where the words go.
 * @param[in,out] _error    the buffer that gains the description of a refusal;
 *                          NULL for none.
 * @return a status, as the rules' split returns.
 *
 * The split by one set of rules.
 */
D_STATIC
int
d_internal_split_by(
    struct dj_pack_text                _line,
    int                                _quoting,
    uint32_t                           _flags,
    struct dj_arg_internal_split_word* _word,
    struct dj_arg_buffer*              _error
)
{
    // CLI11's rules here; the others the core's
    if (_quoting == (int)D_ARG_QUOTING_CLI11)
    {
        return d_internal_split_cli11(_line,
                                      _flags,
                                      _word->out,
                                      _error);
    }

    return d_internal_split_core(_line,
                                 _quoting,
                                 _flags,
                                 _word,
                                 _error);
}

/*
d_arg_internal_split_words
  The words of a line by a set of rules, stored where they go; on failure
both lists are cut back to what they held - the spans borrow, so cutting
them back is forgetting them.
*/
int
d_arg_internal_split_words(
    struct dj_pack_text                 _line,
    int                                 _quoting,
    uint32_t                            _flags,
    const struct dj_arg_internal_words* _words,
    struct dj_arg_buffer*               _error
)
{
    // validate the parameters
    if ( (!_words)                ||
         (!_words->strings)       ||
         ( (!_line.data) &&
           (_line.length > 0u) )  ||
         (!d_arg_internal_quoting_known(_quoting)) )
    {
        return D_ARG_ERROR_BAD_ARGUMENT;
    }

    const size_t                      before = _words->strings->count;
    const size_t                      spans  = (_words->spans != NULL)
                                               ? _words->spans->count
                                               : 0u;
    const struct dj_pack_text         line   = (_line.data != NULL)
                                             ? _line
                                             : d_arg_internal_span("",
                                                                   0u);
    struct dj_arg_internal_split_word word   = { _words,
                                                 D_ARG_BUFFER_INIT,
                                                 false };
    const int                         status = d_internal_split_by(line,
                                                                   _quoting,
                                                                   _flags,
                                                                   &word,
                                                                   _error);

    // a failure leaves the lists as they were
    if (status != D_ARG_OK)
    {
        d_arg_internal_string_truncate(_words->strings,
                                       before);

        if (_words->spans != NULL)
        {
            _words->spans->count = spans;
        }
    }

    d_arg_buffer_release(&word.bytes);

    return status;
}

/*
d_arg_split_line
  d_arg_internal_split_words into a string list alone, which validates the
parameters.
*/
int
d_arg_split_line(
    struct dj_pack_text        _line,
    int                        _quoting,
    uint32_t                   _flags,
    struct dj_arg_string_list* _out,
    struct dj_arg_buffer*      _error
)
{
    const struct dj_arg_internal_words words = { _out,
                                                 NULL };

    return d_arg_internal_split_words(_line,
                                      _quoting,
                                      _flags,
                                      &words,
                                      _error);
}


//==============================================================================
// 6.  QUOTING
//==============================================================================

// dj_internal_cli11_escaped / dj_internal_cli11_escape_codes
//   constant: CLI11's escapedChars and escapedCharsCode, position for
// position: the bytes add_escaped_characters escapes, and the letter each is
// written with after a backslash.
static const char dj_internal_cli11_escaped[]      = "\b\t\n\f\r\"\\";
static const char dj_internal_cli11_escape_codes[] = "btnfr\"\\";

/**
 * @brief Tells whether a byte is a trigger CLI11's escape_detect would turn
 *        into a space.
 *
 * @param[in] _word  the word.
 * @param[in] _at    the byte's place.
 * @return `true` for a `=` or `:` that a quote follows or that ends the word;
 *         `false` otherwise.
 *
 * Whether the byte at `_at` is a `=` or `:` that a quote follows, or that
 * ends the word - where a closing quote will follow it - which CLI11's
 * escape_detect would turn into a space.
 */
D_STATIC
bool
d_internal_quote_cli11_trigger(
    struct dj_pack_text _word,
    size_t              _at
)
{
    const size_t next = _at + 1u;

    return ( ( (_word.data[_at] == '=') ||
               (_word.data[_at] == ':') )                          &&
             ( (next >= _word.length) ||
               (d_arg_internal_is_quote(_word.data[next])) ) );
}

/**
 * @brief Tells whether a word must be quoted to come back whole by CLI11's
 *        rules.
 *
 * @param[in] _word  the word.
 * @return `true` when it must; `false` otherwise.
 *
 * Whether a word must be quoted to come back whole by CLI11's rules: an empty
 * word; one opening with a quote or a bracket; one holding whitespace; and
 * one holding a `=` or `:` before a quote.
 */
D_STATIC
bool
d_internal_quote_needed(
    struct dj_pack_text _word
)
{
    // empty, or opening as a CLI11 sequence
    if ( (_word.length == 0u)                                 ||
         (d_internal_bracket_index(dj_internal_openers,
                                   _word.data[0]) >= 0) )
    {
        return true;
    }

    // whitespace, or a trigger before a quote
    for (size_t at = 0u; at < _word.length; ++at)
    {
        if ( (d_arg_internal_is_space(_word.data[at]))  ||
             ( ((at + 1u) < _word.length)  &&
               (d_internal_quote_cli11_trigger(_word,
                                               at)) ) )
        {
            return true;
        }
    }

    return false;
}

/**
 * @brief Appends one byte of a word in CLI11's double quotes.
 *
 * @param[in]     _word  the word.
 * @param[in]     _at    the byte's place.
 * @param[in,out] _out   the buffer that gains it, its failure kept in it.
 *
 * One byte of a word in CLI11's double quotes: one of add_escaped_characters'
 * - backspace, tab, line feed, form feed, carriage return, `"` and the
 * backslash - after a backslash, by its letter; a `=` or `:` before a quote,
 * or last, as a `\\u` escape; any other as it is.
 */
D_STATIC
void
d_internal_quote_cli11_byte(
    struct dj_pack_text   _word,
    size_t                _at,
    struct dj_arg_buffer* _out
)
{
    const char        c     = _word.data[_at];
    const char* const found = (c != '\0')
                              ? strchr(dj_internal_cli11_escaped,
                                       c)
                              : NULL;

    // an escaped character, a trigger, or the byte
    if (found != NULL)
    {
        (void)d_arg_buffer_append_char(_out,
                                       '\\');
        (void)d_arg_buffer_append_char(
            _out,
            dj_internal_cli11_escape_codes[found - dj_internal_cli11_escaped]);
    }
    else if (d_internal_quote_cli11_trigger(_word,
                                            _at))
    {
        (void)d_arg_buffer_append_cstr(_out,
                                       (c == '=') ? "\\u003d" : "\\u003a");
    }
    else
    {
        (void)d_arg_buffer_append_char(_out,
                                       c);
    }

    return;
}

/**
 * @brief Appends a word in CLI11's quoting.
 *
 * @param[in]     _word  the word.
 * @param[in,out] _out   the buffer that gains it, its failure kept in it.
 *
 * CLI11's quoting: the word in double quotes, each byte as
 * d_internal_quote_cli11_byte writes it.
 */
D_STATIC
void
d_internal_quote_cli11(
    struct dj_pack_text   _word,
    struct dj_arg_buffer* _out
)
{
    (void)d_arg_buffer_append_char(_out,
                                   '"');

    // each byte, escaped as it needs
    for (size_t at = 0u; at < _word.length; ++at)
    {
        d_internal_quote_cli11_byte(_word,
                                    at,
                                    _out);
    }

    (void)d_arg_buffer_append_char(_out,
                                   '"');

    return;
}

/*
d_arg_quote_word
  A word written so that its rules give it back: as it is where they would
not change it, quoted by the rules otherwise.
*/
int
d_arg_quote_word(
    struct dj_pack_text   _word,
    int                   _quoting,
    struct dj_arg_buffer* _out
)
{
    // validate the parameters
    if ( (!_out)                  ||
         ( (!_word.data) &&
           (_word.length > 0u) )  ||
         (!d_arg_internal_quoting_known(_quoting)) )
    {
        return D_ARG_ERROR_BAD_ARGUMENT;
    }

    const struct dj_pack_text word = (_word.data != NULL)
                                   ? _word
                                   : d_arg_internal_span("",
                                                         0u);

    // a POSIX shell's, the C runtime's and GNU's rules are the core's, which
    // write a word they leave alone as it is
    if (_quoting != (int)D_ARG_QUOTING_CLI11)
    {
        const int status = d_command_line_quote(d_arg_buffer_sink(_out),
                                                word.data,
                                                word.length,
                                                d_internal_split_style(
                                                    _quoting),
                                                0u);

        return ( (status != (int)D_COMMAND_LINE_OK) ||
                 (_out->failed) )
               ? D_ARG_ERROR_OUT_OF_MEMORY
               : D_ARG_OK;
    }

    // a word CLI11's rules leave alone
    if (!d_internal_quote_needed(word))
    {
        return d_arg_buffer_append_text(_out,
                                        word);
    }

    d_internal_quote_cli11(word,
                           _out);

    return (_out->failed)
           ? D_ARG_ERROR_OUT_OF_MEMORY
           : D_ARG_OK;
}
