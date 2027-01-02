/*******************************************************************************
* djinterp [parse.json]                                             json_value.c
*
* The JSON reader's values: decoding a checked string, and a number's exact
* integer.
*   STRINGS. A checked string is decoded one character at a time: a UTF-8
* sequence as it stands, an escape as RFC 8259 gives it, a surrogate pair as
* the one code point it encodes, and a surrogate standing alone as U+FFFD,
* since UTF-8 cannot hold it.
*   INTEGERS. A number is D x 10^S: D its digits, before and after the point,
* with no leading or trailing zero, and S the exponent less the fraction's
* digits plus the zeros taken off D's end. With D zero it is 0; with S below
* zero it is no integer, D having no zero to give up; else it is an integer,
* and one of 64 bits only if D's digits and S together are at most 20. Its
* magnitude is built in four 16-bit limbs, so no 64-bit type is needed, and
* the exponent is read with a ceiling, so an exponent of any length costs
* nothing more; the scale is summed in a double, exact below 2^53.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/modules/parse/c/json/json_value.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.01
*                                                            revised: 2026.12.30
*******************************************************************************/
#include "../../../../../../inc/djinterp/modules/parse/c/json/json.h"  // corresponding header
// std
#include <string.h>  // memset
// djinterp
#include "./json_internal.h"  // the scanners, the UTF-8 helpers


//==============================================================================
// 1.  STRINGS
//==============================================================================

/*
d_internal_json_decode_one
  An escape is decoded here; anything else is a UTF-8 sequence, decoded by the
source's own decoder. A high surrogate escape is paired with a low one right
after it, and an unpaired one becomes U+FFFD.
*/
uint32_t
d_internal_json_decode_one(
    const char* _text,
    uint32_t    _size,
    uint32_t*   _out_code_point
)
{
    // a byte that starts no escape is one UTF-8 character
    if (_text[0] != '\\')
    {
        return (uint32_t)d_source_utf8_decode(_text,
                                              _size,
                                              _out_code_point);
    }

    // a backslash alone at the end
    if (_size < 2u)
    {
        return 0u;
    }

    // the one-letter escapes, then `\u`
    switch (_text[1])
    {
        case '"':
            *_out_code_point = 0x22u;

            return 2u;
        case '\\':
            *_out_code_point = 0x5Cu;

            return 2u;
        case '/':
            *_out_code_point = 0x2Fu;

            return 2u;
        case 'b':
            *_out_code_point = 0x08u;

            return 2u;
        case 'f':
            *_out_code_point = 0x0Cu;

            return 2u;
        case 'n':
            *_out_code_point = 0x0Au;

            return 2u;
        case 'r':
            *_out_code_point = 0x0Du;

            return 2u;
        case 't':
            *_out_code_point = 0x09u;

            return 2u;
        case 'u':
            break;
        default:
            return 0u;
    }

    const long value = d_internal_json_u4(_text,
                                          _size);

    // the four hex digits are not all there
    if (value < 0)
    {
        return 0u;
    }

    // a high surrogate followed by another `\u` escape may begin a pair
    if ( (value >= 0xD800)   &&
         (value <= 0xDBFF)   &&
         (_size >= 12u)      &&
         (_text[6] == '\\')  &&
         (_text[7] == 'u') )
    {
        const long low = d_internal_json_u4(_text + 6,
                                            _size - 6u);

        // a low surrogate after it completes the pair
        if ( (low >= 0xDC00) &&
             (low <= 0xDFFF) )
        {
            *_out_code_point = 0x10000u +
                               (((uint32_t)value - 0xD800u) << 10) +
                               ((uint32_t)low - 0xDC00u);

            return 12u;
        }
    }

    *_out_code_point = ( (value >= 0xD800) &&
                         (value <= 0xDFFF) )
                       ? 0xFFFDu
                       : (uint32_t)value;

    return 6u;
}

/*
d_internal_json_put_utf8
  Each byte is written only where it fits, but all are counted, so a caller
learns the room it needs.
*/
uint32_t
d_internal_json_put_utf8(
    uint32_t _code_point,
    char*    _out,
    uint32_t _at,
    uint32_t _capacity
)
{
    unsigned char  bytes[4] = {0};
    const uint32_t size = d_internal_json_utf8_size(_code_point);

    // lay out the UTF-8 bytes the size calls for
    switch (size)
    {
        case 1u:
            bytes[0] = (unsigned char)_code_point;
            break;
        case 2u:
            bytes[0] = (unsigned char)(0xC0u | (_code_point >> 6));
            bytes[1] = (unsigned char)(0x80u | (_code_point & 0x3Fu));
            break;
        case 3u:
            bytes[0] = (unsigned char)(0xE0u | (_code_point >> 12));
            bytes[1] = (unsigned char)(0x80u | ((_code_point >> 6) & 0x3Fu));
            bytes[2] = (unsigned char)(0x80u | (_code_point & 0x3Fu));
            break;
        default:
            bytes[0] = (unsigned char)(0xF0u | (_code_point >> 18));
            bytes[1] = (unsigned char)(0x80u | ((_code_point >> 12) & 0x3Fu));
            bytes[2] = (unsigned char)(0x80u | ((_code_point >> 6) & 0x3Fu));
            bytes[3] = (unsigned char)(0x80u | (_code_point & 0x3Fu));
            break;
    }

    // write each byte that fits; the count goes on regardless
    for (uint32_t i = 0u; i < size; ++i)
    {
        // only within the caller's room
        if ( (_out != NULL) &&
             ((_at + i) < _capacity) )
        {
            _out[_at + i] = (char)bytes[i];
        }
    }

    return size;
}


//==============================================================================
// 2.  INTEGERS
//==============================================================================

// the exponent's ceiling: past it, any integer is too large or no integer,
// and below 2^53 every sum below is exact in a double
// D_INTERNAL_JSON_EXPONENT_CEILING
//   constant: the exponent past which any integer is too large or no integer.
#define D_INTERNAL_JSON_EXPONENT_CEILING  1.0e15

// dj_internal_json_digits_of
//   struct: a number's significant digits, as positions in its text, and the
// power of ten they are scaled by. The counts are a text's, below 2^32, and
// the scale a sum of them and an exponent below 10^15, so a double holds
// each exactly.
struct dj_internal_json_digits_of
{
    uint32_t first;     // the first nonzero digit's offset, or the size
    uint32_t count;     // significant digits, the point not counted
    double   scale;     // S
    bool     zero;      // D is zero
};

/**
 * @brief The exponent after an `e` at `_text`, with its ceiling.
 *
 * @param[in] _text  the text after the `e`.
 * @param[in] _size  the bytes it holds.
 * @return the exponent, its magnitude held at the ceiling.
 */
static double
d_internal_json_read_exponent(
    const char* _text,
    uint32_t    _size
)
{
    uint32_t i        = 0u;
    bool     negative = false;
    double   value    = 0.0;

    // an optional sign
    if ( (_size > 0u) &&
         ( (_text[0] == '+') ||
           (_text[0] == '-') ) )
    {
        negative = (_text[0] == '-');
        i = 1u;
    }

    // the digits, the value held below the ceiling, where every sum is exact
    for (; i < _size; ++i)
    {
        // past the ceiling the exponent settles the answer, so the value stops
        // growing
        if (value < D_INTERNAL_JSON_EXPONENT_CEILING)
        {
            value = (value * 10.0) + (double)(_text[i] - '0');
        }
    }

    return negative ? -value : value;
}

/**
 * @brief Finds a checked number's significant digits and their scale.
 *
 * @param[in]  _text  the number's text, checked.
 * @param[in]  _size  its length.
 * @param[out] _out   receives the digits' place, count and scale.
 */
static void
d_internal_json_significant(
    const char*                        _text,
    uint32_t                           _size,
    struct dj_internal_json_digits_of* _out
)
{
    uint32_t fraction    = 0u;  // digits after the point
    uint32_t after_last  = 0u;  // zeros after the last nonzero digit
    bool     in_fraction = false;
    double   exponent    = 0.0;

    memset(_out,
           0,
           sizeof(*_out));
    _out->first = _size;

    // walk the mantissa's characters up to the exponent
    for (uint32_t i = 0u; i < _size; ++i)
    {
        const char c = _text[i];

        // the exponent ends the mantissa
        if ( (c == 'e') ||
             (c == 'E') )
        {
            exponent = d_internal_json_read_exponent(_text + i + 1u,
                                                     _size - i - 1u);
            break;
        }

        // the point starts the fraction
        if (c == '.')
        {
            in_fraction = true;
            continue;
        }

        // skip anything but a digit
        if ( (c < '0') ||
             (c > '9') )
        {
            continue;  // the sign
        }

        fraction += in_fraction ? 1u : 0u;

        // a nonzero digit: the first one marks where the significant digits
        // begin
        if (c != '0')
        {
            // only the first nonzero digit sets where they begin
            if (_out->first == _size)
            {
                _out->first = i;
            }

            after_last = 0u;
        }
        else if (_out->first != _size)
        {
            after_last += 1u;
        }

        // every digit from the first nonzero one counts
        if (_out->first != _size)
        {
            _out->count += 1u;
        }
    }

    _out->zero = (_out->first == _size);

    // a number that is not zero has a scale
    if (!_out->zero)
    {
        // the zeros after the last nonzero digit are not D's
        _out->count -= after_last;
        _out->scale  = exponent - (double)fraction + (double)after_last;
    }

    return;
}

/**
 * @brief The magnitude in `_limbs`, least first, times ten plus a digit; false
 *        when it passes 64 bits.
 *
 * @param[in,out] _limbs  the magnitude, in four 16-bit limbs, least first.
 * @param[in]     _digit  the digit, 0 to 9.
 * @return true while the magnitude fits in 64 bits, false once it passes them.
 */
static bool
d_internal_json_limbs_push(
    uint32_t _limbs[4],
    uint32_t _digit
)
{
    uint32_t carry = _digit;

    // multiply the four 16-bit limbs by ten and add the digit, carrying up
    for (uint32_t i = 0u; i < 4u; ++i)
    {
        const uint32_t v = (_limbs[i] * 10u) + carry;

        _limbs[i] = v & 0xFFFFu;
        carry     = v >> 16;
    }

    return (carry == 0u);
}

/*
d_parse_json_integer
  The significant digits are multiplied into four 16-bit limbs, then the
zeros the exponent adds; a limb carry past the fourth puts the value out of
range, and a negative scale is a fraction.
*/
int
d_parse_json_integer(
    const char*                   _text,
    uint32_t                      _size,
    struct dj_parse_json_integer* _out
)
{
    // no text is no integer
    if (_text == NULL)
    {
        return (int)D_PARSE_JSON_INTEGER_MALFORMED;
    }

    struct dj_internal_json_number_scan scan = {0};

    d_internal_json_scan_number(_text,
                                _size,
                                &scan);

    // the text must be one whole JSON number
    if ( (scan.reason != NULL) ||
         (scan.length != _size) )
    {
        return (int)D_PARSE_JSON_INTEGER_MALFORMED;
    }

    struct dj_internal_json_digits_of digits = {0};

    d_internal_json_significant(_text,
                                _size,
                                &digits);

    uint32_t limbs[4] = { 0u, 0u, 0u, 0u };

    // zero needs no limbs
    if (!digits.zero)
    {
        // a negative scale leaves a fraction
        if (digits.scale < 0.0)
        {
            return (int)D_PARSE_JSON_INTEGER_FRACTION;
        }

        // 2^64 has 20 digits
        if ((double)digits.count + digits.scale > 20.0)
        {
            return (int)D_PARSE_JSON_INTEGER_RANGE;
        }

        uint32_t i = digits.first;

        // the significant digits, skipping the point
        for (long k = 0; k < (long)digits.count; ++i)
        {
            // the point is not a digit
            if (_text[i] == '.')
            {
                continue;
            }

            // a digit that overflows the limbs puts the value out of range
            if (!d_internal_json_limbs_push(limbs,
                                            (uint32_t)(_text[i] - '0')))
            {
                return (int)D_PARSE_JSON_INTEGER_RANGE;
            }

            k += 1;
        }

        // then the zeros the exponent adds
        for (long k = 0; k < (long)digits.scale; ++k)
        {
            // a zero that overflows the limbs puts the value out of range
            if (!d_internal_json_limbs_push(limbs,
                                            0u))
            {
                return (int)D_PARSE_JSON_INTEGER_RANGE;
            }
        }
    }

    // the result, where the caller wants one
    if (_out != NULL)
    {
        memset(_out,
               0,
               sizeof(*_out));
        _out->low      = limbs[0] | (limbs[1] << 16);
        _out->high     = limbs[2] | (limbs[3] << 16);
        _out->negative = (uint8_t)( ( (_text[0] == '-') &&
                                      ((_out->low | _out->high) != 0u) )
                                    ? 1u : 0u );
    }

    return (int)D_PARSE_JSON_INTEGER_EXACT;
}

/*
d_parse_json_integer_i32
  The high half must be zero; a negative magnitude may reach 2^31, a
positive one 2^31 - 1.
*/
bool
d_parse_json_integer_i32(
    const struct dj_parse_json_integer* _integer,
    int32_t*                            _out
)
{
    // nothing, or a value past 32 bits, is no int32_t
    if ( (_integer == NULL) ||
         (_integer->high != 0u) )
    {
        return false;
    }

    // a negative value reaches one further than a positive one
    if (_integer->negative != 0u)
    {
        // past -2^31
        if (_integer->low > 0x80000000u)
        {
            return false;
        }

        // the value, where the caller wants one
        if (_out != NULL)
        {
            // -2^31 has no positive twin, so it is written apart
            *_out = (_integer->low == 0x80000000u)
                    ? (int32_t)(-2147483647 - 1)
                    : -(int32_t)_integer->low;
        }

        return true;
    }

    // past 2^31 - 1
    if (_integer->low > 0x7FFFFFFFu)
    {
        return false;
    }

    // the value, where the caller wants one
    if (_out != NULL)
    {
        *_out = (int32_t)_integer->low;
    }

    return true;
}
