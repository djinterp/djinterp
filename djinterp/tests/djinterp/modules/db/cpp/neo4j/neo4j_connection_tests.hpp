/*******************************************************************************
* djinterp [db]                                       neo4j_connection_tests.hpp
*
* The suite of core/db's Neo4j connection, neo4j.hpp, over scripted servers.
*   The layer's suites say what each of its functions does, and its face's that
* C++ calls them alike. This one says what core/db adds: values as core/db has
* them, a statement's parameters found and bound, failures as values, what a
* statement changed as one number, and each operation as the layer's call it is.
* The server is a script in memory (neo4j_core_tests_support.hpp), so the suite
* needs none.
*
*
* requires:  C++17 <--> C++26
* path:      /tests/djinterp/modules/db/cpp/neo4j/neo4j_connection_tests.hpp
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
    2.  Statements
    3.  Connections
    4.  The catalog
2.  SPEC
    ----
    1.  The provider
         1.  neo4j_connection_spec
*/

#ifndef DJINTERP_TESTS_DB_NEO4J_CONNECTION_TESTS_HPP
#define DJINTERP_TESTS_DB_NEO4J_CONNECTION_TESTS_HPP 1

// djinterp
#include "../../../../../../inc/djinterp/cpp/djinterp.hpp"  // framework root
#ifndef DTEST_SPEC_MODE
// djinterp
#include "../../../../../../inc/djinterp/modules/db/cpp/neo4j/neo4j.hpp"  // under test
#endif  // !DTEST_SPEC_MODE
#ifdef DTEST_SPEC_MODE
#include "../../../../../../inc/djinterp/modules/test/cpp/test_defaults.hpp"  // DModuleSpec
#endif  // DTEST_SPEC_MODE


NS_DJINTERP
NS_TESTING


//==============================================================================
// 1.  TESTS
//==============================================================================

// 1.1    Values
//------------------------------------------------------------------------------
// neo4j_connection_tests_values.cpp
bool
tests_neo4j_connection_types();

bool
tests_neo4j_connection_values_given();

bool
tests_neo4j_connection_values_read();

bool
tests_neo4j_connection_values_kept();

// 1.2    Statements
//------------------------------------------------------------------------------
// neo4j_connection_tests_statements.cpp
bool
tests_neo4j_connection_parameters_found();

bool
tests_neo4j_connection_parameters_bound();

bool
tests_neo4j_connection_parameters_refused();

bool
tests_neo4j_connection_prepared();

bool
tests_neo4j_connection_streamed();

// 1.3    Connections
//------------------------------------------------------------------------------
// neo4j_connection_tests_connection.cpp
bool
tests_neo4j_connection_settings();

bool
tests_neo4j_connection_settings_refused();

bool
tests_neo4j_connection_tls();

bool
tests_neo4j_connection_adopted();

bool
tests_neo4j_connection_queries();

bool
tests_neo4j_connection_changes();

bool
tests_neo4j_connection_failures();

bool
tests_neo4j_connection_transactions();

bool
tests_neo4j_connection_summary();

bool
tests_neo4j_connection_moved();

bool
tests_neo4j_connection_shape();

// 1.4    The catalog
//------------------------------------------------------------------------------
// neo4j_connection_tests_catalog.cpp
bool
tests_neo4j_connection_databases();

bool
tests_neo4j_connection_labels();

bool
tests_neo4j_connection_schema();

bool
tests_neo4j_connection_options();

bool
tests_neo4j_connection_texts_refused();


//==============================================================================
// 2.  SPEC
//==============================================================================

#ifdef DTEST_SPEC_MODE

// dt - DTest's own names
namespace dt = ::djinterp::test;

// 2.1    The provider
//------------------------------------------------------------------------------
// 2.1.1
// neo4j_connection_spec
//   function: the suite, for its runner.
inline
dt::DModuleSpec
neo4j_connection_spec()
{
    return dt::DModuleSpec{
        "neo4j_connection",
        "core/db's Neo4j connection, neo4j.hpp: values, statements, the "
        "connection and its catalog, over scripted servers",
        {
            dt::DBlockSpec{
                "values",
                "core/db's values as Neo4j's, and back",
                {
                    { "tests_neo4j_connection_types",
                      "each of Neo4j's types has the DFieldType it reads as",
                      &tests_neo4j_connection_types },
                    { "tests_neo4j_connection_values_given",
                      "each type of a DValue as a parameter: a time before "
                      "1970 rounded down, bytes as bytes",
                      &tests_neo4j_connection_values_given },
                    { "tests_neo4j_connection_values_read",
                      "each of Neo4j's types as a DValue, and as text what a "
                      "DValue has no type for",
                      &tests_neo4j_connection_values_read },
                    { "tests_neo4j_connection_values_kept",
                      "what a DValue holds is what comes back",
                      &tests_neo4j_connection_values_kept }
                },
                nullptr,  // setup
                nullptr,  // teardown
                nullptr,  // before_each
                nullptr   // after_each
            },
            dt::DBlockSpec{
                "statements",
                "prepared statements: parameters found in the text, bound, "
                "and sent",
                {
                    { "tests_neo4j_connection_parameters_found",
                      "parameters by name, by number and quoted; none in a "
                      "text, a comment or a function",
                      &tests_neo4j_connection_parameters_found },
                    { "tests_neo4j_connection_parameters_bound",
                      "a value of each type bound by place and by name, sent "
                      "as the type it is, kept until it is replaced",
                      &tests_neo4j_connection_parameters_bound },
                    { "tests_neo4j_connection_parameters_refused",
                      "a place and a name there are not; one left unbound is "
                      "not sent",
                      &tests_neo4j_connection_parameters_refused },
                    { "tests_neo4j_connection_prepared",
                      "a statement run again, for its rows and for its "
                      "changes, and closed with its connection",
                      &tests_neo4j_connection_prepared },
                    { "tests_neo4j_connection_streamed",
                      "a stream asks for a page at a time, and tells the "
                      "server when it is left early",
                      &tests_neo4j_connection_streamed }
                },
                nullptr,  // setup
                nullptr,  // teardown
                nullptr,  // before_each
                nullptr   // after_each
            },
            dt::DBlockSpec{
                "connection",
                "connecting, running, and what a failure says",
                {
                    { "tests_neo4j_connection_settings",
                      "the configuration as it is sent: who signs in, how, "
                      "and what each statement's transaction is for",
                      &tests_neo4j_connection_settings },
                    { "tests_neo4j_connection_settings_refused",
                      "a configuration no connection can be made of, refused "
                      "before anything is sent",
                      &tests_neo4j_connection_settings_refused },
                    { "tests_neo4j_connection_tls",
                      "TLS from the first byte where the configuration asks "
                      "for it, with the files it names",
                      &tests_neo4j_connection_tls },
                    { "tests_neo4j_connection_adopted",
                      "a connection of the program's, for that call alone, "
                      "what was open closed first",
                      &tests_neo4j_connection_adopted },
                    { "tests_neo4j_connection_queries",
                      "rows and changes, with parameters by name, which "
                      "outlive the connection",
                      &tests_neo4j_connection_queries },
                    { "tests_neo4j_connection_changes",
                      "the first of its counters that is not 0 is how much a "
                      "statement changed",
                      &tests_neo4j_connection_changes },
                    { "tests_neo4j_connection_failures",
                      "a failure in the server's words and by its name; a "
                      "lost connection is a connection's, whatever ran",
                      &tests_neo4j_connection_failures },
                    { "tests_neo4j_connection_transactions",
                      "begun, ended, undone by its guard, for reading alone, "
                      "and over once a statement fails in it",
                      &tests_neo4j_connection_transactions },
                    { "tests_neo4j_connection_summary",
                      "what the server said of the latest statement",
                      &tests_neo4j_connection_summary },
                    { "tests_neo4j_connection_moved",
                      "a connection moved takes its handle with it",
                      &tests_neo4j_connection_moved },
                    { "tests_neo4j_connection_shape",
                      "what it has of core/db's operations, what it leaves "
                      "out, and its traits",
                      &tests_neo4j_connection_shape }
                },
                nullptr,  // setup
                nullptr,  // teardown
                nullptr,  // before_each
                nullptr   // after_each
            },
            dt::DBlockSpec{
                "catalog",
                "what a database holds: each member is its call of the layer",
                {
                    { "tests_neo4j_connection_databases",
                      "databases asked for, made, dropped, and changed to",
                      &tests_neo4j_connection_databases },
                    { "tests_neo4j_connection_labels",
                      "labels, relationship types and properties",
                      &tests_neo4j_connection_labels },
                    { "tests_neo4j_connection_schema",
                      "constraints and indexes, with their flags",
                      &tests_neo4j_connection_schema },
                    { "tests_neo4j_connection_options",
                      "settings, upkeep, bookmarks, and the server",
                      &tests_neo4j_connection_options },
                    { "tests_neo4j_connection_texts_refused",
                      "a NUL in any text a member takes is refused, and "
                      "nothing sent",
                      &tests_neo4j_connection_texts_refused }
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


#endif  // DJINTERP_TESTS_DB_NEO4J_CONNECTION_TESTS_HPP
