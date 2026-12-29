/*******************************************************************************
* djinterp [db]                               neo4j_connection_tests_catalog.cpp
*
* What a database holds, asked for, made and dropped: each member as the layer's
* call it is.
*
*
* requires:  C++17 <--> C++26
* path:      /tests/djinterp/modules/db/cpp/neo4j/neo4j_connection_tests_catalog.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.28
*******************************************************************************/
#include "./neo4j_connection_tests.hpp"  // corresponding header
// std
#include <chrono>      // std::chrono's durations
#include <climits>     // INT_MAX
#include <cstddef>     // std::size_t
#include <functional>  // std::function
#include <string>      // std::string
#include <vector>      // std::vector
// djinterp
#include "../../../../../../inc/djinterp/modules/test/c/test_suite.h"  // D_TEST_EXPECT
#include "./neo4j_core_tests_support.hpp"  // DNeo4jScript


NS_DJINTERP
NS_TESTING

using db::DFailureKind;
using db::DResult;
namespace neo4j = db::neo4j;


//==============================================================================
// THE CATALOG
//==============================================================================

// D_TESTS_NEO4J_NAMES
//   constant: what a server says of a list of two names.
#define D_TESTS_NEO4J_NAMES                                                    \
    "SUCCESS {fields: ['name']}\nRECORD ['a']\nRECORD ['b']\nSUCCESS {}\n"

NS_INTERNAL

    /**
     * @brief Whether a list came back as the two names the server gave.
     *
     * @param[in] _names  the list.
     * @return whether it did.
     */
    static
    bool
    are_two(
        const DResult<std::vector<std::string>>& _names
    )
    {
        return ( (_names.has_value()) &&
                 (*_names == std::vector<std::string>{ "a", "b" }) );
    }

NS_END  // internal

/*
tests_neo4j_connection_databases
  databases
  Tests the following:
  - whether one is there; their names; one made and dropped, with IF [NOT]
    EXISTS and without, and refused in the server's words
  - the one the statements that follow run in, which the configuration then
    names; and the name of the one in use
*/
bool
tests_neo4j_connection_databases()
{
    DNeo4jScript             script;
    neo4j::DNeo4jConnection& db = script.connection();

    script.say(D_TESTS_NEO4J_ONE("1"));
    D_TEST_EXPECT(db.has_database("movies").value_or(false));
    D_TEST_EXPECT(says(script.sent(),
                       "'movies'"));
    script.say(D_TESTS_NEO4J_NAMES);
    D_TEST_EXPECT(internal::are_two(db.list_databases()));
    (void)script.sent();
    script.say(D_TESTS_NEO4J_DONE D_TESTS_NEO4J_DONE);
    D_TEST_EXPECT( (db.create_database("one").has_value()) &&
                   (db.create_database("two",
                                       false).has_value()) );

    const std::string made = script.sent();

    D_TEST_EXPECT( (says(made,
                         "CREATE DATABASE `one` IF NOT EXISTS")) &&
                   (!says(made,
                          "`two` IF NOT EXISTS")) );
    script.say(D_TESTS_NEO4J_DONE D_TESTS_NEO4J_DONE);
    D_TEST_EXPECT( (db.drop_database("one").has_value()) &&
                   (db.drop_database("two",
                                     false).has_value()) );

    const std::string dropped = script.sent();

    D_TEST_EXPECT( (says(dropped,
                         "DROP DATABASE `one` IF EXISTS")) &&
                   (!says(dropped,
                          "`two` IF EXISTS")) );
    script.say(D_TESTS_NEO4J_REFUSED);
    D_TEST_EXPECT(failed_as(db.create_database("one"),
                            DFailureKind::query,
                            D_NEO4J_ERROR_SECURITY_FORBIDDEN));
    (void)script.sent();

    D_TEST_EXPECT(db.use_database("movies").has_value());
    script.say(D_TESTS_NEO4J_ONE("'movies'"));
    D_TEST_EXPECT(db.get_current_database().value_or("") == "movies");
    D_TEST_EXPECT(says(script.sent(),
                       "db: 'movies'"));
    D_TESTS_NEO4J_TEXT(db.get_config().m_database,
                       "movies");
    D_TEST_EXPECT(db.use_database("").has_value());
    script.say(D_TESTS_NEO4J_ONE("1"));
    D_TEST_EXPECT(db.execute_query("RETURN 1 AS a").has_value());
    D_TEST_EXPECT(!says(script.sent(),
                        "db:"));

    return true;
}

/*
tests_neo4j_connection_labels
  labels, relationship types and properties
  Tests the following:
  - whether each is there, and their names, of the nodes and of the
    relationships
  - counted, of one label and of all; deleted, how many returned
*/
bool
tests_neo4j_connection_labels()
{
    using entity = neo4j::DNeo4jEntity;

    DNeo4jScript             script;
    neo4j::DNeo4jConnection& db = script.connection();

    script.say(D_TESTS_NEO4J_ONE("0") D_TESTS_NEO4J_ONE("1"));
    D_TEST_EXPECT(!db.has_label("Person").value_or(true));
    D_TEST_EXPECT(says(script.sent(),
                       "{name: 'Person'}"));
    D_TEST_EXPECT(db.has_relationship_type("KNOWS").value_or(false));
    D_TEST_EXPECT(says(script.sent(),
                       "{name: 'KNOWS'}"));
    script.say(D_TESTS_NEO4J_NAMES D_TESTS_NEO4J_NAMES);
    D_TEST_EXPECT(internal::are_two(db.list_labels()));
    D_TEST_EXPECT(internal::are_two(db.list_relationship_types()));
    (void)script.sent();
    script.say(D_TESTS_NEO4J_ONE("4")
               D_TESTS_NEO4J_ONE("5")
               D_TESTS_NEO4J_ONE("6")
               D_TESTS_NEO4J_ONE("7"));
    D_TEST_EXPECT(db.count_nodes("Person").value_or(-1) == 4);
    D_TEST_EXPECT(says(script.sent(),
                       "`Person`"));
    D_TEST_EXPECT(db.count_nodes().value_or(-1) == 5);
    D_TEST_EXPECT(!says(script.sent(),
                        "`"));
    D_TEST_EXPECT(db.count_relationships("KNOWS").value_or(-1) == 6);
    D_TEST_EXPECT(says(script.sent(),
                       "`KNOWS`"));
    D_TEST_EXPECT(db.count_relationships().value_or(-1) == 7);
    D_TEST_EXPECT(!says(script.sent(),
                        "`"));
    script.say(D_TESTS_NEO4J_ONE("3") D_TESTS_NEO4J_ONE("9"));
    D_TEST_EXPECT(db.delete_nodes("Person").value_or(-1) == 3);
    D_TEST_EXPECT(says(script.sent(),
                       "DETACH DELETE"));
    D_TEST_EXPECT(db.delete_relationships("KNOWS").value_or(-1) == 9);
    D_TEST_EXPECT(says(script.sent(),
                       "`KNOWS`"));

    // properties
    script.say(D_TESTS_NEO4J_ONE("1") D_TESTS_NEO4J_ONE("1"));
    D_TEST_EXPECT(db.has_property("Person",
                                  "born").value_or(false));

    const std::string node = script.sent();

    D_TEST_EXPECT( (says(node,
                         "`Person`")) &&
                   (says(node,
                         "born")) );
    D_TEST_EXPECT(db.has_property("KNOWS",
                                  "since",
                                  entity::relationship).value_or(false));
    D_TEST_EXPECT(says(script.sent(),
                       "()-[n:`KNOWS`]->() WHERE n.`since`"));
    script.say(D_TESTS_NEO4J_NAMES D_TESTS_NEO4J_NAMES D_TESTS_NEO4J_NAMES);
    D_TEST_EXPECT(internal::are_two(db.list_properties()));
    D_TEST_EXPECT(!says(script.sent(),
                        "`"));
    D_TEST_EXPECT(internal::are_two(db.list_properties("Person")));
    D_TEST_EXPECT(says(script.sent(),
                       "`Person`"));
    D_TEST_EXPECT(internal::are_two(db.list_properties("KNOWS",
                                                       entity::relationship)));
    D_TEST_EXPECT(says(script.sent(),
                       "`KNOWS`"));

    return true;
}

/*
tests_neo4j_connection_schema
  constraints and indexes
  Tests the following:
  - a constraint of a node and of a relationship, named and not, made and
    dropped, with IF [NOT] EXISTS and without; listed and described
  - an index of each kind, with options and without; waited for, one and all,
    with a limit that is none refused
*/
bool
tests_neo4j_connection_schema()
{
    using entity = neo4j::DNeo4jEntity;
    using kind   = neo4j::DNeo4jIndexKind;

    DNeo4jScript             script;
    neo4j::DNeo4jConnection& db = script.connection();

    script.say(D_TESTS_NEO4J_DONE D_TESTS_NEO4J_DONE);
    D_TEST_EXPECT(db.create_constraint("c",
                                       "Person",
                                       "n.id IS UNIQUE").has_value());
    D_TEST_EXPECT(says(script.sent(),
                       "CREATE CONSTRAINT `c` IF NOT EXISTS FOR (n:`Person`) "
                       "REQUIRE n.id IS UNIQUE"));
    D_TEST_EXPECT(db.create_constraint("",
                                       "KNOWS",
                                       "r.id IS UNIQUE",
                                       false,
                                       entity::relationship).has_value());
    D_TEST_EXPECT(says(script.sent(),
                       "CREATE CONSTRAINT FOR ()-[r:`KNOWS`]-() REQUIRE r.id "
                       "IS UNIQUE"));

    const struct
    {
        kind        m_kind;
        const char* m_words;
    } kinds[] =
    {
        { kind::range,    "INDEX `i`" },
        { kind::text,     "TEXT INDEX `i`" },
        { kind::point,    "POINT INDEX `i`" },
        { kind::fulltext, "FULLTEXT INDEX `i`" },
        { kind::vector,   "VECTOR INDEX `i`" }
    };

    for (const auto& row : kinds)
    {
        script.say(D_TESTS_NEO4J_DONE);
        D_TEST_EXPECT(db.create_index("i",
                                      "Person",
                                      "n.a",
                                      row.m_kind).has_value());
        D_TEST_EXPECT(says(script.sent(),
                           row.m_words));
    }

    script.say(D_TESTS_NEO4J_DONE);
    D_TEST_EXPECT(db.create_index("i",
                                  "KNOWS",
                                  "r.a",
                                  kind::range,
                                  "{indexProvider: 'range-1.0'}",
                                  false,
                                  entity::relationship).has_value());

    const std::string made = script.sent();

    D_TEST_EXPECT( (says(made,
                         "()-[r:`KNOWS`]-()"))         &&
                   (says(made,
                         "OPTIONS {indexProvider: "))  &&
                   (!says(made,
                          "IF NOT EXISTS")) );
    script.say(D_TESTS_NEO4J_DONE);
    D_TEST_EXPECT(db.create_index("i",
                                  "Person",
                                  "n.a",
                                  kind::range,
                                  "",
                                  false).has_value());
    D_TEST_EXPECT(says(script.sent(),
                       "CREATE INDEX `i` FOR (n:`Person`) ON (n.a)"));

    // there, listed, described
    script.say(D_TESTS_NEO4J_ONE("1")
               D_TESTS_NEO4J_ONE("0")
               D_TESTS_NEO4J_NAMES
               D_TESTS_NEO4J_NAMES
               D_TESTS_NEO4J_NAMES
               D_TESTS_NEO4J_NAMES);
    D_TEST_EXPECT(db.has_constraint("c").value_or(false));
    D_TEST_EXPECT(!db.has_index("i").value_or(true));
    D_TEST_EXPECT(internal::are_two(db.list_constraints("Person")));
    D_TEST_EXPECT(internal::are_two(db.list_indexes()));

    const DResult<db::DBufferedResultSet> constraints =
        db.describe_constraints();
    const DResult<db::DBufferedResultSet> indexes     =
        db.describe_indexes("KNOWS",
                            entity::relationship);

    D_TEST_EXPECT( (constraints.has_value()) &&
                   (constraints->row_count() == 2) );
    D_TEST_EXPECT( (indexes.has_value()) &&
                   (indexes->row_count() == 2) );
    (void)script.sent();

    // waited for
    script.say(D_TESTS_NEO4J_DONE D_TESTS_NEO4J_DONE D_TESTS_NEO4J_DONE);
    D_TEST_EXPECT( (db.await_indexes().has_value()) &&
                   (db.await_indexes("i",
                                     std::chrono::seconds(7)).has_value()) );
    D_TEST_EXPECT(db.await_indexes("",
                                   std::chrono::seconds(INT_MAX)).has_value());

    const std::string waited = script.sent();

    D_TEST_EXPECT( (says(waited,
                         "300"))  &&
                   (says(waited,
                         "7"))    &&
                   (says(waited,
                         "2147483647")) );
    D_TEST_EXPECT(failed_as(db.await_indexes("",
                                             std::chrono::seconds(-1)),
                            DFailureKind::query,
                            D_DB_INVALID_ARGUMENT));
    D_TEST_EXPECT(script.sent().empty());

    // dropped
    script.say("SUCCESS {fields: []}\n"
               "SUCCESS {stats: {contains-updates: true, constraints-removed: "
               "1}}\n"
               D_TESTS_NEO4J_DONE);
    D_TEST_EXPECT(db.drop_constraint("c",
                                     false).has_value());
    D_TEST_EXPECT(failed_as(db.drop_constraint("c",
                                               false),
                            DFailureKind::query,
                            D_NEO4J_ERROR_SCHEMA_CONSTRAINT_NOT_FOUND));
    script.say(D_TESTS_NEO4J_DONE D_TESTS_NEO4J_DONE);
    D_TEST_EXPECT(db.drop_index("i").has_value());
    D_TEST_EXPECT(failed_as(db.drop_index("i",
                                          false),
                            DFailureKind::query,
                            D_NEO4J_ERROR_SCHEMA_INDEX_NOT_FOUND));

    return true;
}

/*
tests_neo4j_connection_options
  settings, upkeep, bookmarks and the server
  Tests the following:
  - what the transactions that follow are for, how long each may take, how many
    records at a time: read back, and sent; a limit below 0 refused
  - the server's own settings read and set, "" setting the default
  - indexes sampled, plans forgotten, a checkpoint
  - bookmarks given for the next transaction, and the server as it described
    itself
*/
bool
tests_neo4j_connection_options()
{
    DNeo4jScript             script;
    neo4j::DNeo4jConnection& db = script.connection();

    D_TEST_EXPECT(db.set_access(neo4j::DNeo4jAccess::read).has_value());
    D_TEST_EXPECT(db.set_transaction_timeout(
                      std::chrono::milliseconds(1500)).has_value());
    D_TEST_EXPECT(db.set_fetch_size(0).has_value());
    D_TEST_EXPECT(db.set_bookmarks({ "FB:a", "FB:b" }).has_value());
    D_TEST_EXPECT(
        (db.get_access() == neo4j::DNeo4jAccess::read)                     &&
        (db.get_transaction_timeout() == std::chrono::milliseconds(1500))  &&
        (db.get_fetch_size() == 0) );
    script.say(D_TESTS_NEO4J_ONE("1"));
    D_TEST_EXPECT(db.execute_query("RETURN 1 AS a").has_value());

    const std::string sent = script.sent();

    D_TEST_EXPECT( (says(sent,
                         "mode: 'r'"))         &&
                   (says(sent,
                         "tx_timeout: 1500"))  &&
                   (says(sent,
                         "PULL {n: -1}")) );
    D_TEST_EXPECT(says(sent,
                       "bookmarks: ['FB:a', 'FB:b']"));
    D_TEST_EXPECT(
        (!db.set_transaction_timeout(std::chrono::milliseconds(-1))) &&
        (!db.set_fetch_size(-1)) );
    D_TEST_EXPECT(
        db.get_transaction_timeout() == std::chrono::milliseconds(1500));
    D_TEST_EXPECT( (db.set_access(neo4j::DNeo4jAccess::write).has_value()) &&
                   (db.set_bookmarks({}).has_value()) );

    // the server's own
    script.say(D_TESTS_NEO4J_ONE("'10s'"));
    D_TEST_EXPECT(db.get_server_setting("db.lock.acquisition.timeout").value_or(
                      "") == "10s");
    (void)script.sent();
    script.say(D_TESTS_NEO4J_DONE D_TESTS_NEO4J_DONE);
    D_TEST_EXPECT( (db.set_server_setting("a.b",
                                          "1s").has_value()) &&
                   (db.set_server_setting("a.b",
                                          "").has_value()) );
    D_TEST_EXPECT(says(script.sent(),
                       "1s"));
    script.say(D_TESTS_NEO4J_DONE
               D_TESTS_NEO4J_DONE
               D_TESTS_NEO4J_DONE
               D_TESTS_NEO4J_DONE);
    D_TEST_EXPECT( (db.analyze().has_value())             &&
                   (db.analyze("i").has_value())          &&
                   (db.clear_query_caches().has_value())  &&
                   (db.checkpoint().has_value()) );

    // as it described itself
    D_TEST_EXPECT(says(db.get_server_agent(),
                       "Neo4j/"));
    D_TEST_EXPECT( (!db.get_server_version().empty())      &&
                   (db.server_version_number() > 50000ul)  &&
                   (db.server_at_least(5u,
                                       0u))                &&
                   (!db.server_at_least(9999u,
                                        0u)) );
    D_TEST_EXPECT( (db.get_bolt_version() == 508u) &&
                   (!db.get_connection_id().empty()) );
    D_TEST_EXPECT( (db.supports(D_NEO4J_FEATURE_GQL_STATUS)) &&
                   (!db.supports(D_NEO4J_FEATURE_VECTOR)) );

    return true;
}

/*
tests_neo4j_connection_texts_refused
  a NUL in a text
  Tests the following:
  - every member that takes a name or a text the layer reads to its NUL refuses
    one in it, D_DB_INVALID_ARGUMENT, and sends nothing
*/
bool
tests_neo4j_connection_texts_refused()
{
    using connection = neo4j::DNeo4jConnection;

    const std::string cut("a\0b",
                          3u);

    // refused - whether a call was refused for its text
    const auto refused = [](const auto& _result)
                         {
                             return failed_as(_result,
                                              DFailureKind::query,
                                              D_DB_INVALID_ARGUMENT);
                         };

    const std::vector<std::function<bool(connection&)>> calls =
    {
        [&](connection& _on)
        {
            return refused(_on.has_database(cut));
        },
        [&](connection& _on)
        {
            return refused(_on.create_database(cut));
        },
        [&](connection& _on)
        {
            return refused(_on.drop_database(cut));
        },
        [&](connection& _on)
        {
            return refused(_on.use_database(cut));
        },
        [&](connection& _on)
        {
            return refused(_on.has_label(cut));
        },
        [&](connection& _on)
        {
            return refused(_on.count_nodes(cut));
        },
        [&](connection& _on)
        {
            return refused(_on.delete_nodes(cut));
        },
        [&](connection& _on)
        {
            return refused(_on.has_relationship_type(cut));
        },
        [&](connection& _on)
        {
            return refused(_on.count_relationships(cut));
        },
        [&](connection& _on)
        {
            return refused(_on.delete_relationships(cut));
        },
        [&](connection& _on)
        {
            return refused(_on.has_property("a",
                                            cut));
        },
        [&](connection& _on)
        {
            return refused(_on.list_properties(cut));
        },
        [&](connection& _on)
        {
            return refused(_on.has_constraint(cut));
        },
        [&](connection& _on)
        {
            return refused(_on.create_constraint("a",
                                                 "b",
                                                 cut));
        },
        [&](connection& _on)
        {
            return refused(_on.drop_constraint(cut));
        },
        [&](connection& _on)
        {
            return refused(_on.list_constraints(cut));
        },
        [&](connection& _on)
        {
            return refused(_on.describe_constraints(cut));
        },
        [&](connection& _on)
        {
            return refused(_on.has_index(cut));
        },
        [&](connection& _on)
        {
            return refused(_on.create_index("a",
                                            "b",
                                            "c",
                                            neo4j::DNeo4jIndexKind::range,
                                            cut));
        },
        [&](connection& _on)
        {
            return refused(_on.drop_index(cut));
        },
        [&](connection& _on)
        {
            return refused(_on.await_indexes(cut));
        },
        [&](connection& _on)
        {
            return refused(_on.list_indexes(cut));
        },
        [&](connection& _on)
        {
            return refused(_on.describe_indexes(cut));
        },
        [&](connection& _on)
        {
            return refused(_on.get_server_setting(cut));
        },
        [&](connection& _on)
        {
            return refused(_on.set_server_setting("a",
                                                  cut));
        },
        [&](connection& _on)
        {
            return refused(_on.analyze(cut));
        },
        [&](connection& _on)
        {
            return refused(_on.set_bookmarks({ cut }));
        },
        [&](connection& _on)
        {
            return !_on.prepare(cut);
        },
        [&](connection& _on)
        {
            return !_on.stream_query(cut);
        }
    };
    DNeo4jScript script;

    for (std::size_t i = 0u; i < calls.size(); ++i)
    {
        if (!D_TEST_EXPECT(calls[i](script.connection())))
        {
            ::d_test_suite_note_current("call %lu",
                                        static_cast<unsigned long>(i));
        }
    }

    D_TEST_EXPECT(script.sent().empty());

    return true;
}

NS_END  // testing
NS_END  // djinterp
