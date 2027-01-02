/*******************************************************************************
* djinterp [db]                                        neo4j_face_live_tests.hpp
*
* The suite of the Neo4j layer's C++ face, neo4j_face.hpp, against a server:
* DTest's C face, compiled as C++ at every level.
*   What each call sends is the scripted suite's to say (neo4j_face_tests.hpp);
* this one has a server answer: types there and back, records by the thousand,
* transactions, and what the database holds. The server is the one
* neo4j_tests.h's suite is given: DJINTERP_TEST_NEO4J_URI, bolt://127.0.0.1:7687
* by default, _USER, neo4j by default, and _PASSWORD. Without one the first test
* fails, and the others are skipped. Each run works under a label of its own,
* and deletes what has it.
*
* HOW TO USE
* ----------
*     // in the runner, with DTEST_SPEC_MODE defined
*     modules[0] = d_tests_neo4j_face_live_spec();
*
*
* requires:  C++98 <--> C++26
* path:      /tests/djinterp/modules/db/cpp/neo4j/neo4j_face_live_tests.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.27
*******************************************************************************/
/*
TABLE OF CONTENTS
=================
1.  TESTS
    -----
    1.  A server
    2.  The run
2.  SPEC
    ----
    1.  Tables
         1.  dj_internal_tests_neo4j_face_live_rows
         2.  dj_internal_tests_neo4j_face_live_blocks
         3.  dj_internal_tests_neo4j_face_live_module
    2.  The module
         1.  d_tests_neo4j_face_live_spec
*/

#ifndef DJINTERP_TESTS_DB_NEO4J_FACE_LIVE_TESTS_HPP
#define DJINTERP_TESTS_DB_NEO4J_FACE_LIVE_TESTS_HPP 1

#ifndef DTEST_SPEC_MODE
    // djinterp
    #include "../../../../../../inc/djinterp/modules/db/cpp/neo4j/neo4j_face.hpp"  // under test
#endif  // DTEST_SPEC_MODE


//==============================================================================
// 1.  TESTS
//==============================================================================

// 1.1    A server
//------------------------------------------------------------------------------
bool
d_tests_neo4j_face_live_reach(void);

bool
d_tests_neo4j_face_live_values(void);

bool
d_tests_neo4j_face_live_cursor(void);

bool
d_tests_neo4j_face_live_transactions(void);

bool
d_tests_neo4j_face_live_catalog(void);

// 1.2    The run
//------------------------------------------------------------------------------
// the run - finds the server and names the run's label, before the first test;
// and deletes what has the label, after the last
bool
d_tests_neo4j_face_live_open(void);

bool
d_tests_neo4j_face_live_close(void);


//==============================================================================
// 2.  SPEC
//==============================================================================
#ifdef DTEST_SPEC_MODE

// djinterp
#include "../../../../../../inc/djinterp/modules/test/c/test_suite.h"  // dj_test_case_spec

// 2.1    Tables
//------------------------------------------------------------------------------
// 2.1.1
// dj_internal_tests_neo4j_face_live_rows
//   table: the tests (neo4j_face_live_tests.cpp).
static const struct dj_test_case_spec
dj_internal_tests_neo4j_face_live_rows[] =
{
    D_TEST_CASE(d_tests_neo4j_face_live_reach,
                "connected, and refused in the server's words"),
    D_TEST_CASE(d_tests_neo4j_face_live_values,
                "C++'s types there and back"),
    D_TEST_CASE(d_tests_neo4j_face_live_cursor,
                "many records, one at a time and by page"),
    D_TEST_CASE(d_tests_neo4j_face_live_transactions,
                "a guard, and work run whole"),
    D_TEST_CASE(d_tests_neo4j_face_live_catalog,
                "a label, a constraint, an index")
};

// 2.1.2
// dj_internal_tests_neo4j_face_live_blocks
//   table: the one block.
static const struct dj_test_block_spec
dj_internal_tests_neo4j_face_live_blocks[] =
{
    { "server", "the face against a server",
      dj_internal_tests_neo4j_face_live_rows,
      sizeof(dj_internal_tests_neo4j_face_live_rows) /
          sizeof(dj_internal_tests_neo4j_face_live_rows[0]),
      NULL, NULL, NULL, NULL }
};

// 2.1.3
// dj_internal_tests_neo4j_face_live_module
//   table: the module.
static const struct dj_test_module_spec
dj_internal_tests_neo4j_face_live_module =
{
    "neo4j_face_live", "neo4j_face.hpp, against a server",
    dj_internal_tests_neo4j_face_live_blocks,
    sizeof(dj_internal_tests_neo4j_face_live_blocks) /
        sizeof(dj_internal_tests_neo4j_face_live_blocks[0]),
    d_tests_neo4j_face_live_open,
    d_tests_neo4j_face_live_close
};

// 2.2    The module
//------------------------------------------------------------------------------
// 2.2.1
// d_tests_neo4j_face_live_spec
//   function: the module, for the runner.
D_STATIC_INLINE
const struct dj_test_module_spec*
d_tests_neo4j_face_live_spec(void)
{
    return &dj_internal_tests_neo4j_face_live_module;
}

#endif  // DTEST_SPEC_MODE


#endif  // DJINTERP_TESTS_DB_NEO4J_FACE_LIVE_TESTS_HPP
