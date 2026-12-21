/*******************************************************************************
* djinterp [db]                                                   t_database.cpp
*
*   core/db's vocabulary and utilities, database.hpp's, which every vendor
* shares and no server is needed for: failures and the refusals, the
* configuration's defaults, connection strings in each form, read and
* written, quoting and escaping, values as text, names, and the connection
* pool over stand-in connections. The vendors'
* harnesses (t_sqlite_core.cpp, t_mariadb_core.cpp, t_postgres_core.cpp)
* test the connections.
*   Below C++17 core/db compiles to nothing, and so does this test.
*
*   Build: compile src/djinterp/modules/db/cpp/database.cpp and this file as
* C++17 or later, with c/db/db_common.c as C - the database CI scripts do, at
* each level from C++17.
*
*
* requires:  C++98 <--> C++26
* path:      /tests/unintegrated/cpp/db/t_database.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.10.16
*                                                            revised: 2026.12.21
*******************************************************************************/
// djinterp
#include "../../../../inc/djinterp/env/env.h"  // D_ENV_LANG_IS_CPP17_OR_HIGHER
// std
#include <cstdio>  // std::printf

#if D_ENV_LANG_IS_CPP17_OR_HIGHER

// std
#include <chrono>     // std::chrono::system_clock, milliseconds, seconds
#include <cmath>      // std::isnan, std::isinf
#include <cstdlib>    // std::exit
#include <limits>     // std::numeric_limits
#include <memory>     // std::unique_ptr, std::make_unique
#include <stdexcept>  // std::out_of_range
#include <string>     // std::string
#include <thread>     // std::this_thread::sleep_for
#include <utility>    // std::move
#include <variant>    // std::get
#include <vector>     // std::vector
// djinterp
#include "../../../../inc/djinterp/modules/db/cpp/database.hpp"  // under test


namespace db = djinterp::db;

namespace
{

int g_checks   = 0;
int g_failures = 0;

/*
d_tests_database_expect
  Counts one check, and prints it when it fails.
*/
void d_tests_database_expect(
    bool        _ok,
    const char* _what,
    int         _line
)
{
    ++g_checks;

    // report a failure with what was being checked, and where
    if (!_ok)
    {
        ++g_failures;
        std::printf("  FAIL line %d: %s\n", _line, _what);
    }

    return;
}

}  // namespace

// D_TESTS_DATABASE_CHECK
//   macro: records one check with its source text and line, which only the
// preprocessor can supply.
#define D_TESTS_DATABASE_CHECK(_cond)                                         \
    d_tests_database_expect((_cond), #_cond, __LINE__)

// D_TESTS_DATABASE_OK
//   macro: records a check that an operation succeeded, the failure's message
// printed where it did not.
#define D_TESTS_DATABASE_OK(_result)                                          \
    d_tests_database_succeeds((_result), #_result, __LINE__)

// D_TESTS_DATABASE_FAILS
//   macro: records a check that an operation failed with the kind and code
// named.
#define D_TESTS_DATABASE_FAILS(_result, _kind, _code)                         \
    d_tests_database_fails((_result),                                         \
                           ::djinterp::db::DFailureKind::_kind,               \
                           (_code),                                           \
                           #_result " fails, " #_kind ", " #_code,            \
                           __LINE__)

// D_TESTS_DATABASE_MUST
//   macro: the value of an operation the checks after it rest on; a failure
// is counted and printed, and ends the test.
#define D_TESTS_DATABASE_MUST(_result)                                        \
    d_tests_database_must((_result), #_result, __LINE__)

namespace
{

/*
d_tests_database_succeeds
  Counts one check that _result holds a value, and prints the failure where
it does not.
*/
template<typename Type>
void d_tests_database_succeeds(
    const db::DResult<Type>& _result,
    const char*              _what,
    int                      _line
)
{
    d_tests_database_expect(static_cast<bool>(_result), _what, _line);

    // what failed, in the failure's words
    if (!_result)
    {
        std::printf("    %s\n", _result.error().m_message.c_str());
    }

    return;
}

/*
d_tests_database_fails
  Counts one check that _result is a failure of _kind and _code.
*/
template<typename Type>
void d_tests_database_fails(
    const db::DResult<Type>& _result,
    db::DFailureKind         _kind,
    int                      _code,
    const char*              _what,
    int                      _line
)
{
    d_tests_database_expect( (!_result)                         &&
                             (_result.error().m_kind == _kind)  &&
                             (_result.error().m_code == _code),
                             _what,
                             _line );

    return;
}

/*
d_tests_database_must
  The value of _result, counted as one check; a failure is printed and ends
the test, the checks after it resting on the value.
*/
template<typename Type>
Type d_tests_database_must(
    db::DResult<Type> _result,
    const char*       _what,
    int               _line
)
{
    d_tests_database_expect(static_cast<bool>(_result), _what, _line);

    // nothing after it can be checked
    if (!_result)
    {
        std::printf("    %s\n%d checks, %d failed: stopped at line %d\n",
                    _result.error().m_message.c_str(),
                    g_checks,
                    g_failures,
                    _line);
        std::exit(1);
    }

    return std::move(*_result);
}

/*
d_tests_database_failures
  db_failure.hpp's failure and its guard, and the refusals of text a NUL
would cut short.
  Tests the following:
  - a failure keeps its kind, its code and its message; a DResult holds a
    value or a failure, and compares to a value as std::expected does; two
    failures are equal where their kinds, codes and messages are
  - the guard throws the standard exception it names, with its words, where
    exceptions are on
  - refuse_nul fails with a query failure, and refuse_nul_setting with a
    connection failure, each D_DB_INVALID_ARGUMENT, naming the operation and
    what was refused; text without a NUL passes
*/
void d_tests_database_failures(void)
{
    std::printf("failures and refusals\n");

    const db::DResult<int> held(42);
    const db::DResult<int> failed =
        db::internal::fail(db::DFailureKind::query, 42, "q");
    const db::DFailure     same{ db::DFailureKind::query, 42, "q" };
    const db::DFailure     other{ db::DFailureKind::connection, 42, "q" };

    D_TESTS_DATABASE_CHECK( (held)        &&
                            (held == 42)  &&
                            (held != 41) );
    D_TESTS_DATABASE_CHECK( (!failed)                          &&
                            (failed.error().m_kind ==
                             db::DFailureKind::query)          &&
                            (failed.error().m_code == 42)      &&
                            (failed.error().m_message == "q")  &&
                            (failed != 42) );
    D_TESTS_DATABASE_CHECK( (failed.error() == same) &&
                            (failed.error() != other) );

#if (D_ENV_CPP98_HAS_EXCEPTION == 1)
    bool guarded = false;

    try
    {
        db::internal::broken_precondition(db::DPrecondition::out_of_range,
                                          "guard: past");
    }
    catch (const std::out_of_range& e)
    {
        guarded = (std::string(e.what()) == "guard: past");
    }

    D_TESTS_DATABASE_CHECK(guarded);
#endif  // D_ENV_CPP98_HAS_EXCEPTION

    D_TESTS_DATABASE_FAILS(
        db::internal::refuse_nul(std::string("a\0b", 3), "op", "the name"),
        query,
        D_DB_INVALID_ARGUMENT);
    D_TESTS_DATABASE_FAILS(
        db::internal::refuse_nul_setting(std::string("\0", 1), "op", "host"),
        connection,
        D_DB_INVALID_ARGUMENT);

    const db::DResult<void> refused =
        db::internal::refuse_nul(std::string("x\0", 2), "execute", "the SQL");

    D_TESTS_DATABASE_CHECK( (!refused) &&
                            (refused.error().m_message ==
                             "execute: the SQL holds a NUL character") );
    D_TESTS_DATABASE_OK(db::internal::refuse_nul("plain", "op"));
    D_TESTS_DATABASE_OK(
        db::internal::refuse_nul_setting("plain", "op", "host"));

    return;
}

/*
d_tests_database_configuration
  DConnectionConfig's defaults.
  Tests the following:
  - localhost, the vendor's port, no database or user or password
  - a 30-second connect timeout; no read or write timeout
  - no automatic reconnection, no TLS asked for, verification when it is,
    16 MiB packets, and no custom options
*/
void d_tests_database_configuration(void)
{
    std::printf("configuration\n");

    const db::DConnectionConfig config;

    D_TESTS_DATABASE_CHECK( (config.m_host == "localhost")  &&
                            (config.m_port == 0u)           &&
                            (config.m_database.empty())     &&
                            (config.m_username.empty())     &&
                            (config.m_password.empty()) );
    D_TESTS_DATABASE_CHECK( (!config.m_charset)  &&
                            (!config.m_schema)   &&
                            (!config.m_ssl_ca) );
    D_TESTS_DATABASE_CHECK(config.m_connect_timeout ==
                           std::chrono::seconds(30));
    D_TESTS_DATABASE_CHECK( (config.m_read_timeout.count() == 0) &&
                            (config.m_write_timeout.count() == 0) );
    D_TESTS_DATABASE_CHECK( (!config.m_auto_reconnect)  &&
                            (!config.m_enable_ssl)      &&
                            (config.m_verify_ssl) );
    D_TESTS_DATABASE_CHECK(config.m_max_packet_size == 16u * 1024u * 1024u);
    D_TESTS_DATABASE_CHECK(config.m_custom_options.empty());

    return;
}

/*
d_tests_database_uris
  parse_connection_string's URI form.
  Tests the following:
  - user, password, host, port and database, percent-decoded; an IPv6 host
    in brackets; the query's pairs as keywords, sslmode among them
  - the scheme in custom_options, under "scheme"; a key no field has there
  - a host list kept whole, ports and all; an empty host
  - SQLite's file after `sqlite://`, `sqlite:` or `sqlite::memory:`
  - a URI without `//`, an unclosed bracket, a bad port, a pair without
    `=` and a malformed escape, each a connection failure,
    D_DB_INVALID_ARGUMENT
*/
void d_tests_database_uris(void)
{
    std::printf("connection strings: URIs\n");

    const db::DConnectionConfig full = D_TESTS_DATABASE_MUST(
        db::parse_connection_string(
            "postgresql://me:p%40ss@[::1]:5433/app%20db?sslmode=require&"
            "application_name=x"));

    D_TESTS_DATABASE_CHECK( (full.m_host == "::1")         &&
                            (full.m_port == 5433u)         &&
                            (full.m_database == "app db")  &&
                            (full.m_username == "me")      &&
                            (full.m_password == "p@ss") );
    D_TESTS_DATABASE_CHECK( (full.m_enable_ssl) &&
                            (!full.m_verify_ssl) );
    D_TESTS_DATABASE_CHECK( (full.m_custom_options.at("scheme") ==
                             "postgresql") &&
                            (full.m_custom_options.at("application_name") ==
                             "x") );

    const db::DConnectionConfig listed = D_TESTS_DATABASE_MUST(
        db::parse_connection_string("postgresql://h1:5432,h2:5433/db"));

    D_TESTS_DATABASE_CHECK( (listed.m_host == "h1:5432,h2:5433") &&
                            (listed.m_database == "db") );

    const db::DConnectionConfig local =
        D_TESTS_DATABASE_MUST(db::parse_connection_string("postgresql:///db"));

    D_TESTS_DATABASE_CHECK( (local.m_host.empty()) &&
                            (local.m_database == "db") );

    const db::DConnectionConfig mysql = D_TESTS_DATABASE_MUST(
        db::parse_connection_string("mysql://root@db.example"));

    D_TESTS_DATABASE_CHECK( (mysql.m_host == "db.example")  &&
                            (mysql.m_port == 0u)            &&
                            (mysql.m_username == "root")    &&
                            (mysql.m_database.empty()) );
    D_TESTS_DATABASE_CHECK(
        D_TESTS_DATABASE_MUST(db::parse_connection_string(
            "sqlite:///data/app.db")).m_database == "/data/app.db");
    D_TESTS_DATABASE_CHECK(
        D_TESTS_DATABASE_MUST(db::parse_connection_string(
            "sqlite::memory:")).m_database == ":memory:");
    D_TESTS_DATABASE_CHECK(
        D_TESTS_DATABASE_MUST(db::parse_connection_string(
            "sqlite:relative.db")).m_database == "relative.db");

    D_TESTS_DATABASE_FAILS(db::parse_connection_string("postgresql:db"),
                           connection,
                           D_DB_INVALID_ARGUMENT);
    D_TESTS_DATABASE_FAILS(db::parse_connection_string("postgresql://[::1"),
                           connection,
                           D_DB_INVALID_ARGUMENT);
    D_TESTS_DATABASE_FAILS(db::parse_connection_string("mysql://h:70000/"),
                           connection,
                           D_DB_INVALID_ARGUMENT);
    D_TESTS_DATABASE_FAILS(db::parse_connection_string("mysql://h/d?x"),
                           connection,
                           D_DB_INVALID_ARGUMENT);
    D_TESTS_DATABASE_FAILS(db::parse_connection_string("mysql://h/%zz"),
                           connection,
                           D_DB_INVALID_ARGUMENT);

    return;
}

/*
d_tests_database_keywords
  parse_connection_string's keyword forms, and build_connection_string.
  Tests the following:
  - libpq's: pairs separated by spaces, single quotes around a value with
    spaces, `\` escaping a quote or a backslash; keys in any ASCII case
  - ODBC's: pairs separated by semicolons, ODBC's names for the fields,
    and a key no field has kept as written
  - sslmode, the files, connect_timeout, charset and schema by every name
  - an unterminated quote, a pair without `=`, an unknown sslmode and a
    port that is no number, each a connection failure, D_DB_INVALID_ARGUMENT
  - a built string reads back as the same connection, quoting what needs
    it; the charset written as client_encoding; a default timeout left out
*/
void d_tests_database_keywords(void)
{
    std::printf("connection strings: keywords\n");

    const db::DConnectionConfig libpq = D_TESTS_DATABASE_MUST(
        db::parse_connection_string(
            "Host=db port=5432 dbname='my db' user=me password='it\\'s \\\\' "
            "sslmode=verify-ca sslrootcert=/ca.pem connect_timeout=7 "
            "client_encoding=UTF8 search_path=app"));

    D_TESTS_DATABASE_CHECK( (libpq.m_host == "db")         &&
                            (libpq.m_port == 5432u)        &&
                            (libpq.m_database == "my db")  &&
                            (libpq.m_username == "me")     &&
                            (libpq.m_password == "it's \\") );
    D_TESTS_DATABASE_CHECK( (libpq.m_enable_ssl)  &&
                            (libpq.m_verify_ssl)  &&
                            (libpq.m_ssl_ca == std::string("/ca.pem")) );
    D_TESTS_DATABASE_CHECK(libpq.m_connect_timeout == std::chrono::seconds(7));
    D_TESTS_DATABASE_CHECK( (libpq.m_charset == std::string("UTF8")) &&
                            (libpq.m_schema == std::string("app")) );

    const db::DConnectionConfig odbc = D_TESTS_DATABASE_MUST(
        db::parse_connection_string(
            "Server=db;Database=app;Uid=me;Pwd=secret;Port=1433;Driver=x"));

    D_TESTS_DATABASE_CHECK( (odbc.m_host == "db")          &&
                            (odbc.m_database == "app")     &&
                            (odbc.m_username == "me")      &&
                            (odbc.m_password == "secret")  &&
                            (odbc.m_port == 1433u) );
    D_TESTS_DATABASE_CHECK(odbc.m_custom_options.at("Driver") == "x");

    D_TESTS_DATABASE_FAILS(db::parse_connection_string("host='db"),
                           connection,
                           D_DB_INVALID_ARGUMENT);
    D_TESTS_DATABASE_FAILS(db::parse_connection_string("host=db port"),
                           connection,
                           D_DB_INVALID_ARGUMENT);
    D_TESTS_DATABASE_FAILS(db::parse_connection_string("sslmode=sometimes"),
                           connection,
                           D_DB_INVALID_ARGUMENT);
    D_TESTS_DATABASE_FAILS(db::parse_connection_string("port=x"),
                           connection,
                           D_DB_INVALID_ARGUMENT);

    db::DConnectionConfig made;

    made.m_host                          = "db.example";
    made.m_port                          = 6432u;
    made.m_database                      = "with space";
    made.m_username                      = "o'brien";
    made.m_password                      = "back\\slash";
    made.m_charset                       = "LATIN1";
    made.m_enable_ssl                    = true;
    made.m_verify_ssl                    = false;
    made.m_custom_options["application_name"] = "t";

    const std::string           built = db::build_connection_string(made);
    const db::DConnectionConfig again =
        D_TESTS_DATABASE_MUST(db::parse_connection_string(built));

    D_TESTS_DATABASE_CHECK(built.find("client_encoding=LATIN1") !=
                           std::string::npos);
    D_TESTS_DATABASE_CHECK(built.find("connect_timeout") ==
                           std::string::npos);
    D_TESTS_DATABASE_CHECK( (again.m_host == made.m_host)          &&
                            (again.m_port == made.m_port)          &&
                            (again.m_database == made.m_database)  &&
                            (again.m_username == made.m_username)  &&
                            (again.m_password == made.m_password)  &&
                            (again.m_charset == made.m_charset)    &&
                            (again.m_enable_ssl)                   &&
                            (!again.m_verify_ssl)                  &&
                            (again.m_custom_options == made.m_custom_options) );

    return;
}

/*
d_tests_database_quoting
  escape_string and quote_identifier.
  Tests the following:
  - a quote doubled in a literal; nothing else changed
  - backticks for MySQL and MariaDB, brackets for SQL Server, double quotes
    for PostgreSQL, SQLite and the rest, the quote inside doubled
  - text or a name holding a NUL, a query failure, D_DB_INVALID_ARGUMENT
*/
void d_tests_database_quoting(void)
{
    std::printf("quoting and escaping\n");

    D_TESTS_DATABASE_CHECK(db::escape_string("it's") == "it''s");
    D_TESTS_DATABASE_CHECK(db::escape_string("a\\b") == "a\\b");
    D_TESTS_DATABASE_CHECK(
        db::quote_identifier("a`b", db::DDatabaseType::mysql) == "`a``b`");
    D_TESTS_DATABASE_CHECK(
        db::quote_identifier("t", db::DDatabaseType::mariadb) == "`t`");
    D_TESTS_DATABASE_CHECK(
        db::quote_identifier("a]b", db::DDatabaseType::mssql) == "[a]]b]");
    D_TESTS_DATABASE_CHECK(
        db::quote_identifier("a\"b", db::DDatabaseType::postgresql) ==
        "\"a\"\"b\"");
    D_TESTS_DATABASE_CHECK(
        db::quote_identifier("t", db::DDatabaseType::sqlite) == "\"t\"");
    D_TESTS_DATABASE_FAILS(db::escape_string(std::string("\0", 1)),
                           query,
                           D_DB_INVALID_ARGUMENT);
    D_TESTS_DATABASE_FAILS(
        db::quote_identifier(std::string("a\0", 2),
                             db::DDatabaseType::sqlite),
        query,
        D_DB_INVALID_ARGUMENT);

    return;
}

/*
d_tests_database_values
  value_to_string and string_to_value.
  Tests the following:
  - NULL, booleans, integers, doubles in the fewest digits that read back
    (NaN and the infinities by name), text, bytes in hexadecimal, and a
    point in time as its UTC date and time, a fraction without trailing
    zeros
  - each type read back, booleans by PostgreSQL's words, bytes after `\x`
    or `0x`, a time with `T`, `Z` or an offset, a date alone its midnight
  - an integer too big for `integer` but not for `big_integer`; text that is
    no value of the type, a conversion failure with D_DB_MISMATCH
  - decimal text kept exactly
*/
void d_tests_database_values(void)
{
    using clock = std::chrono::system_clock;

    std::printf("values as text\n");

    D_TESTS_DATABASE_CHECK(db::value_to_string(db::DValue()) == "NULL");
    D_TESTS_DATABASE_CHECK(db::value_to_string(db::DValue(true)) == "true");
    D_TESTS_DATABASE_CHECK(db::value_to_string(db::DValue(
                               static_cast<re_std::int64_t>(-42))) == "-42");
    D_TESTS_DATABASE_CHECK(db::value_to_string(db::DValue(0.1)) == "0.1");
    D_TESTS_DATABASE_CHECK(
        db::value_to_string(db::DValue(
            std::numeric_limits<double>::quiet_NaN())) == "NaN");
    D_TESTS_DATABASE_CHECK(
        db::value_to_string(db::DValue(
            -std::numeric_limits<double>::infinity())) == "-Infinity");
    D_TESTS_DATABASE_CHECK(db::value_to_string(db::DValue(
                               std::string("text"))) == "text");
    D_TESTS_DATABASE_CHECK(
        db::value_to_string(db::DValue(std::vector<re_std::uint8_t>{
            0x00u, 0xABu })) == "00ab");

    const clock::time_point instant =
        clock::time_point(std::chrono::seconds(1792148096)) +
        std::chrono::milliseconds(500);

    D_TESTS_DATABASE_CHECK(db::value_to_string(db::DValue(instant)) ==
                           "2026-10-16 10:54:56.5");

    // reading back
    D_TESTS_DATABASE_CHECK(
        db::string_to_value("anything", db::DFieldType::null) ==
        db::DValue());
    D_TESTS_DATABASE_CHECK(
        db::string_to_value("Yes", db::DFieldType::boolean) ==
        db::DValue(true));
    D_TESTS_DATABASE_CHECK(
        db::string_to_value("off", db::DFieldType::boolean) ==
        db::DValue(false));
    D_TESTS_DATABASE_CHECK(
        db::string_to_value("-17", db::DFieldType::integer) ==
        db::DValue(static_cast<re_std::int32_t>(-17)));
    D_TESTS_DATABASE_CHECK(
        db::string_to_value("2147483648", db::DFieldType::big_integer) ==
        db::DValue(static_cast<re_std::int64_t>(2147483648LL)));
    D_TESTS_DATABASE_CHECK(std::isinf(std::get<double>(D_TESTS_DATABASE_MUST(
                               db::string_to_value(
                                   "Infinity",
                                   db::DFieldType::floating_point)))));
    D_TESTS_DATABASE_CHECK(
        db::string_to_value("\\x00ff", db::DFieldType::binary) ==
        db::DValue(std::vector<re_std::uint8_t>{ 0x00u, 0xFFu }));
    D_TESTS_DATABASE_CHECK(
        db::string_to_value("0xAB", db::DFieldType::binary) ==
        db::DValue(std::vector<re_std::uint8_t>{ 0xABu }));
    D_TESTS_DATABASE_CHECK(
        db::string_to_value("2026-10-16T12:54:56.5+02:00",
                            db::DFieldType::timestamp) ==
        db::DValue(instant));
    D_TESTS_DATABASE_CHECK(
        db::string_to_value("2026-10-16 10:54:56.500Z",
                            db::DFieldType::datetime) ==
        db::DValue(instant));
    D_TESTS_DATABASE_CHECK(
        db::string_to_value("2026-10-16 02:54:56.5-0800",
                            db::DFieldType::timestamp) ==
        db::DValue(instant));
    D_TESTS_DATABASE_CHECK(
        db::value_to_string(D_TESTS_DATABASE_MUST(db::string_to_value(
            "2026-10-16", db::DFieldType::date))) == "2026-10-16 00:00:00");
    D_TESTS_DATABASE_CHECK(
        db::string_to_value("12.50", db::DFieldType::decimal) ==
        db::DValue(std::string("12.50")));

    D_TESTS_DATABASE_FAILS(
        db::string_to_value("2147483648", db::DFieldType::integer),
        conversion,
        D_DB_MISMATCH);
    D_TESTS_DATABASE_FAILS(
        db::string_to_value("ten", db::DFieldType::big_integer),
        conversion,
        D_DB_MISMATCH);
    D_TESTS_DATABASE_FAILS(
        db::string_to_value("maybe", db::DFieldType::boolean),
        conversion,
        D_DB_MISMATCH);
    D_TESTS_DATABASE_FAILS(
        db::string_to_value("2026-13-01", db::DFieldType::date),
        conversion,
        D_DB_MISMATCH);

    return;
}

/*
d_tests_database_names
  get_type_name and get_field_type_name.
  Tests the following:
  - the vendors' display names, "unknown" for none
  - the field types' enumerator names
*/
void d_tests_database_names(void)
{
    std::printf("names\n");

    D_TESTS_DATABASE_CHECK(db::get_type_name(db::DDatabaseType::postgresql) ==
                           "PostgreSQL");
    D_TESTS_DATABASE_CHECK(db::get_type_name(db::DDatabaseType::sqlite) ==
                           "SQLite");
    D_TESTS_DATABASE_CHECK(db::get_type_name(db::DDatabaseType::unknown) ==
                           "unknown");
    D_TESTS_DATABASE_CHECK(
        db::get_field_type_name(db::DFieldType::big_integer) ==
        "big_integer");
    D_TESTS_DATABASE_CHECK(db::get_field_type_name(db::DFieldType::boolean) ==
                           "boolean");

    return;
}

// pool_counts
//   struct: what the stand-in connections of one pool were asked, and how
// they answer.
struct pool_counts
{
    int         made        = 0;
    int         pings       = 0;
    int         queries     = 0;
    bool        ping_answer = true;
    bool        query_fails = false;
    std::string last_query;
};

// pool_conn
//   class: a connection a pool can lend, which connects and answers a ping
// as its counts say.
class pool_conn
{
public:
    explicit pool_conn(
        pool_counts& _counts
    )
        : m_counts(&_counts),
          m_id(++_counts.made),
          m_connected(false)
    {}

    db::DResult<void> connect()
    {
        m_connected = true;

        return db::DResult<void>();
    }

    bool ping()
    {
        ++m_counts->pings;

        return m_counts->ping_answer;
    }

    int id() const noexcept
    {
        return m_id;
    }

    bool connected() const noexcept
    {
        return m_connected;
    }

protected:
    pool_counts* m_counts;

private:
    int  m_id;
    bool m_connected;
};

// pool_query_conn
//   class: a pool_conn that runs statements too, so that a pool checks it
// with its validation_query.
class pool_query_conn : public pool_conn
{
public:
    explicit pool_query_conn(
        pool_counts& _counts
    )
        : pool_conn(_counts)
    {}

    db::DResult<void> execute(
        const std::string& _query
    )
    {
        ++m_counts->queries;
        m_counts->last_query = _query;

        // a statement the counts say fails, fails as a connection's would
        if (m_counts->query_fails)
        {
            return db::internal::fail(db::DFailureKind::query, 1, "refused");
        }

        return db::DResult<void>();
    }
};

// pool_factory
//   function: a factory of stand-in connections over one set of counts.
template<typename Connection>
std::function<std::unique_ptr<Connection>()>
pool_factory(
    pool_counts& _counts
)
{
    pool_counts* counts = &_counts;

    return [counts]()
    {
        return std::make_unique<Connection>(*counts);
    };
}

// pool_settings
//   function: a DPoolConfig with the sizes and durations given, and no
// checks.
db::DPoolConfig pool_settings(
    std::size_t               _min,
    std::size_t               _max,
    std::chrono::milliseconds _idle_timeout,
    std::chrono::milliseconds _max_lifetime
)
{
    db::DPoolConfig config;

    config.m_min_connections = _min;
    config.m_max_connections = _max;
    config.m_idle_timeout    = _idle_timeout;
    config.m_max_lifetime    = _max_lifetime;

    return config;
}

/*
d_tests_database_pool
  DConnectionPool over stand-in connections.
  Tests the following:
  - the minimum is made and connected up front; a lent connection goes back
    idle; the pool lends the one that came back last, and refuses to go
    past its maximum, a connection failure; it never waits
  - idle_timeout retires idle connections, the longest waiting first, down
    to the minimum, when the pool next lends; max_lifetime retires one when
    it comes back; durations of 0 retire nothing
  - validate_on_acquire checks a connection by validation_query where the
    connection runs statements, replacing one that fails, and by a ping
    where it does not
*/
void d_tests_database_pool(void)
{
    std::printf("connection pool\n");

    const std::chrono::milliseconds none(0);
    const std::chrono::milliseconds instant(1);
    const std::chrono::milliseconds wait(20);

    // the minimum up front, the last one back lent first, the maximum
    {
        pool_counts                    counts;
        db::DConnectionPool<pool_conn> pool(pool_factory<pool_conn>(counts),
                                            pool_settings(2, 3, none, none));

        D_TESTS_DATABASE_OK(pool.result());
        D_TESTS_DATABASE_CHECK( (counts.made == 2)              &&
                                (pool.idle_connections() == 2)  &&
                                (pool.active_connections() == 0) );
        {
            auto a = D_TESTS_DATABASE_MUST(pool.acquire());
            auto b = D_TESTS_DATABASE_MUST(pool.acquire());
            auto c = D_TESTS_DATABASE_MUST(pool.acquire());

            D_TESTS_DATABASE_CHECK( (a->connected())                  &&
                                    (pool.active_connections() == 3)  &&
                                    (pool.idle_connections() == 0)    &&
                                    (counts.made == 3) );
            D_TESTS_DATABASE_FAILS(pool.acquire(), connection, 0);
            D_TESTS_DATABASE_CHECK(pool.waiting_requests() == 0);

            b.release();
            D_TESTS_DATABASE_CHECK(
                D_TESTS_DATABASE_MUST(pool.acquire())->id() == 1);
        }

        D_TESTS_DATABASE_CHECK( (pool.idle_connections() == 3) &&
                                (pool.total_connections() == 3) );
    }

    // idle_timeout: the longest waiting retired first, down to the minimum
    {
        pool_counts                    counts;
        db::DConnectionPool<pool_conn> pool(
            pool_factory<pool_conn>(counts),
            pool_settings(1, 3, instant, none));
        {
            auto a = D_TESTS_DATABASE_MUST(pool.acquire());
            auto b = D_TESTS_DATABASE_MUST(pool.acquire());
            auto c = D_TESTS_DATABASE_MUST(pool.acquire());

            a.release();
            b.release();
            c.release();
        }
        std::this_thread::sleep_for(wait);

        auto kept = D_TESTS_DATABASE_MUST(pool.acquire());

        D_TESTS_DATABASE_CHECK( (kept->id() == 3)                &&
                                (pool.idle_connections() == 0)   &&
                                (pool.total_connections() == 1)  &&
                                (counts.made == 3) );
    }

    // max_lifetime: retired when it comes back, and replaced when asked
    {
        pool_counts                    counts;
        db::DConnectionPool<pool_conn> pool(
            pool_factory<pool_conn>(counts),
            pool_settings(0, 2, none, instant));
        {
            auto a = D_TESTS_DATABASE_MUST(pool.acquire());

            std::this_thread::sleep_for(wait);
        }

        D_TESTS_DATABASE_CHECK( (pool.total_connections() == 0) &&
                                (D_TESTS_DATABASE_MUST(
                                     pool.acquire())->id() == 2) );
    }

    // durations of 0: nothing retired, however long
    {
        pool_counts                    counts;
        db::DConnectionPool<pool_conn> pool(
            pool_factory<pool_conn>(counts),
            pool_settings(0, 2, none, none));
        {
            auto a = D_TESTS_DATABASE_MUST(pool.acquire());
            auto b = D_TESTS_DATABASE_MUST(pool.acquire());
        }
        std::this_thread::sleep_for(wait);

        D_TESTS_DATABASE_CHECK( (D_TESTS_DATABASE_MUST(
                                     pool.acquire())->id() == 1) &&
                                (pool.idle_connections() == 1) );
    }

    // validation_query where the connection runs statements, ping elsewhere
    {
        pool_counts     counts;
        db::DPoolConfig config = pool_settings(1, 2, none, none);

        config.m_validate_on_acquire = true;
        config.m_validation_query    = "SELECT 1";

        db::DConnectionPool<pool_query_conn> pool(
            pool_factory<pool_query_conn>(counts),
            config);

        D_TESTS_DATABASE_CHECK( (D_TESTS_DATABASE_MUST(
                                     pool.acquire())->id() == 1)   &&
                                (counts.queries == 1)              &&
                                (counts.last_query == "SELECT 1")  &&
                                (counts.pings == 0) );

        counts.query_fails = true;
        D_TESTS_DATABASE_CHECK( (D_TESTS_DATABASE_MUST(
                                     pool.acquire())->id() == 2) &&
                                (counts.made == 2) );

        pool_counts                    pinged;
        db::DConnectionPool<pool_conn> plain(pool_factory<pool_conn>(pinged),
                                             config);

        D_TESTS_DATABASE_CHECK( (D_TESTS_DATABASE_MUST(
                                     plain.acquire())->id() == 1) &&
                                (pinged.pings == 1) );
    }

    return;
}

}  // namespace

/*
main
  Every group, then the count.
*/
int main(void)
{
    d_tests_database_failures();
    d_tests_database_configuration();
    d_tests_database_uris();
    d_tests_database_keywords();
    d_tests_database_quoting();
    d_tests_database_values();
    d_tests_database_names();
    d_tests_database_pool();

    std::printf("%d checks, %d failed (core/db, as C++ %ld)\n",
                g_checks,
                g_failures,
                static_cast<long>(__cplusplus));

    return (g_failures == 0) ? 0 : 1;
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
