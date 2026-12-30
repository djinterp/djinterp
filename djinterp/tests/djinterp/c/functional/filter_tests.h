/*******************************************************************************
* djinterp [functional]                                           filter_tests.h
*
*   Unit test declarations for `filter.h` module.
*   Provides comprehensive testing of all filter operations, chain management,
* combinators, execution, utility functions, iterator interface, fluent
* builder, and convenience macros.
*
*
* requires:  C17
* path:      /tests/djinterp/c/functional/filter_tests.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.02.11
*                                                            revised: 2026.12.27
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  FILTER OPERATION TESTS
    ----------------------
    1.  aggregation function
2.  FILTER CHAIN MANAGEMENT TESTS
    -----------------------------
    1.  aggregation function
3.  FILTER COMBINATOR TESTS
    -----------------------
    1.  aggregation function
4.  EXECUTION AND APPLICATION TESTS
    -------------------------------
    1.  aggregation function
5.  UTILITY FUNCTION TESTS
    ----------------------
    1.  aggregation function
6.  ITERATOR INTERFACE TESTS
    ------------------------
    1.  aggregation function
7.  FLUENT FILTER BUILDER TESTS
    ---------------------------
    1.  aggregation function
8.  CONVENIENCE MACRO TESTS
    -----------------------
    1.  aggregation function
9.  COMPLETENESS TESTS
    ------------------
    1.  aggregation function
10. MODULE-LEVEL AGGREGATION
    ------------------------
*/

#ifndef DJINTERP_TESTS_FILTER_STANDALONE_
#define DJINTERP_TESTS_FILTER_STANDALONE_ 1

// std
#include <stddef.h>  // NULL, size_t (the suite's)
#include <stdlib.h>  // free, NULL, size_t (the suite's)
// djinterp
#include "../../../../inc/djinterp/c/djinterp.h"  // framework root
#include "../../../../inc/djinterp/c/string_fn.h"  // d_strdup (the suite's)
#include "../../../../inc/djinterp/c/functional/filter.h"  // dj_filter_operation
#include "../../../../inc/djinterp/modules/test/c/test_suite.h"  // DTest's C face
// re_std
#include "../../../../inc/re_std/c/cstdint/dstdint.h"  // fixed-width integers


// d_tests_filter_op_release
//   helper: frees an operation a test made and still owns, its contents and
// then the operation; NULL is ignored. (An operation added to a chain is
// freed with free alone: the chain holds its contents.)
void
d_tests_filter_op_release(
    struct dj_filter_operation* _op
);


//==============================================================================
// 1.  FILTER OPERATION TESTS
//==============================================================================

bool
d_tests_filter_op_take(
    struct dj_test_suite* _suite
);

bool
d_tests_filter_op_skip(
    struct dj_test_suite* _suite
);

bool
d_tests_filter_op_range_slice(
    struct dj_test_suite* _suite
);

bool
d_tests_filter_op_where(
    struct dj_test_suite* _suite
);

bool
d_tests_filter_op_indices(
    struct dj_test_suite* _suite
);

bool
d_tests_filter_op_distinct_reverse(
    struct dj_test_suite* _suite
);

bool
d_tests_filter_op_free(
    struct dj_test_suite* _suite
);

// 1.1    aggregation function
//------------------------------------------------------------------------------
bool
d_tests_filter_operations_all(
    struct dj_test_suite* _suite
);


//==============================================================================
// 2.  FILTER CHAIN MANAGEMENT TESTS
//==============================================================================

bool
d_tests_filter_chain_create(
    struct dj_test_suite* _suite
);

bool
d_tests_filter_chain_add(
    struct dj_test_suite* _suite
);

bool
d_tests_filter_chain_convenience(
    struct dj_test_suite* _suite
);

bool
d_tests_filter_chain_combine(
    struct dj_test_suite* _suite
);

bool
d_tests_filter_chain_manipulate(
    struct dj_test_suite* _suite
);

bool
d_tests_filter_chain_properties(
    struct dj_test_suite* _suite
);

// 2.1    aggregation function
//------------------------------------------------------------------------------
bool
d_tests_filter_chain_all(
    struct dj_test_suite* _suite
);


//==============================================================================
// 3.  FILTER COMBINATOR TESTS
//==============================================================================

bool
d_tests_filter_union(
    struct dj_test_suite* _suite
);

bool
d_tests_filter_intersection(
    struct dj_test_suite* _suite
);

bool
d_tests_filter_difference(
    struct dj_test_suite* _suite
);

// 3.1    aggregation function
//------------------------------------------------------------------------------
bool
d_tests_filter_combinators_all(
    struct dj_test_suite* _suite
);


//==============================================================================
// 4.  EXECUTION AND APPLICATION TESTS
//==============================================================================

bool
d_tests_filter_apply_operation(
    struct dj_test_suite* _suite
);

bool
d_tests_filter_apply_chain(
    struct dj_test_suite* _suite
);

bool
d_tests_filter_apply_combinators(
    struct dj_test_suite* _suite
);

bool
d_tests_filter_counting(
    struct dj_test_suite* _suite
);

bool
d_tests_filter_get_indices(
    struct dj_test_suite* _suite
);

bool
d_tests_filter_in_place(
    struct dj_test_suite* _suite
);

bool
d_tests_filter_result_free(
    struct dj_test_suite* _suite
);

bool
d_tests_filter_matches_element(
    struct dj_test_suite* _suite
);

// 4.1    aggregation function
//------------------------------------------------------------------------------
bool
d_tests_filter_execution_all(
    struct dj_test_suite* _suite
);


//==============================================================================
// 5.  UTILITY FUNCTION TESTS
//==============================================================================

bool
d_tests_filter_validation(
    struct dj_test_suite* _suite
);

bool
d_tests_filter_to_string(
    struct dj_test_suite* _suite
);

bool
d_tests_filter_from_string(
    struct dj_test_suite* _suite
);

bool
d_tests_filter_optimize(
    struct dj_test_suite* _suite
);

bool
d_tests_filter_estimate(
    struct dj_test_suite* _suite
);

// 5.1    aggregation function
//------------------------------------------------------------------------------
bool
d_tests_filter_utility_all(
    struct dj_test_suite* _suite
);


//==============================================================================
// 6.  ITERATOR INTERFACE TESTS
//==============================================================================

bool
d_tests_filter_iterator_create(
    struct dj_test_suite* _suite
);

bool
d_tests_filter_iterator_traverse(
    struct dj_test_suite* _suite
);

bool
d_tests_filter_iterator_reset(
    struct dj_test_suite* _suite
);

bool
d_tests_filter_iterator_edge(
    struct dj_test_suite* _suite
);

// 6.1    aggregation function
//------------------------------------------------------------------------------
bool
d_tests_filter_iterator_all(
    struct dj_test_suite* _suite
);


//==============================================================================
// 7.  FLUENT FILTER BUILDER TESTS
//==============================================================================

bool
d_tests_filter_builder_create(
    struct dj_test_suite* _suite
);

bool
d_tests_filter_builder_fluent(
    struct dj_test_suite* _suite
);

bool
d_tests_filter_builder_finalize(
    struct dj_test_suite* _suite
);

bool
d_tests_filter_builder_errors(
    struct dj_test_suite* _suite
);

// 7.1    aggregation function
//------------------------------------------------------------------------------
bool
d_tests_filter_builder_all(
    struct dj_test_suite* _suite
);


//==============================================================================
// 8.  CONVENIENCE MACRO TESTS
//==============================================================================

bool
d_tests_filter_macros_single(
    struct dj_test_suite* _suite
);

bool
d_tests_filter_macros_fluent(
    struct dj_test_suite* _suite
);

// 8.1    aggregation function
//------------------------------------------------------------------------------
bool
d_tests_filter_macros_all(
    struct dj_test_suite* _suite
);


//==============================================================================
// 9.  COMPLETENESS TESTS
//==============================================================================

bool
d_tests_filter_copies_own(
    struct dj_test_suite* _suite
);

bool
d_tests_filter_text_complete(
    struct dj_test_suite* _suite
);

bool
d_tests_filter_elements_complete(
    struct dj_test_suite* _suite
);

bool
d_tests_filter_builder_complete(
    struct dj_test_suite* _suite
);

// 9.1    aggregation function
bool
d_tests_filter_complete_all(
    struct dj_test_suite* _suite
);


//==============================================================================
// 10.  MODULE-LEVEL AGGREGATION
//==============================================================================

bool
d_tests_filter_run_all(
    struct dj_test_suite* _suite
);


#endif  // DJINTERP_TESTS_FILTER_STANDALONE_
