/*******************************************************************************
* re_std [utility]                                                      move.hpp
*
* rvalue cast utility:
*   Provides re_std::move, the canonical cast-to-rvalue-reference used
* to enable move construction and move assignment. Equivalent to
* static_cast<remove_reference<T>::type&&>(value).
*
*   Requires rvalue references (C++11+). On standards without rvalue
* references, no symbol is defined; callers must gate their use of
* re_std::move on RE_STD_LANG_HAS_RVALUE_REFERENCES.
*
*   marked constexpr on C++11+ (single-statement body).
*
* HOW TO USE
* ----------
*   Include this header for re_std::move, part of re_std's <utility>.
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
* path:      /include/re_std/cpp/utility/move.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.04.30
*                                                            revised: 2026.12.21
*******************************************************************************/

#ifndef RE_STD_UTILITY_MOVE_HPP
#define RE_STD_UTILITY_MOVE_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_HAS_RVALUE_REFERENCES

#include "../type_traits/remove_reference.hpp"  // remove_reference


namespace re_std
{

// =============================================================================
// MOVE
// =============================================================================

/**
 * @brief Casts _value to an rvalue, saying its resources may be taken.
 *
 * @param[in] _value  the object.
 * @return an rvalue reference to _value.
 */
template<typename Type>
RE_STD_CONSTEXPR
typename remove_reference<Type>::type&&
move(
    Type&& _value
) noexcept
{
    return static_cast<typename remove_reference<Type>::type&&>(_value);
}

}  // re_std

#endif  // RE_STD_LANG_HAS_RVALUE_REFERENCES


#endif  // RE_STD_UTILITY_MOVE_HPP
