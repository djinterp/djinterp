/*******************************************************************************
* re_std [string]                                            string_literals.hpp
*
* Strings written as literals:
*   "text"s is a string, nulls in it included: C++14's suffix, from C++11, where
* a suffix can be defined. The seconds of re_std's <chrono> have the same
* suffix, on numbers.
*
* HOW TO USE
* ----------
*   Include this header and say using namespace re_std::string_literals; for the
* suffix s, part of re_std's <string>.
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
* requires:  C++11 <--> C++26
* path:      /include/re_std/cpp/string/string_literals.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.23
*                                                            revised: 2026.12.23
*******************************************************************************/

#ifndef RE_STD_STRING_LITERALS_HPP
#define RE_STD_STRING_LITERALS_HPP 1

// re_std
#include "../../config.hpp"       // RE_STD_* configuration
#include "./string_typedefs.hpp"  // string, wstring, u16string, u32string,
                                  // u8string

// std
#include <cstddef>  // size_t

#if RE_STD_LANG_IS_CPP11_OR_HIGHER


namespace re_std
{

inline namespace literals
{
inline namespace string_literals
{

// the suffix has no underscore, as the standard's own have none, which
// compilers say of a program's; the space in `operator"" s` is C++11's
// spelling, which every later standard takes too
#if defined(__clang__)
    #pragma clang diagnostic push
    #pragma clang diagnostic ignored "-Wuser-defined-literals"
#elif defined(__GNUC__)
    #pragma GCC diagnostic push
    #pragma GCC diagnostic ignored "-Wliteral-suffix"
#endif

/**
 * @brief Makes a string of a literal.
 *
 * @param[in] _text   its characters.
 * @param[in] _count  how many, without the null.
 * @return the string.
 */
RE_STD_CONSTEXPR_CPP20 RE_STD_INLINE
string
operator"" s(
    const char* _text,
    std::size_t _count
)
{
    return string(_text,
                  _count);
}

/**
 * @brief Makes a wstring of a literal.
 *
 * @param[in] _text   its characters.
 * @param[in] _count  how many, without the null.
 * @return the string.
 */
RE_STD_CONSTEXPR_CPP20 RE_STD_INLINE
wstring
operator"" s(
    const wchar_t* _text,
    std::size_t    _count
)
{
    return wstring(_text,
                   _count);
}

/**
 * @brief Makes a u16string of a literal.
 *
 * @param[in] _text   its characters.
 * @param[in] _count  how many, without the null.
 * @return the string.
 */
RE_STD_CONSTEXPR_CPP20 RE_STD_INLINE
u16string
operator"" s(
    const char16_t* _text,
    std::size_t     _count
)
{
    return u16string(_text,
                     _count);
}

/**
 * @brief Makes a u32string of a literal.
 *
 * @param[in] _text   its characters.
 * @param[in] _count  how many, without the null.
 * @return the string.
 */
RE_STD_CONSTEXPR_CPP20 RE_STD_INLINE
u32string
operator"" s(
    const char32_t* _text,
    std::size_t     _count
)
{
    return u32string(_text,
                     _count);
}

#if RE_STD_LANG_IS_CPP20_OR_HIGHER

/**
 * @brief Makes a u8string of a literal.
 *
 * @param[in] _text   its characters.
 * @param[in] _count  how many, without the null.
 * @return the string.
 */
RE_STD_CONSTEXPR_CPP20 RE_STD_INLINE
u8string
operator"" s(
    const char8_t* _text,
    std::size_t    _count
)
{
    return u8string(_text,
                    _count);
}

#endif  // RE_STD_LANG_IS_CPP20_OR_HIGHER

#if defined(__clang__)
    #pragma clang diagnostic pop
#elif defined(__GNUC__)
    #pragma GCC diagnostic pop
#endif

}  // string_literals
}  // literals

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_STRING_LITERALS_HPP
