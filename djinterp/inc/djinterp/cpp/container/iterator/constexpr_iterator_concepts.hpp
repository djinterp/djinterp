/*******************************************************************************
* djinterp [container]                           constexpr_iterator_concepts.hpp
*
* C++20 concepts for compile-time iterability.
*   C++20 concepts layered on top of the constexpr_iterator trait layer.
* Provides readable `requires` constraints for:
*     constexpr_iterable        - the umbrella concept
*     constexpr_begin_capable   - has constexpr_begin()
*     constexpr_end_capable     - has constexpr_end()
*     constexpr_iter_alias      - has nested constexpr_iterator
*   This header is intentionally thin: it does not re-implement detection. Each
* concept forwards to the corresponding public trait or variable template from
* constexpr_iterator_traits.hpp.
*   Portability. The whole header is a no-op when concepts are unavailable. On
* C++17 and earlier, callers should constrain templates with the underlying
* SFINAE traits directly (e.g. via std::enable_if on
* is_constexpr_iterable<Type>::value).
*
* HOW TO USE
* ----------
*   Include it and constrain a template with constexpr_iterable,
* constexpr_begin_capable, constexpr_end_capable or constexpr_iter_alias; each
* forwards to its trait in constexpr_iterator_traits.hpp.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. Below C++20 it is empty.
*
*
* requires:  C++17 <--> C++26
* path:      /inc/djinterp/cpp/container/iterator/constexpr_iterator_concepts.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.04.25
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  FEATURE GATE
    ------------
2.  METHOD-LEVEL CONCEPTS
    ---------------------
3.  TYPE-ALIAS CONCEPT
    ------------------
4.  AGGREGATE CONCEPT
    -----------------
*/

#ifndef DJINTERP_CONTAINER_ITERATOR_CONSTEXPR_ITERATOR_CONCEPTS_HPP
#define DJINTERP_CONTAINER_ITERATOR_CONSTEXPR_ITERATOR_CONCEPTS_HPP 1

// FLOOR, FOR NOW: below C++17 this file is empty, rather than an error (round
// 2's rule). The owner's ruling: compile at every level first; port down only
// where something needs it.
#include "../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP17_OR_HIGHER


// std
// djinterp
#include "../../djinterp.hpp"               // framework root
#include "./constexpr_iterator_traits.hpp"  // has_constexpr_begin_method,
                                            // has_constexpr_end_method,
                                            // has_constexpr_iteration


//==============================================================================
// 1.  FEATURE GATE
//==============================================================================
// Concepts are a C++20 language feature.  This entire header
// is empty in older standards; callers should fall back to
// SFINAE traits directly.

#if D_ENV_LANG_IS_CPP20_OR_HIGHER && D_ENV_CPP_FEATURE_LANG_CONCEPTS

NS_DJINTERP
NS_CONCEPTS


//==============================================================================
// 2.  METHOD-LEVEL CONCEPTS
//==============================================================================

// constexpr_begin_capable
//   concept: constrains types exposing a constexpr_begin() const member.
template<typename Type>
concept constexpr_begin_capable =
    has_constexpr_begin_method_v<clean_t<Type>>;

// constexpr_end_capable
//   concept: constrains types exposing a constexpr_end() const member.
template<typename Type>
concept constexpr_end_capable =
    has_constexpr_end_method_v<clean_t<Type>>;


//==============================================================================
// 3.  TYPE-ALIAS CONCEPT
//==============================================================================

// constexpr_iter_alias
//   concept: constrains types declaring a nested `DConstexprIterator` type
// alias.
template<typename Type>
concept constexpr_iter_alias =
    has_constexpr_iterator_alias_v<clean_t<Type>>;


//==============================================================================
// 4.  AGGREGATE CONCEPT
//==============================================================================

// constexpr_iterable
//   concept: the umbrella concept. A type is constexpr-iterable when it is
// iterable AND supports compile-time iteration (per is_constexpr_iterable).
template<typename Type>
concept constexpr_iterable =
    is_constexpr_iterable_v<clean_t<Type>>;

// has_constexpr_iteration_concept
//   concept: constrains types that expose any compile-time iteration entry
// point (alias OR begin/end pair).
template<typename Type>
concept has_constexpr_iteration_concept =
    has_constexpr_iteration_v<clean_t<Type>>;

NS_END  // concepts
NS_END  // djinterp

#endif  // C++20 + concepts

#endif  // floor, for now


#endif  // DJINTERP_CONTAINER_ITERATOR_CONSTEXPR_ITERATOR_CONCEPTS_HPP
