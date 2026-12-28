/*******************************************************************************
* djinterp [functional]                                      interpolate_tests.h
*
*   Unit test declarations for `interpolate.h`: the brace and sigil scanners
* (pieces, escapes, padded keys, malformed text) and the engine (hits,
* misses put back as written, partial passes, chains, the bounded sink,
* scanners of the caller's own, unusable requests).
*
*
* requires:  C17
* path:      /tests/djinterp/c/functional/interpolate_tests.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.03
*                                                            revised: 2026.12.27
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  SCANNER TESTS
    -------------
    1.  aggregation function
2.  ENGINE TESTS
    ------------
    1.  aggregation function
3.  MODULE-LEVEL AGGREGATION
    ------------------------
*/

#ifndef DJINTERP_TESTS_INTERPOLATE_
#define DJINTERP_TESTS_INTERPOLATE_ 1

// std
#include <stddef.h>  // size_t
// djinterp
#include "../../../../inc/djinterp/c/djinterp.h"  // framework root
#include "../../../../inc/djinterp/c/functional/interpolate.h"   // under test
#include "../../../../inc/djinterp/modules/test/c/test_suite.h"  // DTest


//==============================================================================
// 1.  SCANNER TESTS
//==============================================================================

bool
d_tests_interp_brace_scanner(
    struct dj_test_suite* _suite
);

bool
d_tests_interp_brace_escapes(
    struct dj_test_suite* _suite
);

bool
d_tests_interp_sigil_scanner(
    struct dj_test_suite* _suite
);

// 1.1    aggregation function
//------------------------------------------------------------------------------
bool
d_tests_interp_scanner_all(
    struct dj_test_suite* _suite
);


//==============================================================================
// 2.  ENGINE TESTS
//==============================================================================

bool
d_tests_interp_engine_substitution(
    struct dj_test_suite* _suite
);

bool
d_tests_interp_engine_escapes(
    struct dj_test_suite* _suite
);

bool
d_tests_interp_engine_chain(
    struct dj_test_suite* _suite
);

bool
d_tests_interp_engine_sink(
    struct dj_test_suite* _suite
);

bool
d_tests_interp_engine_own_scanners(
    struct dj_test_suite* _suite
);

bool
d_tests_interp_engine_unusable(
    struct dj_test_suite* _suite
);

// 2.1    aggregation function
//------------------------------------------------------------------------------
bool
d_tests_interp_engine_all(
    struct dj_test_suite* _suite
);


//==============================================================================
// 3.  MODULE-LEVEL AGGREGATION
//==============================================================================

bool
d_tests_interpolate_run_all(
    struct dj_test_suite* _suite
);


#endif  // DJINTERP_TESTS_INTERPOLATE_
