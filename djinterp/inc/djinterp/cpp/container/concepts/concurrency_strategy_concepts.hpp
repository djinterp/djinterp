/*******************************************************************************
* djinterp [container]                         concurrency_strategy_concepts.hpp
*
* C++20 concepts for the concurrency strategy axis.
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
*   Include it and constrain a template with concurrent_container,
* locked_container, cow_container and the rest; each is exactly its trait in
* concurrency_strategy_traits.hpp, whose ::value and _v forms serve below C++20.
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
* path:      /inc/djinterp/cpp/container/concepts/concurrency_strategy_concepts.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.07.14
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  THE TWO ENDS
    ------------
2.  THE STRATEGIES
    --------------
3.  EDGES
    -----
*/

#ifndef DJINTERP_CONTAINER_CONCEPTS_CONCURRENCY_STRATEGY_CONCEPTS_HPP
#define DJINTERP_CONTAINER_CONCEPTS_CONCURRENCY_STRATEGY_CONCEPTS_HPP 1

// FLOOR, FOR NOW: below C++17 this file is empty, rather than an error (round
// 2's rule). The owner's ruling: compile at every level first; port down only
// where something needs it.
#include "../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP17_OR_HIGHER

// djinterp
#include "../../djinterp.hpp"                         // framework root
#include "../traits/concurrency_strategy_traits.hpp"  // the wrapped traits

#if D_ENV_LANG_IS_CPP20_OR_HIGHER && D_ENV_CPP_FEATURE_LANG_CONCEPTS


NS_DJINTERP


//==============================================================================
// 1.  THE TWO ENDS
//==============================================================================

// concurrent_container
//   concept: safe under concurrent use by SOME strategy - the umbrella the
// six below refine.
template<typename Type>
concept concurrent_container =
    is_concurrent_container_v<clean_t<Type>>;

// sequentially_accessed_container
//   concept: NO concurrency strategy: single-threaded use only. Named this
// way, not `sequential_container`, because that name is already a CONTAINER in
// this framework (sequential_container.hpp) and a concept sharing it would
// collide in the same namespace.
template<typename Type>
concept sequentially_accessed_container =
    is_unsynchronized_container_v<clean_t<Type>>;


//==============================================================================
// 2.  THE STRATEGIES
//==============================================================================

// locked_container
//   concept: guarded by a lock - it exposes read_lock() / write_lock().
template<typename Type>
concept locked_container =
    is_locked_container_v<clean_t<Type>>;

// atomic_container
//   concept: element access is atomic - no lock, no snapshot.
template<typename Type>
concept atomic_container =
    is_atomic_container_v<clean_t<Type>>;

// cow_container
//   concept: copy-on-write: readers see an immutable snapshot, writers copy.
template<typename Type>
concept cow_container =
    is_cow_container_v<clean_t<Type>>;

// rcu_container
//   concept: read-copy-update: readers never block, reclamation waits for a
// grace period.
template<typename Type>
concept rcu_container =
    is_rcu_container_v<clean_t<Type>>;

// hazard_container
//   concept: hazard-pointer protected: readers publish what they are holding
// so it is not reclaimed under them.
template<typename Type>
concept hazard_container =
    is_hazard_container_v<clean_t<Type>>;


//==============================================================================
// 3.  EDGES
//==============================================================================

// synchronized_container
//   concept: synchronized by SOME mechanism - locked, atomic, or otherwise.
template<typename Type>
concept synchronized_container =
    is_synchronized_container_v<clean_t<Type>>;

// vacuously_concurrent_container
//   concept: safe under concurrency because there is nothing to race ON - an
// immutable container needs no strategy, and saying it 'has' one would be a
// category error. This is why is_concurrent is not simply 'declares a
// strategy'.
template<typename Type>
concept vacuously_concurrent_container =
    is_vacuously_concurrent_v<clean_t<Type>>;

NS_END  // djinterp

#endif  // D_ENV_LANG_IS_CPP20_OR_HIGHER && D_ENV_CPP_FEATURE_LANG_CONCEPTS

#endif  // floor, for now


#endif  // DJINTERP_CONTAINER_CONCEPTS_CONCURRENCY_STRATEGY_CONCEPTS_HPP
