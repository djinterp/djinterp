/*******************************************************************************
* djinterp [utility]                      sort_common_tests_order_comparator.cpp
*
*
* requires:  C++20
* path:      /tests/djinterp/cpp/util/sort/sort_common_tests_order_comparator.cpp
* link(s):   TBA
* author(s): TBA                                             created: 2026.10.15
*                                                            revised: 2026.12.21
*******************************************************************************/
// std
#include <algorithm>   // std::stable_sort
#include <cstddef>     // std::size_t
#include <functional>  // std::less, std::greater
#include <vector>      // std::vector
// djinterp
// djinterp [test]
#include "./sort_common_tests.hpp"  // corresponding header

NS_DJINTERP
NS_TESTING

// tests_sort_common_order_comparator_ascending
bool
tests_sort_common_order_comparator_ascending()
{
    verdict result;

    ::djinterp::internal::DOrderComparator<std::less<int> > ascending(
        std::less<int>(),
        sort_order::ascending);

    //   sort_order::ascending is the pass-through case: the wrapped
    // comparator is consulted with the operands in the order they arrived.
    result.check(ascending(1,
                           2));
    result.check(!ascending(2,
                            1));
    result.check(!ascending(2,
                            2));

    return result.ok();
}

// tests_sort_common_order_comparator_descending
bool
tests_sort_common_order_comparator_descending()
{
    verdict     result;
    DEvenFirst  parity;
    std::size_t i;
    std::size_t j;
    int         values[5];

    ::djinterp::internal::DOrderComparator<std::less<int> > descending(
        std::less<int>(),
        sort_order::descending);

    ::djinterp::internal::DOrderComparator<DEvenFirst> flipped_parity(
        parity,
        sort_order::descending);

    //   sort_order::descending SWAPS THE OPERANDS rather than negating the
    // result.  The distinction matters: negation would report equivalent
    // elements as ordered and destroy the strict weak ordering, which in
    // turn would break every algorithm downstream.
    result.check(descending(2,
                            1));
    result.check(!descending(1,
                             2));
    result.check(!descending(2,
                             2));

    //   Equivalence is preserved in both directions - the property a
    // negating implementation would lose.
    values[0] = -4;
    values[1] = 0;
    values[2] = 3;
    values[3] = 3;
    values[4] = 8;

    for (i = 0; i < 5; ++i)
    {
        result.check(!descending(values[i],
                                 values[i]));
    }

    //   The flip applies to an ARBITRARY strict weak ordering, not just a
    // natural one.  DEvenFirst makes every even value precede every odd one
    // and treats same-parity values as equivalent; reversed, it must put odd
    // first while still calling the parities equivalent.
    result.check(parity(2,
                        3));
    result.check(!flipped_parity(2,
                                 3));
    result.check(flipped_parity(3,
                                2));

    for (i = 0; i < 5; ++i)
    {
        for (j = 0; j < 5; ++j)
        {
            result.check(flipped_parity(values[i],
                                        values[j]) ==
                         parity(values[j],
                                values[i]));
        }
    }

    return result.ok();
}

// tests_sort_common_order_comparator_none
bool
tests_sort_common_order_comparator_none()
{
    verdict result;

    ::djinterp::internal::DOrderComparator<std::less<int> > unspecified(
        std::less<int>(),
        sort_order::none);

    ::djinterp::internal::DOrderComparator<std::less<int> > ascending(
        std::less<int>(),
        sort_order::ascending);

    //   The branch tests for descending ONLY, so sort_order::none falls
    // through to the ascending path.  That is worth pinning: "none" reads
    // like "leave the order alone", but it sorts - ascending.
    result.check(unspecified(1,
                             2));
    result.check(!unspecified(2,
                              1));
    result.check(!unspecified(2,
                              2));

    result.check(unspecified(1,
                             2) == ascending(1,
                                             2));
    result.check(unspecified(2,
                             1) == ascending(2,
                                             1));
    result.check(unspecified(2,
                             2) == ascending(2,
                                             2));

    return result.ok();
}

// tests_sort_common_order_comparator_heterogeneous
bool
tests_sort_common_order_comparator_heterogeneous()
{
    verdict result;

    ::djinterp::internal::DOrderComparator<DCrossTypeLess> ascending(
        DCrossTypeLess(),
        sort_order::ascending);

    ::djinterp::internal::DOrderComparator<DCrossTypeLess> descending(
        DCrossTypeLess(),
        sort_order::descending);

    //   DOrderComparator's call operator is a template over BOTH operand
    // types, so a comparator that orders across types survives the wrapping.
    // Mixed int/long and int/double calls exercise that.
    result.check(ascending(1,
                           2L));
    result.check(!ascending(2L,
                            1));

    result.check(descending(2L,
                            1));
    result.check(!descending(1,
                             2L));

    result.check(ascending(1,
                           1.5));
    result.check(descending(1.5,
                            1));

    //   The wrapper is copyable and carries its order with it, which is what
    // lets the *_sort_ordered entry points pass it by value into an
    // algorithm.
    ::djinterp::internal::DOrderComparator<DCrossTypeLess> copy(descending);

    result.check(copy(2L,
                      1));
    result.check(!copy(1,
                       2L));

    return result.ok();
}

// tests_sort_common_order_comparator_non_const
bool
tests_sort_common_order_comparator_non_const()
{
    verdict       result;
    DTallyingLess tally;

    //   The wrapper holds a mutable copy of its comparator, so a comparator
    // whose call operator mutates - one that tallies its calls, here -
    // works through it even when the wrapper itself is const.  The calls
    // land on the wrapper's copy, not on the caller's.
    const ::djinterp::internal::DOrderComparator<DTallyingLess> descending(
        tally,
        sort_order::descending);

    result.check(descending(2,
                            1));
    result.check(!descending(1,
                             2));
    result.check(!descending(3,
                             3));

    result.check(tally.calls == 0);

    return result.ok();
}

// tests_sort_common_order_comparator_copies_from_const
bool
tests_sort_common_order_comparator_copies_from_const()
{
    verdict          result;
    DGreedyLess      greedy;
    std::vector<int> data;

    //   The wrapper is constructed from a non-const lvalue, copied, assigned
    // and handed by value to a sort.  Each of those copies the held
    // comparator; were any made from a non-const lvalue, DGreedyLess's
    // forwarding constructor would claim it and this test would not build.
    ::djinterp::internal::DOrderComparator<DGreedyLess> descending(
        greedy,
        sort_order::descending);
    ::djinterp::internal::DOrderComparator<DGreedyLess> copy(descending);
    ::djinterp::internal::DOrderComparator<DGreedyLess> assigned(
        greedy,
        sort_order::ascending);

    assigned = copy;

    result.check(copy(2,
                      1));
    result.check(assigned(2,
                          1));
    result.check(!assigned(1,
                           2));

    data = shape_random(32);

    insertion_sort(data.begin(),
                   data.end(),
                   copy);

    result.check(is_sorted_range(data.begin(),
                                 data.end(),
                                 std::greater<int>()));

    return result.ok();
}

// tests_sort_common_order_comparator_drives_a_sort
bool
tests_sort_common_order_comparator_drives_a_sort()
{
    verdict          result;
    std::vector<int> ascending_out;
    std::vector<int> descending_out;
    std::vector<int> none_out;
    std::vector<int> expected_ascending;
    std::vector<int> expected_descending;

    ascending_out       = shape_random(64);
    descending_out      = ascending_out;
    none_out            = ascending_out;
    expected_ascending  = ascending_out;
    expected_descending = ascending_out;

    std::stable_sort(expected_ascending.begin(),
                     expected_ascending.end(),
                     std::less<int>());
    std::stable_sort(expected_descending.begin(),
                     expected_descending.end(),
                     std::greater<int>());

    //   End to end: the wrapper is a comparator like any other, so it drops
    // straight into an algorithm.  This is exactly what the *_sort_ordered
    // entry points do internally.
    insertion_sort(
        ascending_out.begin(),
        ascending_out.end(),
        ::djinterp::internal::DOrderComparator<std::less<int> >(
                                  std::less<int>(),
                                  sort_order::ascending));

    insertion_sort(
        descending_out.begin(),
        descending_out.end(),
        ::djinterp::internal::DOrderComparator<std::less<int> >(
                                  std::less<int>(),
                                  sort_order::descending));

    insertion_sort(
        none_out.begin(),
        none_out.end(),
        ::djinterp::internal::DOrderComparator<std::less<int> >(
                                  std::less<int>(),
                                  sort_order::none));

    result.check(ranges_equal(ascending_out,
                              expected_ascending));
    result.check(ranges_equal(descending_out,
                              expected_descending));
    result.check(ranges_equal(none_out,
                              expected_ascending));

    return result.ok();
}

NS_END  // testing
NS_END  // djinterp
