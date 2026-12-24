/*******************************************************************************
* djinterp [meta]                                       bsearch_tests_misses.cpp
*
*
* requires:  C++20
* path:      /tests/djinterp/cpp/meta/bsearch_tests_misses.cpp
* link(s):   TBA
* author(s): TBA                                             created: 2026.07.25
*                                                            revised: 2026.12.29
*******************************************************************************/
// djinterp
#include "bsearch_tests.hpp"  // the suite's declarations


NS_DJINTERP
NS_TESTING

/*
tests_misses_empty_pack
  Searching a pack with no entries.
  Tests the following:
  - the reported index is lookup_npos
  - found is false
  - the reported ::type is DLookupNotFound
  - bsearch_by_t is DLookupNotFound
*/
bool tests_misses_empty_pack()
{
    using result = search<5>;

    D_BS_CHECK(result::index == lookup_npos);
    D_BS_CHECK(!result::found);
    D_BS_CHECK((std::is_same<result::type, DLookupNotFound>::value));
    D_BS_CHECK((std::is_same<
                    bsearch_by_t<DAscPreds<5>::template below,
                                 DAscPreds<5>::template above>,
                    DLookupNotFound>::value));

    return true;
}

/*
tests_misses_below_all
  A needle smaller than every key.
  Tests the following:
  - the search misses (found false)
  - the reported index is lookup_npos
  - ::type is DLookupNotFound
  - the same holds for a needle far below the minimum
*/
bool tests_misses_below_all()
{
    using e10 = DIkey<10>; using e20 = DIkey<20>; using e30 = DIkey<30>;

    using just_below = search<9, e10, e20, e30>;

    D_BS_CHECK(!just_below::found);
    D_BS_CHECK(just_below::index == lookup_npos);
    D_BS_CHECK((std::is_same<just_below::type, DLookupNotFound>::value));

    using far_below = search<-1000, e10, e20, e30>;

    D_BS_CHECK(!far_below::found);
    D_BS_CHECK(far_below::index == lookup_npos);

    return true;
}

/*
tests_misses_above_all
  A needle larger than every key.
  Tests the following:
  - the search misses
  - the reported index is lookup_npos
  - ::type is DLookupNotFound
  - the same holds for a needle far above the maximum
*/
bool tests_misses_above_all()
{
    using e10 = DIkey<10>; using e20 = DIkey<20>; using e30 = DIkey<30>;

    using just_above = search<31, e10, e20, e30>;

    D_BS_CHECK(!just_above::found);
    D_BS_CHECK(just_above::index == lookup_npos);
    D_BS_CHECK((std::is_same<just_above::type, DLookupNotFound>::value));

    using far_above = search<1000, e10, e20, e30>;

    D_BS_CHECK(!far_above::found);
    D_BS_CHECK(far_above::index == lookup_npos);

    return true;
}

/*
tests_misses_interior_gaps
  Needles that fall between adjacent keys.
  Tests the following:
  - a needle just above the first key but below the second misses
  - a needle in a middle gap misses
  - a needle just below the last key misses
  - every interior miss reports lookup_npos and DLookupNotFound
*/
bool tests_misses_interior_gaps()
{
    // keys 2,4,6,8 -> gaps at 3,5,7
    using e2 = DIkey<2>; using e4 = DIkey<4>; using e6 = DIkey<6>; using e8 = DIkey<8>;

    using gap3 = search<3, e2, e4, e6, e8>;
    using gap5 = search<5, e2, e4, e6, e8>;
    using gap7 = search<7, e2, e4, e6, e8>;

    D_BS_CHECK(!gap3::found);
    D_BS_CHECK(!gap5::found);
    D_BS_CHECK(!gap7::found);

    D_BS_CHECK(gap3::index == lookup_npos);
    D_BS_CHECK(gap5::index == lookup_npos);
    D_BS_CHECK(gap7::index == lookup_npos);

    D_BS_CHECK((std::is_same<gap3::type, DLookupNotFound>::value));
    D_BS_CHECK((std::is_same<gap5::type, DLookupNotFound>::value));
    D_BS_CHECK((std::is_same<gap7::type, DLookupNotFound>::value));

    return true;
}

/*
tests_misses_single_element_low_and_high
  Misses against a one-element pack, on both sides of the sole key.
  Tests the following:
  - a needle below the key misses
  - a needle above the key misses
  - both report lookup_npos
  - the matching needle still hits (control), so the pack itself is searchable
*/
bool tests_misses_single_element_low_and_high()
{
    using only = DIkey<5>;

    D_BS_CHECK(!(search<1, only>::found));
    D_BS_CHECK(!(search<9, only>::found));
    D_BS_CHECK((search<1, only>::index) == lookup_npos);
    D_BS_CHECK((search<9, only>::index) == lookup_npos);

    // control: the sole key is findable
    D_BS_CHECK((search<5, only>::found));
    D_BS_CHECK((search<5, only>::index) == 0u);

    return true;
}

/*
tests_misses_sentinels_are_shared_values
  The miss sentinels are the shared, well-known values.
  Tests the following:
  - lookup_npos equals (std::size_t)-1
  - a missed search reports exactly that value
  - DLookupNotFound is an empty, complete type usable as ::type
  - the missed ::type is exactly DLookupNotFound (not merely convertible)
*/
bool tests_misses_sentinels_are_shared_values()
{
    // the index sentinel is the canonical npos
    D_BS_CHECK(lookup_npos == static_cast<std::size_t>(-1));

    using miss = search<100, DIkey<1>, DIkey<2>, DIkey<3> >;

    D_BS_CHECK(miss::index == lookup_npos);
    D_BS_CHECK(miss::index == static_cast<std::size_t>(-1));

    // the type sentinel is a complete type
    D_BS_CHECK(std::is_class<DLookupNotFound>::value);
    D_BS_CHECK((std::is_same<miss::type, DLookupNotFound>::value));

    static_assert(miss::index == lookup_npos, "miss index is the shared sentinel");

    return true;
}

/*
tests_misses_result_members_are_consistent
  ::type, ::found and ::index tell one coherent story on a miss.
  Tests the following:
  - found is false
  - index is lookup_npos
  - ::type is DLookupNotFound
  - the three agree across two different kinds of miss (gap and out-of-range)
*/
bool tests_misses_result_members_are_consistent()
{
    using gap = search<5, DIkey<2>, DIkey<4>, DIkey<6>, DIkey<8> >;

    D_BS_CHECK(!gap::found);
    D_BS_CHECK(gap::index == lookup_npos);
    D_BS_CHECK((std::is_same<gap::type, DLookupNotFound>::value));

    using oob = search<1000, DIkey<2>, DIkey<4>, DIkey<6>, DIkey<8> >;

    D_BS_CHECK(!oob::found);
    D_BS_CHECK(oob::index == lookup_npos);
    D_BS_CHECK((std::is_same<oob::type, DLookupNotFound>::value));

    // found is exactly the derived predicate (idx != npos)
    D_BS_CHECK(gap::found == (gap::index != lookup_npos));
    D_BS_CHECK(oob::found == (oob::index != lookup_npos));

    return true;
}

/*
tests_misses_alias_yields_not_found
  bsearch_by_t is DLookupNotFound on a miss.
  Tests the following:
  - the alias equals DLookupNotFound for an out-of-range needle
  - it equals DBsearchBy<...>::type
  - it equals DLookupNotFound for an interior-gap needle too
  - a hit on the same pack gives a non-sentinel type (contrast)
*/
bool tests_misses_alias_yields_not_found()
{
    using e2 = DIkey<2>; using e4 = DIkey<4>; using e6 = DIkey<6>;

    // out-of-range
    D_BS_CHECK((std::is_same<
                    bsearch_by_t<DAscPreds<100>::template below,
                                 DAscPreds<100>::template above, e2, e4, e6>,
                    DLookupNotFound>::value));

    // agrees with ::type
    D_BS_CHECK((std::is_same<
                    bsearch_by_t<DAscPreds<100>::template below,
                                 DAscPreds<100>::template above, e2, e4, e6>,
                    search<100, e2, e4, e6>::type>::value));

    // interior gap
    D_BS_CHECK((std::is_same<
                    bsearch_by_t<DAscPreds<3>::template below,
                                 DAscPreds<3>::template above, e2, e4, e6>,
                    DLookupNotFound>::value));

    // contrast: a hit is not the sentinel
    D_BS_CHECK(!(std::is_same<
                     bsearch_by_t<DAscPreds<4>::template below,
                                  DAscPreds<4>::template above, e2, e4, e6>,
                     DLookupNotFound>::value));

    return true;
}

NS_END  // testing
NS_END  // djinterp
