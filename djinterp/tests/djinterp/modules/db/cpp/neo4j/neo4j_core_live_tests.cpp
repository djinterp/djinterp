/*******************************************************************************
* djinterp [db]                                        neo4j_core_live_tests.cpp
*
* Core/db's Neo4j connection and its table over a label, against a server: what
* the scripted suites hold them to send, held to what a server does with it.
*
*
* requires:  C++17 <--> C++26
* path:      /tests/djinterp/modules/db/cpp/neo4j/neo4j_core_live_tests.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.30
*******************************************************************************/
#include "./neo4j_core_live_tests.hpp"  // corresponding header
// std
#include <chrono>    // std::chrono's durations
#include <cstddef>   // std::size_t
#include <cstdlib>   // std::free
#include <memory>    // std::make_unique
#include <optional>  // std::nullopt
#include <set>       // std::set
#include <string>    // std::string
#include <vector>    // std::vector
// djinterp
#include "../../../../../../inc/djinterp/c/dstdlib.h"  // d_getenv_dup
#include "../../../../../../inc/djinterp/modules/db/cpp/neo4j/neo4j_table.hpp"  // under test
#include "../../../../../../inc/djinterp/modules/test/c/test_suite.h"  // D_TEST_EXPECT
#include "./neo4j_core_tests_support.hpp"  // DNeo4jScript
// re_std
#include "../../../../../../inc/re_std/cpp/cstdint/cstdint.hpp"  // re_std::int64_t,
                                                                 // re_std::uint8_t,
                                                                 // re_std::int32_t


NS_DJINTERP
NS_TESTING

using db::DFailureKind;
using db::DResult;
using db::DValue;
namespace face  = db::face;
namespace neo4j = db::neo4j;


//==============================================================================
// SUPPORT
//==============================================================================

NS_INTERNAL

    // DLiveRun
    //   struct: the server, and the run's label, "" where there is no server.
    struct DLiveRun
    {
        neo4j::DNeo4jConnectConfig m_config;
        std::string                m_label;
        std::string                m_why;     // the reason there is none
    };

    /**
     * @brief The run's settings, made when they are first asked for.
     *
     * @return the one there is.
     */
    static
    DLiveRun&
    live_run()
    {
        static DLiveRun run;

        return run;
    }

    /**
     * @brief An environment variable, or a default where it is not set.
     *
     * @param[in] _name     the variable.
     * @param[in] _default  the default.
     * @return its value.
     */
    static
    std::string
    live_variable(
        const char* _name,
        const char* _default
    )
    {
        char*             value = nullptr;
        const bool        found = ( (::d_getenv_dup(_name,
                                                    &value) == 0) &&
                                    (value) );
        const std::string kept(( (found) &&
                                 (value[0] != '\0') ) ? value
                                                      : _default);

        std::free(value);

        return kept;
    }

    /**
     * @brief Text of the run's own: its label, or a name that begins with it.
     *
     * @param[in] _rest  what follows.
     * @return the text.
     */
    static
    std::string
    live_name(
        const char* _rest = ""
    )
    {
        return live_run().m_label + _rest;
    }

    /**
     * @brief The run's label, as a pattern of a node `n`.
     *
     * @return "(n:`...`)".
     */
    static
    std::string
    live_pattern()
    {
        return "(n:" + face::DNeo4j::quote_identifier(live_name()) + ")";
    }

    /**
     * @brief A whole number a query returns.
     *
     * @param[in,out] _db      the connection.
     * @param[in]     _cypher  the query.
     * @return the number; -1 where there is none.
     */
    static
    re_std::int64_t
    live_number(
        neo4j::DNeo4jConnection& _db,
        const std::string&       _cypher
    )
    {
        DResult<db::DBufferedResultSet> rows = _db.execute_query(_cypher);

        if ( (!rows) ||
             (!rows->next()) )
        {
            return -1;
        }

        return rows->get_long(static_cast<std::size_t>(0)) .value_or(
                   std::nullopt) .value_or(-1);
    }

NS_END  // internal

/*
tests_neo4j_core_live_open
  Where the server isn't reached the label stays empty, which the first test
fails for and the others are skipped for.
*/
bool
tests_neo4j_core_live_open()
{
    internal::DLiveRun&     run = internal::live_run();
    neo4j::DNeo4jConnection db;

    run.m_config = neo4j::DNeo4jConnectConfig::with_user(
                       internal::live_variable("DJINTERP_TEST_NEO4J_URI",
                                               "bolt://127.0.0.1:7687"),
                       internal::live_variable("DJINTERP_TEST_NEO4J_USER",
                                               "neo4j"),
                       internal::live_variable("DJINTERP_TEST_NEO4J_PASSWORD",
                                               ""));
    run.m_config.m_base.m_connect_timeout = std::chrono::milliseconds(5000);
    run.m_config.m_user_agent             = "djinterp-core-tests/1";
    db.set_neo4j_config(run.m_config);

    const DResult<void> connected = db.connect();

    if (!connected)
    {
        run.m_why = connected.error().m_message;

        return true;
    }

    DResult<db::DBufferedResultSet> rows = db.execute_query("RETURN "
                                                            "randomUUID()");

    if ( (rows.has_value()) &&
         (rows->next()) )
    {
        run.m_label = "Dtest-" +
                      rows->get_string(static_cast<std::size_t>(0)).value_or(
                          std::nullopt).value_or("none");
    }

    return true;
}

/*
tests_neo4j_core_live_close
  Whatever a test that failed left behind.
*/
bool
tests_neo4j_core_live_close()
{
    neo4j::DNeo4jConnection db(internal::live_run().m_config);

    if ( (!internal::live_run().m_label.empty()) &&
         (db.connect().has_value()) )
    {
        for (const char* const rest : { "", " new" })
        {
            neo4j::DNeo4jTable<> left(db,
                                      internal::live_name(rest));

            left.set_detach(true);
            (void)left.drop_table();
        }
    }

    internal::live_run().m_label.clear();

    return true;
}

// D_TESTS_NEO4J_LIVE_OPEN
//   macro: opens a test's connection to the run's server; the test is skipped
// where there is none, and fails where it is gone. It returns from the test,
// which only a macro can.
#define D_TESTS_NEO4J_LIVE_OPEN(_db)                                           \
    do                                                                         \
    {                                                                          \
        if (internal::live_run().m_label.empty())                              \
        {                                                                      \
            D_TEST_SKIP("no server to test against");                          \
        }                                                                      \
                                                                               \
        (_db).set_neo4j_config(internal::live_run().m_config);                 \
        D_TEST_REQUIRE((_db).connect().has_value());                           \
    }                                                                          \
    while (false)


//==============================================================================
// THE CONNECTION
//==============================================================================

/*
tests_neo4j_core_live_reach
  connected, and refused in the server's words
  Tests the following:
  - the server is reached, which every other test needs, and answers; its
    version, as text and as a number
  - a wrong password: a connection failure, with the server's name for it, and
    nothing open
*/
bool
tests_neo4j_core_live_reach()
{
    neo4j::DNeo4jConnection db;

    if (!D_TEST_EXPECT(!internal::live_run().m_label.empty()))
    {
        ::d_test_suite_note_current("no server: %s. DJINTERP_TEST_NEO4J_URI, "
                                    "_USER and _PASSWORD name one",
                                    internal::live_run().m_why.c_str());

        return false;
    }

    D_TESTS_NEO4J_LIVE_OPEN(db);
    ::d_test_suite_note_current("%s",
                                db.get_server_agent().c_str());
    D_TEST_EXPECT( (db.ping()) &&
                   (db.server_at_least(5u,
                                       0u)) );
    D_TEST_EXPECT(says(db.get_server_agent(),
                       db.get_server_version()));
    D_TEST_EXPECT(!db.get_current_database().value_or("").empty());

    neo4j::DNeo4jConnectConfig wrong = internal::live_run().m_config;

    wrong.m_base.m_password = "not the password";

    neo4j::DNeo4jConnection other(wrong);
    const DResult<void>     refused = other.connect();

    D_TEST_EXPECT( (!refused)                                            &&
                   (refused.error().m_kind == DFailureKind::connection)  &&
                   (says(refused.error().m_message,
                         "Neo.ClientError.Security.")) );
    D_TEST_EXPECT(!other.is_connected());

    return true;
}

/*
tests_neo4j_core_live_values
  core/db's values there and back
  Tests the following:
  - each type of a DValue given by name; the server's own name for the type of
    each; and read back, as a row's and as a table's
  - a text with a NUL in it, a point in time before 1970, an empty text and no
    bytes
*/
bool
tests_neo4j_core_live_values()
{
    using clock_type = std::chrono::system_clock;

    const DValue at(clock_type::time_point(std::chrono::milliseconds(-1500)));
    const db::DParameterMap given =
        { { "bool", true },
          { "bytes", std::vector<re_std::uint8_t>{ 0u, 255u } },
          { "empty", std::string() },
          { "half", 0.5 },
          { "none", std::vector<re_std::uint8_t>() },
          { "small", static_cast<re_std::int32_t>(-7) },
          { "text",
            std::string("a\0b",
                        3u) },
          { "at", at } };
    neo4j::DNeo4jConnection db;

    D_TESTS_NEO4J_LIVE_OPEN(db);

    DResult<db::DBufferedResultSet> types = db.execute_query(
        "RETURN $bool IS :: BOOLEAN, $small IS :: INTEGER, $half IS :: FLOAT, "
        "$text IS :: STRING, $at IS :: ZONED DATETIME, size($text), $empty = "
        "'', $at = datetime('1969-12-31T23:59:58.5Z')",
        given);

    D_TEST_REQUIRE( (types.has_value()) &&
                    (types->next()) );

    for (std::size_t i = 0u; i < types->column_count(); ++i)
    {
        D_TEST_EXPECT(types->get_long(i).value_or(std::nullopt).value_or(-1) ==
                      ((i == 5u) ? 3 : 1));
    }

    const DResult<re_std::int64_t> made = db.execute_update(
        "CREATE " + internal::live_pattern() +
        " SET n.bool = $bool, n.bytes = $bytes, n.empty = $empty, n.half = "
        "$half, n.none = $none, n.small = $small, n.text = $text, n.at = $at",
        given);

    D_TEST_EXPECT(made.value_or(-1) == 1);

    neo4j::DNeo4jTable<> table(db,
                               internal::live_name());

    D_TEST_REQUIRE( (table.refresh().has_value())  &&
                    (table.rows() == 1u)           &&
                    (table.cols() == given.size()) );

    for (const auto& value : given)
    {
        const DValue expected =
            (value.first == "small") ? DValue(static_cast<re_std::int64_t>(-7))
                                     : value.second;

        if (!D_TEST_EXPECT(table.cell_by_name(0u,
                                              value.first) == expected))
        {
            ::d_test_suite_note_current("%s",
                                        value.first.c_str());
        }
    }

    D_TEST_EXPECT(db.delete_nodes(internal::live_name()).value_or(-1) == 1);

    return true;
}

/*
tests_neo4j_core_live_statements
  statements prepared, and streams
  Tests the following:
  - one run twice, its parameters by name and by place, for its rows and for its
    changes; one that lacks a parameter, which the server names, and the
    connection as good as before
  - a stream of more rows than a page, in order; one left early, and the
    connection used again
*/
bool
tests_neo4j_core_live_statements()
{
    neo4j::DNeo4jConnection db;

    D_TESTS_NEO4J_LIVE_OPEN(db);

    auto prepared = db.prepare("UNWIND range(1, $count) AS i CREATE " +
                               internal::live_pattern() +
                               " SET n.i = i * $`by what`");

    D_TEST_REQUIRE(prepared.has_value());
    D_TEST_EXPECT( ((*prepared)->bind_int("count",
                                          3).has_value()) &&
                   ((*prepared)->bind_int(2u,
                                          10).has_value()) );
    D_TEST_EXPECT((*prepared)->execute_update().value_or(-1) == 3);
    D_TEST_EXPECT( ((*prepared)->bind_int(1u,
                                          2).has_value()) &&
                   ((*prepared)->execute_update().value_or(-1) == 2) );
    D_TEST_EXPECT(internal::live_number(db,
                                        "MATCH " + internal::live_pattern() +
                                        " RETURN sum(n.i)") == 90);
    D_TEST_EXPECT((*prepared)->clear_parameters().has_value());

    const DResult<re_std::int64_t> missed = (*prepared)->execute_update();

    D_TEST_EXPECT( (!missed)                                    &&
                   (missed.error().m_code ==
                    D_NEO4J_ERROR_STATEMENT_PARAMETER_MISSING)  &&
                   (says(missed.error().m_message,
                         "by what")) );
    D_TEST_EXPECT(db.delete_nodes(internal::live_name()).value_or(-1) == 5);

    auto            stream = db.stream_query("UNWIND range(1, 2500) AS i "
                                             "RETURN i",
                                             400u);
    re_std::int64_t next   = 1;

    D_TEST_REQUIRE(stream.has_value());

    while ( ((*stream)->next()) &&
            ((*stream)->get_long("i").value_or(std::nullopt) == next) )
    {
        ++next;
    }

    D_TEST_EXPECT( (next == 2501) &&
                   (!(*stream)->last_failure().has_value()) );

    auto left = db.stream_query("UNWIND range(1, 100000) AS i RETURN i",
                                10u);

    D_TEST_REQUIRE( (left.has_value()) &&
                    ((*left)->next()) );
    (*left)->close();
    D_TEST_EXPECT(internal::live_number(db,
                                        "RETURN 7") == 7);

    return true;
}

/*
tests_neo4j_core_live_transactions
  transactions
  Tests the following:
  - undone as core/db's guard goes; kept once committed
  - another connection that waits for the bookmark reads what was committed
  - for reading alone, a write is refused, and the transaction over but for its
    rollback
*/
bool
tests_neo4j_core_live_transactions()
{
    const std::string       make = "CREATE " + internal::live_pattern();
    neo4j::DNeo4jConnection db;
    neo4j::DNeo4jConnection other;

    D_TESTS_NEO4J_LIVE_OPEN(db);
    D_TESTS_NEO4J_LIVE_OPEN(other);

    {
        const db::DTransaction<neo4j::DNeo4jConnection> guard(db);

        D_TEST_EXPECT( (guard.result().has_value()) &&
                       (db.execute(make).has_value()) );
        D_TEST_EXPECT( (db.count_nodes(internal::live_name()).value_or(-1) ==
                        1) &&
                       (other.count_nodes(internal::live_name()).value_or(-1) ==
                        0) );
    }

    D_TEST_EXPECT( (!db.in_transaction()) &&
                   (db.count_nodes(internal::live_name()).value_or(-1) == 0) );
    D_TEST_EXPECT( (db.begin_transaction().has_value())  &&
                   (db.execute(make).has_value())        &&
                   (db.commit().has_value()) );
    D_TEST_EXPECT( (!db.get_bookmark().empty()) &&
                   (other.set_bookmarks({ db.get_bookmark() }).has_value()) );
    D_TEST_EXPECT(other.count_nodes(internal::live_name()).value_or(-1) == 1);

    // reading alone
    D_TEST_EXPECT(db.begin_transaction(neo4j::DNeo4jAccess::read,
                                       std::chrono::seconds(30)).has_value());
    D_TEST_EXPECT( (!db.execute(make)) &&
                   (db.in_failed_transaction()) );
    (void)db.rollback();
    D_TEST_EXPECT( (!db.in_transaction()) &&
                   (db.delete_nodes(internal::live_name()).value_or(-1) == 1) );

    return true;
}

/*
tests_neo4j_core_live_catalog
  what the database holds
  Tests the following:
  - a label there while a node has it, its properties, and how many nodes
  - a constraint: made, made again with IF NOT EXISTS, listed, held to, dropped,
    and refused in the server's words when it is not there
  - an index: made, waited for, listed, described, dropped
*/
bool
tests_neo4j_core_live_catalog()
{
    const std::string       label      = internal::live_name();
    const std::string       constraint = internal::live_name(" c");
    const std::string       index      = internal::live_name(" i");
    neo4j::DNeo4jConnection db;

    D_TESTS_NEO4J_LIVE_OPEN(db);
    D_TEST_EXPECT(!db.has_label(label).value_or(true));
    D_TEST_EXPECT(db.create_constraint(constraint,
                                       label,
                                       "n.id IS UNIQUE").has_value());
    D_TEST_EXPECT( (db.create_constraint(constraint,
                                         label,
                                         "n.id IS UNIQUE").has_value()) &&
                   (!db.create_constraint(constraint,
                                          label,
                                          "n.id IS UNIQUE",
                                          false)) );
    D_TEST_EXPECT(
        (db.has_constraint(constraint).value_or(false)) &&
        (db.list_constraints(label).value_or(std::vector<std::string>()) ==
         std::vector<std::string>{ constraint }) );
    D_TEST_EXPECT(db.create_index(index,
                                  label,
                                  "n.name").has_value());
    D_TEST_EXPECT( (db.await_indexes(index,
                                     std::chrono::seconds(60)).has_value()) &&
                   (db.has_index(index).value_or(false)) );

    const DResult<db::DBufferedResultSet> described =
        db.describe_indexes(label);

    // the constraint's own index, and this one
    D_TEST_EXPECT( (described.has_value()) &&
                   (described->row_count() == 2) );
    D_TEST_EXPECT(
        db.execute_update("CREATE " + internal::live_pattern() +
                          " SET n.id = 1, n.name = 'x'").value_or(-1) == 1);

    const DResult<re_std::int64_t> twice = db.execute_update(
        "CREATE " + internal::live_pattern() + " SET n.id = 1");

    D_TEST_EXPECT( (!twice) &&
                   (twice.error().m_code ==
                    D_NEO4J_ERROR_SCHEMA_CONSTRAINT_VALIDATION_FAILED) );
    D_TEST_EXPECT( (db.has_label(label).value_or(false))      &&
                   (db.has_property(label,
                                    "name").value_or(false))  &&
                   (!db.has_property(label,
                                     "no").value_or(true)) );
    D_TEST_EXPECT(
        (db.list_properties(label).value_or(std::vector<std::string>()) ==
         std::vector<std::string>{ "id", "name" }) &&
        (db.count_nodes(label).value_or(-1) == 1) );
    D_TEST_EXPECT( (db.drop_constraint(constraint,
                                       false).has_value()) &&
                   (db.drop_index(index,
                                  false).has_value()) );
    D_TEST_EXPECT( (!db.drop_constraint(constraint,
                                        false)) &&
                   (!db.drop_index(index,
                                   false)) );
    D_TEST_EXPECT( (db.drop_constraint(constraint).has_value()) &&
                   (db.drop_index(index).has_value()) );
    D_TEST_EXPECT(db.delete_nodes(label).value_or(-1) == 1);

    return true;
}

/*
tests_neo4j_core_live_pool
  core/db's pool
  Tests the following:
  - connections made by a factory, connected and lent, checked by a statement of
    Cypher's; one given back is lent again; none past the most there may be
*/
bool
tests_neo4j_core_live_pool()
{
    neo4j::DNeo4jConnection probe;
    db::DPoolConfig         config;

    D_TESTS_NEO4J_LIVE_OPEN(probe);
    config.m_min_connections     = 1u;
    config.m_max_connections     = 2u;
    config.m_validate_on_acquire = true;
    config.m_validation_query    = "RETURN 1";

    // made - one connection, for the pool to connect
    const auto made = []()
                      {
                          return std::make_unique<neo4j::DNeo4jConnection>(
                                     internal::live_run().m_config);
                      };

    db::DConnectionPool<neo4j::DNeo4jConnection> pool(made,
                                                      config);

    D_TEST_REQUIRE(pool.result().has_value());

    struct ::dj_neo4j* lent = nullptr;

    {
        auto first  = pool.acquire();
        auto second = pool.acquire();

        D_TEST_REQUIRE( (first.has_value()) &&
                        (second.has_value()) );
        D_TEST_EXPECT(internal::live_number(**first,
                                            "RETURN 1") == 1);
        D_TEST_EXPECT(internal::live_number(**second,
                                            "RETURN 2") == 2);
        D_TEST_EXPECT(!pool.acquire());
        lent = (*second)->get_native_handle();
        first->release();
        second->release();
    }

    auto again = pool.acquire();

    D_TEST_REQUIRE(again.has_value());
    D_TEST_EXPECT((*again)->get_native_handle() == lent);

    return true;
}


//==============================================================================
// THE TABLE
//==============================================================================

/*
tests_neo4j_core_live_table
  a label's nodes as a table
  Tests the following:
  - rows created, with the ids the server gave; read back in an order, a page of
    them, and those a predicate with a parameter selects
  - a cell changed, one made null, a column taken out, a row removed: another
    connection reads just that
  - a property of a type a DValue has not, a date, a point, a list, a duration,
    a time with a zone, is as it was after a commit that changed another
*/
bool
tests_neo4j_core_live_table()
{
    neo4j::DNeo4jConnection db;
    neo4j::DNeo4jConnection other;

    D_TESTS_NEO4J_LIVE_OPEN(db);
    D_TESTS_NEO4J_LIVE_OPEN(other);

    neo4j::DNeo4jTable<> table(db,
                               internal::live_name());

    (void)table.insert_row_by_name({ { "name", std::string("Ada") },
                                     { "born", 1815 },
                                     { "note", std::string("x") } });
    (void)table.insert_row_by_name(
        { { "name", std::string("Alan") }, { "born", 1912 }, { "ok", true } });
    (void)table.insert_row_by_name({ { "name", std::string("Grace") },
                                     { "born", 1906 } });
    D_TEST_EXPECT( (!table.exists().value_or(true))  &&
                   (table.commit().has_value())      &&
                   (table.exists().value_or(false)) );
    D_TEST_EXPECT( (!table.id(0u).empty())         &&
                   (table.id(0u) != table.id(1u))  &&
                   (table.row_count_remote().value_or(-1) == 3) );
    D_TEST_EXPECT(
        other.execute("MATCH " + internal::live_pattern() +
                      " WHERE n.name = 'Ada' SET n.day = date('1815-12-10'), "
                      "n.place = point({x: 1, y: 2}), n.list = [1.5, 2.5], "
                      "n.life = duration('P36Y'), n.zoned = "
                      "datetime('2026-12-25T10:00:00[Europe/Paris]'), n.nan = "
                      "toFloat('NaN')").has_value());

    // a page, and a predicate
    table.set_order("n.born DESC // the latest first");
    table.set_limit(2u);
    D_TEST_EXPECT( (table.refresh().has_value())  &&
                   (table.rows() == 2u)           &&
                   (is_held(table.cell_by_name(0u,
                                               "name"),
                            std::string("Alan"))) );
    table.set_offset(2u);
    D_TEST_EXPECT( (table.refresh().has_value())  &&
                   (table.rows() == 1u)           &&
                   (is_held(table.cell_by_name(0u,
                                               "name"),
                            std::string("Ada"))) );
    table.set_limit(std::nullopt);
    table.set_offset(std::nullopt);
    table.set_where("n.born < $year // by then",
                    { { "year", 1900 } });
    D_TEST_EXPECT( (table.row_count_remote().value_or(-1) == 1)  &&
                   (table.refresh().has_value())                 &&
                   (table.rows() == 1u) );
    D_TEST_EXPECT( (is_held(table.cell_by_name(0u,
                                               "day"),
                            std::string("1815-12-10"))) &&
                   (is_held(table.cell_by_name(0u,
                                               "list"),
                            std::string("[1.5,2.5]"))) );

    // changed, and the rest as it was
    table.update_cell(0u,
                      "name",
                      DValue(std::string("Ada L.")));
    table.update_cell(0u,
                      "born",
                      DValue());
    table.remove_column("note");
    D_TEST_EXPECT(table.commit().has_value());
    D_TEST_EXPECT(internal::live_number(
                      other,
                      "MATCH " + internal::live_pattern() +
                      " WHERE n.name = 'Ada L.' AND n.born IS NULL AND n.note "
                      "IS NULL AND n.day = date('1815-12-10') AND n.place = "
                      "point({x: 1, y: 2}) AND n.list = [1.5, 2.5] AND n.life "
                      "= duration('P36Y') AND toString(n.zoned) CONTAINS "
                      "'Europe/Paris' AND isNaN(n.nan) RETURN count(n)") ==
                  1);

    // removed
    table.set_where("");
    table.set_order("n.name");
    D_TEST_EXPECT( (table.refresh().has_value()) &&
                   (table.rows() == 3u) );
    table.remove_row(0u);
    table.update_cell(0u,
                      "born",
                      DValue(1913));
    (void)table.insert_row_by_name({ { "name", std::string("Bea") } });
    D_TEST_EXPECT( (table.commit().has_value()) &&
                   (table.commit().has_value()) );
    D_TEST_EXPECT(internal::live_number(other,
                                        "MATCH " + internal::live_pattern() +
                                        " WHERE [n.name, coalesce(n.born, 0)] "
                                        "IN [['Alan', 1913], ['Grace', 1906], "
                                        "['Bea', 0]] RETURN count(n)") ==
                  3);
    D_TEST_EXPECT( (table.row_count_remote().value_or(-1) == 3)  &&
                   (table.truncate_table().has_value())          &&
                   (table.row_count_remote().value_or(-1) == 0) );

    return true;
}

/*
tests_neo4j_core_live_table_types
  a property of each type Neo4j stores
  Tests the following:
  - beside each, a cell is changed and committed: the server finds the node by
    the property as the layer read it, and leaves it as it was; then the node is
    deleted, found by it once more
  - a type that the server does not have yet, a vector or a UUID, is passed over
*/
bool
tests_neo4j_core_live_table_types()
{
    const char* const values[] =
        { "true", "9223372036854775807", "0.1", "1e-320", "-0.0", "1.0 / 0.0",
          "toFloat('NaN')", "''", "'\\u00e9 \\' \\n'", "date('2026-01-02')",
          "time('10:00:00.123456789+01:00')", "localtime('10:00')",
          "localdatetime('2026-12-25T10:00')",
          "datetime('2026-10-25T02:30:00.5+02:00')",
          "datetime('2026-10-25T02:30:00[Europe/Paris]')",
          "duration({months: 1, days: 2, seconds: 3, nanoseconds: 4})",
          "point({x: 1.5, y: -2})",
          "point({latitude: 1, longitude: 2, height: 3})", "[]", "[1, 2, 3]",
          "['a', '']", "[1.0, toFloat('NaN')]", "[date('2026-01-02')]",
          "[datetime('2026-10-25T02:30:00[Europe/Paris]')]",
          "[point({x: 1, y: 2})]", "vector([1, 2], 2, FLOAT32)",
          "uuid('123e4567-e89b-12d3-a456-426614174000')" };
    neo4j::DNeo4jConnection db;

    D_TESTS_NEO4J_LIVE_OPEN(db);

    neo4j::DNeo4jTable<> table(db,
                               internal::live_name());

    for (const std::string value : values)
    {
        const bool           newer = ( (says(value,
                                             "vector(")) ||
                                       (says(value,
                                             "uuid(")) );
        const DResult<void>  made  = db.execute("CREATE " +
                                                internal::live_pattern() +
                                                " SET n.k = 1, n.x = " + value);

        // a server older than the type
        if ( (!made) &&
             (newer) )
        {
            continue;
        }

        D_TEST_REQUIRE( (made.has_value())             &&
                        (table.refresh().has_value())  &&
                        (table.rows() == 1u) );

        const std::string read = db::value_to_string(table.cell_by_name(0u,
                                                                        "x"));

        table.update_cell(0u,
                          "k",
                          DValue(2));

        const bool kept = ( (table.commit().has_value())                &&
                            (table.refresh().has_value())               &&
                            (is_held(table.cell_by_name(0u,
                                                        "k"),
                                     static_cast<re_std::int64_t>(2)))  &&
                            (db::value_to_string(table.cell_by_name(0u,
                                                                    "x")) ==
                             read) );

        table.clear();

        if (!D_TEST_EXPECT( (kept)                        &&
                            (table.commit().has_value())  &&
                            (table.row_count_remote().value_or(-1) == 0) ))
        {
            ::d_test_suite_note_current("%s",
                                        value.c_str());
        }
    }

    return true;
}

/*
tests_neo4j_core_live_table_conflict
  another session's change
  Tests the following:
  - a node changed since it was read, and one deleted: D_DB_NOT_FOUND, and
    nothing of the commit written, a row's own change and a new row among it
  - read again, the commit goes through
*/
bool
tests_neo4j_core_live_table_conflict()
{
    const std::string       match = "MATCH " + internal::live_pattern();
    neo4j::DNeo4jConnection db;
    neo4j::DNeo4jConnection other;

    D_TESTS_NEO4J_LIVE_OPEN(db);
    D_TESTS_NEO4J_LIVE_OPEN(other);

    neo4j::DNeo4jTable<> table(db,
                               internal::live_name());

    (void)table.insert_row_by_name({ { "k", 1 }, { "v", 1 } });
    (void)table.insert_row_by_name({ { "k", 2 }, { "v", 2 } });
    D_TEST_REQUIRE(table.commit().has_value());

    // changed: a property the program did not touch
    D_TEST_EXPECT(other.execute(match +
                                " WHERE n.k = 1 SET n.v = 10").has_value());
    table.update_cell(0u,
                      "k",
                      DValue(5));
    table.update_cell(1u,
                      "k",
                      DValue(6));
    (void)table.insert_row_by_name({ { "k", 7 } });
    D_TEST_EXPECT(failed_as(table.commit(),
                            DFailureKind::query,
                            D_DB_NOT_FOUND));
    D_TEST_EXPECT( (table.is_dirty())    &&
                   (table.rows() == 3u)  &&
                   (!db.in_transaction()) );
    D_TEST_EXPECT(internal::live_number(other,
                                        match + " RETURN sum(n.k)") == 3);

    // read again
    table.set_order("n.k");
    D_TEST_EXPECT( (table.refresh().has_value()) &&
                   (is_held(table.cell_by_name(0u,
                                               "v"),
                            static_cast<re_std::int64_t>(10))) );
    table.update_cell(0u,
                      "k",
                      DValue(5));
    D_TEST_EXPECT( (table.commit().has_value()) &&
                   (internal::live_number(other,
                                          match + " RETURN sum(n.k)") == 7) );

    // deleted by another, and here
    D_TEST_EXPECT(other.execute(match + " WHERE n.k = 5 DELETE n").has_value());
    table.clear();
    D_TEST_EXPECT(failed_as(table.commit(),
                            DFailureKind::query,
                            D_DB_NOT_FOUND));
    D_TEST_EXPECT(other.count_nodes(internal::live_name()).value_or(-1) == 1);
    D_TEST_EXPECT(table.refresh().has_value());
    table.clear();
    D_TEST_EXPECT( (table.commit().has_value()) &&
                   (other.count_nodes(internal::live_name()).value_or(-1) ==
                    0) );

    return true;
}

/*
tests_neo4j_core_live_table_relationships
  a node that has relationships
  Tests the following:
  - deleted: refused in the server's words, and nothing deleted
  - with set_detach(true) its relationships go with it
*/
bool
tests_neo4j_core_live_table_relationships()
{
    neo4j::DNeo4jConnection db;

    D_TESTS_NEO4J_LIVE_OPEN(db);
    D_TEST_REQUIRE(db.execute("CREATE " + internal::live_pattern() +
                              "-[:KNOWS]->(m:" +
                              face::DNeo4j::quote_identifier(
                                  internal::live_name()) + ")").has_value());

    neo4j::DNeo4jTable<> table(db,
                               internal::live_name());

    D_TEST_REQUIRE( (table.refresh().has_value()) &&
                    (table.rows() == 2u) );
    table.remove_row(1u);

    const DResult<void> refused = table.commit();

    D_TEST_EXPECT( (!refused) &&
                   (refused.error().m_code ==
                    D_NEO4J_ERROR_SCHEMA_CONSTRAINT_VALIDATION_FAILED) );
    D_TEST_EXPECT( (table.row_count_remote().value_or(-1) == 2) &&
                   (!table.truncate_table()) );
    table.set_detach(true);
    D_TEST_EXPECT( (table.commit().has_value()) &&
                   (table.row_count_remote().value_or(-1) == 1) );
    D_TEST_EXPECT( (table.truncate_table().has_value()) &&
                   (table.row_count_remote().value_or(-1) == 0) );

    return true;
}

/*
tests_neo4j_core_live_table_unit
  one unit
  Tests the following:
  - a delete, a change and two new rows, the second against a constraint: the
    server's refusal, and none of them done
  - in the program's own transaction: that has failed, and is rolled back whole
*/
bool
tests_neo4j_core_live_table_unit()
{
    neo4j::DNeo4jConnection db;

    D_TESTS_NEO4J_LIVE_OPEN(db);
    D_TEST_REQUIRE(db.create_constraint(internal::live_name(" u"),
                                        internal::live_name(),
                                        "n.id IS UNIQUE").has_value());

    neo4j::DNeo4jTable<> table(db,
                               internal::live_name());

    (void)table.insert_row_by_name({ { "id", 1 } });
    (void)table.insert_row_by_name({ { "id", 2 } });
    D_TEST_REQUIRE(table.commit().has_value());
    table.remove_row(0u);
    table.update_cell(0u,
                      "id",
                      DValue(3));
    (void)table.insert_row_by_name({ { "id", 4 } });
    (void)table.insert_row_by_name({ { "id", 4 } });

    const std::string   sum     = "MATCH " + internal::live_pattern() +
                                  " RETURN sum(n.id)";
    const DResult<void> refused = table.commit();

    D_TEST_EXPECT( (!refused) &&
                   (refused.error().m_code ==
                    D_NEO4J_ERROR_SCHEMA_CONSTRAINT_VALIDATION_FAILED) );
    D_TEST_EXPECT( (!db.in_transaction()) &&
                   (internal::live_number(db,
                                          sum) == 3) );

    // the program's own
    D_TEST_EXPECT( (db.begin_transaction().has_value()) &&
                   (db.execute("CREATE " + internal::live_pattern() +
                               " SET n.id = 100").has_value()) );
    D_TEST_EXPECT( (!table.commit()) &&
                   (db.in_failed_transaction()) );
    (void)db.rollback();
    D_TEST_EXPECT(internal::live_number(db,
                                        sum) == 3);

    // without the row in the way
    table.remove_row(2u);
    D_TEST_EXPECT( (table.commit().has_value()) &&
                   (internal::live_number(db,
                                          sum) == 7) );
    D_TEST_EXPECT(
        (table.drop_table().has_value()) &&
        (!db.has_constraint(internal::live_name(" u")).value_or(true)) );

    return true;
}

/*
tests_neo4j_core_live_table_label
  a label of a few thousand nodes
  Tests the following:
  - created by one commit, more than a statement takes; read, each with an id of
    its own; every one changed, and every one deleted, by a commit
  - the label renamed, and dropped with its index
*/
bool
tests_neo4j_core_live_table_label()
{
    const re_std::int64_t   count = 2500;
    neo4j::DNeo4jConnection db;

    D_TESTS_NEO4J_LIVE_OPEN(db);

    neo4j::DNeo4jTable<> table(db,
                               internal::live_name());

    for (re_std::int64_t i = 0; i < count; ++i)
    {
        (void)table.insert_row_by_name({ { "i", i } });
    }

    D_TEST_REQUIRE( (table.commit().has_value()) &&
                    (table.row_count_remote().value_or(-1) == count) );

    std::set<std::string> ids;

    for (std::size_t i = 0u; i < table.rows(); ++i)
    {
        ids.insert(table.id(i));
        table.update_cell(i,
                          "i",
                          DValue(static_cast<re_std::int64_t>(1)));
    }

    D_TEST_EXPECT(ids.size() == table.rows());
    D_TEST_EXPECT( (table.commit().has_value()) &&
                   (internal::live_number(db,
                                          "MATCH " + internal::live_pattern() +
                                          " RETURN sum(n.i)") == count) );
    D_TEST_EXPECT(db.create_index(internal::live_name(" i"),
                                  internal::live_name(" new"),
                                  "n.i").has_value());
    D_TEST_EXPECT( (
                       table.rename_table(
                           internal::live_name(" new")).has_value())  &&
                   (table.row_count_remote().value_or(-1) == count)   &&
                   (!db.has_label(internal::live_name()).value_or(true)) );
    D_TEST_EXPECT( (table.refresh().has_value()) &&
                   (table.rows() == static_cast<std::size_t>(count)) );
    table.clear();
    D_TEST_EXPECT( (table.commit().has_value()) &&
                   (table.row_count_remote().value_or(-1) == 0) );
    D_TEST_EXPECT( (table.drop_table().has_value()) &&
                   (!db.has_index(internal::live_name(" i")).value_or(true)) );

    return true;
}

NS_END  // testing
NS_END  // djinterp
