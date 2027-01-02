/*******************************************************************************
* re_std [concepts]                                        unsigned_integral.hpp
*
* unsigned_integral concept header:
*   Type is an unsigned integral type.
*
*   Defined as integral-and-not-signed rather than integral-and-is_unsigned so
* that it is exactly the complement of signed_integral over the integral types.
* The two spellings differ for bool, where is_signed and is_unsigned can both be
* surprising.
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
*   Include this header for re_std::unsigned_integral, part of re_std's
* <concepts>; it needs C++20 or later.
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
* path:      /include/re_std/cpp/concepts/unsigned_integral.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.08.13
*                                                            revised: 2026.12.21
*******************************************************************************/

#ifndef RE_STD_CONCEPTS_UNSIGNED_INTEGRAL_HPP
#define RE_STD_CONCEPTS_UNSIGNED_INTEGRAL_HPP 1

// re_std — the language-tier probe, and nothing else, before the gate
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP20_OR_HIGHER

// re_std
#include "../type_traits/type_traits.hpp"  // type_traits
#include "integral.hpp"                    // integral
#include "signed_integral.hpp"             // signed_integral


namespace re_std
{

// unsigned_integral
//   concept: Type is integral and not signed.
template<typename Type>
concept unsigned_integral = integral<Type> && !signed_integral<Type>;

}  // re_std
#endif  // RE_STD_LANG_IS_CPP20_OR_HIGHER


#endif  // RE_STD_CONCEPTS_UNSIGNED_INTEGRAL_HPP
