/*******************************************************************************
* djinterp [db]                                        neo4j_core_live_tests.hpp
*
* The suite of core/db's Neo4j connection and table, neo4j.hpp and
* neo4j_table.hpp, against a Neo4j server.
*   The server is what the environment names: DJINTERP_TEST_NEO4J_URI, _USER and
* _PASSWORD, by default bolt://127.0.0.1:7687 and the user neo4j with no
* password. Without one the first test fails, and the others are skipped.
*   Whatever the suite makes has a label of its run's own, and is deleted as it
* ends.
*
*
* requires:  C++17 <--> C++26
* path:      /tests/djinterp/modules/db/cpp/neo4j/neo4j_core_live_tests.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.27
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  TESTS
    -----
    1.  The connection
    2.  The table
    3.  The run
2.  SPEC
    ----
    1.  The provider
         1.  neo4j_core_live_spec
*/

#ifndef DJINTERP_TESTS_DB_NEO4J_CORE_LIVE_TESTS_HPP
#define DJINTERP_TESTS_DB_NEO4J_CORE_LIVE_TESTS_HPP 1

// djinterp
#include "../../../../../../inc/djinterp/cpp/djinterp.hpp"  // framework root
#ifndef DTEST_SPEC_MODE
// djinterp
#endif  // !DTEST_SPEC_MODE
#ifdef DTEST_SPEC_MODE
#include "../../../../../../inc/djinterp/modules/test/cpp/test_defaults.hpp"  // DModuleSpec
#endif  // DTEST_SPEC_MODE


NS_DJINTERP
NS_TESTING


//==============================================================================
// 1.  TESTS
//==============================================================================

// 1.1    The connection
//------------------------------------------------------------------------------
// neo4j_core_live_tests.cpp
bool
tests_neo4j_core_live_reach();

bool
tests_neo4j_core_live_values();

bool
tests_neo4j_core_live_statements();

bool
tests_neo4j_core_live_transactions();

bool
tests_neo4j_core_live_catalog();

bool
tests_neo4j_core_live_pool();

// 1.2    The table
//------------------------------------------------------------------------------
// neo4j_core_live_tests.cpp
bool
tests_neo4j_core_live_table();

bool
tests_neo4j_core_live_table_types();

bool
tests_neo4j_core_live_table_conflict();

bool
tests_neo4j_core_live_table_relationships();

bool
tests_neo4j_core_live_table_unit();

bool
tests_neo4j_core_live_table_label();

// 1.3    The run
//------------------------------------------------------------------------------
// the run - finds the server and names the run's label, before the first test;
// and deletes what has it, after the last
bool
tests_neo4j_core_live_open();

bool
tests_neo4j_core_live_close();


//==============================================================================
// 2.  SPEC
//==============================================================================

#ifdef DTEST_SPEC_MODE

// dt - DTest's own names
namespace dt = ::djinterp::test;

// 2.1    The provider
//------------------------------------------------------------------------------
// 2.1.1
// neo4j_core_live_spec
//   function: the suite, for its runner.
inline
dt::DModuleSpec
neo4j_core_live_spec()
{
    return dt::DModuleSpec{
        "neo4j_core_live",
        "core/db's Neo4j connection and its table over a label, against a "
        "server",
        {
            dt::DBlockSpec{
                "connection",
                "statements, transactions, the catalog and the pool",
                {
                    { "tests_neo4j_core_live_reach",
                      "the server reached, and refused in its own words",
                      &tests_neo4j_core_live_reach },
                    { "tests_neo4j_core_live_values",
                      "each type of core/db's values there and back",
                      &tests_neo4j_core_live_values },
                    { "tests_neo4j_core_live_statements",
                      "a prepared statement run again, and a stream read by "
                      "pages",
                      &tests_neo4j_core_live_statements },
                    { "tests_neo4j_core_live_transactions",
                      "undone, kept, read by another connection once it waits "
                      "for the bookmark, and only for reading",
                      &tests_neo4j_core_live_transactions },
                    { "tests_neo4j_core_live_catalog",
                      "a label, its properties, a constraint and an index",
                      &tests_neo4j_core_live_catalog },
                    { "tests_neo4j_core_live_pool",
                      "core/db's pool, lending connections",
                      &tests_neo4j_core_live_pool }
                },
                nullptr,  // setup
                nullptr,  // teardown
                nullptr,  // before_each
                nullptr   // after_each
            },
            dt::DBlockSpec{
                "table",
                "a label's nodes as a table",
                {
                    { "tests_neo4j_core_live_table",
                      "nodes created, read back, changed and deleted, and "
                      "what was not changed kept as it is",
                      &tests_neo4j_core_live_table },
                    { "tests_neo4j_core_live_table_types",
                      "a node with a property of each type Neo4j stores is "
                      "found again by it",
                      &tests_neo4j_core_live_table_types },
                    { "tests_neo4j_core_live_table_conflict",
                      "a node another session changed or deleted: nothing "
                      "written",
                      &tests_neo4j_core_live_table_conflict },
                    { "tests_neo4j_core_live_table_relationships",
                      "a node with relationships deleted only when they may "
                      "go too",
                      &tests_neo4j_core_live_table_relationships },
                    { "tests_neo4j_core_live_table_unit",
                      "a commit undone whole when the server refuses a part "
                      "of it",
                      &tests_neo4j_core_live_table_unit },
                    { "tests_neo4j_core_live_table_label",
                      "a label of a few thousand nodes renamed, emptied and "
                      "dropped",
                      &tests_neo4j_core_live_table_label }
                },
                nullptr,  // setup
                nullptr,  // teardown
                nullptr,  // before_each
                nullptr   // after_each
            }
        },
        &tests_neo4j_core_live_open,  // setup
        &tests_neo4j_core_live_close   // teardown
    };
}

#endif  // DTEST_SPEC_MODE

NS_END  // testing
NS_END  // djinterp


#endif  // DJINTERP_TESTS_DB_NEO4J_CORE_LIVE_TESTS_HPP
