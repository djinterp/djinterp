/*******************************************************************************
* djinterp [text]                                                 html_tests.hpp
*
* text's HTML headers - html/html.hpp, html/html_dialect.hpp,
* html/html_printer.hpp and html/html_template.hpp - in DTest's C face
* (modules/test/c/test_suite.h).
*   One entry point builds the module "html" imperatively: a block per header
* and a test per group of checks. A group runs at its header's floor and up, and
* below it is skipped, saying why: html.hpp is C++11, html_dialect.hpp C++14,
* html_printer.hpp C++17 and html_template.hpp C++20.
*   The groups live in the section files: html_tests_vocabulary.cpp (html.hpp
* and html_dialect.hpp), html_tests_printer.cpp (html_printer.hpp),
* html_tests_tree.cpp (html_template.hpp) and html_tests_detached.cpp (its
* factories, and adopt). The tree's unit also includes html_printer.hpp, and
* checks that the two can share a unit: the printed documents are djinterp's,
* the trees djinterp::xml's and djinterp::html's.
*
*
* requires:  C++20
* path:      /tests/djinterp/cpp/text/html_tests.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.13
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  ENTRY POINT
    -----------
2.  GROUPS
    ------
    1.  html.hpp (html_tests_vocabulary.cpp)
    2.  html_dialect.hpp (html_tests_vocabulary.cpp)
    3.  html_printer.hpp (html_tests_printer.cpp)
    4.  html_template.hpp (html_tests_tree.cpp)
    5.  html_template.hpp's factories and adopt (html_tests_detached.cpp)
*/

#ifndef DJINTERP_TESTS_CPP_TEXT_HTML_TESTS_HPP
#define DJINTERP_TESTS_CPP_TEXT_HTML_TESTS_HPP 1

// djinterp
#include "./text_tests_common.hpp"  // D_TESTS_TEXT_*, DTest's C face


//==============================================================================
// 1.  ENTRY POINT
//==============================================================================

/**
 * @brief Builds and runs the module "html" in a suite.
 *
 * @param[in,out] _suite  the suite; its tests and checks are added to it.
 */
void
d_tests_html_all(
    dj_test_suite* _suite
);


//==============================================================================
// 2.  GROUPS
//==============================================================================

// 2.1    html.hpp (html_tests_vocabulary.cpp)
//------------------------------------------------------------------------------
#if D_ENV_LANG_IS_CPP11_OR_HIGHER
void
d_tests_html_versions(void);

void
d_tests_html_kinds(void);

void
d_tests_html_categories(void);

void
d_tests_html_traits(void);
#endif  // C++11

// 2.2    html_dialect.hpp (html_tests_vocabulary.cpp)
//------------------------------------------------------------------------------
#if D_ENV_LANG_IS_CPP14_OR_HIGHER
void
d_tests_html_dialect_families(void);

void
d_tests_html_dialect_rules(void);
#endif  // C++14

// 2.3    html_printer.hpp (html_tests_printer.cpp)
//------------------------------------------------------------------------------
#if D_ENV_LANG_IS_CPP17_OR_HIGHER
void
d_tests_html_printer(void);
#endif  // C++17

// 2.4    html_template.hpp (html_tests_tree.cpp)
//------------------------------------------------------------------------------
#if D_ENV_LANG_IS_CPP20_OR_HIGHER
void
d_tests_html_tree_elements(void);

void
d_tests_html_tree_documents(void);

void
d_tests_html_tree_write(void);

void
d_tests_html_tree_traits(void);

void
d_tests_html_tree_beside_printer(void);
#endif  // C++20

// 2.5    html_template.hpp's factories and adopt (html_tests_detached.cpp)
//------------------------------------------------------------------------------
#if D_ENV_LANG_IS_CPP20_OR_HIGHER
void
d_tests_html_detached_factories(void);

void
d_tests_html_detached_adopt(void);
#endif  // C++20


#endif  // DJINTERP_TESTS_CPP_TEXT_HTML_TESTS_HPP
