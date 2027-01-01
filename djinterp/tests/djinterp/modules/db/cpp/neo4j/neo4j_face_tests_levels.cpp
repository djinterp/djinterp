/*******************************************************************************
* djinterp [db]                                      neo4j_face_tests_levels.cpp
*
* What each level of C++ adds to the face, from C++11's moves to C++23's
* std::expected; below its level a test is skipped.
*
*
* requires:  C++98 <--> C++26
* path:      /tests/djinterp/modules/db/cpp/neo4j/neo4j_face_tests_levels.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.30
*******************************************************************************/
#include "./neo4j_face_tests.hpp"  // corresponding header
// std
#include <cstring>  // std::strcmp
#include <string>   // std::string
#include <vector>   // std::vector
// djinterp
#include "../../../../../../inc/djinterp/modules/test/c/test_suite.h"  // D_TEST_EXPECT
// re_std
#include "../../../../../../inc/re_std/cpp/cstdint/cstdint.hpp"  // re_std::int64_t

// std, by level: what the forms each level adds take and return
#if D_ENV_LANG_IS_CPP11_OR_HIGHER
    #include <stdexcept>  // std::runtime_error
    #include <utility>    // std::move
#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER
#if D_INTERNAL_DB_FACE_OPTIONAL
    #include <optional>  // std::optional
#endif  // D_INTERNAL_DB_FACE_OPTIONAL
#if D_INTERNAL_DB_FACE_SPAN
    #include <span>  // std::span
#endif  // D_INTERNAL_DB_FACE_SPAN


namespace face = djinterp::db::face;


//==============================================================================
// SUPPORT
//==============================================================================

// D_TESTS_NEO4J_FACE_ONE
//   macro: what a server says of a statement that returns one value.
#define D_TESTS_NEO4J_FACE_ONE(_value)                                         \
    "SUCCESS {fields: ['a']}\nRECORD [" _value "]\nSUCCESS {}"

#if ( (D_ENV_LANG_IS_CPP20_OR_HIGHER) &&                                       \
      (D_ENV_CPP_FEATURE_LANG_CONSTINIT) )
// dj_internal_tests_neo4j_unopened
//   object: a face at namespace scope, made at compile time: no constructor
// runs at start-up.
static constinit face::DNeo4j dj_internal_tests_neo4j_unopened;
#endif  // C++20 constinit


//==============================================================================
// LEVELS
//==============================================================================
#if D_ENV_LANG_IS_CPP11_OR_HIGHER

/*
d_tests_neo4j_level_moves
  C++11: moves, and an explicit bool
  Tests the following:
  - a handle, a cursor and a value moved, the one moved from left empty, the
    one moved into letting go what it had
*/
bool
d_tests_neo4j_level_moves(void)
{
    struct dj_tests_neo4j_server server;  // filled before it is read
    face::DNeo4j                 db(d_tests_neo4j_open(&server,
                                                       508u,
                                                       NULL,
                                                       0u));
    face::DNeo4j                 moved(std::move(db));

    D_TEST_REQUIRE(static_cast<bool>(moved));
    D_TEST_EXPECT(!static_cast<bool>(db));
    db = std::move(moved);
    D_TEST_EXPECT( (db.is_open()) &&
                   (moved.handle() == nullptr) );

    face::DNeo4jCursor cursor;

    d_tests_neo4j_say(&server,
                      D_TESTS_NEO4J_FACE_ONE("1"));
    D_TEST_EXPECT(db.query_cursor(cursor,
                                  "RETURN 1") == 0);

    face::DNeo4jCursor other(std::move(cursor));

    D_TEST_EXPECT( (!static_cast<bool>(cursor)) &&
                   (static_cast<bool>(other)) );
    cursor = std::move(other);
    D_TEST_EXPECT(cursor.close() == 0);

    face::DNeo4jValue value;

    D_TEST_EXPECT(value.copy(face::DNeo4jValueArg("x")) == 0);

    face::DNeo4jValue taken(std::move(value));

    D_TEST_EXPECT( (!static_cast<bool>(value)) &&
                   (static_cast<bool>(taken)) );
    value = std::move(taken);
    D_TEST_EXPECT(value.is_held());
    d_tests_neo4j_face_sent(server);

    return d_tests_neo4j_done(db.release(),
                              &server);
}

#else

/*
d_tests_neo4j_level_moves
  Below its level there is nothing to test.
*/
bool
d_tests_neo4j_level_moves(void)
{
    D_TEST_SKIP("moves came with C++11");
}

#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER

#if D_ENV_LANG_IS_CPP11_OR_HIGHER

/*
d_tests_neo4j_level_formats
  C++11: the f forms
  Tests the following:
  - each, with names, texts and numbers, into every kind of result
  - a format built at run time
*/
bool
d_tests_neo4j_level_formats(void)
{
    struct dj_tests_neo4j_server server;  // filled before it is read
    face::DNeo4j                 db(d_tests_neo4j_open(&server,
                                                       508u,
                                                       NULL,
                                                       0u));
    re_std::int64_t              number = 0;
    double                       real   = 0.0;
    bool                         truth  = false;
    face::DText                  owned;
    std::string                  copied;
    face::DRows                  rows;
    const std::string            built("CREATE (:%I {n: %d})");

    D_TEST_REQUIRE(db.is_open());
    d_tests_neo4j_say(&server,
                      D_TESTS_NEO4J_FACE_ONE("1") "\n"
                      D_TESTS_NEO4J_FACE_ONE("7") "\n"
                      D_TESTS_NEO4J_FACE_ONE("0.5") "\n"
                      D_TESTS_NEO4J_FACE_ONE("true") "\n"
                      D_TESTS_NEO4J_FACE_ONE("'x'") "\n"
                      D_TESTS_NEO4J_FACE_ONE("'y'") "\n"
                      D_TESTS_NEO4J_FACE_ONE("'z'") "\n"
                      D_TESTS_NEO4J_FACE_ONE("1"));
    D_TEST_EXPECT(db.execf("CREATE (:%I {t: %Q, n: %d})",
                           "a b",
                           "it's",
                           5) == 0);
    D_TEST_EXPECT( (db.query_int64f(number,
                                    "RETURN %d",
                                    7) == 0) &&
                   (number == 7) );
    D_TEST_EXPECT( (db.query_doublef(real,
                                     "RETURN %f",
                                     0.5) == 0) &&
                   (real == 0.5) );
    D_TEST_EXPECT( (db.query_boolf(truth,
                                   "RETURN %s",
                                   "true") == 0) &&
                   (truth) );
    D_TEST_EXPECT( (db.query_textf(owned,
                                   "RETURN %Q",
                                   "x") == 0) &&
                   (std::strcmp(owned.c_str(),
                                "x") == 0) );
    D_TEST_EXPECT( (db.query_textf(copied,
                                   "RETURN %Q",
                                   "y") == 0) &&
                   (copied == "y") );
    D_TEST_EXPECT( (db.query_rowsf(rows,
                                   "RETURN %Q",
                                   "z") == 0) &&
                   (rows.row_count() == 1u) );
    D_TEST_EXPECT(db.execf(face::runtime_format(built),
                           "c",
                           3) == 0);
    D_TEST_EXPECT(d_tests_neo4j_hears(&server,
                                      "RUN 'CREATE (:`a b` {t: "
                                      "\\'it\\\\\\'s\\', n: 5})' {} {}\n"
                                      "PULL {n: 1000}"));
    d_tests_neo4j_face_sent(server);

    return d_tests_neo4j_done(db.release(),
                              &server);
}

#else

/*
d_tests_neo4j_level_formats
  Below its level there is nothing to test.
*/
bool
d_tests_neo4j_level_formats(void)
{
    D_TEST_SKIP("the f forms came with C++11");
}

#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER

#if D_ENV_LANG_IS_CPP11_OR_HIGHER

/*
d_tests_neo4j_level_braces
  C++11: parameters in braces
  Tests the following:
  - typed by what is written: texts, numbers, null, a list and a map in them
  - bookmarks in braces
*/
bool
d_tests_neo4j_level_braces(void)
{
    struct dj_tests_neo4j_server server;  // filled before it is read
    face::DNeo4j                 db(d_tests_neo4j_open(&server,
                                                       508u,
                                                       NULL,
                                                       0u));
    face::DRows                  rows;
    face::DNeo4jCursor           cursor;
    const std::string            name("Ada");

    D_TEST_REQUIRE(db.is_open());
    d_tests_neo4j_say(&server,
                      D_TESTS_NEO4J_FACE_ONE("1") "\n"
                      D_TESTS_NEO4J_FACE_ONE("1") "\n"
                      D_TESTS_NEO4J_FACE_ONE("1") "\n"
                      D_TESTS_NEO4J_FACE_ONE("1"));
    D_TEST_EXPECT(db.exec_params("A",
                                 { { "name", name },
                                   { "born", 1815 },
                                   { "gone", nullptr },
                                   { "yes", true },
                                   { "half", 0.5 } }) == 0);
    D_TEST_EXPECT(db.query_rows_params(
        rows,
        "B",
        { { "list", face::DNeo4jValueArg::list_of({ 1, "two", nullptr }) },
          { "map",
            face::DNeo4jValueArg::map_of({ { "city", "Rome" } }) } }) == 0);
    D_TEST_EXPECT(db.query_cursor(cursor,
                                  "C",
                                  { { "x", 1 } }) == 0);
    D_TEST_EXPECT(db.set_bookmarks({ "b1", "b2" }) == 0);
    D_TEST_EXPECT(db.exec_params("D",
                                 {}) == 0);
    D_TEST_EXPECT(d_tests_neo4j_hears(&server,
                                      "RUN 'A' {name: 'Ada', born: 1815, "
                                      "gone: null, yes: true, half: 0.5} {}\n"
                                      "PULL {n: 1000}\n"
                                      "RUN 'B' {list: [1, 'two', null], "
                                      "map: {city: 'Rome'}} {}\n"
                                      "PULL {n: 1000}\n"
                                      "RUN 'C' {x: 1} {}\n"
                                      "PULL {n: 1000}\n"
                                      "RUN 'D' {} {bookmarks: ['b1', 'b2']}\n"
                                      "PULL {n: 1000}"));
    D_TEST_EXPECT(cursor.close() == 0);

    return d_tests_neo4j_done(db.release(),
                              &server);
}

#else

/*
d_tests_neo4j_level_braces
  Below its level there is nothing to test.
*/
bool
d_tests_neo4j_level_braces(void)
{
    D_TEST_SKIP("initializer lists came with C++11");
}

#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER

#if D_ENV_LANG_IS_CPP11_OR_HIGHER

/*
d_tests_neo4j_level_transact
  C++11: any callable, and what it throws
  Tests the following:
  - a lambda run in a transaction of its own, given the face, and committed
  - its failure, which rolls back; and what it throws, which does too and goes
    on to the caller
*/
bool
d_tests_neo4j_level_transact(void)
{
    struct dj_tests_neo4j_server server;  // filled before it is read
    face::DNeo4j                 db(d_tests_neo4j_open(&server,
                                                       508u,
                                                       NULL,
                                                       0u));
    int                          runs = 0;

    D_TEST_REQUIRE(db.is_open());
    d_tests_neo4j_say(
        &server,
        "SUCCESS {}\n" D_TESTS_NEO4J_FACE_ONE("1") "\nSUCCESS {}\n"
        "SUCCESS {}\nSUCCESS {}\n"
        "SUCCESS {}\nSUCCESS {}");

    const auto work = [&runs](face::DNeo4j& _db)
    {
        ++runs;

        return _db.exec("CREATE ()");
    };

    D_TEST_EXPECT( (db.transact(work) == 0) &&
                   (runs == 1) );
    D_TEST_EXPECT(d_tests_neo4j_hears(&server,
                                      "BEGIN {}\nRUN 'CREATE ()' {} {}\n"
                                      "PULL {n: 1000}\nCOMMIT"));
    D_TEST_EXPECT(db.transact([](face::DNeo4j&)
                              {
                                  return 42;
                              }) == 42);
    D_TEST_EXPECT(d_tests_neo4j_hears(&server,
                                      "BEGIN {}\nROLLBACK"));

#if (D_ENV_CPP98_HAS_EXCEPTION == 1)
    bool caught = false;

    try
    {
        (void)db.transact(nullptr,
                          [](face::DNeo4j&) -> int
                          {
                              throw std::runtime_error("no more");
                          });
    }
    catch (const std::runtime_error& _thrown)
    {
        caught = (std::strcmp(_thrown.what(),
                              "no more") == 0);
    }

    D_TEST_EXPECT(caught);
    D_TEST_EXPECT(d_tests_neo4j_hears(&server,
                                      "BEGIN {}\nROLLBACK"));
#endif
    D_TEST_EXPECT(!db.in_transaction());

    return d_tests_neo4j_done(db.release(),
                              &server);
}

#else

/*
d_tests_neo4j_level_transact
  Below its level there is nothing to test.
*/
bool
d_tests_neo4j_level_transact(void)
{
    D_TEST_SKIP("transact takes a callable from C++11");
}

#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER

#if D_INTERNAL_DB_FACE_OPTIONAL

/*
d_tests_neo4j_level_optional
  C++17: std::optional, deduced guards
  Tests the following:
  - a text, null and a failure into a std::optional
  - a guard that deduces its face
*/
bool
d_tests_neo4j_level_optional(void)
{
    struct dj_tests_neo4j_server server;  // filled before it is read
    face::DNeo4j                 db(d_tests_neo4j_open(&server,
                                                       508u,
                                                       NULL,
                                                       0u));
    std::optional<std::string>   maybe("kept?");

    D_TEST_REQUIRE(db.is_open());
    d_tests_neo4j_say(&server,
                      D_TESTS_NEO4J_FACE_ONE("null") "\n"
                      D_TESTS_NEO4J_FACE_ONE("'x'") "\n"
                      D_TESTS_NEO4J_FACE_ONE("'y'") "\n"
                      D_TESTS_NEO4J_FACE_ONE("'neo4j'") "\n"
                      "SUCCESS {}\nSUCCESS {}");
    D_TEST_EXPECT( (db.query_text(maybe,
                                  "RETURN null") == 0) &&
                   (!maybe) );
    D_TEST_EXPECT( (db.query_text(maybe,
                                  "RETURN 'x'") == 0) &&
                   (maybe == "x") );
    D_TEST_EXPECT( (db.query_textf(maybe,
                                   "RETURN %Q",
                                   "y") == 0) &&
                   (maybe == "y") );
    D_TEST_EXPECT( (db.current_database(maybe) == 0) &&
                   (maybe == "neo4j") );

    const face::DNeo4jValueArg  one(1);
    const face::DNeo4jValueView nothing;

    D_TEST_EXPECT( (nothing.format(maybe) == D_DB_INVALID_ARGUMENT) &&
                   (!maybe) );
    D_TEST_EXPECT( (face::DNeo4jValueView(one).to_json(maybe) == 0) &&
                   (maybe == "1") );

    {
        face::DTransaction work(db);

        D_TEST_EXPECT(work.is_active());
    }

    D_TEST_EXPECT(!db.in_transaction());
    d_tests_neo4j_face_sent(server);

    return d_tests_neo4j_done(db.release(),
                              &server);
}

#else

/*
d_tests_neo4j_level_optional
  Below its level there is nothing to test.
*/
bool
d_tests_neo4j_level_optional(void)
{
    D_TEST_SKIP("std::optional came with C++17");
}

#endif  // D_INTERNAL_DB_FACE_OPTIONAL

#if D_INTERNAL_DB_FACE_SPAN

/*
d_tests_neo4j_level_span
  C++20: std::span, UTF-8, constinit
  Tests the following:
  - parameters, settings, bookmarks, a list and a vector from spans
  - a UTF-8 literal as a statement; the face as a transactional one, which has
    no savepoints
*/
bool
d_tests_neo4j_level_span(void)
{
    D_STATIC_ASSERT(face::transactional<face::DNeo4j>,
                    "a transaction guard takes the face");
    D_STATIC_ASSERT(!face::connection<face::DNeo4j>,
                    "Neo4j has no savepoints");

    struct dj_tests_neo4j_server             server;  // filled before it is read
    face::DNeo4j                             db(d_tests_neo4j_open(&server,
                                                                   508u,
                                                                   NULL,
                                                                   0u));
    const std::vector<face::DNeo4jParameter> grown
    {
        { "a", 1 },
        { "b", "x" }
    };
    const std::vector<const char*>           marks{ "b1" };
    const std::vector<float>                 numbers{ 0.5f, 1.5f };
    const std::vector<face::DNeo4jValueArg>  items{ 1, "two" };
    const struct dj_neo4j_setting            settings[] =
    {
        { D_NEO4J_SETTING_TLS, 99ul, nullptr }
    };
    face::DText                              why;

    D_TEST_REQUIRE(db.is_open());
    d_tests_neo4j_say(&server,
                      D_TESTS_NEO4J_FACE_ONE("1"));
    D_TEST_EXPECT(db.set_bookmarks(std::span<const char* const>(marks)) == 0);
    D_TEST_EXPECT(
        db.exec_params(u8"RETURN $a",
                       std::span<const face::DNeo4jParameter>(grown)) == 0);
    D_TEST_EXPECT(d_tests_neo4j_hears(&server,
                                      "RUN 'RETURN $a' {a: 1, b: 'x'} "
                                      "{bookmarks: ['b1']}\nPULL {n: 1000}"));

    const face::DNeo4jValueArg vector(
        face::DNeo4jValueArg::vector_of(std::span<const float>(numbers)));
    const face::DNeo4jValueArg list(face::DNeo4jValueArg::list_of(
        std::span<const face::DNeo4jValueArg>(items)));

    D_TEST_EXPECT( (vector.type == D_NEO4J_TYPE_VECTOR) &&
                   (vector.size == 2u) );
    D_TEST_EXPECT( (list.type == D_NEO4J_TYPE_LIST) &&
                   (list.size == 2u) );

    const std::span<const struct dj_neo4j_setting> span(settings);

    D_TEST_EXPECT(db.connect_with(nullptr,
                                  span) == D_DB_INVALID_ARGUMENT);
    D_TEST_EXPECT( (db.connect_with(nullptr,
                                    span,
                                    why) == D_DB_INVALID_ARGUMENT) &&
                   (!why.is_null()) );
#if (D_ENV_CPP_FEATURE_LANG_CONSTINIT)
    D_TEST_EXPECT(!dj_internal_tests_neo4j_unopened.is_open());
#endif

    return d_tests_neo4j_done(db.release(),
                              &server);
}

#else

/*
d_tests_neo4j_level_span
  Below its level there is nothing to test.
*/
bool
d_tests_neo4j_level_span(void)
{
    D_TEST_SKIP("std::span came with C++20");
}

#endif  // D_INTERNAL_DB_FACE_SPAN

#if D_INTERNAL_DB_FACE_EXPECTED

/*
d_tests_neo4j_level_expected
  C++23: std::expected
  Tests the following:
  - a value of each kind, or the layer's result; a cursor and its records; what
    a view reads
*/
bool
d_tests_neo4j_level_expected(void)
{
    struct dj_tests_neo4j_server server;  // filled before it is read
    face::DNeo4j                 db(d_tests_neo4j_open(&server,
                                                       508u,
                                                       NULL,
                                                       0u));

    D_TEST_REQUIRE(db.is_open());
    d_tests_neo4j_say(&server,
                      D_TESTS_NEO4J_FACE_ONE("7") "\n"
                      D_TESTS_NEO4J_FACE_ONE("'x'") "\n"
                      D_TESTS_NEO4J_FACE_ONE("'y'") "\n"
                      D_TESTS_NEO4J_FACE_ONE("1") "\n"
                      D_TESTS_NEO4J_FACE_ONE("'a'") "\n"
                      D_TESTS_NEO4J_FACE_ONE("5") "\n"
                      D_TESTS_NEO4J_FACE_ONE("'Ada'"));
    D_TEST_EXPECT(db.query_int64("RETURN 7") == 7);
    D_TEST_EXPECT(db.query_text("RETURN 'x'")->str() == "x");
    D_TEST_EXPECT(db.query_textf("RETURN %Q",
                                 "y")->str() == "y");
    D_TEST_EXPECT(db.has_label_s("x").value_or(false));
    D_TEST_EXPECT(db.list_labels()->size() == 1u);
    D_TEST_EXPECT(db.count_nodes("x") == 5);
    D_TEST_EXPECT(db.summary().has_value());

    auto cursor = db.query_cursor("RETURN $x",
                                  { { "x", 1 } });

    D_TEST_REQUIRE(cursor.has_value());

    const auto record = cursor->next();

    D_TEST_REQUIRE( (record.has_value()) &&
                    (*record != nullptr) );

    const face::DNeo4jValueView name(*record);

    D_TEST_EXPECT(name.to_text() == "Ada");
    D_TEST_EXPECT(name.to_int64().error_or(0) == D_DB_MISMATCH);
    D_TEST_EXPECT(name.to_json()->str() == "\"Ada\"");
    D_TEST_EXPECT(cursor->fetch(5u)->empty());
    D_TEST_EXPECT(cursor->close() == 0);
    d_tests_neo4j_face_sent(server);

    return d_tests_neo4j_done(db.release(),
                              &server);
}

#else

/*
d_tests_neo4j_level_expected
  Below its level there is nothing to test.
*/
bool
d_tests_neo4j_level_expected(void)
{
    D_TEST_SKIP("std::expected came with C++23");
}


#endif  // D_INTERNAL_DB_FACE_EXPECTED
