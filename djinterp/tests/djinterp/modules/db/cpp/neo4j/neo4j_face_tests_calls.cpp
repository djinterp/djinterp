/*******************************************************************************
* djinterp [db]                                       neo4j_face_tests_calls.cpp
*
* Each member of the face against its layer's function: the same call through
* both, to a server that answers alike, has to send the same and return the
* same.
*
*
* requires:  C++98 <--> C++26
* path:      /tests/djinterp/modules/db/cpp/neo4j/neo4j_face_tests_calls.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.27
*******************************************************************************/
#include "./neo4j_face_tests.hpp"  // corresponding header
// std
#include <cstring>  // std::strcmp
#include <string>   // std::string
#include <vector>   // std::vector
// djinterp
#include "../../../../../../inc/djinterp/modules/test/c/test_suite.h"  // D_TEST_EXPECT


namespace face = djinterp::db::face;


//==============================================================================
// SUPPORT
//==============================================================================

// D_TESTS_NEO4J_FACE_SAME
//   macro: a call through the layer and the same through its face, each to a
// server that answers alike: both have to return the same, and to have sent the
// same.
#define D_TESTS_NEO4J_FACE_SAME(_says, _layer, _face)                          \
    do                                                                         \
    {                                                                          \
        d_tests_neo4j_say(&server, _says);                                     \
                                                                               \
        const int         layer_result = static_cast<int>(_layer);             \
        const std::string layer_sent = d_tests_neo4j_face_sent(server);        \
                                                                               \
        d_tests_neo4j_say(&server, _says);                                     \
                                                                               \
        const int         face_result = static_cast<int>(_face);               \
        const std::string face_sent = d_tests_neo4j_face_sent(server);         \
                                                                               \
        D_TEST_EXPECT(face_result == layer_result);                            \
        D_TEST_EXPECT(face_sent == layer_sent);                                \
    }                                                                          \
    while (false)

// D_TESTS_NEO4J_FACE_DONE
//   constant: what a server says of a statement that returns nothing.
#define D_TESTS_NEO4J_FACE_DONE "SUCCESS {fields: []}\nSUCCESS {}"

// D_TESTS_NEO4J_FACE_FAILED
//   constant: what a server says of one it refuses, and to the RESET after it.
#define D_TESTS_NEO4J_FACE_FAILED                                              \
    "FAILURE {neo4j_code: 'Neo.ClientError.Security.Forbidden', "              \
    "message: 'no'}\nIGNORED\nSUCCESS {}"

// D_TESTS_NEO4J_FACE_ONE
//   macro: what a server says of a statement that returns one value.
#define D_TESTS_NEO4J_FACE_ONE(_value)                                         \
    "SUCCESS {fields: ['a']}\nRECORD [" _value "]\nSUCCESS {}"

// D_TESTS_NEO4J_FACE_NAMES
//   constant: what a server says of a list of two names.
#define D_TESTS_NEO4J_FACE_NAMES                                               \
    "SUCCESS {fields: ['name']}\nRECORD ['a']\nRECORD ['b']\nSUCCESS {}"

// D_TESTS_NEO4J_FACE_LISTS
//   macro: a list through the layer, and through both of the face's forms, into
// `layer`, `list` and `vector`, which all have to come out the same.
#define D_TESTS_NEO4J_FACE_LISTS(_layer, _list, _vector)                       \
    do                                                                         \
    {                                                                          \
        D_TESTS_NEO4J_FACE_SAME(D_TESTS_NEO4J_FACE_NAMES, _layer, _list);      \
        d_tests_neo4j_say(&server, D_TESTS_NEO4J_FACE_NAMES);                  \
        D_TEST_EXPECT((_vector) == 0);                                         \
        D_TEST_EXPECT(d_tests_neo4j_face_sent(server) != "");                  \
        D_TEST_EXPECT(d_internal_tests_neo4j_same_names(layer, list, vector)); \
        d_db_name_list_free(&layer);                                           \
    }                                                                          \
    while (false)

/**
 * @brief Whether a list came out the same three ways, "a" and "b".
 *
 * @param[in] _layer   the layer's.
 * @param[in] _list    the face's own.
 * @param[in] _vector  the std::vector's.
 * @return whether it did.
 */
static
bool
d_internal_tests_neo4j_same_names(
    const struct dj_db_name_list&   _layer,
    const face::DNameList&          _list,
    const std::vector<std::string>& _vector
)
{
    return ( (_layer.count == 2u)                 &&
             (_list.size() == 2u)                 &&
             (_vector.size() == 2u)               &&
             (std::strcmp(_layer.names[0],
                          "a") == 0)              &&
             (std::strcmp(_list[0u],
                          "a") == 0)              &&
             (std::strcmp(_list[1u],
                          _layer.names[1]) == 0)  &&
             (_vector[0u] == "a")                 &&
             (_vector[1u] == _layer.names[1]) );
}

/**
 * @brief A statement run after a call that has to have gone well, so that what
 *        the call set is sent.
 *
 * @param[in]     _result  the call's result.
 * @param[in,out] _db      the handle.
 * @return the statement's result, or the call's where it failed.
 */
static
int
d_internal_tests_neo4j_after(
    int              _result,
    struct dj_neo4j* _db
)
{
    return (_result == 0) ? d_neo4j_exec(_db,
                                         "X")
                          : _result;
}

/**
 * @brief A transaction ended after a call that has to have begun it.
 *
 * @param[in]     _result  the call's result.
 * @param[in,out] _db      the handle.
 * @param[in]     _commit  whether to commit it, or to roll it back.
 * @return the end's result, or the call's where it failed.
 */
static
int
d_internal_tests_neo4j_end(
    int              _result,
    struct dj_neo4j* _db,
    bool             _commit
)
{
    if (_result != 0)
    {
        return _result;
    }

    return (_commit) ? d_neo4j_commit(_db)
                     : d_neo4j_rollback(_db);
}

/**
 * @brief A transaction's work, for the layer's own form of transact.
 *
 * @param[in,out] _db    the handle.
 * @param[in,out] _user  counts the runs, an int.
 * @return the statement's result.
 */
static
int
d_internal_tests_neo4j_work(
    struct dj_neo4j* _db,
    void*            _user
)
{
    ++*static_cast<int*>(_user);

    return d_neo4j_exec(_db,
                        "CREATE ()");
}


//==============================================================================
// CONNECTIONS AND STATEMENTS
//==============================================================================

/*
d_tests_neo4j_calls_connection
  the server, the database, bookmarks
  Tests the following:
  - what the server said of itself, and what it can do
  - the latest failure, in each of its parts
  - the database in use; bookmarks, as an address and as an array
*/
bool
d_tests_neo4j_calls_connection(void)
{
    static const char* const     bookmarks[] = { "b1", "b2" };
    struct dj_tests_neo4j_server server;  // filled before it is read
    struct dj_neo4j* const       raw = d_tests_neo4j_open(&server,
                                                          508u,
                                                          NULL,
                                                          0u);
    face::DNeo4j                 db(raw);

    D_TEST_REQUIRE(raw != 0);
    D_TEST_EXPECT(db.server_agent() == d_neo4j_server_agent(raw));
    D_TEST_EXPECT(db.server_version() == d_neo4j_server_version(raw));
    D_TEST_EXPECT(db.server_version_number() != 0ul);
    D_TEST_EXPECT(db.server_version_number() ==
                  d_neo4j_server_version_number(raw));
    D_TEST_EXPECT( (db.server_at_least(5u,
                                       0u,
                                       0u)) &&
                   (!db.server_at_least(9999u,
                                        0u,
                                        0u)) );
    D_TEST_EXPECT( (db.bolt_version() == 508u) &&
                   (db.connection_id() == d_neo4j_connection_id(raw)) );
    D_TEST_EXPECT(db.supports(D_NEO4J_FEATURE_VECTOR) ==
                  d_neo4j_supports(raw,
                                   D_NEO4J_FEATURE_VECTOR));
    D_TESTS_NEO4J_FACE_SAME("SUCCESS {}",
                            d_neo4j_ping(raw),
                            db.ping());
    D_TESTS_NEO4J_FACE_SAME(D_TESTS_NEO4J_FACE_FAILED,
                            d_neo4j_exec(raw,
                                         "X"),
                            db.exec("X"));
    D_TEST_EXPECT( (db.error_code() == D_NEO4J_ERROR_SECURITY_FORBIDDEN)  &&
                   (db.error_message() == d_neo4j_error_message(raw))     &&
                   (db.error_name() == d_neo4j_error_name(raw))           &&
                   (db.error_gql_status() == d_neo4j_error_gql_status(raw)) );
    D_TEST_EXPECT( (db.use("movies") == 0) &&
                   (std::strcmp(db.database(),
                                "movies") == 0) );
    D_TEST_EXPECT( (db.use(0) == 0) &&
                   (std::strcmp(db.database(),
                                "") == 0) );
    D_TEST_EXPECT(db.set_bookmarks(bookmarks) == 0);
    D_TESTS_NEO4J_FACE_SAME(D_TESTS_NEO4J_FACE_DONE,
                            d_internal_tests_neo4j_after(d_neo4j_set_bookmarks(
                                                             raw,
                                                             bookmarks,
                                                             2u),
                                                         raw),
                            d_internal_tests_neo4j_after(db.set_bookmarks(
                                                             bookmarks,
                                                             2u),
                                                         raw));
    D_TEST_EXPECT(db.bookmark() == d_neo4j_bookmark(raw));

    return d_tests_neo4j_done(db.release(),
                              &server);
}

/*
d_tests_neo4j_calls_statements
  run, asked for one value, for rows
  Tests the following:
  - run with parameters and without; one value of each type; rows
  - the latest statement's summary
*/
bool
d_tests_neo4j_calls_statements(void)
{
    const struct dj_neo4j_entry  one[] = { { "x", d_neo4j_value_integer(1) } };
    struct dj_tests_neo4j_server server;  // filled before it is read
    struct dj_neo4j* const       raw = d_tests_neo4j_open(&server,
                                                          508u,
                                                          NULL,
                                                          0u);
    face::DNeo4j                 db(raw);
    re_std::int64_t              numbers[2] = { 0, 0 };
    double                       reals[2]   = { 0.0, 0.0 };
    bool                         truths[2]  = { false, false };
    struct dj_db_rows            rows       = { 0u, 0u, NULL, NULL };
    face::DRows                  found;
    struct dj_neo4j_summary      summary;  // filled before it is read

    D_TEST_REQUIRE(raw != 0);
    D_TESTS_NEO4J_FACE_SAME(D_TESTS_NEO4J_FACE_DONE,
                            d_neo4j_exec(raw,
                                         "CREATE ()"),
                            db.exec("CREATE ()"));
    D_TESTS_NEO4J_FACE_SAME(D_TESTS_NEO4J_FACE_DONE,
                            d_neo4j_exec_params(raw,
                                                "CREATE ({x: $x})",
                                                one,
                                                1u),
                            db.exec_params("CREATE ({x: $x})",
                                           one,
                                           1u));
    D_TESTS_NEO4J_FACE_SAME(D_TESTS_NEO4J_FACE_ONE("7"),
                            d_neo4j_query_int64(raw,
                                                &numbers[0],
                                                "RETURN 7"),
                            db.query_int64(numbers[1],
                                           "RETURN 7"));
    D_TEST_EXPECT( (numbers[0] == 7) &&
                   (numbers[1] == 7) );
    D_TESTS_NEO4J_FACE_SAME(D_TESTS_NEO4J_FACE_ONE("0.5"),
                            d_neo4j_query_double(raw,
                                                 &reals[0],
                                                 "RETURN 0.5"),
                            db.query_double(reals[1],
                                            "RETURN 0.5"));
    D_TEST_EXPECT( (reals[0] == 0.5) &&
                   (reals[1] == 0.5) );
    D_TESTS_NEO4J_FACE_SAME(D_TESTS_NEO4J_FACE_ONE("true"),
                            d_neo4j_query_bool(raw,
                                               &truths[0],
                                               "RETURN true"),
                            db.query_bool(truths[1],
                                          "RETURN true"));
    D_TEST_EXPECT( (truths[0]) &&
                   (truths[1]) );
    D_TESTS_NEO4J_FACE_SAME(D_TESTS_NEO4J_FACE_ONE("'x'"),
                            d_neo4j_query_rows(raw,
                                               &rows,
                                               "RETURN 'x'"),
                            db.query_rows(found,
                                          "RETURN 'x'"));
    D_TEST_EXPECT( (rows.row_count == 1u)     &&
                   (found.row_count() == 1u)  &&
                   (std::strcmp(found.value(0u,
                                            0u)->as.text,
                                "x") == 0) );
    d_db_rows_free(&rows);
    D_TESTS_NEO4J_FACE_SAME(D_TESTS_NEO4J_FACE_ONE("1"),
                            d_neo4j_query_rows_params(raw,
                                                      &rows,
                                                      "RETURN $x",
                                                      one,
                                                      1u),
                            db.query_rows_params(found,
                                                 "RETURN $x",
                                                 one,
                                                 1u));
    D_TESTS_NEO4J_FACE_SAME(D_TESTS_NEO4J_FACE_ONE("1"),
                            d_neo4j_exec(raw,
                                         "RETURN $x"),
                            db.exec(std::string("RETURN $x")));
    d_db_rows_free(&rows);
    d_tests_neo4j_say(&server,
                      D_TESTS_NEO4J_FACE_ONE("1"));
    D_TEST_EXPECT( (db.query_rows_params(found,
                                         "RETURN $x",
                                         one) == 0) &&
                   (found.row_count() == 1u) );
    D_TEST_EXPECT(d_tests_neo4j_hears(
                      &server,
                      "RUN 'RETURN $x' {x: 1} {}\nPULL {n: 1000}"));
    d_tests_neo4j_say(&server,
                      "SUCCESS {fields: []}\n"
                      "SUCCESS {type: 'w', stats: {'nodes-created': 3}}");
    D_TEST_EXPECT(db.exec("CREATE (), (), ()") == 0);
    D_TEST_EXPECT( (db.summary(summary) == 0)             &&
                   (summary.type == D_NEO4J_QUERY_WRITE)  &&
                   (summary.counters.nodes_created == 3) );
    d_tests_neo4j_face_sent(server);

    return d_tests_neo4j_done(db.release(),
                              &server);
}

/*
d_tests_neo4j_calls_text
  text in each form
  Tests the following:
  - a text value, null and a failure, into a face::DText, which keeps null
    apart, and a std::string, which cannot
  - the database's name, and a setting of the server's
*/
bool
d_tests_neo4j_calls_text(void)
{
    struct dj_tests_neo4j_server server;  // filled before it is read
    struct dj_neo4j* const       raw = d_tests_neo4j_open(&server,
                                                          508u,
                                                          NULL,
                                                          0u);
    face::DNeo4j                 db(raw);
    char*                        text = 0;
    face::DText                  owned;
    std::string                  copied("kept?");

    D_TEST_REQUIRE(raw != 0);
    D_TESTS_NEO4J_FACE_SAME(D_TESTS_NEO4J_FACE_ONE("'x'"),
                            d_neo4j_query_text(raw,
                                               &text,
                                               "RETURN 'x'"),
                            db.query_text(owned,
                                          "RETURN 'x'"));
    D_TEST_EXPECT( (std::strcmp(text,
                                "x") == 0) &&
                   (std::strcmp(owned.c_str(),
                                "x") == 0) );
    d_db_free(text);
    d_tests_neo4j_say(&server,
                      D_TESTS_NEO4J_FACE_ONE("'x'") "\n"
                      D_TESTS_NEO4J_FACE_ONE("null") "\n"
                      D_TESTS_NEO4J_FACE_ONE("null") "\n"
                      D_TESTS_NEO4J_FACE_FAILED);
    D_TEST_EXPECT( (db.query_text(copied,
                                  "RETURN 'x'") == 0) &&
                   (copied == "x") );
    D_TEST_EXPECT( (db.query_text(copied,
                                  "RETURN null") == 0) &&
                   (copied.empty()) );
    D_TEST_EXPECT( (db.query_text(owned,
                                  "RETURN null") == 0) &&
                   (owned.is_null()) );
    copied = "kept?";
    D_TEST_EXPECT( (db.query_text(copied,
                                  "X") == D_NEO4J_ERROR_SECURITY_FORBIDDEN) &&
                   (copied.empty()) );
    d_tests_neo4j_face_sent(server);
    D_TESTS_NEO4J_FACE_SAME(D_TESTS_NEO4J_FACE_ONE("'neo4j'"),
                            d_neo4j_current_database(raw,
                                                     &text),
                            db.current_database(owned));
    D_TEST_EXPECT(std::strcmp(owned.c_str(),
                              text) == 0);
    d_db_free(text);
    text = 0;
    D_TESTS_NEO4J_FACE_SAME(D_TESTS_NEO4J_FACE_ONE("'10s'"),
                            d_neo4j_get_server_setting(raw,
                                                       "a.b",
                                                       &text),
                            db.get_server_setting("a.b",
                                                  copied));
    D_TEST_EXPECT(copied == "10s");
    d_db_free(text);

    return d_tests_neo4j_done(db.release(),
                              &server);
}

/*
d_tests_neo4j_calls_cursors
  opened, read by record and page
  Tests the following:
  - opened with parameters each way, and without
  - columns, records, and a page of them as rows
*/
bool
d_tests_neo4j_calls_cursors(void)
{
    static const char* const     says =
        "SUCCESS {fields: ['a', 'b']}\nRECORD [1, 'x']\nRECORD [2, 'y']\n"
        "SUCCESS {}";
    const face::DNeo4jParameter  one[] = { face::DNeo4jParameter("x",
                                                                 1) };
    struct dj_tests_neo4j_server server;  // filled before it is read
    struct dj_neo4j* const       raw = d_tests_neo4j_open(&server,
                                                          508u,
                                                          NULL,
                                                          0u);
    face::DNeo4j                 db(raw);
    struct dj_neo4j_cursor*      layer = 0;
    face::DNeo4jCursor           cursor;
    const struct dj_neo4j_value* record = 0;
    face::DRows                  page;

    D_TEST_REQUIRE(raw != 0);
    D_TESTS_NEO4J_FACE_SAME(says,
                            d_neo4j_query_cursor(raw,
                                                 &layer,
                                                 "RETURN $x",
                                                 one,
                                                 1u),
                            db.query_cursor(cursor,
                                            "RETURN $x",
                                            one,
                                            1u));
    D_TEST_EXPECT( (cursor.column_count() == 2u) &&
                   (d_neo4j_cursor_column_count(layer) == 2u) );
    D_TEST_EXPECT( (std::strcmp(cursor.column_name(1u),
                                "b") == 0) &&
                   (cursor.column_name(2u) == 0) );
    D_TEST_EXPECT( (!cursor.is_done()) &&
                   (cursor.next(record) == 0) );
    D_TEST_REQUIRE(record != 0);
    D_TEST_EXPECT( (record[0].as.integer == 1) &&
                   (std::strcmp(record[1].as.text,
                                "x") == 0) );
    D_TEST_EXPECT( (cursor.fetch(10u,
                                 page) == 0)  &&
                   (page.row_count() == 1u)   &&
                   (std::strcmp(page.value(0u,
                                           1u)->as.text,
                                "y") == 0) );
    D_TEST_EXPECT( (cursor.next(record) == 0)  &&
                   (record == 0)               &&
                   (cursor.is_done()) );
    D_TEST_EXPECT(d_neo4j_cursor_close(layer) == 0);
    d_tests_neo4j_say(&server,
                      says);
    D_TEST_EXPECT(db.query_cursor(cursor,
                                  "RETURN $x",
                                  one) == 0);
    D_TEST_EXPECT(d_tests_neo4j_hears(
                      &server,
                      "RUN 'RETURN $x' {x: 1} {}\nPULL {n: 1000}"));
    d_tests_neo4j_say(&server,
                      says);
    D_TEST_EXPECT(db.query_cursor(cursor,
                                  "RETURN 1") == 0);
    D_TEST_EXPECT(d_tests_neo4j_hears(&server,
                                      "RUN 'RETURN 1' {} {}\nPULL {n: 1000}"));
    D_TEST_EXPECT(cursor.close() == 0);

    return d_tests_neo4j_done(db.release(),
                              &server);
}

/*
d_tests_neo4j_calls_transactions
  begun, ended, managed
  Tests the following:
  - begun each way, committed and rolled back, and what is said of its state
  - the layer's own form of transact, a function and its argument
*/
bool
d_tests_neo4j_calls_transactions(void)
{
    static const char* const                  says = "SUCCESS {}\nSUCCESS {}";
    const struct dj_neo4j_transaction_options options =
    {
        D_NEO4J_ACCESS_READ, 700l, NULL, 0u, 0l
    };
    struct dj_tests_neo4j_server              server;  // filled before it is
                                                       // read
    struct dj_neo4j* const                    raw = d_tests_neo4j_open(&server,
                                                                       508u,
                                                                       NULL,
                                                                       0u);
    face::DNeo4j                              db(raw);
    int                                       runs = 0;

    D_TEST_REQUIRE(raw != 0);
    D_TESTS_NEO4J_FACE_SAME(says,
                            d_internal_tests_neo4j_end(d_neo4j_begin(raw),
                                                       raw,
                                                       true),
                            d_internal_tests_neo4j_end(db.begin(),
                                                       raw,
                                                       true));
    D_TESTS_NEO4J_FACE_SAME(says,
                            d_internal_tests_neo4j_end(d_neo4j_begin_with(
                                                           raw,
                                                           &options),
                                                       raw,
                                                       false),
                            d_internal_tests_neo4j_end(db.begin_with(&options),
                                                       raw,
                                                       false));
    D_TESTS_NEO4J_FACE_SAME(says,
                            d_internal_tests_neo4j_end(d_neo4j_begin_with(
                                                           raw,
                                                           &options),
                                                       raw,
                                                       false),
                            d_internal_tests_neo4j_end(
                                db.begin_transaction(&options),
                                raw,
                                false));
    d_tests_neo4j_say(&server,
                      says);
    D_TEST_EXPECT( (db.begin() == 0) &&
                   (db.commit() == 0) );
    D_TEST_EXPECT(d_tests_neo4j_hears(&server,
                                      "BEGIN {}\nCOMMIT"));
    D_TEST_EXPECT(db.commit() == D_DB_UNSUPPORTED);
    d_tests_neo4j_say(&server,
                      "SUCCESS {}\n" D_TESTS_NEO4J_FACE_FAILED);
    D_TEST_EXPECT(db.begin_transaction(
                      face::DNeo4j::default_transaction_mode()) == 0);
    D_TEST_EXPECT( (db.in_transaction()) &&
                   (!db.in_failed_transaction()) );
    D_TEST_EXPECT( (db.exec("X") != 0) &&
                   (db.in_failed_transaction()) );
    D_TEST_EXPECT( (db.rollback() == 0) &&
                   (!db.in_transaction()) );
    d_tests_neo4j_face_sent(server);
    D_TESTS_NEO4J_FACE_SAME(
        "SUCCESS {}\nSUCCESS {fields: []}\nSUCCESS {}\nSUCCESS {}",
        d_neo4j_transact(raw,
                         NULL,
                         d_internal_tests_neo4j_work,
                         &runs),
        db.transact(0,
                    d_internal_tests_neo4j_work,
                    &runs));
    D_TEST_EXPECT(runs == 2);

    return d_tests_neo4j_done(db.release(),
                              &server);
}


//==============================================================================
// THE CATALOG
//==============================================================================

/*
d_tests_neo4j_calls_databases
  databases
  Tests the following:
  - asked for, listed, created and dropped, each as the layer does
*/
bool
d_tests_neo4j_calls_databases(void)
{
    struct dj_tests_neo4j_server server;  // filled before it is read
    struct dj_neo4j* const       raw = d_tests_neo4j_open(&server,
                                                          508u,
                                                          NULL,
                                                          0u);
    face::DNeo4j                 db(raw);
    bool                         layer_exists = false;
    bool                         exists       = false;
    struct dj_db_name_list       layer        = { 0u, NULL };
    face::DNameList              list;
    std::vector<std::string>     vector;

    D_TEST_REQUIRE(raw != 0);
    D_TESTS_NEO4J_FACE_SAME(D_TESTS_NEO4J_FACE_ONE("1"),
                            d_neo4j_has_database(raw,
                                                 "x"),
                            db.has_database("x"));
    D_TESTS_NEO4J_FACE_SAME(D_TESTS_NEO4J_FACE_ONE("1"),
                            d_neo4j_has_database_s(raw,
                                                   "x",
                                                   &layer_exists),
                            db.has_database_s("x",
                                              exists));
    D_TEST_EXPECT( (exists) &&
                   (layer_exists) );
    exists = false;
    D_TESTS_NEO4J_FACE_SAME(D_TESTS_NEO4J_FACE_DONE,
                            d_neo4j_create_database(raw,
                                                    "x",
                                                    D_DB_IF_NOT_EXISTS),
                            db.create_database("x",
                                               D_DB_IF_NOT_EXISTS));
    D_TESTS_NEO4J_FACE_SAME(D_TESTS_NEO4J_FACE_DONE,
                            d_neo4j_drop_database(raw,
                                                  "x",
                                                  D_DB_IF_EXISTS),
                            db.drop_database("x",
                                             D_DB_IF_EXISTS));
    D_TESTS_NEO4J_FACE_LISTS(d_neo4j_list_databases(raw,
                                                    &layer),
                             db.list_databases(list),
                             db.list_databases(vector));

    return d_tests_neo4j_done(db.release(),
                              &server);
}

/*
d_tests_neo4j_calls_labels
  labels, types and properties
  Tests the following:
  - asked for, listed, counted, and all of one deleted, its count given or not
*/
bool
d_tests_neo4j_calls_labels(void)
{
    struct dj_tests_neo4j_server server;  // filled before it is read
    struct dj_neo4j* const       raw = d_tests_neo4j_open(&server,
                                                          508u,
                                                          NULL,
                                                          0u);
    face::DNeo4j                 db(raw);
    bool                         layer_exists = false;
    bool                         exists       = false;
    re_std::int64_t              counts[2]    = { 0, 0 };
    struct dj_db_name_list       layer        = { 0u, NULL };
    face::DNameList              list;
    std::vector<std::string>     vector;

    D_TEST_REQUIRE(raw != 0);
    D_TESTS_NEO4J_FACE_SAME(D_TESTS_NEO4J_FACE_ONE("1"),
                            d_neo4j_has_label(raw,
                                              "x"),
                            db.has_label("x"));
    D_TESTS_NEO4J_FACE_SAME(D_TESTS_NEO4J_FACE_ONE("1"),
                            d_neo4j_has_label_s(raw,
                                                "x",
                                                &layer_exists),
                            db.has_label_s("x",
                                           exists));
    D_TEST_EXPECT( (exists) &&
                   (layer_exists) );
    exists = false;
    D_TESTS_NEO4J_FACE_LISTS(d_neo4j_list_labels(raw,
                                                 &layer),
                             db.list_labels(list),
                             db.list_labels(vector));
    D_TESTS_NEO4J_FACE_SAME(D_TESTS_NEO4J_FACE_ONE("5"),
                            d_neo4j_count_nodes(raw,
                                                "x",
                                                &counts[0]),
                            db.count_nodes("x",
                                           counts[1]));
    D_TEST_EXPECT( (counts[0] == 5) &&
                   (counts[1] == 5) );
    D_TESTS_NEO4J_FACE_SAME(D_TESTS_NEO4J_FACE_ONE("3"),
                            d_neo4j_delete_nodes(raw,
                                                 "x",
                                                 &counts[0]),
                            db.delete_nodes("x",
                                            counts[1]));
    D_TEST_EXPECT(counts[0] == counts[1]);
    D_TESTS_NEO4J_FACE_SAME(D_TESTS_NEO4J_FACE_ONE("3"),
                            d_neo4j_delete_nodes(raw,
                                                 "x",
                                                 NULL),
                            db.delete_nodes("x"));
    D_TESTS_NEO4J_FACE_SAME(D_TESTS_NEO4J_FACE_ONE("1"),
                            d_neo4j_has_relationship_type(raw,
                                                          "x"),
                            db.has_relationship_type("x"));
    D_TESTS_NEO4J_FACE_SAME(D_TESTS_NEO4J_FACE_ONE("1"),
                            d_neo4j_has_relationship_type_s(raw,
                                                            "x",
                                                            &layer_exists),
                            db.has_relationship_type_s("x",
                                                       exists));
    D_TEST_EXPECT( (exists) &&
                   (layer_exists) );
    exists = false;
    D_TESTS_NEO4J_FACE_LISTS(d_neo4j_list_relationship_types(raw,
                                                             &layer),
                             db.list_relationship_types(list),
                             db.list_relationship_types(vector));
    D_TESTS_NEO4J_FACE_SAME(D_TESTS_NEO4J_FACE_ONE("5"),
                            d_neo4j_count_relationships(raw,
                                                        "x",
                                                        &counts[0]),
                            db.count_relationships("x",
                                                   counts[1]));
    D_TESTS_NEO4J_FACE_SAME(D_TESTS_NEO4J_FACE_ONE("3"),
                            d_neo4j_delete_relationships(raw,
                                                         "x",
                                                         &counts[0]),
                            db.delete_relationships("x",
                                                    counts[1]));
    D_TESTS_NEO4J_FACE_SAME(D_TESTS_NEO4J_FACE_ONE("3"),
                            d_neo4j_delete_relationships(raw,
                                                         "x",
                                                         NULL),
                            db.delete_relationships("x"));
    D_TESTS_NEO4J_FACE_SAME(D_TESTS_NEO4J_FACE_ONE("1"),
                            d_neo4j_has_property(raw,
                                                 "x",
                                                 "y",
                                                 D_NEO4J_RELATIONSHIPS),
                            db.has_property("x",
                                            "y",
                                            D_NEO4J_RELATIONSHIPS));
    D_TESTS_NEO4J_FACE_SAME(D_TESTS_NEO4J_FACE_ONE("1"),
                            d_neo4j_has_property_s(raw,
                                                   "x",
                                                   "y",
                                                   0u,
                                                   &layer_exists),
                            db.has_property_s("x",
                                              "y",
                                              0u,
                                              exists));
    D_TEST_EXPECT( (exists) &&
                   (layer_exists) );
    exists = false;
    D_TESTS_NEO4J_FACE_LISTS(d_neo4j_list_properties(raw,
                                                     "x",
                                                     D_NEO4J_RELATIONSHIPS,
                                                     &layer),
                             db.list_properties("x",
                                                D_NEO4J_RELATIONSHIPS,
                                                list),
                             db.list_properties("x",
                                                D_NEO4J_RELATIONSHIPS,
                                                vector));

    return d_tests_neo4j_done(db.release(),
                              &server);
}

/*
d_tests_neo4j_calls_schema
  constraints and indexes
  Tests the following:
  - asked for, created, listed, described and dropped; an index waited for
*/
bool
d_tests_neo4j_calls_schema(void)
{
    static const char* const     dropped[] =
    {
        "SUCCESS {fields: []}\nSUCCESS {stats: {'constraints-removed': 1}}",
        "SUCCESS {fields: []}\nSUCCESS {stats: {'indexes-removed': 1}}"
    };
    struct dj_tests_neo4j_server server;  // filled before it is read
    struct dj_neo4j* const       raw = d_tests_neo4j_open(&server,
                                                          508u,
                                                          NULL,
                                                          0u);
    face::DNeo4j                 db(raw);
    bool                         layer_exists = false;
    bool                         exists       = false;
    struct dj_db_name_list       layer        = { 0u, NULL };
    face::DNameList              list;
    std::vector<std::string>     vector;
    struct dj_db_rows            rows         = { 0u, 0u, NULL, NULL };
    face::DRows                  found;

    D_TEST_REQUIRE(raw != 0);
    D_TESTS_NEO4J_FACE_SAME(D_TESTS_NEO4J_FACE_ONE("1"),
                            d_neo4j_has_constraint(raw,
                                                   "x"),
                            db.has_constraint("x"));
    D_TESTS_NEO4J_FACE_SAME(D_TESTS_NEO4J_FACE_ONE("1"),
                            d_neo4j_has_constraint_s(raw,
                                                     "x",
                                                     &layer_exists),
                            db.has_constraint_s("x",
                                                exists));
    D_TEST_EXPECT( (exists) &&
                   (layer_exists) );
    exists = false;
    D_TESTS_NEO4J_FACE_SAME(D_TESTS_NEO4J_FACE_DONE,
                            d_neo4j_create_constraint(raw,
                                                      "x",
                                                      "y",
                                                      "n.z IS UNIQUE",
                                                      D_DB_IF_NOT_EXISTS),
                            db.create_constraint("x",
                                                 "y",
                                                 "n.z IS UNIQUE",
                                                 D_DB_IF_NOT_EXISTS));
    D_TESTS_NEO4J_FACE_SAME(dropped[0],
                            d_neo4j_drop_constraint(raw,
                                                    "x",
                                                    0u),
                            db.drop_constraint("x",
                                               0u));
    D_TESTS_NEO4J_FACE_LISTS(d_neo4j_list_constraints(raw,
                                                      "x",
                                                      D_NEO4J_RELATIONSHIPS,
                                                      &layer),
                             db.list_constraints("x",
                                                 D_NEO4J_RELATIONSHIPS,
                                                 list),
                             db.list_constraints("x",
                                                 D_NEO4J_RELATIONSHIPS,
                                                 vector));
    D_TESTS_NEO4J_FACE_SAME(D_TESTS_NEO4J_FACE_ONE("'x'"),
                            d_neo4j_describe_constraints(raw,
                                                         "x",
                                                         0u,
                                                         &rows),
                            db.describe_constraints("x",
                                                    0u,
                                                    found));
    D_TEST_EXPECT( (rows.row_count == 1u) &&
                   (found.row_count() == 1u) );
    d_db_rows_free(&rows);
    D_TESTS_NEO4J_FACE_SAME(D_TESTS_NEO4J_FACE_ONE("1"),
                            d_neo4j_has_index(raw,
                                              "x"),
                            db.has_index("x"));
    D_TESTS_NEO4J_FACE_SAME(D_TESTS_NEO4J_FACE_ONE("1"),
                            d_neo4j_has_index_s(raw,
                                                "x",
                                                &layer_exists),
                            db.has_index_s("x",
                                           exists));
    D_TEST_EXPECT( (exists) &&
                   (layer_exists) );
    exists = false;
    D_TESTS_NEO4J_FACE_SAME(D_TESTS_NEO4J_FACE_DONE,
                            d_neo4j_create_index(raw,
                                                 "x",
                                                 "y",
                                                 "n.z",
                                                 "{a: 1}",
                                                 D_NEO4J_INDEX_TEXT),
                            db.create_index("x",
                                            "y",
                                            "n.z",
                                            "{a: 1}",
                                            D_NEO4J_INDEX_TEXT));
    D_TESTS_NEO4J_FACE_SAME(dropped[1],
                            d_neo4j_drop_index(raw,
                                               "x",
                                               0u),
                            db.drop_index("x",
                                          0u));
    D_TESTS_NEO4J_FACE_SAME(D_TESTS_NEO4J_FACE_DONE,
                            d_neo4j_await_indexes(raw,
                                                  "x",
                                                  9u),
                            db.await_indexes("x",
                                             9u));
    D_TESTS_NEO4J_FACE_LISTS(d_neo4j_list_indexes(raw,
                                                  "x",
                                                  0u,
                                                  &layer),
                             db.list_indexes("x",
                                             0u,
                                             list),
                             db.list_indexes("x",
                                             0u,
                                             vector));
    D_TESTS_NEO4J_FACE_SAME(D_TESTS_NEO4J_FACE_ONE("'x'"),
                            d_neo4j_describe_indexes(raw,
                                                     "x",
                                                     D_NEO4J_RELATIONSHIPS,
                                                     &rows),
                            db.describe_indexes("x",
                                                D_NEO4J_RELATIONSHIPS,
                                                found));
    d_db_rows_free(&rows);

    return d_tests_neo4j_done(db.release(),
                              &server);
}

/*
d_tests_neo4j_calls_settings
  settings and maintenance
  Tests the following:
  - the handle's settings, set and read back; one of the server's, set
  - indexes sampled, plans made anew and forgotten, a checkpoint
*/
bool
d_tests_neo4j_calls_settings(void)
{
    struct dj_tests_neo4j_server server;  // filled before it is read
    struct dj_neo4j* const       raw = d_tests_neo4j_open(&server,
                                                          508u,
                                                          NULL,
                                                          0u);
    face::DNeo4j                 db(raw);

    D_TEST_REQUIRE(raw != 0);
    D_TEST_EXPECT( (db.set_access(D_NEO4J_ACCESS_READ) == 0)  &&
                   (db.get_access() == D_NEO4J_ACCESS_READ)   &&
                   (d_neo4j_get_access(raw) == D_NEO4J_ACCESS_READ) );
    D_TEST_EXPECT( (db.set_transaction_timeout(700l) == 0)  &&
                   (db.get_transaction_timeout() == 700l)   &&
                   (d_neo4j_get_transaction_timeout(raw) == 700l) );
    D_TEST_EXPECT( (db.set_fetch_size(10) == 0)  &&
                   (db.get_fetch_size() == 10)   &&
                   (d_neo4j_get_fetch_size(raw) == 10) );
    D_TESTS_NEO4J_FACE_SAME(D_TESTS_NEO4J_FACE_DONE,
                            d_neo4j_set_server_setting(raw,
                                                       "a.b",
                                                       "c"),
                            db.set_server_setting("a.b",
                                                  "c"));
    D_TESTS_NEO4J_FACE_SAME(D_TESTS_NEO4J_FACE_DONE,
                            d_neo4j_set_server_setting(raw,
                                                       "a.b",
                                                       NULL),
                            db.set_server_setting("a.b",
                                                  0));
    D_TESTS_NEO4J_FACE_SAME(D_TESTS_NEO4J_FACE_DONE,
                            d_neo4j_analyze(raw,
                                            "x"),
                            db.analyze("x"));
    D_TESTS_NEO4J_FACE_SAME(D_TESTS_NEO4J_FACE_DONE,
                            d_neo4j_analyze(raw,
                                            NULL),
                            db.analyze(0));
    D_TESTS_NEO4J_FACE_SAME(D_TESTS_NEO4J_FACE_DONE,
                            d_neo4j_replan(raw,
                                           9u),
                            db.replan(9u));
    D_TESTS_NEO4J_FACE_SAME(D_TESTS_NEO4J_FACE_DONE,
                            d_neo4j_clear_query_caches(raw),
                            db.clear_query_caches());
    D_TESTS_NEO4J_FACE_SAME(D_TESTS_NEO4J_FACE_DONE,
                            d_neo4j_checkpoint(raw),
                            db.checkpoint());

    return d_tests_neo4j_done(db.release(),
                              &server);
}
