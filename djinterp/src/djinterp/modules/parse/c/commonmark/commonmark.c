/*******************************************************************************
* djinterp [parse.commonmark]                                       commonmark.c
*
* The CommonMark reader: definitions for commonmark.h, its storage, and the
* character helpers its other units share.
*   THE EVENTS. The first call reads the blocks (commonmark_block.c); each
* call after gives one event, walking the blocks depth first, and a
* paragraph's or a heading's inlines as it reaches them
* (commonmark_inline.c). The walk stands at one node, and knows whether the
* next event enters it or leaves it.
*   STORAGE. Chunks, newest first. A reader given storage takes from it alone;
* one without takes chunks from the heap, each twice the last, where the
* build allows. Nothing is given back before the reader is released.
*   CHARACTERS. CommonMark's whitespace and punctuation, its case folding and
* HTML's named references come from commonmark_tables.h, made from the UCD.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/modules/parse/c/commonmark/commonmark.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.14
*                                                            revised: 2027.01.01
*******************************************************************************/
#include "../../../../../../inc/djinterp/modules/parse/c/commonmark/commonmark.h"  // corresponding header
// std
#include <string.h>  // memcmp, memcpy, memset
#if (D_INTERNAL_PARSE_COMMONMARK_HEAP == 1)
#include <stdlib.h>  // free, malloc
#endif
// djinterp
#include "./commonmark_internal.h"  // the blocks, the inlines, the storage
#include "./commonmark_tables.h"    // whitespace, punctuation, folding, names


//==============================================================================
// 1.  THE TABLE
//==============================================================================

// D_INTERNAL_CM_MODULE_d_internal_m
//   macro: 1 for the one module a CommonMark row may name.
#define D_INTERNAL_CM_MODULE_d_internal_m  1
// D_INTERNAL_CM_CODE_<name>
//   macro: the code constant a row's name names, so that a row's number is
// held to its constant.
#define D_INTERNAL_CM_CODE_utf8       D_PARSE_COMMONMARK_DIAG_UTF8
#define D_INTERNAL_CM_CODE_nul        D_PARSE_COMMONMARK_DIAG_NUL
#define D_INTERNAL_CM_CODE_too_deep   D_PARSE_COMMONMARK_DIAG_TOO_DEEP
#define D_INTERNAL_CM_CODE_too_large  D_PARSE_COMMONMARK_DIAG_TOO_LARGE
#define D_INTERNAL_CM_CODE_storage    D_PARSE_COMMONMARK_DIAG_STORAGE

// D_INTERNAL_CM_CODE_HOLDS
//   macro: a row's check: it names this table's module and stands at its
// constant's value.
#define D_INTERNAL_CM_CODE_HOLDS(_module, _number, _name, _class, _grade,     \
                                 _template, _facts)                           \
    && (D_INTERNAL_CM_MODULE_##_module)                                       \
    && ((_number) == (int)D_INTERNAL_CM_CODE_##_name)
// D_INTERNAL_CM_CODE_COUNT
//   macro: a row's part of the table's count: one.
#define D_INTERNAL_CM_CODE_COUNT(_module, _number, _name, _class, _grade,     \
                                 _template, _facts)                           \
    + 1

D_STATIC_ASSERT( (1 D_PARSE_COMMONMARK_CODES(D_INTERNAL_CM_CODE_HOLDS,
                                             d_internal_m)),
                 "each row writes m, numbered as its constant" );
D_STATIC_ASSERT( ( (0 D_PARSE_COMMONMARK_CODES(D_INTERNAL_CM_CODE_COUNT,
                                               d_internal_m)) ==
                   ((int)D_PARSE_COMMONMARK_DIAG_STORAGE + 1) ),
                 "the code table has a row for each code" );

#if (D_INTERNAL_PARSE_DIAG_TEXT == 1)

// D_INTERNAL_CM_PATTERN_ROW
//   macro: a row's template, as a case of the switch over its code.
#define D_INTERNAL_CM_PATTERN_ROW(_module, _number, _name, _class, _grade,    \
                                  _template, _facts)                          \
    case (_number): return (_template);

/**
 * @brief The template a code's row of parse.commonmark's table gives.
 *
 * @param[in] _code  the code.
 * @return the template, or NULL for a code with no row.
 */
static
const char*
d_internal_cm_pattern(
    uint16_t _code
)
{
    // each code's row gives its template
    switch (_code)
    {
        D_PARSE_COMMONMARK_CODES(D_INTERNAL_CM_PATTERN_ROW,
                                 d_internal_m)
        default:
            return NULL;
    }
}

#else

/**
 * @brief With no text carried, no template is kept, so every code has none.
 *
 * @param[in] _code  the code.
 * @return NULL.
 */
static
const char*
d_internal_cm_pattern(
    uint16_t _code
)
{
    // no text is carried, so no template is kept
    (void)_code;

    return NULL;
}

#endif  // D_INTERNAL_PARSE_DIAG_TEXT


//==============================================================================
// 2.  STORAGE AND REPORTS
//==============================================================================

/**
 * @brief Readies a chunk at the start of some bytes.
 *
 * @param[out] _bytes     the bytes, aligned for any member.
 * @param[in]  _capacity  their count, the header's among them.
 * @param[in]  _heap      1 where the bytes came from the heap.
 * @return the chunk.
 */
static
struct dj_internal_cm_chunk*
d_internal_cm_chunk_make(
    void*    _bytes,
    uint32_t _capacity,
    uint8_t  _heap
)
{
    struct dj_internal_cm_chunk* chunk = (struct dj_internal_cm_chunk*)_bytes;

    memset(chunk,
           0,
           sizeof(*chunk));
    chunk->capacity = _capacity;
    chunk->used     = (uint32_t)sizeof(*chunk);
    chunk->heap     = _heap;

    return chunk;
}

/**
 * @brief A new chunk from the heap, large enough for a request, or NULL where
 *        the build or the heap allows none.
 *
 * @param[in,out] _reader  the reader.
 * @param[in]     _need    the bytes the request needs, aligned.
 * @return the chunk, first in the reader's list; NULL for none.
 */
static
struct dj_internal_cm_chunk*
d_internal_cm_chunk_grow(
    struct dj_parse_commonmark_reader* _reader,
    uint32_t                           _need
)
{
#if (D_INTERNAL_PARSE_COMMONMARK_HEAP == 1)
    struct dj_internal_cm_chunk* last   = (struct dj_internal_cm_chunk*)
                                          _reader->chunks;
    uint32_t                     bytes  = (uint32_t)
                                          D_PARSE_COMMONMARK_CHUNK_BYTES;
    uint32_t                     header = (uint32_t)
                                          sizeof(struct dj_internal_cm_chunk);

    // the caller's storage is the only storage
    if (_reader->buffer != NULL)
    {
        return NULL;
    }

    // each chunk twice the last, and at least the request
    if ( (last != NULL) &&
         (last->capacity <= 0x40000000u) )
    {
        bytes = last->capacity * 2u;
    }

    // a request too large for any chunk's size
    if (_need > 0xFFFFFFFFu - header)
    {
        return NULL;
    }

    // the request where it is larger
    if (bytes < _need + header)
    {
        bytes = _need + header;
    }

    void* bytes_at = malloc((size_t)bytes);

    // the heap has none to give
    if (bytes_at == NULL)
    {
        return NULL;
    }

    struct dj_internal_cm_chunk* chunk = d_internal_cm_chunk_make(bytes_at,
                                                                  bytes,
                                                                  1u);
    chunk->next = last;
    _reader->chunks = chunk;

    return chunk;
#else
    // the build lets the reader take nothing from the heap
    (void)_reader;
    (void)_need;

    return NULL;
#endif  // D_INTERNAL_PARSE_COMMONMARK_HEAP
}

/*
d_internal_cm_take
  Takes storage from the newest chunk, or from a new one.
*/
void*
d_internal_cm_take(
    struct dj_parse_commonmark_reader* _reader,
    uint32_t                           _size,
    const char*                        _what
)
{
    struct dj_internal_cm_chunk* chunk = (struct dj_internal_cm_chunk*)
                                         _reader->chunks;
    uint32_t                     need  = (_size + 7u) & ~7u;
    struct dj_parse_diag_fact    fact  = {0};

    // the newest chunk, if it has room; else a new one
    if ( (chunk == NULL)  ||
         (need < _size)   ||
         (chunk->capacity - chunk->used < need) )
    {
        chunk = d_internal_cm_chunk_grow(_reader,
                                         need);
    }

    // no storage is left: the reader stops, and says why
    if ( (chunk == NULL) ||
         (need < _size) )
    {
        // a reader that failed has reported already
        if (_reader->state != (uint8_t)D_INTERNAL_CM_FAILED)
        {
            fact = d_parse_diag_fact_text("what",
                                          _what,
                                          (uint32_t)strlen(_what));
            d_internal_cm_report(_reader,
                                 (int)D_PARSE_SEVERITY_FATAL,
                                 (uint16_t)D_PARSE_COMMONMARK_DIAG_STORAGE,
                                 d_parse_span_unknown(),
                                 &fact);
            _reader->state = (uint8_t)D_INTERNAL_CM_FAILED;
        }

        return NULL;
    }

    uint8_t* at = ((uint8_t*)chunk) + chunk->used;
    chunk->used += need;
    memset(at,
           0,
           (size_t)need);

    return at;
}

/*
d_internal_cm_copy
  Copies bytes into storage, with a NUL after them.
*/
char*
d_internal_cm_copy(
    struct dj_parse_commonmark_reader* _reader,
    const char*                        _data,
    uint32_t                           _size
)
{
    // the NUL needs a byte of its own
    if (_size == 0xFFFFFFFFu)
    {
        return NULL;
    }

    char* out = (char*)d_internal_cm_take(_reader,
                                          _size + 1u,
                                          "text");

    // an empty copy needs no bytes
    if ( (out != NULL) &&
         (_size != 0u) )
    {
        memcpy(out,
               _data,
               (size_t)_size);
    }

    return out;
}

/*
d_internal_cm_report
  Counts a diagnostic, and reports it where there is a sink.
*/
void
d_internal_cm_report(
    struct dj_parse_commonmark_reader* _reader,
    int                                _severity,
    uint16_t                           _code,
    struct dj_parse_span               _span,
    const struct dj_parse_diag_fact*   _fact
)
{
    struct dj_parse_diag_report report = {0};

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

    memset(&report,
           0,
           sizeof(report));
    report.severity   = (uint8_t)_severity;
    report.domain     = (uint16_t)D_PARSE_DIAG_DOMAIN_COMMONMARK;
    report.code       = _code;
    report.span       = _span;
    report.pattern    = d_internal_cm_pattern(_code);
    report.facts      = _fact;
    report.fact_count = (uint16_t)((_fact != NULL) ? 1u : 0u);

    (void)d_parse_diag_report(_reader->sink,
                              &report,
                              1u);

    return;
}

/*
d_internal_cm_span
  A run's span, its column counted in code points from its line's start.
*/
struct dj_parse_span
d_internal_cm_span(
    struct dj_parse_commonmark_reader* _reader,
    uint32_t                           _offset,
    uint32_t                           _length,
    uint32_t                           _start,
    uint32_t                           _line
)
{
    const unsigned char* text   = (const unsigned char*)_reader->source->text;
    uint32_t             column = 1u;
    uint32_t             i      = _start;

    // from the last column counted, where it stands before this one on
    // the same line, so a long line is counted once
    if ( (_reader->column_value != 0u)     &&
         (_reader->column_line == _start)  &&
         (_reader->column_offset <= _offset) )
    {
        i      = _reader->column_offset;
        column = _reader->column_value;
    }

    // each byte that begins a character is a column
    for (; i < _offset; ++i)
    {
        // a lead or single byte begins a character
        if ((text[i] & 0xC0u) != 0x80u)
        {
            column += 1u;
        }
    }

    _reader->column_line   = _start;
    _reader->column_offset = _offset;
    _reader->column_value  = column;

    // a byte-order mark at the text's start counts no column
    if ( (_start == 0u)                   &&
         (_offset >= 3u)                  &&
         (_reader->source->length >= 3u)  &&
         (text[0] == 0xEFu)               &&
         (text[1] == 0xBBu)               &&
         (text[2] == 0xBFu) )
    {
        column -= 1u;
    }

    return d_parse_span_located(_reader->source->id,
                                _offset,
                                _length,
                                _line,
                                column);
}


//==============================================================================
// 3.  CHARACTERS
//==============================================================================

/*
d_internal_cm_utf8
  One character's code point and bytes, as Table 3-7 of the Unicode
Standard reads UTF-8; 0 where the bytes are not well formed.
*/
uint32_t
d_internal_cm_utf8(
    const char* _text,
    uint32_t    _size,
    uint32_t*   _code
)
{
    const unsigned char* s      = (const unsigned char*)_text;
    uint32_t             length = 0u;
    uint32_t             code   = 0u;
    uint32_t             low    = 0x80u;
    uint32_t             high   = 0xBFu;

    // the first byte says how many follow
    if (_size == 0u)
    {
        return 0u;
    }

    // ASCII: one byte
    if (s[0] < 0x80u)
    {
        *_code = s[0];

        return 1u;
    }

    // a two-byte form, its lead byte past the overlong ones
    if ( (s[0] >= 0xC2u) &&
         (s[0] <= 0xDFu) )
    {
        length = 2u;
        code   = s[0] & 0x1Fu;
    }
    else if ( (s[0] >= 0xE0u) &&
              (s[0] <= 0xEFu) )
    {
        length = 3u;
        code   = s[0] & 0x0Fu;
        low    = (s[0] == 0xE0u) ? 0xA0u : 0x80u;
        high   = (s[0] == 0xEDu) ? 0x9Fu : 0xBFu;
    }
    else if ( (s[0] >= 0xF0u) &&
              (s[0] <= 0xF4u) )
    {
        length = 4u;
        code   = s[0] & 0x07u;
        low    = (s[0] == 0xF0u) ? 0x90u : 0x80u;
        high   = (s[0] == 0xF4u) ? 0x8Fu : 0xBFu;
    }
    else
    {
        return 0u;
    }

    // a form cut short by the text's end
    if (_size < length)
    {
        return 0u;
    }

    // the second byte has the narrowed range; the rest the plain one
    for (uint32_t i = 1u; i < length; ++i)
    {
        // each continuation byte in the range its place allows
        if ( (s[i] < low) ||
             (s[i] > high) )
        {
            return 0u;
        }

        code = (code << 6) | (s[i] & 0x3Fu);
        low  = 0x80u;
        high = 0xBFu;
    }

    *_code = code;

    return length;
}

/*
d_internal_cm_put_utf8
  A code point's UTF-8; U+FFFD for one that is no scalar value.
*/
uint32_t
d_internal_cm_put_utf8(
    uint32_t _code,
    char*    _out
)
{
    unsigned char* out = (unsigned char*)_out;

    // a surrogate, or past the last plane, is no character
    if ( (_code > 0x10FFFFu) ||
         ( (_code >= 0xD800u) &&
           (_code <= 0xDFFFu) ) )
    {
        _code = 0xFFFDu;
    }

    // one byte
    if (_code < 0x80u)
    {
        out[0] = (unsigned char)_code;

        return 1u;
    }

    // two bytes
    if (_code < 0x800u)
    {
        out[0] = (unsigned char)(0xC0u | (_code >> 6));
        out[1] = (unsigned char)(0x80u | (_code & 0x3Fu));

        return 2u;
    }

    // three bytes; past them, four
    if (_code < 0x10000u)
    {
        out[0] = (unsigned char)(0xE0u | (_code >> 12));
        out[1] = (unsigned char)(0x80u | ((_code >> 6) & 0x3Fu));
        out[2] = (unsigned char)(0x80u | (_code & 0x3Fu));

        return 3u;
    }

    out[0] = (unsigned char)(0xF0u | (_code >> 18));
    out[1] = (unsigned char)(0x80u | ((_code >> 12) & 0x3Fu));
    out[2] = (unsigned char)(0x80u | ((_code >> 6) & 0x3Fu));
    out[3] = (unsigned char)(0x80u | (_code & 0x3Fu));

    return 4u;
}

/**
 * @brief Whether a code point falls in one of a table's ranges.
 *
 * @param[in] _table  the ranges, in order.
 * @param[in] _count  how many.
 * @param[in] _code   the code point.
 * @return true where it does.
 */
static
bool
d_internal_cm_in_ranges(
    const struct dj_internal_cm_range* _table,
    uint32_t                           _count,
    uint32_t                           _code
)
{
    uint32_t low  = 0u;
    uint32_t high = _count;
    uint32_t mid  = 0u;

    // halve the ranges until one holds it or none can
    while (low < high)
    {
        mid = low + ((high - low) / 2u);

        // below the middle range, or above it
        if (_code < _table[mid].first)
        {
            high = mid;
        }
        else if (_code > _table[mid].last)
        {
            low = mid + 1u;
        }
        else
        {
            return true;
        }
    }

    return false;
}

/*
d_internal_cm_is_space
  CommonMark's Unicode whitespace: the tab, line feed, form feed, carriage
return, and Zs.
*/
bool
d_internal_cm_is_space(
    uint32_t _code
)
{
    // the ASCII ones by name, the rest from the table
    if (_code < 0x80u)
    {
        return ( (_code == 0x09u)  ||
                 (_code == 0x0Au)  ||
                 (_code == 0x0Cu)  ||
                 (_code == 0x0Du)  ||
                 (_code == 0x20u) );
    }

    return d_internal_cm_in_ranges(dj_internal_cm_space,
                                   (uint32_t)(sizeof(dj_internal_cm_space) /
                                              sizeof(dj_internal_cm_space[0])),
                                   _code);
}

/*
d_internal_cm_is_ascii_punct
  ASCII punctuation, which a backslash may escape.
*/
bool
d_internal_cm_is_ascii_punct(
    int _c
)
{
    return ( ( (_c >= 0x21) &&
               (_c <= 0x2F) )  ||
             ( (_c >= 0x3A) &&
               (_c <= 0x40) )  ||
             ( (_c >= 0x5B) &&
               (_c <= 0x60) )  ||
             ( (_c >= 0x7B) &&
               (_c <= 0x7E) ) );
}

/*
d_internal_cm_is_punct
  CommonMark's Unicode punctuation: ASCII punctuation, and P* and S*.
*/
bool
d_internal_cm_is_punct(
    uint32_t _code
)
{
    // the ASCII ones by name, the rest from the table
    if (_code < 0x80u)
    {
        return d_internal_cm_is_ascii_punct((int)_code);
    }

    return d_internal_cm_in_ranges(dj_internal_cm_punct,
                                   (uint32_t)(sizeof(dj_internal_cm_punct) /
                                              sizeof(dj_internal_cm_punct[0])),
                                   _code);
}

/*
d_internal_cm_entity
  A named reference's UTF-8, by a search of the names in order.
*/
const char*
d_internal_cm_entity(
    const char* _name,
    uint32_t    _size
)
{
    uint32_t low    = 0u;
    uint32_t high   = (uint32_t)(sizeof(dj_internal_cm_entities) /
                                 sizeof(dj_internal_cm_entities[0]));
    uint32_t mid    = 0u;
    size_t   length = 0u;
    int      order  = 0;

    // halve the names until one is this one or none can be
    while (low < high)
    {
        mid    = low + ((high - low) / 2u);
        length = strlen(dj_internal_cm_entities[mid].name);
        order  = memcmp(_name,
                        dj_internal_cm_entities[mid].name,
                        ((size_t)_size < length) ? (size_t)_size : length);

        // in the middle row's name, but shorter than it
        if (order == 0)
        {
            order = ((size_t)_size < length) ? -1 :
                    (((size_t)_size > length) ? 1 : 0);
        }

        // the name, whole
        if (order == 0)
        {
            return dj_internal_cm_entities[mid].utf8;
        }

        // below the middle row, or above it
        if (order < 0)
        {
            high = mid;
        }
        else
        {
            low = mid + 1u;
        }
    }

    return NULL;
}

/**
 * @brief A numeric character reference's value, after its &#.
 *
 * @param[in]  _text  the text after the #.
 * @param[in]  _size  its bytes.
 * @param[out] _code  the value; U+FFFD for 0 or past the last plane.
 * @return its bytes after the #, with its ;; 0 where none stands there.
 */
static
uint32_t
d_internal_cm_numeric(
    const char* _text,
    uint32_t    _size,
    uint32_t*   _code
)
{
    bool     hex    = ( (_size > 0u) &&
                        ( (_text[0] == 'x') ||
                          (_text[0] == 'X') ) );
    uint32_t i      = hex ? 1u : 0u;
    uint32_t digits = 0u;
    uint32_t value  = 0u;
    uint32_t limit  = hex ? 6u : 7u;
    int      c      = 0;

    // one to seven decimal digits, or one to six hexadecimal ones, then ;
    while ( (i < _size) &&
            (digits < limit) )
    {
        c = (unsigned char)_text[i];

        // a decimal digit
        if ( (c >= '0') &&
             (c <= '9') )
        {
            value = (value * (hex ? 16u : 10u)) + (uint32_t)(c - '0');
        }
        else if ( (hex) &&
                  ( ( (c | 0x20) >= 'a' ) &&
                    ( (c | 0x20) <= 'f' ) ) )
        {
            value = (value * 16u) + (uint32_t)((c | 0x20) - 'a' + 10);
        }
        else
        {
            break;
        }

        digits += 1u;
        i      += 1u;
    }

    // no digits, or none closed by a semicolon
    if ( (digits == 0u)  ||
         (i >= _size)    ||
         (_text[i] != ';') )
    {
        return 0u;
    }

    // U+0000 and what is past the last plane stand as U+FFFD
    *_code = ( (value == 0u) || (value > 0x10FFFFu) ) ? 0xFFFDu : value;

    return i + 1u;
}

/*
d_internal_cm_reference
  A character reference after its &: named, decimal or hexadecimal.
*/
uint32_t
d_internal_cm_reference(
    const char* _text,
    uint32_t    _size,
    char*       _out,
    uint32_t*   _used
)
{
    uint32_t i    = 0u;
    uint32_t code = 0u;
    uint32_t used = 0u;

    // a numeric reference, after its #
    if ( (_size > 0u) &&
         (_text[0] == '#') )
    {
        used = d_internal_cm_numeric(_text + 1,
                                     _size - 1u,
                                     &code);

        // a name the table has not
        if (used == 0u)
        {
            return 0u;
        }

        *_used = used + 1u;

        return d_internal_cm_put_utf8(code,
                                      _out);
    }

    // a name: ASCII letters and digits, at most 32 of them, then ;
    while ( (i < _size)  &&
            (i < 32u)    &&
            ( ( (_text[i] >= 'a') &&
                (_text[i] <= 'z') )  ||
              ( (_text[i] >= 'A') &&
                (_text[i] <= 'Z') )  ||
              ( (_text[i] >= '0') &&
                (_text[i] <= '9') ) ) )
    {
        i += 1u;
    }

    // no digits, or none closed by a semicolon
    if ( (i == 0u)     ||
         (i >= _size)  ||
         (_text[i] != ';') )
    {
        return 0u;
    }

    const char* utf8 = d_internal_cm_entity(_text,
                                            i);

    // no room for its bytes
    if (utf8 == NULL)
    {
        return 0u;
    }

    const size_t length = strlen(utf8);
    memcpy(_out,
           utf8,
           length);
    *_used = i + 1u;

    return (uint32_t)length;
}

/*
d_internal_cm_unescape
  References decoded and backslash escapes resolved in one pass, so that an
escaped & begins no reference and a referred \ escapes nothing; the bytes
themselves where neither stands in them.
*/
bool
d_internal_cm_unescape(
    struct dj_parse_commonmark_reader* _reader,
    const char*                        _text,
    uint32_t                           _size,
    struct dj_internal_cm_text*        _out
)
{
    uint32_t i    = 0u;
    uint32_t w    = 0u;
    uint32_t used = 0u;
    uint32_t n    = 0u;

    _out->data = _text;
    _out->size = _size;

    // nothing to decode: the bytes stand as they are
    if ( (memchr(_text,
                 '&',
                 (size_t)_size) == NULL) &&
         (memchr(_text,
                 '\\',
                 (size_t)_size) == NULL) )
    {
        return false;
    }

    // a reference's UTF-8 is never longer than the reference
    char* out = (char*)d_internal_cm_take(_reader,
                                          _size + 8u,
                                          "text");

    // no room for the copy
    if (out == NULL)
    {
        return false;
    }

    // an escape or a reference at a time, neither read twice
    while (i < _size)
    {
        n = 0u;

        // a backslash before ASCII punctuation leaves the punctuation alone
        if ( (_text[i] == '\\')  &&
             (i + 1u < _size)    &&
             (d_internal_cm_is_ascii_punct((unsigned char)_text[i + 1u])) )
        {
            out[w++] = _text[i + 1u];
            i       += 2u;
            continue;
        }

        // a reference, decoded where it is one
        if ( (_text[i] == '&') &&
             ( (n = d_internal_cm_reference(_text + i + 1,
                                            _size - i - 1u,
                                            out + w,
                                            &used)) != 0u ) )
        {
            w += n;
            i += used + 1u;
            continue;
        }

        out[w++] = _text[i++];
    }

    out[w]     = '\0';
    _out->data = out;
    _out->size = w;

    return true;
}

/**
 * @brief The folding of a code point, from the table, written as UTF-8.
 *
 * @param[in]  _code  the code point.
 * @param[out] _out   at least 12 bytes.
 * @return the bytes written.
 */
static
uint32_t
d_internal_cm_fold(
    uint32_t _code,
    char*    _out
)
{
    uint32_t low  = 0u;
    uint32_t high = (uint32_t)(sizeof(dj_internal_cm_folds) /
                               sizeof(dj_internal_cm_folds[0]));
    uint32_t mid  = 0u;
    uint32_t n    = 0u;
    uint32_t k    = 0u;

    // halve the table until it holds the code point or cannot
    while (low < high)
    {
        mid = low + ((high - low) / 2u);

        // below the middle row, or above it
        if (_code < dj_internal_cm_folds[mid].code)
        {
            high = mid;
        }
        else if (_code > dj_internal_cm_folds[mid].code)
        {
            low = mid + 1u;
        }
        else
        {
            // each code point the row folds to, up to three
            for (k = 0u;
                 ( (k < 3u) &&
                   (dj_internal_cm_folds[mid].to[k] != 0u) );
                 ++k)
            {
                n += d_internal_cm_put_utf8(dj_internal_cm_folds[mid].to[k],
                                            _out + n);
            }

            return n;
        }
    }

    // a code point with no folding folds to itself
    return d_internal_cm_put_utf8(_code,
                                  _out);
}

/*
d_internal_cm_normalize
  A label case-folded, each run of whitespace one space, trimmed.
*/
bool
d_internal_cm_normalize(
    struct dj_parse_commonmark_reader* _reader,
    const char*                        _text,
    uint32_t                           _size,
    struct dj_internal_cm_text*        _out
)
{
    uint32_t i     = 0u;
    uint32_t w     = 0u;
    uint32_t code  = 0u;
    uint32_t n     = 0u;
    bool     space = false;

    // a character folds to at most three, each at most four bytes
    if (_size > 0x0FFFFFFFu)
    {
        return false;
    }

    char* out = (char*)d_internal_cm_take(_reader,
                                          (_size * 3u) + 1u,
                                          "labels");

    // no room for the label
    if (out == NULL)
    {
        return false;
    }

    // each code point, folded, its runs of whitespace one space
    while (i < _size)
    {
        n = d_internal_cm_utf8(_text + i,
                               _size - i,
                               &code);

        // a byte that is not UTF-8 stands as itself
        if (n == 0u)
        {
            n    = 1u;
            code = 0xFFFFFFFFu;
        }

        // whitespace: one space for the run, none at the ends
        if ( (code != 0xFFFFFFFFu) &&
             (d_internal_cm_is_space(code)) )
        {
            space = (w > 0u);
        }
        else
        {
            // a run of whitespace before a character becomes one space
            if (space)
            {
                out[w++] = ' ';
                space    = false;
            }

            // bytes that are no UTF-8 stand as they are
            if (code == 0xFFFFFFFFu)
            {
                out[w++] = _text[i];
            }
            else
            {
                w += d_internal_cm_fold(code,
                                        out + w);
            }
        }

        i += n;
    }

    out[w]     = '\0';
    _out->data = out;
    _out->size = w;

    return (w > 0u);
}


//==============================================================================
// 4.  THE EVENTS
//==============================================================================

/**
 * @brief Whether a node has children, so that its events enter and leave it.
 *
 * @param[in] _type  the node, enum dj_parse_commonmark_node.
 * @return true for the document, a block quote, a list, an item, a
 *         paragraph, a heading, emphasis, strong emphasis, a link, an image.
 */
static
bool
d_internal_cm_is_container(
    uint8_t _type
)
{
    // a container holds blocks; a leaf, text or inlines
    switch (_type)
    {
        case D_PARSE_COMMONMARK_NODE_DOCUMENT:
        case D_PARSE_COMMONMARK_NODE_BLOCK_QUOTE:
        case D_PARSE_COMMONMARK_NODE_LIST:
        case D_PARSE_COMMONMARK_NODE_ITEM:
        case D_PARSE_COMMONMARK_NODE_PARAGRAPH:
        case D_PARSE_COMMONMARK_NODE_HEADING:
        case D_PARSE_COMMONMARK_NODE_EMPH:
        case D_PARSE_COMMONMARK_NODE_STRONG:
        case D_PARSE_COMMONMARK_NODE_LINK:
        case D_PARSE_COMMONMARK_NODE_IMAGE:
            return true;
        default:
            return false;
    }
}

/**
 * @brief The source offset an offset in a leaf's text stands for.
 *
 * @param[in]  _block  the leaf.
 * @param[in]  _at     the offset in its text.
 * @param[in]  _end    true for a range's end, which belongs to the piece
 *                     before it.
 * @param[out] _seg    the piece it falls in.
 * @return the source offset.
 */
static
uint32_t
d_internal_cm_map(
    const struct dj_internal_cm_block* _block,
    uint32_t                           _at,
    bool                               _end,
    const struct dj_internal_cm_seg**  _seg
)
{
    const struct dj_internal_cm_seg* seg  = NULL;
    uint32_t                         low  = 0u;
    uint32_t                         high = _block->seg_count;
    uint32_t                         mid  = 0u;

    // the last piece that begins at or before it; an end, before it
    while (low < high)
    {
        mid = low + ((high - low) / 2u);
        seg = &_block->segs[mid];

        // an end lies after the piece it ends; a start, in it
        if ( _end ? (seg->text < _at) : (seg->text <= _at) )
        {
            low = mid + 1u;
        }
        else
        {
            high = mid;
        }
    }

    seg   = &_block->segs[(low > 0u) ? (low - 1u) : 0u];
    *_seg = seg;
    uint32_t into = (_at > seg->text) ? (_at - seg->text) : 0u;

    // a piece that stands for no bytes, or for fewer, ends at its own end
    if (into > seg->length)
    {
        into = seg->length;
    }

    // a decoded piece maps its bytes no finer than whole
    if ( (seg->size != seg->length) &&
         (into > 0u) )
    {
        into = seg->length;
    }

    return seg->offset + into;
}

/**
 * @brief An inline's span, from its offsets in its leaf's text.
 *
 * @param[in] _reader  the reader.
 * @param[in] _block   the leaf.
 * @param[in] _node    the inline.
 * @return the span.
 */
static
struct dj_parse_span
d_internal_cm_inline_span(
    struct dj_parse_commonmark_reader*  _reader,
    const struct dj_internal_cm_block*  _block,
    struct dj_internal_cm_inline*       _node
)
{
    // a node's leaving event gives the span its entering event gave
    if (_node->spanned != 0u)
    {
        return _node->span;
    }

    // a leaf with no text has no pieces
    if (_block->seg_count == 0u)
    {
        return d_internal_cm_span(_reader,
                                  _block->offset,
                                  0u,
                                  _block->line_start,
                                  _block->line);
    }

    // filled by the calls below
    const struct dj_internal_cm_seg* first = NULL;
    const struct dj_internal_cm_seg* last  = NULL;
    const uint32_t                   begin = d_internal_cm_map(_block,
                                                               _node->start,
                                                               false,
                                                               &first);
    const uint32_t                   end   = d_internal_cm_map(_block,
                                                               _node->end,
                                                               true,
                                                               &last);

    _node->span    = d_internal_cm_span(_reader,
                                        begin,
                                        (end > begin) ? (end - begin) : 0u,
                                        first->start,
                                        first->number);
    _node->spanned = 1u;

    return _node->span;
}

/**
 * @brief Fills an event for a block.
 *
 * @param[in]  _reader  the reader.
 * @param[in]  _block   the block.
 * @param[in]  _kind    the event's kind.
 * @param[out] _event   the event.
 */
static
void
d_internal_cm_block_event(
    struct dj_parse_commonmark_reader*       _reader,
    const struct dj_internal_cm_block*       _block,
    uint8_t                                  _kind,
    struct dj_parse_commonmark_event*        _event
)
{
    memset(_event,
           0,
           sizeof(*_event));
    _event->kind   = _kind;
    _event->node   = _block->type;
    _event->flags  = _block->flags;
    _event->level  = _block->level;
    _event->marker = _block->marker;
    _event->depth  = _block->depth;
    _event->start  = _block->list_start;
    _event->span   = d_internal_cm_span(_reader,
                                        _block->offset,
                                        (_block->end > _block->offset)
                                        ? (_block->end - _block->offset)
                                        : 0u,
                                        _block->line_start,
                                        _block->line);

    // a block inside a quote or an item says so
    if ( (_block->parent != NULL) &&
         ( (_block->parent->type ==
            (uint8_t)D_PARSE_COMMONMARK_NODE_BLOCK_QUOTE) ||
           (_block->parent->type == (uint8_t)D_PARSE_COMMONMARK_NODE_ITEM) ) )
    {
        _event->flags = (uint16_t)(_event->flags |
                                   D_PARSE_COMMONMARK_FLAG_NESTED);
    }

    // a code block's and an HTML block's text
    if ( (_block->type == (uint8_t)D_PARSE_COMMONMARK_NODE_CODE_BLOCK) ||
         (_block->type == (uint8_t)D_PARSE_COMMONMARK_NODE_HTML_BLOCK) )
    {
        _event->text      = (_block->text != NULL) ? _block->text : "";
        _event->size      = _block->size;
        _event->info      = _block->info;
        _event->info_size = _block->info_size;
    }

    return;
}

/**
 * @brief Fills an event for an inline.
 *
 * @param[in]  _reader  the reader.
 * @param[in]  _node    the inline.
 * @param[in]  _kind    the event's kind.
 * @param[out] _event   the event.
 */
static
void
d_internal_cm_inline_event(
    struct dj_parse_commonmark_reader* _reader,
    struct dj_internal_cm_inline*      _node,
    uint8_t                            _kind,
    struct dj_parse_commonmark_event*  _event
)
{
    memset(_event,
           0,
           sizeof(*_event));
    _event->kind      = _kind;
    _event->node      = _node->type;
    _event->flags     = _node->flags;
    _event->depth     = _reader->depth;
    _event->span      = d_internal_cm_inline_span(
                            _reader,
                            (const struct dj_internal_cm_block*)_reader->leaf,
                            _node);
    _event->text      = _node->text;
    _event->size      = _node->size;
    _event->info      = _node->title;
    _event->info_size = _node->title_size;

    return;
}

/**
 * @brief Moves the walk past a node it has given its last event for: to the
 *        node after it, or to leave its parent.
 *
 * @param[in,out] _reader  the reader.
 */
static
void
d_internal_cm_advance(
    struct dj_parse_commonmark_reader* _reader
)
{
    struct dj_internal_cm_inline* node = NULL;

    _reader->leaving = 0u;

    // an inline: its next, its parent, or the leaf that holds it
    if (_reader->in_inline != 0u)
    {
        node = (struct dj_internal_cm_inline*)_reader->at;

        // its next
        if (node->next != NULL)
        {
            _reader->at = node->next;

            return;
        }

        _reader->leaving = 1u;
        _reader->depth  -= 1u;

        // its parent
        if (node->parent != NULL)
        {
            _reader->at = node->parent;

            return;
        }

        _reader->at        = _reader->leaf;
        _reader->in_inline = 0u;

        return;
    }

    // a block: its next, or its parent; past the document, the end
    struct dj_internal_cm_block* block =
        (struct dj_internal_cm_block*)_reader->at;

    // its next
    if (block->next != NULL)
    {
        _reader->at = block->next;

        return;
    }

    _reader->at      = block->parent;
    _reader->leaving = 1u;

    // the document left: nothing is deeper
    if (_reader->depth > 0u)
    {
        _reader->depth -= 1u;
    }

    return;
}

/**
 * @brief Gives the event that enters or stands for the inline the walk is
 *        at, and moves the walk on.
 *
 * @param[in,out] _reader  the reader.
 * @param[out]    _event   the event.
 * @return the event's kind.
 */
static
int
d_internal_cm_step_inline(
    struct dj_parse_commonmark_reader* _reader,
    struct dj_parse_commonmark_event*  _event
)
{
    struct dj_internal_cm_inline* node = (struct dj_internal_cm_inline*)
                                         _reader->at;

    // leaving: the same node's span, and on past it
    if (_reader->leaving != 0u)
    {
        d_internal_cm_inline_event(_reader,
                                   node,
                                   (uint8_t)D_PARSE_COMMONMARK_EVENT_EXIT,
                                   _event);
        d_internal_cm_advance(_reader);

        return (int)D_PARSE_COMMONMARK_EVENT_EXIT;
    }

    // a node with no children is one event
    if (!d_internal_cm_is_container(node->type))
    {
        d_internal_cm_inline_event(_reader,
                                   node,
                                   (uint8_t)D_PARSE_COMMONMARK_EVENT_LEAF,
                                   _event);
        d_internal_cm_advance(_reader);

        return (int)D_PARSE_COMMONMARK_EVENT_LEAF;
    }

    d_internal_cm_inline_event(_reader,
                               node,
                               (uint8_t)D_PARSE_COMMONMARK_EVENT_ENTER,
                               _event);

    // into its children, a level down, or straight out again
    if (node->first != NULL)
    {
        _reader->at     = node->first;
        _reader->depth += 1u;
    }
    else
    {
        _reader->leaving = 1u;
    }

    return (int)D_PARSE_COMMONMARK_EVENT_ENTER;
}

/**
 * @brief Gives the event that enters, leaves or stands for the block the walk
 *        is at, reading a leaf's inlines as it enters it, and moves on.
 *
 * @param[in,out] _reader  the reader.
 * @param[out]    _event   the event.
 * @return the event's kind; D_PARSE_COMMONMARK_EVENT_ERROR where no storage
 *         is left for the inlines.
 */
static
int
d_internal_cm_step_block(
    struct dj_parse_commonmark_reader* _reader,
    struct dj_parse_commonmark_event*  _event
)
{
    struct dj_internal_cm_block* block = (struct dj_internal_cm_block*)
                                         _reader->at;

    // leaving: the same block's span, and on past it
    if (_reader->leaving != 0u)
    {
        d_internal_cm_block_event(_reader,
                                  block,
                                  (uint8_t)D_PARSE_COMMONMARK_EVENT_EXIT,
                                  _event);
        d_internal_cm_advance(_reader);

        return (int)D_PARSE_COMMONMARK_EVENT_EXIT;
    }

    // a block with no children is one event
    if (!d_internal_cm_is_container(block->type))
    {
        d_internal_cm_block_event(_reader,
                                  block,
                                  (uint8_t)D_PARSE_COMMONMARK_EVENT_LEAF,
                                  _event);
        d_internal_cm_advance(_reader);

        return (int)D_PARSE_COMMONMARK_EVENT_LEAF;
    }

    // a paragraph's or a heading's inlines are read as the walk reaches it
    if ( ( (block->type == (uint8_t)D_PARSE_COMMONMARK_NODE_PARAGRAPH) ||
           (block->type == (uint8_t)D_PARSE_COMMONMARK_NODE_HEADING) )  &&
         (block->read == 0u)                                            &&
         (!d_internal_cm_read_inlines(_reader,
                                      block)) )
    {
        return (int)D_PARSE_COMMONMARK_EVENT_ERROR;
    }

    d_internal_cm_block_event(_reader,
                              block,
                              (uint8_t)D_PARSE_COMMONMARK_EVENT_ENTER,
                              _event);
    _reader->depth = block->depth + 1u;

    // into its blocks, or its inlines, or straight out again
    if (block->first != NULL)
    {
        _reader->at = block->first;
    }
    else if (block->inlines != NULL)
    {
        _reader->at        = block->inlines;
        _reader->leaf      = block;
        _reader->in_inline = 1u;
    }
    else
    {
        _reader->leaving = 1u;
    }

    return (int)D_PARSE_COMMONMARK_EVENT_ENTER;
}

/**
 * @brief Stops the reader where a node would nest past its limit.
 *
 * @param[in,out] _reader  the reader.
 * @param[in]     _span    where the node stands.
 * @return D_PARSE_COMMONMARK_EVENT_ERROR.
 */
static
int
d_internal_cm_too_deep(
    struct dj_parse_commonmark_reader* _reader,
    struct dj_parse_span               _span
)
{
    struct dj_parse_diag_fact fact =
        d_parse_diag_fact_unsigned("limit",
                                   (unsigned long)_reader->depth_max);
    d_internal_cm_report(_reader,
                         (int)D_PARSE_SEVERITY_FATAL,
                         (uint16_t)D_PARSE_COMMONMARK_DIAG_TOO_DEEP,
                         _span,
                         &fact);
    _reader->state = (uint8_t)D_INTERNAL_CM_FAILED;

    return (int)D_PARSE_COMMONMARK_EVENT_ERROR;
}

/*
d_parse_commonmark_reader_init
  A reader over a source, nothing read yet.
*/
void
d_parse_commonmark_reader_init(
    struct dj_parse_commonmark_reader* _reader,
    const struct dj_source*            _source,
    struct dj_parse_diag_sink*         _sink,
    unsigned                           _options
)
{
    memset(_reader,
           0,
           sizeof(*_reader));
    _reader->source    = _source;
    _reader->sink      = _sink;
    _reader->options   = _options;
    _reader->depth_max = (uint32_t)D_CFG_PARSE_COMMONMARK_DEPTH_MAX;
    _reader->state     = (uint8_t)D_INTERNAL_CM_FRESH;

    return;
}

/*
d_parse_commonmark_reader_storage
  The caller's storage, which the reader then uses alone.
*/
void
d_parse_commonmark_reader_storage(
    struct dj_parse_commonmark_reader* _reader,
    void*                              _buffer,
    uint32_t                           _capacity
)
{
    // only before the first event, and only storage that holds a chunk
    if ( (_reader->state != (uint8_t)D_INTERNAL_CM_FRESH) ||
         (_reader->chunks != NULL) )
    {
        return;
    }

    _reader->buffer          = NULL;
    _reader->buffer_capacity = 0u;

    // no buffer: the reader keeps to the heap, where it may
    if (_buffer == NULL)
    {
        return;
    }

    // the chunk begins where any member may be aligned
    const uintptr_t at   = (uintptr_t)_buffer;
    const uint32_t  skip = (uint32_t)((8u - (at & 7u)) & 7u);

    // a buffer too small for one chunk's header and a byte
    if ( (_capacity < skip) ||
         (_capacity - skip <= (uint32_t)sizeof(struct dj_internal_cm_chunk)) )
    {
        return;
    }

    _reader->buffer          = _buffer;
    _reader->buffer_capacity = _capacity;
    _reader->chunks          =
        d_internal_cm_chunk_make((uint8_t*)_buffer + skip,
                                 (_capacity - skip) & ~7u,
                                 0u);

    return;
}

/*
d_parse_commonmark_reader_depth
  A lower limit on nesting for one reader.
*/
void
d_parse_commonmark_reader_depth(
    struct dj_parse_commonmark_reader* _reader,
    uint32_t                           _limit
)
{
    // only before the first event; 0 or past the knob is the knob
    if (_reader->state != (uint8_t)D_INTERNAL_CM_FRESH)
    {
        return;
    }

    _reader->depth_max = ( (_limit == 0u) ||
                           (_limit > (uint32_t)
                                     D_CFG_PARSE_COMMONMARK_DEPTH_MAX) )
                         ? (uint32_t)D_CFG_PARSE_COMMONMARK_DEPTH_MAX
                         : _limit;

    // the limit is at least the document and one block
    if (_reader->depth_max < 2u)
    {
        _reader->depth_max = 2u;
    }

    return;
}

/*
d_parse_commonmark_next
  The next event: the blocks read on the first call, then one node's event
each call.
*/
int
d_parse_commonmark_next(
    struct dj_parse_commonmark_reader* _reader,
    struct dj_parse_commonmark_event*  _event
)
{
    struct dj_parse_commonmark_event  spare = {0};
    struct dj_parse_commonmark_event* event = (_event != NULL) ? _event
                                                               : &spare;
    int                               kind  = 0;

    memset(event,
           0,
           sizeof(*event));

    // the first call reads the blocks, and the definitions with them
    if ( (_reader->state == (uint8_t)D_INTERNAL_CM_FRESH) &&
         (d_internal_cm_read_blocks(_reader)) )
    {
        _reader->state = (uint8_t)D_INTERNAL_CM_READY;
        _reader->at    = _reader->document;
    }

    // a failed reader gives its error again
    if (_reader->state == (uint8_t)D_INTERNAL_CM_FAILED)
    {
        event->kind = (uint8_t)D_PARSE_COMMONMARK_EVENT_ERROR;

        return (int)D_PARSE_COMMONMARK_EVENT_ERROR;
    }

    // past the document's end, the end
    if ( (_reader->state == (uint8_t)D_INTERNAL_CM_DONE) ||
         (_reader->at == NULL) )
    {
        _reader->state = (uint8_t)D_INTERNAL_CM_DONE;
        event->kind    = (uint8_t)D_PARSE_COMMONMARK_EVENT_END;

        return (int)D_PARSE_COMMONMARK_EVENT_END;
    }

    kind = (_reader->in_inline != 0u)
           ? d_internal_cm_step_inline(_reader,
                                       event)
           : d_internal_cm_step_block(_reader,
                                      event);

    // a node past the nesting limit stops the reader
    if ( (kind == (int)D_PARSE_COMMONMARK_EVENT_ENTER) &&
         (event->depth + 1u > _reader->depth_max) )
    {
        return d_internal_cm_too_deep(_reader,
                                      event->span);
    }

    // an error stops the reader for good
    if (kind == (int)D_PARSE_COMMONMARK_EVENT_ERROR)
    {
        memset(event,
               0,
               sizeof(*event));
        event->kind = (uint8_t)D_PARSE_COMMONMARK_EVENT_ERROR;
    }

    return kind;
}

/*
d_parse_commonmark_reader_release
  The heap's chunks given back; the reader can read no more.
*/
void
d_parse_commonmark_reader_release(
    struct dj_parse_commonmark_reader* _reader
)
{
    // nothing to release
    if (_reader == NULL)
    {
        return;
    }

#if (D_INTERNAL_PARSE_COMMONMARK_HEAP == 1)
    // each chunk from the heap goes back to it
    struct dj_internal_cm_chunk* chunk =
        (struct dj_internal_cm_chunk*)_reader->chunks;

    // each chunk, until the last
    while (chunk != NULL)
    {
        struct dj_internal_cm_chunk* const next = chunk->next;

        // a chunk the caller gave stays the caller's
        if (chunk->heap != 0u)
        {
            free(chunk);
        }

        chunk = next;
    }
#endif

    _reader->chunks     = NULL;
    _reader->document   = NULL;
    _reader->references = NULL;
    _reader->at         = NULL;
    _reader->leaf       = NULL;
    _reader->state      = (uint8_t)D_INTERNAL_CM_DONE;

    return;
}

/*
d_parse_commonmark_node_name
  A node's name, as the specification's tree spells it.
*/
const char*
d_parse_commonmark_node_name(
    int _node
)
{
    // dj_internal_cm_names
    //   constant: each node's name, by its value.
    static const char* const dj_internal_cm_names[] =
    {
        "none", "document", "block_quote", "list", "item", "code_block",
        "html_block", "paragraph", "heading", "thematic_break", "text",
        "softbreak", "linebreak", "code", "html_inline", "emph", "strong",
        "link", "image"
    };

    // a number no node has
    if ( (_node < 0) ||
         (_node > (int)D_PARSE_COMMONMARK_NODE_IMAGE) )
    {
        return "none";
    }

    return dj_internal_cm_names[_node];
}
