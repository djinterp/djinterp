/*******************************************************************************
* djinterp [container]                     concurrency_strategy_tag_concepts.hpp
*
* C++20 concepts for the concurrency-strategy tags and protections.
*   The concepts add no policy. Each is exactly its trait, spelled so it can
* constrain a template instead of gating one through enable_if. The trait stays
* the single source of truth.
*   Names. meta/concepts.hpp already owns the general type-level concepts (the
* `_c` family), and constexpr_iterator_concepts.hpp the constexpr-iteration
* ones; neither is duplicated here. Where an obvious name is otherwise taken,
* the concept takes a form that cannot collide - a concept and a class of one
* name in one namespace is a hard redeclaration.
*   Portability. Gated on C++20 + concepts. Below that the header is empty and
* callers use the `::value` / `_v` forms directly.
*
* HOW TO USE
* ----------
*   Include it and constrain a template with StrategyTagged, COWProtected,
* RCUProtected, HazardProtected and the rest; each reads a member type that
* sync/concurrency_strategy_tags.hpp names.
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
* requires:  C++20 <--> C++26
* path:      /inc/djinterp/cpp/container/concepts/concurrency_strategy_tag_concepts.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.07.14
*                                                            revised: 2026.12.28
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  SELF-DECLARED STRATEGY
    ----------------------
2.  PROTECTION CONTRACTS (the reclamation a strategy owes)
    ------------------------------------------------------
*/

#ifndef DJINTERP_CONTAINER_CONCEPTS_CONCURRENCY_STRATEGY_TAG_CONCEPTS_HPP
#define DJINTERP_CONTAINER_CONCEPTS_CONCURRENCY_STRATEGY_TAG_CONCEPTS_HPP 1

// djinterp
#include "../../djinterp.hpp"                        // framework root
#include "../../meta/concepts.hpp"                   // D_CONCEPT_HAS_TYPE
#include "../../sync/concurrency_strategy_tags.hpp"  // the strategy tags named

#if D_ENV_LANG_IS_CPP20_OR_HIGHER && D_ENV_CPP_FEATURE_LANG_CONCEPTS


NS_DJINTERP


//==============================================================================
// 1.  SELF-DECLARED STRATEGY
//==============================================================================

// StrategyTagged
//   concept: carries a concurrency_strategy_tag - it names its own
// synchronization strategy, and the trait system reads it directly instead of
// probing structurally. This is the fast path; a type that does not tag is
// classified by what it exposes.
D_CONCEPT_HAS_TYPE(StrategyTagged,
                   concurrency_strategy_tag)


//==============================================================================
// 2.  PROTECTION CONTRACTS (the reclamation a strategy owes)
//==============================================================================

// COWProtected
//   concept: exposes a cow_state_type - copy-on-write: readers hold an
// immutable snapshot, writers copy. The reclamation obligation is the
// snapshot's own lifetime.
D_CONCEPT_HAS_TYPE(COWProtected,
                   cow_state_type)

// RCUProtected
//   concept: exposes an rcu_protected_type - read-copy-update: readers never
// block, and a freed cell waits for a grace period, because under concurrency
// 'unlinked' does not imply 'unreachable by every agent'.
D_CONCEPT_HAS_TYPE(RCUProtected,
                   rcu_protected_type)

// HazardProtected
//   concept: exposes a hazard_domain_type - hazard pointers: a reader
// publishes what it holds so that cell is not reclaimed under it. A different
// answer to the same reclamation question RCU answers with epochs.
D_CONCEPT_HAS_TYPE(HazardProtected,
                   hazard_domain_type)

NS_END  // djinterp

#endif  // D_ENV_LANG_IS_CPP20_OR_HIGHER && D_ENV_CPP_FEATURE_LANG_CONCEPTS


#endif  // DJINTERP_CONTAINER_CONCEPTS_CONCURRENCY_STRATEGY_TAG_CONCEPTS_HPP
