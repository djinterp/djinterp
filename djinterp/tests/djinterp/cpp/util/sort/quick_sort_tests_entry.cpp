/*******************************************************************************
* djinterp [utility]                                  quick_sort_tests_entry.cpp
*
*
* requires:  C++20
* path:      /tests/djinterp/cpp/util/sort/quick_sort_tests_entry.cpp
* link(s):   TBA
* author(s): TBA                                             created: 2026.10.15
*                                                            revised: 2026.12.29
*******************************************************************************/
#include "./quick_sort_tests.hpp"  // corresponding header
// std
#include <algorithm>   // std::stable_sort
#include <cstddef>     // std::size_t
#include <functional>  // std::less, std::greater
#include <vector>      // std::vector


NS_DJINTERP
NS_TESTING

// tests_quick_sort_entry_default
bool
tests_quick_sort_entry_default()
{
    verdict result;

    verify_battery_reference(&quick_sort_ints,
                             std::less<int>(),
                             result);

    std::vector<int> through_entry = shape_random(64);
    std::vector<int> through_apply = through_entry;

    quick_sort_ints(through_entry.begin(),
                    through_entry.end());
    quick_apply_ints(through_apply.begin(),
                     through_apply.end());

    result.check(ranges_equal(through_entry,
                              through_apply));

    return result.ok();
}

// tests_quick_sort_entry_comparator
bool
tests_quick_sort_entry_comparator()
{
    verdict result;

    verify_battery_reference(&quick_sort_ints_descending,
                             std::greater<int>(),
                             result);

    std::vector<int> data        = shape_random(48);
    std::size_t      comparisons = 0;

    quick_sort(data.begin(),
               data.end(),
               make_counting(std::less<int>(),
                             &comparisons));

    result.check(comparisons > 0);
    result.check(is_sorted_range(data.begin(),
                                 data.end(),
                                 std::less<int>()));

    return result.ok();
}

// tests_quick_sort_entry_ordered
bool
tests_quick_sort_entry_ordered()
{
    verdict result;

    //   quick_sort_ordered takes DSortOrder::value, as all six do, so it is
    // called directly here; the bubble, selection and insertion suites go
    // through the probe, which predates that uniformity.
    std::vector<int> ascending_out       = shape_random(64);
    std::vector<int> descending_out      = ascending_out;
    std::vector<int> none_out            = ascending_out;
    std::vector<int> expected_ascending  = ascending_out;
    std::vector<int> expected_descending = ascending_out;

    std::stable_sort(expected_ascending.begin(),
                     expected_ascending.end(),
                     std::less<int>());
    std::stable_sort(expected_descending.begin(),
                     expected_descending.end(),
                     std::greater<int>());

    quick_sort_ordered(ascending_out.begin(),
                       ascending_out.end(),
                       std::less<int>(),
                       DSortOrder::ascending);

    quick_sort_ordered(descending_out.begin(),
                       descending_out.end(),
                       std::less<int>(),
                       DSortOrder::descending);

    //   DSortOrder::none is not "leave it alone": DOrderComparator special
    // cases descending only, so none behaves exactly as ascending does.
    quick_sort_ordered(none_out.begin(),
                       none_out.end(),
                       std::less<int>(),
                       DSortOrder::none);

    result.check(ranges_equal(ascending_out,
                              expected_ascending));
    result.check(ranges_equal(descending_out,
                              expected_descending));
    result.check(ranges_equal(none_out,
                              expected_ascending));

    //   Ordering and permutation hold across the keyed corpus too; no
    // stability is claimed, because quicksort does not have it.
    verify_stability_battery(&quick_sort_keyed_ordered_ascending,
                             false,
                             result);

    return result.ok();
}

// tests_quick_sort_entry_short_range_guard
bool
tests_quick_sort_entry_short_range_guard()
{
    verdict result;

    //   The partitioner cannot be handed an empty range - it forms
    // _last - 1 before testing anything - so the public entry point has to
    // keep short ranges away from it.  It does, via the threshold loop:
    // anything of 16 elements or fewer goes straight to insertion sort.
    // These are the calls that would fault if that guard were removed.
    for (std::size_t length = 0; length <= 3; ++length)
    {
        std::vector<int> data = shape_descending(length);

        quick_sort_ints(data.begin(),
                        data.end());

        result.check(data.size() == length);
        result.check(is_sorted_range(data.begin(),
                                     data.end(),
                                     std::less<int>()));
    }

    //   An empty sub-range taken from the middle of a populated container
    // is the same guard reached a different way.
    std::vector<int> data = shape_random(32);

    quick_sort_ints(data.begin() + 8,
                    data.begin() + 8);

    result.check(ranges_equal(data,
                              shape_random(32)));

    //   A single-element sub-range likewise.
    quick_sort_ints(data.begin() + 8,
                    data.begin() + 9);

    result.check(ranges_equal(data,
                              shape_random(32)));

    return result.ok();
}

// tests_quick_sort_entry_pointer_iterators
bool
tests_quick_sort_entry_pointer_iterators()
{
    verdict result;

    verify_battery_raw(&quick_sort_ints_raw,
                       std::less<int>(),
                       result);

    return result.ok();
}

NS_END  // testing
NS_END  // djinterp
