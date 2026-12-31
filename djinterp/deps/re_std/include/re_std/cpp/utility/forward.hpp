/*******************************************************************************
* re_std [utility]                                                   forward.hpp
*
* perfect-forwarding cast utility:
*   Provides re_std::forward, the canonical cast used in forwarding
* references to preserve value category. Two overloads:
*
*     forward<T>(lvalue_ref) -> static_cast<T&&>(arg)        // lvalue overload
*     forward<T>(rvalue_ref) -> static_cast<T&&>(arg)        // rvalue overload
*
*   The rvalue overload static_asserts that T is not an lvalue
* reference; forwarding a real rvalue as an lvalue would produce a
* dangling reference.
*
*   Requires rvalue references (C++11+). On standards without rvalue
* references, no symbol is defined; callers must gate their use of
* re_std::forward on RE_STD_LANG_HAS_RVALUE_REFERENCES.
*
*   marked constexpr on C++11+ (single-statement bodies).
*
* HOW TO USE
* ----------
*   Include this header for re_std::forward, part of re_std's <utility>.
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
* path:      /include/re_std/cpp/utility/forward.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.04.30
*                                                            revised: 2026.12.21
*******************************************************************************/

#ifndef RE_STD_UTILITY_FORWARD_HPP
#define RE_STD_UTILITY_FORWARD_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_HAS_RVALUE_REFERENCES

#include "../type_traits/remove_reference.hpp"     // remove_reference
#include "../type_traits/is_lvalue_reference.hpp"  // is_lvalue_reference


namespace re_std
{

// =============================================================================
// FORWARD
// =============================================================================

/**
 * @brief Forwards an lvalue as an lvalue or an rvalue, as Type says.
 *
 * @param[in,out] _value  the object.
 * @return static_cast<Type&&>(_value).
 */
template<typename Type>
RE_STD_CONSTEXPR
Type&&
forward(
    typename remove_reference<Type>::type& _value
) noexcept
{
    return static_cast<Type&&>(_value);
}

/**
 * @brief Forwards an rvalue.
 *
 * @param[in] _value  the object.
 * @pre    Type is not an lvalue reference: checked, as forwarding an rvalue as
 *         an lvalue would dangle.
 * @return static_cast<Type&&>(_value).
 */
template<typename Type>
RE_STD_CONSTEXPR
Type&&
forward(
    typename remove_reference<Type>::type&& _value
) noexcept
{
    static_assert(!is_lvalue_reference<Type>::value,
                  "re_std::forward: cannot forward an rvalue as an lvalue");

    return static_cast<Type&&>(_value);
}

}  // re_std

#endif  // RE_STD_LANG_HAS_RVALUE_REFERENCES


#endif  // RE_STD_UTILITY_FORWARD_HPP
