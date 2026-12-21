/*******************************************************************************
* djinterp [utility]                                   document_parity_tests.cpp
*
* The document parity suite's entry point: the module, then its blocks.
*
*
* requires:  C++20
* path:      /tests/djinterp/cpp/util/document/document_parity_tests.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.10
*                                                            revised: 2026.12.21
*******************************************************************************/

#include "document_parity_tests.hpp"  // the suite's entry point, DTest's C face


/*
d_tests_document_parity_cpp_all
  Opens the module, then adds each block.
*/
void
d_tests_document_parity_cpp_all(
    dj_test_suite* _suite
)
{
    (void)d_test_suite_module(_suite, "document_parity");
    (void)d_test_suite_describe(_suite,
                                "the document model in C against the C++ it "
                                "ports, call for call");

    d_tests_document_parity_model_block(_suite);
    d_tests_document_parity_templates_block(_suite);
    d_tests_document_parity_format_block(_suite);
    d_tests_document_parity_markup_block(_suite);
    d_tests_document_parity_table_model_block(_suite);
    d_tests_document_parity_template_block(_suite);
    d_tests_document_parity_bundle_block(_suite);
    d_tests_document_parity_layout_block(_suite);
    d_tests_document_parity_tree_block(_suite);

    return;
}
