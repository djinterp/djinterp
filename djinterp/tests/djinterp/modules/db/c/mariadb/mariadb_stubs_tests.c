/*******************************************************************************
* djinterp [db]                                            mariadb_stubs_tests.c
*
*   The MariaDB layer built without a client library (D_CFG_MARIADB 0): every
* function answers as such a build must - D_DB_UNSUPPORTED, or false, 0 or
* NULL where it cannot fail - writes the answers it promises even on
* failure, and leaves every other output alone. Building and linking it at
* all proves the stubs need neither mysql.h nor a library.
*
*   Build: CMake's c_mariadb_stubs_tests, or scripts/ci/check_db_mariadb.sh,
* given `stubs`. By hand, from the repo root, at any language level from C99:
* this file and its runner, mariadb_stubs_tests_runner.c in the CMake leaf
* (build/cmake/config/testing/djinterp/modules/db/c/mariadb/), with DTest's C
* face (src/djinterp/modules/test/c/test_suite.c), db_*.c and the layer's
* sources, and -Iinc -Itests/djinterp/modules/db/c/mariadb -DD_CFG_MARIADB=0,
* linking nothing else.
*
*
* requires:  C17
* path:      /tests/djinterp/modules/db/c/mariadb/mariadb_stubs_tests.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.10.12
*                                                            revised: 2026.12.29
*******************************************************************************/
#include "./mariadb_stubs_tests.h"  // corresponding header
// std
#include <string.h>  // memcpy, memset, strcmp, strlen, strstr
// djinterp
#include "../../../../../../inc/djinterp/modules/db/c/mariadb/mariadb.h"  // unit under test
// re_std
#include "../../../../../../inc/re_std/c/cstdint/dstdint.h"  // int64_t, uint64_t


//==============================================================================
// HARNESS
//==============================================================================

// dj_internal_suite, dj_internal_block
//   state: the suite every check and note goes to, set by the entry point,
// and the block open last, so the tests of one header share its block.
static struct dj_test_suite* dj_internal_suite = NULL;
static const char*           dj_internal_block = NULL;

// dj_internal_marker
//   object: whose address stands in for a handle, which a build without a
// client can never make; the stubs never look behind it.
static int dj_internal_marker = 0;

/*
d_tests_mariadb_stubs_expect
  Records one check, with what was checked and where, against the test
open last.
*/
static
void
d_tests_mariadb_stubs_expect(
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
d_tests_mariadb_stubs_start
  Opens a test, and the block of the header it tests when that changes.
*/
static
void
d_tests_mariadb_stubs_start(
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

// D_TESTS_MARIADB_STUBS_CHECK
//   macro: records one check with its source text and line, which only the
// preprocessor can supply.
#define D_TESTS_MARIADB_STUBS_CHECK(_cond)                                    \
    d_tests_mariadb_stubs_expect((_cond), #_cond, __LINE__)

// D_TESTS_MARIADB_STUBS_UNSUPPORTED
//   macro: checks that a call reports D_DB_UNSUPPORTED, recording the call's
// own text and line, which again only the preprocessor can supply.
#define D_TESTS_MARIADB_STUBS_UNSUPPORTED(_call)                              \
    d_tests_mariadb_stubs_expect(((_call) == D_DB_UNSUPPORTED),               \
                                 #_call,                                      \
                                 __LINE__)


//==============================================================================
// TESTS
//==============================================================================

/*
d_tests_mariadb_stubs_common
  The library and server queries.
  Tests the following:
  - no client: the empty string, 0, not MariaDB's, no calls that do not
    block over TLS
  - no server: UNKNOWN, NULL, 0; no version reached; no feature supported
  - no native handle; no error; the layer's own results keep their messages,
    D_DB_UNSUPPORTED saying why
*/
static
void
d_tests_mariadb_stubs_common(void)
{
    struct dj_mariadb* const db =
        (struct dj_mariadb*)(void*)&dj_internal_marker;

    d_tests_mariadb_stubs_start("mariadb_common",
                                "mariadb_common");

    D_TESTS_MARIADB_STUBS_CHECK(strcmp(d_mariadb_client_version(),
                                       "") == 0);
    D_TESTS_MARIADB_STUBS_CHECK(d_mariadb_client_version_number() == 0ul);
    D_TESTS_MARIADB_STUBS_CHECK(!d_mariadb_client_is_mariadb());
    D_TESTS_MARIADB_STUBS_CHECK(!d_mariadb_client_nonblocking_tls());
    D_TESTS_MARIADB_STUBS_CHECK(d_mariadb_server_flavor(db) ==
                                D_MARIADB_FLAVOR_UNKNOWN);
    D_TESTS_MARIADB_STUBS_CHECK(d_mariadb_server_version(db) == NULL);
    D_TESTS_MARIADB_STUBS_CHECK(d_mariadb_server_version_number(db) == 0ul);
    D_TESTS_MARIADB_STUBS_CHECK(
        !d_mariadb_server_at_least(db,
                                   D_MARIADB_FLAVOR_MARIADB,
                                   0u,
                                   0u,
                                   0u));

    for (int f = D_MARIADB_FEATURE_CTE;
         f <= D_MARIADB_FEATURE_QUERY_ATTRIBUTES;
         ++f)
    {
        D_TESTS_MARIADB_STUBS_CHECK(
            !d_mariadb_supports(db,
                                (enum dj_mariadb_feature)f));
    }

    D_TESTS_MARIADB_STUBS_CHECK(d_mariadb_native(db) == NULL);
    D_TESTS_MARIADB_STUBS_CHECK(d_mariadb_error_code(db) == 0u);
    D_TESTS_MARIADB_STUBS_CHECK(strcmp(d_mariadb_error_message(db),
                                       "") == 0);
    D_TESTS_MARIADB_STUBS_CHECK(strcmp(d_mariadb_sqlstate(db),
                                       "") == 0);
    D_TESTS_MARIADB_STUBS_CHECK(strcmp(d_mariadb_result_message(D_DB_NOT_FOUND),
                                       "not found") == 0);
    D_TESTS_MARIADB_STUBS_CHECK(
        strcmp(d_mariadb_result_message(D_DB_INVALID_ARGUMENT),
               "invalid argument") == 0);
    D_TESTS_MARIADB_STUBS_CHECK(
        strstr(d_mariadb_result_message(D_DB_UNSUPPORTED),
               "no client library") != NULL);
    D_TESTS_MARIADB_STUBS_CHECK(
        strcmp(d_mariadb_result_message(D_DB_MISMATCH),
               d_db_status_message(D_DB_MISMATCH)) == 0);
    D_TESTS_MARIADB_STUBS_CHECK(strcmp(d_mariadb_result_message(1146),
                                       "unknown result") == 0);

    return;
}

/*
d_tests_mariadb_stubs_connection
  Connections.
  Tests the following:
  - connect and adopt fail, leaving NULL behind, connect_with's reason too
  - close accepts NULL, and refuses anything else, which no build made
  - changing user, resetting and ping fail; ids, counts and warnings are 0;
    no option reads back
*/
static
void
d_tests_mariadb_stubs_connection(void)
{
    struct dj_mariadb* const db      =
        (struct dj_mariadb*)(void*)&dj_internal_marker;
    struct dj_mariadb*       made    = db;
    const struct dj_mariadb_options options = { "localhost", NULL, NULL, NULL,
                                               0u, NULL };
    const struct dj_mariadb_setting setting = { D_MARIADB_SETTING_COMPRESS, 1ul,
                                               NULL, NULL };
    char*                          status  = (char*)(void*)&dj_internal_marker;
    unsigned int                   number  = 0u;

    d_tests_mariadb_stubs_start("mariadb_connection",
                                "mariadb_connection");

    D_TESTS_MARIADB_STUBS_UNSUPPORTED(d_mariadb_connect(&options,
                                                        &made));
    D_TESTS_MARIADB_STUBS_CHECK(made == NULL);
    made = db;
    D_TESTS_MARIADB_STUBS_UNSUPPORTED(d_mariadb_connect(NULL,
                                                        &made));
    D_TESTS_MARIADB_STUBS_CHECK(made == NULL);
    D_TESTS_MARIADB_STUBS_UNSUPPORTED(d_mariadb_connect(&options,
                                                        NULL));
    made = db;
    D_TESTS_MARIADB_STUBS_UNSUPPORTED(d_mariadb_connect_with(&options,
                                                             &setting,
                                                             1u,
                                                             &made,
                                                             &status));
    D_TESTS_MARIADB_STUBS_CHECK(made == NULL);
    D_TESTS_MARIADB_STUBS_CHECK(status == NULL);
    status = (char*)(void*)&dj_internal_marker;
    D_TESTS_MARIADB_STUBS_UNSUPPORTED(d_mariadb_connect_with(NULL,
                                                             NULL,
                                                             1u,
                                                             NULL,
                                                             NULL));
    made = db;
    D_TESTS_MARIADB_STUBS_UNSUPPORTED(d_mariadb_adopt(&dj_internal_marker,
                                                      true,
                                                      &made));
    D_TESTS_MARIADB_STUBS_CHECK(made == NULL);
    D_TESTS_MARIADB_STUBS_CHECK(d_mariadb_close(NULL) == D_DB_OK);
    D_TESTS_MARIADB_STUBS_UNSUPPORTED(d_mariadb_close(db));
    D_TESTS_MARIADB_STUBS_UNSUPPORTED(d_mariadb_change_user(db,
                                                            "user",
                                                            "password",
                                                            NULL));
    D_TESTS_MARIADB_STUBS_UNSUPPORTED(d_mariadb_reset_connection(db));
    D_TESTS_MARIADB_STUBS_UNSUPPORTED(d_mariadb_reset_connection(NULL));
    D_TESTS_MARIADB_STUBS_UNSUPPORTED(d_mariadb_ping(db));
    D_TESTS_MARIADB_STUBS_CHECK(d_mariadb_connection_id(db) == 0ul);
    D_TESTS_MARIADB_STUBS_UNSUPPORTED(d_mariadb_server_status(db,
                                                              &status));
    D_TESTS_MARIADB_STUBS_CHECK(status == (char*)(void*)&dj_internal_marker);
    D_TESTS_MARIADB_STUBS_CHECK(d_mariadb_last_insert_id(db) == 0u);
    D_TESTS_MARIADB_STUBS_CHECK(d_mariadb_changes(db) == 0);
    D_TESTS_MARIADB_STUBS_CHECK(d_mariadb_warning_count(db) == 0u);
    D_TESTS_MARIADB_STUBS_UNSUPPORTED(d_mariadb_get_option(db,
                                                           0,
                                                           &number));

    return;
}

/*
d_tests_mariadb_stubs_pending
  Whether a pending call was left as a finished one leaves it.
*/
static
bool
d_tests_mariadb_stubs_pending(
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
d_tests_mariadb_stubs_nonblocking
  Connecting, the session, SQL sent, statements and cancelling without
blocking, and the blocking cancel.
  Tests the following:
  - every start and continuation is D_DB_UNSUPPORTED, nothing pending; a
    connect's or a cancel's start leaves no handle and no reason, and a
    continuation leaves the handle it was given
  - a result's or a page's read leaves the rows and the count alone; a
    prepare's start leaves no statement
  - the blocking cancel is D_DB_UNSUPPORTED, no reason
*/
static
void
d_tests_mariadb_stubs_nonblocking(void)
{
    struct dj_mariadb* const        marker   =
        (struct dj_mariadb*)(void*)&dj_internal_marker;
    struct dj_mariadb*              db       = marker;
    char*                          reason   = (char*)(void*)&dj_internal_marker;
    struct dj_db_pending            pending;  // filled before it is read
    struct dj_db_rows               rows     = { 7u, 7u, NULL, NULL };
    int64_t                        changes  = 7;
    const struct dj_mariadb_setting brief[1] =
    {
        { D_MARIADB_SETTING_CONNECT_TIMEOUT, 2ul, NULL, NULL }
    };

    (void)d_test_suite_note(dj_internal_suite,
                            "mariadb_connection, _query, _statement: without "
                            "blocking");

    memset(&pending,
           0x5a,
           sizeof(pending));
    D_TESTS_MARIADB_STUBS_UNSUPPORTED(d_mariadb_connect_start(NULL,
                                                              &db,
                                                              &pending));
    D_TESTS_MARIADB_STUBS_CHECK( (db == NULL) &&
                                 (d_tests_mariadb_stubs_pending(&pending)) );
    db = marker;
    memset(&pending,
           0x5a,
           sizeof(pending));
    D_TESTS_MARIADB_STUBS_UNSUPPORTED(d_mariadb_connect_with_start(NULL,
                                                                   brief,
                                                                   1u,
                                                                   &db,
                                                                   &pending,
                                                                   &reason));
    D_TESTS_MARIADB_STUBS_CHECK( (db == NULL)      &&
                                 (reason == NULL)  &&
                                 (d_tests_mariadb_stubs_pending(&pending)) );
    db     = marker;
    reason = (char*)(void*)&dj_internal_marker;
    memset(&pending,
           0x5a,
           sizeof(pending));
    D_TESTS_MARIADB_STUBS_UNSUPPORTED(d_mariadb_connect_continue(&db,
                                                                 D_DB_WAIT_READ,
                                                                 &pending,
                                                                 &reason));
    D_TESTS_MARIADB_STUBS_CHECK( (db == marker)    &&
                                 (reason == NULL)  &&
                                 (d_tests_mariadb_stubs_pending(&pending)) );

    // the session
    memset(&pending,
           0x5a,
           sizeof(pending));
    D_TESTS_MARIADB_STUBS_UNSUPPORTED(d_mariadb_ping_start(marker,
                                                           &pending));
    D_TESTS_MARIADB_STUBS_CHECK(d_tests_mariadb_stubs_pending(&pending));
    D_TESTS_MARIADB_STUBS_UNSUPPORTED(d_mariadb_ping_continue(marker,
                                                              0u,
                                                              &pending));
    memset(&pending,
           0x5a,
           sizeof(pending));
    D_TESTS_MARIADB_STUBS_UNSUPPORTED(
        d_mariadb_reset_connection_start(marker,
                                         &pending));
    D_TESTS_MARIADB_STUBS_CHECK(d_tests_mariadb_stubs_pending(&pending));
    D_TESTS_MARIADB_STUBS_UNSUPPORTED(
        d_mariadb_reset_connection_continue(marker,
                                            0u,
                                            &pending));
    memset(&pending,
           0x5a,
           sizeof(pending));
    D_TESTS_MARIADB_STUBS_UNSUPPORTED(d_mariadb_change_user_start(marker,
                                                                  "u",
                                                                  "p",
                                                                  NULL,
                                                                  &pending));
    D_TESTS_MARIADB_STUBS_CHECK(d_tests_mariadb_stubs_pending(&pending));
    D_TESTS_MARIADB_STUBS_UNSUPPORTED(d_mariadb_change_user_continue(marker,
                                                                     0u,
                                                                     &pending));

    // SQL sent
    memset(&pending,
           0x5a,
           sizeof(pending));
    D_TESTS_MARIADB_STUBS_UNSUPPORTED(d_mariadb_send_query_start(marker,
                                                                 "SELECT 1",
                                                                 &pending));
    D_TESTS_MARIADB_STUBS_CHECK(d_tests_mariadb_stubs_pending(&pending));
    D_TESTS_MARIADB_STUBS_UNSUPPORTED(d_mariadb_send_query_continue(marker,
                                                                    0u,
                                                                    &pending));
    memset(&pending,
           0x5a,
           sizeof(pending));
    D_TESTS_MARIADB_STUBS_UNSUPPORTED(d_mariadb_next_result_start(marker,
                                                                  &pending,
                                                                  &rows,
                                                                  &changes));
    D_TESTS_MARIADB_STUBS_UNSUPPORTED(d_mariadb_next_result_continue(marker,
                                                                     0u,
                                                                     &pending,
                                                                     &rows,
                                                                     &changes));
    D_TESTS_MARIADB_STUBS_CHECK( (d_tests_mariadb_stubs_pending(&pending))  &&
                                 (rows.column_count == 7u)                  &&
                                 (rows.row_count == 7u)                     &&
                                 (changes == 7) );

    // statements
    {
        struct dj_mariadb_statement* const statement =
            (struct dj_mariadb_statement*)(void*)&dj_internal_marker;
        struct dj_mariadb_statement*       made      = statement;

        memset(&pending,
               0x5a,
               sizeof(pending));
        D_TESTS_MARIADB_STUBS_UNSUPPORTED(d_mariadb_prepare_start(marker,
                                                                  &made,
                                                                  "SELECT 1",
                                                                  &pending));
        D_TESTS_MARIADB_STUBS_CHECK((made == NULL) &&
                                    (d_tests_mariadb_stubs_pending(&pending)) );
        memset(&pending,
               0x5a,
               sizeof(pending));
        D_TESTS_MARIADB_STUBS_UNSUPPORTED(d_mariadb_prepare_continue(statement,
                                                                     0u,
                                                                     &pending));
        D_TESTS_MARIADB_STUBS_CHECK(d_tests_mariadb_stubs_pending(&pending));
        memset(&pending,
               0x5a,
               sizeof(pending));
        D_TESTS_MARIADB_STUBS_UNSUPPORTED(d_mariadb_execute_start(statement,
                                                                  &pending));
        D_TESTS_MARIADB_STUBS_CHECK(d_tests_mariadb_stubs_pending(&pending));
        D_TESTS_MARIADB_STUBS_UNSUPPORTED(
            d_mariadb_execute_update_continue(statement,
                                              0u,
                                              &pending,
                                              &changes));
        D_TESTS_MARIADB_STUBS_UNSUPPORTED(
            d_mariadb_execute_query_continue(statement,
                                             0u,
                                             &pending,
                                             &rows));
        memset(&pending,
               0x5a,
               sizeof(pending));
        D_TESTS_MARIADB_STUBS_UNSUPPORTED(
            d_mariadb_open_cursor_start(statement,
                                        &pending));
        D_TESTS_MARIADB_STUBS_UNSUPPORTED(
            d_mariadb_open_cursor_continue(statement,
                                           0u,
                                           &pending));
        D_TESTS_MARIADB_STUBS_UNSUPPORTED(d_mariadb_fetch_rows_start(statement,
                                                                     3u,
                                                                     &pending,
                                                                     &rows));
        D_TESTS_MARIADB_STUBS_UNSUPPORTED(
            d_mariadb_fetch_rows_continue(statement,
                                          0u,
                                          &pending,
                                          &rows));
        D_TESTS_MARIADB_STUBS_CHECK(
            (d_tests_mariadb_stubs_pending(&pending))  &&
            (rows.column_count == 7u)                  &&
            (rows.row_count == 7u)                     &&
            (changes == 7) );
    }

    // cancelling
    reason = (char*)(void*)&dj_internal_marker;
    D_TESTS_MARIADB_STUBS_UNSUPPORTED(d_mariadb_cancel(marker,
                                                       &reason));
    D_TESTS_MARIADB_STUBS_CHECK(reason == NULL);
    db     = marker;
    reason = (char*)(void*)&dj_internal_marker;
    memset(&pending,
           0x5a,
           sizeof(pending));
    D_TESTS_MARIADB_STUBS_UNSUPPORTED(d_mariadb_cancel_start(marker,
                                                             &db,
                                                             &pending,
                                                             &reason));
    D_TESTS_MARIADB_STUBS_CHECK( (db == NULL)      &&
                                 (reason == NULL)  &&
                                 (d_tests_mariadb_stubs_pending(&pending)) );
    db     = marker;
    reason = (char*)(void*)&dj_internal_marker;
    memset(&pending,
           0x5a,
           sizeof(pending));
    D_TESTS_MARIADB_STUBS_UNSUPPORTED(d_mariadb_cancel_continue(&db,
                                                                0u,
                                                                &pending,
                                                                &reason));
    D_TESTS_MARIADB_STUBS_CHECK( (db == marker)    &&
                                 (reason == NULL)  &&
                                 (d_tests_mariadb_stubs_pending(&pending)) );

    return;
}

/*
d_tests_mariadb_stubs_query
  Statements, counts, values, rows, quoting and query attributes.
  Tests the following:
  - every statement and query is D_DB_UNSUPPORTED, its count, value or rows
    untouched
  - quoting gives NULL
  - setting and clearing query attributes are D_DB_UNSUPPORTED
*/
static
void
d_tests_mariadb_stubs_query(void)
{
    struct dj_mariadb* const db     =
        (struct dj_mariadb*)(void*)&dj_internal_marker;
    int64_t                 number = 7;
    double                  real   = 7.0;
    char*                   text   = (char*)(void*)&dj_internal_marker;
    struct dj_db_rows        rows   = { 7u, 7u, NULL, NULL };

    d_tests_mariadb_stubs_start("mariadb_query",
                                "mariadb_query");

    D_TESTS_MARIADB_STUBS_UNSUPPORTED(d_mariadb_exec(db,
                                                     "SELECT 1"));
    D_TESTS_MARIADB_STUBS_UNSUPPORTED(d_mariadb_execf(db,
                                                      "SELECT %d",
                                                      1));
    D_TESTS_MARIADB_STUBS_UNSUPPORTED(d_mariadb_exec_script(db,
                                                            "SELECT 1"));
    D_TESTS_MARIADB_STUBS_UNSUPPORTED(d_mariadb_query_int64(db,
                                                            &number,
                                                            "SELECT 1"));
    D_TESTS_MARIADB_STUBS_UNSUPPORTED(d_mariadb_query_int64f(db,
                                                             &number,
                                                             "SELECT %d",
                                                             1));
    D_TESTS_MARIADB_STUBS_UNSUPPORTED(d_mariadb_query_double(db,
                                                             &real,
                                                             "SELECT 1"));
    D_TESTS_MARIADB_STUBS_UNSUPPORTED(d_mariadb_query_doublef(db,
                                                              &real,
                                                              "SELECT %g",
                                                              1.0));
    D_TESTS_MARIADB_STUBS_UNSUPPORTED(d_mariadb_query_text(db,
                                                           &text,
                                                           "SELECT 1"));
    D_TESTS_MARIADB_STUBS_UNSUPPORTED(d_mariadb_query_textf(db,
                                                            &text,
                                                            "SELECT %Q",
                                                            "x"));
    D_TESTS_MARIADB_STUBS_CHECK(number == 7);
    D_TESTS_MARIADB_STUBS_CHECK(real == 7.0);
    D_TESTS_MARIADB_STUBS_CHECK(text == (char*)(void*)&dj_internal_marker);
    D_TESTS_MARIADB_STUBS_UNSUPPORTED(d_mariadb_exec_changes(db,
                                                             &number,
                                                             "SELECT 1"));
    D_TESTS_MARIADB_STUBS_UNSUPPORTED(d_mariadb_execf_changes(db,
                                                              &number,
                                                              "SELECT %d",
                                                              1));
    D_TESTS_MARIADB_STUBS_UNSUPPORTED(d_mariadb_query_rows(db,
                                                           &rows,
                                                           "SELECT 1"));
    D_TESTS_MARIADB_STUBS_UNSUPPORTED(d_mariadb_query_rowsf(db,
                                                            &rows,
                                                            "SELECT %d",
                                                            1));
    D_TESTS_MARIADB_STUBS_CHECK(number == 7);
    D_TESTS_MARIADB_STUBS_CHECK( (rows.column_count == 7u) &&
                                 (rows.row_count == 7u) );
    D_TESTS_MARIADB_STUBS_CHECK(d_mariadb_quote_identifier("x") == NULL);
    D_TESTS_MARIADB_STUBS_CHECK(d_mariadb_quote_literal(db,
                                                        "x") == NULL);
    D_TESTS_MARIADB_STUBS_UNSUPPORTED(d_mariadb_set_query_attribute(db,
                                                                    "name",
                                                                    "value"));
    D_TESTS_MARIADB_STUBS_UNSUPPORTED(d_mariadb_clear_query_attributes(db));

    return;
}

/*
d_tests_mariadb_stubs_statement
  Prepared statements.
  Tests the following:
  - preparing is D_DB_UNSUPPORTED, leaving the statement NULL as a failed
    prepare does
  - finalizing succeeds; the describers answer 0 and NULL
  - every bind, clear and run is D_DB_UNSUPPORTED, the count and the rows
    untouched; so is every cursor call
*/
static
void
d_tests_mariadb_stubs_statement(void)
{
    struct dj_mariadb* const     db        =
        (struct dj_mariadb*)(void*)&dj_internal_marker;
    struct dj_mariadb_statement* statement =
        (struct dj_mariadb_statement*)(void*)&dj_internal_marker;
    int64_t                     changes   = 7;
    struct dj_db_rows            rows      = { 7u, 7u, NULL, NULL };

    d_tests_mariadb_stubs_start("mariadb_statement",
                                "mariadb_statement");

    D_TESTS_MARIADB_STUBS_UNSUPPORTED(d_mariadb_prepare(db,
                                                        &statement,
                                                        "SELECT 1"));
    D_TESTS_MARIADB_STUBS_CHECK(statement == NULL);
    statement = (struct dj_mariadb_statement*)(void*)&dj_internal_marker;
    D_TESTS_MARIADB_STUBS_UNSUPPORTED(d_mariadb_preparef(db,
                                                         &statement,
                                                         "SELECT %d",
                                                         1));
    D_TESTS_MARIADB_STUBS_CHECK(statement == NULL);
    D_TESTS_MARIADB_STUBS_UNSUPPORTED(d_mariadb_prepare(db,
                                                        NULL,
                                                        "SELECT 1"));

    statement = (struct dj_mariadb_statement*)(void*)&dj_internal_marker;
    D_TESTS_MARIADB_STUBS_CHECK(d_mariadb_finalize(NULL) == 0);
    D_TESTS_MARIADB_STUBS_CHECK(d_mariadb_parameter_count(statement) == 0u);
    D_TESTS_MARIADB_STUBS_CHECK(d_mariadb_statement_connection(statement) ==
                                NULL);
    D_TESTS_MARIADB_STUBS_UNSUPPORTED(d_mariadb_bind_null(statement,
                                                          1u));
    D_TESTS_MARIADB_STUBS_UNSUPPORTED(d_mariadb_bind_bool(statement,
                                                          1u,
                                                          true));
    D_TESTS_MARIADB_STUBS_UNSUPPORTED(d_mariadb_bind_int64(statement,
                                                           1u,
                                                           1));
    D_TESTS_MARIADB_STUBS_UNSUPPORTED(d_mariadb_bind_double(statement,
                                                            1u,
                                                            1.0));
    D_TESTS_MARIADB_STUBS_UNSUPPORTED(d_mariadb_bind_text(statement,
                                                          1u,
                                                          "x"));
    D_TESTS_MARIADB_STUBS_UNSUPPORTED(d_mariadb_bind_blob(statement,
                                                          1u,
                                                          "x",
                                                          1u));
    D_TESTS_MARIADB_STUBS_UNSUPPORTED(d_mariadb_clear_bindings(statement));
    D_TESTS_MARIADB_STUBS_UNSUPPORTED(d_mariadb_execute_update(statement,
                                                               &changes));
    D_TESTS_MARIADB_STUBS_UNSUPPORTED(d_mariadb_execute_query(statement,
                                                              &rows));
    D_TESTS_MARIADB_STUBS_UNSUPPORTED(d_mariadb_open_cursor(statement));
    D_TESTS_MARIADB_STUBS_UNSUPPORTED(d_mariadb_fetch_rows(statement,
                                                           2u,
                                                           &rows));
    D_TESTS_MARIADB_STUBS_UNSUPPORTED(d_mariadb_close_cursor(statement));
    D_TESTS_MARIADB_STUBS_CHECK(changes == 7);
    D_TESTS_MARIADB_STUBS_CHECK( (rows.column_count == 7u) &&
                                 (rows.row_count == 7u) );

    return;
}

/*
d_tests_mariadb_stubs_database
  Databases.
  Tests the following:
  - the predicates answer no, and the _s form writes it
  - everything else is D_DB_UNSUPPORTED, its outputs untouched
*/
static
void
d_tests_mariadb_stubs_database(void)
{
    struct dj_mariadb* const db      =
        (struct dj_mariadb*)(void*)&dj_internal_marker;
    struct dj_db_name_list   names   = { 3u, NULL };
    char*                   current = (char*)(void*)&dj_internal_marker;
    bool                    exists  = true;

    d_tests_mariadb_stubs_start("mariadb_database",
                                "mariadb_database");

    D_TESTS_MARIADB_STUBS_CHECK(!d_mariadb_has_database(db,
                                                        "mysql"));
    D_TESTS_MARIADB_STUBS_UNSUPPORTED(d_mariadb_has_database_s(db,
                                                               "mysql",
                                                               &exists));
    D_TESTS_MARIADB_STUBS_CHECK(!exists);
    D_TESTS_MARIADB_STUBS_UNSUPPORTED(d_mariadb_has_database_s(db,
                                                               "mysql",
                                                               NULL));
    D_TESTS_MARIADB_STUBS_UNSUPPORTED(d_mariadb_create_database(db,
                                                                "x",
                                                                0u));
    D_TESTS_MARIADB_STUBS_UNSUPPORTED(d_mariadb_drop_database(db,
                                                              "x",
                                                              0u));
    D_TESTS_MARIADB_STUBS_UNSUPPORTED(d_mariadb_list_databases(db,
                                                               &names));
    D_TESTS_MARIADB_STUBS_CHECK(names.count == 3u);
    D_TESTS_MARIADB_STUBS_UNSUPPORTED(d_mariadb_use_database(db,
                                                             "x"));
    D_TESTS_MARIADB_STUBS_UNSUPPORTED(d_mariadb_current_database(db,
                                                                 &current));
    D_TESTS_MARIADB_STUBS_CHECK(current == (char*)(void*)&dj_internal_marker);

    return;
}

/*
d_tests_mariadb_stubs_tables
  Tables and columns.
  Tests the following:
  - the predicates answer no, and the _s forms write it
  - everything else is D_DB_UNSUPPORTED, its outputs untouched
*/
static
void
d_tests_mariadb_stubs_tables(void)
{
    struct dj_mariadb* const  db      =
        (struct dj_mariadb*)(void*)&dj_internal_marker;
    const struct dj_db_column column  = { "a", D_DB_TYPE_INTEGER, 0u, NULL, 0u,
                                         0u, NULL, 0u };
    struct dj_db_name_list    names   = { 3u, NULL };
    struct dj_db_column_list  columns = { 3u, NULL };
    int64_t                  count   = 7;
    bool                     exists  = true;

    d_tests_mariadb_stubs_start("mariadb_schema",
                                "tables and columns");

    D_TESTS_MARIADB_STUBS_CHECK(!d_mariadb_has_table(db,
                                                     NULL,
                                                     "t"));
    D_TESTS_MARIADB_STUBS_UNSUPPORTED(d_mariadb_has_table_s(db,
                                                            NULL,
                                                            "t",
                                                            &exists));
    D_TESTS_MARIADB_STUBS_CHECK(!exists);
    D_TESTS_MARIADB_STUBS_UNSUPPORTED(d_mariadb_create_table(db,
                                                             NULL,
                                                             "t",
                                                             &column,
                                                             1u,
                                                             0u));
    D_TESTS_MARIADB_STUBS_UNSUPPORTED(d_mariadb_create_table_sql(db,
                                                                 NULL,
                                                                 "t",
                                                                 "a INT",
                                                                 0u));
    D_TESTS_MARIADB_STUBS_UNSUPPORTED(d_mariadb_drop_table(db,
                                                           NULL,
                                                           "t",
                                                           0u));
    D_TESTS_MARIADB_STUBS_UNSUPPORTED(d_mariadb_rename_table(db,
                                                             NULL,
                                                             "t",
                                                             "u"));
    D_TESTS_MARIADB_STUBS_UNSUPPORTED(d_mariadb_truncate_table(db,
                                                               NULL,
                                                               "t"));
    D_TESTS_MARIADB_STUBS_UNSUPPORTED(d_mariadb_count_rows(db,
                                                           NULL,
                                                           "t",
                                                           &count));
    D_TESTS_MARIADB_STUBS_CHECK(count == 7);
    D_TESTS_MARIADB_STUBS_UNSUPPORTED(d_mariadb_list_tables(db,
                                                            NULL,
                                                            &names));
    D_TESTS_MARIADB_STUBS_CHECK(names.count == 3u);

    exists = true;
    D_TESTS_MARIADB_STUBS_CHECK(!d_mariadb_has_column(db,
                                                      NULL,
                                                      "t",
                                                      "a"));
    D_TESTS_MARIADB_STUBS_UNSUPPORTED(d_mariadb_has_column_s(db,
                                                             NULL,
                                                             "t",
                                                             "a",
                                                             &exists));
    D_TESTS_MARIADB_STUBS_CHECK(!exists);
    D_TESTS_MARIADB_STUBS_UNSUPPORTED(d_mariadb_add_column(db,
                                                           NULL,
                                                           "t",
                                                           &column));
    D_TESTS_MARIADB_STUBS_UNSUPPORTED(d_mariadb_add_column_sql(db,
                                                               NULL,
                                                               "t",
                                                               "b INT"));
    D_TESTS_MARIADB_STUBS_UNSUPPORTED(d_mariadb_modify_column(db,
                                                              NULL,
                                                              "t",
                                                              &column));
    D_TESTS_MARIADB_STUBS_UNSUPPORTED(d_mariadb_rename_column(db,
                                                              NULL,
                                                              "t",
                                                              "a",
                                                              "b"));
    D_TESTS_MARIADB_STUBS_UNSUPPORTED(d_mariadb_drop_column(db,
                                                            NULL,
                                                            "t",
                                                            "a"));
    D_TESTS_MARIADB_STUBS_UNSUPPORTED(d_mariadb_list_columns(db,
                                                             NULL,
                                                             "t",
                                                             &columns));
    D_TESTS_MARIADB_STUBS_CHECK(columns.count == 3u);

    return;
}

/*
d_tests_mariadb_stubs_objects
  Indexes, views and triggers.
  Tests the following:
  - the predicates answer no, and the _s forms write it
  - everything else is D_DB_UNSUPPORTED, its outputs untouched
*/
static
void
d_tests_mariadb_stubs_objects(void)
{
    struct dj_mariadb* const db     =
        (struct dj_mariadb*)(void*)&dj_internal_marker;
    struct dj_db_name_list   names  = { 3u, NULL };
    bool                    exists = true;

    d_tests_mariadb_stubs_start("mariadb_schema",
                                "indexes, views and triggers");

    D_TESTS_MARIADB_STUBS_CHECK(!d_mariadb_has_index(db,
                                                     NULL,
                                                     "i",
                                                     "t"));
    D_TESTS_MARIADB_STUBS_UNSUPPORTED(d_mariadb_has_index_s(db,
                                                            NULL,
                                                            "i",
                                                            "t",
                                                            &exists));
    D_TESTS_MARIADB_STUBS_CHECK(!exists);
    D_TESTS_MARIADB_STUBS_UNSUPPORTED(d_mariadb_create_index(db,
                                                             NULL,
                                                             "i",
                                                             "t",
                                                             "a",
                                                             0u));
    D_TESTS_MARIADB_STUBS_UNSUPPORTED(d_mariadb_drop_index(db,
                                                           NULL,
                                                           "i",
                                                           "t",
                                                           0u));
    D_TESTS_MARIADB_STUBS_UNSUPPORTED(d_mariadb_list_indexes(db,
                                                             NULL,
                                                             "t",
                                                             &names));

    exists = true;
    D_TESTS_MARIADB_STUBS_CHECK(!d_mariadb_has_view(db,
                                                    NULL,
                                                    "v"));
    D_TESTS_MARIADB_STUBS_UNSUPPORTED(d_mariadb_has_view_s(db,
                                                           NULL,
                                                           "v",
                                                           &exists));
    D_TESTS_MARIADB_STUBS_CHECK(!exists);
    D_TESTS_MARIADB_STUBS_UNSUPPORTED(d_mariadb_create_view(db,
                                                            NULL,
                                                            "v",
                                                            "SELECT 1",
                                                            0u));
    D_TESTS_MARIADB_STUBS_UNSUPPORTED(d_mariadb_drop_view(db,
                                                          NULL,
                                                          "v",
                                                          0u));
    D_TESTS_MARIADB_STUBS_UNSUPPORTED(d_mariadb_list_views(db,
                                                           NULL,
                                                           &names));

    exists = true;
    D_TESTS_MARIADB_STUBS_CHECK(!d_mariadb_has_trigger(db,
                                                       NULL,
                                                       "tr"));
    D_TESTS_MARIADB_STUBS_UNSUPPORTED(d_mariadb_has_trigger_s(db,
                                                              NULL,
                                                              "tr",
                                                              &exists));
    D_TESTS_MARIADB_STUBS_CHECK(!exists);
    D_TESTS_MARIADB_STUBS_UNSUPPORTED(
        d_mariadb_create_trigger(db,
                                 NULL,
                                 "tr",
                                 "BEFORE INSERT ON t FOR EACH ROW SET @a = 1",
                                 0u));
    D_TESTS_MARIADB_STUBS_UNSUPPORTED(d_mariadb_drop_trigger(db,
                                                             NULL,
                                                             "tr",
                                                             0u));
    D_TESTS_MARIADB_STUBS_UNSUPPORTED(d_mariadb_list_triggers(db,
                                                              NULL,
                                                              NULL,
                                                              &names));
    D_TESTS_MARIADB_STUBS_CHECK(names.count == 3u);

    return;
}

/*
d_tests_mariadb_stubs_transaction
  Transactions and savepoints.
  Tests the following:
  - every verb is D_DB_UNSUPPORTED; no transaction is open
*/
static
void
d_tests_mariadb_stubs_transaction(void)
{
    struct dj_mariadb* const db =
        (struct dj_mariadb*)(void*)&dj_internal_marker;

    d_tests_mariadb_stubs_start("mariadb_transaction",
                                "mariadb_transaction");

    D_TESTS_MARIADB_STUBS_UNSUPPORTED(
        d_mariadb_begin_transaction(db,
                                    D_MARIADB_TRANSACTION_READ_WRITE));
    D_TESTS_MARIADB_STUBS_UNSUPPORTED(d_mariadb_commit(db));
    D_TESTS_MARIADB_STUBS_UNSUPPORTED(d_mariadb_rollback(db));
    D_TESTS_MARIADB_STUBS_CHECK(!d_mariadb_in_transaction(db));
    D_TESTS_MARIADB_STUBS_UNSUPPORTED(d_mariadb_create_savepoint(db,
                                                                 "s"));
    D_TESTS_MARIADB_STUBS_UNSUPPORTED(d_mariadb_release_savepoint(db,
                                                                  "s"));
    D_TESTS_MARIADB_STUBS_UNSUPPORTED(d_mariadb_rollback_to_savepoint(db,
                                                                      "s"));

    return;
}

/*
d_tests_mariadb_stubs_settings
  Session settings, and the session's changes.
  Tests the following:
  - every setter and getter is D_DB_UNSUPPORTED, the getters' outputs
    untouched
  - the session's changes are D_DB_UNSUPPORTED, the list untouched
*/
static
void
d_tests_mariadb_stubs_settings(void)
{
    struct dj_mariadb* const  db      =
        (struct dj_mariadb*)(void*)&dj_internal_marker;
    bool                     enabled = true;
    enum dj_mariadb_isolation level   = D_MARIADB_ISOLATION_SERIALIZABLE;
    unsigned                 seconds = 7u;
    char*                    text    = (char*)(void*)&dj_internal_marker;
    struct dj_db_name_list    entries = { 7u, NULL };

    d_tests_mariadb_stubs_start("mariadb_settings",
                                "mariadb_settings");

    D_TESTS_MARIADB_STUBS_UNSUPPORTED(d_mariadb_set_autocommit(db,
                                                               false));
    D_TESTS_MARIADB_STUBS_UNSUPPORTED(d_mariadb_get_autocommit(db,
                                                               &enabled));
    D_TESTS_MARIADB_STUBS_UNSUPPORTED(
        d_mariadb_set_isolation_level(db,
                                      D_MARIADB_ISOLATION_READ_COMMITTED));
    D_TESTS_MARIADB_STUBS_UNSUPPORTED(d_mariadb_get_isolation_level(db,
                                                                    &level));
    D_TESTS_MARIADB_STUBS_UNSUPPORTED(
        d_mariadb_set_next_isolation_level(db,
                                           D_MARIADB_ISOLATION_SERIALIZABLE));
    D_TESTS_MARIADB_STUBS_UNSUPPORTED(d_mariadb_set_lock_wait_timeout(db,
                                                                      5u));
    D_TESTS_MARIADB_STUBS_UNSUPPORTED(
        d_mariadb_get_lock_wait_timeout(db,
                                        &seconds));
    D_TESTS_MARIADB_STUBS_UNSUPPORTED(d_mariadb_set_charset(db,
                                                            "utf8mb4"));
    D_TESTS_MARIADB_STUBS_UNSUPPORTED(d_mariadb_get_charset(db,
                                                            &text));
    D_TESTS_MARIADB_STUBS_UNSUPPORTED(d_mariadb_set_time_zone(db,
                                                              "+00:00"));
    D_TESTS_MARIADB_STUBS_UNSUPPORTED(d_mariadb_get_time_zone(db,
                                                              &text));
    D_TESTS_MARIADB_STUBS_UNSUPPORTED(d_mariadb_set_sql_mode(db,
                                                             ""));
    D_TESTS_MARIADB_STUBS_UNSUPPORTED(d_mariadb_get_sql_mode(db,
                                                             &text));
    D_TESTS_MARIADB_STUBS_UNSUPPORTED(d_mariadb_set_variable(db,
                                                             "wait_timeout",
                                                             "10"));
    D_TESTS_MARIADB_STUBS_UNSUPPORTED(d_mariadb_get_variable(db,
                                                             "wait_timeout",
                                                             &text));
    D_TESTS_MARIADB_STUBS_UNSUPPORTED(
        d_mariadb_session_track(db,
                                D_MARIADB_TRACK_SCHEMA,
                                &entries));
    D_TESTS_MARIADB_STUBS_CHECK(enabled);
    D_TESTS_MARIADB_STUBS_CHECK(level == D_MARIADB_ISOLATION_SERIALIZABLE);
    D_TESTS_MARIADB_STUBS_CHECK(seconds == 7u);
    D_TESTS_MARIADB_STUBS_CHECK(text == (char*)(void*)&dj_internal_marker);
    D_TESTS_MARIADB_STUBS_CHECK( (entries.count == 7u) &&
                                 (entries.names == NULL) );

    return;
}

/*
d_tests_mariadb_stubs_maintenance
  Upkeep.
  Tests the following:
  - every operation is D_DB_UNSUPPORTED, its answer untouched
*/
static
void
d_tests_mariadb_stubs_maintenance(void)
{
    struct dj_mariadb* const db       =
        (struct dj_mariadb*)(void*)&dj_internal_marker;
    bool                    ok       = true;
    uint64_t                checksum = 7u;

    d_tests_mariadb_stubs_start("mariadb_maintenance",
                                "mariadb_maintenance");

    D_TESTS_MARIADB_STUBS_UNSUPPORTED(d_mariadb_analyze_table(db,
                                                              NULL,
                                                              "t"));
    D_TESTS_MARIADB_STUBS_UNSUPPORTED(d_mariadb_optimize_table(db,
                                                               NULL,
                                                               "t"));
    D_TESTS_MARIADB_STUBS_UNSUPPORTED(d_mariadb_check_table(db,
                                                            NULL,
                                                            "t",
                                                            &ok));
    D_TESTS_MARIADB_STUBS_UNSUPPORTED(d_mariadb_checksum_table(db,
                                                               NULL,
                                                               "t",
                                                               &checksum));
    D_TESTS_MARIADB_STUBS_CHECK(ok);
    D_TESTS_MARIADB_STUBS_CHECK(checksum == 7u);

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
d_tests_mariadb_stubs_kind_fn
  A program's sorting function: records what it is given, and sorts every
failure as data.
*/
static
enum dj_db_vendor_kind
d_tests_mariadb_stubs_kind_fn(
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

/*
d_tests_mariadb_stubs_kinds
  Sorting MariaDB's and MySQL's results into db_common.h's kinds, which
needs no client.
  Tests the following:
  - success and the layer's own results are of no kind
  - the numbers the header names sort as it says, a login refused auth and
    a privilege missing denied; a number it knows sorts by itself, not its
    SQLSTATE; another number sorts by its SQLSTATE but for HY000, and is
    internal without one
  - a program's function is given no SQLSTATE for no handle, and is not
    called for success; NULL sets the default again
*/
static
void
d_tests_mariadb_stubs_kinds(void)
{
    int marker = 0;

    d_tests_mariadb_stubs_start("mariadb_common",
                                "kinds");

    // no kind
    D_TESTS_MARIADB_STUBS_CHECK(d_mariadb_kind(NULL,
                                               0) == D_DB_VENDOR_KIND_NONE);
    D_TESTS_MARIADB_STUBS_CHECK(
        d_mariadb_kind(NULL,
                       D_DB_EXISTS) == D_DB_VENDOR_KIND_NONE);

    // the numbers, and one it does not know
    D_TESTS_MARIADB_STUBS_CHECK(
        d_mariadb_kind(NULL,
                       2006) == D_DB_VENDOR_KIND_CONNECTION);
    D_TESTS_MARIADB_STUBS_CHECK(
        d_mariadb_kind(NULL,
                       1040) == D_DB_VENDOR_KIND_CONNECTION);
    D_TESTS_MARIADB_STUBS_CHECK(d_mariadb_kind(NULL,
                                               1045) == D_DB_VENDOR_KIND_AUTH);
    D_TESTS_MARIADB_STUBS_CHECK(d_mariadb_kind(NULL,
                                               1698) == D_DB_VENDOR_KIND_AUTH);
    D_TESTS_MARIADB_STUBS_CHECK(
        d_mariadb_kind(NULL,
                       1044) == D_DB_VENDOR_KIND_DENIED);
    D_TESTS_MARIADB_STUBS_CHECK(
        d_mariadb_kind(NULL,
                       1142) == D_DB_VENDOR_KIND_DENIED);
    D_TESTS_MARIADB_STUBS_CHECK(
        d_mariadb_kind(NULL,
                       1227) == D_DB_VENDOR_KIND_DENIED);
    D_TESTS_MARIADB_STUBS_CHECK(
        d_mariadb_kind(NULL,
                       1370) == D_DB_VENDOR_KIND_DENIED);
    D_TESTS_MARIADB_STUBS_CHECK(
        d_mariadb_kind(NULL,
                       1062) == D_DB_VENDOR_KIND_CONSTRAINT);
    D_TESTS_MARIADB_STUBS_CHECK(
        d_mariadb_kind(NULL,
                       1452) == D_DB_VENDOR_KIND_CONSTRAINT);
    D_TESTS_MARIADB_STUBS_CHECK(
        d_mariadb_kind(NULL,
                       1064) == D_DB_VENDOR_KIND_SYNTAX);
    D_TESTS_MARIADB_STUBS_CHECK(
        d_mariadb_kind(NULL,
                       1146) == D_DB_VENDOR_KIND_NOT_FOUND);
    D_TESTS_MARIADB_STUBS_CHECK(d_mariadb_kind(NULL,
                                               1213) == D_DB_VENDOR_KIND_BUSY);
    D_TESTS_MARIADB_STUBS_CHECK(d_mariadb_kind(NULL,
                                               1366) == D_DB_VENDOR_KIND_DATA);
    D_TESTS_MARIADB_STUBS_CHECK(
        d_mariadb_kind(NULL,
                       1235) == D_DB_VENDOR_KIND_UNSUPPORTED);
    D_TESTS_MARIADB_STUBS_CHECK(
        d_mariadb_kind(NULL,
                       2008) == D_DB_VENDOR_KIND_INTERNAL);
    D_TESTS_MARIADB_STUBS_CHECK(
        d_mariadb_kind(NULL,
                       9999) == D_DB_VENDOR_KIND_INTERNAL);

    // another number's SQLSTATE, but for the catch-all
    D_TESTS_MARIADB_STUBS_CHECK(d_mariadb_kind_default(9999,
                                                       "23000",
                                                       NULL) ==
                                D_DB_VENDOR_KIND_CONSTRAINT);
    D_TESTS_MARIADB_STUBS_CHECK(d_mariadb_kind_default(9999,
                                                       "42S22",
                                                       NULL) ==
                                D_DB_VENDOR_KIND_NOT_FOUND);
    D_TESTS_MARIADB_STUBS_CHECK(d_mariadb_kind_default(9999,
                                                       "HY000",
                                                       NULL) ==
                                D_DB_VENDOR_KIND_INTERNAL);
    // a number it knows over its SQLSTATE: 1095 says HY000, 1211 42000
    D_TESTS_MARIADB_STUBS_CHECK(d_mariadb_kind_default(1095,
                                                       "HY000",
                                                       NULL) ==
                                D_DB_VENDOR_KIND_DENIED);
    D_TESTS_MARIADB_STUBS_CHECK(d_mariadb_kind_default(1211,
                                                       "42000",
                                                       NULL) ==
                                D_DB_VENDOR_KIND_DENIED);

    // a program's function, and the default again
    dj_internal_kind_calls = 0;
    d_mariadb_kind_set(d_tests_mariadb_stubs_kind_fn,
                       &marker);
    D_TESTS_MARIADB_STUBS_CHECK(d_mariadb_kind(NULL,
                                               1062) == D_DB_VENDOR_KIND_DATA);
    D_TESTS_MARIADB_STUBS_CHECK( (dj_internal_kind_calls == 1)        &&
                                 (dj_internal_kind_code == 1062)      &&
                                 (dj_internal_kind_sqlstate == NULL)  &&
                                 (dj_internal_kind_user == &marker) );
    D_TESTS_MARIADB_STUBS_CHECK(d_mariadb_kind(NULL,
                                               0) == D_DB_VENDOR_KIND_NONE);
    D_TESTS_MARIADB_STUBS_CHECK(dj_internal_kind_calls == 1);
    d_mariadb_kind_set(NULL,
                       NULL);
    D_TESTS_MARIADB_STUBS_CHECK(
        d_mariadb_kind(NULL,
                       1062) == D_DB_VENDOR_KIND_CONSTRAINT);

    return;
}

/*
d_tests_mariadb_stubs
  The suite's section: every test of the layer built without a client, in
the order of the headers.
*/
void
d_tests_mariadb_stubs(
    struct dj_test_suite* _suite
)
{
    dj_internal_suite = _suite;
    dj_internal_block = NULL;

    (void)d_test_suite_module(_suite,
                              "mariadb_stubs");
    (void)d_test_suite_describe(_suite,
                                "modules/db/c/mariadb built without a client");

    d_tests_mariadb_stubs_common();
    d_tests_mariadb_stubs_connection();
    d_tests_mariadb_stubs_nonblocking();
    d_tests_mariadb_stubs_query();
    d_tests_mariadb_stubs_statement();
    d_tests_mariadb_stubs_database();
    d_tests_mariadb_stubs_tables();
    d_tests_mariadb_stubs_objects();
    d_tests_mariadb_stubs_transaction();
    d_tests_mariadb_stubs_settings();
    d_tests_mariadb_stubs_maintenance();
    d_tests_mariadb_stubs_kinds();

    dj_internal_suite = NULL;

    return;
}
