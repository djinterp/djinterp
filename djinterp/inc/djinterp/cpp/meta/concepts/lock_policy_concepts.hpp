/*******************************************************************************
* djinterp [meta]                                       lock_policy_concepts.hpp
*
* C++20 concepts for the lock-policy contract.
*   The contract is what sync/lock_policy.hpp's policies expose: a policy names
* its mutex_type, read_lock_type and write_lock_type, so the RAII guards can
* dispatch without naming a concrete mutex, and carries three bits - is_shared,
* is_timed and is_threadsafe. LockPolicy checks the three names;
* SharedLockPolicy, TimedLockPolicy and SynchronizingLockPolicy refine it by one
* bit each. The null policy is a LockPolicy but not a SynchronizingLockPolicy,
* which is what lets the same code compile with locking switched off.
*   Names. meta/concepts.hpp already owns the general type-level concepts (the
* `_c` family), and constexpr_iterator_concepts.hpp the constexpr-iteration
* ones; neither is duplicated here. Where an obvious name is otherwise taken,
* the concept takes a form that cannot collide - a concept and a class of one
* name in one namespace is a hard redeclaration.
*   Portability. Gated on C++20 + concepts. Below that the header declares
* nothing.
*
* HOW TO USE
* ----------
*   Include it and constrain a template on LockPolicy<P>, or on
* SharedLockPolicy<P>, TimedLockPolicy<P> or SynchronizingLockPolicy<P> where it
* needs that bit.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. Below C++20, or without concepts, it
* declares nothing.
*
*
* requires:  C++20 <--> C++26
* path:      /inc/djinterp/cpp/meta/concepts/lock_policy_concepts.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.07.14
*                                                            revised: 2026.12.28
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  THE POLICY CONTRACT
    -------------------
*/

#ifndef DJINTERP_META_CONCEPTS_LOCK_POLICY_CONCEPTS_HPP
#define DJINTERP_META_CONCEPTS_LOCK_POLICY_CONCEPTS_HPP 1

// djinterp
#include "../../djinterp.hpp"          // framework root
#include "../type_utility.hpp"         // clean_t
#include "../../sync/lock_policy.hpp"  // the policies these concepts describe

#if D_ENV_LANG_IS_CPP20_OR_HIGHER && D_ENV_CPP_FEATURE_LANG_CONCEPTS


NS_DJINTERP


//==============================================================================
// 1.  THE POLICY CONTRACT
//==============================================================================

// LockPolicy
// concept: a well-formed lock policy: it names its mutex_type, read_lock_type
// and write_lock_type, so the RAII guards can dispatch without ever naming a
// concrete mutex. The `_c` suffix follows meta/concepts.hpp, where the general
// type-level concepts live.
template<typename Type>
concept LockPolicy =
    requires {
        typename clean_t<Type>::mutex_type;
        typename clean_t<Type>::read_lock_type;
        typename clean_t<Type>::write_lock_type;
    };

// SharedLockPolicy
// concept: a policy that permits concurrent readers - is_shared. A
// reader/writer lock, as against a plain exclusive one.
template<typename Type>
concept SharedLockPolicy =
    ( LockPolicy<Type> &&
      clean_t<Type>::is_shared );

// TimedLockPolicy
// concept: a policy whose acquisition can time out - is_timed. The only kind a
// caller can wait on with a bound.
template<typename Type>
concept TimedLockPolicy =
    ( LockPolicy<Type> &&
      clean_t<Type>::is_timed );

// SynchronizingLockPolicy
// concept: a policy that actually synchronises - is_threadsafe. The null
// policy is a valid policy that is NOT this, which is exactly what lets the
// same code compile with locking switched off.
template<typename Type>
concept SynchronizingLockPolicy =
    ( LockPolicy<Type> &&
      clean_t<Type>::is_threadsafe );

NS_END  // djinterp

#endif  // D_ENV_LANG_IS_CPP20_OR_HIGHER && D_ENV_CPP_FEATURE_LANG_CONCEPTS


#endif  // DJINTERP_META_CONCEPTS_LOCK_POLICY_CONCEPTS_HPP
