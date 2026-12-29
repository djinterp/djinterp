/*******************************************************************************
* djinterp [db]                                              neo4j_stubs_tests.c
*
* The Neo4j layer built without its client (D_CFG_NEO4J 0): every function
* answers as such a build must, D_DB_UNSUPPORTED, or false, 0, "" or NULL where
* it cannot fail; it writes the answers it promises even on failure (no handle,
* no cursor, no record), and leaves every other output alone. The functions that
* read results, make values and quote need no server and work as they always do.
* Building and linking it at all proves that the stubs need neither net nor TLS.
*
*
* requires:  C17
* path:      /tests/djinterp/modules/db/c/neo4j/neo4j_stubs_tests.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.24
*                                                            revised: 2026.12.28
*******************************************************************************/
#include "./neo4j_stubs_tests.h"  // corresponding header
// std
#include <string.h>  // memset, strcmp, strstr
// djinterp
#include "../../../../../../inc/djinterp/modules/db/c/neo4j/neo4j.h"  // under test
// re_std
#include "../../../../../../inc/re_std/c/cstdint/dstdint.h"  // int64_t


//==============================================================================
// HARNESS
//==============================================================================

// dj_internal_tests_neo4j_stubs_marker
//   object: whose address stands in for a handle, a cursor and a connection,
// which this build can never make; the stubs never look behind it.
static int dj_internal_tests_neo4j_stubs_marker = 0;

/**
 * @brief The marker, as a handle.
 *
 * @return the handle, not to be looked behind.
 */
static
struct dj_neo4j*
d_internal_tests_neo4j_stubs_handle(void)
{
    return (struct dj_neo4j*)(void*)&dj_internal_tests_neo4j_stubs_marker;
}

/**
 * @brief The marker, as a cursor.
 *
 * @return the cursor, not to be looked behind.
 */
static
struct dj_neo4j_cursor*
d_internal_tests_neo4j_stubs_cursor(void)
{
    return (struct dj_neo4j_cursor*)(void*)
               &dj_internal_tests_neo4j_stubs_marker;
}

/**
 * @brief Whether an object is as it was filled: every byte 0x5A.
 *
 * @param[in] _object  the object.
 * @param[in] _size    its size.
 * @return `true` if it is.
 */
static
bool
d_internal_tests_neo4j_stubs_untouched(
    const void* _object,
    size_t      _size
)
{
    const unsigned char* const bytes = (const unsigned char*)_object;

    for (size_t i = 0u; i < _size; ++i)
    {
        if (bytes[i] != 0x5Au)
        {
            return false;
        }
    }

    return true;
}


//==============================================================================
// RESULTS AND VALUES
//==============================================================================

/*
d_tests_neo4j_stubs_results
  results, which need no server
  Tests the following:
  - a code of the server's by its name and back, its kind, whether it may pass
  - what this build cannot do is said in its own words, and net's and TLS's
    failures, which it never meets, have words too
*/
bool
d_tests_neo4j_stubs_results(void)
{
    const int deadlock = D_NEO4J_ERROR_TRANSACTION_DEADLOCK_DETECTED;

    D_TEST_EXPECT(d_neo4j_result_from_name(d_neo4j_result_name(deadlock)) ==
                  deadlock);
    D_TEST_EXPECT(d_neo4j_kind(deadlock) == D_DB_VENDOR_KIND_BUSY);
    D_TEST_EXPECT(d_neo4j_result_is_transient(deadlock));
    D_TEST_EXPECT(d_neo4j_result_is_server(deadlock));
    D_TEST_EXPECT(!d_neo4j_result_is_connection(deadlock));
    D_TEST_EXPECT(strstr(d_neo4j_result_message(D_DB_UNSUPPORTED),
                         "no sockets") != NULL);
    D_TEST_EXPECT(strcmp(d_neo4j_result_message(0),
                         d_db_status_message(0)) == 0);
    D_TEST_EXPECT(strstr(d_neo4j_result_message(D_NEO4J_LAYER_NET + 1),
                         "network") != NULL);
    D_TEST_EXPECT(strstr(d_neo4j_result_message(D_NEO4J_LAYER_TLS + 1),
                         "TLS") != NULL);

    for (int result = D_NEO4J_LAYER_NO_MEMORY; result < 44000; result += 13)
    {
        D_TEST_REQUIRE(d_neo4j_result_message(result)[0] != '\0');
    }

    return true;
}

/*
d_tests_neo4j_stubs_values
  values, which need no server
  Tests the following:
  - a map of a list, a date and a point: found, compared, copied, written
  - a date's days, both ways
*/
bool
d_tests_neo4j_stubs_values(void)
{
    const struct dj_neo4j_value items[2]   = { d_neo4j_value_integer(1),
                                               d_neo4j_value_float(0.5) };
    const struct dj_neo4j_entry entries[3] =
    {
        { "a", d_neo4j_value_list(items,
                                  2u)       },
        { "d", d_neo4j_value_date(20811)           },
        { "p", d_neo4j_value_point(7203,
                                   1.0,
                                   2.0) }
    };
    const struct dj_neo4j_value value = d_neo4j_value_map(entries,
                                                          3u);
    struct dj_neo4j_value*      copy  = NULL;
    char*                       json  = NULL;
    int64_t                     year  = 0;
    int                         month = 0;
    int                         day   = 0;

    D_TEST_REQUIRE(d_neo4j_value_copy(&value,
                                      &copy) == 0);
    D_TEST_EXPECT(d_neo4j_value_equal(&value,
                                      copy));
    D_TEST_EXPECT(d_neo4j_value_find(copy,
                                     "d")->as.days == 20811);
    D_TEST_EXPECT(d_neo4j_value_to_json(copy,
                                        &json) == 0);
    D_TEST_EXPECT_TEXT(d_test_text_cstr(json),
                       d_test_text_cstr("{\"a\":[1,0.5],\"d\":\"2026-12-24\","
                                        "\"p\":\"SRID=7203;"
                                        "POINT (1.0 2.0)\"}"));
    d_db_free(json);
    d_db_free(copy);
    d_neo4j_date_from_days(20811,
                           &year,
                           &month,
                           &day);
    D_TEST_EXPECT( (year == 2026)  &&
                   (month == 12)   &&
                   (day == 24) );
    D_TEST_EXPECT(d_neo4j_days_from_date(2026,
                                         12,
                                         24) == 20811);

    return true;
}

/*
d_tests_neo4j_stubs_quoting
  quoting, which needs no server
  Tests the following:
  - a name and a text, each with what would end it
*/
bool
d_tests_neo4j_stubs_quoting(void)
{
    char* const name = d_neo4j_quote_identifier("a`b");
    char* const text = d_neo4j_quote_literal("it's");

    D_TEST_EXPECT_TEXT(d_test_text_cstr(name),
                       d_test_text_cstr("`a``b`"));
    D_TEST_EXPECT_TEXT(d_test_text_cstr(text),
                       d_test_text_cstr("'it\\'s'"));
    d_db_free(name);
    d_db_free(text);

    return true;
}


//==============================================================================
// CALLS
//==============================================================================

/*
d_tests_neo4j_stubs_connections
  connecting
  Tests the following:
  - each way of it is D_DB_UNSUPPORTED, and gives no handle and the reason
  - closing nothing is done
*/
bool
d_tests_neo4j_stubs_connections(void)
{
    struct dj_neo4j* db  = d_internal_tests_neo4j_stubs_handle();
    char*            why = NULL;

    D_TEST_EXPECT(d_neo4j_connect(NULL,
                                  &db) == D_DB_UNSUPPORTED);
    D_TEST_EXPECT(db == NULL);
    db = d_internal_tests_neo4j_stubs_handle();
    D_TEST_EXPECT(d_neo4j_connect_uri("bolt://localhost",
                                      &db) ==
                  D_DB_UNSUPPORTED);
    D_TEST_EXPECT(db == NULL);
    db = d_internal_tests_neo4j_stubs_handle();
    D_TEST_EXPECT(d_neo4j_connect_with(NULL,
                                       NULL,
                                       0u,
                                       &db,
                                       &why) ==
                  D_DB_UNSUPPORTED);
    D_TEST_EXPECT( (db == NULL)   &&
                   (why != NULL)  &&
                   (strcmp(why,
                           d_neo4j_result_message(D_DB_UNSUPPORTED)) ==
                        0) );
    d_db_free(why);
    why = NULL;
    db  = d_internal_tests_neo4j_stubs_handle();
    D_TEST_EXPECT(d_neo4j_adopt(NULL,
                                false,
                                NULL,
                                NULL,
                                0u,
                                &db,
                                &why) ==
                  D_DB_UNSUPPORTED);
    D_TEST_EXPECT( (db == NULL) &&
                   (why != NULL) );
    d_db_free(why);
    D_TEST_EXPECT(d_neo4j_connect(NULL,
                                  NULL) == D_DB_UNSUPPORTED);
    D_TEST_EXPECT(d_neo4j_close(NULL) == 0);
    D_TEST_EXPECT(d_neo4j_close(d_internal_tests_neo4j_stubs_handle()) == 0);

    return true;
}

/*
d_tests_neo4j_stubs_handles
  what a handle is asked
  Tests the following:
  - nothing is open, known, or gone wrong
  - what would be done is D_DB_UNSUPPORTED
*/
bool
d_tests_neo4j_stubs_handles(void)
{
    struct dj_neo4j* const db = d_internal_tests_neo4j_stubs_handle();

    D_TEST_EXPECT(!d_neo4j_is_open(db));
    D_TEST_EXPECT(d_neo4j_ping(db) == D_DB_UNSUPPORTED);
    D_TEST_EXPECT(d_neo4j_reconnect(db) == D_DB_UNSUPPORTED);
    D_TEST_EXPECT(d_neo4j_use(db,
                              "a") == D_DB_UNSUPPORTED);
    D_TEST_EXPECT(d_neo4j_database(db)[0] == '\0');
    D_TEST_EXPECT(d_neo4j_bookmark(db)[0] == '\0');
    D_TEST_EXPECT(d_neo4j_set_bookmarks(db,
                                        NULL,
                                        0u) == D_DB_UNSUPPORTED);
    D_TEST_EXPECT(d_neo4j_server_agent(db)[0] == '\0');
    D_TEST_EXPECT(d_neo4j_server_version(db)[0] == '\0');
    D_TEST_EXPECT(d_neo4j_server_version_number(db) == 0ul);
    D_TEST_EXPECT(!d_neo4j_server_at_least(db,
                                           0u,
                                           0u,
                                           0u));
    D_TEST_EXPECT(d_neo4j_bolt_version(db) == 0u);
    D_TEST_EXPECT(d_neo4j_connection_id(db)[0] == '\0');
    D_TEST_EXPECT(!d_neo4j_supports(db,
                                    D_NEO4J_FEATURE_NOTIFICATIONS));
    D_TEST_EXPECT(d_neo4j_error_code(db) == 0);
    D_TEST_EXPECT(d_neo4j_error_message(db)[0] == '\0');
    D_TEST_EXPECT(d_neo4j_error_name(db)[0] == '\0');
    D_TEST_EXPECT(d_neo4j_error_gql_status(db)[0] == '\0');

    return true;
}

/*
d_tests_neo4j_stubs_statements
  running statements
  Tests the following:
  - each form is D_DB_UNSUPPORTED
  - a value, rows and a summary are left as they were
*/
bool
d_tests_neo4j_stubs_statements(void)
{
    struct dj_neo4j* const  db     = d_internal_tests_neo4j_stubs_handle();
    int64_t                 number = 77;
    double                  real   = 77.0;
    bool                    truth  = true;
    char*                   text   = NULL;
    struct dj_db_rows       rows;     // filled before it is read
    struct dj_neo4j_summary summary;  // filled before it is read

    memset(&rows,
           0x5A,
           sizeof(rows));
    memset(&summary,
           0x5A,
           sizeof(summary));
    D_TEST_EXPECT(d_neo4j_exec(db,
                               "X") == D_DB_UNSUPPORTED);
    D_TEST_EXPECT(d_neo4j_execf(db,
                                "X%d",
                                1) == D_DB_UNSUPPORTED);
    D_TEST_EXPECT(d_neo4j_exec_params(db,
                                      "X",
                                      NULL,
                                      0u) == D_DB_UNSUPPORTED);
    D_TEST_EXPECT(d_neo4j_query_int64(db,
                                      &number,
                                      "X") == D_DB_UNSUPPORTED);
    D_TEST_EXPECT(d_neo4j_query_int64f(db,
                                       &number,
                                       "X%d",
                                       1) ==
                  D_DB_UNSUPPORTED);
    D_TEST_EXPECT(d_neo4j_query_double(db,
                                       &real,
                                       "X") == D_DB_UNSUPPORTED);
    D_TEST_EXPECT(d_neo4j_query_doublef(db,
                                        &real,
                                        "X%d",
                                        1) ==
                  D_DB_UNSUPPORTED);
    D_TEST_EXPECT(d_neo4j_query_bool(db,
                                     &truth,
                                     "X") == D_DB_UNSUPPORTED);
    D_TEST_EXPECT(d_neo4j_query_boolf(db,
                                      &truth,
                                      "X%d",
                                      1) ==
                  D_DB_UNSUPPORTED);
    D_TEST_EXPECT(d_neo4j_query_text(db,
                                     &text,
                                     "X") == D_DB_UNSUPPORTED);
    D_TEST_EXPECT(d_neo4j_query_textf(db,
                                      &text,
                                      "X%d",
                                      1) ==
                  D_DB_UNSUPPORTED);
    D_TEST_EXPECT(d_neo4j_query_rows(db,
                                     &rows,
                                     "X") == D_DB_UNSUPPORTED);
    D_TEST_EXPECT(d_neo4j_query_rowsf(db,
                                      &rows,
                                      "X%d",
                                      1) == D_DB_UNSUPPORTED);
    D_TEST_EXPECT(d_neo4j_query_rows_params(db,
                                            &rows,
                                            "X",
                                            NULL,
                                            0u) ==
                  D_DB_UNSUPPORTED);
    D_TEST_EXPECT(d_neo4j_summary(db,
                                  &summary) == D_DB_UNSUPPORTED);
    D_TEST_EXPECT( (number == 77)  &&
                   (real == 77.0)  &&
                   (truth)         &&
                   (text == NULL) );
    D_TEST_EXPECT(d_internal_tests_neo4j_stubs_untouched(&rows,
                                                         sizeof(rows)));
    D_TEST_EXPECT(d_internal_tests_neo4j_stubs_untouched(&summary,
                                                         sizeof(summary)));

    return true;
}

/*
d_tests_neo4j_stubs_cursors
  cursors
  Tests the following:
  - none is opened; one that is not there is done, and has no columns
  - no record is given, and a page is left as it was
*/
bool
d_tests_neo4j_stubs_cursors(void)
{
    struct dj_neo4j_cursor* const none   =
        d_internal_tests_neo4j_stubs_cursor();
    struct dj_neo4j_cursor*       cursor = none;
    const struct dj_neo4j_value   value  = d_neo4j_value_null();
    const struct dj_neo4j_value*  record = &value;
    struct dj_db_rows             rows;  // filled before it is read

    memset(&rows,
           0x5A,
           sizeof(rows));
    D_TEST_EXPECT(d_neo4j_query_cursor(d_internal_tests_neo4j_stubs_handle(),
                                       &cursor,
                                       "X",
                                       NULL,
                                       0u) ==
                  D_DB_UNSUPPORTED);
    D_TEST_EXPECT(cursor == NULL);
    D_TEST_EXPECT(d_neo4j_cursor_column_count(none) == 0u);
    D_TEST_EXPECT(d_neo4j_cursor_column_name(none,
                                             0u) == NULL);
    D_TEST_EXPECT(d_neo4j_cursor_next(none,
                                      &record) == D_DB_UNSUPPORTED);
    D_TEST_EXPECT(record == NULL);
    D_TEST_EXPECT(d_neo4j_cursor_fetch(none,
                                       1u,
                                       &rows) == D_DB_UNSUPPORTED);
    D_TEST_EXPECT(d_internal_tests_neo4j_stubs_untouched(&rows,
                                                         sizeof(rows)));
    D_TEST_EXPECT(d_neo4j_cursor_is_done(none));
    D_TEST_EXPECT(d_neo4j_cursor_close(none) == 0);
    D_TEST_EXPECT(d_neo4j_cursor_close(NULL) == 0);

    return true;
}

/**
 * @brief A transaction's work, which this build never runs.
 *
 * @param[in]     _db    the handle.
 * @param[in,out] _user  an int, counted up.
 * @return 0.
 */
static
int
d_internal_tests_neo4j_stubs_work(
    struct dj_neo4j* _db,
    void*            _user
)
{
    (void)_db;
    ++*(int*)_user;

    return 0;
}

/*
d_tests_neo4j_stubs_transactions
  transactions
  Tests the following:
  - none is begun or ended, and none is open
  - work is not run
*/
bool
d_tests_neo4j_stubs_transactions(void)
{
    struct dj_neo4j* const db   = d_internal_tests_neo4j_stubs_handle();
    int                    runs = 0;

    D_TEST_EXPECT(d_neo4j_begin(db) == D_DB_UNSUPPORTED);
    D_TEST_EXPECT(d_neo4j_begin_with(db,
                                     NULL) == D_DB_UNSUPPORTED);
    D_TEST_EXPECT(d_neo4j_commit(db) == D_DB_UNSUPPORTED);
    D_TEST_EXPECT(d_neo4j_rollback(db) == D_DB_UNSUPPORTED);
    D_TEST_EXPECT(!d_neo4j_in_transaction(db));
    D_TEST_EXPECT(!d_neo4j_in_failed_transaction(db));
    D_TEST_EXPECT(d_neo4j_transact(db,
                                   NULL,
                                   d_internal_tests_neo4j_stubs_work,
                                   &runs) == D_DB_UNSUPPORTED);
    D_TEST_EXPECT(runs == 0);

    return true;
}


//==============================================================================
// THE CATALOG
//==============================================================================

/*
d_tests_neo4j_stubs_catalog
  what a database holds, and settings
  Tests the following:
  - every call returns D_DB_UNSUPPORTED, or answers that there is nothing
  - what an answer would be written to is written only where it is promised
*/
bool
d_tests_neo4j_stubs_catalog(void)
{
    struct dj_neo4j* const db      = d_internal_tests_neo4j_stubs_handle();
    struct dj_db_name_list names   = { 0u, NULL };
    struct dj_db_rows      rows    = { 0u, 0u, NULL, NULL };
    int64_t                number  = 7;
    char*                  text    = NULL;
    bool                   exists[5] = { true, true, true, true, true };

    // existence
    D_TEST_EXPECT( (!d_neo4j_has_database(db,
                                          "a"))           &&
                   (!d_neo4j_has_label(db,
                                       "a"))              &&
                   (!d_neo4j_has_relationship_type(db,
                                                   "a"))  &&
                   (!d_neo4j_has_property(db,
                                          "a",
                                          "b",
                                          0u))            &&
                   (!d_neo4j_has_constraint(db,
                                            "a"))         &&
                   (!d_neo4j_has_index(db,
                                       "a")) );
    D_TEST_EXPECT(d_neo4j_has_database_s(db,
                                         "a",
                                         &exists[0]) == D_DB_UNSUPPORTED);
    D_TEST_EXPECT(d_neo4j_has_label_s(db,
                                      "a",
                                      &exists[1]) == D_DB_UNSUPPORTED);
    D_TEST_EXPECT(
        d_neo4j_has_relationship_type_s(db,
                                        "a",
                                        &exists[2]) == D_DB_UNSUPPORTED);
    D_TEST_EXPECT(d_neo4j_has_constraint_s(db,
                                           "a",
                                           &exists[3]) == D_DB_UNSUPPORTED);
    D_TEST_EXPECT(d_neo4j_has_index_s(db,
                                      "a",
                                      &exists[4]) == D_DB_UNSUPPORTED);
    D_TEST_EXPECT( (!exists[0])  &&
                   (!exists[1])  &&
                   (!exists[2])  &&
                   (!exists[3])  &&
                   (!exists[4]) );
    exists[0] = true;
    D_TEST_EXPECT( (d_neo4j_has_property_s(db,
                                           "a",
                                           "b",
                                           0u,
                                           &exists[0]) == D_DB_UNSUPPORTED) &&
                   (!exists[0]) );

    // lists, descriptions and counts
    D_TEST_EXPECT(d_neo4j_list_databases(db,
                                         &names) == D_DB_UNSUPPORTED);
    D_TEST_EXPECT(d_neo4j_list_labels(db,
                                      &names) == D_DB_UNSUPPORTED);
    D_TEST_EXPECT(d_neo4j_list_relationship_types(db,
                                                  &names) == D_DB_UNSUPPORTED);
    D_TEST_EXPECT(d_neo4j_list_properties(db,
                                          "a",
                                          0u,
                                          &names) == D_DB_UNSUPPORTED);
    D_TEST_EXPECT(d_neo4j_list_constraints(db,
                                           "a",
                                           0u,
                                           &names) == D_DB_UNSUPPORTED);
    D_TEST_EXPECT(d_neo4j_list_indexes(db,
                                       "a",
                                       0u,
                                       &names) == D_DB_UNSUPPORTED);
    D_TEST_EXPECT(names.names == NULL);
    D_TEST_EXPECT(d_neo4j_describe_constraints(db,
                                               "a",
                                               0u,
                                               &rows) == D_DB_UNSUPPORTED);
    D_TEST_EXPECT(d_neo4j_describe_indexes(db,
                                           "a",
                                           0u,
                                           &rows) == D_DB_UNSUPPORTED);
    D_TEST_EXPECT(rows.values == NULL);
    D_TEST_EXPECT(d_neo4j_count_nodes(db,
                                      "a",
                                      &number) == D_DB_UNSUPPORTED);
    D_TEST_EXPECT(d_neo4j_count_relationships(db,
                                              "a",
                                              &number) == D_DB_UNSUPPORTED);
    D_TEST_EXPECT(number == 7);
    D_TEST_EXPECT( (d_neo4j_delete_nodes(db,
                                         "a",
                                         &number) == D_DB_UNSUPPORTED) &&
                   (number == 0) );
    number = 7;
    D_TEST_EXPECT((d_neo4j_delete_relationships(db,
                                                "a",
                                                &number) == D_DB_UNSUPPORTED) &&
                  (number == 0) );

    // creating, dropping, waiting
    D_TEST_EXPECT(d_neo4j_create_database(db,
                                          "a",
                                          0u) == D_DB_UNSUPPORTED);
    D_TEST_EXPECT(d_neo4j_drop_database(db,
                                        "a",
                                        0u) == D_DB_UNSUPPORTED);
    D_TEST_EXPECT(d_neo4j_create_constraint(db,
                                            "a",
                                            "b",
                                            "n.c IS UNIQUE",
                                            0u) == D_DB_UNSUPPORTED);
    D_TEST_EXPECT(d_neo4j_drop_constraint(db,
                                          "a",
                                          0u) == D_DB_UNSUPPORTED);
    D_TEST_EXPECT(d_neo4j_create_index(db,
                                       "a",
                                       "b",
                                       "n.c",
                                       NULL,
                                       0u) == D_DB_UNSUPPORTED);
    D_TEST_EXPECT(d_neo4j_drop_index(db,
                                     "a",
                                     0u) == D_DB_UNSUPPORTED);
    D_TEST_EXPECT(d_neo4j_await_indexes(db,
                                        NULL,
                                        1u) == D_DB_UNSUPPORTED);

    // settings and maintenance
    D_TEST_EXPECT(d_neo4j_current_database(db,
                                           &text) == D_DB_UNSUPPORTED);
    D_TEST_EXPECT(d_neo4j_set_access(db,
                                     D_NEO4J_ACCESS_READ) == D_DB_UNSUPPORTED);
    D_TEST_EXPECT(d_neo4j_get_access(db) == D_NEO4J_ACCESS_WRITE);
    D_TEST_EXPECT(d_neo4j_set_transaction_timeout(db,
                                                  5l) == D_DB_UNSUPPORTED);
    D_TEST_EXPECT(d_neo4j_get_transaction_timeout(db) == 0l);
    D_TEST_EXPECT(d_neo4j_set_fetch_size(db,
                                         5) == D_DB_UNSUPPORTED);
    D_TEST_EXPECT(d_neo4j_get_fetch_size(db) == -1);
    D_TEST_EXPECT(d_neo4j_get_server_setting(db,
                                             "a",
                                             &text) == D_DB_UNSUPPORTED);
    D_TEST_EXPECT(d_neo4j_set_server_setting(db,
                                             "a",
                                             "b") == D_DB_UNSUPPORTED);
    D_TEST_EXPECT(text == NULL);
    D_TEST_EXPECT(d_neo4j_analyze(db,
                                  NULL) == D_DB_UNSUPPORTED);
    D_TEST_EXPECT(d_neo4j_replan(db,
                                 1u) == D_DB_UNSUPPORTED);
    D_TEST_EXPECT(d_neo4j_clear_query_caches(db) == D_DB_UNSUPPORTED);
    D_TEST_EXPECT(d_neo4j_checkpoint(db) == D_DB_UNSUPPORTED);

    return true;
}
