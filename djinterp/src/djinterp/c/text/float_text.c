/*******************************************************************************
* djinterp [text]                                                   float_text.c
*
*   One path for the three types: a reader copies the text with the locale's
* point in place of '.' and hands it to the type's strto*, and a writer prints
* with %.<digits>g, reads the text back with the same strto* in the same
* locale until it names the value, then puts '.' back. Each type's value
* travels in one union, so that the search is written once.
*   The search starts at the digits every text of the type survives (FLT_DIG
* and its kin: 6, 15, 18 or 33), not at 1. A text of no more digits than that
* reads as a value that prints as the text again, so where fewer digits would
* do, printing that many gives them and zeros, which %g drops. It ends after
* four tries at most rather than seventeen. A subnormal keeps fewer digits
* than its type promises, and is searched from 1.
*   The fixed writer rounds in an integer where one holds the scaled value
* exactly enough, and asks printf where it does not, or where the value is so
* near a tie that the scaling may have moved it across.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/c/text/float_text.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.19
*                                                            revised: 2026.12.27
*******************************************************************************/
#include "../../../../inc/djinterp/c/text/float_text.h"  // corresponding header

// std
#include <errno.h>   // errno, ERANGE
#include <float.h>   // FLT_MANT_DIG, FLT_DIG, FLT_MIN and their kin
#include <math.h>    // isnan, isinf, signbit, fabs, floor
#include <stdio.h>   // snprintf
#include <stdlib.h>  // strtof, strtod, strtold, malloc, free
#include <string.h>  // memcpy, memmove, memcmp, strchr, strlen, strstr

// djinterp
#include "../../../../inc/djinterp/env/env.h"  // D_ENV_OS_ID, D_ENV_IS_OS_*
#if D_ENV_IS_OS_WINDOWS(D_ENV_OS_ID)
#include "../../../../inc/djinterp/env/os/env_windows.h"  // D_ENV_WIN_IS_MINGW
#endif

// re_std
#include "../../../../inc/re_std/c/cstdint/dstdint.h"  // int64_t


//==============================================================================
// FILE-LOCAL DEFINITIONS
//==============================================================================

// D_INTERNAL_FLOAT_TEXT_SNPRINTF_LONG_DOUBLE
//   macro: the function that formats a `long double` correctly on this
// runtime: MinGW-w64's own, where the Microsoft runtime would print `%Lg` as
// a double; snprintf elsewhere.
#if ( (D_ENV_IS_OS_WINDOWS(D_ENV_OS_ID)) &&                                   \
      (D_ENV_WIN_IS_MINGW) )
    #define D_INTERNAL_FLOAT_TEXT_SNPRINTF_LONG_DOUBLE __mingw_snprintf
#else
    #define D_INTERNAL_FLOAT_TEXT_SNPRINTF_LONG_DOUBLE snprintf
#endif

// D_INTERNAL_FLOAT_TEXT_STACK
//   constant: the room a reader copies a text into on the stack; a longer
// one is copied onto the heap.
#define D_INTERNAL_FLOAT_TEXT_STACK  128u

// dj_internal_float_text_kind
//   enum: which of the three types a value is.
enum dj_internal_float_text_kind
{
    D_INTERNAL_FLOAT_TEXT_FLOAT       = 0,
    D_INTERNAL_FLOAT_TEXT_DOUBLE      = 1,
    D_INTERNAL_FLOAT_TEXT_LONG_DOUBLE = 2
};

// dj_internal_float_text_value
//   union: a value of any of the three types.
union dj_internal_float_text_value
{
    float       f;
    double      d;
    long double r;
};

/**
 * @brief Gives the significant decimal digits that always tell a type's
 *        values apart.
 *
 * @param[in] _kind  the type.
 * @return 1 + ceil(mantissa digits * log10(2)): C11's *_DECIMAL_DIG, which
 *         C99 lacks; log10(2) is taken as 30103/100000, exact to the digits
 *         that matter.
 */
static int
d_internal_float_text_digits(
    int _kind
)
{
    const int mantissa =
        (_kind == D_INTERNAL_FLOAT_TEXT_FLOAT)    ? FLT_MANT_DIG
        : (_kind == D_INTERNAL_FLOAT_TEXT_DOUBLE) ? DBL_MANT_DIG
        :                                           LDBL_MANT_DIG;

    return 1 + (((mantissa * 30103) + 99999) / 100000);
}

/**
 * @brief Gives the significant digits a value's shortest text is searched
 *        from.
 *
 * @param[in] _kind   the type.
 * @param[in] _value  the value, finite.
 * @return the digits any decimal text of the type survives; 1 for a
 *         subnormal, which promises none, and for zero, which needs no more.
 */
static int
d_internal_float_text_least(
    int                                       _kind,
    const union dj_internal_float_text_value* _value
)
{
    // each type against its own least normal value
    if (_kind == D_INTERNAL_FLOAT_TEXT_FLOAT)
    {
        return ( (_value->f < FLT_MIN) &&
                 (_value->f > -FLT_MIN) ) ? 1 : FLT_DIG;
    }

    if (_kind == D_INTERNAL_FLOAT_TEXT_DOUBLE)
    {
        return ( (_value->d < DBL_MIN) &&
                 (_value->d > -DBL_MIN) ) ? 1 : DBL_DIG;
    }

    return ( (_value->r < LDBL_MIN) &&
             (_value->r > -LDBL_MIN) ) ? 1 : LDBL_DIG;
}

/**
 * @brief Reads text with the strto* function of its type.
 *
 * @param[in]  _kind   the type.
 * @param[in]  _input  the text, terminated.
 * @param[out] _end    receives where strto* stopped.
 * @param[out] _value  receives the value.
 */
static void
d_internal_float_text_strto(
    int                                 _kind,
    const char*                         _input,
    char**                              _end,
    union dj_internal_float_text_value* _value
)
{
    // each type through its own conversion, so it is rounded once
    if (_kind == D_INTERNAL_FLOAT_TEXT_FLOAT)
    {
        _value->f = strtof(_input,
                           _end);
    }
    else if (_kind == D_INTERNAL_FLOAT_TEXT_DOUBLE)
    {
        _value->d = strtod(_input,
                           _end);
    }
    else
    {
        _value->r = strtold(_input,
                            _end);
    }

    return;
}

/**
 * @brief Whether two values of a type are the same number.
 *
 * @param[in] _kind  the type.
 * @param[in] _a     one value.
 * @param[in] _b     the other.
 * @return true when they compare equal as the type, so that -0 and 0 do.
 */
static bool
d_internal_float_text_same(
    int                                       _kind,
    const union dj_internal_float_text_value* _a,
    const union dj_internal_float_text_value* _b
)
{
    return (_kind == D_INTERNAL_FLOAT_TEXT_FLOAT)  ? (_a->f == _b->f)
         : (_kind == D_INTERNAL_FLOAT_TEXT_DOUBLE) ? (_a->d == _b->d)
         :                                           (_a->r == _b->r);
}

/**
 * @brief Whether a value of a type is an infinity.
 *
 * @param[in] _kind   the type.
 * @param[in] _value  the value.
 * @return true for either infinity.
 */
static bool
d_internal_float_text_infinite(
    int                                       _kind,
    const union dj_internal_float_text_value* _value
)
{
    return (_kind == D_INTERNAL_FLOAT_TEXT_FLOAT)  ? (isinf(_value->f) != 0)
         : (_kind == D_INTERNAL_FLOAT_TEXT_DOUBLE) ? (isinf(_value->d) != 0)
         :                                           (isinf(_value->r) != 0);
}

/**
 * @brief Copies a text with the locale's point in place of each '.'.
 *
 * @param[in]  _text          the text.
 * @param[in]  _length        its length.
 * @param[in]  _point         the locale's point.
 * @param[in]  _point_length  its length.
 * @param[out] _out           receives the copy, terminated; room for
 *                            `_length` times `_point_length` bytes and one.
 * @return true; false when the text holds a NUL, or the locale's own point
 *         where that point is not '.'.
 */
static bool
d_internal_float_text_translate(
    const char* _text,
    size_t      _length,
    const char* _point,
    size_t      _point_length,
    char*       _out
)
{
    const bool dot    = ( (_point_length == 1u) &&
                          (_point[0] == '.') );
    size_t     length = 0u;

    // each byte, the point translated
    for (size_t at = 0u; at < _length; ++at)
    {
        // a NUL ends no number; the locale's own point is not C's
        if ( (_text[at] == '\0')                        ||
             ( (!dot)                             &&
               (_point_length <= (_length - at))  &&
               (memcmp(_text + at,
                       _point,
                       _point_length) == 0) ) )
        {
            return false;
        }

        // C's point becomes the locale's
        if (_text[at] == '.')
        {
            memcpy(_out + length,
                   _point,
                   _point_length);
            length += _point_length;
        }
        else
        {
            _out[length++] = _text[at];
        }
    }

    _out[length] = '\0';

    return true;
}

/**
 * @brief Reads a whole text as a value of a type.
 *
 * @param[in]  _kind    the type.
 * @param[in]  _text    the text.
 * @param[in]  _length  its length.
 * @param[out] _value   receives the value.
 * @return a dj_float_text_status.
 */
static int
d_internal_float_text_read(
    int                                 _kind,
    const char*                         _text,
    size_t                              _length,
    union dj_internal_float_text_value* _value
)
{
    char         point[D_FLOAT_TEXT_POINT_MAX];  // filled before it is read
    const size_t point_length = d_float_text_point(point);

    // no text, or more than a copy could hold
    if ( (!_text)         ||
         (_length == 0u)  ||
         (_length > (((size_t)-1 - 1u) / point_length)) )
    {
        return D_FLOAT_TEXT_INVALID;
    }

    // filled before it is read
    char         stack[D_INTERNAL_FLOAT_TEXT_STACK];
    const size_t room  = (_length * point_length) + 1u;
    char* const  input = (room <= sizeof(stack))
                         ? stack
                         : (char*)malloc(room);

    // no room for the copy
    if (!input)
    {
        return D_FLOAT_TEXT_INVALID;
    }

    int status = D_FLOAT_TEXT_INVALID;

    // the copy, read whole by strto*
    if (d_internal_float_text_translate(_text,
                                        _length,
                                        point,
                                        point_length,
                                        input))
    {
        const int saved = errno;
        char*     end   = NULL;

        errno = 0;
        d_internal_float_text_strto(_kind,
                                    input,
                                    &end,
                                    _value);
        status = ( (end == input) ||
                   (*end != '\0') )
                 ? D_FLOAT_TEXT_INVALID
                 : ( (errno == ERANGE) &&
                     (d_internal_float_text_infinite(_kind,
                                                     _value)) )
                   ? D_FLOAT_TEXT_OUT_OF_RANGE
                   : D_FLOAT_TEXT_OK;
        errno  = saved;
    }

    // a copy on the heap goes back
    if (input != stack)
    {
        free(input);
    }

    return status;
}

/**
 * @brief Writes NaN or an infinity in one spelling everywhere.
 *
 * @param[in]  _kind   the type.
 * @param[in]  _value  the value.
 * @param[out] _out    receives "nan", "-nan", "inf" or "-inf".
 * @return its length; 0 for a finite value, nothing written.
 */
static size_t
d_internal_float_text_special(
    int                                       _kind,
    const union dj_internal_float_text_value* _value,
    char*                                     _out
)
{
    const long double value = (_kind == D_INTERNAL_FLOAT_TEXT_FLOAT)
                              ? (long double)_value->f
                              : (_kind == D_INTERNAL_FLOAT_TEXT_DOUBLE)
                                ? (long double)_value->d
                                : _value->r;
    const char* const text  = isnan(value)
                              ? (signbit(value) ? "-nan" : "nan")
                              : isinf(value)
                                ? (signbit(value) ? "-inf" : "inf")
                                : NULL;

    // a finite value is written as a number
    if (!text)
    {
        return 0u;
    }

    const size_t length = strlen(text);

    memcpy(_out,
           text,
           length + 1u);

    return length;
}

/**
 * @brief Prints a value with a number of significant digits.
 *
 * @param[in]  _kind    the type.
 * @param[in]  _value   the value.
 * @param[in]  _digits  the significant digits.
 * @param[out] _out     receives the text in the locale's spelling.
 * @return its length; 0 when the runtime failed or the text did not fit.
 */
static size_t
d_internal_float_text_print(
    int                                       _kind,
    const union dj_internal_float_text_value* _value,
    int                                       _digits,
    char*                                     _out
)
{
    // a long double through the formatter that reads it, the rest as double
    const int written = (_kind == D_INTERNAL_FLOAT_TEXT_LONG_DOUBLE)
                        ? D_INTERNAL_FLOAT_TEXT_SNPRINTF_LONG_DOUBLE(
                              _out,
                              D_FLOAT_TEXT_MAX,
                              "%.*Lg",
                              _digits,
                              _value->r)
                        : snprintf(_out,
                                   D_FLOAT_TEXT_MAX,
                                   "%.*g",
                                   _digits,
                                   (_kind == D_INTERNAL_FLOAT_TEXT_FLOAT)
                                   ? (double)_value->f
                                   : _value->d);

    return ( (written > 0) &&
             ((size_t)written < D_FLOAT_TEXT_MAX) ) ? (size_t)written : 0u;
}

/**
 * @brief Rewrites printed text into C's spelling.
 *
 * @param[in,out] _text    the text, terminated.
 * @param[in]     _length  its length.
 * @return the length afterwards: the locale's point made '.', and an
 *         exponent's leading zeros dropped while more than two digits stay.
 */
static size_t
d_internal_float_text_normalize(
    char*  _text,
    size_t _length
)
{
    char         point[D_FLOAT_TEXT_POINT_MAX];  // filled before it is read
    const size_t point_length = d_float_text_point(point);
    char* const  found        = strstr(_text,
                                       point);

    // the locale's point, where it is not '.', becomes '.'
    if ( (found != NULL) &&
         ( (point_length != 1u) ||
           (point[0] != '.') ) )
    {
        found[0] = '.';
        memmove(found + 1,
                found + point_length,
                strlen(found + point_length) + 1u);
        _length -= (point_length - 1u);
    }

    char* const mark = strchr(_text,
                              'e');

    // an exponent written with its sign may have zeros to drop
    if ( (mark != NULL) &&
         ( (mark[1] == '+') ||
           (mark[1] == '-') ) )
    {
        char* const digits = mark + 2;

        // the old Microsoft runtime's 1e+006 becomes 1e+06
        while ( (digits[0] == '0') &&
                (strlen(digits) > 2u) )
        {
            memmove(digits,
                    digits + 1,
                    strlen(digits));
            _length--;
        }
    }

    return _length;
}

/**
 * @brief Reads the decimal exponent printf wrote after `e`.
 *
 * @param[in] _text  the text, terminated.
 * @return the exponent; 0 for text in fixed notation.
 */
static int
d_internal_float_text_exponent(
    const char* _text
)
{
    const char* const mark = strchr(_text,
                                    'e');

    // fixed notation has no exponent
    if (!mark)
    {
        return 0;
    }

    const bool  negative = (mark[1] == '-');
    const char* digit    = mark + ( ( (mark[1] == '-') ||
                                      (mark[1] == '+') ) ? 2 : 1 );
    int         exponent = 0;

    // the exponent's digits, which are few
    while ( (*digit >= '0') &&
            (*digit <= '9') )
    {
        exponent = (exponent * 10) + (*digit - '0');
        digit++;
    }

    return (negative) ? -exponent : exponent;
}

/**
 * @brief Counts the significant digits printf wrote before any exponent.
 *
 * @param[in] _text  the text, terminated.
 * @return the digits of its mantissa, leading zeros left out.
 */
static int
d_internal_float_text_significant(
    const char* _text
)
{
    int  count   = 0;
    bool leading = true;

    // each digit before the exponent, leading zeros passed over
    for (const char* at = _text;
         ( (*at != '\0') &&
           (*at != 'e') );
         ++at)
    {
        // a sign or a point is no digit
        if ( (*at < '0') ||
             (*at > '9') )
        {
            continue;
        }

        leading = ( (leading) &&
                    (*at == '0') );
        count  += (leading) ? 0 : 1;
    }

    return count;
}

/**
 * @brief Writes a value of a type in C's spelling.
 *
 * @param[in]  _kind       the type.
 * @param[in]  _value      the value.
 * @param[in]  _precision  0 for the shortest text that reads back; else the
 *                         significant digits.
 * @param[out] _out        receives the text.
 * @return its length; 0 when the runtime could not write it.
 */
static size_t
d_internal_float_text_write(
    int                                       _kind,
    const union dj_internal_float_text_value* _value,
    int                                       _precision,
    char*                                     _out
)
{
    const size_t special = d_internal_float_text_special(_kind,
                                                         _value,
                                                         _out);

    // NaN and the infinities have their own spelling
    if (special > 0u)
    {
        return special;
    }

    const int last   = (_precision > 0)
                       ? _precision
                       : d_internal_float_text_digits(_kind);
    size_t    length = 0u;

    // the fewest digits that read back, or the precision asked for
    for (int digits = (_precision > 0)
                      ? _precision
                      : d_internal_float_text_least(_kind,
                                                    _value);
         digits <= last;
         ++digits)
    {
        union dj_internal_float_text_value back;  // filled before it is read
        char*                              end   = NULL;
        const int                          saved = errno;

        length = d_internal_float_text_print(_kind,
                                             _value,
                                             digits,
                                             _out);

        // a print that failed ends the search
        if (length == 0u)
        {
            return 0u;
        }

        d_internal_float_text_strto(_kind,
                                    _out,
                                    &end,
                                    &back);
        errno = saved;

        // read back as the value, in the same locale it was printed in
        if ( (_precision > 0)          ||
             ( (*end == '\0') &&
               (d_internal_float_text_same(_kind,
                                           &back,
                                           _value)) ) )
        {
            break;
        }
    }

    const int exponent = d_internal_float_text_exponent(_out);
    const int digits   = d_internal_float_text_significant(_out);

    // a number within the type's digits reads better fixed: 100, not 1e+02
    if ( (_precision == 0)     &&
         (exponent >= digits)  &&
         (exponent < last) )
    {
        const size_t fixed = d_internal_float_text_print(_kind,
                                                         _value,
                                                         exponent + 1,
                                                         _out);

        // the fixed form failed where the scientific did not: keep neither
        if (fixed == 0u)
        {
            return 0u;
        }

        length = fixed;
    }

    return d_internal_float_text_normalize(_out,
                                           length);
}

/**
 * @brief Drops the decimals' trailing zeros, and the sign of a zero.
 *
 * @param[in,out] _text    the text in C's spelling, fixed notation,
 *                         terminated.
 * @param[in]     _length  its length.
 * @return the length afterwards.
 */
static size_t
d_internal_float_text_trim(
    char*  _text,
    size_t _length
)
{
    // zeros after the point, and the point when nothing is left after it
    if (memchr(_text,
               '.',
               _length) != NULL)
    {
        while (_text[_length - 1u] == '0')
        {
            _length--;
        }

        _length -= (_text[_length - 1u] == '.') ? 1u : 0u;
    }

    // a value that rounds to nothing has no sign to keep
    if ( (_length == 2u)    &&
         (_text[0] == '-')  &&
         (_text[1] == '0') )
    {
        _text[0] = '0';
        _length  = 1u;
    }

    _text[_length] = '\0';

    return _length;
}

/**
 * @brief Writes a value in fixed notation through an integer.
 *
 * @param[in]  _value   the value.
 * @param[in]  _places  the decimals, 0 or more.
 * @param[out] _out     receives the text; room for 32 bytes.
 * @return its length; 0, nothing written, where the integer could not hold the
 *         scaled value, or could round it to the wrong side of a tie.
 */
static size_t
d_internal_float_text_scaled(
    double _value,
    int    _places,
    char*  _out
)
{
    static const double tens[7] =
        { 1.0, 10.0, 100.0, 1000.0, 10000.0, 100000.0, 1000000.0 };

    // under 1e15 scaled, a double still holds the tie to a part in eight
    if ( (_places > 6) ||
         (!(fabs(_value) < 1e9)) )
    {
        return 0u;
    }

    const double scaled = fabs(_value) * tens[_places];
    const double whole  = floor(scaled);
    const double part   = scaled - whole;

    // the product is within half a unit in its last place of the exact one:
    // nearer to a tie than that, the exact decimal decides, as printf has it
    if (fabs(part - 0.5) <= (4.0 * DBL_EPSILON * (scaled + 1.0)))
    {
        return 0u;
    }

    int64_t digits = (int64_t)whole + ((part > 0.5) ? 1 : 0);
    char    text[32];  // filled before it is read, the last digit first
    int     count  = 0;
    size_t  length = 0u;

    // at least one digit before the point
    while ( (digits > 0) ||
            (count <= _places) )
    {
        text[count++] = (char)('0' + (int)(digits % 10));
        digits       /= 10;
    }

    if (signbit(_value))
    {
        _out[length++] = '-';
    }

    // back in order, the point before the last _places
    while (count > 0)
    {
        if (count == _places)
        {
            _out[length++] = '.';
        }

        _out[length++] = text[--count];
    }

    _out[length] = '\0';

    return length;
}


//==============================================================================
// 2.  THE DECIMAL POINT
//==============================================================================

/*
d_float_text_point
  printf is asked to write 0.5, and whatever stands between the 0 and the 5
is the point; any other shape, or a point too long to keep, is '.'.
*/
size_t
d_float_text_point(
    char _out[D_FLOAT_TEXT_POINT_MAX]
)
{
    char      probe[2u * D_FLOAT_TEXT_POINT_MAX];  // filled before it is read
    const int written = snprintf(probe,
                                 sizeof(probe),
                                 "%.1f",
                                 0.5);

    // "0", the point, "5": any other shape keeps C's point
    if ( (written < 3)                               ||
         ((size_t)written > D_FLOAT_TEXT_POINT_MAX)  ||
         (probe[0] != '0')                           ||
         (probe[written - 1] != '5') )
    {
        _out[0] = '.';
        _out[1] = '\0';

        return 1u;
    }

    const size_t length = (size_t)written - 2u;

    memcpy(_out,
           probe + 1,
           length);
    _out[length] = '\0';

    return length;
}


//==============================================================================
// 3.  READING
//==============================================================================

/*
d_float_text_read_float
  The shared reader, through strtof.
*/
int
d_float_text_read_float(
    const char* _text,
    size_t      _length,
    float*      _out
)
{
    union dj_internal_float_text_value value;  // filled before it is read
    const int                          status =
        d_internal_float_text_read(D_INTERNAL_FLOAT_TEXT_FLOAT,
                                   _text,
                                   _length,
                                   &value);

    // a number, in range or not, is given
    if (status != D_FLOAT_TEXT_INVALID)
    {
        *_out = value.f;
    }

    return status;
}

/*
d_float_text_read_double
  The shared reader, through strtod.
*/
int
d_float_text_read_double(
    const char* _text,
    size_t      _length,
    double*     _out
)
{
    union dj_internal_float_text_value value;  // filled before it is read
    const int                          status =
        d_internal_float_text_read(D_INTERNAL_FLOAT_TEXT_DOUBLE,
                                   _text,
                                   _length,
                                   &value);

    // a number, in range or not, is given
    if (status != D_FLOAT_TEXT_INVALID)
    {
        *_out = value.d;
    }

    return status;
}

/*
d_float_text_read_long_double
  The shared reader, through strtold.
*/
int
d_float_text_read_long_double(
    const char*  _text,
    size_t       _length,
    long double* _out
)
{
    union dj_internal_float_text_value value;  // filled before it is read
    const int                          status =
        d_internal_float_text_read(D_INTERNAL_FLOAT_TEXT_LONG_DOUBLE,
                                   _text,
                                   _length,
                                   &value);

    // a number, in range or not, is given
    if (status != D_FLOAT_TEXT_INVALID)
    {
        *_out = value.r;
    }

    return status;
}


//==============================================================================
// 4.  WRITING
//==============================================================================

/*
d_float_text_write_float
  The shared writer, the value promoted to double for printf as printf would
promote it, and read back through strtof.
*/
size_t
d_float_text_write_float(
    float _value,
    int   _precision,
    char  _out[D_FLOAT_TEXT_MAX]
)
{
    union dj_internal_float_text_value value;  // filled before it is read

    value.f = _value;

    return d_internal_float_text_write(D_INTERNAL_FLOAT_TEXT_FLOAT,
                                       &value,
                                       _precision,
                                       _out);
}

/*
d_float_text_write_double
  The shared writer.
*/
size_t
d_float_text_write_double(
    double _value,
    int    _precision,
    char   _out[D_FLOAT_TEXT_MAX]
)
{
    union dj_internal_float_text_value value;  // filled before it is read

    value.d = _value;

    return d_internal_float_text_write(D_INTERNAL_FLOAT_TEXT_DOUBLE,
                                       &value,
                                       _precision,
                                       _out);
}

/*
d_float_text_write_long_double
  The shared writer, through the formatter that reads a long double.
*/
size_t
d_float_text_write_long_double(
    long double _value,
    int         _precision,
    char        _out[D_FLOAT_TEXT_MAX]
)
{
    union dj_internal_float_text_value value;  // filled before it is read

    value.r = _value;

    return d_internal_float_text_write(D_INTERNAL_FLOAT_TEXT_LONG_DOUBLE,
                                       &value,
                                       _precision,
                                       _out);
}

/*
d_float_text_write_fixed_double
  Through an integer where one is enough, else through printf, whose text is
put into C's spelling; then trimmed when asked, and copied out if it fits.
*/
size_t
d_float_text_write_fixed_double(
    double _value,
    int    _places,
    bool   _trim,
    char*  _out,
    size_t _capacity
)
{
    // filled before it is read; a locale's long point is still to be cut
    char text[D_FLOAT_TEXT_FIXED_MAX + D_FLOAT_TEXT_POINT_MAX];

    union dj_internal_float_text_value value;  // filled before it is read

    value.d = _value;

    const int places = (_places < 0)
                       ? 0
                       : (_places > D_FLOAT_TEXT_PLACES_MAX)
                         ? D_FLOAT_TEXT_PLACES_MAX
                         : _places;
    size_t    length = d_internal_float_text_special(
                           D_INTERNAL_FLOAT_TEXT_DOUBLE,
                           &value,
                           text);
    const bool finite = (length == 0u);

    // a number: the short way, or printf's
    if (finite)
    {
        length = d_internal_float_text_scaled(_value,
                                              places,
                                              text);
    }

    if (length == 0u)
    {
        const int written = snprintf(text,
                                     sizeof(text),
                                     "%.*f",
                                     places,
                                     _value);

        // the runtime failed, or wrote more than any double has
        if ( (written <= 0) ||
             ((size_t)written >= sizeof(text)) )
        {
            return 0u;
        }

        length = d_internal_float_text_normalize(text,
                                                 (size_t)written);
    }

    if ( (_trim) &&
         (finite) )
    {
        length = d_internal_float_text_trim(text,
                                            length);
    }

    // no room for it and its terminator
    if (length >= _capacity)
    {
        return 0u;
    }

    memcpy(_out,
           text,
           length + 1u);

    return length;
}
