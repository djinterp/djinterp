/*******************************************************************************
* djinterp [db]                                             neo4j_face_tests.hpp
*
* The suite of the Neo4j layer's C++ face, neo4j_face.hpp, over scripted
* servers.
*   The layer's own suites say what each of its functions does; this one says
* what the face adds: ownership, C++'s types as Neo4j's, text and lists in C++'s
* own, and the forms each language level brings. And it holds every member to
* its C function: the same call through both has to send the same and return the
* same. The server is neo4j_wire_tests_support.h's, a script in memory, so the
* suite needs none.
*   It is DTest's C face, compiled as C++ at every level from ISO strict C++98.
* A test of what a level adds is skipped below it.
*
* HOW TO USE
* ----------
*     // in the runner, with DTEST_SPEC_MODE defined
*     modules[0] = d_tests_neo4j_face_spec();
*
*   The sources include it as it is, for the tests and the face.
*
*
* requires:  C++98 <--> C++26
* path:      /tests/djinterp/modules/db/cpp/neo4j/neo4j_face_tests.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.27
*******************************************************************************/
/*
TABLE OF CONTENTS
=================
1.  TESTS
    -----
    1.  Values
    2.  Ownership
    3.  Calls
    4.  Levels
2.  SPEC
    ----
    1.  Tables
         1.  dj_internal_tests_neo4j_face_values_rows
         2.  dj_internal_tests_neo4j_face_ownership_rows
         3.  dj_internal_tests_neo4j_face_calls_rows
         4.  dj_internal_tests_neo4j_face_levels_rows
         5.  dj_internal_tests_neo4j_face_blocks
         6.  dj_internal_tests_neo4j_face_module
    2.  The module
         1.  d_tests_neo4j_face_spec
*/

#ifndef DJINTERP_TESTS_DB_NEO4J_FACE_TESTS_HPP
#define DJINTERP_TESTS_DB_NEO4J_FACE_TESTS_HPP 1

#ifndef DTEST_SPEC_MODE
    // std
    #include <string>  // std::string
    // djinterp
    #include "../../../../../../inc/djinterp/modules/db/cpp/neo4j/neo4j_face.hpp"  // under test
    #include "../../c/neo4j/neo4j_wire_tests_support.h"  // the scripted server
#endif  // DTEST_SPEC_MODE


//==============================================================================
// 1.  TESTS
//==============================================================================

// 1.1    Values
//------------------------------------------------------------------------------
bool
d_tests_neo4j_value_given(void);

bool
d_tests_neo4j_value_collections(void);

bool
d_tests_neo4j_parameters_given(void);

bool
d_tests_neo4j_value_view(void);

bool
d_tests_neo4j_value_text(void);

bool
d_tests_neo4j_value_owned(void);

// 1.2    Ownership
//------------------------------------------------------------------------------
bool
d_tests_neo4j_face_owns(void);

bool
d_tests_neo4j_face_connects(void);

bool
d_tests_neo4j_face_empty(void);

bool
d_tests_neo4j_cursor_owns(void);

bool
d_tests_neo4j_transaction_guard(void);

bool
d_tests_neo4j_face_statics(void);

// 1.3    Calls
//------------------------------------------------------------------------------
bool
d_tests_neo4j_calls_connection(void);

bool
d_tests_neo4j_calls_statements(void);

bool
d_tests_neo4j_calls_text(void);

bool
d_tests_neo4j_calls_cursors(void);

bool
d_tests_neo4j_calls_transactions(void);

bool
d_tests_neo4j_calls_databases(void);

bool
d_tests_neo4j_calls_labels(void);

bool
d_tests_neo4j_calls_schema(void);

bool
d_tests_neo4j_calls_settings(void);

// 1.4    Levels
//------------------------------------------------------------------------------
bool
d_tests_neo4j_level_moves(void);

bool
d_tests_neo4j_level_formats(void);

bool
d_tests_neo4j_level_braces(void);

bool
d_tests_neo4j_level_transact(void);

bool
d_tests_neo4j_level_optional(void);

bool
d_tests_neo4j_level_span(void);

bool
d_tests_neo4j_level_expected(void);

#ifndef DTEST_SPEC_MODE

// d_tests_neo4j_face_sent
//   what the layer has sent the server since it was last asked, a message a
// line.
std::string
d_tests_neo4j_face_sent(
    struct dj_tests_neo4j_server& _server
);

#endif  // DTEST_SPEC_MODE


//==============================================================================
// 2.  SPEC
//==============================================================================
#ifdef DTEST_SPEC_MODE

// djinterp
#include "../../../../../../inc/djinterp/modules/test/c/test_suite.h"  // dj_test_case_spec

// 2.1    Tables
//------------------------------------------------------------------------------
// 2.1.1
// dj_internal_tests_neo4j_face_values_rows
//   table: values's tests (neo4j_face_tests_values.cpp).
static const struct dj_test_case_spec
dj_internal_tests_neo4j_face_values_rows[] =
{
    D_TEST_CASE(d_tests_neo4j_value_given,
                "each C++ type is one of Neo4j's"),
    D_TEST_CASE(d_tests_neo4j_value_collections,
                "lists, maps and vectors"),
    D_TEST_CASE(d_tests_neo4j_parameters_given,
                "an array, a vector, an address"),
    D_TEST_CASE(d_tests_neo4j_value_view,
                "read by name, by place and by type"),
    D_TEST_CASE(d_tests_neo4j_value_text,
                "as text, in each form"),
    D_TEST_CASE(d_tests_neo4j_value_owned,
                "copied, moved and released")
};

// 2.1.2
// dj_internal_tests_neo4j_face_ownership_rows
//   table: ownership's tests (neo4j_face_tests_ownership.cpp).
static const struct dj_test_case_spec
dj_internal_tests_neo4j_face_ownership_rows[] =
{
    D_TEST_CASE(d_tests_neo4j_face_owns,
                "closed when it goes, given up, traded"),
    D_TEST_CASE(d_tests_neo4j_face_connects,
                "a failure leaves the face as it was"),
    D_TEST_CASE(d_tests_neo4j_face_empty,
                "without a handle"),
    D_TEST_CASE(d_tests_neo4j_cursor_owns,
                "closed when it goes, given up, traded"),
    D_TEST_CASE(d_tests_neo4j_transaction_guard,
                "committed, and rolled back"),
    D_TEST_CASE(d_tests_neo4j_face_statics,
                "what needs no handle")
};

// 2.1.3
// dj_internal_tests_neo4j_face_calls_rows
//   table: calls's tests (neo4j_face_tests_calls.cpp).
static const struct dj_test_case_spec
dj_internal_tests_neo4j_face_calls_rows[] =
{
    D_TEST_CASE(d_tests_neo4j_calls_connection,
                "the server, the database, bookmarks"),
    D_TEST_CASE(d_tests_neo4j_calls_statements,
                "run, asked for one value, for rows"),
    D_TEST_CASE(d_tests_neo4j_calls_text,
                "text in each form"),
    D_TEST_CASE(d_tests_neo4j_calls_cursors,
                "opened, read by record and page"),
    D_TEST_CASE(d_tests_neo4j_calls_transactions,
                "begun, ended, managed"),
    D_TEST_CASE(d_tests_neo4j_calls_databases,
                "databases"),
    D_TEST_CASE(d_tests_neo4j_calls_labels,
                "labels, types and properties"),
    D_TEST_CASE(d_tests_neo4j_calls_schema,
                "constraints and indexes"),
    D_TEST_CASE(d_tests_neo4j_calls_settings,
                "settings and maintenance")
};

// 2.1.4
// dj_internal_tests_neo4j_face_levels_rows
//   table: levels's tests (neo4j_face_tests_levels.cpp).
static const struct dj_test_case_spec
dj_internal_tests_neo4j_face_levels_rows[] =
{
    D_TEST_CASE(d_tests_neo4j_level_moves,
                "C++11: moves, and an explicit bool"),
    D_TEST_CASE(d_tests_neo4j_level_formats,
                "C++11: the f forms"),
    D_TEST_CASE(d_tests_neo4j_level_braces,
                "C++11: parameters in braces"),
    D_TEST_CASE(d_tests_neo4j_level_transact,
                "C++11: any callable, and what it throws"),
    D_TEST_CASE(d_tests_neo4j_level_optional,
                "C++17: std::optional, deduced guards"),
    D_TEST_CASE(d_tests_neo4j_level_span,
                "C++20: std::span, UTF-8, constinit"),
    D_TEST_CASE(d_tests_neo4j_level_expected,
                "C++23: std::expected")
};

// 2.1.5
// dj_internal_tests_neo4j_face_blocks
//   table: the blocks, one a source.
static const struct dj_test_block_spec
dj_internal_tests_neo4j_face_blocks[] =
{
    { "values", "given and read",
      dj_internal_tests_neo4j_face_values_rows,
      sizeof(dj_internal_tests_neo4j_face_values_rows) /
          sizeof(dj_internal_tests_neo4j_face_values_rows[0]),
      NULL, NULL, NULL, NULL },
    { "ownership", "handles and cursors",
      dj_internal_tests_neo4j_face_ownership_rows,
      sizeof(dj_internal_tests_neo4j_face_ownership_rows) /
          sizeof(dj_internal_tests_neo4j_face_ownership_rows[0]),
      NULL, NULL, NULL, NULL },
    { "calls", "each member is its layer's call",
      dj_internal_tests_neo4j_face_calls_rows,
      sizeof(dj_internal_tests_neo4j_face_calls_rows) /
          sizeof(dj_internal_tests_neo4j_face_calls_rows[0]),
      NULL, NULL, NULL, NULL },
    { "levels", "what each C++ adds",
      dj_internal_tests_neo4j_face_levels_rows,
      sizeof(dj_internal_tests_neo4j_face_levels_rows) /
          sizeof(dj_internal_tests_neo4j_face_levels_rows[0]),
      NULL, NULL, NULL, NULL }
};

// 2.1.6
// dj_internal_tests_neo4j_face_module
//   table: the module.
static const struct dj_test_module_spec dj_internal_tests_neo4j_face_module =
{
    "neo4j_face", "neo4j_face.hpp: the layer in C++",
    dj_internal_tests_neo4j_face_blocks,
    sizeof(dj_internal_tests_neo4j_face_blocks) /
        sizeof(dj_internal_tests_neo4j_face_blocks[0]),
    NULL,
    NULL
};

// 2.2    The module
//------------------------------------------------------------------------------
// 2.2.1
// d_tests_neo4j_face_spec
//   function: the module, for the runner.
D_STATIC_INLINE
const struct dj_test_module_spec*
d_tests_neo4j_face_spec(void)
{
    return &dj_internal_tests_neo4j_face_module;
}

#endif  // DTEST_SPEC_MODE


#endif  // DJINTERP_TESTS_DB_NEO4J_FACE_TESTS_HPP
