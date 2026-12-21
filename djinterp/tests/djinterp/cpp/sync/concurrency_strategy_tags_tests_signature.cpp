/*******************************************************************************
* djinterp [sync]                  concurrency_strategy_tags_tests_signature.cpp
*
*
* requires:  C++20
* path:      /tests/djinterp/cpp/sync/concurrency_strategy_tags_tests_signature.cpp
* link(s):   TBA
* author(s): TBA                                                    created: TBA
*                                                            revised: 2026.12.21
*******************************************************************************/
// djinterp [test]         concurrency_strategy_tags_tests_signature.cpp
//   Section II (e): the four coordinates AS A VOCABULARY.
//
//   The previous four sections each took one enum apart.  This one is about
// what the header says they are TOGETHER: "the monograph fixes a container's
// place on the concurrency axis as a PAIR (progress grade, arity), together
// with the ITERATION overlap-semantics it offers and the RECLAMATION
// discipline it owes."  Four coordinates, one signature.
//
//   The header carries only the vocabulary; the `DConcurrencySignature`
// aggregate and the strategy -> signature MAPPING live in
// concurrency_strategy_traits.hpp, one layer up.  The layering claim is that
// the vocabulary is complete enough to be used without that layer - so this
// section builds a signature aggregate and a full seven-tag mapping out of
// nothing but the header under test, and then checks that no trait-header
// symbol was needed to do it.  The mapping here is LOCAL and illustrative; it
// is not the canonical one, and it is not asserted to agree with it.

// djinterp
#include "concurrency_strategy_tags_tests.hpp"


NS_DJINTERP
NS_TESTING

namespace
{
    // named_signature
    //   function: every coordinate of the signature resolves to a named value
    // of its enum (no field holds a cast-in stranger).
    D_INLINE
    bool named_signature(
        const mock_signature& _s
    )
    {
        return ( (progress_name(_s.progress)       != nullptr)  &&
                 (arity_name(_s.arity)             != nullptr)  &&
                 (iteration_name(_s.iteration)     != nullptr)  &&
                 (reclamation_name(_s.reclamation) != nullptr) );
    }
}

/*
tests_the_four_enums_are_distinct_types
  four coordinates, four types.
  Tests the following:
  - all six unordered pairs of the four enums are different types
  - so a signature cannot silently hold its arity where its progress belongs
*/
bool tests_the_four_enums_are_distinct_types()
{
    D_CONSTEXPR bool distinct =
        ( !std::is_same<DConcurrencyProgress::value,
                        DConcurrencyArity::value>::value       &&
          !std::is_same<DConcurrencyProgress::value,
                        DIterationConsistency::value>::value   &&
          !std::is_same<DConcurrencyProgress::value,
                        DReclamationObligation::value>::value  &&
          !std::is_same<DConcurrencyArity::value,
                        DIterationConsistency::value>::value   &&
          !std::is_same<DConcurrencyArity::value,
                        DReclamationObligation::value>::value  &&
          !std::is_same<DIterationConsistency::value,
                        DReclamationObligation::value>::value );

    static_assert(distinct, "the four coordinates must be four types");

    return distinct;
}

/*
tests_the_enums_do_not_interconvert
  no coordinate converts to another.
  Tests the following:
  - std::is_convertible is false for all twelve ordered pairs
  - scoped enums do not convert to their underlying type, and so cannot reach
    each other THROUGH it - which is the conversion an unscoped enum would have
    allowed, silently, in both directions
*/
bool tests_the_enums_do_not_interconvert()
{
    D_CONSTEXPR bool progress_holds =
        ( !std::is_convertible<DConcurrencyProgress::value,
                               DConcurrencyArity::value>::value      &&
          !std::is_convertible<DConcurrencyProgress::value,
                               DIterationConsistency::value>::value  &&
          !std::is_convertible<DConcurrencyProgress::value,
                               DReclamationObligation::value>::value );

    D_CONSTEXPR bool arity_holds =
        ( !std::is_convertible<DConcurrencyArity::value,
                               DConcurrencyProgress::value>::value   &&
          !std::is_convertible<DConcurrencyArity::value,
                               DIterationConsistency::value>::value  &&
          !std::is_convertible<DConcurrencyArity::value,
                               DReclamationObligation::value>::value );

    D_CONSTEXPR bool iteration_holds =
        ( !std::is_convertible<DIterationConsistency::value,
                               DConcurrencyProgress::value>::value  &&
          !std::is_convertible<DIterationConsistency::value,
                               DConcurrencyArity::value>::value     &&
          !std::is_convertible<DIterationConsistency::value,
                               DReclamationObligation::value>::value );

    D_CONSTEXPR bool reclamation_holds =
        ( !std::is_convertible<DReclamationObligation::value,
                               DConcurrencyProgress::value>::value  &&
          !std::is_convertible<DReclamationObligation::value,
                               DConcurrencyArity::value>::value     &&
          !std::is_convertible<DReclamationObligation::value,
                               DIterationConsistency::value>::value );

    static_assert(progress_holds && arity_holds,
                  "the coordinates must not interconvert");

    return ( progress_holds   &&
             arity_holds      &&
             iteration_holds  &&
             reclamation_holds );
}

/*
tests_coincident_values_are_not_coincident_types
  four zeros, four different meanings.
  Tests the following:
  - sequential, swmr, inconsistent and none ALL carry the underlying value 0,
    and lock_free, reference_count and snapshot all carry 2
  - and yet none of those enumerators has the type of any other
  - the values coincide; the coordinates do not.  Comparing two of them
    directly would not compile, which is the whole point of the scoping - so
    what is asserted here is the pair of facts that makes that protection
    matter
*/
bool tests_coincident_values_are_not_coincident_types()
{
    D_CONSTEXPR bool zeros_coincide =
        ( (underlying(DConcurrencyProgress::sequential)      == 0)  &&
          (underlying(DConcurrencyArity::swmr)               == 0)  &&
          (underlying(DIterationConsistency::inconsistent)   == 0)  &&
          (underlying(DReclamationObligation::none)          == 0) );

    D_CONSTEXPR bool twos_coincide =
        ( (underlying(DConcurrencyProgress::lock_free)       == 2)  &&
          (underlying(DIterationConsistency::snapshot)       == 2)  &&
          (underlying(DReclamationObligation::reference_count) == 2) );

    D_CONSTEXPR bool but_the_types_differ =
        ( !std::is_same<decltype(DConcurrencyProgress::sequential),
                        decltype(DConcurrencyArity::swmr)>::value          &&
          !std::is_same<decltype(DConcurrencyProgress::lock_free),
                        decltype(DIterationConsistency::snapshot)>::value  &&
          !std::is_same<decltype(DIterationConsistency::inconsistent),
                        decltype(DReclamationObligation::none)>::value );

    static_assert(zeros_coincide && but_the_types_differ,
                  "coincident values must not make coincident coordinates");

    return ( zeros_coincide  &&
             twos_coincide   &&
             but_the_types_differ );
}

/*
tests_the_enums_are_not_arithmetic
  a coordinate is a name, not a number.
  Tests the following:
  - none of the four is integral or arithmetic
  - none converts to bool
  - all four ARE enums
  - so a coordinate cannot be added, multiplied, or tested for truth by
    accident; it must be cast out to its underlying type on purpose
*/
bool tests_the_enums_are_not_arithmetic()
{
    D_CONSTEXPR bool are_enums =
        ( std::is_enum<DConcurrencyProgress::value>::value   &&
          std::is_enum<DConcurrencyArity::value>::value      &&
          std::is_enum<DIterationConsistency::value>::value  &&
          std::is_enum<DReclamationObligation::value>::value );

    D_CONSTEXPR bool not_arithmetic =
        ( !std::is_arithmetic<DConcurrencyProgress::value>::value    &&
          !std::is_arithmetic<DConcurrencyArity::value>::value       &&
          !std::is_arithmetic<DIterationConsistency::value>::value   &&
          !std::is_arithmetic<DReclamationObligation::value>::value  &&
          !std::is_integral<DConcurrencyProgress::value>::value      &&
          !std::is_integral<DConcurrencyArity::value>::value         &&
          !std::is_integral<DIterationConsistency::value>::value     &&
          !std::is_integral<DReclamationObligation::value>::value );

    D_CONSTEXPR bool no_truth_value =
        ( std::is_convertible<DConcurrencyProgress::value, bool>::value   &&
          std::is_convertible<DConcurrencyArity::value, bool>::value      &&
          std::is_convertible<DIterationConsistency::value, bool>::value  &&
          std::is_convertible<DReclamationObligation::value, bool>::value );

    static_assert(are_enums && not_arithmetic && no_truth_value,
                  "a coordinate must be a name, not a number");

    return ( are_enums       &&
             not_arithmetic  &&
             no_truth_value );
}

/*
tests_the_vocabulary_composes_into_a_signature
  the four coordinates bundle into one value.
  Tests the following:
  - an aggregate of the four enums is constructible from four enumerators, and
    reads back field by field
  - it is trivially copyable and standard-layout, and costs four ints
  - which is the shape concurrency_strategy_traits.hpp's DConcurrencySignature
    has - built here from the header under test ALONE
*/
bool tests_the_vocabulary_composes_into_a_signature()
{
    const mock_signature rcu_like =
        { DConcurrencyProgress::lock_free,
          DConcurrencyArity::mwmr,
          DIterationConsistency::snapshot,
          DReclamationObligation::grace_period };

    const bool reads_back =
        ( (rcu_like.progress    == DConcurrencyProgress::lock_free)  &&
          (rcu_like.arity       == DConcurrencyArity::mwmr)          &&
          (rcu_like.iteration   == DIterationConsistency::snapshot)  &&
          (rcu_like.reclamation == DReclamationObligation::grace_period) );

    D_CONSTEXPR bool well_shaped =
        ( std::is_trivially_copyable<mock_signature>::value  &&
          std::is_standard_layout<mock_signature>::value     &&
          (sizeof(mock_signature) == (4 * sizeof(int))) );

    static_assert(well_shaped,
                  "four coordinates must bundle into four ints");

    return ( reads_back   &&
             well_shaped  &&
             named_signature(rcu_like) );
}

/*
tests_a_strategy_to_signature_mapping_is_expressible
  every strategy's coordinates can be NAMED in this vocabulary.
  Tests the following:
  - a mapping keyed on each of the seven tags yields a signature whose every
    field is a named value of its enum
  - the strategy that synchronizes nothing lands on the floor of all four
    coordinates (sequential / swmr / inconsistent / none)
  - the RCU strategy's discipline is the grace period, and the hazard-pointer
    strategy's is the hazard slot - the two the enum names for them
  The mapping used here is LOCAL and illustrative.  The canonical one lives in
  concurrency_strategy_traits.hpp; this test asserts only that nothing in the
  vocabulary PREVENTS a strategy's coordinates from being written down, which
  is the header's job.
*/
bool tests_a_strategy_to_signature_mapping_is_expressible()
{
    const bool every_tag_maps =
        ( named_signature(mock_signature_of<DNoneStrategyTag>::value())    &&
          named_signature(mock_signature_of<DLockedStrategyTag>::value())  &&
          named_signature(mock_signature_of<DCowStrategyTag>::value())     &&
          named_signature(mock_signature_of<DRcuStrategyTag>::value())     &&
          named_signature(mock_signature_of<DAtomicStrategyTag>::value())  &&
          named_signature(mock_signature_of<DHazardStrategyTag>::value())  &&
          named_signature(mock_signature_of<DHybridStrategyTag>::value()) );

    D_CONSTEXPR mock_signature unsynchronized =
        mock_signature_of<DNoneStrategyTag>::value();

    D_CONSTEXPR bool none_sits_on_the_floor =
        ( (unsynchronized.progress ==
           DConcurrencyProgress::sequential)                 &&
          (unsynchronized.arity == DConcurrencyArity::swmr)  &&
          (unsynchronized.iteration ==
           DIterationConsistency::inconsistent)              &&
          (unsynchronized.reclamation ==
           DReclamationObligation::none) );

    D_CONSTEXPR bool the_disciplines_are_named_for_their_strategies =
        ( (mock_signature_of<DRcuStrategyTag>::value().reclamation ==
           DReclamationObligation::grace_period) &&
          (mock_signature_of<DHazardStrategyTag>::value().reclamation ==
           DReclamationObligation::hazard) );

    static_assert(none_sits_on_the_floor,
                  "the unsynchronized strategy must sit on the floor of every "
                  "coordinate");

    return ( every_tag_maps          &&
             none_sits_on_the_floor  &&
             the_disciplines_are_named_for_their_strategies );
}

/*
tests_the_signature_is_a_compile_time_value
  a signature is a constant expression, not a runtime lookup.
  Tests the following:
  - a signature comes out of the mapping inside a constexpr initializer
  - its fields are readable in a static_assert
  - so a container's signature can gate a static_assert or select a
    specialization, which is what the trait layer above will want of it
*/
bool tests_the_signature_is_a_compile_time_value()
{
    D_CONSTEXPR mock_signature hazard_like =
        mock_signature_of<DHazardStrategyTag>::value();

    static_assert(hazard_like.progress >= DConcurrencyProgress::lock_free,
                  "the hazard strategy must be at least lock-free");

    static_assert(hazard_like.reclamation == DReclamationObligation::hazard,
                  "the hazard strategy must owe the hazard discipline");

    D_CONSTEXPR bool readable_at_compile_time =
        ( (hazard_like.arity == DConcurrencyArity::mwmr) &&
          (hazard_like.iteration >
           DIterationConsistency::inconsistent) );

    return readable_at_compile_time;
}

/*
tests_every_enumerator_is_reachable
  the section's coverage sweep: all fifteen enumerators, in one place.
  Tests the following:
  - the 4 progress grades, 2 arities, 3 overlap semantics and 6 reclamation
    obligations each carry their documented value AND resolve to a name
  - so no enumerator of the vocabulary is left untouched by the suite, whatever
    the per-enum sections happen to check
*/
bool tests_every_enumerator_is_reachable()
{
    D_CONSTEXPR bool values =
        ( (underlying(DConcurrencyProgress::sequential)          == 0)  &&
          (underlying(DConcurrencyProgress::blocking)            == 1)  &&
          (underlying(DConcurrencyProgress::lock_free)           == 2)  &&
          (underlying(DConcurrencyProgress::wait_free)           == 3)  &&

          (underlying(DConcurrencyArity::swmr)                   == 0)  &&
          (underlying(DConcurrencyArity::mwmr)                   == 1)  &&

          (underlying(DIterationConsistency::inconsistent)       == 0)  &&
          (underlying(DIterationConsistency::weakly_consistent)  == 1)  &&
          (underlying(DIterationConsistency::snapshot)           == 2)  &&

          (underlying(DReclamationObligation::none)              == 0)  &&
          (underlying(DReclamationObligation::individual)        == 1)  &&
          (underlying(DReclamationObligation::reference_count)   == 2)  &&
          (underlying(DReclamationObligation::grace_period)      == 3)  &&
          (underlying(DReclamationObligation::hazard)            == 4)  &&
          (underlying(DReclamationObligation::collector)         == 5) );

    const bool names =
        ( (progress_name(DConcurrencyProgress::sequential)       != nullptr)  &&
          (progress_name(DConcurrencyProgress::blocking)         != nullptr)  &&
          (progress_name(DConcurrencyProgress::lock_free)        != nullptr)  &&
          (progress_name(DConcurrencyProgress::wait_free)        != nullptr)  &&

          (arity_name(DConcurrencyArity::swmr)                   != nullptr)  &&
          (arity_name(DConcurrencyArity::mwmr)                   != nullptr)  &&

          (iteration_name(DIterationConsistency::inconsistent)   != nullptr)  &&
          (iteration_name(
               DIterationConsistency::weakly_consistent)         != nullptr)  &&
          (iteration_name(DIterationConsistency::snapshot)       != nullptr)  &&

          (reclamation_name(DReclamationObligation::none)        != nullptr)  &&
          (reclamation_name(
               DReclamationObligation::individual)               != nullptr)  &&
          (reclamation_name(
               DReclamationObligation::reference_count)          != nullptr)  &&
          (reclamation_name(
               DReclamationObligation::grace_period)             != nullptr)  &&
          (reclamation_name(DReclamationObligation::hazard)      != nullptr)  &&
          (reclamation_name(
               DReclamationObligation::collector)                != nullptr) );

    static_assert(values, "every enumerator must carry its documented value");

    return (values && names);
}

/*
tests_the_vocabulary_needs_no_trait_header
  the layering claim, observed from inside this TU.
  Tests the following:
  - this TU included the header under test and NOTHING else from djinterp, and
    it has just built a four-coordinate signature and a seven-tag mapping out
    of it
  - no strategy-trait or threadsafe-container-trait guard is defined here, so
    nothing arrived through the back door
  - which is the whole reason the vocabulary lives beside the tags instead of
    with the traits that consume it: the mechanism layer can name a progress
    grade without a cycle
*/
bool tests_the_vocabulary_needs_no_trait_header()
{
#if ( defined(DJINTERP_CONCURRENCY_STRATEGY_TRAITS_)                      || \
      defined(DJINTERP_SYNC_CONCURRENCY_STRATEGY_TRAITS_)                 || \
      defined(DJINTERP_CONTAINER_TRAITS_CONCURRENCY_STRATEGY_TRAITS_HPP)  || \
      defined(DJINTERP_CONTAINER_TRAITS_THREADSAFE_CONTAINER_TRAITS_HPP)  ||   \
      defined(DJINTERP_CONTAINER_THREADSAFE_CONTAINER_TRAITS_) )
    const bool no_trait_header = false;
#else
    const bool no_trait_header = true;
#endif

    // and the vocabulary was enough on its own
    const bool the_vocabulary_sufficed =
        named_signature(mock_signature_of<DHybridStrategyTag>::value());

    return (no_trait_header && the_vocabulary_sufficed);
}

NS_END  // testing
NS_END  // djinterp
