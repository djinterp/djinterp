/*******************************************************************************
* re_std [variant]                                         holds_alternative.hpp
*
* holds_alternative<T>(v) header:
*   Query: does variant v currently hold an alternative of type T?
* Requires T to appear EXACTLY ONCE in v's alternative list (the
* trait would be ambiguous otherwise — same rule std uses).
*
*     variant<int, string> v(42);
*     holds_alternative<int>(v)    -> true
*     holds_alternative<string>(v) -> false
*
* HOW TO USE
* ----------
*   Include this header for re_std::holds_alternative, part of re_std's
* <variant>; it needs C++11 or later.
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
* path:      /include/re_std/cpp/variant/holds_alternative.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): TBA                                             created: 2026.05.20
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  HOLDS_ALTERNATIVE
    -----------------
*/

#ifndef RE_STD_VARIANT_HOLDS_ALTERNATIVE_HPP
#define RE_STD_VARIANT_HOLDS_ALTERNATIVE_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

#include <cstddef>                     // size_t
#include "./variant.hpp"               // variant, T, index_of
#include "../type_traits/is_same.hpp"  // is_same


namespace re_std
{

namespace internal
{

    // va_count_of<T, Types...> — number of times T appears in Types.
    // Used to enforce the "exactly once" rule. Prefixed, as variant's other
    // helpers are (va_type_at): tuple_get.hpp's internal::count_of is a
    // different template, and sharing the name redefined it wherever
    // <tuple> and <variant> met.
    template<typename T,
             typename... Types>
    struct va_count_of;

    // va_count_of<T>
    //   trait: an empty pack holds T no times.
    template<typename T>
    struct va_count_of<T>
    {
        static const std::size_t value = 0;
    };

    // va_count_of<T, Head, Tail...>
    //   trait: the times T appears in Head and Tail....
    template<typename T,
             typename Head,
             typename... Tail>
    struct va_count_of<T, Head, Tail...>
    {
        static const std::size_t value =
            (re_std::is_same<T, Head>::value ? 1 : 0)
            + va_count_of<T, Tail...>::value;
    };

}  // internal


//==============================================================================
// 1.  HOLDS_ALTERNATIVE
//==============================================================================

/**
 * @brief Tests whether _v holds the alternative T.
 *
 * @param[in] _v  the variant.
 * @pre    T appears exactly once among Types, checked at compile time.
 * @return true when _v.index() is T's index.
 */
template<typename T,
         typename... Types>
bool
holds_alternative(
    variant<Types...> const& _v
) RE_STD_NOEXCEPT
{
    static_assert(internal::va_count_of<T, Types...>::value == 1,
                  "re_std::holds_alternative<T>: T must appear exactly once "
                  "in the variant's alternative list");

    return _v.index() == internal::index_of<T, Types...>::value;
}

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_VARIANT_HOLDS_ALTERNATIVE_HPP
