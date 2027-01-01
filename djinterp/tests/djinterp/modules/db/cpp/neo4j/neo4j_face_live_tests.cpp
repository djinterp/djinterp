/*******************************************************************************
* djinterp [db]                                        neo4j_face_live_tests.cpp
*
* The Neo4j layer's C++ face against a server: values, cursors, transactions and
* what the database holds, in C++'s own types.
*
*
* requires:  C++98 <--> C++26
* path:      /tests/djinterp/modules/db/cpp/neo4j/neo4j_face_live_tests.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.30
*******************************************************************************/
#include "./neo4j_face_live_tests.hpp"  // corresponding header
// std
#include <cstdlib>  // std::free
#include <string>   // std::string
#include <vector>   // std::vector
// djinterp
#include "../../../../../../inc/djinterp/c/dstdlib.h"  // d_getenv_dup
#include "../../../../../../inc/djinterp/modules/test/c/test_suite.h"  // D_TEST_EXPECT
// re_std
#include "../../../../../../inc/re_std/cpp/cstdint/cstdint.hpp"  // re_std::int64_t


namespace face = djinterp::db::face;


//==============================================================================
// SUPPORT
//==============================================================================

// dj_internal_tests_neo4j_face_run
//   struct: the server, and the run's label, "" where there is no server.
struct dj_internal_tests_neo4j_face_run
{
    std::string uri;
    std::string user;
    std::string password;
    std::string label;
    std::string why;       // the reason there is none
};

/**
 * @brief The run's settings, made when they are first asked for.
 *
 * @return the one there is.
 */
static
struct dj_internal_tests_neo4j_face_run&
d_internal_tests_neo4j_face_run()
{
    static struct dj_internal_tests_neo4j_face_run run;

    return run;
}

/**
 * @brief An environment variable, or a default where it is not set.
 *
 * @param[in] _name     the variable.
 * @param[in] _default  the default.
 * @return its value.
 */
static
std::string
d_internal_tests_neo4j_face_variable(
    const char* _name,
    const char* _default
)
{
    char*             value = 0;
    const bool        found = ( (d_getenv_dup(_name,
                                              &value) == 0) &&
                                (value != 0) );
    const std::string kept(( (found) &&
                             (value[0] != '\0') ) ? value
                                                  : _default);

    std::free(value);

    return kept;
}

/**
 * @brief Connects a face to the run's server.
 *
 * @param[in,out] _db        the face.
 * @param[in]     _password  the password to give.
 * @param[out]    _why       the reason it was refused; null where not.
 * @return connect_with's result.
 */
static
int
d_internal_tests_neo4j_face_connect(
    face::DNeo4j&      _db,
    const std::string& _password,
    face::DText&       _why
)
{
    const struct dj_internal_tests_neo4j_face_run& run =
        d_internal_tests_neo4j_face_run();
    const struct dj_neo4j_options                  options    =
    {
        NULL, run.user.c_str(), _password.c_str(), NULL, 0u, run.uri.c_str()
    };
    const struct dj_neo4j_setting                  settings[] =
    {
        { D_NEO4J_SETTING_CONNECT_TIMEOUT, 5000ul, NULL },
        { D_NEO4J_SETTING_USER_AGENT, 0ul, "djinterp-face-tests/1" }
    };

    return _db.connect_with(&options,
                            settings,
                            _why);
}

/*
d_tests_neo4j_face_live_open
  Where the server isn't reached the label stays empty, which the first test
fails for and the others are skipped for.
*/
bool
d_tests_neo4j_face_live_open(void)
{
    struct dj_internal_tests_neo4j_face_run& run =
        d_internal_tests_neo4j_face_run();
    face::DNeo4j                             db;
    face::DText                              why;
    std::string                              uuid;

    run.uri      =
        d_internal_tests_neo4j_face_variable("DJINTERP_TEST_NEO4J_URI",
                                             "bolt://127.0.0.1:7687");
    run.user     =
        d_internal_tests_neo4j_face_variable("DJINTERP_TEST_NEO4J_USER",
                                             "neo4j");
    run.password =
        d_internal_tests_neo4j_face_variable("DJINTERP_TEST_NEO4J_PASSWORD",
                                             "");

    if ( (d_internal_tests_neo4j_face_connect(db,
                                              run.password,
                                              why) == 0) &&
         (db.query_text(uuid,
                        "RETURN randomUUID()") == 0) )
    {
        run.label = "Dtest-" + uuid;
    }

    run.why = why.str();

    return true;
}

/*
d_tests_neo4j_face_live_close
  Whatever a test that failed left behind.
*/
bool
d_tests_neo4j_face_live_close(void)
{
    struct dj_internal_tests_neo4j_face_run& run =
        d_internal_tests_neo4j_face_run();
    face::DNeo4j                             db;
    face::DText                              why;

    if ( (!run.label.empty()) &&
         (d_internal_tests_neo4j_face_connect(db,
                                              run.password,
                                              why) == 0) )
    {
        (void)db.drop_constraint(run.label + " c",
                                 D_DB_IF_EXISTS);
        (void)db.drop_index(run.label + " i",
                            D_DB_IF_EXISTS);
        (void)db.delete_nodes(run.label);
    }

    run.label.clear();

    return true;
}

// D_TESTS_NEO4J_FACE_LIVE_OPEN
//   macro: opens a test's face over the run's server; the test is skipped where
// there is none, and fails where it is gone. It returns from the test, which
// only a macro can.
#define D_TESTS_NEO4J_FACE_LIVE_OPEN(_db)                                      \
    do                                                                         \
    {                                                                          \
        face::DText why_not;                                                   \
                                                                               \
        if (d_internal_tests_neo4j_face_run().label.empty())                   \
        {                                                                      \
            D_TEST_SKIP("no server to test against");                          \
        }                                                                      \
                                                                               \
        D_TEST_REQUIRE(d_internal_tests_neo4j_face_connect(                    \
                           (_db),                                              \
                           d_internal_tests_neo4j_face_run().password,         \
                           why_not) == 0);                                     \
    }                                                                          \
    while (false)


//==============================================================================
// A SERVER
//==============================================================================

/*
d_tests_neo4j_face_live_reach
  connected, and refused in the server's words
  Tests the following:
  - the server is reached, which every other test needs, and answers
  - a wrong password: the server's code, its words, the face as it was
*/
bool
d_tests_neo4j_face_live_reach(void)
{
    const struct dj_internal_tests_neo4j_face_run& run =
        d_internal_tests_neo4j_face_run();
    face::DNeo4j                                   db;
    face::DText                                    why;

    if (!D_TEST_EXPECT(!run.label.empty()))
    {
        d_test_suite_note_current("no server: %s. DJINTERP_TEST_NEO4J_URI, "
                                  "_USER and _PASSWORD name one",
                                  run.why.c_str());

        return false;
    }

    D_TESTS_NEO4J_FACE_LIVE_OPEN(db);
    d_test_suite_note_current("%s",
                              db.server_agent());
    D_TEST_EXPECT( (db.is_open()) &&
                   (db.ping() == 0) );
    D_TEST_EXPECT(db.server_at_least(5u,
                                     0u,
                                     0u));

    struct dj_neo4j* const held   = db.handle();
    const int              result =
        d_internal_tests_neo4j_face_connect(db,
                                            "not the password",
                                            why);

    D_TEST_EXPECT( (result != 0) &&
                   (face::DNeo4j::result_is_server(result)) );
    D_TEST_EXPECT( (!why.is_null()) &&
                   (why.c_str()[0] != '\0') );
    D_TEST_EXPECT( (db.handle() == held) &&
                   (db.ping() == 0) );
    D_TEST_EXPECT(db.close() == 0);

    return true;
}

/*
d_tests_neo4j_face_live_values
  C++'s types there and back
  Tests the following:
  - a node made from typed parameters, and read back by its properties' names
  - a list and a map, a date, a text with a NUL in it, a missing property
  - kept past the cursor that read it
*/
bool
d_tests_neo4j_face_live_values(void)
{
    const std::string            whole("a\0b",
                                       3u);
    const face::DNeo4jValueArg   items[] =
    {
        face::DNeo4jValueArg(1),
        face::DNeo4jValueArg(2)
    };
    const face::DNeo4jParameter  given[] =
    {
        face::DNeo4jParameter("yes",
                              true),
        face::DNeo4jParameter("born",
                              1815),
        face::DNeo4jParameter("half",
                              0.5),
        face::DNeo4jParameter("text",
                              whole),
        face::DNeo4jParameter("list",
                              face::DNeo4jValueArg::list_of(items)),
        face::DNeo4jParameter("day",
                              d_neo4j_value_date(-56270))
    };
    const face::DNeo4jParameter  one[]   =
    {
        face::DNeo4jParameter("all",
                              face::DNeo4jValueArg::map_of(given))
    };
    const std::string&           label =
        d_internal_tests_neo4j_face_run().label;
    const std::string            cypher(
        "CREATE (n:" + face::DNeo4j::quote_identifier(label) +
        ") SET n = $all RETURN n, $all");
    face::DNeo4j                 db;
    face::DNeo4jCursor           cursor;
    face::DNeo4jValue            kept;
    const struct dj_neo4j_value* record  = 0;
    bool                         yes     = false;
    re_std::int64_t              born    = 0;
    double                       half    = 0.0;
    std::string                  text;

    D_TESTS_NEO4J_FACE_LIVE_OPEN(db);
    D_TEST_REQUIRE(db.query_cursor(cursor,
                                   cypher,
                                   one) == 0);
    D_TEST_REQUIRE( (cursor.next(record) == 0) &&
                    (record != 0) );

    const face::DNeo4jValueView node(record[0]);

    D_TEST_EXPECT( (node.type() == D_NEO4J_TYPE_NODE) &&
                   (record[0].as.node->label_count == 1u) );
    D_TEST_EXPECT( (node.find("yes").to_bool(yes) == 0) &&
                   (yes) );
    D_TEST_EXPECT( (node.find("born").to_int64(born) == 0) &&
                   (born == 1815) );
    D_TEST_EXPECT( (node.find("half").to_double(half) == 0) &&
                   (half == 0.5) );
    D_TEST_EXPECT( (node.find("text").to_text(text) == 0) &&
                   (text == whole) );
    D_TEST_EXPECT( (node.find("list")[1u].to_int64(born) == 0) &&
                   (born == 2) );
    D_TEST_EXPECT( (node.find("day").format(text) == 0) &&
                   (text == "1815-12-10") );
    D_TEST_EXPECT(node.find("none").to_text(text) == D_DB_INVALID_ARGUMENT);
    D_TEST_EXPECT(face::DNeo4jValueView(record[1]).equal(one[0].value));
    D_TEST_EXPECT(kept.copy(node) == 0);
    D_TEST_EXPECT(cursor.close() == 0);
    D_TEST_EXPECT( (kept.view().find("text").to_text(text) == 0) &&
                   (text == whole) );
    D_TEST_EXPECT(db.delete_nodes(label) == 0);

    return true;
}

/*
d_tests_neo4j_face_live_cursor
  many records, one at a time and by page
  Tests the following:
  - 2,500 read one by one, in batches of 1,000, and in pages of 700
  - columns; two cursors open together in a transaction
*/
bool
d_tests_neo4j_face_live_cursor(void)
{
    const face::DNeo4jParameter  count[] = { face::DNeo4jParameter("n",
                                                                   2500) };
    face::DNeo4j                 db;
    face::DNeo4jCursor           cursor;
    face::DNeo4jCursor           second;
    face::DRows                  page;
    const struct dj_neo4j_value* record  = 0;
    re_std::int64_t              sum     = 0;
    std::size_t                  read    = 0u;
    const char* const            cypher  =
        "UNWIND range(1, $n) AS i RETURN i, toString(i) AS t";

    D_TESTS_NEO4J_FACE_LIVE_OPEN(db);
    D_TEST_EXPECT(db.set_fetch_size(1000) == 0);
    D_TEST_REQUIRE(db.query_cursor(cursor,
                                   cypher,
                                   count) == 0);
    D_TEST_EXPECT( (cursor.column_count() == 2u) &&
                   (cursor.column_name(1u) == std::string("t")) );

    while ( (cursor.next(record) == 0) &&
            (record) )
    {
        re_std::int64_t i = 0;

        (void)face::DNeo4jValueView(record).to_int64(i);
        sum += i;
        ++read;
    }

    D_TEST_EXPECT( (read == 2500u) &&
                   (sum == 3126250) );
    read = 0u;

    {
        face::DTransaction<face::DNeo4j> work(db);

        D_TEST_EXPECT(work.is_active());
        D_TEST_REQUIRE(db.query_cursor(cursor,
                                       cypher,
                                       count) == 0);
        D_TEST_REQUIRE(db.query_cursor(second,
                                       cypher,
                                       count) == 0);

        while ( (cursor.fetch(700u,
                              page) == 0) &&
                (!page.empty()) )
        {
            read += page.row_count();
        }

        D_TEST_EXPECT(read == 2500u);
        D_TEST_EXPECT( (second.next(record) == 0) &&
                       (record != 0) );
        D_TEST_EXPECT(work.commit() == 0);
    }

    return true;
}

// dj_internal_tests_neo4j_face_work
//   struct: what a transaction's work counts, and what it is to answer.
struct dj_internal_tests_neo4j_face_work
{
    int runs;    // how often it ran
    int answer;  // what it returns where its statement went well
};

/**
 * @brief A transaction's work, in the layer's own form: a node made.
 *
 * @param[in,out] _db    the handle.
 * @param[in,out] _user  a struct dj_internal_tests_neo4j_face_work.
 * @return the statement's failure, or the answer it is to give.
 */
static
int
d_internal_tests_neo4j_face_make(
    struct dj_neo4j* _db,
    void*            _user
)
{
    struct dj_internal_tests_neo4j_face_work* const work =
        static_cast<struct dj_internal_tests_neo4j_face_work*>(_user);
    const std::string&                              label =
        d_internal_tests_neo4j_face_run().label;
    const int                                       result =
        d_neo4j_execf(_db,
                      "CREATE (:%I)",
                      label.c_str());

    ++work->runs;

    return (result != 0) ? result
                         : work->answer;
}

/*
d_tests_neo4j_face_live_transactions
  a guard, and work run whole
  Tests the following:
  - what a guard was not told to commit is gone; what it was stays
  - work that answers 0 is committed, and any other answer rolls it back
  - from C++11 what a callable throws rolls back too
*/
bool
d_tests_neo4j_face_live_transactions(void)
{
    const std::string&                       label =
        d_internal_tests_neo4j_face_run().label;
    face::DNeo4j                             db;
    struct dj_internal_tests_neo4j_face_work work  = { 0, 0 };
    re_std::int64_t                          count = -1;

    D_TESTS_NEO4J_FACE_LIVE_OPEN(db);

    {
        face::DTransaction<face::DNeo4j> guard(db);

        D_TEST_EXPECT(d_internal_tests_neo4j_face_make(db.handle(),
                                                       &work) == 0);
        D_TEST_EXPECT( (db.count_nodes(label,
                                       count) == 0) &&
                       (count == 1) );
    }

    D_TEST_EXPECT( (db.count_nodes(label,
                                   count) == 0) &&
                   (count == 0) );

    {
        face::DTransaction<face::DNeo4j> guard(db);

        D_TEST_EXPECT(d_internal_tests_neo4j_face_make(db.handle(),
                                                       &work) == 0);
        D_TEST_EXPECT(guard.commit() == 0);
    }

    D_TEST_EXPECT(db.bookmark()[0] != '\0');
    D_TEST_EXPECT(db.transact(0,
                              &d_internal_tests_neo4j_face_make,
                              &work) == 0);
    work.answer = 42;
    D_TEST_EXPECT(db.transact(0,
                              &d_internal_tests_neo4j_face_make,
                              &work) == 42);
    D_TEST_EXPECT(work.runs == 4);
    D_TEST_EXPECT( (db.count_nodes(label,
                                   count) == 0) &&
                   (count == 2) );
#if ( (D_ENV_LANG_IS_CPP11_OR_HIGHER) &&                                       \
      (D_ENV_CPP98_HAS_EXCEPTION == 1) )
    bool caught = false;

    try
    {
        (void)db.transact([&label](face::DNeo4j& _db) -> int
                          {
                              (void)_db.execf("CREATE (:%I)",
                                              label.c_str());

                              throw label;
                          });
    }
    catch (const std::string& _thrown)
    {
        caught = (_thrown == label);
    }

    D_TEST_EXPECT(caught);
    D_TEST_EXPECT( (!db.in_transaction())        &&
                   (db.count_nodes(label,
                                   count) == 0)  &&
                   (count == 2) );
#endif
    D_TEST_EXPECT( (db.delete_nodes(label,
                                    count) == 0) &&
                   (count == 2) );

    return true;
}

/*
d_tests_neo4j_face_live_catalog
  a label, a constraint, an index
  Tests the following:
  - listed in a std::vector and a face::DNameList; described, as rows
  - a second node of a value kept from being made
*/
bool
d_tests_neo4j_face_live_catalog(void)
{
    const std::string&          label =
        d_internal_tests_neo4j_face_run().label;
    const std::string           constraint(label + " c");
    const std::string           index(label + " i");
    const std::string           made("CREATE (:" +
                                     face::DNeo4j::quote_identifier(label) +
                                     " {k: $k})");
    const face::DNeo4jParameter one[] = { face::DNeo4jParameter("k",
                                                                1) };
    face::DNeo4j                db;
    std::vector<std::string>    names;
    face::DNameList             list;
    face::DRows                 rows;

    D_TESTS_NEO4J_FACE_LIVE_OPEN(db);
    D_TEST_EXPECT(!db.has_label(label));
    D_TEST_REQUIRE(db.create_constraint(constraint,
                                        label,
                                        "n.k IS UNIQUE",
                                        0u) == 0);
    D_TEST_REQUIRE(db.create_index(index,
                                   label,
                                   "n.t",
                                   0,
                                   D_NEO4J_INDEX_TEXT) == 0);
    D_TEST_EXPECT(db.await_indexes(index,
                                   60u) == 0);
    D_TEST_EXPECT(db.exec_params(made,
                                 one) == 0);
    D_TEST_EXPECT(db.exec_params(
        made,
        one) == D_NEO4J_ERROR_SCHEMA_CONSTRAINT_VALIDATION_FAILED);
    D_TEST_EXPECT(db.has_label(label));
    D_TEST_EXPECT( (db.list_labels(list) == 0) &&
                   (list.contains(label)) );
    D_TEST_EXPECT( (db.list_constraints(label,
                                        0u,
                                        names) == 0)  &&
                   (names.size() == 1u)               &&
                   (names[0] == constraint) );
    D_TEST_EXPECT( (db.list_indexes(label,
                                    0u,
                                    names) == 0) &&
                   (names.size() == 2u) );
    D_TEST_EXPECT( (db.describe_indexes(label,
                                        0u,
                                        rows) == 0)  &&
                   (rows.row_count() == 2u)          &&
                   (rows.column_count() == 9u) );
    D_TEST_EXPECT(db.drop_index(index,
                                0u) == 0);
    D_TEST_EXPECT(db.drop_index(index,
                                0u) == D_NEO4J_ERROR_SCHEMA_INDEX_NOT_FOUND);
    D_TEST_EXPECT(db.drop_constraint(constraint,
                                     0u) == 0);
    D_TEST_EXPECT(db.delete_nodes(label) == 0);

    return true;
}
