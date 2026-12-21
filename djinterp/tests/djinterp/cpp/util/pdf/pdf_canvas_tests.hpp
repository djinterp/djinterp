/*******************************************************************************
* djinterp [utility]                                        pdf_canvas_tests.hpp
*
* The PDF canvas's suite, in DTest's C face (modules/test/c/test_suite.h).
*   One entry point builds the module "pdf_canvas_cpp" imperatively: blocks
* for the two canvases, C's and C++'s, side by side, for their document
* renderers, and for the PDF templates and their options, with a test per
* group of checks, each skipped below C++17, the PDF module's floor.
*
* TABLE OF CONTENTS
* =================
* 1.  ENTRY POINT
* 2.  BLOCKS
*
*
* requires:  C++20
* path:      /tests/djinterp/cpp/util/pdf/pdf_canvas_tests.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.09
*                                                            revised: 2026.12.21
*******************************************************************************/

#ifndef DJINTERP_TESTS_CPP_UTIL_PDF_PDF_CANVAS_TESTS_HPP
#define DJINTERP_TESTS_CPP_UTIL_PDF_PDF_CANVAS_TESTS_HPP 1

// djinterp
#include "../../../../../inc/djinterp/modules/test/c/test_suite.h"  // D_TEST_*


//==============================================================================
// 1.  ENTRY POINT
//==============================================================================

/**
 * @brief Builds the module "pdf_canvas_cpp" in a suite.
 *
 * @param[in,out] _suite  the suite; its tests and checks are added to it.
 */
void d_tests_pdf_canvas_cpp_all(dj_test_suite* _suite);


//==============================================================================
// 2.  BLOCKS
//==============================================================================

/**
 * @brief Adds the block for the two canvases, C's pdf_canvas.h and C++'s
 *        pdf_canvas.hpp, side by side (pdf_canvas_tests_parity.cpp).
 *
 * @param[in,out] _suite  the suite; its tests and checks are added to it.
 */
void d_tests_pdf_canvas_parity_block(dj_test_suite* _suite);

/**
 * @brief Adds the block for the canvas's document renderer, C's
 *        pdf_canvas_document_renderer.h against C++'s .hpp
 *        (pdf_canvas_tests_document.cpp).
 *
 * @param[in,out] _suite  the suite; its tests and checks are added to it.
 */
void d_tests_pdf_canvas_document_block(dj_test_suite* _suite);

/**
 * @brief Adds the block for PDF templates and their options, C's
 *        pdf_template.h and pdf_options.h against C++'s .hpp
 *        (pdf_canvas_tests_template.cpp).
 *
 * @param[in,out] _suite  the suite; its tests and checks are added to it.
 */
void d_tests_pdf_canvas_template_block(dj_test_suite* _suite);


#endif  // DJINTERP_TESTS_CPP_UTIL_PDF_PDF_CANVAS_TESTS_HPP
