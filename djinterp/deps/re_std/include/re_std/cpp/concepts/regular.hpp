/*******************************************************************************
* re_std [concepts]                                                  regular.hpp
*
* regular concept header:
*   Type is semiregular and equality-comparable.
*
*   Stepanov's regular type: copyable, default-constructible, and comparable
* for equality.  This is the concept most generic containers actually want.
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
*   Include this header for re_std::regular, part of re_std's <concepts>; it
* needs C++20 or later.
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
* path:      /include/re_std/cpp/concepts/regular.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.08.13
*                                                            revised: 2026.12.21
*******************************************************************************/

#ifndef RE_STD_CONCEPTS_REGULAR_HPP
#define RE_STD_CONCEPTS_REGULAR_HPP 1

// re_std — the language-tier probe, and nothing else, before the gate
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP20_OR_HIGHER

// re_std
#include "../type_traits/type_traits.hpp"  // type_traits
#include "semiregular.hpp"                 // semiregular
#include "equality_comparable.hpp"         // equality_comparable


namespace re_std
{

// regular
//   concept: Type is semiregular and equality_comparable.
template<typename Type>
concept regular = semiregular<Type> && equality_comparable<Type>;

}  // re_std
#endif  // RE_STD_LANG_IS_CPP20_OR_HIGHER


#endif  // RE_STD_CONCEPTS_REGULAR_HPP
