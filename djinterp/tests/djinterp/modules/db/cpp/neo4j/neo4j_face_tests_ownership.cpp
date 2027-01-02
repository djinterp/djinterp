/*******************************************************************************
* djinterp [db]                                   neo4j_face_tests_ownership.cpp
*
* What the face owns: a handle, a cursor and a transaction, each ended when its
* object goes, given up or traded; how it connects; and what it answers without
* a handle.
*
*
* requires:  C++98 <--> C++26
* path:      /tests/djinterp/modules/db/cpp/neo4j/neo4j_face_tests_ownership.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.30
*******************************************************************************/
#include "./neo4j_face_tests.hpp"  // corresponding header
// std
#include <cstring>  // std::strcmp, std::strstr
#include <string>   // std::string
// djinterp
#include "../../../../../../inc/djinterp/modules/test/c/test_suite.h"  // D_TEST_EXPECT
// re_std
#include "../../../../../../inc/re_std/cpp/cstdint/cstdint.hpp"  // re_std::int64_t


namespace face = djinterp::db::face;


//==============================================================================
// SUPPORT
//==============================================================================

/*
d_tests_neo4j_face_sent
  Every message there is, joined; the server gives an empty one when there are
no more.
*/
std::string
d_tests_neo4j_face_sent(
    struct dj_tests_neo4j_server& _server
)
{
    std::string sent;

    for (const char* message = d_tests_neo4j_heard(&_server);
         message[0] != '\0';
         message = d_tests_neo4j_heard(&_server))
    {
        sent += message;
        sent += '\n';
    }

    return sent;
}


//==============================================================================
// HANDLES
//==============================================================================

/*
d_tests_neo4j_face_owns
  a handle
  Tests the following:
  - closed when its face goes, and by close; the server is told
  - given up and taken, kept by a reset to itself, traded by swap
*/
bool
d_tests_neo4j_face_owns(void)
{
    struct dj_tests_neo4j_server server;  // filled before it is read
    struct dj_neo4j*             raw = d_tests_neo4j_open(&server,
                                                          508u,
                                                          NULL,
                                                          0u);

    D_TEST_REQUIRE(raw != 0);

    {
        face::DNeo4j first(raw);
        face::DNeo4j second;

        D_TEST_EXPECT( (first.handle() == raw) &&
                       (first.is_open()) );
        D_TEST_EXPECT( (second.handle() == 0) &&
                       (!second.is_open()) );
        first.swap(second);
        D_TEST_EXPECT( (first.handle() == 0) &&
                       (second.handle() == raw) );
        swap(first,
             second);
        first.reset(raw);
        D_TEST_EXPECT(first.handle() == raw);
        D_TEST_EXPECT( (first.release() == raw) &&
                       (first.handle() == 0) );
        second.reset(raw);
        D_TEST_EXPECT(d_tests_neo4j_face_sent(server) == "");
    }

    D_TEST_EXPECT(d_tests_neo4j_hears(&server,
                                      "GOODBYE"));
    d_tests_neo4j_server_free(&server);

    // by hand, once
    face::DNeo4j closed(d_tests_neo4j_open(&server,
                                           508u,
                                           NULL,
                                           0u));

    D_TEST_REQUIRE(closed.is_open());
    D_TEST_EXPECT( (closed.close() == 0) &&
                   (closed.handle() == 0) );
    D_TEST_EXPECT(closed.close() == 0);
    D_TEST_EXPECT(d_tests_neo4j_hears(&server,
                                      "GOODBYE"));
    d_tests_neo4j_server_free(&server);

    return true;
}

/*
d_tests_neo4j_face_connects
  a face connected, and not
  Tests the following:
  - over a connection the program made: the new handle in place of the old,
    which is closed
  - refused: the face as it was, and the reason in the words of the server
  - an address that is none, and settings that are none, in each form
*/
bool
d_tests_neo4j_face_connects(void)
{
    const struct dj_neo4j_options options    =
    {
        NULL, "ada", "secret", NULL, 0u, NULL
    };
    const struct dj_neo4j_setting settings[] =
    {
        { D_NEO4J_SETTING_FETCH_SIZE, 10ul, NULL },
        { D_NEO4J_SETTING_TLS, 99ul, NULL }
    };
    struct dj_tests_neo4j_server  first;   // filled before it is read
    struct dj_tests_neo4j_server  second;  // filled before it is read
    struct dj_tests_neo4j_server  third;   // filled before it is read
    face::DText                   why;
    face::DNeo4j                  db(d_tests_neo4j_open(&first,
                                                        508u,
                                                        NULL,
                                                        0u));

    D_TEST_REQUIRE(db.is_open());
    d_tests_neo4j_server_init(&second);
    d_tests_neo4j_say_welcome(&second,
                              508u);
    D_TEST_EXPECT(db.adopt(&second.base,
                           true,
                           &options,
                           &settings[0],
                           1u,
                           why) == 0);
    D_TEST_EXPECT( (why.is_null())  &&
                   (db.is_open())   &&
                   (db.get_fetch_size() == 10) );
    D_TEST_EXPECT(d_tests_neo4j_hears(&first,
                                      "GOODBYE"));

    struct dj_neo4j* const held = db.handle();

    // refused
    d_tests_neo4j_server_init(&third);
    d_tests_neo4j_say_bytes(&third,
                            "00 00 08 05");
    d_tests_neo4j_say(&third,
                      "SUCCESS {server: 'Neo4j/5.26.0', connection_id: 'b'}\n"
                      "FAILURE {neo4j_code: 'Neo.ClientError.Security."
                      "Unauthorized', message: 'who are you'}");
    D_TEST_EXPECT(db.adopt(&third.base,
                           false,
                           &options,
                           NULL,
                           0u,
                           why) == D_NEO4J_ERROR_SECURITY_UNAUTHORIZED);
    D_TEST_EXPECT( (!why.is_null()) &&
                   (std::strstr(why.c_str(),
                                "who are you") != 0) );
    D_TEST_EXPECT( (db.handle() == held) &&
                   (db.is_open()) );

    // what is no address, and no setting
    D_TEST_EXPECT(db.connect_uri("http://localhost") == D_DB_INVALID_ARGUMENT);
    D_TEST_EXPECT(db.connect_uri(std::string()) == D_DB_INVALID_ARGUMENT);
    D_TEST_EXPECT(db.connect_with(&options,
                                  settings) == D_DB_INVALID_ARGUMENT);
    D_TEST_EXPECT(db.connect_with(&options,
                                  settings,
                                  2u) == D_DB_INVALID_ARGUMENT);
    D_TEST_EXPECT(db.connect_with(&options,
                                  settings,
                                  why) == D_DB_INVALID_ARGUMENT);
    D_TEST_EXPECT(!why.is_null());
    D_TEST_EXPECT(db.connect_with(&options,
                                  NULL,
                                  2u,
                                  why) == D_DB_INVALID_ARGUMENT);

    const struct dj_neo4j_options both =
    {
        "localhost", NULL, NULL, NULL, 0u, "bolt://localhost"
    };

    D_TEST_EXPECT(db.connect(&both) == D_DB_INVALID_ARGUMENT);
    D_TEST_EXPECT(db.handle() == held);
    D_TEST_EXPECT(db.close() == 0);
    d_tests_neo4j_server_free(&first);
    d_tests_neo4j_server_free(&second);
    d_tests_neo4j_server_free(&third);

    return true;
}

/*
d_tests_neo4j_face_empty
  a face without a handle
  Tests the following:
  - what the layer answers for NULL: a failure, false, 0, "" or NULL
*/
bool
d_tests_neo4j_face_empty(void)
{
    face::DNeo4j       db;
    face::DNeo4jCursor cursor;
    face::DRows        rows;
    face::DText        text;
    face::DNameList    names;
    re_std::int64_t    number = 7;

    D_TEST_EXPECT(db.ping() == D_DB_INVALID_ARGUMENT);
    D_TEST_EXPECT(db.reconnect() == D_DB_INVALID_ARGUMENT);
    D_TEST_EXPECT(db.exec("RETURN 1") == D_DB_INVALID_ARGUMENT);
    D_TEST_EXPECT( (db.query_int64(number,
                                   "RETURN 1") == D_DB_INVALID_ARGUMENT) &&
                   (number == 7) );
    D_TEST_EXPECT( (db.query_rows(rows,
                                  "RETURN 1") == D_DB_INVALID_ARGUMENT) &&
                   (rows.empty()) );
    D_TEST_EXPECT( (db.query_text(text,
                                  "RETURN 1") == D_DB_INVALID_ARGUMENT) &&
                   (text.is_null()) );
    D_TEST_EXPECT( (db.query_cursor(cursor,
                                    "RETURN 1") == D_DB_INVALID_ARGUMENT) &&
                   (!cursor.is_open()) );
    D_TEST_EXPECT( (db.list_labels(names) == D_DB_INVALID_ARGUMENT) &&
                   (names.empty()) );
    D_TEST_EXPECT( (!db.has_label("a"))    &&
                   (!db.in_transaction())  &&
                   (!db.supports(D_NEO4J_FEATURE_VECTOR)) );
    D_TEST_EXPECT(db.begin() == D_DB_INVALID_ARGUMENT);
    D_TEST_EXPECT(std::strcmp(db.database(),
                              "") == 0);
    D_TEST_EXPECT(std::strcmp(db.server_version(),
                              d_neo4j_server_version(NULL)) == 0);
    D_TEST_EXPECT( (cursor.close() == 0)  &&
                   (cursor.is_done())     &&
                   (cursor.column_count() == 0u) );

    return true;
}


//==============================================================================
// CURSORS AND TRANSACTIONS
//==============================================================================

/*
d_tests_neo4j_cursor_owns
  a cursor
  Tests the following:
  - closed when it goes, which lets go what was not read, and by close
  - given up and taken, traded, and opened into again
*/
bool
d_tests_neo4j_cursor_owns(void)
{
    static const char* const     says =
        "SUCCESS {fields: ['a'], qid: 0}\nRECORD [1]\nRECORD [2]\n"
        "SUCCESS {has_more: true}";
    struct dj_tests_neo4j_server server;  // filled before it is read
    face::DNeo4j                 db(d_tests_neo4j_open(&server,
                                                       508u,
                                                       NULL,
                                                       0u));

    D_TEST_REQUIRE(db.is_open());

    {
        face::DNeo4jCursor           cursor;
        face::DNeo4jCursor           other;
        const struct dj_neo4j_value* record = 0;

        d_tests_neo4j_say(&server,
                          says);
        D_TEST_EXPECT(db.query_cursor(cursor,
                                      "RETURN 1") == 0);
        D_TEST_EXPECT( (cursor.next(record) == 0)  &&
                       (record != 0)               &&
                       (record[0].as.integer == 1) );
        swap(cursor,
             other);
        D_TEST_EXPECT( (!cursor.is_open()) &&
                       (other.is_open()) );

        struct dj_neo4j_cursor* const raw = other.release();

        cursor.reset(raw);
        cursor.reset(raw);
        D_TEST_EXPECT( (cursor.handle() == raw)    &&
                       (cursor.next(record) == 0)  &&
                       (record[0].as.integer == 2) );
        d_tests_neo4j_face_sent(server);
        d_tests_neo4j_say(&server,
                          "SUCCESS {}");
    }

    // what was not read was let go
    D_TEST_EXPECT(d_tests_neo4j_hears(&server,
                                      "DISCARD {n: -1, qid: 0}"));

    // opened into again, and closed by hand, with the statement's failure
    face::DNeo4jCursor cursor;

    d_tests_neo4j_say(&server,
                      "SUCCESS {fields: ['a']}\nSUCCESS {}");
    D_TEST_EXPECT(db.query_cursor(cursor,
                                  "RETURN 1") == 0);
    d_tests_neo4j_say(&server,
                      "SUCCESS {fields: ['a']}\nRECORD [1]\n"
                      "FAILURE {neo4j_code: 'Neo.ClientError.Statement."
                      "ArithmeticError', message: 'by zero'}\nSUCCESS {}");
    D_TEST_EXPECT(db.query_cursor(cursor,
                                  "UNWIND [1, 0] AS a RETURN 1 / a") == 0);
    D_TEST_EXPECT(cursor.close() == D_NEO4J_ERROR_STATEMENT_ARITHMETIC_ERROR);
    D_TEST_EXPECT(!cursor.is_open());
    d_tests_neo4j_face_sent(server);

    return d_tests_neo4j_done(db.release(),
                              &server);
}

/*
d_tests_neo4j_transaction_guard
  face::DTransaction over the face
  Tests the following:
  - committed by hand; rolled back when it goes; one that could not begin
  - its mode, the transaction's options
*/
bool
d_tests_neo4j_transaction_guard(void)
{
    const struct dj_neo4j_transaction_options reading =
    {
        D_NEO4J_ACCESS_READ, 500l, NULL, 0u, 0l
    };
    // filled before it is read
    struct dj_tests_neo4j_server              server;
                                                       // read
    face::DNeo4j                              db(d_tests_neo4j_open(&server,
                                                                    508u,
                                                                    NULL,
                                                                    0u));

    D_TEST_REQUIRE(db.is_open());

    {
        d_tests_neo4j_say(&server,
                          "SUCCESS {}\nSUCCESS {bookmark: 'b1'}");

        face::DTransaction<face::DNeo4j> work(db);

        D_TEST_EXPECT( (work.result() == 0)  &&
                       (work.is_active())    &&
                       (db.in_transaction()) );
        D_TEST_EXPECT( (work.commit() == 0) &&
                       (!work.is_active()) );
    }

    D_TEST_EXPECT(d_tests_neo4j_hears(&server,
                                      "BEGIN {}\nCOMMIT"));

    {
        d_tests_neo4j_say(&server,
                          "SUCCESS {}\nSUCCESS {}");

        face::DTransaction<face::DNeo4j> work(db,
                                              &reading);
        face::DTransaction<face::DNeo4j> second(db);

        D_TEST_EXPECT(work.is_active());
        D_TEST_EXPECT( (second.result() == D_DB_UNSUPPORTED) &&
                       (!second.is_active()) );
    }

    D_TEST_EXPECT(d_tests_neo4j_hears(&server,
                                      "BEGIN {bookmarks: ['b1'], mode: 'r', "
                                      "tx_timeout: 500}\nROLLBACK"));
    D_TEST_EXPECT(!db.in_transaction());

    return d_tests_neo4j_done(db.release(),
                              &server);
}


//==============================================================================
// WITHOUT A HANDLE
//==============================================================================

/*
d_tests_neo4j_face_statics
  what needs no handle
  Tests the following:
  - results, their classes, names, kinds and words, as the layer gives them
  - names and texts quoted, into each kind of string
  - a type's name, and the calendar
*/
bool
d_tests_neo4j_face_statics(void)
{
    static const int results[] =
    {
        0,
        D_NEO4J_ERROR_STATEMENT_SYNTAX_ERROR,
        D_NEO4J_ERROR_TRANSACTION_DEADLOCK_DETECTED,
        D_NEO4J_LAYER_NO_MEMORY,
        D_DB_NOT_FOUND,
        -10054
    };
    face::DText      quoted;
    re_std::int64_t  year  = 0;
    int              month = 0;
    int              day   = 0;

    for (std::size_t i = 0u; i < (sizeof(results) / sizeof(results[0])); ++i)
    {
        const int                    r = results[i];
        const enum dj_db_vendor_kind k = face::DNeo4j::kind_default(r,
                                                                    0,
                                                                    0);

        D_TEST_EXPECT(face::DNeo4j::result_is_server(r) ==
                      d_neo4j_result_is_server(r));
        D_TEST_EXPECT(face::DNeo4j::result_is_connection(r) ==
                      d_neo4j_result_is_connection(r));
        D_TEST_EXPECT(face::DNeo4j::result_is_transient(r) ==
                      d_neo4j_result_is_transient(r));
        D_TEST_EXPECT(face::DNeo4j::result_name(r) ==
                      std::string(d_neo4j_result_name(r)));
        D_TEST_EXPECT(face::DNeo4j::result_message(r) ==
                      std::string(d_neo4j_result_message(r)));
        D_TEST_EXPECT(face::DNeo4j::kind(r) == d_neo4j_kind(r));
        D_TEST_EXPECT(k == d_neo4j_kind_default(r,
                                                NULL,
                                                NULL));
    }

    D_TEST_EXPECT(face::DNeo4j::result_from_name(
                      "Neo.ClientError.Statement.SyntaxError") ==
                  D_NEO4J_ERROR_STATEMENT_SYNTAX_ERROR);
    face::DNeo4j::kind_set(0,
                           0);
    face::DNeo4j::quote_identifier("a`b",
                                   quoted);
    D_TEST_EXPECT(std::strcmp(quoted.c_str(),
                              "`a``b`") == 0);
    D_TEST_EXPECT(face::DNeo4j::quote_identifier("a`b") == "`a``b`");
    face::DNeo4j::quote_literal("it's",
                                quoted);
    D_TEST_EXPECT(std::strcmp(quoted.c_str(),
                              "'it\\'s'") == 0);
    D_TEST_EXPECT(face::DNeo4j::quote_literal(std::string("it's")) ==
                  "'it\\'s'");
    D_TEST_EXPECT(face::DNeo4j::type_name(D_NEO4J_TYPE_DATE) ==
                  std::string("Date"));
    D_TEST_EXPECT(face::DNeo4j::vector_type_size(D_NEO4J_VECTOR_FLOAT32) == 4u);
    D_TEST_EXPECT(face::DNeo4j::days_from_date(1815,
                                               12,
                                               10) == -56270);
    face::DNeo4j::date_from_days(-56270,
                                 year,
                                 month,
                                 day);
    D_TEST_EXPECT( (year == 1815)  &&
                   (month == 12)   &&
                   (day == 10) );

    return true;
}
