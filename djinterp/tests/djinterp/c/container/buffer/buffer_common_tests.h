/*******************************************************************************
* djinterp [container]                                     buffer_common_tests.h
*
*   Unit test declarations for `buffer_common.h` module.
*   Provides comprehensive testing of all d_buffer_common functions including
* initialization, capacity management, element access, insertion (resize and
* append modes), removal, state queries, search, copy, ordering, validation,
* and destruction.
*
*   NOTE: Section 9 (filter) is excluded because it depends on the external
* d_filter_expr / d_filter_evaluate API from filter.h, which is tested
* separately.
*
*
* requires:  C17
* path:      /tests/djinterp/c/container/buffer/buffer_common_tests.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.02.08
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
3.  ELEMENT ACCESS FUNCTION TESTS
    -----------------------------
    1.  aggregation function
4.  INSERTION (RESIZE MODE) FUNCTION TESTS
    --------------------------------------
    1.  aggregation function
5.  INSERTION (APPEND MODE / CHUNKED) FUNCTION TESTS
    ------------------------------------------------
    1.  aggregation function
6.  REMOVAL FUNCTION TESTS
    ----------------------
    1.  aggregation function
7.  STATE QUERY FUNCTION TESTS
    --------------------------
    1.  aggregation function
8.  SEARCH FUNCTION TESTS
    ---------------------
    1.  aggregation function
9.  COPY FUNCTION TESTS
    -------------------
    1.  aggregation function
10. ORDERING FUNCTION TESTS
    -----------------------
    1.  aggregation function
11. VALIDATION FUNCTION TESTS
    -------------------------
    1.  aggregation function
12. DESTRUCTION FUNCTION TESTS
    --------------------------
    1.  aggregation function
13. MODULE-LEVEL AGGREGATION
    ------------------------
*/

#ifndef DJINTERP_TESTS_BUFFER_COMMON_
#define DJINTERP_TESTS_BUFFER_COMMON_ 1

// std
#include <stddef.h>  // size_t, NULL (the suite's)
#include <stdlib.h>  // size_t, NULL, free (the suite's)
// djinterp
#include "../../../../../inc/djinterp/c/container/buffer/buffer_common.h"  // d_buffer_common_get_element (the suite's)
#include "../../../../../inc/djinterp/modules/test/c/test_suite.h"  // DTest's C face
// re_std
#include "../../../../../inc/re_std/c/cstdint/dstdint.h"  // fixed-width integers


//==============================================================================
// 1.  INITIALIZATION FUNCTION TESTS
//==============================================================================

bool
d_tests_buffer_common_init_sized(
    struct dj_test_suite* _suite
);

bool
d_tests_buffer_common_init_from_data(
    struct dj_test_suite* _suite
);

bool
d_tests_buffer_common_init_copy(
    struct dj_test_suite* _suite
);

bool
d_tests_buffer_common_init_fill(
    struct dj_test_suite* _suite
);

// 1.1    aggregation function
//------------------------------------------------------------------------------
bool
d_tests_buffer_common_init_all(
    struct dj_test_suite* _suite
);


//==============================================================================
// 2.  CAPACITY MANAGEMENT FUNCTION TESTS
//==============================================================================

bool
d_tests_buffer_common_alloc(
    struct dj_test_suite* _suite
);

bool
d_tests_buffer_common_out_of_memory(
    struct dj_test_suite* _suite
);

bool
d_tests_buffer_common_calc_growth(
    struct dj_test_suite* _suite
);

bool
d_tests_buffer_common_ensure_capacity(
    struct dj_test_suite* _suite
);

bool
d_tests_buffer_common_resize_to_fit(
    struct dj_test_suite* _suite
);

// 2.1    aggregation function
//------------------------------------------------------------------------------
bool
d_tests_buffer_common_capacity_all(
    struct dj_test_suite* _suite
);


//==============================================================================
// 3.  ELEMENT ACCESS FUNCTION TESTS
//==============================================================================

bool
d_tests_buffer_common_get_element(
    struct dj_test_suite* _suite
);

bool
d_tests_buffer_common_set_element(
    struct dj_test_suite* _suite
);

bool
d_tests_buffer_common_peek_front(
    struct dj_test_suite* _suite
);

bool
d_tests_buffer_common_peek_back(
    struct dj_test_suite* _suite
);

// 3.1    aggregation function
//------------------------------------------------------------------------------
bool
d_tests_buffer_common_access_all(
    struct dj_test_suite* _suite
);


//==============================================================================
// 4.  INSERTION (RESIZE MODE) FUNCTION TESTS
//==============================================================================

bool
d_tests_buffer_common_append_element(
    struct dj_test_suite* _suite
);

bool
d_tests_buffer_common_append_data(
    struct dj_test_suite* _suite
);

bool
d_tests_buffer_common_prepend_element(
    struct dj_test_suite* _suite
);

bool
d_tests_buffer_common_prepend_data(
    struct dj_test_suite* _suite
);

bool
d_tests_buffer_common_insert_element(
    struct dj_test_suite* _suite
);

bool
d_tests_buffer_common_insert_data(
    struct dj_test_suite* _suite
);

// 4.1    aggregation function
//------------------------------------------------------------------------------
bool
d_tests_buffer_common_insert_all(
    struct dj_test_suite* _suite
);


//==============================================================================
// 5.  INSERTION (APPEND MODE / CHUNKED) FUNCTION TESTS
//==============================================================================

bool
d_tests_buffer_common_chunk_new(
    struct dj_test_suite* _suite
);

bool
d_tests_buffer_common_chunk_free(
    struct dj_test_suite* _suite
);

bool
d_tests_buffer_common_chunk_list_init(
    struct dj_test_suite* _suite
);

bool
d_tests_buffer_common_chunk_list_free(
    struct dj_test_suite* _suite
);

bool
d_tests_buffer_common_append_element_chunked(
    struct dj_test_suite* _suite
);

bool
d_tests_buffer_common_append_data_chunked(
    struct dj_test_suite* _suite
);

bool
d_tests_buffer_common_consolidate(
    struct dj_test_suite* _suite
);

bool
d_tests_buffer_common_total_count(
    struct dj_test_suite* _suite
);

bool
d_tests_buffer_common_get_element_chunked(
    struct dj_test_suite* _suite
);

// 5.1    aggregation function
//------------------------------------------------------------------------------
bool
d_tests_buffer_common_chunked_all(
    struct dj_test_suite* _suite
);


//==============================================================================
// 6.  REMOVAL FUNCTION TESTS
//==============================================================================

bool
d_tests_buffer_common_remove_element(
    struct dj_test_suite* _suite
);

bool
d_tests_buffer_common_remove_range(
    struct dj_test_suite* _suite
);

bool
d_tests_buffer_common_consume_front(
    struct dj_test_suite* _suite
);

bool
d_tests_buffer_common_consume_back(
    struct dj_test_suite* _suite
);

// 6.1    aggregation function
//------------------------------------------------------------------------------
bool
d_tests_buffer_common_removal_all(
    struct dj_test_suite* _suite
);


//==============================================================================
// 7.  STATE QUERY FUNCTION TESTS
//==============================================================================

bool
d_tests_buffer_common_clear(
    struct dj_test_suite* _suite
);

bool
d_tests_buffer_common_is_empty(
    struct dj_test_suite* _suite
);

bool
d_tests_buffer_common_is_full(
    struct dj_test_suite* _suite
);

bool
d_tests_buffer_common_utilization(
    struct dj_test_suite* _suite
);

// 7.1    aggregation function
//------------------------------------------------------------------------------
bool
d_tests_buffer_common_state_all(
    struct dj_test_suite* _suite
);


//==============================================================================
// 8.  SEARCH FUNCTION TESTS
//==============================================================================

bool
d_tests_buffer_common_contains(
    struct dj_test_suite* _suite
);

bool
d_tests_buffer_common_find(
    struct dj_test_suite* _suite
);

bool
d_tests_buffer_common_find_last(
    struct dj_test_suite* _suite
);

// 8.1    aggregation function
//------------------------------------------------------------------------------
bool
d_tests_buffer_common_search_all(
    struct dj_test_suite* _suite
);


//==============================================================================
// 9.  COPY FUNCTION TESTS
//==============================================================================

bool
d_tests_buffer_common_copy_to(
    struct dj_test_suite* _suite
);

bool
d_tests_buffer_common_copy_range_to(
    struct dj_test_suite* _suite
);

// 9.1    aggregation function
//------------------------------------------------------------------------------
bool
d_tests_buffer_common_copy_all(
    struct dj_test_suite* _suite
);


//==============================================================================
// 10. ORDERING FUNCTION TESTS
//==============================================================================

bool
d_tests_buffer_common_reverse(
    struct dj_test_suite* _suite
);

bool
d_tests_buffer_common_sort(
    struct dj_test_suite* _suite
);

// 10.1   aggregation function
//------------------------------------------------------------------------------
bool
d_tests_buffer_common_ordering_all(
    struct dj_test_suite* _suite
);


//==============================================================================
// 11. VALIDATION FUNCTION TESTS
//==============================================================================

bool
d_tests_buffer_common_validate_params(
    struct dj_test_suite* _suite
);

bool
d_tests_buffer_common_validate_capacity(
    struct dj_test_suite* _suite
);

bool
d_tests_buffer_common_validate_index(
    struct dj_test_suite* _suite
);

// 11.1   aggregation function
//------------------------------------------------------------------------------
bool
d_tests_buffer_common_validation_all(
    struct dj_test_suite* _suite
);


//==============================================================================
// 12. DESTRUCTION FUNCTION TESTS
//==============================================================================

bool
d_tests_buffer_common_free_data(
    struct dj_test_suite* _suite
);

bool
d_tests_buffer_common_free_data_deep(
    struct dj_test_suite* _suite
);

// 12.1   aggregation function
//------------------------------------------------------------------------------
bool
d_tests_buffer_common_destruction_all(
    struct dj_test_suite* _suite
);


//==============================================================================
// 13. MODULE-LEVEL AGGREGATION
//==============================================================================

bool
d_tests_buffer_common_run_all(
    struct dj_test_suite* _suite
);


#endif  // DJINTERP_TESTS_BUFFER_COMMON_
