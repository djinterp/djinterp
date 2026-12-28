/*******************************************************************************
* djinterp [container]                                      array_filter_tests.h
*
*   Unit test declarations for the `contiguous_filter.h` module.
*   Provides comprehensive testing of all contiguous_filter functions including
* result structure validation, single-operation filters (take, skip, range,
* slice, predicate, index, transformation), in-place filtering, chain and
* combinator application, query functions, result management, convenience
* macros, and fluent builder helpers.
*
*   Each section mirrors a section of contiguous_filter.h and has a
* corresponding .c source file containing the function definitions.
*
*
* requires:  C17
* path:      /tests/djinterp/c/container/array/array_filter_tests.h
* link(s):   TBA
* links(s):  TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2025.02.20
*                                                            revised: 2026.12.27
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  TEST FIXTURE HELPERS
    --------------------
2.  ARRAY FILTER RESULT STRUCTURE TESTS
    -----------------------------------
    1.  aggregation function
3.  SINGLE-OPERATION FILTER FUNCTIONS
    ---------------------------------
    1.  aggregation function
4.  IN-PLACE FILTER OPERATIONS
    --------------------------
    1.  aggregation function
5.  CHAIN AND COMBINATOR APPLICATION
    --------------------------------
    1.  aggregation function
6.  QUERY FUNCTIONS
    ---------------
    1.  aggregation function
7.  RESULT MANAGEMENT
    -----------------
    1.  aggregation function
8.  CONVENIENCE MACROS
    ------------------
    1.  aggregation function
9.  FLUENT BUILDER HELPERS
    ----------------------
    1.  aggregation function
10. MODULE-LEVEL AGGREGATION
    ------------------------
*/

#ifndef DJINTERP_TESTS_CONTIGUOUS_FILTER_
#define DJINTERP_TESTS_CONTIGUOUS_FILTER_ 1

// std
#include <stddef.h>  // size_t
#include <stdlib.h>  // size_t
// djinterp
#include "../../../../../inc/djinterp/c/djinterp.h"  // framework root
#include "../../../../../inc/djinterp/c/memory/dmemory.h"  // d_memset (the suite's)
#include "../../../../../inc/djinterp/c/container/array/array_filter.h"  // dj_contiguous_filter_result (the suite's)
#include "../../../../../inc/djinterp/modules/test/c/test_suite.h"  // DTest's C face
// re_std
#include "../../../../../inc/re_std/c/cstdint/dstdint.h"  // fixed-width integers


//==============================================================================
// 1.  TEST FIXTURE HELPERS
//==============================================================================
// shared predicate, comparator, and data setup functions used across
// multiple test source files.  Defined in array_filter_tests_fixtures.c.

// D_TEST_ARRAY_FILTER_DATA_SIZE
//   constant: standard test array size.
#define D_TEST_ARRAY_FILTER_DATA_SIZE 10

/**
 * @brief Fills an int array with 0, 1, 2, ..., _count - 1.
 *
 * @param[out] _arr    the array; room for _count ints.
 * @param[in]  _count  the number of ints.
 */
void
d_test_af_fill_sequential(
    int*   _arr,
    size_t _count
);

/**
 * @brief Fills an int array with values that repeat: 3, 1, 4, 1, 5, 9, 2, 6, 5,
 *        3.
 *
 * @param[out] _arr    the array; room for _count ints.
 * @param[in]  _count  the number of ints; from the eleventh on, each is 0.
 */
void
d_test_af_fill_with_duplicates(
    int*   _arr,
    size_t _count
);

/**
 * @brief Whether an int element is even.
 *
 * @param[in] _element  the int.
 * @param[in] _context  unused.
 * @return true if it is even.
 */
bool
d_test_af_is_even(
    const void* _element,
    void*       _context
);

/**
 * @brief Whether an int element is greater than 0.
 *
 * @param[in] _element  the int.
 * @param[in] _context  unused.
 * @return true if it is positive.
 */
bool
d_test_af_is_positive(
    const void* _element,
    void*       _context
);

/**
 * @brief Whether an int element is greater than the int _context points to.
 *
 * @param[in] _element  the int.
 * @param[in] _context  the threshold, an int.
 * @return true if it is greater.
 */
bool
d_test_af_is_greater_than(
    const void* _element,
    void*       _context
);

/**
 * @brief A predicate that holds for every element.
 *
 * @param[in] _element  unused.
 * @param[in] _context  unused.
 * @return true.
 */
bool
d_test_af_always_true(
    const void* _element,
    void*       _context
);

/**
 * @brief A predicate that holds for no element.
 *
 * @param[in] _element  unused.
 * @param[in] _context  unused.
 * @return false.
 */
bool
d_test_af_always_false(
    const void* _element,
    void*       _context
);

/**
 * @brief Compares two int elements.
 *
 * @param[in] _a        the first int.
 * @param[in] _b        the second int.
 * @param[in] _context  unused.
 * @return a negative value if *_a < *_b, 0 if they are equal, a positive value
 *         otherwise.
 */
int
d_test_af_compare_int(
    const void* _a,
    const void* _b,
    void*       _context
);


//==============================================================================
// 2.  ARRAY FILTER RESULT STRUCTURE TESTS
//==============================================================================
// dj_contiguous_filter_result struct members

bool
d_tests_array_filter_result_struct(
    struct dj_test_suite* _suite
);

// dj_filter_result_type enum values
bool
d_tests_array_filter_result_status_enum(
    struct dj_test_suite* _suite
);

// 2.1    aggregation function
//------------------------------------------------------------------------------
bool
d_tests_array_filter_result_all(
    struct dj_test_suite* _suite
);


//==============================================================================
// 3.  SINGLE-OPERATION FILTER FUNCTIONS
//==============================================================================
// ii.i.  take operations
// d_contiguous_filter_take_first function

bool
d_tests_array_filter_take_first(
    struct dj_test_suite* _suite
);

// d_contiguous_filter_take_last function
bool
d_tests_array_filter_take_last(
    struct dj_test_suite* _suite
);

// d_contiguous_filter_take_nth function
bool
d_tests_array_filter_take_nth(
    struct dj_test_suite* _suite
);

// d_contiguous_filter_head function
bool
d_tests_array_filter_head(
    struct dj_test_suite* _suite
);

// d_contiguous_filter_tail function
bool
d_tests_array_filter_tail(
    struct dj_test_suite* _suite
);

// ii.ii. skip operations
// d_contiguous_filter_skip_first function
bool
d_tests_array_filter_skip_first(
    struct dj_test_suite* _suite
);

// d_contiguous_filter_skip_last function
bool
d_tests_array_filter_skip_last(
    struct dj_test_suite* _suite
);

// d_contiguous_filter_init function
bool
d_tests_array_filter_init(
    struct dj_test_suite* _suite
);

// d_contiguous_filter_rest function
bool
d_tests_array_filter_rest(
    struct dj_test_suite* _suite
);

// ii.iii. range and slice operations
// d_contiguous_filter_range function
bool
d_tests_array_filter_range(
    struct dj_test_suite* _suite
);

// d_contiguous_filter_slice function
bool
d_tests_array_filter_slice(
    struct dj_test_suite* _suite
);

// ii.iv. predicate-based operations
// d_contiguous_filter_where function
bool
d_tests_array_filter_where(
    struct dj_test_suite* _suite
);

// d_contiguous_filter_where_not function
bool
d_tests_array_filter_where_not(
    struct dj_test_suite* _suite
);

// ii.v.  index-based operations
// d_contiguous_filter_at_indices function
bool
d_tests_array_filter_at_indices(
    struct dj_test_suite* _suite
);

// ii.vi. transformation operations
// d_contiguous_filter_distinct function
bool
d_tests_array_filter_distinct(
    struct dj_test_suite* _suite
);

// d_contiguous_filter_reverse function
bool
d_tests_array_filter_reverse(
    struct dj_test_suite* _suite
);

// 3.1    aggregation function
//------------------------------------------------------------------------------
bool
d_tests_array_filter_single_op_all(
    struct dj_test_suite* _suite
);


//==============================================================================
// 4.  IN-PLACE FILTER OPERATIONS
//==============================================================================
// d_contiguous_filter_in_place function

bool
d_tests_array_filter_in_place(
    struct dj_test_suite* _suite
);

// d_contiguous_filter_in_place_not function
bool
d_tests_array_filter_in_place_not(
    struct dj_test_suite* _suite
);

// d_contiguous_filter_in_place_take_first function
bool
d_tests_array_filter_in_place_take_first(
    struct dj_test_suite* _suite
);

// d_contiguous_filter_in_place_skip_first function
bool
d_tests_array_filter_in_place_skip_first(
    struct dj_test_suite* _suite
);

// d_contiguous_filter_in_place_distinct function
bool
d_tests_array_filter_in_place_distinct(
    struct dj_test_suite* _suite
);

// 4.1    aggregation function
//------------------------------------------------------------------------------
bool
d_tests_array_filter_in_place_all(
    struct dj_test_suite* _suite
);


//==============================================================================
// 5.  CHAIN AND COMBINATOR APPLICATION
//==============================================================================
// d_contiguous_filter_apply_chain function

bool
d_tests_array_filter_apply_chain(
    struct dj_test_suite* _suite
);

// d_contiguous_filter_apply_union function
bool
d_tests_array_filter_apply_union(
    struct dj_test_suite* _suite
);

// d_contiguous_filter_apply_intersection function
bool
d_tests_array_filter_apply_intersection(
    struct dj_test_suite* _suite
);

// d_contiguous_filter_apply_difference function
bool
d_tests_array_filter_apply_difference(
    struct dj_test_suite* _suite
);

// 5.1    aggregation function
//------------------------------------------------------------------------------
bool
d_tests_array_filter_chain_all(
    struct dj_test_suite* _suite
);


//==============================================================================
// 6.  QUERY FUNCTIONS
//==============================================================================
// d_contiguous_filter_count_where function

bool
d_tests_array_filter_count_where(
    struct dj_test_suite* _suite
);

// d_contiguous_filter_any_match function
bool
d_tests_array_filter_any_match(
    struct dj_test_suite* _suite
);

// d_contiguous_filter_all_match function
bool
d_tests_array_filter_all_match(
    struct dj_test_suite* _suite
);

// d_contiguous_filter_none_match function
bool
d_tests_array_filter_none_match(
    struct dj_test_suite* _suite
);

// d_contiguous_filter_find_first function
bool
d_tests_array_filter_find_first(
    struct dj_test_suite* _suite
);

// d_contiguous_filter_find_last function
bool
d_tests_array_filter_find_last(
    struct dj_test_suite* _suite
);

// 6.1    aggregation function
//------------------------------------------------------------------------------
bool
d_tests_array_filter_query_all(
    struct dj_test_suite* _suite
);


//==============================================================================
// 7.  RESULT MANAGEMENT
//==============================================================================
// d_contiguous_filter_result_data function

bool
d_tests_array_filter_result_data(
    struct dj_test_suite* _suite
);

// d_contiguous_filter_result_count function
bool
d_tests_array_filter_result_count_fn(
    struct dj_test_suite* _suite
);

// d_contiguous_filter_result_ok function
bool
d_tests_array_filter_result_ok(
    struct dj_test_suite* _suite
);

// d_contiguous_filter_result_release function
bool
d_tests_array_filter_result_release(
    struct dj_test_suite* _suite
);

// d_contiguous_filter_result_free function
bool
d_tests_array_filter_result_free(
    struct dj_test_suite* _suite
);

// 7.1    aggregation function
//------------------------------------------------------------------------------
bool
d_tests_array_filter_result_mgmt_all(
    struct dj_test_suite* _suite
);


//==============================================================================
// 8.  CONVENIENCE MACROS
//==============================================================================
// D_CONTIGUOUS_FILTER_WHERE macro

bool
d_tests_array_filter_macro_where(
    struct dj_test_suite* _suite
);

// D_CONTIGUOUS_FILTER_WHERE_CTX macro
bool
d_tests_array_filter_macro_where_ctx(
    struct dj_test_suite* _suite
);

// D_CONTIGUOUS_FILTER_FIRST_N macro
bool
d_tests_array_filter_macro_first_n(
    struct dj_test_suite* _suite
);

// D_CONTIGUOUS_FILTER_LAST_N macro
bool
d_tests_array_filter_macro_last_n(
    struct dj_test_suite* _suite
);

// D_CONTIGUOUS_FILTER_RANGE macro
bool
d_tests_array_filter_macro_range(
    struct dj_test_suite* _suite
);

// D_CONTIGUOUS_FILTER_SLICE macro
bool
d_tests_array_filter_macro_slice(
    struct dj_test_suite* _suite
);

// D_CONTIGUOUS_FILTER_DISTINCT macro
bool
d_tests_array_filter_macro_distinct(
    struct dj_test_suite* _suite
);

// D_CONTIGUOUS_FILTER_IN_PLACE macro
bool
d_tests_array_filter_macro_in_place(
    struct dj_test_suite* _suite
);

// 8.1    aggregation function
//------------------------------------------------------------------------------
bool
d_tests_array_filter_macro_all(
    struct dj_test_suite* _suite
);


//==============================================================================
// 9.  FLUENT BUILDER HELPERS
//==============================================================================
// D_CONTIGUOUS_FILTER_BEGIN / D_CONTIGUOUS_FILTER_END macros

bool
d_tests_array_filter_builder_begin_end(
    struct dj_test_suite* _suite
);

// d_contiguous_filter_apply_builder function
bool
d_tests_array_filter_apply_builder(
    struct dj_test_suite* _suite
);

// fluent builder multi-step chain
bool
d_tests_array_filter_builder_multi_step(
    struct dj_test_suite* _suite
);

// 9.1    aggregation function
//------------------------------------------------------------------------------
bool
d_tests_array_filter_builder_all(
    struct dj_test_suite* _suite
);


//==============================================================================
// 10. MODULE-LEVEL AGGREGATION
//==============================================================================

bool
d_tests_array_filter_run_all(
    struct dj_test_suite* _suite
);


#endif  // DJINTERP_TESTS_CONTIGUOUS_FILTER_
