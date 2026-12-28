/*******************************************************************************
* djinterp [re_std]                                   algorithm_tests_runner.cpp
*
* The runner for re_std's algorithms, swaps and comparisons: the suite's table,
* and main, which hands it to DTest.
*
*
* requires:  C++98 <--> C++23
* path:      /build/cmake/config/testing/re_std/cpp/algorithm/algorithm_tests_runner.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.22
*                                                            revised: 2026.12.27
*******************************************************************************/

// djinterp
#include "algorithm_tests.hpp"  // via INCLUDES (tests dir)


NS_DJINTERP
NS_TESTING

const struct dj_test_module_spec*
tests_re_std_algorithm_spec()
{
    static const struct dj_test_case_spec SEARCH_ROWS[] =
    {
        D_TEST_CASE(tests_algorithm_find,
                    "find, find_if, find_end, find_first_of, search"),
        D_TEST_CASE(tests_algorithm_count,
                    "count, adjacent_find, mismatch, equal"),
        D_TEST_CASE(tests_algorithm_bounds,
                    "lower_bound, upper_bound, equal_range, binary_search"),
        D_TEST_CASE(tests_algorithm_quantifiers,
                    "all_of, any_of, none_of, is_sorted, is_permutation")
    };
    static const struct dj_test_case_spec MODIFY_ROWS[] =
    {
        D_TEST_CASE(tests_algorithm_copy,
                    "copy, copy_backward, transform, replace, fill"),
        D_TEST_CASE(tests_algorithm_remove,
                    "remove, unique, and their copies"),
        D_TEST_CASE(tests_algorithm_reorder,
                    "reverse, rotate, swap_ranges, permutations"),
        D_TEST_CASE(tests_algorithm_partition,
                    "partition, stable_partition, partition_copy")
    };
    static const struct dj_test_case_spec ORDER_ROWS[] =
    {
        D_TEST_CASE(tests_algorithm_sort,
                    "sort, stable_sort, partial_sort, nth_element"),
        D_TEST_CASE(tests_algorithm_heap,
                    "make_heap, push_heap, pop_heap, sort_heap"),
        D_TEST_CASE(tests_algorithm_sets,
                    "merge, inplace_merge and the four set operations"),
        D_TEST_CASE(tests_algorithm_extremes,
                    "min, max, minmax, their elements, and order")
    };
    static const struct dj_test_case_spec EFFORT_ROWS[] =
    {
        D_TEST_CASE(tests_algorithm_mixed,
                    "shuffle and sample, by generators of few numbers too"),
        D_TEST_CASE(tests_algorithm_effort,
                    "how often what sorts, divides and compares asks"),
        D_TEST_CASE(tests_algorithm_counts,
                    "counts of any type, and no element too many"),
        D_TEST_CASE(tests_algorithm_forward,
                    "iterators that only go forward"),
        D_TEST_CASE(tests_algorithm_copies,
                    "no copies of what is there already"),
        D_TEST_CASE(tests_algorithm_constant,
                    "what sorts and mixes, in constant expressions")
    };
    static const struct dj_test_case_spec SWAP_ROWS[] =
    {
        D_TEST_CASE(tests_swap_values,
                    "std's types, a user's, proxies and arrays"),
        D_TEST_CASE(tests_swap_members,
                    "pair, tuple, array, optional, expected, variant"),
        D_TEST_CASE(tests_swap_traits,
                    "is_swappable and is_nothrow_swappable, as std's")
    };
    static const struct dj_test_case_spec COMPARE_ROWS[] =
    {
        D_TEST_CASE(tests_tuple_get_by_type,
                    "get<T> of a tuple that holds one T"),
        D_TEST_CASE(tests_tuple_order,
                    "<, == and <=> of pairs, tuples and arrays"),
        D_TEST_CASE(tests_order_categories,
                    "the orderings of optional, variant and the rest")
    };
    static const struct dj_test_block_spec BLOCKS[] =
    {
        { "search",
          "what finds and counts",
          SEARCH_ROWS,
          sizeof(SEARCH_ROWS) / sizeof(SEARCH_ROWS[0]),
          D_NULLPTR,
          D_NULLPTR,
          D_NULLPTR,
          D_NULLPTR },
        { "modify",
          "what writes and moves",
          MODIFY_ROWS,
          sizeof(MODIFY_ROWS) / sizeof(MODIFY_ROWS[0]),
          D_NULLPTR,
          D_NULLPTR,
          D_NULLPTR,
          D_NULLPTR },
        { "order",
          "what sorts, merges and compares",
          ORDER_ROWS,
          sizeof(ORDER_ROWS) / sizeof(ORDER_ROWS[0]),
          D_NULLPTR,
          D_NULLPTR,
          D_NULLPTR,
          D_NULLPTR },
        { "effort",
          "how much is asked, and how it is mixed",
          EFFORT_ROWS,
          sizeof(EFFORT_ROWS) / sizeof(EFFORT_ROWS[0]),
          D_NULLPTR,
          D_NULLPTR,
          D_NULLPTR,
          D_NULLPTR },
        { "swap",
          "how two values are exchanged",
          SWAP_ROWS,
          sizeof(SWAP_ROWS) / sizeof(SWAP_ROWS[0]),
          D_NULLPTR,
          D_NULLPTR,
          D_NULLPTR,
          D_NULLPTR },
        { "compare",
          "tuples by type, and by order",
          COMPARE_ROWS,
          sizeof(COMPARE_ROWS) / sizeof(COMPARE_ROWS[0]),
          D_NULLPTR,
          D_NULLPTR,
          D_NULLPTR,
          D_NULLPTR }
    };
    static const struct dj_test_module_spec MODULE =
    {
        "re_std_algorithm",
        "re_std: the algorithms, swaps and comparisons, against std's",
        BLOCKS,
        sizeof(BLOCKS) / sizeof(BLOCKS[0]),
        D_NULLPTR,
        D_NULLPTR
    };

    return &MODULE;
}

NS_END  // testing
NS_END  // djinterp

/*
main
  The runner: one module spec, the suite's own.
*/
int
main(
    int   _argc,
    char* _argv[]
)
{
    const struct dj_test_module_spec* modules[1] =
        { ::djinterp::testing::tests_re_std_algorithm_spec() };

    return d_test_run_modules(_argc,
                              _argv,
                              "re_std algorithm unit tests",
                              modules,
                              1);
}
