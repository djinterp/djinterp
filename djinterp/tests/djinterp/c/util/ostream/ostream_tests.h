/*******************************************************************************
* djinterp [utility]                                             ostream_tests.h
*
* The output stream's suite in DTest's C face (modules/test/c/test_suite.h).
*   One entry point builds the module "ostream" imperatively: a block per
* header - ostream.h, ostream_file.h, ostream_console.h and ostream_format.h
* - then the differential test, with a test per group of checks.
*
* TABLE OF CONTENTS
* =================
* 1.  ENTRY POINT
*
*
* requires:  C17
* path:      /tests/djinterp/c/util/ostream/ostream_tests.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.09
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  ENTRY POINT
    -----------
*/

#ifndef DJINTERP_TESTS_C_UTIL_OSTREAM_TESTS_H
#define DJINTERP_TESTS_C_UTIL_OSTREAM_TESTS_H 1
// djinterp
#include "../../../../../inc/djinterp/modules/test/c/test_suite.h"  // D_TEST_*


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  ENTRY POINT
//==============================================================================

/**
 * @brief Builds and runs the module "ostream" in a suite.
 *
 * @param[in,out] _suite  the suite; its tests and checks are added to it.
 */
void
d_tests_ostream_all(
    struct dj_test_suite* _suite
);

D_EXTERN_C_END


#endif  // DJINTERP_TESTS_C_UTIL_OSTREAM_TESTS_H
