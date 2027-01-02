/*******************************************************************************
* re_std [charconv]                                               from_chars.hpp
*
* from_chars of an integer:
*   Digits of a base from 2 to 36, letters of either case, a minus sign before
* them if the type is signed, and nothing else: no space, no plus sign, no 0x
* and no locale. Reading stops at the first character that does not belong.
*
*   THE VALUE CHANGES ONLY IF IT WAS READ. Text that starts with no digit is
* errc::invalid_argument, and ptr is where it began. A number the type cannot
* hold is errc::result_out_of_range, and ptr is after its digits.
*
* HOW TO USE
* ----------
*   Include this header for re_std::from_chars of an integer, part of re_std's
* <charconv>; from_chars_floating.hpp has a floating-point value's.
*
*     const char                     text[] = "42 apples";
*     int                            count  = 0;
*     const re_std::from_chars_result end    =
*         re_std::from_chars(text, text + 9, count);    // 42, and " apples"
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
* path:      /include/re_std/cpp/charconv/from_chars.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.23
*                                                            revised: 2026.12.23
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  HOW AN INTEGER IS READ
    ----------------------
2.  FROM_CHARS
    ----------
*/

#ifndef RE_STD_CHARCONV_FROM_CHARS_HPP
#define RE_STD_CHARCONV_FROM_CHARS_HPP 1

// re_std
#include "../../config.hpp"           // RE_STD_* configuration
#include "../system_error/errc.hpp"   // errc
#include "./charconv_internal.hpp"    // charconv_wide, charconv_figure_of
#include "./from_chars_result.hpp"    // from_chars_result


namespace re_std
{

namespace internal
{


//==============================================================================
// 1.  HOW AN INTEGER IS READ
//==============================================================================

    /**
     * @brief Reads an integer.
     *
     * @param[in]     _first  the text.
     * @param[in]     _last   its end.
     * @param[in,out] _value  receives the integer, if one was read.
     * @param[in]     _base   the base.
     * @return where reading stopped, and the error.
     */
    template<typename Integer>
    RE_STD_CONSTEXPR_CPP14
    from_chars_result
    charconv_read_integer(
        const char* _first,
        const char* _last,
        Integer&    _value,
        int         _base
    ) RE_STD_NOEXCEPT
    {
        // the least value is one further from 0 than the greatest, if there are
        // negative ones
        const bool          is_signed = (static_cast<Integer>(-1) <
                                         static_cast<Integer>(1));
        const int           bits      =
            static_cast<int>(sizeof(Integer) * CHAR_BIT) - (is_signed ? 1 : 0);
        const charconv_wide top       =
            static_cast<charconv_wide>(1u) << (bits - 1);
        const char*         at        = _first;
        bool                negative  = false;
        from_chars_result   result    = { _first, errc::invalid_argument };

        if ( is_signed      &&
             (at != _last)  &&
             (*at == '-') )
        {
            negative = true;
            ++at;
        }

        const char* const   digits = at;
        const charconv_wide base   = static_cast<charconv_wide>(_base);
        const charconv_wide most   = ((top - 1u) + top) + (negative ? 1u : 0u);
        const charconv_wide tenth  = most / base;
        const charconv_wide over   = most % base;
        charconv_wide       value  = 0u;
        bool                fits   = true;

        for (; at != _last; ++at)
        {
            const int figure = charconv_figure_of(*at);

            if (figure >= _base)
            {
                break;
            }

            const charconv_wide digit = static_cast<charconv_wide>(figure);

            fits  = ( fits &&
                      ( (value < tenth) ||
                        ( (value == tenth) && (digit <= over) ) ) );
            value = (value * base) + digit;
        }

        if (at == digits)
        {
            return result;
        }

        result.ptr = at;
        result.ec  = fits ? errc() : errc(errc::result_out_of_range);

        if (fits)
        {
            // a negative one by way of the number before it, which fits too
            _value = ( negative && (value != 0u) )
                ? static_cast<Integer>(-static_cast<Integer>(value - 1u) - 1)
                : static_cast<Integer>(value);
        }

        return result;
    }

}  // internal


//==============================================================================
// 2.  FROM_CHARS
//==============================================================================

/**
 * @brief Reads a char.
 *
 * @param[in]     _first  the text.
 * @param[in]     _last   its end.
 * @param[in,out] _value  receives the integer, if one was read.
 * @param[in]     _base   the base, from 2 to 36.
 * @return where reading stopped, and the error.
 */
RE_STD_CONSTEXPR_CPP14 RE_STD_INLINE
from_chars_result
from_chars(
    const char* _first,
    const char* _last,
    char&       _value,
    int         _base = 10
) RE_STD_NOEXCEPT
{
    return internal::charconv_read_integer(_first, _last, _value, _base);
}

/**
 * @brief Reads a signed char.
 *
 * @param[in]     _first  the text.
 * @param[in]     _last   its end.
 * @param[in,out] _value  receives the integer, if one was read.
 * @param[in]     _base   the base, from 2 to 36.
 * @return where reading stopped, and the error.
 */
RE_STD_CONSTEXPR_CPP14 RE_STD_INLINE
from_chars_result
from_chars(
    const char*  _first,
    const char*  _last,
    signed char& _value,
    int          _base = 10
) RE_STD_NOEXCEPT
{
    return internal::charconv_read_integer(_first, _last, _value, _base);
}

/**
 * @brief Reads an unsigned char.
 *
 * @param[in]     _first  the text.
 * @param[in]     _last   its end.
 * @param[in,out] _value  receives the integer, if one was read.
 * @param[in]     _base   the base, from 2 to 36.
 * @return where reading stopped, and the error.
 */
RE_STD_CONSTEXPR_CPP14 RE_STD_INLINE
from_chars_result
from_chars(
    const char*    _first,
    const char*    _last,
    unsigned char& _value,
    int            _base = 10
) RE_STD_NOEXCEPT
{
    return internal::charconv_read_integer(_first, _last, _value, _base);
}

/**
 * @brief Reads a short.
 *
 * @param[in]     _first  the text.
 * @param[in]     _last   its end.
 * @param[in,out] _value  receives the integer, if one was read.
 * @param[in]     _base   the base, from 2 to 36.
 * @return where reading stopped, and the error.
 */
RE_STD_CONSTEXPR_CPP14 RE_STD_INLINE
from_chars_result
from_chars(
    const char* _first,
    const char* _last,
    short&      _value,
    int         _base = 10
) RE_STD_NOEXCEPT
{
    return internal::charconv_read_integer(_first, _last, _value, _base);
}

/**
 * @brief Reads an unsigned short.
 *
 * @param[in]     _first  the text.
 * @param[in]     _last   its end.
 * @param[in,out] _value  receives the integer, if one was read.
 * @param[in]     _base   the base, from 2 to 36.
 * @return where reading stopped, and the error.
 */
RE_STD_CONSTEXPR_CPP14 RE_STD_INLINE
from_chars_result
from_chars(
    const char*     _first,
    const char*     _last,
    unsigned short& _value,
    int             _base = 10
) RE_STD_NOEXCEPT
{
    return internal::charconv_read_integer(_first, _last, _value, _base);
}

/**
 * @brief Reads an int.
 *
 * @param[in]     _first  the text.
 * @param[in]     _last   its end.
 * @param[in,out] _value  receives the integer, if one was read.
 * @param[in]     _base   the base, from 2 to 36.
 * @return where reading stopped, and the error.
 */
RE_STD_CONSTEXPR_CPP14 RE_STD_INLINE
from_chars_result
from_chars(
    const char* _first,
    const char* _last,
    int&        _value,
    int         _base = 10
) RE_STD_NOEXCEPT
{
    return internal::charconv_read_integer(_first, _last, _value, _base);
}

/**
 * @brief Reads an unsigned int.
 *
 * @param[in]     _first  the text.
 * @param[in]     _last   its end.
 * @param[in,out] _value  receives the integer, if one was read.
 * @param[in]     _base   the base, from 2 to 36.
 * @return where reading stopped, and the error.
 */
RE_STD_CONSTEXPR_CPP14 RE_STD_INLINE
from_chars_result
from_chars(
    const char*   _first,
    const char*   _last,
    unsigned int& _value,
    int           _base = 10
) RE_STD_NOEXCEPT
{
    return internal::charconv_read_integer(_first, _last, _value, _base);
}

/**
 * @brief Reads a long.
 *
 * @param[in]     _first  the text.
 * @param[in]     _last   its end.
 * @param[in,out] _value  receives the integer, if one was read.
 * @param[in]     _base   the base, from 2 to 36.
 * @return where reading stopped, and the error.
 */
RE_STD_CONSTEXPR_CPP14 RE_STD_INLINE
from_chars_result
from_chars(
    const char* _first,
    const char* _last,
    long&       _value,
    int         _base = 10
) RE_STD_NOEXCEPT
{
    return internal::charconv_read_integer(_first, _last, _value, _base);
}

/**
 * @brief Reads an unsigned long.
 *
 * @param[in]     _first  the text.
 * @param[in]     _last   its end.
 * @param[in,out] _value  receives the integer, if one was read.
 * @param[in]     _base   the base, from 2 to 36.
 * @return where reading stopped, and the error.
 */
RE_STD_CONSTEXPR_CPP14 RE_STD_INLINE
from_chars_result
from_chars(
    const char*    _first,
    const char*    _last,
    unsigned long& _value,
    int            _base = 10
) RE_STD_NOEXCEPT
{
    return internal::charconv_read_integer(_first, _last, _value, _base);
}

#if RE_STD_HAS_LONG_LONG

RE_STD_LONG_LONG_DIAG_PUSH

/**
 * @brief Reads a long long.
 *
 * @param[in]     _first  the text.
 * @param[in]     _last   its end.
 * @param[in,out] _value  receives the integer, if one was read.
 * @param[in]     _base   the base, from 2 to 36.
 * @return where reading stopped, and the error.
 */
RE_STD_CONSTEXPR_CPP14 RE_STD_INLINE
from_chars_result
from_chars(
    const char* _first,
    const char* _last,
    long long&  _value,
    int         _base = 10
) RE_STD_NOEXCEPT
{
    return internal::charconv_read_integer(_first, _last, _value, _base);
}

/**
 * @brief Reads an unsigned long long.
 *
 * @param[in]     _first  the text.
 * @param[in]     _last   its end.
 * @param[in,out] _value  receives the integer, if one was read.
 * @param[in]     _base   the base, from 2 to 36.
 * @return where reading stopped, and the error.
 */
RE_STD_CONSTEXPR_CPP14 RE_STD_INLINE
from_chars_result
from_chars(
    const char*         _first,
    const char*         _last,
    unsigned long long& _value,
    int                 _base = 10
) RE_STD_NOEXCEPT
{
    return internal::charconv_read_integer(_first, _last, _value, _base);
}

RE_STD_LONG_LONG_DIAG_POP

#endif  // RE_STD_HAS_LONG_LONG

}  // re_std


#endif  // RE_STD_CHARCONV_FROM_CHARS_HPP
