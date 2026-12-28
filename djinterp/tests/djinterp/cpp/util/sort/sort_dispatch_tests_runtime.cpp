/*******************************************************************************
* djinterp [utility]                             sort_dispatch_tests_runtime.cpp
*
*
* requires:  C++20
* path:      /tests/djinterp/cpp/util/sort/sort_dispatch_tests_runtime.cpp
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
#include "./sort_dispatch_tests.hpp"  // corresponding header

NS_DJINTERP
NS_TESTING

// tests_sort_dispatch_runtime_every_case
bool
tests_sort_dispatch_runtime_every_case()
{
    verdict          result;
    std::vector<int> data;
    std::vector<int> expected;

    const DSortAlgorithm every[6] = { DSortAlgorithm::bubble,
                                      DSortAlgorithm::selection,
                                      DSortAlgorithm::insertion,
                                      DSortAlgorithm::merge,
                                      DSortAlgorithm::quick,
                                      DSortAlgorithm::heap };

    //   One case of the switch per enumerator, all six visited.  The input
    // is long enough that quicksort passes its insertion-sort threshold, so
    // no case is quietly answered by the same code as another.
    expected = shape_random(64);
    std::stable_sort(expected.begin(),
                     expected.end(),
                     std::less<int>());

    for (std::size_t i = 0; i < 6; ++i)
    {
        data = shape_random(64);

        ::djinterp::internal::dispatch_runtime(every[i],
                                               data.begin(),
                                               data.end(),
                                               std::less<int>());

        result.check(data == expected);
    }

    //   The comparator is forwarded, not defaulted: the same six cases under
    // a descending comparator.
    expected = shape_random(64);
    std::stable_sort(expected.begin(),
                     expected.end(),
                     std::greater<int>());

    for (std::size_t i = 0; i < 6; ++i)
    {
        data = shape_random(64);

        ::djinterp::internal::dispatch_runtime(every[i],
                                               data.begin(),
                                               data.end(),
                                               std::greater<int>());

        result.check(data == expected);
    }

    return result.ok();
}

// tests_sort_dispatch_runtime_unrecognised_is_noop
bool
tests_sort_dispatch_runtime_unrecognised_is_noop()
{
    verdict          result;
    std::vector<int> data;
    std::vector<int> original;

    //   The switch has no default label, so an enumerator outside the six
    // falls through and the range is left exactly as it was.  The header
    // documents this as a no-op; "no-op" is checked strictly - not merely
    // "still a permutation", but byte-for-byte unchanged, with the
    // comparator never consulted.
    data     = shape_random(64);
    original = data;
    std::size_t comparisons = 0;

    ::djinterp::internal::dispatch_runtime(unrecognised_algorithm(),
                                           data.begin(),
                                           data.end(),
                                           make_counting(std::less<int>(),
                                                         &comparisons));

    result.check(ranges_equal(data,
                              original));
    result.check(comparisons == 0);

    //   An unsorted range stays unsorted, which is the observable
    // consequence a caller has to be ready for.
    result.check(!is_sorted_range(data.begin(),
                                  data.end(),
                                  std::less<int>()));

    return result.ok();
}

// tests_sort_dispatch_runtime_battery
bool
tests_sort_dispatch_runtime_battery()
{
    verdict result;

    //   Every algorithm, over every shape and length in the corpus, reached
    // through the run-time switch rather than through its own entry point.
    verify_battery_reference(
        &runtime_dispatch_ints<DSortAlgorithm::bubble>,
        std::less<int>(),
        result);
    verify_battery_reference(
        &runtime_dispatch_ints<DSortAlgorithm::selection>,
        std::less<int>(),
        result);
    verify_battery_reference(
        &runtime_dispatch_ints<DSortAlgorithm::insertion>,
        std::less<int>(),
        result);
    verify_battery_reference(
        &runtime_dispatch_ints<DSortAlgorithm::merge>,
        std::less<int>(),
        result);
    verify_battery_reference(
        &runtime_dispatch_ints<DSortAlgorithm::quick>,
        std::less<int>(),
        result);
    verify_battery_reference(
        &runtime_dispatch_ints<DSortAlgorithm::heap>,
        std::less<int>(),
        result);

    return result.ok();
}

NS_END  // testing
NS_END  // djinterp
