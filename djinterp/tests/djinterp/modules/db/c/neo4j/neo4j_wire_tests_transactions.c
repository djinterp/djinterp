/*******************************************************************************
* djinterp [db]                                  neo4j_wire_tests_transactions.c
*
* neo4j_transaction.h over a scripted server: beginning and ending, a
* transaction that fails, bookmarks, and work run again.
*
*
* requires:  C17
* path:      /tests/djinterp/modules/db/c/neo4j/neo4j_wire_tests_transactions.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.24
*                                                            revised: 2026.12.27
*******************************************************************************/
#include "./neo4j_wire_tests.h"  // the suite
// std
#include <string.h>  // strcmp, strstr
// djinterp
#include "../../../../../../inc/djinterp/modules/net/c/net_common.h"  // D_NET_ERROR_*


/*
d_tests_neo4j_transaction_ends
  a transaction begun, committed and rolled back
  Tests the following:
  - what is sent for each, and for its statements, which say nothing of the
    database or the bookmarks
  - whether one is open, at each step
  - one cannot be begun in another, nor ended where there is none; the database
    stays while one is open
*/
bool
d_tests_neo4j_transaction_ends(void)
{
    struct dj_tests_neo4j_server server;  // filled before it is read
    struct dj_neo4j* const       db = d_tests_neo4j_open(&server,
                                                         508u,
                                                         NULL,
                                                         0u);

    D_TEST_REQUIRE(db != NULL);
    D_TEST_EXPECT(!d_neo4j_in_transaction(db));
    D_TEST_EXPECT(d_neo4j_commit(db) == D_DB_UNSUPPORTED);
    D_TEST_EXPECT(d_neo4j_rollback(db) == D_DB_UNSUPPORTED);
    D_TEST_EXPECT(d_neo4j_use(db,
                              "movies") == 0);
    d_tests_neo4j_say(&server,
                      "SUCCESS {}\nSUCCESS {fields: []}\nSUCCESS {}\n"
                      "SUCCESS {}\n"
                      "SUCCESS {}\nSUCCESS {}");
    D_TEST_EXPECT(d_neo4j_begin(db) == 0);
    D_TEST_EXPECT( (d_neo4j_in_transaction(db)) &&
                   (!d_neo4j_in_failed_transaction(db)) );
    D_TEST_EXPECT(d_neo4j_begin(db) == D_DB_UNSUPPORTED);
    D_TEST_EXPECT(d_neo4j_use(db,
                              "other") == D_DB_UNSUPPORTED);
    D_TEST_EXPECT(strcmp(d_neo4j_database(db),
                         "movies") == 0);
    D_TEST_EXPECT(d_neo4j_exec(db,
                               "X") == 0);
    D_TEST_EXPECT(d_neo4j_commit(db) == 0);
    D_TEST_EXPECT(!d_neo4j_in_transaction(db));
    D_TEST_EXPECT(d_tests_neo4j_hears(&server,
                                      "BEGIN {db: 'movies'}\n"
                                      "RUN 'X' {} {}\nPULL {n: 1000}\n"
                                      "COMMIT"));
    D_TEST_EXPECT(d_neo4j_begin(db) == 0);
    D_TEST_EXPECT(d_neo4j_rollback(db) == 0);
    D_TEST_EXPECT(!d_neo4j_in_transaction(db));
    D_TEST_EXPECT(d_tests_neo4j_hears(&server,
                                      "BEGIN {db: 'movies'}\nROLLBACK"));

    return d_tests_neo4j_done(db,
                              &server);
}

/*
d_tests_neo4j_transaction_options
  how a transaction is begun
  Tests the following:
  - reading alone, a time limit and metadata, together and none of them
  - a connection for reading has transactions for reading, whatever their
    options say
  - a negative time, metadata not given or that cannot be sent, are refused, and
    nothing is sent
  - one the server refuses is not open, and the next is
*/
bool
d_tests_neo4j_transaction_options(void)
{
    static const struct dj_neo4j_setting read[] =
    {
        { D_NEO4J_SETTING_ACCESS, D_NEO4J_ACCESS_READ, NULL }
    };
    struct dj_neo4j_entry metadata[2] =
    {
        { "app",  d_neo4j_value_string("films") },
        { "step", d_neo4j_value_integer(2)      }
    };
    struct dj_neo4j_transaction_options options =
    {
        D_NEO4J_ACCESS_READ, 5000l, metadata, 2u, 0l
    };
    struct dj_tests_neo4j_server server;  // filled before it is read
    struct dj_neo4j*             db = d_tests_neo4j_open(&server,
                                                         508u,
                                                         NULL,
                                                         0u);

    D_TEST_REQUIRE(db != NULL);
    d_tests_neo4j_say(&server,
                      "SUCCESS {}\nSUCCESS {}");
    D_TEST_EXPECT(d_neo4j_begin_with(db,
                                     &options) == 0);
    D_TEST_EXPECT(d_neo4j_commit(db) == 0);
    D_TEST_EXPECT(d_tests_neo4j_hears(&server,
                                      "BEGIN {mode: 'r', tx_timeout: 5000, "
                                      "tx_metadata: {app: 'films', step: 2}}\n"
                                      "COMMIT"));
    options.timeout_ms = -1l;
    D_TEST_EXPECT(d_neo4j_begin_with(db,
                                     &options) == D_DB_INVALID_ARGUMENT);
    options.timeout_ms = 0l;
    options.metadata   = NULL;
    D_TEST_EXPECT(d_neo4j_begin_with(db,
                                     &options) == D_DB_INVALID_ARGUMENT);
    options.metadata       = metadata;
    metadata[1].value.type = D_NEO4J_TYPE_NODE;
    D_TEST_EXPECT(d_neo4j_begin_with(db,
                                     &options) == D_DB_INVALID_ARGUMENT);
    D_TEST_EXPECT(!d_neo4j_in_transaction(db));
    D_TEST_EXPECT(d_tests_neo4j_heard(&server)[0] == '\0');

    d_tests_neo4j_say(&server,
                      "FAILURE {neo4j_code: "
                      "'Neo.ClientError.Database.DatabaseNotFound', message: "
                      "'none'}\nSUCCESS {}\nSUCCESS {}\nSUCCESS {}");
    D_TEST_EXPECT(d_neo4j_begin(db) == D_NEO4J_ERROR_DATABASE_NOT_FOUND);
    D_TEST_EXPECT(!d_neo4j_in_transaction(db));
    D_TEST_EXPECT(d_neo4j_begin(db) == 0);
    D_TEST_EXPECT(d_neo4j_rollback(db) == 0);
    D_TEST_EXPECT(d_tests_neo4j_hears(&server,
                                      "BEGIN {}\nRESET\nBEGIN {}\nROLLBACK"));
    D_TEST_EXPECT(d_tests_neo4j_done(db,
                                     &server));

    db = d_tests_neo4j_open(&server,
                            508u,
                            read,
                            1u);
    D_TEST_REQUIRE(db != NULL);
    d_tests_neo4j_say(&server,
                      "SUCCESS {}\nSUCCESS {}");
    D_TEST_EXPECT(d_neo4j_begin(db) == 0);
    D_TEST_EXPECT(d_neo4j_rollback(db) == 0);
    D_TEST_EXPECT(d_tests_neo4j_hears(&server,
                                      "BEGIN {mode: 'r'}\nROLLBACK"));

    return d_tests_neo4j_done(db,
                              &server);
}

/*
d_tests_neo4j_transaction_failed
  a transaction one of whose statements failed
  Tests the following:
  - it is still open, and failed; what is run in it is not sent
  - a rollback sends nothing, since the server's is over, and the next statement
    runs; a commit says that it failed, and ends it
  - a PING in it is the server's to answer
  - it is over once the connection is lost
*/
bool
d_tests_neo4j_transaction_failed(void)
{
    static const char said[] =
        "SUCCESS {}\n"
        "FAILURE {neo4j_code: 'Neo.ClientError.Statement.SyntaxError', "
        "message: 'a'}\nIGNORED\nSUCCESS {}";
    static const char sent[] =
        "BEGIN {}\nRUN 'X' {} {}\nPULL {n: 1000}\nRESET";
    struct dj_tests_neo4j_server server;  // filled before it is read
    struct dj_neo4j* const       db = d_tests_neo4j_open(&server,
                                                         508u,
                                                         NULL,
                                                         0u);
    struct dj_neo4j_cursor*      cursor = NULL;

    D_TEST_REQUIRE(db != NULL);
    d_tests_neo4j_say(&server,
                      said);
    D_TEST_EXPECT(d_neo4j_begin(db) == 0);
    D_TEST_EXPECT(d_neo4j_exec(db,
                               "X") ==
                  D_NEO4J_ERROR_STATEMENT_SYNTAX_ERROR);
    D_TEST_EXPECT( (d_neo4j_in_transaction(db)) &&
                   (d_neo4j_in_failed_transaction(db)) );
    D_TEST_EXPECT(d_tests_neo4j_hears(&server,
                                      sent));
    D_TEST_EXPECT(d_neo4j_exec(db,
                               "Y") ==
                  D_NEO4J_ERROR_TRANSACTION_MARKED_AS_FAILED);
    D_TEST_EXPECT(d_neo4j_query_cursor(db,
                                       &cursor,
                                       "Y",
                                       NULL,
                                       0u) ==
                  D_NEO4J_ERROR_TRANSACTION_MARKED_AS_FAILED);
    D_TEST_EXPECT(d_tests_neo4j_heard(&server)[0] == '\0');
    d_tests_neo4j_say(&server,
                      "SUCCESS {}");
    D_TEST_EXPECT(d_neo4j_ping(db) == 0);
    D_TEST_EXPECT(d_tests_neo4j_hears(&server,
                                      "RESET"));
    D_TEST_EXPECT(d_neo4j_rollback(db) == 0);
    D_TEST_EXPECT(!d_neo4j_in_transaction(db));
    D_TEST_EXPECT(d_tests_neo4j_heard(&server)[0] == '\0');
    d_tests_neo4j_say(&server,
                      "SUCCESS {fields: []}\nSUCCESS {}");
    D_TEST_EXPECT(d_neo4j_exec(db,
                               "Z") == 0);
    D_TEST_EXPECT(d_tests_neo4j_hears(&server,
                                      "RUN 'Z' {} {}\nPULL {n: 1000}"));

    d_tests_neo4j_say(&server,
                      said);
    D_TEST_EXPECT(d_neo4j_begin(db) == 0);
    D_TEST_EXPECT(d_neo4j_exec(db,
                               "X") ==
                  D_NEO4J_ERROR_STATEMENT_SYNTAX_ERROR);
    D_TEST_EXPECT(d_neo4j_commit(db) ==
                  D_NEO4J_ERROR_TRANSACTION_MARKED_AS_FAILED);
    D_TEST_EXPECT(!d_neo4j_in_transaction(db));
    D_TEST_EXPECT(d_neo4j_commit(db) == D_DB_UNSUPPORTED);
    D_TEST_EXPECT(d_tests_neo4j_hears(&server,
                                      sent));

    // the server hangs up on the PING
    d_tests_neo4j_say(&server,
                      said);
    D_TEST_EXPECT(d_neo4j_begin(db) == 0);
    D_TEST_EXPECT(d_neo4j_exec(db,
                               "X") ==
                  D_NEO4J_ERROR_STATEMENT_SYNTAX_ERROR);
    D_TEST_EXPECT(d_neo4j_ping(db) ==
                  (D_NEO4J_LAYER_NET + (int)D_NET_ERROR_CLOSED));
    D_TEST_EXPECT( (!d_neo4j_in_transaction(db)) &&
                   (!d_neo4j_in_failed_transaction(db)) );
    D_TEST_EXPECT(d_tests_neo4j_hears(&server,
                                      sent));
    D_TEST_EXPECT(d_tests_neo4j_hears(&server,
                                      "RESET"));

    return d_tests_neo4j_done(db,
                              &server);
}

/*
d_tests_neo4j_transaction_refused
  a commit and a rollback the server refuses
  Tests the following:
  - each is over all the same, and the handle fit for the next
  - a commit that fails as the records left open are let go
  - a connection lost before the answer to a commit, or before it is sent
*/
bool
d_tests_neo4j_transaction_refused(void)
{
    struct dj_tests_neo4j_server server;  // filled before it is read
    struct dj_neo4j*             db = d_tests_neo4j_open(&server,
                                                         508u,
                                                         NULL,
                                                         0u);
    struct dj_neo4j_cursor*      cursor = NULL;

    D_TEST_REQUIRE(db != NULL);
    d_tests_neo4j_say(
        &server,
        "SUCCESS {}\n"
        "FAILURE {neo4j_code: "
        "'Neo.ClientError.Transaction.TransactionValidationFailed'"
        ", message: 'a'}\n"
        "SUCCESS {}");
    D_TEST_EXPECT(d_neo4j_begin(db) == 0);
    D_TEST_EXPECT(d_neo4j_commit(db) ==
                  D_NEO4J_ERROR_TRANSACTION_VALIDATION_FAILED);
    D_TEST_EXPECT(!d_neo4j_in_transaction(db));
    D_TEST_EXPECT(d_tests_neo4j_hears(&server,
                                      "BEGIN {}\nCOMMIT\nRESET"));
    d_tests_neo4j_say(
        &server,
        "SUCCESS {}\n"
        "FAILURE {neo4j_code: "
        "'Neo.DatabaseError.Transaction.TransactionRollbackFailed'"
        ", message: 'a'}\n"
        "SUCCESS {}");
    D_TEST_EXPECT(d_neo4j_begin(db) == 0);
    D_TEST_EXPECT(d_neo4j_rollback(db) ==
                  D_NEO4J_ERROR_TRANSACTION_ROLLBACK_FAILED);
    D_TEST_EXPECT(!d_neo4j_in_transaction(db));
    D_TEST_EXPECT(d_tests_neo4j_hears(&server,
                                      "BEGIN {}\nROLLBACK\nRESET"));

    // the records left are not made: the server fails at them
    d_tests_neo4j_say(&server,
                      "SUCCESS {}\n"
                      "SUCCESS {fields: ['a'], qid: 0}\n"
                      "RECORD [1]\n"
                      "FAILURE {neo4j_code: "
                      "'Neo.ClientError.Statement.ArithmeticError', message: "
                      "'a'}\n"
                      "SUCCESS {}");
    D_TEST_EXPECT(d_neo4j_begin(db) == 0);
    D_TEST_EXPECT(d_neo4j_query_cursor(db,
                                       &cursor,
                                       "X",
                                       NULL,
                                       0u) == 0);
    D_TEST_EXPECT(d_neo4j_commit(db) ==
                  D_NEO4J_ERROR_TRANSACTION_MARKED_AS_FAILED);
    D_TEST_EXPECT(!d_neo4j_in_transaction(db));
    D_TEST_EXPECT(d_neo4j_cursor_close(cursor) ==
                  D_NEO4J_ERROR_STATEMENT_ARITHMETIC_ERROR);
    D_TEST_EXPECT(d_tests_neo4j_hears(&server,
                                      "BEGIN {}\nRUN 'X' {} {}\nPULL {n: 1000}"
                                      "\nRESET"));
    d_tests_neo4j_say(&server,
                      "SUCCESS {}");
    D_TEST_EXPECT(d_neo4j_begin(db) == 0);
    D_TEST_EXPECT(d_neo4j_commit(db) ==
                  (D_NEO4J_LAYER_NET + (int)D_NET_ERROR_CLOSED));
    D_TEST_EXPECT(!d_neo4j_in_transaction(db));
    D_TEST_EXPECT(d_neo4j_rollback(db) == D_NEO4J_LAYER_CLOSED);
    D_TEST_EXPECT(d_tests_neo4j_hears(&server,
                                      "BEGIN {}\nCOMMIT"));
    D_TEST_EXPECT(d_tests_neo4j_done(db,
                                     &server));
    db = d_tests_neo4j_open(&server,
                            508u,
                            NULL,
                            0u);
    D_TEST_REQUIRE(db != NULL);
    d_tests_neo4j_say(&server,
                      "SUCCESS {}\n"
                      "SUCCESS {fields: ['a'], qid: 0}\n"
                      "RECORD [1]\n"
                      "SUCCESS {has_more: true}");
    D_TEST_EXPECT(d_neo4j_begin(db) == 0);
    D_TEST_EXPECT(d_neo4j_query_cursor(db,
                                       &cursor,
                                       "X",
                                       NULL,
                                       0u) == 0);
    D_TEST_EXPECT(d_neo4j_commit(db) ==
                  (D_NEO4J_LAYER_NET + (int)D_NET_ERROR_CLOSED));
    D_TEST_EXPECT(!d_neo4j_in_transaction(db));
    D_TEST_EXPECT(d_neo4j_cursor_close(cursor) == 0);
    D_TEST_EXPECT(d_tests_neo4j_hears(&server,
                                      "BEGIN {}\nRUN 'X' {} {}\nPULL {n: 1000}"
                                      "\nDISCARD {n: -1, qid: 0}"));

    return d_tests_neo4j_done(db,
                              &server);
}

/*
d_tests_neo4j_transaction_bookmarks
  what each transaction waits for
  Tests the following:
  - a commit's bookmark, and that of a statement of its own, is the next one's
    to wait for, in place of any before; not what a statement within a
    transaction may say, which has not happened yet
  - those the program sets take its place, copied; none, where it sets none
  - a transaction without a bookmark leaves them as they were, and one that is
    rolled back too
*/
bool
d_tests_neo4j_transaction_bookmarks(void)
{
    char                         text[8] = "b:8";
    const char* const            two[2]  = { text, "b:9" };
    const char* const            bad[2]  = { "b:8", NULL };
    struct dj_tests_neo4j_server server;  // filled before it is read
    struct dj_neo4j* const       db = d_tests_neo4j_open(&server,
                                                         508u,
                                                         NULL,
                                                         0u);

    D_TEST_REQUIRE(db != NULL);
    D_TEST_EXPECT(d_neo4j_bookmark(db)[0] == '\0');
    d_tests_neo4j_say(&server,
                      "SUCCESS {}\nSUCCESS {fields: []}\n"
                      "SUCCESS {bookmark: 'b:0'}\n"
                      "SUCCESS {bookmark: 'b:1'}\n"
                      "SUCCESS {fields: []}\nSUCCESS {bookmark: 'b:2'}\n"
                      "SUCCESS {fields: []}\nSUCCESS {}\n"
                      "SUCCESS {}\nSUCCESS {}");
    D_TEST_EXPECT(d_neo4j_begin(db) == 0);
    D_TEST_EXPECT(d_neo4j_exec(db,
                               "W") == 0);
    D_TEST_EXPECT(d_neo4j_bookmark(db)[0] == '\0');
    D_TEST_EXPECT(d_neo4j_commit(db) == 0);
    D_TEST_EXPECT(strcmp(d_neo4j_bookmark(db),
                         "b:1") == 0);
    D_TEST_EXPECT(d_neo4j_exec(db,
                               "X") == 0);
    D_TEST_EXPECT(strcmp(d_neo4j_bookmark(db),
                         "b:2") == 0);
    D_TEST_EXPECT(d_neo4j_exec(db,
                               "Y") == 0);
    D_TEST_EXPECT(strcmp(d_neo4j_bookmark(db),
                         "b:2") == 0);
    D_TEST_EXPECT(d_neo4j_begin(db) == 0);
    D_TEST_EXPECT(d_neo4j_rollback(db) == 0);
    D_TEST_EXPECT(d_tests_neo4j_hears(&server,
                                      "BEGIN {}\nRUN 'W' {} {}\n"
                                      "PULL {n: 1000}\nCOMMIT\n"
                                      "RUN 'X' {} {bookmarks: ['b:1']}\n"
                                      "PULL {n: 1000}\n"
                                      "RUN 'Y' {} {bookmarks: ['b:2']}\n"
                                      "PULL {n: 1000}\n"
                                      "BEGIN {bookmarks: ['b:2']}\nROLLBACK"));
    D_TEST_EXPECT(d_neo4j_set_bookmarks(db,
                                        bad,
                                        2u) == D_DB_INVALID_ARGUMENT);
    D_TEST_EXPECT(d_neo4j_set_bookmarks(db,
                                        NULL,
                                        1u) == D_DB_INVALID_ARGUMENT);
    D_TEST_EXPECT(d_neo4j_set_bookmarks(db,
                                        two,
                                        2u) == 0);
    text[2] = '0';
    d_tests_neo4j_say(&server,
                      "SUCCESS {}\nSUCCESS {}\nSUCCESS {}\nSUCCESS {}");
    D_TEST_EXPECT(d_neo4j_begin(db) == 0);
    D_TEST_EXPECT(d_neo4j_rollback(db) == 0);
    D_TEST_EXPECT(d_neo4j_set_bookmarks(db,
                                        NULL,
                                        0u) == 0);
    D_TEST_EXPECT(d_neo4j_begin(db) == 0);
    D_TEST_EXPECT(d_neo4j_rollback(db) == 0);
    D_TEST_EXPECT(d_tests_neo4j_hears(&server,
                                      "BEGIN {bookmarks: ['b:8', 'b:9']}\n"
                                      "ROLLBACK\nBEGIN {}\nROLLBACK"));

    return d_tests_neo4j_done(db,
                              &server);
}

/*
d_tests_neo4j_transaction_ping
  asking whether the server is there
  Tests the following:
  - outside a transaction a RESET; in one a statement, which leaves the last
    summary the program's
  - records left open are kept for their cursor first
*/
bool
d_tests_neo4j_transaction_ping(void)
{
    struct dj_tests_neo4j_server server;  // filled before it is read
    struct dj_neo4j* const       db = d_tests_neo4j_open(&server,
                                                         508u,
                                                         NULL,
                                                         0u);
    struct dj_neo4j_summary      summary;  // filled before it is read
    struct dj_neo4j_cursor*      cursor = NULL;
    const struct dj_neo4j_value* record = NULL;

    D_TEST_REQUIRE(db != NULL);
    d_tests_neo4j_say(
        &server,
        "SUCCESS {}\n"
        "SUCCESS {}\n"
        "SUCCESS {fields: [], t_first: 4}\nSUCCESS {type: 'w', t_last: 5}\n"
        "SUCCESS {fields: ['1']}\nSUCCESS {type: 'r', t_last: 0}\n"
        "SUCCESS {}");
    D_TEST_EXPECT(d_neo4j_ping(db) == 0);
    D_TEST_EXPECT(d_neo4j_begin(db) == 0);
    D_TEST_EXPECT(d_neo4j_exec(db,
                               "X") == 0);
    D_TEST_EXPECT(d_neo4j_ping(db) == 0);
    D_TEST_EXPECT( (d_neo4j_summary(db,
                                    &summary) == 0)       &&
                   (summary.type == D_NEO4J_QUERY_WRITE)  &&
                   (summary.available_ms == 4)            &&
                   (summary.consumed_ms == 5) );
    D_TEST_EXPECT(d_neo4j_in_transaction(db));
    D_TEST_EXPECT(d_neo4j_commit(db) == 0);
    D_TEST_EXPECT(d_tests_neo4j_hears(&server,
                                      "RESET\nBEGIN {}\n"
                                      "RUN 'X' {} {}\nPULL {n: 1000}\n"
                                      "RUN 'RETURN 1' {} {}\nPULL {n: 1000}\n"
                                      "COMMIT"));
    d_tests_neo4j_say(&server,
                      "SUCCESS {fields: ['a']}\nRECORD [1]\nSUCCESS {}\n"
                      "SUCCESS {}");
    D_TEST_EXPECT(d_neo4j_query_cursor(db,
                                       &cursor,
                                       "X",
                                       NULL,
                                       0u) == 0);
    D_TEST_EXPECT(d_neo4j_ping(db) == 0);
    D_TEST_EXPECT( (d_neo4j_cursor_next(cursor,
                                        &record) == 0)  &&
                   (record != NULL)                     &&
                   (record[0].as.integer == 1) );
    D_TEST_EXPECT(d_neo4j_cursor_close(cursor) == 0);
    D_TEST_EXPECT(d_tests_neo4j_hears(&server,
                                      "RUN 'X' {} {}\nPULL {n: 1000}\nRESET"));

    return d_tests_neo4j_done(db,
                              &server);
}

// dj_internal_tests_neo4j_work
//   struct: what a test's work is to do, and how often it was run.
struct dj_internal_tests_neo4j_work
{
    int  runs;     // how often it was run
    int  results;  // the runs that return `result`; the others 0
    int  result;   // what those return, a statement run or not
    bool sends;    // whether it runs a statement
};

/**
 * @brief A test's work.
 *
 * @param[in,out] _db    the handle.
 * @param[in,out] _user  a struct dj_internal_tests_neo4j_work.
 * @return the statement's result; else the one the work was given, for as many
 *         runs as it says, and 0.
 */
static
int
d_internal_tests_neo4j_work_fn(
    struct dj_neo4j* _db,
    void*            _user
)
{
    struct dj_internal_tests_neo4j_work* const work =
        (struct dj_internal_tests_neo4j_work*)_user;
    const int result = (work->sends) ? d_neo4j_exec(_db,
                                                    "X")
                                     : 0;

    ++work->runs;

    return ( (result == 0) &&
             (work->runs <= work->results) ) ? work->result
                                             : result;
}

/*
d_tests_neo4j_transact_once
  work that needs one try
  Tests the following:
  - work that goes well is committed
  - work that returns a value of its own is rolled back, and the value returned
  - a statement refused for good is not tried again, its message kept
  - a commit refused for good is returned
  - nothing is run in a transaction of the program's, or without work
*/
bool
d_tests_neo4j_transact_once(void)
{
    struct dj_internal_tests_neo4j_work work = { 0, 0, 0, true };
    struct dj_tests_neo4j_server        server;  // filled before it is read
    struct dj_neo4j* const              db = d_tests_neo4j_open(&server,
                                                                508u,
                                                                NULL,
                                                                0u);

    D_TEST_REQUIRE(db != NULL);
    D_TEST_EXPECT(d_neo4j_transact(db,
                                   NULL,
                                   NULL,
                                   NULL) ==
                  D_DB_INVALID_ARGUMENT);
    d_tests_neo4j_say(&server,
                      "SUCCESS {}\nSUCCESS {fields: []}\nSUCCESS {}\n"
                      "SUCCESS {bookmark: 'b:1'}");
    D_TEST_EXPECT(d_neo4j_transact(db,
                                   NULL,
                                   d_internal_tests_neo4j_work_fn,
                                   &work) == 0);
    D_TEST_EXPECT( (work.runs == 1) &&
                   (strcmp(d_neo4j_bookmark(db),
                           "b:1") == 0) );
    D_TEST_EXPECT(d_tests_neo4j_hears(&server,
                                      "BEGIN {}\nRUN 'X' {} {}\n"
                                      "PULL {n: 1000}\nCOMMIT"));
    work.runs    = 0;
    work.results = 1;
    work.result  = -99;
    work.sends   = false;
    d_tests_neo4j_say(&server,
                      "SUCCESS {}\nSUCCESS {}");
    D_TEST_EXPECT(d_neo4j_transact(db,
                                   NULL,
                                   d_internal_tests_neo4j_work_fn,
                                   &work) == -99);
    D_TEST_EXPECT(work.runs == 1);
    D_TEST_EXPECT(d_tests_neo4j_hears(&server,
                                      "BEGIN {bookmarks: ['b:1']}\nROLLBACK"));
    D_TEST_EXPECT(d_neo4j_set_bookmarks(db,
                                        NULL,
                                        0u) == 0);
    work.runs    = 0;
    work.results = 0;
    work.sends   = true;
    d_tests_neo4j_say(&server,
                      "SUCCESS {}\n"
                      "FAILURE {neo4j_code: "
                      "'Neo.ClientError.Statement.SyntaxError', message: 'a'}\n"
                      "IGNORED\nSUCCESS {}");
    D_TEST_EXPECT(d_neo4j_transact(db,
                                   NULL,
                                   d_internal_tests_neo4j_work_fn,
                                   &work) ==
                  D_NEO4J_ERROR_STATEMENT_SYNTAX_ERROR);
    D_TEST_EXPECT( (work.runs == 1)    &&
                   (strcmp(d_neo4j_error_message(db),
                           "a") == 0)  &&
                   (!d_neo4j_in_transaction(db)) );
    D_TEST_EXPECT(d_tests_neo4j_hears(&server,
                                      "BEGIN {}\nRUN 'X' {} {}\n"
                                      "PULL {n: 1000}\nRESET"));
    work.runs  = 0;
    work.sends = false;
    d_tests_neo4j_say(&server,
                      "SUCCESS {}\n"
                      "FAILURE {neo4j_code: "
                      "'Neo.ClientError.Schema.ConstraintValidationFailed', "
                      "message: 'b'}\n"
                      "SUCCESS {}");
    D_TEST_EXPECT(d_neo4j_transact(db,
                                   NULL,
                                   d_internal_tests_neo4j_work_fn,
                                   &work) ==
                  D_NEO4J_ERROR_SCHEMA_CONSTRAINT_VALIDATION_FAILED);
    D_TEST_EXPECT(work.runs == 1);
    D_TEST_EXPECT(d_tests_neo4j_hears(&server,
                                      "BEGIN {}\nCOMMIT\nRESET"));
    d_tests_neo4j_say(&server,
                      "SUCCESS {}\nSUCCESS {}");
    D_TEST_EXPECT(d_neo4j_begin(db) == 0);
    D_TEST_EXPECT(d_neo4j_transact(db,
                                   NULL,
                                   d_internal_tests_neo4j_work_fn,
                                   &work) == D_DB_UNSUPPORTED);
    D_TEST_EXPECT(d_neo4j_in_transaction(db));
    D_TEST_EXPECT(d_neo4j_rollback(db) == 0);
    D_TEST_EXPECT(work.runs == 1);
    D_TEST_EXPECT(d_tests_neo4j_hears(&server,
                                      "BEGIN {}\nROLLBACK"));

    return d_tests_neo4j_done(db,
                              &server);
}

/*
d_tests_neo4j_transact_again
  work that is run again
  Tests the following:
  - a deadlock is tried again after a pause, with the options it was begun with,
    and committed
  - so is a commit the server refused for now
  - no more once the time is up, and never where the options say so
*/
bool
d_tests_neo4j_transact_again(void)
{
    struct dj_internal_tests_neo4j_work work    = { 0, 0, 0, true };
    struct dj_neo4j_transaction_options options = { D_NEO4J_ACCESS_READ, 0l,
                                                    NULL, 0u, 0l };
    struct dj_tests_neo4j_server        server;  // filled before it is read
    struct dj_neo4j* const              db = d_tests_neo4j_open(&server,
                                                                508u,
                                                                NULL,
                                                                0u);

    D_TEST_REQUIRE(db != NULL);
    d_tests_neo4j_say(&server,
                      "SUCCESS {}\n"
                      "FAILURE {neo4j_code: "
                      "'Neo.TransientError.Transaction.DeadlockDetected', "
                      "message: 'a'}\n"
                      "IGNORED\nSUCCESS {}\n"
                      "SUCCESS {}\nSUCCESS {fields: []}\nSUCCESS {}\n"
                      "SUCCESS {}");
    D_TEST_EXPECT(d_neo4j_transact(db,
                                   &options,
                                   d_internal_tests_neo4j_work_fn,
                                   &work) == 0);
    D_TEST_EXPECT(work.runs == 2);
    D_TEST_EXPECT(d_tests_neo4j_hears(&server,
                                      "BEGIN {mode: 'r'}\nRUN 'X' {} {}\n"
                                      "PULL {n: 1000}\nRESET\n"
                                      "BEGIN {mode: 'r'}\nRUN 'X' {} {}\n"
                                      "PULL {n: 1000}\nCOMMIT"));
    work.runs        = 0;
    work.sends       = false;
    options.access   = D_NEO4J_ACCESS_WRITE;
    options.retry_ms = 2000l;
    d_tests_neo4j_say(&server,
                      "SUCCESS {}\n"
                      "FAILURE {neo4j_code: "
                      "'Neo.TransientError.Transaction.ConstraintsChanged', "
                      "message: 'a'}\n"
                      "SUCCESS {}\n"
                      "SUCCESS {}\n"
                      "FAILURE {neo4j_code: "
                      "'Neo.TransientError.Transaction.Outdated', message: "
                      "'b'}\n"
                      "SUCCESS {}");
    D_TEST_EXPECT(d_neo4j_transact(
                      db,
                      &options,
                      d_internal_tests_neo4j_work_fn,
                      &work) == D_NEO4J_ERROR_TRANSACTION_OUTDATED);
    D_TEST_EXPECT(work.runs == 2);
    D_TEST_EXPECT(d_tests_neo4j_hears(&server,
                                      "BEGIN {}\nCOMMIT\nRESET\n"
                                      "BEGIN {}\nCOMMIT\nRESET"));
    work.runs        = 0;
    work.results     = 5;
    work.result      = D_NEO4J_ERROR_TRANSACTION_DEADLOCK_DETECTED;
    options.retry_ms = -1l;
    d_tests_neo4j_say(&server,
                      "SUCCESS {}\nSUCCESS {}");
    D_TEST_EXPECT(d_neo4j_transact(db,
                                   &options,
                                   d_internal_tests_neo4j_work_fn,
                                   &work) ==
                  D_NEO4J_ERROR_TRANSACTION_DEADLOCK_DETECTED);
    D_TEST_EXPECT(work.runs == 1);
    D_TEST_EXPECT(d_tests_neo4j_hears(&server,
                                      "BEGIN {}\nROLLBACK"));

    return d_tests_neo4j_done(db,
                              &server);
}

/**
 * @brief A test's work that fails before anything is sent.
 *
 * @param[in,out] _db    the handle.
 * @param[in]     _user  nothing.
 * @return D_DB_INVALID_ARGUMENT, recorded.
 */
static
int
d_internal_tests_neo4j_bad_work_fn(
    struct dj_neo4j* _db,
    void*            _user
)
{
    (void)_user;

    return d_neo4j_execf(_db,
                         "%y");
}

/*
d_tests_neo4j_transact_lost
  a connection that goes while work runs
  Tests the following:
  - the program's own connection cannot be made again, so its loss is final, in
    the work and at the commit
  - where it goes only as the work is rolled back, the work's own failure is
    returned, and is still the handle's last
*/
bool
d_tests_neo4j_transact_lost(void)
{
    struct dj_internal_tests_neo4j_work work = { 0, 0, 0, true };
    struct dj_tests_neo4j_server        server;  // filled before it is read
    struct dj_neo4j*                    db = d_tests_neo4j_open(&server,
                                                                508u,
                                                                NULL,
                                                                0u);
    const int                           lost = D_NEO4J_LAYER_NET +
                                               (int)D_NET_ERROR_CLOSED;

    D_TEST_REQUIRE(db != NULL);
    d_tests_neo4j_say(&server,
                      "SUCCESS {}\nSUCCESS {fields: []}");
    D_TEST_EXPECT(d_neo4j_transact(db,
                                   NULL,
                                   d_internal_tests_neo4j_work_fn,
                                   &work) == lost);
    D_TEST_EXPECT(work.runs == 1);
    D_TEST_EXPECT(d_neo4j_transact(db,
                                   NULL,
                                   d_internal_tests_neo4j_work_fn,
                                   &work) == D_NEO4J_LAYER_CLOSED);
    D_TEST_EXPECT(work.runs == 1);
    D_TEST_EXPECT(d_tests_neo4j_hears(&server,
                                      "BEGIN {}\nRUN 'X' {} {}\n"
                                      "PULL {n: 1000}"));
    D_TEST_EXPECT(d_tests_neo4j_done(db,
                                     &server));
    db = d_tests_neo4j_open(&server,
                            508u,
                            NULL,
                            0u);
    D_TEST_REQUIRE(db != NULL);
    work.runs  = 0;
    work.sends = false;
    d_tests_neo4j_say(&server,
                      "SUCCESS {}");
    D_TEST_EXPECT(d_neo4j_transact(db,
                                   NULL,
                                   d_internal_tests_neo4j_work_fn,
                                   &work) == lost);
    D_TEST_EXPECT(work.runs == 1);
    D_TEST_EXPECT(d_tests_neo4j_hears(&server,
                                      "BEGIN {}\nCOMMIT"));
    D_TEST_EXPECT(d_tests_neo4j_done(db,
                                     &server));
    db = d_tests_neo4j_open(&server,
                            508u,
                            NULL,
                            0u);
    D_TEST_REQUIRE(db != NULL);
    d_tests_neo4j_say(&server,
                      "SUCCESS {}");
    D_TEST_EXPECT(d_neo4j_transact(db,
                                   NULL,
                                   d_internal_tests_neo4j_bad_work_fn,
                                   NULL) == D_DB_INVALID_ARGUMENT);
    D_TEST_EXPECT( (!d_neo4j_is_open(db))                             &&
                   (d_neo4j_error_code(db) == D_DB_INVALID_ARGUMENT)  &&
                   (strstr(d_neo4j_error_message(db),
                           "the format") != NULL) );
    D_TEST_EXPECT(d_tests_neo4j_hears(&server,
                                      "BEGIN {}\nROLLBACK"));

    return d_tests_neo4j_done(db,
                              &server);
}
