/*******************************************************************************
* djinterp [text]                                                          utf.c
*
*   The codec. One decoder walks every sequence: a lead byte's row gives the
* sequence's length and the second byte's range, which is where Table 3-7
* refuses the overlong forms, the surrogates and what lies past U+10FFFF; every
* later byte is a plain continuation. A maximal subpart, for D_UTF_REPLACE, is
* the lead and the continuations that agreed with it before one did not.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/c/text/unicode/utf.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.19
*                                                            revised: 2026.12.22
*******************************************************************************/
#include "../../../../../inc/djinterp/c/text/unicode/utf.h"  // corresponding header

// std
#include <wchar.h>  // WCHAR_MAX


//==============================================================================
// FILE-LOCAL DEFINITIONS
//==============================================================================

// D_INTERNAL_UTF_SURROGATE_FIRST
//   constant: the first surrogate, U+D800.
#define D_INTERNAL_UTF_SURROGATE_FIRST  0xD800u

// D_INTERNAL_UTF_SURROGATE_LAST
//   constant: the last surrogate, U+DFFF.
#define D_INTERNAL_UTF_SURROGATE_LAST   0xDFFFu

// D_INTERNAL_UTF_LOW_FIRST
//   constant: the first low (trailing) surrogate, U+DC00.
#define D_INTERNAL_UTF_LOW_FIRST        0xDC00u

// dj_internal_utf8_lead
//   struct: what a lead byte says: how many bytes its sequence takes, the
// second byte's range, and the bits it carries itself.
struct dj_internal_utf8_lead
{
    size_t        need;
    unsigned char low;
    unsigned char high;
    uint32_t      bits;
};

/**
 * @brief What a lead byte says, as the flags read it.
 *
 * @param[in] _lead   the byte.
 * @param[in] _flags  D_UTF_ALLOW_SURROGATES widens ED's second byte.
 * @return its row; a `need` of 0 for a byte that begins no sequence.
 */
static struct dj_internal_utf8_lead
d_internal_utf8_lead(
    unsigned char _lead,
    unsigned      _flags
)
{
    struct dj_internal_utf8_lead row = { 0u, 0x80u, 0xBFu, 0u };

    // two bytes: C2 to DF; C0 and C1 would only be overlong
    if ( (_lead >= 0xC2u) &&
         (_lead <= 0xDFu) )
    {
        row.need = 2u;
        row.bits = (uint32_t)(_lead & 0x1Fu);
    }
    // three bytes: E0 refuses the overlong, ED the surrogates
    else if ( (_lead >= 0xE0u) &&
              (_lead <= 0xEFu) )
    {
        row.need = 3u;
        row.bits = (uint32_t)(_lead & 0x0Fu);
        row.low  = (_lead == 0xE0u) ? 0xA0u : 0x80u;
        row.high = ( (_lead == 0xEDu) &&
                     ((_flags & D_UTF_ALLOW_SURROGATES) == 0u) )
                   ? 0x9Fu
                   : 0xBFu;
    }
    // four bytes: F0 refuses the overlong, F4 what lies past U+10FFFF
    else if ( (_lead >= 0xF0u) &&
              (_lead <= 0xF4u) )
    {
        row.need = 4u;
        row.bits = (uint32_t)(_lead & 0x07u);
        row.low  = (_lead == 0xF0u) ? 0x90u : 0x80u;
        row.high = (_lead == 0xF4u) ? 0x8Fu : 0xBFu;
    }

    return row;
}

/**
 * @brief Decodes one sequence, or measures its maximal subpart.
 *
 * @param[in]  _bytes    the bytes; at least one.
 * @param[in]  _length   how many.
 * @param[in]  _flags    as d_utf8_decode_ex takes them.
 * @param[out] _value    receives the code point when it is well-formed.
 * @param[out] _subpart  receives the maximal subpart's length when it is not:
 *                       at least 1.
 * @return the sequence's length; 0 when it is not well-formed.
 */
static size_t
d_internal_utf8_sequence(
    const unsigned char* _bytes,
    size_t               _length,
    unsigned             _flags,
    uint32_t*            _value,
    size_t*              _subpart
)
{
    // ASCII is its own code point
    if (_bytes[0] < 0x80u)
    {
        *_value = _bytes[0];

        return 1u;
    }

    const struct dj_internal_utf8_lead row = d_internal_utf8_lead(_bytes[0],
                                                                  _flags);
    uint32_t                           value = row.bits;

    *_subpart = 1u;

    // a byte that begins nothing is a subpart of its own
    if (row.need == 0u)
    {
        return 0u;
    }

    // each byte after the lead, the second in its row's range
    for (size_t at = 1u; at < row.need; ++at)
    {
        const unsigned char low  = (at == 1u) ? row.low : 0x80u;
        const unsigned char high = (at == 1u) ? row.high : 0xBFu;

        // cut short, or a byte out of its range: the subpart ends before it
        if ( (at >= _length)     ||
             (_bytes[at] < low)  ||
             (_bytes[at] > high) )
        {
            *_subpart = at;

            return 0u;
        }

        value = (value << 6) | (uint32_t)(_bytes[at] & 0x3Fu);
    }

    *_value = value;

    return row.need;
}

/**
 * @brief Writes a code point's UTF-16 units, or counts them, at a place in
 *        an array of uint16_t or of wchar_t.
 *
 * @param[in]     _code_point  the code point; a lone surrogate is one unit.
 * @param[in]     _pairs       whether a value past U+FFFF is a pair, as in
 *                             UTF-16, or one unit, as in a 32-bit wchar_t.
 * @param[out]    _out16       the uint16_t array, or NULL.
 * @param[out]    _out_wide    the wchar_t array, or NULL.
 * @param[in]     _capacity    the room in whichever is given.
 * @param[in,out] _written     the units counted so far, which it adds to.
 */
static void
d_internal_utf16_put(
    uint32_t  _code_point,
    bool      _pairs,
    uint16_t* _out16,
    wchar_t*  _out_wide,
    size_t    _capacity,
    size_t*   _written
)
{
    uint32_t     units[2] = { _code_point, 0u };
    const size_t count    = ( (_pairs) &&
                              (_code_point > 0xFFFFu) ) ? 2u : 1u;

    // past the basic plane, a pair where units are 16 bits
    if (count == 2u)
    {
        units[0] = D_INTERNAL_UTF_SURROGATE_FIRST +
                   ((_code_point - 0x10000u) >> 10);
        units[1] = D_INTERNAL_UTF_LOW_FIRST +
                   ((_code_point - 0x10000u) & 0x3FFu);
    }

    // each unit, written where there is room
    for (size_t at = 0u; at < count; ++at)
    {
        if ( (_out16 != NULL) &&
             (*_written < _capacity) )
        {
            _out16[*_written] = (uint16_t)units[at];
        }
        else if ( (_out_wide != NULL) &&
                  (*_written < _capacity) )
        {
            _out_wide[*_written] = (wchar_t)units[at];
        }

        (*_written)++;
    }

    return;
}

/**
 * @brief Transcodes UTF-8 to 16-bit or wide units, or measures them.
 *
 * @param[in]  _text      the UTF-8.
 * @param[in]  _length    its length.
 * @param[in]  _flags     as d_utf8_decode_ex takes them.
 * @param[in]  _pairs     whether a value past U+FFFF is a pair.
 * @param[out] _out16     the uint16_t array, or NULL.
 * @param[out] _out_wide  the wchar_t array, or NULL.
 * @param[in]  _capacity  the room in whichever is given.
 * @return the units the text takes; D_UTF_NPOS when it is not well-formed and
 *         the flags do not allow it.
 */
static size_t
d_internal_utf8_to_units(
    const char* _text,
    size_t      _length,
    unsigned    _flags,
    bool        _pairs,
    uint16_t*   _out16,
    wchar_t*    _out_wide,
    size_t      _capacity
)
{
    size_t at      = 0u;
    size_t written = 0u;

    // each code point in turn
    while (at < _length)
    {
        uint32_t     code_point = 0u;
        const size_t used       = d_utf8_decode_ex(_text + at,
                                                   _length - at,
                                                   _flags,
                                                   &code_point);

        // not well-formed, and not to be replaced
        if (used == 0u)
        {
            return D_UTF_NPOS;
        }

        d_internal_utf16_put(code_point,
                             _pairs,
                             _out16,
                             _out_wide,
                             _capacity,
                             &written);
        at += used;
    }

    return written;
}


//==============================================================================
// 2.  CODE POINTS
//==============================================================================

/*
d_utf_is_surrogate
  U+D800 to U+DFFF.
*/
bool
d_utf_is_surrogate(
    uint32_t _code_point
)
{
    return ( (_code_point >= D_INTERNAL_UTF_SURROGATE_FIRST) &&
             (_code_point <= D_INTERNAL_UTF_SURROGATE_LAST) );
}

/*
d_utf_is_scalar
  A code point that is no surrogate.
*/
bool
d_utf_is_scalar(
    uint32_t _code_point
)
{
    return ( (_code_point <= D_UTF_MAX_CODE_POINT) &&
             (!d_utf_is_surrogate(_code_point)) );
}


//==============================================================================
// 3.  UTF-8
//==============================================================================

/*
d_utf8_decode
  The strict decoder: d_utf8_decode_ex with no flag.
*/
size_t
d_utf8_decode(
    const char* _text,
    size_t      _length,
    uint32_t*   _out_code_point
)
{
    return d_utf8_decode_ex(_text,
                            _length,
                            0u,
                            _out_code_point);
}

/*
d_utf8_decode_ex
  One sequence: well-formed, its length; else its maximal subpart under
D_UTF_REPLACE, standing for U+FFFD, or 0.
*/
size_t
d_utf8_decode_ex(
    const char* _text,
    size_t      _length,
    unsigned    _flags,
    uint32_t*   _out_code_point
)
{
    // parameter validation first
    if ( (!_text)         ||
         (_length == 0u)  ||
         (!_out_code_point) )
    {
        return 0u;
    }

    uint32_t     value   = 0u;
    size_t       subpart = 1u;
    const size_t used    = d_internal_utf8_sequence(
                               (const unsigned char*)_text,
                               _length,
                               _flags,
                               &value,
                               &subpart);

    // well-formed
    if (used > 0u)
    {
        *_out_code_point = value;

        return used;
    }

    // not well-formed: replaced by its maximal subpart, or refused
    if ((_flags & D_UTF_REPLACE) != 0u)
    {
        *_out_code_point = D_UTF_REPLACEMENT_CHARACTER;

        return subpart;
    }

    return 0u;
}

/*
d_utf8_encoded_length
  1 below U+0080, 2 below U+0800, 3 below U+10000, 4 to U+10FFFF; 0 for a
surrogate or beyond.
*/
size_t
d_utf8_encoded_length(
    uint32_t _code_point
)
{
    // no scalar value has an encoding of its own
    if (!d_utf_is_scalar(_code_point))
    {
        return 0u;
    }

    return (_code_point < 0x80u)    ? 1u
         : (_code_point < 0x800u)   ? 2u
         : (_code_point < 0x10000u) ? 3u
         :                            4u;
}

/*
d_utf8_encode
  The strict encoder: d_utf8_encode_ex with no flag.
*/
size_t
d_utf8_encode(
    uint32_t _code_point,
    char     _out[D_UTF8_MAX_BYTES]
)
{
    return d_utf8_encode_ex(_code_point,
                            0u,
                            _out);
}

/*
d_utf8_encode_ex
  One to four bytes; a surrogate in three where the flags allow it, U+FFFD for
anything else not allowed where they ask for it.
*/
size_t
d_utf8_encode_ex(
    uint32_t _code_point,
    unsigned _flags,
    char     _out[D_UTF8_MAX_BYTES]
)
{
    const bool surrogate = d_utf_is_surrogate(_code_point);
    const bool allowed   = ( (surrogate) &&
                             ((_flags & D_UTF_ALLOW_SURROGATES) != 0u) );

    // what is no code point here: replaced, or refused
    if ( ( (surrogate) &&
           (!allowed) )  ||
         (_code_point > D_UTF_MAX_CODE_POINT) )
    {
        // nothing to stand in for it
        if ((_flags & D_UTF_REPLACE) == 0u)
        {
            return 0u;
        }

        _code_point = D_UTF_REPLACEMENT_CHARACTER;
    }

    // stored through an unsigned char view: converting a value past 0x7F to
    // a signed char is implementation-defined, storing an unsigned char is not
    unsigned char* const bytes = (unsigned char*)_out;

    // one byte for ASCII, then two, three or four
    if (_code_point < 0x80u)
    {
        bytes[0] = (unsigned char)_code_point;

        return 1u;
    }

    // two bytes
    if (_code_point < 0x800u)
    {
        bytes[0] = (unsigned char)(0xC0u | (_code_point >> 6));
        bytes[1] = (unsigned char)(0x80u | (_code_point & 0x3Fu));

        return 2u;
    }

    // three bytes, the surrogates allowed among them
    if (_code_point < 0x10000u)
    {
        bytes[0] = (unsigned char)(0xE0u | (_code_point >> 12));
        bytes[1] = (unsigned char)(0x80u | ((_code_point >> 6) & 0x3Fu));
        bytes[2] = (unsigned char)(0x80u | (_code_point & 0x3Fu));

        return 3u;
    }

    bytes[0] = (unsigned char)(0xF0u | (_code_point >> 18));
    bytes[1] = (unsigned char)(0x80u | ((_code_point >> 12) & 0x3Fu));
    bytes[2] = (unsigned char)(0x80u | ((_code_point >> 6) & 0x3Fu));
    bytes[3] = (unsigned char)(0x80u | (_code_point & 0x3Fu));

    return 4u;
}

/*
d_utf8_write
  The encoding, then one write: a short write is the sink's failure.
*/
int
d_utf8_write(
    struct dj_pack_sink _sink,
    uint32_t            _code_point,
    unsigned            _flags
)
{
    char         bytes[D_UTF8_MAX_BYTES] = { '\0', '\0', '\0', '\0' };
    const size_t length                  = d_utf8_encode_ex(_code_point,
                                                            _flags,
                                                            bytes);

    // nothing the flags allow
    if (length == 0u)
    {
        return D_UTF_ILL_FORMED;
    }

    return (d_sink_emit(_sink,
                        bytes,
                        length) == 1)
           ? D_UTF_OK
           : D_UTF_SINK_FAILED;
}

/*
d_utf8_is_valid
  Every sequence well-formed: the longest well-formed prefix is the whole.
*/
bool
d_utf8_is_valid(
    const char* _text,
    size_t      _length
)
{
    return (d_utf8_valid_length(_text,
                                _length) == _length);
}

/*
d_utf8_valid_length
  The sequences in turn, to the first that is not well-formed.
*/
size_t
d_utf8_valid_length(
    const char* _text,
    size_t      _length
)
{
    size_t at = 0u;

    // each sequence in turn
    while (at < _length)
    {
        uint32_t     code_point = 0u;
        const size_t used       = d_utf8_decode(_text + at,
                                                _length - at,
                                                &code_point);

        // the first that is not well-formed ends the prefix
        if (used == 0u)
        {
            break;
        }

        at += used;
    }

    return at;
}

/*
d_utf8_count
  One for each sequence, each maximal subpart one under D_UTF_REPLACE.
*/
size_t
d_utf8_count(
    const char* _text,
    size_t      _length,
    unsigned    _flags
)
{
    size_t at    = 0u;
    size_t count = 0u;

    // each sequence in turn
    while (at < _length)
    {
        uint32_t     code_point = 0u;
        const size_t used       = d_utf8_decode_ex(_text + at,
                                                   _length - at,
                                                   _flags,
                                                   &code_point);

        // not well-formed, and not to be replaced
        if (used == 0u)
        {
            return D_UTF_NPOS;
        }

        at += used;
        count++;
    }

    return count;
}


//==============================================================================
// 4.  UTF-16
//==============================================================================

/*
d_utf16_decode
  A unit outside the surrogates is a code point; a high one and a low one
after it are a pair; anything else is an unpaired surrogate.
*/
size_t
d_utf16_decode(
    const uint16_t* _units,
    size_t          _count,
    unsigned        _flags,
    uint32_t*       _out_code_point
)
{
    // parameter validation first
    if ( (!_units)       ||
         (_count == 0u)  ||
         (!_out_code_point) )
    {
        return 0u;
    }

    const uint32_t first = _units[0];

    // a unit outside the surrogates stands for itself
    if (!d_utf_is_surrogate(first))
    {
        *_out_code_point = first;

        return 1u;
    }

    // a high surrogate, then a low one: a pair
    if ( (first < D_INTERNAL_UTF_LOW_FIRST)       &&
         (_count >= 2u)                           &&
         (_units[1] >= D_INTERNAL_UTF_LOW_FIRST)  &&
         (_units[1] <= D_INTERNAL_UTF_SURROGATE_LAST) )
    {
        *_out_code_point = 0x10000u +
                           ((first - D_INTERNAL_UTF_SURROGATE_FIRST) << 10) +
                           ((uint32_t)_units[1] - D_INTERNAL_UTF_LOW_FIRST);

        return 2u;
    }

    // unpaired: itself, a replacement, or refused
    if ((_flags & D_UTF_ALLOW_SURROGATES) != 0u)
    {
        *_out_code_point = first;

        return 1u;
    }

    // a replacement
    if ((_flags & D_UTF_REPLACE) != 0u)
    {
        *_out_code_point = D_UTF_REPLACEMENT_CHARACTER;

        return 1u;
    }

    return 0u;
}

/*
d_utf16_encode
  One unit in the basic plane, a pair past it.
*/
size_t
d_utf16_encode(
    uint32_t _code_point,
    uint16_t _out[2]
)
{
    // no scalar value has no encoding
    if (!d_utf_is_scalar(_code_point))
    {
        return 0u;
    }

    size_t written = 0u;

    d_internal_utf16_put(_code_point,
                         true,
                         _out,
                         NULL,
                         2u,
                         &written);

    return written;
}

/*
d_utf8_from_utf16
  Each code point decoded as the flags allow, then written; a surrogate given
as itself is written as WTF-8 writes it.
*/
int
d_utf8_from_utf16(
    const uint16_t*     _units,
    size_t              _count,
    unsigned            _flags,
    struct dj_pack_sink _sink
)
{
    size_t at = 0u;

    // each code point in turn
    while (at < _count)
    {
        uint32_t     code_point = 0u;
        const size_t used       = d_utf16_decode(_units + at,
                                                 _count - at,
                                                 _flags,
                                                 &code_point);

        // an unpaired surrogate the flags do not allow
        if (used == 0u)
        {
            return D_UTF_ILL_FORMED;
        }

        const int status = d_utf8_write(_sink,
                                        code_point,
                                        _flags);

        // the sink refused
        if (status != D_UTF_OK)
        {
            return status;
        }

        at += used;
    }

    return D_UTF_OK;
}

/*
d_utf8_from_utf16_bytes
  Units built from pairs of bytes in the order given; a high surrogate is held
until the next unit says whether it is a pair. A byte left over at the end is
as an unpaired surrogate is.
*/
int
d_utf8_from_utf16_bytes(
    const void*         _bytes,
    size_t              _size,
    bool                _big_endian,
    unsigned            _flags,
    struct dj_pack_sink _sink
)
{
    const unsigned char* const bytes  = (const unsigned char*)_bytes;
    uint16_t                   units[2] = { 0u, 0u };
    size_t                     held     = 0u;
    int                        status   = D_UTF_OK;

    // each unit, decoded once it is known whether it completes a pair
    for (size_t at = 0u;
         ( (status == D_UTF_OK) &&
           ((at + 1u) < _size) );
         at += 2u)
    {
        const uint32_t first  = bytes[at];
        const uint32_t second = bytes[at + 1u];

        units[held++] = (uint16_t)((_big_endian)
                                   ? ((first << 8) | second)
                                   : ((second << 8) | first));

        // a high surrogate alone waits for the unit after it
        if ( (held == 1u)                                  &&
             (units[0] >= D_INTERNAL_UTF_SURROGATE_FIRST)  &&
             (units[0] < D_INTERNAL_UTF_LOW_FIRST) )
        {
            continue;
        }

        const bool paired = ( (held == 2u)                            &&
                              (units[1] >= D_INTERNAL_UTF_LOW_FIRST)  &&
                              (units[1] <= D_INTERNAL_UTF_SURROGATE_LAST) );

        // a pair, or the first unit alone
        status = d_utf8_from_utf16(units,
                                   (paired) ? 2u : 1u,
                                   _flags,
                                   _sink);

        // after an unpaired high surrogate, its follower is read afresh
        if ( (held == 2u) &&
             (!paired) )
        {
            units[0] = units[1];
            held     = 1u;

            // a follower that is itself a high surrogate waits in its turn
            if ( (units[0] >= D_INTERNAL_UTF_SURROGATE_FIRST) &&
                 (units[0] < D_INTERNAL_UTF_LOW_FIRST) )
            {
                continue;
            }

            status = (status == D_UTF_OK)
                     ? d_utf8_from_utf16(units,
                                         1u,
                                         _flags,
                                         _sink)
                     : status;
        }

        held = 0u;
    }

    // a high surrogate still waiting at the end is unpaired
    if ( (status == D_UTF_OK) &&
         (held == 1u) )
    {
        status = d_utf8_from_utf16(units,
                                   1u,
                                   _flags,
                                   _sink);
    }

    // a byte left over
    if ( (status == D_UTF_OK) &&
         ((_size % 2u) != 0u) )
    {
        status = ((_flags & D_UTF_REPLACE) != 0u)
                 ? d_utf8_write(_sink,
                                D_UTF_REPLACEMENT_CHARACTER,
                                _flags)
                 : D_UTF_ILL_FORMED;
    }

    return status;
}

/*
d_utf8_to_utf16
  UTF-16 units, pairs past the basic plane.
*/
size_t
d_utf8_to_utf16(
    const char* _text,
    size_t      _length,
    unsigned    _flags,
    uint16_t*   _out,
    size_t      _capacity
)
{
    return d_internal_utf8_to_units(_text,
                                    _length,
                                    _flags,
                                    true,
                                    _out,
                                    NULL,
                                    (_out != NULL) ? _capacity : 0u);
}

/*
d_utf8_to_wide
  UTF-16 where wchar_t has 16 bits; one code point a unit where it has more.
*/
size_t
d_utf8_to_wide(
    const char* _text,
    size_t      _length,
    unsigned    _flags,
    wchar_t*    _out,
    size_t      _capacity
)
{
    return d_internal_utf8_to_units(_text,
                                    _length,
                                    _flags,
                                    (WCHAR_MAX <= 0xFFFF),
                                    NULL,
                                    _out,
                                    (_out != NULL) ? _capacity : 0u);
}


//==============================================================================
// 5.  BYTE-ORDER MARKS
//==============================================================================

/*
d_utf_bom_detect
  EF BB BF, then FF FE and FE FF.
*/
size_t
d_utf_bom_detect(
    const void*      _bytes,
    size_t           _size,
    enum dj_utf_bom* _out_kind
)
{
    const unsigned char* const mark = (const unsigned char*)_bytes;
    enum dj_utf_bom            kind = D_UTF_BOM_NONE;
    size_t                     size = 0u;

    // UTF-8's three bytes
    if ( (_size >= 3u)       &&
         (mark[0] == 0xEFu)  &&
         (mark[1] == 0xBBu)  &&
         (mark[2] == 0xBFu) )
    {
        kind = D_UTF_BOM_UTF8;
        size = 3u;
    }
    // UTF-16's two, in either order
    else if ( (_size >= 2u)                       &&
              ( ( (mark[0] == 0xFFu) &&
                  (mark[1] == 0xFEu) )  ||
                ( (mark[0] == 0xFEu) &&
                  (mark[1] == 0xFFu) ) ) )
    {
        kind = (mark[0] == 0xFFu) ? D_UTF_BOM_UTF16_LE : D_UTF_BOM_UTF16_BE;
        size = 2u;
    }

    // the kind, where it is wanted
    if (_out_kind != NULL)
    {
        *_out_kind = kind;
    }

    return size;
}
