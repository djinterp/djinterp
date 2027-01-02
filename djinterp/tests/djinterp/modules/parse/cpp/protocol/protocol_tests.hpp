/*******************************************************************************
* djinterp [parse]                                            protocol_tests.hpp
*
*   Parse and the core's algebra: the selective protocol
* (modules/parse/cpp/selective.hpp), over the core's maybe and result, and
* the type-erased parser (parser/parser.hpp) as each of the protocols sees
* it - monad, functor, applicative, alternative, selective. In DTest's C face
* (modules/test/c/test_suite.h).
*   Two faces, chosen by DTEST_SPEC_MODE: the section units see what is under
* test; the runner, which defines DTEST_SPEC_MODE first, sees the tests and
* the spec provider, d_tests_parse_protocol_spec().
*
* TABLE OF CONTENTS
* =================
* 1.  TESTS
*     -----
* 2.  SPEC
*     ----
*
*
* requires:  C++11 <--> C++26
* path:      /tests/djinterp/modules/parse/cpp/protocol/protocol_tests.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.30
*                                                            revised: 2026.12.30
*******************************************************************************/

#ifndef DJINTERP_TESTS_CPP_PARSE_PROTOCOL_TESTS_HPP
#define DJINTERP_TESTS_CPP_PARSE_PROTOCOL_TESTS_HPP 1

// djinterp
#include "../../../../../../inc/djinterp/cpp/djinterp.hpp"  // framework root
#include "../../../../../../inc/djinterp/modules/test/c/test_suite.h"  // DTest

#ifndef DTEST_SPEC_MODE
    // djinterp
    #include "../../../../../../inc/djinterp/cpp/functional/alternative.hpp"  // alt, aempty
    #include "../../../../../../inc/djinterp/cpp/functional/applicative.hpp"  // pure, ap, lift_a2
    #include "../../../../../../inc/djinterp/cpp/functional/functor.hpp"  // functor_map
    #include "../../../../../../inc/djinterp/cpp/functional/maybe.hpp"  // DMaybe
    #include "../../../../../../inc/djinterp/cpp/functional/monad.hpp"  // monad_bind
    #include "../../../../../../inc/djinterp/cpp/functional/result.hpp"  // DResult
    #include "../../../../../../inc/djinterp/modules/parse/cpp/parser/parser.hpp"  // DParser
    #include "../../../../../../inc/djinterp/modules/parse/cpp/selective.hpp"  // under test
#endif  // DTEST_SPEC_MODE


//==============================================================================
// 1.  TESTS
//==============================================================================
// the selective (protocol_tests_selective.cpp)
bool d_tests_protocol_either();
bool d_tests_protocol_select();
bool d_tests_protocol_select_types();
bool d_tests_protocol_branch();
bool d_tests_protocol_conditions();

// a parser (protocol_tests_parser.cpp)
bool d_tests_protocol_parser_traits();
bool d_tests_protocol_parser_applicative();
bool d_tests_protocol_parser_alternative();
bool d_tests_protocol_parser_selective();

#ifdef DTEST_SPEC_MODE


//==============================================================================
// 2.  SPEC
//==============================================================================

// d_tests_parse_protocol_selective_rows
//   constant: the selective block's rows.
static const struct dj_test_case_spec d_tests_parse_protocol_selective_rows[] =
{
    { "d_tests_protocol_either",
      "an either: its arm, its value, and what equals it",
      d_tests_protocol_either, 0, nullptr, nullptr, __FILE__, __LINE__ },
    { "d_tests_protocol_select",
      "select over maybe and result: the handler runs for a Left alone",
      d_tests_protocol_select, 0, nullptr, nullptr, __FILE__, __LINE__ },
    { "d_tests_protocol_select_types",
      "select with arms of two types, and each kind of handler",
      d_tests_protocol_select_types, 0, nullptr, nullptr, __FILE__, __LINE__ },
    { "d_tests_protocol_branch",
      "branch: each arm by its own handler, and no other",
      d_tests_protocol_branch, 0, nullptr, nullptr, __FILE__, __LINE__ },
    { "d_tests_protocol_conditions",
      "selective_if_s and selective_when_s",
      d_tests_protocol_conditions, 0, nullptr, nullptr, __FILE__, __LINE__ }
};

// d_tests_parse_protocol_parser_rows
//   constant: the parser block's rows.
static const struct dj_test_case_spec d_tests_parse_protocol_parser_rows[] =
{
    { "d_tests_protocol_parser_traits",
      "a parser is one of each, by one registration each",
      d_tests_protocol_parser_traits, 0, nullptr, nullptr, __FILE__, __LINE__ },
    { "d_tests_protocol_parser_applicative",
      "pure, ap and lift_a2: the order they read in, and where they fail",
      d_tests_protocol_parser_applicative, 0, nullptr, nullptr, __FILE__,
      __LINE__ },
    { "d_tests_protocol_parser_alternative",
      "aempty and alt: the second read from where the first began",
      d_tests_protocol_parser_alternative, 0, nullptr, nullptr, __FILE__,
      __LINE__ },
    { "d_tests_protocol_parser_selective",
      "select and branch: a handler not run reads nothing",
      d_tests_protocol_parser_selective, 0, nullptr, nullptr, __FILE__,
      __LINE__ }
};

// d_tests_parse_protocol_blocks
//   constant: the blocks.
static const struct dj_test_block_spec d_tests_parse_protocol_blocks[] =
{
    { "selective",
      "the protocol between the applicative and the monad",
      d_tests_parse_protocol_selective_rows,
      sizeof(d_tests_parse_protocol_selective_rows) /
          sizeof(d_tests_parse_protocol_selective_rows[0]),
      nullptr,
      nullptr,
      nullptr,
      nullptr,
      nullptr },
    { "parser",
      "a parser, by the core's protocols",
      d_tests_parse_protocol_parser_rows,
      sizeof(d_tests_parse_protocol_parser_rows) /
          sizeof(d_tests_parse_protocol_parser_rows[0]),
      nullptr,
      nullptr,
      nullptr,
      nullptr,
      nullptr }
};

// d_tests_parse_protocol_module
//   constant: the module spec.
static const struct dj_test_module_spec d_tests_parse_protocol_module =
{
    "parse_protocol",
    "parse/cpp/selective.hpp, and a parser by the core's protocols",
    d_tests_parse_protocol_blocks,
    sizeof(d_tests_parse_protocol_blocks) /
        sizeof(d_tests_parse_protocol_blocks[0]),
    nullptr,
    nullptr,
    nullptr
};

/**
 * @brief The suite's provider.
 *
 * @return the suite's spec, statically allocated.
 */
D_STATIC_INLINE
const struct dj_test_module_spec*
d_tests_parse_protocol_spec()
{
    return &d_tests_parse_protocol_module;
}

#endif  // DTEST_SPEC_MODE


#endif  // DJINTERP_TESTS_CPP_PARSE_PROTOCOL_TESTS_HPP
