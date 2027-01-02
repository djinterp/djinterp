/*******************************************************************************
* re_std [utility]                                                   declval.hpp
*
* unevaluated-context value utility:
*   Provides re_std::declval<T>(), a declared-only function template
* that returns an "instance" of T usable inside unevaluated contexts
* (decltype, sizeof, noexcept). Never invoked at runtime; calling
* declval is ill-formed.
*
*   The return type is add_rvalue_reference<T>::type, which yields
* T&& for referenceable types and T (unchanged) for cv-qualified
* `void`. This means declval<void>() is well-formed and yields a
* prvalue of type void, matching the standard library.
*
*   Requires rvalue references (C++11+). On standards without rvalue
* references, no symbol is defined; callers must gate their use of
* re_std::declval on RE_STD_LANG_HAS_RVALUE_REFERENCES.
*
* HOW TO USE
* ----------
*   Include this header for re_std::declval, part of re_std's <utility>.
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
* path:      /include/re_std/cpp/utility/declval.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.04.30
*                                                            revised: 2026.12.21
*******************************************************************************/

#ifndef RE_STD_UTILITY_DECLVAL_HPP
#define RE_STD_UTILITY_DECLVAL_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_HAS_RVALUE_REFERENCES

#include "../type_traits/add_rvalue_reference.hpp"  // add_rvalue_reference


namespace re_std
{

// =============================================================================
// DECLVAL
// =============================================================================

/**
 * @brief Gives a value of Type in an unevaluated operand, without Type being
 *        constructible.
 *
 * @warning Declared only: odr-using it is ill-formed.
 *
 * @return a Type rvalue reference, in unevaluated operands only.
 */
template<typename Type>
typename add_rvalue_reference<Type>::type
declval() noexcept;

}  // re_std

#endif  // RE_STD_LANG_HAS_RVALUE_REFERENCES


#endif  // RE_STD_UTILITY_DECLVAL_HPP
