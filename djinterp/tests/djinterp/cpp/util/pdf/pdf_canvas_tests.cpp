/*******************************************************************************
* djinterp [utility]                                        pdf_canvas_tests.cpp
*
* The PDF canvas suite's entry point: the module, then its blocks.
*
*
* requires:  C++20
* path:      /tests/djinterp/cpp/util/pdf/pdf_canvas_tests.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.09
*                                                            revised: 2026.12.21
*******************************************************************************/

#include "pdf_canvas_tests.hpp"  // the suite's entry point, DTest's C face


/*
d_tests_pdf_canvas_cpp_all
  Opens the module, then adds each block.
*/
void
d_tests_pdf_canvas_cpp_all(
    dj_test_suite* _suite
)
{
    (void)d_test_suite_module(_suite, "pdf_canvas_cpp");
    (void)d_test_suite_describe(_suite,
                                "the C canvas against the C++ canvas, call "
                                "for call and byte for byte");

    d_tests_pdf_canvas_parity_block(_suite);
    d_tests_pdf_canvas_document_block(_suite);
    d_tests_pdf_canvas_template_block(_suite);

    return;
}
