/*******************************************************************************
* djinterp [parse.syntax]                                   syntax_cpp_tests.hpp
*
* The syntax items' C interface (modules/parse/c/syntax/) called from C++,
* in DTest's C face (modules/test/c/test_suite.h), at every C++ level from
* C++98, in one block:
*   linkage  each function syntax_item.h declares, called from C++ over the
*            units built as C. A header without C linkage declares, to C++,
*            functions that no C unit defines: the suite then does not link.
*   The tests are C-linked, as the spec's rows call them. Two faces, chosen
* by DTEST_SPEC_MODE: a section unit sees the C interface; the runner, which
* defines DTEST_SPEC_MODE first, sees the tests and the spec provider,
* d_tests_parse_syntax_cpp_spec().
*
* TABLE OF CONTENTS
* =================
* 1.  FIXTURES
*     --------
*     1.  The text
* 2.  TESTS
*     -----
* 3.  SPEC
*     ----
*     1.  The provider
*
*
* requires:  C++98 <--> C++26
* path:      /tests/djinterp/modules/parse/cpp/syntax/syntax_cpp_tests.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.23
*                                                            revised: 2026.12.26
*******************************************************************************/

#ifndef DJINTERP_TESTS_CPP_PARSE_SYNTAX_CPP_TESTS_HPP
#define DJINTERP_TESTS_CPP_PARSE_SYNTAX_CPP_TESTS_HPP 1

// djinterp
#include "../../../../../../inc/djinterp/modules/test/c/test_suite.h"  // D_TEST_*, specs

#ifndef DTEST_SPEC_MODE
    // std
    #include <cstddef>  // std::size_t
    #include <cstring>  // std::strcmp, std::strlen
    // djinterp
    #include "../../../../../../inc/djinterp/modules/parse/c/syntax/syntax_item.h"   // the interface
    #include "../../../../../../inc/djinterp/modules/parse/c/syntax/syntax_group.h"  // d_syntax_group
    #include "../../../../../../inc/djinterp/modules/parse/c/lang/c/lex_c.h"         // d_lex_c_create
#endif  // DTEST_SPEC_MODE


//==============================================================================
// 1.  FIXTURES
//==============================================================================

#ifndef DTEST_SPEC_MODE

// 1.1    The text
//------------------------------------------------------------------------------
// D_TESTS_SYNTAX_CPP_TOKENS
//   constant: room for the tokens of the suite's one text.
#define D_TESTS_SYNTAX_CPP_TOKENS 64u

#endif  // DTEST_SPEC_MODE

D_EXTERN_C_BEGIN


//==============================================================================
// 2.  TESTS
//==============================================================================

// linkage (syntax_cpp_tests_linkage.cpp)
bool d_tests_syntax_cpp_names(void);
bool d_tests_syntax_cpp_items(void);


//==============================================================================
// 3.  SPEC
//==============================================================================

// 3.1    The provider
//------------------------------------------------------------------------------
#ifdef DTEST_SPEC_MODE

// d_tests_parse_syntax_cpp_linkage
//   constant: the linkage block's rows.
static const struct dj_test_case_spec d_tests_parse_syntax_cpp_linkage[] =
{
    { "d_tests_syntax_cpp_names",
      "the kinds' and statements' spellings, from C++",
      d_tests_syntax_cpp_names, 0, NULL, NULL, __FILE__, __LINE__ },
    { "d_tests_syntax_cpp_items",
      "items built, with and without options, and freed, from C++",
      d_tests_syntax_cpp_items, 0, NULL, NULL, __FILE__, __LINE__ }
};

// d_tests_parse_syntax_cpp_blocks
//   constant: the module's blocks.
static const struct dj_test_block_spec d_tests_parse_syntax_cpp_blocks[] =
{
    { "linkage",
      "syntax_item.h's functions, called from C++, linked to C",
      d_tests_parse_syntax_cpp_linkage,
      sizeof(d_tests_parse_syntax_cpp_linkage) /
          sizeof(d_tests_parse_syntax_cpp_linkage[0]),
      NULL,
      NULL,
      NULL,
      NULL,
      NULL }
};

// d_tests_parse_syntax_cpp_module
//   constant: the module spec.
static const struct dj_test_module_spec d_tests_parse_syntax_cpp_module =
{
    "parse_syntax_cpp",
    "modules/parse/c/syntax/: the syntax items, from C++",
    d_tests_parse_syntax_cpp_blocks,
    sizeof(d_tests_parse_syntax_cpp_blocks) /
        sizeof(d_tests_parse_syntax_cpp_blocks[0]),
    NULL,
    NULL,
    NULL
};

// d_tests_parse_syntax_cpp_spec
//   function: the suite's provider.
D_STATIC_INLINE
const struct dj_test_module_spec*
d_tests_parse_syntax_cpp_spec(void)
{
    return &d_tests_parse_syntax_cpp_module;
}

#endif  // DTEST_SPEC_MODE

D_EXTERN_C_END


#endif  // DJINTERP_TESTS_CPP_PARSE_SYNTAX_CPP_TESTS_HPP
