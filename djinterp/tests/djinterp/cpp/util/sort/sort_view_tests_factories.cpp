/*******************************************************************************
* djinterp [utility]                               sort_view_tests_factories.cpp
*
*
* requires:  C++20
* path:      /tests/djinterp/cpp/util/sort/sort_view_tests_factories.cpp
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
#include "./sort_view_tests.hpp"  // corresponding header

NS_DJINTERP
NS_TESTING

// tests_sort_view_sorted_default_algorithm
bool
tests_sort_view_sorted_default_algorithm()
{
    verdict          result;
    std::vector<int> source;
    std::vector<int> expected;

    source   = view_sample();
    expected = source;

    std::stable_sort(expected.begin(),
                     expected.end(),
                     std::less<int>());

    //   sorted() with no argument builds a terminal bound to the subsystem's
    // default algorithm.  The header states that default matches
    // DDefaultSortTag, which is quicksort - so the two must agree.
    result.check(ranges_equal(source | sorted(),
                              expected));
    result.check(ranges_equal(source | sorted(),
                              source | sorted(DDefaultSortTag::value)));
    result.check(ranges_equal(source | sorted(),
                              source | sorted(DSortAlgorithm::quick)));

    //   Duplicates survive: the terminal drains and sorts, it does not
    // uniquify.
    result.check((source | sorted()).size() == source.size());
    result.check((source | sorted())[0] == 1);
    result.check((source | sorted())[1] == 1);

    return result.ok();
}

// tests_sort_view_sorted_explicit_algorithm
bool
tests_sort_view_sorted_explicit_algorithm()
{
    verdict          result;
    std::vector<int> source;
    std::vector<int> expected;

    const DSortAlgorithm every[6] = { DSortAlgorithm::bubble,
                                      DSortAlgorithm::selection,
                                      DSortAlgorithm::insertion,
                                      DSortAlgorithm::merge,
                                      DSortAlgorithm::quick,
                                      DSortAlgorithm::heap };

    source   = view_sample();
    expected = source;

    std::stable_sort(expected.begin(),
                     expected.end(),
                     std::less<int>());

    //   The one-argument overload lets a caller pin the algorithm.  All six
    // must produce the same ordered result - the choice is a performance
    // decision, never a semantic one.
    for (std::size_t i = 0; i < 6; ++i)
    {
        result.check(ranges_equal(source | sorted(every[i]),
                                  expected));
    }

    return result.ok();
}

// tests_sort_view_sorted_by_comparator
bool
tests_sort_view_sorted_by_comparator()
{
    verdict          result;
    std::vector<int> source;
    std::vector<int> expected;
    std::greater<int>     named;

    source   = view_sample();
    expected = source;

    std::stable_sort(expected.begin(),
                     expected.end(),
                     std::greater<int>());

    //   sorted_by() takes the comparator by forwarding reference and decays
    // it into the terminal, so both an lvalue and a temporary work.
    result.check(ranges_equal(source | sorted_by(std::greater<int>()),
                              expected));
    result.check(ranges_equal(source | sorted_by(named),
                              expected));

    //   A comparator built from the algebra is the documented use case, and
    // it must need no glue at all.
    std::stable_sort(expected.begin(),
                     expected.end(),
                     std::less<int>());

    result.check(ranges_equal(source | sorted_by(::djinterp::natural<int>()),
                              expected));

    std::stable_sort(expected.begin(),
                     expected.end(),
                     std::greater<int>());

    result.check(ranges_equal(
        source | sorted_by(::djinterp::natural<int>() | ::djinterp::reversed()),
        expected));

    return result.ok();
}

// tests_sort_view_sorted_by_explicit_algorithm
bool
tests_sort_view_sorted_by_explicit_algorithm()
{
    verdict          result;
    std::vector<int> source;
    std::vector<int> expected;

    const DSortAlgorithm every[6] = { DSortAlgorithm::bubble,
                                      DSortAlgorithm::selection,
                                      DSortAlgorithm::insertion,
                                      DSortAlgorithm::merge,
                                      DSortAlgorithm::quick,
                                      DSortAlgorithm::heap };

    source   = view_sample();
    expected = source;

    std::stable_sort(expected.begin(),
                     expected.end(),
                     std::greater<int>());

    //   The two-argument form puts the ALGORITHM first, deliberately: a
    // trailing DSortAlgorithm would be ambiguous against a comparator, since
    // the comparator parameter is a forwarding reference that would happily
    // bind it.
    for (std::size_t i = 0; i < 6; ++i)
    {
        result.check(ranges_equal(source | sorted_by(every[i],
                                                     std::greater<int>()),
                                  expected));
    }

    //   The one- and two-argument forms agree when the two-argument form is
    // given the default algorithm.
    result.check(ranges_equal(source | sorted_by(std::greater<int>()),
                              source | sorted_by(DSortAlgorithm::quick,
                                                 std::greater<int>())));

    return result.ok();
}

// tests_sort_view_pipe_from_container
bool
tests_sort_view_pipe_from_container()
{
    verdict          result;
    std::vector<int> source;
    std::vector<int> expected;
    std::vector<int> empty;
    std::vector<int> single;

    source   = view_sample();
    expected = source;

    std::stable_sort(expected.begin(),
                     expected.end(),
                     std::less<int>());

    //   The (container | terminal) overload: a plain vector goes straight
    // into the terminal with no explicit view in between.  This is the form
    // the header's usage examples show.
    result.check(ranges_equal(source | sorted(),
                              expected));
    result.check(ranges_equal(source | sorted_by(std::less<int>()),
                              expected));

    //   The source is left alone - the terminal returns a new vector.
    result.check(ranges_equal(source,
                              view_sample()));

    //   Degenerate containers.
    result.check((empty | sorted()).empty());
    result.check((empty | sorted_by(std::greater<int>())).empty());

    single.push_back(3);

    result.check((single | sorted()).size() == 1);
    result.check((single | sorted())[0] == 3);

    return result.ok();
}

// tests_sort_view_pipe_from_adapted_view
bool
tests_sort_view_pipe_from_adapted_view()
{
    verdict          result;
    std::vector<int> expected;

    //   The (view | terminal) overload, with real adapters upstream.  The
    // sort must run on the view's OUTPUT, so a transform that reverses the
    // ordering has to be applied before the sort, not after.
    expected.push_back(-9);
    expected.push_back(-6);
    expected.push_back(-5);
    expected.push_back(-4);
    expected.push_back(-2);
    expected.push_back(-1);
    expected.push_back(-1);

    result.check(ranges_equal(
        view_sample_storage() | ::djinterp::transform(negate_int()) | sorted(),
        expected));

    //   A filter upstream: only the odd values reach the sort.
    expected.clear();
    expected.push_back(1);
    expected.push_back(1);
    expected.push_back(5);
    expected.push_back(9);

    result.check(ranges_equal(
        view_sample_storage() | ::djinterp::filter(is_odd()) | sorted(),
        expected));

    //   Two adapters and an explicit comparator, which is the fully
    // composed form the bridge exists to support.
    expected.clear();
    expected.push_back(-1);
    expected.push_back(-1);
    expected.push_back(-5);
    expected.push_back(-9);

    result.check(ranges_equal(
        view_sample_storage() | ::djinterp::filter(is_odd())
            | ::djinterp::transform(negate_int())
            | sorted_by(std::greater<int>()),
        expected));

    //   And the same pipeline under a non-default algorithm.
    result.check(ranges_equal(
        view_sample_storage() | ::djinterp::filter(is_odd())
            | ::djinterp::transform(negate_int())
            | sorted_by(DSortAlgorithm::merge,
                        std::greater<int>()),
        expected));

    return result.ok();
}

NS_END  // testing
NS_END  // djinterp
