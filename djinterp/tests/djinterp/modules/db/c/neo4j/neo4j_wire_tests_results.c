/*******************************************************************************
* djinterp [db]                                       neo4j_wire_tests_results.c
*
* neo4j_common.h's results: the server's codes in both directions, what each
* was, and what may be done about it. No connection is needed for any of it.
*
*
* requires:  C17
* path:      /tests/djinterp/modules/db/c/neo4j/neo4j_wire_tests_results.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.24
*                                                            revised: 2026.12.30
*******************************************************************************/
#include "./neo4j_wire_tests.h"  // the suite
// std
#include <string.h>  // strcmp, strncmp, strstr
// djinterp
#include "../../../../../../inc/djinterp/modules/net/c/net_common.h"  // D_NET_ERROR_*
#include "../../../../../../inc/djinterp/modules/net/c/tls/tls.h"  // D_TLS_ERROR_*
// re_std
#include "../../../../../../inc/re_std/c/cstdint/dstdint.h"  // int32_t, int64_t


/*
d_tests_neo4j_result_names
  every code the layer has, as its text and back
  Tests the following:
  - there are 131, each of a class's range, and each reads back as itself
  - numbers beside them have no text
  - the first and the last of each class, by name
*/
bool
d_tests_neo4j_result_names(void)
{
    unsigned named = 0u;

    for (int code = -10; code < 45000; ++code)
    {
        const char* const name = d_neo4j_result_name(code);

        if (name[0] == '\0')
        {
            continue;
        }

        ++named;
        D_TEST_REQUIRE(d_neo4j_result_is_server(code));
        D_TEST_REQUIRE(d_neo4j_result_from_name(name) == code);
        D_TEST_REQUIRE(strncmp(name,
                               (code < 20000)   ? "Neo.ClientError."
                               : (code < 30000) ? "Neo.TransientError."
                                                : "Neo.DatabaseError.",
                               16u) == 0);
    }

    D_TEST_EXPECT(named == 131u);
    D_TEST_EXPECT(
        strcmp(d_neo4j_result_name(D_NEO4J_ERROR_STATEMENT_SYNTAX_ERROR),
               "Neo.ClientError.Statement.SyntaxError") == 0);
    D_TEST_EXPECT(d_neo4j_result_from_name(
                      "Neo.TransientError.Transaction.DeadlockDetected") ==
                  D_NEO4J_ERROR_TRANSACTION_DEADLOCK_DETECTED);
    D_TEST_EXPECT(d_neo4j_result_name(D_NEO4J_ERROR_CLIENT_OTHER)[0] == '\0');
    D_TEST_EXPECT(d_neo4j_result_name(0)[0] == '\0');

    return true;
}

/*
d_tests_neo4j_result_unknown_names
  texts the layer does not have
  Tests the following:
  - a code of a class known is that class's OTHER
  - a text of any other shape, "" and NULL are D_DB_INVALID_ARGUMENT
*/
bool
d_tests_neo4j_result_unknown_names(void)
{
    static const char* const bad[] =
    {
        "", "Neo", "Neo.ClientError", "Neo.ClientError.", "Neo.ClientError.A",
        "Neo.ClientError.A.", "Neo.ClientError..B", "Neo.OtherError.A.B",
        "neo.clienterror.a.b", " Neo.ClientError.A.B"
    };

    D_TEST_EXPECT(d_neo4j_result_from_name("Neo.ClientError.New.Thing") ==
                  D_NEO4J_ERROR_CLIENT_OTHER);
    D_TEST_EXPECT(d_neo4j_result_from_name("Neo.TransientError.New.Thing") ==
                  D_NEO4J_ERROR_TRANSIENT_OTHER);
    D_TEST_EXPECT(d_neo4j_result_from_name("Neo.DatabaseError.New.Thing") ==
                  D_NEO4J_ERROR_DATABASE_OTHER);

    for (size_t i = 0u; i < (sizeof(bad) / sizeof(bad[0])); ++i)
    {
        if (!D_TEST_EXPECT(d_neo4j_result_from_name(bad[i]) ==
                           D_DB_INVALID_ARGUMENT))
        {
            D_TEST_NOTE("for \"%s\"",
                        bad[i]);
        }
    }

    D_TEST_EXPECT(d_neo4j_result_from_name(NULL) == D_DB_INVALID_ARGUMENT);

    return true;
}

/*
d_tests_neo4j_result_classes
  whose a result is, and whether to try again
  Tests the following:
  - the server's are 10000 to 39999
  - the connection's are net's, TLS's and the layer's, but for those of memory,
    size and depth, which leave it standing
  - what may pass: every transient code, known or not; a write to a server that
    does not lead; a sign-in run out; a connection lost - and nothing else
*/
bool
d_tests_neo4j_result_classes(void)
{
    static const int passing[] =
    {
        D_NEO4J_ERROR_TRANSIENT_OTHER,
        D_NEO4J_ERROR_TRANSACTION_DEADLOCK_DETECTED,
        D_NEO4J_ERROR_GENERAL_DATABASE_UNAVAILABLE,
        D_NEO4J_ERROR_CLUSTER_NOT_A_LEADER,
        D_NEO4J_ERROR_GENERAL_FORBIDDEN_ON_READ_ONLY_DATABASE,
        D_NEO4J_ERROR_SECURITY_AUTHORIZATION_EXPIRED,
        D_NEO4J_LAYER_CLOSED,
        D_NEO4J_LAYER_NO_ROUTE,
        D_NEO4J_LAYER_NET + D_NET_ERROR_CONNECTION_REFUSED,
        D_NEO4J_LAYER_NET + D_NET_ERROR_TIMED_OUT
    };
    static const int lasting[] =
    {
        0,
        D_DB_UNSUPPORTED,
        D_DB_NOT_FOUND,
        D_NEO4J_ERROR_CLIENT_OTHER,
        D_NEO4J_ERROR_STATEMENT_SYNTAX_ERROR,
        D_NEO4J_ERROR_SCHEMA_CONSTRAINT_VALIDATION_FAILED,
        D_NEO4J_ERROR_SECURITY_UNAUTHORIZED,
        D_NEO4J_ERROR_DATABASE_OTHER,
        D_NEO4J_LAYER_NO_MEMORY,
        D_NEO4J_LAYER_PROTOCOL,
        D_NEO4J_LAYER_VERSION,
        D_NEO4J_LAYER_TOO_LARGE,
        D_NEO4J_LAYER_TOO_DEEP,
        D_NEO4J_LAYER_TLS + D_TLS_ERROR_VERIFY
    };

    for (size_t i = 0u; i < (sizeof(passing) / sizeof(passing[0])); ++i)
    {
        if (!D_TEST_EXPECT(d_neo4j_result_is_transient(passing[i])))
        {
            D_TEST_NOTE("for %d",
                        passing[i]);
        }
    }

    for (size_t i = 0u; i < (sizeof(lasting) / sizeof(lasting[0])); ++i)
    {
        if (!D_TEST_EXPECT(!d_neo4j_result_is_transient(lasting[i])))
        {
            D_TEST_NOTE("for %d",
                        lasting[i]);
        }
    }

    D_TEST_EXPECT(!d_neo4j_result_is_server(9999));
    D_TEST_EXPECT(d_neo4j_result_is_server(10000));
    D_TEST_EXPECT(d_neo4j_result_is_server(39999));
    D_TEST_EXPECT(!d_neo4j_result_is_server(40000));
    D_TEST_EXPECT(!d_neo4j_result_is_server(D_DB_MISMATCH));
    D_TEST_EXPECT(d_neo4j_result_is_connection(D_NEO4J_LAYER_CLOSED));
    D_TEST_EXPECT(d_neo4j_result_is_connection(D_NEO4J_LAYER_PROTOCOL));
    D_TEST_EXPECT(d_neo4j_result_is_connection(D_NEO4J_LAYER_NET +
                                               D_NET_ERROR_CLOSED));
    D_TEST_EXPECT(d_neo4j_result_is_connection(D_NEO4J_LAYER_TLS +
                                               D_TLS_ERROR_HANDSHAKE));
    D_TEST_EXPECT(!d_neo4j_result_is_connection(D_NEO4J_LAYER_NO_MEMORY));
    D_TEST_EXPECT(!d_neo4j_result_is_connection(D_NEO4J_LAYER_TOO_LARGE));
    D_TEST_EXPECT(!d_neo4j_result_is_connection(D_NEO4J_LAYER_TOO_DEEP));
    D_TEST_EXPECT(
        !d_neo4j_result_is_connection(D_NEO4J_ERROR_STATEMENT_SYNTAX_ERROR));
    D_TEST_EXPECT(!d_neo4j_result_is_connection(0));

    return true;
}

/*
d_tests_neo4j_result_messages
  a sentence for every result
  Tests the following:
  - db_common.h's, net's and TLS's are in their own words
  - the layer's have words of their own, and the server's say where its are
  - a number that is no result has words too
*/
bool
d_tests_neo4j_result_messages(void)
{
    for (int result = -8; result < 43000; result += (result < 0) ? 1 : 7)
    {
        D_TEST_REQUIRE(d_neo4j_result_message(result)[0] != '\0');
    }

    for (int result = D_NEO4J_LAYER_NO_MEMORY;
         result <= D_NEO4J_LAYER_NO_ROUTE;
         ++result)
    {
        D_TEST_EXPECT(strcmp(d_neo4j_result_message(result),
                             "unknown result") != 0);
    }

    D_TEST_EXPECT(strcmp(d_neo4j_result_message(0),
                         d_db_status_message(0)) == 0);
    D_TEST_EXPECT(strcmp(d_neo4j_result_message(D_DB_NOT_FOUND),
                         d_db_status_message(D_DB_NOT_FOUND)) == 0);
    D_TEST_EXPECT(strcmp(d_neo4j_result_message(D_DB_UNSUPPORTED),
                         d_db_status_message(D_DB_UNSUPPORTED)) == 0);
    D_TEST_EXPECT(
        strcmp(d_neo4j_result_message(D_NEO4J_LAYER_NET +
                                      D_NET_ERROR_CONNECTION_REFUSED),
               d_net_error_string(D_NET_ERROR_CONNECTION_REFUSED)) == 0);
    D_TEST_EXPECT(strcmp(d_neo4j_result_message(D_NEO4J_LAYER_TLS +
                                                D_TLS_ERROR_VERIFY),
                         d_tls_error_name(D_TLS_ERROR_VERIFY)) == 0);
    D_TEST_EXPECT(
        strstr(d_neo4j_result_message(D_NEO4J_ERROR_STATEMENT_SYNTAX_ERROR),
               "d_neo4j_error_message") != NULL);
    D_TEST_EXPECT(strcmp(d_neo4j_result_message(40999),
                         "unknown result") == 0);

    return true;
}

/*
d_tests_neo4j_result_kinds
  what each result was, as every vendor's layer sorts them
  Tests the following:
  - one code of each kind, by the table
  - a code the table does not have, by its class
  - the layer's own, net's and TLS's
  - success and the negatives are of no kind
*/
bool
d_tests_neo4j_result_kinds(void)
{
    static const struct
    {
        int                    result;
        enum dj_db_vendor_kind kind;
    } rows[] =
    {
        { D_NEO4J_ERROR_SECURITY_UNAUTHORIZED, D_DB_VENDOR_KIND_AUTH },
        { D_NEO4J_ERROR_SECURITY_FORBIDDEN, D_DB_VENDOR_KIND_DENIED },
        { D_NEO4J_ERROR_SCHEMA_CONSTRAINT_VALIDATION_FAILED,
          D_DB_VENDOR_KIND_CONSTRAINT },
        { D_NEO4J_ERROR_STATEMENT_SYNTAX_ERROR, D_DB_VENDOR_KIND_SYNTAX },
        { D_NEO4J_ERROR_DATABASE_NOT_FOUND, D_DB_VENDOR_KIND_NOT_FOUND },
        { D_NEO4J_ERROR_TRANSACTION_DEADLOCK_DETECTED, D_DB_VENDOR_KIND_BUSY },
        { D_NEO4J_ERROR_STATEMENT_TYPE_ERROR, D_DB_VENDOR_KIND_DATA },
        { D_NEO4J_ERROR_GENERAL_UNKNOWN_ERROR, D_DB_VENDOR_KIND_INTERNAL },
        { D_NEO4J_ERROR_CLIENT_OTHER, D_DB_VENDOR_KIND_SYNTAX },
        { D_NEO4J_ERROR_TRANSIENT_OTHER, D_DB_VENDOR_KIND_BUSY },
        { D_NEO4J_ERROR_DATABASE_OTHER, D_DB_VENDOR_KIND_INTERNAL },
        { D_NEO4J_LAYER_NO_MEMORY, D_DB_VENDOR_KIND_INTERNAL },
        { D_NEO4J_LAYER_TOO_LARGE, D_DB_VENDOR_KIND_DATA },
        { D_NEO4J_LAYER_TOO_DEEP, D_DB_VENDOR_KIND_DATA },
        { D_NEO4J_LAYER_CLOSED, D_DB_VENDOR_KIND_CONNECTION },
        { D_NEO4J_LAYER_NET + D_NET_ERROR_TIMED_OUT,
          D_DB_VENDOR_KIND_CONNECTION },
        { D_NEO4J_LAYER_TLS + D_TLS_ERROR_VERIFY, D_DB_VENDOR_KIND_CONNECTION },
        { 0, D_DB_VENDOR_KIND_NONE },
        { D_DB_MISMATCH, D_DB_VENDOR_KIND_NONE }
    };

    for (size_t i = 0u; i < (sizeof(rows) / sizeof(rows[0])); ++i)
    {
        if (!D_TEST_EXPECT(d_neo4j_kind(rows[i].result) == rows[i].kind))
        {
            D_TEST_NOTE("%d is of kind %d",
                        rows[i].result,
                        (int)d_neo4j_kind(rows[i].result));
        }

        D_TEST_EXPECT(d_neo4j_kind_default(rows[i].result,
                                           NULL,
                                           NULL) ==
                      rows[i].kind);
    }

    // every code has a kind
    for (int code = 10000; code < 40000; ++code)
    {
        D_TEST_REQUIRE(d_neo4j_kind(code) != D_DB_VENDOR_KIND_NONE);
    }

    return true;
}

/**
 * @brief A sorting of the test's own: every failure is a constraint.
 *
 * @param[in]     _result    the failure.
 * @param[in]     _sqlstate  `NULL`, since Neo4j has none.
 * @param[in,out] _user      an int, counted up.
 * @return D_DB_VENDOR_KIND_CONSTRAINT, or _AUTH where there is an SQLSTATE.
 */
static
enum dj_db_vendor_kind
d_internal_tests_neo4j_sort(
    int32_t     _result,
    const char* _sqlstate,
    void*       _user
)
{
    (void)_result;
    ++*(int*)_user;

    return (_sqlstate) ? D_DB_VENDOR_KIND_AUTH
                       : D_DB_VENDOR_KIND_CONSTRAINT;
}

/*
d_tests_neo4j_result_kind_set
  a program's own sorting
  Tests the following:
  - it is asked, with what was given with it, and no SQLSTATE
  - it is not asked for success or a negative result
  - NULL sets the default again
*/
bool
d_tests_neo4j_result_kind_set(void)
{
    int asked = 0;

    d_neo4j_kind_set(d_internal_tests_neo4j_sort,
                     &asked);
    D_TEST_EXPECT(d_neo4j_kind(D_NEO4J_ERROR_STATEMENT_SYNTAX_ERROR) ==
                  D_DB_VENDOR_KIND_CONSTRAINT);
    D_TEST_EXPECT(d_neo4j_kind(0) == D_DB_VENDOR_KIND_NONE);
    D_TEST_EXPECT(d_neo4j_kind(D_DB_EXISTS) == D_DB_VENDOR_KIND_NONE);
    D_TEST_EXPECT(asked == 1);
    d_neo4j_kind_set(NULL,
                     NULL);
    D_TEST_EXPECT(d_neo4j_kind(D_NEO4J_ERROR_STATEMENT_SYNTAX_ERROR) ==
                  D_DB_VENDOR_KIND_SYNTAX);
    D_TEST_EXPECT(asked == 1);

    return true;
}

/*
d_tests_neo4j_no_handle
  what a NULL handle answers
  Tests the following:
  - each question about the server, the errors and the settings has an answer
    that says there is none
  - each call that would do something is D_DB_INVALID_ARGUMENT, but closing,
    which is done
*/
bool
d_tests_neo4j_no_handle(void)
{
    struct dj_neo4j_cursor*      cursor  = NULL;
    const struct dj_neo4j_value* record  = NULL;
    struct dj_neo4j_summary      summary = { D_NEO4J_QUERY_READ, { 0 }, NULL, 0,
                                             0, NULL };
    struct dj_db_rows            rows    = { 0 };
    int64_t                      number  = 5;
    char*                        text    = NULL;

    D_TEST_EXPECT(d_neo4j_server_agent(NULL)[0] == '\0');
    D_TEST_EXPECT(d_neo4j_server_version(NULL)[0] == '\0');
    D_TEST_EXPECT(d_neo4j_server_version_number(NULL) == 0ul);
    D_TEST_EXPECT(!d_neo4j_server_at_least(NULL,
                                           0u,
                                           0u,
                                           0u));
    D_TEST_EXPECT(d_neo4j_bolt_version(NULL) == 0u);
    D_TEST_EXPECT(d_neo4j_connection_id(NULL)[0] == '\0');
    D_TEST_EXPECT(!d_neo4j_supports(NULL,
                                    D_NEO4J_FEATURE_NOTIFICATIONS));
    D_TEST_EXPECT(d_neo4j_error_code(NULL) == 0);
    D_TEST_EXPECT(d_neo4j_error_message(NULL)[0] == '\0');
    D_TEST_EXPECT(d_neo4j_error_name(NULL)[0] == '\0');
    D_TEST_EXPECT(d_neo4j_error_gql_status(NULL)[0] == '\0');
    D_TEST_EXPECT(!d_neo4j_is_open(NULL));
    D_TEST_EXPECT(d_neo4j_database(NULL)[0] == '\0');
    D_TEST_EXPECT(d_neo4j_bookmark(NULL)[0] == '\0');
    D_TEST_EXPECT(!d_neo4j_in_transaction(NULL));
    D_TEST_EXPECT(!d_neo4j_in_failed_transaction(NULL));
    D_TEST_EXPECT(d_neo4j_close(NULL) == 0);
    D_TEST_EXPECT(d_neo4j_cursor_close(NULL) == 0);
    D_TEST_EXPECT(d_neo4j_cursor_is_done(NULL));
    D_TEST_EXPECT(d_neo4j_cursor_column_count(NULL) == 0u);
    D_TEST_EXPECT(d_neo4j_cursor_column_name(NULL,
                                             0u) == NULL);

    D_TEST_EXPECT(d_neo4j_ping(NULL) == D_DB_INVALID_ARGUMENT);
    D_TEST_EXPECT(d_neo4j_reconnect(NULL) == D_DB_INVALID_ARGUMENT);
    D_TEST_EXPECT(d_neo4j_use(NULL,
                              "a") == D_DB_INVALID_ARGUMENT);
    D_TEST_EXPECT(d_neo4j_set_bookmarks(NULL,
                                        NULL,
                                        0u) ==
                  D_DB_INVALID_ARGUMENT);
    D_TEST_EXPECT(d_neo4j_summary(NULL,
                                  &summary) == D_DB_INVALID_ARGUMENT);
    D_TEST_EXPECT(d_neo4j_exec(NULL,
                               "RETURN 1") == D_DB_INVALID_ARGUMENT);
    D_TEST_EXPECT(d_neo4j_execf(NULL,
                                "RETURN %d",
                                1) == D_DB_INVALID_ARGUMENT);
    D_TEST_EXPECT(d_neo4j_execf(NULL,
                                "%y") == D_DB_INVALID_ARGUMENT);
    D_TEST_EXPECT(d_neo4j_query_int64(NULL,
                                      &number,
                                      "RETURN 1") ==
                  D_DB_INVALID_ARGUMENT);
    D_TEST_EXPECT(number == 5);
    D_TEST_EXPECT(d_neo4j_query_text(NULL,
                                     &text,
                                     "RETURN 1") ==
                  D_DB_INVALID_ARGUMENT);
    D_TEST_EXPECT(d_neo4j_query_rows(NULL,
                                     &rows,
                                     "RETURN 1") ==
                  D_DB_INVALID_ARGUMENT);
    D_TEST_EXPECT(d_neo4j_query_cursor(NULL,
                                       &cursor,
                                       "RETURN 1",
                                       NULL,
                                       0u) ==
                  D_DB_INVALID_ARGUMENT);
    D_TEST_EXPECT(d_neo4j_cursor_next(NULL,
                                      &record) == D_DB_INVALID_ARGUMENT);
    D_TEST_EXPECT(d_neo4j_cursor_fetch(NULL,
                                       1u,
                                       &rows) ==
                  D_DB_INVALID_ARGUMENT);
    D_TEST_EXPECT(d_neo4j_begin(NULL) == D_DB_INVALID_ARGUMENT);
    D_TEST_EXPECT(d_neo4j_commit(NULL) == D_DB_INVALID_ARGUMENT);
    D_TEST_EXPECT(d_neo4j_rollback(NULL) == D_DB_INVALID_ARGUMENT);
    D_TEST_EXPECT(d_neo4j_transact(NULL,
                                   NULL,
                                   NULL,
                                   NULL) ==
                  D_DB_INVALID_ARGUMENT);

    return true;
}
