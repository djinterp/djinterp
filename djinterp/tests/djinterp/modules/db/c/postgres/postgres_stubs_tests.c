/*******************************************************************************
* djinterp [db]                                           postgres_stubs_tests.c
*
*   The PostgreSQL layer built without libpq (D_CFG_POSTGRES 0): every function
* answers as such a build must - D_DB_UNSUPPORTED, or false, 0 or NULL where
* it cannot fail - writes the answers it promises even on failure, and
* leaves every other output alone. The three functions that read results
* need no library and work as they always do. Building and linking it at all
* proves the stubs need neither libpq-fe.h nor a library.
*
*   Build: CMake's c_postgres_stubs_tests, or scripts/ci/check_db_postgres.sh,
* given `stubs`. By hand, from the repo root, at any language level from C99:
* this file and its runner, postgres_stubs_tests_runner.c in the CMake leaf
* (build/cmake/config/testing/djinterp/modules/db/c/postgres/), with DTest's C
* face (src/djinterp/modules/test/c/test_suite.c), db_*.c and the layer's
* sources, and -Iinc -Itests/djinterp/modules/db/c/postgres -DD_CFG_POSTGRES=0,
* linking nothing else.
*
*
* requires:  C17
* path:      /tests/djinterp/modules/db/c/postgres/postgres_stubs_tests.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.10.13
*                                                            revised: 2026.12.29
*******************************************************************************/
#include "./postgres_stubs_tests.h"  // corresponding header
// std
#include <string.h>  // memcpy, memset, strcmp, strlen, strstr
// djinterp
#include "../../../../../../inc/djinterp/modules/db/c/postgres/postgres.h"  // under test
// re_std
#include "../../../../../../inc/re_std/c/cstdint/dstdint.h"  // int64_t


//==============================================================================
// HARNESS
//==============================================================================

// dj_internal_suite, dj_internal_block
//   state: the suite every check and note goes to, set by the entry point,
// and the block open last, so the tests of one header share its block.
static struct dj_test_suite* dj_internal_suite = NULL;
static const char*           dj_internal_block = NULL;

// dj_internal_marker
//   object: whose address stands in for a connection, which a build without
// libpq can never make; the stubs never look behind it.
static int dj_internal_marker = 0;

/*
d_tests_postgres_stubs_expect
  Records one check, with what was checked and where, against the test
open last.
*/
static
void
d_tests_postgres_stubs_expect(
    bool        _ok,
    const char* _what,
    int         _line
)
{
    (void)d_test_suite_check(dj_internal_suite,
                             _ok,
                             _what,
                             __FILE__,
                             _line);

    return;
}

/*
d_tests_postgres_stubs_start
  Opens a test, and the block of the header it tests when that changes.
*/
static
void
d_tests_postgres_stubs_start(
    const char* _block,
    const char* _test
)
{
    // a test of another header opens that header's block
    if ( (!dj_internal_block) ||
         (strcmp(dj_internal_block,
                 _block) != 0) )
    {
        (void)d_test_suite_block(dj_internal_suite,
                                 _block);
        dj_internal_block = _block;
    }

    (void)d_test_suite_test(dj_internal_suite,
                            _test);

    return;
}

// D_TESTS_POSTGRES_STUBS_CHECK
//   macro: records one check with its source text and line, which only the
// preprocessor can supply.
#define D_TESTS_POSTGRES_STUBS_CHECK(_cond)                                   \
    d_tests_postgres_stubs_expect((_cond), #_cond, __LINE__)

// D_TESTS_POSTGRES_STUBS_UNSUPPORTED
//   macro: checks that a call reports D_DB_UNSUPPORTED, recording the call's
// own text and line, which again only the preprocessor can supply.
#define D_TESTS_POSTGRES_STUBS_UNSUPPORTED(_call)                             \
    d_tests_postgres_stubs_expect(((_call) == D_DB_UNSUPPORTED),              \
                                  #_call,                                     \
                                  __LINE__)


//==============================================================================
// TESTS
//==============================================================================

/*
d_tests_postgres_stubs_common
  The library and server queries, and reading results.
  Tests the following:
  - no library: 0; no server: NULL, 0; no version reached; no feature
  - no connection's error to tell
  - results read as in any build: SQLSTATEs packed and spelled, the
    manual's words for them; D_DB_UNSUPPORTED says the build is why
*/
static
void
d_tests_postgres_stubs_common(void)
{
    struct pg_conn* const db          =
        (struct pg_conn*)(void*)&dj_internal_marker;
    char                  sqlstate[6] = "";

    d_tests_postgres_stubs_start("postgres_common",
                                 "postgres_common");

    D_TESTS_POSTGRES_STUBS_CHECK(d_postgres_client_version_number() == 0);
    D_TESTS_POSTGRES_STUBS_CHECK(
        !d_postgres_client_supports(D_POSTGRES_CLIENT_PIPELINE));
    D_TESTS_POSTGRES_STUBS_CHECK(d_postgres_server_version(db) == NULL);
    D_TESTS_POSTGRES_STUBS_CHECK(d_postgres_server_version_number(db) == 0);
    D_TESTS_POSTGRES_STUBS_CHECK(!d_postgres_server_at_least(db,
                                                             0u,
                                                             0u));

    for (int f = D_POSTGRES_FEATURE_PROCEDURES;
         f <= D_POSTGRES_FEATURE_JSONPATH;
         ++f)
    {
        D_TESTS_POSTGRES_STUBS_CHECK(
            !d_postgres_supports(db,
                                 (enum dj_postgres_feature)f));
    }

    D_TESTS_POSTGRES_STUBS_CHECK(strcmp(d_postgres_error_message(db),
                                        "") ==
                                 0);
    D_TESTS_POSTGRES_STUBS_CHECK(
        d_postgres_parameter_status(db,
                                    "server_version") == NULL);
    D_TESTS_POSTGRES_STUBS_CHECK(d_postgres_result_from_sqlstate("42P01") ==
                                 D_POSTGRES_SQLSTATE_UNDEFINED_TABLE);
    D_TESTS_POSTGRES_STUBS_CHECK(
        (d_postgres_result_sqlstate(D_POSTGRES_SQLSTATE_UNIQUE_VIOLATION,
                                    sqlstate)) &&
        (strcmp(sqlstate,
                "23505") == 0) );
    D_TESTS_POSTGRES_STUBS_CHECK(
        strcmp(d_postgres_result_message(D_POSTGRES_SQLSTATE_UNDEFINED_TABLE),
               "undefined table") == 0);
    D_TESTS_POSTGRES_STUBS_CHECK(
        strcmp(d_postgres_result_message(D_DB_NOT_FOUND),
               "not found") == 0);
    D_TESTS_POSTGRES_STUBS_CHECK(
        strstr(d_postgres_result_message(D_DB_UNSUPPORTED),
               "no libpq") !=
        NULL);
    D_TESTS_POSTGRES_STUBS_CHECK(
        strcmp(d_postgres_result_message(D_DB_MISMATCH),
               d_db_status_message(D_DB_MISMATCH)) == 0);
    D_TESTS_POSTGRES_STUBS_CHECK(strcmp(
        d_postgres_result_message(D_POSTGRES_SQLSTATE_UNDEFINED_PARAMETER),
        "undefined parameter") == 0);

    return;
}

/*
d_tests_postgres_stubs_connection
  Connecting, closing and liveness.
  Tests the following:
  - every connect is D_DB_UNSUPPORTED, the connection and the reason NULL
  - close takes NULL as always; anything else is no connection
  - ping is D_DB_UNSUPPORTED; there is no backend
*/
static
void
d_tests_postgres_stubs_connection(void)
{
    struct pg_conn* const     marker  =
        (struct pg_conn*)(void*)&dj_internal_marker;
    struct pg_conn*           db      = marker;
    char*                     reason  = (char*)(void*)&dj_internal_marker;
    struct dj_postgres_options options =
    {
        "localhost", "user", NULL, NULL, 0u, NULL
    };
    const char* const         keywords[1] = { "application_name" };
    const char* const         values[1]   = { "d_tests" };

    d_tests_postgres_stubs_start("postgres_connection",
                                 "postgres_connection");

    D_TESTS_POSTGRES_STUBS_UNSUPPORTED(d_postgres_connect(&options,
                                                          &db,
                                                          &reason));
    D_TESTS_POSTGRES_STUBS_CHECK( (db == NULL) &&
                                  (reason == NULL) );
    db     = marker;
    reason = (char*)(void*)&dj_internal_marker;
    D_TESTS_POSTGRES_STUBS_UNSUPPORTED(d_postgres_connect_string("host=x",
                                                                 &db,
                                                                 &reason));
    D_TESTS_POSTGRES_STUBS_CHECK( (db == NULL) &&
                                  (reason == NULL) );
    db     = marker;
    reason = (char*)(void*)&dj_internal_marker;
    D_TESTS_POSTGRES_STUBS_UNSUPPORTED(d_postgres_connect_with("host=x",
                                                               keywords,
                                                               values,
                                                               1u,
                                                               &db,
                                                               &reason));
    D_TESTS_POSTGRES_STUBS_CHECK( (db == NULL) &&
                                  (reason == NULL) );
    D_TESTS_POSTGRES_STUBS_UNSUPPORTED(d_postgres_connect(NULL,
                                                          NULL,
                                                          NULL));
    D_TESTS_POSTGRES_STUBS_CHECK(d_postgres_close(NULL) == D_DB_OK);
    D_TESTS_POSTGRES_STUBS_UNSUPPORTED(d_postgres_close(marker));
    D_TESTS_POSTGRES_STUBS_UNSUPPORTED(d_postgres_ping(marker));
    D_TESTS_POSTGRES_STUBS_CHECK(d_postgres_backend_pid(marker) == 0);

    return;
}

/*
d_tests_postgres_stubs_pending
  Whether a pending call was left as a finished one leaves it.
*/
static
bool
d_tests_postgres_stubs_pending(
    const struct dj_db_pending* _pending
)
{
    return ( (_pending->socket == D_DB_SOCKET_NONE)  &&
             (_pending->events == 0u)                &&
             (_pending->timeout_ms == 0u)            &&
             (_pending->deadline == 0.0)             &&
             (_pending->state == 0u) );
}

/*
d_tests_postgres_stubs_nonblocking
  Connecting, resetting and cancelling without blocking, and the blocking
reset and cancel.
  Tests the following:
  - every start and continuation is D_DB_UNSUPPORTED, nothing pending, the
    connection, the request and the reason NULL where a start makes them
  - reset and cancel are D_DB_UNSUPPORTED; a cancel finishes NULL as always,
    and anything else is no request
*/
static
void
d_tests_postgres_stubs_nonblocking(void)
{
    struct pg_conn* const        marker  =
        (struct pg_conn*)(void*)&dj_internal_marker;
    struct pg_cancel_conn* const request =
        (struct pg_cancel_conn*)(void*)&dj_internal_marker;
    struct pg_conn*              db      = marker;
    struct pg_cancel_conn*       cancel  = request;
    char*                        reason  = (char*)(void*)&dj_internal_marker;
    struct dj_db_pending          pending;  // filled before it is read
    const char* const            keywords[1] = { "application_name" };
    const char* const            values[1]   = { "d_tests" };

    d_tests_postgres_stubs_start("postgres_connection",
                                 "without blocking");

    memset(&pending,
           0x5a,
           sizeof(pending));
    D_TESTS_POSTGRES_STUBS_UNSUPPORTED(d_postgres_connect_start(NULL,
                                                                &db,
                                                                &pending,
                                                                &reason));
    D_TESTS_POSTGRES_STUBS_CHECK( (db == NULL)      &&
                                  (reason == NULL)  &&
                                  (d_tests_postgres_stubs_pending(&pending)) );
    db = marker;
    D_TESTS_POSTGRES_STUBS_UNSUPPORTED(d_postgres_connect_string_start("host=x",
                                                                       &db,
                                                                       &pending,
                                                                       NULL));
    D_TESTS_POSTGRES_STUBS_CHECK(db == NULL);
    db = marker;
    D_TESTS_POSTGRES_STUBS_UNSUPPORTED(d_postgres_connect_with_start("host=x",
                                                                     keywords,
                                                                     values,
                                                                     1u,
                                                                     &db,
                                                                     &pending,
                                                                     NULL));
    D_TESTS_POSTGRES_STUBS_CHECK(db == NULL);
    db = marker;
    memset(&pending,
           0x5a,
           sizeof(pending));
    D_TESTS_POSTGRES_STUBS_UNSUPPORTED(
        d_postgres_connect_continue(&db,
                                    D_DB_WAIT_READ,
                                    &pending,
                                    NULL));
    D_TESTS_POSTGRES_STUBS_CHECK( (db == marker) &&
                                  (d_tests_postgres_stubs_pending(&pending)) );
    D_TESTS_POSTGRES_STUBS_UNSUPPORTED(d_postgres_reconnect(marker));
    D_TESTS_POSTGRES_STUBS_UNSUPPORTED(d_postgres_reconnect_start(marker,
                                                                  &pending));
    D_TESTS_POSTGRES_STUBS_UNSUPPORTED(d_postgres_reconnect_continue(marker,
                                                                     0u,
                                                                     &pending));
    D_TESTS_POSTGRES_STUBS_CHECK(d_tests_postgres_stubs_pending(&pending));
    reason = (char*)(void*)&dj_internal_marker;
    D_TESTS_POSTGRES_STUBS_UNSUPPORTED(d_postgres_cancel(marker,
                                                         &reason));
    D_TESTS_POSTGRES_STUBS_CHECK(reason == NULL);
    D_TESTS_POSTGRES_STUBS_UNSUPPORTED(d_postgres_cancel_start(marker,
                                                               &cancel,
                                                               &pending,
                                                               NULL));
    D_TESTS_POSTGRES_STUBS_CHECK(cancel == NULL);
    cancel = request;
    D_TESTS_POSTGRES_STUBS_UNSUPPORTED(d_postgres_cancel_continue(&cancel,
                                                                  0u,
                                                                  &pending,
                                                                  NULL));
    D_TESTS_POSTGRES_STUBS_CHECK(d_postgres_cancel_finish(NULL) == D_DB_OK);
    D_TESTS_POSTGRES_STUBS_UNSUPPORTED(d_postgres_cancel_finish(request));

    return;
}

/*
d_tests_postgres_stubs_sent_and_statements
  Statements sent, results read, and prepared statements, without blocking.
  Tests the following:
  - every start and continuation is D_DB_UNSUPPORTED, nothing pending, and
    the statement a prepare's start would make NULL
*/
static
void
d_tests_postgres_stubs_sent_and_statements(void)
{
    struct pg_conn* const              marker    =
        (struct pg_conn*)(void*)&dj_internal_marker;
    struct dj_postgres_statement* const fake      =
        (struct dj_postgres_statement*)(void*)&dj_internal_marker;
    struct dj_postgres_statement*       statement = fake;
    struct dj_db_rows                   rows      = { 0u, 0u, NULL, NULL };
    struct dj_db_pending                pending;  // filled before it is read
    int64_t                            changes   = 7;

    (void)d_test_suite_note(dj_internal_suite,
                            "postgres_protocol, postgres_statement: without "
                            "blocking");

    memset(&pending,
           0x5a,
           sizeof(pending));
    D_TESTS_POSTGRES_STUBS_UNSUPPORTED(d_postgres_send_query_start(marker,
                                                                   "SELECT 1",
                                                                   &pending));
    D_TESTS_POSTGRES_STUBS_CHECK(d_tests_postgres_stubs_pending(&pending));
    D_TESTS_POSTGRES_STUBS_UNSUPPORTED(
        d_postgres_send_query_continue(marker,
                                       0u,
                                       &pending));
    D_TESTS_POSTGRES_STUBS_UNSUPPORTED(d_postgres_next_result_start(marker,
                                                                    &pending,
                                                                    &rows,
                                                                    &changes));
    D_TESTS_POSTGRES_STUBS_UNSUPPORTED(
        d_postgres_next_result_continue(marker,
                                        0u,
                                        &pending,
                                        &rows,
                                        &changes));
    D_TESTS_POSTGRES_STUBS_UNSUPPORTED(d_postgres_prepare_start(marker,
                                                                &statement,
                                                                "SELECT 1",
                                                                &pending));
    D_TESTS_POSTGRES_STUBS_CHECK(statement == NULL);
    D_TESTS_POSTGRES_STUBS_UNSUPPORTED(d_postgres_prepare_continue(fake,
                                                                   0u,
                                                                   &pending));
    D_TESTS_POSTGRES_STUBS_UNSUPPORTED(d_postgres_execute_start(fake,
                                                                &pending));
    D_TESTS_POSTGRES_STUBS_UNSUPPORTED(
        d_postgres_execute_update_continue(fake,
                                           0u,
                                           &pending,
                                           &changes));
    D_TESTS_POSTGRES_STUBS_UNSUPPORTED(
        d_postgres_execute_query_continue(fake,
                                          0u,
                                          &pending,
                                          &rows));
    D_TESTS_POSTGRES_STUBS_UNSUPPORTED(d_postgres_open_cursor_start(fake,
                                                                    &pending));
    D_TESTS_POSTGRES_STUBS_UNSUPPORTED(
        d_postgres_open_cursor_continue(fake,
                                        0u,
                                        &pending));
    D_TESTS_POSTGRES_STUBS_UNSUPPORTED(d_postgres_fetch_rows_start(fake,
                                                                   1u,
                                                                   &pending,
                                                                   &rows));
    D_TESTS_POSTGRES_STUBS_UNSUPPORTED(d_postgres_fetch_rows_continue(fake,
                                                                      0u,
                                                                      &pending,
                                                                      &rows));
    D_TESTS_POSTGRES_STUBS_CHECK( (d_tests_postgres_stubs_pending(&pending)) &&
                                  (changes == 7) );

    return;
}

/*
d_tests_postgres_stubs_query
  Statements, single values, rows and quoting.
  Tests the following:
  - every running, single-value and rows function is D_DB_UNSUPPORTED, its
    output untouched
  - quoting answers NULL
*/
static
void
d_tests_postgres_stubs_query(void)
{
    struct pg_conn* const db    = (struct pg_conn*)(void*)&dj_internal_marker;
    int64_t               i     = 7;
    double                d     = 7.0;
    char*                 text  = (char*)(void*)&dj_internal_marker;
    bool                  b     = true;
    struct dj_db_rows      rows  = { 7u, 7u, NULL, NULL };

    d_tests_postgres_stubs_start("postgres_query",
                                 "postgres_query");

    D_TESTS_POSTGRES_STUBS_UNSUPPORTED(d_postgres_exec(db,
                                                       "SELECT 1"));
    D_TESTS_POSTGRES_STUBS_UNSUPPORTED(d_postgres_execf(db,
                                                        "SELECT %d",
                                                        1));
    D_TESTS_POSTGRES_STUBS_UNSUPPORTED(d_postgres_exec_changes(db,
                                                               &i,
                                                               "SELECT 1"));
    D_TESTS_POSTGRES_STUBS_UNSUPPORTED(d_postgres_execf_changes(db,
                                                                &i,
                                                                "SELECT 1"));
    D_TESTS_POSTGRES_STUBS_UNSUPPORTED(d_postgres_query_int64(db,
                                                              &i,
                                                              "SELECT 1"));
    D_TESTS_POSTGRES_STUBS_UNSUPPORTED(d_postgres_query_int64f(db,
                                                               &i,
                                                               "SELECT 1"));
    D_TESTS_POSTGRES_STUBS_UNSUPPORTED(d_postgres_query_double(db,
                                                               &d,
                                                               "SELECT 1"));
    D_TESTS_POSTGRES_STUBS_UNSUPPORTED(d_postgres_query_doublef(db,
                                                                &d,
                                                                "SELECT 1"));
    D_TESTS_POSTGRES_STUBS_UNSUPPORTED(d_postgres_query_text(db,
                                                             &text,
                                                             "SELECT 1"));
    D_TESTS_POSTGRES_STUBS_UNSUPPORTED(d_postgres_query_textf(db,
                                                              &text,
                                                              "SELECT 1"));
    D_TESTS_POSTGRES_STUBS_UNSUPPORTED(d_postgres_query_bool(db,
                                                             &b,
                                                             "SELECT 1"));
    D_TESTS_POSTGRES_STUBS_UNSUPPORTED(d_postgres_query_boolf(db,
                                                              &b,
                                                              "SELECT 1"));
    D_TESTS_POSTGRES_STUBS_UNSUPPORTED(d_postgres_query_rows(db,
                                                             &rows,
                                                             "SELECT 1"));
    D_TESTS_POSTGRES_STUBS_UNSUPPORTED(d_postgres_query_rowsf(db,
                                                              &rows,
                                                              "SELECT 1"));
    D_TESTS_POSTGRES_STUBS_UNSUPPORTED(d_postgres_query_rows_params(db,
                                                                    &rows,
                                                                    "SELECT $1",
                                                                    NULL,
                                                                    0u));
    D_TESTS_POSTGRES_STUBS_CHECK( (i == 7)    &&
                                  (d == 7.0)  &&
                                  (b)         &&
                                  (text == (char*)(void*)&dj_internal_marker) );
    D_TESTS_POSTGRES_STUBS_CHECK( (rows.column_count == 7u) &&
                                  (rows.row_count == 7u) );
    D_TESTS_POSTGRES_STUBS_CHECK(d_postgres_quote_identifier("a") == NULL);
    D_TESTS_POSTGRES_STUBS_CHECK(d_postgres_quote_literal(db,
                                                          "a") == NULL);

    return;
}

/*
d_tests_postgres_stubs_statement
  Prepared statements.
  Tests the following:
  - preparing is D_DB_UNSUPPORTED, leaving the statement NULL as a failed
    prepare does
  - finalizing succeeds; the describers answer 0 and NULL; closing by name
    is D_DB_UNSUPPORTED
  - every bind, clear and run is D_DB_UNSUPPORTED, the count and the rows
    untouched
*/
static
void
d_tests_postgres_stubs_statement(void)
{
    struct pg_conn* const        db        =
        (struct pg_conn*)(void*)&dj_internal_marker;
    struct dj_postgres_statement* statement =
        (struct dj_postgres_statement*)(void*)&dj_internal_marker;
    int64_t                      changes   = 7;
    struct dj_db_rows             rows      = { 7u, 7u, NULL, NULL };

    d_tests_postgres_stubs_start("postgres_statement",
                                 "postgres_statement");

    D_TESTS_POSTGRES_STUBS_UNSUPPORTED(d_postgres_prepare(db,
                                                          &statement,
                                                          "SELECT 1"));
    D_TESTS_POSTGRES_STUBS_CHECK(statement == NULL);
    statement = (struct dj_postgres_statement*)(void*)&dj_internal_marker;
    D_TESTS_POSTGRES_STUBS_UNSUPPORTED(d_postgres_preparef(db,
                                                           &statement,
                                                           "SELECT %d",
                                                           1));
    D_TESTS_POSTGRES_STUBS_CHECK(statement == NULL);
    D_TESTS_POSTGRES_STUBS_UNSUPPORTED(d_postgres_prepare(db,
                                                          NULL,
                                                          "SELECT 1"));

    statement = (struct dj_postgres_statement*)(void*)&dj_internal_marker;
    D_TESTS_POSTGRES_STUBS_CHECK(d_postgres_finalize(NULL) == 0);
    D_TESTS_POSTGRES_STUBS_UNSUPPORTED(d_postgres_close_prepared(db,
                                                                 "p"));
    D_TESTS_POSTGRES_STUBS_CHECK(d_postgres_parameter_count(statement) == 0u);
    D_TESTS_POSTGRES_STUBS_CHECK(d_postgres_statement_connection(statement) ==
                                 NULL);
    D_TESTS_POSTGRES_STUBS_UNSUPPORTED(d_postgres_bind_null(statement,
                                                            1u));
    D_TESTS_POSTGRES_STUBS_UNSUPPORTED(d_postgres_bind_bool(statement,
                                                            1u,
                                                            true));
    D_TESTS_POSTGRES_STUBS_UNSUPPORTED(d_postgres_bind_int64(statement,
                                                             1u,
                                                             1));
    D_TESTS_POSTGRES_STUBS_UNSUPPORTED(d_postgres_bind_double(statement,
                                                              1u,
                                                              1.0));
    D_TESTS_POSTGRES_STUBS_UNSUPPORTED(d_postgres_bind_text(statement,
                                                            1u,
                                                            "x"));
    D_TESTS_POSTGRES_STUBS_UNSUPPORTED(d_postgres_bind_blob(statement,
                                                            1u,
                                                            "x",
                                                            1u));
    D_TESTS_POSTGRES_STUBS_UNSUPPORTED(d_postgres_clear_bindings(statement));
    D_TESTS_POSTGRES_STUBS_UNSUPPORTED(d_postgres_execute_update(statement,
                                                                 &changes));
    D_TESTS_POSTGRES_STUBS_UNSUPPORTED(d_postgres_execute_query(statement,
                                                                &rows));
    D_TESTS_POSTGRES_STUBS_UNSUPPORTED(d_postgres_open_cursor(statement));
    D_TESTS_POSTGRES_STUBS_UNSUPPORTED(d_postgres_fetch_rows(statement,
                                                             1u,
                                                             &rows));
    D_TESTS_POSTGRES_STUBS_UNSUPPORTED(d_postgres_close_cursor(statement));
    D_TESTS_POSTGRES_STUBS_CHECK(changes == 7);
    D_TESTS_POSTGRES_STUBS_CHECK( (rows.column_count == 7u) &&
                                  (rows.row_count == 7u) );

    return;
}

/*
d_tests_postgres_stubs_database
  Databases, schemas and extensions.
  Tests the following:
  - each has is false, each _s D_DB_UNSUPPORTED with its answer false
  - every create, drop, list and current is D_DB_UNSUPPORTED or NULL, a
    list untouched
*/
static
void
d_tests_postgres_stubs_database(void)
{
    struct pg_conn* const db     = (struct pg_conn*)(void*)&dj_internal_marker;
    struct dj_db_name_list names  = { 7u, NULL };
    bool                  exists = true;
    char*                 name   = NULL;

    d_tests_postgres_stubs_start("postgres_database",
                                 "postgres_database");

    D_TESTS_POSTGRES_STUBS_CHECK(!d_postgres_has_database(db,
                                                          "d"));
    D_TESTS_POSTGRES_STUBS_UNSUPPORTED(d_postgres_has_database_s(db,
                                                                 "d",
                                                                 &exists));
    D_TESTS_POSTGRES_STUBS_CHECK(!exists);
    D_TESTS_POSTGRES_STUBS_UNSUPPORTED(d_postgres_create_database(db,
                                                                  "d",
                                                                  0u));
    D_TESTS_POSTGRES_STUBS_UNSUPPORTED(d_postgres_drop_database(db,
                                                                "d",
                                                                0u));
    D_TESTS_POSTGRES_STUBS_UNSUPPORTED(d_postgres_list_databases(db,
                                                                 &names));
    D_TESTS_POSTGRES_STUBS_CHECK(d_postgres_current_database(db) == NULL);
    exists = true;
    D_TESTS_POSTGRES_STUBS_CHECK(!d_postgres_has_schema(db,
                                                        "s"));
    D_TESTS_POSTGRES_STUBS_UNSUPPORTED(d_postgres_has_schema_s(db,
                                                               "s",
                                                               &exists));
    D_TESTS_POSTGRES_STUBS_CHECK(!exists);
    D_TESTS_POSTGRES_STUBS_UNSUPPORTED(d_postgres_create_schema(db,
                                                                "s",
                                                                0u));
    D_TESTS_POSTGRES_STUBS_UNSUPPORTED(d_postgres_drop_schema(db,
                                                              "s",
                                                              0u));
    D_TESTS_POSTGRES_STUBS_UNSUPPORTED(d_postgres_list_schemas(db,
                                                               &names));
    D_TESTS_POSTGRES_STUBS_UNSUPPORTED(d_postgres_current_schema(db,
                                                                 &name));
    exists = true;
    D_TESTS_POSTGRES_STUBS_CHECK(!d_postgres_has_extension(db,
                                                           "e"));
    D_TESTS_POSTGRES_STUBS_UNSUPPORTED(d_postgres_has_extension_s(db,
                                                                  "e",
                                                                  &exists));
    D_TESTS_POSTGRES_STUBS_CHECK(!exists);
    D_TESTS_POSTGRES_STUBS_UNSUPPORTED(d_postgres_create_extension(db,
                                                                   "e",
                                                                   NULL,
                                                                   0u));
    D_TESTS_POSTGRES_STUBS_UNSUPPORTED(d_postgres_drop_extension(db,
                                                                 "e",
                                                                 0u));
    D_TESTS_POSTGRES_STUBS_UNSUPPORTED(d_postgres_list_extensions(db,
                                                                  &names));
    D_TESTS_POSTGRES_STUBS_CHECK( (names.count == 7u) &&
                                  (name == NULL) );

    return;
}

/*
d_tests_postgres_stubs_tables
  Tables and columns.
  Tests the following:
  - each has is false, each _s D_DB_UNSUPPORTED with its answer false
  - every other function is D_DB_UNSUPPORTED, its outputs untouched
*/
static
void
d_tests_postgres_stubs_tables(void)
{
    struct pg_conn* const    db      =
        (struct pg_conn*)(void*)&dj_internal_marker;
    struct dj_db_name_list    names   = { 7u, NULL };
    struct dj_db_column_list  columns = { 7u, NULL };
    bool                     exists  = true;
    int64_t                  count   = 7;
    const struct dj_db_column column  =
    {
        "a", D_DB_TYPE_INTEGER, 0u, NULL, 0u, 0u, NULL, 0u
    };

    d_tests_postgres_stubs_start("postgres_schema",
                                 "tables and columns");

    D_TESTS_POSTGRES_STUBS_CHECK(!d_postgres_has_table(db,
                                                       NULL,
                                                       "t"));
    D_TESTS_POSTGRES_STUBS_UNSUPPORTED(d_postgres_has_table_s(db,
                                                              NULL,
                                                              "t",
                                                              &exists));
    D_TESTS_POSTGRES_STUBS_CHECK(!exists);
    D_TESTS_POSTGRES_STUBS_UNSUPPORTED(d_postgres_create_table(db,
                                                               NULL,
                                                               "t",
                                                               &column,
                                                               1u,
                                                               0u));
    D_TESTS_POSTGRES_STUBS_UNSUPPORTED(d_postgres_create_table_sql(db,
                                                                   NULL,
                                                                   "t",
                                                                   "a int",
                                                                   0u));
    D_TESTS_POSTGRES_STUBS_UNSUPPORTED(d_postgres_drop_table(db,
                                                             NULL,
                                                             "t",
                                                             0u));
    D_TESTS_POSTGRES_STUBS_UNSUPPORTED(d_postgres_rename_table(db,
                                                               NULL,
                                                               "t",
                                                               "u"));
    D_TESTS_POSTGRES_STUBS_UNSUPPORTED(d_postgres_truncate_table(db,
                                                                 NULL,
                                                                 "t"));
    D_TESTS_POSTGRES_STUBS_UNSUPPORTED(d_postgres_count_rows(db,
                                                             NULL,
                                                             "t",
                                                             &count));
    D_TESTS_POSTGRES_STUBS_UNSUPPORTED(d_postgres_list_tables(db,
                                                              NULL,
                                                              &names));
    exists = true;
    D_TESTS_POSTGRES_STUBS_CHECK(!d_postgres_has_column(db,
                                                        NULL,
                                                        "t",
                                                        "a"));
    D_TESTS_POSTGRES_STUBS_UNSUPPORTED(d_postgres_has_column_s(db,
                                                               NULL,
                                                               "t",
                                                               "a",
                                                               &exists));
    D_TESTS_POSTGRES_STUBS_CHECK(!exists);
    D_TESTS_POSTGRES_STUBS_UNSUPPORTED(d_postgres_add_column(db,
                                                             NULL,
                                                             "t",
                                                             &column));
    D_TESTS_POSTGRES_STUBS_UNSUPPORTED(d_postgres_add_column_sql(db,
                                                                 NULL,
                                                                 "t",
                                                                 "a int"));
    D_TESTS_POSTGRES_STUBS_UNSUPPORTED(d_postgres_rename_column(db,
                                                                NULL,
                                                                "t",
                                                                "a",
                                                                "b"));
    D_TESTS_POSTGRES_STUBS_UNSUPPORTED(d_postgres_drop_column(db,
                                                              NULL,
                                                              "t",
                                                              "a"));
    D_TESTS_POSTGRES_STUBS_UNSUPPORTED(d_postgres_list_columns(db,
                                                               NULL,
                                                               "t",
                                                               &columns));
    D_TESTS_POSTGRES_STUBS_CHECK( (names.count == 7u)    &&
                                  (columns.count == 7u)  &&
                                  (count == 7) );

    return;
}

/*
d_tests_postgres_stubs_objects
  Indexes, views, triggers and sequences.
  Tests the following:
  - each has is false, each _s D_DB_UNSUPPORTED with its answer false
  - every other function is D_DB_UNSUPPORTED, its outputs untouched
*/
static
void
d_tests_postgres_stubs_objects(void)
{
    struct pg_conn* const db     = (struct pg_conn*)(void*)&dj_internal_marker;
    struct dj_db_name_list names  = { 7u, NULL };
    bool                  exists = true;
    int64_t               value  = 7;

    d_tests_postgres_stubs_start("postgres_schema",
                                 "indexes, views, triggers and sequences");

    D_TESTS_POSTGRES_STUBS_CHECK(!d_postgres_has_index(db,
                                                       NULL,
                                                       "i"));
    D_TESTS_POSTGRES_STUBS_UNSUPPORTED(d_postgres_has_index_s(db,
                                                              NULL,
                                                              "i",
                                                              &exists));
    D_TESTS_POSTGRES_STUBS_UNSUPPORTED(d_postgres_create_index(db,
                                                               NULL,
                                                               "i",
                                                               "t",
                                                               "a",
                                                               0u));
    D_TESTS_POSTGRES_STUBS_UNSUPPORTED(d_postgres_drop_index(db,
                                                             NULL,
                                                             "i",
                                                             0u));
    D_TESTS_POSTGRES_STUBS_UNSUPPORTED(d_postgres_list_indexes(db,
                                                               NULL,
                                                               NULL,
                                                               &names));
    D_TESTS_POSTGRES_STUBS_CHECK(!d_postgres_has_view(db,
                                                      NULL,
                                                      "v"));
    D_TESTS_POSTGRES_STUBS_UNSUPPORTED(d_postgres_has_view_s(db,
                                                             NULL,
                                                             "v",
                                                             &exists));
    D_TESTS_POSTGRES_STUBS_UNSUPPORTED(d_postgres_create_view(db,
                                                              NULL,
                                                              "v",
                                                              "SELECT 1",
                                                              0u));
    D_TESTS_POSTGRES_STUBS_UNSUPPORTED(d_postgres_drop_view(db,
                                                            NULL,
                                                            "v",
                                                            0u));
    D_TESTS_POSTGRES_STUBS_UNSUPPORTED(d_postgres_list_views(db,
                                                             NULL,
                                                             &names));
    D_TESTS_POSTGRES_STUBS_CHECK(!d_postgres_has_trigger(db,
                                                         NULL,
                                                         "g",
                                                         "t"));
    D_TESTS_POSTGRES_STUBS_UNSUPPORTED(d_postgres_has_trigger_s(db,
                                                                NULL,
                                                                "g",
                                                                "t",
                                                                &exists));
    D_TESTS_POSTGRES_STUBS_UNSUPPORTED(d_postgres_create_trigger(db,
                                                                 "g",
                                                                 "x",
                                                                 0u));
    D_TESTS_POSTGRES_STUBS_UNSUPPORTED(d_postgres_drop_trigger(db,
                                                               NULL,
                                                               "g",
                                                               "t",
                                                               0u));
    D_TESTS_POSTGRES_STUBS_UNSUPPORTED(d_postgres_list_triggers(db,
                                                                NULL,
                                                                NULL,
                                                                &names));
    D_TESTS_POSTGRES_STUBS_CHECK(!d_postgres_has_sequence(db,
                                                          NULL,
                                                          "s"));
    D_TESTS_POSTGRES_STUBS_UNSUPPORTED(d_postgres_has_sequence_s(db,
                                                                 NULL,
                                                                 "s",
                                                                 &exists));
    D_TESTS_POSTGRES_STUBS_UNSUPPORTED(d_postgres_create_sequence(db,
                                                                  NULL,
                                                                  "s",
                                                                  0u));
    D_TESTS_POSTGRES_STUBS_UNSUPPORTED(d_postgres_drop_sequence(db,
                                                                NULL,
                                                                "s",
                                                                0u));
    D_TESTS_POSTGRES_STUBS_UNSUPPORTED(d_postgres_list_sequences(db,
                                                                 NULL,
                                                                 &names));
    D_TESTS_POSTGRES_STUBS_UNSUPPORTED(d_postgres_next_value(db,
                                                             NULL,
                                                             "s",
                                                             &value));
    D_TESTS_POSTGRES_STUBS_UNSUPPORTED(d_postgres_last_value(db,
                                                             &value));
    D_TESTS_POSTGRES_STUBS_CHECK( (!exists)            &&
                                  (names.count == 7u)  &&
                                  (value == 7) );

    return;
}

/*
d_tests_postgres_stubs_transaction
  Transactions and savepoints.
  Tests the following:
  - beginning, ending and every savepoint function are D_DB_UNSUPPORTED
  - no transaction is open, failed or not, and no state is known
*/
static
void
d_tests_postgres_stubs_transaction(void)
{
    struct pg_conn* const db = (struct pg_conn*)(void*)&dj_internal_marker;

    d_tests_postgres_stubs_start("postgres_transaction",
                                 "postgres_transaction");

    D_TESTS_POSTGRES_STUBS_UNSUPPORTED(
        d_postgres_begin_transaction(db,
                                     D_POSTGRES_TRANSACTION_DEFAULT));
    D_TESTS_POSTGRES_STUBS_UNSUPPORTED(
        d_postgres_begin_transaction(db,
                                     D_POSTGRES_TRANSACTION_READ_COMMITTED));
    D_TESTS_POSTGRES_STUBS_UNSUPPORTED(d_postgres_commit(db));
    D_TESTS_POSTGRES_STUBS_UNSUPPORTED(d_postgres_rollback(db));
    D_TESTS_POSTGRES_STUBS_CHECK(!d_postgres_in_transaction(db));
    D_TESTS_POSTGRES_STUBS_CHECK(!d_postgres_in_failed_transaction(db));
    D_TESTS_POSTGRES_STUBS_CHECK(d_postgres_transaction_status(db) ==
                                 D_POSTGRES_STATE_UNKNOWN);
    D_TESTS_POSTGRES_STUBS_UNSUPPORTED(d_postgres_create_savepoint(db,
                                                                   "s"));
    D_TESTS_POSTGRES_STUBS_UNSUPPORTED(d_postgres_release_savepoint(db,
                                                                    "s"));
    D_TESTS_POSTGRES_STUBS_UNSUPPORTED(d_postgres_rollback_to_savepoint(db,
                                                                        "s"));

    return;
}

/*
d_tests_postgres_stubs_settings
  Session settings.
  Tests the following:
  - every set_ and get_ is D_DB_UNSUPPORTED, a get_'s output untouched
*/
static
void
d_tests_postgres_stubs_settings(void)
{
    struct pg_conn* const     db    =
        (struct pg_conn*)(void*)&dj_internal_marker;
    char*                     text  = NULL;
    unsigned                  ms    = 7u;
    enum dj_postgres_isolation level = D_POSTGRES_ISOLATION_SERIALIZABLE;

    d_tests_postgres_stubs_start("postgres_settings",
                                 "postgres_settings");

    D_TESTS_POSTGRES_STUBS_UNSUPPORTED(d_postgres_set_search_path(db,
                                                                  "a"));
    D_TESTS_POSTGRES_STUBS_UNSUPPORTED(d_postgres_get_search_path(db,
                                                                  &text));
    D_TESTS_POSTGRES_STUBS_UNSUPPORTED(d_postgres_set_statement_timeout(db,
                                                                        1u));
    D_TESTS_POSTGRES_STUBS_UNSUPPORTED(d_postgres_get_statement_timeout(db,
                                                                        &ms));
    D_TESTS_POSTGRES_STUBS_UNSUPPORTED(d_postgres_set_lock_timeout(db,
                                                                   1u));
    D_TESTS_POSTGRES_STUBS_UNSUPPORTED(d_postgres_get_lock_timeout(db,
                                                                   &ms));
    D_TESTS_POSTGRES_STUBS_UNSUPPORTED(
        d_postgres_set_isolation_level(db,
                                       D_POSTGRES_ISOLATION_READ_COMMITTED));
    D_TESTS_POSTGRES_STUBS_UNSUPPORTED(d_postgres_get_isolation_level(db,
                                                                      &level));
    D_TESTS_POSTGRES_STUBS_UNSUPPORTED(d_postgres_set_client_encoding(db,
                                                                      "UTF8"));
    D_TESTS_POSTGRES_STUBS_UNSUPPORTED(d_postgres_get_client_encoding(db,
                                                                      &text));
    D_TESTS_POSTGRES_STUBS_UNSUPPORTED(d_postgres_set_time_zone(db,
                                                                "UTC"));
    D_TESTS_POSTGRES_STUBS_UNSUPPORTED(d_postgres_get_time_zone(db,
                                                                &text));
    D_TESTS_POSTGRES_STUBS_UNSUPPORTED(d_postgres_set_parameter(db,
                                                                "a",
                                                                "b"));
    D_TESTS_POSTGRES_STUBS_UNSUPPORTED(d_postgres_get_parameter(db,
                                                                "a",
                                                                &text));
    D_TESTS_POSTGRES_STUBS_CHECK( (text == NULL)  &&
                                  (ms == 7u)      &&
                                  (level ==
                                   D_POSTGRES_ISOLATION_SERIALIZABLE) );

    return;
}

/*
d_tests_postgres_stubs_maintenance
  Upkeep.
  Tests the following:
  - every function is D_DB_UNSUPPORTED, a size untouched
*/
static
void
d_tests_postgres_stubs_maintenance(void)
{
    struct pg_conn* const db    = (struct pg_conn*)(void*)&dj_internal_marker;
    int64_t               bytes = 7;

    d_tests_postgres_stubs_start("postgres_maintenance",
                                 "postgres_maintenance");

    D_TESTS_POSTGRES_STUBS_UNSUPPORTED(d_postgres_vacuum(db,
                                                         NULL,
                                                         NULL,
                                                         0u));
    D_TESTS_POSTGRES_STUBS_UNSUPPORTED(d_postgres_analyze(db,
                                                          NULL,
                                                          NULL));
    D_TESTS_POSTGRES_STUBS_UNSUPPORTED(d_postgres_reindex(db,
                                                          NULL,
                                                          "t",
                                                          0u));
    D_TESTS_POSTGRES_STUBS_UNSUPPORTED(d_postgres_checkpoint(db));
    D_TESTS_POSTGRES_STUBS_UNSUPPORTED(d_postgres_table_size(db,
                                                             NULL,
                                                             "t",
                                                             &bytes));
    D_TESTS_POSTGRES_STUBS_UNSUPPORTED(d_postgres_database_size(db,
                                                                NULL,
                                                                &bytes));
    D_TESTS_POSTGRES_STUBS_CHECK(bytes == 7);

    return;
}

/*
d_tests_postgres_stubs_protocol
  COPY, notifications, statements sent, their rows a few at a time, and
pipelines.
  Tests the following:
  - every function is D_DB_UNSUPPORTED, writing nothing; nothing is busy,
    and no pipeline on
*/
static
void
d_tests_postgres_stubs_protocol(void)
{
    struct pg_conn* const db      = (struct pg_conn*)(void*)&dj_internal_marker;
    char*                 channel = (char*)(void*)&dj_internal_marker;
    char*                 payload = (char*)(void*)&dj_internal_marker;
    int                   pid     = 7;
    int64_t               changes = 7;
    unsigned int          oid     = 7u;
    struct dj_db_rows      rows    = { 7u, 7u, NULL, NULL };

    d_tests_postgres_stubs_start("postgres_protocol",
                                 "postgres_protocol");

    D_TESTS_POSTGRES_STUBS_UNSUPPORTED(
        d_postgres_copy_in_start(db,
                                 "COPY t FROM STDIN"));
    D_TESTS_POSTGRES_STUBS_UNSUPPORTED(d_postgres_copy_in_data(db,
                                                               "x",
                                                               1u));
    D_TESTS_POSTGRES_STUBS_UNSUPPORTED(d_postgres_copy_in_end(db,
                                                              NULL,
                                                              &changes));
    D_TESTS_POSTGRES_STUBS_UNSUPPORTED(d_postgres_listen(db,
                                                         "c"));
    D_TESTS_POSTGRES_STUBS_UNSUPPORTED(d_postgres_unlisten(db,
                                                           NULL));
    D_TESTS_POSTGRES_STUBS_UNSUPPORTED(d_postgres_notify(db,
                                                         "c",
                                                         "p"));
    D_TESTS_POSTGRES_STUBS_UNSUPPORTED(d_postgres_lo_import(db,
                                                            "f",
                                                            &oid));
    D_TESTS_POSTGRES_STUBS_CHECK(oid == 7u);
    D_TESTS_POSTGRES_STUBS_UNSUPPORTED(d_postgres_lo_export(db,
                                                            1u,
                                                            "f"));
    D_TESTS_POSTGRES_STUBS_UNSUPPORTED(d_postgres_next_notification(db,
                                                                    &channel,
                                                                    &payload,
                                                                    &pid));
    D_TESTS_POSTGRES_STUBS_UNSUPPORTED(d_postgres_send_query(db,
                                                             "SELECT 1"));
    D_TESTS_POSTGRES_STUBS_UNSUPPORTED(d_postgres_next_result(db,
                                                              &rows,
                                                              &changes));
    D_TESTS_POSTGRES_STUBS_UNSUPPORTED(d_postgres_consume_input(db));
    D_TESTS_POSTGRES_STUBS_UNSUPPORTED(d_postgres_set_chunked_rows(db,
                                                                   1));
    D_TESTS_POSTGRES_STUBS_UNSUPPORTED(d_postgres_enter_pipeline(db));
    D_TESTS_POSTGRES_STUBS_UNSUPPORTED(d_postgres_exit_pipeline(db));
    D_TESTS_POSTGRES_STUBS_UNSUPPORTED(d_postgres_pipeline_sync(db));
    D_TESTS_POSTGRES_STUBS_UNSUPPORTED(d_postgres_pipeline_flush(db));
    D_TESTS_POSTGRES_STUBS_CHECK(d_postgres_pipeline_status(db) ==
                                 D_POSTGRES_PIPELINE_OFF);
    D_TESTS_POSTGRES_STUBS_CHECK(!d_postgres_is_busy(db));
    D_TESTS_POSTGRES_STUBS_CHECK(
        ( (channel == (char*)(void*)&dj_internal_marker)  &&
          (payload == (char*)(void*)&dj_internal_marker)  &&
          (pid == 7)                                      &&
          (changes == 7)                                  &&
          (rows.column_count == 7u) ));

    return;
}

// dj_internal_kind_calls, dj_internal_kind_code, dj_internal_kind_sqlstate,
// dj_internal_kind_user
//   state: what the test's sorting function was last given, and how often;
// the SQLSTATE copied, since the one it is given lasts only the call.
static int         dj_internal_kind_calls    = 0;
static int32_t     dj_internal_kind_code     = 0;
static const char* dj_internal_kind_sqlstate = NULL;
static char        dj_internal_kind_state[6] = { 0 };
static void*       dj_internal_kind_user     = NULL;

/*
d_tests_postgres_stubs_kind_fn
  A program's sorting function: records what it is given, and sorts every
failure as data.
*/
static
enum dj_db_vendor_kind
d_tests_postgres_stubs_kind_fn(
    int32_t     _code,
    const char* _sqlstate,
    void*       _user
)
{
    ++dj_internal_kind_calls;
    dj_internal_kind_code     = _code;
    dj_internal_kind_sqlstate = NULL;

    // the SQLSTATE lasts only the call: keep a copy
    if (_sqlstate)
    {
        const size_t length = strlen(_sqlstate);
        const size_t kept   = (length < sizeof(dj_internal_kind_state))
                              ? length
                              : (sizeof(dj_internal_kind_state) - 1u);

        memcpy(dj_internal_kind_state,
               _sqlstate,
               kept);
        dj_internal_kind_state[kept] = '\0';
        dj_internal_kind_sqlstate = dj_internal_kind_state;
    }

    dj_internal_kind_user     = _user;

    return D_DB_VENDOR_KIND_DATA;
}

// D_TESTS_POSTGRES_STUBS_KIND
//   macro: the kind d_postgres_kind gives a five-character SQLSTATE, packed.
#define D_TESTS_POSTGRES_STUBS_KIND(_c1, _c2, _c3, _c4, _c5)                   \
    d_postgres_kind((int32_t)D_POSTGRES_SQLSTATE(_c1, _c2, _c3, _c4, _c5))

/*
d_tests_postgres_stubs_kinds
  Sorting PostgreSQL's results into db_common.h's kinds, which needs no
libpq.
  Tests the following:
  - success, the layer's own results and a warning are of no kind
  - each class sorts as the header says; class 42 by its condition; a
    login refused (28) is auth, a privilege missing (42501), a grantor or
    a role refused (0L, 0P) denied
  - the default reads an SQLSTATE it is given, MariaDB's 42S among them, or
    unpacks the result where it is given none; malformed text is internal
  - a program's function is given the result spelled out, and not success;
    NULL sets the default again
*/
static
void
d_tests_postgres_stubs_kinds(void)
{
    const int32_t duplicate = (int32_t)D_POSTGRES_SQLSTATE('2',
                                                           '3',
                                                           '5',
                                                           '0',
                                                           '5');
    int           marker    = 0;

    d_tests_postgres_stubs_start("postgres_common",
                                 "kinds");

    // no kind
    D_TESTS_POSTGRES_STUBS_CHECK(d_postgres_kind(0) == D_DB_VENDOR_KIND_NONE);
    D_TESTS_POSTGRES_STUBS_CHECK(
        d_postgres_kind(D_DB_INVALID_ARGUMENT) == D_DB_VENDOR_KIND_NONE);

    // classes, and class 42 by its condition
    D_TESTS_POSTGRES_STUBS_CHECK(D_TESTS_POSTGRES_STUBS_KIND('0',
                                                             '1',
                                                             '0',
                                                             '0',
                                                             '0') ==
                                 D_DB_VENDOR_KIND_NONE);
    D_TESTS_POSTGRES_STUBS_CHECK(D_TESTS_POSTGRES_STUBS_KIND('0',
                                                             '8',
                                                             '0',
                                                             '0',
                                                             '6') ==
                                 D_DB_VENDOR_KIND_CONNECTION);
    D_TESTS_POSTGRES_STUBS_CHECK(D_TESTS_POSTGRES_STUBS_KIND('2',
                                                             '8',
                                                             'P',
                                                             '0',
                                                             '1') ==
                                 D_DB_VENDOR_KIND_AUTH);
    D_TESTS_POSTGRES_STUBS_CHECK(D_TESTS_POSTGRES_STUBS_KIND('2',
                                                             '3',
                                                             '5',
                                                             '0',
                                                             '5') ==
                                 D_DB_VENDOR_KIND_CONSTRAINT);
    D_TESTS_POSTGRES_STUBS_CHECK(D_TESTS_POSTGRES_STUBS_KIND('2',
                                                             '2',
                                                             '0',
                                                             '1',
                                                             '2') ==
                                 D_DB_VENDOR_KIND_DATA);
    D_TESTS_POSTGRES_STUBS_CHECK(D_TESTS_POSTGRES_STUBS_KIND('4',
                                                             '0',
                                                             'P',
                                                             '0',
                                                             '1') ==
                                 D_DB_VENDOR_KIND_BUSY);
    D_TESTS_POSTGRES_STUBS_CHECK(D_TESTS_POSTGRES_STUBS_KIND('5',
                                                             '5',
                                                             'P',
                                                             '0',
                                                             '3') ==
                                 D_DB_VENDOR_KIND_BUSY);
    D_TESTS_POSTGRES_STUBS_CHECK(D_TESTS_POSTGRES_STUBS_KIND('0',
                                                             'A',
                                                             '0',
                                                             '0',
                                                             '0') ==
                                 D_DB_VENDOR_KIND_UNSUPPORTED);
    D_TESTS_POSTGRES_STUBS_CHECK(D_TESTS_POSTGRES_STUBS_KIND('X',
                                                             'X',
                                                             '0',
                                                             '0',
                                                             '0') ==
                                 D_DB_VENDOR_KIND_INTERNAL);
    D_TESTS_POSTGRES_STUBS_CHECK(D_TESTS_POSTGRES_STUBS_KIND('5',
                                                             '3',
                                                             '2',
                                                             '0',
                                                             '0') ==
                                 D_DB_VENDOR_KIND_INTERNAL);
    D_TESTS_POSTGRES_STUBS_CHECK(D_TESTS_POSTGRES_STUBS_KIND('5',
                                                             '3',
                                                             '3',
                                                             '0',
                                                             '0') ==
                                 D_DB_VENDOR_KIND_CONNECTION);
    D_TESTS_POSTGRES_STUBS_CHECK(D_TESTS_POSTGRES_STUBS_KIND('5',
                                                             '7',
                                                             '0',
                                                             '1',
                                                             '4') ==
                                 D_DB_VENDOR_KIND_BUSY);
    D_TESTS_POSTGRES_STUBS_CHECK(D_TESTS_POSTGRES_STUBS_KIND('3',
                                                             'D',
                                                             '0',
                                                             '0',
                                                             '0') ==
                                 D_DB_VENDOR_KIND_NOT_FOUND);
    D_TESTS_POSTGRES_STUBS_CHECK(D_TESTS_POSTGRES_STUBS_KIND('4',
                                                             '2',
                                                             '6',
                                                             '0',
                                                             '1') ==
                                 D_DB_VENDOR_KIND_SYNTAX);
    D_TESTS_POSTGRES_STUBS_CHECK(D_TESTS_POSTGRES_STUBS_KIND('4',
                                                             '2',
                                                             '5',
                                                             '0',
                                                             '1') ==
                                 D_DB_VENDOR_KIND_DENIED);
    D_TESTS_POSTGRES_STUBS_CHECK(D_TESTS_POSTGRES_STUBS_KIND('0',
                                                             'L',
                                                             'P',
                                                             '0',
                                                             '1') ==
                                 D_DB_VENDOR_KIND_DENIED);
    D_TESTS_POSTGRES_STUBS_CHECK(D_TESTS_POSTGRES_STUBS_KIND('0',
                                                             'P',
                                                             '0',
                                                             '0',
                                                             '0') ==
                                 D_DB_VENDOR_KIND_DENIED);
    D_TESTS_POSTGRES_STUBS_CHECK(D_TESTS_POSTGRES_STUBS_KIND('4',
                                                             '2',
                                                             'P',
                                                             '0',
                                                             '1') ==
                                 D_DB_VENDOR_KIND_NOT_FOUND);
    D_TESTS_POSTGRES_STUBS_CHECK(D_TESTS_POSTGRES_STUBS_KIND('4',
                                                             '2',
                                                             '7',
                                                             '0',
                                                             '3') ==
                                 D_DB_VENDOR_KIND_NOT_FOUND);
    D_TESTS_POSTGRES_STUBS_CHECK(D_TESTS_POSTGRES_STUBS_KIND('4',
                                                             '2',
                                                             'P',
                                                             '0',
                                                             '7') ==
                                 D_DB_VENDOR_KIND_CONSTRAINT);
    D_TESTS_POSTGRES_STUBS_CHECK(D_TESTS_POSTGRES_STUBS_KIND('4',
                                                             '2',
                                                             '8',
                                                             '0',
                                                             '4') ==
                                 D_DB_VENDOR_KIND_DATA);

    // the default, given an SQLSTATE or none
    D_TESTS_POSTGRES_STUBS_CHECK(d_postgres_kind_default(0,
                                                         "42S02",
                                                         NULL) ==
                                 D_DB_VENDOR_KIND_NOT_FOUND);
    D_TESTS_POSTGRES_STUBS_CHECK(d_postgres_kind_default(duplicate,
                                                         NULL,
                                                         NULL) ==
                                 D_DB_VENDOR_KIND_CONSTRAINT);
    D_TESTS_POSTGRES_STUBS_CHECK(
        d_postgres_kind_default(0,
                                "4",
                                NULL) == D_DB_VENDOR_KIND_INTERNAL);

    // a program's function, and the default again
    dj_internal_kind_calls = 0;
    d_postgres_kind_set(d_tests_postgres_stubs_kind_fn,
                        &marker);
    D_TESTS_POSTGRES_STUBS_CHECK(
        d_postgres_kind(duplicate) == D_DB_VENDOR_KIND_DATA);
    D_TESTS_POSTGRES_STUBS_CHECK( (dj_internal_kind_calls == 1)         &&
                                  (dj_internal_kind_code == duplicate)  &&
                                  (dj_internal_kind_sqlstate != NULL)   &&
                                  (strcmp(dj_internal_kind_sqlstate,
                                          "23505") == 0)                &&
                                  (dj_internal_kind_user == &marker) );
    D_TESTS_POSTGRES_STUBS_CHECK(d_postgres_kind(0) == D_DB_VENDOR_KIND_NONE);
    D_TESTS_POSTGRES_STUBS_CHECK(dj_internal_kind_calls == 1);
    d_postgres_kind_set(NULL,
                        NULL);
    D_TESTS_POSTGRES_STUBS_CHECK(
        d_postgres_kind(duplicate) == D_DB_VENDOR_KIND_CONSTRAINT);

    return;
}


//==============================================================================
// RUN
//==============================================================================

/*
d_tests_postgres_stubs
  The suite's section: every test of the layer built without libpq, in
the order of the headers.
*/
void
d_tests_postgres_stubs(
    struct dj_test_suite* _suite
)
{
    dj_internal_suite = _suite;
    dj_internal_block = NULL;

    (void)d_test_suite_module(_suite,
                              "postgres_stubs");
    (void)d_test_suite_describe(_suite,
                                "modules/db/c/postgres built without libpq");

    d_tests_postgres_stubs_common();
    d_tests_postgres_stubs_connection();
    d_tests_postgres_stubs_nonblocking();
    d_tests_postgres_stubs_sent_and_statements();
    d_tests_postgres_stubs_query();
    d_tests_postgres_stubs_statement();
    d_tests_postgres_stubs_database();
    d_tests_postgres_stubs_tables();
    d_tests_postgres_stubs_objects();
    d_tests_postgres_stubs_transaction();
    d_tests_postgres_stubs_settings();
    d_tests_postgres_stubs_maintenance();
    d_tests_postgres_stubs_protocol();
    d_tests_postgres_stubs_kinds();

    dj_internal_suite = NULL;

    return;
}
