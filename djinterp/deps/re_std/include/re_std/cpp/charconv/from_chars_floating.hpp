/*******************************************************************************
* re_std [charconv]                                      from_chars_floating.hpp
*
* from_chars of a floating-point value:
*   What strtod reads in the C locale, but no space and no plus sign at the
* front, and no 0x: a decimal or a hexadecimal number, inf, infinity, nan or
* nan(...), in letters of either case. The value is the one nearest to the
* number, a half going to the even one, however many digits there are and
* whatever the current rounding mode.
*
*   THE FORMAT SAYS WHAT MAY BE THERE: general, the default, an exponent or
* none; scientific, an exponent, which has to be; fixed, none, so that reading
* stops at an e; hex, hexadecimal digits and an exponent after a p or none.
*
*   A NUMBER OUT OF THE TYPE'S RANGE is errc::result_out_of_range, and the value
* becomes an infinity if it was too great and a zero if it was too small, with
* the number's sign. MSVC and libc++ do so too, and P4168 asks it of the
* standard; libstdc++ leaves the value as it was. After any other error it is.
*
*   A CONSTANT EXPRESSION may read any number from C++14, which std's from_chars
* of a floating-point value cannot do yet.
*
* HOW TO USE
* ----------
*   Include this header for re_std::from_chars of a floating-point value, part
* of re_std's <charconv>.
*
*     const char text[] = "2.5e3 m";
*     double     length = 0.0;
*
*     re_std::from_chars(text, text + 7, length);    // 2500, and " m"
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. The language level config.hpp finds
* chooses what it declares.
*
*
* requires:  C++98 <--> C++26
* path:      /include/re_std/cpp/charconv/from_chars_floating.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.23
*                                                            revised: 2026.12.23
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  WHAT IS NO FINITE NUMBER
    ------------------------
2.  DECIMAL
    -------
3.  HEXADECIMAL
    -----------
4.  FROM_CHARS
    ----------
*/

#ifndef RE_STD_CHARCONV_FROM_CHARS_FLOATING_HPP
#define RE_STD_CHARCONV_FROM_CHARS_FLOATING_HPP 1

// re_std
#include "../../config.hpp"             // RE_STD_* configuration
#include "../limits/numeric_limits.hpp"  // numeric_limits
#include "../system_error/errc.hpp"     // errc
#include "../type_traits/is_constant_evaluated.hpp"  // is_constant_evaluated
#include "./charconv_exact.hpp"         // charconv_nearest_exact
#include "./charconv_internal.hpp"      // charconv_format, charconv_join
#include "./charconv_quick.hpp"         // charconv_nearest_quick
#include "./chars_format.hpp"           // chars_format
#include "./from_chars_result.hpp"      // from_chars_result


namespace re_std
{

namespace internal
{


//==============================================================================
// 1.  WHAT IS NO FINITE NUMBER
//==============================================================================

    /**
     * @brief Reads a word, in letters of either case.
     *
     * @param[in] _at    the text.
     * @param[in] _last  its end.
     * @param[in] _word  the word, in small letters.
     * @return where it ends; _at if it is not there.
     */
    RE_STD_CONSTEXPR_CPP14 RE_STD_INLINE
    const char*
    charconv_read_word(
        const char* _at,
        const char* _last,
        const char* _word
    ) RE_STD_NOEXCEPT
    {
        const char* at = _at;

        for (; *_word != '\0'; ++_word)
        {
            if ( (at == _last) ||
                 !charconv_is_letter(*at, *_word) )
            {
                return _at;
            }

            ++at;
        }

        return at;
    }

    /**
     * @brief Reads what may stand in brackets after a nan: letters, digits and
     *        underscores.
     *
     * @param[in] _at    the text.
     * @param[in] _last  its end.
     * @return after the closing bracket; _at if there are no such brackets.
     */
    RE_STD_CONSTEXPR_CPP14 RE_STD_INLINE
    const char*
    charconv_read_brackets(
        const char* _at,
        const char* _last
    ) RE_STD_NOEXCEPT
    {
        if ( (_at == _last) ||
             (*_at != '(') )
        {
            return _at;
        }

        const char* at = _at + 1;

        while ( (at != _last) &&
                ( (*at == '_') ||
                  (charconv_figure_of(*at) != 36) ) )
        {
            ++at;
        }

        return ( (at != _last) && (*at == ')') ) ? (at + 1) : _at;
    }

    /**
     * @brief Reads an infinity or a NaN.
     *
     * @param[in]     _at     the text, after any minus sign.
     * @param[in]     _last   its end.
     * @param[in,out] _value  receives it, without a sign, if one was read.
     * @return where it ends; _at if there is none.
     */
    template<typename Float>
    RE_STD_CONSTEXPR_CPP14
    const char*
    charconv_read_special(
        const char* _at,
        const char* _last,
        Float&      _value
    ) RE_STD_NOEXCEPT
    {
        const char* const infinity = charconv_read_word(_at, _last, "inf");

        if (infinity != _at)
        {
            _value = numeric_limits<Float>::infinity();

            return charconv_read_word(infinity, _last, "inity");
        }

        const char* const nan = charconv_read_word(_at, _last, "nan");

        if (nan != _at)
        {
            _value = numeric_limits<Float>::quiet_NaN();

            return charconv_read_brackets(nan, _last);
        }

        return _at;
    }

    // charconv_far
    //   constant: an exponent no value comes near, and more is not told apart.
    RE_STD_INLINE_VAR RE_STD_CONSTEXPR_VAR long charconv_far = 999999999L;

    /**
     * @brief Reads an exponent: a letter, a sign or none, and digits.
     *
     * @param[in]  _at        the text.
     * @param[in]  _last      its end.
     * @param[in]  _letter    the letter, a small one.
     * @param[out] _exponent  receives the exponent, if there is one.
     * @return where it ends; _at if there is none.
     */
    RE_STD_CONSTEXPR_CPP14 RE_STD_INLINE
    const char*
    charconv_read_exponent(
        const char* _at,
        const char* _last,
        char        _letter,
        long*       _exponent
    ) RE_STD_NOEXCEPT
    {
        if ( (_at == _last) ||
             !charconv_is_letter(*_at, _letter) )
        {
            return _at;
        }

        const char* at       = _at + 1;
        bool        negative = false;

        if ( (at != _last) &&
             ( (*at == '-') || (*at == '+') ) )
        {
            negative = (*at == '-');
            ++at;
        }

        const char* const digits   = at;
        long              exponent = 0;

        for (; at != _last; ++at)
        {
            const int figure = charconv_figure_of(*at);

            if (figure >= 10)
            {
                break;
            }

            exponent = (exponent > (charconv_far / 10))
                           ? charconv_far
                           : ((exponent * 10) + figure);
        }

        if (at == digits)
        {
            return _at;
        }

        *_exponent = negative ? -exponent : exponent;

        return at;
    }


//==============================================================================
// 2.  DECIMAL
//==============================================================================

    // charconv_scanned
    //   struct: a number's digits as they were found.
    struct charconv_scanned
    {
        // the text from the first digit that is not 0 on
        charconv_decimal number;

        // its first digits, how many of them, and whether one after is not 0
        charconv_wide    value;
        int              held;
        bool             is_cut;
    };

    /**
     * @brief Reads the digits of a number, with or without a point.
     *
     * @param[out] _found  receives them.
     * @param[in]  _at     the text.
     * @param[in]  _last   its end.
     * @param[in]  _base   the base, 10 or 16.
     * @param[in]  _most   how many digits to put into value.
     * @return where they end; _at if there is none.
     */
    RE_STD_CONSTEXPR_CPP14 RE_STD_INLINE
    const char*
    charconv_scan(
        charconv_scanned& _found,
        const char*       _at,
        const char*       _last,
        int               _base,
        int               _most
    ) RE_STD_NOEXCEPT
    {
        const char* at          = _at;
        const char* point       = _last;
        bool        after_point = false;

        for (; at != _last; ++at)
        {
            // the ten digits are in a row in every character set
            int figure = *at - '0';

            if ( (figure < 0) ||
                 (figure > 9) )
            {
                if (*at == '.')
                {
                    if (after_point)
                    {
                        break;
                    }

                    after_point = true;
                    point       = at;

                    continue;
                }

                figure = (_base == 10) ? _base : charconv_figure_of(*at);

                if (figure >= _base)
                {
                    break;
                }
            }

            if (_found.number.count == 0)
            {
                if (figure == 0)
                {
                    continue;
                }

                _found.number.first = at;
            }

            ++_found.number.count;

            if (_found.held < _most)
            {
                _found.value = (_found.value *
                                static_cast<charconv_wide>(_base)) +
                               static_cast<charconv_wide>(figure);
                ++_found.held;
            }
            else
            {
                _found.is_cut = ( _found.is_cut || (figure != 0) );
            }
        }

        _found.number.last     = at;
        _found.number.exponent = after_point
                                     ? (1L - static_cast<long>(at - point))
                                     : 0L;

        const bool has_digit = ((at - _at) > (after_point ? 1 : 0));

        return has_digit ? at : _at;
    }

    /**
     * @brief Finds the value nearest to a decimal number.
     *
     * @param[in] _found  the number, not 0.
     * @return the value; 0 or an infinity if it is out of range.
     */
    template<typename Float>
    RE_STD_CONSTEXPR_CPP14
    Float
    charconv_nearest(
        const charconv_scanned& _found
    ) RE_STD_NOEXCEPT
    {
#if RE_STD_INTERNAL_CHARCONV_IS_WIDE
        typedef charconv_format<Float> format;

        if (format::is_quick)
        {
            const long     power = _found.number.exponent +
                                   (_found.number.count - _found.held);
            const int      digits = format::digits;
            const int      least  = format::least;
            const int      most   = format::most;
            charconv_parts parts  = { 0u, 0 };
            bool           is_sure = charconv_nearest_quick(&parts,
                                                            _found.value,
                                                            power,
                                                            digits,
                                                            least,
                                                            most);

            if ( is_sure &&
                 _found.is_cut )
            {
                // the number is between two that were not cut: their value is
                // its own if they have the same
                charconv_parts above = { 0u, 0 };

                is_sure = ( charconv_nearest_quick(&above,
                                                   _found.value + 1u,
                                                   power,
                                                   digits,
                                                   least,
                                                   most)        &&
                            (above.mantissa == parts.mantissa)  &&
                            (above.exponent == parts.exponent) );
            }

            if (is_sure)
            {
                return (parts.exponent == most)
                    ? numeric_limits<Float>::infinity()
                    : charconv_join<Float>(parts.mantissa, parts.exponent);
            }
        }
#endif

        return charconv_nearest_exact<Float>(_found.number);
    }

    /**
     * @brief Reads a decimal number.
     *
     * @param[in]     _at      the text, after any minus sign.
     * @param[in]     _last    its end.
     * @param[in,out] _value   receives the value, without a sign, if one was
     *                         read.
     * @param[out]    _error   receives the error.
     * @param[in]     _format  the notation.
     * @return where reading stopped; _at if there is no number.
     */
    template<typename Float>
    RE_STD_CONSTEXPR_CPP14
    const char*
    charconv_read_decimal(
        const char*  _at,
        const char*  _last,
        Float&       _value,
        errc&        _error,
        chars_format _format
    ) RE_STD_NOEXCEPT
    {
        charconv_scanned  found = { { _at, _at, 0, 0 }, 0u, 0, false };
        const char* const end   = charconv_scan(found, _at, _last, 10,
                                                numeric_limits<
                                                    charconv_wide>::digits10);

        if (end == _at)
        {
            return _at;
        }

        const char* at       = end;
        long        exponent = 0;

        if ((_format & chars_format::scientific) != chars_format())
        {
            at = charconv_read_exponent(end, _last, 'e', &exponent);

            if ( (at == end) &&
                 (_format == chars_format::scientific) )
            {
                return _at;
            }
        }

        _error = errc();

        if (found.number.count == 0)
        {
            _value = Float();

            return at;
        }

        found.number.exponent += exponent;
        _value                = charconv_nearest<Float>(found);

        if ( (_value == Float()) ||
             (_value > (numeric_limits<Float>::max)()) )
        {
            _error = errc::result_out_of_range;
        }

        return at;
    }


//==============================================================================
// 3.  HEXADECIMAL
//==============================================================================

    /**
     * @brief Reads a hexadecimal number.
     *
     * @param[in]     _at     the text, after any minus sign.
     * @param[in]     _last   its end.
     * @param[in,out] _value  receives the value, without a sign, if one was
     *                        read.
     * @param[out]    _error  receives the error.
     * @return where reading stopped; _at if there is no number.
     */
    template<typename Float>
    RE_STD_CONSTEXPR_CPP14
    const char*
    charconv_read_hexadecimal(
        const char* _at,
        const char* _last,
        Float&      _value,
        errc&       _error
    ) RE_STD_NOEXCEPT
    {
        charconv_scanned  found = { { _at, _at, 0, 0 }, 0u, 0, false };
        const char* const end   = charconv_scan(found, _at, _last, 16, 0);

        if (end == _at)
        {
            return _at;
        }

        long              exponent = 0;
        const char* const at       =
            charconv_read_exponent(end, _last, 'p', &exponent);

        _error = errc();

        if (found.number.count == 0)
        {
            _value = Float();

            return at;
        }

        _value = charconv_nearest_binary<Float>(found.number, exponent);

        if ( (_value == Float()) ||
             (_value > (numeric_limits<Float>::max)()) )
        {
            _error = errc::result_out_of_range;
        }

        return at;
    }


//==============================================================================
// 4.  FROM_CHARS
//==============================================================================

    /**
     * @brief Reads any value.
     *
     * @param[in]     _first   the text.
     * @param[in]     _last    its end.
     * @param[in,out] _value   receives the value.
     * @param[in]     _format  the notation.
     * @return where reading stopped, and the error.
     */
    template<typename Float>
    RE_STD_CONSTEXPR_CPP14
    from_chars_result
    charconv_read_floating(
        const char*  _first,
        const char*  _last,
        Float&       _value,
        chars_format _format
    ) RE_STD_NOEXCEPT
    {
        const bool        negative = ( (_first != _last) &&
                                       (*_first == '-') );
        const char* const start    = negative ? (_first + 1) : _first;
        Float             value    = Float();
        errc              error    = errc();
        const char*       at       = charconv_read_special(start, _last, value);
        from_chars_result result   = { _first, errc::invalid_argument };

        if (at == start)
        {
            at = (_format == chars_format::hex)
                ? charconv_read_hexadecimal(start, _last, value, error)
                : charconv_read_decimal(start, _last, value, error, _format);
        }

        if (at == start)
        {
            return result;
        }

        // the sign of a NaN is left out in a constant expression, which may
        // not touch one
        if ( negative &&
             ( (value == value) ||
               !re_std::is_constant_evaluated() ) )
        {
            value = -value;
        }

        _value     = value;
        result.ptr = at;
        result.ec  = error;

        return result;
    }

}  // internal

/**
 * @brief Reads a float.
 *
 * @param[in]     _first   the text.
 * @param[in]     _last    its end.
 * @param[in,out] _value   receives the value, if there is a number.
 * @param[in]     _format  the notation.
 * @return where reading stopped, and the error.
 */
RE_STD_CONSTEXPR_CPP14 RE_STD_INLINE
from_chars_result
from_chars(
    const char*  _first,
    const char*  _last,
    float&       _value,
    chars_format _format = chars_format::general
) RE_STD_NOEXCEPT
{
    return internal::charconv_read_floating(_first, _last, _value, _format);
}

/**
 * @brief Reads a double.
 *
 * @param[in]     _first   the text.
 * @param[in]     _last    its end.
 * @param[in,out] _value   receives the value, if there is a number.
 * @param[in]     _format  the notation.
 * @return where reading stopped, and the error.
 */
RE_STD_CONSTEXPR_CPP14 RE_STD_INLINE
from_chars_result
from_chars(
    const char*  _first,
    const char*  _last,
    double&      _value,
    chars_format _format = chars_format::general
) RE_STD_NOEXCEPT
{
    return internal::charconv_read_floating(_first, _last, _value, _format);
}

/**
 * @brief Reads a long double.
 *
 * @param[in]     _first   the text.
 * @param[in]     _last    its end.
 * @param[in,out] _value   receives the value, if there is a number.
 * @param[in]     _format  the notation.
 * @return where reading stopped, and the error.
 */
RE_STD_CONSTEXPR_CPP14 RE_STD_INLINE
from_chars_result
from_chars(
    const char*  _first,
    const char*  _last,
    long double& _value,
    chars_format _format = chars_format::general
) RE_STD_NOEXCEPT
{
    return internal::charconv_read_floating(_first, _last, _value, _format);
}

}  // re_std


#endif  // RE_STD_CHARCONV_FROM_CHARS_FLOATING_HPP
