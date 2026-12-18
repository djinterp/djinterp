/*******************************************************************************
* djinterp [parsegen]                                                     abnf.c
*
*   The ABNF frontend's reader: RFC 5234's grammar of rules, read
* by recursive descent into the neutral grammar, with RFC 7405's %s and %i.
* Whitespace is c-wsp as the RFC gives it - spaces, tabs, and a line break
* followed by one - so a rule ends at a line that does not start with
* whitespace. A line break is CRLF, LF or CR.
*   A syntax error is reported where it is, and the reader goes on from the
* next rule, so one read reports every rule that is wrong (up to a cap).
*
*
* path:      /src/djinterp/modules/parsegen/c/abnf.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.02
*                                                            revised: 2026.12.16
*******************************************************************************/
#include "../../../../../inc/djinterp/modules/parsegen/c/abnf.h"  // corresponding header
// std
#include <stdio.h>   // snprintf
#include <string.h>  // memcpy, memset, strcmp
#if (D_INTERNAL_PARSEGEN_GRAMMAR_HEAP == 1)
#include <stdlib.h>  // free
#endif  // D_INTERNAL_PARSEGEN_GRAMMAR_HEAP
// djinterp
#include "./abnf_internal.h"  // the reader's state
#include "../../../../../inc/djinterp/modules/parse/c/storage.h"  // d_parse_grow
#include "../../../../../inc/djinterp/modules/parsegen/c/parsegen.h"  // D_PARSEGEN_DIAG_DOMAIN_FRONTEND


// D_INTERNAL_ABNF_END
//   macro: what peeking past the text sees.
#define D_INTERNAL_ABNF_END     (-1)

/*
d_parsegen_abnf_internal_line
  Counts LF bytes before the offset; the column is the bytes since the last.
*/
void
d_parsegen_abnf_internal_line(
    const char* _text,
    size_t      _offset,
    uint32_t*   _line,
    uint32_t*   _column
)
{
    size_t start = 0u;

    *_line = 1u;

    // count the line breaks before the offset
    for (size_t at = 0u; at < _offset; at++)
    {
        if (_text[at] == '\n')
        {
            (*_line)++;
            start = at + 1u;
        }
    }

    *_column = (uint32_t)(_offset - start) + 1u;

    return;
}

/*
d_parsegen_abnf_internal_report
  Locates the offset in the text, when there is one, and emits under the
frontend's domain.
*/
void
d_parsegen_abnf_internal_report(
    struct dj_parse_diag_sink* _diag,
    int                        _severity,
    int                        _code,
    const char*                _text,
    uint32_t                   _source,
    size_t                     _offset,
    size_t                     _length,
    const char*                _message
)
{
    uint32_t line   = 0u;
    uint32_t column = 0u;

    // a report with text of its own gives the line it is on
    if (_text != NULL)
    {
        d_parsegen_abnf_internal_line(_text,
                                      _offset,
                                      &line,
                                      &column);
    }

    (void)d_parse_diag_emit(_diag,
                            _severity,
                            (uint16_t)D_PARSEGEN_DIAG_DOMAIN_FRONTEND,
                            (uint16_t)_code,
                            d_parse_span_located(_source,
                                                 (uint32_t)_offset,
                                                 (uint32_t)_length,
                                                 line,
                                                 column),
                            _message);

    return;
}

#if (D_INTERNAL_PARSEGEN_GRAMMAR_HEAP == 1)

/**
 * @brief Reports an error at a range of the spec and marks the read failed;
 *        past the cap, only marks it.
 *
 * @param[in,out] _abnf     the reader.
 * @param[in]     _code     a dj_parsegen_abnf_diag code.
 * @param[in]     _offset   the range's start.
 * @param[in]     _length   its length.
 * @param[in]     _message  the message.
 * @return D_PARSEGEN_NO_NODE, so a builder can return the report.
 */
static int32_t
d_parsegen_abnf_internal_error(
    struct dj_parsegen_internal_abnf* _abnf,
    int                               _code,
    size_t                            _offset,
    size_t                            _length,
    const char*                       _message
)
{
    _abnf->failed = 1;

    // past the cap, errors are counted but no longer reported
    if (_abnf->errors++ < D_INTERNAL_ABNF_ERRORS)
    {
        d_parsegen_abnf_internal_report(_abnf->diag,
                                        (int)D_PARSE_SEVERITY_ERROR,
                                        _code,
                                        _abnf->text,
                                        _abnf->source,
                                        _offset,
                                        _length,
                                        _message);
    }

    return D_PARSEGEN_NO_NODE;
}

/**
 * @brief The byte at the cursor, or past it.
 *
 * @param[in] _abnf   the reader.
 * @param[in] _ahead  how far past the cursor.
 * @return The byte, or D_INTERNAL_ABNF_END past the text.
 */
static int
d_parsegen_abnf_internal_peek(
    const struct dj_parsegen_internal_abnf* _abnf,
    size_t                                  _ahead
)
{
    return (_abnf->at + _ahead < _abnf->length)
           ? (int)(unsigned char)_abnf->text[_abnf->at + _ahead]
           : D_INTERNAL_ABNF_END;
}

/**
 * @brief Whether a byte is ALPHA.
 *
 * @param[in] _c  the byte, or D_INTERNAL_ABNF_END.
 * @return 1 if it is; 0 otherwise.
 */
static int
d_parsegen_abnf_internal_is_alpha(
    int _c
)
{
    return ( ( (_c >= 'A') &&
               (_c <= 'Z') ) ||
             ( (_c >= 'a') &&
               (_c <= 'z') ) ) ? 1 : 0;
}

/**
 * @brief The value of a byte as a digit of a radix.
 *
 * @param[in] _c      the byte.
 * @param[in] _radix  2, 10 or 16.
 * @return The digit's value, or -1 when it is none.
 */
static int
d_parsegen_abnf_internal_digit(
    int      _c,
    uint32_t _radix
)
{
    int value = -1;

    if ( (_c >= '0') &&
         (_c <= '9') )
    {
        value = _c - '0';
    }
    else if ( (_c >= 'A') &&
              (_c <= 'F') )
    {
        value = (_c - 'A') + 10;
    }
    else if ( (_c >= 'a') &&
              (_c <= 'f') )
    {
        value = (_c - 'a') + 10;
    }

    return ( (value >= 0) &&
             ((uint32_t)value < _radix) ) ? value : -1;
}

/**
 * @brief The length of the line break at the cursor.
 *
 * @param[in] _abnf  the reader.
 * @return 2 for CRLF, 1 for LF or CR, 0 for none.
 */
static size_t
d_parsegen_abnf_internal_newline(
    const struct dj_parsegen_internal_abnf* _abnf
)
{
    const int c = d_parsegen_abnf_internal_peek(_abnf,
                                                0u);

    // CRLF is one line break, and so is a lone LF or CR
    if (c == '\r')
    {
        return (d_parsegen_abnf_internal_peek(_abnf,
                                              1u) == '\n') ? 2u : 1u;
    }

    return (c == '\n') ? 1u : 0u;
}

/**
 * @brief RFC 5234's c-nl: a comment, or a line break; a comment may end the
 *        text.
 *
 * @param[in,out] _abnf  the reader.
 * @return 1 if one was consumed; 0 otherwise.
 */
static int
d_parsegen_abnf_internal_c_nl(
    struct dj_parsegen_internal_abnf* _abnf
)
{
    if (d_parsegen_abnf_internal_peek(_abnf,
                                      0u) == ';')
    {
        // a comment runs to the end of its line
        while ( (_abnf->at < _abnf->length)                     &&
                (d_parsegen_abnf_internal_newline(_abnf) == 0u) )
        {
            _abnf->at++;
        }

        _abnf->at += d_parsegen_abnf_internal_newline(_abnf);

        return 1;
    }

    const size_t newline = d_parsegen_abnf_internal_newline(_abnf);

    _abnf->at += newline;

    return (newline > 0u) ? 1 : 0;
}

/**
 * @brief RFC 5234's *c-wsp: spaces and tabs, and line breaks - after a comment
 *        or not - that a space or tab follows.
 *
 * @param[in,out] _abnf  the reader.
 * @return 1 if anything was consumed; 0 otherwise.
 */
static int
d_parsegen_abnf_internal_skip(
    struct dj_parsegen_internal_abnf* _abnf
)
{
    const size_t start = _abnf->at;

    // whitespace, and comments with the line breaks after them, while a
    // continuation line follows
    for (;;)
    {
        const int    c    = d_parsegen_abnf_internal_peek(_abnf,
                                                          0u);
        const size_t mark = _abnf->at;

        // a space or a tab is passed
        if ( (c == ' ') ||
             (c == '\t') )
        {
            _abnf->at++;

            continue;
        }

        if ( (d_parsegen_abnf_internal_c_nl(_abnf))            &&
             ( (d_parsegen_abnf_internal_peek(_abnf,
                                              0u) == ' ')   ||
               (d_parsegen_abnf_internal_peek(_abnf,
                                              0u) == '\t') )   )
        {
            continue;
        }

        _abnf->at = mark;

        return (_abnf->at > start) ? 1 : 0;
    }
}

/**
 * @brief Puts a node on the reader's stack of members.
 *
 * @param[in,out] _abnf  the reader.
 * @param[in]     _node  the node; D_PARSEGEN_NO_NODE is a builder that ran out
 *                       of room.
 * @return 1 on success; 0 when the node or the stack could not be had
 *         (reported).
 */
static int
d_parsegen_abnf_internal_push(
    struct dj_parsegen_internal_abnf* _abnf,
    int32_t                           _node
)
{
    void* const grown = (_node != D_PARSEGEN_NO_NODE)
                        ? d_parse_grow(_abnf->stack,
                                       &_abnf->stack_capacity,
                                       _abnf->stack_count + 1u,
                                       (uint32_t)sizeof(int32_t),
                                       1)
                        : NULL;

    // a member that failed to build was reported, or ran out of room
    if (!grown)
    {
        if ( (_node == D_PARSEGEN_NO_NODE) &&
             (_abnf->failed) )
        {
            return 0;
        }

        (void)d_parsegen_abnf_internal_error(
            _abnf,
            (int)D_PARSEGEN_DIAG_ABNF_NO_MEMORY,
            _abnf->at,
            0u,
            "the grammar or the reader's stack could not grow");

        return 0;
    }

    _abnf->stack                       = (int32_t*)grown;
    _abnf->stack[_abnf->stack_count++] = _node;

    return 1;
}

/**
 * @brief Builds a sequence or an unordered choice of the members on the stack
 *        from `_base`, and pops them; one member is itself.
 *
 * @param[in,out] _abnf    the reader.
 * @param[in]     _base    where the members start.
 * @param[in]     _choice  1 for a choice; 0 for a sequence.
 * @param[in]     _start   where the text they were read from starts.
 * @return The node, or D_PARSEGEN_NO_NODE.
 */
static int32_t
d_parsegen_abnf_internal_build(
    struct dj_parsegen_internal_abnf* _abnf,
    uint32_t                          _base,
    int                               _choice,
    size_t                            _start
)
{
    const uint32_t count = _abnf->stack_count - _base;
    int32_t        node  = D_PARSEGEN_NO_NODE;

    _abnf->g->origin_offset = (uint32_t)_start;
    _abnf->g->origin_length = (uint32_t)(_abnf->at - _start);

    // one member stands for itself; more make a sequence
    if (count == 1u)
    {
        node = _abnf->stack[_base];
    }
    else if (count > 1u)
    {
        node = (_choice)
               ? d_parsegen_unordered(_abnf->g,
                                      &_abnf->stack[_base],
                                      count)
               : d_parsegen_sequence(_abnf->g,
                                     &_abnf->stack[_base],
                                     count);
    }

    _abnf->stack_count = _base;

    return node;
}

/**
 * @brief A class of the bytes from one to another.
 *
 * @param[in,out] _abnf  the reader.
 * @param[in]     _low   the first byte.
 * @param[in]     _high  the last.
 * @return The node, or D_PARSEGEN_NO_NODE.
 */
static int32_t
d_parsegen_abnf_internal_class(
    struct dj_parsegen_internal_abnf* _abnf,
    uint32_t                          _low,
    uint32_t                          _high
)
{
    struct dj_parse_charset set = {0};

    d_parse_charset_clear(&set);
    d_parse_charset_add_range(&set,
                              (unsigned char)_low,
                              (unsigned char)_high);

    return d_parsegen_class(_abnf->g,
                            &set);
}

/**
 * @brief A match of exactly the bytes put together in the reader's buffer:
 *        literals of the runs without NUL, and a class for each NUL, in
 *        sequence.
 *
 * @param[in,out] _abnf   the reader.
 * @param[in]     _start  where in the spec they were written.
 * @return The node, or D_PARSEGEN_NO_NODE.
 */
static int32_t
d_parsegen_abnf_internal_bytes(
    struct dj_parsegen_internal_abnf* _abnf,
    size_t                            _start
)
{
    const uint32_t base  = _abnf->stack_count;
    const uint32_t count = _abnf->bytes_count;
    uint32_t       at    = 0u;

    // no bytes match the empty string
    if (count == 0u)
    {
        return d_parsegen_empty(_abnf->g);
    }

    // the bytes as literals, each NUL a one-byte class, since a literal ends at
    // a NUL
    while (at < count)
    {
        uint32_t end  = at;
        int32_t  node = D_PARSEGEN_NO_NODE;

        // the run up to the next NUL
        while ( (end < count) &&
                (_abnf->bytes[end] != '\0') )
        {
            end++;
        }

        // a NUL matches as a class of its own
        if (end == at)
        {
            node = d_parsegen_abnf_internal_class(_abnf,
                                                  0u,
                                                  0u);
            end  = at + 1u;
        }
        else
        {
            const char saved = _abnf->bytes[end];

            _abnf->bytes[end] = '\0';
            node              = d_parsegen_literal(_abnf->g,
                                                   &_abnf->bytes[at]);
            _abnf->bytes[end] = saved;
        }

        if ( (node == D_PARSEGEN_NO_NODE)           ||
             (!d_parsegen_abnf_internal_push(_abnf,
                                             node)) )
        {
            _abnf->stack_count = base;

            return D_PARSEGEN_NO_NODE;
        }

        at = end;
    }

    return d_parsegen_abnf_internal_build(_abnf,
                                          base,
                                          0,
                                          _start);
}

/**
 * @brief Appends a byte to the reader's buffer, keeping room for a terminator.
 *
 * @param[in,out] _abnf  the reader.
 * @param[in]     _byte  the byte.
 * @return 1 on success; 0 when the buffer could not grow (reported).
 */
static int
d_parsegen_abnf_internal_put(
    struct dj_parsegen_internal_abnf* _abnf,
    unsigned char                     _byte
)
{
    void* const grown = d_parse_grow(_abnf->bytes,
                                     &_abnf->bytes_capacity,
                                     _abnf->bytes_count + 2u,
                                     1u,
                                     1);

    // an arena that refused ends the string
    if (!grown)
    {
        (void)d_parsegen_abnf_internal_error(
            _abnf,
            (int)D_PARSEGEN_DIAG_ABNF_NO_MEMORY,
            _abnf->at,
            0u,
            "the reader could not grow its buffer");

        return 0;
    }

    _abnf->bytes                       = (char*)grown;
    _abnf->bytes[_abnf->bytes_count++] = (char)_byte;
    _abnf->bytes[_abnf->bytes_count]   = '\0';

    return 1;
}

/**
 * @brief Pushes a letter of a char-val as a class of its two cases.
 *
 * @param[in,out] _abnf    the reader.
 * @param[in]     _letter  the letter.
 * @return 1 on success; 0 when the grammar or the stack could not grow.
 */
static int
d_parsegen_abnf_internal_letter(
    struct dj_parsegen_internal_abnf* _abnf,
    int                               _letter
)
{
    struct dj_parse_charset set = {0};

    d_parse_charset_clear(&set);
    d_parse_charset_add(&set,
                        (unsigned char)(_letter | 0x20));
    d_parse_charset_add(&set,
                        (unsigned char)(_letter & ~0x20));
    _abnf->g->features |= D_PARSEGEN_CASE_INSENSITIVE;

    return d_parsegen_abnf_internal_push(_abnf,
                                         d_parsegen_class(_abnf->g,
                                                          &set));
}

/**
 * @brief A char-val: `"..."`, matched without regard to case - each letter a
 *        class of its two cases, the runs between them literals - or with it,
 *        after %s.
 *
 * @param[in,out] _abnf       the reader, at the opening quote.
 * @param[in]     _sensitive  1 after %s.
 * @param[in]     _start      where the value was written, its prefix included.
 * @return The node, or D_PARSEGEN_NO_NODE (reported).
 */
static int32_t
d_parsegen_abnf_internal_string(
    struct dj_parsegen_internal_abnf* _abnf,
    int                               _sensitive,
    size_t                            _start
)
{
    const uint32_t base = _abnf->stack_count;

    _abnf->at++;
    const size_t from = _abnf->at;

    // printable characters up to the closing quote
    while ( (d_parsegen_abnf_internal_peek(_abnf,
                                           0u) >= 0x20)  &&
            (d_parsegen_abnf_internal_peek(_abnf,
                                           0u) <= 0x7E)  &&
            (d_parsegen_abnf_internal_peek(_abnf,
                                           0u) != '"')   )
    {
        _abnf->at++;
    }

    // a string must close on its line
    if (d_parsegen_abnf_internal_peek(_abnf,
                                      0u) != '"')
    {
        return d_parsegen_abnf_internal_error(
                   _abnf,
                   (int)D_PARSEGEN_DIAG_ABNF_SYNTAX,
                   _start,
                   _abnf->at - _start,
                   "a quoted string must close on its line, and hold only "
                   "printable characters");
    }

    const size_t to = _abnf->at++;

    _abnf->g->origin_offset = (uint32_t)_start;
    _abnf->g->origin_length = (uint32_t)(_abnf->at - _start);
    _abnf->bytes_count      = 0u;

    // each character, then the end
    for (size_t at = from; at <= to; at++)
    {
        const int c = (at < to) ? (int)(unsigned char)_abnf->text[at] : -1;

        // a byte that keeps its case joins the run
        if ( (c >= 0) &&
             ( (_sensitive) ||
               (!d_parsegen_abnf_internal_is_alpha(c)) ) )
        {
            if (!d_parsegen_abnf_internal_put(_abnf,
                                              (unsigned char)c))
            {
                return D_PARSEGEN_NO_NODE;
            }

            continue;
        }

        // a letter, or the end: the run so far, then the letter's class
        if ( (_abnf->bytes_count > 0u)                &&
             (!d_parsegen_abnf_internal_push(
                   _abnf,
                   d_parsegen_literal(_abnf->g,
                                      _abnf->bytes))) )
        {
            _abnf->stack_count = base;

            return D_PARSEGEN_NO_NODE;
        }

        _abnf->bytes_count = 0u;

        // a letter matches either case
        if ( (c >= 0) &&
             (!d_parsegen_abnf_internal_letter(_abnf,
                                               c)) )
        {
            _abnf->stack_count = base;

            return D_PARSEGEN_NO_NODE;
        }
    }

    // an empty string matches the empty string
    if (_abnf->stack_count == base)
    {
        return d_parsegen_empty(_abnf->g);
    }

    return d_parsegen_abnf_internal_build(_abnf,
                                          base,
                                          0,
                                          _start);
}

/**
 * @brief Reads digits of a radix into a value.
 *
 * @param[in,out] _abnf   the reader.
 * @param[in]     _radix  the radix.
 * @param[out]    _value  receives the value; 0xFFFFFFFF past it.
 * @return The number of digits read.
 */
static uint32_t
d_parsegen_abnf_internal_number(
    struct dj_parsegen_internal_abnf* _abnf,
    uint32_t                          _radix,
    uint32_t*                         _value
)
{
    uint32_t count = 0u;
    int      digit = 0;

    *_value = 0u;

    // each digit of the radix, accumulated
    while ((digit =
        d_parsegen_abnf_internal_digit(d_parsegen_abnf_internal_peek(_abnf,
                                                                     0u),
                                       _radix)) >= 0)
    {
        *_value = (*_value > (0xFFFFFFFEu - (uint32_t)digit) / _radix)
                  ? 0xFFFFFFFFu
                  : (*_value * _radix) + (uint32_t)digit;
        _abnf->at++;
        count++;
    }

    return count;
}

/**
 * @brief Appends a value's bytes to the reader's buffer: itself, as a byte; or,
 *        as a code point, its UTF-8.
 *
 * @param[in,out] _abnf   the reader.
 * @param[in]     _value  the value.
 * @param[in]     _start  where it was written.
 * @return 1 on success; 0 on a value no byte or scalar value is (reported).
 */
static int
d_parsegen_abnf_internal_encode(
    struct dj_parsegen_internal_abnf* _abnf,
    uint32_t                          _value,
    size_t                            _start
)
{
    unsigned char  encoded[4] = {0};
    const uint32_t count = ((_abnf->flags & D_PARSEGEN_ABNF_BYTES) != 0u)
                           ? ((_value <= 0xFFu) ? 1u : 0u)
                           : d_parsegen_utf8_encode(_value,
                                                    encoded);

    // a value with no encoding is reported
    if (count == 0u)
    {
        (void)d_parsegen_abnf_internal_error(
            _abnf,
            (int)D_PARSEGEN_DIAG_ABNF_VALUE,
            _start,
            _abnf->at - _start,
            ((_abnf->flags & D_PARSEGEN_ABNF_BYTES) != 0u)
            ? "a value is past 0xFF, and values are bytes"
            : "a value is no Unicode scalar value: past 0x10FFFF, or "
              "a surrogate");

        return 0;
    }

    // a byte is itself; a code point past ASCII is UTF-8
    if ((_abnf->flags & D_PARSEGEN_ABNF_BYTES) != 0u)
    {
        encoded[0] = (unsigned char)_value;
    }
    else if (count > 1u)
    {
        _abnf->g->features |= D_PARSEGEN_UNICODE;
    }

    // the encoded bytes, appended
    for (uint32_t at = 0u; at < count; at++)
    {
        if (!d_parsegen_abnf_internal_put(_abnf,
                                          encoded[at]))
        {
            return 0;
        }
    }

    return 1;
}

/**
 * @brief A num-val's range: a class of bytes, or, over code points past 0x7F,
 *        their UTF-8.
 *
 * @param[in,out] _abnf   the reader.
 * @param[in]     _first  the first value.
 * @param[in]     _last   the last.
 * @param[in]     _start  where it was written.
 * @return The node, or D_PARSEGEN_NO_NODE (reported).
 */
static int32_t
d_parsegen_abnf_internal_range(
    struct dj_parsegen_internal_abnf* _abnf,
    uint32_t                          _first,
    uint32_t                          _last,
    size_t                            _start
)
{
    const int bytes = ((_abnf->flags & D_PARSEGEN_ABNF_BYTES) != 0u);
    int32_t   node  = D_PARSEGEN_NO_NODE;

    _abnf->g->origin_offset = (uint32_t)_start;
    _abnf->g->origin_length = (uint32_t)(_abnf->at - _start);

    // a range must run forward, and stay within the values
    if ( (_first > _last)                          ||
         (_last > (bytes ? 0xFFu : 0x10FFFFu))     )
    {
        return d_parsegen_abnf_internal_error(
                   _abnf,
                   (int)D_PARSEGEN_DIAG_ABNF_VALUE,
                   _start,
                   _abnf->at - _start,
                   (_first > _last) ? "a range ends before it starts"
                                    : "a range goes past the last value");
    }

    // bytes, or code points in ASCII, make a single class
    if ( (bytes) ||
         (_last <= 0x7Fu) )
    {
        return d_parsegen_abnf_internal_class(_abnf,
                                              _first,
                                              _last);
    }

    node = d_parsegen_utf8_range(_abnf->g,
                                 _first,
                                 _last);
    _abnf->g->features |= D_PARSEGEN_UNICODE;

    // the UTF-8 sequences of a range past ASCII are a choice of classes
    if (node == D_PARSEGEN_NO_NODE)
    {
        return d_parsegen_abnf_internal_error(
                   _abnf,
                   (int)D_PARSEGEN_DIAG_ABNF_VALUE,
                   _start,
                   _abnf->at - _start,
                   "a range holds no Unicode scalar value, or the grammar "
                   "could not grow");
    }

    return node;
}

/**
 * @brief A num-val: `%` and a radix letter, then a value, a range of two, or a
 *        dotted concatenation.
 *
 * @param[in,out] _abnf   the reader, at the radix letter.
 * @param[in]     _start  where the value was written, at its `%`.
 * @return The node, or D_PARSEGEN_NO_NODE (reported).
 */
static int32_t
d_parsegen_abnf_internal_numeric(
    struct dj_parsegen_internal_abnf* _abnf,
    size_t                            _start
)
{
    const int      letter = d_parsegen_abnf_internal_peek(_abnf,
                                                          0u) | 0x20;
    const uint32_t radix  = (letter == 'b') ? 2u
                          : (letter == 'd') ? 10u : 16u;
    uint32_t       first  = 0u;
    uint32_t       last   = 0u;

    _abnf->at++;

    // the first value
    if (d_parsegen_abnf_internal_number(_abnf,
                                        radix,
                                        &first) == 0u)
    {
        return d_parsegen_abnf_internal_error(_abnf,
                                              (int)D_PARSEGEN_DIAG_ABNF_SYNTAX,
                                              _start,
                                              _abnf->at - _start,
                                              "a numeric value needs digits");
    }

    // a hyphen makes the value a range
    if (d_parsegen_abnf_internal_peek(_abnf,
                                      0u) == '-')
    {
        _abnf->at++;

        if (d_parsegen_abnf_internal_number(_abnf,
                                            radix,
                                            &last) == 0u)
        {
            return d_parsegen_abnf_internal_error(
                       _abnf,
                       (int)D_PARSEGEN_DIAG_ABNF_SYNTAX,
                       _start,
                       _abnf->at - _start,
                       "a range needs its last value");
        }

        return d_parsegen_abnf_internal_range(_abnf,
                                              first,
                                              last,
                                              _start);
    }

    _abnf->bytes_count = 0u;

    // a value alone, or the first of a dotted string
    if (!d_parsegen_abnf_internal_encode(_abnf,
                                         first,
                                         _start))
    {
        return D_PARSEGEN_NO_NODE;
    }

    // each value after a dot joins the string
    while (d_parsegen_abnf_internal_peek(_abnf,
                                         0u) == '.')
    {
        _abnf->at++;

        if (d_parsegen_abnf_internal_number(_abnf,
                                            radix,
                                            &last) == 0u)
        {
            return d_parsegen_abnf_internal_error(
                       _abnf,
                       (int)D_PARSEGEN_DIAG_ABNF_SYNTAX,
                       _start,
                       _abnf->at - _start,
                       "a dotted value needs digits after each dot");
        }

        if (!d_parsegen_abnf_internal_encode(_abnf,
                                             last,
                                             _start))
        {
            return D_PARSEGEN_NO_NODE;
        }
    }

    return d_parsegen_abnf_internal_bytes(_abnf,
                                          _start);
}

static int32_t
d_parsegen_abnf_internal_alternation(
    struct dj_parsegen_internal_abnf* _abnf
);

/**
 * @brief Reads a rulename into the reader's name buffer, in lower case.
 *
 * @param[in,out] _abnf  the reader, at the name's first letter.
 * @return 1 on success; 0 on a name past the cap (reported).
 */
static int
d_parsegen_abnf_internal_name(
    struct dj_parsegen_internal_abnf* _abnf
)
{
    const size_t start = _abnf->at;
    uint32_t     count = 0u;
    int          c     = d_parsegen_abnf_internal_peek(_abnf,
                                                       0u);

    // letters, digits and hyphens
    while ( (d_parsegen_abnf_internal_is_alpha(c)) ||
            ( (count > 0u) &&
              ( ( (c >= '0') &&
                  (c <= '9') ) ||
                (c == '-') ) ) )
    {
        // the name lower-cased up to the cap; past it only counted
        if (count < _abnf->max_name)
        {
            const int upper = ( (c >= 'A') &&
                                (c <= 'Z') );

            _abnf->name[count] = (char)((upper) ? (c | 0x20) : c);
        }

        count++;
        _abnf->at++;
        c = d_parsegen_abnf_internal_peek(_abnf,
                                          0u);
    }

    // a name past the cap is reported
    if (count > _abnf->max_name)
    {
        (void)d_parsegen_abnf_internal_error(
            _abnf,
            (int)D_PARSEGEN_DIAG_ABNF_LIMIT,
            start,
            _abnf->at - start,
            "a rule name is longer than the cap");

        return 0;
    }

    _abnf->name[count] = '\0';

    return 1;
}

/**
 * @brief A group, `( ... )`, or an option, `[ ... ]`, which may match nothing.
 *
 * @param[in,out] _abnf   the reader, at the opening bracket.
 * @param[in]     _close  the closing bracket.
 * @return The node, or D_PARSEGEN_NO_NODE (reported).
 */
static int32_t
d_parsegen_abnf_internal_group(
    struct dj_parsegen_internal_abnf* _abnf,
    int                               _close
)
{
    const size_t start = _abnf->at++;
    int32_t      node  = D_PARSEGEN_NO_NODE;

    // groups nest only so deep
    if (++_abnf->depth > D_INTERNAL_ABNF_NESTING)
    {
        _abnf->depth--;

        return d_parsegen_abnf_internal_error(
                   _abnf,
                   (int)D_PARSEGEN_DIAG_ABNF_LIMIT,
                   start,
                   1u,
                   "groups and options nest more deeply than the cap");
    }

    (void)d_parsegen_abnf_internal_skip(_abnf);
    node = d_parsegen_abnf_internal_alternation(_abnf);
    (void)d_parsegen_abnf_internal_skip(_abnf);
    _abnf->depth--;

    if (node == D_PARSEGEN_NO_NODE)
    {
        return D_PARSEGEN_NO_NODE;
    }

    // the group must close with its own bracket
    if (d_parsegen_abnf_internal_peek(_abnf,
                                      0u) != _close)
    {
        return d_parsegen_abnf_internal_error(
                   _abnf,
                   (int)D_PARSEGEN_DIAG_ABNF_SYNTAX,
                   start,
                   _abnf->at - start,
                   (_close == ')') ? "a group is not closed with `)`"
                                   : "an option is not closed with `]`");
    }

    _abnf->at++;

    // an option is a repetition of zero or one
    if (_close == ']')
    {
        _abnf->g->origin_offset = (uint32_t)start;
        _abnf->g->origin_length = (uint32_t)(_abnf->at - start);
        node = d_parsegen_repeat(_abnf->g,
                                 node,
                                 0u,
                                 1u);
    }

    return node;
}

/**
 * @brief An element: a rulename, a group, an option, a char-val or a num-val.
 *
 * @param[in,out] _abnf  the reader.
 * @return The node, or D_PARSEGEN_NO_NODE (reported).
 *
 * A prose-val is refused, and stands for nothing so the read goes on.
 */
static int32_t
d_parsegen_abnf_internal_element(
    struct dj_parsegen_internal_abnf* _abnf
)
{
    const size_t start = _abnf->at;
    const int    c     = d_parsegen_abnf_internal_peek(_abnf,
                                                       0u);
    const int    next  = d_parsegen_abnf_internal_peek(_abnf,
                                                       1u) | 0x20;

    // by what the element starts with: a name, a group, a string, a value, or
    // prose
    if (d_parsegen_abnf_internal_is_alpha(c))
    {
        if (!d_parsegen_abnf_internal_name(_abnf))
        {
            return D_PARSEGEN_NO_NODE;
        }

        _abnf->g->origin_offset = (uint32_t)start;
        _abnf->g->origin_length = (uint32_t)(_abnf->at - start);

        return d_parsegen_ref(_abnf->g,
                              _abnf->name);
    }

    // a group or an option
    if ( (c == '(') ||
         (c == '[') )
    {
        return d_parsegen_abnf_internal_group(_abnf,
                                              (c == '(') ? ')' : ']');
    }

    // a quoted string, matched without regard to case
    if (c == '"')
    {
        return d_parsegen_abnf_internal_string(_abnf,
                                               0,
                                               start);
    }

    // %s or %i before a string chooses its case rule
    if ( (c == '%')         &&
         ( (next == 's') ||
           (next == 'i') )  &&
         (d_parsegen_abnf_internal_peek(_abnf,
                                        2u) == '"') )
    {
        _abnf->at += 2u;

        return d_parsegen_abnf_internal_string(_abnf,
                                               (next == 's'),
                                               start);
    }

    // %b, %d or %x a numeric value
    if ( (c == '%') &&
         ( (next == 'b')  ||
           (next == 'd')  ||
           (next == 'x') ) )
    {
        _abnf->at++;

        return d_parsegen_abnf_internal_numeric(_abnf,
                                                start);
    }

    // prose between angle brackets is reported: nothing can run it
    if (c == '<')
    {
        while ( (_abnf->at < _abnf->length)                 &&
                (d_parsegen_abnf_internal_peek(_abnf,
                                               0u) != '>')  &&
                (d_parsegen_abnf_internal_newline(_abnf) == 0u) )
        {
            _abnf->at++;
        }

        _abnf->at += (d_parsegen_abnf_internal_peek(_abnf,
                                                    0u) == '>');
        (void)d_parsegen_abnf_internal_error(
            _abnf,
            (int)D_PARSEGEN_DIAG_ABNF_PROSE,
            start,
            _abnf->at - start,
            "a prose value says in words what to match, and nothing "
            "can run it");

        return d_parsegen_empty(_abnf->g);
    }

    return d_parsegen_abnf_internal_error(
               _abnf,
               (int)D_PARSEGEN_DIAG_ABNF_SYNTAX,
               start,
               1u,
               "expected a rule name, a group, an option, a string or a "
               "numeric value");
}

/**
 * @brief A repetition: an element after an optional repeat - `n`, `*`, `n*`,
 *        `*m` or `n*m`.
 *
 * @param[in,out] _abnf  the reader.
 * @return The node, or D_PARSEGEN_NO_NODE (reported).
 */
static int32_t
d_parsegen_abnf_internal_repetition(
    struct dj_parsegen_internal_abnf* _abnf
)
{
    const size_t   start   = _abnf->at;
    uint32_t       minimum = 1u;
    uint32_t       maximum = 1u;
    const uint32_t digits  = d_parsegen_abnf_internal_number(_abnf,
                                                             10u,
                                                             &minimum);
    uint32_t       upper   = 0u;
    int32_t        node    = D_PARSEGEN_NO_NODE;

    // a star with optional bounds on each side, or a count alone
    if (d_parsegen_abnf_internal_peek(_abnf,
                                      0u) == '*')
    {
        _abnf->at++;
        minimum = (digits > 0u) ? minimum : 0u;
        upper   = d_parsegen_abnf_internal_number(_abnf,
                                                  10u,
                                                  &maximum);
        maximum = (upper > 0u) ? maximum : D_PARSEGEN_UNBOUNDED;
    }
    else
    {
        // no repeat: once
        minimum = (digits > 0u) ? minimum : 1u;
        maximum = minimum;
        upper   = digits;
    }

    // a count that overflowed reads as 0xFFFFFFFF, which no count may be
    if ( (minimum == 0xFFFFFFFFu) ||
         ( (upper > 0u) &&
           (maximum == 0xFFFFFFFFu) ) )
    {
        return d_parsegen_abnf_internal_error(_abnf,
                                              (int)D_PARSEGEN_DIAG_ABNF_LIMIT,
                                              start,
                                              _abnf->at - start,
                                              "a repeat count is too large");
    }

    // a minimum past the maximum is reported
    if (minimum > maximum)
    {
        return d_parsegen_abnf_internal_error(
                   _abnf,
                   (int)D_PARSEGEN_DIAG_ABNF_SYNTAX,
                   start,
                   _abnf->at - start,
                   "a repeat's minimum is past its maximum");
    }

    node = d_parsegen_abnf_internal_element(_abnf);

    if ( (node == D_PARSEGEN_NO_NODE) ||
         ( (minimum == 1u) &&
           (maximum == 1u) ) )
    {
        return node;
    }

    _abnf->g->origin_offset = (uint32_t)start;
    _abnf->g->origin_length = (uint32_t)(_abnf->at - start);

    // nothing repeated is nothing
    return (maximum == 0u) ? d_parsegen_empty(_abnf->g)
                           : d_parsegen_repeat(_abnf->g,
                                               node,
                                               minimum,
                                               maximum);
}

/**
 * @brief Whether a byte can start a repetition.
 *
 * @param[in] _c  the byte.
 * @return 1 if it can; 0 otherwise.
 */
static int
d_parsegen_abnf_internal_starts(
    int _c
)
{
    return ( (d_parsegen_abnf_internal_is_alpha(_c))  ||
             ( (_c >= '0') &&
               (_c <= '9') )                          ||
             (_c == '*')                              ||
             (_c == '(')                              ||
             (_c == '[')                              ||
             (_c == '"')                              ||
             (_c == '%')                              ||
             (_c == '<')                              ) ? 1 : 0;
}

/**
 * @brief A concatenation: repetitions, with c-wsp between them.
 *
 * @param[in,out] _abnf  the reader.
 * @return The node, or D_PARSEGEN_NO_NODE (reported).
 */
static int32_t
d_parsegen_abnf_internal_concatenation(
    struct dj_parsegen_internal_abnf* _abnf
)
{
    const uint32_t base  = _abnf->stack_count;
    const size_t   start = _abnf->at;

    // elements until something other than whitespace and an element follows
    do
    {
        if (!d_parsegen_abnf_internal_push(
                 _abnf,
                 d_parsegen_abnf_internal_repetition(_abnf)))
        {
            _abnf->stack_count = base;

            return D_PARSEGEN_NO_NODE;
        }
    }
    while ( (d_parsegen_abnf_internal_skip(_abnf))    &&
            (d_parsegen_abnf_internal_starts(
                 d_parsegen_abnf_internal_peek(_abnf,
                                               0u)))  );

    return d_parsegen_abnf_internal_build(_abnf,
                                          base,
                                          0,
                                          start);
}

/**
 * @brief An alternation: concatenations between `/`s, unordered as ABNF means
 *        it.
 *
 * @param[in,out] _abnf  the reader.
 * @return The node, or D_PARSEGEN_NO_NODE (reported).
 */
static int32_t
d_parsegen_abnf_internal_alternation(
    struct dj_parsegen_internal_abnf* _abnf
)
{
    const uint32_t base  = _abnf->stack_count;
    const size_t   start = _abnf->at;

    // concatenations until no `/` follows
    for (;;)
    {
        if (!d_parsegen_abnf_internal_push(
                 _abnf,
                 d_parsegen_abnf_internal_concatenation(_abnf)))
        {
            _abnf->stack_count = base;

            return D_PARSEGEN_NO_NODE;
        }

        (void)d_parsegen_abnf_internal_skip(_abnf);

        // a slash starts the next alternative
        if (d_parsegen_abnf_internal_peek(_abnf,
                                          0u) != '/')
        {
            break;
        }

        _abnf->at++;
        (void)d_parsegen_abnf_internal_skip(_abnf);
    }

    return d_parsegen_abnf_internal_build(_abnf,
                                          base,
                                          1,
                                          start);
}

/**
 * @brief After an error: skips to the next line that does not start with a
 *        space or a tab, where the next rule can start.
 *
 * @param[in,out] _abnf  the reader.
 */
static void
d_parsegen_abnf_internal_recover(
    struct dj_parsegen_internal_abnf* _abnf
)
{
    // skip to the next line that does not continue the rule
    for (;;)
    {
        while ( (_abnf->at < _abnf->length)                       &&
                (d_parsegen_abnf_internal_newline(_abnf) == 0u)   )
        {
            _abnf->at++;
        }

        _abnf->at += d_parsegen_abnf_internal_newline(_abnf);

        // a line that starts with whitespace continues the rule in error
        if ( (_abnf->at >= _abnf->length)                          ||
             ( (d_parsegen_abnf_internal_peek(_abnf,
                                              0u) != ' ')   &&
               (d_parsegen_abnf_internal_peek(_abnf,
                                              0u) != '\t') ) )
        {
            return;
        }
    }

    return;
}

/**
 * @brief Defines a rule, or adds alternatives to it, through composition.
 *
 * @param[in,out] _abnf         the reader.
 * @param[in]     _name         the rule's name.
 * @param[in]     _body         its body.
 * @param[in]     _incremental  1 for `=/`.
 * @param[in]     _start        where the rule was written.
 * @return 1 on success; 0 otherwise (reported).
 */
static int
d_parsegen_abnf_internal_settle(
    struct dj_parsegen_internal_abnf* _abnf,
    const char*                       _name,
    int32_t                           _body,
    int                               _incremental,
    size_t                            _start
)
{
    _abnf->g->origin_offset = (uint32_t)_start;
    _abnf->g->origin_length = (uint32_t)(_abnf->at - _start);

    // a new rule past the cap is refused
    if ( (_abnf->g->rule_count >= _abnf->max_rules) &&
         (d_parsegen_rule_index(_abnf->g,
                                _name) < 0)         )
    {
        (void)d_parsegen_abnf_internal_error(
            _abnf,
            (int)D_PARSEGEN_DIAG_ABNF_LIMIT,
            _start,
            _abnf->at - _start,
            "the spec has more rules than the cap");

        return 0;
    }

    // `=/` extends the rule; `=` defines it, open where the options say
    if ( (_incremental)
         ? (d_parsegen_rule_extend(_abnf->g,
                                   _name,
                                   _body,
                                   _abnf->diag) != 0)
         : (d_parsegen_rule_define(_abnf->g,
                                   _name,
                                   _body,
                                   ((_abnf->flags &
                                     D_PARSEGEN_ABNF_OPEN) != 0u)
                                   ? (uint16_t)D_PARSEGEN_RULE_OPEN : 0u,
                                   _abnf->diag) != 0) )
    {
        _abnf->failed = 1;

        return 0;
    }

    return 1;
}

/**
 * @brief A rule: a name, `=` or `=/`, its elements, and the end of its line.
 *
 * @param[in,out] _abnf   the reader, at the name.
 * @param[in,out] _first  in, 1 when no rule has been read yet; cleared once one
 *                        is.
 */
static void
d_parsegen_abnf_internal_rule(
    struct dj_parsegen_internal_abnf* _abnf,
    int*                              _first
)
{
    const size_t start       = _abnf->at;
    int32_t      body        = D_PARSEGEN_NO_NODE;
    char         name[D_INTERNAL_ABNF_NAME + 1u] = {0};

    if (!d_parsegen_abnf_internal_name(_abnf))
    {
        d_parsegen_abnf_internal_recover(_abnf);

        return;
    }

    memcpy(name,
           _abnf->name,
           sizeof(name));
    (void)d_parsegen_abnf_internal_skip(_abnf);

    // a name must be followed by `=` or `=/`
    if (d_parsegen_abnf_internal_peek(_abnf,
                                      0u) != '=')
    {
        (void)d_parsegen_abnf_internal_error(
            _abnf,
            (int)D_PARSEGEN_DIAG_ABNF_SYNTAX,
            _abnf->at,
            1u,
            "a rule's name must be followed by `=` or `=/`");
        d_parsegen_abnf_internal_recover(_abnf);

        return;
    }

    _abnf->at++;
    const int incremental = (d_parsegen_abnf_internal_peek(_abnf,
                                                           0u) == '/');
    _abnf->at  += (size_t)incremental;
    (void)d_parsegen_abnf_internal_skip(_abnf);
    body = d_parsegen_abnf_internal_alternation(_abnf);

    // a body that failed was reported: skip the rest of the rule
    if (body == D_PARSEGEN_NO_NODE)
    {
        d_parsegen_abnf_internal_recover(_abnf);

        return;
    }

    // the rule must end at the end of its line
    if ( (_abnf->at < _abnf->length)                 &&
         (!d_parsegen_abnf_internal_c_nl(_abnf))     )
    {
        (void)d_parsegen_abnf_internal_error(
            _abnf,
            (int)D_PARSEGEN_DIAG_ABNF_SYNTAX,
            _abnf->at,
            1u,
            "expected the end of the rule: another element is written "
            "after whitespace, an alternative after `/`");
        d_parsegen_abnf_internal_recover(_abnf);

        return;
    }

    // the first rule defined is the start
    if ( (d_parsegen_abnf_internal_settle(_abnf,
                                          name,
                                          body,
                                          incremental,
                                          start))                    &&
         (*_first)                                                   )
    {
        *_first = 0;
        (void)d_parsegen_grammar_set_start(_abnf->g,
                                           name);
    }

    return;
}

/**
 * @brief A rulelist: rules, and lines with nothing but whitespace and comments.
 *
 * @param[in,out] _abnf   the reader.
 * @param[in,out] _first  as d_parsegen_abnf_internal_rule's.
 */
static void
d_parsegen_abnf_internal_rules(
    struct dj_parsegen_internal_abnf* _abnf,
    int*                              _first
)
{
    // rule after rule until the text ends
    while (_abnf->at < _abnf->length)
    {
        // a letter starts a rule
        if (d_parsegen_abnf_internal_is_alpha(
                d_parsegen_abnf_internal_peek(_abnf,
                                              0u)))
        {
            d_parsegen_abnf_internal_rule(_abnf,
                                          _first);

            continue;
        }

        (void)d_parsegen_abnf_internal_skip(_abnf);

        // anything else on a line of its own is an error
        if ( (!d_parsegen_abnf_internal_c_nl(_abnf))     &&
             (_abnf->at < _abnf->length)                 )
        {
            (void)d_parsegen_abnf_internal_error(
                _abnf,
                (int)D_PARSEGEN_DIAG_ABNF_SYNTAX,
                _abnf->at,
                1u,
                "a rule starts at the beginning of a line, with its "
                "name");
            d_parsegen_abnf_internal_recover(_abnf);
        }
    }

    return;
}

/**
 * @brief Makes a named source the grammar's current one, adding it if it is new
 *        with a priority of 0 - and leaving an existing one's priority as it
 *        is.
 *
 * @param[in,out] _grammar  the grammar.
 * @param[in]     _source   the name; NULL or "" for the default source.
 * @return 0 on success; -1 when the grammar could not add it.
 */
static int
d_parsegen_abnf_internal_select(
    struct dj_parsegen_grammar* _grammar,
    const char*                 _source
)
{
    if ( (!_source) ||
         (_source[0] == '\0') )
    {
        return d_parsegen_grammar_use_source(_grammar,
                                             0u);
    }

    // a source already named is selected
    for (uint32_t id = 1u; id <= _grammar->source_count; id++)
    {
        if (strcmp(d_parsegen_source_name(_grammar,
                                          id),
                   _source) == 0)
        {
            return d_parsegen_grammar_use_source(_grammar,
                                                 id);
        }
    }

    return (d_parsegen_grammar_source(_grammar,
                                      _source,
                                      0) < 0) ? -1 : 0;
}

/**
 * @brief Sets up a reader over a text.
 *
 * @param[in,out] _abnf     the reader.
 * @param[in,out] _grammar  the grammar.
 * @param[in]     _text     the text.
 * @param[in]     _length   its length.
 * @param[in]     _options  the options; may be NULL.
 * @param[in,out] _diag     the sink.
 */
static void
d_parsegen_abnf_internal_setup(
    struct dj_parsegen_internal_abnf*      _abnf,
    struct dj_parsegen_grammar*            _grammar,
    const char*                            _text,
    size_t                                 _length,
    const struct dj_parsegen_abnf_options* _options,
    struct dj_parse_diag_sink*             _diag
)
{
    memset(_abnf,
           0,
           sizeof(*_abnf));
    _abnf->g         = _grammar;
    _abnf->diag      = _diag;
    _abnf->text      = _text;
    _abnf->length    = _length;
    _abnf->source    = _grammar->source;
    _abnf->flags     = (_options != NULL) ? _options->flags : 0u;
    _abnf->max_rules = ( (_options != NULL) &&
                         (_options->max_rules > 0u) )
                       ? _options->max_rules
                       : (uint32_t)D_PARSEGEN_ABNF_DEFAULT_RULES;
    _abnf->max_name  = ( (_options != NULL) &&
                         (_options->max_name > 0u) )
                       ? _options->max_name
                       : (uint32_t)D_PARSEGEN_ABNF_DEFAULT_NAME;
    _abnf->max_name  = (_abnf->max_name < D_INTERNAL_ABNF_NAME)
                       ? _abnf->max_name : D_INTERNAL_ABNF_NAME;

    return;
}

#endif  // D_INTERNAL_PARSEGEN_GRAMMAR_HEAP

// dj_parsegen_abnf_internal_core_rules
//   constant: RFC 5234's core rules (Appendix B), as ABNF read over bytes.
static const struct
{
    const char* name;
    const char* body;
} dj_parsegen_abnf_internal_core_rules[] =
{
    { "alpha",  "%x41-5A / %x61-7A"                                  },
    { "bit",    "\"0\" / \"1\""                                      },
    { "char",   "%x01-7F"                                            },
    { "cr",     "%x0D"                                               },
    { "crlf",   "CR LF"                                              },
    { "ctl",    "%x00-1F / %x7F"                                     },
    { "digit",  "%x30-39"                                            },
    { "dquote", "%x22"                                               },
    { "hexdig", "DIGIT / \"A\" / \"B\" / \"C\" / \"D\" / \"E\" / \"F\"" },
    { "htab",   "%x09"                                               },
    { "lf",     "%x0A"                                               },
    { "lwsp",   "*(WSP / CRLF WSP)"                                  },
    { "octet",  "%x00-FF"                                            },
    { "sp",     "%x20"                                               },
    { "vchar",  "%x21-7E"                                            },
    { "wsp",    "SP / HTAB"                                          }
};

#if (D_INTERNAL_PARSEGEN_GRAMMAR_HEAP == 1)

/**
 * @brief Reads a core rule's body and defines the rule under the source
 *        "abnf-core", putting the grammar's current source back after.
 *
 * @param[in,out] _grammar  the grammar.
 * @param[in]     _name     the rule's name, in lower case, as the core's
 *                          table holds it: not the grammar's own, which
 *                          reading the body may grow and move.
 * @param[in]     _index    the rule's place in the core's table.
 * @param[in,out] _diag     the sink.
 * @return 1 if it was defined; -1 on failure.
 */
static int
d_parsegen_abnf_internal_core_define(
    struct dj_parsegen_grammar* _grammar,
    const char*                 _name,
    uint32_t                    _index,
    struct dj_parse_diag_sink*  _diag
)
{
    struct dj_parsegen_internal_abnf abnf    = {0};
    struct dj_parsegen_abnf_options  options = {0};
    const char* const                body    =
        dj_parsegen_abnf_internal_core_rules[_index].body;
    const uint32_t                   source  = _grammar->source;
    int32_t                          node    = D_PARSEGEN_NO_NODE;
    int                              result  = -1;

    memset(&options,
           0,
           sizeof(options));
    options.flags = D_PARSEGEN_ABNF_BYTES;

    // the core's rules go into their own source
    if (d_parsegen_abnf_internal_select(_grammar,
                                        "abnf-core") != 0)
    {
        return -1;
    }

    d_parsegen_abnf_internal_setup(&abnf,
                                   _grammar,
                                   body,
                                   strlen(body),
                                   &options,
                                   _diag);
    node = d_parsegen_abnf_internal_alternation(&abnf);

    // the core rule's body read, and defined in the core's source
    if ( (node != D_PARSEGEN_NO_NODE)                              &&
         (d_parsegen_rule_define(_grammar,
                                 _name,
                                 node,
                                 0u,
                                 _diag) == 0)                      )
    {
        result = 1;
    }

    free(abnf.stack);
    free(abnf.bytes);
    (void)d_parsegen_grammar_use_source(_grammar,
                                        source);

    return result;
}

#else

/**
 * @brief Refuses to define a core rule: without the grammar's heap there is
 *        no reader to read its body.
 *
 * @param[in,out] _grammar  the grammar.
 * @param[in]     _name     the rule's name, in lower case.
 * @param[in]     _index    the rule's place in the core's table.
 * @param[in,out] _diag     the sink.
 * @return -1.
 */
static int
d_parsegen_abnf_internal_core_define(
    struct dj_parsegen_grammar* _grammar,
    const char*                 _name,
    uint32_t                    _index,
    struct dj_parse_diag_sink*  _diag
)
{
    (void)_grammar;
    (void)_name;
    (void)_index;
    (void)_diag;

    return -1;
}

#endif  // D_INTERNAL_PARSEGEN_GRAMMAR_HEAP

/*
d_parsegen_abnf_internal_core
  The core rules are kept as ABNF text: the name's text is read as a rule of
source "abnf-core", in bytes, and the current source is put back after. The
rule is defined by its name in the core rules' table: _name may be the
grammar's own, in its pool, which reading the rule's text may grow and move.
A build with no heap fails on a core rule's name.
*/
int
d_parsegen_abnf_internal_core(
    struct dj_parsegen_grammar* _grammar,
    const char*                 _name,
    struct dj_parse_diag_sink*  _diag
)
{
    const uint32_t count =
        (uint32_t)(sizeof(dj_parsegen_abnf_internal_core_rules) /
                   sizeof(dj_parsegen_abnf_internal_core_rules[0]));
    uint32_t       index = 0u;

    // the core rule of the name, if there is one
    while ( (index < count)                                              &&
            (strcmp(dj_parsegen_abnf_internal_core_rules[index].name,
                    _name) != 0)                                         )
    {
        index++;
    }

    // a name the core does not have adds nothing
    if (index == count)
    {
        return 0;
    }

    // read and defined, where the build has the heap to read with, by the
    // table's name
    return d_parsegen_abnf_internal_core_define(
               _grammar,
               dj_parsegen_abnf_internal_core_rules[index].name,
               index,
               _diag);
}

#if (D_INTERNAL_PARSEGEN_GRAMMAR_HEAP == 1)

/**
 * @brief Reads a spec's rules into its own source, the reader's working
 *        storage freed before it returns.
 *
 * @param[in,out] _grammar  the grammar the rules go into.
 * @param[in]     _text     the spec's text.
 * @param[in]     _length   its length in bytes.
 * @param[in]     _source   the source its rules are attributed to.
 * @param[in]     _options  the reader's options; may be NULL.
 * @param[in,out] _diag     the sink.
 * @return 0 when every rule read; -1 when the source could not be selected or
 *         a rule did not read.
 */
static int
d_parsegen_abnf_internal_read(
    struct dj_parsegen_grammar*            _grammar,
    const char*                            _text,
    size_t                                 _length,
    const char*                            _source,
    const struct dj_parsegen_abnf_options* _options,
    struct dj_parse_diag_sink*             _diag
)
{
    struct dj_parsegen_internal_abnf abnf  = {0};
    int                              first = (_grammar->rule_count == 0u);

    // the spec's rules go into its own source
    if (d_parsegen_abnf_internal_select(_grammar,
                                        _source) != 0)
    {
        return -1;
    }

    d_parsegen_abnf_internal_setup(&abnf,
                                   _grammar,
                                   _text,
                                   _length,
                                   _options,
                                   _diag);
    d_parsegen_abnf_internal_rules(&abnf,
                                   &first);

    free(abnf.stack);
    free(abnf.bytes);
    _grammar->origin_offset = 0u;
    _grammar->origin_length = 0u;

    return (abnf.failed) ? -1 : 0;
}

#else

/**
 * @brief Reports that this build reads no ABNF: without the grammar's heap
 *        the reader has no working storage.
 *
 * @param[in,out] _grammar  the grammar the rules go into.
 * @param[in]     _text     the spec's text.
 * @param[in]     _length   its length in bytes.
 * @param[in]     _source   the source its rules are attributed to.
 * @param[in]     _options  the reader's options; may be NULL.
 * @param[in,out] _diag     the sink.
 * @return -1, D_PARSEGEN_DIAG_ABNF_NO_MEMORY reported.
 */
static int
d_parsegen_abnf_internal_read(
    struct dj_parsegen_grammar*            _grammar,
    const char*                            _text,
    size_t                                 _length,
    const char*                            _source,
    const struct dj_parsegen_abnf_options* _options,
    struct dj_parse_diag_sink*             _diag
)
{
    (void)_grammar;
    (void)_text;
    (void)_length;
    (void)_source;
    (void)_options;

    d_parsegen_abnf_internal_report(_diag,
                                    (int)D_PARSE_SEVERITY_ERROR,
                                    (int)D_PARSEGEN_DIAG_ABNF_NO_MEMORY,
                                    NULL,
                                    0u,
                                    0u,
                                    0u,
                                    "this build reads no ABNF: it has no "
                                    "heap");

    return -1;
}

#endif  // D_INTERNAL_PARSEGEN_GRAMMAR_HEAP

/*
d_parsegen_abnf_read
  Selects the source, then reads rule after rule by recursive descent; a syntax
error is reported and reading goes on from the next rule. Its working storage is
freed before it returns. A build with no heap reports that it reads no ABNF.
*/
int
d_parsegen_abnf_read(
    struct dj_parsegen_grammar*            _grammar,
    const char*                            _text,
    size_t                                 _length,
    const char*                            _source,
    const struct dj_parsegen_abnf_options* _options,
    struct dj_parse_diag_sink*             _diag
)
{
    if ( (!_grammar) ||
         ( (!_text) &&
           (_length > 0u) ) )
    {
        return -1;
    }

    // read, where the build has the heap to read with
    return d_parsegen_abnf_internal_read(_grammar,
                                         _text,
                                         _length,
                                         _source,
                                         _options,
                                         _diag);
}
