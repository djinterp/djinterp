/*******************************************************************************
* djinterp [text]                                                  number_text.c
*
*   A number's decimals (float_text.h), and then the marks put in
* (number_text.h).
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/c/text/numeric/number_text.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.27
*******************************************************************************/
#include "../../../../../inc/djinterp/c/text/numeric/number_text.h"  // corresponding header
// std
#include <math.h>    // fabs, floor, fmax, isfinite, log10, pow
#include <string.h>  // memchr, memcpy, strlen
// djinterp
#include "../../../../../inc/djinterp/c/text/float_text.h"  // d_float_text_write_fixed_double


//==============================================================================
// 1.  SHOWING ONE
//==============================================================================

/**
 * @brief Adds some bytes, as many as there is room for.
 *
 * @param[in,out] _out    the text.
 * @param[in,out] _used   its length.
 * @param[in]     _bytes  the bytes.
 * @param[in]     _size   how many.
 */
static
void
d_internal_number_text_add(
    char*       _out,
    size_t*     _used,
    const char* _bytes,
    size_t      _size
)
{
    const size_t left = (D_NUMBER_TEXT_MAX - 1u) - *_used;
    const size_t size = (_size < left) ? _size : left;

    memcpy(_out + *_used,
           _bytes,
           size);
    *_used      += size;
    _out[*_used] = '\0';

    return;
}

/**
 * @brief Adds a number's digits with the marks: one before the decimals, one
 *        between thousands.
 *
 * @param[in]     _how     how it is shown.
 * @param[in]     _digits  the digits, with a full stop.
 * @param[in]     _size    how many bytes.
 * @param[in,out] _out     the text.
 * @param[in,out] _used    its length.
 */
static
void
d_internal_number_text_digits(
    const struct dj_number_text* _how,
    const char*                  _digits,
    size_t                       _size,
    char*                        _out,
    size_t*                      _used
)
{
    const char*  point = (const char*)memchr(_digits,
                                             '.',
                                             _size);
    const size_t whole = (point) ? (size_t)(point - _digits) : _size;
    const size_t from  = (_digits[0] == '-') ? 1u : 0u;

    d_internal_number_text_add(_out,
                               _used,
                               _digits,
                               from);

    for (size_t at = from; at < whole; ++at)
    {
        // a number that is not one has letters, which are no thousands
        if ( (at > from)                  &&
             (((whole - at) % 3u) == 0u)  &&
             (_digits[at] >= '0')         &&
             (_digits[at] <= '9') )
        {
            d_internal_number_text_add(_out,
                                       _used,
                                       _how->group,
                                       strlen(_how->group));
        }

        d_internal_number_text_add(_out,
                                   _used,
                                   &_digits[at],
                                   1u);
    }

    if (point)
    {
        d_internal_number_text_add(_out,
                                   _used,
                                   _how->mark,
                                   strlen(_how->mark));
        d_internal_number_text_add(_out,
                                   _used,
                                   point + 1,
                                   (_size - whole) - 1u);
    }

    return;
}

/**
 * @brief Adds the unit, after a space.
 *
 * @param[in]     _how   how it is shown.
 * @param[in,out] _out   the text.
 * @param[in,out] _used  its length.
 */
static
void
d_internal_number_text_unit(
    const struct dj_number_text* _how,
    char*                        _out,
    size_t*                      _used
)
{
    if (_how->unit[0] != '\0')
    {
        d_internal_number_text_add(_out,
                                   _used,
                                   " ",
                                   1u);
        d_internal_number_text_add(_out,
                                   _used,
                                   _how->unit,
                                   strlen(_how->unit));
    }

    return;
}

/*
d_number_text_write
  The digits, the marks between them, and the unit.
*/
size_t
d_number_text_write(
    const struct dj_number_text* _how,
    double                       _value,
    char                         _out[D_NUMBER_TEXT_MAX]
)
{
    char   digits[D_FLOAT_TEXT_FIXED_MAX];  // filled before it is read
    size_t used  = 0u;
    int    power = 0;
    double value = _value;

    _out[0] = '\0';

    // a power of ten taken out, and put back after
    if ( (_how->scientific)  &&
         (isfinite(_value))  &&
         (_value != 0.0)     &&
         ((fabs(_value) >= 1e6) || (fabs(_value) < 1e-4)) )
    {
        power = (int)floor(log10(fabs(_value)));
        value = _value / pow(10.0,
                             power);
    }

    const size_t size = d_float_text_write_fixed_double(value,
                                                        _how->precision,
                                                        _how->trim,
                                                        digits,
                                                        sizeof(digits));

    // nothing is no less than nothing, however many zeros it is shown with
    const size_t sign = ( (digits[0] == '-') &&
                          (strspn(digits + 1,
                                  "0.") == (size - 1u)) ) ? 1u : 0u;

    d_internal_number_text_digits(_how,
                                  digits + sign,
                                  size - sign,
                                  _out,
                                  &used);

    if (power != 0)
    {
        const size_t more = d_float_text_write_fixed_double((double)power,
                                                            0,
                                                            true,
                                                            digits,
                                                            sizeof(digits));

        d_internal_number_text_add(_out,
                                   &used,
                                   "e",
                                   1u);
        d_internal_number_text_add(_out,
                                   &used,
                                   digits,
                                   more);
    }

    d_internal_number_text_unit(_how,
                                _out,
                                &used);

    return used;
}

/*
d_number_text_write_integer
  Its digits from the last to the first, the marks between them, and the unit.
*/
size_t
d_number_text_write_integer(
    const struct dj_number_text* _how,
    int64_t                      _value,
    char                         _out[D_NUMBER_TEXT_MAX]
)
{
    char     digits[24];  // filled before it is read, from its end
    size_t   at   = sizeof(digits);
    uint64_t left = (_value < 0) ? (0u - (uint64_t)_value) : (uint64_t)_value;
    size_t   used = 0u;

    do
    {
        digits[--at] = (char)('0' + (char)(left % 10u));
        left        /= 10u;
    }
    while (left > 0u);

    if (_value < 0)
    {
        digits[--at] = '-';
    }

    _out[0] = '\0';
    d_internal_number_text_digits(_how,
                                  digits + at,
                                  sizeof(digits) - at,
                                  _out,
                                  &used);
    d_internal_number_text_unit(_how,
                                _out,
                                &used);

    return used;
}

/*
d_number_large_of
  By its size alone.
*/
double
d_number_large_of(
    const struct dj_number_large* _words,
    double                        _value,
    const char**                  _suffix
)
{
    const double size = fabs(_value);

    *_suffix = "";

    if (size < 1e4)
    {
        return 1.0;
    }

    if (size < 1e6)
    {
        *_suffix = _words->thousand;

        return 1e3;
    }

    if (size < 1e9)
    {
        *_suffix = _words->million;

        return 1e6;
    }

    *_suffix = _words->billion;

    return 1e9;
}

/*
d_number_text_write_in
  Nothing at all has no word after it.
*/
size_t
d_number_text_write_in(
    const struct dj_number_text* _how,
    double                       _value,
    double                       _divide,
    const char*                  _suffix,
    char                         _out[D_NUMBER_TEXT_MAX]
)
{
    struct dj_number_text how = *_how;

    how.unit = "";

    size_t       size = d_number_text_write(&how,
                                            _value / _divide,
                                            _out);
    const size_t more = strlen(_suffix);

    if ( (_value != 0.0) &&
         ((size + more) < D_NUMBER_TEXT_MAX) )
    {
        memcpy(_out + size,
               _suffix,
               more + 1u);
        size += more;
    }

    return size;
}

/**
 * @brief Whether a number is past what there are words for, or so near to 0
 *        that it would be a row of zeros.
 *
 * @param[in] _value  the number.
 * @return true for one that is better in powers of ten.
 */
static
bool
d_internal_number_text_far(
    double _value
)
{
    const double size = fabs(_value);

    return ( (size >= 1e15) ||
             ( (size > 0.0) &&
               (size < 1e-5) ) );
}

/*
d_number_text_write_short
  12900 is 12.9K.
*/
size_t
d_number_text_write_short(
    const struct dj_number_text*  _how,
    const struct dj_number_large* _words,
    double                        _value,
    char                          _out[D_NUMBER_TEXT_MAX]
)
{
    struct dj_number_text how    = *_how;
    const char*           suffix = "";
    const double          divide = d_number_large_of(_words,
                                                     _value,
                                                     &suffix);

    if (d_internal_number_text_far(_value))
    {
        how.precision  = 2;
        how.trim       = true;
        how.scientific = true;

        return d_number_text_write_in(&how,
                                      _value,
                                      1.0,
                                      "",
                                      _out);
    }

    if (divide > 1.0)
    {
        how.precision = (int)fmax(0.0,
                                  2.0 - floor(log10(fabs(_value) / divide)));
        how.trim      = true;
    }

    return d_number_text_write_in(&how,
                                  _value,
                                  divide,
                                  suffix,
                                  _out);
}

/**
 * @brief How many decimals a step has, two past its first figure at the most:
 *        1 for 0.5, and 2 for 0.25.
 *
 * @param[in] _step  the step, above 0.
 * @return them; below 0 for one whose last figures are zeros, and 0 for one
 *         that no number holds.
 */
static
int
d_internal_number_text_decimals(
    double _step
)
{
    // numbers may lie farther apart than the greatest there is
    if ( (!(_step > 0.0)) ||
         (!isfinite(_step)) )
    {
        return 0;
    }

    int    places = -(int)floor(log10(_step) + 1e-9);
    double part   = _step * pow(10.0,
                                places);

    for (int more = 0; ( (more < 2) &&
                         (fabs(part - floor(part + 0.5)) > 1e-6) ); ++more)
    {
        ++places;
        part *= 10.0;
    }

    return places;
}

/*
d_number_text_row
  The step says how many figures of the largest there are to be seen.
*/
double
d_number_text_row(
    struct dj_number_text*        _how,
    const struct dj_number_large* _words,
    double                        _most,
    double                        _step,
    const char**                  _suffix
)
{
    double divide = 1.0;
    int    places = d_internal_number_text_decimals(_step);

    _how->scientific = d_internal_number_text_far(_most);
    *_suffix         = "";

    if (_how->scientific)
    {
        // each has a power of its own, and so as many decimals as it needs
        places    += (isfinite(_most)) ? (int)floor(log10(fabs(_most)) + 1e-9)
                                       : 0;
        _how->trim = true;
    }
    else
    {
        divide  = d_number_large_of(_words,
                                    _most,
                                    _suffix);
        places += (int)(log10(divide) + 0.5);
    }

    _how->precision = (places > 0) ? places : 0;

    return divide;
}
