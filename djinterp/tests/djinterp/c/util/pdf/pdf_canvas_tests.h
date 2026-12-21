/*******************************************************************************
* djinterp [utility]                                          pdf_canvas_tests.h
*
* The PDF canvas's C suite, in DTest's C face (modules/test/c/test_suite.h).
*   One entry point builds the module "pdf_canvas" imperatively: a block for
* pdf_canvas.h, with a test per group of checks. What the canvas draws is
* the C++ canvas's, file for file; that comparison is the C++ suite's
* (tests/djinterp/cpp/util/pdf/pdf_canvas_tests_parity.cpp), which can build
* both. This one holds what the C adds: its arguments, its statuses, and the
* cursor's arithmetic, seen through a backend that records each call.
*
* TABLE OF CONTENTS
* =================
* 1.  ENTRY POINT
*
*
* requires:  C17
* path:      /tests/djinterp/c/util/pdf/pdf_canvas_tests.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.09
*                                                            revised: 2026.12.21
*******************************************************************************/

#ifndef DJINTERP_TESTS_C_UTIL_PDF_PDF_CANVAS_TESTS_H
#define DJINTERP_TESTS_C_UTIL_PDF_PDF_CANVAS_TESTS_H 1

// djinterp
#include "../../../../../inc/djinterp/modules/test/c/test_suite.h"  // D_TEST_*


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  ENTRY POINT
//==============================================================================

/**
 * @brief Builds the module "pdf_canvas" in a suite.
 *
 * @param[in,out] _suite  the suite; its tests and checks are added to it.
 */
void
d_tests_pdf_canvas_all(
    struct dj_test_suite* _suite
);

D_EXTERN_C_END


#endif  // DJINTERP_TESTS_C_UTIL_PDF_PDF_CANVAS_TESTS_H
