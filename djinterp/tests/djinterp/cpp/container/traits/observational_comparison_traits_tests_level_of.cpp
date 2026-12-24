/*******************************************************************************
* djinterp [container]        observational_comparison_traits_tests_level_of.cpp
*
*
* requires:  C++20
* path:      /tests/djinterp/cpp/container/traits/observational_comparison_traits_tests_level_of.cpp
* link(s):   TBA
* author(s): TBA                                             created: 2026.10.15
*                                                            revised: 2026.12.29
*******************************************************************************/
// djinterp
#include "observational_comparison_traits_tests.hpp"  // the suite


NS_DJINTERP
NS_TESTING

// ===========================================================================
// III. The level a single type's interface resolves
// ===========================================================================
//   A cascade from finest to coarsest, which is the maximum over the
// completeness levels of the operations present - a finer operation subsumes
// the coarser, so reading the sequence also reads the bag, the set and the
// size.  Each rung has a fixture carrying the minimum interface that reaches
// it, and each STEP of the cascade has a fixture that satisfies two rungs so
// the order is pinned rather than assumed.

/*
tests_observational_level_of_cascade
  Verifies that each rung is reachable, on a fixture carrying the minimum
  interface for it.
  Tests the following:
  - all six outcomes: str, seq, bag, set, size and none
  - seq is reachable by EITHER route - a const iteration or a flat positional
    read - so the two are genuinely alternatives, not a conjunction
  - str is reachable without iteration and without size, so it rests on
    positional access and shape alone
  - none is what a type with no inspection surface resolves, and is also what a
    type whose whole surface is non-const resolves
*/
bool tests_observational_level_of_cascade()
{
    bool ok = true;

    // str - positional access into a nested shape
    D_OC_CHECK(observational_level_of<DOctHierarchicalIndexed>::value
                   == DObservationalLevel::str);

    // seq - by iteration
    D_OC_CHECK(observational_level_of<DOctIterableOnly>::value
                   == DObservationalLevel::seq);

    // seq - by a flat positional read, either operand
    D_OC_CHECK(observational_level_of<DOctSubscriptOnly>::value
                   == DObservationalLevel::seq);
    D_OC_CHECK(observational_level_of<DOctAtOnly>::value
                   == DObservationalLevel::seq);

    // bag - per-class counts
    D_OC_CHECK(observational_level_of<DOctCountOnly>::value
                   == DObservationalLevel::bag);

    // set - membership
    D_OC_CHECK(observational_level_of<DOctContainsOnly>::value
                   == DObservationalLevel::set);

    // size - equal size only
    D_OC_CHECK(observational_level_of<DOctSizeOnly>::value
                   == DObservationalLevel::size);

    // none
    D_OC_CHECK(observational_level_of<DOctBare>::value
                   == DObservationalLevel::none);
    D_OC_CHECK(observational_level_of<int>::value
                   == DObservationalLevel::none);
    D_OC_CHECK(observational_level_of<void>::value
                   == DObservationalLevel::none);

    // str needs neither iteration nor size
    D_OC_CHECK(   ( is_iterable_container<DOctHierarchicalIndexed>::value
                        == false )
               && ( has_size_member<DOctHierarchicalIndexed>::value
                        == false )
               && ( observational_level_of<DOctHierarchicalIndexed>::value
                        == DObservationalLevel::str ));

    // a wholly non-const surface observes nothing
    D_OC_CHECK(observational_level_of<DOctNonconstSubscript>::value
                   == DObservationalLevel::none);

    return ok;
}

/*
tests_observational_level_of_precedence
  Verifies the ORDER of the cascade, on fixtures that satisfy two rungs at
  once.  Each check names the step it pins, so a reordering of the cascade
  fails at the step that moved.
  Tests the following:
  - str beats seq: indexed access into a shape wins over the positional read it
    would otherwise supply
  - seq beats bag: iteration wins over count
  - bag beats set: count wins over contains
  - set beats size: contains wins over size
  - str requires BOTH conjuncts - shape without positional access falls to seq,
    and positional access without shape falls to seq, so neither alone reaches
    the finest rung
  - the shape signal contributes NOTHING on its own: a hierarchical container
    with neither positional access nor iteration lands wherever its remaining
    operations put it
  - the level equals the cascade re-derived term by term, on a carrier that
    lights every probe
*/
bool tests_observational_level_of_precedence()
{
    bool ok = true;

    // str beats seq
    D_OC_CHECK(   ( has_indexed_access<DOctNested>::value        == true )
               && ( is_iterable_container<DOctNested>::value     == true )
               && ( is_hierarchical_container<DOctNested>::value == true )
               && ( observational_level_of<DOctNested>::value
                        == DObservationalLevel::str ));

    // seq beats bag
    D_OC_CHECK(   ( is_iterable_container<DOctIterableAndCount>::value
                        == true )
               && ( has_count_member<DOctIterableAndCount>::value == true )
               && ( observational_level_of<DOctIterableAndCount>::value
                        == DObservationalLevel::seq ));

    // bag beats set
    D_OC_CHECK(   ( has_count_member<DOctCountAndContains>::value == true )
               && ( has_contains_member<DOctCountAndContains>::value
                        == true )
               && ( observational_level_of<DOctCountAndContains>::value
                        == DObservationalLevel::bag ));

    // set beats size
    D_OC_CHECK(   ( has_contains_member<DOctContainsAndSize>::value == true )
               && ( has_size_member<DOctContainsAndSize>::value     == true )
               && ( observational_level_of<DOctContainsAndSize>::value
                        == DObservationalLevel::set ));

    // str needs BOTH conjuncts - shape without positional access
    D_OC_CHECK(   ( is_hierarchical_container<DOctHierarchicalIterable>::value
                        == true )
               && ( has_indexed_access<DOctHierarchicalIterable>::value
                        == false )
               && ( observational_level_of<DOctHierarchicalIterable>::value
                        == DObservationalLevel::seq ));

    // ... and positional access without shape
    D_OC_CHECK(   ( has_indexed_access<DOctIndexedFlat>::value == true )
               && ( is_hierarchical_container<DOctIndexedFlat>::value
                        == false )
               && ( observational_level_of<DOctIndexedFlat>::value
                        == DObservationalLevel::seq ));

    // the shape signal alone contributes nothing
    D_OC_CHECK(   ( is_hierarchical_container<DOctHierarchicalCount>::value
                        == true )
               && ( observational_level_of<DOctHierarchicalCount>::value
                        == DObservationalLevel::bag ));

    // the cascade, re-derived term by term on a carrier lighting every probe
    D_OC_CHECK(observational_level_of<DOctFullInterface>::value
                   == (    (    has_indexed_access<DOctFullInterface>::value
                             && is_hierarchical_container<
                                    DOctFullInterface>::value )
                             ? DObservationalLevel::str
                       : (    is_iterable_container<DOctFullInterface>::value
                           || has_indexed_access<DOctFullInterface>::value )
                             ? DObservationalLevel::seq
                       : ( has_count_member<DOctFullInterface>::value )
                             ? DObservationalLevel::bag
                       : ( has_contains_member<DOctFullInterface>::value )
                             ? DObservationalLevel::set
                       : ( has_size_member<DOctFullInterface>::value )
                             ? DObservationalLevel::size
                       :       DObservationalLevel::none ));

    // ... and on a carrier lighting only the coarsest
    D_OC_CHECK(observational_level_of<DOctSizeOnly>::value
                   == (    (    has_indexed_access<DOctSizeOnly>::value
                             && is_hierarchical_container<
                                    DOctSizeOnly>::value )
                             ? DObservationalLevel::str
                       : (    is_iterable_container<DOctSizeOnly>::value
                           || has_indexed_access<DOctSizeOnly>::value )
                             ? DObservationalLevel::seq
                       : ( has_count_member<DOctSizeOnly>::value )
                             ? DObservationalLevel::bag
                       : ( has_contains_member<DOctSizeOnly>::value )
                             ? DObservationalLevel::set
                       : ( has_size_member<DOctSizeOnly>::value )
                             ? DObservationalLevel::size
                       :       DObservationalLevel::none ));

    return ok;
}

/*
tests_observational_level_of_std_types
  Verifies the levels the standard containers resolve, which is where the
  header's claims meet real interfaces.
  Tests the following:
  - the sequence containers resolve seq, whether by iteration, by subscript, or
    by both
  - a nested sequence container resolves str, the depth heuristic supplying the
    shape without any tag
  - the associative containers resolve seq, not set or bag - see the dedicated
    gap test below
  - std::forward_list resolves seq DESPITE having no size(), so the rungs are
    not cumulative in the interface, only in what they decide
  - a raw array resolves seq through the built-in subscript, with no members at
    all
  - std::pair resolves none: it is a product, not a container, and exposes no
    inspection surface the header recognises
*/
bool tests_observational_level_of_std_types()
{
    bool ok = true;

    // sequence containers
    D_OC_CHECK(observational_level_of<DOctVector>::value
                   == DObservationalLevel::seq);
    D_OC_CHECK(observational_level_of<DOctDeque>::value
                   == DObservationalLevel::seq);
    D_OC_CHECK(observational_level_of<DOctArray>::value
                   == DObservationalLevel::seq);
    D_OC_CHECK(observational_level_of<DOctString>::value
                   == DObservationalLevel::seq);

    // nesting reaches str with no tag, by the depth heuristic
    D_OC_CHECK(observational_level_of<DOctNested>::value
                   == DObservationalLevel::str);

    // associative containers
    D_OC_CHECK(observational_level_of<DOctSet>::value
                   == DObservationalLevel::seq);
    D_OC_CHECK(observational_level_of<DOctMultiset>::value
                   == DObservationalLevel::seq);
    D_OC_CHECK(observational_level_of<DOctMapInt>::value
                   == DObservationalLevel::seq);
    D_OC_CHECK(observational_level_of<DOctMapString>::value
                   == DObservationalLevel::seq);

    // seq without size()
    D_OC_CHECK(   ( has_size_member<DOctFlist>::value == false )
               && ( observational_level_of<DOctFlist>::value
                        == DObservationalLevel::seq ));

    // seq with no members at all
    D_OC_CHECK(   ( has_size_member<DOctRawArray>::value == false )
               && ( is_iterable_container<DOctRawArray>::value == false )
               && ( has_subscript_index<DOctRawArray>::value == true )
               && ( observational_level_of<DOctRawArray>::value
                        == DObservationalLevel::seq ));

    // a product type observes nothing
    D_OC_CHECK(observational_level_of<DOctPair>::value
                   == DObservationalLevel::none);

    return ok;
}

/*
tests_observational_level_of_set_gap
  Verifies the gap this header exists to describe: the distance between a
  container's NATIVE content level and what its interface OBSERVATIONALLY
  resolves.

  A std::set natively compares at =set - membership is the whole of its
  content.  But its interface exposes a const iteration, and iterating a set
  yields its canonical order, so the interface resolves seq, two rungs finer
  than the container's own notion of content.  Anything comparing two sets
  through this header may therefore use ordered comparison, and any pairing of
  a set with a coarser interface falls back accordingly.

  Tests the following:
  - a std::set resolves seq, and does so BY ITERATION rather than by any of the
    membership operations it also has
  - it resolves strictly finer than the set rung, even though contains() and
    count() are both present and both would have sufficed for a coarser answer
  - the same holds for a multiset, whose native level is bag
  - the gap is a property of the interface, not of the container: a fixture
    with the same membership operations but NO iteration resolves set, which is
    the answer a set would give if its order were not readable
*/
bool tests_observational_level_of_set_gap()
{
    bool ok = true;

    // the set resolves seq, by iteration
    D_OC_CHECK(observational_level_of<DOctSet>::value
                   == DObservationalLevel::seq);
    D_OC_CHECK(is_iterable_container<DOctSet>::value == true);
    D_OC_CHECK(has_indexed_access<DOctSet>::value    == false);

    // strictly finer than the rung its membership operations would give
    D_OC_CHECK(observational_level_subsumes(
                   observational_level_of<DOctSet>::value,
                   DObservationalLevel::set) == true);
    D_OC_CHECK(observational_level_of<DOctSet>::value
                   != DObservationalLevel::set);
    D_OC_CHECK(observational_level_rank(
                   observational_level_of<DOctSet>::value)
                   > observational_level_rank(DObservationalLevel::set));

    // ... and those operations really are present, so the finer answer is a
    // choice of the cascade rather than the absence of an alternative
    D_OC_CHECK(has_count_member<DOctSet>::value == true);

    // a multiset, whose native level is bag, likewise resolves seq
    D_OC_CHECK(observational_level_of<DOctMultiset>::value
                   == DObservationalLevel::seq);
    D_OC_CHECK(observational_level_rank(
                   observational_level_of<DOctMultiset>::value)
                   > observational_level_rank(DObservationalLevel::bag));

    // the gap belongs to the INTERFACE: remove the iteration and the same
    // membership operations resolve set
    D_OC_CHECK(   ( has_contains_member<DOctContainsOnly>::value == true )
               && ( is_iterable_container<DOctContainsOnly>::value == false )
               && ( observational_level_of<DOctContainsOnly>::value
                        == DObservationalLevel::set ));

    // and with counts but no iteration, bag
    D_OC_CHECK(   ( has_count_member<DOctCountOnly>::value == true )
               && ( is_iterable_container<DOctCountOnly>::value == false )
               && ( observational_level_of<DOctCountOnly>::value
                        == DObservationalLevel::bag ));

    return ok;
}

/*
tests_observational_level_of_cv_ref
  Verifies that the trait honours the clean_t contract.

  Worth recording: the invariance is enforced TWICE over.  This trait writes
  clean_t into its own clean_type alias, and every trait it then consults -
  has_indexed_access, is_iterable_container, has_count_member,
  has_contains_member, is_hierarchical_container - cleans its argument again
  for itself.  The outer layer is therefore redundant, and removing it changes
  no reading of any type in any spelling.  No test can distinguish the two, so
  this one pins the RESULT rather than the mechanism, and the redundancy is
  noted here so a reader does not mistake it for load-bearing.

  Tests the following:
  - the resolved level is identical for all seven cv- and reference-qualified
    spellings, across carriers at several rungs
  - the volatile spellings in particular, which a trait phrased on the
    unstripped type would lose - here the qualifier is removed before the const
    lvalue is formed, so a volatile container is as observable as a plain one
*/
bool tests_observational_level_of_cv_ref()
{
    bool ok = true;

    D_OC_CV_REF_AGREE(observational_level_of, DOctHierarchicalIndexed,
                      DObservationalLevel::str);
    D_OC_CV_REF_AGREE(observational_level_of, DOctNested,
                      DObservationalLevel::str);
    D_OC_CV_REF_AGREE(observational_level_of, DOctVector,
                      DObservationalLevel::seq);
    D_OC_CV_REF_AGREE(observational_level_of, DOctSet,
                      DObservationalLevel::seq);
    D_OC_CV_REF_AGREE(observational_level_of, DOctCountOnly,
                      DObservationalLevel::bag);
    D_OC_CV_REF_AGREE(observational_level_of, DOctContainsOnly,
                      DObservationalLevel::set);
    D_OC_CV_REF_AGREE(observational_level_of, DOctSizeOnly,
                      DObservationalLevel::size);
    D_OC_CV_REF_AGREE(observational_level_of, DOctBare,
                      DObservationalLevel::none);

    // spelled out on one carrier, since surviving the volatile spelling is the
    // point of writing clean_t
    D_OC_CHECK(observational_level_of<volatile DOctVector>::value
                   == observational_level_of<DOctVector>::value);
    D_OC_CHECK(observational_level_of<const volatile DOctNested>::value
                   == DObservationalLevel::str);

    return ok;
}

/*
tests_observational_level_of_companions
  Verifies the `_t` alias and the `_v` companion.
  Tests the following:
  - the `_t` alias is the integral_constant naming the resolved level, so it
    carries the level in the type system and not merely as a value
  - the `_v` companion agrees with ::value across the rungs
  - both are usable in a constant expression
  - the `_v` half is gated on variable-template support
*/
bool tests_observational_level_of_companions()
{
    bool ok = true;

    // the _t alias is the integral_constant, exactly
    D_OC_STATIC_CHECK(
        std::is_same<observational_level_of_t<DOctVector>,
                     std::integral_constant<DObservationalLevel,
                                            DObservationalLevel::seq> >::value);
    D_OC_STATIC_CHECK(
        std::is_same<observational_level_of_t<DOctBare>,
                     std::integral_constant<
                         DObservationalLevel,
                         DObservationalLevel::none> >::value);
    D_OC_STATIC_CHECK(
        std::is_same<observational_level_of_t<DOctNested>,
                     std::integral_constant<DObservationalLevel,
                                            DObservationalLevel::str> >::value);

    // ... and carries the same value the trait reports
    D_OC_CHECK(observational_level_of_t<DOctSet>::value
                   == observational_level_of<DOctSet>::value);
    D_OC_CHECK(observational_level_of_t<DOctCountOnly>::value
                   == observational_level_of<DOctCountOnly>::value);

    // usable in a constant expression
    D_OC_STATIC_CHECK(observational_level_of<DOctVector>::value
                          == DObservationalLevel::seq);

#if D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES

    D_OC_STATIC_CHECK(observational_level_of_v<DOctNested>
                          == DObservationalLevel::str);

    D_OC_CHECK(observational_level_of_v<DOctVector>
                   == observational_level_of<DOctVector>::value);
    D_OC_CHECK(observational_level_of_v<DOctSet>
                   == observational_level_of<DOctSet>::value);
    D_OC_CHECK(observational_level_of_v<DOctCountOnly>
                   == observational_level_of<DOctCountOnly>::value);
    D_OC_CHECK(observational_level_of_v<DOctContainsOnly>
                   == observational_level_of<DOctContainsOnly>::value);
    D_OC_CHECK(observational_level_of_v<DOctSizeOnly>
                   == observational_level_of<DOctSizeOnly>::value);
    D_OC_CHECK(observational_level_of_v<DOctBare>
                   == observational_level_of<DOctBare>::value);

#endif  // D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES

    return ok;
}

NS_END  // testing
NS_END  // djinterp
