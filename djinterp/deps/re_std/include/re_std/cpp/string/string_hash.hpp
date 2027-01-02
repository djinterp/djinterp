/*******************************************************************************
* re_std [string]                                                string_hash.hpp
*
* Strings hashed:
*   hash of a string gives what hash of a view of it gives, as the standard
* asks, and does so for a string with any allocator, as C++23 has it.
*
* HOW TO USE
* ----------
*   Include this header for re_std::hash of re_std's strings, part of re_std's
* <string>.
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
* path:      /include/re_std/cpp/string/string_hash.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.23
*                                                            revised: 2026.12.23
*******************************************************************************/

#ifndef RE_STD_STRING_HASH_HPP
#define RE_STD_STRING_HASH_HPP 1

// re_std
#include "../../config.hpp"                     // RE_STD_* configuration
#include "./basic_string.hpp"                   // basic_string
#include "../functional/hash.hpp"               // hash
#include "../string_view/string_view_hash.hpp"  // sv_hash_bytes

// std
#include <cstddef>  // size_t


namespace re_std
{

// hash<string>
//   struct: hashes a string of char by its characters, whatever its allocator.
template<typename Allocator>
struct hash< basic_string<char, char_traits<char>, Allocator> >
{
    /**
     * @brief Hashes a string.
     *
     * @param[in] _text  the string.
     * @return the hash that a view of it has.
     */
    std::size_t
    operator()(
        const basic_string<char, char_traits<char>, Allocator>& _text
    ) const RE_STD_NOEXCEPT
    {
        return internal::sv_hash_bytes(
            basic_string_view<char>(_text));
    }
};

// hash<wstring>
//   struct: hashes a string of wchar_t by its characters, whatever its
// allocator.
template<typename Allocator>
struct hash< basic_string<wchar_t, char_traits<wchar_t>, Allocator> >
{
    /**
     * @brief Hashes a string.
     *
     * @param[in] _text  the string.
     * @return the hash that a view of it has.
     */
    std::size_t
    operator()(
        const basic_string<wchar_t, char_traits<wchar_t>, Allocator>& _text
    ) const RE_STD_NOEXCEPT
    {
        return internal::sv_hash_bytes(
            basic_string_view<wchar_t>(_text));
    }
};

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// hash<u16string>
//   struct: hashes a string of char16_t by its characters, whatever its
// allocator.
template<typename Allocator>
struct hash< basic_string<char16_t, char_traits<char16_t>, Allocator> >
{
    /**
     * @brief Hashes a string.
     *
     * @param[in] _text  the string.
     * @return the hash that a view of it has.
     */
    std::size_t
    operator()(
        const basic_string<char16_t, char_traits<char16_t>, Allocator>& _text
    ) const RE_STD_NOEXCEPT
    {
        return internal::sv_hash_bytes(
            basic_string_view<char16_t>(_text));
    }
};

// hash<u32string>
//   struct: hashes a string of char32_t by its characters, whatever its
// allocator.
template<typename Allocator>
struct hash< basic_string<char32_t, char_traits<char32_t>, Allocator> >
{
    /**
     * @brief Hashes a string.
     *
     * @param[in] _text  the string.
     * @return the hash that a view of it has.
     */
    std::size_t
    operator()(
        const basic_string<char32_t, char_traits<char32_t>, Allocator>& _text
    ) const RE_STD_NOEXCEPT
    {
        return internal::sv_hash_bytes(
            basic_string_view<char32_t>(_text));
    }
};

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER

#if RE_STD_LANG_IS_CPP20_OR_HIGHER

// hash<u8string>
//   struct: hashes a string of char8_t by its characters, whatever its
// allocator.
template<typename Allocator>
struct hash< basic_string<char8_t, char_traits<char8_t>, Allocator> >
{
    /**
     * @brief Hashes a string.
     *
     * @param[in] _text  the string.
     * @return the hash that a view of it has.
     */
    std::size_t
    operator()(
        const basic_string<char8_t, char_traits<char8_t>, Allocator>& _text
    ) const RE_STD_NOEXCEPT
    {
        return internal::sv_hash_bytes(
            basic_string_view<char8_t>(_text));
    }
};

#endif  // RE_STD_LANG_IS_CPP20_OR_HIGHER

}  // re_std


#endif  // RE_STD_STRING_HASH_HPP
