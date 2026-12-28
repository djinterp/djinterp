/*******************************************************************************
* djinterp [container]                                     vector_common_tests.h
*
*   Unit test declarations for `vector_common.h` module.
*   Provides comprehensive testing of all vector_common utility functions
* including initialization, capacity management, element manipulation,
* append/prepend operations, resize operations, access functions, query
* functions, utility functions, and cleanup.
*
*
* requires:  C17
* path:      /tests/djinterp/c/container/vector/vector_common_tests.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2025.01.29
*                                                            revised: 2026.12.27
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  INITIALIZATION FUNCTION TESTS
    -----------------------------
    1.  aggregation function
2.  CAPACITY MANAGEMENT FUNCTION TESTS
    ----------------------------------
    1.  aggregation function
3.  ELEMENT MANIPULATION FUNCTION TESTS
    -----------------------------------
    1.  aggregation function
4.  APPEND/EXTEND FUNCTION TESTS
    ----------------------------
    1.  aggregation function
5.  RESIZE FUNCTION TESTS
    ---------------------
    1.  aggregation function
6.  ACCESS FUNCTION TESTS
    ---------------------
    1.  aggregation function
7.  QUERY FUNCTION TESTS
    --------------------
    1.  aggregation function
8.  UTILITY FUNCTION TESTS
    ----------------------
    1.  aggregation function
9.  CLEANUP FUNCTION TESTS
    ----------------------
    1.  aggregation function
10. MODULE-LEVEL AGGREGATION
    ------------------------
*/

#ifndef DJINTERP_TESTS_VECTOR_COMMON_
#define DJINTERP_TESTS_VECTOR_COMMON_ 1

// std
#include <stddef.h>  // size_t, NULL (the suite's)
#include <stdlib.h>  // size_t, NULL, malloc (the suite's)
#include <string.h>  // strcmp, memset (the suite's)
// djinterp
#include "../../../../../inc/djinterp/c/container/vector/vector_common.h"  // d_vector_common_at (the suite's)
#include "../../../../../inc/djinterp/c/string_fn.h"  // d_strcpy_s (the suite's)
#include "../../../../../inc/djinterp/modules/test/c/test_suite.h"  // DTest's C face
// re_std
#include "../../../../../inc/re_std/c/cstdint/dstdint.h"  // fixed-width integers


//==============================================================================
// 1.  INITIALIZATION FUNCTION TESTS
//==============================================================================

bool
d_tests_vector_common_init(
    struct dj_test_suite* _suite
);

bool
d_tests_vector_common_init_from_array(
    struct dj_test_suite* _suite
);

bool
d_tests_vector_common_init_from_args(
    struct dj_test_suite* _suite
);

bool
d_tests_vector_common_init_copy(
    struct dj_test_suite* _suite
);

bool
d_tests_vector_common_init_fill(
    struct dj_test_suite* _suite
);

// 1.1    aggregation function
//------------------------------------------------------------------------------
bool
d_tests_vector_common_init_all(
    struct dj_test_suite* _suite
);


//==============================================================================
// 2.  CAPACITY MANAGEMENT FUNCTION TESTS
//==============================================================================

bool
d_tests_vector_common_reserve(
    struct dj_test_suite* _suite
);

bool
d_tests_vector_common_shrink_to_fit(
    struct dj_test_suite* _suite
);

bool
d_tests_vector_common_ensure_capacity(
    struct dj_test_suite* _suite
);

bool
d_tests_vector_common_grow(
    struct dj_test_suite* _suite
);

bool
d_tests_vector_common_next_capacity(
    struct dj_test_suite* _suite
);

bool
d_tests_vector_common_maybe_shrink(
    struct dj_test_suite* _suite
);

bool
d_tests_vector_common_available(
    struct dj_test_suite* _suite
);

// 2.1    aggregation function
//------------------------------------------------------------------------------
bool
d_tests_vector_common_capacity_all(
    struct dj_test_suite* _suite
);


//==============================================================================
// 3.  ELEMENT MANIPULATION FUNCTION TESTS
//==============================================================================

bool
d_tests_vector_common_push_back(
    struct dj_test_suite* _suite
);

bool
d_tests_vector_common_push_front(
    struct dj_test_suite* _suite
);

bool
d_tests_vector_common_pop_back(
    struct dj_test_suite* _suite
);

bool
d_tests_vector_common_pop_front(
    struct dj_test_suite* _suite
);

bool
d_tests_vector_common_insert_element(
    struct dj_test_suite* _suite
);

bool
d_tests_vector_common_insert_elements(
    struct dj_test_suite* _suite
);

bool
d_tests_vector_common_erase(
    struct dj_test_suite* _suite
);

bool
d_tests_vector_common_erase_through(
    struct dj_test_suite* _suite
);

// 3.1    aggregation function
//------------------------------------------------------------------------------
bool
d_tests_vector_common_element_all(
    struct dj_test_suite* _suite
);


//==============================================================================
// 4.  APPEND/EXTEND FUNCTION TESTS
//==============================================================================

bool
d_tests_vector_common_append_element(
    struct dj_test_suite* _suite
);

bool
d_tests_vector_common_append_elements(
    struct dj_test_suite* _suite
);

bool
d_tests_vector_common_prepend_element(
    struct dj_test_suite* _suite
);

bool
d_tests_vector_common_prepend_elements(
    struct dj_test_suite* _suite
);

// 4.1    aggregation function
//------------------------------------------------------------------------------
bool
d_tests_vector_common_append_all(
    struct dj_test_suite* _suite
);


//==============================================================================
// 5.  RESIZE FUNCTION TESTS
//==============================================================================

bool
d_tests_vector_common_resize(
    struct dj_test_suite* _suite
);

bool
d_tests_vector_common_resize_fill(
    struct dj_test_suite* _suite
);

// 5.1    aggregation function
//------------------------------------------------------------------------------
bool
d_tests_vector_common_resize_all(
    struct dj_test_suite* _suite
);


//==============================================================================
// 6.  ACCESS FUNCTION TESTS
//==============================================================================

bool
d_tests_vector_common_at(
    struct dj_test_suite* _suite
);

bool
d_tests_vector_common_front(
    struct dj_test_suite* _suite
);

bool
d_tests_vector_common_back(
    struct dj_test_suite* _suite
);

bool
d_tests_vector_common_data(
    struct dj_test_suite* _suite
);

// 6.1    aggregation function
//------------------------------------------------------------------------------
bool
d_tests_vector_common_access_all(
    struct dj_test_suite* _suite
);


//==============================================================================
// 7.  QUERY FUNCTION TESTS
//==============================================================================

bool
d_tests_vector_common_is_empty(
    struct dj_test_suite* _suite
);

bool
d_tests_vector_common_is_full(
    struct dj_test_suite* _suite
);

bool
d_tests_vector_common_size(
    struct dj_test_suite* _suite
);

bool
d_tests_vector_common_capacity_query(
    struct dj_test_suite* _suite
);

// 7.1    aggregation function
//------------------------------------------------------------------------------
bool
d_tests_vector_common_query_all(
    struct dj_test_suite* _suite
);


//==============================================================================
// 8.  UTILITY FUNCTION TESTS
//==============================================================================

bool
d_tests_vector_common_swap(
    struct dj_test_suite* _suite
);

bool
d_tests_vector_common_copy_to(
    struct dj_test_suite* _suite
);

// 8.1    aggregation function
//------------------------------------------------------------------------------
bool
d_tests_vector_common_utility_all(
    struct dj_test_suite* _suite
);


//==============================================================================
// 9.  CLEANUP FUNCTION TESTS
//==============================================================================

bool
d_tests_vector_common_free_elements(
    struct dj_test_suite* _suite
);

// 9.1    aggregation function
//------------------------------------------------------------------------------
bool
d_tests_vector_common_cleanup_all(
    struct dj_test_suite* _suite
);


//==============================================================================
// 10. MODULE-LEVEL AGGREGATION
//==============================================================================

bool
d_tests_vector_common_run_all(
    struct dj_test_suite* _suite
);


#endif  // DJINTERP_TESTS_VECTOR_COMMON_
