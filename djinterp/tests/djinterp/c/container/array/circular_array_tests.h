/*******************************************************************************
* djinterp [container]                                    circular_array_tests.h
*
*   Unit test declarations for `circular_array.h` module.
*   Provides comprehensive testing of all dj_circular_array functions including
* constructors, element access, push/pop operations, query functions, search
* functions, utility functions, and memory management.
*
*
* requires:  C17
* path:      /tests/djinterp/c/container/array/circular_array_tests.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2025.01.31
*                                                            revised: 2026.12.27
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  CONSTRUCTOR FUNCTION TESTS
    --------------------------
    1.  aggregation function
2.  ELEMENT ACCESS FUNCTION TESTS
    -----------------------------
    1.  aggregation function
3.  MODIFICATION FUNCTION TESTS - PUSH/POP OPERATIONS
    -------------------------------------------------
    1.  aggregation function
4.  BULK OPERATION FUNCTION TESTS
    -----------------------------
    1.  aggregation function
5.  QUERY FUNCTION TESTS
    --------------------
    1.  aggregation function
6.  SEARCH FUNCTION TESTS
    ---------------------
    1.  aggregation function
7.  CONVERSION FUNCTION TESTS
    -------------------------
    1.  aggregation function
8.  UTILITY AND MEMORY MANAGEMENT FUNCTION TESTS
    --------------------------------------------
    1.  aggregation function
9.  MODULE-LEVEL AGGREGATION
    ------------------------
*/

#ifndef DJINTERP_TESTS_CIRCULAR_ARRAY_
#define DJINTERP_TESTS_CIRCULAR_ARRAY_ 1

// std
#include <stdlib.h>  // NULL, size_t, free (the suite's)
// djinterp
#include "../../../../../inc/djinterp/c/djinterp.h"  // framework root
#include "../../../../../inc/djinterp/c/container/array/circular_array.h"  // dj_circular_array (the suite's)
#include "../../../../../inc/djinterp/modules/test/c/test_suite.h"  // DTest's C face


//==============================================================================
// 1.  CONSTRUCTOR FUNCTION TESTS
//==============================================================================

bool
d_tests_circular_array_new(
    struct dj_test_suite* _suite
);

bool
d_tests_circular_array_new_default_capacity(
    struct dj_test_suite* _suite
);

bool
d_tests_circular_array_new_from_arr(
    struct dj_test_suite* _suite
);

bool
d_tests_circular_array_new_from_args(
    struct dj_test_suite* _suite
);

bool
d_tests_circular_array_new_copy(
    struct dj_test_suite* _suite
);

bool
d_tests_circular_array_new_copy_resized(
    struct dj_test_suite* _suite
);

bool
d_tests_circular_array_new_fill(
    struct dj_test_suite* _suite
);

// 1.1    aggregation function
//------------------------------------------------------------------------------
bool
d_tests_circular_array_constructor_all(
    struct dj_test_suite* _suite
);


//==============================================================================
// 2.  ELEMENT ACCESS FUNCTION TESTS
//==============================================================================

bool
d_tests_circular_array_get(
    struct dj_test_suite* _suite
);

bool
d_tests_circular_array_set(
    struct dj_test_suite* _suite
);

bool
d_tests_circular_array_front(
    struct dj_test_suite* _suite
);

bool
d_tests_circular_array_back(
    struct dj_test_suite* _suite
);

bool
d_tests_circular_array_peek(
    struct dj_test_suite* _suite
);

bool
d_tests_circular_array_peek_back(
    struct dj_test_suite* _suite
);

// 2.1    aggregation function
//------------------------------------------------------------------------------
bool
d_tests_circular_array_access_all(
    struct dj_test_suite* _suite
);


//==============================================================================
// 3.  MODIFICATION FUNCTION TESTS - PUSH/POP OPERATIONS
//==============================================================================

bool
d_tests_circular_array_push(
    struct dj_test_suite* _suite
);

bool
d_tests_circular_array_push_front(
    struct dj_test_suite* _suite
);

bool
d_tests_circular_array_push_back(
    struct dj_test_suite* _suite
);

bool
d_tests_circular_array_push_all(
    struct dj_test_suite* _suite
);

bool
d_tests_circular_array_push_all_front(
    struct dj_test_suite* _suite
);

bool
d_tests_circular_array_pop(
    struct dj_test_suite* _suite
);

bool
d_tests_circular_array_pop_front(
    struct dj_test_suite* _suite
);

bool
d_tests_circular_array_pop_back(
    struct dj_test_suite* _suite
);

bool
d_tests_circular_array_pop_to(
    struct dj_test_suite* _suite
);

bool
d_tests_circular_array_push_overwrite(
    struct dj_test_suite* _suite
);

// 3.1    aggregation function
//------------------------------------------------------------------------------
bool
d_tests_circular_array_modification_all(
    struct dj_test_suite* _suite
);


//==============================================================================
// 4.  BULK OPERATION FUNCTION TESTS
//==============================================================================

bool
d_tests_circular_array_clear(
    struct dj_test_suite* _suite
);

bool
d_tests_circular_array_fill(
    struct dj_test_suite* _suite
);

bool
d_tests_circular_array_rotate_left(
    struct dj_test_suite* _suite
);

bool
d_tests_circular_array_rotate_right(
    struct dj_test_suite* _suite
);

bool
d_tests_circular_array_reverse(
    struct dj_test_suite* _suite
);

bool
d_tests_circular_array_swap(
    struct dj_test_suite* _suite
);

// 4.1    aggregation function
//------------------------------------------------------------------------------
bool
d_tests_circular_array_bulk_all(
    struct dj_test_suite* _suite
);


//==============================================================================
// 5.  QUERY FUNCTION TESTS
//==============================================================================

bool
d_tests_circular_array_is_empty(
    struct dj_test_suite* _suite
);

bool
d_tests_circular_array_is_full(
    struct dj_test_suite* _suite
);

bool
d_tests_circular_array_count(
    struct dj_test_suite* _suite
);

bool
d_tests_circular_array_capacity(
    struct dj_test_suite* _suite
);

bool
d_tests_circular_array_available_space(
    struct dj_test_suite* _suite
);

bool
d_tests_circular_array_element_size(
    struct dj_test_suite* _suite
);

// 5.1    aggregation function
//------------------------------------------------------------------------------
bool
d_tests_circular_array_query_all(
    struct dj_test_suite* _suite
);


//==============================================================================
// 6.  SEARCH FUNCTION TESTS
//==============================================================================

bool
d_tests_circular_array_contains(
    struct dj_test_suite* _suite
);

bool
d_tests_circular_array_find(
    struct dj_test_suite* _suite
);

bool
d_tests_circular_array_find_last(
    struct dj_test_suite* _suite
);

bool
d_tests_circular_array_count_value(
    struct dj_test_suite* _suite
);

// 6.1    aggregation function
//------------------------------------------------------------------------------
bool
d_tests_circular_array_search_all(
    struct dj_test_suite* _suite
);


//==============================================================================
// 7.  CONVERSION FUNCTION TESTS
//==============================================================================

bool
d_tests_circular_array_to_linear_array(
    struct dj_test_suite* _suite
);

bool
d_tests_circular_array_to_d_array(
    struct dj_test_suite* _suite
);

bool
d_tests_circular_array_copy_to(
    struct dj_test_suite* _suite
);

// 7.1    aggregation function
//------------------------------------------------------------------------------
bool
d_tests_circular_array_conversion_all(
    struct dj_test_suite* _suite
);


//==============================================================================
// 8.  UTILITY AND MEMORY MANAGEMENT FUNCTION TESTS
//==============================================================================

bool
d_tests_circular_array_sort(
    struct dj_test_suite* _suite
);

bool
d_tests_circular_array_linearize(
    struct dj_test_suite* _suite
);

bool
d_tests_circular_array_free(
    struct dj_test_suite* _suite
);

bool
d_tests_circular_array_free_deep(
    struct dj_test_suite* _suite
);

// 8.1    aggregation function
//------------------------------------------------------------------------------
bool
d_tests_circular_array_utility_all(
    struct dj_test_suite* _suite
);


//==============================================================================
// 9.  MODULE-LEVEL AGGREGATION
//==============================================================================

bool
d_tests_circular_array_run_all(
    struct dj_test_suite* _suite
);


#endif  // DJINTERP_TESTS_CIRCULAR_ARRAY_
