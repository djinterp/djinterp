/*******************************************************************************
* djinterp [functional]                            fn_builder_tests_terminal.cpp
*
* Terminal-operation tests (section iii):
*   test_fold      - materialize the chain, then left-fold from an init.
*   test_count_any - count() (size after the chain) and any() (non-empty
*                     after the chain).
*
*
* requires:  C++20
* path:      /tests/djinterp/cpp/functional/fn_builder_tests_terminal.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.07.08
*                                                            revised: 2026.12.29
*******************************************************************************/

// std
#include <vector>  // std::vector
// djinterp
#include "./fn_builder_tests.hpp"  // the suite's declarations


NS_DJINTERP
NS_TESTING

/*
test_fold
  Materialize the chain, then left-fold from an init.
*/
bool
test_fold()
{
    bool verdict = true;

    std::vector<int> in = { 1, 2, 3 };

    // fold over a mapping chain: double then sum from 0 -> 2+4+6
    int sum = DFnBuilder<int>::create()
                  .map(DFnDouble{})
                  .fold(in,
                        0,
                        DFnAdd{});
    record_assertion(
        verdict,
        sum == 12,
        "fold: materializes the chain then accumulates from the init");

    // the init participates
    int seeded = DFnBuilder<int>::create().fold(in,
                                                100,
                                                DFnAdd{});
    record_assertion(verdict,
                     seeded == 106,
                     "fold: the initial value participates");

    // fold over an empty result returns the init unchanged
    int empty_fold = DFnBuilder<int>::create()
                         .filter(fn_is_even{})
                         .fold(std::vector<int>({ 1, 3, 5 }),
                               7,
                               DFnAdd{});
    record_assertion(verdict,
                     empty_fold == 7,
                     "fold: an empty chain result returns the initial value");

    return verdict;
}

/*
test_count_any
  count() (size after the chain) and any() (non-empty after the chain).
*/
bool
test_count_any()
{
    bool verdict = true;

    std::vector<int> in = { 1, 2, 3, 4, 5, 6 };

    // count is the size after the chain
    record_assertion(
        verdict,
        DFnBuilder<int>::create().filter(fn_is_even{}).count(in) == 3u,
        "count: reports the element count after the chain");

    // count over an empty result
    record_assertion(verdict,
                     DFnBuilder<int>::create()
                         .filter(fn_is_even{})
                         .count(std::vector<int>({ 1, 3 })) == 0u,
                     "count: zero when the chain produces nothing");

    // any is true iff the chain yields at least one element
    record_assertion(
        verdict,
        DFnBuilder<int>::create().filter(fn_is_even{}).any(in) == true,
        "any: true when the chain yields at least one element");
    record_assertion(verdict,
                     DFnBuilder<int>::create()
                         .filter(fn_is_even{})
                         .any(std::vector<int>({ 1, 3, 5 })) == false,
                     "any: false when the chain yields nothing");

    return verdict;
}

NS_END  // testing
NS_END  // djinterp
