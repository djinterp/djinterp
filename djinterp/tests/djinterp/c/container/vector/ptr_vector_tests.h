/*******************************************************************************
* djinterp [container]                                        ptr_vector_tests.h
*
*   Unit test declarations for `ptr_vector.h` module.
*   Provides comprehensive testing of all dj_ptr_vector struct wrapper functions
* including constructors, capacity management, element manipulation,
* append/prepend operations, resize operations, access functions, query
* functions, search functions, utility functions, iteration helpers, and
* destructor operations.
*
*
* requires:  C17
* path:      /tests/djinterp/c/container/vector/ptr_vector_tests.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2025.01.29
*                                                            revised: 2026.12.27
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  CONSTRUCTOR FUNCTION TESTS
    --------------------------
2.  CAPACITY MANAGEMENT FUNCTION TESTS
    ----------------------------------
3.  ELEMENT MANIPULATION FUNCTION TESTS
    -----------------------------------
4.  APPEND/EXTEND FUNCTION TESTS
    ----------------------------
5.  RESIZE FUNCTION TESTS
    ---------------------
6.  ACCESS FUNCTION TESTS
    ---------------------
7.  QUERY FUNCTION TESTS
    --------------------
8.  SEARCH FUNCTION TESTS
    ---------------------
9.  UTILITY FUNCTION TESTS
    ----------------------
10. ITERATION HELPER FUNCTION TESTS
    -------------------------------
11. DESTRUCTOR FUNCTION TESTS
    -------------------------
12. MODULE-LEVEL AGGREGATION
    ------------------------
*/

#ifndef DJINTERP_TESTS_PTR_VECTOR_
#define DJINTERP_TESTS_PTR_VECTOR_ 1

// std
#include <stddef.h>  // NULL, size_t (the suite's)
#include <stdlib.h>  // NULL, size_t, free (the suite's)
// djinterp
#include "../../../../../inc/djinterp/c/container/vector/ptr_vector.h"  // dj_ptr_vector (the suite's)
#include "../../../../../inc/djinterp/modules/test/c/test_suite.h"  // DTest's C face
// re_std
#include "../../../../../inc/re_std/c/cstdint/dstdint.h"  // fixed-width integers


//==============================================================================
// 1.  CONSTRUCTOR FUNCTION TESTS
//==============================================================================

bool
d_tests_ptr_vector_new(
    struct dj_test_suite* _suite
);

bool
d_tests_ptr_vector_new_default(
    struct dj_test_suite* _suite
);

bool
d_tests_ptr_vector_new_from_array(
    struct dj_test_suite* _suite
);

bool
d_tests_ptr_vector_new_from_args(
    struct dj_test_suite* _suite
);

bool
d_tests_ptr_vector_new_copy(
    struct dj_test_suite* _suite
);

bool
d_tests_ptr_vector_new_fill(
    struct dj_test_suite* _suite
);

bool
d_tests_ptr_vector_new_merge(
    struct dj_test_suite* _suite
);

/* 1.   aggregation function */
bool
d_tests_ptr_vector_constructor_all(
    struct dj_test_suite* _suite
);


//==============================================================================
// 2.  CAPACITY MANAGEMENT FUNCTION TESTS
//==============================================================================

bool
d_tests_ptr_vector_reserve(
    struct dj_test_suite* _suite
);

bool
d_tests_ptr_vector_shrink_to_fit(
    struct dj_test_suite* _suite
);

bool
d_tests_ptr_vector_ensure_capacity(
    struct dj_test_suite* _suite
);

bool
d_tests_ptr_vector_available(
    struct dj_test_suite* _suite
);

/* 2.  aggregation function */
bool
d_tests_ptr_vector_capacity_all(
    struct dj_test_suite* _suite
);


//==============================================================================
// 3.  ELEMENT MANIPULATION FUNCTION TESTS
//==============================================================================

bool
d_tests_ptr_vector_push_back(
    struct dj_test_suite* _suite
);

bool
d_tests_ptr_vector_push_front(
    struct dj_test_suite* _suite
);

bool
d_tests_ptr_vector_pop_back(
    struct dj_test_suite* _suite
);

bool
d_tests_ptr_vector_pop_front(
    struct dj_test_suite* _suite
);

bool
d_tests_ptr_vector_insert(
    struct dj_test_suite* _suite
);

bool
d_tests_ptr_vector_insert_range(
    struct dj_test_suite* _suite
);

bool
d_tests_ptr_vector_erase(
    struct dj_test_suite* _suite
);

bool
d_tests_ptr_vector_erase_through(
    struct dj_test_suite* _suite
);

bool
d_tests_ptr_vector_remove(
    struct dj_test_suite* _suite
);

bool
d_tests_ptr_vector_clear(
    struct dj_test_suite* _suite
);

/* 3. aggregation function */
bool
d_tests_ptr_vector_element_all(
    struct dj_test_suite* _suite
);


//==============================================================================
// 4.  APPEND/EXTEND FUNCTION TESTS
//==============================================================================

bool
d_tests_ptr_vector_append(
    struct dj_test_suite* _suite
);

bool
d_tests_ptr_vector_append_vector(
    struct dj_test_suite* _suite
);

bool
d_tests_ptr_vector_prepend(
    struct dj_test_suite* _suite
);

bool
d_tests_ptr_vector_prepend_vector(
    struct dj_test_suite* _suite
);

/* 4.  aggregation function */
bool
d_tests_ptr_vector_append_all(
    struct dj_test_suite* _suite
);


//==============================================================================
// 5.  RESIZE FUNCTION TESTS
//==============================================================================

bool
d_tests_ptr_vector_resize(
    struct dj_test_suite* _suite
);

bool
d_tests_ptr_vector_resize_fill(
    struct dj_test_suite* _suite
);

/* 5.   aggregation function */
bool
d_tests_ptr_vector_resize_all(
    struct dj_test_suite* _suite
);


//==============================================================================
// 6.  ACCESS FUNCTION TESTS
//==============================================================================

bool
d_tests_ptr_vector_at(
    struct dj_test_suite* _suite
);

bool
d_tests_ptr_vector_front(
    struct dj_test_suite* _suite
);

bool
d_tests_ptr_vector_back(
    struct dj_test_suite* _suite
);

bool
d_tests_ptr_vector_data(
    struct dj_test_suite* _suite
);

bool
d_tests_ptr_vector_get(
    struct dj_test_suite* _suite
);

bool
d_tests_ptr_vector_set(
    struct dj_test_suite* _suite
);

/* 6.  aggregation function */
bool
d_tests_ptr_vector_access_all(
    struct dj_test_suite* _suite
);


//==============================================================================
// 7.  QUERY FUNCTION TESTS
//==============================================================================

bool
d_tests_ptr_vector_is_empty(
    struct dj_test_suite* _suite
);

bool
d_tests_ptr_vector_is_full(
    struct dj_test_suite* _suite
);

bool
d_tests_ptr_vector_size(
    struct dj_test_suite* _suite
);

bool
d_tests_ptr_vector_capacity_query(
    struct dj_test_suite* _suite
);

/* 7. aggregation function */
bool
d_tests_ptr_vector_query_all(
    struct dj_test_suite* _suite
);


//==============================================================================
// 8.  SEARCH FUNCTION TESTS
//==============================================================================

bool
d_tests_ptr_vector_find(
    struct dj_test_suite* _suite
);

bool
d_tests_ptr_vector_find_last(
    struct dj_test_suite* _suite
);

bool
d_tests_ptr_vector_find_ptr(
    struct dj_test_suite* _suite
);

bool
d_tests_ptr_vector_contains(
    struct dj_test_suite* _suite
);

bool
d_tests_ptr_vector_contains_ptr(
    struct dj_test_suite* _suite
);

bool
d_tests_ptr_vector_count_value(
    struct dj_test_suite* _suite
);

/* 8. aggregation function */
bool
d_tests_ptr_vector_search_all(
    struct dj_test_suite* _suite
);


//==============================================================================
// 9.  UTILITY FUNCTION TESTS
//==============================================================================

bool
d_tests_ptr_vector_swap(
    struct dj_test_suite* _suite
);

bool
d_tests_ptr_vector_reverse(
    struct dj_test_suite* _suite
);

bool
d_tests_ptr_vector_sort(
    struct dj_test_suite* _suite
);

bool
d_tests_ptr_vector_copy_to(
    struct dj_test_suite* _suite
);

/* 9.  aggregation function */
bool
d_tests_ptr_vector_utility_all(
    struct dj_test_suite* _suite
);


//==============================================================================
// 10. ITERATION HELPER FUNCTION TESTS
//==============================================================================

bool
d_tests_ptr_vector_foreach(
    struct dj_test_suite* _suite
);

bool
d_tests_ptr_vector_foreach_with_context(
    struct dj_test_suite* _suite
);

/* 10.   aggregation function */
bool
d_tests_ptr_vector_iteration_all(
    struct dj_test_suite* _suite
);


//==============================================================================
// 11. DESTRUCTOR FUNCTION TESTS
//==============================================================================

bool
d_tests_ptr_vector_free(
    struct dj_test_suite* _suite
);

bool
d_tests_ptr_vector_free_deep(
    struct dj_test_suite* _suite
);

bool
d_tests_ptr_vector_clear_deep(
    struct dj_test_suite* _suite
);

/* 11.  aggregation function */
bool
d_tests_ptr_vector_destructor_all(
    struct dj_test_suite* _suite
);

bool
d_tests_ptr_vector_storage_all(
    struct dj_test_suite* _suite
);


//==============================================================================
// 12. MODULE-LEVEL AGGREGATION
//==============================================================================

bool
d_tests_ptr_vector_run_all(
    struct dj_test_suite* _suite
);


#endif  // DJINTERP_TESTS_PTR_VECTOR_
