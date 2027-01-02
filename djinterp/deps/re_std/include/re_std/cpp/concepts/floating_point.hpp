/*******************************************************************************
* re_std [concepts]                                           floating_point.hpp
*
* floating_point concept header:
*   Type is a floating-point type.
*
* A direct trait forward; nothing subtle here.
*
*   C++20 ONLY - AND THAT IS NOT A GAP.
*   `concept` is a core language keyword with no builtin behind it, so unlike
* re_std's intrinsic-backed traits there is nothing to detect and nothing to
* back-port.  Below C++20 this header is EMPTY rather than degraded: a concept
* that does not exist cannot give a wrong answer, and naming one is an
* immediate, localised compile error.  Test RE_STD_LANG_IS_CPP20_OR_HIGHER, or
* use the trait-shaped equivalents in re_std::type_traits, which reach C++98.
*
* HOW TO USE
* ----------
*   Include this header for re_std::floating_point, part of re_std's <concepts>;
* it needs C++20 or later.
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
* requires:  C++20 <--> C++26
* path:      /include/re_std/cpp/concepts/floating_point.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.08.13
*                                                            revised: 2026.12.21
*******************************************************************************/

#ifndef RE_STD_CONCEPTS_FLOATING_POINT_HPP
#define RE_STD_CONCEPTS_FLOATING_POINT_HPP 1

// re_std — the language-tier probe, and nothing else, before the gate
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP20_OR_HIGHER

// re_std
#include "../type_traits/type_traits.hpp"  // is_floating_point


namespace re_std
{

// floating_point
//   concept: Type is a floating-point type.
template<typename Type>
concept floating_point = is_floating_point<Type>::value;

}  // re_std
#endif  // RE_STD_LANG_IS_CPP20_OR_HIGHER


#endif  // RE_STD_CONCEPTS_FLOATING_POINT_HPP
