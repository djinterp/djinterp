/*******************************************************************************
* re_std [array]                                                   array_get.hpp
*
* array get header:
*   Provides the four value-category overloads of re_std::get<I>(array):
*
*     get<I>(      array<T, N>&  )  ->       T&
*     get<I>(const array<T, N>&  )  -> const T&
*     get<I>(      array<T, N>&& )  ->       T&&
*     get<I>(const array<T, N>&& )  -> const T&&
*
*   The C++11–C++17 standard required only the lvalue overloads; the
* rvalue overloads were added in C++11 as well per [array.tuple]. The
* const-rvalue overload arrived later. All four are provided here on
* C++11+; on C++98/03 only the two lvalue overloads ship (no rvalue
* references).
*
*   CONSTEXPR:
*   - C++11: not constexpr (constexpr function bodies were restricted
*     to a single return statement, and the return type — Type& — could
*     not be returned through a constexpr function under the C++11
*     implicit-const rule).
*   - C++14+: constexpr (LWG 2185 — same easement that made the
*     const overloads of array's accessors constexpr).
*
*   BOUNDS CHECK:
*   Index is statically checked via static_assert (C++11+) or a
* compile-time array-of-zero trick on C++98/03. Indices outside
* [0, Size) are diagnosed at instantiation time, matching std's
* static_assert behaviour.
*
* HOW TO USE
* ----------
*   Include this header for re_std::get, part of re_std's <array>.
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
* path:      /include/re_std/cpp/array/array_get.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): TBA                                             created: 2026.05.19
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  GET<I>(ARRAY) — LVALUE OVERLOADS
    --------------------------------
2.  GET<I>(ARRAY) — RVALUE OVERLOADS (C++11+)
    -----------------------------------------
*/

#ifndef RE_STD_ARRAY_GET_HPP
#define RE_STD_ARRAY_GET_HPP 1

// FROM C++98: re_std::array is C++98's now (array.hpp), and get<I>
// with it; the rvalue overloads stay C++11's.
#include "../../config.hpp"  // RE_STD_* configuration

// std
#include <cstddef>  // size_t
// re_std
#include "./array.hpp"  // array, storage_type, ptr


namespace re_std
{


//==============================================================================
// 1.  GET<I>(ARRAY) — LVALUE OVERLOADS
//==============================================================================
// available on every tier. C++14+ constexpr.

/**
 * @brief Returns the Index-th element of _a.
 *
 * @param[in,out] _a  the array.
 * @pre    Index < Size, checked at compile time.
 * @return a reference to the Index-th element.
 */
template<std::size_t Index,
         typename Type,
         std::size_t Size>
RE_STD_CONSTEXPR_CPP14
Type&
get(
    array<Type, Size>& _a
) RE_STD_NOEXCEPT
{
#if RE_STD_LANG_IS_CPP11_OR_HIGHER
    static_assert(Index < Size,
                  "re_std::get<I>(array): I out of bounds");
#endif
    return array<Type, Size>::storage_type::ptr(_a.m_elems)[Index];
}

/**
 * @brief Returns the Index-th element of a const _a.
 *
 * @param[in] _a  the array.
 * @pre    Index < Size, checked at compile time.
 * @return a const reference to the Index-th element.
 */
template<std::size_t Index,
         typename Type,
         std::size_t Size>
RE_STD_CONSTEXPR_CPP14
Type const&
get(
    array<Type, Size> const& _a
) RE_STD_NOEXCEPT
{
#if RE_STD_LANG_IS_CPP11_OR_HIGHER
    static_assert(Index < Size,
                  "re_std::get<I>(array): I out of bounds");
#endif
    return array<Type, Size>::storage_type::ptr(_a.m_elems)[Index];
}


//==============================================================================
// 2.  GET<I>(ARRAY) — RVALUE OVERLOADS (C++11+)
//==============================================================================
// gated on rvalue references. The non-const-rvalue overload moves;
// the const-rvalue overload is rarely useful but standardised since
// C++17 LWG 2485 (and back-ported here unconditionally for C++11+).

#if RE_STD_LANG_HAS_RVALUE_REFERENCES

/**
 * @brief Returns the Index-th element of an rvalue _a, for the caller to move
 *        from.
 *
 * @param[in] _a  the array.
 * @pre    Index < Size, checked at compile time.
 * @return an rvalue reference to the Index-th element.
 */
template<std::size_t Index,
         typename Type,
         std::size_t Size>
RE_STD_CONSTEXPR_CPP14
Type&&
get(
    array<Type, Size>&& _a
) RE_STD_NOEXCEPT
{
    static_assert(Index < Size,
                  "re_std::get<I>(array): I out of bounds");

    return static_cast<Type&&>(
        array<Type, Size>::storage_type::ptr(_a.m_elems)[Index]);
}

/**
 * @brief Returns the Index-th element of a const rvalue _a (LWG 2485, back to
 *        C++11).
 *
 * @param[in] _a  the array.
 * @pre    Index < Size, checked at compile time.
 * @return a const rvalue reference to the Index-th element.
 */
template<std::size_t Index,
         typename Type,
         std::size_t Size>
RE_STD_CONSTEXPR_CPP14
Type const&&
get(
    array<Type, Size> const&& _a
) RE_STD_NOEXCEPT
{
    static_assert(Index < Size,
                  "re_std::get<I>(array): I out of bounds");

    return static_cast<Type const&&>(
        array<Type, Size>::storage_type::ptr(_a.m_elems)[Index]);
}

#endif  // RE_STD_LANG_HAS_RVALUE_REFERENCES

}  // re_std


#endif  // RE_STD_ARRAY_GET_HPP
