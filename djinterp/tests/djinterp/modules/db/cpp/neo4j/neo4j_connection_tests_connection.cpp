/*******************************************************************************
* djinterp [db]                            neo4j_connection_tests_connection.cpp
*
* Connecting, with TLS and over a connection of the program's; running a
* statement, what it changed, what a failure says, and transactions.
*
*
* requires:  C++17 <--> C++26
* path:      /tests/djinterp/modules/db/cpp/neo4j/neo4j_connection_tests_connection.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.30
*******************************************************************************/
#include "./neo4j_connection_tests.hpp"  // corresponding header
// std
#include <chrono>       // std::chrono's durations
#include <cstddef>      // std::size_t
#include <functional>   // std::function
#include <optional>     // std::nullopt
#include <string>       // std::string
#include <type_traits>  // std::is_same
#include <utility>      // std::move
// djinterp
#include "../../../../../../inc/djinterp/modules/net/c/tls/tls_openssl.h"  // d_tls_engine_openssl
#include "../../../../../../inc/djinterp/modules/test/c/test_suite.h"  // D_TEST_EXPECT
#include "./neo4j_core_tests_support.hpp"  // DNeo4jScript
// re_std
#include "../../../../../../inc/re_std/cpp/cstdint/cstdint.hpp"  // re_std::int64_t


NS_DJINTERP
NS_TESTING

using db::DFailureKind;
using db::DResult;
using db::DValue;
namespace face  = db::face;
namespace neo4j = db::neo4j;


//==============================================================================
// CONNECTING
//==============================================================================

/*
tests_neo4j_connection_settings
  the configuration, as it is sent
  Tests the following:
  - who signs in and how, whom to act as, the program's name, and which notices
    the server is to send
  - the database, reading alone, and a bookmark, with a statement; and how many
    records are asked for at a time, 0 being all of them
  - what the connection says of its configuration then
*/
bool
tests_neo4j_connection_settings()
{
    neo4j::DNeo4jConnectConfig config;

    config.m_base.m_username   = "ada";
    config.m_base.m_password   = "secret";
    config.m_base.m_database   = "movies";
    config.m_user_agent        = "tests/1";
    config.m_auth_scheme       = "basic";
    config.m_auth_realm        = "native";
    config.m_impersonated_user = "alan";
    config.m_notifications     = "OFF";
    config.m_fetch_size        = 5;
    config.m_access            = neo4j::DNeo4jAccess::read;
    config.m_bookmarks         = { "FB:one" };

    DNeo4jScript             script(config);
    neo4j::DNeo4jConnection& db = script.connection();

    D_TEST_EXPECT(says(script.hello(),
                       "user_agent: 'tests/1'"));
    D_TEST_EXPECT(says(script.hello(),
                       "notifications_minimum_severity: 'OFF'"));
    D_TEST_EXPECT(says(script.hello(),
                       "scheme: 'basic'"));
    D_TEST_EXPECT(says(script.hello(),
                       "realm: 'native'"));
    D_TEST_EXPECT(says(script.hello(),
                       "principal: 'ada'"));
    D_TEST_EXPECT(says(script.hello(),
                       "credentials: 'secret'"));
    script.say(D_TESTS_NEO4J_ONE("1"));
    D_TEST_EXPECT(db.execute_query("RETURN 1 AS a").has_value());

    const std::string sent = script.sent();

    D_TEST_EXPECT( (says(sent,
                         "db: 'movies'"))  &&
                   (says(sent,
                         "mode: 'r'"))     &&
                   (says(sent,
                         "imp_user: 'alan'")) );
    D_TEST_EXPECT( (says(sent,
                         "bookmarks: ['FB:one']")) &&
                   (says(sent,
                         "PULL {n: 5}")) );
    D_TEST_EXPECT( (db.get_access() == neo4j::DNeo4jAccess::read) &&
                   (db.get_fetch_size() == 5) );
    D_TESTS_NEO4J_TEXT(db.get_neo4j_config().m_impersonated_user,
                       "alan");
    D_TESTS_NEO4J_TEXT(db.get_neo4j_config().m_base.m_database,
                       "movies");

    // every record at once
    config.m_fetch_size = 0;

    DNeo4jScript whole(config);

    whole.say(D_TESTS_NEO4J_ONE("1"));
    D_TEST_EXPECT(
        whole.connection().execute_query("RETURN 1 AS a").has_value());
    D_TEST_EXPECT(says(whole.sent(),
                       "PULL {n: -1}"));

    db.set_neo4j_config(neo4j::DNeo4jConnectConfig::with_user("bolt://h:1",
                                                              "u",
                                                              "p"));
    D_TESTS_NEO4J_TEXT(db.get_neo4j_config().m_connection_uri,
                       "bolt://h:1");
    D_TESTS_NEO4J_TEXT(db.get_config().m_username,
                       "u");

    return true;
}

/*
tests_neo4j_connection_settings_refused
  configurations no connection can be made of
  Tests the following:
  - a NUL in the address, the host, the name, the password, the database, the
    program's name or a bookmark; an option by name; a fetch size below 0; an
    address that is no Neo4j one, in the layer's words: each for what it is,
    before anything is reached
  - a server's refusal, in the server's: a connection failure, and nothing open
*/
bool
tests_neo4j_connection_settings_refused()
{
    using config_type = neo4j::DNeo4jConnectConfig;

    const std::string cut("a\0b",
                          3u);

    const struct
    {
        const char*                       m_words;
        int                               m_code;
        std::function<void(config_type&)> m_spoil;
    } rows[] =
    {
        { "a NUL", D_DB_INVALID_ARGUMENT,
          [&](config_type& _to)
          {
              _to.m_connection_uri = "bolt://" + cut;
          } },
        { "a NUL", D_DB_INVALID_ARGUMENT,
          [&](config_type& _to)
          {
              _to.m_base.m_host = cut;
          } },
        { "a NUL", D_DB_INVALID_ARGUMENT,
          [&](config_type& _to)
          {
              _to.m_base.m_username = cut;
          } },
        { "a NUL", D_DB_INVALID_ARGUMENT,
          [&](config_type& _to)
          {
              _to.m_base.m_password = cut;
          } },
        { "a NUL", D_DB_INVALID_ARGUMENT,
          [&](config_type& _to)
          {
              _to.m_base.m_database = cut;
          } },
        { "a NUL", D_DB_INVALID_ARGUMENT,
          [&](config_type& _to)
          {
              _to.m_user_agent = cut;
          } },
        { "a NUL", D_DB_INVALID_ARGUMENT,
          [&](config_type& _to)
          {
              _to.m_bookmarks = { "FB:one", cut };
          } },
        { "named x", D_DB_UNSUPPORTED,
          [](config_type& _to)
          {
              _to.m_base.m_custom_options["x"] = "y";
          } },
        { "fetch", D_DB_INVALID_ARGUMENT,
          [](config_type& _to)
          {
              _to.m_fetch_size = -1;
          } },
        { "neo4j", D_DB_INVALID_ARGUMENT,
          [](config_type& _to)
          {
              _to.m_connection_uri = "http://localhost";
          } }
    };

    for (const auto& row : rows)
    {
        config_type config;

        row.m_spoil(config);

        neo4j::DNeo4jConnection db(config);
        const DResult<void>     refused = db.connect();

        D_TEST_EXPECT(failed_as(refused,
                                DFailureKind::connection,
                                row.m_code));
        D_TEST_EXPECT( (!refused)                 &&
                       (says(refused.error().m_message,
                             "Neo4j connect: "))  &&
                       (says(refused.error().m_message,
                             row.m_words)) );
        D_TEST_EXPECT( (!db.is_connected()) &&
                       (!db.get_native_handle()) );
    }

    // the server's own refusal
    dj_tests_neo4j_server   server;
    neo4j::DNeo4jConnection db;

    ::d_tests_neo4j_server_init(&server);
    ::d_tests_neo4j_say_bytes(&server,
                              "00 00 08 05");
    ::d_tests_neo4j_say(&server,
                        "SUCCESS {server: 'Neo4j/5.26.0', connection_id: 'b'}\n"
                        "FAILURE {neo4j_code: "
                        "'Neo.ClientError.Security.Unauthorized', message: "
                        "'who are you'}");

    const DResult<void> refused = db.adopt(&server.base,
                                           false);

    D_TEST_EXPECT(failed_as(refused,
                            DFailureKind::connection,
                            D_NEO4J_ERROR_SECURITY_UNAUTHORIZED));
    D_TEST_EXPECT( (!refused)             &&
                   (says(refused.error().m_message,
                         "who are you"))  &&
                   (says(refused.error().m_message,
                         "Neo.ClientError.Security.Unauthorized")) );
    D_TEST_EXPECT(!db.is_connected());
    ::d_tests_neo4j_server_free(&server);

    return true;
}

/*
tests_neo4j_connection_tls
  TLS, as core/db's configuration asks for it
  Tests the following:
  - the first bytes sent are TLS's, with the certificate checked and without
  - each file named reaches TLS, which fails for one that is not there, before
    anything is sent
*/
bool
tests_neo4j_connection_tls()
{
    using base_type = db::DConnectionConfig;

    if (!::d_tls_engine_openssl())
    {
        D_TEST_SKIP("no TLS library in this build");
    }

    const struct
    {
        const char*                     m_first;
        std::function<void(base_type&)> m_ask;
    } rows[] =
    {
        {
            "16 03", [](base_type& _to)
                     {
                         _to.m_verify_ssl = true;
                     }
        },
        { "16 03", [](base_type& _to)
                   {
                       _to.m_verify_ssl = false;
                   } },
        { "",      [](base_type& _to)
                   {
                       _to.m_ssl_ca = "/no/such/file";
                   } },
        { "",      [](base_type& _to)
                   {
                       _to.m_ssl_cert = "/no/such/file";
                   } }
    };

    for (const auto& row : rows)
    {
        neo4j::DNeo4jConnectConfig config;
        dj_tests_neo4j_server      server;

        config.m_base.m_enable_ssl = true;
        row.m_ask(config.m_base);
        ::d_tests_neo4j_server_init(&server);

        neo4j::DNeo4jConnection db(config);
        const DResult<void>     refused = db.adopt(&server.base,
                                                   false);

        D_TEST_EXPECT( (!refused) &&
                       (refused.error().m_kind == DFailureKind::connection) );
        D_TESTS_NEO4J_TEXT(::d_tests_neo4j_heard_bytes(&server,
                                                       2u),
                           row.m_first);
        ::d_tests_neo4j_server_free(&server);
    }

    return true;
}

/*
tests_neo4j_connection_adopted
  a connection over one the program made
  Tests the following:
  - what was open is closed first, and the server told
  - for that call alone: connected again, it goes where its configuration says
*/
bool
tests_neo4j_connection_adopted()
{
    neo4j::DNeo4jConnectConfig config;

    config.m_connection_uri = "http://localhost";

    DNeo4jScript             script(config);
    neo4j::DNeo4jConnection& db = script.connection();
    dj_tests_neo4j_server    other;

    ::d_tests_neo4j_server_init(&other);
    ::d_tests_neo4j_say_welcome(&other,
                                508u);
    D_TEST_EXPECT( (db.adopt(&other.base,
                             false).has_value()) &&
                   (db.is_connected()) );
    D_TESTS_NEO4J_TEXT(script.sent(),
                       "GOODBYE\n");
    ::d_tests_neo4j_say(&other,
                        D_TESTS_NEO4J_ONE("1"));
    D_TEST_EXPECT(db.execute_query("RETURN 1 AS a").has_value());
    db.disconnect();
    D_TEST_EXPECT(failed_as(db.connect(),
                            DFailureKind::connection,
                            D_DB_INVALID_ARGUMENT));
    D_TEST_EXPECT(!db.is_connected());
    ::d_tests_neo4j_server_free(&other);

    return true;
}

/*
tests_neo4j_connection_queries
  rows and changes, with parameters by name
  Tests the following:
  - without parameters and with them, in one RUN each
  - the rows by place and by name, null among them, and once their connection is
    closed
  - execute, which returns nothing
  - a name with a NUL in it, refused, with nothing sent
*/
bool
tests_neo4j_connection_queries()
{
    DNeo4jScript             script;
    neo4j::DNeo4jConnection& db = script.connection();

    script.say("SUCCESS {fields: ['name', 'born']}\n"
               "RECORD ['Ada', 1815]\nRECORD ['Alan', null]\nSUCCESS {}\n");

    DResult<db::DBufferedResultSet> rows = db.execute_query(
        "MATCH (p:Person) WHERE p.born < $y RETURN p.name AS name, p.born AS "
        "born",
        { { "y", 1900 }, { "z", DValue() } });

    D_TEST_REQUIRE(rows.has_value());
    D_TESTS_NEO4J_TEXT(script.sent(),
                       "RUN 'MATCH (p:Person) WHERE p.born < $y RETURN p.name "
                       "AS name, p.born AS born' {y: 1900, z: null} {}\n"
                       "PULL {n: 1000}\n");
    script.say("SUCCESS {fields: []}\n"
               "SUCCESS {stats: {contains-updates: true, nodes-created: 2}}\n");
    D_TEST_EXPECT(
        db.execute_update("CREATE (), ({a: $a})",
                          { { "a", std::string("x") } }).value_or(-1) == 2);
    D_TEST_EXPECT(db.get_affected_rows() == 2);
    D_TESTS_NEO4J_TEXT(script.sent(),
                       "RUN 'CREATE (), ({a: $a})' {a: 'x'} {}\n"
                       "PULL {n: 1000}\n");
    script.say(D_TESTS_NEO4J_DONE);
    D_TEST_EXPECT(db.execute("CREATE ()").has_value());
    D_TEST_EXPECT(says(script.sent(),
                       "RUN 'CREATE ()' {} "));
    script.say(D_TESTS_NEO4J_ONE("7"));
    D_TEST_EXPECT(db.execute_query("RETURN 7 AS a").has_value());
    (void)script.sent();

    const std::string cut("a\0b",
                          3u);

    D_TEST_EXPECT(failed_as(db.execute_query("RETURN 1",
                                             { { cut, 1 } }),
                            DFailureKind::query,
                            D_DB_INVALID_ARGUMENT));
    D_TEST_EXPECT(failed_as(db.execute_update("RETURN 1",
                                              { { cut, 1 } }),
                            DFailureKind::query,
                            D_DB_INVALID_ARGUMENT));
    D_TEST_EXPECT(!db.execute_query(cut,
                                    { { "a", 1 } }));
    D_TEST_EXPECT(!db.execute_update(cut,
                                     { { "a", 1 } }));
    D_TEST_EXPECT(!db.execute_query(cut));
    D_TEST_EXPECT(script.sent().empty());

    db.disconnect();
    D_TEST_EXPECT( (rows->row_count() == 2) &&
                   (rows->next()) );
    D_TEST_EXPECT(rows->get_string("name").value_or(std::nullopt) ==
                  std::string("Ada"));
    D_TEST_EXPECT(rows->get_long(static_cast<std::size_t>(1)).value_or(
                      std::nullopt) == 1815);
    D_TEST_EXPECT(rows->next());
    D_TEST_EXPECT(!rows->get_long("born").value_or(1).has_value());
    D_TEST_EXPECT(!rows->next());

    const DResult<db::DBufferedResultSet> closed = db.execute_query("RETURN 1",
                                                                    { { "a",
                                                                        1 } });

    D_TEST_EXPECT( (!closed) &&
                   (closed.error().m_kind == DFailureKind::connection) );

    return true;
}

/*
tests_neo4j_connection_changes
  how much a statement changed
  Tests the following:
  - nodes and relationships made and deleted, before anything else
  - properties, then labels, then the schema, then a system command's
  - nothing; the same, asked for afterwards; and no last insert id, for a node's
    id is a text
*/
bool
tests_neo4j_connection_changes()
{
    const struct
    {
        const char*     m_stats;
        re_std::int64_t m_changes;
    } rows[] =
    {
        { "nodes-created: 1, relationships-created: 2, nodes-deleted: 4, "
          "relationships-deleted: 8, properties-set: 99", 15 },
        { "properties-set: 3, labels-added: 9", 3 },
        { "labels-added: 1, labels-removed: 2, indexes-added: 9", 3 },
        { "indexes-added: 1, indexes-removed: 2, constraints-added: 4, "
          "constraints-removed: 8", 15 },
        { "system-updates: 6", 6 },
        { "contains-updates: false", 0 }
    };
    DNeo4jScript script;

    for (const auto& row : rows)
    {
        script.say(std::string("SUCCESS {fields: []}\nSUCCESS {stats: {") +
                   row.m_stats + "}}\n");

        const re_std::int64_t changes =
            script.connection().execute_update("X").value_or(-1);

        if (!D_TEST_EXPECT( (changes == row.m_changes) &&
                            (script.connection().get_affected_rows() ==
                             row.m_changes) ))
        {
            ::d_test_suite_note_current("%s",
                                        row.m_stats);
        }
    }

    D_TEST_EXPECT(failed_as(script.connection().get_last_insert_id(),
                            DFailureKind::query,
                            D_DB_UNSUPPORTED));

    return true;
}

/*
tests_neo4j_connection_failures
  what a failure says
  Tests the following:
  - a server's: the operation, its words, its name for it; the server's name and
    its GQLSTATUS of the latest
  - one the layer does not know, by the server's name for it
  - the layer's own, by its name for it, what the face's calls fail with too
  - a connection lost while a query ran: a connection failure
*/
bool
tests_neo4j_connection_failures()
{
    DNeo4jScript             script;
    neo4j::DNeo4jConnection& db = script.connection();

    script.say(D_TESTS_NEO4J_REFUSED);

    const DResult<db::DBufferedResultSet> refused = db.execute_query("X");

    D_TEST_EXPECT(failed_as(refused,
                            DFailureKind::query,
                            D_NEO4J_ERROR_SECURITY_FORBIDDEN));
    D_TESTS_NEO4J_TEXT((refused) ? std::string() : refused.error().m_message,
                       "Neo4j execute_query: not for you "
                       "(Neo.ClientError.Security.Forbidden)");
    D_TESTS_NEO4J_TEXT(db.get_error_name(),
                       "Neo.ClientError.Security.Forbidden");
    script.say("FAILURE {neo4j_code: 'Neo.ClientError.Tomorrow.NewOne', "
               "message: 'new', gql_status: '42N01', description: 'd'}\n"
               "IGNORED\nSUCCESS {}\n");

    const DResult<re_std::int64_t> unknown = db.execute_update("X");

    D_TEST_EXPECT( (!unknown) &&
                   (says(unknown.error().m_message,
                         "new (Neo.ClientError.Tomorrow.NewOne)")) );
    D_TESTS_NEO4J_TEXT(db.get_error_gql_status(),
                       "42N01");

    // the layer's own
    const DResult<void> own = db.run_layer("own",
                                           [](face::DNeo4j& _db)
                                           {
                                               return _db.set_fetch_size(-1);
                                           });

    D_TEST_EXPECT(failed_as(own,
                            DFailureKind::query,
                            D_DB_INVALID_ARGUMENT));
    D_TEST_EXPECT( (!own) &&
                   (says(own.error().m_message,
                         "Neo4j own: ")) );

    // a code that is not the latest failure's isn't told in that one's words
    const auto          none  = [](face::DNeo4j&)
                                {
                                    return static_cast<int>(D_DB_NOT_FOUND);
                                };
    const DResult<void> other = db.run_layer("own",
                                             none);

    D_TEST_EXPECT( (!other) &&
                   (other.error().m_message == neo4j::DNeo4jLayer::describe(
                                                   nullptr,
                                                   "own",
                                                   D_DB_NOT_FOUND)) );
    D_TEST_EXPECT(says(neo4j::DNeo4jLayer::describe(nullptr,
                                                    "x",
                                                    D_DB_NOT_FOUND),
                       "Neo4j x: "));
    D_TEST_EXPECT(says(neo4j::DNeo4jLayer::describe(nullptr,
                                                    "x",
                                                    77777),
                       "(77777)"));

    // the server gone
    (void)script.sent();

    const DResult<db::DBufferedResultSet> lost = db.execute_query("RETURN 1");

    D_TEST_EXPECT( (!lost) &&
                   (lost.error().m_kind == DFailureKind::connection) );
    D_TEST_EXPECT(!db.ping());

    return true;
}

/*
tests_neo4j_connection_transactions
  transactions
  Tests the following:
  - begun and committed, and rolled back; with a statement between
  - by core/db's guard, rolled back as it goes
  - for reading alone, with a limit, which the layer refuses below 0; for
    writing, with the server's own
  - a statement that fails in one: over, but for its rollback
  - one inside another, refused
*/
bool
tests_neo4j_connection_transactions()
{
    DNeo4jScript             script;
    neo4j::DNeo4jConnection& db = script.connection();

    script.say("SUCCESS {}\n"
               D_TESTS_NEO4J_DONE
               "SUCCESS {bookmark: 'FB:two'}\n");
    D_TEST_EXPECT(db.begin_transaction().has_value());
    D_TEST_EXPECT( (db.in_transaction()) &&
                   (!db.in_failed_transaction()) );
    D_TEST_EXPECT(db.execute("CREATE ()").has_value());
    D_TEST_EXPECT(!db.begin_transaction());
    D_TEST_EXPECT(db.commit().has_value());
    D_TEST_EXPECT(!db.in_transaction());
    D_TESTS_NEO4J_TEXT(script.sent(),
                       "BEGIN {}\n"
                       "RUN 'CREATE ()' {} {}\nPULL {n: 1000}\nCOMMIT\n");
    D_TESTS_NEO4J_TEXT(db.get_bookmark(),
                       "FB:two");

    // undone by the guard
    script.say("SUCCESS {}\nSUCCESS {}\n");

    {
        const db::DTransaction<neo4j::DNeo4jConnection> guard(db);

        D_TEST_EXPECT(guard.result().has_value());
    }

    D_TEST_EXPECT(says(script.sent(),
                       "ROLLBACK"));

    // reading alone, and not for long
    script.say("SUCCESS {}\nSUCCESS {}\n");
    D_TEST_EXPECT(
        db.begin_transaction(neo4j::DNeo4jAccess::read,
                             std::chrono::milliseconds(250)).has_value());
    D_TEST_EXPECT(db.rollback().has_value());

    const std::string sent = script.sent();

    D_TEST_EXPECT( (says(sent,
                         "mode: 'r'")) &&
                   (says(sent,
                         "tx_timeout: 250")) );
    D_TEST_EXPECT(!db.begin_transaction(neo4j::DNeo4jAccess::write,
                                        std::chrono::milliseconds(-1)));
    D_TEST_EXPECT(script.sent().empty());
    script.say("SUCCESS {}\nSUCCESS {}\n");
    D_TEST_EXPECT(db.begin_transaction(neo4j::DNeo4jAccess::write).has_value());
    D_TEST_EXPECT(db.rollback().has_value());
    D_TESTS_NEO4J_TEXT(script.sent(),
                       "BEGIN {bookmarks: ['FB:two']}\nROLLBACK\n");

    // over
    script.say("SUCCESS {}\n" D_TESTS_NEO4J_REFUSED);
    D_TEST_EXPECT(db.begin_transaction().has_value());
    D_TEST_EXPECT(!db.execute("X"));
    D_TEST_EXPECT(db.in_failed_transaction());

    const DResult<void> uncommitted = db.commit();

    D_TEST_EXPECT( (!uncommitted) &&
                   (uncommitted.error().m_kind == DFailureKind::transaction) );
    D_TEST_EXPECT( (db.rollback().has_value()) ||
                   (!db.in_transaction()) );
    D_TEST_EXPECT( (!db.in_transaction()) &&
                   (!db.in_failed_transaction()) );

    return true;
}

/*
tests_neo4j_connection_summary
  what the server said of a statement
  Tests the following:
  - none before the first: D_DB_NOT_FOUND
  - its type, counters, database and times, and all of it as JSON, kept past the
    statements that follow
*/
bool
tests_neo4j_connection_summary()
{
    DNeo4jScript             script;
    neo4j::DNeo4jConnection& db = script.connection();

    D_TEST_EXPECT(failed_as(db.get_summary(),
                            DFailureKind::query,
                            D_DB_NOT_FOUND));
    script.say("SUCCESS {fields: [], t_first: 3}\n"
               "SUCCESS {type: 'w', t_last: 5, db: 'movies', stats: "
               "{contains-updates: true, nodes-created: 2}}\n");
    D_TEST_EXPECT(db.execute("CREATE (), ()").has_value());

    const DResult<neo4j::DNeo4jSummary> summary = db.get_summary();

    D_TEST_REQUIRE(summary.has_value());
    script.say(D_TESTS_NEO4J_DONE);
    D_TEST_EXPECT(db.execute("X").has_value());
    D_TEST_EXPECT( (summary->m_type == D_NEO4J_QUERY_WRITE) &&
                   (summary->m_counters.nodes_created == 2) );
    D_TEST_EXPECT( (summary->m_available == 3) &&
                   (summary->m_consumed == 5) );
    D_TESTS_NEO4J_TEXT(summary->m_database,
                       "movies");
    D_TEST_EXPECT(says(summary->m_metadata,
                       "\"nodes-created\":2"));

    return true;
}

/*
tests_neo4j_connection_moved
  a connection moved
  Tests the following:
  - made from another, and assigned: the handle, its statements and its
    configuration go along, and the one moved from is closed
  - closed by its destructor: the server is told
*/
bool
tests_neo4j_connection_moved()
{
    DNeo4jScript             script;
    struct ::dj_neo4j* const handle   = script.connection().get_native_handle();
    auto                     prepared = script.connection().prepare("RETURN 1 "
                                                                    "AS a");

    D_TEST_REQUIRE( (handle) &&
                    (prepared.has_value()) );

    {
        neo4j::DNeo4jConnection first(std::move(script.connection()));
        neo4j::DNeo4jConnection second;

        D_TEST_EXPECT( (first.get_native_handle() == handle) &&
                       (first.is_connected()) );
        D_TEST_EXPECT( (!script.connection().is_connected()) &&
                       (!script.connection().execute("X")) );
        second = std::move(first);
        D_TEST_EXPECT( (second.get_native_handle() == handle) &&
                       (!first.is_connected()) );
        script.say(D_TESTS_NEO4J_ONE("1"));
        D_TEST_EXPECT((*prepared)->execute_query().has_value());
        (void)script.sent();
    }

    D_TEST_EXPECT(says(script.sent(),
                       "GOODBYE"));
    D_TEST_EXPECT(!(*prepared)->parameter_count());

    return true;
}

// has_isolation, has_savepoints
//   traits: whether a connection takes an isolation level, and whether it makes
// savepoints.
template<typename Type,
         typename = void>
struct has_isolation : std::false_type
{};

template<typename Type>
struct has_isolation<
    Type,
    std::void_t<
        decltype(std::declval<Type&>().begin_transaction(
                     db::DIsolationLevel::serializable))>>
    : std::true_type
{};

template<typename Type,
         typename = void>
struct has_savepoints : std::false_type
{};

template<typename Type>
struct has_savepoints<
    Type,
    std::void_t<
        decltype(std::declval<Type&>().create_savepoint(std::string()))>>
    : std::true_type
{};

/*
tests_neo4j_connection_shape
  what the connection has, and has not
  Tests the following:
  - no isolation levels and no savepoints, which Neo4j has not
  - its traits: the vendor's, and its own, of a connection, of one that derives
    from it, and of what is none
  - the operations that do not block, refused
*/
bool
tests_neo4j_connection_shape()
{
    using connection = neo4j::DNeo4jConnection;
    using handle     = struct ::dj_neo4j*;
    using traits     = db::vendor_traits<db::DDatabaseType::neo4j>;

    struct DDerived : connection
    {};

    D_TEST_EXPECT(!has_isolation<connection>::value);
    D_TEST_EXPECT(!has_savepoints<connection>::value);
    D_TEST_EXPECT( (neo4j::is_neo4j_connection<connection>::value)  &&
                   (neo4j::is_neo4j_connection<DDerived>::value)    &&
                   (!neo4j::is_neo4j_connection<int>::value) );
    D_TEST_EXPECT( (neo4j::has_neo4j_labels<connection>::value) &&
                   (!neo4j::has_neo4j_labels<std::string>::value) );
    D_TEST_EXPECT( (neo4j::has_neo4j_schema<connection>::value) &&
                   (!neo4j::has_neo4j_schema<std::string>::value) );
    D_TEST_EXPECT( (traits::default_port == 7687u)  &&
                   (!traits::is_relational)         &&
                   (traits::supports_ssl) );
    D_TESTS_NEO4J_TEXT(traits::display_name,
                       "Neo4j");
    D_TEST_EXPECT(traits::make_default_config().m_port == 7687u);
    D_TEST_EXPECT( (std::is_same<traits::native_handle_type, handle>::value) );

#if D_ENV_CPP_FEATURE_LANG_CONCEPTS
    D_TEST_EXPECT(neo4j::neo4j_connection<connection>);
    D_TEST_EXPECT(!neo4j::neo4j_connection<std::string>);
#endif  // D_ENV_CPP_FEATURE_LANG_CONCEPTS

    DNeo4jScript script;
    auto         waiting = script.connection().execute_query_async("RETURN 1");

    waiting.start();
    D_TEST_REQUIRE(waiting.done());
    D_TEST_EXPECT(failed_as(waiting.result(),
                            DFailureKind::query,
                            D_DB_UNSUPPORTED));
    D_TEST_EXPECT(script.sent().empty());

    return true;
}

NS_END  // testing
NS_END  // djinterp
