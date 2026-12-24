/*******************************************************************************
* djinterp [container]           concurrency_strategy_traits_tests_signature.cpp
*
*   Section 6 - the strategy -> signature table, the convenience projections,
* and the progress-grade shorthands.  The seven tag fixtures select the seven
* rows cleanly.  Defines the "signature" block.
*
*
* requires:  C++20
* path:      /tests/djinterp/cpp/container/sync/concurrency_strategy_traits_tests_signature.cpp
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

// tests_signature_none_locked
//   Verifies the none and locked rows of the signature table in full.
//   Tests the following:
//   - none: sequential / sequential / swmr / inconsistent / none
//   - locked: blocking / blocking / mwmr / snapshot / individual
bool tests_signature_none_locked()
{
    D_CS_CHECK(concurrency_signature_of_v<DTagNone>.m_read_progress ==
               DConcurrencyProgress::sequential);
    D_CS_CHECK(concurrency_signature_of_v<DTagNone>.m_write_progress ==
               DConcurrencyProgress::sequential);
    D_CS_CHECK(concurrency_signature_of_v<DTagNone>.m_arity ==
               DConcurrencyArity::swmr);
    D_CS_CHECK(concurrency_signature_of_v<DTagNone>.m_iteration ==
               DIterationConsistency::inconsistent);
    D_CS_CHECK(concurrency_signature_of_v<DTagNone>.m_reclamation ==
               DReclamationObligation::none);

    D_CS_CHECK(concurrency_signature_of_v<DTagLocked>.m_read_progress ==
               DConcurrencyProgress::blocking);
    D_CS_CHECK(concurrency_signature_of_v<DTagLocked>.m_write_progress ==
               DConcurrencyProgress::blocking);
    D_CS_CHECK(concurrency_signature_of_v<DTagLocked>.m_arity ==
               DConcurrencyArity::mwmr);
    D_CS_CHECK(concurrency_signature_of_v<DTagLocked>.m_iteration ==
               DIterationConsistency::snapshot);
    D_CS_CHECK(concurrency_signature_of_v<DTagLocked>.m_reclamation ==
               DReclamationObligation::individual);
    return true;
}

// tests_signature_cow_rcu
//   Verifies the cow and rcu rows in full - the two wait-free-reader
//   strategies, which differ on the writer side and on reclamation.
//   Tests the following:
//   - cow: wait_free / lock_free / swmr / snapshot / reference_count
//   - rcu: wait_free / blocking / swmr / weakly_consistent / grace_period
bool tests_signature_cow_rcu()
{
    D_CS_CHECK(concurrency_signature_of_v<DTagCow>.m_read_progress ==
               DConcurrencyProgress::wait_free);
    D_CS_CHECK(concurrency_signature_of_v<DTagCow>.m_write_progress ==
               DConcurrencyProgress::lock_free);
    D_CS_CHECK(concurrency_signature_of_v<DTagCow>.m_arity ==
               DConcurrencyArity::swmr);
    D_CS_CHECK(concurrency_signature_of_v<DTagCow>.m_iteration ==
               DIterationConsistency::snapshot);
    D_CS_CHECK(concurrency_signature_of_v<DTagCow>.m_reclamation ==
               DReclamationObligation::reference_count);

    D_CS_CHECK(concurrency_signature_of_v<DTagRcu>.m_read_progress ==
               DConcurrencyProgress::wait_free);
    D_CS_CHECK(concurrency_signature_of_v<DTagRcu>.m_write_progress ==
               DConcurrencyProgress::blocking);
    D_CS_CHECK(concurrency_signature_of_v<DTagRcu>.m_arity ==
               DConcurrencyArity::swmr);
    D_CS_CHECK(concurrency_signature_of_v<DTagRcu>.m_iteration ==
               DIterationConsistency::weakly_consistent);
    D_CS_CHECK(concurrency_signature_of_v<DTagRcu>.m_reclamation ==
               DReclamationObligation::grace_period);
    return true;
}

// tests_signature_atomic_hazard
//   Verifies the atomic and hazard rows - both lock-free MWMR, differing
//   only on the reclamation obligation.
//   Tests the following:
//   - atomic: lock_free / lock_free / mwmr / weakly_consistent / none
//   - hazard: lock_free / lock_free / mwmr / weakly_consistent / hazard
bool tests_signature_atomic_hazard()
{
    D_CS_CHECK(concurrency_signature_of_v<DTagAtomic>.m_read_progress ==
               DConcurrencyProgress::lock_free);
    D_CS_CHECK(concurrency_signature_of_v<DTagAtomic>.m_write_progress ==
               DConcurrencyProgress::lock_free);
    D_CS_CHECK(concurrency_signature_of_v<DTagAtomic>.m_arity ==
               DConcurrencyArity::mwmr);
    D_CS_CHECK(concurrency_signature_of_v<DTagAtomic>.m_iteration ==
               DIterationConsistency::weakly_consistent);
    D_CS_CHECK(concurrency_signature_of_v<DTagAtomic>.m_reclamation ==
               DReclamationObligation::none);

    D_CS_CHECK(concurrency_signature_of_v<DTagHazard>.m_read_progress ==
               DConcurrencyProgress::lock_free);
    D_CS_CHECK(concurrency_signature_of_v<DTagHazard>.m_write_progress ==
               DConcurrencyProgress::lock_free);
    D_CS_CHECK(concurrency_signature_of_v<DTagHazard>.m_arity ==
               DConcurrencyArity::mwmr);
    D_CS_CHECK(concurrency_signature_of_v<DTagHazard>.m_iteration ==
               DIterationConsistency::weakly_consistent);
    D_CS_CHECK(concurrency_signature_of_v<DTagHazard>.m_reclamation ==
               DReclamationObligation::hazard);
    return true;
}

// tests_signature_hybrid
//   Verifies the hybrid row - the conservative meet reported when no single
//   signature is exact.
//   Tests the following:
//   - hybrid: blocking / blocking / mwmr / weakly_consistent / individual
bool tests_signature_hybrid()
{
    D_CS_CHECK(concurrency_signature_of_v<DTagHybrid>.m_read_progress ==
               DConcurrencyProgress::blocking);
    D_CS_CHECK(concurrency_signature_of_v<DTagHybrid>.m_write_progress ==
               DConcurrencyProgress::blocking);
    D_CS_CHECK(concurrency_signature_of_v<DTagHybrid>.m_arity ==
               DConcurrencyArity::mwmr);
    D_CS_CHECK(concurrency_signature_of_v<DTagHybrid>.m_iteration ==
               DIterationConsistency::weakly_consistent);
    D_CS_CHECK(concurrency_signature_of_v<DTagHybrid>.m_reclamation ==
               DReclamationObligation::individual);
    return true;
}

// tests_signature_projections
//   Verifies the five convenience projections read back the corresponding
//   field of concurrency_signature_of - the projection templates themselves.
//   Tests the following:
//   - read/write_progress_of, arity_of, iteration_of, reclamation_of == the
//     matching signature field, on representative strategies
bool tests_signature_projections()
{
    D_CS_CHECK(read_progress_of_v<DTagCow> ==
               concurrency_signature_of_v<DTagCow>.m_read_progress);
    D_CS_CHECK(write_progress_of_v<DTagCow> ==
               concurrency_signature_of_v<DTagCow>.m_write_progress);
    D_CS_CHECK(concurrency_arity_of_v<DTagAtomic> ==
               concurrency_signature_of_v<DTagAtomic>.m_arity);
    D_CS_CHECK(iteration_consistency_of_v<DTagLocked> ==
               concurrency_signature_of_v<DTagLocked>.m_iteration);
    D_CS_CHECK(reclamation_obligation_of_v<DTagHazard> ==
               concurrency_signature_of_v<DTagHazard>.m_reclamation);

    // and a couple of concrete projected values, for good measure
    D_CS_CHECK(read_progress_of_v<DTagRcu> ==
               DConcurrencyProgress::wait_free);
    D_CS_CHECK(reclamation_obligation_of_v<DTagCow> ==
               DReclamationObligation::reference_count);
    return true;
}

// tests_signature_shorthands
//   Verifies the three progress-grade shorthands across every strategy.
//   Tests the following:
//   - is_lock_free_container_v: true for cow, atomic, hazard; false otherwise
//     (rcu is excluded - its writer side is blocking)
//   - is_wait_free_reader_container_v: true for cow and rcu only
//   - offers_snapshot_iteration_v: true for locked and cow only
bool tests_signature_shorthands()
{
    // both sides at least lock-free
    D_CS_CHECK(is_lock_free_container_v<DTagCow>);
    D_CS_CHECK(is_lock_free_container_v<DTagAtomic>);
    D_CS_CHECK(is_lock_free_container_v<DTagHazard>);
    D_CS_CHECK(!is_lock_free_container_v<DTagRcu>);
    D_CS_CHECK(!is_lock_free_container_v<DTagLocked>);
    D_CS_CHECK(!is_lock_free_container_v<DTagNone>);
    D_CS_CHECK(!is_lock_free_container_v<DTagHybrid>);

    // wait-free readers
    D_CS_CHECK(is_wait_free_reader_container_v<DTagCow>);
    D_CS_CHECK(is_wait_free_reader_container_v<DTagRcu>);
    D_CS_CHECK(!is_wait_free_reader_container_v<DTagAtomic>);
    D_CS_CHECK(!is_wait_free_reader_container_v<DTagLocked>);
    D_CS_CHECK(!is_wait_free_reader_container_v<DTagNone>);

    // snapshot iteration
    D_CS_CHECK(offers_snapshot_iteration_v<DTagLocked>);
    D_CS_CHECK(offers_snapshot_iteration_v<DTagCow>);
    D_CS_CHECK(!offers_snapshot_iteration_v<DTagRcu>);
    D_CS_CHECK(!offers_snapshot_iteration_v<DTagAtomic>);
    D_CS_CHECK(!offers_snapshot_iteration_v<DTagNone>);
    return true;
}

NS_END  // testing
NS_END  // djinterp


#endif  // D_ENV_LANG_IS_CPP17_OR_HIGHER
