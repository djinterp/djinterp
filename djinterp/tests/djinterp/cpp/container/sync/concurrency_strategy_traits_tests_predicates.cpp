/*******************************************************************************
* djinterp [container]          concurrency_strategy_traits_tests_predicates.cpp
*
*   Section 4 - the five per-strategy predicates.  Each is checked on its tag
* path, on its structural path, and (where it matters) on the boundary where a
* related-but-different structure must NOT match.  Precedence gets its own
* test.  Defines the "predicates" block.
*
*
* requires:  C++20
* path:      /tests/djinterp/cpp/container/sync/concurrency_strategy_traits_tests_predicates.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.10.15
*                                                            revised: 2026.12.29
*******************************************************************************/

// FLOOR, FOR NOW: below C++17, concurrency_strategy_traits.hpp's floor,
// this unit is empty, as that header is.
#include "../../../../../inc/djinterp/env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP17_OR_HIGHER

#include "concurrency_strategy_traits_tests.hpp"  // the suite's declarations


NS_DJINTERP
NS_TESTING

// tests_predicates_locked
//   Verifies is_locked_container and its is_mutex_container synonym.  Locked-
//   by-structure needs a lock policy AND a lock method, so neither half alone
//   suffices.
//   Tests the following:
//   - the locked tag classifies as locked
//   - policy + read_lock(), policy + write_lock() classify as locked
//   - policy alone, or a lock method alone, do NOT
//   - is_mutex_container_v agrees with is_locked_container_v
bool tests_predicates_locked()
{
    D_CS_CHECK(is_locked_container_v<DTagLocked>);
    D_CS_CHECK(is_locked_container_v<DStLockedRw>);
    D_CS_CHECK(is_locked_container_v<DStLockedReadOnly>);
    D_CS_CHECK(is_locked_container_v<DStLockedWriteOnly>);

    D_CS_CHECK(!is_locked_container_v<DStPolicyNoMethod>);
    D_CS_CHECK(!is_locked_container_v<DStMethodNoPolicy>);
    D_CS_CHECK(!is_locked_container_v<DStPlain>);
    D_CS_CHECK(!is_locked_container_v<DTagCow>);

    // the mutex synonym is the same trait under another spelling
    D_CS_CHECK(is_mutex_container_v<DStLockedRw>);
    D_CS_CHECK(is_mutex_container_v<DStLockedRw> ==
               is_locked_container_v<DStLockedRw>);
    D_CS_CHECK(is_mutex_container_v<DStPlain> ==
               is_locked_container_v<DStPlain>);
    return true;
}

// tests_predicates_cow
//   Verifies is_cow_container over its tag and both structural arms.
//   Tests the following:
//   - the cow tag classifies as cow
//   - a cow_state_type alias, or a snapshot() method, classifies as cow
//   - unrelated structure and the empty type do NOT
bool tests_predicates_cow()
{
    D_CS_CHECK(is_cow_container_v<DTagCow>);
    D_CS_CHECK(is_cow_container_v<DStCowState>);
    D_CS_CHECK(is_cow_container_v<DStCowSnapshot>);

    D_CS_CHECK(!is_cow_container_v<DStPlain>);
    D_CS_CHECK(!is_cow_container_v<DStLockedRw>);
    D_CS_CHECK(!is_cow_container_v<DTagRcu>);
    return true;
}

// tests_predicates_rcu
//   Verifies is_rcu_container over its tag and both structural arms.
//   Tests the following:
//   - the rcu tag classifies as rcu
//   - an rcu_protected_type alias, or an epoch_counter_type alias, classifies
//     as rcu
//   - unrelated structure and the empty type do NOT
bool tests_predicates_rcu()
{
    D_CS_CHECK(is_rcu_container_v<DTagRcu>);
    D_CS_CHECK(is_rcu_container_v<DStRcuProtected>);
    D_CS_CHECK(is_rcu_container_v<DStRcuEpoch>);

    D_CS_CHECK(!is_rcu_container_v<DStPlain>);
    D_CS_CHECK(!is_rcu_container_v<DStCowState>);
    D_CS_CHECK(!is_rcu_container_v<DTagAtomic>);
    return true;
}

// tests_predicates_atomic
//   Verifies is_atomic_container over its tag and both structural arms.
//   Tests the following:
//   - the atomic tag classifies as atomic
//   - an atomic value_type, or a load(size_t) member, classifies as atomic
//   - a plain value_type and the empty type do NOT
bool tests_predicates_atomic()
{
    D_CS_CHECK(is_atomic_container_v<DTagAtomic>);
    D_CS_CHECK(is_atomic_container_v<st_atomic_value>);
    D_CS_CHECK(is_atomic_container_v<DStAtomicLoadat>);

    D_CS_CHECK(!is_atomic_container_v<st_value_plain>);
    D_CS_CHECK(!is_atomic_container_v<DStPlain>);
    D_CS_CHECK(!is_atomic_container_v<DTagHazard>);
    return true;
}

// tests_predicates_hazard
//   Verifies is_hazard_container over its tag and structural arm.
//   Tests the following:
//   - the hazard tag classifies as hazard
//   - a hazard_domain_type alias classifies as hazard
//   - unrelated structure and the empty type do NOT
bool tests_predicates_hazard()
{
    D_CS_CHECK(is_hazard_container_v<DTagHazard>);
    D_CS_CHECK(is_hazard_container_v<DStHazard>);

    D_CS_CHECK(!is_hazard_container_v<DStPlain>);
    D_CS_CHECK(!is_hazard_container_v<DStCowState>);
    D_CS_CHECK(!is_hazard_container_v<DTagLocked>);
    return true;
}

// tests_predicates_tag_precedence
//   Verifies that a declared tag is authoritative over incidental structure,
//   in both directions, and that an explicit none tag suppresses the
//   structural read entirely.
//   Tests the following:
//   - cow tag + full locked structure -> cow, and NOT locked
//   - locked tag + cow structure -> locked, and NOT cow
//   - none tag + cow structure -> neither cow nor locked (tag suppresses)
bool tests_predicates_tag_precedence()
{
    // cow tag wins over locked structure
    D_CS_CHECK(is_cow_container_v<DPrCowtagLockstruct>);
    D_CS_CHECK(!is_locked_container_v<DPrCowtagLockstruct>);

    // locked tag wins over cow structure
    D_CS_CHECK(is_locked_container_v<DPrLocktagCowstruct>);
    D_CS_CHECK(!is_cow_container_v<DPrLocktagCowstruct>);

    // an explicit none tag suppresses the cow structure
    D_CS_CHECK(!is_cow_container_v<DPrNonetagCowstruct>);
    D_CS_CHECK(!is_locked_container_v<DPrNonetagCowstruct>);
    return true;
}

NS_END  // testing
NS_END  // djinterp


#endif  // D_ENV_LANG_IS_CPP17_OR_HIGHER
