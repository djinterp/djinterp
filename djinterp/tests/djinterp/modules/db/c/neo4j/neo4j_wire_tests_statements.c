/*******************************************************************************
* djinterp [db]                                    neo4j_wire_tests_statements.c
*
* neo4j_query.h over a scripted server: what a statement is sent as and what
* comes back of it, its failures, single values, whole results, and formats.
*
*
* requires:  C17
* path:      /tests/djinterp/modules/db/c/neo4j/neo4j_wire_tests_statements.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.24
*                                                            revised: 2026.12.30
*******************************************************************************/
#include "./neo4j_wire_tests.h"  // the suite
// std
#include <stdio.h>   // snprintf
#include <string.h>  // memcmp, strcmp, strstr
// djinterp
#include "../../../../../../inc/djinterp/modules/net/c/net_common.h"  // D_NET_ERROR_*
// re_std
#include "../../../../../../inc/re_std/c/cstdint/dstdint.h"  // int64_t


/*
d_tests_neo4j_statement_sent
  what a statement is sent as
  Tests the following:
  - a RUN and a PULL, both before the first answer is waited for
  - its parameters, in their order
  - outside a transaction, what a BEGIN would say: the bookmarks, the access,
    the database, the user acted as
*/
bool
d_tests_neo4j_statement_sent(void)
{
    static const struct dj_neo4j_setting settings[] =
    {
        { D_NEO4J_SETTING_ACCESS,      D_NEO4J_ACCESS_READ, NULL  },
        { D_NEO4J_SETTING_IMPERSONATE, 0ul,                 "eve" },
        { D_NEO4J_SETTING_BOOKMARK,    0ul,                 "b:1" },
        { D_NEO4J_SETTING_BOOKMARK,    0ul,                 "b:2" }
    };
    const struct dj_neo4j_entry parameters[2] =
    {
        { "a", d_neo4j_value_integer(1)  },
        { "b", d_neo4j_value_string("x") }
    };
    struct dj_tests_neo4j_server server;  // filled before it is read
    struct dj_neo4j* db = d_tests_neo4j_open(&server,
                                             508u,
                                             NULL,
                                             0u);

    D_TEST_REQUIRE(db != NULL);
    d_tests_neo4j_say(&server,
                      "SUCCESS {fields: []}\nSUCCESS {}");
    D_TEST_EXPECT(d_neo4j_exec(db,
                               "CREATE (n)") == 0);
    D_TEST_EXPECT(d_tests_neo4j_hears(&server,
                                      "RUN 'CREATE (n)' {} {}\n"
                                      "PULL {n: 1000}"));
    d_tests_neo4j_say(&server,
                      "SUCCESS {fields: []}\nSUCCESS {}");
    D_TEST_EXPECT(d_neo4j_exec_params(db,
                                      "CREATE (n)",
                                      parameters,
                                      2u) == 0);
    D_TEST_EXPECT(d_tests_neo4j_hears(&server,
                                      "RUN 'CREATE (n)' {a: 1, b: 'x'} {}\n"
                                      "PULL {n: 1000}"));

    // the server says nothing, and has heard both
    D_TEST_EXPECT(d_neo4j_exec(db,
                               "RETURN 1") ==
                  (D_NEO4J_LAYER_NET + D_NET_ERROR_CLOSED));
    D_TEST_EXPECT(d_tests_neo4j_hears(&server,
                                      "RUN 'RETURN 1' {} {}\n"
                                      "PULL {n: 1000}"));
    D_TEST_EXPECT(d_tests_neo4j_done(db,
                                     &server));

    db = d_tests_neo4j_open(&server,
                            508u,
                            settings,
                            4u);
    D_TEST_REQUIRE(db != NULL);
    D_TEST_EXPECT(d_neo4j_use(db,
                              "movies") == 0);
    d_tests_neo4j_say(&server,
                      "SUCCESS {fields: []}\nSUCCESS {}");
    D_TEST_EXPECT(d_neo4j_exec(db,
                               "X") == 0);
    D_TEST_EXPECT(d_tests_neo4j_hears(&server,
                                      "RUN 'X' {} {bookmarks: ['b:1', 'b:2'], "
                                      "mode: 'r', db: 'movies', "
                                      "imp_user: 'eve'}\n"
                                      "PULL {n: 1000}"));

    return d_tests_neo4j_done(db,
                              &server);
}

/*
d_tests_neo4j_statement_summary
  what the server says of a statement that ended
  Tests the following:
  - there is none before the first
  - each counter by its name, the type, the two times, the database, and all of
    it as the map it came as
  - what the server left out is 0, -1, "" or unknown
  - a statement that fails leaves the summary of the one before
*/
bool
d_tests_neo4j_statement_summary(void)
{
    static const struct
    {
        const char*              said;
        enum dj_neo4j_query_type type;
    } types[] =
    {
        { "r",  D_NEO4J_QUERY_READ       },
        { "w",  D_NEO4J_QUERY_WRITE      },
        { "rw", D_NEO4J_QUERY_READ_WRITE },
        { "s",  D_NEO4J_QUERY_SCHEMA     },
        { "z",  D_NEO4J_QUERY_UNKNOWN    }
    };
    struct dj_tests_neo4j_server server;  // filled before it is read
    struct dj_neo4j* const       db = d_tests_neo4j_open(&server,
                                                         508u,
                                                         NULL,
                                                         0u);
    struct dj_neo4j_summary      summary;  // filled before it is read

    D_TEST_REQUIRE(db != NULL);
    D_TEST_EXPECT(d_neo4j_summary(db,
                                  &summary) == D_DB_NOT_FOUND);
    D_TEST_EXPECT(d_neo4j_summary(db,
                                  NULL) == D_DB_INVALID_ARGUMENT);
    d_tests_neo4j_say(&server,
                      "SUCCESS {fields: [], t_first: 5}\n"
                      "SUCCESS {type: 'w', t_last: 6, db: 'movies', stats: "
                      "{contains-updates: true, nodes-created: 1, "
                      "nodes-deleted: 2, relationships-created: 3, "
                      "relationships-deleted: 4, properties-set: 5, "
                      "labels-added: 6, labels-removed: 7, indexes-added: 8, "
                      "indexes-removed: 9, constraints-added: 10, "
                      "constraints-removed: 11, system-updates: 12}}");
    D_TEST_EXPECT(d_neo4j_exec(db,
                               "X") == 0);
    D_TEST_REQUIRE(d_neo4j_summary(db,
                                   &summary) == 0);
    D_TEST_EXPECT( (summary.type == D_NEO4J_QUERY_WRITE)  &&
                   (summary.available_ms == 5)            &&
                   (summary.consumed_ms == 6)             &&
                   (strcmp(summary.database,
                           "movies") == 0) );
    D_TEST_EXPECT( (summary.counters.nodes_created == 1)          &&
                   (summary.counters.nodes_deleted == 2)          &&
                   (summary.counters.relationships_created == 3)  &&
                   (summary.counters.relationships_deleted == 4)  &&
                   (summary.counters.properties_set == 5)         &&
                   (summary.counters.labels_added == 6) );
    D_TEST_EXPECT( (summary.counters.labels_removed == 7)        &&
                   (summary.counters.indexes_added == 8)         &&
                   (summary.counters.indexes_removed == 9)       &&
                   (summary.counters.constraints_added == 10)    &&
                   (summary.counters.constraints_removed == 11)  &&
                   (summary.counters.system_updates == 12) );
    D_TEST_EXPECT( (summary.metadata != NULL)                    &&
                   (summary.metadata->type == D_NEO4J_TYPE_MAP)  &&
                   (d_neo4j_value_find(summary.metadata,
                                       "stats") != NULL) );
    D_TEST_EXPECT(d_tests_neo4j_hears(&server,
                                      "RUN 'X' {} {}\nPULL {n: 1000}"));

    // the failure changes nothing of it
    d_tests_neo4j_say(&server,
                      "FAILURE {code: 'Neo.ClientError.Statement.SyntaxError', "
                      "message: 'no'}\nIGNORED\nSUCCESS {}");
    D_TEST_EXPECT(d_neo4j_exec(db,
                               "Y") ==
                  D_NEO4J_ERROR_STATEMENT_SYNTAX_ERROR);
    D_TEST_EXPECT( (d_neo4j_summary(db,
                                    &summary) == 0) &&
                   (summary.counters.nodes_created == 1) );
    D_TEST_EXPECT(d_tests_neo4j_hears(&server,
                                      "RUN 'Y' {} {}\nPULL {n: 1000}\nRESET"));
    d_tests_neo4j_say(&server,
                      "SUCCESS {fields: []}\nSUCCESS {}");
    D_TEST_EXPECT(d_neo4j_exec(db,
                               "Z") == 0);
    D_TEST_EXPECT( (d_neo4j_summary(db,
                                    &summary) == 0)         &&
                   (summary.type == D_NEO4J_QUERY_UNKNOWN)  &&
                   (summary.available_ms == -1)             &&
                   (summary.consumed_ms == -1)              &&
                   (summary.counters.nodes_created == 0)    &&
                   (summary.database[0] == '\0') );
    D_TEST_EXPECT(d_tests_neo4j_hears(&server,
                                      "RUN 'Z' {} {}\nPULL {n: 1000}"));

    for (size_t i = 0u; i < (sizeof(types) / sizeof(types[0])); ++i)
    {
        char said[64];  // filled before it is read

        snprintf(said,
                 sizeof(said),
                 "SUCCESS {type: '%s'}",
                 types[i].said);
        d_tests_neo4j_say(&server,
                          "SUCCESS {fields: []}");
        d_tests_neo4j_say(&server,
                          said);
        D_TEST_EXPECT(d_neo4j_exec(db,
                                   "X") == 0);
        D_TEST_EXPECT( (d_neo4j_summary(db,
                                        &summary) == 0) &&
                       (summary.type == types[i].type) );
        D_TEST_EXPECT(d_tests_neo4j_hears(&server,
                                          "RUN 'X' {} {}\nPULL {n: 1000}"));
    }

    return d_tests_neo4j_done(db,
                              &server);
}

/*
d_tests_neo4j_statement_failures
  a statement the server refuses, and one that fails as it runs
  Tests the following:
  - the result, the message, a NUL in it as a space, the code's text and the
    GQLSTATUS
  - the layer has the server take requests again at once: the next statement
    runs
  - the last failure stays when a statement succeeds
  - one whose recovery finds the connection gone is still the server's failure,
    and the next call finds it closed
*/
bool
d_tests_neo4j_statement_failures(void)
{
    struct dj_tests_neo4j_server server;  // filled before it is read
    struct dj_neo4j* const       db = d_tests_neo4j_open(&server,
                                                         508u,
                                                         NULL,
                                                         0u);

    D_TEST_REQUIRE(db != NULL);
    d_tests_neo4j_say(
        &server,
        "FAILURE {neo4j_code: "
        "'Neo.ClientError.Statement.SyntaxError', gql_status: "
        "'42001', message: 'Invalid input', description: 'error'}\n"
        "IGNORED\n"
        "SUCCESS {}\n"
        "SUCCESS {fields: []}\n"
        "FAILURE {neo4j_code: "
        "'Neo.ClientError.Schema.ConstraintValidationFailed', "
        "message: '\\0taken\\0by'}\n"
        "SUCCESS {}\n"
        "SUCCESS {fields: []}\n"
        "SUCCESS {}");
    D_TEST_EXPECT(d_neo4j_exec(db,
                               "A") ==
                  D_NEO4J_ERROR_STATEMENT_SYNTAX_ERROR);
    D_TEST_EXPECT(d_neo4j_error_code(db) ==
                  D_NEO4J_ERROR_STATEMENT_SYNTAX_ERROR);
    D_TEST_EXPECT(strcmp(d_neo4j_error_message(db),
                         "Invalid input") == 0);
    D_TEST_EXPECT(strcmp(d_neo4j_error_name(db),
                         "Neo.ClientError.Statement.SyntaxError") == 0);
    D_TEST_EXPECT(strcmp(d_neo4j_error_gql_status(db),
                         "42001") == 0);
    D_TEST_EXPECT(d_tests_neo4j_hears(&server,
                                      "RUN 'A' {} {}\nPULL {n: 1000}\nRESET"));
    D_TEST_EXPECT(d_neo4j_exec(db,
                               "B") ==
                  D_NEO4J_ERROR_SCHEMA_CONSTRAINT_VALIDATION_FAILED);
    D_TEST_EXPECT(strcmp(d_neo4j_error_message(db),
                         " taken by") == 0);
    D_TEST_EXPECT(d_neo4j_error_gql_status(db)[0] == '\0');
    D_TEST_EXPECT(d_tests_neo4j_hears(&server,
                                      "RUN 'B' {} {}\nPULL {n: 1000}\nRESET"));
    D_TEST_EXPECT(d_neo4j_exec(db,
                               "C") == 0);
    D_TEST_EXPECT(strcmp(d_neo4j_error_message(db),
                         " taken by") == 0);
    D_TEST_EXPECT(d_tests_neo4j_hears(&server,
                                      "RUN 'C' {} {}\nPULL {n: 1000}"));

    // the server hangs up on the RESET
    d_tests_neo4j_say(&server,
                      "FAILURE {code: 'Neo.ClientError.Statement.SyntaxError', "
                      "message: 'no'}\nIGNORED");
    D_TEST_EXPECT(d_neo4j_exec(db,
                               "D") ==
                  D_NEO4J_ERROR_STATEMENT_SYNTAX_ERROR);
    D_TEST_EXPECT(strcmp(d_neo4j_error_message(db),
                         "no") == 0);
    D_TEST_EXPECT(!d_neo4j_is_open(db));
    D_TEST_EXPECT(d_neo4j_exec(db,
                               "E") == D_NEO4J_LAYER_CLOSED);
    D_TEST_EXPECT(d_neo4j_error_name(db)[0] == '\0');
    D_TEST_EXPECT(d_tests_neo4j_hears(&server,
                                      "RUN 'D' {} {}\nPULL {n: 1000}\nRESET"));

    return d_tests_neo4j_done(db,
                              &server);
}

/*
d_tests_neo4j_statement_codes
  the codes a failure may have
  Tests the following:
  - each class's, one the layer does not know included, whose text is kept
  - a code of no such shape, one that is no text, none, and a message that is
    none: a failure all the same
  - a code and a status longer than any are cut to what the handle keeps
*/
bool
d_tests_neo4j_statement_codes(void)
{
    static const struct
    {
        const char* said;
        int         result;
        const char* name;
    } rows[] =
    {
        { "{code: 'Neo.TransientError.Transaction.DeadlockDetected'}",
          D_NEO4J_ERROR_TRANSACTION_DEADLOCK_DETECTED,
          "Neo.TransientError.Transaction.DeadlockDetected" },
        { "{code: 'Neo.ClientError.New.Thing', message: 'a'}",
          D_NEO4J_ERROR_CLIENT_OTHER, "Neo.ClientError.New.Thing" },
        { "{code: 'Neo.TransientError.New.Thing', message: 'a'}",
          D_NEO4J_ERROR_TRANSIENT_OTHER, "Neo.TransientError.New.Thing" },
        { "{code: 'Neo.DatabaseError.New.Thing', message: 'a'}",
          D_NEO4J_ERROR_DATABASE_OTHER, "Neo.DatabaseError.New.Thing" },
        { "{code: 'Strange', message: 'a'}", D_NEO4J_ERROR_DATABASE_OTHER,
          "Strange" },
        { "{code: 'a'*200, gql_status: '1234567'}",
          D_NEO4J_ERROR_DATABASE_OTHER,
          "aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa"
          "aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa" },
        { "{code: 5, message: 6}", D_NEO4J_ERROR_DATABASE_OTHER, "" },
        { "{}", D_NEO4J_ERROR_DATABASE_OTHER, "" }
    };
    struct dj_tests_neo4j_server server;  // filled before it is read
    struct dj_neo4j* const       db = d_tests_neo4j_open(&server,
                                                         504u,
                                                         NULL,
                                                         0u);

    D_TEST_REQUIRE(db != NULL);

    for (size_t i = 0u; i < (sizeof(rows) / sizeof(rows[0])); ++i)
    {
        char said[160];  // filled before it is read

        snprintf(said,
                 sizeof(said),
                 "FAILURE %s\nIGNORED\nSUCCESS {}",
                 rows[i].said);
        d_tests_neo4j_say(&server,
                          said);

        if (!D_TEST_EXPECT(d_neo4j_exec(db,
                                        "X") == rows[i].result))
        {
            D_TEST_NOTE("for %s",
                        rows[i].said);
        }

        D_TEST_EXPECT_TEXT(d_test_text_cstr(d_neo4j_error_name(db)),
                           d_test_text_cstr(rows[i].name));
        D_TEST_EXPECT(d_neo4j_error_message(db)[0] != '\0');
        D_TEST_EXPECT_TEXT(d_test_text_cstr(d_neo4j_error_gql_status(db)),
                           d_test_text_cstr((strstr(rows[i].said,
                                                    "gql_status"))
                                                ? "12345"
                                                : ""));
        D_TEST_EXPECT(d_tests_neo4j_hears(&server,
                                          "RUN 'X' {} {}\nPULL {n: 1000}\n"
                                          "RESET"));
    }

    return d_tests_neo4j_done(db,
                              &server);
}

/*
d_tests_neo4j_statement_records
  a statement whose records nobody wants
  Tests the following:
  - the first are asked for, so that the statement is run, and passed over; the
    rest are let go, by their number in a transaction
  - a failure among the first is the statement's
  - in a transaction, a batch that is on its way for a cursor is kept for it
*/
bool
d_tests_neo4j_statement_records(void)
{
    static const struct dj_neo4j_setting fetch[] =
    {
        { D_NEO4J_SETTING_FETCH_SIZE, 2ul, NULL }
    };
    struct dj_tests_neo4j_server server;  // filled before it is read
    struct dj_neo4j* const       db = d_tests_neo4j_open(&server,
                                                         508u,
                                                         fetch,
                                                         1u);
    struct dj_neo4j_cursor*      cursor = NULL;
    const struct dj_neo4j_value* record = NULL;
    struct dj_neo4j_summary      summary;  // filled before it is read

    D_TEST_REQUIRE(db != NULL);
    d_tests_neo4j_say(&server,
                      "SUCCESS {fields: ['x'], t_first: 4}\n"
                      "RECORD [1]\n"
                      "RECORD [2]\n"
                      "SUCCESS {has_more: true}\n"
                      "SUCCESS {type: 'rw', t_last: 5}");
    D_TEST_EXPECT(d_neo4j_exec(db,
                               "X") == 0);
    D_TEST_EXPECT(d_tests_neo4j_hears(&server,
                                      "RUN 'X' {} {}\nPULL {n: 2}\n"
                                      "DISCARD {n: -1}"));
    D_TEST_EXPECT( (d_neo4j_summary(db,
                                    &summary) == 0)            &&
                   (summary.type == D_NEO4J_QUERY_READ_WRITE)  &&
                   (summary.available_ms == 4)                 &&
                   (summary.consumed_ms == 5) );
    d_tests_neo4j_say(&server,
                      "SUCCESS {fields: ['x']}\n"
                      "RECORD [1]\n"
                      "FAILURE {neo4j_code: "
                      "'Neo.ClientError.Statement.ArithmeticError', message: "
                      "'/ by zero'}\n"
                      "SUCCESS {}");
    D_TEST_EXPECT(d_neo4j_exec(db,
                               "X") ==
                  D_NEO4J_ERROR_STATEMENT_ARITHMETIC_ERROR);
    D_TEST_EXPECT(strcmp(d_neo4j_error_message(db),
                         "/ by zero") == 0);
    D_TEST_EXPECT(d_tests_neo4j_hears(&server,
                                      "RUN 'X' {} {}\nPULL {n: 2}\nRESET"));
    d_tests_neo4j_say(&server,
                      "SUCCESS {}\n"
                      "SUCCESS {fields: ['a'], qid: 0}\n"
                      "RECORD [7]\n"
                      "SUCCESS {}\n"
                      "SUCCESS {fields: ['x'], qid: 1}\n"
                      "RECORD [1]\n"
                      "RECORD [2]\n"
                      "SUCCESS {has_more: true}\n"
                      "SUCCESS {}\n"
                      "SUCCESS {}");
    D_TEST_EXPECT(d_neo4j_begin(db) == 0);
    D_TEST_REQUIRE(d_neo4j_query_cursor(db,
                                        &cursor,
                                        "A",
                                        NULL,
                                        0u) == 0);
    D_TEST_EXPECT(d_neo4j_exec(db,
                               "X") == 0);
    D_TEST_EXPECT( (d_neo4j_cursor_next(cursor,
                                        &record) == 0)  &&
                   (record != NULL)                     &&
                   (record[0].as.integer == 7) );
    D_TEST_EXPECT(d_neo4j_cursor_close(cursor) == 0);
    D_TEST_EXPECT(d_neo4j_commit(db) == 0);
    D_TEST_EXPECT(d_tests_neo4j_hears(&server,
                                      "BEGIN {}\nRUN 'A' {} {}\nPULL {n: 2}\n"
                                      "RUN 'X' {} {}\nPULL {n: 2}\n"
                                      "DISCARD {n: -1, qid: 1}\nCOMMIT"));

    return d_tests_neo4j_done(db,
                              &server);
}

/*
d_tests_neo4j_statement_values
  a statement's single value
  Tests the following:
  - each type a value may be read as, and those it may not
  - null reads as 0, false and a NULL text
  - no record is D_DB_NOT_FOUND
  - what is not read leaves the place it would go as it was, and says why
*/
bool
d_tests_neo4j_statement_values(void)
{
    static const struct
    {
        const char* said;
        int         number;   // the result, as an integer
        int64_t     integer;
        int         real;     // as a double
        double      floating;
        int         truth;    // as a boolean
        bool        boolean;
        const char* text;     // as text, which every value is
    } rows[] =
    {
        { "null", 0, 0, 0, 0.0, 0, false, NULL },
        { "5", 0, 5, 0, 5.0, D_DB_MISMATCH, true, "5" },
        { "5.0", 0, 5, 0, 5.0, D_DB_MISMATCH, true, "5.0" },
        { "5.5", D_DB_MISMATCH, 77, 0, 5.5, D_DB_MISMATCH, true, "5.5" },
        { "true", D_DB_MISMATCH, 77, D_DB_MISMATCH, 77.0, 0, true, "true" },
        { "false", D_DB_MISMATCH, 77, D_DB_MISMATCH, 77.0, 0, false, "false" },
        { "'7'", D_DB_MISMATCH, 77, D_DB_MISMATCH, 77.0, D_DB_MISMATCH, true,
          "7" },
        { "[1, 'a']", D_DB_MISMATCH, 77, D_DB_MISMATCH, 77.0, D_DB_MISMATCH,
          true, "[1,\"a\"]" },
        { "9007199254740993", 0, 9007199254740993, D_DB_MISMATCH, 77.0,
          D_DB_MISMATCH, true, "9007199254740993" }
    };
    static const char sent[] = "RUN 'X' {} {}\nPULL {n: 1000}";
    struct dj_tests_neo4j_server server;  // filled before it is read
    struct dj_neo4j* const       db = d_tests_neo4j_open(&server,
                                                         508u,
                                                         NULL,
                                                         0u);
    int64_t                      number = 77;
    double                       real   = 77.0;
    bool                         truth  = true;
    char*                        text   = NULL;

    D_TEST_REQUIRE(db != NULL);

    for (size_t i = 0u; i < (sizeof(rows) / sizeof(rows[0])); ++i)
    {
        char said[128];  // filled before it is read

        number = 77;
        real   = 77.0;
        truth  = true;
        text   = NULL;
        snprintf(said,
                 sizeof(said),
                 "SUCCESS {fields: ['x']}\nRECORD [%s]\nSUCCESS {}",
                 rows[i].said);

        for (int j = 0; j < 4; ++j)
        {
            d_tests_neo4j_say(&server,
                              said);
        }

        const bool same =
            ( (d_neo4j_query_int64(db,
                                   &number,
                                   "X") == rows[i].number)  &&
              (number == rows[i].integer)                   &&
              (d_neo4j_query_double(db,
                                    &real,
                                    "X") == rows[i].real)   &&
              (real == rows[i].floating)                    &&
              (d_neo4j_query_bool(db,
                                  &truth,
                                  "X") == rows[i].truth)    &&
              (truth == rows[i].boolean)                    &&
              (d_neo4j_query_text(db,
                                  &text,
                                  "X") == 0) );

        if (!D_TEST_EXPECT(same))
        {
            D_TEST_NOTE("for %s: %s",
                        rows[i].said,
                        d_neo4j_error_message(db));
        }

        // a null has no text
        if (rows[i].text)
        {
            D_TEST_EXPECT_TEXT(d_test_text_cstr(text),
                               d_test_text_cstr(rows[i].text));
        }
        else
        {
            D_TEST_EXPECT(text == NULL);
        }

        d_db_free(text);

        for (int j = 0; j < 4; ++j)
        {
            D_TEST_EXPECT(d_tests_neo4j_hears(&server,
                                              sent));
        }
    }

    number = 77;
    d_tests_neo4j_say(&server,
                      "SUCCESS {fields: ['x']}\nSUCCESS {}");
    D_TEST_EXPECT(d_neo4j_query_int64(db,
                                      &number,
                                      "X") == D_DB_NOT_FOUND);
    D_TEST_EXPECT(number == 77);
    D_TEST_EXPECT(d_neo4j_error_code(db) == D_DB_NOT_FOUND);
    D_TEST_EXPECT(d_tests_neo4j_hears(&server,
                                      sent));
    d_tests_neo4j_say(&server,
                      "SUCCESS {fields: ['x']}\nRECORD ['a']\nSUCCESS {}");
    D_TEST_EXPECT(d_neo4j_query_int64(db,
                                      &number,
                                      "X") == D_DB_MISMATCH);
    D_TEST_EXPECT(strstr(d_neo4j_error_message(db),
                         "String") != NULL);
    D_TEST_EXPECT(d_tests_neo4j_hears(&server,
                                      sent));
    D_TEST_EXPECT(d_neo4j_query_int64(db,
                                      NULL,
                                      "X") == D_DB_INVALID_ARGUMENT);
    D_TEST_EXPECT(d_neo4j_query_double(db,
                                       NULL,
                                       "X") == D_DB_INVALID_ARGUMENT);
    D_TEST_EXPECT(d_neo4j_query_bool(db,
                                     NULL,
                                     "X") == D_DB_INVALID_ARGUMENT);
    D_TEST_EXPECT(d_neo4j_query_text(db,
                                     NULL,
                                     "X") == D_DB_INVALID_ARGUMENT);
    D_TEST_EXPECT(d_neo4j_query_rows(db,
                                     NULL,
                                     "X") == D_DB_INVALID_ARGUMENT);
    D_TEST_EXPECT(d_neo4j_query_int64(db,
                                      &number,
                                      NULL) ==
                  D_DB_INVALID_ARGUMENT);

    return d_tests_neo4j_done(db,
                              &server);
}

/*
d_tests_neo4j_statement_values_rest
  what follows a single value
  Tests the following:
  - the first column of the first record, whatever else there is
  - records on their way are passed over, and those not asked for let go
  - a statement that fails after its first record gives no value; one that goes
    well leaves no failure behind
  - the summary is the whole statement's
*/
bool
d_tests_neo4j_statement_values_rest(void)
{
    static const struct dj_neo4j_setting fetch[] =
    {
        { D_NEO4J_SETTING_FETCH_SIZE, 2ul, NULL }
    };
    struct dj_tests_neo4j_server server;  // filled before it is read
    struct dj_neo4j* const       db = d_tests_neo4j_open(&server,
                                                         508u,
                                                         fetch,
                                                         1u);
    struct dj_neo4j_summary      summary;  // filled before it is read
    int64_t                      number = 77;
    char*                        text   = NULL;

    D_TEST_REQUIRE(db != NULL);
    d_tests_neo4j_say(&server,
                      "SUCCESS {fields: ['x', 'y']}\n"
                      "RECORD [1, 'a']\n"
                      "RECORD [2, 'b']\n"
                      "SUCCESS {has_more: true}\n"
                      "SUCCESS {type: 'r', t_last: 3}");
    D_TEST_EXPECT(d_neo4j_query_int64(db,
                                      &number,
                                      "X") == 0);
    D_TEST_EXPECT(number == 1);
    D_TEST_EXPECT(d_tests_neo4j_hears(&server,
                                      "RUN 'X' {} {}\nPULL {n: 2}\n"
                                      "DISCARD {n: -1}"));
    D_TEST_EXPECT( (d_neo4j_summary(db,
                                    &summary) == 0) &&
                   (summary.consumed_ms == 3) );
    d_tests_neo4j_say(&server,
                      "SUCCESS {fields: ['x']}\n"
                      "RECORD ['a']\n"
                      "SUCCESS {}");
    D_TEST_EXPECT( (d_neo4j_query_text(db,
                                       &text,
                                       "X") == 0) &&
                   (text != NULL) );
    D_TEST_EXPECT(d_neo4j_error_code(db) == 0);
    d_db_free(text);
    text = NULL;
    (void)d_tests_neo4j_heard(&server);
    (void)d_tests_neo4j_heard(&server);

    number = 77;
    d_tests_neo4j_say(&server,
                      "SUCCESS {fields: ['x']}\n"
                      "RECORD [1]\n"
                      "FAILURE {code: "
                      "'Neo.ClientError.Statement.ArithmeticError', message: "
                      "'/ by zero'}\n"
                      "SUCCESS {}");
    D_TEST_EXPECT(d_neo4j_query_int64(db,
                                      &number,
                                      "X") ==
                  D_NEO4J_ERROR_STATEMENT_ARITHMETIC_ERROR);
    D_TEST_EXPECT(number == 77);
    D_TEST_EXPECT(strcmp(d_neo4j_error_message(db),
                         "/ by zero") == 0);
    D_TEST_EXPECT(d_tests_neo4j_hears(&server,
                                      "RUN 'X' {} {}\nPULL {n: 2}\nRESET"));
    d_tests_neo4j_say(&server,
                      "SUCCESS {fields: ['x']}\n"
                      "RECORD ['a']\n"
                      "FAILURE {code: "
                      "'Neo.ClientError.Statement.ArithmeticError', message: "
                      "'/ by zero'}\n"
                      "SUCCESS {}");
    D_TEST_EXPECT(d_neo4j_query_text(db,
                                     &text,
                                     "X") ==
                  D_NEO4J_ERROR_STATEMENT_ARITHMETIC_ERROR);
    D_TEST_EXPECT(text == NULL);
    D_TEST_EXPECT(d_tests_neo4j_hears(&server,
                                      "RUN 'X' {} {}\nPULL {n: 2}\nRESET"));

    return d_tests_neo4j_done(db,
                              &server);
}

/*
d_tests_neo4j_statement_rows
  a whole result, over as many batches as it takes
  Tests the following:
  - each value as db_common.h's, a NULL among them, in its place
  - each column's name, its type and Neo4j's name for it
  - a column of more than one type, and one of nothing but nulls, have neither
  - a result without records has its columns, and one without columns nothing
*/
bool
d_tests_neo4j_statement_rows(void)
{
    static const struct dj_neo4j_setting fetch[] =
    {
        { D_NEO4J_SETTING_FETCH_SIZE, 1ul, NULL }
    };
    static const struct
    {
        const char*     name;
        enum dj_db_type type;
        const char*     type_name;
    } columns[] =
    {
        { "b", D_DB_TYPE_BOOLEAN,        "Boolean" },
        { "i", D_DB_TYPE_BIG_INTEGER,    "Integer" },
        { "f", D_DB_TYPE_FLOATING_POINT, "Float"   },
        { "s", D_DB_TYPE_STRING,         "String"  },
        { "y", D_DB_TYPE_BINARY,         "Bytes"   },
        { "m", D_DB_TYPE_NONE,           ""        },
        { "n", D_DB_TYPE_NONE,           ""        }
    };
    struct dj_tests_neo4j_server server;  // filled before it is read
    struct dj_neo4j* const       db = d_tests_neo4j_open(&server,
                                                         508u,
                                                         fetch,
                                                         1u);
    struct dj_db_rows            rows = { 0u, 0u, NULL, NULL };

    D_TEST_REQUIRE(db != NULL);
    d_tests_neo4j_say(&server,
                      "SUCCESS {fields: ['b', 'i', 'f', 's', 'y', 'm', 'n']}\n"
                      "RECORD [true, -1, 0.5, 'a', #0001, 1, null]\n"
                      "SUCCESS {has_more: true}\n"
                      "RECORD [null, 2, null, '', #, 'x', null]\n"
                      "SUCCESS {has_more: false, type: 'r'}");
    D_TEST_REQUIRE(d_neo4j_query_rows(db,
                                      &rows,
                                      "X") == 0);
    D_TEST_EXPECT(d_tests_neo4j_hears(&server,
                                      "RUN 'X' {} {}\nPULL {n: 1}\n"
                                      "PULL {n: 1}"));
    D_TEST_REQUIRE( (rows.column_count == 7u) &&
                    (rows.row_count == 2u) );

    for (size_t i = 0u; i < 7u; ++i)
    {
        D_TEST_EXPECT(strcmp(rows.columns[i].name,
                             columns[i].name) == 0);
        D_TEST_EXPECT(rows.columns[i].type == columns[i].type);
        D_TEST_EXPECT(strcmp(rows.columns[i].type_name,
                             columns[i].type_name) == 0);
    }

    const struct dj_db_value* const first  = d_db_rows_value(&rows,
                                                             0u,
                                                             0u);
    const struct dj_db_value* const second = d_db_rows_value(&rows,
                                                             1u,
                                                             0u);

    D_TEST_EXPECT( (first[0].type == D_DB_VALUE_INTEGER) &&
                   (first[0].as.integer == 1) );
    D_TEST_EXPECT( (first[1].type == D_DB_VALUE_INTEGER) &&
                   (first[1].as.integer == -1) );
    D_TEST_EXPECT( (first[2].type == D_DB_VALUE_REAL) &&
                   (first[2].as.real == 0.5) );
    D_TEST_EXPECT( (first[3].type == D_DB_VALUE_TEXT) &&
                   (strcmp(first[3].as.text,
                           "a") == 0) );
    D_TEST_EXPECT( (first[4].type == D_DB_VALUE_BLOB)  &&
                   (first[4].size == 2u)               &&
                   (memcmp(first[4].as.blob,
                           "\0\1",
                           2u) == 0) );
    D_TEST_EXPECT( (first[5].type == D_DB_VALUE_INTEGER) &&
                   (first[6].type == D_DB_VALUE_NULL) );
    D_TEST_EXPECT( (second[0].type == D_DB_VALUE_NULL) &&
                   (second[2].type == D_DB_VALUE_NULL) );
    D_TEST_EXPECT( (second[3].type == D_DB_VALUE_TEXT) &&
                   (second[3].size == 0u) );
    D_TEST_EXPECT( (second[4].type == D_DB_VALUE_BLOB) &&
                   (second[4].size == 0u) );
    D_TEST_EXPECT( (second[5].type == D_DB_VALUE_TEXT) &&
                   (strcmp(second[5].as.text,
                           "x") == 0) );
    d_db_rows_free(&rows);

    d_tests_neo4j_say(&server,
                      "SUCCESS {fields: ['a']}\nSUCCESS {}");
    D_TEST_REQUIRE(d_neo4j_query_rows(db,
                                      &rows,
                                      "X") == 0);
    D_TEST_EXPECT( (rows.column_count == 1u)  &&
                   (rows.row_count == 0u)     &&
                   (strcmp(rows.columns[0].name,
                           "a") == 0) );
    d_db_rows_free(&rows);
    d_tests_neo4j_say(&server,
                      "SUCCESS {fields: []}\nSUCCESS {}");
    D_TEST_REQUIRE(d_neo4j_query_rows(db,
                                      &rows,
                                      "X") == 0);
    D_TEST_EXPECT( (rows.column_count == 0u) &&
                   (rows.row_count == 0u) );
    d_db_rows_free(&rows);
    D_TEST_EXPECT(d_tests_neo4j_hears(&server,
                                      "RUN 'X' {} {}\nPULL {n: 1}\n"
                                      "RUN 'X' {} {}\nPULL {n: 1}"));

    return d_tests_neo4j_done(db,
                              &server);
}

/*
d_tests_neo4j_statement_rows_types
  the types that rows hold as text
  Tests the following:
  - each of Neo4j's own types: its type in db_common.h's words, its name, and
    its text
  - a failure while the records are made gives no rows
*/
bool
d_tests_neo4j_statement_rows_types(void)
{
    static const struct
    {
        const char*     said;
        enum dj_db_type type;
        const char*     type_name;
        const char*     text;
    } types[] =
    {
        { "D(0)", D_DB_TYPE_DATE, "Date", "1970-01-01" },
        { "T(0, 3600)", D_DB_TYPE_TIME, "ZonedTime", "00:00:00+01:00" },
        { "t(0)", D_DB_TYPE_TIME, "LocalTime", "00:00:00" },
        { "d(0, 0)", D_DB_TYPE_DATETIME, "LocalDateTime",
          "1970-01-01T00:00:00" },
        { "I(0, 0, 0)", D_DB_TYPE_TIMESTAMP, "ZonedDateTime",
          "1970-01-01T00:00:00Z" },
        { "E(0, 1, 0, 0)", D_DB_TYPE_STRING, "Duration", "P1D" },
        { "X(7203, 1.0, 2.0)", D_DB_TYPE_STRING, "Point",
          "SRID=7203;POINT (1.0 2.0)" },
        { "[1]", D_DB_TYPE_JSON, "List", "[1]" },
        { "{a: 1}", D_DB_TYPE_JSON, "Map", "{\"a\":1}" },
        { "N(1, ['A'], {}, '4:1')", D_DB_TYPE_JSON, "Node",
          "{\"elementId\":\"4:1\",\"labels\":[\"A\"],\"properties\":{}}" },
        { "V(#C8, #0102)", D_DB_TYPE_JSON, "Vector", "[1,2]" },
        { "uuid#000102030405060708090A0B0C0D0E0F", D_DB_TYPE_UUID, "UUID",
          "00010203-0405-0607-0809-0a0b0c0d0e0f" }
    };
    struct dj_tests_neo4j_server server;  // filled before it is read
    struct dj_neo4j* const       db = d_tests_neo4j_open(&server,
                                                         601u,
                                                         NULL,
                                                         0u);
    struct dj_db_rows            rows = { 0u, 0u, NULL, NULL };

    D_TEST_REQUIRE(db != NULL);

    for (size_t i = 0u; i < (sizeof(types) / sizeof(types[0])); ++i)
    {
        char said[128];  // filled before it is read

        snprintf(said,
                 sizeof(said),
                 "SUCCESS {fields: ['x']}\nRECORD [%s]\nRECORD [null]\n"
                 "SUCCESS {}",
                 types[i].said);
        d_tests_neo4j_say(&server,
                          said);
        D_TEST_REQUIRE(d_neo4j_query_rows(db,
                                          &rows,
                                          "X") == 0);
        D_TEST_REQUIRE( (rows.row_count == 2u) &&
                        (rows.values[0].type == D_DB_VALUE_TEXT) );
        D_TEST_EXPECT(rows.columns[0].type == types[i].type);
        D_TEST_EXPECT_TEXT(d_test_text_cstr(rows.columns[0].type_name),
                           d_test_text_cstr(types[i].type_name));
        D_TEST_EXPECT_TEXT(d_test_text_cstr(rows.values[0].as.text),
                           d_test_text_cstr(types[i].text));
        d_db_rows_free(&rows);
        D_TEST_EXPECT(d_tests_neo4j_hears(&server,
                                          "RUN 'X' {} {}\nPULL {n: 1000}"));
    }

    rows.row_count = 9u;
    d_tests_neo4j_say(&server,
                      "SUCCESS {fields: ['x']}\n"
                      "RECORD [1]\n"
                      "FAILURE {neo4j_code: "
                      "'Neo.TransientError.Transaction.Interrupted', message: "
                      "'a'}\n"
                      "SUCCESS {}");
    D_TEST_EXPECT(d_neo4j_query_rows(db,
                                     &rows,
                                     "X") ==
                  D_NEO4J_ERROR_TRANSACTION_INTERRUPTED);
    D_TEST_EXPECT(rows.row_count == 9u);
    D_TEST_EXPECT(d_tests_neo4j_hears(&server,
                                      "RUN 'X' {} {}\nPULL {n: 1000}\nRESET"));

    return d_tests_neo4j_done(db,
                              &server);
}

/*
d_tests_neo4j_statement_formats
  statements built from formats
  Tests the following:
  - names and texts quoted, numbers as they are, a NULL as null, a dollar sign
    left a parameter's
  - each function that takes one
  - a conversion the dialect does not have, and a NULL format, send nothing
*/
bool
d_tests_neo4j_statement_formats(void)
{
    struct dj_tests_neo4j_server server;  // filled before it is read
    struct dj_neo4j* const       db = d_tests_neo4j_open(&server,
                                                         508u,
                                                         NULL,
                                                         0u);
    struct dj_db_rows            rows   = { 0u, 0u, NULL, NULL };
    int64_t                      number = 0;
    double                       real   = 0.0;
    bool                         truth  = false;
    char*                        text   = NULL;

    D_TEST_REQUIRE(db != NULL);
    d_tests_neo4j_say(&server,
                      "SUCCESS {fields: []}\nSUCCESS {}");
    D_TEST_EXPECT(d_neo4j_execf(db,
                                "CREATE (:%I {a: %Q, b: %d, c: %Q, d: $d, "
                                "e: %g})",
                                "a`b",
                                "it's",
                                -5,
                                (char*)NULL,
                                0.5) == 0);
    D_TEST_EXPECT(
        d_tests_neo4j_hears(&server,
                            "RUN 'CREATE (:`a``b` {a: \\'it\\\\\\'s\\'"
                            ", b: -5, c: NULL, d: $d, e: 0.5})' {} "
                            "{}\nPULL {n: 1000}"));
    d_tests_neo4j_say(&server,
                      "SUCCESS {fields: ['x']}\nRECORD [1]\nSUCCESS {}\n"
                      "SUCCESS {fields: ['x']}\nRECORD [1.5]\nSUCCESS {}\n"
                      "SUCCESS {fields: ['x']}\nRECORD [true]\nSUCCESS {}\n"
                      "SUCCESS {fields: ['x']}\nRECORD ['a']\nSUCCESS {}\n"
                      "SUCCESS {fields: ['x']}\nRECORD [1]\nSUCCESS {}");
    D_TEST_EXPECT( (d_neo4j_query_int64f(db,
                                         &number,
                                         "A%d",
                                         1) == 0) &&
                   (number == 1) );
    D_TEST_EXPECT( (d_neo4j_query_doublef(db,
                                          &real,
                                          "A%d",
                                          2) == 0) &&
                   (real == 1.5) );
    D_TEST_EXPECT( (d_neo4j_query_boolf(db,
                                        &truth,
                                        "A%d",
                                        3) == 0) &&
                   (truth) );
    D_TEST_EXPECT( (d_neo4j_query_textf(db,
                                        &text,
                                        "A%d",
                                        4) == 0)  &&
                   (text)                         &&
                   (strcmp(text,
                           "a") == 0) );
    D_TEST_EXPECT( (d_neo4j_query_rowsf(db,
                                        &rows,
                                        "A%d",
                                        5) == 0) &&
                   (rows.row_count == 1u) );
    d_db_free(text);
    d_db_rows_free(&rows);

    for (int i = 1; i <= 5; ++i)
    {
        char sent[64];  // filled before it is read

        snprintf(sent,
                 sizeof(sent),
                 "RUN 'A%d' {} {}\nPULL {n: 1000}",
                 i);
        D_TEST_EXPECT(d_tests_neo4j_hears(&server,
                                          sent));
    }

    D_TEST_EXPECT(d_neo4j_execf(db,
                                "%y") == D_DB_INVALID_ARGUMENT);
    D_TEST_EXPECT(d_neo4j_execf(db,
                                NULL) == D_DB_INVALID_ARGUMENT);
    D_TEST_EXPECT(d_neo4j_query_int64f(db,
                                       &number,
                                       "%y") ==
                  D_DB_INVALID_ARGUMENT);
    D_TEST_EXPECT(d_neo4j_query_rowsf(db,
                                      &rows,
                                      "%y") ==
                  D_DB_INVALID_ARGUMENT);
    D_TEST_EXPECT(d_neo4j_error_message(db)[0] != '\0');

    return d_tests_neo4j_done(db,
                              &server);
}

/*
d_tests_neo4j_statement_protocol
  a server that breaks the protocol
  Tests the following:
  - a message of no server's, one without its map, an answer that is no answer,
    a request ignored for no reason, a statement whose columns are not named
  - each ends the connection, and says so
  - so does anything after a failure but the pending request ignored and the
    RESET answered; what is told is the failure
*/
bool
d_tests_neo4j_statement_protocol(void)
{
    static const char* const said[] =
    {
        "B1 01 A0", "B0 70", "B2 70 A0 A0", "B1 70 90", "B1 70 A1 81 61",
        "B1 71 90", "B0 7E", "B1 70 A0", "B1 70 A1 86 66 69 65 6C 64 73 01",
        "A0", "01", "B1 7F 01", "B1 70 A0 00",
        "B1 70 A1 86 66 69 65 6C 64 73 91 01 00",
        "B1 71 A1 86 66 69 65 6C 64 73 90", "B1 7E A1 86 66 69 65 6C 64 73 90",
        "B1 01 A1 86 66 69 65 6C 64 73 90"
    };
    static const char* const resets[] =
    {
        "SUCCESS {}", "RECORD [1]\nSUCCESS {}", "IGNORED\nIGNORED",
        "IGNORED\nFAILURE {code: 'a', message: 'b'}"
    };
    struct dj_tests_neo4j_server server;  // filled before it is read
    struct dj_neo4j_cursor*      cursor = NULL;

    for (size_t i = 0u; i < (sizeof(said) / sizeof(said[0])); ++i)
    {
        struct dj_neo4j* const db = d_tests_neo4j_open(&server,
                                                       508u,
                                                       NULL,
                                                       0u);

        D_TEST_REQUIRE(db != NULL);
        d_tests_neo4j_say_message(&server,
                                  said[i],
                                  65535u);

        const int result = d_neo4j_query_cursor(db,
                                                &cursor,
                                                "X",
                                                NULL,
                                                0u);

        if (!D_TEST_EXPECT( (result == D_NEO4J_LAYER_PROTOCOL)  &&
                            (cursor == NULL)                    &&
                            (!d_neo4j_is_open(db)) ))
        {
            D_TEST_NOTE("for %s: %d",
                        said[i],
                        result);
        }

        D_TEST_EXPECT(strstr(d_neo4j_error_message(db),
                             "protocol") != NULL);
        (void)d_neo4j_close(db);
        d_tests_neo4j_server_free(&server);
    }

    // the statement runs, and then the server ignores the request for records,
    // says their end without its map, or sends one that is none and hangs up
    for (size_t i = 0u; i < 3u; ++i)
    {
        struct dj_neo4j* const db = d_tests_neo4j_open(&server,
                                                       508u,
                                                       NULL,
                                                       0u);

        D_TEST_REQUIRE(db != NULL);
        d_tests_neo4j_say(&server,
                          "SUCCESS {fields: []}");
        d_tests_neo4j_say_message(&server,
                                  (i == 0u)   ? "B0 7E"
                                  : (i == 1u) ? "B1 70 90"
                                              : "B1 71 A0",
                                  65535u);
        D_TEST_EXPECT(d_neo4j_exec(db,
                                   "X") ==
                      ((i < 2u) ? (int)D_NEO4J_LAYER_PROTOCOL
                                : (int)D_NEO4J_LAYER_NET +
                                      (int)D_NET_ERROR_CLOSED));
        D_TEST_EXPECT(!d_neo4j_is_open(db));

        // and hears nothing more, not even a goodbye
        D_TEST_EXPECT(d_tests_neo4j_hears(&server,
                                          "RUN 'X' {} {}\nPULL {n: 1000}"));
        D_TEST_EXPECT(d_tests_neo4j_heard(&server)[0] == '\0');
        (void)d_neo4j_close(db);
        d_tests_neo4j_server_free(&server);
    }

    // the statement's own failure is what is told
    for (size_t i = 0u; i < (sizeof(resets) / sizeof(resets[0])); ++i)
    {
        struct dj_neo4j* const db = d_tests_neo4j_open(&server,
                                                       508u,
                                                       NULL,
                                                       0u);

        D_TEST_REQUIRE(db != NULL);
        d_tests_neo4j_say(&server,
                          "FAILURE {code: 'Neo.ClientError.Statement."
                          "SyntaxError', message: 'no'}");
        d_tests_neo4j_say(&server,
                          resets[i]);

        if (!D_TEST_EXPECT( (d_neo4j_exec(db,
                                          "X") ==
                             D_NEO4J_ERROR_STATEMENT_SYNTAX_ERROR)  &&
                            (strcmp(d_neo4j_error_message(db),
                                    "no") == 0)                     &&
                            (!d_neo4j_is_open(db)) ))
        {
            D_TEST_NOTE("for %s",
                        resets[i]);
        }

        (void)d_neo4j_close(db);
        d_tests_neo4j_server_free(&server);
    }

    return true;
}

/*
d_tests_neo4j_statement_lost
  a connection that goes while a statement runs
  Tests the following:
  - the server's end, at every byte of its answers; a reset; a request that
    cannot be sent
  - each is net's failure, and the next call's is D_NEO4J_LAYER_CLOSED
*/
bool
d_tests_neo4j_statement_lost(void)
{
    struct dj_tests_neo4j_server server;  // filled before it is read
    struct dj_db_rows            rows  = { 0u, 0u, NULL, NULL };
    size_t                       whole = 1u;

    for (size_t cut = 0u; cut < whole; ++cut)
    {
        struct dj_neo4j* const db = d_tests_neo4j_open(&server,
                                                       508u,
                                                       NULL,
                                                       0u);

        D_TEST_REQUIRE(db != NULL);

        const size_t start = server.says.size;

        d_tests_neo4j_say(&server,
                          "SUCCESS {fields: ['x']}\nRECORD [1]\nSUCCESS {}");
        whole            = server.says.size - start;
        server.says.size = start + cut;
        server.ending    = (cut % 2u == 0u) ? D_NET_OK
                                            : D_NET_ERROR_CONNECTION_RESET;

        const int result = d_neo4j_query_rows(db,
                                              &rows,
                                              "X");
        const int want   = D_NEO4J_LAYER_NET +
                           ((cut % 2u == 0u)
                                ? (int)D_NET_ERROR_CLOSED
                                : (int)D_NET_ERROR_CONNECTION_RESET);

        if (!D_TEST_EXPECT(result == want))
        {
            D_TEST_NOTE("cut at %lu: %d",
                        (unsigned long)cut,
                        result);
        }

        D_TEST_EXPECT(!d_neo4j_is_open(db));
        D_TEST_EXPECT(d_neo4j_exec(db,
                                   "X") == D_NEO4J_LAYER_CLOSED);
        D_TEST_EXPECT(d_neo4j_ping(db) == D_NEO4J_LAYER_CLOSED);
        D_TEST_EXPECT(d_neo4j_begin(db) == D_NEO4J_LAYER_CLOSED);
        (void)d_neo4j_close(db);
        d_tests_neo4j_server_free(&server);
    }

    struct dj_neo4j* const db = d_tests_neo4j_open(&server,
                                                   508u,
                                                   NULL,
                                                   0u);

    D_TEST_REQUIRE(db != NULL);
    server.limit = server.heard.size + 1u;
    D_TEST_EXPECT(d_neo4j_exec(db,
                               "X") ==
                  (D_NEO4J_LAYER_NET + D_NET_ERROR_CONNECTION_RESET));
    D_TEST_EXPECT(!d_neo4j_is_open(db));
    (void)d_neo4j_close(db);
    d_tests_neo4j_server_free(&server);

    return true;
}
