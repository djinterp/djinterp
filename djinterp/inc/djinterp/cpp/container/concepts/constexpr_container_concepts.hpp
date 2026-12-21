/*******************************************************************************
* djinterp [container]                          constexpr_container_concepts.hpp
*
* C++20 concepts for the compile-time end of the lifetime axis.
*   The concepts add no policy. Each is exactly its trait, spelled so it can
* constrain a template instead of gating one through enable_if. The trait stays
* the single source of truth; if a classification is wrong, it is wrong in one
* place. That is the whole point of generating these rather than restating the
* detection logic in `requires` clauses.
*   Portability. Gated on C++20 + concepts. Below that the header is empty and
* callers use the `::value` / `_v` forms directly - which is why nothing else in
* the framework may depend on these concepts.
*
* HOW TO USE
* ----------
*   Include it and constrain a template with constexpr_container,
* runtime_container, compile_time_sized_container and the rest; each is exactly
* its trait in constexpr_container_traits.hpp, whose ::value and _v forms serve
* below C++20.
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
* path:      /inc/djinterp/cpp/container/concepts/constexpr_container_concepts.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.07.14
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  LIFETIME
    --------
2.  SIGNALS
    -------
*/

#ifndef DJINTERP_CONTAINER_CONCEPTS_CONSTEXPR_CONTAINER_CONCEPTS_HPP
#define DJINTERP_CONTAINER_CONCEPTS_CONSTEXPR_CONTAINER_CONCEPTS_HPP 1

// FLOOR, FOR NOW: below C++17 this file is empty, rather than an error (round
// 2's rule). The owner's ruling: compile at every level first; port down only
// where something needs it.
#include "../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP17_OR_HIGHER

// djinterp
#include "../../djinterp.hpp"                        // framework root
#include "../traits/constexpr_container_traits.hpp"  // DSizeLifetime

#if D_ENV_LANG_IS_CPP20_OR_HIGHER && D_ENV_CPP_FEATURE_LANG_CONCEPTS


NS_DJINTERP


//==============================================================================
// 1.  LIFETIME
//==============================================================================

// constexpr_container
//   concept: usable in constant evaluation - BOTH the size and every
// component value are fixed by the program text. That conjunction is the
// lattice MEET of the two lifetimes, not a coincidence of two checks.
template<typename Type>
concept constexpr_container =
    is_constexpr_container_v<clean_t<Type>>;

// runtime_container
//   concept: the explicit negation - a DYNAMIC lifetime. Spelled out so a
// pair of requires-clauses can be disjoint rather than one being `!`.
template<typename Type>
concept runtime_container =
    is_not_constexpr_container_v<clean_t<Type>>;


//==============================================================================
// 2.  SIGNALS
//==============================================================================

// constexpr_tagged_container
//   concept: carries the opt-in `is_constexpr_container` alias - an explicit
// claim of static-lifetime capability, which outranks the structural probes.
template<typename Type>
concept constexpr_tagged_container =
    has_constexpr_container_tag_v<clean_t<Type>>;

// compile_time_sized_container
//   concept: its SIZE is compile-time-expressible, whether or not its CONTENTS
// are. array<std::string, N> is this and is not constexpr_container - which
// is exactly why the two are separate concepts.
template<typename Type>
concept compile_time_sized_container =
    is_compile_time(DSizeLifetime<clean_t<Type>>::value);

NS_END  // djinterp

#endif  // D_ENV_LANG_IS_CPP20_OR_HIGHER && D_ENV_CPP_FEATURE_LANG_CONCEPTS

#endif  // floor, for now


#endif  // DJINTERP_CONTAINER_CONCEPTS_CONSTEXPR_CONTAINER_CONCEPTS_HPP
