/*******************************************************************************
* re_std [concepts]                                           convertible_to.hpp
*
* convertible_to concept header:
*   From converts to To both implicitly and explicitly.
*
*   Both directions are required because they can disagree.  A type with an
* explicit conversion operator is static_cast-able but not implicitly
* convertible; a type with an implicit conversion whose result is ambiguous under
* static_cast is the reverse.  std requires both, so a template constrained on
* convertible_to can use either syntax without further checking.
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
*   Include this header for re_std::convertible_to, part of re_std's <concepts>;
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
* path:      /include/re_std/cpp/concepts/convertible_to.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.08.13
*                                                            revised: 2026.12.25
*******************************************************************************/

#ifndef RE_STD_CONCEPTS_CONVERTIBLE_TO_HPP
#define RE_STD_CONCEPTS_CONVERTIBLE_TO_HPP 1

// re_std — the language-tier probe, and nothing else, before the gate
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP20_OR_HIGHER

// re_std
#include "../type_traits/type_traits.hpp"  // is_convertible
#include "../utility/declval.hpp"          // declval


namespace re_std
{

// convertible_to
//   concept: From is both implicitly and explicitly convertible to To.
template<typename From,
         typename To>
concept convertible_to
    =  is_convertible<From, To>::value
    && requires { static_cast<To>(declval<From>()); };

}  // re_std
#endif  // RE_STD_LANG_IS_CPP20_OR_HIGHER


#endif  // RE_STD_CONCEPTS_CONVERTIBLE_TO_HPP
