/*******************************************************************************
* djinterp [db]                                            neo4j_table_tests.hpp
*
* The suite of core/db's table over a label of Neo4j's, neo4j_table.hpp: its
* cache with no server at all, and its exchanges with the database over scripted
* servers.
*   A commit is held to what it sends: which nodes it deletes, changes and
* creates, what each is found by, and that nothing else is touched. What the
* server does with that is neo4j_core_live_tests.hpp's.
*
*
* requires:  C++17 <--> C++26
* path:      /tests/djinterp/modules/db/cpp/neo4j/neo4j_table_tests.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.27
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  TESTS
    -----
    1.  The cache
    2.  The database
2.  SPEC
    ----
    1.  The provider
         1.  neo4j_table_spec
*/

#ifndef DJINTERP_TESTS_DB_NEO4J_TABLE_TESTS_HPP
#define DJINTERP_TESTS_DB_NEO4J_TABLE_TESTS_HPP 1

// djinterp
#include "../../../../../../inc/djinterp/cpp/djinterp.hpp"  // framework root
#ifndef DTEST_SPEC_MODE
// djinterp
#include "../../../../../../inc/djinterp/modules/db/cpp/neo4j/neo4j_table.hpp"  // under test
#endif  // !DTEST_SPEC_MODE
#ifdef DTEST_SPEC_MODE
#include "../../../../../../inc/djinterp/modules/test/cpp/test_defaults.hpp"  // DModuleSpec
#endif  // DTEST_SPEC_MODE


NS_DJINTERP
NS_TESTING


//==============================================================================
// 1.  TESTS
//==============================================================================

// 1.1    The cache
//------------------------------------------------------------------------------
// neo4j_table_tests_cache.cpp
bool
tests_neo4j_table_cells();

bool
tests_neo4j_table_changes();

bool
tests_neo4j_table_ends();

bool
tests_neo4j_table_moved();

bool
tests_neo4j_table_unbound();

bool
tests_neo4j_table_texts_refused();

// 1.2    The database
//------------------------------------------------------------------------------
// neo4j_table_tests_database.cpp
bool
tests_neo4j_table_refreshed();

bool
tests_neo4j_table_written();

bool
tests_neo4j_table_unchanged();

bool
tests_neo4j_table_dirty();

bool
tests_neo4j_table_conflict();

bool
tests_neo4j_table_refused();

bool
tests_neo4j_table_answers();

bool
tests_neo4j_table_in_transaction();

bool
tests_neo4j_table_nan();

bool
tests_neo4j_table_batches();

bool
tests_neo4j_table_label();

bool
tests_neo4j_table_rebound();


//==============================================================================
// 2.  SPEC
//==============================================================================

#ifdef DTEST_SPEC_MODE

// dt - DTest's own names
namespace dt = ::djinterp::test;

// 2.1    The provider
//------------------------------------------------------------------------------
// 2.1.1
// neo4j_table_spec
//   function: the suite, for its runner.
inline
dt::DModuleSpec
neo4j_table_spec()
{
    return dt::DModuleSpec{
        "neo4j_table",
        "core/db's table over a label, neo4j_table.hpp: the cache, and what "
        "refresh and commit send, over scripted servers",
        {
            dt::DBlockSpec{
                "cache",
                "rows, columns and cells, with no server",
                {
                    { "tests_neo4j_table_cells",
                      "rows added by the order of the columns and by their "
                      "names, and read",
                      &tests_neo4j_table_cells },
                    { "tests_neo4j_table_changes",
                      "cells, rows and columns changed and removed, and when "
                      "the table is dirty",
                      &tests_neo4j_table_changes },
                    { "tests_neo4j_table_ends",
                      "a row or a column past the end breaks a precondition",
                      &tests_neo4j_table_ends },
                    { "tests_neo4j_table_moved",
                      "a table moved takes all it holds",
                      &tests_neo4j_table_moved },
                    { "tests_neo4j_table_unbound",
                      "without an open connection each member that needs one "
                      "fails",
                      &tests_neo4j_table_unbound },
                    { "tests_neo4j_table_texts_refused",
                      "a NUL in the label, the predicate, the order or a name "
                      "is refused",
                      &tests_neo4j_table_texts_refused }
                },
                nullptr,  // setup
                nullptr,  // teardown
                nullptr,  // before_each
                nullptr   // after_each
            },
            dt::DBlockSpec{
                "database",
                "refresh, commit and the label, over scripted servers",
                {
                    { "tests_neo4j_table_refreshed",
                      "the nodes a query selects, in place of what the cache "
                      "held",
                      &tests_neo4j_table_refreshed },
                    { "tests_neo4j_table_written",
                      "a commit deletes, changes and creates in one "
                      "transaction, and nothing more",
                      &tests_neo4j_table_written },
                    { "tests_neo4j_table_unchanged",
                      "a commit of nothing sends nothing, and a cell set to "
                      "what it was is nothing",
                      &tests_neo4j_table_unchanged },
                    { "tests_neo4j_table_dirty",
                      "each kind of change by itself makes the table dirty, a "
                      "column added none",
                      &tests_neo4j_table_dirty },
                    { "tests_neo4j_table_conflict",
                      "a node another session changed or deleted: the commit "
                      "undone, the cache as it was",
                      &tests_neo4j_table_conflict },
                    { "tests_neo4j_table_refused",
                      "a write the server refuses: undone, in the server's "
                      "words",
                      &tests_neo4j_table_refused },
                    { "tests_neo4j_table_answers",
                      "an answer that is not what was asked for is taken for "
                      "nothing else",
                      &tests_neo4j_table_answers },
                    { "tests_neo4j_table_in_transaction",
                      "inside the program's transaction a commit is part of "
                      "it",
                      &tests_neo4j_table_in_transaction },
                    { "tests_neo4j_table_nan",
                      "a NaN, which Cypher finds unequal to itself, is not "
                      "what a node is found by",
                      &tests_neo4j_table_nan },
                    { "tests_neo4j_table_batches",
                      "more rows than a statement takes go in several",
                      &tests_neo4j_table_batches },
                    { "tests_neo4j_table_label",
                      "the label asked for, counted, renamed, emptied and "
                      "dropped",
                      &tests_neo4j_table_label },
                    { "tests_neo4j_table_rebound",
                      "another connection or label: the rows are new to it",
                      &tests_neo4j_table_rebound }
                },
                nullptr,  // setup
                nullptr,  // teardown
                nullptr,  // before_each
                nullptr   // after_each
            }
        },
        nullptr,  // setup
        nullptr   // teardown
    };
}

#endif  // DTEST_SPEC_MODE

NS_END  // testing
NS_END  // djinterp


#endif  // DJINTERP_TESTS_DB_NEO4J_TABLE_TESTS_HPP
