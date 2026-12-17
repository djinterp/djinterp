/*******************************************************************************
* djinterp [meta]                                               fixed_string.hpp
*
* A string literal as a structural type, usable as a C++20 NTTP.
*   fixed_string<N>: structural string-literal carrier suitable for use as a
* C++20 class-type NTTP. Raw const char[N] doesn't satisfy the structural-type
* constraints for NTTPs; fixed_string<N> does (public data, no user-provided
* assignment / move / destructor, no virtuals).
*   Lives in /meta because it is consumed by multiple unrelated subsystems
* (options, cli, ...) and belongs to neither. N includes the terminating null,
* matching the underlying array length of a string literal.
*
* HOW TO USE
* ----------
*   Include it and take a DFixedString (fixed_string<N>) as a template
* parameter, passing a string literal; in C++20 template<DFixedString S> deduces
* N, which counts the terminating null.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. Below C++17 it is empty.
*
*
* path:      /inc/djinterp/cpp/meta/fixed_string.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.24
*                                                            revised: 2026.12.15
*******************************************************************************/

#ifndef DJINTERP_META_FIXED_STRING_HPP
#define DJINTERP_META_FIXED_STRING_HPP 1

// THE MODULE FLOOR is C++17 (std::string_view), and below it this header is
// EMPTY rather than an error (README rule 5: a facility is absent from a
// level it cannot express). env comes first, as the floor reads it.
#include "../../env/env.h"  // D_ENV_LANG_IS_CPP17_OR_HIGHER
#if D_ENV_LANG_IS_CPP17_OR_HIGHER

// std
#include <cstddef>      // std::size_t
#include <string_view>  // std::string_view
// djinterp
#include "../djinterp.hpp"  // framework root


NS_DJINTERP

// DFixedString
//   helper: structural string-literal carrier for use as a C++20
// class-type NTTP.  Stores the literal byte-for-byte in a public
// data[] member so the type satisfies the structural-type rules.
template<std::size_t N>
struct DFixedString
{
    char m_data[N];

    constexpr
    DFixedString(
        const char (&_s)[N]
    )
    {
        for (std::size_t i = 0; i < N; ++i)
        {
            m_data[i] = _s[i];
        }
    }

    // c_str
    //   accessor: null-terminated C-string view of the payload.
    constexpr
    const char* c_str() const noexcept
    {
        return m_data;
    }

    // size
    //   accessor: payload length excluding the terminating null.
    constexpr
    std::size_t size() const noexcept
    {
        return N - 1;
    }

    // view
    //   accessor: string_view over the payload (no null included).
    // Constexpr so it composes into both compile-time and runtime
    // contexts without ceremony.
    constexpr
    std::string_view view() const noexcept
    {
        return std::string_view{m_data, N - 1};
    }
};

// old name, until 0.9.0-rc.1
template<std::size_t N>
using fixed_string = DFixedString<N>;

// deduction guide
template<std::size_t N>
DFixedString(
    const char (&)[N]
) -> DFixedString<N>;

NS_END  // djinterp

#endif  // D_ENV_LANG_IS_CPP17_OR_HIGHER

#endif  // DJINTERP_META_FIXED_STRING_HPP
