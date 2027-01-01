/*******************************************************************************
* djinterp [db]                                       neo4j_wire_tests_cursors.c
*
* neo4j_cursor.h over a scripted server: records a batch at a time, several
* cursors on one handle, what ends one early, and pages.
*
*
* requires:  C17
* path:      /tests/djinterp/modules/db/c/neo4j/neo4j_wire_tests_cursors.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.24
*                                                            revised: 2026.12.30
*******************************************************************************/
#include "./neo4j_wire_tests.h"  // the suite
// std
#include <string.h>  // strcmp
// djinterp
#include "../../../../../../inc/djinterp/modules/net/c/net_common.h"  // D_NET_ERROR_*
// re_std
#include "../../../../../../inc/re_std/c/cstdint/dstdint.h"  // int64_t


// dj_internal_tests_neo4j_fetch
//   table: settings that have records asked for two at a time.
static const struct dj_neo4j_setting dj_internal_tests_neo4j_fetch[] =
{
    { D_NEO4J_SETTING_FETCH_SIZE, 2ul, NULL }
};

/**
 * @brief Reads a cursor's next record and gives its first value, an integer.
 *
 * @param[in,out] _cursor  the cursor.
 * @return the integer; -1 where the records are done, and -2 where the call
 *         failed.
 */
static
int64_t
d_internal_tests_neo4j_read(
    struct dj_neo4j_cursor* _cursor
)
{
    const struct dj_neo4j_value* record = NULL;

    if (d_neo4j_cursor_next(_cursor,
                            &record) != 0)
    {
        return -2;
    }

    return (record) ? record[0].as.integer
                    : -1;
}

/*
d_tests_neo4j_cursor_batches
  records as the server gives them
  Tests the following:
  - the columns' names, before any record
  - a batch is asked for only once the one before is read, the first with the
    statement
  - the end is found by reading past the last, and stays
  - all at once, where the fetch size is 0
*/
bool
d_tests_neo4j_cursor_batches(void)
{
    static const struct dj_neo4j_setting all[] =
    {
        { D_NEO4J_SETTING_FETCH_SIZE, 0ul, NULL }
    };
    struct dj_tests_neo4j_server server;  // filled before it is read
    struct dj_neo4j*        db     =
        d_tests_neo4j_open(&server,
                           508u,
                           dj_internal_tests_neo4j_fetch,
                           1u);
    struct dj_neo4j_cursor* cursor = NULL;

    D_TEST_REQUIRE(db != NULL);
    d_tests_neo4j_say(&server,
                      "SUCCESS {fields: ['a', 'b c'], t_first: 1}\n"
                      "RECORD [1, 0]\n"
                      "RECORD [2, 0]\n"
                      "SUCCESS {has_more: true}\n"
                      "RECORD [3, 0]\n"
                      "SUCCESS {type: 'r'}");
    D_TEST_REQUIRE(d_neo4j_query_cursor(db,
                                        &cursor,
                                        "X",
                                        NULL,
                                        0u) == 0);
    D_TEST_EXPECT(d_neo4j_cursor_column_count(cursor) == 2u);
    D_TEST_EXPECT(strcmp(d_neo4j_cursor_column_name(cursor,
                                                    1u),
                         "b c") == 0);
    D_TEST_EXPECT(d_neo4j_cursor_column_name(cursor,
                                             2u) == NULL);
    D_TEST_EXPECT(d_tests_neo4j_hears(&server,
                                      "RUN 'X' {} {}\nPULL {n: 2}"));
    D_TEST_EXPECT(d_internal_tests_neo4j_read(cursor) == 1);
    D_TEST_EXPECT(d_internal_tests_neo4j_read(cursor) == 2);
    D_TEST_EXPECT(!d_neo4j_cursor_is_done(cursor));
    D_TEST_EXPECT(d_tests_neo4j_heard(&server)[0] == '\0');
    D_TEST_EXPECT(d_internal_tests_neo4j_read(cursor) == 3);
    D_TEST_EXPECT(d_tests_neo4j_hears(&server,
                                      "PULL {n: 2}"));
    D_TEST_EXPECT(d_internal_tests_neo4j_read(cursor) == -1);
    D_TEST_EXPECT(d_neo4j_cursor_is_done(cursor));
    D_TEST_EXPECT(d_internal_tests_neo4j_read(cursor) == -1);
    D_TEST_EXPECT(d_neo4j_cursor_next(cursor,
                                      NULL) == D_DB_INVALID_ARGUMENT);
    D_TEST_EXPECT(d_neo4j_cursor_close(cursor) == 0);
    D_TEST_EXPECT(d_tests_neo4j_done(db,
                                     &server));

    db = d_tests_neo4j_open(&server,
                            508u,
                            all,
                            1u);
    D_TEST_REQUIRE(db != NULL);
    d_tests_neo4j_say(&server,
                      "SUCCESS {fields: ['a']}\nSUCCESS {}");
    D_TEST_REQUIRE(d_neo4j_query_cursor(db,
                                        &cursor,
                                        "X",
                                        NULL,
                                        0u) == 0);
    D_TEST_EXPECT(d_tests_neo4j_hears(&server,
                                      "RUN 'X' {} {}\nPULL {n: -1}"));
    D_TEST_EXPECT(d_neo4j_cursor_close(cursor) == 0);
    D_TEST_EXPECT(d_neo4j_query_cursor(db,
                                       NULL,
                                       "X",
                                       NULL,
                                       0u) ==
                  D_DB_INVALID_ARGUMENT);
    cursor = (struct dj_neo4j_cursor*)&server;
    D_TEST_EXPECT(d_neo4j_query_cursor(db,
                                       &cursor,
                                       "X",
                                       NULL,
                                       1u) ==
                  D_DB_INVALID_ARGUMENT);
    D_TEST_EXPECT(d_neo4j_query_cursor(db,
                                       &cursor,
                                       NULL,
                                       NULL,
                                       0u) ==
                  D_DB_INVALID_ARGUMENT);
    D_TEST_EXPECT(cursor == NULL);

    return d_tests_neo4j_done(db,
                              &server);
}

/*
d_tests_neo4j_cursor_early
  a cursor closed before its records are read
  Tests the following:
  - those on their way are passed over, and those not asked for let go
  - closing says whether the statement went well: a failure among the records
    let go
*/
bool
d_tests_neo4j_cursor_early(void)
{
    struct dj_tests_neo4j_server server;  // filled before it is read
    struct dj_neo4j* const  db     =
        d_tests_neo4j_open(&server,
                           508u,
                           dj_internal_tests_neo4j_fetch,
                           1u);
    struct dj_neo4j_cursor* cursor = NULL;

    D_TEST_REQUIRE(db != NULL);
    d_tests_neo4j_say(&server,
                      "SUCCESS {fields: ['a']}\n"
                      "RECORD [1]\n"
                      "RECORD [2]\n"
                      "SUCCESS {has_more: true}\n"
                      "SUCCESS {type: 'r'}");
    D_TEST_REQUIRE(d_neo4j_query_cursor(db,
                                        &cursor,
                                        "X",
                                        NULL,
                                        0u) == 0);
    D_TEST_EXPECT(d_neo4j_cursor_close(cursor) == 0);
    D_TEST_EXPECT(d_tests_neo4j_hears(&server,
                                      "RUN 'X' {} {}\nPULL {n: 2}\n"
                                      "DISCARD {n: -1}"));
    d_tests_neo4j_say(&server,
                      "SUCCESS {fields: ['a']}\n"
                      "RECORD [1]\n"
                      "RECORD [2]\n"
                      "SUCCESS {has_more: true}\n"
                      "FAILURE {neo4j_code: "
                      "'Neo.ClientError.Statement.ArithmeticError', message: "
                      "'late'}\n"
                      "SUCCESS {}");
    D_TEST_REQUIRE(d_neo4j_query_cursor(db,
                                        &cursor,
                                        "X",
                                        NULL,
                                        0u) == 0);
    D_TEST_EXPECT(d_internal_tests_neo4j_read(cursor) == 1);
    D_TEST_EXPECT(d_neo4j_cursor_close(cursor) ==
                  D_NEO4J_ERROR_STATEMENT_ARITHMETIC_ERROR);
    D_TEST_EXPECT(strcmp(d_neo4j_error_message(db),
                         "late") == 0);
    D_TEST_EXPECT(d_tests_neo4j_hears(&server,
                                      "RUN 'X' {} {}\nPULL {n: 2}\n"
                                      "DISCARD {n: -1}\nRESET"));

    return d_tests_neo4j_done(db,
                              &server);
}

/*
d_tests_neo4j_cursor_failure
  a statement that fails between its records
  Tests the following:
  - the records before are read, and then the failure, once and again
  - the server takes the next statement, whose own failure does not take the
    cursor's place
*/
bool
d_tests_neo4j_cursor_failure(void)
{
    struct dj_tests_neo4j_server server;  // filled before it is read
    struct dj_neo4j* const       db =
        d_tests_neo4j_open(&server,
                           508u,
                           dj_internal_tests_neo4j_fetch,
                           1u);
    struct dj_neo4j_cursor*      cursor = NULL;
    const struct dj_neo4j_value* record = NULL;

    D_TEST_REQUIRE(db != NULL);
    d_tests_neo4j_say(&server,
                      "SUCCESS {fields: ['a']}\n"
                      "RECORD [1]\n"
                      "FAILURE {neo4j_code: "
                      "'Neo.ClientError.Statement.ArithmeticError', message: "
                      "'first'}\n"
                      "SUCCESS {}");
    D_TEST_REQUIRE(d_neo4j_query_cursor(db,
                                        &cursor,
                                        "X",
                                        NULL,
                                        0u) == 0);
    D_TEST_EXPECT(d_internal_tests_neo4j_read(cursor) == 1);
    D_TEST_EXPECT(d_neo4j_cursor_next(cursor,
                                      &record) ==
                  D_NEO4J_ERROR_STATEMENT_ARITHMETIC_ERROR);
    D_TEST_EXPECT(record == NULL);
    D_TEST_EXPECT(d_neo4j_cursor_is_done(cursor));
    D_TEST_EXPECT(d_tests_neo4j_hears(&server,
                                      "RUN 'X' {} {}\nPULL {n: 2}\nRESET"));
    d_tests_neo4j_say(&server,
                      "FAILURE {neo4j_code: "
                      "'Neo.ClientError.Statement.SyntaxError', message: "
                      "'second'}\nIGNORED\nSUCCESS {}");
    D_TEST_EXPECT(d_neo4j_exec(db,
                               "Y") ==
                  D_NEO4J_ERROR_STATEMENT_SYNTAX_ERROR);
    D_TEST_EXPECT(strcmp(d_neo4j_error_message(db),
                         "second") == 0);
    D_TEST_EXPECT(d_neo4j_cursor_next(cursor,
                                      &record) ==
                  D_NEO4J_ERROR_STATEMENT_ARITHMETIC_ERROR);
    D_TEST_EXPECT(strcmp(d_neo4j_error_message(db),
                         "first") == 0);
    D_TEST_EXPECT(d_neo4j_cursor_close(cursor) ==
                  D_NEO4J_ERROR_STATEMENT_ARITHMETIC_ERROR);
    D_TEST_EXPECT(d_tests_neo4j_hears(&server,
                                      "RUN 'Y' {} {}\nPULL {n: 2}\nRESET"));

    return d_tests_neo4j_done(db,
                              &server);
}

/*
d_tests_neo4j_cursor_ahead
  cursors outside a transaction, where the server runs one statement at a time
  Tests the following:
  - a statement run while one is open has the rest of its records read first,
    and the cursor finds them
  - a failure met there is the cursor's, after the records before it, and not
    the statement's
  - a second cursor does the same to the first
*/
bool
d_tests_neo4j_cursor_ahead(void)
{
    struct dj_tests_neo4j_server server;  // filled before it is read
    struct dj_neo4j* const       db =
        d_tests_neo4j_open(&server,
                           508u,
                           dj_internal_tests_neo4j_fetch,
                           1u);
    struct dj_neo4j_cursor*      first  = NULL;
    struct dj_neo4j_cursor*      second = NULL;
    const struct dj_neo4j_value* record = NULL;

    D_TEST_REQUIRE(db != NULL);
    d_tests_neo4j_say(&server,
                      "SUCCESS {fields: ['a']}\n"
                      "RECORD [1]\n"
                      "RECORD [2]\n"
                      "SUCCESS {has_more: true}\n"
                      "RECORD [3]\n"
                      "SUCCESS {}\n"
                      "SUCCESS {fields: ['b']}\n"
                      "RECORD [10]\n"
                      "RECORD [11]\n"
                      "SUCCESS {has_more: true}");
    D_TEST_REQUIRE(d_neo4j_query_cursor(db,
                                        &first,
                                        "X",
                                        NULL,
                                        0u) == 0);
    D_TEST_EXPECT(d_internal_tests_neo4j_read(first) == 1);
    D_TEST_REQUIRE(d_neo4j_query_cursor(db,
                                        &second,
                                        "Y",
                                        NULL,
                                        0u) == 0);
    D_TEST_EXPECT(d_tests_neo4j_hears(&server,
                                      "RUN 'X' {} {}\nPULL {n: 2}\n"
                                      "PULL {n: -1}\n"
                                      "RUN 'Y' {} {}\nPULL {n: 2}"));
    D_TEST_EXPECT(d_internal_tests_neo4j_read(second) == 10);
    D_TEST_EXPECT(d_internal_tests_neo4j_read(first) == 2);
    D_TEST_EXPECT(d_internal_tests_neo4j_read(first) == 3);
    D_TEST_EXPECT(d_internal_tests_neo4j_read(first) == -1);
    D_TEST_EXPECT(d_neo4j_cursor_close(first) == 0);

    // the rest of the second fails, which the statement after it does not
    d_tests_neo4j_say(&server,
                      "RECORD [12]\n"
                      "FAILURE {neo4j_code: "
                      "'Neo.ClientError.Statement.ArithmeticError', message: "
                      "'its own'}\n"
                      "SUCCESS {}\n"
                      "SUCCESS {fields: []}\n"
                      "SUCCESS {}");
    D_TEST_EXPECT(d_neo4j_exec(db,
                               "Z") == 0);
    D_TEST_EXPECT(d_tests_neo4j_hears(&server,
                                      "PULL {n: -1}\nRESET\n"
                                      "RUN 'Z' {} {}\nPULL {n: 2}"));
    D_TEST_EXPECT(d_internal_tests_neo4j_read(second) == 11);
    D_TEST_EXPECT(d_internal_tests_neo4j_read(second) == 12);
    D_TEST_EXPECT(d_neo4j_cursor_next(second,
                                      &record) ==
                  D_NEO4J_ERROR_STATEMENT_ARITHMETIC_ERROR);
    D_TEST_EXPECT(strcmp(d_neo4j_error_message(db),
                         "its own") == 0);
    D_TEST_EXPECT(d_neo4j_cursor_close(second) ==
                  D_NEO4J_ERROR_STATEMENT_ARITHMETIC_ERROR);

    return d_tests_neo4j_done(db,
                              &server);
}

/*
d_tests_neo4j_cursor_transaction
  cursors in a transaction, each of which goes on reading from the server
  Tests the following:
  - each is asked for by its number; a batch on its way is kept for its cursor
    before anything else is sent, as often as one is
  - one closed early lets go its own records alone
*/
bool
d_tests_neo4j_cursor_transaction(void)
{
    struct dj_tests_neo4j_server server;  // filled before it is read
    struct dj_neo4j* const  db     =
        d_tests_neo4j_open(&server,
                           508u,
                           dj_internal_tests_neo4j_fetch,
                           1u);
    struct dj_neo4j_cursor* first  = NULL;
    struct dj_neo4j_cursor* second = NULL;

    D_TEST_REQUIRE(db != NULL);
    d_tests_neo4j_say(&server,
                      "SUCCESS {}\n"
                      "SUCCESS {fields: ['a'], qid: 0}\n"
                      "RECORD [1]\n"
                      "RECORD [2]\n"
                      "SUCCESS {has_more: true}\n"
                      "SUCCESS {fields: ['b'], qid: 1}\n"
                      "RECORD [10]\n"
                      "RECORD [11]\n"
                      "SUCCESS {has_more: true}\n"
                      "RECORD [3]\n"
                      "RECORD [4]\n"
                      "SUCCESS {has_more: true}\n"
                      "RECORD [12]\n"
                      "SUCCESS {}\n"
                      "SUCCESS {}\n"
                      "SUCCESS {bookmark: 'b:1'}");
    D_TEST_REQUIRE(d_neo4j_begin(db) == 0);
    D_TEST_REQUIRE(d_neo4j_query_cursor(db,
                                        &first,
                                        "X",
                                        NULL,
                                        0u) == 0);
    D_TEST_EXPECT(d_internal_tests_neo4j_read(first) == 1);
    D_TEST_REQUIRE(d_neo4j_query_cursor(db,
                                        &second,
                                        "Y",
                                        NULL,
                                        0u) == 0);
    D_TEST_EXPECT(d_tests_neo4j_hears(&server,
                                      "BEGIN {}\nRUN 'X' {} {}\nPULL {n: 2}\n"
                                      "RUN 'Y' {} {}\nPULL {n: 2}"));
    D_TEST_EXPECT(d_internal_tests_neo4j_read(first) == 2);
    // the second's batch is kept, and the first's next asked for
    D_TEST_EXPECT(d_internal_tests_neo4j_read(first) == 3);
    D_TEST_EXPECT(d_tests_neo4j_hears(&server,
                                      "PULL {n: 2, qid: 0}"));
    D_TEST_EXPECT(d_internal_tests_neo4j_read(second) == 10);
    D_TEST_EXPECT(d_internal_tests_neo4j_read(second) == 11);
    D_TEST_EXPECT(d_internal_tests_neo4j_read(second) == 12);
    D_TEST_EXPECT(d_tests_neo4j_hears(&server,
                                      "PULL {n: 2, qid: 1}"));
    D_TEST_EXPECT(d_internal_tests_neo4j_read(first) == 4);
    D_TEST_EXPECT(d_neo4j_cursor_close(first) == 0);
    D_TEST_EXPECT(d_tests_neo4j_hears(&server,
                                      "DISCARD {n: -1, qid: 0}"));
    D_TEST_EXPECT(d_internal_tests_neo4j_read(second) == -1);
    D_TEST_EXPECT(d_neo4j_cursor_close(second) == 0);
    D_TEST_EXPECT(d_neo4j_commit(db) == 0);
    D_TEST_EXPECT(d_tests_neo4j_hears(&server,
                                      "COMMIT"));

    return d_tests_neo4j_done(db,
                              &server);
}

/*
d_tests_neo4j_cursor_ended
  cursors whose transaction ends before their records are read
  Tests the following:
  - a commit has the server let go what is not read, each cursor's by its
    number, and records read ahead are still there; then the cursor says that
    its transaction is over
  - a rollback resets the server, whatever is on its way
  - a transaction that fails ends them too
  - closing such a cursor is no failure
*/
bool
d_tests_neo4j_cursor_ended(void)
{
    struct dj_tests_neo4j_server server;  // filled before it is read
    struct dj_neo4j* const       db =
        d_tests_neo4j_open(&server,
                           508u,
                           dj_internal_tests_neo4j_fetch,
                           1u);
    struct dj_neo4j_cursor*      cursor = NULL;
    struct dj_neo4j_cursor*      second = NULL;
    const struct dj_neo4j_value* record = NULL;
    static const char            open[] =
        "SUCCESS {}\n"
        "SUCCESS {fields: ['a'], qid: 0}\n"
        "RECORD [1]\n"
        "RECORD [2]\n"
        "SUCCESS {has_more: true}";
    static const char            sent[] =
        "BEGIN {}\nRUN 'X' {} {}\nPULL {n: 2}";

    D_TEST_REQUIRE(db != NULL);
    d_tests_neo4j_say(&server,
                      open);
    d_tests_neo4j_say(&server,
                      "SUCCESS {fields: ['b'], qid: 1}\n"
                      "RECORD [3]\n"
                      "RECORD [4]\n"
                      "SUCCESS {has_more: true}\n"
                      "SUCCESS {}\n"
                      "SUCCESS {}\n"
                      "SUCCESS {bookmark: 'b:1'}");
    D_TEST_REQUIRE(d_neo4j_begin(db) == 0);
    D_TEST_REQUIRE(d_neo4j_query_cursor(db,
                                        &cursor,
                                        "X",
                                        NULL,
                                        0u) == 0);
    D_TEST_REQUIRE(d_neo4j_query_cursor(db,
                                        &second,
                                        "Y",
                                        NULL,
                                        0u) == 0);
    D_TEST_EXPECT(d_neo4j_commit(db) == 0);
    D_TEST_EXPECT(strcmp(d_neo4j_bookmark(db),
                         "b:1") == 0);
    D_TEST_EXPECT(d_neo4j_set_bookmarks(db,
                                        NULL,
                                        0u) == 0);
    D_TEST_EXPECT(d_tests_neo4j_hears(&server,
                                      sent));
    D_TEST_EXPECT(d_tests_neo4j_hears(&server,
                                      "RUN 'Y' {} {}\nPULL {n: 2}\n"
                                      "DISCARD {n: -1, qid: 1}\n"
                                      "DISCARD {n: -1, qid: 0}\nCOMMIT"));
    D_TEST_EXPECT(d_internal_tests_neo4j_read(cursor) == 1);
    D_TEST_EXPECT(d_internal_tests_neo4j_read(cursor) == 2);
    D_TEST_EXPECT(d_neo4j_cursor_next(cursor,
                                      &record) ==
                  D_NEO4J_ERROR_TRANSACTION_NOT_FOUND);
    D_TEST_EXPECT(d_neo4j_cursor_close(cursor) == 0);
    D_TEST_EXPECT(d_internal_tests_neo4j_read(second) == 3);
    D_TEST_EXPECT(d_neo4j_cursor_close(second) == 0);

    d_tests_neo4j_say(&server,
                      open);
    d_tests_neo4j_say(&server,
                      "SUCCESS {}");
    D_TEST_REQUIRE(d_neo4j_begin(db) == 0);
    D_TEST_REQUIRE(d_neo4j_query_cursor(db,
                                        &cursor,
                                        "X",
                                        NULL,
                                        0u) == 0);
    D_TEST_EXPECT(d_neo4j_rollback(db) == 0);
    D_TEST_EXPECT(d_tests_neo4j_hears(&server,
                                      sent));
    D_TEST_EXPECT(d_tests_neo4j_hears(&server,
                                      "RESET"));
    D_TEST_EXPECT(d_neo4j_cursor_next(cursor,
                                      &record) ==
                  D_NEO4J_ERROR_TRANSACTION_NOT_FOUND);
    D_TEST_EXPECT(d_neo4j_cursor_close(cursor) == 0);

    d_tests_neo4j_say(&server,
                      open);
    d_tests_neo4j_say(&server,
                      "FAILURE {neo4j_code: "
                      "'Neo.ClientError.Statement.SyntaxError', message: 'a'}\n"
                      "IGNORED\nSUCCESS {}");
    D_TEST_REQUIRE(d_neo4j_begin(db) == 0);
    D_TEST_REQUIRE(d_neo4j_query_cursor(db,
                                        &cursor,
                                        "X",
                                        NULL,
                                        0u) == 0);
    D_TEST_EXPECT(d_neo4j_exec(db,
                               "Y") ==
                  D_NEO4J_ERROR_STATEMENT_SYNTAX_ERROR);
    D_TEST_EXPECT(d_neo4j_in_failed_transaction(db));
    D_TEST_EXPECT(d_tests_neo4j_hears(&server,
                                      sent));
    D_TEST_EXPECT(d_tests_neo4j_hears(&server,
                                      "RUN 'Y' {} {}\nPULL {n: 2}\nRESET"));
    D_TEST_EXPECT(d_internal_tests_neo4j_read(cursor) == 1);
    D_TEST_EXPECT(d_internal_tests_neo4j_read(cursor) == 2);
    D_TEST_EXPECT(d_neo4j_cursor_next(cursor,
                                      &record) ==
                  D_NEO4J_ERROR_TRANSACTION_MARKED_AS_FAILED);
    D_TEST_EXPECT(d_neo4j_cursor_close(cursor) == 0);
    D_TEST_EXPECT(d_neo4j_rollback(db) == 0);

    return d_tests_neo4j_done(db,
                              &server);
}

/*
d_tests_neo4j_cursor_outlives
  cursors whose connection or handle goes first
  Tests the following:
  - records read ahead are read once the connection is lost, and then why there
    are no more; closing gives that failure
  - a failure met as the rest is read ahead is the cursor's; the call that read
    it finds the connection closed, where the server did not recover
  - a cursor whose handle is closed is done, and is still closed by the program;
    what was read ahead is still read, but for what is too deep
*/
bool
d_tests_neo4j_cursor_outlives(void)
{
    struct dj_tests_neo4j_server server;  // filled before it is read
    struct dj_neo4j*             db =
        d_tests_neo4j_open(&server,
                           508u,
                           dj_internal_tests_neo4j_fetch,
                           1u);
    struct dj_neo4j_cursor*      cursor = NULL;
    const struct dj_neo4j_value* record = NULL;
    const int                    lost   = D_NEO4J_LAYER_NET +
                                          (int)D_NET_ERROR_CLOSED;

    D_TEST_REQUIRE(db != NULL);
    d_tests_neo4j_say(&server,
                      "SUCCESS {fields: ['a']}\n"
                      "RECORD [1]\n"
                      "RECORD [2]\n"
                      "SUCCESS {has_more: true}\n"
                      "RECORD [3]");
    D_TEST_REQUIRE(d_neo4j_query_cursor(db,
                                        &cursor,
                                        "X",
                                        NULL,
                                        0u) == 0);
    D_TEST_EXPECT(d_neo4j_exec(db,
                               "Y") == lost);
    D_TEST_EXPECT(d_tests_neo4j_hears(&server,
                                      "RUN 'X' {} {}\nPULL {n: 2}\n"
                                      "PULL {n: -1}"));
    D_TEST_EXPECT(d_internal_tests_neo4j_read(cursor) == 1);
    D_TEST_EXPECT(d_internal_tests_neo4j_read(cursor) == 2);
    D_TEST_EXPECT(d_internal_tests_neo4j_read(cursor) == 3);
    D_TEST_EXPECT(d_neo4j_cursor_next(cursor,
                                      &record) == lost);
    D_TEST_EXPECT(d_neo4j_cursor_close(cursor) == lost);
    D_TEST_EXPECT(d_tests_neo4j_done(db,
                                     &server));

    // the server hangs up on the RESET after the cursor's failure
    db = d_tests_neo4j_open(&server,
                            508u,
                            dj_internal_tests_neo4j_fetch,
                            1u);
    D_TEST_REQUIRE(db != NULL);
    d_tests_neo4j_say(&server,
                      "SUCCESS {fields: ['a']}\n"
                      "RECORD [1]\n"
                      "SUCCESS {has_more: true}\n"
                      "FAILURE {neo4j_code: "
                      "'Neo.ClientError.Statement.ArithmeticError', message: "
                      "'its own'}");
    D_TEST_REQUIRE(d_neo4j_query_cursor(db,
                                        &cursor,
                                        "X",
                                        NULL,
                                        0u) == 0);
    D_TEST_EXPECT(d_neo4j_exec(db,
                               "Y") == D_NEO4J_LAYER_CLOSED);
    D_TEST_EXPECT(d_tests_neo4j_hears(&server,
                                      "RUN 'X' {} {}\nPULL {n: 2}\n"
                                      "PULL {n: -1}\nRESET"));
    D_TEST_EXPECT(d_internal_tests_neo4j_read(cursor) == 1);
    D_TEST_EXPECT(d_neo4j_cursor_next(cursor,
                                      &record) ==
                  D_NEO4J_ERROR_STATEMENT_ARITHMETIC_ERROR);
    D_TEST_EXPECT(d_neo4j_cursor_close(cursor) ==
                  D_NEO4J_ERROR_STATEMENT_ARITHMETIC_ERROR);
    D_TEST_EXPECT(d_tests_neo4j_done(db,
                                     &server));

    // all of it is read ahead, and then the handle goes
    struct dj_tests_neo4j_bytes said = { NULL, 0u, 0u };

    db = d_tests_neo4j_open(&server,
                            508u,
                            dj_internal_tests_neo4j_fetch,
                            1u);
    D_TEST_REQUIRE(db != NULL);
    (void)d_tests_neo4j_add(&said,
                            "SUCCESS {fields: ['a']}\nRECORD [1]\nRECORD [",
                            1u);
    (void)d_tests_neo4j_add(&said,
                            "[",
                            (size_t)D_CFG_NEO4J_DEPTH_MAX + 1u);
    (void)d_tests_neo4j_add(&said,
                            "]",
                            (size_t)D_CFG_NEO4J_DEPTH_MAX + 1u);
    d_tests_neo4j_say(&server,
                      d_tests_neo4j_add(&said,
                                        "]\nSUCCESS {has_more: true}\n"
                                        "RECORD [3]\nSUCCESS {}\n"
                                        "SUCCESS {fields: []}\nSUCCESS {}",
                                        1u));
    d_tests_neo4j_bytes_free(&said);
    D_TEST_REQUIRE(d_neo4j_query_cursor(db,
                                        &cursor,
                                        "X",
                                        NULL,
                                        0u) == 0);
    D_TEST_EXPECT(d_neo4j_exec(db,
                               "Y") == 0);
    (void)d_neo4j_close(db);
    d_tests_neo4j_server_free(&server);
    D_TEST_EXPECT(!d_neo4j_cursor_is_done(cursor));
    D_TEST_EXPECT(d_internal_tests_neo4j_read(cursor) == 1);
    D_TEST_EXPECT(d_neo4j_cursor_next(cursor,
                                      &record) ==
                  D_NEO4J_LAYER_TOO_DEEP);
    D_TEST_EXPECT(d_internal_tests_neo4j_read(cursor) == 3);
    D_TEST_EXPECT(d_internal_tests_neo4j_read(cursor) == -1);
    D_TEST_EXPECT(d_neo4j_cursor_close(cursor) == 0);

    db = d_tests_neo4j_open(&server,
                            508u,
                            dj_internal_tests_neo4j_fetch,
                            1u);
    D_TEST_REQUIRE(db != NULL);
    d_tests_neo4j_say(&server,
                      "SUCCESS {fields: ['a']}\n"
                      "RECORD [1]\n"
                      "RECORD [2]\n"
                      "SUCCESS {has_more: true}");
    D_TEST_REQUIRE(d_neo4j_query_cursor(db,
                                        &cursor,
                                        "X",
                                        NULL,
                                        0u) == 0);
    D_TEST_EXPECT(d_internal_tests_neo4j_read(cursor) == 1);
    D_TEST_EXPECT(d_tests_neo4j_hears(&server,
                                      "RUN 'X' {} {}\nPULL {n: 2}"));
    (void)d_neo4j_close(db);
    D_TEST_EXPECT(d_tests_neo4j_hears(&server,
                                      "GOODBYE"));
    D_TEST_EXPECT(d_neo4j_cursor_is_done(cursor));
    D_TEST_EXPECT(d_neo4j_cursor_column_count(cursor) == 1u);
    D_TEST_EXPECT(d_neo4j_cursor_next(cursor,
                                      &record) == D_NEO4J_LAYER_CLOSED);
    D_TEST_EXPECT(d_neo4j_cursor_close(cursor) == 0);
    d_tests_neo4j_server_free(&server);

    return true;
}

/*
d_tests_neo4j_cursor_broken
  records read ahead of which one is no record
  Tests the following:
  - those before it are read; there the cursor ends, with the protocol's
    failure, once and again, whatever came after; so does one whose handle has
    closed, and one its transaction's end has cut short
  - a page that meets it is no page
*/
bool
d_tests_neo4j_cursor_broken(void)
{
    for (int kind = 0; kind < 3; ++kind)
    {
        struct dj_tests_neo4j_server server;  // filled before it is read
        struct dj_neo4j*             db =
            d_tests_neo4j_open(&server,
                               508u,
                               dj_internal_tests_neo4j_fetch,
                               1u);
        struct dj_neo4j_cursor*      cursor = NULL;
        const struct dj_neo4j_value* record = NULL;
        struct dj_db_rows            rows   = { 0u, 0u, NULL, NULL };

        D_TEST_REQUIRE(db != NULL);
        d_tests_neo4j_say(&server,
                          "SUCCESS {fields: ['a']}\n"
                          "RECORD [1]\n"
                          "RECORD [2, 3]\n"
                          "SUCCESS {has_more: true}\n"
                          "RECORD [4]\n"
                          "SUCCESS {}\n"
                          "SUCCESS {fields: []}\n"
                          "SUCCESS {}");
        D_TEST_REQUIRE(d_neo4j_query_cursor(db,
                                            &cursor,
                                            "X",
                                            NULL,
                                            0u) == 0);
        D_TEST_EXPECT(d_neo4j_exec(db,
                                   "Y") == 0);

        // the handle goes first, once
        if (kind == 1)
        {
            (void)d_neo4j_close(db);
            db = NULL;
        }

        if (kind == 2)
        {
            D_TEST_EXPECT(d_neo4j_cursor_fetch(cursor,
                                               3u,
                                               &rows) ==
                          D_NEO4J_LAYER_PROTOCOL);
            D_TEST_EXPECT(rows.row_count == 0u);
        }
        else
        {
            D_TEST_EXPECT(d_internal_tests_neo4j_read(cursor) == 1);
            D_TEST_EXPECT(d_neo4j_cursor_next(cursor,
                                              &record) ==
                          D_NEO4J_LAYER_PROTOCOL);
        }

        D_TEST_EXPECT(d_neo4j_cursor_is_done(cursor));
        D_TEST_EXPECT(d_neo4j_cursor_next(cursor,
                                          &record) ==
                      D_NEO4J_LAYER_PROTOCOL);
        D_TEST_EXPECT(record == NULL);
        D_TEST_EXPECT(d_neo4j_cursor_close(cursor) == D_NEO4J_LAYER_PROTOCOL);
        D_TEST_EXPECT(!d_neo4j_is_open(db));
        (void)d_neo4j_close(db);
        d_tests_neo4j_server_free(&server);
    }

    // cut short by the commit; what was read ahead holds the broken one
    struct dj_tests_neo4j_server server;  // filled before it is read
    struct dj_neo4j* const       db =
        d_tests_neo4j_open(&server,
                           508u,
                           dj_internal_tests_neo4j_fetch,
                           1u);
    struct dj_neo4j_cursor*      cursor = NULL;
    const struct dj_neo4j_value* record = NULL;

    D_TEST_REQUIRE(db != NULL);
    d_tests_neo4j_say(&server,
                      "SUCCESS {}\n"
                      "SUCCESS {fields: ['a'], qid: 0}\n"
                      "RECORD [1]\n"
                      "RECORD [2, 3]\n"
                      "SUCCESS {has_more: true}\n"
                      "SUCCESS {}\n"
                      "SUCCESS {}");
    D_TEST_REQUIRE(d_neo4j_begin(db) == 0);
    D_TEST_REQUIRE(d_neo4j_query_cursor(db,
                                        &cursor,
                                        "X",
                                        NULL,
                                        0u) == 0);
    D_TEST_EXPECT(d_neo4j_commit(db) == 0);
    D_TEST_EXPECT(d_internal_tests_neo4j_read(cursor) == 1);
    D_TEST_EXPECT(d_neo4j_cursor_next(cursor,
                                      &record) == D_NEO4J_LAYER_PROTOCOL);
    D_TEST_EXPECT(!d_neo4j_is_open(db));
    D_TEST_EXPECT(d_neo4j_cursor_close(cursor) == D_NEO4J_LAYER_PROTOCOL);
    (void)d_neo4j_close(db);
    d_tests_neo4j_server_free(&server);

    return true;
}

/*
d_tests_neo4j_cursor_pages
  records a page at a time
  Tests the following:
  - as many rows as asked for, over batches of another size; fewer at the end;
    none past it
  - each page has the columns, typed by its own values
  - a page of 0, and NULL, are refused
*/
bool
d_tests_neo4j_cursor_pages(void)
{
    struct dj_tests_neo4j_server server;  // filled before it is read
    struct dj_neo4j* const  db     =
        d_tests_neo4j_open(&server,
                           508u,
                           dj_internal_tests_neo4j_fetch,
                           1u);
    struct dj_neo4j_cursor* cursor = NULL;
    struct dj_db_rows       rows   = { 0u, 0u, NULL, NULL };

    D_TEST_REQUIRE(db != NULL);
    d_tests_neo4j_say(&server,
                      "SUCCESS {fields: ['a']}\n"
                      "RECORD [1]\n"
                      "RECORD [2]\n"
                      "SUCCESS {has_more: true}\n"
                      "RECORD [3]\n"
                      "RECORD ['x']\n"
                      "SUCCESS {has_more: true}\n"
                      "RECORD ['y']\n"
                      "SUCCESS {}");
    D_TEST_REQUIRE(d_neo4j_query_cursor(db,
                                        &cursor,
                                        "X",
                                        NULL,
                                        0u) == 0);
    D_TEST_EXPECT(d_neo4j_cursor_fetch(cursor,
                                       0u,
                                       &rows) ==
                  D_DB_INVALID_ARGUMENT);
    D_TEST_EXPECT(d_neo4j_cursor_fetch(cursor,
                                       1u,
                                       NULL) ==
                  D_DB_INVALID_ARGUMENT);
    D_TEST_REQUIRE(d_neo4j_cursor_fetch(cursor,
                                        3u,
                                        &rows) == 0);
    D_TEST_EXPECT( (rows.row_count == 3u)                           &&
                   (rows.columns[0].type == D_DB_TYPE_BIG_INTEGER)  &&
                   (rows.values[2].as.integer == 3) );
    d_db_rows_free(&rows);
    D_TEST_REQUIRE(d_neo4j_cursor_fetch(cursor,
                                        3u,
                                        &rows) == 0);
    D_TEST_EXPECT( (rows.row_count == 2u)                      &&
                   (rows.columns[0].type == D_DB_TYPE_STRING)  &&
                   (strcmp(rows.values[1].as.text,
                           "y") == 0) );
    d_db_rows_free(&rows);
    D_TEST_EXPECT(d_neo4j_error_code(db) == 0);
    D_TEST_EXPECT(d_neo4j_cursor_is_done(cursor));
    D_TEST_REQUIRE(d_neo4j_cursor_fetch(cursor,
                                        3u,
                                        &rows) == 0);
    D_TEST_EXPECT( (rows.row_count == 0u) &&
                   (rows.column_count == 1u) );
    d_db_rows_free(&rows);
    D_TEST_EXPECT(d_neo4j_cursor_close(cursor) == 0);
    D_TEST_EXPECT(d_tests_neo4j_hears(&server,
                                      "RUN 'X' {} {}\nPULL {n: 2}\n"
                                      "PULL {n: 2}\nPULL {n: 2}"));

    return d_tests_neo4j_done(db,
                              &server);
}
