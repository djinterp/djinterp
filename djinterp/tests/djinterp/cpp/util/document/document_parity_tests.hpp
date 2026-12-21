/*******************************************************************************
* djinterp [utility]                                   document_parity_tests.hpp
*
* The document model's parity suite, in DTest's C face
* (modules/test/c/test_suite.h).
*   One entry point builds the module "document_parity" imperatively: a block
* per piece of c/util/document, each holding the C to the C++ it ports, with a
* test per group of checks, each skipped below C++11, the document module's
* floor.
*
* TABLE OF CONTENTS
* =================
* 1.  ENTRY POINT
* 2.  BLOCKS
*
*
* requires:  C++20
* path:      /tests/djinterp/cpp/util/document/document_parity_tests.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.10
*                                                            revised: 2026.12.21
*******************************************************************************/

#ifndef DJINTERP_TESTS_CPP_UTIL_DOCUMENT_DOCUMENT_PARITY_TESTS_HPP
#define DJINTERP_TESTS_CPP_UTIL_DOCUMENT_DOCUMENT_PARITY_TESTS_HPP 1

// djinterp
#include "../../../../../inc/djinterp/modules/test/c/test_suite.h"  // D_TEST_*


//==============================================================================
// 1.  ENTRY POINT
//==============================================================================

/**
 * @brief Builds the module "document_parity" in a suite.
 *
 * @param[in,out] _suite  the suite; its tests and checks are added to it.
 */
void d_tests_document_parity_cpp_all(dj_test_suite* _suite);


//==============================================================================
// 2.  BLOCKS
//==============================================================================

/**
 * @brief Adds the block for the hint bag and the renderers, C's
 *        document_attributes.h and document_renderer.h against C++'s
 *        (document_parity_tests_model.cpp).
 *
 * @param[in,out] _suite  the suite; its tests and checks are added to it.
 */
void d_tests_document_parity_model_block(dj_test_suite* _suite);

/**
 * @brief Adds the block for the templates, C's document_table.h and
 *        title_page.h against C++'s (document_parity_tests_templates.cpp).
 *
 * @param[in,out] _suite  the suite; its tests and checks are added to it.
 */
void d_tests_document_parity_templates_block(dj_test_suite* _suite);

/**
 * @brief Adds the block for the formats, C's document_format.h against
 *        C++'s (document_parity_tests_format.cpp).
 *
 * @param[in,out] _suite  the suite; its tests and checks are added to it.
 */
void d_tests_document_parity_format_block(dj_test_suite* _suite);

/**
 * @brief Adds the block for the XML and HTML renderer, C's
 *        markup_document_renderer.h against C++'s
 *        (document_parity_tests_markup.cpp).
 *
 * @param[in,out] _suite  the suite; its tests and checks are added to it.
 */
void d_tests_document_parity_markup_block(dj_test_suite* _suite);

/**
 * @brief Adds the block for the table model's rendering, C's
 *        table_model_render.h and table_model_dialect.h against C++'s
 *        (document_parity_tests_table_model.cpp).
 *
 * @param[in,out] _suite  the suite; its tests and checks are added to it.
 */
void d_tests_document_parity_table_model_block(dj_test_suite* _suite);

/**
 * @brief Adds the block for templating, C's text_placeholder.h against
 *        C++'s DTextTemplate (document_parity_tests_template.cpp).
 *
 * @param[in,out] _suite  the suite; its tests and checks are added to it.
 */
void d_tests_document_parity_template_block(dj_test_suite* _suite);

/**
 * @brief Adds the block for the bundle and output packaging, C's
 *        document_bundle.h and output_packaging.h against C++'s
 *        (document_parity_tests_bundle.cpp).
 *
 * @param[in,out] _suite  the suite; its tests and checks are added to it.
 */
void d_tests_document_parity_bundle_block(dj_test_suite* _suite);

/**
 * @brief Adds the block for the layout language and the report dialect,
 *        C's layout/ and report headers against C++'s
 *        (document_parity_tests_layout.cpp).
 *
 * @param[in,out] _suite  the suite; its tests and checks are added to it.
 */
void d_tests_document_parity_layout_block(dj_test_suite* _suite);

/**
 * @brief Adds the block for the document tree, C's document_writer.h,
 *        document_printer.h and document.h against C++'s
 *        (document_parity_tests_tree.cpp).
 *
 * @param[in,out] _suite  the suite; its tests and checks are added to it.
 */
void d_tests_document_parity_tree_block(dj_test_suite* _suite);


#endif  // DJINTERP_TESTS_CPP_UTIL_DOCUMENT_DOCUMENT_PARITY_TESTS_HPP
