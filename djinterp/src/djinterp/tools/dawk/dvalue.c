/*******************************************************************************
* djinterp [tools]                                                      dvalue.c
*
*   Definitions for the non-inline declarations in dvalue.h.
*     One scanner serves both numeric questions. d_awk_looks_numeric asks
* whether it consumed the whole string, which decides STRNUM; d_awk_text_to_
* number takes whatever prefix it consumed, which is what awk's arithmetic
* does with "3abc". Writing it by hand rather than leaning on strtod is
* deliberate: strtod accepts hexadecimal, infinity and NaN spellings, none of
* which POSIX awk treats as numeric.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/tools/dawk/dvalue.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.09.19
*                                                            revised: 2026.12.25
*******************************************************************************/
#include "../../../../inc/djinterp/tools/dawk/dvalue.h"  // corresponding header
// std
#include <math.h>    // isnan, isinf, ceil, floor
#include <stdio.h>   // snprintf
#include <stdlib.h>  // malloc, realloc, free, strtod
#include <string.h>  // memchr, memcmp, memcpy, memset, strchr, strlen, strspn
// djinterp
#include "../../../../inc/djinterp/c/util/dhash.h"  // d_hash_fnv1a64_bytes


//==============================================================================
// 1.  INTERNAL TYPES
//==============================================================================

// 1.1    Scalars
//------------------------------------------------------------------------------
// 1.1.1
// dj_awk_value
//   struct: one cell.  `tag` decides comparison; `has_text` and `has_number`
//   are cache validity flags and say nothing about the tag, so a NUMBER may
//   carry a cached rendering and a STRING a cached numeric value.
struct dj_awk_value
{
    enum dj_awk_value_tag tag;
    double                number;
    char*                 text;
    size_t                length;
    size_t                capacity;
    bool                  has_number;
    bool                  has_text;
    void*                 object;
    dj_awk_fn_extern_text resolve;
    void*                 user;
    struct dj_awk_array*  array;
};

// 1.2    Arrays
//------------------------------------------------------------------------------
// 1.2.1
// dj_internal_entry
//   struct: one array element.  A deleted entry keeps its slot with a NULL
//   key, so an index handed out as an iteration cursor stays valid.
struct dj_internal_entry
{
    char*                key;
    size_t               length;
    size_t               hash;
    size_t               next;
    struct dj_awk_value* value;
};

// 1.2.2
// dj_awk_array
//   struct: chained hash over an insertion-ordered entry vector.  Iteration
//   walks the vector, so a cursor is an index and deletion during a walk is
//   safe.
struct dj_awk_array
{
    struct dj_internal_entry* entries;
    size_t                    entry_count;
    size_t                    entry_capacity;
    size_t*                   buckets;
    size_t                    bucket_count;
    size_t                    live;
};

// 1.2.3
// D_INTERNAL_NONE
//   constant: sentinel for an absent bucket head or chain link.
#define D_INTERNAL_NONE ((size_t)-1)


//==============================================================================
// 2.  NUMERIC SCANNING
//==============================================================================

/**
 * @brief Whether a byte may stand before a number, or after one, and leave
 *        its text a number: any space of C's, as atof passes over, which
 *        POSIX has awk convert by. With RS a `;`, a record's first field may
 *        begin with the line's end that the last record had after it.
 *
 * @param[in] _byte  the byte.
 * @return true if it may; false otherwise.
 */
static
bool
d_internal_is_space(
    char _byte
)
{
    return ( (_byte == ' ') ||
             ( (_byte >= '\t') &&
               (_byte <= '\r') ) );
}

/**
 * @brief Consumes the longest prefix of a byte string having awk's numeric
 *        shape.
 *
 * @note The accepted shape is optional spaces, an optional sign, then either
 *       digits with an optional fraction or a fraction alone, then an optional
 *       exponent. Hexadecimal, `inf` and `nan` are rejected on purpose: strtod
 *       accepts all three and POSIX awk treats none of them as numeric.
 *
 * @param[in]  _text          the bytes to scan.
 * @param[in]  _length        the number of bytes available.
 * @param[out] _out_number    receives the value; zero when nothing was
 *                            consumed.
 * @param[out] _out_consumed  receives the number of bytes consumed, spaces
 *                            included.
 * @return true if a number was consumed; false otherwise.
 *
 * Long as a number's spaces, sign, integer part, fraction and exponent are each
 * scanned in turn.
 */
static
bool
d_internal_scan(
    const char* _text,
    size_t      _length,
    double*     _out_number,
    size_t*     _out_consumed
)
{
    *_out_number   = 0.0;
    *_out_consumed = 0;

    // parameter validation first
    if ( (!_text)       ||
         (_length == 0) )
    {
        return false;
    }

    size_t at = 0;

    // leading spaces belong to the prefix but do not make it numeric
    while ( (at < _length) &&
            (d_internal_is_space(_text[at])) )
    {
        at++;
    }

    const size_t body = at;

    // an optional sign precedes the digits
    if ( (at < _length)         &&
         ( (_text[at] == '+') ||
           (_text[at] == '-') ) )
    {
        at++;
    }

    size_t digits = 0;

    // the integer part
    while ( (at < _length)      &&
            (_text[at] >= '0')  &&
            (_text[at] <= '9') )
    {
        at++;
        digits++;
    }

    // an optional fraction, which may carry the only digits present
    if ( (at < _length)     &&
         (_text[at] == '.') )
    {
        at++;

        while ( (at < _length)      &&
                (_text[at] >= '0')  &&
                (_text[at] <= '9') )
        {
            at++;
            digits++;
        }
    }

    // a mantissa with no digits at all is not a number
    if (digits == 0)
    {
        return false;
    }

    const size_t mantissa = at;

    // an exponent counts only when it carries at least one digit
    if ( (at < _length)         &&
         ( (_text[at] == 'e') ||
           (_text[at] == 'E') ) )
    {
        size_t probe = at + 1u;

        // the exponent may itself be signed
        if ( (probe < _length)         &&
             ( (_text[probe] == '+') ||
               (_text[probe] == '-') ) )
        {
            probe++;
        }

        size_t exponent = 0;

        while ( (probe < _length)      &&
                (_text[probe] >= '0')  &&
                (_text[probe] <= '9') )
        {
            probe++;
            exponent++;
        }

        // an `e` with no digits after it is not part of the number
        if (exponent > 0)
        {
            at = probe;
        }
        else
        {
            at = mantissa;
        }
    }

    char   buffer[512] = {0};
    size_t span        = at - body;

    // an absurdly long literal is clamped rather than rejected
    if (span >= sizeof(buffer))
    {
        span = sizeof(buffer) - 1u;
    }

    memcpy(buffer,
           &_text[body],
           span);
    buffer[span] = '\0';

    *_out_number   = strtod(buffer,
                            NULL);
    *_out_consumed = at;

    return true;
}

/*
d_awk_looks_numeric
  Reports whether a whole byte string has awk's numeric shape.
*/
bool
d_awk_looks_numeric(
    const char* _text,
    size_t      _length,
    double*     _out_number
)
{
    double number   = 0.0;
    size_t consumed = 0;

    // the shape must be present before the extent can matter
    if (!d_internal_scan(_text,
                         _length,
                         &number,
                         &consumed))
    {
        return false;
    }

    // trailing spaces are permitted, anything else is not
    while ( (consumed < _length) &&
            (d_internal_is_space(_text[consumed])) )
    {
        consumed++;
    }

    // the string is numeric only when the scan reached its end
    if (consumed != _length)
    {
        return false;
    }

    // report the value when the caller asked for it
    if (_out_number)
    {
        *_out_number = number;
    }

    return true;
}

/*
d_awk_text_to_number
  Converts a byte string to a number using its longest numeric prefix.
*/
double
d_awk_text_to_number(
    const char* _text,
    size_t      _length
)
{
    double number   = 0.0;
    size_t consumed = 0;

    (void)d_internal_scan(_text,
                          _length,
                          &number,
                          &consumed);

    return number;
}

// dj_internal_format_use
//   enum: what a number's format, CONVFMT or OFMT, can be given: DOUBLE, a
// double, by its one conversion or none; WHOLE, a whole number, by its one %d
// or %i; OTHER, nothing C's printf defines.
enum dj_internal_format_use
{
    D_INTERNAL_FORMAT_DOUBLE = 0,
    D_INTERNAL_FORMAT_WHOLE  = 1,
    D_INTERNAL_FORMAT_OTHER  = 2
};

/**
 * @brief Reads what a number's format can be given.
 *
 * @param[in]  _format    the format.
 * @param[out] _whole     receives, for D_INTERNAL_FORMAT_WHOLE, the format
 *                        with .0f for its d or i, which renders a whole
 *                        double as they would.
 * @param[in]  _capacity  the size of `_whole`.
 * @return enum dj_internal_format_use; D_INTERNAL_FORMAT_OTHER too for a %d
 *         with a precision or a `#`, or in a format `_whole` cannot hold.
 */
static
enum dj_internal_format_use
d_internal_format_use(
    const char* _format,
    char*       _whole,
    size_t      _capacity
)
{
    const size_t                length = strlen(_format);
    enum dj_internal_format_use use    = D_INTERNAL_FORMAT_DOUBLE;
    size_t                      at     = 0;
    bool                        found  = false;

    while (at < length)
    {
        const size_t start = at;

        // only a `%` is more than itself, and `%%` is one too
        if ( (_format[at] != '%') ||
             (_format[at + 1u] == '%') )
        {
            at += (_format[at] == '%') ? 2u : 1u;

            continue;
        }

        // the flags, the width, the precision, then the letter
        at += 1u;
        at += strspn(&_format[at],
                     "-+ #0");
        at += strspn(&_format[at],
                     "0123456789");

        const bool plain = ( (_format[at] != '.') &&
                             (memchr(&_format[start],
                                     '#',
                                     at - start) == NULL) );

        if (_format[at] == '.')
        {
            at += 1u;
            at += strspn(&_format[at],
                         "0123456789");
        }

        // there is one number to give, and a conversion has its letter
        if ( (found) ||
             (_format[at] == '\0') )
        {
            return D_INTERNAL_FORMAT_OTHER;
        }

        found = true;

        // %d and %i, which a whole double can stand in for
        if ( ( (_format[at] == 'd') ||
               (_format[at] == 'i') )  &&
             (plain)                   &&
             ((length + 3u) <= _capacity) )
        {
            memcpy(_whole,
                   _format,
                   at);
            memcpy(&_whole[at],
                   ".0f",
                   3u);
            memcpy(&_whole[at + 3u],
                   &_format[at + 1u],
                   length - at);
            use = D_INTERNAL_FORMAT_WHOLE;
        }
        else if (strchr("aAeEfFgG",
                        _format[at]) == NULL)
        {
            return D_INTERNAL_FORMAT_OTHER;
        }

        at += 1u;
    }

    return use;
}

/*
d_awk_number_to_text
  Renders a number into a caller-supplied buffer.
NOTE:
  POSIX requires an integral value to convert as an integer whatever CONVFMT
  says, so the format applies only to values with a fractional part.
  A format that is not for one double is not given one: POSIX leaves it
unspecified, but C's printf would read the number as an address for "%s", and
write to one for "%n". %d and %i take the number's whole part, as in gawk and
mawk; for any other the default format stands in.
*/
size_t
d_awk_number_to_text(
    double      _number,
    const char* _format,
    char*       _buffer,
    size_t      _capacity
)
{
    // parameter validation first
    if ( (!_buffer)       ||
         (_capacity == 0) )
    {
        return 0;
    }

    int         written   = 0;
    char        whole[64] = {0};
    double      number    = _number;
    const char* format    = (_format) ? _format : D_AWK_CONVFMT_DEFAULT;

    // the exceptional values have fixed spellings rather than a format
    if (isnan(_number))
    {
        written = snprintf(_buffer,
                           _capacity,
                           "nan");
    }
    else if (isinf(_number))
    {
        written = snprintf(_buffer,
                           _capacity,
                           (_number < 0.0) ? "-inf" : "inf");
    }
    else if ( (_number == floor(_number))          &&
              (_number >= -9223372036854775808.0)  &&
              (_number <   9223372036854775808.0) )
    {
        // POSIX renders an integral value as if by %d, and that holds past
        // 2^53 where a double can no longer represent every integer: 1e17 is
        // still integral and prints in full.  The bounds are long long's own,
        // powers of two that a double holds exactly: from -2^63 to below 2^63
        // converts, and 2^63 itself does not.
        written = snprintf(_buffer,
                           _capacity,
                           "%lld",
                           (long long)_number);
    }
    else if ( (_number == floor(_number))         &&
              (_number >= 9223372036854775808.0)  &&
              (_number < 18446744073709551616.0) )
    {
        // from 2^63 to below 2^64 an unsigned long long holds it, and it
        // prints in full too
        written = snprintf(_buffer,
                           _capacity,
                           "%llu",
                           (unsigned long long)_number);
    }
    else
    {
        switch (d_internal_format_use(format,
                                      whole,
                                      sizeof(whole)))
        {
            // adding 0 makes the whole part of -0.5 a 0 with no sign
            case D_INTERNAL_FORMAT_WHOLE:
                format = whole;
                number = ( (_number < 0.0) ? ceil(_number)
                                           : floor(_number) ) + 0.0;
                break;

            case D_INTERNAL_FORMAT_OTHER:
                format = D_AWK_CONVFMT_DEFAULT;
                break;

            default:
                break;
        }

        written = snprintf(_buffer,
                           _capacity,
                           format,
                           number);
    }

    // a truncated or failed rendering reports what actually fits
    if (written < 0)
    {
        _buffer[0] = '\0';

        return 0;
    }

    return ((size_t)written < _capacity) ? (size_t)written : (_capacity - 1u);
}


//==============================================================================
// 3.  SCALARS
//==============================================================================

/**
 * @brief Replaces a value's cached text, growing the buffer when needed.
 *
 * @param[in,out] _value   the value to modify.
 * @param[in]     _text    the bytes to store.
 * @param[in]     _length  the number of bytes.
 * @return true if the text was stored; false if the buffer could not be grown.
 */
static
bool
d_internal_store_text(
    struct dj_awk_value* _value,
    const char*          _text,
    size_t               _length
)
{
    // grow the buffer when the text and its terminator do not fit
    if (_value->capacity < (_length + 1u))
    {
        char* grown = realloc(_value->text,
                              _length + 1u);

        // report the failure rather than truncating
        if (!grown)
        {
            return false;
        }

        _value->text     = grown;
        _value->capacity = _length + 1u;
    }

    // a zero-length assignment still needs a terminated buffer
    if (_length > 0)
    {
        memcpy(_value->text,
               _text,
               _length);
    }

    _value->text[_length] = '\0';
    _value->length        = _length;
    _value->has_text      = true;

    return true;
}

/*
d_awk_value_new
  Allocates an uninitialised value.
*/
struct dj_awk_value*
d_awk_value_new(void)
{
    return calloc(1,
                  sizeof(struct dj_awk_value));
}

/*
d_awk_value_free
  Releases a value and its cached text.
NOTE:
  An array reached through a value is not released here, since assigning an
  array to a value does not transfer ownership of it.
*/
void
d_awk_value_free(
    struct dj_awk_value* _value
)
{
    if (_value)
    {
        free(_value->text);
        free(_value);
    }

    return;
}

/*
d_awk_value_set_uninit
  Resets a value to the uninitialised state.
*/
void
d_awk_value_set_uninit(
    struct dj_awk_value* _value
)
{
    if (_value)
    {
        _value->tag        = D_AWK_VAL_UNINIT;
        _value->number     = 0.0;
        _value->length     = 0;
        _value->has_number = false;
        _value->has_text   = false;
        _value->object     = NULL;
        _value->resolve    = NULL;
        _value->array      = NULL;
    }

    return;
}

/*
d_awk_value_set_number
  Assigns a numeric value.
*/
void
d_awk_value_set_number(
    struct dj_awk_value* _value,
    double               _number
)
{
    if (_value)
    {
        d_awk_value_set_uninit(_value);
        _value->tag        = D_AWK_VAL_NUMBER;
        _value->number     = _number;
        _value->has_number = true;
    }

    return;
}

/*
d_awk_value_set_string
  Assigns text that is never treated as numeric.
*/
bool
d_awk_value_set_string(
    struct dj_awk_value* _value,
    const char*          _text,
    size_t               _length
)
{
    // parameter validation first
    if ( (!_value)         ||
         ( (!_text)      &&
           (_length > 0) ) )
    {
        return false;
    }

    d_awk_value_set_uninit(_value);

    // report a failure to hold the text rather than leaving a partial value
    if (!d_internal_store_text(_value,
                               _text,
                               _length))
    {
        return false;
    }

    _value->tag = D_AWK_VAL_STRING;

    return true;
}

/*
d_awk_value_set_input
  Assigns input-derived text, applying the numeric string test.
CAUTION:
  Use this only for text that came from outside the program: a field, a
  getline result, an ARGV or ENVIRON element, a split() result, FILENAME.  A
  string constant assigned through here would compare numerically, which is
  precisely the bug this pair of entry points exists to prevent.
*/
bool
d_awk_value_set_input(
    struct dj_awk_value* _value,
    const char*          _text,
    size_t               _length
)
{
    // the text is stored first, whatever the test then decides
    if (!d_awk_value_set_string(_value,
                                _text,
                                _length))
    {
        return false;
    }

    double number = 0.0;

    // text shaped like a number compares as one
    if (d_awk_looks_numeric(_text,
                            _length,
                            &number))
    {
        _value->tag        = D_AWK_VAL_STRNUM;
        _value->number     = number;
        _value->has_number = true;
    }

    return true;
}

/*
d_awk_value_set_extern
  Assigns an opaque host object together with the callback yielding its text.
*/
void
d_awk_value_set_extern(
    struct dj_awk_value*  _value,
    void*                 _object,
    dj_awk_fn_extern_text _text,
    void*                 _user
)
{
    if (_value)
    {
        d_awk_value_set_uninit(_value);
        _value->tag     = D_AWK_VAL_EXTERN;
        _value->object  = _object;
        _value->resolve = _text;
        _value->user    = _user;
    }

    return;
}

/*
d_awk_value_set_array
  Makes a value refer to an array.
*/
bool
d_awk_value_set_array(
    struct dj_awk_value* _value,
    struct dj_awk_array* _array
)
{
    // parameter validation first
    if ( (!_value) ||
         (!_array) )
    {
        return false;
    }

    d_awk_value_set_uninit(_value);
    _value->tag   = D_AWK_VAL_ARRAY;
    _value->array = _array;

    return true;
}

/*
d_awk_value_copy
  Copies one value onto another.
NOTE:
  An extern value is copied by reference, since the host owns the object.
*/
bool
d_awk_value_copy(
    struct dj_awk_value*       _target,
    const struct dj_awk_value* _source
)
{
    // parameter validation first
    if ( (!_target) ||
         (!_source) )
    {
        return false;
    }

    // a self-copy would free the buffer it is about to read
    if (_target == _source)
    {
        return true;
    }

    const enum dj_awk_value_tag tag = _source->tag;

    d_awk_value_set_uninit(_target);

    // the cached text travels with the value when there is one
    if (_source->has_text)
    {
        // report a failure to hold the text rather than leaving a partial copy
        if (!d_internal_store_text(_target,
                                   _source->text,
                                   _source->length))
        {
            return false;
        }
    }

    _target->tag        = tag;
    _target->number     = _source->number;
    _target->has_number = _source->has_number;
    _target->object     = _source->object;
    _target->resolve    = _source->resolve;
    _target->user       = _source->user;
    _target->array      = _source->array;

    return true;
}

/*
d_awk_value_tag_of
  Returns the tag of a value.
*/
enum dj_awk_value_tag
d_awk_value_tag_of(
    const struct dj_awk_value* _value
)
{
    return _value ? _value->tag : D_AWK_VAL_UNINIT;
}

/*
d_awk_value_array_of
  Returns the array a value refers to.
*/
struct dj_awk_array*
d_awk_value_array_of(
    const struct dj_awk_value* _value
)
{
    // parameter validation first
    if ( (!_value)                        ||
         (_value->tag != D_AWK_VAL_ARRAY) )
    {
        return NULL;
    }

    return _value->array;
}

/**
 * @brief Resolves an extern value to the tag it behaves as.
 *
 * @note An extern value is treated as though it came from input, so a node
 *       whose text is "10" compares numerically against 10.  That is what makes
 *       a tree walk behave like a flat record walk for the same expression.
 *
 * @param[in] _value  the value to resolve.
 * @return The tag governing conversion and comparison.
 */
static
enum dj_awk_value_tag
d_internal_effective_tag(
    struct dj_awk_value* _value
)
{
    // only an extern value needs resolving
    if (_value->tag != D_AWK_VAL_EXTERN)
    {
        return _value->tag;
    }

    size_t      length = 0;
    const char* text   = _value->resolve
                       ? _value->resolve(_value->object,
                                         _value->user,
                                         &length)
                       : NULL;

    // an unresolvable extern behaves as the empty string
    if (!text)
    {
        return D_AWK_VAL_STRING;
    }

    return d_awk_looks_numeric(text,
                               length,
                               NULL)
         ? D_AWK_VAL_STRNUM
         : D_AWK_VAL_STRING;
}

/**
 * @brief Renders a number value's text and stores it on the value.
 *
 * @note The rendering is tried in a buffer on the stack and, whenever it fills
 *       the buffer and so may have been cut short, again in one twice the size:
 *       a fixed 64 bytes cut OFMT = "%.1000f" off at 63 characters.
 *
 * @param[in,out] _value   the number value.
 * @param[in]     _format  the format for a non-integral number; NULL selects
 *                         CONVFMT.
 * @return true if the text was stored; false if memory ran out.
 */
static
bool
d_internal_render_number(
    struct dj_awk_value* _value,
    const char*          _format
)
{
    char   local[64] = {0};
    char*  buffer    = local;
    size_t capacity  = sizeof(local);
    size_t written   = d_awk_number_to_text(_value->number,
                                            _format,
                                            buffer,
                                            capacity);

    // a rendering that filled its buffer is made again in more room
    while ((written + 1u) >= capacity)
    {
        char* const larger = (buffer == local)
                           ? malloc(capacity * 2u)
                           : realloc(buffer,
                                     capacity * 2u);

        // report the failure rather than keeping a cut-short rendering
        if (!larger)
        {
            if (buffer != local)
            {
                free(buffer);
            }

            return false;
        }

        buffer    = larger;
        capacity *= 2u;
        written   = d_awk_number_to_text(_value->number,
                                         _format,
                                         buffer,
                                         capacity);
    }

    const bool stored = d_internal_store_text(_value,
                                              buffer,
                                              written);

    // a buffer taken from the heap is released once its text is stored
    if (buffer != local)
    {
        free(buffer);
    }

    return stored;
}

/*
d_awk_value_text
  Returns the text of a value, rendering and caching it when necessary.
CAUTION:
  The returned buffer belongs to the value and is invalidated by the next
  assignment to it.
*/
const char*
d_awk_value_text(
    struct dj_awk_value* _value,
    const char*          _format,
    size_t*              _out_length
)
{
    static const char empty[] = "";

    // parameter validation first
    if (!_value)
    {
        // report the empty length when the caller asked for it
        if (_out_length)
        {
            *_out_length = 0;
        }

        return empty;
    }

    // an extern value defers to its host for text
    if (_value->tag == D_AWK_VAL_EXTERN)
    {
        size_t      length = 0;
        const char* text   = _value->resolve
                           ? _value->resolve(_value->object,
                                             _value->user,
                                             &length)
                           : NULL;

        // report the resolved text when the host supplied any
        if (_out_length)
        {
            *_out_length = text ? length : 0;
        }

        return text ? text : empty;
    }

    // a number is rendered on first use and then cached
    if ( (!_value->has_text)               &&
         (_value->tag == D_AWK_VAL_NUMBER) )
    {
        // report the empty string when the rendering could not be held
        if (!d_internal_render_number(_value,
                                      _format))
        {
            // report the empty length when the caller asked for it
            if (_out_length)
            {
                *_out_length = 0;
            }

            return empty;
        }
    }

    // an uninitialised value is the empty string
    if (!_value->has_text)
    {
        // report the empty length when the caller asked for it
        if (_out_length)
        {
            *_out_length = 0;
        }

        return empty;
    }

    // report the length when the caller asked for it
    if (_out_length)
    {
        *_out_length = _value->length;
    }

    return _value->text;
}

/*
d_awk_value_number
  Returns the numeric value of a value.
*/
double
d_awk_value_number(
    struct dj_awk_value* _value
)
{
    // parameter validation first
    if (!_value)
    {
        return 0.0;
    }

    // a cached number needs no reconversion
    if (_value->has_number)
    {
        return _value->number;
    }

    size_t            length = 0;
    const char* const text   = d_awk_value_text(_value,
                                                NULL,
                                                &length);

    _value->number = d_awk_text_to_number(text,
                                          length);

    // an extern value is not cached, since its text belongs to the host
    if (_value->tag != D_AWK_VAL_EXTERN)
    {
        _value->has_number = true;
    }

    return _value->number;
}

/*
d_awk_value_is_true
  Reports the truth of a value in a boolean context.
NOTE:
  A numeric value is true when non-zero and a textual one when non-empty, so
  the field "0" read from input is false while the string constant "0" is
  true.  The tag decides, exactly as it does for comparison.
*/
bool
d_awk_value_is_true(
    struct dj_awk_value* _value
)
{
    // parameter validation first
    if (!_value)
    {
        return false;
    }

    const enum dj_awk_value_tag tag = d_internal_effective_tag(_value);

    // an uninitialised value is false in both senses
    if (tag == D_AWK_VAL_UNINIT)
    {
        return false;
    }

    // a numeric tag is judged by its value
    if ( (tag == D_AWK_VAL_NUMBER) ||
         (tag == D_AWK_VAL_STRNUM) )
    {
        return (d_awk_value_number(_value) != 0.0);
    }

    // an array in a boolean context is a program error, reported as false
    if (tag == D_AWK_VAL_ARRAY)
    {
        return false;
    }

    size_t length = 0;

    (void)d_awk_value_text(_value,
                           NULL,
                           &length);

    return (length > 0);
}

/*
d_awk_value_compare
  Compares two values under awk's rules.
NOTE:
  The comparison is numeric when both operands are numeric, a numeric string,
  or uninitialised, and textual otherwise.  So a field holding "10" equals the
  number 10, while the string constant "10" does not equal 10.5 - 0.5 by text
  even though it does by value.
*/
int
d_awk_value_compare(
    struct dj_awk_value* _left,
    struct dj_awk_value* _right,
    const char*          _format
)
{
    // parameter validation first
    if ( (!_left)  ||
         (!_right) )
    {
        return (_left == _right) ? 0 : ((_left) ? 1 : -1);
    }

    const enum dj_awk_value_tag left  = d_internal_effective_tag(_left);
    const enum dj_awk_value_tag right = d_internal_effective_tag(_right);

    const bool left_numeric  = ( (left == D_AWK_VAL_NUMBER)  ||
                                 (left == D_AWK_VAL_STRNUM)  ||
                                 (left == D_AWK_VAL_UNINIT) );
    const bool right_numeric = ( (right == D_AWK_VAL_NUMBER)  ||
                                 (right == D_AWK_VAL_STRNUM)  ||
                                 (right == D_AWK_VAL_UNINIT) );

    // both sides numeric means a numeric comparison
    if ( (left_numeric)  &&
         (right_numeric) )
    {
        const double a = d_awk_value_number(_left);
        const double b = d_awk_value_number(_right);

        // an unordered pair compares equal rather than trapping
        if ( (a != a) ||
             (b != b) )
        {
            return 0;
        }

        return (a < b) ? -1 : ((a > b) ? 1 : 0);
    }

    size_t            left_length  = 0;
    size_t            right_length = 0;
    const char* const left_text    = d_awk_value_text(_left,
                                                      _format,
                                                      &left_length);
    const char* const right_text   = d_awk_value_text(_right,
                                                      _format,
                                                      &right_length);

    const size_t shared = (left_length < right_length)
                        ? left_length
                        : right_length;
    const int    order  = (shared > 0)
                        ? memcmp(left_text,
                                 right_text,
                                 shared)
                        : 0;

    // a difference within the shared prefix settles the order
    if (order != 0)
    {
        return (order < 0) ? -1 : 1;
    }

    // otherwise the shorter string orders first
    if (left_length != right_length)
    {
        return (left_length < right_length) ? -1 : 1;
    }

    return 0;
}


//==============================================================================
// 4.  ASSOCIATIVE ARRAYS
//==============================================================================

/**
 * @brief Rebuilds the bucket index at a new size.
 *
 * @param[in,out] _array  the array to rebuild.
 * @param[in]     _count  the new bucket count; must be a power of two.
 * @return true if the index was rebuilt; false otherwise.
 */
static
bool
d_internal_rehash(
    struct dj_awk_array* _array,
    size_t               _count
)
{
    size_t* buckets = malloc(_count * sizeof(*buckets));

    // report the failure rather than leaving a half-built index
    if (!buckets)
    {
        return false;
    }

    // an empty bucket holds the absent sentinel
    for (size_t at = 0; at < _count; ++at)
    {
        buckets[at] = D_INTERNAL_NONE;
    }

    free(_array->buckets);
    _array->buckets      = buckets;
    _array->bucket_count = _count;

    // relink every live entry into its new bucket
    for (size_t at = 0; at < _array->entry_count; ++at)
    {
        struct dj_internal_entry* entry = &_array->entries[at];

        // a deleted entry keeps its slot but leaves the index
        if (!entry->key)
        {
            continue;
        }

        const size_t bucket = entry->hash & (_count - 1u);

        entry->next      = buckets[bucket];
        buckets[bucket]  = at;
    }

    return true;
}

/*
d_awk_array_new
  Allocates an empty array.
*/
struct dj_awk_array*
d_awk_array_new(void)
{
    struct dj_awk_array* array = calloc(1,
                                        sizeof(*array));

    // abandon the allocation when the handle could not be held
    if (!array)
    {
        return NULL;
    }

    // report the failure rather than returning an array with no index
    if (!d_internal_rehash(array,
                           16u))
    {
        free(array);

        return NULL;
    }

    return array;
}

/*
d_awk_array_clear
  Removes every element, keeping the array itself.
*/
void
d_awk_array_clear(
    struct dj_awk_array* _array
)
{
    if (_array)
    {
        // each entry owns its key and its value
        for (size_t at = 0; at < _array->entry_count; ++at)
        {
            free(_array->entries[at].key);
            d_awk_value_free(_array->entries[at].value);
        }

        _array->entry_count = 0;
        _array->live        = 0;

        // an empty bucket holds the absent sentinel
        for (size_t at = 0; at < _array->bucket_count; ++at)
        {
            _array->buckets[at] = D_INTERNAL_NONE;
        }
    }

    return;
}

/*
d_awk_array_free
  Releases an array and everything in it.
*/
void
d_awk_array_free(
    struct dj_awk_array* _array
)
{
    if (_array)
    {
        d_awk_array_clear(_array);
        free(_array->entries);
        free(_array->buckets);
        free(_array);
    }

    return;
}

/*
d_awk_array_count
  Returns the number of live elements.
*/
size_t
d_awk_array_count(
    const struct dj_awk_array* _array
)
{
    return _array ? _array->live : 0;
}

/*
d_awk_array_find
  Locates an element without creating it.
CAUTION:
  This is the `in` operator.  Referencing a subscript in any other context
  creates the element, which is what d_awk_array_lookup does; using the wrong
  one silently changes what a program observes.
*/
struct dj_awk_value*
d_awk_array_find(
    const struct dj_awk_array* _array,
    const char*                _key,
    size_t                     _length
)
{
    // parameter validation first
    if ( (!_array)         ||
         ( (!_key)       &&
           (_length > 0) ) )
    {
        return NULL;
    }

    const size_t hash   = (size_t)d_hash_fnv1a64_bytes(D_HASH_FNV1A64_BASIS,
                                                       _key,
                                                       _length);
    size_t       cursor = _array->buckets[hash & (_array->bucket_count - 1u)];

    // walk the chain until the key is found or it ends
    while (cursor != D_INTERNAL_NONE)
    {
        const struct dj_internal_entry* entry = &_array->entries[cursor];

        if ( (entry->key)                &&
             (entry->hash == hash)       &&
             (entry->length == _length)  &&
             ((_length == 0) ||
              (memcmp(entry->key,
                      _key,
                      _length) == 0)) )
        {
            return entry->value;
        }

        cursor = entry->next;
    }

    return NULL;
}

/*
d_awk_array_lookup
  Locates an element, creating it uninitialised when absent.
*/
struct dj_awk_value*
d_awk_array_lookup(
    struct dj_awk_array* _array,
    const char*          _key,
    size_t               _length
)
{
    struct dj_awk_value* existing = d_awk_array_find(_array,
                                                     _key,
                                                     _length);

    // an existing element is returned as it stands
    if (existing)
    {
        return existing;
    }

    // parameter validation first
    if ( (!_array)         ||
         ( (!_key)       &&
           (_length > 0) ) )
    {
        return NULL;
    }

    // grow the entry vector when it is full
    if (_array->entry_count == _array->entry_capacity)
    {
        const size_t capacity = (_array->entry_capacity == 0)
                              ? 8u
                              : (_array->entry_capacity * 2u);

        struct dj_internal_entry* grown = realloc(_array->entries,
                                                  capacity * sizeof(*grown));

        // report the failure rather than creating a partial element
        if (!grown)
        {
            return NULL;
        }

        _array->entries        = grown;
        _array->entry_capacity = capacity;
    }

    char* key = malloc(_length + 1u);

    // report the failure rather than creating a keyless element
    if (!key)
    {
        return NULL;
    }

    // a zero-length key still needs a terminated buffer
    if (_length > 0)
    {
        memcpy(key,
               _key,
               _length);
    }

    key[_length] = '\0';

    struct dj_awk_value* value = d_awk_value_new();

    // report the failure rather than creating a valueless element
    if (!value)
    {
        free(key);

        return NULL;
    }

    const size_t hash   = (size_t)d_hash_fnv1a64_bytes(D_HASH_FNV1A64_BASIS,
                                                       _key,
                                                       _length);
    const size_t bucket = hash & (_array->bucket_count - 1u);
    const size_t index  = _array->entry_count++;

    _array->entries[index].key     = key;
    _array->entries[index].length  = _length;
    _array->entries[index].hash    = hash;
    _array->entries[index].value   = value;
    _array->entries[index].next    = _array->buckets[bucket];
    _array->buckets[bucket]        = index;
    _array->live++;

    // keep the chains short by doubling once the index is three-quarters full
    if ((_array->live * 4u) > (_array->bucket_count * 3u))
    {
        (void)d_internal_rehash(_array,
                                _array->bucket_count * 2u);
    }

    return value;
}

/*
d_awk_array_delete
  Removes one element.
*/
bool
d_awk_array_delete(
    struct dj_awk_array* _array,
    const char*          _key,
    size_t               _length
)
{
    // parameter validation first
    if ( (!_array)         ||
         ( (!_key)       &&
           (_length > 0) ) )
    {
        return false;
    }

    const size_t hash    = (size_t)d_hash_fnv1a64_bytes(D_HASH_FNV1A64_BASIS,
                                                        _key,
                                                        _length);
    const size_t bucket  = hash & (_array->bucket_count - 1u);
    size_t       cursor  = _array->buckets[bucket];
    size_t       trailer = D_INTERNAL_NONE;

    // walk the chain, remembering the predecessor so it can be relinked
    while (cursor != D_INTERNAL_NONE)
    {
        struct dj_internal_entry* entry = &_array->entries[cursor];

        if ( (entry->key)                &&
             (entry->hash == hash)       &&
             (entry->length == _length)  &&
             ((_length == 0) ||
              (memcmp(entry->key,
                      _key,
                      _length) == 0)) )
        {
            // unlink from the head or from the predecessor
            if (trailer == D_INTERNAL_NONE)
            {
                _array->buckets[bucket] = entry->next;
            }
            else
            {
                _array->entries[trailer].next = entry->next;
            }

            free(entry->key);
            d_awk_value_free(entry->value);

            entry->key   = NULL;
            entry->value = NULL;
            entry->next  = D_INTERNAL_NONE;
            _array->live--;

            return true;
        }

        trailer = cursor;
        cursor  = entry->next;
    }

    return false;
}

/*
d_awk_array_next
  Advances an iteration over the live elements.
*/
bool
d_awk_array_next(
    const struct dj_awk_array* _array,
    size_t*                    _cursor,
    const char**               _out_key,
    size_t*                    _out_length,
    struct dj_awk_value**      _out_value
)
{
    // parameter validation first
    if ( (!_array)  ||
         (!_cursor) )
    {
        return false;
    }

    // skip the slots left behind by deleted elements
    while (*_cursor < _array->entry_count)
    {
        const struct dj_internal_entry* entry = &_array->entries[*_cursor];

        (*_cursor)++;

        // a deleted entry keeps its slot but yields nothing
        if (!entry->key)
        {
            continue;
        }

        // report each part the caller asked for
        if (_out_key)
        {
            *_out_key = entry->key;
        }

        if (_out_length)
        {
            *_out_length = entry->length;
        }

        if (_out_value)
        {
            *_out_value = entry->value;
        }

        return true;
    }

    return false;
}

/*
d_awk_subscript_join
  Joins the parts of a multi-dimensional subscript with SUBSEP.
*/
size_t
d_awk_subscript_join(
    char*              _buffer,
    size_t             _capacity,
    const char* const* _parts,
    const size_t*      _lengths,
    size_t             _count,
    const char*        _subsep
)
{
    // parameter validation first
    if ( (!_parts)    ||
         (!_lengths)  ||
         (_count == 0) )
    {
        // terminate the buffer even when there is nothing to join
        if ( (_buffer)       &&
             (_capacity > 0) )
        {
            _buffer[0] = '\0';
        }

        return 0;
    }

    const char* const separator = _subsep ? _subsep : D_AWK_SUBSEP_DEFAULT;
    const size_t      span      = strlen(separator);
    size_t            needed    = 0;

    // copy each part, preceded by a separator after the first
    for (size_t part = 0; part < _count; ++part)
    {
        // the separator joins parts rather than leading them
        if (part > 0)
        {
            for (size_t at = 0; at < span; ++at)
            {
                // write only while the destination has room
                if ( (_buffer)                   &&
                     ((needed + 1u) < _capacity) )
                {
                    _buffer[needed] = separator[at];
                }

                needed++;
            }
        }

        for (size_t at = 0; at < _lengths[part]; ++at)
        {
            // write only while the destination has room
            if ( (_buffer)                   &&
                 ((needed + 1u) < _capacity) )
            {
                _buffer[needed] = _parts[part][at];
            }

            needed++;
        }
    }

    // terminate whatever fitted
    if ( (_buffer)       &&
         (_capacity > 0) )
    {
        _buffer[(needed < _capacity) ? needed : (_capacity - 1u)] = '\0';
    }

    return needed;
}
