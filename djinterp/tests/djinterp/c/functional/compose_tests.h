/*******************************************************************************
* djinterp [functional]                                          compose_tests.h
*
*   Unit test declarations for `compose.h` module.
*   Provides comprehensive testing of all function composition and partial
* application functions including transformer composition (_compose_* variants),
* partial consumer functions, composition application operations, and
* convenience/template macros.
*
*
* requires:  C17
* path:      /tests/djinterp/c/functional/compose_tests.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.02.09
*                                                            revised: 2026.12.27
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  TRANSFORMER COMPOSITION FUNCTION TESTS
    --------------------------------------
    1.  aggregation function
2.  PARTIAL APPLICATION FUNCTION TESTS
    ----------------------------------
    1.  aggregation function
3.  MACRO TESTS
    -----------
    1.  aggregation function
4.  MODULE-LEVEL AGGREGATION
    ------------------------
*/

#ifndef DJINTERP_TESTS_COMPOSE_
#define DJINTERP_TESTS_COMPOSE_ 1

// std
#include <stddef.h>  // NULL, size_t (the suite's)
#include <stdlib.h>  // NULL, size_t (the suite's)
// djinterp
#include "../../../../inc/djinterp/c/djinterp.h"  // framework root
#include "../../../../inc/djinterp/c/functional/compose.h"  // D_FUNCTIONAL_MAKE_COMPOSABLE (the suite's)
#include "../../../../inc/djinterp/modules/test/c/test_suite.h"  // DTest's C face
// re_std
#include "../../../../inc/re_std/c/cstdint/dstdint.h"  // fixed-width integers


//==============================================================================
// 1.  TRANSFORMER COMPOSITION FUNCTION TESTS
//==============================================================================

bool
d_tests_compose_new(
    struct dj_test_suite* _suite
);

bool
d_tests_compose_apply(
    struct dj_test_suite* _suite
);

bool
d_tests_compose_free(
    struct dj_test_suite* _suite
);

// 1.1    aggregation function
//------------------------------------------------------------------------------
bool
d_tests_compose_transformer_all(
    struct dj_test_suite* _suite
);


//==============================================================================
// 2.  PARTIAL APPLICATION FUNCTION TESTS
//==============================================================================

bool
d_tests_partial_consumer_new(
    struct dj_test_suite* _suite
);

bool
d_tests_partial_consumer_apply(
    struct dj_test_suite* _suite
);

bool
d_tests_partial_consumer_free(
    struct dj_test_suite* _suite
);

// 2.1    aggregation function
//------------------------------------------------------------------------------
bool
d_tests_compose_partial_all(
    struct dj_test_suite* _suite
);


//==============================================================================
// 3.  MACRO TESTS
//==============================================================================

bool
d_tests_compose_macro_compose_fn(
    struct dj_test_suite* _suite
);

bool
d_tests_compose_macro_make_composable(
    struct dj_test_suite* _suite
);

bool
d_tests_compose_macro_make_predicate_from(
    struct dj_test_suite* _suite
);

bool
d_tests_compose_macro_map_then_filter(
    struct dj_test_suite* _suite
);

// 3.1    aggregation function
//------------------------------------------------------------------------------
bool
d_tests_compose_macro_all(
    struct dj_test_suite* _suite
);


//==============================================================================
// 4.  MODULE-LEVEL AGGREGATION
//==============================================================================

bool
d_tests_compose_run_all(
    struct dj_test_suite* _suite
);


#endif  // DJINTERP_TESTS_COMPOSE_
