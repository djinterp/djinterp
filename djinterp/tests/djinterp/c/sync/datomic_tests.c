/*******************************************************************************
* djinterp [sync]                                                datomic_tests.c
*
*
* requires:  C17
* path:      /tests/djinterp/c/sync/datomic_tests.c
* link(s):   TBA
* author(s): TBA                                             created: 2026.10.15
*                                                            revised: 2026.12.22
*******************************************************************************/
// djinterp
#include "datomic_tests.h"


/*
d_tests_datomic_run_all
  Module-level aggregation function that runs all atomic tests.
  Executes tests for all categories:
  - Atomic flag operations
  - Atomic initialization
  - Atomic load operations
  - Atomic store operations
  - Atomic exchange operations
  - Atomic compare-and-exchange
  - Atomic fetch-and-modify operations
  - Memory fences and utilities
  - Null-safety guards
  - The fixed-width rows, and the spinlock over the uint32 row
*/
bool d_tests_datomic_run_all(
    struct dj_test_suite* _suite
)
{
    bool result;

    result = true;

    // run all test categories
    result = d_tests_datomic_flag_all(_suite)             && result;
    result = d_tests_datomic_init_all(_suite)             && result;
    result = d_tests_datomic_load_all(_suite)             && result;
    result = d_tests_datomic_store_all(_suite)            && result;
    result = d_tests_datomic_exchange_all(_suite)         && result;
    result = d_tests_datomic_compare_exchange_all(_suite) && result;
    result = d_tests_datomic_fetch_all(_suite)            && result;
    result = d_tests_datomic_fence_all(_suite)            && result;
    result = d_tests_datomic_null_all(_suite)             && result;
    result = d_tests_datomic_fixed_all(_suite)            && result;
    result = d_tests_datomic_spinlock_all(_suite)         && result;

    return result;
}
