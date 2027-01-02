/*******************************************************************************
* re_std [functional]                                       unwrap_ref_decay.hpp
*
* unwrap_ref_decay class header:
* trait: composition of `decay` and `unwrap_reference`.
*   First decays `Type` (strips refs / cv / array-to-pointer / function-
* to-pointer), then if the decayed result is a `reference_wrapper<U>`,
* unwraps it to `U&`. This is the canonical "what does `make_pair` /
* `make_tuple` infer for an arg of type `Type`?" computation since
* C++20.
*
* HOW TO USE
* ----------
*   Include this header for re_std::unwrap_ref_decay and
* re_std::unwrap_ref_decay_t, part of re_std's <functional> and of its
* <type_traits>.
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
* path:      /include/re_std/cpp/functional/unwrap_ref_decay.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.07
*                                                            revised: 2026.12.25
*******************************************************************************/

#ifndef RE_STD_FUNCTIONAL_UNWRAP_REF_DECAY_HPP
#define RE_STD_FUNCTIONAL_UNWRAP_REF_DECAY_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_HAS_RVALUE_REFERENCES

#include "../type_traits/decay.hpp"  // decay
#include "./unwrap_reference.hpp"    // unwrap_reference


namespace re_std
{

// unwrap_ref_decay
//   trait: yields unwrap_reference_t<decay_t<T>>.
template<typename Type>
struct unwrap_ref_decay
    : unwrap_reference<typename decay<Type>::type>
{};

#if RE_STD_LANG_HAS_ALIAS_TEMPLATES

template<typename Type>
using unwrap_ref_decay_t = typename unwrap_ref_decay<Type>::type;

#endif

}  // re_std
#endif // RE_STD_LANG_HAS_RVALUE_REFERENCES


#endif  // RE_STD_FUNCTIONAL_UNWRAP_REF_DECAY_HPP
