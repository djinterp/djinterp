/*******************************************************************************
* djinterp [net]                                                          imap.c
*
* Definitions for the IMAP common module declared in `imap.h`.
*   Everything here is a pure function of its arguments: no allocation, no I/O,
* no global mutable state, and no locale dependence. Parsers return views into
* the caller's input; writers stream through a small stack buffer into a sink,
* so neither side ever sizes or copies a whole string.
*   Only the backend queries consult env_imap.h. The codecs are identical on
* every build, which is what lets every backend share them.
*
*
* path:      /src/djinterp/modules/net/c/imap/imap.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.09.26
*                                                            revised: 2026.12.15
*******************************************************************************/
#include "../../../../../../inc/djinterp/modules/net/c/imap/imap.h"  // corresponding header
// std
#include <stdbool.h>  // bool, true, false
#include <stddef.h>   // size_t, NULL, offsetof
#include <string.h>   // memchr, memcmp, memcpy, strchr, strlen
// djinterp
#include "../../../../../../inc/djinterp/c/djinterp.h"  // framework root
#include "../../../../../../inc/djinterp/c/util/sink_common.h"  // d_sink_emit
#include "../../../../../../inc/djinterp/modules/net/env/imap/env_imap.h"  // D_ENV_IMAP_*
#include "../../../../../../inc/djinterp/modules/net/c/net_common.h"  // d_net_ascii_*
#include "../../../../../../inc/djinterp/modules/net/c/codec/codec_base64.h"  // d_net_base64_*
// re_std
#include "../../../../../../inc/re_std/c/cstdint/dstdint.h"  // int32_t,
                                                             // int64_t,
                                                             // uint16_t,
                                                             // uint32_t,
                                                             // uint64_t,
                                                             // INT64_C,
                                                             // UINT64_C,
                                                             // UINT32_MAX,
                                                             // UINT64_MAX


// imap.h restates env_imap.h's backend identifiers rather than include the
// detection layer; these make the identity a checked fact, not a comment
D_STATIC_ASSERT(D_IMAP_BACKEND_NONE == D_ENV_IMAP_BACKEND_NONE,
                "dj_imap_backend must mirror D_ENV_IMAP_BACKEND_NONE");
D_STATIC_ASSERT(D_IMAP_BACKEND_NATIVE == D_ENV_IMAP_BACKEND_NATIVE,
                "dj_imap_backend must mirror D_ENV_IMAP_BACKEND_NATIVE");
D_STATIC_ASSERT(D_IMAP_BACKEND_CURL == D_ENV_IMAP_BACKEND_CURL,
                "dj_imap_backend must mirror D_ENV_IMAP_BACKEND_CURL");
D_STATIC_ASSERT(D_IMAP_BACKEND_LIBETPAN == D_ENV_IMAP_BACKEND_LIBETPAN,
                "dj_imap_backend must mirror D_ENV_IMAP_BACKEND_LIBETPAN");
D_STATIC_ASSERT(D_IMAP_BACKEND_MAILUTILS == D_ENV_IMAP_BACKEND_MAILUTILS,
                "dj_imap_backend must mirror D_ENV_IMAP_BACKEND_MAILUTILS");
D_STATIC_ASSERT(D_IMAP_BACKEND_VMIME == D_ENV_IMAP_BACKEND_VMIME,
                "dj_imap_backend must mirror D_ENV_IMAP_BACKEND_VMIME");

// every set type holds one bit per enumerator of its vocabulary
D_STATIC_ASSERT(D_IMAP_AUTH_COUNT <= 32,
                "mechanism sets are uint32_t: one bit per mechanism");
D_STATIC_ASSERT(D_IMAP_CAPABILITY_COUNT <= 64,
                "capability sets are uint64_t: one bit per capability");
D_STATIC_ASSERT(D_IMAP_FLAG_COUNT <= 32,
                "flag sets are uint32_t: one bit per flag");
D_STATIC_ASSERT(D_IMAP_MAILBOX_ATTRIBUTE_COUNT <= 32,
                "attribute sets are uint32_t: one bit per attribute");
D_STATIC_ASSERT(D_IMAP_STATUS_ITEM_COUNT <= 32,
                "STATUS item sets are uint32_t: one bit per item");

// the tag and sequence-set code rely on these properties of their constants
D_STATIC_ASSERT(D_IMAP_TAG_CAPACITY >= D_IMAP_TAG_PREFIX_MAX + 10 + 1,
                "a tag needs its prefix, ten counter digits, and a NUL");
D_STATIC_ASSERT(D_IMAP_SEQ_STAR == 0,
                "\"*\" must be the one value no sequence number or UID takes");

// internal helpers: ASCII

/*
d_imap_internal_is_digit
  An ASCII decimal digit, as the scanners' predicates take an octet: the
codec's class, which never consults the locale as isdigit() would.
*/
D_STATIC
bool
d_imap_internal_is_digit(
    unsigned char _c
)
{
    return d_net_ascii_is_digit((char)_c);
}

/*
d_imap_internal_is_atom_char
  ATOM-CHAR: printable US-ASCII other than the space and the atom-specials
( ) { % * " \ ], per RFC 9051. Octets above 0x7F are excluded; the writers
never put them in an atom, and the lexer admits them on its own terms.
*/
D_STATIC
bool
d_imap_internal_is_atom_char(
    unsigned char _c
)
{
    // controls, space and DEL end an atom
    if ( (_c <= 0x20) ||
         (_c >= 0x7F) )
    {
        return false;
    }

    return (strchr("(){%*\"\\]",
                   _c) == NULL);
}

/*
d_imap_internal_is_astring_char
  ASTRING-CHAR: an ATOM-CHAR or "]", which an astring admits even though an
atom does not.
*/
D_STATIC
bool
d_imap_internal_is_astring_char(
    unsigned char _c
)
{
    return ( (_c == ']') ||
             (d_imap_internal_is_atom_char(_c)) );
}

/*
d_imap_internal_is_tag_char
  A tag is 1*<any ASTRING-CHAR except "+">; the "+" is reserved because a line
beginning with it is a continuation request.
*/
D_STATIC
bool
d_imap_internal_is_tag_char(
    unsigned char _c
)
{
    return ( (_c != '+') &&
             (d_imap_internal_is_astring_char(_c)) );
}

/*
d_imap_internal_is_space
  The one separator IMAP puts between tokens.
*/
D_STATIC
bool
d_imap_internal_is_space(
    unsigned char _c
)
{
    return (_c == ' ');
}

// dj_imap_internal_octet_test
//   type: a character-class predicate, for the scanning helpers.
typedef bool (*dj_imap_internal_octet_test)(unsigned char _c);

// internal helpers: spans and numbers

/*
d_imap_internal_text_is_valid
  A span is usable when it has data or claims none; a NULL pointer with a
nonzero length is the one malformed shape, and every public entry point
rejects it before reading.
*/
D_STATIC
bool
d_imap_internal_text_is_valid(
    struct dj_pack_text _text
)
{
    return ( (_text.data != NULL) ||
             (_text.length == 0) );
}

/*
d_imap_internal_span
  The view [_start, _end) of a buffer. Callers guarantee the order of the
bounds. A NULL buffer (only ever empty) stays NULL rather than being offset,
since even a zero offset from a null pointer is undefined in C.
*/
D_STATIC
struct dj_pack_text
d_imap_internal_span(
    const char* _data,
    size_t      _start,
    size_t      _end
)
{
    struct dj_pack_text span = { 0 };

    span.data   = (_data != NULL) ? (_data + _start) : NULL;
    span.length = _end - _start;

    return span;
}

/**
 * @brief Parses an all-digit span, refusing a value above `_max` before it
 *        could wrap.
 *
 * @param[in]  _text   the span.
 * @param[in]  _max    the greatest value, at least 9.
 * @param[out] _value  the value.
 * @return D_IMAP_OK; D_IMAP_ERROR_MALFORMED for an empty span or one with a
 *         non-digit; or D_IMAP_ERROR_RANGE above `_max`.
 *
 * Parses an all-digit span, refusing any value above `_max` before the
 * multiplication that would exceed it, so the accumulator never wraps. `_max`
 * is at least 9 at every call site, so `_max - digit` cannot wrap either.
 */
D_STATIC
enum dj_imap_error
d_imap_internal_parse_decimal(
    struct dj_pack_text _text,
    uint64_t            _max,
    uint64_t*           _value
)
{
    uint64_t value = 0;

    // an empty number is no number
    if (_text.length == 0)
    {
        return D_IMAP_ERROR_MALFORMED;
    }

    // digit by digit, each checked against the limit
    for (size_t i = 0; i < _text.length; ++i)
    {
        const unsigned char c = (unsigned char)_text.data[i];

        if (!d_imap_internal_is_digit(c))
        {
            return D_IMAP_ERROR_MALFORMED;
        }

        // refuse before multiplying, so the accumulator never wraps
        if (value > (_max - (uint64_t)(c - '0')) / 10u)
        {
            return D_IMAP_ERROR_RANGE;
        }

        value = (value * 10u) + (uint64_t)(c - '0');
    }

    *_value = value;

    return D_IMAP_OK;
}

/*
d_imap_internal_format_decimal
  Writes a value's decimal digits into `_digits`, which holds 20 (the most a
uint64_t needs), zero-padded on the left to `_width` (at most 20). Digits come
out least significant first, so they are generated into scratch space and
reversed into place. Returns the digit count.
*/
D_STATIC
size_t
d_imap_internal_format_decimal(
    char     _digits[20],
    uint64_t _value,
    size_t   _width
)
{
    char   reversed[20];  // filled before it is read
    size_t count = 0;

    // generate the digits, least significant first
    do
    {
        reversed[count] = (char)('0' + (int)(_value % 10u));
        _value         /= 10u;
        ++count;
    } while (_value != 0u);

    // pad with zeros to the requested width
    while ( (count < _width) &&
            (count < sizeof(reversed)) )
    {
        reversed[count] = '0';
        ++count;
    }

    // reverse into the caller's array
    for (size_t i = 0; i < count; ++i)
    {
        _digits[i] = reversed[count - 1 - i];
    }

    return count;
}

/*
d_imap_internal_append_decimal
  Appends a value's digits to a line being assembled in a fixed buffer and
advances `*_used`. Each caller sizes its buffer for the widest line it builds.
*/
D_STATIC
void
d_imap_internal_append_decimal(
    char*    _buffer,
    size_t*  _used,
    uint64_t _value,
    size_t   _width
)
{
    char         digits[20];  // filled before it is read
    const size_t count = d_imap_internal_format_decimal(digits,
                                                        _value,
                                                        _width);

    memcpy(_buffer + *_used,
           digits,
           count);
    *_used += count;

    return;
}

// internal helpers: output

/**
 * @brief Emits bytes to a sink, all or none.
 *
 * @param[in] _sink  the sink.
 * @param[in] _data  the bytes.
 * @param[in] _size  how many.
 * @return D_IMAP_OK, or D_IMAP_ERROR_SINK when the sink refuses.
 *
 * The one place a sink's refusal becomes D_IMAP_ERROR_SINK. d_sink_emit takes
 * all of the bytes or none, so there is no partial count to report.
 */
D_STATIC
enum dj_imap_error
d_imap_internal_emit(
    struct dj_pack_sink _sink,
    const void*         _data,
    size_t              _size
)
{
    // a sink that refuses fails the write
    if (!d_sink_emit(_sink,
                     _data,
                     _size))
    {
        return D_IMAP_ERROR_SINK;
    }

    return D_IMAP_OK;
}

/**
 * @brief Emits bytes only when nothing has failed yet.
 *
 * @param[in] _error  the outcome so far.
 * @param[in] _sink   the sink.
 * @param[in] _data   the bytes.
 * @param[in] _size   how many.
 * @return `_error` when it is a failure; else the emission's outcome.
 *
 * Emits only if nothing has failed yet, and otherwise passes the earlier error
 * through. Chaining writes through it keeps a writer to one check at the end,
 * and the first failure is the one reported.
 */
D_STATIC
enum dj_imap_error
d_imap_internal_emit_after(
    enum dj_imap_error  _error,
    struct dj_pack_sink _sink,
    const void*         _data,
    size_t              _size
)
{
    // an earlier failure stands; nothing more goes out
    if (_error != D_IMAP_OK)
    {
        return _error;
    }

    return d_imap_internal_emit(_sink,
                                _data,
                                _size);
}

// dj_imap_internal_writer
//   struct: one buffered write in progress. Output gathers on the stack and
// reaches the sink in blocks, so a codec that produces a character at a time
// does not cost a sink call per character. The first failure sticks in `error`,
// and later operations become no-ops that preserve it.
struct dj_imap_internal_writer
{
    struct dj_pack_sink sink;
    enum dj_imap_error  error;
    size_t              used;
    char                buffer[128];
};

/*
d_imap_internal_writer_init
  Starts a write with an empty buffer and no error.
*/
D_STATIC
void
d_imap_internal_writer_init(
    struct dj_imap_internal_writer* _writer,
    struct dj_pack_sink             _sink
)
{
    _writer->sink  = _sink;
    _writer->error = D_IMAP_OK;
    _writer->used  = 0;

    return;
}

/*
d_imap_internal_writer_flush
  Hands the buffer to the sink and empties it. After a failure the buffer is
discarded unsent, which is safe because the error already dooms the write.
*/
D_STATIC
void
d_imap_internal_writer_flush(
    struct dj_imap_internal_writer* _writer
)
{
    _writer->error = d_imap_internal_emit_after(_writer->error,
                                                _writer->sink,
                                                _writer->buffer,
                                                _writer->used);
    _writer->used  = 0;

    return;
}

/*
d_imap_internal_writer_put
  Appends one character, flushing first when the buffer is full.
*/
D_STATIC
void
d_imap_internal_writer_put(
    struct dj_imap_internal_writer* _writer,
    char                            _c
)
{
    // a full buffer goes to the sink before the next octet
    if (_writer->used == sizeof(_writer->buffer))
    {
        d_imap_internal_writer_flush(_writer);
    }

    _writer->buffer[_writer->used] = _c;
    ++_writer->used;

    return;
}

/*
d_imap_internal_writer_write
  Appends a run of characters through the same path as single ones, so the
buffer boundary needs no special case.
*/
D_STATIC
void
d_imap_internal_writer_write(
    struct dj_imap_internal_writer* _writer,
    const char*                     _data,
    size_t                          _length
)
{
    for (size_t i = 0; i < _length; ++i)
    {
        d_imap_internal_writer_put(_writer,
                                   _data[i]);
    }

    return;
}

/*
d_imap_internal_writer_decimal
  Appends a value in decimal, unpadded.
*/
D_STATIC
void
d_imap_internal_writer_decimal(
    struct dj_imap_internal_writer* _writer,
    uint64_t                        _value
)
{
    char         digits[20];  // filled before it is read
    const size_t count = d_imap_internal_format_decimal(digits,
                                                        _value,
                                                        1);

    d_imap_internal_writer_write(_writer,
                                 digits,
                                 count);

    return;
}

/**
 * @brief Flushes what remains, and reports the write's outcome.
 *
 * @param[in,out] _writer  the writer.
 * @return D_IMAP_OK, or the first failure.
 *
 * Flushes what remains and reports the write's outcome: the first failure, or
 * none.
 */
D_STATIC
enum dj_imap_error
d_imap_internal_writer_finish(
    struct dj_imap_internal_writer* _writer
)
{
    d_imap_internal_writer_flush(_writer);

    return _writer->error;
}

// internal helpers: UTF-8

// dj_imap_internal_utf8_row
//   struct: one row of the strict UTF-8 decoding table (RFC 3629 section 4):
// the lead octets it covers, the sequence length, and the range the SECOND
// octet must fall in. Narrowing that range for the leads E0, ED, F0, and F4 is
// what excludes overlong forms, surrogates, and values above U+10FFFF without
// decoding first; every later octet is simply 80..BF.
struct dj_imap_internal_utf8_row
{
    unsigned char first;   // the lowest lead octet of the row
    unsigned char last;    // the highest lead octet of the row
    unsigned char count;   // octets in the whole sequence
    unsigned char low;     // the lowest permitted second octet
    unsigned char high;    // the highest permitted second octet
};

// dj_imap_internal_utf8_rows
//   table: every valid multi-octet lead, in ascending order.
static const struct dj_imap_internal_utf8_row dj_imap_internal_utf8_rows[] =
{
    { 0xC2, 0xDF, 2, 0x80, 0xBF },
    { 0xE0, 0xE0, 3, 0xA0, 0xBF },  // no overlong three-octet forms
    { 0xE1, 0xEC, 3, 0x80, 0xBF },
    { 0xED, 0xED, 3, 0x80, 0x9F },  // no surrogates
    { 0xEE, 0xEF, 3, 0x80, 0xBF },
    { 0xF0, 0xF0, 4, 0x90, 0xBF },  // no overlong four-octet forms
    { 0xF1, 0xF3, 4, 0x80, 0xBF },
    { 0xF4, 0xF4, 4, 0x80, 0x8F }   // nothing above U+10FFFF
};

/*
d_imap_internal_utf8_next
  Decodes one scalar value from non-empty input, returning the octets it used,
or 0 for an invalid or truncated sequence. The lead's row fixes the length and
the second octet's range; the lead contributes its low (7 - count) bits.
*/
D_STATIC
size_t
d_imap_internal_utf8_next(
    const unsigned char* _data,
    size_t               _length,
    uint32_t*            _code_point
)
{
    const size_t                            rows  =
        D_ARRAY_STATIC_SIZE(dj_imap_internal_utf8_rows);
    const struct dj_imap_internal_utf8_row* row   = NULL;
    uint32_t                                value = 0;

    // US-ASCII stands for itself
    if (_data[0] < 0x80)
    {
        *_code_point = _data[0];

        return 1;
    }

    // find the lead's row; an octet in none of them never begins a sequence
    for (size_t i = 0; i < rows; ++i)
    {
        // the lead octet's row says how long the sequence is
        if ( (_data[0] >= dj_imap_internal_utf8_rows[i].first) &&
             (_data[0] <= dj_imap_internal_utf8_rows[i].last) )
        {
            row = &dj_imap_internal_utf8_rows[i];

            break;
        }
    }

    if ( (!row) ||
         (_length < row->count) ||
         (_data[1] < row->low) ||
         (_data[1] > row->high) )
    {
        return 0;
    }

    // accumulate six bits per continuation octet
    value = (uint32_t)(_data[0] & (0x7Fu >> row->count));

    for (size_t i = 1; i < row->count; ++i)
    {
        // each continuation octet is 10xxxxxx
        if ( (_data[i] < 0x80) ||
             (_data[i] > 0xBF) )
        {
            return 0;
        }

        value = (value << 6) | (uint32_t)(_data[i] & 0x3Fu);
    }

    *_code_point = value;

    return row->count;
}

/*
d_imap_internal_utf8_is_valid
  Whether a whole span is strict UTF-8, walking it one sequence at a time.
*/
D_STATIC
bool
d_imap_internal_utf8_is_valid(
    struct dj_pack_text _text
)
{
    const unsigned char* data     = (const unsigned char*)_text.data;
    size_t               position = 0;

    // sequence by sequence, to the end of the text
    while (position < _text.length)
    {
        uint32_t     code_point = 0;
        const size_t used       =
            d_imap_internal_utf8_next(data + position,
                                      _text.length - position,
                                      &code_point);

        // an octet that starts no valid sequence
        if (used == 0)
        {
            return false;
        }

        position += used;
    }

    return true;
}

/*
d_imap_internal_writer_utf8
  Appends one scalar value in UTF-8. Callers pass only scalar values: never a
surrogate, never above U+10FFFF.
*/
D_STATIC
void
d_imap_internal_writer_utf8(
    struct dj_imap_internal_writer* _writer,
    uint32_t                        _code_point
)
{
    char   octets[4];  // filled before it is read
    size_t count = 0;

    // ASCII is one octet; the rest as many as the code point needs
    if (_code_point < 0x80u)
    {
        octets[0] = (char)_code_point;
        count     = 1;
    }
    else if (_code_point < 0x800u)
    {
        octets[0] = (char)(0xC0u | (_code_point >> 6));
        octets[1] = (char)(0x80u | (_code_point & 0x3Fu));
        count     = 2;
    }
    else if (_code_point < 0x10000u)
    {
        octets[0] = (char)(0xE0u | (_code_point >> 12));
        octets[1] = (char)(0x80u | ((_code_point >> 6) & 0x3Fu));
        octets[2] = (char)(0x80u | (_code_point & 0x3Fu));
        count     = 3;
    }
    else
    {
        octets[0] = (char)(0xF0u | (_code_point >> 18));
        octets[1] = (char)(0x80u | ((_code_point >> 12) & 0x3Fu));
        octets[2] = (char)(0x80u | ((_code_point >> 6) & 0x3Fu));
        octets[3] = (char)(0x80u | (_code_point & 0x3Fu));
        count     = 4;
    }

    d_imap_internal_writer_write(_writer,
                                 octets,
                                 count);

    return;
}

// internal helpers: name tables

/*
d_imap_internal_table_name
  Indexes a name table by enumerator value, answering `_fallback` outside it.
Every table is sized by a static assertion against its COUNT constant, so an
in-range value always has an entry.
*/
D_STATIC
const char*
d_imap_internal_table_name(
    const char* const* _table,
    size_t             _count,
    int                _value,
    const char*        _fallback
)
{
    // a value outside the table gets the fallback
    if ( (_value < 0) ||
         ((size_t)_value >= _count) )
    {
        return _fallback;
    }

    return _table[_value];
}

/*
d_imap_internal_table_find
  The inverse: a case-insensitive linear search, skipping empty entries, which
stand for values without a wire name. The vocabularies are small enough that a
scan beats any index built for them.
*/
D_STATIC
bool
d_imap_internal_table_find(
    const char* const*  _table,
    size_t              _count,
    struct dj_pack_text _name,
    size_t*             _index
)
{
    for (size_t i = 0; i < _count; ++i)
    {
        // an empty entry names nothing; the rest compare without case
        if ( (_table[i][0] != '\0') &&
             (d_net_ascii_ieq_cstr(_name,
                                   _table[i])) )
        {
            *_index = i;

            return true;
        }
    }

    return false;
}

// dj_imap_internal_backend_names
//   table: the backend names, indexed by dj_imap_backend; the spellings of
// D_ENV_IMAP_BACKEND_NAME.
static const char* const dj_imap_internal_backend_names[] =
{
    "none", "native", "libcurl", "libetpan", "GNU Mailutils", "VMime"
};

D_STATIC_ASSERT(D_ARRAY_STATIC_SIZE(dj_imap_internal_backend_names) ==
                    D_IMAP_BACKEND_COUNT,
                "one name per backend");

// dj_imap_internal_backend_available
//   table: whether this translation unit's environment could build each
// backend, indexed by dj_imap_backend. Evaluated as C, so VMime reads 0.
static const bool dj_imap_internal_backend_available[] =
{
    false,
    (D_ENV_IMAP_CAN_NATIVE != 0),
    (D_ENV_IMAP_CURL_AVAILABLE != 0),
    (D_ENV_IMAP_LIBETPAN_AVAILABLE != 0),
    (D_ENV_IMAP_MAILUTILS_AVAILABLE != 0),
    (D_ENV_IMAP_VMIME_AVAILABLE != 0)
};

D_STATIC_ASSERT(D_ARRAY_STATIC_SIZE(dj_imap_internal_backend_available) ==
                    D_IMAP_BACKEND_COUNT,
                "one availability answer per backend");

/*
d_imap_backend_name
  A table lookup; the table repeats env_imap.h's spellings so that a name
printed from C matches one printed from the preprocessor.
*/
const char*
d_imap_backend_name(
    enum dj_imap_backend _backend
)
{
    return d_imap_internal_table_name(dj_imap_internal_backend_names,
                                      D_IMAP_BACKEND_COUNT,
                                      (int)_backend,
                                      "unknown");
}

/*
d_imap_backend_is_available
  Reads a table the preprocessor filled when this file was compiled; nothing
is probed at run time.
*/
bool
d_imap_backend_is_available(
    enum dj_imap_backend _backend
)
{
    // no such backend
    if ((unsigned)_backend >= D_IMAP_BACKEND_COUNT)
    {
        return false;
    }

    return dj_imap_internal_backend_available[_backend];
}

/*
d_imap_backend_default
  env_imap.h's choice, converted by the identity the assertions above prove.
*/
enum dj_imap_backend
d_imap_backend_default(void)
{
    return (enum dj_imap_backend)D_ENV_IMAP_BACKEND;
}

// dj_imap_internal_error_names
//   table: each error's enumerator suffix, lower-cased, indexed by
// dj_imap_error.
static const char* const dj_imap_internal_error_names[] =
{
    "ok",
    "invalid_argument", "sink", "buffer_too_small", "malformed",
    "incomplete", "range", "encoding", "limit",
    "state", "unsupported", "security", "auth",
    "no", "bad", "bye", "protocol",
    "resolve", "connect", "tls", "timed_out", "closed", "transport",
    "out_of_memory", "unknown"
};

D_STATIC_ASSERT(D_ARRAY_STATIC_SIZE(dj_imap_internal_error_names) ==
                    D_IMAP_ERROR_COUNT,
                "one name per error");

// dj_imap_internal_error_messages
//   table: a short sentence for each error, indexed by dj_imap_error.
static const char* const dj_imap_internal_error_messages[] =
{
    "no error",
    "invalid argument",
    "the output sink refused the data",
    "an output array is too small",
    "malformed IMAP syntax",
    "the input ended before the item was complete",
    "a number or field is out of range",
    "invalid UTF-8 or modified UTF-7",
    "a configured limit was exceeded",
    "the command is not valid in the current state",
    "not supported by this build, backend, or server",
    "refused by the connection security policy",
    "authentication failed",
    "the server rejected the command (NO)",
    "the server reported a protocol error (BAD)",
    "the server closed the session (BYE)",
    "the server's response violated the protocol",
    "host name resolution failed",
    "could not connect to the server",
    "TLS negotiation or certificate verification failed",
    "the operation timed out",
    "the connection closed unexpectedly",
    "transport I/O failed",
    "out of memory",
    "internal error"
};

D_STATIC_ASSERT(D_ARRAY_STATIC_SIZE(dj_imap_internal_error_messages) ==
                    D_IMAP_ERROR_COUNT,
                "one message per error");

/*
d_imap_error_name
  A table lookup.
*/
const char*
d_imap_error_name(
    enum dj_imap_error _error
)
{
    return d_imap_internal_table_name(dj_imap_internal_error_names,
                                      D_IMAP_ERROR_COUNT,
                                      (int)_error,
                                      "unknown");
}

/*
d_imap_error_message
  A table lookup.
*/
const char*
d_imap_error_message(
    enum dj_imap_error _error
)
{
    return d_imap_internal_table_name(dj_imap_internal_error_messages,
                                      D_IMAP_ERROR_COUNT,
                                      (int)_error,
                                      "unknown");
}

/*
d_imap_error_is_server
  The three errors that relay what the server said. PROTOCOL is excluded: the
server did not report it, the client diagnosed it.
*/
bool
d_imap_error_is_server(
    enum dj_imap_error _error
)
{
    return ( (_error == D_IMAP_ERROR_NO) ||
             (_error == D_IMAP_ERROR_BAD) ||
             (_error == D_IMAP_ERROR_BYE) );
}

/*
d_imap_error_is_transport
  The transport group is contiguous by construction, so this is a range test.
*/
bool
d_imap_error_is_transport(
    enum dj_imap_error _error
)
{
    return ( (_error >= D_IMAP_ERROR_RESOLVE) &&
             (_error <= D_IMAP_ERROR_TRANSPORT) );
}

/*
d_imap_error_to_net
  One case per enumerator and no default, so the compiler reports a missing
case; the groups follow net.h's rules. A value outside the enum is UNKNOWN.
*/
enum dj_net_error
d_imap_error_to_net(
    enum dj_imap_error _error
)
{
    // each IMAP error to the net error that means the same
    switch (_error)
    {
        case D_IMAP_OK:
            return D_NET_OK;
        case D_IMAP_ERROR_INVALID_ARGUMENT:
        case D_IMAP_ERROR_BUFFER_TOO_SMALL:
        case D_IMAP_ERROR_STATE:
            return D_NET_ERROR_INVALID_ARGUMENT;
        case D_IMAP_ERROR_MALFORMED:
        case D_IMAP_ERROR_RANGE:
        case D_IMAP_ERROR_ENCODING:
        case D_IMAP_ERROR_BAD:
        case D_IMAP_ERROR_PROTOCOL:
        case D_IMAP_ERROR_TLS:
            return D_NET_ERROR_PROTOCOL;
        case D_IMAP_ERROR_LIMIT:
            return D_NET_ERROR_MESSAGE_TOO_LARGE;
        case D_IMAP_ERROR_RESOLVE:
            return D_NET_ERROR_HOST_NOT_FOUND;
        case D_IMAP_ERROR_CONNECT:
            return D_NET_ERROR_CONNECTION_REFUSED;
        case D_IMAP_ERROR_BYE:
        case D_IMAP_ERROR_CLOSED:
            return D_NET_ERROR_CLOSED;
        case D_IMAP_ERROR_INCOMPLETE:
            return D_NET_ERROR_WOULD_BLOCK;
        case D_IMAP_ERROR_TIMED_OUT:
            return D_NET_ERROR_TIMED_OUT;
        case D_IMAP_ERROR_OUT_OF_MEMORY:
            return D_NET_ERROR_OUT_OF_MEMORY;
        case D_IMAP_ERROR_SECURITY:
        case D_IMAP_ERROR_AUTH:
            return D_NET_ERROR_ACCESS_DENIED;
        case D_IMAP_ERROR_SINK:
        case D_IMAP_ERROR_UNSUPPORTED:
        case D_IMAP_ERROR_NO:
        case D_IMAP_ERROR_TRANSPORT:
        case D_IMAP_ERROR_UNKNOWN:
            return D_NET_ERROR_UNKNOWN;
    }

    return D_NET_ERROR_UNKNOWN;
}

// dj_imap_internal_state_names
//   table: the state descriptions, indexed by dj_imap_state.
static const char* const dj_imap_internal_state_names[] =
{
    "disconnected", "not authenticated", "authenticated", "selected", "logout"
};

D_STATIC_ASSERT(D_ARRAY_STATIC_SIZE(dj_imap_internal_state_names) ==
                    D_IMAP_STATE_COUNT,
                "one name per state");

// dj_imap_internal_command_names
//   table: the command keywords, indexed by dj_imap_command; the empty first
// entry stands for D_IMAP_COMMAND_UNKNOWN.
static const char* const dj_imap_internal_command_names[] =
{
    "",
    "CAPABILITY", "NOOP", "LOGOUT", "ID",
    "STARTTLS", "AUTHENTICATE", "LOGIN",
    "ENABLE", "SELECT", "EXAMINE", "CREATE", "DELETE", "RENAME", "SUBSCRIBE",
    "UNSUBSCRIBE", "LIST", "LSUB", "NAMESPACE", "STATUS", "APPEND", "IDLE",
    "CHECK", "CLOSE", "UNSELECT", "EXPUNGE", "SEARCH", "FETCH", "STORE",
    "COPY", "MOVE", "UID", "SORT", "THREAD"
};

D_STATIC_ASSERT(D_ARRAY_STATIC_SIZE(dj_imap_internal_command_names) ==
                    D_IMAP_COMMAND_COUNT,
                "one keyword per command");

/*
d_imap_state_name
  A table lookup.
*/
const char*
d_imap_state_name(
    enum dj_imap_state _state
)
{
    return d_imap_internal_table_name(dj_imap_internal_state_names,
                                      D_IMAP_STATE_COUNT,
                                      (int)_state,
                                      "unknown");
}

/*
d_imap_command_name
  A table lookup; UNKNOWN's entry is already the empty string.
*/
const char*
d_imap_command_name(
    enum dj_imap_command _command
)
{
    return d_imap_internal_table_name(dj_imap_internal_command_names,
                                      D_IMAP_COMMAND_COUNT,
                                      (int)_command,
                                      "");
}

/*
d_imap_command_from_name
  The table search skips the empty UNKNOWN entry, so an empty name falls
through to UNKNOWN like any other unmatched one.
*/
enum dj_imap_command
d_imap_command_from_name(
    struct dj_pack_text _name
)
{
    size_t index = 0;

    // a name that is not text names no command
    if (!d_imap_internal_text_is_valid(_name))
    {
        return D_IMAP_COMMAND_UNKNOWN;
    }

    if (d_imap_internal_table_find(dj_imap_internal_command_names,
                                   D_IMAP_COMMAND_COUNT,
                                   _name,
                                   &index))
    {
        return (enum dj_imap_command)index;
    }

    return D_IMAP_COMMAND_UNKNOWN;
}

/*
d_imap_command_is_valid_in
  The command enumeration is grouped by state, so each group is a range test;
ENABLE is tested before its group because RFC 5161 confines it to the
authenticated state proper.
*/
bool
d_imap_command_is_valid_in(
    enum dj_imap_command _command,
    enum dj_imap_state   _state
)
{
    // outside the three command states nothing may be sent
    if ( (_state != D_IMAP_STATE_NOT_AUTHENTICATED) &&
         (_state != D_IMAP_STATE_AUTHENTICATED) &&
         (_state != D_IMAP_STATE_SELECTED) )
    {
        return false;
    }

    if ( (_command >= D_IMAP_COMMAND_CAPABILITY) &&
         (_command <= D_IMAP_COMMAND_ID) )
    {
        return true;
    }

    if ( (_command >= D_IMAP_COMMAND_STARTTLS) &&
         (_command <= D_IMAP_COMMAND_LOGIN) )
    {
        return (_state == D_IMAP_STATE_NOT_AUTHENTICATED);
    }

    if (_command == D_IMAP_COMMAND_ENABLE)
    {
        return (_state == D_IMAP_STATE_AUTHENTICATED);
    }

    if ( (_command >= D_IMAP_COMMAND_SELECT) &&
         (_command <= D_IMAP_COMMAND_IDLE) )
    {
        return (_state != D_IMAP_STATE_NOT_AUTHENTICATED);
    }

    if ( (_command >= D_IMAP_COMMAND_CHECK) &&
         (_command <= D_IMAP_COMMAND_THREAD) )
    {
        return (_state == D_IMAP_STATE_SELECTED);
    }

    return false;
}

/*
d_imap_tagger_init
  Every prefix character is checked against the tag class up front, so every
tag the tagger later issues is valid by construction.
*/
enum dj_imap_error
d_imap_tagger_init(
    struct dj_imap_tagger* _tagger,
    struct dj_pack_text    _prefix
)
{
    if ( (!_tagger) ||
         (!d_imap_internal_text_is_valid(_prefix)) ||
         (_prefix.length > D_IMAP_TAG_PREFIX_MAX) )
    {
        return D_IMAP_ERROR_INVALID_ARGUMENT;
    }

    // a prefix of tag characters only
    for (size_t i = 0; i < _prefix.length; ++i)
    {
        if (!d_imap_internal_is_tag_char((unsigned char)_prefix.data[i]))
        {
            return D_IMAP_ERROR_INVALID_ARGUMENT;
        }
    }

    // an empty prefix selects the conventional "A"
    if (_prefix.length == 0)
    {
        _tagger->prefix[0]     = 'A';
        _tagger->prefix_length = 1;
    }
    else
    {
        memcpy(_tagger->prefix,
               _prefix.data,
               _prefix.length);
        _tagger->prefix_length = (uint32_t)_prefix.length;
    }

    _tagger->next = 1;

    return D_IMAP_OK;
}

/*
d_imap_tagger_next
  A zeroed counter has issued nothing, so it is read as 1; that keeps a
zero-initialized tagger harmless as well as an initialized one correct. The
prefix length is rechecked because the struct is plain data a caller can
corrupt, and it bounds the copy.
*/
enum dj_imap_error
d_imap_tagger_next(
    struct dj_imap_tagger* _tagger,
    struct dj_imap_tag*    _tag
)
{
    uint32_t counter = 0;
    size_t   used    = 0;

    // a tagger, somewhere for the tag, and a prefix that fits
    if ( (!_tagger) ||
         (!_tag) ||
         (_tagger->prefix_length > D_IMAP_TAG_PREFIX_MAX) )
    {
        return D_IMAP_ERROR_INVALID_ARGUMENT;
    }

    counter = (_tagger->next != 0) ? _tagger->next : 1u;
    used    = _tagger->prefix_length;

    // prefix, then the counter zero-padded to four digits
    memcpy(_tag->text,
           _tagger->prefix,
           used);
    d_imap_internal_append_decimal(_tag->text,
                                   &used,
                                   counter,
                                   4);
    _tag->text[used] = '\0';
    _tag->length     = (uint32_t)used;

    // advance, wrapping past the largest counter back to 1
    _tagger->next = (counter == UINT32_MAX) ? 1u : (counter + 1u);

    return D_IMAP_OK;
}

/*
d_imap_tag_text
  A view of the tag's characters, without the NUL. A length at or past the
capacity can only come from corruption, and yields an empty view.
*/
struct dj_pack_text
d_imap_tag_text(
    const struct dj_imap_tag* _tag
)
{
    struct dj_pack_text text = { NULL, 0 };

    // a tag that fits its buffer reads as its text
    if ( (_tag) &&
         (_tag->length < D_IMAP_TAG_CAPACITY) )
    {
        text.data   = _tag->text;
        text.length = _tag->length;
    }

    return text;
}

/*
d_imap_tag_matches
  An octet comparison: the server must echo the tag exactly. No issued tag is
empty, so an empty tag matches nothing.
*/
bool
d_imap_tag_matches(
    const struct dj_imap_tag* _tag,
    struct dj_pack_text       _candidate
)
{
    struct dj_pack_text tag = d_imap_tag_text(_tag);

    // no issued tag is empty, so an empty one matches nothing
    if ( (tag.length == 0) ||
         (_candidate.length != tag.length) ||
         (!_candidate.data) )
    {
        return false;
    }

    return (memcmp(tag.data,
                   _candidate.data,
                   tag.length) == 0);
}

// dj_imap_internal_security_names
//   table: the security-mode descriptions, indexed by dj_imap_security.
static const char* const dj_imap_internal_security_names[] =
{
    "tls", "starttls", "opportunistic", "none"
};

D_STATIC_ASSERT(D_ARRAY_STATIC_SIZE(dj_imap_internal_security_names) ==
                    D_IMAP_SECURITY_COUNT,
                "one name per security mode");

// dj_imap_internal_auth_names
//   table: the SASL mechanism names, indexed by dj_imap_auth_mechanism; the
// first entry describes the LOGIN command and is never matched by a lookup.
static const char* const dj_imap_internal_auth_names[] =
{
    "login-command", "PLAIN", "LOGIN", "CRAM-MD5", "DIGEST-MD5",
    "SCRAM-SHA-1", "SCRAM-SHA-1-PLUS", "SCRAM-SHA-256", "SCRAM-SHA-256-PLUS",
    "XOAUTH2", "OAUTHBEARER", "GSSAPI", "EXTERNAL", "NTLM", "ANONYMOUS"
};

D_STATIC_ASSERT(D_ARRAY_STATIC_SIZE(dj_imap_internal_auth_names) ==
                    D_IMAP_AUTH_COUNT,
                "one name per mechanism");

/*
d_imap_security_name
  A table lookup.
*/
const char*
d_imap_security_name(
    enum dj_imap_security _security
)
{
    return d_imap_internal_table_name(dj_imap_internal_security_names,
                                      D_IMAP_SECURITY_COUNT,
                                      (int)_security,
                                      "unknown");
}

/*
d_imap_security_default_port
  Only implicit TLS moves to the IMAPS port; STARTTLS and opportunistic modes
begin in plaintext on the IMAP port, as does no security at all.
*/
uint16_t
d_imap_security_default_port(
    enum dj_imap_security _security
)
{
    // implicit TLS: imaps' port
    if (_security == D_IMAP_SECURITY_TLS)
    {
        return D_IMAP_PORT_TLS;
    }

    // STARTTLS, or none at all: imap's port
    if ( (_security == D_IMAP_SECURITY_STARTTLS) ||
         (_security == D_IMAP_SECURITY_OPPORTUNISTIC) ||
         (_security == D_IMAP_SECURITY_NONE) )
    {
        return D_IMAP_PORT;
    }

    return 0;
}

/*
d_imap_auth_name
  A table lookup.
*/
const char*
d_imap_auth_name(
    enum dj_imap_auth_mechanism _mechanism
)
{
    return d_imap_internal_table_name(dj_imap_internal_auth_names,
                                      D_IMAP_AUTH_COUNT,
                                      (int)_mechanism,
                                      "");
}

/*
d_imap_auth_from_name
  Searches the table from its second entry, so the LOGIN command's descriptive
name can never be mistaken for an advertised mechanism.
*/
bool
d_imap_auth_from_name(
    struct dj_pack_text          _name,
    enum dj_imap_auth_mechanism* _mechanism
)
{
    size_t index = 0;

    // nowhere to put the mechanism, or no name
    if ( (!_mechanism) ||
         (!d_imap_internal_text_is_valid(_name)) )
    {
        return false;
    }

    if (!d_imap_internal_table_find(dj_imap_internal_auth_names + 1,
                                    D_IMAP_AUTH_COUNT - 1,
                                    _name,
                                    &index))
    {
        return false;
    }

    *_mechanism = (enum dj_imap_auth_mechanism)(index + 1);

    return true;
}

// dj_imap_internal_capability_names
//   table: the capability wire names, indexed by dj_imap_capability.
static const char* const dj_imap_internal_capability_names[] =
{
    "IMAP4rev1", "IMAP4rev2", "STARTTLS", "LOGINDISABLED", "SASL-IR", "IDLE",
    "NAMESPACE", "UIDPLUS", "MOVE", "UNSELECT", "ENABLE", "CONDSTORE",
    "QRESYNC", "LITERAL+", "LITERAL-", "ID", "CHILDREN", "SPECIAL-USE",
    "CREATE-SPECIAL-USE", "LIST-EXTENDED", "LIST-STATUS", "ESEARCH",
    "SEARCHRES", "SORT", "THREAD=ORDEREDSUBJECT", "THREAD=REFERENCES",
    "COMPRESS=DEFLATE", "UTF8=ACCEPT", "UTF8=ONLY", "QUOTA", "ACL", "BINARY",
    "CATENATE", "MULTIAPPEND", "WITHIN", "METADATA", "METADATA-SERVER",
    "NOTIFY", "OBJECTID", "SAVEDATE", "STATUS=SIZE", "APPENDLIMIT", "PREVIEW",
    "UNAUTHENTICATE", "LIST-MYRIGHTS", "REPLACE"
};

D_STATIC_ASSERT(D_ARRAY_STATIC_SIZE(dj_imap_internal_capability_names) ==
                    D_IMAP_CAPABILITY_COUNT,
                "one wire name per capability");

/*
d_imap_capability_name
  A table lookup.
*/
const char*
d_imap_capability_name(
    enum dj_imap_capability _capability
)
{
    return d_imap_internal_table_name(dj_imap_internal_capability_names,
                                      D_IMAP_CAPABILITY_COUNT,
                                      (int)_capability,
                                      "");
}

/*
d_imap_capabilities_has
  A bit test, range-checked first because shifting by an out-of-range count
is undefined behavior.
*/
bool
d_imap_capabilities_has(
    struct dj_imap_capabilities _caps,
    enum dj_imap_capability     _cap
)
{
    // no such capability
    if ((unsigned)_cap >= D_IMAP_CAPABILITY_COUNT)
    {
        return false;
    }

    return ((_caps.set & D_IMAP_CAPABILITY_BIT(_cap)) != 0u);
}

/*
d_imap_capabilities_has_auth
  A bit test on the AUTH= set. The LOGIN command has no AUTH= entry, so its
bit is never set; its availability is the absence of LOGINDISABLED.
*/
bool
d_imap_capabilities_has_auth(
    struct dj_imap_capabilities _caps,
    enum dj_imap_auth_mechanism _mechanism
)
{
    // no such mechanism
    if ((unsigned)_mechanism >= D_IMAP_AUTH_COUNT)
    {
        return false;
    }

    return ((_caps.auth & D_IMAP_AUTH_BIT(_mechanism)) != 0u);
}

/*
d_imap_capability_from_name
  A table search.
*/
bool
d_imap_capability_from_name(
    struct dj_pack_text      _name,
    enum dj_imap_capability* _capability
)
{
    size_t index = 0;

    if ( (!_capability) ||
         (!d_imap_internal_text_is_valid(_name)) )
    {
        return false;
    }

    if (!d_imap_internal_table_find(dj_imap_internal_capability_names,
                                    D_IMAP_CAPABILITY_COUNT,
                                    _name,
                                    &index))
    {
        return false;
    }

    *_capability = (enum dj_imap_capability)index;

    return true;
}

/**
 * @brief Files one advertised capability atom.
 *
 * @param[in,out] _caps  the capabilities; a name not known is counted.
 * @param[in]     _atom  the atom.
 * @return D_IMAP_OK, or the error of APPENDLIMIT's value.
 *
 * Files one advertised atom. Two shapes carry a value and are split before the
 * table search: "AUTH=mechanism" and "APPENDLIMIT=n" (RFC 7889, where a bare
 * APPENDLIMIT means the limit varies by mailbox). Everything else is a name
 * looked up whole, and a miss is counted rather than rejected.
 */
D_STATIC
enum dj_imap_error
d_imap_internal_capability_add(
    struct dj_imap_capabilities* _caps,
    struct dj_pack_text          _atom
)
{
    enum dj_imap_auth_mechanism mechanism  = D_IMAP_AUTH_LOGIN_COMMAND;
    enum dj_imap_capability     capability = D_IMAP_CAPABILITY_IMAP4REV1;

    // AUTH=: a mechanism, counted when unknown
    if (d_net_ascii_istarts(_atom,
                            "AUTH="))
    {
        if (d_imap_auth_from_name(d_imap_internal_span(_atom.data,
                                                       5,
                                                       _atom.length),
                                  &mechanism))
        {
            _caps->auth |= D_IMAP_AUTH_BIT(mechanism);
        }
        else
        {
            ++_caps->unknown;
        }

        return D_IMAP_OK;
    }

    // APPENDLIMIT=: the limit it names
    if (d_net_ascii_istarts(_atom,
                            "APPENDLIMIT="))
    {
        _caps->set |= D_IMAP_CAPABILITY_BIT(D_IMAP_CAPABILITY_APPENDLIMIT);

        return d_imap_internal_parse_decimal(d_imap_internal_span(_atom.data,
                                                                  12,
                                                                  _atom.length),
                                             D_IMAP_NUMBER64_MAX,
                                             &_caps->append_limit);
    }

    // else a capability by name
    if (d_imap_capability_from_name(_atom,
                                    &capability))
    {
        _caps->set |= D_IMAP_CAPABILITY_BIT(capability);
    }
    else
    {
        ++_caps->unknown;
    }

    return D_IMAP_OK;
}

/*
d_imap_capabilities_parse
  Accumulates into a local set and copies it out only on success, which is
what keeps the caller's set untouched on failure. Any lexer error means an
entry was not an atom, so all of them report as MALFORMED.
*/
enum dj_imap_error
d_imap_capabilities_parse(
    struct dj_pack_text          _list,
    struct dj_imap_capabilities* _caps
)
{
    struct dj_imap_capabilities caps  = { 0, 0, 0, 0 };
    struct dj_imap_lexer        lexer = { 0 };
    struct dj_imap_token        token = { 0 };
    enum dj_imap_error          error = D_IMAP_OK;

    if ( (!_caps) ||
         (!d_imap_internal_text_is_valid(_list)) )
    {
        return D_IMAP_ERROR_INVALID_ARGUMENT;
    }

    d_imap_lexer_init(&lexer,
                      _list);

    // every entry until the end of the line is one capability atom
    for (;;)
    {
        // a list the lexer cannot read
        if (d_imap_lexer_next(&lexer,
                              0,
                              &token) != D_IMAP_OK)
        {
            return D_IMAP_ERROR_MALFORMED;
        }

        // the list ends with the line
        if ( (token.kind == D_IMAP_TOKEN_END) ||
             (token.kind == D_IMAP_TOKEN_CRLF) )
        {
            break;
        }

        // anything but an atom is no capability
        if ( (token.kind != D_IMAP_TOKEN_ATOM) &&
             (token.kind != D_IMAP_TOKEN_NUMBER) )
        {
            return D_IMAP_ERROR_MALFORMED;
        }

        error = d_imap_internal_capability_add(&caps,
                                               token.text);

        if (error != D_IMAP_OK)
        {
            return error;
        }
    }

    *_caps = caps;

    return D_IMAP_OK;
}

// dj_imap_internal_auth_preference
//   table: every mechanism, strongest first; the order d_imap_auth_select()
// documents.
static const enum dj_imap_auth_mechanism dj_imap_internal_auth_preference[] =
{
    D_IMAP_AUTH_SCRAM_SHA_256_PLUS, D_IMAP_AUTH_SCRAM_SHA_256,
    D_IMAP_AUTH_SCRAM_SHA_1_PLUS,   D_IMAP_AUTH_SCRAM_SHA_1,
    D_IMAP_AUTH_EXTERNAL,           D_IMAP_AUTH_GSSAPI,
    D_IMAP_AUTH_OAUTHBEARER,        D_IMAP_AUTH_XOAUTH2,
    D_IMAP_AUTH_PLAIN,              D_IMAP_AUTH_LOGIN_COMMAND,
    D_IMAP_AUTH_LOGIN,              D_IMAP_AUTH_CRAM_MD5,
    D_IMAP_AUTH_DIGEST_MD5,         D_IMAP_AUTH_NTLM,
    D_IMAP_AUTH_ANONYMOUS
};

D_STATIC_ASSERT(D_ARRAY_STATIC_SIZE(dj_imap_internal_auth_preference) ==
                    D_IMAP_AUTH_COUNT,
                "every mechanism has exactly one rank");

// dj_imap_internal_auth_cleartext
//   constant: the mechanisms that reveal the secret itself to
// anyone reading the connection.
static const uint32_t dj_imap_internal_auth_cleartext =
    D_IMAP_AUTH_BIT(D_IMAP_AUTH_LOGIN_COMMAND) |
    D_IMAP_AUTH_BIT(D_IMAP_AUTH_PLAIN)         |
    D_IMAP_AUTH_BIT(D_IMAP_AUTH_LOGIN)         |
    D_IMAP_AUTH_BIT(D_IMAP_AUTH_XOAUTH2)       |
    D_IMAP_AUTH_BIT(D_IMAP_AUTH_OAUTHBEARER);

// dj_imap_internal_auth_binding
//   constant: the channel-binding mechanisms, which bind to a TLS channel
// and so cannot run without one.
static const uint32_t dj_imap_internal_auth_binding =
    D_IMAP_AUTH_BIT(D_IMAP_AUTH_SCRAM_SHA_1_PLUS) |
    D_IMAP_AUTH_BIT(D_IMAP_AUTH_SCRAM_SHA_256_PLUS);

/*
d_imap_internal_auth_has_credentials
  Whether the options hold what a mechanism consumes: nothing for the three
that draw on context (a Kerberos ticket, a client certificate, or nothing at
all); a token for OAUTHBEARER, and a username too for XOAUTH2, whose initial
response names the user; a username and password for every other mechanism.
*/
D_STATIC
bool
d_imap_internal_auth_has_credentials(
    const struct dj_imap_options* _options,
    enum dj_imap_auth_mechanism   _mechanism
)
{
    const bool user  = (_options->username.length != 0);
    const bool token = (_options->token.length != 0);

    // these need no secret from the options
    if ( (_mechanism == D_IMAP_AUTH_GSSAPI) ||
         (_mechanism == D_IMAP_AUTH_EXTERNAL) ||
         (_mechanism == D_IMAP_AUTH_ANONYMOUS) )
    {
        return true;
    }

    // OAUTHBEARER needs a token
    if (_mechanism == D_IMAP_AUTH_OAUTHBEARER)
    {
        return token;
    }

    // XOAUTH2 a user and a token
    if (_mechanism == D_IMAP_AUTH_XOAUTH2)
    {
        return ( (user) &&
                 (token) );
    }

    return ( (user) &&
             (_options->password.length != 0) );
}

/*
d_imap_internal_auth_is_offered
  Whether the server allows a mechanism: an AUTH= entry for SASL, and for the
LOGIN command the absence of LOGINDISABLED, since RFC 3501 has no positive
advertisement for it.
*/
D_STATIC
bool
d_imap_internal_auth_is_offered(
    struct dj_imap_capabilities _caps,
    enum dj_imap_auth_mechanism _mechanism
)
{
    // the LOGIN command is offered unless LOGINDISABLED
    if (_mechanism == D_IMAP_AUTH_LOGIN_COMMAND)
    {
        return !d_imap_capabilities_has(_caps,
                                        D_IMAP_CAPABILITY_LOGINDISABLED);
    }

    return d_imap_capabilities_has_auth(_caps,
                                        _mechanism);
}

/*
d_imap_auth_select
  One pass down the preference table. A candidate that fails only for want of
TLS is remembered, so that exhausting the table can say whether securing the
connection would have helped (SECURITY) or nothing would (UNSUPPORTED).
*/
enum dj_imap_error
d_imap_auth_select(
    const struct dj_imap_options* _options,
    struct dj_imap_capabilities   _caps,
    uint32_t                      _supported,
    bool                          _secure,
    enum dj_imap_auth_mechanism*  _mechanism
)
{
    uint32_t candidates = 0;
    uint32_t needs_tls  = 0;
    bool     blocked    = false;

    // options to choose from, and somewhere to put the choice
    if ( (!_options) ||
         (!_mechanism) )
    {
        return D_IMAP_ERROR_INVALID_ARGUMENT;
    }

    candidates = ( (_options->auth_mechanisms != 0u)
                       ? _options->auth_mechanisms
                       : D_IMAP_AUTH_DEFAULT_SET ) & _supported;
    needs_tls  = dj_imap_internal_auth_binding;

    // cleartext mechanisms wait for TLS unless allowed without it
    if ((_options->flags & D_IMAP_OPTION_ALLOW_CLEARTEXT_AUTH) == 0u)
    {
        needs_tls |= dj_imap_internal_auth_cleartext;
    }

    // in preference order, the first that fits
    for (size_t i = 0; i < D_IMAP_AUTH_COUNT; ++i)
    {
        const enum dj_imap_auth_mechanism mechanism =
            dj_imap_internal_auth_preference[i];

        // one asked for, offered, and with its credentials at hand
        if ( ((candidates & D_IMAP_AUTH_BIT(mechanism)) == 0u) ||
             (!d_imap_internal_auth_is_offered(_caps,
                                               mechanism)) ||
             (!d_imap_internal_auth_has_credentials(_options,
                                                    mechanism)) )
        {
            continue;
        }

        // a mechanism that needs TLS waits, and the refusal says why
        if ( (!_secure) &&
             ((needs_tls & D_IMAP_AUTH_BIT(mechanism)) != 0u) )
        {
            blocked = true;

            continue;
        }

        *_mechanism = mechanism;

        return D_IMAP_OK;
    }

    return (blocked) ? D_IMAP_ERROR_SECURITY : D_IMAP_ERROR_UNSUPPORTED;
}

/*
d_imap_options_init
  Assignment from a static zero object rather than memset, so the text spans'
pointers are null pointers by the language's rules, not by assumption about
their representation.
*/
void
d_imap_options_init(
    struct dj_imap_options* _options
)
{
    static const struct dj_imap_options zero = { 0 };

    // defaults only into options that are there
    if (_options)
    {
        *_options = zero;
    }

    return;
}

/*
d_imap_internal_host_is_valid
  A host is non-empty text with no space or control character. Octets above
0x7F pass, so an internationalized name can reach a backend that converts it.
*/
D_STATIC
bool
d_imap_internal_host_is_valid(
    struct dj_pack_text _host
)
{
    // no host
    if ( (_host.length == 0) ||
         (!_host.data) )
    {
        return false;
    }

    for (size_t i = 0; i < _host.length; ++i)
    {
        const unsigned char c = (unsigned char)_host.data[i];

        // controls and spaces are no part of a host
        if ( (c <= 0x20) ||
             (c == 0x7F) )
        {
            return false;
        }
    }

    return true;
}

/*
d_imap_internal_credential_is_valid
  A credential may hold anything but NUL, which SASL PLAIN uses as its field
separator and which no LOGIN argument can carry.
*/
D_STATIC
bool
d_imap_internal_credential_is_valid(
    struct dj_pack_text _credential
)
{
    if (!d_imap_internal_text_is_valid(_credential))
    {
        return false;
    }

    return ( (_credential.length == 0) ||
             (memchr(_credential.data,
                     '\0',
                     _credential.length) == NULL) );
}

/*
d_imap_options_validate
  Structural checks first, then the one policy check: under SECURITY_NONE a
connection can never become encrypted, so a secret supplied for it could only
travel in the clear. That is refused here, before any connection exists,
rather than discovered at authentication time.
*/
enum dj_imap_error
d_imap_options_validate(
    const struct dj_imap_options* _options
)
{
    const uint32_t known_mechanisms =
        (uint32_t)((UINT64_C(1) << D_IMAP_AUTH_COUNT) - 1u);
    const uint32_t known_flags = D_IMAP_OPTION_NO_VERIFY_PEER |
                                 D_IMAP_OPTION_NO_VERIFY_HOST |
                                 D_IMAP_OPTION_ALLOW_CLEARTEXT_AUTH;

    if (!_options)
    {
        return D_IMAP_ERROR_INVALID_ARGUMENT;
    }

    // a port TCP can name
    if (_options->port > 65535u)
    {
        return D_IMAP_ERROR_RANGE;
    }

    if ( (_options->security < 0) ||
         (_options->security >= D_IMAP_SECURITY_COUNT) ||
         (!d_imap_internal_host_is_valid(_options->host)) ||
         ((_options->auth_mechanisms & ~known_mechanisms) != 0u) ||
         ((_options->flags & ~known_flags) != 0u) ||
         (!d_imap_internal_credential_is_valid(_options->username)) ||
         (!d_imap_internal_credential_is_valid(_options->password)) ||
         (!d_imap_internal_credential_is_valid(_options->token)) ||
         (!d_imap_internal_credential_is_valid(_options->authzid)) ||
         ( (_options->password.length != 0) &&
           (_options->username.length == 0) ) )
    {
        return D_IMAP_ERROR_INVALID_ARGUMENT;
    }

    // no secret goes over a connection never secured, unless allowed
    if ( (_options->security == D_IMAP_SECURITY_NONE) &&
         ((_options->flags & D_IMAP_OPTION_ALLOW_CLEARTEXT_AUTH) == 0u) &&
         ( (_options->password.length != 0) ||
           (_options->token.length != 0) ) )
    {
        return D_IMAP_ERROR_SECURITY;
    }

    return D_IMAP_OK;
}

/*
d_imap_options_port
  An explicit port wins; otherwise the security mode decides. Out-of-range
values yield 0 rather than a truncated port, which would connect somewhere
the caller never asked for.
*/
uint16_t
d_imap_options_port(
    const struct dj_imap_options* _options
)
{
    if ( (!_options) ||
         (_options->port > 65535u) ||
         (_options->security < 0) ||
         (_options->security >= D_IMAP_SECURITY_COUNT) )
    {
        return 0;
    }

    // a port asked for is the port
    if (_options->port != 0u)
    {
        return (uint16_t)_options->port;
    }

    return d_imap_security_default_port(
               (enum dj_imap_security)_options->security);
}

// dj_imap_internal_flag_names
//   table: the flag names with their backslash or dollar, indexed by
// dj_imap_flag.
static const char* const dj_imap_internal_flag_names[] =
{
    "\\Seen", "\\Answered", "\\Flagged", "\\Deleted", "\\Draft", "\\Recent",
    "\\*", "$Forwarded", "$MDNSent", "$Junk", "$NotJunk", "$Phishing"
};

D_STATIC_ASSERT(D_ARRAY_STATIC_SIZE(dj_imap_internal_flag_names) ==
                    D_IMAP_FLAG_COUNT,
                "one name per flag");

// dj_imap_internal_mailbox_attribute_names
//   table: the mailbox attribute names, indexed by dj_imap_mailbox_attribute.
static const char* const dj_imap_internal_mailbox_attribute_names[] =
{
    "\\Noinferiors", "\\Noselect", "\\Marked", "\\Unmarked", "\\HasChildren",
    "\\HasNoChildren", "\\NonExistent", "\\Subscribed", "\\Remote", "\\All",
    "\\Archive", "\\Drafts", "\\Flagged", "\\Junk", "\\Sent", "\\Trash",
    "\\Important"
};

D_STATIC_ASSERT(D_ARRAY_STATIC_SIZE(dj_imap_internal_mailbox_attribute_names) ==
                    D_IMAP_MAILBOX_ATTRIBUTE_COUNT,
                "one name per mailbox attribute");

// dj_imap_internal_status_item_names
//   table: the STATUS item keywords, indexed by dj_imap_status_item.
static const char* const dj_imap_internal_status_item_names[] =
{
    "MESSAGES", "RECENT", "UIDNEXT", "UIDVALIDITY", "UNSEEN", "DELETED",
    "SIZE", "HIGHESTMODSEQ"
};

D_STATIC_ASSERT(D_ARRAY_STATIC_SIZE(dj_imap_internal_status_item_names) ==
                    D_IMAP_STATUS_ITEM_COUNT,
                "one keyword per STATUS item");

/*
d_imap_flag_name
  A table lookup.
*/
const char*
d_imap_flag_name(
    enum dj_imap_flag _flag
)
{
    return d_imap_internal_table_name(dj_imap_internal_flag_names,
                                      D_IMAP_FLAG_COUNT,
                                      (int)_flag,
                                      "");
}

/*
d_imap_mailbox_attribute_name
  A table lookup.
*/
const char*
d_imap_mailbox_attribute_name(
    enum dj_imap_mailbox_attribute _attribute
)
{
    return d_imap_internal_table_name(dj_imap_internal_mailbox_attribute_names,
                                      D_IMAP_MAILBOX_ATTRIBUTE_COUNT,
                                      (int)_attribute,
                                      "");
}

/*
d_imap_status_item_name
  A table lookup.
*/
const char*
d_imap_status_item_name(
    enum dj_imap_status_item _item
)
{
    return d_imap_internal_table_name(dj_imap_internal_status_item_names,
                                      D_IMAP_STATUS_ITEM_COUNT,
                                      (int)_item,
                                      "");
}

/*
d_imap_flag_from_name
  A table search.
*/
bool
d_imap_flag_from_name(
    struct dj_pack_text _name,
    enum dj_imap_flag*  _flag
)
{
    size_t index = 0;

    if ( (!_flag) ||
         (!d_imap_internal_text_is_valid(_name)) ||
         (!d_imap_internal_table_find(dj_imap_internal_flag_names,
                                      D_IMAP_FLAG_COUNT,
                                      _name,
                                      &index)) )
    {
        return false;
    }

    *_flag = (enum dj_imap_flag)index;

    return true;
}

/*
d_imap_mailbox_attribute_from_name
  A table search.
*/
bool
d_imap_mailbox_attribute_from_name(
    struct dj_pack_text             _name,
    enum dj_imap_mailbox_attribute* _attribute
)
{
    size_t index = 0;

    if ( (!_attribute) ||
         (!d_imap_internal_text_is_valid(_name)) ||
         (!d_imap_internal_table_find(dj_imap_internal_mailbox_attribute_names,
                                      D_IMAP_MAILBOX_ATTRIBUTE_COUNT,
                                      _name,
                                      &index)) )
    {
        return false;
    }

    *_attribute = (enum dj_imap_mailbox_attribute)index;

    return true;
}

/*
d_imap_status_item_from_name
  A table search.
*/
bool
d_imap_status_item_from_name(
    struct dj_pack_text       _name,
    enum dj_imap_status_item* _item
)
{
    size_t index = 0;

    if ( (!_item) ||
         (!d_imap_internal_text_is_valid(_name)) ||
         (!d_imap_internal_table_find(dj_imap_internal_status_item_names,
                                      D_IMAP_STATUS_ITEM_COUNT,
                                      _name,
                                      &index)) )
    {
        return false;
    }

    *_item = (enum dj_imap_status_item)index;

    return true;
}

/**
 * @brief Lexes a parenthesized list of names, each looked up in a table.
 *
 * @param[in,out] _lexer    the lexer.
 * @param[in]     _table    the names known, in bit order.
 * @param[in]     _count    the table's size.
 * @param[out]    _set      the bits of the names known.
 * @param[out]    _unknown  how many were not.
 * @return D_IMAP_OK, or D_IMAP_ERROR_MALFORMED for any failure inside the list.
 *
 * The shared body of the flag and attribute parsers: "(" then names then ")",
 * each name looked up in `_table` and anything else counted. Flags arrive as
 * FLAG tokens and keywords as atoms; NIL and all-digit atoms are keywords too,
 * if odd ones. Any lexer failure inside the list is a malformed list.
 */
D_STATIC
enum dj_imap_error
d_imap_internal_lex_name_list(
    struct dj_imap_lexer* _lexer,
    const char* const*    _table,
    size_t                _count,
    uint32_t*             _set,
    uint32_t*             _unknown
)
{
    struct dj_imap_token token = { 0 };
    size_t               index = 0;

    // a list starts with its parenthesis
    if ( (d_imap_lexer_next(_lexer,
                            0,
                            &token) != D_IMAP_OK) ||
         (token.kind != D_IMAP_TOKEN_LPAREN) )
    {
        return D_IMAP_ERROR_MALFORMED;
    }

    // name by name, until the closing parenthesis
    for (;;)
    {
        if (d_imap_lexer_next(_lexer,
                              0,
                              &token) != D_IMAP_OK)
        {
            return D_IMAP_ERROR_MALFORMED;
        }

        // the list ends
        if (token.kind == D_IMAP_TOKEN_RPAREN)
        {
            return D_IMAP_OK;
        }

        // an entry must be a flag, an atom or a number
        if ( (token.kind != D_IMAP_TOKEN_FLAG) &&
             (token.kind != D_IMAP_TOKEN_ATOM) &&
             (token.kind != D_IMAP_TOKEN_NUMBER) &&
             (token.kind != D_IMAP_TOKEN_NIL) )
        {
            return D_IMAP_ERROR_MALFORMED;
        }

        // a name the table knows sets its bit; any other is counted
        if (d_imap_internal_table_find(_table,
                                       _count,
                                       token.text,
                                       &index))
        {
            *_set |= (uint32_t)1 << index;
        }
        else
        {
            ++*_unknown;
        }
    }
}

/**
 * @brief Checks that nothing but an optional line break remains.
 *
 * @param[in,out] _lexer  the lexer.
 * @return D_IMAP_OK, or D_IMAP_ERROR_MALFORMED.
 *
 * Succeeds when nothing but an optional line break remains.
 */
D_STATIC
enum dj_imap_error
d_imap_internal_expect_line_end(
    struct dj_imap_lexer* _lexer
)
{
    struct dj_imap_token token = { 0 };

    // nothing may follow the list but the line's end
    if ( (d_imap_lexer_next(_lexer,
                            0,
                            &token) != D_IMAP_OK) ||
         ( (token.kind != D_IMAP_TOKEN_END) &&
           (token.kind != D_IMAP_TOKEN_CRLF) ) )
    {
        return D_IMAP_ERROR_MALFORMED;
    }

    return D_IMAP_OK;
}

/**
 * @brief Parses a whole-input name list: the list, then nothing but a line end.
 *
 * @param[in]  _list     the input.
 * @param[in]  _table    the names known, in bit order.
 * @param[in]  _count    the table's size.
 * @param[out] _set      the bits of the names known, on success.
 * @param[out] _unknown  how many were not, on success.
 * @return D_IMAP_OK; D_IMAP_ERROR_INVALID_ARGUMENT for NULL outputs; or the
 *         list's error.
 *
 * A whole-input name list: the list, then nothing but a line end. Results go to
 * locals first, so the caller's outputs are written only on success.
 */
D_STATIC
enum dj_imap_error
d_imap_internal_parse_name_list(
    struct dj_pack_text _list,
    const char* const*  _table,
    size_t              _count,
    uint32_t*           _set,
    uint32_t*           _unknown
)
{
    struct dj_imap_lexer lexer   = { 0 };
    uint32_t             set     = 0;
    uint32_t             unknown = 0;
    enum dj_imap_error   error   = D_IMAP_OK;

    if ( (!_set) ||
         (!d_imap_internal_text_is_valid(_list)) )
    {
        return D_IMAP_ERROR_INVALID_ARGUMENT;
    }

    d_imap_lexer_init(&lexer,
                      _list);

    error = d_imap_internal_lex_name_list(&lexer,
                                          _table,
                                          _count,
                                          &set,
                                          &unknown);

    // then the line's end
    if (error == D_IMAP_OK)
    {
        error = d_imap_internal_expect_line_end(&lexer);
    }

    if (error != D_IMAP_OK)
    {
        return error;
    }

    *_set = set;

    // how many names were unknown, when asked
    if (_unknown)
    {
        *_unknown = unknown;
    }

    return D_IMAP_OK;
}

/**
 * @brief Writes "(", the names of the set bits in table order, and ")".
 *
 * @param[in] _sink   the sink.
 * @param[in] _table  the names, in bit order.
 * @param[in] _count  the table's size.
 * @param[in] _set    the bits, within the table.
 * @return D_IMAP_OK, or D_IMAP_ERROR_SINK when the sink refuses.
 *
 * Writes "(" + the names of the set bits in table order + ")", separated by
 * single spaces. The caller has already refused bits outside the table.
 */
D_STATIC
enum dj_imap_error
d_imap_internal_write_name_list(
    struct dj_pack_sink _sink,
    const char* const*  _table,
    size_t              _count,
    uint32_t            _set
)
{
    struct dj_imap_internal_writer writer = { 0 };
    bool                           first  = true;

    d_imap_internal_writer_init(&writer,
                                _sink);
    d_imap_internal_writer_put(&writer,
                               '(');

    // each name in the set, in the table's order
    for (size_t i = 0; i < _count; ++i)
    {
        if ((_set & ((uint32_t)1 << i)) == 0u)
        {
            continue;
        }

        // a space between names
        if (!first)
        {
            d_imap_internal_writer_put(&writer,
                                       ' ');
        }

        d_imap_internal_writer_write(&writer,
                                     _table[i],
                                     strlen(_table[i]));
        first = false;
    }

    d_imap_internal_writer_put(&writer,
                               ')');

    return d_imap_internal_writer_finish(&writer);
}

/*
d_imap_flags_parse
  The shared name-list parser over the flag table.
*/
enum dj_imap_error
d_imap_flags_parse(
    struct dj_pack_text _list,
    uint32_t*           _set,
    uint32_t*           _unknown
)
{
    return d_imap_internal_parse_name_list(_list,
                                           dj_imap_internal_flag_names,
                                           D_IMAP_FLAG_COUNT,
                                           _set,
                                           _unknown);
}

/*
d_imap_flags_write
  Bits outside the vocabulary are refused rather than skipped: silently
dropping a flag from a STORE would change what the command does.
*/
enum dj_imap_error
d_imap_flags_write(
    struct dj_pack_sink _sink,
    uint32_t            _set
)
{
    const uint32_t known = (uint32_t)((UINT64_C(1) << D_IMAP_FLAG_COUNT) - 1u);

    // a sink, and only flags this version knows
    if ( (!_sink.write) ||
         ((_set & ~known) != 0u) )
    {
        return D_IMAP_ERROR_INVALID_ARGUMENT;
    }

    return d_imap_internal_write_name_list(_sink,
                                           dj_imap_internal_flag_names,
                                           D_IMAP_FLAG_COUNT,
                                           _set);
}

/*
d_imap_mailbox_attributes_parse
  The shared name-list parser over the attribute table.
*/
enum dj_imap_error
d_imap_mailbox_attributes_parse(
    struct dj_pack_text _list,
    uint32_t*           _set,
    uint32_t*           _unknown
)
{
    return d_imap_internal_parse_name_list(
               _list,
               dj_imap_internal_mailbox_attribute_names,
               D_IMAP_MAILBOX_ATTRIBUTE_COUNT,
               _set,
               _unknown);
}

/*
d_imap_status_items_write
  STATUS requires at least one item, so the empty set is refused along with
unknown bits; the grammar has no empty item list.
*/
enum dj_imap_error
d_imap_status_items_write(
    struct dj_pack_sink _sink,
    uint32_t            _items
)
{
    const uint32_t known =
        (uint32_t)((UINT64_C(1) << D_IMAP_STATUS_ITEM_COUNT) - 1u);

    // a sink, and at least one item, all known
    if ( (!_sink.write) ||
         (_items == 0u) ||
         ((_items & ~known) != 0u) )
    {
        return D_IMAP_ERROR_INVALID_ARGUMENT;
    }

    return d_imap_internal_write_name_list(_sink,
                                           dj_imap_internal_status_item_names,
                                           D_IMAP_STATUS_ITEM_COUNT,
                                           _items);
}

/**
 * @brief Consumes one value of any shape: a token, or a list however deeply
 *        nested.
 *
 * @param[in,out] _lexer  the lexer.
 * @return D_IMAP_OK; D_IMAP_ERROR_INCOMPLETE when the input ends first;
 *         D_IMAP_ERROR_MALFORMED; or the lexer's error.
 *
 * Consumes one value of any shape: a single token, or a parenthesized list
 * however deeply nested. It is what lets the STATUS parser step over an item it
 * does not know without knowing what the item's value looks like.
 */
D_STATIC
enum dj_imap_error
d_imap_internal_skip_value(
    struct dj_imap_lexer* _lexer
)
{
    struct dj_imap_token token = { 0 };
    size_t               depth = 0;
    enum dj_imap_error   error = D_IMAP_OK;

    // token by token, until the value is whole
    do
    {
        error = d_imap_lexer_next(_lexer,
                                  0,
                                  &token);

        if (error != D_IMAP_OK)
        {
            return error;
        }

        // the input ran out inside the value
        if (token.kind == D_IMAP_TOKEN_END)
        {
            return D_IMAP_ERROR_INCOMPLETE;
        }

        // a value cannot end the line, or close what it never opened
        if ( (token.kind == D_IMAP_TOKEN_CRLF) ||
             ( (token.kind == D_IMAP_TOKEN_RPAREN) &&
               (depth == 0) ) )
        {
            return D_IMAP_ERROR_MALFORMED;
        }

        // the depth of nested lists
        if (token.kind == D_IMAP_TOKEN_LPAREN)
        {
            ++depth;
        }
        else if (token.kind == D_IMAP_TOKEN_RPAREN)
        {
            --depth;
        }
    } while (depth > 0);

    return D_IMAP_OK;
}

// dj_imap_internal_status_fields
//   table: where each 32-bit STATUS item is filed in the record, by item
// (decision 115 of the register); SIZE and HIGHESTMODSEQ follow them.
static const size_t dj_imap_internal_status_fields[] =
{
    offsetof(struct dj_imap_status_data,
             messages),
    offsetof(struct dj_imap_status_data,
             recent),
    offsetof(struct dj_imap_status_data,
             uidnext),
    offsetof(struct dj_imap_status_data,
             uidvalidity),
    offsetof(struct dj_imap_status_data,
             unseen),
    offsetof(struct dj_imap_status_data,
             deleted)
};

D_STATIC_ASSERT( (sizeof(dj_imap_internal_status_fields) /
                  sizeof(dj_imap_internal_status_fields[0])) ==
                 (D_IMAP_STATUS_DELETED + 1),
                 "every 32-bit STATUS item has its field");

/**
 * @brief Files one known STATUS item's value, after checking that it fits.
 *
 * @param[in,out] _data   the STATUS data.
 * @param[in]     _item   the item.
 * @param[in]     _value  the value.
 * @return D_IMAP_OK, or D_IMAP_ERROR_RANGE past 32 bits for a count or UID, or
 *         63 for SIZE and HIGHESTMODSEQ.
 *
 * Files one known item's value after checking that it fits: 32 bits for the
 * counts and UIDs, 63 for SIZE and HIGHESTMODSEQ. A 32-bit item's field is
 * found by its offset in the record, a load where a switch took an indirect
 * jump.
 */
D_STATIC
enum dj_imap_error
d_imap_internal_status_store(
    struct dj_imap_status_data* _data,
    enum dj_imap_status_item    _item,
    uint64_t                    _value
)
{
    uint32_t* const narrow =
        ((unsigned int)_item <= (unsigned int)D_IMAP_STATUS_DELETED)
            ? (uint32_t*)(void*)((char*)_data +
                                 dj_imap_internal_status_fields[_item])
            : NULL;

    // a number past what the item's field can hold
    if (_value > ((narrow) ? D_IMAP_NUMBER_MAX : D_IMAP_NUMBER64_MAX))
    {
        return D_IMAP_ERROR_RANGE;
    }

    // a 32-bit field, or a 64-bit one
    if (narrow)
    {
        *narrow = (uint32_t)_value;
    }
    else if (_item == D_IMAP_STATUS_SIZE)
    {
        _data->size = _value;
    }
    else
    {
        _data->highestmodseq = _value;
    }

    _data->present |= D_IMAP_STATUS_BIT(_item);

    return D_IMAP_OK;
}

/**
 * @brief Reads one STATUS pair's value, after its name.
 *
 * @param[in,out] _lexer  the lexer.
 * @param[in]     _name   the item's name.
 * @param[in,out] _data   the STATUS data.
 * @return D_IMAP_OK, an unknown item's value skipped; D_IMAP_ERROR_INCOMPLETE;
 *         D_IMAP_ERROR_MALFORMED for a known item without a number; or the
 *         store's error.
 *
 * Reads one "name value" pair after its name: a known item must carry a number,
 * and an unknown one's value is skipped whole.
 */
D_STATIC
enum dj_imap_error
d_imap_internal_status_pair(
    struct dj_imap_lexer*       _lexer,
    struct dj_pack_text         _name,
    struct dj_imap_status_data* _data
)
{
    struct dj_imap_token     token = { 0 };
    enum dj_imap_status_item item  = D_IMAP_STATUS_MESSAGES;
    enum dj_imap_error       error = D_IMAP_OK;

    // an item this version does not know is skipped, whatever its value
    if (!d_imap_status_item_from_name(_name,
                                      &item))
    {
        return d_imap_internal_skip_value(_lexer);
    }

    error = d_imap_lexer_next(_lexer,
                              0,
                              &token);

    if (error != D_IMAP_OK)
    {
        return error;
    }

    // the input ran out before the number
    if (token.kind == D_IMAP_TOKEN_END)
    {
        return D_IMAP_ERROR_INCOMPLETE;
    }

    // an item's value is a number
    if (token.kind != D_IMAP_TOKEN_NUMBER)
    {
        return D_IMAP_ERROR_MALFORMED;
    }

    return d_imap_internal_status_store(_data,
                                        item,
                                        token.number);
}

/**
 * @brief Reads the pairs of a STATUS list, through its ")".
 *
 * @param[in,out] _lexer  the lexer.
 * @param[in,out] _data   the STATUS data.
 * @return D_IMAP_OK; D_IMAP_ERROR_INCOMPLETE when the input ends before the
 *         ")"; or a pair's error.
 *
 * The pairs of a STATUS list, after its "(" and through its ")". Running out of
 * input before the ")" is INCOMPLETE rather than MALFORMED, since more of the
 * line may yet arrive.
 */
D_STATIC
enum dj_imap_error
d_imap_internal_status_pairs(
    struct dj_imap_lexer*       _lexer,
    struct dj_imap_status_data* _data
)
{
    struct dj_imap_token token = { 0 };
    enum dj_imap_error   error = D_IMAP_OK;

    // each pair is a name atom and its value, until ")"
    while (error == D_IMAP_OK)
    {
        error = d_imap_lexer_next(_lexer,
                                  0,
                                  &token);

        // the pairs end at the closing parenthesis
        if ( (error != D_IMAP_OK) ||
             (token.kind == D_IMAP_TOKEN_RPAREN) )
        {
            break;
        }

        // the input ran out inside the list
        if (token.kind == D_IMAP_TOKEN_END)
        {
            error = D_IMAP_ERROR_INCOMPLETE;
        }
        else if (token.kind != D_IMAP_TOKEN_ATOM)
        {
            error = D_IMAP_ERROR_MALFORMED;
        }
        else
        {
            error = d_imap_internal_status_pair(_lexer,
                                                token.text,
                                                _data);
        }
    }

    return error;
}

/*
d_imap_status_data_parse
  "(" then the pairs then nothing but a line end, parsed into a local that is
copied out only on success.
*/
enum dj_imap_error
d_imap_status_data_parse(
    struct dj_pack_text         _list,
    struct dj_imap_status_data* _data
)
{
    static const struct dj_imap_status_data empty = { 0 };
    struct dj_imap_status_data              data  = empty;
    struct dj_imap_lexer                    lexer = { 0 };
    struct dj_imap_token                    token = { 0 };
    enum dj_imap_error                      error = D_IMAP_OK;

    if ( (!_data) ||
         (!d_imap_internal_text_is_valid(_list)) )
    {
        return D_IMAP_ERROR_INVALID_ARGUMENT;
    }

    d_imap_lexer_init(&lexer,
                      _list);
    error = d_imap_lexer_next(&lexer,
                              0,
                              &token);

    // the pairs start with a parenthesis
    if ( (error == D_IMAP_OK) &&
         (token.kind != D_IMAP_TOKEN_LPAREN) )
    {
        error = (token.kind == D_IMAP_TOKEN_END) ? D_IMAP_ERROR_INCOMPLETE
                                                 : D_IMAP_ERROR_MALFORMED;
    }

    if (error == D_IMAP_OK)
    {
        error = d_imap_internal_status_pairs(&lexer,
                                             &data);
    }

    if (error == D_IMAP_OK)
    {
        error = d_imap_internal_expect_line_end(&lexer);
    }

    if (error == D_IMAP_OK)
    {
        *_data = data;
    }

    return error;
}

// dj_imap_internal_string_class
//   struct: what one pass over a string learns: whether every octet may appear
// in an atom, whether no octet forbids a quoted string, and whether the string
// holds a NUL, which no form can carry.
struct dj_imap_internal_string_class
{
    bool atom;
    bool quotable;
    bool has_nul;
};

/*
d_imap_internal_classify
  Classifies a string for the writers. Control characters send a string to a
literal even though the grammar would quote them (see imap.h section 9.2).
Octets above 0x7F are quotable only as valid UTF-8 under D_IMAP_STRING_UTF8.
"NIL" and the empty string are never atoms.
*/
D_STATIC
struct dj_imap_internal_string_class
d_imap_internal_classify(
    struct dj_pack_text _value,
    uint32_t            _flags
)
{
    struct dj_imap_internal_string_class result    = { true, true, false };
    bool                                 eight_bit = false;
    const bool                           wildcards =
        ((_flags & D_IMAP_STRING_LIST_WILDCARDS) != 0u);

    for (size_t i = 0; i < _value.length; ++i)
    {
        const unsigned char c = (unsigned char)_value.data[i];

        // an 8-bit octet needs a literal, or UTF-8 allowed
        if (c >= 0x80)
        {
            eight_bit   = true;
            result.atom = false;
        }
        else if ( (c < 0x20) ||
                  (c == 0x7F) )
        {
            result.has_nul  = ( (result.has_nul) ||
                                (c == 0) );
            result.atom     = false;
            result.quotable = false;
        }
        else if ( (!d_imap_internal_is_astring_char(c)) &&
                  ( (!wildcards) ||
                    ( (c != '%') &&
                      (c != '*') ) ) )
        {
            result.atom = false;
        }
    }

    if ( (eight_bit) &&
         ( ((_flags & D_IMAP_STRING_UTF8) == 0u) ||
           (!d_imap_internal_utf8_is_valid(_value)) ) )
    {
        result.quotable = false;
    }

    if ( (_value.length == 0) ||
         (d_net_ascii_ieq_cstr(_value,
                               "NIL")) )
    {
        result.atom = false;
    }

    return result;
}

/*
d_imap_internal_literal_form
  Non-synchronizing when LITERAL+ allows any size, or LITERAL- allows this
one; synchronizing otherwise.
*/
D_STATIC
enum dj_imap_string_form
d_imap_internal_literal_form(
    uint64_t _size,
    uint32_t _flags
)
{
    // a non-synchronizing literal where the server allows it
    if ( ((_flags & D_IMAP_STRING_LITERAL_PLUS) != 0u) ||
         ( ((_flags & D_IMAP_STRING_LITERAL_MINUS) != 0u) &&
           (_size <= D_IMAP_LITERAL_MINUS_MAX) ) )
    {
        return D_IMAP_STRING_LITERAL_NONSYNC;
    }

    return D_IMAP_STRING_LITERAL;
}

/**
 * @brief Writes a quoted string, its specials escaped.
 *
 * @param[in] _sink   the sink.
 * @param[in] _value  the value.
 * @return D_IMAP_OK, or D_IMAP_ERROR_SINK when the sink refuses.
 *
 * Writes '"', the escaped value, and '"'. Runs between specials go out whole;
 * each special is preceded by a backslash and then leads the next run.
 */
D_STATIC
enum dj_imap_error
d_imap_internal_write_quoted(
    struct dj_pack_sink _sink,
    struct dj_pack_text _value
)
{
    enum dj_imap_error error = d_imap_internal_emit(_sink,
                                                    "\"",
                                                    1);
    size_t             start = 0;

    for (size_t i = 0; i < _value.length; ++i)
    {
        // a quote and a backslash are escaped within quotes
        if ( (_value.data[i] == '"') ||
             (_value.data[i] == '\\') )
        {
            error = d_imap_internal_emit_after(error,
                                               _sink,
                                               _value.data + start,
                                               i - start);
            error = d_imap_internal_emit_after(error,
                                               _sink,
                                               "\\",
                                               1);
            start = i;
        }
    }

    error = d_imap_internal_emit_after(error,
                                       _sink,
                                       _value.data + start,
                                       _value.length - start);

    return d_imap_internal_emit_after(error,
                                      _sink,
                                      "\"",
                                      1);
}

/**
 * @brief Writes "{n}" or "{n+}" and the CRLF.
 *
 * @param[in] _sink  the sink.
 * @param[in] _size  the literal's size.
 * @param[in] _form  synchronizing, or not.
 * @return D_IMAP_OK, or D_IMAP_ERROR_SINK when the sink refuses.
 *
 * Builds "{n}" or "{n+}" and the CRLF in one buffer: one brace, twenty digits,
 * the plus, the other brace, and two octets of line break.
 */
D_STATIC
enum dj_imap_error
d_imap_internal_write_literal_prefix(
    struct dj_pack_sink      _sink,
    uint64_t                 _size,
    enum dj_imap_string_form _form
)
{
    char   line[25];  // filled before it is read
    size_t used = 0;

    line[used++] = '{';
    d_imap_internal_append_decimal(line,
                                   &used,
                                   _size,
                                   1);

    // "+" marks a literal that waits for no go-ahead
    if (_form == D_IMAP_STRING_LITERAL_NONSYNC)
    {
        line[used++] = '+';
    }

    line[used++] = '}';
    line[used++] = '\r';
    line[used++] = '\n';

    return d_imap_internal_emit(_sink,
                                line,
                                used);
}

/*
d_imap_astring_form
  The classification, reduced to a form: atom, else quoted, else a literal
whose synchronization the flags decide.
*/
enum dj_imap_error
d_imap_astring_form(
    struct dj_pack_text       _value,
    uint32_t                  _flags,
    enum dj_imap_string_form* _form
)
{
    struct dj_imap_internal_string_class kind = { 0 };

    if ( (!_form) ||
         (!d_imap_internal_text_is_valid(_value)) )
    {
        return D_IMAP_ERROR_INVALID_ARGUMENT;
    }

    kind = d_imap_internal_classify(_value,
                                    _flags);

    // a NUL goes in no string IMAP can carry
    if (kind.has_nul)
    {
        return D_IMAP_ERROR_ENCODING;
    }

    // the lightest form that carries the value: atom, quoted, then literal
    if (kind.atom)
    {
        *_form = D_IMAP_STRING_ATOM;
    }
    else if (kind.quotable)
    {
        *_form = D_IMAP_STRING_QUOTED;
    }
    else
    {
        *_form = d_imap_internal_literal_form(_value.length,
                                              _flags);
    }

    return D_IMAP_OK;
}

/*
d_imap_astring_write
  The form is decided before any octet is written, which is what lets a
literal be refused for want of `_form` without leaving half a command behind.
*/
enum dj_imap_error
d_imap_astring_write(
    struct dj_pack_sink       _sink,
    struct dj_pack_text       _value,
    uint32_t                  _flags,
    enum dj_imap_string_form* _form
)
{
    enum dj_imap_string_form form  = D_IMAP_STRING_ATOM;
    enum dj_imap_error       error = D_IMAP_OK;

    if (!_sink.write)
    {
        return D_IMAP_ERROR_INVALID_ARGUMENT;
    }

    error = d_imap_astring_form(_value,
                                _flags,
                                &form);

    if (error != D_IMAP_OK)
    {
        return error;
    }

    // a caller that cannot see the form cannot follow a literal's prefix
    if ( (!_form) &&
         (form != D_IMAP_STRING_ATOM) &&
         (form != D_IMAP_STRING_QUOTED) )
    {
        return D_IMAP_ERROR_INVALID_ARGUMENT;
    }

    if (_form)
    {
        *_form = form;
    }

    // an atom goes as it is
    if (form == D_IMAP_STRING_ATOM)
    {
        return d_imap_internal_emit(_sink,
                                    _value.data,
                                    _value.length);
    }

    // a quoted string goes escaped
    if (form == D_IMAP_STRING_QUOTED)
    {
        return d_imap_internal_write_quoted(_sink,
                                            _value);
    }

    return d_imap_internal_write_literal_prefix(_sink,
                                                _value.length,
                                                form);
}

/*
d_imap_quoted_write
  Quotes regardless of whether an atom would do, for arguments the grammar
requires quoted, such as SEARCH text under some servers' parsers.
*/
enum dj_imap_error
d_imap_quoted_write(
    struct dj_pack_sink _sink,
    struct dj_pack_text _value,
    uint32_t            _flags
)
{
    if ( (!_sink.write) ||
         (!d_imap_internal_text_is_valid(_value)) )
    {
        return D_IMAP_ERROR_INVALID_ARGUMENT;
    }

    // a value no quoted string can carry
    if (!d_imap_internal_classify(_value,
                                  _flags).quotable)
    {
        return D_IMAP_ERROR_ENCODING;
    }

    return d_imap_internal_write_quoted(_sink,
                                        _value);
}

/*
d_imap_literal_prefix_write
  The number64 bound is checked here because it is the grammar's, and a
larger count could never be announced validly.
*/
enum dj_imap_error
d_imap_literal_prefix_write(
    struct dj_pack_sink       _sink,
    uint64_t                  _size,
    uint32_t                  _flags,
    enum dj_imap_string_form* _form
)
{
    enum dj_imap_string_form form = D_IMAP_STRING_ATOM;

    if (!_sink.write)
    {
        return D_IMAP_ERROR_INVALID_ARGUMENT;
    }

    // a size IMAP's numbers can carry
    if (_size > D_IMAP_NUMBER64_MAX)
    {
        return D_IMAP_ERROR_RANGE;
    }

    form = d_imap_internal_literal_form(_size,
                                        _flags);

    if (_form)
    {
        *_form = form;
    }

    return d_imap_internal_write_literal_prefix(_sink,
                                                _size,
                                                form);
}

/*
d_imap_quoted_unescape
  Emits the runs between escapes whole. An escape's second character is kept
as the first of the next run, which drops exactly the backslash.
*/
enum dj_imap_error
d_imap_quoted_unescape(
    struct dj_pack_sink _sink,
    struct dj_pack_text _content
)
{
    enum dj_imap_error error = D_IMAP_OK;
    size_t             start = 0;
    size_t             i     = 0;

    if ( (!_sink.write) ||
         (!d_imap_internal_text_is_valid(_content)) )
    {
        return D_IMAP_ERROR_INVALID_ARGUMENT;
    }

    // octet by octet, each escape taken as the octet after it
    while (i < _content.length)
    {
        if (_content.data[i] != '\\')
        {
            ++i;

            continue;
        }

        // only the two quoted-specials may follow a backslash
        if ( (i + 1 >= _content.length) ||
             ( (_content.data[i + 1] != '"') &&
               (_content.data[i + 1] != '\\') ) )
        {
            return D_IMAP_ERROR_MALFORMED;
        }

        error = d_imap_internal_emit_after(error,
                                           _sink,
                                           _content.data + start,
                                           i - start);
        start = i + 1;
        i    += 2;
    }

    return d_imap_internal_emit_after(error,
                                      _sink,
                                      _content.data + start,
                                      _content.length - start);
}

// dj_imap_internal_mutf7_encoder
//   struct: an encoding in progress: whether a BASE64 run is open, and the bits
// not yet written out as a character. At most 16 + 5 bits are ever pending, so
// 32 bits of storage never overflow.
struct dj_imap_internal_mutf7_encoder
{
    struct dj_imap_internal_writer writer;
    uint32_t                       bits;
    uint32_t                       count;
    bool                           shifted;
    bool                           escape;
};

/*
d_imap_internal_mutf7_unit
  Adds one UTF-16 code unit to the open run, opening it with "&" if needed,
and writes every whole sextet now available.
*/
D_STATIC
void
d_imap_internal_mutf7_unit(
    struct dj_imap_internal_mutf7_encoder* _encoder,
    uint32_t                               _unit
)
{
    // the first non-ASCII unit opens a run with '&'
    if (!_encoder->shifted)
    {
        d_imap_internal_writer_put(&_encoder->writer,
                                   '&');
        _encoder->shifted = true;
    }

    _encoder->bits   = (_encoder->bits << 16) | _unit;
    _encoder->count += 16;

    // write every whole sextet, most significant first
    while (_encoder->count >= 6)
    {
        uint32_t sextet = 0;

        _encoder->count -= 6;
        sextet           = (_encoder->bits >> _encoder->count) & 0x3Fu;
        d_imap_internal_writer_put(&_encoder->writer,
                                   d_net_base64_digit(sextet,
                                                      D_NET_BASE64_MODIFIED));
    }

    // keep only the bits still owed, so the next shift loses none
    _encoder->bits &= (1u << _encoder->count) - 1u;

    return;
}

/**
 * @brief Ends an open run: its bits, zero-padded to a sextet, then "-".
 *
 * @param[in,out] _encoder  the encoder.
 *
 * Ends an open run: the leftover bits, zero-padded to a sextet, then "-". The
 * decoder insists on that zero padding, so the encoder must produce it.
 */
D_STATIC
void
d_imap_internal_mutf7_close(
    struct dj_imap_internal_mutf7_encoder* _encoder
)
{
    // no run open, nothing to close
    if (!_encoder->shifted)
    {
        return;
    }

    // the bits left over, padded with zeros to a sextet
    if (_encoder->count > 0)
    {
        const uint32_t sextet =
            (_encoder->bits << (6 - _encoder->count)) & 0x3Fu;

        d_imap_internal_writer_put(&_encoder->writer,
                                   d_net_base64_digit(sextet,
                                                      D_NET_BASE64_MODIFIED));
    }

    d_imap_internal_writer_put(&_encoder->writer,
                               '-');
    _encoder->bits    = 0;
    _encoder->count   = 0;
    _encoder->shifted = false;

    return;
}

/*
d_imap_internal_mutf7_direct
  Writes a printable character as itself: "&" as "&-", and, when the output
is headed into a quoted string, '"' and '\' behind a backslash. Those two can
only appear here, never inside a BASE64 run, which is why escaping at this one
point is enough to make the whole output quotable.
*/
D_STATIC
void
d_imap_internal_mutf7_direct(
    struct dj_imap_internal_mutf7_encoder* _encoder,
    char                                   _c
)
{
    d_imap_internal_mutf7_close(_encoder);

    // within a quoted name, quote and backslash are escaped
    if ( (_encoder->escape) &&
         ( (_c == '"') ||
           (_c == '\\') ) )
    {
        d_imap_internal_writer_put(&_encoder->writer,
                                   '\\');
    }

    d_imap_internal_writer_put(&_encoder->writer,
                               _c);

    // '&' itself is written "&-"
    if (_c == '&')
    {
        d_imap_internal_writer_put(&_encoder->writer,
                                   '-');
    }

    return;
}

/**
 * @brief Encodes valid UTF-8 without NUL to modified UTF-7.
 *
 * @param[in] _sink    the sink.
 * @param[in] _utf8    the name.
 * @param[in] _escape  whether the output is a quoted string's, its specials
 *                     escaped.
 * @return D_IMAP_OK, or D_IMAP_ERROR_SINK when the sink refuses.
 *
 * The encoder proper, over input already known to be valid UTF-8 without NUL.
 * Printable US-ASCII stands for itself; everything else joins a BASE64 run as
 * UTF-16, a supplementary character as its surrogate pair.
 */
D_STATIC
enum dj_imap_error
d_imap_internal_mutf7_encode(
    struct dj_pack_sink _sink,
    struct dj_pack_text _utf8,
    bool                _escape
)
{
    struct dj_imap_internal_mutf7_encoder encoder = { 0 };

    const unsigned char* data     = (const unsigned char*)_utf8.data;
    size_t               position = 0;

    d_imap_internal_writer_init(&encoder.writer,
                                _sink);
    encoder.bits    = 0;
    encoder.count   = 0;
    encoder.shifted = false;
    encoder.escape  = _escape;

    // code point by code point
    while (position < _utf8.length)
    {
        uint32_t code_point = 0;

        position += d_imap_internal_utf8_next(data + position,
                                              _utf8.length - position,
                                              &code_point);

        // printable ASCII goes as itself; the rest joins a run
        if ( (code_point >= 0x20u) &&
             (code_point <= 0x7Eu) )
        {
            d_imap_internal_mutf7_direct(&encoder,
                                         (char)code_point);
        }
        else if (code_point < 0x10000u)
        {
            d_imap_internal_mutf7_unit(&encoder,
                                       code_point);
        }
        else
        {
            const uint32_t offset = code_point - 0x10000u;

            d_imap_internal_mutf7_unit(&encoder,
                                       0xD800u | (offset >> 10));
            d_imap_internal_mutf7_unit(&encoder,
                                       0xDC00u | (offset & 0x3FFu));
        }
    }

    d_imap_internal_mutf7_close(&encoder);

    return d_imap_internal_writer_finish(&encoder.writer);
}

/*
d_imap_internal_name_is_encodable
  Mailbox input must be valid UTF-8 without NUL. Checked in full before the
encoder writes anything, so bad input never leaves a partial name behind.
*/
D_STATIC
bool
d_imap_internal_name_is_encodable(
    struct dj_pack_text _name
)
{
    // a NUL is no part of a mailbox name
    if ( (_name.length != 0) &&
         (memchr(_name.data,
                 '\0',
                 _name.length) != NULL) )
    {
        return false;
    }

    return d_imap_internal_utf8_is_valid(_name);
}

/*
d_imap_mutf7_encode
  Validation, then the encoder without escaping.
*/
enum dj_imap_error
d_imap_mutf7_encode(
    struct dj_pack_sink _sink,
    struct dj_pack_text _utf8
)
{
    if ( (!_sink.write) ||
         (!d_imap_internal_text_is_valid(_utf8)) )
    {
        return D_IMAP_ERROR_INVALID_ARGUMENT;
    }

    if (!d_imap_internal_name_is_encodable(_utf8))
    {
        return D_IMAP_ERROR_ENCODING;
    }

    return d_imap_internal_mutf7_encode(_sink,
                                        _utf8,
                                        false);
}

/**
 * @brief Takes one decoded UTF-16 unit.
 *
 * @param[in,out] _writer  the writer.
 * @param[in]     _unit    the unit.
 * @param[in,out] _high    a high surrogate waiting for its partner, or 0.
 * @return D_IMAP_OK, or D_IMAP_ERROR_ENCODING for a lone surrogate, or a
 *         character required to represent itself.
 *
 * Takes one decoded UTF-16 unit. A high surrogate waits in `*_high` for its
 * partner; any other unit must not be the partner of nothing, and must not be a
 * character that was required to represent itself: printable US-ASCII, or NUL,
 * which no mailbox name may hold.
 */
D_STATIC
enum dj_imap_error
d_imap_internal_mutf7_accept(
    struct dj_imap_internal_writer* _writer,
    uint32_t                        _unit,
    uint32_t*                       _high
)
{
    // a high surrogate waits for its low half
    if ( (_unit >= 0xD800u) &&
         (_unit <= 0xDBFFu) )
    {
        // two high halves in a row
        if (*_high != 0u)
        {
            return D_IMAP_ERROR_ENCODING;
        }

        *_high = _unit;

        return D_IMAP_OK;
    }

    // a low surrogate completes the pair
    if ( (_unit >= 0xDC00u) &&
         (_unit <= 0xDFFFu) )
    {
        // a low half with no high one
        if (*_high == 0u)
        {
            return D_IMAP_ERROR_ENCODING;
        }

        d_imap_internal_writer_utf8(_writer,
                                    0x10000u +
                                    ((*_high - 0xD800u) << 10) +
                                    (_unit - 0xDC00u));
        *_high = 0;

        return D_IMAP_OK;
    }

    // an unpaired half, a NUL, or ASCII that should have gone as itself
    if ( (*_high != 0u) ||
         (_unit == 0u) ||
         ( (_unit >= 0x20u) &&
           (_unit <= 0x7Eu) ) )
    {
        return D_IMAP_ERROR_ENCODING;
    }

    d_imap_internal_writer_utf8(_writer,
                                _unit);

    return D_IMAP_OK;
}

/**
 * @brief Decodes the BASE64 run whose "&" is at `*_position`.
 *
 * @param[in,out] _writer    the writer.
 * @param[in]     _text      the name.
 * @param[in,out] _position  on the "&"; moved past the closing "-".
 * @return D_IMAP_OK, or D_IMAP_ERROR_ENCODING for a run that is not the one
 *         encoding of its units.
 *
 * Decodes the BASE64 run whose "&" is at `*_position`, through its closing "-".
 * Every 16 bits make a unit. The run must yield at least one unit, end with no
 * surrogate pending, and leave fewer than six padding bits, all zero; those are
 * the conditions under which exactly one encoding exists for a name, which is
 * what makes names comparable after decoding.
 */
D_STATIC
enum dj_imap_error
d_imap_internal_mutf7_run(
    struct dj_imap_internal_writer* _writer,
    struct dj_pack_text             _text,
    size_t*                         _position
)
{
    size_t             i     = *_position + 1;
    uint32_t           bits  = 0;
    uint32_t           count = 0;
    uint32_t           high  = 0;
    bool               any   = false;
    enum dj_imap_error error = D_IMAP_OK;

    for (;
         ( (i < _text.length)     &&
           (_text.data[i] != '-') );
         ++i)
    {
        const int value = d_net_base64_value(_text.data[i],
                                             D_NET_BASE64_MODIFIED);

        // a character outside modified base64
        if (value < 0)
        {
            return D_IMAP_ERROR_ENCODING;
        }

        bits   = (bits << 6) | (uint32_t)value;
        count += 6;

        // every 16 bits are a UTF-16 unit
        if (count >= 16)
        {
            count -= 16;
            error  = d_imap_internal_mutf7_accept(_writer,
                                                  (bits >> count) & 0xFFFFu,
                                                  &high);
            bits  &= (1u << count) - 1u;
            any    = true;

            if (error != D_IMAP_OK)
            {
                return error;
            }
        }
    }

    // a run that never closes, is empty, leaves a half pair, or has bits over
    if ( (i >= _text.length) ||
         (!any) ||
         (high != 0u) ||
         (count >= 6) ||
         (bits != 0u) )
    {
        return D_IMAP_ERROR_ENCODING;
    }

    *_position = i + 1;

    return D_IMAP_OK;
}

/**
 * @brief Decodes modified UTF-7, strictly.
 *
 * @param[in] _sink     the sink.
 * @param[in] _text     the name.
 * @param[in] _escaped  whether it is a quoted string's raw content.
 * @return D_IMAP_OK; D_IMAP_ERROR_ENCODING; D_IMAP_ERROR_MALFORMED for a bad
 *         escape in quoted content; or D_IMAP_ERROR_SINK.
 *
 * The strict decoder. `after_run` catches a null shift: a run that closes and
 * is immediately reopened, which RFC 3501 forbids because the two runs should
 * have been one. With `_escaped`, the input is a quoted string's raw content;
 * its escapes can only stand for '"' and '\', both printable, so they are
 * resolved on the direct path and a backslash inside a run is simply invalid.
 */
D_STATIC
enum dj_imap_error
d_imap_internal_mutf7_decode(
    struct dj_pack_sink _sink,
    struct dj_pack_text _text,
    bool                _escaped
)
{
    struct dj_imap_internal_writer writer    = { 0 };
    size_t                         i         = 0;
    bool                           after_run = false;
    enum dj_imap_error             error     = D_IMAP_OK;

    d_imap_internal_writer_init(&writer,
                                _sink);

    while ( (i < _text.length) &&
            (error == D_IMAP_OK) )
    {
        unsigned char c    = (unsigned char)_text.data[i];
        const bool    amp  = (c == '&');
        const bool    lone = ( (amp) &&
                               (i + 1 < _text.length) &&
                               (_text.data[i + 1] == '-') );

        // '&' not followed by '-' opens a run; two runs may not touch
        if ( (amp) &&
             (!lone) )
        {
            error     = (after_run) ? D_IMAP_ERROR_ENCODING
                                    : d_imap_internal_mutf7_run(&writer,
                                                                _text,
                                                                &i);
            after_run = true;

            continue;
        }

        // an escape within a quoted name
        if ( (_escaped) &&
             (c == '\\') )
        {
            ++i;
            c = (i < _text.length) ? (unsigned char)_text.data[i] : 0;
            error = ( (c == '"') ||
                      (c == '\\') ) ? D_IMAP_OK
                                    : D_IMAP_ERROR_MALFORMED;
        }
        else if ( (c < 0x20) ||
                  (c > 0x7E) )
        {
            error = D_IMAP_ERROR_ENCODING;
        }

        d_imap_internal_writer_put(&writer,
                                   (char)c);
        i        += (lone) ? 2u : 1u;
        after_run = false;
    }

    if (error != D_IMAP_OK)
    {
        return error;
    }

    return d_imap_internal_writer_finish(&writer);
}

/*
d_imap_mutf7_decode
  The strict decoder over unescaped input.
*/
enum dj_imap_error
d_imap_mutf7_decode(
    struct dj_pack_sink _sink,
    struct dj_pack_text _mutf7
)
{
    if ( (!_sink.write) ||
         (!d_imap_internal_text_is_valid(_mutf7)) )
    {
        return D_IMAP_ERROR_INVALID_ARGUMENT;
    }

    return d_imap_internal_mutf7_decode(_sink,
                                        _mutf7,
                                        false);
}

/*
d_imap_internal_name_needs_quotes
  Whether a name's modified UTF-7 form must be quoted. That form's direct
characters are exactly the name's printable US-ASCII characters, and its
BASE64 runs use only atom-safe characters ("&", "-", letters, digits, "+",
","), so the question is answerable from the UTF-8 name without encoding it.
*/
D_STATIC
bool
d_imap_internal_name_needs_quotes(
    struct dj_pack_text _name,
    uint32_t            _flags
)
{
    const bool wildcards = ((_flags & D_IMAP_STRING_LIST_WILDCARDS) != 0u);

    // an empty name, and NIL, need quotes
    if ( (_name.length == 0) ||
         (d_net_ascii_ieq_cstr(_name,
                               "NIL")) )
    {
        return true;
    }

    for (size_t i = 0; i < _name.length; ++i)
    {
        const unsigned char c = (unsigned char)_name.data[i];

        // a character an atom cannot hold; list wildcards may pass
        if ( (c >= 0x20) &&
             (c <= 0x7E) &&
             (!d_imap_internal_is_astring_char(c)) &&
             ( (!wildcards) ||
               ( (c != '%') &&
                 (c != '*') ) ) )
        {
            return true;
        }
    }

    return false;
}

/*
d_imap_mailbox_write
  Under UTF8=ACCEPT a name is an ordinary astring. Otherwise it is encoded
straight into the sink, inside quotes when needed, with the encoder escaping
the only two characters that quoting requires; no intermediate copy exists.
*/
enum dj_imap_error
d_imap_mailbox_write(
    struct dj_pack_sink       _sink,
    struct dj_pack_text       _name,
    uint32_t                  _flags,
    enum dj_imap_string_form* _form
)
{
    bool               quoted = false;
    enum dj_imap_error error  = D_IMAP_OK;

    if ( (!_sink.write) ||
         (!d_imap_internal_text_is_valid(_name)) )
    {
        return D_IMAP_ERROR_INVALID_ARGUMENT;
    }

    // under UTF8=ACCEPT, the name goes as UTF-8
    if ((_flags & D_IMAP_STRING_UTF8) != 0u)
    {
        return d_imap_astring_write(_sink,
                                    _name,
                                    _flags,
                                    _form);
    }

    // a name with a NUL is no name
    if (!d_imap_internal_name_is_encodable(_name))
    {
        return D_IMAP_ERROR_ENCODING;
    }

    quoted = d_imap_internal_name_needs_quotes(_name,
                                               _flags);

    if (_form)
    {
        *_form = (quoted) ? D_IMAP_STRING_QUOTED : D_IMAP_STRING_ATOM;
    }

    if (quoted)
    {
        error = d_imap_internal_emit(_sink,
                                     "\"",
                                     1);
    }

    if (error == D_IMAP_OK)
    {
        error = d_imap_internal_mutf7_encode(_sink,
                                             _name,
                                             quoted);
    }

    // an unquoted name needs no closing quote
    if (!quoted)
    {
        return error;
    }

    return d_imap_internal_emit_after(error,
                                      _sink,
                                      "\"",
                                      1);
}

/*
d_imap_mailbox_is_inbox
  RFC 3501 section 5.1: INBOX is case-insensitive; every other name compares
exactly.
*/
bool
d_imap_mailbox_is_inbox(
    struct dj_pack_text _name
)
{
    if (!d_imap_internal_text_is_valid(_name))
    {
        return false;
    }

    return d_net_ascii_ieq_cstr(_name,
                                "INBOX");
}

/*
d_imap_internal_writer_seq_number
  Writes one sequence number, or "*" for D_IMAP_SEQ_STAR.
*/
D_STATIC
void
d_imap_internal_writer_seq_number(
    struct dj_imap_internal_writer* _writer,
    uint32_t                        _value
)
{
    // "*", the largest number in use
    if (_value == D_IMAP_SEQ_STAR)
    {
        d_imap_internal_writer_put(_writer,
                                   '*');
    }
    else
    {
        d_imap_internal_writer_decimal(_writer,
                                       _value);
    }

    return;
}

/*
d_imap_seqset_write
  Ranges go out as given, neither sorted nor merged: IMAP accepts any order,
and the caller's may be deliberate.
*/
enum dj_imap_error
d_imap_seqset_write(
    struct dj_pack_sink             _sink,
    const struct dj_imap_seq_range* _ranges,
    size_t                          _count
)
{
    struct dj_imap_internal_writer writer = { 0 };

    if ( (!_sink.write) ||
         (!_ranges) ||
         (_count == 0) )
    {
        return D_IMAP_ERROR_INVALID_ARGUMENT;
    }

    d_imap_internal_writer_init(&writer,
                                _sink);

    for (size_t i = 0; i < _count; ++i)
    {
        // a comma between ranges
        if (i > 0)
        {
            d_imap_internal_writer_put(&writer,
                                       ',');
        }

        d_imap_internal_writer_seq_number(&writer,
                                          _ranges[i].first);

        // a range whose ends agree is a single number
        if (_ranges[i].last != _ranges[i].first)
        {
            d_imap_internal_writer_put(&writer,
                                       ':');
            d_imap_internal_writer_seq_number(&writer,
                                              _ranges[i].last);
        }
    }

    return d_imap_internal_writer_finish(&writer);
}

/**
 * @brief Reads "*" or a non-zero number, and advances past it.
 *
 * @param[in]     _text      the set.
 * @param[in,out] _position  where it starts; moved past it.
 * @param[out]    _value     the number, or D_IMAP_SEQ_STAR.
 * @return D_IMAP_OK; D_IMAP_ERROR_RANGE for 0, or a value past 32 bits; or
 *         D_IMAP_ERROR_MALFORMED.
 *
 * Reads "*" or a nz-number at `*_position` and advances past it. Leading zeros
 * are tolerated; the value 0 is not, since it names no message.
 */
D_STATIC
enum dj_imap_error
d_imap_internal_seq_number(
    struct dj_pack_text _text,
    size_t*             _position,
    uint32_t*           _value
)
{
    size_t             end   = *_position;
    uint64_t           value = 0;
    enum dj_imap_error error = D_IMAP_OK;

    // "*" stands for the largest number in use
    if ( (end < _text.length) &&
         (_text.data[end] == '*') )
    {
        *_value    = D_IMAP_SEQ_STAR;
        *_position = end + 1;

        return D_IMAP_OK;
    }

    while ( (end < _text.length) &&
            (d_imap_internal_is_digit((unsigned char)_text.data[end])) )
    {
        ++end;
    }

    error = d_imap_internal_parse_decimal(d_imap_internal_span(_text.data,
                                                               *_position,
                                                               end),
                                          D_IMAP_NUMBER_MAX,
                                          &value);

    if (error != D_IMAP_OK)
    {
        return error;
    }

    // sequence numbers start at 1
    if (value == 0u)
    {
        return D_IMAP_ERROR_RANGE;
    }

    *_value    = (uint32_t)value;
    *_position = end;

    return D_IMAP_OK;
}

/**
 * @brief Reads one element of a sequence set: a number, or two joined by ":".
 *
 * @param[in]     _text      the set.
 * @param[in,out] _position  where it starts; moved past it.
 * @param[out]    _range     the range.
 * @return D_IMAP_OK, or a number's error.
 *
 * Reads one element: a number, or two joined by ":".
 */
D_STATIC
enum dj_imap_error
d_imap_internal_seq_range(
    struct dj_pack_text       _text,
    size_t*                   _position,
    struct dj_imap_seq_range* _range
)
{
    enum dj_imap_error error = d_imap_internal_seq_number(_text,
                                                          _position,
                                                          &_range->first);

    if (error != D_IMAP_OK)
    {
        return error;
    }

    _range->last = _range->first;

    // a colon makes it a range
    if ( (*_position < _text.length) &&
         (_text.data[*_position] == ':') )
    {
        ++*_position;
        error = d_imap_internal_seq_number(_text,
                                           _position,
                                           &_range->last);
    }

    return error;
}

/*
d_imap_seqset_parse
  One left-to-right pass. Elements beyond the capacity are still parsed and
counted, so a measuring call and a filling call agree on the count and on
whether the text is valid at all.
*/
enum dj_imap_error
d_imap_seqset_parse(
    struct dj_pack_text       _text,
    struct dj_imap_seq_range* _ranges,
    size_t                    _capacity,
    size_t*                   _count
)
{
    size_t position = 0;
    size_t count    = 0;

    if ( (!_count) ||
         (!d_imap_internal_text_is_valid(_text)) ||
         ( (!_ranges) &&
           (_capacity != 0) ) )
    {
        return D_IMAP_ERROR_INVALID_ARGUMENT;
    }

    // elements separated by commas, to the end of the text
    for (;;)
    {
        struct dj_imap_seq_range range = { 0 };
        const enum dj_imap_error error = d_imap_internal_seq_range(_text,
                                                                   &position,
                                                                   &range);

        if (error != D_IMAP_OK)
        {
            return error;
        }

        // ranges past the caller's room are counted, not kept
        if (count < _capacity)
        {
            _ranges[count] = range;
        }

        ++count;

        // the set ends with the text
        if (position >= _text.length)
        {
            break;
        }

        // ranges are joined by commas
        if (_text.data[position] != ',')
        {
            return D_IMAP_ERROR_MALFORMED;
        }

        ++position;
    }

    *_count = count;

    return (count > _capacity) ? D_IMAP_ERROR_BUFFER_TOO_SMALL : D_IMAP_OK;
}

/*
d_imap_internal_seq_resolve
  A range end with "*" resolved to the largest number in use.
*/
D_STATIC
uint32_t
d_imap_internal_seq_resolve(
    uint32_t _value,
    uint32_t _largest
)
{
    return (_value == D_IMAP_SEQ_STAR) ? _largest : _value;
}

/*
d_imap_seqset_contains
  Each range is resolved and then ordered, so "4:2" behaves as "2:4", which
RFC 9051 section 9 requires. An empty mailbox resolves "*" to 0, which no
value matches.
*/
bool
d_imap_seqset_contains(
    const struct dj_imap_seq_range* _ranges,
    size_t                          _count,
    uint32_t                        _value,
    uint32_t                        _largest
)
{
    // no ranges, or 0: nothing is in the set
    if ( (!_ranges) ||
         (_value == 0u) )
    {
        return false;
    }

    for (size_t i = 0; i < _count; ++i)
    {
        const uint32_t first = d_imap_internal_seq_resolve(_ranges[i].first,
                                                           _largest);
        const uint32_t last  = d_imap_internal_seq_resolve(_ranges[i].last,
                                                           _largest);
        const uint32_t low   = (first < last) ? first : last;
        const uint32_t high  = (first < last) ? last : first;

        // within this range, its ends in either order
        if ( (_value >= low) &&
             (_value <= high) )
        {
            return true;
        }
    }

    return false;
}

// dj_imap_internal_months
//   table: the English month abbreviations IMAP dates use, January first.
static const char* const dj_imap_internal_months[] =
{
    "Jan", "Feb", "Mar", "Apr", "May", "Jun",
    "Jul", "Aug", "Sep", "Oct", "Nov", "Dec"
};

D_STATIC_ASSERT(D_ARRAY_STATIC_SIZE(dj_imap_internal_months) == 12,
                "one abbreviation per month");

// dj_imap_internal_unix_min, dj_imap_internal_unix_max
//   constants: the Unix times of 0000-01-01T00:00:00 and 9999-12-31T23:59:59,
// the span a four-digit year can express.
static const int64_t dj_imap_internal_unix_min = INT64_C(-62167219200);
static const int64_t dj_imap_internal_unix_max = INT64_C(253402300799);

/*
d_imap_internal_month_length
  Days in a month of the proleptic Gregorian calendar; `_month` is 1..12.
*/
D_STATIC
int32_t
d_imap_internal_month_length(
    int32_t _year,
    int32_t _month
)
{
    static const int32_t lengths[12] =
    {
        31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31
    };

    const bool leap = ( ((_year % 4) == 0) &&
                        ( ((_year % 100) != 0) ||
                          ((_year % 400) == 0) ) );

    // February has 29 days in a leap year
    if ( (_month == 2) &&
         (leap) )
    {
        return 29;
    }

    return lengths[_month - 1];
}

/*
d_imap_internal_date_is_valid
  A four-digit year, a month, and a day that month has. The month is checked
before it indexes the length table.
*/
D_STATIC
bool
d_imap_internal_date_is_valid(
    struct dj_imap_datetime _datetime
)
{
    return ( (_datetime.year >= 0) &&
             (_datetime.year <= 9999) &&
             (_datetime.month >= 1) &&
             (_datetime.month <= 12) &&
             (_datetime.day >= 1) &&
             (_datetime.day <= d_imap_internal_month_length(_datetime.year,
                                                            _datetime.month)) );
}

/*
d_imap_internal_datetime_is_valid
  A valid date, a time of day admitting a leap second, and a zone within a
day of UTC.
*/
D_STATIC
bool
d_imap_internal_datetime_is_valid(
    struct dj_imap_datetime _datetime
)
{
    return ( (d_imap_internal_date_is_valid(_datetime)) &&
             (_datetime.hour >= 0) &&
             (_datetime.hour <= 23) &&
             (_datetime.minute >= 0) &&
             (_datetime.minute <= 59) &&
             (_datetime.second >= 0) &&
             (_datetime.second <= 60) &&
             (_datetime.zone >= -1439) &&
             (_datetime.zone <= 1439) );
}

/*
d_imap_internal_days_from_civil
  Days from 1970-01-01 to a proleptic Gregorian date, by Howard Hinnant's
era decomposition: counting the year from March puts the leap day last, so
every 400-year era has the same shape and no table of month offsets is
needed. Exact for every year this module admits.
*/
D_STATIC
int64_t
d_imap_internal_days_from_civil(
    int64_t _year,
    int64_t _month,
    int64_t _day
)
{
    const int64_t year  = (_month <= 2) ? (_year - 1) : _year;
    const int64_t era   = ((year >= 0) ? year : (year - 399)) / 400;
    const int64_t yoe   = year - (era * 400);
    const int64_t march = (_month > 2) ? (_month - 3) : (_month + 9);
    const int64_t doy   = (((153 * march) + 2) / 5) + _day - 1;
    const int64_t doe   = (yoe * 365) + (yoe / 4) - (yoe / 100) + doy;

    return (era * 146097) + doe - 719468;
}

/*
d_imap_internal_civil_from_days
  The inverse, by the same decomposition. Writes the date fields only.
*/
D_STATIC
void
d_imap_internal_civil_from_days(
    int64_t                  _days,
    struct dj_imap_datetime* _datetime
)
{
    const int64_t z     = _days + 719468;
    const int64_t era   = ((z >= 0) ? z : (z - 146096)) / 146097;
    const int64_t doe   = z - (era * 146097);
    const int64_t yoe   =
        (doe - (doe / 1460) + (doe / 36524) - (doe / 146096)) / 365;
    const int64_t doy   = doe - ((365 * yoe) + (yoe / 4) - (yoe / 100));
    const int64_t march = ((5 * doy) + 2) / 153;
    int64_t       month = (march < 10) ? (march + 3) : (march - 9);

    _datetime->year  = (int32_t)(yoe + (era * 400) + ((month <= 2) ? 1 : 0));
    _datetime->month = (int32_t)month;
    _datetime->day   = (int32_t)(doy - (((153 * march) + 2) / 5) + 1);

    return;
}

/*
d_imap_datetime_from_unix
  Shifts to local time, then splits days from seconds with floor division,
which C's truncating `/` only provides for non-negative values. The UTC value
is bounded first, loosely, so that adding the zone cannot overflow; the local
value is then bounded exactly.
*/
enum dj_imap_error
d_imap_datetime_from_unix(
    int64_t                  _seconds,
    int32_t                  _zone,
    struct dj_imap_datetime* _datetime
)
{
    struct dj_imap_datetime result        = { 0 };
    int64_t                 local         = 0;
    int64_t                 days          = 0;
    int64_t                 second_of_day = 0;

    if (!_datetime)
    {
        return D_IMAP_ERROR_INVALID_ARGUMENT;
    }

    // a zone within a day, and a time IMAP's years can name
    if ( (_zone < -1439) ||
         (_zone > 1439) ||
         (_seconds < dj_imap_internal_unix_min - 86400) ||
         (_seconds > dj_imap_internal_unix_max + 86400) )
    {
        return D_IMAP_ERROR_RANGE;
    }

    local = _seconds + ((int64_t)_zone * 60);

    // the local time, too
    if ( (local < dj_imap_internal_unix_min) ||
         (local > dj_imap_internal_unix_max) )
    {
        return D_IMAP_ERROR_RANGE;
    }

    days          = local / 86400;
    second_of_day = local % 86400;

    // times before 1970 divide toward the earlier day
    if (second_of_day < 0)
    {
        --days;
        second_of_day += 86400;
    }

    d_imap_internal_civil_from_days(days,
                                    &result);
    result.hour   = (int32_t)(second_of_day / 3600);
    result.minute = (int32_t)((second_of_day / 60) % 60);
    result.second = (int32_t)(second_of_day % 60);
    result.zone   = _zone;
    *_datetime    = result;

    return D_IMAP_OK;
}

/*
d_imap_datetime_to_unix
  Days since the epoch, plus the time of day, less the zone. A leap second is
simply one more second, landing on the next minute's first.
*/
enum dj_imap_error
d_imap_datetime_to_unix(
    struct dj_imap_datetime _datetime,
    int64_t*                _seconds
)
{
    int64_t days = 0;

    if (!_seconds)
    {
        return D_IMAP_ERROR_INVALID_ARGUMENT;
    }

    if (!d_imap_internal_datetime_is_valid(_datetime))
    {
        return D_IMAP_ERROR_RANGE;
    }

    days = d_imap_internal_days_from_civil(_datetime.year,
                                           _datetime.month,
                                           _datetime.day);

    *_seconds = (days * 86400) +
                ((int64_t)_datetime.hour * 3600) +
                ((int64_t)_datetime.minute * 60) +
                _datetime.second -
                ((int64_t)_datetime.zone * 60);

    return D_IMAP_OK;
}

/*
d_imap_internal_append_date
  Appends "d-Mon-yyyy" to a line under assembly: the day space-padded to two
characters when `_padded` (date-time's date-day-fixed), bare otherwise (a
SEARCH date). The date has been validated, so the month indexes safely.
*/
D_STATIC
void
d_imap_internal_append_date(
    char*                   _line,
    size_t*                 _used,
    struct dj_imap_datetime _datetime,
    bool                    _padded
)
{
    // date-time pads a one-digit day with a space
    if ( (_padded) &&
         (_datetime.day < 10) )
    {
        _line[(*_used)++] = ' ';
    }

    d_imap_internal_append_decimal(_line,
                                   _used,
                                   (uint64_t)_datetime.day,
                                   1);
    _line[(*_used)++] = '-';
    memcpy(_line + *_used,
           dj_imap_internal_months[_datetime.month - 1],
           3);
    *_used           += 3;
    _line[(*_used)++] = '-';
    d_imap_internal_append_decimal(_line,
                                   _used,
                                   (uint64_t)_datetime.year,
                                   4);

    return;
}

/*
d_imap_internal_append_time
  Appends "hh:mm:ss +zzzz", the zone as a sign and four digits of hours and
minutes; UTC is written "+0000".
*/
D_STATIC
void
d_imap_internal_append_time(
    char*                   _line,
    size_t*                 _used,
    struct dj_imap_datetime _datetime
)
{
    const int32_t zone =
        (_datetime.zone < 0) ? -_datetime.zone : _datetime.zone;
    const int32_t hhmm = ((zone / 60) * 100) + (zone % 60);

    d_imap_internal_append_decimal(_line,
                                   _used,
                                   (uint64_t)_datetime.hour,
                                   2);
    _line[(*_used)++] = ':';
    d_imap_internal_append_decimal(_line,
                                   _used,
                                   (uint64_t)_datetime.minute,
                                   2);
    _line[(*_used)++] = ':';
    d_imap_internal_append_decimal(_line,
                                   _used,
                                   (uint64_t)_datetime.second,
                                   2);
    _line[(*_used)++] = ' ';
    _line[(*_used)++] = (_datetime.zone < 0) ? '-' : '+';
    d_imap_internal_append_decimal(_line,
                                   _used,
                                   (uint64_t)hhmm,
                                   4);

    return;
}

/*
d_imap_date_write
  The date assembled in one buffer and emitted in one call: at most two day
digits, three dashes and letters, and four year digits.
*/
enum dj_imap_error
d_imap_date_write(
    struct dj_pack_sink     _sink,
    struct dj_imap_datetime _datetime
)
{
    char   line[16];  // filled before it is read
    size_t used = 0;

    if (!_sink.write)
    {
        return D_IMAP_ERROR_INVALID_ARGUMENT;
    }

    if (!d_imap_internal_date_is_valid(_datetime))
    {
        return D_IMAP_ERROR_RANGE;
    }

    d_imap_internal_append_date(line,
                                &used,
                                _datetime,
                                false);

    return d_imap_internal_emit(_sink,
                                line,
                                used);
}

/*
d_imap_datetime_write
  The quoted date-time assembled in one buffer: 28 characters with quotes.
*/
enum dj_imap_error
d_imap_datetime_write(
    struct dj_pack_sink     _sink,
    struct dj_imap_datetime _datetime
)
{
    char   line[32];  // filled before it is read
    size_t used = 0;

    if (!_sink.write)
    {
        return D_IMAP_ERROR_INVALID_ARGUMENT;
    }

    if (!d_imap_internal_datetime_is_valid(_datetime))
    {
        return D_IMAP_ERROR_RANGE;
    }

    line[used++] = '"';
    d_imap_internal_append_date(line,
                                &used,
                                _datetime,
                                true);
    line[used++] = ' ';
    d_imap_internal_append_time(line,
                                &used,
                                _datetime);
    line[used++] = '"';

    return d_imap_internal_emit(_sink,
                                line,
                                used);
}

// dj_imap_internal_cursor
//   struct: a read position in text, for the character-level date grammar.
struct dj_imap_internal_cursor
{
    struct dj_pack_text text;
    size_t              position;
};

/*
d_imap_internal_cursor_peek
  The next octet, or -1 at the end.
*/
D_STATIC
int
d_imap_internal_cursor_peek(
    const struct dj_imap_internal_cursor* _cursor
)
{
    // past the end
    if (_cursor->position >= _cursor->text.length)
    {
        return -1;
    }

    return (unsigned char)_cursor->text.data[_cursor->position];
}

/*
d_imap_internal_cursor_take
  Consumes the next octet if it is `_c`.
*/
D_STATIC
bool
d_imap_internal_cursor_take(
    struct dj_imap_internal_cursor* _cursor,
    char                            _c
)
{
    if (d_imap_internal_cursor_peek(_cursor) != (unsigned char)_c)
    {
        return false;
    }

    ++_cursor->position;

    return true;
}

/*
d_imap_internal_cursor_number
  Consumes between `_min` and `_max` digits (at most four, so the value fits)
and reports whether at least `_min` were there.
*/
D_STATIC
bool
d_imap_internal_cursor_number(
    struct dj_imap_internal_cursor* _cursor,
    size_t                          _min,
    size_t                          _max,
    int32_t*                        _value
)
{
    int32_t value = 0;
    size_t  count = 0;
    int     c     = d_imap_internal_cursor_peek(_cursor);

    // digits while they last, to the most asked for
    while ( (count < _max) &&
            (d_net_ascii_is_digit((char)c)) )
    {
        value = (value * 10) + (c - '0');
        ++_cursor->position;
        ++count;
        c = d_imap_internal_cursor_peek(_cursor);
    }

    *_value = value;

    return (count >= _min);
}

/*
d_imap_internal_cursor_month
  Consumes a three-letter month abbreviation in any case.
*/
D_STATIC
bool
d_imap_internal_cursor_month(
    struct dj_imap_internal_cursor* _cursor,
    int32_t*                        _month
)
{
    struct dj_pack_text word = { 0 };

    // too short for a month's name
    if (_cursor->text.length - _cursor->position < 3)
    {
        return false;
    }

    word = d_imap_internal_span(_cursor->text.data,
                                _cursor->position,
                                _cursor->position + 3);

    // the twelve names, in either case
    for (int32_t i = 0; i < 12; ++i)
    {
        if (d_net_ascii_ieq_cstr(word,
                                 dj_imap_internal_months[i]))
        {
            *_month            = i + 1;
            _cursor->position += 3;

            return true;
        }
    }

    return false;
}

/*
d_imap_internal_cursor_date
  "d-Mon-yyyy" with a one- or two-digit day; with `_padded`, one leading
space may pad a one-digit day, as date-time writes it.
*/
D_STATIC
bool
d_imap_internal_cursor_date(
    struct dj_imap_internal_cursor* _cursor,
    struct dj_imap_datetime*        _datetime,
    bool                            _padded
)
{
    // date-time's day may start with a space
    if (_padded)
    {
        (void)d_imap_internal_cursor_take(_cursor,
                                          ' ');
    }

    return ( (d_imap_internal_cursor_number(_cursor,
                                            1,
                                            2,
                                            &_datetime->day)) &&
             (d_imap_internal_cursor_take(_cursor,
                                          '-')) &&
             (d_imap_internal_cursor_month(_cursor,
                                           &_datetime->month)) &&
             (d_imap_internal_cursor_take(_cursor,
                                          '-')) &&
             (d_imap_internal_cursor_number(_cursor,
                                            4,
                                            4,
                                            &_datetime->year)) );
}

/*
d_imap_internal_cursor_time
  "hh:mm:ss", two digits each.
*/
D_STATIC
bool
d_imap_internal_cursor_time(
    struct dj_imap_internal_cursor* _cursor,
    struct dj_imap_datetime*        _datetime
)
{
    return ( (d_imap_internal_cursor_number(_cursor,
                                            2,
                                            2,
                                            &_datetime->hour)) &&
             (d_imap_internal_cursor_take(_cursor,
                                          ':')) &&
             (d_imap_internal_cursor_number(_cursor,
                                            2,
                                            2,
                                            &_datetime->minute)) &&
             (d_imap_internal_cursor_take(_cursor,
                                          ':')) &&
             (d_imap_internal_cursor_number(_cursor,
                                            2,
                                            2,
                                            &_datetime->second)) );
}

/**
 * @brief Reads "+hhmm" or "-hhmm" as minutes east of UTC.
 *
 * @param[in,out] _cursor  the cursor.
 * @param[out]    _zone    the minutes.
 * @return D_IMAP_OK; D_IMAP_ERROR_MALFORMED; or D_IMAP_ERROR_RANGE for minutes
 *         of 60 or more.
 *
 * "+hhmm" or "-hhmm" into minutes east of UTC. Syntax failures are MALFORMED;
 * minutes of 60 or more are RANGE, since the text was well formed.
 */
D_STATIC
enum dj_imap_error
d_imap_internal_cursor_zone(
    struct dj_imap_internal_cursor* _cursor,
    int32_t*                        _zone
)
{
    int32_t sign = 1;
    int32_t hhmm = 0;

    // a zone's sign
    if (d_imap_internal_cursor_take(_cursor,
                                    '-'))
    {
        sign = -1;
    }
    else if (!d_imap_internal_cursor_take(_cursor,
                                          '+'))
    {
        return D_IMAP_ERROR_MALFORMED;
    }

    if (!d_imap_internal_cursor_number(_cursor,
                                       4,
                                       4,
                                       &hhmm))
    {
        return D_IMAP_ERROR_MALFORMED;
    }

    // a zone's minutes stop at 59
    if ((hhmm % 100) >= 60)
    {
        return D_IMAP_ERROR_RANGE;
    }

    *_zone = sign * (((hhmm / 100) * 60) + (hhmm % 100));

    return D_IMAP_OK;
}

/*
d_imap_date_parse
  An optional opening quote obliges a closing one, and nothing may follow.
*/
enum dj_imap_error
d_imap_date_parse(
    struct dj_pack_text      _text,
    struct dj_imap_datetime* _datetime
)
{
    struct dj_imap_internal_cursor cursor = { 0 };
    struct dj_imap_datetime        result = { 0, 0, 0, 0, 0, 0, 0 };
    bool                           quoted = false;

    if ( (!_datetime) ||
         (!d_imap_internal_text_is_valid(_text)) )
    {
        return D_IMAP_ERROR_INVALID_ARGUMENT;
    }

    cursor.text     = _text;
    cursor.position = 0;
    quoted          = d_imap_internal_cursor_take(&cursor,
                                                  '"');

    if ( (!d_imap_internal_cursor_date(&cursor,
                                       &result,
                                       false)) ||
         ( (quoted) &&
           (!d_imap_internal_cursor_take(&cursor,
                                         '"')) ) ||
         (cursor.position != _text.length) )
    {
        return D_IMAP_ERROR_MALFORMED;
    }

    if (!d_imap_internal_date_is_valid(result))
    {
        return D_IMAP_ERROR_RANGE;
    }

    *_datetime = result;

    return D_IMAP_OK;
}

/*
d_imap_datetime_parse
  Date, space, time, space, zone; quoted or not. A zone whose minutes reach
60 is RANGE rather than MALFORMED, since its shape is right.
*/
enum dj_imap_error
d_imap_datetime_parse(
    struct dj_pack_text      _text,
    struct dj_imap_datetime* _datetime
)
{
    struct dj_imap_internal_cursor cursor = { 0 };
    struct dj_imap_datetime        result = { 0, 0, 0, 0, 0, 0, 0 };
    enum dj_imap_error             error  = D_IMAP_ERROR_MALFORMED;
    bool                           quoted = false;

    if ( (!_datetime) ||
         (!d_imap_internal_text_is_valid(_text)) )
    {
        return D_IMAP_ERROR_INVALID_ARGUMENT;
    }

    cursor.text     = _text;
    cursor.position = 0;
    quoted          = d_imap_internal_cursor_take(&cursor,
                                                  '"');

    if ( (d_imap_internal_cursor_date(&cursor,
                                      &result,
                                      true)) &&
         (d_imap_internal_cursor_take(&cursor,
                                      ' ')) &&
         (d_imap_internal_cursor_time(&cursor,
                                      &result)) &&
         (d_imap_internal_cursor_take(&cursor,
                                      ' ')) )
    {
        error = d_imap_internal_cursor_zone(&cursor,
                                            &result.zone);
    }

    if ( (error == D_IMAP_OK) &&
         ( ( (quoted) &&
             (!d_imap_internal_cursor_take(&cursor,
                                           '"')) ) ||
           (cursor.position != _text.length) ) )
    {
        error = D_IMAP_ERROR_MALFORMED;
    }

    // a date that the calendar has
    if ( (error == D_IMAP_OK) &&
         (!d_imap_internal_datetime_is_valid(result)) )
    {
        error = D_IMAP_ERROR_RANGE;
    }

    if (error == D_IMAP_OK)
    {
        *_datetime = result;
    }

    return error;
}

// dj_imap_internal_condition_names
//   table: the condition keywords, indexed by dj_imap_condition; the empty
// first entry stands for NONE.
static const char* const dj_imap_internal_condition_names[] =
{
    "", "OK", "NO", "BAD", "PREAUTH", "BYE"
};

D_STATIC_ASSERT(D_ARRAY_STATIC_SIZE(dj_imap_internal_condition_names) ==
                    D_IMAP_CONDITION_COUNT,
                "one keyword per condition");

// dj_imap_internal_code_names
//   table: the response-code atoms, indexed by dj_imap_code; NONE and OTHER
// have no single wire name and are empty.
static const char* const dj_imap_internal_code_names[] =
{
    "", "",
    "ALERT", "BADCHARSET", "CAPABILITY", "PARSE", "PERMANENTFLAGS",
    "READ-ONLY", "READ-WRITE", "TRYCREATE", "UIDNEXT", "UIDVALIDITY",
    "UNSEEN", "HASCHILDREN",
    "APPENDUID", "COPYUID", "UIDNOTSTICKY",
    "UNAVAILABLE", "AUTHENTICATIONFAILED", "AUTHORIZATIONFAILED", "EXPIRED",
    "PRIVACYREQUIRED", "CONTACTADMIN", "NOPERM", "INUSE", "EXPUNGEISSUED",
    "CORRUPTION", "SERVERBUG", "CLIENTBUG", "CANNOT", "LIMIT", "OVERQUOTA",
    "ALREADYEXISTS", "NONEXISTENT",
    "HIGHESTMODSEQ", "NOMODSEQ", "MODIFIED", "CLOSED",
    "UNKNOWN-CTE", "BADURL", "TOOBIG", "COMPRESSIONACTIVE", "NOTSAVED",
    "USEATTR", "MAILBOXID"
};

D_STATIC_ASSERT(D_ARRAY_STATIC_SIZE(dj_imap_internal_code_names) ==
                    D_IMAP_CODE_COUNT,
                "one atom per response code");

/*
d_imap_condition_name
  A table lookup; NONE's entry is already empty.
*/
const char*
d_imap_condition_name(
    enum dj_imap_condition _condition
)
{
    return d_imap_internal_table_name(dj_imap_internal_condition_names,
                                      D_IMAP_CONDITION_COUNT,
                                      (int)_condition,
                                      "");
}

/*
d_imap_condition_from_name
  A table search that skips the empty NONE entry, so an empty or unknown word
falls back to NONE.
*/
enum dj_imap_condition
d_imap_condition_from_name(
    struct dj_pack_text _name
)
{
    size_t index = 0;

    if ( (!d_imap_internal_text_is_valid(_name)) ||
         (!d_imap_internal_table_find(dj_imap_internal_condition_names,
                                      D_IMAP_CONDITION_COUNT,
                                      _name,
                                      &index)) )
    {
        return D_IMAP_CONDITION_NONE;
    }

    return (enum dj_imap_condition)index;
}

/*
d_imap_code_name
  A table lookup.
*/
const char*
d_imap_code_name(
    enum dj_imap_code _code
)
{
    return d_imap_internal_table_name(dj_imap_internal_code_names,
                                      D_IMAP_CODE_COUNT,
                                      (int)_code,
                                      "");
}

/*
d_imap_code_from_name
  Empty means there was no code; anything the table lacks is still a code,
just not one this vocabulary names.
*/
enum dj_imap_code
d_imap_code_from_name(
    struct dj_pack_text _name
)
{
    size_t index = 0;

    if ( (!d_imap_internal_text_is_valid(_name)) ||
         (_name.length == 0) )
    {
        return D_IMAP_CODE_NONE;
    }

    // a code this version knows; any other is the other kind
    if (d_imap_internal_table_find(dj_imap_internal_code_names,
                                   D_IMAP_CODE_COUNT,
                                   _name,
                                   &index))
    {
        return (enum dj_imap_code)index;
    }

    return D_IMAP_CODE_OTHER;
}

// dj_imap_internal_condition_errors
//   table: the error each status condition is, by condition (decision 115 of
// the register).
static const enum dj_imap_error dj_imap_internal_condition_errors[] =
{
    [D_IMAP_CONDITION_NONE]    = D_IMAP_OK,
    [D_IMAP_CONDITION_OK]      = D_IMAP_OK,
    [D_IMAP_CONDITION_NO]      = D_IMAP_ERROR_NO,
    [D_IMAP_CONDITION_BAD]     = D_IMAP_ERROR_BAD,
    [D_IMAP_CONDITION_PREAUTH] = D_IMAP_OK,
    [D_IMAP_CONDITION_BYE]     = D_IMAP_ERROR_BYE
};

D_STATIC_ASSERT( (sizeof(dj_imap_internal_condition_errors) /
                  sizeof(dj_imap_internal_condition_errors[0])) ==
                 (D_IMAP_CONDITION_BYE + 1),
                 "every condition has its error");

/*
d_imap_error_from_condition
  The three refusals map to their own codes; OK and PREAUTH are successes,
and NONE is no status at all. A lookup, by the condition; a value outside
the enum is no status either.
*/
enum dj_imap_error
d_imap_error_from_condition(
    enum dj_imap_condition _condition
)
{
    return ((unsigned int)_condition <= (unsigned int)D_IMAP_CONDITION_BYE)
               ? dj_imap_internal_condition_errors[_condition]
               : D_IMAP_OK;
}

/*
d_imap_internal_scan
  The end of the run of characters `_accept` admits, starting at `_start` and
stopping at `_end`. Keywords, code names, and tags are all such runs.
*/
D_STATIC
size_t
d_imap_internal_scan(
    struct dj_pack_text         _text,
    size_t                      _start,
    size_t                      _end,
    dj_imap_internal_octet_test _accept
)
{
    size_t i = _start;

    while ( (i < _end) &&
            (_accept((unsigned char)_text.data[i])) )
    {
        ++i;
    }

    return i;
}

/*
d_imap_internal_line_end
  The offset of the first CR or LF, or the length. A status response's text
ends there; untagged data does not, since literals follow line breaks.
*/
D_STATIC
size_t
d_imap_internal_line_end(
    struct dj_pack_text _line
)
{
    for (size_t i = 0; i < _line.length; ++i)
    {
        // the line ends at its first CR or LF
        if ( (_line.data[i] == '\r') ||
             (_line.data[i] == '\n') )
        {
            return i;
        }
    }

    return _line.length;
}

/*
d_imap_internal_rest
  Everything from `_start` to the end of the input, less one final line
break, CRLF or bare LF. A `_start` past that end yields an empty view.
*/
D_STATIC
struct dj_pack_text
d_imap_internal_rest(
    struct dj_pack_text _text,
    size_t              _start
)
{
    size_t end = _text.length;

    // the line's own LF is no part of the text
    if ( (end > _start) &&
         (_text.data[end - 1] == '\n') )
    {
        --end;

        // nor its CR
        if ( (end > _start) &&
             (_text.data[end - 1] == '\r') )
        {
            --end;
        }
    }

    return d_imap_internal_span(_text.data,
                                (_start < end) ? _start : end,
                                end);
}

/**
 * @brief Parses a bracketed response code.
 *
 * @param[in]     _line      the line.
 * @param[in,out] _position  on the "["; moved past the "]".
 * @param[in]     _end       the line's end.
 * @param[in,out] _response  the response.
 * @return D_IMAP_OK, or D_IMAP_ERROR_MALFORMED.
 *
 * "[" atom [SP argument] "]" at `*_position`, which is on the "[". The argument
 * runs to the first "]": the grammar keeps "]" out of every code's argument, so
 * no bracket counting is needed.
 */
D_STATIC
enum dj_imap_error
d_imap_internal_parse_code(
    struct dj_pack_text      _line,
    size_t*                  _position,
    size_t                   _end,
    struct dj_imap_response* _response
)
{
    size_t start = *_position + 1;
    size_t i     = d_imap_internal_scan(_line,
                                        start,
                                        _end,
                                        d_imap_internal_is_atom_char);

    // a code's name may not be empty
    if (i == start)
    {
        return D_IMAP_ERROR_MALFORMED;
    }

    _response->code_name = d_imap_internal_span(_line.data,
                                                start,
                                                i);
    _response->code      =
        (int32_t)d_imap_code_from_name(_response->code_name);

    // an optional argument, up to the closing bracket
    if ( (i < _end) &&
         (_line.data[i] == ' ') )
    {
        start = ++i;

        // the code's arguments run to the closing bracket
        while ( (i < _end) &&
                (_line.data[i] != ']') )
        {
            ++i;
        }

        _response->code_argument = d_imap_internal_span(_line.data,
                                                        start,
                                                        i);
    }

    if ( (i >= _end) ||
         (_line.data[i] != ']') )
    {
        return D_IMAP_ERROR_MALFORMED;
    }

    *_position = i + 1;

    return D_IMAP_OK;
}

/**
 * @brief Parses resp-text: an optional bracketed code, then text to the line's
 *        end.
 *
 * @param[in]     _line      the line.
 * @param[in]     _start     where it starts.
 * @param[in]     _end       the line's end.
 * @param[in,out] _response  the response.
 * @return D_IMAP_OK, or the code's error.
 *
 * resp-text after a condition or a "+": an optional space, an optional
 * bracketed code, another optional space, and text to the end of the line.
 * Continuation text is resp-text or base64, and base64 never begins with "[",
 * so one parser serves both.
 */
D_STATIC
enum dj_imap_error
d_imap_internal_parse_resp_text(
    struct dj_pack_text      _line,
    size_t                   _start,
    size_t                   _end,
    struct dj_imap_response* _response
)
{
    size_t             i     = _start;
    enum dj_imap_error error = D_IMAP_OK;

    if ( (i < _end) &&
         (_line.data[i] == ' ') )
    {
        ++i;
    }

    // a response code, in brackets, before the text
    if ( (i < _end) &&
         (_line.data[i] == '[') )
    {
        error = d_imap_internal_parse_code(_line,
                                           &i,
                                           _end,
                                           _response);

        if ( (i < _end) &&
             (_line.data[i] == ' ') )
        {
            ++i;
        }
    }

    _response->text = d_imap_internal_span(_line.data,
                                           i,
                                           _end);

    return error;
}

/*
d_imap_internal_data_after
  The data following a keyword: its one separating space skipped, then
everything to the end of the input, literals included, less a final line
break.
*/
D_STATIC
struct dj_pack_text
d_imap_internal_data_after(
    struct dj_pack_text _line,
    size_t              _keyword_end
)
{
    size_t start = _keyword_end;

    if ( (start < _line.length) &&
         (_line.data[start] == ' ') )
    {
        ++start;
    }

    return d_imap_internal_rest(_line,
                                start);
}

/**
 * @brief Parses the "n " of "* n KEYWORD", if present.
 *
 * @param[in]     _line      the line.
 * @param[in]     _end       the line's end.
 * @param[in,out] _position  moved past it.
 * @param[in,out] _response  the response.
 * @return D_IMAP_OK, with or without one; D_IMAP_ERROR_RANGE past 32 bits; or
 *         D_IMAP_ERROR_MALFORMED.
 *
 * The "n " of "* n KEYWORD", if present at `*_position`: a number that fits 32
 * bits, then exactly one space. Without digits there is nothing to read.
 */
D_STATIC
enum dj_imap_error
d_imap_internal_parse_number_prefix(
    struct dj_pack_text      _line,
    size_t                   _end,
    size_t*                  _position,
    struct dj_imap_response* _response
)
{
    const size_t start  = *_position;
    const size_t i      = d_imap_internal_scan(_line,
                                               start,
                                               _end,
                                               d_imap_internal_is_digit);
    uint64_t     number = 0;

    // no number: the keyword follows directly
    if (i == start)
    {
        return D_IMAP_OK;
    }

    if (d_imap_internal_parse_decimal(d_imap_internal_span(_line.data,
                                                           start,
                                                           i),
                                      D_IMAP_NUMBER_MAX,
                                      &number) != D_IMAP_OK)
    {
        return D_IMAP_ERROR_RANGE;
    }

    // a number is followed by its keyword
    if ( (i >= _end) ||
         (_line.data[i] != ' ') )
    {
        return D_IMAP_ERROR_MALFORMED;
    }

    _response->has_number = 1;
    _response->number     = (uint32_t)number;
    *_position            = i + 1;

    return D_IMAP_OK;
}

/**
 * @brief Parses what follows "* ": an optional number, then a keyword.
 *
 * @param[in]     _line      the line.
 * @param[in]     _end       the line's end.
 * @param[in,out] _response  the response.
 * @return D_IMAP_OK, or D_IMAP_ERROR_MALFORMED, or the number's or the text's
 *         error.
 *
 * After "* ": an optional number, then a keyword. Unnumbered, the keyword may
 * be a condition, making this a status response; otherwise it names the data
 * that follows.
 */
D_STATIC
enum dj_imap_error
d_imap_internal_parse_untagged(
    struct dj_pack_text      _line,
    size_t                   _end,
    struct dj_imap_response* _response
)
{
    size_t                 i           = 2;
    size_t                 keyword_end = 0;
    enum dj_imap_condition condition   = D_IMAP_CONDITION_NONE;
    enum dj_imap_error     error       = D_IMAP_OK;

    _response->kind = D_IMAP_RESPONSE_UNTAGGED;

    // "* " opens untagged data
    if ( (_end < 2) ||
         (_line.data[1] != ' ') )
    {
        return D_IMAP_ERROR_MALFORMED;
    }

    error = d_imap_internal_parse_number_prefix(_line,
                                                _end,
                                                &i,
                                                _response);

    if (error != D_IMAP_OK)
    {
        return error;
    }

    keyword_end = d_imap_internal_scan(_line,
                                       i,
                                       _end,
                                       d_imap_internal_is_atom_char);

    if (keyword_end == i)
    {
        return D_IMAP_ERROR_MALFORMED;
    }

    _response->keyword = d_imap_internal_span(_line.data,
                                              i,
                                              keyword_end);
    condition          = (_response->has_number)
                             ? D_IMAP_CONDITION_NONE
                             : d_imap_condition_from_name(_response->keyword);

    // OK, NO, BAD, PREAUTH and BYE carry a condition
    if (condition != D_IMAP_CONDITION_NONE)
    {
        _response->condition = (int32_t)condition;

        return d_imap_internal_parse_resp_text(_line,
                                               keyword_end,
                                               _end,
                                               _response);
    }

    _response->rest = d_imap_internal_data_after(_line,
                                                 keyword_end);

    return D_IMAP_OK;
}

/**
 * @brief Parses a tagged response: the tag, OK, NO or BAD, and its text.
 *
 * @param[in]     _line      the line.
 * @param[in]     _end       the line's end.
 * @param[in,out] _response  the response.
 * @return D_IMAP_OK, or D_IMAP_ERROR_MALFORMED, or the text's error.
 *
 * tag SP condition resp-text. A tagged response completes a command, so only
 * OK, NO, and BAD may follow the tag.
 */
D_STATIC
enum dj_imap_error
d_imap_internal_parse_tagged(
    struct dj_pack_text      _line,
    size_t                   _end,
    struct dj_imap_response* _response
)
{
    const size_t           tag_end     =
        d_imap_internal_scan(_line,
                             0,
                             _end,
                             d_imap_internal_is_tag_char);
    size_t                 keyword_end = 0;
    enum dj_imap_condition condition   = D_IMAP_CONDITION_NONE;

    _response->kind = D_IMAP_RESPONSE_TAGGED;

    // a tag, a space, and something after
    if ( (tag_end == 0) ||
         (tag_end >= _end) ||
         (_line.data[tag_end] != ' ') )
    {
        return D_IMAP_ERROR_MALFORMED;
    }

    keyword_end        = d_imap_internal_scan(_line,
                                              tag_end + 1,
                                              _end,
                                              d_imap_internal_is_atom_char);
    _response->tag     = d_imap_internal_span(_line.data,
                                              0,
                                              tag_end);
    _response->keyword = d_imap_internal_span(_line.data,
                                              tag_end + 1,
                                              keyword_end);
    condition          = d_imap_condition_from_name(_response->keyword);

    // a tagged response ends a command: OK, NO or BAD
    if ( (condition != D_IMAP_CONDITION_OK) &&
         (condition != D_IMAP_CONDITION_NO) &&
         (condition != D_IMAP_CONDITION_BAD) )
    {
        return D_IMAP_ERROR_MALFORMED;
    }

    _response->condition = (int32_t)condition;

    return d_imap_internal_parse_resp_text(_line,
                                           keyword_end,
                                           _end,
                                           _response);
}

/*
d_imap_response_parse
  Dispatches on the first octet: "+" continuation, "*" untagged, anything else
a tag. The parse fills a local copy, so the caller's struct is written only
on success.
*/
enum dj_imap_error
d_imap_response_parse(
    struct dj_pack_text      _line,
    struct dj_imap_response* _response
)
{
    static const struct dj_imap_response empty  = { 0 };
    struct dj_imap_response              result = empty;
    size_t                               end    = 0;
    enum dj_imap_error                   error  = D_IMAP_OK;

    if ( (!_response) ||
         (!d_imap_internal_text_is_valid(_line)) )
    {
        return D_IMAP_ERROR_INVALID_ARGUMENT;
    }

    end = d_imap_internal_line_end(_line);

    if (end == 0)
    {
        return D_IMAP_ERROR_MALFORMED;
    }

    // "+" asks for more of the command
    if (_line.data[0] == '+')
    {
        result.kind = D_IMAP_RESPONSE_CONTINUATION;
        error       = d_imap_internal_parse_resp_text(_line,
                                                      1,
                                                      end,
                                                      &result);
    }
    else if (_line.data[0] == '*')
    {
        error = d_imap_internal_parse_untagged(_line,
                                               end,
                                               &result);
    }
    else
    {
        error = d_imap_internal_parse_tagged(_line,
                                             end,
                                             &result);
    }

    if (error == D_IMAP_OK)
    {
        *_response = result;
    }

    return error;
}

/*
d_imap_lexer_init
  A NULL pointer with a length is treated as empty input rather than trusted,
so later reads can never follow it.
*/
void
d_imap_lexer_init(
    struct dj_imap_lexer* _lexer,
    struct dj_pack_text   _input
)
{
    if (_lexer)
    {
        _lexer->data     = _input.data;
        _lexer->length   = (_input.data != NULL) ? _input.length : 0;
        _lexer->position = 0;
    }

    return;
}

/*
d_imap_internal_input
  The lexer's whole input as a span, for the shared scanning helpers.
*/
D_STATIC
struct dj_pack_text
d_imap_internal_input(
    const struct dj_imap_lexer* _lexer
)
{
    struct dj_pack_text input = { 0 };

    input.data   = _lexer->data;
    input.length = _lexer->length;

    return input;
}

/**
 * @brief Fills in a completed token, and moves the lexer past it.
 *
 * @param[in,out] _lexer  the lexer.
 * @param[out]    _token  the token.
 * @param[in]     _kind   its kind.
 * @param[in]     _start  the token's first octet.
 * @param[in]     _end    the octet past it.
 * @return D_IMAP_OK.
 *
 * Fills in a completed token and moves the lexer past it; every successful
 * sub-lexer ends here, and no failing one does.
 */
D_STATIC
enum dj_imap_error
d_imap_internal_lex_finish(
    struct dj_imap_lexer*   _lexer,
    struct dj_imap_token*   _token,
    enum dj_imap_token_kind _kind,
    size_t                  _start,
    size_t                  _end
)
{
    _token->kind     = (int32_t)_kind;
    _token->text     = d_imap_internal_span(_lexer->data,
                                            _start,
                                            _end);
    _lexer->position = _end;

    return D_IMAP_OK;
}

/**
 * @brief Lexes a line break: CRLF, or a bare LF.
 *
 * @param[in,out] _lexer  the lexer.
 * @param[in]     _start  the token's first octet.
 * @param[out]    _token  the token.
 * @return D_IMAP_OK; D_IMAP_ERROR_INCOMPLETE for a CR at the input's end; or
 *         D_IMAP_ERROR_MALFORMED for a CR without its LF.
 *
 * CR must be followed by LF; a bare LF is accepted as a line break alone.
 */
D_STATIC
enum dj_imap_error
d_imap_internal_lex_crlf(
    struct dj_imap_lexer* _lexer,
    size_t                _start,
    struct dj_imap_token* _token
)
{
    size_t end = _start + 1;

    // a CR must be followed by its LF
    if (_lexer->data[_start] == '\r')
    {
        if (end >= _lexer->length)
        {
            return D_IMAP_ERROR_INCOMPLETE;
        }

        if (_lexer->data[end] != '\n')
        {
            return D_IMAP_ERROR_MALFORMED;
        }

        ++end;
    }

    return d_imap_internal_lex_finish(_lexer,
                                      _token,
                                      D_IMAP_TOKEN_CRLF,
                                      _start,
                                      end);
}

/**
 * @brief Delimits a quoted string, to the first unescaped '"'.
 *
 * @param[in,out] _lexer  the lexer.
 * @param[in]     _start  the token's first octet.
 * @param[out]    _token  the token.
 * @return D_IMAP_OK; D_IMAP_ERROR_MALFORMED for a line break inside it; or
 *         D_IMAP_ERROR_INCOMPLETE when the input ends first.
 *
 * A quoted string runs to the first unescaped '"'. The lexer only delimits, so
 * any character may follow a backslash here, except a line break, which no
 * quoted string can hold; d_imap_quoted_unescape() judges the escapes. Running
 * out of input is INCOMPLETE, since the rest of the line may yet arrive.
 */
D_STATIC
enum dj_imap_error
d_imap_internal_lex_quoted(
    struct dj_imap_lexer* _lexer,
    size_t                _start,
    struct dj_imap_token* _token
)
{
    size_t i = _start + 1;

    while (i < _lexer->length)
    {
        char c = _lexer->data[i];

        // the closing quote
        if (c == '"')
        {
            (void)d_imap_internal_lex_finish(_lexer,
                                             _token,
                                             D_IMAP_TOKEN_QUOTED,
                                             _start + 1,
                                             i);
            _lexer->position = i + 1;

            return D_IMAP_OK;
        }

        // an escape: noted, and the character after it taken
        if (c == '\\')
        {
            _token->flags |= D_IMAP_TOKEN_ESCAPED;
            ++i;
            c = (i < _lexer->length) ? _lexer->data[i] : '\0';
        }

        // a quoted string may not span lines
        if ( (c == '\r') ||
             (c == '\n') )
        {
            return D_IMAP_ERROR_MALFORMED;
        }

        ++i;
    }

    return D_IMAP_ERROR_INCOMPLETE;
}

/**
 * @brief Consumes one expected octet.
 *
 * @param[in]     _lexer     the lexer.
 * @param[in,out] _position  moved past it.
 * @param[in]     _c         the octet.
 * @return D_IMAP_OK; D_IMAP_ERROR_INCOMPLETE when the input ends first; or
 *         D_IMAP_ERROR_MALFORMED for another octet.
 *
 * Consumes the octet `_c` at `*_position`: INCOMPLETE if the input ends first,
 * MALFORMED if another octet is there.
 */
D_STATIC
enum dj_imap_error
d_imap_internal_lex_expect(
    const struct dj_imap_lexer* _lexer,
    size_t*                     _position,
    char                        _c
)
{
    if (*_position >= _lexer->length)
    {
        return D_IMAP_ERROR_INCOMPLETE;
    }

    if (_lexer->data[*_position] != _c)
    {
        return D_IMAP_ERROR_MALFORMED;
    }

    ++*_position;

    return D_IMAP_OK;
}

/**
 * @brief Lexes a literal's head: the count, an optional "+", "}", and the line
 *        break.
 *
 * @param[in]     _lexer     the lexer.
 * @param[in,out] _position  on the "{"; left on the first octet.
 * @param[out]    _count     the count.
 * @param[out]    _flags     whether it was non-synchronizing.
 * @return D_IMAP_OK; D_IMAP_ERROR_INCOMPLETE; D_IMAP_ERROR_MALFORMED for a
 *         missing count; or the count's range error.
 *
 * From the "{" at `*_position`: the count, an optional "+", "}", and the line
 * break, leaving `*_position` on the first octet. The count is bounded by
 * number64 as it is read, and a missing count is MALFORMED.
 */
D_STATIC
enum dj_imap_error
d_imap_internal_lex_literal_head(
    const struct dj_imap_lexer* _lexer,
    size_t*                     _position,
    uint64_t*                   _count,
    uint32_t*                   _flags
)
{
    struct dj_pack_text input = d_imap_internal_input(_lexer);
    const size_t        start = *_position + 1;
    size_t              i     = d_imap_internal_scan(input,
                                                     start,
                                                     _lexer->length,
                                                     d_imap_internal_is_digit);
    enum dj_imap_error  error = D_IMAP_OK;

    if (i >= _lexer->length)
    {
        return D_IMAP_ERROR_INCOMPLETE;
    }

    error = d_imap_internal_parse_decimal(d_imap_internal_span(_lexer->data,
                                                               start,
                                                               i),
                                          D_IMAP_NUMBER64_MAX,
                                          _count);

    // "+": a literal that waits for no go-ahead
    if ( (error == D_IMAP_OK) &&
         (_lexer->data[i] == '+') )
    {
        *_flags |= D_IMAP_TOKEN_NONSYNC;
        ++i;
    }

    if (error == D_IMAP_OK)
    {
        error = d_imap_internal_lex_expect(_lexer,
                                           &i,
                                           '}');
    }

    // the line break's CR is optional; its LF is not
    if ( (error == D_IMAP_OK) &&
         (i < _lexer->length) &&
         (_lexer->data[i] == '\r') )
    {
        ++i;
    }

    if (error == D_IMAP_OK)
    {
        error = d_imap_internal_lex_expect(_lexer,
                                           &i,
                                           '\n');
    }

    if (error == D_IMAP_OK)
    {
        *_position = i;
    }

    return error;
}

/**
 * @brief Lexes a literal, or after "~" a literal8.
 *
 * @param[in,out] _lexer  the lexer.
 * @param[in]     _start  the token's first octet.
 * @param[out]    _token  the token: the declared count and the octets so far,
 *                        whole or not.
 * @return D_IMAP_OK when whole; D_IMAP_ERROR_INCOMPLETE, the position unmoved;
 *         or the head's error.
 *
 * A literal or, after "~", a literal8. When the octets are not all present the
 * token still carries the declared count and the octets so far, which is how a
 * streaming reader learns how much more to fetch; the position does not move
 * until the literal is whole.
 */
D_STATIC
enum dj_imap_error
d_imap_internal_lex_literal(
    struct dj_imap_lexer* _lexer,
    size_t                _start,
    struct dj_imap_token* _token
)
{
    size_t             body      = _start;
    uint64_t           count     = 0;
    size_t             available = 0;
    enum dj_imap_error error     = D_IMAP_OK;

    // "~": a binary literal
    if (_lexer->data[_start] == '~')
    {
        _token->flags |= D_IMAP_TOKEN_BINARY;
        ++body;
    }

    error = d_imap_internal_lex_literal_head(_lexer,
                                             &body,
                                             &count,
                                             &_token->flags);

    if (error != D_IMAP_OK)
    {
        return error;
    }

    available      = _lexer->length - body;
    _token->kind   = D_IMAP_TOKEN_LITERAL;
    _token->number = count;
    _token->text   = d_imap_internal_span(_lexer->data,
                                          body,
                                          body + ( (count < available)
                                                       ? (size_t)count
                                                       : available ));

    // the literal's octets not all here yet
    if (available < count)
    {
        return D_IMAP_ERROR_INCOMPLETE;
    }

    _lexer->position = body + (size_t)count;

    return D_IMAP_OK;
}

/**
 * @brief Lexes "\*", or a backslash and an atom.
 *
 * @param[in,out] _lexer  the lexer.
 * @param[in]     _start  the token's first octet.
 * @param[out]    _token  the token.
 * @return D_IMAP_OK; D_IMAP_ERROR_INCOMPLETE; or D_IMAP_ERROR_MALFORMED.
 *
 * "\*", or a backslash and an atom: a system flag or a mailbox attribute.
 */
D_STATIC
enum dj_imap_error
d_imap_internal_lex_flag(
    struct dj_imap_lexer* _lexer,
    size_t                _start,
    struct dj_imap_token* _token
)
{
    size_t end = 0;

    if (_start + 1 >= _lexer->length)
    {
        return D_IMAP_ERROR_INCOMPLETE;
    }

    end = (_lexer->data[_start + 1] == '*')
              ? (_start + 2)
              : d_imap_internal_scan(d_imap_internal_input(_lexer),
                                     _start + 1,
                                     _lexer->length,
                                     d_imap_internal_is_atom_char);

    if (end == _start + 1)
    {
        return D_IMAP_ERROR_MALFORMED;
    }

    return d_imap_internal_lex_finish(_lexer,
                                      _token,
                                      D_IMAP_TOKEN_FLAG,
                                      _start,
                                      end);
}

/*
d_imap_internal_lex_atom_char
  What an atom may hold while lexing: brackets only in astring context, and
octets above 0x7F always, because some servers send UTF-8 unquoted.
*/
D_STATIC
bool
d_imap_internal_lex_atom_char(
    unsigned char _c,
    uint32_t      _flags
)
{
    // brackets join an atom only as part of an astring
    if ( (_c == '[') ||
         (_c == ']') )
    {
        return ((_flags & D_IMAP_LEX_ASTRING) != 0u);
    }

    return ( (_c >= 0x80) ||
             (d_imap_internal_is_atom_char(_c)) );
}

/**
 * @brief Lexes the longest run of atom characters, classified as a NUMBER, NIL
 *        or an ATOM.
 *
 * @param[in,out] _lexer  the lexer.
 * @param[in]     _start  the token's first octet.
 * @param[in]     _flags  the context: whether "]" is an atom character, as in
 *                        an astring.
 * @param[out]    _token  the token.
 * @return D_IMAP_OK, or D_IMAP_ERROR_MALFORMED for no atom character.
 *
 * The longest run of atom characters, then classified: all digits and within 64
 * bits is a NUMBER, "NIL" in any case is NIL, and anything else an ATOM.
 */
D_STATIC
enum dj_imap_error
d_imap_internal_lex_atom(
    struct dj_imap_lexer* _lexer,
    size_t                _start,
    uint32_t              _flags,
    struct dj_imap_token* _token
)
{
    size_t                  end  = _start;
    enum dj_imap_token_kind kind = D_IMAP_TOKEN_ATOM;
    struct dj_pack_text     text = { 0 };

    while ( (end < _lexer->length) &&
            (d_imap_internal_lex_atom_char((unsigned char)_lexer->data[end],
                                           _flags)) )
    {
        ++end;
    }

    if (end == _start)
    {
        return D_IMAP_ERROR_MALFORMED;
    }

    text = d_imap_internal_span(_lexer->data,
                                _start,
                                end);

    // an atom of digits is a number
    if (d_imap_internal_parse_decimal(text,
                                      UINT64_MAX,
                                      &_token->number) == D_IMAP_OK)
    {
        kind = D_IMAP_TOKEN_NUMBER;
    }
    else if (d_net_ascii_ieq_cstr(text,
                                  "NIL"))
    {
        kind = D_IMAP_TOKEN_NIL;
    }

    return d_imap_internal_lex_finish(_lexer,
                                      _token,
                                      kind,
                                      _start,
                                      end);
}

// dj_imap_internal_punctuation_tokens
//   table: the token each single-octet punctuation mark makes, by octet; END,
// 0, for every other (decision 115 of the register).
static const unsigned char dj_imap_internal_punctuation_tokens[256] =
{
    ['('] = D_IMAP_TOKEN_LPAREN,
    [')'] = D_IMAP_TOKEN_RPAREN,
    ['*'] = D_IMAP_TOKEN_STAR,
    ['['] = D_IMAP_TOKEN_LBRACKET,
    [']'] = D_IMAP_TOKEN_RBRACKET
};

D_STATIC_ASSERT(D_IMAP_TOKEN_END == 0,
                "an octet the punctuation table does not name makes END");

/*
d_imap_internal_punctuation
  The token a single punctuation octet makes, or END for an octet that
starts something longer: one load from the table, then the brackets'
context.
*/
D_STATIC
enum dj_imap_token_kind
d_imap_internal_punctuation(
    unsigned char _c,
    uint32_t      _flags
)
{
    const enum dj_imap_token_kind kind =
        (enum dj_imap_token_kind)dj_imap_internal_punctuation_tokens[_c];

    // brackets are punctuation only outside astring context
    if ( ( (kind == D_IMAP_TOKEN_LBRACKET)  ||
           (kind == D_IMAP_TOKEN_RBRACKET) ) &&
         ((_flags & D_IMAP_LEX_ASTRING) != 0u) )
    {
        return D_IMAP_TOKEN_END;
    }

    return kind;
}

/**
 * @brief Chooses the sub-lexer for a token that is not single punctuation, by
 *        its first octet.
 *
 * @param[in,out] _lexer  the lexer.
 * @param[in]     _start  the token's first octet.
 * @param[in]     _flags  the context.
 * @param[out]    _token  the token.
 * @return the sub-lexer's outcome.
 *
 * Chooses the sub-lexer for a token that is not single punctuation, by its
 * first octet: a line break, a quoted string, a flag, a literal or literal8,
 * and failing all of those an atom.
 */
D_STATIC
enum dj_imap_error
d_imap_internal_lex_dispatch(
    struct dj_imap_lexer* _lexer,
    size_t                _start,
    uint32_t              _flags,
    struct dj_imap_token* _token
)
{
    const unsigned char c = (unsigned char)_lexer->data[_start];

    if ( (c == '\r') ||
         (c == '\n') )
    {
        return d_imap_internal_lex_crlf(_lexer,
                                        _start,
                                        _token);
    }

    if (c == '"')
    {
        return d_imap_internal_lex_quoted(_lexer,
                                          _start,
                                          _token);
    }

    if (c == '\\')
    {
        return d_imap_internal_lex_flag(_lexer,
                                        _start,
                                        _token);
    }

    // "{", or "~{", opens a literal
    if ( (c == '{') ||
         ( (c == '~') &&
           (_start + 1 < _lexer->length) &&
           (_lexer->data[_start + 1] == '{') ) )
    {
        return d_imap_internal_lex_literal(_lexer,
                                           _start,
                                           _token);
    }

    return d_imap_internal_lex_atom(_lexer,
                                    _start,
                                    _flags,
                                    _token);
}

/*
d_imap_lexer_next
  Skips spaces, then reads the end of input, a punctuation octet, or whatever
d_imap_internal_lex_dispatch() finds. Every sub-lexer moves the position only
on success, so after INCOMPLETE the same lexer can simply be asked again once
more input is appended to its buffer.
*/
enum dj_imap_error
d_imap_lexer_next(
    struct dj_imap_lexer* _lexer,
    uint32_t              _flags,
    struct dj_imap_token* _token
)
{
    size_t                  start = 0;
    enum dj_imap_token_kind kind  = D_IMAP_TOKEN_END;

    if ( (!_lexer) ||
         (!_token) ||
         ( (!_lexer->data) &&
           (_lexer->length != 0) ) ||
         (_lexer->position > _lexer->length) )
    {
        return D_IMAP_ERROR_INVALID_ARGUMENT;
    }

    start = d_imap_internal_scan(d_imap_internal_input(_lexer),
                                 _lexer->position,
                                 _lexer->length,
                                 d_imap_internal_is_space);

    _token->number = 0;
    _token->flags  = 0;

    if (start >= _lexer->length)
    {
        return d_imap_internal_lex_finish(_lexer,
                                          _token,
                                          D_IMAP_TOKEN_END,
                                          start,
                                          start);
    }

    kind = d_imap_internal_punctuation((unsigned char)_lexer->data[start],
                                       _flags);

    if (kind != D_IMAP_TOKEN_END)
    {
        return d_imap_internal_lex_finish(_lexer,
                                          _token,
                                          kind,
                                          start,
                                          start + 1);
    }

    return d_imap_internal_lex_dispatch(_lexer,
                                        start,
                                        _flags,
                                        _token);
}

/*
d_imap_lexer_rest
  The unread input as a view.
*/
struct dj_pack_text
d_imap_lexer_rest(
    const struct dj_imap_lexer* _lexer
)
{
    struct dj_pack_text rest = { NULL, 0 };

    if ( (_lexer) &&
         (_lexer->data) &&
         (_lexer->position <= _lexer->length) )
    {
        rest = d_imap_internal_span(_lexer->data,
                                    _lexer->position,
                                    _lexer->length);
    }

    return rest;
}

/*
d_imap_string_decode
  NIL writes nothing, so that an nstring and an empty string share a code
path; the token's kind still tells them apart. A quoted string is unescaped
only when the lexer saw a backslash in it.
*/
enum dj_imap_error
d_imap_string_decode(
    struct dj_pack_sink         _sink,
    const struct dj_imap_token* _token
)
{
    if ( (!_sink.write) ||
         (!_token) )
    {
        return D_IMAP_ERROR_INVALID_ARGUMENT;
    }

    // NIL decodes as nothing
    if (_token->kind == D_IMAP_TOKEN_NIL)
    {
        return D_IMAP_OK;
    }

    if ( (_token->kind == D_IMAP_TOKEN_QUOTED) &&
         ((_token->flags & D_IMAP_TOKEN_ESCAPED) != 0u) )
    {
        return d_imap_quoted_unescape(_sink,
                                      _token->text);
    }

    if ( (_token->kind != D_IMAP_TOKEN_ATOM) &&
         (_token->kind != D_IMAP_TOKEN_NUMBER) &&
         (_token->kind != D_IMAP_TOKEN_QUOTED) &&
         (_token->kind != D_IMAP_TOKEN_LITERAL) )
    {
        return D_IMAP_ERROR_INVALID_ARGUMENT;
    }

    return d_imap_internal_emit(_sink,
                                _token->text.data,
                                _token->text.length);
}

/*
d_imap_mailbox_decode
  Under UTF8=ACCEPT the name is validated and then written as any string
would be; the escapes a quoted form may hold are ASCII and cannot affect the
validation. Otherwise the modified UTF-7 decoder reads the token's raw text,
resolving escapes itself.
*/
enum dj_imap_error
d_imap_mailbox_decode(
    struct dj_pack_sink         _sink,
    const struct dj_imap_token* _token,
    uint32_t                    _flags
)
{
    bool escaped = false;

    if ( (!_sink.write) ||
         (!_token) ||
         ( (_token->kind != D_IMAP_TOKEN_ATOM) &&
           (_token->kind != D_IMAP_TOKEN_NUMBER) &&
           (_token->kind != D_IMAP_TOKEN_QUOTED) &&
           (_token->kind != D_IMAP_TOKEN_LITERAL) ) )
    {
        return D_IMAP_ERROR_INVALID_ARGUMENT;
    }

    escaped = ( (_token->kind == D_IMAP_TOKEN_QUOTED) &&
                ((_token->flags & D_IMAP_TOKEN_ESCAPED) != 0u) );

    // without UTF8=ACCEPT, names are modified UTF-7
    if ((_flags & D_IMAP_STRING_UTF8) == 0u)
    {
        return d_imap_internal_mutf7_decode(_sink,
                                            _token->text,
                                            escaped);
    }

    if (!d_imap_internal_name_is_encodable(_token->text))
    {
        return D_IMAP_ERROR_ENCODING;
    }

    return d_imap_string_decode(_sink,
                                _token);
}

/**
 * @brief Reads a LIST response's delimiter: NIL, or a quoted single character.
 *
 * @param[in,out] _lexer      the lexer.
 * @param[out]    _delimiter  the character, or -1 for NIL.
 * @return D_IMAP_OK, or D_IMAP_ERROR_MALFORMED.
 *
 * NIL, for a flat namespace, or a quoted single character, which may itself be
 * an escaped '"' or '\'.
 */
D_STATIC
enum dj_imap_error
d_imap_internal_list_delimiter(
    struct dj_imap_lexer* _lexer,
    int32_t*              _delimiter
)
{
    struct dj_imap_token token = { 0 };
    const char*         text = NULL;

    if (d_imap_lexer_next(_lexer,
                          0,
                          &token) != D_IMAP_OK)
    {
        return D_IMAP_ERROR_MALFORMED;
    }

    // NIL: the server has no hierarchy
    if (token.kind == D_IMAP_TOKEN_NIL)
    {
        *_delimiter = -1;

        return D_IMAP_OK;
    }

    text = token.text.data;

    if ( (token.kind == D_IMAP_TOKEN_QUOTED) &&
         (token.text.length == 1) &&
         (text[0] != '\\') )
    {
        *_delimiter = (unsigned char)text[0];

        return D_IMAP_OK;
    }

    // a quote or backslash as the delimiter comes escaped
    if ( (token.kind == D_IMAP_TOKEN_QUOTED) &&
         (token.text.length == 2) &&
         (text[0] == '\\') &&
         ( (text[1] == '"') ||
           (text[1] == '\\') ) )
    {
        *_delimiter = (unsigned char)text[1];

        return D_IMAP_OK;
    }

    return D_IMAP_ERROR_MALFORMED;
}

/**
 * @brief Reads a LIST response's name, in astring context.
 *
 * @param[in,out] _lexer  the lexer.
 * @param[out]    _name   the name.
 * @return D_IMAP_OK; D_IMAP_ERROR_INCOMPLETE for a literal not fully arrived;
 *         or D_IMAP_ERROR_MALFORMED.
 *
 * The name is an astring, so it is lexed in astring context, where
 * "[Gmail]/Sent" stays one atom. A literal name that has not fully arrived is
 * INCOMPLETE; every other failure is a malformed listing.
 */
D_STATIC
enum dj_imap_error
d_imap_internal_list_name(
    struct dj_imap_lexer* _lexer,
    struct dj_imap_token* _name
)
{
    const enum dj_imap_error error = d_imap_lexer_next(_lexer,
                                                       D_IMAP_LEX_ASTRING,
                                                       _name);

    if (error == D_IMAP_ERROR_INCOMPLETE)
    {
        return error;
    }

    if ( (error != D_IMAP_OK) ||
         ( (_name->kind != D_IMAP_TOKEN_ATOM) &&
           (_name->kind != D_IMAP_TOKEN_NUMBER) &&
           (_name->kind != D_IMAP_TOKEN_QUOTED) &&
           (_name->kind != D_IMAP_TOKEN_LITERAL) ) )
    {
        return D_IMAP_ERROR_MALFORMED;
    }

    return D_IMAP_OK;
}

/*
d_imap_list_parse
  Attributes, delimiter, name, in that order, into a local copy. Whatever
follows the name is LIST-EXTENDED data, kept as text for the caller.
*/
enum dj_imap_error
d_imap_list_parse(
    struct dj_pack_text        _data,
    struct dj_imap_list_entry* _entry
)
{
    static const struct dj_imap_list_entry empty = { 0 };
    struct dj_imap_list_entry              entry = empty;
    struct dj_imap_lexer                   lexer = { 0 };
    struct dj_pack_text                    rest  = { 0 };
    enum dj_imap_error                     error = D_IMAP_OK;

    if ( (!_entry) ||
         (!d_imap_internal_text_is_valid(_data)) )
    {
        return D_IMAP_ERROR_INVALID_ARGUMENT;
    }

    d_imap_lexer_init(&lexer,
                      _data);
    error =
        d_imap_internal_lex_name_list(&lexer,
                                      dj_imap_internal_mailbox_attribute_names,
                                      D_IMAP_MAILBOX_ATTRIBUTE_COUNT,
                                      &entry.attributes,
                                      &entry.unknown);

    if (error == D_IMAP_OK)
    {
        error = d_imap_internal_list_delimiter(&lexer,
                                               &entry.delimiter);
    }

    if (error == D_IMAP_OK)
    {
        error = d_imap_internal_list_name(&lexer,
                                          &entry.name);
    }

    if (error != D_IMAP_OK)
    {
        return error;
    }

    rest           = d_imap_lexer_rest(&lexer);
    entry.extended = d_imap_internal_rest(rest,
                                          d_imap_internal_scan(
                                              rest,
                                              0,
                                              rest.length,
                                              d_imap_internal_is_space));
    *_entry        = entry;

    return D_IMAP_OK;
}

/**
 * @brief Reads CONDSTORE's "(MODSEQ n)" after its "(", which must end the
 *        response.
 *
 * @param[in,out] _lexer   the lexer.
 * @param[out]    _modseq  the value.
 * @return D_IMAP_OK; D_IMAP_ERROR_RANGE; or D_IMAP_ERROR_MALFORMED.
 *
 * The "(MODSEQ n)" CONDSTORE appends to SEARCH results, after its "(" has been
 * read; it must end the response.
 */
D_STATIC
enum dj_imap_error
d_imap_internal_search_modseq(
    struct dj_imap_lexer* _lexer,
    uint64_t*             _modseq
)
{
    struct dj_imap_token keyword = { 0 };
    struct dj_imap_token value = { 0 };
    struct dj_imap_token close = { 0 };

    if ( (d_imap_lexer_next(_lexer,
                            0,
                            &keyword) != D_IMAP_OK) ||
         (keyword.kind != D_IMAP_TOKEN_ATOM) ||
         (!d_net_ascii_ieq_cstr(keyword.text,
                                "MODSEQ")) ||
         (d_imap_lexer_next(_lexer,
                            0,
                            &value) != D_IMAP_OK) ||
         (value.kind != D_IMAP_TOKEN_NUMBER) ||
         (d_imap_lexer_next(_lexer,
                            0,
                            &close) != D_IMAP_OK) ||
         (close.kind != D_IMAP_TOKEN_RPAREN) )
    {
        return D_IMAP_ERROR_MALFORMED;
    }

    if (value.number > D_IMAP_NUMBER64_MAX)
    {
        return D_IMAP_ERROR_RANGE;
    }

    *_modseq = value.number;

    return d_imap_internal_expect_line_end(_lexer);
}

/**
 * @brief Reads a SEARCH response's numbers, and any CONDSTORE suffix.
 *
 * @param[in,out] _lexer     the lexer.
 * @param[out]    _ids       the numbers, up to the capacity; may be NULL to
 *                           measure.
 * @param[in]     _capacity  its room.
 * @param[out]    _count     how many there are, past the capacity too.
 * @param[out]    _modseq    the suffix's value, or 0.
 * @return D_IMAP_OK; D_IMAP_ERROR_MALFORMED for a token not a number;
 *         D_IMAP_ERROR_RANGE for 0 or a number past 32 bits; or the suffix's
 *         error.
 *
 * The body of a SEARCH response: numbers until the line ends, or until a "("
 * opens the CONDSTORE suffix. Numbers past the capacity are still validated and
 * counted, so a measuring pass sizes the filling pass exactly.
 */
D_STATIC
enum dj_imap_error
d_imap_internal_search_numbers(
    struct dj_imap_lexer* _lexer,
    uint32_t*             _ids,
    size_t                _capacity,
    size_t*               _count,
    uint64_t*             _modseq
)
{
    struct dj_imap_token token = { 0 };
    enum dj_imap_error   error = D_IMAP_OK;

    while (error == D_IMAP_OK)
    {
        if (d_imap_lexer_next(_lexer,
                              0,
                              &token) != D_IMAP_OK)
        {
            return D_IMAP_ERROR_MALFORMED;
        }

        if ( (token.kind == D_IMAP_TOKEN_END) ||
             (token.kind == D_IMAP_TOKEN_CRLF) )
        {
            break;
        }

        // a MODSEQ in parentheses ends the list
        if (token.kind == D_IMAP_TOKEN_LPAREN)
        {
            return d_imap_internal_search_modseq(_lexer,
                                                 _modseq);
        }

        if (token.kind != D_IMAP_TOKEN_NUMBER)
        {
            error = D_IMAP_ERROR_MALFORMED;
        }
        else if ( (token.number == 0u) ||
                  (token.number > D_IMAP_NUMBER_MAX) )
        {
            error = D_IMAP_ERROR_RANGE;
        }
        else if (*_count < _capacity)
        {
            _ids[*_count] = (uint32_t)token.number;
        }

        ++*_count;
    }

    return error;
}

/*
d_imap_search_parse
  The numbers and the optional MODSEQ are gathered into locals, and the
caller's outputs are written only once the whole response has parsed.
*/
enum dj_imap_error
d_imap_search_parse(
    struct dj_pack_text _data,
    uint32_t*           _ids,
    size_t              _capacity,
    size_t*             _count,
    uint64_t*           _modseq
)
{
    struct dj_imap_lexer lexer  = { 0 };
    size_t               count  = 0;
    uint64_t             modseq = 0;
    enum dj_imap_error   error  = D_IMAP_OK;

    if ( (!_count) ||
         (!d_imap_internal_text_is_valid(_data)) ||
         ( (!_ids) &&
           (_capacity != 0) ) )
    {
        return D_IMAP_ERROR_INVALID_ARGUMENT;
    }

    d_imap_lexer_init(&lexer,
                      _data);
    error = d_imap_internal_search_numbers(&lexer,
                                           _ids,
                                           _capacity,
                                           &count,
                                           &modseq);

    if (error != D_IMAP_OK)
    {
        return error;
    }

    *_count = count;

    if (_modseq)
    {
        *_modseq = modseq;
    }

    return (count > _capacity) ? D_IMAP_ERROR_BUFFER_TOO_SMALL : D_IMAP_OK;
}
