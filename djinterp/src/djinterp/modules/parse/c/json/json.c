/*******************************************************************************
* djinterp [parse.json]                                                   json.c
*
* The JSON reader: definitions for json.h.
*   THE MACHINE. One state says what may come next: the text's value; after
* it, the end; in an object, a name or its end, then a colon, then a value,
* then a comma or the end; in an array, a value or its end, then a comma or
* the end. A comma or a colon is taken in the same call as what follows it,
* so every call gives one event. Each depth open keeps one bit, set for an
* object, so a container's end knows what to expect after it.
*   SCANNING. Whitespace is JSON's four characters. A string is checked byte
* by byte: escapes against RFC 8259's list, every other byte against UTF-8
* (source_reader.h's d_source_utf8_decode, Table 3-7), and the control
* characters refused; its decoded size is counted as it goes, so the event
* has it whether or not it is decoded. A number is checked against the
* grammar and given as written. A word is read whole, letters, digits and
* underscores, so `trueish` is one bad word, not `true` and a stray.
*   POSITIONS. The offset counts bytes; the column counts code points, each
* byte that is not a continuation byte one; a line ends at LF, CR, or CR LF.
* A byte-order mark at the text's start is passed over, as RFC 8259 allows,
* and counts no column.
*   ERRORS. The first one stops the reader: it is reported as a fatal
* diagnostic, since nothing after it can be read, and the state becomes
* failed for good. Where the text's end alone stops it - no value yet, or one
* cut short, even inside a word or a character's bytes - the error is empty
* or truncated, and flagged D_PARSE_DIAG_FLAG_INCOMPLETE.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/modules/parse/c/json/json.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.01
*                                                            revised: 2027.01.01
*******************************************************************************/
#include "../../../../../../inc/djinterp/modules/parse/c/json/json.h"  // corresponding header
// std
#include <string.h>  // memcpy, memset
// djinterp
#include "./json_internal.h"  // the states, the scanners json_tree.c shares


// defined below their first callers, beside the machine's other steps
/**
 * @brief Moves past a `\u` escape of the value given, pairing a high surrogate
 *        with the low one that follows it, and reporting one that stands alone.
 *
 * @param[in,out] _reader  the reader, at the backslash.
 * @param[in]     _value   the escape's value.
 * @param[in,out] _size    the string's decoded size so far, which the escape's
 *                         adds to.
 * @param[in,out] _flags   the string's flags so far, which an unpaired
 *                         surrogate's join.
 * @return D_PARSE_JSON_EVENT_NONE.
 */
static int
d_internal_json_escape_u(
    struct dj_parse_json_reader* _reader,
    uint32_t                     _value,
    uint32_t*                    _size,
    uint8_t*                     _flags
);

/**
 * @brief A step where a member's name must stand, or, first in an object, its
 *        end.
 *
 * @param[in,out] _reader  the reader, at the character.
 * @param[out]    _event   receives the name or the object's end, or the error;
 *                         may be NULL.
 * @param[in]     _c       the character.
 * @return D_PARSE_JSON_EVENT_NAME or D_PARSE_JSON_EVENT_OBJECT_END, or
 *         D_PARSE_JSON_EVENT_ERROR.
 */
static int
d_internal_json_step_name(
    struct dj_parse_json_reader* _reader,
    struct dj_parse_json_event*  _event,
    unsigned char                _c
);

/**
 * @brief A step after a value in a container: a comma, or the container's end.
 *
 * @param[in,out] _reader  the reader, at the character.
 * @param[out]    _event   receives the container's end, or the error; may be
 *                         NULL.
 * @param[in]     _c       the character.
 * @return D_PARSE_JSON_EVENT_NONE after a comma, the container's end, or
 *         D_PARSE_JSON_EVENT_ERROR.
 */
static int
d_internal_json_step_next(
    struct dj_parse_json_reader* _reader,
    struct dj_parse_json_event*  _event,
    unsigned char                _c
);


//==============================================================================
// 1.  THE TABLE
//==============================================================================

// each row names this table's module and stands at its constant's value
// D_INTERNAL_JSON_MODULE_d_internal_m
//   macro: 1 for the one module a JSON row may name, the table's own token for
// m.
#define D_INTERNAL_JSON_MODULE_d_internal_m  1
// D_INTERNAL_JSON_CODE_<name>
//   macro: the JSON code constant a row's name names, so that a
// row's number is held to its constant.
#define D_INTERNAL_JSON_CODE_empty              D_PARSE_JSON_DIAG_EMPTY
#define D_INTERNAL_JSON_CODE_truncated          D_PARSE_JSON_DIAG_TRUNCATED
#define D_INTERNAL_JSON_CODE_unexpected         D_PARSE_JSON_DIAG_UNEXPECTED
#define D_INTERNAL_JSON_CODE_trailing           D_PARSE_JSON_DIAG_TRAILING
#define D_INTERNAL_JSON_CODE_literal            D_PARSE_JSON_DIAG_LITERAL
#define D_INTERNAL_JSON_CODE_number             D_PARSE_JSON_DIAG_NUMBER
#define D_INTERNAL_JSON_CODE_escape             D_PARSE_JSON_DIAG_ESCAPE
#define D_INTERNAL_JSON_CODE_control            D_PARSE_JSON_DIAG_CONTROL
#define D_INTERNAL_JSON_CODE_utf8               D_PARSE_JSON_DIAG_UTF8
#define D_INTERNAL_JSON_CODE_surrogate          D_PARSE_JSON_DIAG_SURROGATE
#define D_INTERNAL_JSON_CODE_surrogate_refused  \
    D_PARSE_JSON_DIAG_SURROGATE_REFUSED
#define D_INTERNAL_JSON_CODE_too_deep           D_PARSE_JSON_DIAG_TOO_DEEP
#define D_INTERNAL_JSON_CODE_duplicate          D_PARSE_JSON_DIAG_DUPLICATE
#define D_INTERNAL_JSON_CODE_duplicate_refused  \
    D_PARSE_JSON_DIAG_DUPLICATE_REFUSED
#define D_INTERNAL_JSON_CODE_first_named        D_PARSE_JSON_DIAG_FIRST_NAMED
#define D_INTERNAL_JSON_CODE_too_large          D_PARSE_JSON_DIAG_TOO_LARGE
#define D_INTERNAL_JSON_CODE_storage            D_PARSE_JSON_DIAG_STORAGE

// D_INTERNAL_JSON_CODE_HOLDS
//   macro: a row's check: it names this table's module and stands at its
// constant's value.
#define D_INTERNAL_JSON_CODE_HOLDS(_module, _number, _name, _class,           \
                                   _grade, _template, _facts)                 \
    && (D_INTERNAL_JSON_MODULE_##_module)                                     \
    && ((_number) == (int)D_INTERNAL_JSON_CODE_##_name)
// D_INTERNAL_JSON_CODE_COUNT
//   macro: a row's part of the table's count: one.
#define D_INTERNAL_JSON_CODE_COUNT(_module, _number, _name, _class,           \
                                   _grade, _template, _facts)                 \
    + 1

D_STATIC_ASSERT( (1 D_PARSE_JSON_CODES(D_INTERNAL_JSON_CODE_HOLDS,
                                       d_internal_m)),
                 "each row writes m, numbered as its constant" );
D_STATIC_ASSERT( ( (0 D_PARSE_JSON_CODES(D_INTERNAL_JSON_CODE_COUNT,
                                         d_internal_m)) ==
                   ((int)D_PARSE_JSON_DIAG_STORAGE + 1) ),
                 "the code table has a row for each code" );

#if (D_INTERNAL_PARSE_DIAG_TEXT == 1)

// D_INTERNAL_JSON_PATTERN_ROW
//   macro: a row's template, as a case of the switch over its code.
#define D_INTERNAL_JSON_PATTERN_ROW(_module, _number, _name, _class, _grade,  \
                                    _template, _facts)                        \
    case (_number): return (_template);

/*
d_internal_json_pattern
  The template a code's row of parse.json's table gives, or NULL for a code
with no row.
*/
const char*
d_internal_json_pattern(
    uint16_t _code
)
{
    // each code's row gives its template
    switch (_code)
    {
        D_PARSE_JSON_CODES(D_INTERNAL_JSON_PATTERN_ROW,
                           d_internal_m)
        default:
            return NULL;
    }
}

#else

/*
d_internal_json_pattern
  With no text carried, no template is kept, so every code has none.
*/
const char*
d_internal_json_pattern(
    uint16_t _code
)
{
    // no text is carried, so no template is kept
    (void)_code;

    return NULL;
}

#endif  // D_INTERNAL_PARSE_DIAG_TEXT


//==============================================================================
// 2.  REPORTS
//==============================================================================

/*
d_internal_json_report
  Reports one diagnostic in the JSON domain, with up to one note after it,
and counts it on the reader. `_note_span` is used only with `_note_code`
not 0xFFFF.
*/
void
d_internal_json_report(
    struct dj_parse_json_reader*     _reader,
    int                              _severity,
    uint16_t                         _code,
    struct dj_parse_span             _span,
    const struct dj_parse_diag_fact* _facts,
    uint16_t                         _fact_count,
    uint16_t                         _note_code,
    struct dj_parse_span             _note_span
)
{
    struct dj_parse_diag_report reports[2] = {0};
    uint32_t                    count = 1u;

    // count what the reader reports, whatever the sink keeps
    if (_severity >= (int)D_PARSE_SEVERITY_ERROR)
    {
        _reader->errors += 1u;
    }
    else if (_severity == (int)D_PARSE_SEVERITY_WARNING)
    {
        _reader->warnings += 1u;
    }

    // nothing more to do without a sink
    if (_reader->sink == NULL)
    {
        return;
    }

    memset(reports,
           0,
           sizeof(reports));
    reports[0].severity   = (uint8_t)_severity;
    reports[0].domain     = (uint16_t)D_PARSE_DIAG_DOMAIN_JSON;
    reports[0].code       = _code;
    reports[0].span       = _span;
    reports[0].pattern    = d_internal_json_pattern(_code);
    reports[0].facts      = _facts;
    reports[0].fact_count = _fact_count;

    // the text's end alone causes these two, so more text may mend them
    if ( (_code == (uint16_t)D_PARSE_JSON_DIAG_EMPTY) ||
         (_code == (uint16_t)D_PARSE_JSON_DIAG_TRUNCATED) )
    {
        reports[0].flags = (uint8_t)D_PARSE_DIAG_FLAG_INCOMPLETE;
    }

    // a note shares the facts: each note this table has names what its
    // diagnostic does
    if (_note_code != 0xFFFFu)
    {
        reports[1]          = reports[0];
        reports[1].severity = (uint8_t)D_PARSE_SEVERITY_NOTE;
        reports[1].flags    = (uint8_t)D_PARSE_DIAG_FLAG_CONTINUATION;
        reports[1].code     = _note_code;
        reports[1].span     = _note_span;
        reports[1].pattern  = d_internal_json_pattern(_note_code);
        count = 2u;
    }

    (void)d_parse_diag_report(_reader->sink,
                              reports,
                              count);

    return;
}

/**
 * @brief The span of `_length` bytes from a position.
 *
 * @param[in] _reader  the reader, whose source names the span's text.
 * @param[in] _from    where the span begins.
 * @param[in] _length  its length, in bytes.
 * @return the span.
 */
static struct dj_parse_span
d_internal_json_span(
    const struct dj_parse_json_reader*  _reader,
    const struct dj_internal_json_mark* _from,
    uint32_t                            _length
)
{
    return d_parse_span_located(_reader->source->id,
                                _from->offset,
                                _length,
                                _from->line,
                                _from->column);
}

/**
 * @brief Reports an error that stops the reader, fills the event, and makes the
 *        reader failed for good.
 *
 * @param[in,out] _reader      the reader.
 * @param[out]    _event       receives the error; may be NULL.
 * @param[in]     _code        the error's D_PARSE_JSON_DIAG_* code.
 * @param[in]     _span        where it stands.
 * @param[in]     _facts       the facts its message names; may be NULL.
 * @param[in]     _fact_count  how many.
 * @return D_PARSE_JSON_EVENT_ERROR.
 */
static int
d_internal_json_fail(
    struct dj_parse_json_reader*     _reader,
    struct dj_parse_json_event*      _event,
    uint16_t                         _code,
    struct dj_parse_span             _span,
    const struct dj_parse_diag_fact* _facts,
    uint16_t                         _fact_count
)
{
    d_internal_json_report(_reader,
                           (int)D_PARSE_SEVERITY_FATAL,
                           _code,
                           _span,
                           _facts,
                           _fact_count,
                           0xFFFFu,
                           _span);
    _reader->state = (uint8_t)D_INTERNAL_JSON_FAILED;

    // a failure is an error event, and nothing else of the old event stays
    if (_event != NULL)
    {
        memset(_event,
               0,
               sizeof(*_event));
        _event->kind  = (uint8_t)D_PARSE_JSON_EVENT_ERROR;
        _event->depth = _reader->depth;
        _event->span  = _span;
    }

    return (int)D_PARSE_JSON_EVENT_ERROR;
}


//==============================================================================
// 3.  POSITIONS
//==============================================================================

/**
 * @brief The reader's position, for a span that begins there.
 *
 * @param[in] _reader  the reader.
 * @return its offset, line and column.
 */
static struct dj_internal_json_mark
d_internal_json_mark_at(
    const struct dj_parse_json_reader* _reader
)
{
    struct dj_internal_json_mark mark = {0};

    mark.offset = _reader->offset;
    mark.line   = _reader->line;
    mark.column = _reader->column;

    return mark;
}

/**
 * @brief The bytes left to read.
 *
 * @param[in] _reader  the reader.
 * @return the bytes from its position to the text's end.
 */
static uint32_t
d_internal_json_left(
    const struct dj_parse_json_reader* _reader
)
{
    return (uint32_t)_reader->source->length - _reader->offset;
}

/**
 * @brief The byte `_ahead` places on, which must be within the text.
 *
 * @param[in] _reader  the reader.
 * @param[in] _ahead   how many bytes past its position.
 * @return the byte, as an unsigned char.
 */
static unsigned char
d_internal_json_byte(
    const struct dj_parse_json_reader* _reader,
    uint32_t                           _ahead
)
{
    return (unsigned char)_reader->source->text[_reader->offset + _ahead];
}

/**
 * @brief Moves on `_bytes` bytes that hold no line break, counting a column for
 *        each that is not a UTF-8 continuation byte.
 *
 * @param[in,out] _reader  the reader, moved on.
 * @param[in]     _bytes   how many bytes.
 */
static void
d_internal_json_advance(
    struct dj_parse_json_reader* _reader,
    uint32_t                     _bytes
)
{
    // a column per character: count each byte that is not a continuation byte
    for (uint32_t i = 0u; i < _bytes; ++i)
    {
        // a lead or single byte starts a character
        if ((d_internal_json_byte(_reader,
                                  i) & 0xC0u) != 0x80u)
        {
            _reader->column += 1u;
        }
    }

    _reader->offset += _bytes;

    return;
}

/**
 * @brief Moves past JSON's whitespace - space, tab, LF and CR - counting lines.
 *
 * @param[in,out] _reader  the reader, moved past the whitespace.
 */
static void
d_internal_json_skip_space(
    struct dj_parse_json_reader* _reader
)
{
    // pass whitespace until the text ends or something else stands
    while (d_internal_json_left(_reader) > 0u)
    {
        const unsigned char c = d_internal_json_byte(_reader,
                                                     0u);

        // a space or a tab moves one column
        if ( (c == ' ') ||
             (c == '\t') )
        {
            _reader->offset += 1u;
            _reader->column += 1u;
        }
        else if ( (c == '\n') ||
                  (c == '\r') )
        {
            _reader->offset += 1u;

            // CR LF is one line break
            if ( (c == '\r')                           &&
                 (d_internal_json_left(_reader) > 0u)  &&
                 (d_internal_json_byte(_reader,
                                       0u) == '\n') )
            {
                _reader->offset += 1u;
            }

            _reader->line  += 1u;
            _reader->column = 1u;
        }
        else
        {
            break;
        }
    }

    return;
}


//==============================================================================
// 4.  WHAT STANDS OUT OF PLACE
//==============================================================================

/*
d_internal_json_hex4
  Writes a code point as at least four upper-case hexadecimal digits, and
NUL; returns the digits' count. `_out` holds at least 7 bytes.
*/
uint32_t
d_internal_json_hex4(
    uint32_t _code_point,
    char*    _out
)
{
    static const char digits[] = "0123456789ABCDEF";
    uint32_t          count    = 4u;

    // the digits a code point needs: four, or five or six past U+FFFF
    if (_code_point > 0xFFFFFu)
    {
        count = 6u;
    }
    else if (_code_point > 0xFFFFu)
    {
        count = 5u;
    }

    // the digits, most significant first
    for (uint32_t i = 0u; i < count; ++i)
    {
        _out[count - 1u - i] = digits[(_code_point >> (4u * i)) & 0xFu];
    }

    _out[count] = '\0';

    return count;
}

/**
 * @brief Reports the character at the reader's position where `_expected` must
 *        stand, with a word on the common slips: a comment, a single quote, a
 *        comma before a container's end, and space JSON does not have.
 *
 * @note Bytes that are not UTF-8 are reported as such.
 *
 * @param[in,out] _reader    the reader, at the character.
 * @param[out]    _event     receives the error; may be NULL.
 * @param[in]     _expected  what must stand there, as the message names it.
 * @param[in]     _why       a word of explanation the caller already has; NULL
 *                           to let the character choose one.
 * @return D_PARSE_JSON_EVENT_ERROR.
 */
static int
d_internal_json_unexpected(
    struct dj_parse_json_reader* _reader,
    struct dj_parse_json_event*  _event,
    const char*                  _expected,
    const char*                  _why
)
{
    const struct dj_internal_json_mark at = d_internal_json_mark_at(_reader);
    struct dj_parse_diag_fact          facts[3] = {0};
    char                               found[16] = {0};
    uint32_t                           code_point = 0u;
    const unsigned char                c = d_internal_json_byte(_reader,
                                                                0u);

    const uint32_t length =
        (uint32_t)d_source_utf8_decode(_reader->source->text + _reader->offset,
                                       d_internal_json_left(_reader),
                                       &code_point);

    // bytes that are no UTF-8 at all are reported as such
    if (length == 0u)
    {
        return d_internal_json_fail(_reader,
                                    _event,
                                    D_PARSE_JSON_DIAG_UTF8,
                                    d_internal_json_span(_reader,
                                                         &at,
                                                         1u),
                                    NULL,
                                    0u);
    }

    // name what stands there: a single quote, a printable character, or U+ and
    // its hex digits
    if (c == '\'')
    {
        memcpy(found,
               "a single quote",
               15u);
    }
    else if ( (code_point >= 0x21u) &&
              (code_point <= 0x7Eu) )
    {
        found[0] = '\'';
        found[1] = (char)c;
        found[2] = '\'';
        found[3] = '\0';
    }
    else
    {
        found[0] = 'U';
        found[1] = '+';
        (void)d_internal_json_hex4(code_point,
                                   found + 2);
    }

    // the caller gave no word of its own: offer one for the common slips
    if (_why == NULL)
    {
        // a comment, a single quote, or a space JSON does not have
        if (c == '/')
        {
            _why = "JSON has no comments";
        }
        else if (c == '\'')
        {
            _why = "JSON quotes a string with '\"'";
        }
        else if ( (code_point == 0x0Bu)  ||
                  (code_point == 0x0Cu)  ||
                  (code_point == 0xA0u)  ||
                  (code_point == 0xFEFFu) )
        {
            _why = "JSON's space is space, tab, line feed and carriage return";
        }
    }

    facts[0] = d_parse_diag_fact_text("found",
                                      found,
                                      (uint32_t)strlen(found));
    facts[1] = d_parse_diag_fact_text("expected",
                                      _expected,
                                      (uint32_t)strlen(_expected));
    facts[2] = (_why != NULL)
               ? d_parse_diag_fact_text("why",
                                        _why,
                                        (uint32_t)strlen(_why))
               : d_parse_diag_fact_none("why");

    return d_internal_json_fail(_reader,
                                _event,
                                D_PARSE_JSON_DIAG_UNEXPECTED,
                                d_internal_json_span(_reader,
                                                     &at,
                                                     length),
                                facts,
                                3u);
}

/**
 * @brief Reports the text's end inside a value, spanning from where that value
 *        began to the end.
 *
 * @param[in,out] _reader  the reader, at the text's end.
 * @param[out]    _event   receives the error; may be NULL.
 * @param[in]     _from    where the value began.
 * @param[in]     _inside  what the text ends inside, as the message names it.
 * @return D_PARSE_JSON_EVENT_ERROR.
 */
static int
d_internal_json_truncated(
    struct dj_parse_json_reader*        _reader,
    struct dj_parse_json_event*         _event,
    const struct dj_internal_json_mark* _from,
    const char*                         _inside
)
{
    const struct dj_parse_diag_fact fact =
        d_parse_diag_fact_text("inside",
                               _inside,
                               (uint32_t)strlen(_inside));

    return d_internal_json_fail(
               _reader,
               _event,
               D_PARSE_JSON_DIAG_TRUNCATED,
               d_internal_json_span(_reader,
                                    _from,
                                    (uint32_t)_reader->source->length -
                                        _from->offset),
               &fact,
               1u);
}


//==============================================================================
// 5.  SCANNERS
//==============================================================================

/**
 * @brief The length of the word at `_text`: letters, digits and underscores.
 *
 * @param[in] _text  the text.
 * @param[in] _size  the bytes it holds.
 * @return how many of them the word takes; 0 for none.
 */
static uint32_t
d_internal_json_scan_word(
    const char* _text,
    uint32_t    _size
)
{
    uint32_t n = 0u;

    // the run of letters, digits and underscores a word is read as
    while (n < _size)
    {
        const unsigned char c = (unsigned char)_text[n];

        // a byte outside the run ends it
        if ( !( ( (c >= 'a') &&
                  (c <= 'z') )  ||
                ( (c >= 'A') &&
                  (c <= 'Z') )  ||
                ( (c >= '0') &&
                  (c <= '9') )  ||
                (c == '_') ) )
        {
            break;
        }

        n += 1u;
    }

    return n;
}

/**
 * @brief What the text ends inside where the `_length` letters at `_text` run
 *        to its end and begin one of JSON's three words, or NULL.
 *
 * @param[in] _text    the letters.
 * @param[in] _length  how many.
 * @param[in] _left    the bytes from `_text` to the text's end.
 * @return a phrase naming the word cut short, or NULL when they begin none or
 *         do not reach the text's end.
 */
static const char*
d_internal_json_word_cut(
    const char* _text,
    uint32_t    _length,
    uint32_t    _left
)
{
    // only letters that run to the text's end can be a word cut short
    if ( (_length == 0u) ||
         (_length != _left) )
    {
        return NULL;
    }

    // a prefix of true
    if ( (_length < 4u) &&
         (memcmp(_text,
                 "true",
                 _length) == 0) )
    {
        return "the word true";
    }

    // a prefix of false
    if ( (_length < 5u) &&
         (memcmp(_text,
                 "false",
                 _length) == 0) )
    {
        return "the word false";
    }

    // a prefix of null
    if ( (_length < 4u) &&
         (memcmp(_text,
                 "null",
                 _length) == 0) )
    {
        return "the word null";
    }

    return NULL;
}

/**
 * @brief Whether the `_left` bytes at `_text`, which run to the text's end,
 *        begin a UTF-8 sequence the end cuts short: a lead byte and fewer
 *        continuation bytes than it needs, each in the range Table 3-7 gives
 *        it.
 *
 * @param[in] _text  the bytes.
 * @param[in] _left  how many.
 * @return true when the text's end cuts a sequence short, false otherwise.
 */
static bool
d_internal_json_utf8_cut(
    const unsigned char* _text,
    uint32_t             _left
)
{
    const unsigned char lead = _text[0];
    uint32_t            need = 4u;
    unsigned char       low  = 0x80u;
    unsigned char       high = 0xBFu;

    // a byte that cannot lead a sequence cuts nothing short
    if ( (lead < 0xC2u) ||
         (lead > 0xF4u) )
    {
        return false;
    }

    // the bytes the lead says its sequence holds
    if (lead < 0xE0u)
    {
        need = 2u;
    }
    else if (lead < 0xF0u)
    {
        need = 3u;
    }

    // the second byte's range narrows after four leads
    low  = (lead == 0xE0u) ? 0xA0u : (lead == 0xF0u) ? 0x90u : low;
    high = (lead == 0xEDu) ? 0x9Fu : (lead == 0xF4u) ? 0x8Fu : high;

    // each continuation byte there is must lie in its range
    for (uint32_t i = 1u; i < _left; i++)
    {
        // a byte out of range is no cut sequence, just a bad one
        if ( (_text[i] < low) ||
             (_text[i] > high) )
        {
            return false;
        }

        low  = 0x80u;
        high = 0xBFu;
    }

    return (_left < need);
}

/**
 * @brief Reads true, false or null, or reports the word that stands there.
 *
 * @param[in,out] _reader  the reader, at the word's first letter.
 * @param[out]    _event   receives the value, or the error; may be NULL.
 * @return D_PARSE_JSON_EVENT_TRUE, _FALSE or _NULL, or
 *         D_PARSE_JSON_EVENT_ERROR.
 */
static int
d_internal_json_word(
    struct dj_parse_json_reader* _reader,
    struct dj_parse_json_event*  _event
)
{
    const struct dj_internal_json_mark at     =
        d_internal_json_mark_at(_reader);
    const char* const                  text   =
        _reader->source->text + _reader->offset;
    const uint32_t                     length =
        d_internal_json_scan_word(text,
                                  d_internal_json_left(_reader));
    int                                kind   = (int)D_PARSE_JSON_EVENT_NONE;

    // one of JSON's three words, or a word it does not have
    if ( (length == 4u) &&
         (memcmp(text,
                 "true",
                 4u) == 0) )
    {
        kind = (int)D_PARSE_JSON_EVENT_TRUE;
    }
    else if ( (length == 5u) &&
              (memcmp(text,
                      "false",
                      5u) == 0) )
    {
        kind = (int)D_PARSE_JSON_EVENT_FALSE;
    }
    else if ( (length == 4u) &&
              (memcmp(text,
                      "null",
                      4u) == 0) )
    {
        kind = (int)D_PARSE_JSON_EVENT_NULL;
    }
    else
    {
        // a quotation's most bytes in a message
        const struct dj_parse_diag_fact fact =
            d_parse_diag_fact_text("word",
                                   text,
                                   (length > 32u) ? 32u : length);
        const char* const cut =
            d_internal_json_word_cut(text,
                                     length,
                                     d_internal_json_left(_reader));

        // a word the text's end cuts short is a truncation, not a bad word
        if (cut != NULL)
        {
            return d_internal_json_truncated(_reader,
                                             _event,
                                             &at,
                                             cut);
        }

        return d_internal_json_fail(_reader,
                                    _event,
                                    D_PARSE_JSON_DIAG_LITERAL,
                                    d_internal_json_span(_reader,
                                                         &at,
                                                         length),
                                    &fact,
                                    1u);
    }

    d_internal_json_advance(_reader,
                            length);

    // the event, where the caller wants one
    if (_event != NULL)
    {
        _event->kind = (uint8_t)kind;
        _event->span = d_internal_json_span(_reader,
                                            &at,
                                            length);
    }

    return kind;
}

/**
 * @brief The count of decimal digits at `_text`.
 *
 * @param[in] _text  the text.
 * @param[in] _size  the bytes it holds.
 * @return how many digits begin it.
 */
static uint32_t
d_internal_json_digits(
    const char* _text,
    uint32_t    _size
)
{
    uint32_t n = 0u;

    // the run of decimal digits
    while ( (n < _size)        &&
            (_text[n] >= '0')  &&
            (_text[n] <= '9') )
    {
        n += 1u;
    }

    return n;
}

/*
d_internal_json_scan_number
  Checks the number at `_text` against RFC 8259's grammar. Fills `_out`:
its length, its flags, and where it breaks the grammar, a reason and the
offset it breaks at; `at_end` says the break is the text's end.
*/
void
d_internal_json_scan_number(
    const char*                          _text,
    uint32_t                             _size,
    struct dj_internal_json_number_scan* _out
)
{
    uint32_t n = 0u;

    memset(_out,
           0,
           sizeof(*_out));

    // an optional minus sign
    if ( (n < _size) &&
         (_text[n] == '-') )
    {
        _out->flags |= (uint8_t)D_PARSE_JSON_FLAG_NEGATIVE;
        n += 1u;
    }

    uint32_t d = d_internal_json_digits(_text + n,
                                        _size - n);

    // a number needs a digit first
    if (d == 0u)
    {
        _out->reason = (n < _size)
                       ? ( (_text[n] == '.')
                           ? "needs a digit before its '.'"
                           : "needs a digit after its '-'" )
                       : "needs a digit after its '-'";
        _out->at_end = (n >= _size) ? 1u : 0u;
        _out->stop   = n;

        return;
    }

    // no leading zero before other digits
    if ( (_text[n] == '0') &&
         (d > 1u) )
    {
        _out->reason = "may not begin with 0 and another digit";
        _out->stop   = n + 1u;

        return;
    }

    n += d;

    // an optional fraction
    if ( (n < _size) &&
         (_text[n] == '.') )
    {
        _out->flags |= (uint8_t)D_PARSE_JSON_FLAG_FRACTION;
        n += 1u;
        d  = d_internal_json_digits(_text + n,
                                    _size - n);

        // a fraction needs a digit after its '.'
        if (d == 0u)
        {
            _out->reason = "needs a digit after its '.'";
            _out->at_end = (n >= _size) ? 1u : 0u;
            _out->stop   = n;

            return;
        }

        n += d;
    }

    // an optional exponent
    if ( (n < _size) &&
         ( (_text[n] == 'e') ||
           (_text[n] == 'E') ) )
    {
        _out->flags |= (uint8_t)D_PARSE_JSON_FLAG_EXPONENT;
        n += 1u;

        // its optional sign
        if ( (n < _size) &&
             ( (_text[n] == '+') ||
               (_text[n] == '-') ) )
        {
            n += 1u;
        }

        d = d_internal_json_digits(_text + n,
                                   _size - n);

        // an exponent needs a digit
        if (d == 0u)
        {
            _out->reason = "needs a digit in its exponent";
            _out->at_end = (n >= _size) ? 1u : 0u;
            _out->stop   = n;

            return;
        }

        n += d;
    }

    _out->length = n;

    return;
}

/**
 * @brief Reads a number, or reports how it breaks the grammar.
 *
 * @param[in,out] _reader  the reader, at the number's first character.
 * @param[out]    _event   receives the number, or the error; may be NULL.
 * @return D_PARSE_JSON_EVENT_NUMBER, or D_PARSE_JSON_EVENT_ERROR.
 */
static int
d_internal_json_number(
    struct dj_parse_json_reader* _reader,
    struct dj_parse_json_event*  _event
)
{
    const struct dj_internal_json_mark  at   = d_internal_json_mark_at(_reader);
    const char* const                   text =
        _reader->source->text + _reader->offset;
    struct dj_internal_json_number_scan scan = {0};

    d_internal_json_scan_number(text,
                                d_internal_json_left(_reader),
                                &scan);

    // the scan stopped at a fault
    if (scan.reason != NULL)
    {
        // at the text's end, the number is cut short rather than malformed
        if (scan.at_end != 0u)
        {
            return d_internal_json_truncated(_reader,
                                             _event,
                                             &at,
                                             "a number");
        }

        struct dj_parse_diag_fact fact =
            d_parse_diag_fact_text("reason",
                                   scan.reason,
                                   (uint32_t)strlen(scan.reason));

        return d_internal_json_fail(_reader,
                                    _event,
                                    D_PARSE_JSON_DIAG_NUMBER,
                                    d_internal_json_span(_reader,
                                                         &at,
                                                         scan.stop + 1u),
                                    &fact,
                                    1u);
    }

    d_internal_json_advance(_reader,
                            scan.length);

    // the event, where the caller wants one
    if (_event != NULL)
    {
        _event->kind  = (uint8_t)D_PARSE_JSON_EVENT_NUMBER;
        _event->flags = scan.flags;
        _event->span  = d_internal_json_span(_reader,
                                             &at,
                                             scan.length);
        _event->text  = text;
        _event->size  = scan.length;
    }

    return (int)D_PARSE_JSON_EVENT_NUMBER;
}

/**
 * @brief A hexadecimal digit's value, or -1.
 *
 * @param[in] _c  the character.
 * @return its value, 0 to 15, or -1 when it is not a hexadecimal digit.
 */
static int
d_internal_json_hex_value(
    char _c
)
{
    // a decimal digit
    if ( (_c >= '0') &&
         (_c <= '9') )
    {
        return _c - '0';
    }

    // a lowercase hex digit
    if ( (_c >= 'a') &&
         (_c <= 'f') )
    {
        return _c - 'a' + 10;
    }

    // an uppercase hex digit
    if ( (_c >= 'A') &&
         (_c <= 'F') )
    {
        return _c - 'A' + 10;
    }

    return -1;
}

/*
d_internal_json_u4
  The value of the four hexadecimal digits after `\u` at `_text`, which holds
`_size` bytes from the backslash: -1 where a digit is not one, -2 where the
text ends first.
*/
long
d_internal_json_u4(
    const char* _text,
    uint32_t    _size
)
{
    long value = 0;

    // the four digits after `\u`
    for (uint32_t i = 2u; i < 6u; ++i)
    {
        // the text ends inside the escape
        if (i >= _size)
        {
            return -2;
        }

        const int digit = d_internal_json_hex_value(_text[i]);

        // a byte that is not a hex digit
        if (digit < 0)
        {
            return -1;
        }

        value = (value * 16) + digit;
    }

    return value;
}

/*
d_internal_json_utf8_size
  The bytes UTF-8 takes for a code point.
*/
uint32_t
d_internal_json_utf8_size(
    uint32_t _code_point
)
{
    // one byte below U+0080
    if (_code_point < 0x80u)
    {
        return 1u;
    }

    // two below U+0800
    if (_code_point < 0x800u)
    {
        return 2u;
    }

    return (_code_point < 0x10000u) ? 3u : 4u;
}

/**
 * @brief Reports an unpaired surrogate escape: a warning, or an error under
 *        I-JSON.
 *
 * @param[in,out] _reader  the reader, whose sink is told.
 * @param[in]     _offset  the escape's offset.
 * @param[in]     _column  its column.
 */
static void
d_internal_json_surrogate(
    struct dj_parse_json_reader* _reader,
    uint32_t                     _offset,
    uint32_t                     _column
)
{
    const struct dj_parse_diag_fact fact =
        d_parse_diag_fact_text("escape",
                               _reader->source->text + _offset,
                               6u);
    const bool refused = ((_reader->options & D_PARSE_JSON_OPT_IJSON) != 0u);

    d_internal_json_report(
        _reader,
        refused ? (int)D_PARSE_SEVERITY_ERROR
                : (int)D_PARSE_SEVERITY_WARNING,
        refused ? (uint16_t)D_PARSE_JSON_DIAG_SURROGATE_REFUSED
                : (uint16_t)D_PARSE_JSON_DIAG_SURROGATE,
        d_parse_span_located(_reader->source->id,
                             _offset,
                             6u,
                             _reader->line,
                             _column),
        &fact,
        1u,
        0xFFFFu,
        d_parse_span_unknown());

    return;
}

/**
 * @brief Reports an escape that names no character: a backslash before
 *        anything but a JSON escape's letter.
 *
 * @param[in,out] _reader  the reader, at the backslash.
 * @param[out]    _event   receives the error.
 * @param[in]     _at      where the backslash stands.
 * @param[in]     _text    the text from the backslash.
 * @param[in]     _left    the bytes left from the backslash.
 * @return the error it reported.
 */
static int
d_internal_json_bad_escape(
    struct dj_parse_json_reader*        _reader,
    struct dj_parse_json_event*         _event,
    const struct dj_internal_json_mark* _at,
    const char*                         _text,
    uint32_t                            _left
)
{
    uint32_t       code_point = 0u;
    const uint32_t length     = (uint32_t)d_source_utf8_decode(_text + 1,
                                                               _left - 1u,
                                                               &code_point);

    // the byte after the backslash is no character of UTF-8
    if (length == 0u)
    {
        struct dj_internal_json_mark next = *_at;

        next.offset += 1u;
        next.column += 1u;

        return d_internal_json_fail(_reader,
                                    _event,
                                    D_PARSE_JSON_DIAG_UTF8,
                                    d_internal_json_span(_reader,
                                                         &next,
                                                         1u),
                                    NULL,
                                    0u);
    }

    const struct dj_parse_diag_fact fact = d_parse_diag_fact_text("escape",
                                                                  _text,
                                                                  1u + length);

    return d_internal_json_fail(_reader,
                                _event,
                                D_PARSE_JSON_DIAG_ESCAPE,
                                d_internal_json_span(_reader,
                                                     _at,
                                                     fact.size),
                                &fact,
                                1u);
}

/**
 * @brief Reports a `\u` escape whose four digits are not all hexadecimal.
 *
 * @param[in,out] _reader  the reader, at the backslash.
 * @param[out]    _event   receives the error.
 * @param[in]     _at      where the backslash stands.
 * @param[in]     _text    the text from the backslash.
 * @param[in]     _left    the bytes left from the backslash.
 * @return the error it reported.
 *
 * The escape is quoted to the byte that is no digit, whole where that byte
 * begins a character of UTF-8.
 */
static int
d_internal_json_bad_hex(
    struct dj_parse_json_reader*        _reader,
    struct dj_parse_json_event*         _event,
    const struct dj_internal_json_mark* _at,
    const char*                         _text,
    uint32_t                            _left
)
{
    uint32_t shown = 2u;

    // the digits there are
    while ( (shown < 6u) &&
            (d_internal_json_hex_value(_text[shown]) >= 0) )
    {
        shown += 1u;
    }

    uint32_t       code_point = 0u;
    const uint32_t n          = (uint32_t)d_source_utf8_decode(_text + shown,
                                                               _left - shown,
                                                               &code_point);

    shown += (n > 0u) ? n : 1u;

    const struct dj_parse_diag_fact fact = d_parse_diag_fact_text("escape",
                                                                  _text,
                                                                  shown);

    return d_internal_json_fail(_reader,
                                _event,
                                D_PARSE_JSON_DIAG_ESCAPE,
                                d_internal_json_span(_reader,
                                                     _at,
                                                     shown),
                                &fact,
                                1u);
}

/**
 * @brief Checks the escape at the reader's position, which is a backslash, and
 *        moves past it.
 *
 * @param[in,out] _reader  the reader, at the backslash.
 * @param[out]    _event   receives the error; may be NULL.
 * @param[in]     _string  where the string began, for an error that it ends
 *                         inside.
 * @param[in,out] _size    the string's decoded size so far, which the escape's
 *                         adds to.
 * @param[in,out] _flags   the string's flags so far, which the escape's join.
 * @return D_PARSE_JSON_EVENT_NONE, or D_PARSE_JSON_EVENT_ERROR when it reported
 *         one.
 */
static int
d_internal_json_escape(
    struct dj_parse_json_reader*        _reader,
    struct dj_parse_json_event*         _event,
    const struct dj_internal_json_mark* _string,
    uint32_t*                           _size,
    uint8_t*                            _flags
)
{
    const struct dj_internal_json_mark at   = d_internal_json_mark_at(_reader);
    const char* const                  text =
        _reader->source->text + _reader->offset;
    const uint32_t                     left = d_internal_json_left(_reader);

    // a backslash at the end of the text
    if (left < 2u)
    {
        return d_internal_json_truncated(_reader,
                                         _event,
                                         _string,
                                         "a string");
    }

    *_flags |= (uint8_t)D_PARSE_JSON_FLAG_ESCAPED;

    // one of the single-letter escapes; strchr finds the NUL too, which is
    // no escape
    if ( (strchr("\"\\/bfnrt",
                 text[1]) != NULL) &&
         (text[1] != '\0') )
    {
        *_size += 1u;
        d_internal_json_advance(_reader,
                                2u);

        return (int)D_PARSE_JSON_EVENT_NONE;
    }

    // a letter no escape has
    if (text[1] != 'u')
    {
        return d_internal_json_bad_escape(_reader,
                                          _event,
                                          &at,
                                          text,
                                          left);
    }

    const long value = d_internal_json_u4(text,
                                          left);

    // the text ends inside the four digits
    if (value == -2)
    {
        return d_internal_json_truncated(_reader,
                                         _event,
                                         _string,
                                         "a string");
    }

    // a digit that is no hexadecimal one
    if (value == -1)
    {
        return d_internal_json_bad_hex(_reader,
                                       _event,
                                       &at,
                                       text,
                                       left);
    }

    return d_internal_json_escape_u(_reader,
                                    (uint32_t)value,
                                    _size,
                                    _flags);
}

/*
d_internal_json_escape_u
  The value is the escape's; the four hex digits were checked by the caller. A
high surrogate pairs only with a `\u` escape of a low one right after it, which
then counts in the four bytes a pair decodes to; anything else leaves it
unpaired, reported, and decoded as U+FFFD.
*/
static int
d_internal_json_escape_u(
    struct dj_parse_json_reader* _reader,
    uint32_t                     _value,
    uint32_t*                    _size,
    uint8_t*                     _flags
)
{
    const char* const text = _reader->source->text + _reader->offset;
    const uint32_t    left = d_internal_json_left(_reader);

    // a high surrogate followed by another `\u` escape may begin a pair
    if ( (_value >= 0xD800u)  &&
         (_value <= 0xDBFFu)  &&
         (left >= 12u)        &&
         (text[6] == '\\')    &&
         (text[7] == 'u') )
    {
        const long low = d_internal_json_u4(text + 6,
                                            left - 6u);

        // with a low surrogate after it, the pair decodes to four bytes
        if ( (low >= 0xDC00) &&
             (low <= 0xDFFF) )
        {
            *_size += 4u;
            d_internal_json_advance(_reader,
                                    12u);

            return (int)D_PARSE_JSON_EVENT_NONE;
        }
    }

    // a surrogate alone is reported and decodes as U+FFFD
    if ( (_value >= 0xD800u) &&
         (_value <= 0xDFFFu) )
    {
        d_internal_json_surrogate(_reader,
                                  _reader->offset,
                                  _reader->column);
        *_flags |= (uint8_t)D_PARSE_JSON_FLAG_REPLACED;
        *_size  += 3u;  // U+FFFD
    }
    else
    {
        *_size += d_internal_json_utf8_size(_value);
    }

    d_internal_json_advance(_reader,
                            6u);

    return (int)D_PARSE_JSON_EVENT_NONE;
}

/**
 * @brief Reports a control character standing unescaped in a string.
 *
 * @param[in,out] _reader  the reader, at the character.
 * @param[out]    _event   receives the error; may be NULL.
 * @param[in]     _c       the character.
 * @return D_PARSE_JSON_EVENT_ERROR.
 */
static int
d_internal_json_control(
    struct dj_parse_json_reader* _reader,
    struct dj_parse_json_event*  _event,
    unsigned char                _c
)
{
    const struct dj_internal_json_mark at = d_internal_json_mark_at(_reader);
    char                               code[8] = {0};

    (void)d_internal_json_hex4((uint32_t)_c,
                               code);
    struct dj_parse_diag_fact fact = d_parse_diag_fact_text("code",
                                                            code,
                                                            4u);

    return d_internal_json_fail(_reader,
                                _event,
                                D_PARSE_JSON_DIAG_CONTROL,
                                d_internal_json_span(_reader,
                                                     &at,
                                                     1u),
                                &fact,
                                1u);
}

/**
 * @brief Checks a string's bytes from after its opening quote to its closing
 *        one, and moves past the closing quote.
 *
 * @param[in,out] _reader  the reader, after the opening quote.
 * @param[out]    _event   receives the error; may be NULL.
 * @param[in]     _string  where the string began.
 * @param[out]    _size    receives its decoded size.
 * @param[out]    _flags   receives its flags.
 * @return D_PARSE_JSON_EVENT_NONE, or D_PARSE_JSON_EVENT_ERROR when it reported
 *         one.
 */
static int
d_internal_json_string_body(
    struct dj_parse_json_reader*        _reader,
    struct dj_parse_json_event*         _event,
    const struct dj_internal_json_mark* _string,
    uint32_t*                           _size,
    uint8_t*                            _flags
)
{
    // read the string's characters until its closing quote
    for (;;)
    {
        // the text ends inside the string
        if (d_internal_json_left(_reader) == 0u)
        {
            return d_internal_json_truncated(_reader,
                                             _event,
                                             _string,
                                             "a string");
        }

        const unsigned char c = d_internal_json_byte(_reader,
                                                     0u);

        // the closing quote ends the string
        if (c == '"')
        {
            d_internal_json_advance(_reader,
                                    1u);

            return (int)D_PARSE_JSON_EVENT_NONE;
        }

        // an escape: its own rules
        if (c == '\\')
        {
            const int r = d_internal_json_escape(_reader,
                                                 _event,
                                                 _string,
                                                 _size,
                                                 _flags);

            // a bad escape ends the string
            if (r != (int)D_PARSE_JSON_EVENT_NONE)
            {
                return r;
            }
        }
        else if (c < 0x20u)
        {
            return d_internal_json_control(_reader,
                                           _event,
                                           c);
        }
        else if (c < 0x80u)
        {
            *_size += 1u;
            d_internal_json_advance(_reader,
                                    1u);
        }
        else
        {
            uint32_t       code_point = 0u;
            const uint32_t n = (uint32_t)d_source_utf8_decode(
                                   _reader->source->text + _reader->offset,
                                   d_internal_json_left(_reader),
                                   &code_point);

            // bytes that are not UTF-8
            if (n == 0u)
            {
                const struct dj_internal_json_mark at =
                    d_internal_json_mark_at(_reader);

                // a sequence the text's end cuts short is a truncation
                if (d_internal_json_utf8_cut(
                        (const unsigned char*)_reader->source->text +
                            _reader->offset,
                        d_internal_json_left(_reader)))
                {
                    return d_internal_json_truncated(_reader,
                                                     _event,
                                                     _string,
                                                     "a string");
                }

                return d_internal_json_fail(_reader,
                                            _event,
                                            D_PARSE_JSON_DIAG_UTF8,
                                            d_internal_json_span(_reader,
                                                                 &at,
                                                                 1u),
                                            NULL,
                                            0u);
            }

            *_size += n;
            d_internal_json_advance(_reader,
                                    n);
        }
    }
}

/**
 * @brief Reads a string or a name, decoding it into the scratch where it has an
 *        escape and the scratch can hold it.
 *
 * @param[in,out] _reader  the reader, at the opening quote.
 * @param[out]    _event   receives the string or the name, or the error; may be
 *                         NULL.
 * @param[in]     _kind    D_PARSE_JSON_EVENT_STRING or D_PARSE_JSON_EVENT_NAME.
 * @return `_kind`, or D_PARSE_JSON_EVENT_ERROR.
 */
static int
d_internal_json_string(
    struct dj_parse_json_reader* _reader,
    struct dj_parse_json_event*  _event,
    int                          _kind
)
{
    const struct dj_internal_json_mark at    = d_internal_json_mark_at(_reader);
    uint32_t                           size  = 0u;
    uint8_t                            flags = 0u;

    d_internal_json_advance(_reader,
                            1u);
    const int r = d_internal_json_string_body(_reader,
                                              _event,
                                              &at,
                                              &size,
                                              &flags);

    // the string's body failed
    if (r != (int)D_PARSE_JSON_EVENT_NONE)
    {
        return r;
    }

    // the event, where the caller wants one
    if (_event != NULL)
    {
        const char* const raw = _reader->source->text + at.offset + 1u;
        const uint32_t    raw_size = _reader->offset - at.offset - 2u;

        _event->kind  = (uint8_t)_kind;
        _event->flags = flags;
        _event->span  = d_internal_json_span(_reader,
                                             &at,
                                             _reader->offset - at.offset);
        _event->size  = size;
        _event->text  = NULL;

        // text with no escapes is given as it stands in the source
        if ((flags & D_PARSE_JSON_FLAG_ESCAPED) == 0u)
        {
            _event->text = raw;
        }
        else if ( (_reader->scratch != NULL) &&
                  (_reader->scratch_capacity >= size) )
        {
            (void)d_parse_json_string_decode(raw,
                                             raw_size,
                                             _reader->scratch,
                                             _reader->scratch_capacity);
            _event->text = _reader->scratch;
        }
    }

    return _kind;
}


//==============================================================================
// 6.  THE MACHINE
//==============================================================================

/**
 * @brief Whether the innermost container open is an object.
 *
 * @param[in] _reader  the reader.
 * @return true when it is an object, false when an array.
 */
static bool
d_internal_json_in_object(
    const struct dj_parse_json_reader* _reader
)
{
    const uint32_t level = _reader->depth - 1u;

    return ((_reader->nest[level / 8u] >> (level % 8u)) & 1u) != 0u;
}

/**
 * @brief The state after a value at the reader's depth.
 *
 * @param[in,out] _reader  the reader, whose state is set.
 */
static void
d_internal_json_after_value(
    struct dj_parse_json_reader* _reader
)
{
    // the top-level value is done
    if (_reader->depth == 0u)
    {
        _reader->state = (uint8_t)D_INTERNAL_JSON_AFTER_TOP;
    }
    else
    {
        _reader->state = d_internal_json_in_object(_reader)
                         ? (uint8_t)D_INTERNAL_JSON_OBJECT_NEXT
                         : (uint8_t)D_INTERNAL_JSON_ARRAY_NEXT;
    }

    return;
}

/**
 * @brief Opens an object or an array at the reader's position, which is its
 *        bracket, or reports that the text nests too deep.
 *
 * @param[in,out] _reader  the reader, at the bracket.
 * @param[out]    _event   receives the container's beginning, or the error; may
 *                         be NULL.
 * @param[in]     _object  true for an object, false for an array.
 * @return D_PARSE_JSON_EVENT_OBJECT_BEGIN or _ARRAY_BEGIN, or
 *         D_PARSE_JSON_EVENT_ERROR.
 */
static int
d_internal_json_open(
    struct dj_parse_json_reader* _reader,
    struct dj_parse_json_event*  _event,
    bool                         _object
)
{
    const struct dj_internal_json_mark at    = d_internal_json_mark_at(_reader);
    const uint32_t                     level = _reader->depth;

    // a container past the depth limit is refused
    if (level >= _reader->depth_max)
    {
        const struct dj_parse_diag_fact fact =
            d_parse_diag_fact_unsigned("limit",
                                       (unsigned long)_reader->depth_max);

        return d_internal_json_fail(_reader,
                                    _event,
                                    D_PARSE_JSON_DIAG_TOO_DEEP,
                                    d_internal_json_span(_reader,
                                                         &at,
                                                         1u),
                                    &fact,
                                    1u);
    }

    // note whether this level is an object or an array
    if (_object)
    {
        _reader->nest[level / 8u] |= (uint8_t)(1u << (level % 8u));
    }
    else
    {
        _reader->nest[level / 8u] &= (uint8_t)~(1u << (level % 8u));
    }

    d_internal_json_advance(_reader,
                            1u);
    _reader->depth += 1u;
    _reader->state  = _object ? (uint8_t)D_INTERNAL_JSON_OBJECT_FIRST
                              : (uint8_t)D_INTERNAL_JSON_ARRAY_FIRST;

    // the event, where the caller wants one
    if (_event != NULL)
    {
        _event->kind  = _object ? (uint8_t)D_PARSE_JSON_EVENT_OBJECT_BEGIN
                                : (uint8_t)D_PARSE_JSON_EVENT_ARRAY_BEGIN;
        _event->depth = level;
        _event->span  = d_internal_json_span(_reader,
                                             &at,
                                             1u);
    }

    return _object ? (int)D_PARSE_JSON_EVENT_OBJECT_BEGIN
                   : (int)D_PARSE_JSON_EVENT_ARRAY_BEGIN;
}

/**
 * @brief Closes the innermost container at its bracket.
 *
 * @param[in,out] _reader  the reader, at the bracket.
 * @param[out]    _event   receives the container's end; may be NULL.
 * @return D_PARSE_JSON_EVENT_OBJECT_END or D_PARSE_JSON_EVENT_ARRAY_END.
 */
static int
d_internal_json_close(
    struct dj_parse_json_reader* _reader,
    struct dj_parse_json_event*  _event
)
{
    const struct dj_internal_json_mark at = d_internal_json_mark_at(_reader);
    const bool object = d_internal_json_in_object(_reader);

    d_internal_json_advance(_reader,
                            1u);
    _reader->depth -= 1u;
    d_internal_json_after_value(_reader);

    // the event, where the caller wants one
    if (_event != NULL)
    {
        _event->kind  = object ? (uint8_t)D_PARSE_JSON_EVENT_OBJECT_END
                               : (uint8_t)D_PARSE_JSON_EVENT_ARRAY_END;
        _event->depth = _reader->depth;
        _event->span  = d_internal_json_span(_reader,
                                             &at,
                                             1u);
    }

    return object ? (int)D_PARSE_JSON_EVENT_OBJECT_END
                  : (int)D_PARSE_JSON_EVENT_ARRAY_END;
}

/**
 * @brief Reads the value that begins at the reader's position.
 *
 * @param[in,out] _reader  the reader, at the value's first character.
 * @param[out]    _event   receives the value, or the error; may be NULL.
 * @return the value's event kind, or D_PARSE_JSON_EVENT_ERROR.
 */
static int
d_internal_json_value(
    struct dj_parse_json_reader* _reader,
    struct dj_parse_json_event*  _event
)
{
    const unsigned char c    = d_internal_json_byte(_reader,
                                                    0u);
    int                 kind = 0;

    // an object or an array opens a level
    if ( (c == '{') ||
         (c == '[') )
    {
        return d_internal_json_open(_reader,
                                    _event,
                                    (c == '{'));
    }

    // a string, a number, a word, or something no value begins with
    if (c == '"')
    {
        kind = d_internal_json_string(_reader,
                                      _event,
                                      (int)D_PARSE_JSON_EVENT_STRING);
    }
    else if ( (c == '-')      ||
              ( (c >= '0') &&
                (c <= '9') )  ||
              (c == '.') )
    {
        kind = d_internal_json_number(_reader,
                                      _event);
    }
    else if ( ( (c >= 'a') &&
                (c <= 'z') ) ||
              ( (c >= 'A') &&
                (c <= 'Z') ) )
    {
        kind = d_internal_json_word(_reader,
                                    _event);
    }
    else if (c == '+')
    {
        const struct dj_internal_json_mark at   =
            d_internal_json_mark_at(_reader);
        const struct dj_parse_diag_fact    fact =
            d_parse_diag_fact_text("reason",
                                   "may not begin with '+'",
                                   22u);

        return d_internal_json_fail(_reader,
                                    _event,
                                    D_PARSE_JSON_DIAG_NUMBER,
                                    d_internal_json_span(_reader,
                                                         &at,
                                                         1u),
                                    &fact,
                                    1u);
    }
    else
    {
        return d_internal_json_unexpected(_reader,
                                          _event,
                                          "a value",
                                          NULL);
    }

    // a value read moves the machine past it
    if (kind != (int)D_PARSE_JSON_EVENT_ERROR)
    {
        // the event's depth, where the caller wants one
        if (_event != NULL)
        {
            _event->depth = _reader->depth;
        }

        d_internal_json_after_value(_reader);
    }

    return kind;
}

/**
 * @brief What the end of the text means in the reader's state: the end of a
 *        JSON text after its value, no value before it, or a value cut short.
 *
 * @param[in,out] _reader  the reader, at the text's end.
 * @param[out]    _event   receives the end, or the error; may be NULL.
 * @return D_PARSE_JSON_EVENT_END, or D_PARSE_JSON_EVENT_ERROR.
 */
static int
d_internal_json_at_end(
    struct dj_parse_json_reader* _reader,
    struct dj_parse_json_event*  _event
)
{
    const struct dj_internal_json_mark at = d_internal_json_mark_at(_reader);

    // the text ends after its value: the reader is done
    if (_reader->state == (uint8_t)D_INTERNAL_JSON_AFTER_TOP)
    {
        _reader->state = (uint8_t)D_INTERNAL_JSON_DONE;

        // the end event, where the caller wants one
        if (_event != NULL)
        {
            _event->kind = (uint8_t)D_PARSE_JSON_EVENT_END;
            _event->span = d_internal_json_span(_reader,
                                                &at,
                                                0u);
        }

        return (int)D_PARSE_JSON_EVENT_END;
    }

    // the text ends before any value
    if (_reader->state == (uint8_t)D_INTERNAL_JSON_TOP)
    {
        return d_internal_json_fail(_reader,
                                    _event,
                                    D_PARSE_JSON_DIAG_EMPTY,
                                    d_internal_json_span(_reader,
                                                         &at,
                                                         0u),
                                    NULL,
                                    0u);
    }

    return d_internal_json_truncated(
               _reader,
               _event,
               &at,
               d_internal_json_in_object(_reader) ? "an object" : "an array");
}

/**
 * @brief One step of the machine at a character that is not space, in a state
 *        that reads one.
 *
 * @param[in,out] _reader  the reader, at the character.
 * @param[out]    _event   receives what the step reads, or the error; may be
 *                         NULL.
 * @param[in]     _c       the character.
 * @return an event's kind, or D_PARSE_JSON_EVENT_NONE where it took a comma or
 *         a colon and the next step gives the event.
 */
static int
d_internal_json_step(
    struct dj_parse_json_reader* _reader,
    struct dj_parse_json_event*  _event,
    unsigned char                _c
)
{
    // the machine's state decides what may stand next
    switch (_reader->state)
    {
        case D_INTERNAL_JSON_TOP:
        case D_INTERNAL_JSON_OBJECT_VALUE:
            return d_internal_json_value(_reader,
                                         _event);

        case D_INTERNAL_JSON_ARRAY_FIRST:
        case D_INTERNAL_JSON_ARRAY_VALUE:
            // a closing bracket: an empty array's close, or a comma's trailing
            // slip
            if (_c == ']')
            {
                return (_reader->state == D_INTERNAL_JSON_ARRAY_FIRST)
                       ? d_internal_json_close(_reader,
                                               _event)
                       : d_internal_json_unexpected(
                             _reader,
                             _event,
                             "a value",
                             "JSON allows no comma before a closing bracket");
            }

            return d_internal_json_value(_reader,
                                         _event);

        case D_INTERNAL_JSON_OBJECT_FIRST:
        case D_INTERNAL_JSON_OBJECT_NAME:
            return d_internal_json_step_name(_reader,
                                             _event,
                                             _c);

        case D_INTERNAL_JSON_OBJECT_COLON:
            // a name wants its colon
            if (_c != ':')
            {
                return d_internal_json_unexpected(_reader,
                                                  _event,
                                                  "':'",
                                                  NULL);
            }

            d_internal_json_advance(_reader,
                                    1u);
            _reader->state = (uint8_t)D_INTERNAL_JSON_OBJECT_VALUE;

            return (int)D_PARSE_JSON_EVENT_NONE;

        case D_INTERNAL_JSON_OBJECT_NEXT:
        case D_INTERNAL_JSON_ARRAY_NEXT:
            return d_internal_json_step_next(_reader,
                                             _event,
                                             _c);

        default:
        {
            const struct dj_internal_json_mark at   =
                d_internal_json_mark_at(_reader);
            const struct dj_parse_diag_fact    fact =
                d_parse_diag_fact_text("found",
                                       "more text",
                                       9u);

            return d_internal_json_fail(
                       _reader,
                       _event,
                       D_PARSE_JSON_DIAG_TRAILING,
                       d_internal_json_span(
                           _reader,
                           &at,
                           (uint32_t)_reader->source->length - at.offset),
                       &fact,
                       1u);
        }
    }
}

/*
d_internal_json_step_name
  A quote opens the name, which then wants a colon; a brace closes the object
only where it is the first; anything else is reported as the slip it most likely
is.
*/
static int
d_internal_json_step_name(
    struct dj_parse_json_reader* _reader,
    struct dj_parse_json_event*  _event,
    unsigned char                _c
)
{
    const bool first = (_reader->state == D_INTERNAL_JSON_OBJECT_FIRST);
    int        kind  = 0;

    // a name begins with its quote
    if (_c == '"')
    {
        kind = d_internal_json_string(_reader,
                                      _event,
                                      (int)D_PARSE_JSON_EVENT_NAME);

        // the name read, its colon comes next
        if (kind == (int)D_PARSE_JSON_EVENT_NAME)
        {
            _reader->state = (uint8_t)D_INTERNAL_JSON_OBJECT_COLON;

            // the event's depth, where the caller wants one
            if (_event != NULL)
            {
                _event->depth = _reader->depth;
            }
        }

        return kind;
    }

    // a closing brace closes an empty object; after a comma it is a slip
    if ( (_c == '}') &&
         (first) )
    {
        return d_internal_json_close(_reader,
                                     _event);
    }

    return d_internal_json_unexpected(
               _reader,
               _event,
               first ? "a name or '}'" : "a name",
               (_c == '}')
               ? "JSON allows no comma before a closing brace"
               : NULL);
}

/*
d_internal_json_step_next
  A comma wants the next member or element and gives no event of its own; the
bracket matching the container closes it.
*/
static int
d_internal_json_step_next(
    struct dj_parse_json_reader* _reader,
    struct dj_parse_json_event*  _event,
    unsigned char                _c
)
{
    const bool object = (_reader->state == D_INTERNAL_JSON_OBJECT_NEXT);

    // a comma wants the next member or element
    if (_c == ',')
    {
        d_internal_json_advance(_reader,
                                1u);
        _reader->state = object ? (uint8_t)D_INTERNAL_JSON_OBJECT_NAME
                                : (uint8_t)D_INTERNAL_JSON_ARRAY_VALUE;

        return (int)D_PARSE_JSON_EVENT_NONE;
    }

    // the bracket that matches the container closes it
    if (_c == (object ? '}' : ']'))
    {
        return d_internal_json_close(_reader,
                                     _event);
    }

    return d_internal_json_unexpected(_reader,
                                      _event,
                                      object ? "',' or '}'" : "',' or ']'",
                                      NULL);
}


//==============================================================================
// 7.  THE PUBLIC FACE
//==============================================================================

/*
d_parse_json_reader_init
  The reader starts at line 1, column 1, before the text's one value, with the
deepest nesting the build allows.
*/
void
d_parse_json_reader_init(
    struct dj_parse_json_reader* _reader,
    const struct dj_source*      _source,
    struct dj_parse_diag_sink*   _sink,
    unsigned                     _options
)
{
    // nothing to initialize
    if (_reader == NULL)
    {
        return;
    }

    memset(_reader,
           0,
           sizeof(*_reader));
    _reader->source    = _source;
    _reader->sink      = _sink;
    _reader->line      = 1u;
    _reader->column    = 1u;
    _reader->depth_max = (uint32_t)D_CFG_PARSE_JSON_DEPTH_MAX;
    _reader->options   = _options;
    _reader->state     = (uint8_t)D_INTERNAL_JSON_TOP;

    return;
}

/*
d_parse_json_reader_scratch
  A NULL scratch is no room at all, whatever the capacity given.
*/
void
d_parse_json_reader_scratch(
    struct dj_parse_json_reader* _reader,
    char*                        _scratch,
    uint32_t                     _capacity
)
{
    // a scratch buffer for decoding escaped strings, or none
    if (_reader != NULL)
    {
        _reader->scratch          = _scratch;
        _reader->scratch_capacity = (_scratch != NULL) ? _capacity : 0u;
    }

    return;
}

/*
d_parse_json_reader_depth
  A limit of 0, or one past the build's, is the build's: the nesting state is a
bitmap of that many bits, so no deeper text can be held.
*/
void
d_parse_json_reader_depth(
    struct dj_parse_json_reader* _reader,
    uint32_t                     _limit
)
{
    // nothing to set
    if (_reader == NULL)
    {
        return;
    }

    _reader->depth_max =
        ( (_limit == 0u) ||
          (_limit > (uint32_t)D_CFG_PARSE_JSON_DEPTH_MAX) )
        ? (uint32_t)D_CFG_PARSE_JSON_DEPTH_MAX
        : _limit;

    return;
}

/*
d_parse_json_next
  A failed or finished reader gives its last event again. Otherwise the machine
steps over whitespace until a step gives an event, a comma or a colon giving
none; a byte-order mark first is passed over, as RFC 8259 allows, without moving
the column. A text past 32 bits is refused before anything is read, since a
span's offset could not hold it.
*/
int
d_parse_json_next(
    struct dj_parse_json_reader* _reader,
    struct dj_parse_json_event*  _event
)
{
    // a clean event to fill, whatever happens next
    if (_event != NULL)
    {
        memset(_event,
               0,
               sizeof(*_event));
    }

    // refuse a missing reader or source
    if ( (_reader == NULL) ||
         (_reader->source == NULL) )
    {
        return (int)D_PARSE_JSON_EVENT_ERROR;
    }

    // a failed reader fails again
    if (_reader->state == (uint8_t)D_INTERNAL_JSON_FAILED)
    {
        // the error event, where the caller wants one
        if (_event != NULL)
        {
            _event->kind = (uint8_t)D_PARSE_JSON_EVENT_ERROR;
        }

        return (int)D_PARSE_JSON_EVENT_ERROR;
    }

    // a finished reader ends again
    if (_reader->state == (uint8_t)D_INTERNAL_JSON_DONE)
    {
        // the end event, where the caller wants one
        if (_event != NULL)
        {
            _event->kind = (uint8_t)D_PARSE_JSON_EVENT_END;
        }

        return (int)D_PARSE_JSON_EVENT_END;
    }

    // a span's offset is 32 bits, so a larger text cannot be read
    if (_reader->source->length > (size_t)0xFFFFFFFFu)
    {
        return d_internal_json_fail(_reader,
                                    _event,
                                    D_PARSE_JSON_DIAG_TOO_LARGE,
                                    d_parse_span_unknown(),
                                    NULL,
                                    0u);
    }

    // RFC 8259 lets a reader pass over a byte-order mark at the start; it is
    // no character a person sees, so the column stays where it was
    if ( (_reader->state == (uint8_t)D_INTERNAL_JSON_TOP)  &&
         (_reader->offset == 0u)                           &&
         (d_internal_json_left(_reader) >= 3u)             &&
         (memcmp(_reader->source->text,
                 "\xEF\xBB\xBF",
                 3u) == 0) )
    {
        _reader->offset = 3u;
    }

    // step over whitespace until a step gives an event
    for (;;)
    {
        d_internal_json_skip_space(_reader);

        // the text ends here
        if (d_internal_json_left(_reader) == 0u)
        {
            return d_internal_json_at_end(_reader,
                                          _event);
        }

        const int kind = d_internal_json_step(_reader,
                                              _event,
                                              d_internal_json_byte(_reader,
                                                                   0u));

        // a comma or a colon gives no event; read on
        if (kind != (int)D_PARSE_JSON_EVENT_NONE)
        {
            return kind;
        }
    }
}

/*
d_parse_json_string_decode
  Each escape or UTF-8 sequence is decoded and written again as UTF-8; a byte
the reader would have refused is copied as it stands. The count goes on past the
capacity, so a caller learns the room it needs.
*/
uint32_t
d_parse_json_string_decode(
    const char* _text,
    uint32_t    _size,
    char*       _out,
    uint32_t    _capacity
)
{
    uint32_t in  = 0u;
    uint32_t out = 0u;

    // decode each character in turn
    while (in < _size)
    {
        uint32_t code_point = 0u;
        uint32_t used = d_internal_json_decode_one(_text + in,
                                                   _size - in,
                                                   &code_point);

        // a byte the reader would have refused is copied as it stands
        if (used == 0u)
        {
            // copy what fits; the count goes on past the end
            if (out < _capacity)
            {
                _out[out] = _text[in];
            }

            in  += 1u;
            out += 1u;
            continue;
        }

        out += d_internal_json_put_utf8(code_point,
                                        _out,
                                        out,
                                        _capacity);
        in  += used;
    }

    return out;
}

/*
d_parse_json_event_decode
  The quotes are left out of the text decoded; the event's size, which the
reader counted, is the room needed, so nothing is decoded into less.
*/
bool
d_parse_json_event_decode(
    const struct dj_parse_json_reader* _reader,
    const struct dj_parse_json_event*  _event,
    char*                              _out,
    uint32_t                           _capacity
)
{
    // refuse what cannot be decoded: no reader, no event, an event with no
    // string, or too little room
    if ( (_reader == NULL)                                         ||
         (_event == NULL)                                          ||
         ( (_event->kind != (uint8_t)D_PARSE_JSON_EVENT_NAME) &&
           (_event->kind != (uint8_t)D_PARSE_JSON_EVENT_STRING) )  ||
         (_capacity < _event->size)                                ||
         ( (_out == NULL) &&
           (_event->size > 0u) ) )
    {
        return false;
    }

    (void)d_parse_json_string_decode(
        _reader->source->text + _event->span.offset + 1u,
        _event->span.length - 2u,
        _out,
        _capacity);

    return true;
}
