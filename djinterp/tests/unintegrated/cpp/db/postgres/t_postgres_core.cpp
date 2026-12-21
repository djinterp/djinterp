/*******************************************************************************
* djinterp [db]                                              t_postgres_core.cpp
*
*   core/db's PostgreSQL connection, DPgConnection, over the PostgreSQL
* layer, against a live server - PostgreSQL from 10, through whichever libpq
* the layer is built with. It runs the operations every vendor shares
* (t_db_core.hpp), DDatabaseTable among them, in a schema of its own, and
* then what DPgConnection adds: how a configuration and a connection string
* combine, the session's settings, failed transactions, SQL sent without
* waiting, parameters, COPY, notifications, rows a few at a time, pipelines,
* statements closed by name, escaping, the server's parameters and the
* connection's state, and a connection the server ends; and what
* DPostgresTable adds: a schema off the search path, commits by COPY, and
* upkeep.
*   Server: DJINTERP_TEST_POSTGRES_HOST (default 127.0.0.1), _PORT (5432),
* _USER (postgres), _PASSWORD (none) and _DATABASE (postgres) say where; the
* user needs to make and drop schemas, and to end its own sessions. Without
* a server only the checks that need none run, unless
* DJINTERP_TEST_POSTGRES_REQUIRED is 1, when that fails. Over a layer built
* without libpq (D_CFG_POSTGRES 0) it checks that nothing connects.
*   Below C++17 core/db compiles to nothing, and so does this test.
*
*   Build: compile the layer's C sources as C, src/djinterp/modules/db/cpp/
* database.cpp, database_statement.cpp and postgres/postgres.cpp and this
* file as C++17 or later, and link them with libpq -
* scripts/ci/check_db_postgres.sh does.
*
*
* requires:  C++20
* path:      /tests/unintegrated/cpp/db/postgres/t_postgres_core.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.10.16
*                                                            revised: 2026.12.21
*******************************************************************************/
// _WIN32_WINNT
//   knob (Windows'): Vista's API at least, for WSAPoll, where nothing asked
// for more; it precedes every include.
#if ( defined(_WIN32) &&                                                      \
      !defined(_WIN32_WINNT) )
    #define _WIN32_WINNT 0x0600
#endif  // _WIN32
// WIN32_LEAN_AND_MEAN, NOMINMAX
//   knobs (Windows'): <windows.h>, which <winsock2.h> and the clients' own
// headers include, without its rarer headers - rpcndr.h among them, which
// makes `small` a macro - and without its min and max macros.
#if defined(_WIN32)
    #if !defined(WIN32_LEAN_AND_MEAN)
        #define WIN32_LEAN_AND_MEAN 1
    #endif  // WIN32_LEAN_AND_MEAN
    #if !defined(NOMINMAX)
        #define NOMINMAX 1
    #endif  // NOMINMAX
#endif  // _WIN32
// djinterp
#include "../../../../../inc/djinterp/env/env.h"  // D_ENV_LANG_IS_CPP17_OR_HIGHER
// std
#include <cstdio>  // std::printf, std::remove

#if D_ENV_LANG_IS_CPP17_OR_HIGHER

// std
#include <chrono>       // std::chrono::system_clock
#include <cstdlib>      // std::strtoul
#include <cstring>      // std::strstr
#include <fstream>      // std::ifstream, std::ofstream
#include <iterator>     // std::istreambuf_iterator
#include <optional>     // std::optional, std::nullopt
#include <string>       // std::string, std::to_string
#include <type_traits>  // std::is_same_v
#include <vector>       // std::vector
// djinterp
#include "../../../../../inc/djinterp/modules/db/cpp/postgres/postgres.hpp"  // under
                                                                       // test
#include "../../../../../inc/djinterp/modules/db/cpp/postgres/postgres_table.hpp"
// D_TESTS_DB_CORE_SOCKETS
//   switch: the shared checks wait on the server's socket, for the
// operations that do not block.
#define D_TESTS_DB_CORE_SOCKETS 1
#include "../t_db_core.hpp"  // the shared checks

namespace
{

namespace db       = djinterp::db;
namespace postgres = djinterp::db::postgres;
namespace core     = d_tests_db_core;

// the operations that do not block, as a trait from C++17 (database_
// connection.hpp, section 2)
static_assert(db::has_async_operations<postgres::DPgConnection>::value);
static_assert(!db::has_async_operations<int>::value);

// the concepts (C++20) - postgres::concepts' own, the class's among them,
// and a former name, which forwards to its concept for one release
#if D_ENV_CPP_FEATURE_LANG_CONCEPTS
static_assert(db::concepts::async_connection<postgres::DPgConnection>);
static_assert(db::concepts::async_connection<postgres::DPgConnection&>);
static_assert(!db::concepts::async_connection<int>);
static_assert(postgres::concepts::pg_connection<postgres::DPgConnection>);
static_assert(postgres::concepts::pg_connection<postgres::DPgConnection&>);
static_assert(!postgres::concepts::pg_connection<int>);
static_assert(postgres::concepts::non_postgres_connection<int>);
static_assert(postgres::Pg_connection<postgres::DPgConnection>);
static_assert(!postgres::Pg_connection<int>);

// every concept of the family, against the class (C8): one the class
// failed would name a member it does not have; the non_ concepts fail it
// by design
static_assert(postgres::concepts::postgres_connection<postgres::DPgConnection>);
static_assert(postgres::concepts::pg_connection<postgres::DPgConnection>);
static_assert(
    !postgres::concepts::non_postgres_connection<postgres::DPgConnection>);
static_assert(
    postgres::concepts::postgres_async_connection<postgres::DPgConnection>);
static_assert(
    postgres::concepts::postgres_pipeline_connection<postgres::DPgConnection>);
static_assert(
    postgres::concepts::postgres_copy_connection<postgres::DPgConnection>);
static_assert(
    postgres::concepts::postgres_listen_notify_connection<
        postgres::DPgConnection>);
static_assert(
    postgres::concepts::postgres_diagnostics_connection<
        postgres::DPgConnection>);
static_assert(
    postgres::concepts::postgres_escape_connection<postgres::DPgConnection>);
static_assert(
    postgres::concepts::postgres_large_object_connection<
        postgres::DPgConnection>);
static_assert(
    postgres::concepts::postgres_schema_query_connection<
        postgres::DPgConnection>);
static_assert(
    postgres::concepts::postgres_send_query_connection<
        postgres::DPgConnection>);
static_assert(
    postgres::concepts::postgres_result_polling_connection<
        postgres::DPgConnection>);
static_assert(
    postgres::concepts::postgres_busy_state_query<postgres::DPgConnection>);
static_assert(
    postgres::concepts::postgres_input_consuming_connection<
        postgres::DPgConnection>);
static_assert(
    postgres::concepts::postgres_pipeline_enterable_connection<
        postgres::DPgConnection>);
static_assert(
    postgres::concepts::postgres_pipeline_exitable_connection<
        postgres::DPgConnection>);
static_assert(
    postgres::concepts::postgres_pipeline_sync_connection<
        postgres::DPgConnection>);
static_assert(
    postgres::concepts::postgres_pipeline_flush_connection<
        postgres::DPgConnection>);
static_assert(
    postgres::concepts::postgres_copy_in_connection<postgres::DPgConnection>);
static_assert(
    postgres::concepts::postgres_copy_data_connection<postgres::DPgConnection>);
static_assert(
    postgres::concepts::postgres_copy_end_connection<postgres::DPgConnection>);
static_assert(
    postgres::concepts::postgres_listenable_connection<
        postgres::DPgConnection>);
static_assert(
    postgres::concepts::postgres_notifiable_connection<
        postgres::DPgConnection>);
static_assert(
    postgres::concepts::postgres_notification_query_connection<
        postgres::DPgConnection>);
static_assert(postgres::concepts::postgres_parameterized_execution_connection<
                  postgres::DPgConnection>);
static_assert(
    postgres::concepts::postgres_backend_pid_connection<
        postgres::DPgConnection>);
static_assert(
    postgres::concepts::postgres_transaction_status_connection<
        postgres::DPgConnection>);
static_assert(
    postgres::concepts::postgres_parameter_status_connection<
        postgres::DPgConnection>);
static_assert(
    postgres::concepts::postgres_has_table_query<postgres::DPgConnection>);
static_assert(
    postgres::concepts::postgres_table_names_query<postgres::DPgConnection>);
static_assert(
    postgres::concepts::postgres_escape_literal_connection<
        postgres::DPgConnection>);
static_assert(
    postgres::concepts::postgres_escape_identifier_connection<
        postgres::DPgConnection>);
static_assert(
    postgres::concepts::postgres_lo_import_connection<postgres::DPgConnection>);
static_assert(
    postgres::concepts::postgres_lo_export_connection<postgres::DPgConnection>);
static_assert(
    postgres::concepts::postgres_async_dispatchable<postgres::DPgConnection>);
static_assert(
    postgres::concepts::postgres_pipelined_connection<postgres::DPgConnection>);
static_assert(
    postgres::concepts::postgres_copy_protocol_connection<
        postgres::DPgConnection>);
static_assert(
    postgres::concepts::postgres_listen_notifiable_connection<
        postgres::DPgConnection>);
static_assert(
    postgres::concepts::postgres_full_connection<postgres::DPgConnection>);
static_assert(postgres::concepts::pg_full_connection<postgres::DPgConnection>);
#endif

/*
unique_violation
  PostgreSQL's duplicate key, 23505.
*/
bool unique_violation(
    int _code
)
{
    return (_code == D_POSTGRES_SQLSTATE_UNIQUE_VIOLATION);
}

/*
cancelled
  PostgreSQL's statement stopped by a cancel request, 57014.
*/
bool cancelled(
    int _code
)
{
    return (_code == D_POSTGRES_SQLSTATE_QUERY_CANCELED);
}

/*
sqlstate
  A failure's SQLSTATE, spelled.
*/
std::string sqlstate(
    const db::DFailure& _failure
)
{
    return db::face::DPostgres::result_sqlstate(_failure.m_code);
}

// g_dialect
//   PostgreSQL's SQL and answers for the shared checks: bigserial ids,
// timestamptz for a point in time, bound as UTC with its offset and read
// back at UTC as text, whose trailing zeros PostgreSQL leaves off.
const core::dialect g_dialect =
{
    "PostgreSQL",
    "CREATE TABLE core_t (id bigserial PRIMARY KEY, name text, "
    "flag boolean, small integer, real_value double precision, "
    "bytes bytea, moment timestamptz)",
    "TRUE",
    "FALSE",
    "INSERT INTO core_t (name, flag, small, real_value, bytes, moment) "
    "VALUES ($1, $2, $3, $4, $5, $6)",
    "SELECT name, small FROM core_t WHERE id = $1",
    "SELECT (moment AT TIME ZONE 'UTC')::text FROM core_t WHERE id = $1",
    "1971-01-01 00:00:00.25",
    db::DFieldType::big_integer,
    db::DFieldType::integer,
    D_POSTGRES_SQLSTATE_SYNTAX_ERROR,
    &unique_violation,
    "SELECT 0 FROM pg_sleep(0.3)",
    "SELECT 0 FROM pg_sleep(5)",
    "SELECT count(*) FROM pg_stat_activity "
    "WHERE pid = %lu AND state = 'active' "
    "AND query = 'SELECT 0 FROM pg_sleep(5)'",
    &cancelled
};

/*
server_config
  The run's server, as PostgreSQL's configuration, its search path the
schema given.
*/
postgres::DPgConnectConfig server_config(
    const std::string& _schema
)
{
    postgres::DPgConnectConfig config;

    config.m_base.m_host     = core::setting("DJINTERP_TEST_POSTGRES_HOST",
                                             "127.0.0.1");
    config.m_base.m_port     = static_cast<re_std::uint16_t>(std::strtoul(
        core::setting("DJINTERP_TEST_POSTGRES_PORT", "5432").c_str(),
        nullptr,
        10));
    config.m_base.m_username = core::setting("DJINTERP_TEST_POSTGRES_USER",
                                             "postgres");
    config.m_base.m_password = core::setting("DJINTERP_TEST_POSTGRES_PASSWORD",
                                             "");
    config.m_base.m_database = core::setting("DJINTERP_TEST_POSTGRES_DATABASE",
                                             "postgres");
    config.m_search_path   = _schema;

    return config;
}

/*
keywords
  The run's server as a keyword connection string, with more after it.
*/
std::string keywords(
    const std::string& _more
)
{
    const postgres::DPgConnectConfig config = server_config("");

    return "host='" + config.m_base.m_host + "' port=" +
           std::to_string(config.m_base.m_port) + " user='" +
           config.m_base.m_username + "'" +
           ( (config.m_base.m_password.empty())
                 ? std::string()
                 : " password='" + config.m_base.m_password + "'" ) +
           " " + _more;
}

/*
d_tests_postgres_core_configuring
  How a configuration and a connection string combine, and the session's
settings.
  Tests the following:
  - the string has the last word: its application_name overrides the
    field's; the fields fill in what it leaves out, the database among them
  - a URI read by parse_connection_string connects, its scheme no keyword;
    a list of hosts with their ports is split into libpq's lists
  - the search path, the statement timeout, the client encoding and the
    application name, as the configuration names them; base.m_schema holding
    a comma, a search path; the same through connect_async, whose setup
    does not wait either; a search path holding a NUL refused by both
  - a keyword libpq does not know, D_DB_INVALID_ARGUMENT in libpq's words;
    one it knows passes; a wrong password, 08001 in libpq's words
  - get_pg_config's base is the generic configuration connect(config) put
    in place, though an open connection did not reconnect
*/
void d_tests_postgres_core_configuring(
    const std::string& _schema
)
{
    std::printf("configuring\n");

    postgres::DPgConnectConfig both(keywords("application_name=from_string"));

    both.m_application_name   = "from_field";
    both.m_base.m_database    = server_config("").m_base.m_database;

    postgres::DPgConnection combined(both);

    D_TESTS_DB_CORE_OK(combined.connect());
    D_TESTS_DB_CORE_CHECK(combined.get_parameter_status("application_name") ==
                          "from_string");
    D_TESTS_DB_CORE_CHECK(
        core::scalar_text(combined, "SELECT current_database()") ==
        both.m_base.m_database);

    // a URI, and a host list
    const postgres::DPgConnectConfig base = server_config("");
    const std::string           authority =
        base.m_base.m_username + ":" + base.m_base.m_password + "@" +
        base.m_base.m_host + ":" + std::to_string(base.m_base.m_port);
    db::DConnectionConfig       uri = D_TESTS_DB_CORE_MUST(
        db::parse_connection_string("postgresql://" + authority + "/" +
                                    base.m_base.m_database +
                                    "?application_name=from_uri"));
    postgres::DPgConnection           from_uri(uri);

    D_TESTS_DB_CORE_OK(from_uri.connect());
    D_TESTS_DB_CORE_CHECK(from_uri.get_parameter_status("application_name") ==
                          "from_uri");
    D_TESTS_DB_CORE_OK(from_uri.connect(base.m_base));
    D_TESTS_DB_CORE_CHECK(
        from_uri.get_pg_config().m_base.m_custom_options.empty());
    uri.m_host = base.m_base.m_host + ":" +
                 std::to_string(base.m_base.m_port) + "," +
                 base.m_base.m_host + ":" +
                 std::to_string(base.m_base.m_port);

    postgres::DPgConnection listed(uri);

    D_TESTS_DB_CORE_OK(listed.connect());
    D_TESTS_DB_CORE_CHECK(listed.is_connected());

    // the session's settings
    postgres::DPgConnectConfig session = server_config(_schema);

    session.m_statement_timeout_ms = 60000;
    session.m_client_encoding      = "LATIN1";
    session.m_application_name     = "core";
    session.m_extra_params["target_session_attrs"] = "any";

    postgres::DPgConnection settled(session);

    D_TESTS_DB_CORE_OK(settled.connect());
    D_TESTS_DB_CORE_CHECK(
        core::scalar_text(settled, "SELECT current_schema()") ==
        _schema);
    D_TESTS_DB_CORE_CHECK(
        core::scalar_text(settled, "SHOW statement_timeout") ==
        "1min");
    D_TESTS_DB_CORE_CHECK( (settled.get_parameter_status("client_encoding") ==
                            "LATIN1") &&
                           (settled.get_parameter_status("application_name") ==
                            "core") );

    postgres::DPgConnectConfig listed_schema = server_config("");

    listed_schema.m_base.m_schema = _schema + ", public";

    postgres::DPgConnection searching(listed_schema);

    D_TESTS_DB_CORE_OK(searching.connect());
    D_TESTS_DB_CORE_CHECK(
        core::scalar_text(searching, "SELECT current_schema()") ==
        _schema);

    // the same connected without waiting, the setup sent and read without
    // waiting too
    postgres::DPgConnection settled_async(session);
    postgres::DPgConnection searching_async(listed_schema);
    auto              opening = settled_async.connect_async();
    auto              looking = searching_async.connect_async();

    core::drive(opening);
    core::drive(looking);
    D_TESTS_DB_CORE_CHECK(
        core::scalar_text(settled_async, "SELECT current_schema()") ==
        _schema);
    D_TESTS_DB_CORE_CHECK(
        core::scalar_text(settled_async, "SHOW statement_timeout") ==
        "1min");
    D_TESTS_DB_CORE_CHECK(
        settled_async.get_parameter_status("client_encoding") == "LATIN1");
    D_TESTS_DB_CORE_CHECK(
        core::scalar_text(searching_async, "SELECT current_schema()") ==
        _schema);

    // a search path holding a NUL, refused there as connect() refuses it,
    // the connection in error
    postgres::DPgConnectConfig nul_path = server_config("");

    nul_path.m_search_path = std::string("public\0x", 8u);

    postgres::DPgConnection nul_async(nul_path);
    auto              refusing = nul_async.connect_async();

    D_TESTS_DB_CORE_FAILS_ANY(core::drive(refusing),
                              connection);
    D_TESTS_DB_CORE_CHECK( (!nul_async.is_connected()) &&
                           (nul_async.get_state() ==
                            db::DConnectionState::error) );
    D_TESTS_DB_CORE_FAILS_ANY(postgres::DPgConnection(nul_path).connect(),
                              connection);

    // what is refused
    postgres::DPgConnectConfig unknown = server_config("");

    unknown.m_extra_params["no_such_option"] = "x";

    const db::DResult<void> unknown_refused =
        postgres::DPgConnection(unknown).connect();

    D_TESTS_DB_CORE_FAILS(unknown_refused, connection, D_DB_INVALID_ARGUMENT);
    D_TESTS_DB_CORE_CHECK( (!unknown_refused) &&
                           (unknown_refused.error().m_message.find(
                                "no_such_option") != std::string::npos) );

    postgres::DPgConnectConfig wrong = server_config("");

    wrong.m_base.m_password = "not the password";

    const db::DResult<void> wrong_refused =
        postgres::DPgConnection(wrong).connect();

    D_TESTS_DB_CORE_CHECK( (!wrong_refused)                &&
                           (wrong_refused.error().m_kind ==
                            db::DFailureKind::connection)  &&
                           (sqlstate(wrong_refused.error()) == "08001") );

    return;
}

/*
d_tests_postgres_core_transactions
  PostgreSQL's transactions.
  Tests the following:
  - a statement that fails inside one leaves it failed: the state 'E', and
    every statement after it 25P02, until a rollback, which the guard makes
  - a commit of a failed transaction rolls it back and fails, 25P02, the
    transaction ended
  - beginning inside a transaction, a transaction failure with 25001
  - the server's words for 25P02 and 3F000, which the layer gives on its own
    too, when the server gave them
  - READ COMMITTED by default; the session's level set, and returned to
    the server's default; a transaction at REPEATABLE READ
  - no auto-commit mode to turn off: set_auto_commit does not exist
*/
void d_tests_postgres_core_transactions(
    postgres::DPgConnection& _db
)
{
    std::printf("PostgreSQL's transactions\n");

    {
        db::DTransaction<postgres::DPgConnection> work(_db);

        D_TESTS_DB_CORE_CHECK(_db.get_transaction_status() == 'T');
        D_TESTS_DB_CORE_FAILS(_db.execute("SELECT 1 / 0"),
                              query,
                              D_POSTGRES_SQLSTATE('2', '2', '0', '1', '2'));
        D_TESTS_DB_CORE_CHECK(_db.get_transaction_status() == 'E');
        D_TESTS_DB_CORE_FAILS(_db.execute("SELECT 1"),
                              query,
                              D_POSTGRES_SQLSTATE_IN_FAILED_SQL_TRANSACTION);
        D_TESTS_DB_CORE_CHECK(_db.get_last_error().find("aborted") !=
                              std::string::npos);
    }

    D_TESTS_DB_CORE_FAILS(_db.execute("CREATE TABLE d_tests_none.t "
                          "(a integer)"),
                          query,
                          D_POSTGRES_SQLSTATE_INVALID_SCHEMA_NAME);
    D_TESTS_DB_CORE_CHECK(_db.get_last_error().find("d_tests_none") !=
                          std::string::npos);

    D_TESTS_DB_CORE_CHECK( (_db.get_transaction_status() == 'I') &&
                           (!_db.in_transaction()) );
    D_TESTS_DB_CORE_OK(_db.begin_transaction());
    D_TESTS_DB_CORE_FAILS_ANY(_db.execute("SELECT 1 / 0"), query);
    D_TESTS_DB_CORE_FAILS(_db.commit(),
                          transaction,
                          D_POSTGRES_SQLSTATE_IN_FAILED_SQL_TRANSACTION);
    D_TESTS_DB_CORE_CHECK(!_db.in_transaction());
    D_TESTS_DB_CORE_OK(_db.begin_transaction());
    D_TESTS_DB_CORE_FAILS(_db.begin_transaction(),
                          transaction,
                          D_POSTGRES_SQLSTATE_ACTIVE_SQL_TRANSACTION);
    D_TESTS_DB_CORE_OK(_db.rollback());

    // levels
    D_TESTS_DB_CORE_CHECK(_db.get_isolation_level() ==
                          db::DIsolationLevel::read_committed);
    D_TESTS_DB_CORE_OK(
        _db.set_isolation_level(db::DIsolationLevel::serializable));
    D_TESTS_DB_CORE_CHECK(_db.get_isolation_level() ==
                          db::DIsolationLevel::serializable);
    D_TESTS_DB_CORE_OK(
        _db.set_isolation_level(db::DIsolationLevel::default_level));
    D_TESTS_DB_CORE_CHECK(_db.get_isolation_level() ==
                          db::DIsolationLevel::read_committed);
    D_TESTS_DB_CORE_OK(
        _db.begin_transaction(db::DIsolationLevel::repeatable_read));
    D_TESTS_DB_CORE_CHECK(
        core::scalar_text(_db, "SHOW transaction_isolation") ==
        "repeatable read");
    D_TESTS_DB_CORE_OK(_db.commit());
    D_TESTS_DB_CORE_CHECK(
        (!djinterp::is_detected<db::internal::set_auto_commit_hook_t,
                          postgres::DPgConnection>::value));

    return;
}

/*
d_tests_postgres_core_protocol
  SQL sent without waiting, parameters, COPY and notifications.
  Tests the following:
  - send_query: the state 'A' until every result is read, each result's
    rows and count, then nullptr; ping, meanwhile, reads without ending it;
    is_busy and consume_input
  - exec_params with text and NULL values; a value holding a NUL refused
  - COPY: rows sent in chunks and counted; abandoned, keeping none; a row the
    server cannot read, 22P02, at the end; rows with no COPY, 08000
  - LISTEN and NOTIFY: the connection's own notification, with its payload
    and its backend's process id; none after it; unlisten by channel and
    all; an empty channel refused; a payload too long, 22023
  - large objects: a file in and out again, byte for byte; an OID no object
    has, 42704; a file that is not there, D_DB_NOT_FOUND; a path holding a
    NUL refused; the large-object traits (C++17) and concepts (C++20)
*/
void d_tests_postgres_core_protocol(
    postgres::DPgConnection& _db
)
{
    std::printf("the protocol\n");

    // SQL sent
    D_TESTS_DB_CORE_OK(_db.send_query(
        "SELECT 1; UPDATE core_t SET small = small + 0 WHERE id < 3"));
    D_TESTS_DB_CORE_CHECK(_db.get_transaction_status() == 'A');
    D_TESTS_DB_CORE_CHECK(_db.ping());

    std::unique_ptr<db::DBufferedResultSet> first =
        D_TESTS_DB_CORE_MUST(_db.get_result());
    std::unique_ptr<db::DBufferedResultSet> second =
        D_TESTS_DB_CORE_MUST(_db.get_result());

    D_TESTS_DB_CORE_CHECK( (first) &&
                           (first->row_count() == 1) );
    D_TESTS_DB_CORE_CHECK( (second)                        &&
                           (second->column_count() == 0u)  &&
                           (_db.get_affected_rows() == 2) );
    D_TESTS_DB_CORE_CHECK(_db.get_result() == nullptr);
    D_TESTS_DB_CORE_CHECK( (_db.get_transaction_status() == 'I') &&
                           (!_db.is_busy()) );
    D_TESTS_DB_CORE_OK(_db.consume_input());

    // parameters
    db::DBufferedResultSet computed = D_TESTS_DB_CORE_MUST(_db.exec_params(
        "SELECT $1::int + 1, $2::text IS NULL",
        std::vector<std::optional<std::string>>{ std::string("41"),
                                                 std::nullopt }));

    D_TESTS_DB_CORE_CHECK( (computed.next())             &&
                           (computed.get_int(0u) == 42)  &&
                           (computed.get_bool(1u) == true) );

    db::DBufferedResultSet named = D_TESTS_DB_CORE_MUST(_db.exec_params(
        "SELECT name FROM core_t WHERE id = $1",
        std::vector<std::string>{ "2" }));

    D_TESTS_DB_CORE_CHECK( (named.next()) &&
                           (named.get_string(0u) == "b") );
    D_TESTS_DB_CORE_FAILS(
        _db.exec_params("SELECT $1",
                        std::vector<std::string>{ std::string("a\0b", 3) }),
        query,
        D_DB_INVALID_ARGUMENT);

    // COPY
    const char rows[] = "1\tx\n2\ty\n";

    D_TESTS_DB_CORE_OK(_db.execute("CREATE TABLE copied (a int, b text)"));
    D_TESTS_DB_CORE_OK(_db.copy_in_start("COPY copied (a, b) FROM STDIN"));
    D_TESTS_DB_CORE_CHECK(_db.get_transaction_status() == 'A');
    D_TESTS_DB_CORE_OK(_db.copy_data(rows, 4u));
    D_TESTS_DB_CORE_OK(_db.copy_data(rows + 4, sizeof(rows) - 5u));
    D_TESTS_DB_CORE_CHECK( (_db.copy_end() == 2) &&
                           (_db.get_affected_rows() == 2) );
    D_TESTS_DB_CORE_OK(_db.copy_in_start("COPY copied (a, b) FROM STDIN"));
    D_TESTS_DB_CORE_OK(_db.copy_data("3\tz\n", 4u));
    D_TESTS_DB_CORE_OK(_db.copy_abort("changed our mind"));
    D_TESTS_DB_CORE_OK(_db.copy_in_start("COPY copied (a, b) FROM STDIN"));
    D_TESTS_DB_CORE_OK(_db.copy_data("x\ty\n", 4u));
    D_TESTS_DB_CORE_FAILS(_db.copy_end(),
                          query,
                          D_POSTGRES_SQLSTATE('2', '2', 'P', '0', '2'));
    D_TESTS_DB_CORE_FAILS(_db.copy_data("4\tw\n", 4u),
                          query,
                          D_POSTGRES_SQLSTATE_CONNECTION_EXCEPTION);
    D_TESTS_DB_CORE_CHECK(core::scalar(_db, "SELECT count(*) FROM copied") ==
                          2);

    // notifications
    D_TESTS_DB_CORE_OK(_db.listen("core_channel"));
    D_TESTS_DB_CORE_OK(_db.notify("core_channel", "hello"));

    const std::optional<postgres::DPgNotification> arrived =
        D_TESTS_DB_CORE_MUST(_db.get_notification());

    D_TESTS_DB_CORE_CHECK( (arrived)                               &&
                           (arrived->m_channel == "core_channel")  &&
                           (arrived->m_payload == "hello")         &&
                           (arrived->m_backend_pid == _db.get_backend_pid()) );
    D_TESTS_DB_CORE_CHECK(_db.get_notification() == std::nullopt);
    D_TESTS_DB_CORE_OK(_db.unlisten("core_channel"));
    D_TESTS_DB_CORE_OK(_db.unlisten_all());
    D_TESTS_DB_CORE_FAILS(_db.unlisten(""),
                          query,
                          D_DB_INVALID_ARGUMENT);
    D_TESTS_DB_CORE_FAILS(
        _db.notify("core_channel", std::string(8000u, 'p')),
        query,
        D_POSTGRES_SQLSTATE_INVALID_PARAMETER_VALUE);

    // large objects
    const std::string in   = "d_tests_postgres_core_lo_in.bin";
    const std::string out  = "d_tests_postgres_core_lo_out.bin";
    std::string       data;

    for (int i = 0; i < 70000; ++i)
    {
        data.push_back(static_cast<char>(i % 251));
    }

    {
        std::ofstream file(in, std::ios::binary);

        file.write(data.data(), static_cast<std::streamsize>(data.size()));
    }

    const unsigned int oid = D_TESTS_DB_CORE_MUST(_db.lo_import(in));

    D_TESTS_DB_CORE_OK(_db.lo_export(oid, out));

    {
        std::ifstream     file(out, std::ios::binary);
        const std::string back((std::istreambuf_iterator<char>(file)),
                               std::istreambuf_iterator<char>());

        D_TESTS_DB_CORE_CHECK( (oid != 0u) && (back == data) );
    }

    D_TESTS_DB_CORE_FAILS(_db.lo_export(0u, out),
                          query,
                          D_POSTGRES_SQLSTATE('4', '2', '7', '0', '4'));
    D_TESTS_DB_CORE_FAILS(_db.lo_import("d_tests_no_such_file"),
                          query,
                          D_DB_NOT_FOUND);
    D_TESTS_DB_CORE_FAILS(_db.lo_import(std::string("a\0b", 3)),
                          query,
                          D_DB_INVALID_ARGUMENT);
    D_TESTS_DB_CORE_OK(
        _db.execute("SELECT lo_unlink(" + std::to_string(oid) + ")"));
    (void)std::remove(in.c_str());
    (void)std::remove(out.c_str());
    static_assert(postgres::has_pg_large_objects_v<postgres::DPgConnection>,
                  "DPgConnection copies large objects");
#if D_ENV_CPP_FEATURE_LANG_CONCEPTS
    static_assert(postgres::concepts::postgres_large_object_connection<
                      postgres::DPgConnection>);
    static_assert(postgres::concepts::postgres_lo_import_connection<
                      postgres::DPgConnection>);
    static_assert(!postgres::concepts::postgres_large_object_connection<int>);
#endif  // D_ENV_CPP_FEATURE_LANG_CONCEPTS

    return;
}

/*
d_tests_postgres_core_pipelines
  Rows a few at a time, pipelines, and statements closed by name.
  Tests the following:
  - rows a row a result, then the statement's end, which counts them; asked
    for with nothing sent, 08000; fewer than one row refused; more than one
    by libpq's release (17)
  - where libpq has pipelines (14): statements queued and synchronized,
    their results in order - rows; a failure, its SQLSTATE and its message;
    25P02 for one skipped - nullptr at each synchronization point, the mode
    aborted until it; an operation that waits for its result, 08000; rows a
    row a result for the statement asked for; a statement after the last
    point, read once waited for, or polled for once asked for; leaving, and
    synchronizing or asking outside the mode, 08000
  - where it has none: D_DB_UNSUPPORTED, the mode off
  - a statement PREPARE made, closed by its name, and closed again; an empty
    name, or one holding a NUL, refused
  - the pipeline concepts (C++20)
*/
void d_tests_postgres_core_pipelines(
    postgres::DPgConnection& _db
)
{
    std::printf("rows a few at a time, pipelines\n");

    // the rows of a statement a row a result, then its end
    D_TESTS_DB_CORE_OK(_db.send_query("SELECT generate_series(1, 2)"));
    D_TESTS_DB_CORE_OK(_db.set_chunked_rows_mode(1));

    for (int r = 0; r < 2; ++r)
    {
        std::unique_ptr<db::DBufferedResultSet> row =
            D_TESTS_DB_CORE_MUST(_db.get_result());

        D_TESTS_DB_CORE_CHECK( (row) && (row->row_count() == 1) );
    }

    std::unique_ptr<db::DBufferedResultSet> end =
        D_TESTS_DB_CORE_MUST(_db.get_result());

    D_TESTS_DB_CORE_CHECK( (end)                        &&
                           (end->row_count() == 0)      &&
                           (end->column_count() == 1u)  &&
                           (_db.get_affected_rows() == 2) );
    D_TESTS_DB_CORE_CHECK(_db.get_result() == nullptr);
    D_TESTS_DB_CORE_FAILS(_db.set_chunked_rows_mode(1),
                          query,
                          D_POSTGRES_SQLSTATE_CONNECTION_EXCEPTION);
    D_TESTS_DB_CORE_FAILS(_db.set_chunked_rows_mode(0),
                          query,
                          D_DB_INVALID_ARGUMENT);
    D_TESTS_DB_CORE_CHECK(postgres::DPgConnection::supports_chunked_rows() ==
                          (db::face::DPostgres::client_version_number() >=
                           170000));

    if (!postgres::DPgConnection::supports_chunked_rows())
    {
        D_TESTS_DB_CORE_FAILS(_db.set_chunked_rows_mode(2),
                              query,
                              D_DB_UNSUPPORTED);
    }

    D_TESTS_DB_CORE_CHECK(_db.get_pipeline_status() ==
                          postgres::DPgPipelineStatus::off);

    if (postgres::DPgConnection::supports_pipeline())
    {
        D_TESTS_DB_CORE_OK(_db.enter_pipeline());
        D_TESTS_DB_CORE_CHECK(_db.get_pipeline_status() ==
                              postgres::DPgPipelineStatus::on);

        // a batch with a failure, and one after it
        D_TESTS_DB_CORE_OK(_db.send_query("SELECT 1"));
        D_TESTS_DB_CORE_OK(_db.send_query("SELECT * FROM no_table"));
        D_TESTS_DB_CORE_OK(_db.send_query("SELECT 2"));
        D_TESTS_DB_CORE_OK(_db.pipeline_sync());
        D_TESTS_DB_CORE_OK(_db.send_query("SELECT 3"));
        D_TESTS_DB_CORE_OK(_db.pipeline_sync());
        D_TESTS_DB_CORE_FAILS(_db.execute("SELECT 9"),
                              query,
                              D_POSTGRES_SQLSTATE_CONNECTION_EXCEPTION);
        D_TESTS_DB_CORE_CHECK(
            D_TESTS_DB_CORE_MUST(_db.get_result()) != nullptr);

        const db::DResult<std::unique_ptr<db::DBufferedResultSet>> missing =
            _db.get_result();

        D_TESTS_DB_CORE_FAILS(missing,
                              query,
                              D_POSTGRES_SQLSTATE_UNDEFINED_TABLE);
        D_TESTS_DB_CORE_CHECK( (!missing) &&
                               (missing.error().m_message.find(
                                    "no_table") != std::string::npos) );

        D_TESTS_DB_CORE_CHECK(_db.get_pipeline_status() ==
                              postgres::DPgPipelineStatus::aborted);
        D_TESTS_DB_CORE_FAILS(_db.get_result(),
                              query,
                              D_POSTGRES_SQLSTATE_IN_FAILED_SQL_TRANSACTION);
        D_TESTS_DB_CORE_CHECK(_db.get_result() == nullptr);
        D_TESTS_DB_CORE_CHECK(_db.get_pipeline_status() ==
                              postgres::DPgPipelineStatus::on);

        std::unique_ptr<db::DBufferedResultSet> third =
            D_TESTS_DB_CORE_MUST(_db.get_result());

        D_TESTS_DB_CORE_CHECK( (third)          &&
                               (third->next())  &&
                               (third->get_int(0u) == 3) );
        D_TESTS_DB_CORE_CHECK(_db.get_result() == nullptr);
        D_TESTS_DB_CORE_CHECK(_db.get_result() == nullptr);

        // a row a result, for the statement asked for
        D_TESTS_DB_CORE_OK(_db.send_query("SELECT generate_series(1, 2)"));
        D_TESTS_DB_CORE_OK(_db.send_query("SELECT generate_series(1, 2)"));
        D_TESTS_DB_CORE_OK(_db.pipeline_sync());
        D_TESTS_DB_CORE_OK(_db.set_chunked_rows_mode(1));

        std::unique_ptr<db::DBufferedResultSet> one =
            D_TESTS_DB_CORE_MUST(_db.get_result());

        D_TESTS_DB_CORE_CHECK( (one) && (one->row_count() == 1) );
        D_TESTS_DB_CORE_CHECK(
            D_TESTS_DB_CORE_MUST(_db.get_result()) != nullptr);
        D_TESTS_DB_CORE_CHECK(
            D_TESTS_DB_CORE_MUST(_db.get_result()) != nullptr);

        std::unique_ptr<db::DBufferedResultSet> both =
            D_TESTS_DB_CORE_MUST(_db.get_result());

        D_TESTS_DB_CORE_CHECK( (both) && (both->row_count() == 2) );
        D_TESTS_DB_CORE_CHECK(_db.get_result() == nullptr);

        // after the last synchronization point: waited for, then polled for
        D_TESTS_DB_CORE_OK(_db.send_query("SELECT 42"));

        std::unique_ptr<db::DBufferedResultSet> waited =
            D_TESTS_DB_CORE_MUST(_db.get_result());

        D_TESTS_DB_CORE_CHECK( (waited)          &&
                               (waited->next())  &&
                               (waited->get_int(0u) == 42) );
        D_TESTS_DB_CORE_CHECK(_db.get_result() == nullptr);
        D_TESTS_DB_CORE_OK(_db.send_query("SELECT 43"));
        D_TESTS_DB_CORE_OK(_db.pipeline_flush());

        unsigned long     waits = 0u;
        db::DResult<void> consumed;

        while ( (consumed)       &&
                (_db.is_busy())  &&
                (waits < 100000000u) )
        {
            consumed = _db.consume_input();
            ++waits;
        }

        D_TESTS_DB_CORE_OK(consumed);

        std::unique_ptr<db::DBufferedResultSet> polled =
            D_TESTS_DB_CORE_MUST(_db.get_result());

        D_TESTS_DB_CORE_CHECK( (polled)          &&
                               (polled->next())  &&
                               (polled->get_int(0u) == 43) );
        D_TESTS_DB_CORE_OK(_db.pipeline_sync());
        D_TESTS_DB_CORE_CHECK(_db.get_result() == nullptr);

        D_TESTS_DB_CORE_OK(_db.exit_pipeline());
        D_TESTS_DB_CORE_CHECK(_db.get_pipeline_status() ==
                              postgres::DPgPipelineStatus::off);
        D_TESTS_DB_CORE_FAILS(_db.pipeline_sync(),
                              query,
                              D_POSTGRES_SQLSTATE_CONNECTION_EXCEPTION);
        D_TESTS_DB_CORE_FAILS(_db.pipeline_flush(),
                              query,
                              D_POSTGRES_SQLSTATE_CONNECTION_EXCEPTION);
        D_TESTS_DB_CORE_CHECK(core::scalar(_db, "SELECT 5") == 5);
    }
    else
    {
        D_TESTS_DB_CORE_FAILS(_db.enter_pipeline(),
                              query,
                              D_DB_UNSUPPORTED);
        D_TESTS_DB_CORE_FAILS(_db.pipeline_sync(),
                              query,
                              D_DB_UNSUPPORTED);
        D_TESTS_DB_CORE_FAILS(_db.pipeline_flush(),
                              query,
                              D_DB_UNSUPPORTED);
        D_TESTS_DB_CORE_CHECK(_db.get_pipeline_status() ==
                              postgres::DPgPipelineStatus::off);
    }

    // a statement PREPARE made, closed by its name
    D_TESTS_DB_CORE_OK(_db.execute("PREPARE core_named AS SELECT 1"));
    D_TESTS_DB_CORE_OK(_db.close_prepared("core_named"));
    D_TESTS_DB_CORE_FAILS(_db.execute("EXECUTE core_named"),
                          query,
                          D_POSTGRES_SQLSTATE('2', '6', '0', '0', '0'));
    D_TESTS_DB_CORE_OK(_db.close_prepared("core_named"));
    D_TESTS_DB_CORE_FAILS(_db.close_prepared(""),
                          query,
                          D_DB_INVALID_ARGUMENT);
    D_TESTS_DB_CORE_FAILS(_db.close_prepared(std::string("a\0b", 3)),
                          query,
                          D_DB_INVALID_ARGUMENT);

    // the pipeline concepts
#if D_ENV_CPP_FEATURE_LANG_CONCEPTS
    static_assert(postgres::concepts::postgres_pipeline_connection<
                      postgres::DPgConnection>);
    static_assert(postgres::concepts::postgres_pipeline_flush_connection<
                      postgres::DPgConnection>);
    static_assert(postgres::concepts::postgres_pipelined_connection<
                      postgres::DPgConnection>);
    static_assert(!postgres::concepts::postgres_pipeline_flush_connection<int>);
#endif
    static_assert(postgres::has_pg_pipeline_v<postgres::DPgConnection>,
                  "DPgConnection has pipelines");

    return;
}

/*
d_tests_postgres_core_session
  Escaping, the server's parameters, the connection's state, the schema,
and a connection the server ends.
  Tests the following:
  - escape_literal quotes for the connection, a backslash in the E'' form;
    escape_identifier doubles a double quote; NULs refused
  - the backend's process id, the server's encoding and version
  - has_table and list_tables in the current schema
  - the last id: 0 in a session that has used no sequence
  - a connection pg_terminate_backend ends: a connection failure, the
    connection in error and its state 'U' once disconnected; reconnect
*/
void d_tests_postgres_core_session(
    postgres::DPgConnection& _db,
    const std::string& _schema
)
{
    std::printf("the session\n");

    D_TESTS_DB_CORE_CHECK(_db.escape_literal("it's") == "'it''s'");
    D_TESTS_DB_CORE_CHECK(_db.escape_literal("a\\b") == " E'a\\\\b'");
    D_TESTS_DB_CORE_CHECK(_db.escape_identifier("a\"b") == "\"a\"\"b\"");
    D_TESTS_DB_CORE_FAILS(_db.escape_literal(std::string("\0", 1)),
                          query,
                          D_DB_INVALID_ARGUMENT);
    D_TESTS_DB_CORE_CHECK( (_db.get_backend_pid() > 0) &&
                           (core::scalar(_db, "SELECT pg_backend_pid()") ==
                            _db.get_backend_pid()) );
    D_TESTS_DB_CORE_CHECK( (_db.get_parameter_status("server_encoding") ==
                            "UTF8")                                     &&
                           (_db.get_parameter_status("no_such") == "")  &&
                           (!_db.get_server_version().empty()) );
    D_TESTS_DB_CORE_CHECK( (_db.has_table("core_t") == true) &&
                           (_db.has_table("nope") == false) );
    D_TESTS_DB_CORE_CHECK(_db.list_tables() ==
                          (std::vector<std::string>{ "copied", "core_t" }));
    D_TESTS_DB_CORE_CHECK(_db.get_native_handle() != nullptr);

    postgres::DPgConnection fresh(server_config(_schema));

    D_TESTS_DB_CORE_OK(fresh.connect());
    D_TESTS_DB_CORE_CHECK(fresh.get_last_insert_id() == 0);

    // ended by the server
    postgres::DPgConnection killer(server_config(_schema));

    D_TESTS_DB_CORE_OK(killer.connect());
    D_TESTS_DB_CORE_OK(killer.execute(
        "SELECT pg_terminate_backend(" +
        std::to_string(fresh.get_backend_pid()) + ")"));
    D_TESTS_DB_CORE_FAILS_ANY(fresh.execute("SELECT 1"), connection);
    D_TESTS_DB_CORE_CHECK(fresh.get_state() == db::DConnectionState::error);
    fresh.disconnect();
    D_TESTS_DB_CORE_CHECK( (fresh.get_transaction_status() == 'U') &&
                           (fresh.get_backend_pid() == 0) );
    D_TESTS_DB_CORE_OK(fresh.reconnect());
    D_TESTS_DB_CORE_CHECK(fresh.is_connected());

    return;
}

/*
d_tests_postgres_core_tables
  What DPostgresTable adds to DDatabaseTable, on a connection whose search
path is `_schema`.
  Tests the following:
  - a table in a schema off the search path: created there, found, written,
    its name qualified; not reached unqualified
  - a commit by COPY: text holding a tab, a newline and a backslash, bytes,
    a point in time, a boolean, a double and NULLs, read back as written; a
    row that leaves its key to an identity, inserted instead and read back;
    a row the server refuses failing the whole commit, which is rolled back
  - VACUUM, VACUUM FULL, ANALYZE and REINDEX through the layer, CONCURRENTLY
    from 12; VACUUM inside a transaction refused, 25001
  - rows exchanging keys under a DEFERRABLE key: written, the key deferred
    for the updates; inside the program's transaction as well
*/
void d_tests_postgres_core_tables(
    postgres::DPgConnection& _db,
    const std::string& _schema
)
{
    using clock = std::chrono::system_clock;

    std::printf("DPostgresTable\n");

    const std::string other = _schema + "_other";
    db::DTableSchema  schema;

    D_TESTS_DB_CORE_OK(_db.execute("CREATE SCHEMA " + other));
    schema.m_table_name = "events";
    schema.m_columns    = { db::DColumnInfo("id",
                                            db::DFieldType::big_integer,
                                            false,
                                            true),
                            db::DColumnInfo("body", db::DFieldType::string),
                            db::DColumnInfo("data", db::DFieldType::binary),
                            db::DColumnInfo("at", db::DFieldType::timestamp),
                            db::DColumnInfo("flag", db::DFieldType::boolean),
                            db::DColumnInfo("n",
                                            db::DFieldType::floating_point) };

    postgres::DPostgresTable<> events(_db, schema);

    events.set_schema_name(other);
    D_TESTS_DB_CORE_CHECK( (events.get_schema_name() == other) &&
                           (events.qualified_table_name() ==
                            "\"" + other + "\".\"events\"") );
    D_TESTS_DB_CORE_OK(events.create_table());
    D_TESTS_DB_CORE_CHECK(events.exists() == true);
    D_TESTS_DB_CORE_FAILS_ANY(_db.execute_query("SELECT * FROM events"),
                              query);

    // a commit by COPY
    const clock::time_point instant =
        clock::time_point(std::chrono::seconds(86400 * 365)) +
        std::chrono::microseconds(250000);

    events.set_use_copy_on_commit(true);
    D_TESTS_DB_CORE_CHECK(events.uses_copy_on_commit());
    D_TESTS_DB_CORE_OK(events.insert_row(
        { core::big_value(1),
          core::text_value("tab\there\nnew\\line"),
          db::DValue(std::vector<re_std::uint8_t>{ 0x00u, 0x5Cu, 0xFFu }),
          db::DValue(instant),
          db::DValue(true),
          db::DValue(2.5) }));
    D_TESTS_DB_CORE_OK(events.insert_row(
        { core::big_value(2), db::DValue(), db::DValue(),
          db::DValue(), db::DValue(), db::DValue() }));
    D_TESTS_DB_CORE_OK(events.commit());
    D_TESTS_DB_CORE_CHECK( (!events.is_dirty()) &&
                           (events.row_count_remote() == 2) );

    const std::string table = "\"" + other + "\".events";

    D_TESTS_DB_CORE_CHECK(core::scalar(_db, "SELECT COUNT(*) FROM " + table +
                                            " WHERE body = E'tab\\there"
                                            "\\nnew\\\\line' AND "
                                            "data = '\\x005cff'::bytea AND "
                                            "at = TIMESTAMPTZ '1971-01-01 "
                                            "00:00:00.25+00' AND flag AND "
                                            "n = 2.5") == 1);
    D_TESTS_DB_CORE_CHECK(core::scalar(_db, "SELECT COUNT(*) FROM " + table +
                                            " WHERE id = 2 AND body IS NULL "
                                            "AND data IS NULL AND at IS NULL "
                                            "AND flag IS NULL AND n IS "
                                            "NULL") == 1);

    // a row the server refuses - its key taken behind the table's back -
    // fails the whole COPY
    D_TESTS_DB_CORE_OK(
        _db.execute("INSERT INTO " + table + " (id) VALUES (5)"));
    D_TESTS_DB_CORE_OK(events.insert_row(
        { core::big_value(3), core::text_value("ok"),
          db::DValue(), db::DValue(), db::DValue(), db::DValue() }));
    D_TESTS_DB_CORE_OK(events.insert_row(
        { core::big_value(5), core::text_value("again"),
          db::DValue(), db::DValue(), db::DValue(), db::DValue() }));
    D_TESTS_DB_CORE_FAILS(events.commit(),
                          query,
                          D_POSTGRES_SQLSTATE_UNIQUE_VIOLATION);
    D_TESTS_DB_CORE_CHECK( (events.is_dirty())               &&
                           (events.row_count_remote() == 3)  &&
                           (!_db.in_transaction())           &&
                           (_db.is_connected()) );
    D_TESTS_DB_CORE_OK(events.refresh());
    D_TESTS_DB_CORE_CHECK(events.rows() == 3u);

    // a key left to an identity: inserted, not copied
    db::DTableSchema generated;
    db::DColumnInfo  serial("id", db::DFieldType::big_integer, false, true);

    serial.m_is_auto_increment = true;
    generated.m_table_name     = "serials";
    generated.m_columns        = { serial,
                                   db::DColumnInfo("v",
                                                   db::DFieldType::integer) };

    postgres::DPostgresTable<> serials(_db, generated);

    serials.set_schema_name(other);
    D_TESTS_DB_CORE_OK(serials.create_table());
    serials.set_use_copy_on_commit(true);
    D_TESTS_DB_CORE_OK(serials.insert_row({ db::DValue(),
                                            core::int_value(4) }));
    D_TESTS_DB_CORE_OK(serials.commit());
    D_TESTS_DB_CORE_CHECK( (serials.rows() == 1u) &&
                           (core::number(serials.cell(0u, 0u)) == 1) );

    // upkeep through the layer
    D_TESTS_DB_CORE_OK(events.analyze_table());
    D_TESTS_DB_CORE_OK(events.vacuum_table());
    D_TESTS_DB_CORE_OK(events.vacuum_full_table());
    D_TESTS_DB_CORE_OK(events.reindex_table());

    if (_db.get_face().server_at_least(12u, 0u))
    {
        D_TESTS_DB_CORE_OK(events.reindex_table(true));
    }
    else
    {
        D_TESTS_DB_CORE_FAILS(events.reindex_table(true),
                              query,
                              D_DB_UNSUPPORTED);
    }

    D_TESTS_DB_CORE_OK(_db.begin_transaction());
    D_TESTS_DB_CORE_FAILS(events.vacuum_table(),
                          query,
                          D_POSTGRES_SQLSTATE_ACTIVE_SQL_TRANSACTION);
    D_TESTS_DB_CORE_OK(_db.rollback());
    D_TESTS_DB_CORE_OK(_db.execute("DROP SCHEMA " + other + " CASCADE"));
    D_TESTS_DB_CORE_CHECK(events.exists() == false);

    // rows exchanging keys under a DEFERRABLE key, deferred for the
    // updates, in the program's transaction too (no foreign key can
    // reference a deferrable one)
    D_TESTS_DB_CORE_OK(_db.execute("CREATE TABLE swapped (id integer "
                                   "PRIMARY KEY DEFERRABLE, name text)"));
    D_TESTS_DB_CORE_OK(
        _db.execute("INSERT INTO swapped VALUES (1, 'one'), (2, 'two')"));

    postgres::DPostgresTable<> exchanged(_db, std::string("swapped"));

    D_TESTS_DB_CORE_OK(exchanged.fetch_schema());
    exchanged.set_order("id");
    D_TESTS_DB_CORE_OK(exchanged.refresh());
    D_TESTS_DB_CORE_OK(
        exchanged.update_cell(0u, "id", db::DValue(re_std::int32_t(2))));
    D_TESTS_DB_CORE_OK(
        exchanged.update_cell(1u, "id", db::DValue(re_std::int32_t(1))));
    D_TESTS_DB_CORE_OK(exchanged.commit());
    D_TESTS_DB_CORE_CHECK(
        core::scalar_text(_db, "SELECT name FROM swapped WHERE id = 2") ==
        "one");

    {
        db::DTransaction<postgres::DPgConnection> work(_db);

        D_TESTS_DB_CORE_OK(work.result());
        D_TESTS_DB_CORE_OK(
            exchanged.update_cell(0u, "id", db::DValue(re_std::int32_t(1))));
        D_TESTS_DB_CORE_OK(
            exchanged.update_cell(1u, "id", db::DValue(re_std::int32_t(2))));
        D_TESTS_DB_CORE_OK(exchanged.commit());
        D_TESTS_DB_CORE_OK(work.commit());
    }

    D_TESTS_DB_CORE_CHECK(
        core::scalar_text(_db, "SELECT name FROM swapped WHERE id = 1") ==
        "one");
    D_TESTS_DB_CORE_OK(_db.execute("DROP TABLE swapped"));

    return;
}

/*
d_tests_postgres_core_support
  What the server connected and the libpq loaded have, asked at run time.
  Tests the following:
  - before connecting, nothing of the server's
  - each server feature by the server's release: JSONB, logical
    replication, partitioning and parallel query on every server the layer
    takes; the JSON path language (12), multiranges (14), MERGE (15); each
    composite with the release that completes it (15, 16)
  - pipelines by libpq's release (14), with or without a connection
  - the compile-time struct by its name, and by its former names
*/
void d_tests_postgres_core_support(
    const std::string& _schema
)
{
    std::printf("support\n");

    postgres::DPgConnection db(server_config(_schema));

    D_TESTS_DB_CORE_CHECK( (!db.supports_jsonb())  &&
                           (!db.supports_merge())  &&
                           (!db.supports_modern_sql()) );
    D_TESTS_DB_CORE_CHECK(postgres::DPgConnection::supports_pipeline() ==
                          (db::face::DPostgres::client_version_number() >=
                           140000));
    D_TESTS_DB_CORE_OK(db.connect());

    const auto at_least = [&db](unsigned _major) -> bool
    {
        return db.get_face().server_at_least(_major, 0u);
    };

    D_TESTS_DB_CORE_CHECK( (db.supports_jsonb())                        &&
                           (db.supports_logical_repl())                 &&
                           (db.supports_partitioning())                 &&
                           (db.supports_parallel_query())               &&
                           (db.supports_jsonpath() == at_least(12u))    &&
                           (db.supports_multirange() == at_least(14u))  &&
                           (db.supports_merge() == at_least(15u))       &&
                           (db.supports_modern_sql() == at_least(15u))  &&
                           (db.supports_modern_json() == at_least(16u)) );
    db.disconnect();
    D_TESTS_DB_CORE_CHECK(!db.supports_jsonb());

    // the compile-time struct, and its former names
    static_assert(std::is_same_v<postgres::DPgConnection::client_capabilities,
                                 postgres::pg_client_capabilities>,
                  "client_capabilities is the compile-time struct");
    // naming them is the test: each compiler's deprecation is quieted for
    // it, MSVC's C4996 too, which /sdl makes an error (clang-cl defines
    // _MSC_VER and takes the first branch)
#if defined(__GNUC__) || defined(__clang__)
    #pragma GCC diagnostic push
    #pragma GCC diagnostic ignored "-Wdeprecated-declarations"
#elif defined(_MSC_VER)
    #pragma warning(push)
    #pragma warning(disable : 4996)
#endif
    static_assert( (std::is_same_v<postgres::pg_type_support,
                                   postgres::pg_client_capabilities>) &&
                   (std::is_same_v<postgres::pg_feature_support,
                                   postgres::pg_client_capabilities>),
                  "the former names are the struct's");
#if defined(__GNUC__) || defined(__clang__)
    #pragma GCC diagnostic pop
#elif defined(_MSC_VER)
    #pragma warning(pop)
#endif

    return;
}

/*
d_tests_postgres_core_stubs
  Over a layer built without libpq.
  Tests the following:
  - connect fails, a connection failure with D_DB_UNSUPPORTED, and leaves
    the connection in error; the state is 'U'
  - no libpq to support pipelines
*/
void d_tests_postgres_core_stubs(void)
{
    std::printf("over the stubs\n");

    postgres::DPgConnection db(server_config(""));

    D_TESTS_DB_CORE_FAILS(db.connect(), connection, D_DB_UNSUPPORTED);
    D_TESTS_DB_CORE_CHECK( (db.get_state() == db::DConnectionState::error) &&
                           (db.get_transaction_status() == 'U') );
    D_TESTS_DB_CORE_FAILS_ANY(db.execute("SELECT 1"), connection);
    D_TESTS_DB_CORE_CHECK( (!postgres::DPgConnection::supports_pipeline()) &&
                           (!db.supports_jsonb()) );

    return;
}

}  // namespace

/*
main
  Over libpq, every group where a server answers, in a schema of the run's
own, dropped at the end; over the stubs, what the stubs report.
*/
int main(void)
{
    const bool stubs    = (db::face::DPostgres::client_version_number() == 0);
    const bool required =
        (core::setting("DJINTERP_TEST_POSTGRES_REQUIRED", "0") == "1");

    // over the stubs
    if (stubs)
    {
        d_tests_postgres_core_stubs();

        return core::summary("built without libpq");
    }

    postgres::DPgConnection setup(server_config(""));

    const db::DResult<void> reached = setup.connect();

    // a server to reach, or nothing to run against
    if (!reached)
    {
        std::printf("  no server reached (%s)\n",
                    reached.error().m_message.c_str());
        D_TESTS_DB_CORE_CHECK(!required);

        return core::summary("no server");
    }

    const std::string schema = "d_tests_core_" + std::to_string(
        std::chrono::system_clock::now().time_since_epoch().count() %
        100000000);

    D_TESTS_DB_CORE_OK(
        setup.execute("DROP SCHEMA IF EXISTS " + schema + " CASCADE"));
    D_TESTS_DB_CORE_MUST(setup.execute("CREATE SCHEMA " + schema));

    {
        postgres::DPgConnection db(server_config(schema));

        D_TESTS_DB_CORE_MUST(db.connect());
        core::queries(db, g_dialect);
        core::statements(db, g_dialect);
        core::transactions(db);
        core::errors(db, g_dialect);
        core::streams(db, g_dialect);
        core::async_operations(
            db,
            g_dialect,
            [&schema]() -> postgres::DPgConnection
            {
                return postgres::DPgConnection(server_config(schema));
            },
            [&schema]() -> postgres::DPgConnection
            {
                postgres::DPgConnectConfig wrong = server_config(schema);

                wrong.m_base.m_password = "certainly not the password";

                return postgres::DPgConnection(wrong);
            },
            true);
        core::lifetimes<postgres::DPgConnection>(
            [&schema]() {
                return postgres::DPgConnection(server_config(schema));
            });
        core::tables<db::DDatabaseTable<postgres::DPgConnection>>(
            db,
            g_dialect,
            core::table_abilities
            {
                true,
                true,
                db.get_face().server_at_least(12u, 0u)
            });
        d_tests_postgres_core_configuring(schema);
        d_tests_postgres_core_support(schema);
        d_tests_postgres_core_transactions(db);
        d_tests_postgres_core_protocol(db);
        d_tests_postgres_core_pipelines(db);
        d_tests_postgres_core_session(db, schema);
        d_tests_postgres_core_tables(db, schema);
    }

    D_TESTS_DB_CORE_OK(setup.execute("DROP SCHEMA " + schema + " CASCADE"));

    return core::summary("PostgreSQL " + setup.get_server_version() +
                         ", libpq " +
                         std::to_string(
                             db::face::DPostgres::client_version_number()));
}

#else

/*
main
  Below C++17 core/db is absent, and there is nothing to test.
*/
int main(void)
{
    std::printf("core/db is absent below C++17\n");

    return 0;
}


#endif  // D_ENV_LANG_IS_CPP17_OR_HIGHER
