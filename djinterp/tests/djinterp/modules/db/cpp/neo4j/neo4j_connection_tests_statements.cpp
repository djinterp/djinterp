/*******************************************************************************
* djinterp [db]                            neo4j_connection_tests_statements.cpp
*
* Prepared statements: their parameters found in the text, bound, and sent; and
* streams.
*
*
* requires:  C++17 <--> C++26
* path:      /tests/djinterp/modules/db/cpp/neo4j/neo4j_connection_tests_statements.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.30
*******************************************************************************/
#include "./neo4j_connection_tests.hpp"  // corresponding header
// std
#include <chrono>    // std::chrono's durations
#include <cstddef>   // std::size_t
#include <optional>  // std::nullopt
#include <string>    // std::string
#include <utility>   // std::move
#include <vector>    // std::vector
// djinterp
#include "../../../../../../inc/djinterp/modules/test/c/test_suite.h"  // D_TEST_EXPECT
#include "./neo4j_core_tests_support.hpp"  // DNeo4jScript
// re_std
#include "../../../../../../inc/re_std/cpp/cstdint/cstdint.hpp"  // re_std::uint8_t,
                                                                 // re_std::int64_t


NS_DJINTERP
NS_TESTING

using db::DFailureKind;
using db::DResult;
using db::DValue;
namespace face  = db::face;
namespace neo4j = db::neo4j;


//==============================================================================
// STATEMENTS
//==============================================================================

/*
tests_neo4j_connection_parameters_found
  parameters found in a statement's text
  Tests the following:
  - by name, each once, where they first appear; by number where the numbers are
    1 to how many there are, and by appearance where they are not
  - a quoted name, a doubled backtick in it; a space after the dollar sign; a
    letter past ASCII
  - none inside a text of either quote, past an escaped quote in it, inside a
    quoted name or a comment of either kind, before a function's or a dynamic
    label's parenthesis, or for a dollar sign alone
  - what is never closed, and a slash that begins no comment
*/
bool
tests_neo4j_connection_parameters_found()
{
    const struct
    {
        const char*              m_cypher;
        std::vector<std::string> m_names;
    } rows[] =
    {
        { "RETURN 1",                               {} },
        { "RETURN $b, $a, $b",                      { "b", "a" } },
        { "RETURN $2, $1",                          { "1", "2" } },
        { "RETURN $3, $1",                          { "3", "1" } },
        { "RETURN $1, $a",                          { "1", "a" } },
        { "RETURN $`a b`, $`a``b`, $x",             { "a b", "a`b", "x" } },
        { "RETURN $ x, $\n y",                      { "x", "y" } },
        { "RETURN $\xC3\xA9t\xC3\x80",              { "\xC3\xA9t\xC3\x80" } },
        { "RETURN '$no', \"$no\", $yes",            { "yes" } },
        { "RETURN 'it\\'s $no', \"\\\"$no\", $a",   { "a" } },
        { "MATCH (n:`$no`) RETURN $yes",            { "yes" } },
        { "// $no\nRETURN $yes // $no",             { "yes" } },
        { "/* $no */ RETURN $yes /* $no",           { "yes" } },
        { "MATCH (n:$(l)) RETURN $yes",             { "yes" } },
        { "MATCH (n:$any (l)) RETURN $yes",         { "yes" } },
        { "RETURN 4 / $two / 1",                    { "two" } },
        { "RETURN /*/ $no */ $yes",                 { "yes" } },
        { "/* a *//* $no */ RETURN $yes",           { "yes" } },
        { "RETURN $",                               {} },
        { "RETURN '$no",                            {} },
        { "RETURN $`open",                          { "open" } },
        { "",                                       {} }
    };

    for (const auto& row : rows)
    {
        const neo4j::DNeo4jStatement statement(nullptr,
                                               row.m_cypher);

        if (!D_TEST_EXPECT(statement.parameter_count() == row.m_names.size()))
        {
            ::d_test_suite_note_current("%s",
                                        row.m_cypher);
        }

        for (std::size_t i = 0u; i < row.m_names.size(); ++i)
        {
            std::size_t place = 0u;

            D_TEST_EXPECT( (statement.parameter_index(row.m_names[i],
                                                      place) == 0) &&
                           (place == i + 1u) );
        }
    }

    return true;
}

/*
tests_neo4j_connection_parameters_bound
  values bound, and sent as what they are
  Tests the following:
  - each type by its place and by its name, a value of Neo4j's own through the
    layer's statement, and a point in time as a ZONED DATETIME
  - a value outlives what it was bound from, and is replaced by the next
  - cleared: nothing is sent for them
*/
bool
tests_neo4j_connection_parameters_bound()
{
    DNeo4jScript script;
    auto         prepared = script.connection().prepare("RETURN $a, $b, $c, "
                                                        "$d, $e, $f, $g, $h");

    D_TEST_REQUIRE(prepared.has_value());

    neo4j::DNeo4jConnection::statement_type& statement = **prepared;

    D_TEST_EXPECT(statement.parameter_count().value_or(0u) == 8u);
    D_TEST_EXPECT(statement.parameter_index("h").value_or(0u) == 8u);
    D_TEST_EXPECT(statement.bind_null(1u).has_value());
    D_TEST_EXPECT(statement.bind_bool(2u,
                                      true).has_value());
    D_TEST_EXPECT(statement.bind_int(3u,
                                     -3).has_value());
    D_TEST_EXPECT(statement.bind_long(4u,
                                      4).has_value());
    D_TEST_EXPECT(statement.bind_double(5u,
                                        0.5).has_value());

    {
        std::string text("gone");

        D_TEST_EXPECT(statement.bind_string(6u,
                                            text).has_value());
        text = "XXXX";
    }

    D_TEST_EXPECT(statement.bind_binary(7u,
                                        { 0u, 255u }).has_value());
    D_TEST_EXPECT(statement.bind_value(
                      8u,
                      DValue(std::chrono::system_clock::time_point(
                                 std::chrono::seconds(60)))).has_value());
    script.say(D_TESTS_NEO4J_DONE);
    D_TEST_EXPECT(statement.execute_query().has_value());
    D_TESTS_NEO4J_TEXT(script.sent(),
                       "RUN 'RETURN $a, $b, $c, $d, $e, $f, $g, $h' {a: null, "
                       "b: true, c: -3, d: 4, e: 0.5, f: 'gone', g: #00FF, h: "
                       "I(60, 0, 0)} {}\nPULL {n: 1000}\n");

    // by name, and in place of what was there
    D_TEST_EXPECT(statement.bind_value("a",
                                       DValue(std::string("a"))).has_value());
    D_TEST_EXPECT(statement.bind_value(
                      "f",
                      DValue(std::vector<re_std::uint8_t>())).has_value());
    script.say(D_TESTS_NEO4J_DONE);
    D_TEST_EXPECT(statement.execute_query().has_value());
    D_TESTS_NEO4J_TEXT(script.sent(),
                       "RUN 'RETURN $a, $b, $c, $d, $e, $f, $g, $h' {a: 'a', "
                       "b: true, c: -3, d: 4, e: 0.5, f: #, g: #00FF, h: I(60, "
                       "0, 0)} {}\nPULL {n: 1000}\n");

    // none
    D_TEST_EXPECT(statement.clear_parameters().has_value());
    script.say(D_TESTS_NEO4J_DONE);
    D_TEST_EXPECT(statement.execute_query().has_value());
    D_TESTS_NEO4J_TEXT(script.sent(),
                       "RUN 'RETURN $a, $b, $c, $d, $e, $f, $g, $h' {} {}\n"
                       "PULL {n: 1000}\n");

    // the layer's statement takes any value of Neo4j's
    neo4j::DNeo4jStatement own(script.connection().get_native_handle(),
                               "RETURN $day, $list");

    D_TEST_EXPECT(own.bind_neo4j(1u,
                                 d_neo4j_value_date(0)) == 0);
    D_TEST_EXPECT(own.bind_neo4j(2u,
                                 face::DNeo4jValueArg::list_of({ 1, "two" })) ==
                  0);

    face::DRows rows;

    script.say(D_TESTS_NEO4J_DONE);
    D_TEST_EXPECT(own.execute_query(rows) == 0);
    D_TESTS_NEO4J_TEXT(script.sent(),
                       "RUN 'RETURN $day, $list' {day: D(0), list: [1, 'two']} "
                       "{}\nPULL {n: 1000}\n");

    return true;
}

/*
tests_neo4j_connection_parameters_refused
  what cannot be bound
  Tests the following:
  - place 0, one past the last, and a name the text does not have:
    D_DB_NOT_FOUND
  - a statement ended, and one never made, take nothing
  - a parameter left unbound: the server is not sent it, and says which it is
*/
bool
tests_neo4j_connection_parameters_refused()
{
    DNeo4jScript script;
    auto         prepared = script.connection().prepare("RETURN $a, $b");

    D_TEST_REQUIRE(prepared.has_value());

    neo4j::DNeo4jConnection::statement_type& statement = **prepared;

    D_TEST_EXPECT(failed_as(statement.bind_int(static_cast<std::size_t>(0),
                                               1),
                            DFailureKind::query,
                            D_DB_NOT_FOUND));
    D_TEST_EXPECT(failed_as(statement.bind_string(3u,
                                                  "x"),
                            DFailureKind::query,
                            D_DB_NOT_FOUND));
    D_TEST_EXPECT(failed_as(statement.bind_value("c",
                                                 DValue(1)),
                            DFailureKind::query,
                            D_DB_NOT_FOUND));
    D_TEST_EXPECT(failed_as(statement.parameter_index("c"),
                            DFailureKind::query,
                            D_DB_NOT_FOUND));
    D_TEST_EXPECT(statement.bind_value("a",
                                       DValue(1)).has_value());
    script.say("FAILURE {neo4j_code: "
               "'Neo.ClientError.Statement.ParameterMissing', message: "
               "'Expected parameter(s): b'}\nIGNORED\nSUCCESS {}\n");

    const DResult<db::DBufferedResultSet> missed = statement.execute_query();

    D_TEST_EXPECT(failed_as(missed,
                            DFailureKind::query,
                            D_NEO4J_ERROR_STATEMENT_PARAMETER_MISSING));
    D_TEST_EXPECT( (!missed) &&
                   (says(missed.error().m_message,
                         "Expected parameter(s): b")) );
    D_TEST_EXPECT(says(script.sent(),
                       "{a: 1}"));

    neo4j::DNeo4jStatement ended(script.connection().get_native_handle(),
                                 "RETURN $a");
    neo4j::DNeo4jStatement never;
    std::size_t            place = 0u;

    D_TEST_EXPECT(ended.is_prepared());
    D_TESTS_NEO4J_TEXT(ended.text(),
                       "RETURN $a");
    D_TEST_EXPECT(ended.handle() == ended.statement_connection());
    D_TEST_EXPECT(ended.parameter_index(face::DStringArg(),
                                        place) == D_DB_INVALID_ARGUMENT);
    D_TEST_EXPECT(ended.finalize() == 0);
    D_TEST_EXPECT(!ended.is_prepared());
    D_TEST_EXPECT(ended.bind_null(1u) == D_DB_INVALID_ARGUMENT);
    D_TEST_EXPECT( (never.bind_int64(1u,
                                     1) == D_DB_INVALID_ARGUMENT)  &&
                   (never.parameter_count() == 0u)                 &&
                   (!never.handle()) );

    return true;
}

/*
tests_neo4j_connection_prepared
  a statement run again
  Tests the following:
  - for its rows, twice, and for how much it changed
  - moved, it takes its text and what is bound to it
  - its connection closed: the statement is, and says so
*/
bool
tests_neo4j_connection_prepared()
{
    DNeo4jScript script;
    auto         prepared = script.connection().prepare("CREATE (n {a: $a}) "
                                                        "RETURN n.a");

    D_TEST_REQUIRE(prepared.has_value());

    neo4j::DNeo4jConnection::statement_type& statement = **prepared;

    for (re_std::int64_t i = 1; i < 3; ++i)
    {
        D_TEST_EXPECT(statement.bind_long(1u,
                                          i).has_value());
        script.say("SUCCESS {fields: ['n.a']}\nRECORD [" + std::to_string(i) +
                   "]\nSUCCESS {}\n");

        DResult<db::DBufferedResultSet> rows = statement.execute_query();

        D_TEST_REQUIRE( (rows.has_value()) &&
                        (rows->next()) );
        D_TEST_EXPECT(rows->get_long("n.a").value_or(std::nullopt) == i);
        D_TEST_EXPECT(says(script.sent(),
                           "{a: " + std::to_string(i) + "}"));
    }

    script.say("SUCCESS {fields: ['n.a']}\n"
               "RECORD [2]\n"
               "SUCCESS {stats: {contains-updates: true, nodes-created: 1, "
               "properties-set: 1}}\n");
    D_TEST_EXPECT(statement.execute_update().value_or(-1) == 1);
    (void)script.sent();

    neo4j::DNeo4jStatement first(script.connection().get_native_handle(),
                                 "RETURN $a");

    D_TEST_EXPECT(first.bind_text(1u,
                                  "kept") == 0);

    neo4j::DNeo4jStatement second(std::move(first));

    first = neo4j::DNeo4jStatement();
    first = std::move(second);

    re_std::int64_t changes = -1;

    script.say(D_TESTS_NEO4J_DONE);
    D_TEST_EXPECT( (first.execute_update(changes) == 0) &&
                   (changes == 0) );
    D_TEST_EXPECT(says(script.sent(),
                       "RUN 'RETURN $a' {a: 'kept'}"));
    D_TEST_EXPECT(!second.is_prepared());

    script.connection().disconnect();
    D_TEST_EXPECT(!statement.parameter_count());
    D_TEST_EXPECT(!statement.execute_query());
    D_TEST_EXPECT(!script.connection().prepare("RETURN 1"));

    return true;
}

/*
tests_neo4j_connection_streamed
  a stream
  Tests the following:
  - a page asked for at a time, of the layer's fetch size, in order, to its end
  - left early: the server is told to discard the rest
  - parameters cannot be bound while it is read
  - a failure part way: the moves before it kept, and the failure
*/
bool
tests_neo4j_connection_streamed()
{
    DNeo4jScript script;

    D_TEST_EXPECT(script.connection().set_fetch_size(2).has_value());
    script.say("SUCCESS {fields: ['i']}\n"
               "RECORD [1]\nRECORD [2]\nSUCCESS {has_more: true}\n");

    auto stream = script.connection().stream_query("UNWIND range(1, 3) AS i "
                                                   "RETURN i",
                                                   2u);

    D_TEST_REQUIRE(stream.has_value());
    D_TEST_EXPECT( ((*stream)->next()) &&
                   ((*stream)->get_long("i").value_or(std::nullopt) == 1) );
    D_TEST_EXPECT((*stream)->next());
    D_TESTS_NEO4J_TEXT(script.sent(),
                       "RUN 'UNWIND range(1, 3) AS i RETURN i' {} {}\n"
                       "PULL {n: 2}\n");
    script.say("RECORD [3]\nSUCCESS {}\n");
    D_TEST_EXPECT( ((*stream)->next()) &&
                   ((*stream)->get_long("i").value_or(std::nullopt) == 3) );
    D_TEST_EXPECT(!(*stream)->next());
    D_TEST_EXPECT(!(*stream)->last_failure().has_value());
    D_TESTS_NEO4J_TEXT(script.sent(),
                       "PULL {n: 2}\n");

    // left early
    script.say("SUCCESS {fields: ['i']}\n"
               "RECORD [1]\nRECORD [2]\nSUCCESS {has_more: true}\n");

    auto left = script.connection().stream_query("UNWIND range(1, 9) AS i "
                                                 "RETURN i",
                                                 2u);

    D_TEST_REQUIRE( (left.has_value()) &&
                    ((*left)->next()) );
    (void)script.sent();
    script.say("SUCCESS {}\n");
    (*left)->close();
    D_TEST_EXPECT(says(script.sent(),
                       "DISCARD"));

    // bound to while it is read
    auto prepared = script.connection().prepare("UNWIND range(1, $n) AS i "
                                                "RETURN i");

    D_TEST_REQUIRE( (prepared.has_value()) &&
                    ((*prepared)->bind_int(1u,
                                           9).has_value()) );
    script.say("SUCCESS {fields: ['i']}\n"
               "RECORD [1]\nRECORD [2]\nSUCCESS {has_more: true}\n");

    auto read = (*prepared)->execute_stream(2u);

    D_TEST_REQUIRE( (read.has_value()) &&
                    ((*read)->next()) );
    D_TEST_EXPECT(!(*prepared)->bind_int(1u,
                                         10));
    D_TEST_EXPECT(!(*prepared)->bind_value(
                       1u,
                       DValue(std::chrono::system_clock::time_point())));
    D_TEST_EXPECT((*read)->next());

    // a failure part way
    script.say("RECORD [3]\n"
               "FAILURE {neo4j_code: "
               "'Neo.ClientError.Statement.ArithmeticError', message: '/ by "
               "zero'}\nSUCCESS {}\n");
    D_TEST_EXPECT(!(*read)->next());
    D_TEST_EXPECT( ((*read)->last_failure().has_value()) &&
                   (says((*read)->last_failure()->m_message,
                         "/ by zero")) );

    return true;
}

NS_END  // testing
NS_END  // djinterp
