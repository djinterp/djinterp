/*******************************************************************************
* re_std [string_view]                                      string_view_hash.hpp
*
* string_view hash support header:
*   re_std::hash specialisations for the five view aliases. Per the
* standard, hashing a string_view yields the same value as hashing the
* equivalent basic_string — but re_std::string does not exist yet, so
* these specialisations are self-contained: a simple polynomial roll
* over the character units. The value is therefore stable within re_std
* but is NOT required to agree with any std::hash<std::string_view>.
*
*   PORTABILITY:
*   C++98 and up (std added these specialisations in C++17 — a back-
* port). The char16_t / char32_t specialisations follow their types from
* C++11, and the char8_t / u8string_view one is gated on C++20.
*
*   DEPENDENCIES:
*   ../functional/hash.hpp for the primary re_std::hash template that
* these specialise, plus the view aliases from this module.
*
* HOW TO USE
* ----------
*   Include this header for re_std::hash, part of re_std's <string_view>.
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
* path:      /include/re_std/cpp/string_view/string_view_hash.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.06.04
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  INTERNAL: VIEW HASH ROLL
    ------------------------
2.  SPECIALISATIONS
    ---------------
*/

#ifndef RE_STD_STRING_VIEW_HASH_HPP
#define RE_STD_STRING_VIEW_HASH_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

// re_std
#include "./basic_string_view.hpp"     // basic_string_view
#include "./string_view_typedefs.hpp"  // string_view, wstring_view,
                                       // u16string_view, u32string_view
#include "../functional/hash.hpp"      // hash


// std (fundamental types only)
// std
#include <cstddef>  // size_t

namespace re_std
{


//==============================================================================
// 1.  INTERNAL: VIEW HASH ROLL
//==============================================================================

namespace internal
{

    /**
     * @brief Hashes the character units of _v: a polynomial roll, each widened
     *        through its unsigned type so the high bit never extends the sign.
     *
     * @note    Self-contained, so <string_view> needs no run-time hash beyond
     *          re_std::hash's primary template.
     *
     * @param[in] _v  the view.
     * @return the hash.
     */
    template<typename CharT,
             typename Traits>
    inline
    std::size_t
    sv_hash_bytes(
        basic_string_view<CharT, Traits> _v
    ) RE_STD_NOEXCEPT
    {
        std::size_t h = static_cast<std::size_t>(1469598103u);
        for (std::size_t i = 0; i < _v.size(); ++i)
        {
            h = h * static_cast<std::size_t>(131u)
                + static_cast<std::size_t>(static_cast<unsigned long>(_v[i]));
        }

        return h;
    }

}  // internal


//==============================================================================
// 2.  SPECIALISATIONS
//==============================================================================

// hash<string_view>
//   struct: hashes a string_view by its characters.
template<>
struct hash<string_view>
{
    /**
     * @brief Hashes a string_view by its characters.
     *
     * @param[in] _v  the view.
     * @return the hash of _v's characters.
     */
    std::size_t operator()(
        string_view _v
    ) const RE_STD_NOEXCEPT
    {
        return internal::sv_hash_bytes(_v);
    }
};

// hash<wstring_view>
//   struct: hashes a wstring_view by its characters.
template<>
struct hash<wstring_view>
{
    /**
     * @brief Hashes a wstring_view by its characters.
     *
     * @param[in] _v  the view.
     * @return the hash of _v's characters.
     */
    std::size_t operator()(
        wstring_view _v
    ) const RE_STD_NOEXCEPT
    {
        return internal::sv_hash_bytes(_v);
    }
};

#if RE_STD_LANG_IS_CPP11_OR_HIGHER
// hash<u16string_view>
//   struct: hashes a u16string_view by its characters.
template<>
struct hash<u16string_view>
{
    /**
     * @brief Hashes a u16string_view by its characters.
     *
     * @param[in] _v  the view.
     * @return the hash of _v's characters.
     */
    std::size_t operator()(
        u16string_view _v
    ) const RE_STD_NOEXCEPT
    {
        return internal::sv_hash_bytes(_v);
    }
};

// hash<u32string_view>
//   struct: hashes a u32string_view by its characters.
template<>
struct hash<u32string_view>
{
    /**
     * @brief Hashes a u32string_view by its characters.
     *
     * @param[in] _v  the view.
     * @return the hash of _v's characters.
     */
    std::size_t operator()(
        u32string_view _v
    ) const RE_STD_NOEXCEPT
    {
        return internal::sv_hash_bytes(_v);
    }
};
#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER

#if RE_STD_LANG_IS_CPP20_OR_HIGHER
// hash<u8string_view>
//   struct: hashes a u8string_view by its characters (C++20).
template<>
struct hash<u8string_view>
{
    /**
     * @brief Hashes a u8string_view by its characters.
     *
     * @param[in] _v  the view.
     * @return the hash of _v's characters.
     */
    std::size_t operator()(
        u8string_view _v
    ) const noexcept
    {
        return internal::sv_hash_bytes(_v);
    }
};
#endif  // RE_STD_LANG_IS_CPP20_OR_HIGHER

}  // re_std


#endif  // RE_STD_STRING_VIEW_HASH_HPP
