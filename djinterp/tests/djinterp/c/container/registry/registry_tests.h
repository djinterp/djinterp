/*******************************************************************************
* djinterp [container]                                          registry_tests.h
*
*   Test declarations for the registry module's suite, on DTest's C face.
*   Organises tests by header section; each section has individual test
*   functions and one *_all aggregation function.
*
*
* requires:  C17
* path:      /tests/djinterp/c/container/registry/registry_tests.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.02.19
*                                                            revised: 2026.12.27
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  TEST ROW TYPE
    -------------
2.  CONSTRUCTOR FUNCTION TESTS
    --------------------------
    1.  aggregation function
3.  PRIMARY LOOKUP FUNCTION TESTS
    -----------------------------
    1.  aggregation function
4.  ROW MANIPULATION FUNCTION TESTS
    -------------------------------
    1.  aggregation function
5.  ALIAS FUNCTION TESTS
    --------------------
    1.  aggregation function
6.  QUERY FUNCTION TESTS
    --------------------
    1.  aggregation function
7.  LOOKUP MAINTENANCE FUNCTION TESTS
    ---------------------------------
    1.  aggregation function
8.  ITERATOR FUNCTION TESTS
    -----------------------
    1.  aggregation function
9.  UTILITY FUNCTION TESTS
    ----------------------
    1.  aggregation function
10. DESTRUCTOR FUNCTION TESTS
    -------------------------
    1.  aggregation function
11. INTERNAL COMPARISON FUNCTION TESTS
    ----------------------------------
    1.  aggregation function
12. REGISTRY_COMMON FUNCTION TESTS
    ------------------------------
    1.  aggregation function
13. MODULE-LEVEL AGGREGATION
    ------------------------
*/

#ifndef DJINTERP_TESTS_REGISTRY_STANDALONE_
#define DJINTERP_TESTS_REGISTRY_STANDALONE_ 1

// std
#include <stddef.h>  // NULL, size_t (the suite's)
#include <stdlib.h>  // NULL, size_t, free (the suite's)
// djinterp
#include "../../../../../inc/djinterp/c/djinterp.h"  // framework root
#include "../../../../../inc/djinterp/c/container/registry/registry.h"  // bool
#include "../../../../../inc/djinterp/c/container/registry/registry_common.h"  // d_registry_strcmp (the suite's)
#include "../../../../../inc/djinterp/c/string_fn.h"  // d_strcmp_n (the suite's)
#include "../../../../../inc/djinterp/modules/test/c/test_suite.h"  // DTest's C face
// re_std
#include "../../../../../inc/re_std/c/cstdint/dstdint.h"  // fixed-width integers


//==============================================================================
// 1.  TEST ROW TYPE
//==============================================================================
//   every test file (except _common.c) includes this header and uses
// `struct dj_test_row` as the user-defined row type.  The first member
// MUST be `const char*` (the key), per the registry contract.

// dj_test_row
//   struct: the row the tests register: its key, then a value.
struct dj_test_row
{
    const char* key;
    int         value;
};


//==============================================================================
// 2.  CONSTRUCTOR FUNCTION TESTS
//==============================================================================

bool
d_tests_registry_new(
    struct dj_test_suite* _suite
);

bool
d_tests_registry_new_with_capacity(
    struct dj_test_suite* _suite
);

bool
d_tests_registry_new_copy(
    struct dj_test_suite* _suite
);

bool
d_tests_registry_new_from_array(
    struct dj_test_suite* _suite
);

// 2.1    aggregation function
//------------------------------------------------------------------------------
bool
d_tests_registry_constructors_all(
    struct dj_test_suite* _suite
);


//==============================================================================
// 3.  PRIMARY LOOKUP FUNCTION TESTS
//==============================================================================

bool
d_tests_registry_get(
    struct dj_test_suite* _suite
);

// 3.1    aggregation function
//------------------------------------------------------------------------------
bool
d_tests_registry_lookup_all(
    struct dj_test_suite* _suite
);


//==============================================================================
// 4.  ROW MANIPULATION FUNCTION TESTS
//==============================================================================

bool
d_tests_registry_add(
    struct dj_test_suite* _suite
);

bool
d_tests_registry_add_rows(
    struct dj_test_suite* _suite
);

bool
d_tests_registry_set(
    struct dj_test_suite* _suite
);

bool
d_tests_registry_remove(
    struct dj_test_suite* _suite
);

bool
d_tests_registry_remove_at(
    struct dj_test_suite* _suite
);

bool
d_tests_registry_clear(
    struct dj_test_suite* _suite
);

// 4.1    aggregation function
//------------------------------------------------------------------------------
bool
d_tests_registry_row_manipulation_all(
    struct dj_test_suite* _suite
);


//==============================================================================
// 5.  ALIAS FUNCTION TESTS
//==============================================================================

bool
d_tests_registry_add_alias(
    struct dj_test_suite* _suite
);

bool
d_tests_registry_add_aliases(
    struct dj_test_suite* _suite
);

bool
d_tests_registry_remove_alias(
    struct dj_test_suite* _suite
);

bool
d_tests_registry_clear_aliases(
    struct dj_test_suite* _suite
);

bool
d_tests_registry_alias_count(
    struct dj_test_suite* _suite
);

// 5.1    aggregation function
//------------------------------------------------------------------------------
bool
d_tests_registry_aliases_all(
    struct dj_test_suite* _suite
);


//==============================================================================
// 6.  QUERY FUNCTION TESTS
//==============================================================================

bool
d_tests_registry_contains(
    struct dj_test_suite* _suite
);

bool
d_tests_registry_index_of(
    struct dj_test_suite* _suite
);

bool
d_tests_registry_at(
    struct dj_test_suite* _suite
);

bool
d_tests_registry_count(
    struct dj_test_suite* _suite
);

bool
d_tests_registry_capacity_fn(
    struct dj_test_suite* _suite
);

bool
d_tests_registry_is_empty(
    struct dj_test_suite* _suite
);

// 6.1    aggregation function
//------------------------------------------------------------------------------
bool
d_tests_registry_queries_all(
    struct dj_test_suite* _suite
);


//==============================================================================
// 7.  LOOKUP MAINTENANCE FUNCTION TESTS
//==============================================================================

bool
d_tests_registry_rebuild_lookup(
    struct dj_test_suite* _suite
);

bool
d_tests_registry_sort_lookup(
    struct dj_test_suite* _suite
);

// 7.1    aggregation function
//------------------------------------------------------------------------------
bool
d_tests_registry_lookup_maint_all(
    struct dj_test_suite* _suite
);


//==============================================================================
// 8.  ITERATOR FUNCTION TESTS
//==============================================================================

bool
d_tests_registry_iterator_new(
    struct dj_test_suite* _suite
);

bool
d_tests_registry_iterator_filtered(
    struct dj_test_suite* _suite
);

bool
d_tests_registry_iterator_has_next(
    struct dj_test_suite* _suite
);

bool
d_tests_registry_iterator_next(
    struct dj_test_suite* _suite
);

bool
d_tests_registry_iterator_reset(
    struct dj_test_suite* _suite
);

bool
d_tests_registry_foreach(
    struct dj_test_suite* _suite
);

bool
d_tests_registry_foreach_if(
    struct dj_test_suite* _suite
);

// 8.1    aggregation function
//------------------------------------------------------------------------------
bool
d_tests_registry_iterators_all(
    struct dj_test_suite* _suite
);


//==============================================================================
// 9.  UTILITY FUNCTION TESTS
//==============================================================================

bool
d_tests_registry_reserve(
    struct dj_test_suite* _suite
);

bool
d_tests_registry_reserve_lookup_fn(
    struct dj_test_suite* _suite
);

bool
d_tests_registry_shrink_to_fit(
    struct dj_test_suite* _suite
);

bool
d_tests_registry_freeze(
    struct dj_test_suite* _suite
);

bool
d_tests_registry_thaw(
    struct dj_test_suite* _suite
);

bool
d_tests_registry_get_all_keys(
    struct dj_test_suite* _suite
);

// 9.1    aggregation function
//------------------------------------------------------------------------------
bool
d_tests_registry_utility_all(
    struct dj_test_suite* _suite
);


//==============================================================================
// 10. DESTRUCTOR FUNCTION TESTS
//==============================================================================

bool
d_tests_registry_free(
    struct dj_test_suite* _suite
);

// 10.1   aggregation function
//------------------------------------------------------------------------------
bool
d_tests_registry_destructor_all(
    struct dj_test_suite* _suite
);


//==============================================================================
// 11. INTERNAL COMPARISON FUNCTION TESTS
//==============================================================================

bool
d_tests_registry_lookup_compare(
    struct dj_test_suite* _suite
);

bool
d_tests_registry_lookup_compare_nocase(
    struct dj_test_suite* _suite
);

// 11.1   aggregation function
//------------------------------------------------------------------------------
bool
d_tests_registry_comparison_all(
    struct dj_test_suite* _suite
);


//==============================================================================
// 12. REGISTRY_COMMON FUNCTION TESTS
//==============================================================================

bool
d_tests_registry_strcmp(
    struct dj_test_suite* _suite
);

bool
d_tests_registry_schema_max_enum_key(
    struct dj_test_suite* _suite
);

// 12.1   aggregation function
//------------------------------------------------------------------------------
bool
d_tests_registry_common_all(
    struct dj_test_suite* _suite
);

bool
d_tests_registry_batch_all(
    struct dj_test_suite* _suite
);


//==============================================================================
// 13. MODULE-LEVEL AGGREGATION
//==============================================================================

bool
d_tests_registry_run_all(
    struct dj_test_suite* _suite
);


#endif  // DJINTERP_TESTS_REGISTRY_STANDALONE_
