/*******************************************************************************
* re_std [string]                                                 to_wstring.hpp
*
* Numbers written as wide strings:
*   to_wstring writes an integer in decimal digits, and a floating-point number
* too, as to_string.hpp says: with six digits after the point to C++23, and as
* the shortest text that reads back from C++26.
*
* HOW TO USE
* ----------
*   Include this header for re_std::to_wstring, part of re_std's <string>.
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
* path:      /include/re_std/cpp/string/to_wstring.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.23
*                                                            revised: 2026.12.23
*******************************************************************************/

#ifndef RE_STD_STRING_TO_WSTRING_HPP
#define RE_STD_STRING_TO_WSTRING_HPP 1

// re_std
#include "../../config.hpp"       // RE_STD_* configuration
#include "./string_typedefs.hpp"  // wstring
#include "./to_string.hpp"        // string_of_integer, string_of_floating


namespace re_std
{

/**
 * @brief Writes an int.
 *
 * @param[in] _value  the number.
 * @return its text.
 */
RE_STD_CONSTEXPR_CPP20 RE_STD_INLINE
wstring
to_wstring(
    int _value
)
{
    return internal::string_of_integer<wstring>(_value);
}

/**
 * @brief Writes an unsigned int.
 *
 * @param[in] _value  the number.
 * @return its text.
 */
RE_STD_CONSTEXPR_CPP20 RE_STD_INLINE
wstring
to_wstring(
    unsigned int _value
)
{
    return internal::string_of_integer<wstring>(_value);
}

/**
 * @brief Writes a long.
 *
 * @param[in] _value  the number.
 * @return its text.
 */
RE_STD_CONSTEXPR_CPP20 RE_STD_INLINE
wstring
to_wstring(
    long _value
)
{
    return internal::string_of_integer<wstring>(_value);
}

/**
 * @brief Writes an unsigned long.
 *
 * @param[in] _value  the number.
 * @return its text.
 */
RE_STD_CONSTEXPR_CPP20 RE_STD_INLINE
wstring
to_wstring(
    unsigned long _value
)
{
    return internal::string_of_integer<wstring>(_value);
}

#if RE_STD_HAS_LONG_LONG
RE_STD_LONG_LONG_DIAG_PUSH

/**
 * @brief Writes a long long.
 *
 * @param[in] _value  the number.
 * @return its text.
 */
RE_STD_CONSTEXPR_CPP20 RE_STD_INLINE
wstring
to_wstring(
    long long _value
)
{
    return internal::string_of_integer<wstring>(_value);
}

/**
 * @brief Writes an unsigned long long.
 *
 * @param[in] _value  the number.
 * @return its text.
 */
RE_STD_CONSTEXPR_CPP20 RE_STD_INLINE
wstring
to_wstring(
    unsigned long long _value
)
{
    return internal::string_of_integer<wstring>(_value);
}

RE_STD_LONG_LONG_DIAG_POP
#endif  // RE_STD_HAS_LONG_LONG

/**
 * @brief Writes a float.
 *
 * @param[in] _value  the number.
 * @return its text.
 */
RE_STD_CONSTEXPR_CPP20 RE_STD_INLINE
wstring
to_wstring(
    float _value
)
{
    return internal::string_of_floating<wstring>(_value);
}

/**
 * @brief Writes a double.
 *
 * @param[in] _value  the number.
 * @return its text.
 */
RE_STD_CONSTEXPR_CPP20 RE_STD_INLINE
wstring
to_wstring(
    double _value
)
{
    return internal::string_of_floating<wstring>(_value);
}

/**
 * @brief Writes a long double.
 *
 * @param[in] _value  the number.
 * @return its text.
 */
RE_STD_CONSTEXPR_CPP20 RE_STD_INLINE
wstring
to_wstring(
    long double _value
)
{
    return internal::string_of_floating<wstring>(_value);
}

}  // re_std


#endif  // RE_STD_STRING_TO_WSTRING_HPP
