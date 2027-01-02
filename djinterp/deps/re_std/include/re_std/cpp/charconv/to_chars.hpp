/*******************************************************************************
* re_std [charconv]                                                 to_chars.hpp
*
* to_chars of an integer:
*   Its digits in a base from 2 to 36, a minus sign before those of a negative
* one, and nothing else: no zero at the front, no plus sign, no zero byte at the
* end and no locale.
*
*   NOTHING IS WRITTEN PAST THE ROOM GIVEN. If the text does not fit, ec is
* errc::value_too_large, ptr is the end of the room, and what is in it is not
* specified; here it is left as it was.
*
*   AN OVERLOAD FOR EACH TYPE, as std has them, so that what converts to an
* integer is written; bool is refused.
*
* HOW TO USE
* ----------
*   Include this header for re_std::to_chars of an integer, part of re_std's
* <charconv>; to_chars_floating.hpp has a floating-point value's.
*
*     char                          text[11];
*     const re_std::to_chars_result end =
*         re_std::to_chars(text, text + 11, -42);
*
*     std::string(text, end.ptr);    // "-42"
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
* path:      /include/re_std/cpp/charconv/to_chars.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.23
*                                                            revised: 2026.12.23
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  HOW AN INTEGER IS WRITTEN
    -------------------------
2.  TO_CHARS
    --------
*/

#ifndef RE_STD_CHARCONV_TO_CHARS_HPP
#define RE_STD_CHARCONV_TO_CHARS_HPP 1

// re_std
#include "../../config.hpp"           // RE_STD_* configuration
#include "../system_error/errc.hpp"   // errc
#include "./charconv_internal.hpp"    // charconv_wide, charconv_write_digits
#include "./to_chars_result.hpp"      // to_chars_result


namespace re_std
{

namespace internal
{


//==============================================================================
// 1.  HOW AN INTEGER IS WRITTEN
//==============================================================================

    /**
     * @brief Counts the digits of an integer in any base.
     *
     * @param[in] _value  the integer.
     * @param[in] _base   the base, from 2 to 36.
     * @return how many; 1 for 0.
     */
    RE_STD_CONSTEXPR_CPP14 RE_STD_INLINE
    int
    charconv_count_figures(
        charconv_wide _value,
        unsigned int  _base
    ) RE_STD_NOEXCEPT
    {
        // a power of two takes so many bits a digit
        if ( ((_base & (_base - 1u)) == 0u) &&
             (_value != 0u) )
        {
            const int bits = charconv_bit_length(_base) - 1;

            return ((charconv_bit_length(_value) + bits) - 1) / bits;
        }

        int count = 1;

        while (_value >= _base)
        {
            _value /= _base;
            ++count;
        }

        return count;
    }

    /**
     * @brief Writes an integer.
     *
     * @param[out] _first     where.
     * @param[in]  _last      the end of the room.
     * @param[in]  _value     the integer, without its sign.
     * @param[in]  _negative  whether it has one.
     * @param[in]  _base      the base.
     * @return where the text ends, and the error.
     */
    RE_STD_CONSTEXPR_CPP14 RE_STD_INLINE
    to_chars_result
    charconv_write_integer(
        char*         _first,
        char*         _last,
        charconv_wide _value,
        bool          _negative,
        int           _base
    ) RE_STD_NOEXCEPT
    {
        const unsigned int base   = static_cast<unsigned int>(_base);
        const int          count  = (_base == 10)
                                        ? charconv_count_digits(_value)
                                        : charconv_count_figures(_value, base);
        to_chars_result    result = { _last, errc::value_too_large };

        if ((_last - _first) < (count + (_negative ? 1 : 0)))
        {
            return result;
        }

        if (_negative)
        {
            *_first = '-';
            ++_first;
        }

        result.ptr = _first + count;
        result.ec  = errc();

        if (_base == 10)
        {
            charconv_write_digits(_first, _value, count);
        }
        else if ((base & (base - 1u)) == 0u)
        {
            const int bits = charconv_bit_length(base) - 1;

            for (int i = count - 1; i >= 0; --i)
            {
                _first[i] = charconv_figures[_value & (base - 1u)];
                _value    >>= bits;
            }
        }
        else
        {
            for (int i = count - 1; i >= 0; --i)
            {
                _first[i] = charconv_figures[_value % base];
                _value    /= base;
            }
        }

        return result;
    }

    /**
     * @brief Writes a signed integer.
     *
     * @param[out] _first  where.
     * @param[in]  _last   the end of the room.
     * @param[in]  _value  the integer.
     * @param[in]  _base   the base.
     * @return where the text ends, and the error.
     */
    template<typename Integer>
    RE_STD_CONSTEXPR_CPP14
    to_chars_result
    charconv_write_signed(
        char*   _first,
        char*   _last,
        Integer _value,
        int     _base
    ) RE_STD_NOEXCEPT
    {
        const charconv_wide value = static_cast<charconv_wide>(_value);

        return (_value < 0)
            ? charconv_write_integer(_first, _last, 0u - value, true, _base)
            : charconv_write_integer(_first, _last, value, false, _base);
    }

}  // internal


//==============================================================================
// 2.  TO_CHARS
//==============================================================================

/**
 * @brief Writes a char.
 *
 * @param[out] _first  where.
 * @param[in]  _last   the end of the room.
 * @param[in]  _value  the integer.
 * @param[in]  _base   the base, from 2 to 36.
 * @return where the text ends, and errc::value_too_large if it does not fit.
 */
RE_STD_CONSTEXPR_CPP14 RE_STD_INLINE
to_chars_result
to_chars(
    char* _first,
    char* _last,
    char  _value,
    int   _base = 10
) RE_STD_NOEXCEPT
{
    return internal::charconv_write_signed(_first,
                                           _last,
                                           static_cast<int>(_value),
                                           _base);
}

/**
 * @brief Writes a signed char.
 *
 * @param[out] _first  where.
 * @param[in]  _last   the end of the room.
 * @param[in]  _value  the integer.
 * @param[in]  _base   the base, from 2 to 36.
 * @return where the text ends, and errc::value_too_large if it does not fit.
 */
RE_STD_CONSTEXPR_CPP14 RE_STD_INLINE
to_chars_result
to_chars(
    char*       _first,
    char*       _last,
    signed char _value,
    int         _base = 10
) RE_STD_NOEXCEPT
{
    return internal::charconv_write_signed(_first, _last, _value, _base);
}

/**
 * @brief Writes an unsigned char.
 *
 * @param[out] _first  where.
 * @param[in]  _last   the end of the room.
 * @param[in]  _value  the integer.
 * @param[in]  _base   the base, from 2 to 36.
 * @return where the text ends, and errc::value_too_large if it does not fit.
 */
RE_STD_CONSTEXPR_CPP14 RE_STD_INLINE
to_chars_result
to_chars(
    char*         _first,
    char*         _last,
    unsigned char _value,
    int           _base = 10
) RE_STD_NOEXCEPT
{
    return internal::charconv_write_integer(_first,
                                            _last,
                                            _value,
                                            false,
                                            _base);
}

/**
 * @brief Writes a short.
 *
 * @param[out] _first  where.
 * @param[in]  _last   the end of the room.
 * @param[in]  _value  the integer.
 * @param[in]  _base   the base, from 2 to 36.
 * @return where the text ends, and errc::value_too_large if it does not fit.
 */
RE_STD_CONSTEXPR_CPP14 RE_STD_INLINE
to_chars_result
to_chars(
    char* _first,
    char* _last,
    short _value,
    int   _base = 10
) RE_STD_NOEXCEPT
{
    return internal::charconv_write_signed(_first, _last, _value, _base);
}

/**
 * @brief Writes an unsigned short.
 *
 * @param[out] _first  where.
 * @param[in]  _last   the end of the room.
 * @param[in]  _value  the integer.
 * @param[in]  _base   the base, from 2 to 36.
 * @return where the text ends, and errc::value_too_large if it does not fit.
 */
RE_STD_CONSTEXPR_CPP14 RE_STD_INLINE
to_chars_result
to_chars(
    char*          _first,
    char*          _last,
    unsigned short _value,
    int            _base = 10
) RE_STD_NOEXCEPT
{
    return internal::charconv_write_integer(_first,
                                            _last,
                                            _value,
                                            false,
                                            _base);
}

/**
 * @brief Writes an int.
 *
 * @param[out] _first  where.
 * @param[in]  _last   the end of the room.
 * @param[in]  _value  the integer.
 * @param[in]  _base   the base, from 2 to 36.
 * @return where the text ends, and errc::value_too_large if it does not fit.
 */
RE_STD_CONSTEXPR_CPP14 RE_STD_INLINE
to_chars_result
to_chars(
    char* _first,
    char* _last,
    int   _value,
    int   _base = 10
) RE_STD_NOEXCEPT
{
    return internal::charconv_write_signed(_first, _last, _value, _base);
}

/**
 * @brief Writes an unsigned int.
 *
 * @param[out] _first  where.
 * @param[in]  _last   the end of the room.
 * @param[in]  _value  the integer.
 * @param[in]  _base   the base, from 2 to 36.
 * @return where the text ends, and errc::value_too_large if it does not fit.
 */
RE_STD_CONSTEXPR_CPP14 RE_STD_INLINE
to_chars_result
to_chars(
    char*        _first,
    char*        _last,
    unsigned int _value,
    int          _base = 10
) RE_STD_NOEXCEPT
{
    return internal::charconv_write_integer(_first,
                                            _last,
                                            _value,
                                            false,
                                            _base);
}

/**
 * @brief Writes a long.
 *
 * @param[out] _first  where.
 * @param[in]  _last   the end of the room.
 * @param[in]  _value  the integer.
 * @param[in]  _base   the base, from 2 to 36.
 * @return where the text ends, and errc::value_too_large if it does not fit.
 */
RE_STD_CONSTEXPR_CPP14 RE_STD_INLINE
to_chars_result
to_chars(
    char* _first,
    char* _last,
    long  _value,
    int   _base = 10
) RE_STD_NOEXCEPT
{
    return internal::charconv_write_signed(_first, _last, _value, _base);
}

/**
 * @brief Writes an unsigned long.
 *
 * @param[out] _first  where.
 * @param[in]  _last   the end of the room.
 * @param[in]  _value  the integer.
 * @param[in]  _base   the base, from 2 to 36.
 * @return where the text ends, and errc::value_too_large if it does not fit.
 */
RE_STD_CONSTEXPR_CPP14 RE_STD_INLINE
to_chars_result
to_chars(
    char*         _first,
    char*         _last,
    unsigned long _value,
    int           _base = 10
) RE_STD_NOEXCEPT
{
    return internal::charconv_write_integer(_first,
                                            _last,
                                            _value,
                                            false,
                                            _base);
}

#if RE_STD_HAS_LONG_LONG

RE_STD_LONG_LONG_DIAG_PUSH

/**
 * @brief Writes a long long.
 *
 * @param[out] _first  where.
 * @param[in]  _last   the end of the room.
 * @param[in]  _value  the integer.
 * @param[in]  _base   the base, from 2 to 36.
 * @return where the text ends, and errc::value_too_large if it does not fit.
 */
RE_STD_CONSTEXPR_CPP14 RE_STD_INLINE
to_chars_result
to_chars(
    char*     _first,
    char*     _last,
    long long _value,
    int       _base = 10
) RE_STD_NOEXCEPT
{
    return internal::charconv_write_signed(_first, _last, _value, _base);
}

/**
 * @brief Writes an unsigned long long.
 *
 * @param[out] _first  where.
 * @param[in]  _last   the end of the room.
 * @param[in]  _value  the integer.
 * @param[in]  _base   the base, from 2 to 36.
 * @return where the text ends, and errc::value_too_large if it does not fit.
 */
RE_STD_CONSTEXPR_CPP14 RE_STD_INLINE
to_chars_result
to_chars(
    char*              _first,
    char*              _last,
    unsigned long long _value,
    int                _base = 10
) RE_STD_NOEXCEPT
{
    return internal::charconv_write_integer(_first,
                                            _last,
                                            _value,
                                            false,
                                            _base);
}

RE_STD_LONG_LONG_DIAG_POP

#endif  // RE_STD_HAS_LONG_LONG

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// to_chars
//   function: none for a bool, which would be written as a number.
to_chars_result
to_chars(
    char*,
    char*,
    bool,
    int = 10
) = delete;

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER

}  // re_std


#endif  // RE_STD_CHARCONV_TO_CHARS_HPP
