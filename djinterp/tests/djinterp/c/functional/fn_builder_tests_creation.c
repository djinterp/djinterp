/*******************************************************************************
* djinterp [functional]                              fn_builder_tests_creation.c
*
*
* requires:  C17
* path:      /tests/djinterp/c/functional/fn_builder_tests_creation.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.02.19
*                                                            revised: 2026.12.30
*******************************************************************************/
// std
#include <stddef.h>  // NULL
// djinterp
#include "./fn_builder_tests.h"  // d_tests_fn_builder_new
#include "../../../../inc/djinterp/modules/test/c/test_suite.h"  // DTest's C face
#include "../../../../inc/djinterp/c/functional/fn_builder.h"  // dj_fn_builder


/*
d_tests_fn_builder_new
  Tests d_fn_builder_new.
  Tests the following:
  - returns a non-NULL pointer on success
  - the chain is empty on creation (count is 0)
  - the steps array is non-NULL (pre-allocated)
  - capacity is D_FN_BUILDER_INITIAL_CAPACITY
  - two separate builders are independent allocations
*/
bool
d_tests_fn_builder_new(
    struct dj_test_suite* _suite
)
{

    d_test_suite_test(_suite,
                      "fn_builder_new");

    bool all_passed = true;

    // ---- successful creation ----
    struct dj_fn_builder* builder = d_fn_builder_new();

    all_passed &= D_TEST_CHECK_MSG(_suite,
                                   "new: returns non-NULL pointer",
                                   builder != NULL,
                                   "allocation should succeed");

    all_passed &= D_TEST_CHECK_MSG(_suite,
                                   "new: the chain is empty",
                                   builder->count == 0,
                                   "no steps registered on creation");

    all_passed &= D_TEST_CHECK_MSG(_suite,
                                   "new: steps array is pre-allocated",
                                   builder->steps != NULL,
                                   "steps should be non-NULL after creation");

    all_passed &= D_TEST_CHECK_MSG(_suite,
                                   "new: capacity is the initial capacity",
                                   builder->capacity ==
                                       D_FN_BUILDER_INITIAL_CAPACITY,
                                   "initial capacity should be pre-allocated");

    // ---- two builders are independent ----
    struct dj_fn_builder* builder2 = d_fn_builder_new();

    all_passed &=
        D_TEST_CHECK_MSG(_suite,
                         "new: two builders are independent allocations",
                         ( (builder2 != NULL) &&
                           (builder2 != builder) ),
                         "each call should return a distinct pointer");

    all_passed &= D_TEST_CHECK_MSG(_suite,
                                   "new: step arrays are independent",
                                   builder2->steps != builder->steps,
                                   "each builder should own its own array");

    d_fn_builder_free(builder);
    d_fn_builder_free(builder2);

    return all_passed;
}

/*
d_tests_fn_builder_creation_all
  Runs all builder creation tests.
  Tests the following:
  - d_fn_builder_new
*/
bool
d_tests_fn_builder_creation_all(
    struct dj_test_suite* _suite
)
{

    d_test_suite_block(_suite,
                       "fn_builder_creation_all");

    bool all_passed = true;

    all_passed &= d_tests_fn_builder_new(_suite);

    return all_passed;
}
