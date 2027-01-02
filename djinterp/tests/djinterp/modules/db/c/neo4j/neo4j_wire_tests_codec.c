/*******************************************************************************
* djinterp [db]                                         neo4j_wire_tests_codec.c
*
* PackStream and chunks, as they cross the wire: every form a value may take is
* read, every type a parameter may have is sent, and what is no value, or more
* than the layer takes, is refused without harm.
*   What the server sends here is written byte by byte where its form matters,
* and what the layer sends is read by the harness's own decoder.
*
*
* requires:  C17
* path:      /tests/djinterp/modules/db/c/neo4j/neo4j_wire_tests_codec.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.24
*                                                            revised: 2026.12.28
*******************************************************************************/
#include "./neo4j_wire_tests.h"  // the suite
// std
#include <stdio.h>   // snprintf
#include <stdlib.h>  // free, malloc
#include <string.h>  // memset, strcmp, strlen, strncmp, strstr
// djinterp
#include "../../../../../../inc/djinterp/modules/db/config/c/neo4j/cfg_neo4j_common.h"  // D_CFG_NEO4J_*
// re_std
#include "../../../../../../inc/re_std/c/cstdint/dstdint.h"  // int64_t, INT64_MIN


/**
 * @brief Has the server answer a statement of one column with one record, whose
 *        one value is given byte by byte, and reads it.
 *
 * @param[in,out] _db      the handle.
 * @param[in,out] _server  its server.
 * @param[in]     _digits  the value's bytes.
 * @param[out]    _json    receives the value as JSON; `NULL` where there is
 *                         none.
 * @return what d_neo4j_cursor_next returned.
 *
 * The text is written from a copy of the value, once the cursor it came from is
 * closed, so that each value read is also a value kept.
 */
static
int
d_internal_tests_neo4j_receive(
    struct dj_neo4j*              _db,
    struct dj_tests_neo4j_server* _server,
    const char*                   _digits,
    char**                        _json
)
{
    struct dj_neo4j_cursor*      cursor = NULL;
    const struct dj_neo4j_value* record = NULL;
    struct dj_neo4j_value*       copy   = NULL;
    const size_t                 size   = strlen(_digits) + 16u;
    char* const                  bytes  = (char*)malloc(size);

    *_json = NULL;

    if (!bytes)
    {
        return D_NEO4J_LAYER_NO_MEMORY;
    }

    snprintf(bytes,
             size,
             "B1 71 91 %s",
             _digits);
    d_tests_neo4j_say(_server,
                      "SUCCESS {fields: ['x']}");
    d_tests_neo4j_say_message(_server,
                              bytes,
                              65535u);
    d_tests_neo4j_say(_server,
                      "SUCCESS {}");
    free(bytes);

    int result = d_neo4j_query_cursor(_db,
                                      &cursor,
                                      "RETURN 1",
                                      NULL,
                                      0u);

    if (result != 0)
    {
        return result;
    }

    result = d_neo4j_cursor_next(cursor,
                                 &record);

    if (record)
    {
        D_TEST_EXPECT(d_neo4j_value_copy(&record[0],
                                         &copy) == 0);
        // what the server could not send equals nothing but itself
        D_TEST_EXPECT(d_neo4j_value_equal(&record[0],
                                          copy) ==
                      (record[0].type != D_NEO4J_TYPE_UNSUPPORTED));
    }

    (void)d_neo4j_cursor_close(cursor);

    if (copy)
    {
        (void)d_neo4j_value_to_json(copy,
                                    _json);
    }

    d_db_free(copy);
    (void)d_tests_neo4j_heard(_server);
    (void)d_tests_neo4j_heard(_server);

    return result;
}

/*
d_tests_neo4j_codec_reads
  every form a value may take
  Tests the following:
  - each marker the specification has, the forms a server never chooses for want
    of being the shortest among them
  - each structure, a path that goes along a relationship and back among them
  - each as a copy, which equals it, and is read once the cursor is closed
*/
bool
d_tests_neo4j_codec_reads(void)
{
    static const char* const rows[][2] =
    {
        { "C0", "null" },
        { "C2", "false" },
        { "C3", "true" },
        { "00", "0" },
        { "7F", "127" },
        { "F0", "-16" },
        { "FF", "-1" },
        { "C8 80", "-128" },
        { "C8 2A", "42" },
        { "C9 80 00", "-32768" },
        { "C9 00 2A", "42" },
        { "CA 80 00 00 00", "-2147483648" },
        { "CA 7F FF FF FF", "2147483647" },
        { "CB 80 00 00 00 00 00 00 00", "-9223372036854775808" },
        { "CB 7F FF FF FF FF FF FF FF", "9223372036854775807" },
        { "CB FF FF FF FF FF FF FF FF", "-1" },
        { "C1 3F F0 00 00 00 00 00 00", "1.0" },
        { "C1 BF B9 99 99 99 99 99 9A", "-0.1" },
        { "CC 00", "\"\"" },
        { "CC 02 00 FF", "\"AP8=\"" },
        { "CD 00 01 2A", "\"Kg==\"" },
        { "CE 00 00 00 01 2A", "\"Kg==\"" },
        { "80", "\"\"" },
        { "81 61", "\"a\"" },
        { "D0 01 61", "\"a\"" },
        { "D1 00 01 61", "\"a\"" },
        { "D2 00 00 00 01 61", "\"a\"" },
        { "90", "[]" },
        { "93 01 C0 90", "[1,null,[]]" },
        { "D4 01 01", "[1]" },
        { "D5 00 01 01", "[1]" },
        { "D6 00 00 00 01 01", "[1]" },
        { "A0", "{}" },
        { "A1 81 61 01", "{\"a\":1}" },
        { "D8 01 D0 01 61 01", "{\"a\":1}" },
        { "D9 00 01 81 61 01", "{\"a\":1}" },
        { "DA 00 00 00 01 81 61 01", "{\"a\":1}" },
        { "E0 55 0E 84 00 E2 9B 41 D4 A7 16 44 66 55 44 00 0F",
          "\"550e8400-e29b-41d4-a716-44665544000f\"" },
        { "B1 44 C9 51 4B", "\"2026-12-24\"" },
        { "B2 54 00 C9 0E 10", "\"00:00:00+01:00\"" },
        { "B1 74 00", "\"00:00:00\"" },
        { "B3 49 00 00 C9 0E 10", "\"1970-01-01T01:00:00+01:00\"" },
        { "B3 69 00 00 83 55 54 43", "\"1970-01-01T00:00:00Z[UTC]\"" },
        { "B2 64 00 00", "\"1970-01-01T00:00:00\"" },
        { "B4 45 01 02 03 00", "\"P1M2DT3S\"" },
        { "B3 58 C9 1C 23 C1 3F F0 00 00 00 00 00 00 C1 40 00 00 00 00 00 00 "
          "00", "\"SRID=7203;POINT (1.0 2.0)\"" },
        { "B4 59 C9 23 C5 C1 3F F0 00 00 00 00 00 00 C1 40 00 00 00 00 00 00 "
          "00 C1 40 08 00 00 00 00 00 00",
          "\"SRID=9157;POINT Z (1.0 2.0 3.0)\"" },
        { "B3 58 CA 80 00 00 00 C1 00 00 00 00 00 00 00 00 C1 00 00 00 00 00 "
          "00 00 00", "\"SRID=-2147483648;POINT (0.0 0.0)\"" },
        { "B3 58 CA 7F FF FF FF C1 00 00 00 00 00 00 00 00 C1 00 00 00 00 00 "
          "00 00 00", "\"SRID=2147483647;POINT (0.0 0.0)\"" },
        { "B2 56 CC 01 C8 CC 02 01 FF", "[1,-1]" },
        { "B2 56 CC 01 C9 CC 04 00 01 FF FF", "[1,-1]" },
        { "B2 56 CC 01 CA CC 04 00 00 00 01", "[1]" },
        { "B2 56 CC 01 CB CC 08 00 00 00 00 00 00 00 01", "[1]" },
        { "B2 56 CC 01 C6 CC 04 3F C0 00 00", "[1.5]" },
        { "B2 56 CC 01 C1 CC 08 3F F8 00 00 00 00 00 00", "[1.5]" },
        { "B2 56 CC 01 C8 CC 00", "[]" },
        { "B4 4E 01 91 81 41 A1 81 6E 01 83 34 3A 31",
          "{\"elementId\":\"4:1\",\"labels\":[\"A\"],"
          "\"properties\":{\"n\":1}}" },
        { "B4 4E 01 90 A0 83 34 3A 31",
          "{\"elementId\":\"4:1\",\"labels\":[],\"properties\":{}}" },
        { "B8 52 05 01 02 81 54 A0 83 35 3A 35 83 34 3A 31 83 34 3A 32",
          "{\"elementId\":\"5:5\",\"startNodeElementId\":\"4:1\","
          "\"endNodeElementId\":\"4:2\",\"type\":\"T\",\"properties\":{}}" },
        { "B4 3F 83 46 6F 6F 06 02 A0", "\"Foo, which needs Bolt 6.2\"" },
        { "B4 3F 83 46 6F 6F 06 02 A1 87 6D 65 73 73 61 67 65 81 78",
          "\"Foo, which needs Bolt 6.2\"" },
        { "B4 3F 83 46 6F 6F 06 02 A1 87 6D 65 73 73 61 67 65 01",
          "\"Foo, which needs Bolt 6.2\"" },
        { "B3 50 92 B4 4E 01 91 81 41 A0 81 61 B4 4E 02 90 A0 81 62 91 B4 72 "
          "07 81 52 A1 81 77 01 81 72 94 01 01 FF 00",
          "{\"nodes\":["
          "{\"elementId\":\"a\",\"labels\":[\"A\"],\"properties\":{}},"
          "{\"elementId\":\"b\",\"labels\":[],\"properties\":{}},"
          "{\"elementId\":\"a\",\"labels\":[\"A\"],\"properties\":{}}],"
          "\"relationships\":["
          "{\"elementId\":\"r\",\"startNodeElementId\":\"a\","
          "\"endNodeElementId\":\"b\",\"type\":\"R\","
          "\"properties\":{\"w\":1}},"
          "{\"elementId\":\"r\",\"startNodeElementId\":\"a\","
          "\"endNodeElementId\":\"b\",\"type\":\"R\","
          "\"properties\":{\"w\":1}}]}" }
    };
    struct dj_tests_neo4j_server server;  // filled before it is read
    struct dj_neo4j* const       db = d_tests_neo4j_open(&server,
                                                         601u,
                                                         NULL,
                                                         0u);

    D_TEST_REQUIRE(db != NULL);

    for (size_t i = 0u; i < (sizeof(rows) / sizeof(rows[0])); ++i)
    {
        char*     json   = NULL;
        const int result = d_internal_tests_neo4j_receive(db,
                                                          &server,
                                                          rows[i][0],
                                                          &json);

        D_TEST_EXPECT_TEXT(d_test_text_cstr(json),
                           d_test_text_cstr(rows[i][1]));

        if (!D_TEST_EXPECT(result == 0))
        {
            D_TEST_NOTE("%s: %d, %s",
                        rows[i][0],
                        result,
                        d_neo4j_error_message(db));
        }

        d_db_free(json);
    }

    return d_tests_neo4j_done(db,
                              &server);
}

/*
d_tests_neo4j_codec_paths
  relationships, and walks through the graph
  Tests the following:
  - a relationship has its number, and its nodes'
  - a path of one node; one that goes along a relationship and back against
    another; the same node and relationship met twice
  - each relationship is given the ends it has, not the way it is walked
  - an index past the nodes or the relationships, and an odd number of them, are
    no path
*/
bool
d_tests_neo4j_codec_paths(void)
{
    static const char* const bad[] =
    {
        "[1]", "[1, 1, 1]", "[2, 1]", "[-2, 1]", "[0, 1]", "[1, 3]", "[1, -1]",
        "['a', 1]"
    };
    struct dj_tests_neo4j_server server;  // filled before it is read
    struct dj_neo4j* db = d_tests_neo4j_open(&server,
                                             508u,
                                             NULL,
                                             0u);
    char*            text = NULL;
    char             message[512];  // filled before it is read

    D_TEST_REQUIRE(db != NULL);
    d_tests_neo4j_say(&server,
                      "SUCCESS {fields: ['p']}\n"
                      "RECORD [P([N(1, [], {}, 'a')], [], [])]\n"
                      "SUCCESS {}");
    D_TEST_EXPECT(d_neo4j_query_text(db,
                                     &text,
                                     "x") == 0);
    D_TEST_EXPECT_TEXT(d_test_text_cstr(text),
                       d_test_text_cstr("{\"nodes\":[{\"elementId\":\"a\","
                                        "\"labels\":[],\"properties\":{}}],"
                                        "\"relationships\":[]}"));
    d_db_free(text);
    text = NULL;

    // a relationship by itself, and what it says of its nodes
    struct dj_neo4j_cursor*      ties = NULL;
    const struct dj_neo4j_value* tie  = NULL;

    d_tests_neo4j_say(&server,
                      "SUCCESS {fields: ['r']}\n"
                      "RECORD [R(5, 6, 7, 'T', {}, 'r', 'a', 'b')]\n"
                      "SUCCESS {}");
    D_TEST_REQUIRE(d_neo4j_query_cursor(db,
                                        &ties,
                                        "x",
                                        NULL,
                                        0u) == 0);
    D_TEST_REQUIRE( (d_neo4j_cursor_next(ties,
                                         &tie) == 0)  &&
                    (tie != NULL)                     &&
                    (tie[0].type == D_NEO4J_TYPE_RELATIONSHIP) );
    D_TEST_EXPECT( (tie[0].as.relationship->id == 5)        &&
                   (tie[0].as.relationship->start_id == 6)  &&
                   (tie[0].as.relationship->end_id == 7) );
    D_TEST_EXPECT(d_neo4j_cursor_close(ties) == 0);
    (void)d_tests_neo4j_heard(&server);
    (void)d_tests_neo4j_heard(&server);

    // the shortest there are, whose relationships are none, and one
    for (size_t length = 0u; length < 2u; ++length)
    {
        struct dj_neo4j_cursor*      walk = NULL;
        const struct dj_neo4j_value* row  = NULL;

        d_tests_neo4j_say(&server,
                          (length == 0u)
                              ? "SUCCESS {fields: ['p']}\n"
                                "RECORD [P([N(1, [], {}, 'a')], [], [])]\n"
                                "SUCCESS {}"
                              : "SUCCESS {fields: ['p']}\n"
                                "RECORD [P([N(1, [], {}, 'a')], "
                                "[r(7, 'R', {}, 'r')], [1, 0])]\nSUCCESS {}");
        D_TEST_REQUIRE(d_neo4j_query_cursor(db,
                                            &walk,
                                            "x",
                                            NULL,
                                            0u) == 0);
        D_TEST_REQUIRE( (d_neo4j_cursor_next(walk,
                                             &row) == 0)  &&
                        (row != NULL)                     &&
                        (row[0].type == D_NEO4J_TYPE_PATH) );
        D_TEST_EXPECT( (row[0].as.path->length == length) &&
                       ((row[0].as.path->relationships != NULL) ==
                        (length == 1u)) );
        D_TEST_EXPECT(d_neo4j_cursor_close(walk) == 0);
    }

    // a-[r]->b<-[s]-a, walked a, b, a, b: along r, against s, along r
    d_tests_neo4j_say(&server,
                      "SUCCESS {fields: ['p']}\n"
                      "RECORD [P([N(1, [], {}, 'a'), N(2, [], {}, 'b')], "
                      "[r(7, 'R', {w: 1}, 'r'), r(8, 'S', {}, 's')], "
                      "[1, 1, -2, 0, 1, 1])]\n"
                      "SUCCESS {}");

    struct dj_neo4j_cursor*      cursor = NULL;
    const struct dj_neo4j_value* record = NULL;

    D_TEST_REQUIRE(d_neo4j_query_cursor(db,
                                        &cursor,
                                        "x",
                                        NULL,
                                        0u) == 0);
    D_TEST_REQUIRE( (d_neo4j_cursor_next(cursor,
                                         &record) == 0)  &&
                    (record != NULL)                     &&
                    (record[0].type == D_NEO4J_TYPE_PATH) );

    const struct dj_neo4j_path* const path = record[0].as.path;

    D_TEST_REQUIRE(path->length == 3u);
    D_TEST_EXPECT( (strcmp(path->nodes[0]->element_id,
                           "a") == 0)  &&
                   (strcmp(path->nodes[1]->element_id,
                           "b") == 0)  &&
                   (strcmp(path->nodes[2]->element_id,
                           "a") == 0)  &&
                   (strcmp(path->nodes[3]->element_id,
                           "b") == 0) );
    D_TEST_EXPECT( (strcmp(path->relationships[0]->type,
                           "R") == 0)  &&
                   (strcmp(path->relationships[1]->type,
                           "S") == 0)  &&
                   (strcmp(path->relationships[2]->type,
                           "R") == 0) );
    D_TEST_EXPECT( (strcmp(path->relationships[0]->start_element_id,
                           "a") == 0)                       &&
                   (strcmp(path->relationships[0]->end_element_id,
                           "b") == 0)                       &&
                   (path->relationships[0]->start_id == 1)  &&
                   (path->relationships[0]->end_id == 2) );
    D_TEST_EXPECT( (strcmp(path->relationships[1]->start_element_id,
                           "a") == 0) &&
                   (strcmp(path->relationships[1]->end_element_id,
                           "b") == 0) );
    D_TEST_EXPECT(d_neo4j_value_find(&path->relationships[0]->properties,
                                     "w") != NULL);
    D_TEST_EXPECT(d_neo4j_cursor_close(cursor) == 0);

    for (int i = 0; i < 8; ++i)
    {
        (void)d_tests_neo4j_heard(&server);
    }

    D_TEST_EXPECT(d_tests_neo4j_done(db,
                                     &server));

    for (size_t i = 0u; i < (sizeof(bad) / sizeof(bad[0])); ++i)
    {
        db = d_tests_neo4j_open(&server,
                                508u,
                                NULL,
                                0u);
        D_TEST_REQUIRE(db != NULL);
        snprintf(message,
                 sizeof(message),
                 "SUCCESS {fields: ['p']}\n"
                 "RECORD [P([N(1, [], {}, 'a'), N(2, [], {}, 'b')], "
                 "[r(7, 'R', {}, 'r')], %s)]\n",
                 bad[i]);
        d_tests_neo4j_say(&server,
                          message);

        if (!D_TEST_EXPECT(d_neo4j_query_text(db,
                                              &text,
                                              "x") ==
                           D_NEO4J_LAYER_PROTOCOL))
        {
            D_TEST_NOTE("for %s",
                        bad[i]);
        }

        (void)d_neo4j_close(db);
        d_tests_neo4j_server_free(&server);
    }

    return true;
}

/*
d_tests_neo4j_codec_refuses
  bytes that are no value
  Tests the following:
  - the markers the specification keeps, a value cut short at every byte, sizes
    past what is there, a map's key that is no text, structures of too many
    fields, of a tag that is none, and of fields that are not the tag's
  - a record that is no list, of another number of values than there are
    columns, or with something after it
  - each is D_NEO4J_LAYER_PROTOCOL, and ends the connection
*/
bool
d_tests_neo4j_codec_refuses(void)
{
    static const char* const values[] =
    {
        "C4", "C5", "C6", "C7", "CF", "D3", "D7", "DB", "DC", "DF", "E1", "EF",
        "", "C8", "C9 01", "CA 01 02 03", "CB 00 00 00 00 00 00 00", "C1 00",
        "82 61", "D0", "D4", "D5 00", "D6 00 00 00", "D8", "D9 00",
        "DA 00 00 00", "D0 05 61", "D1 00", "D2 FF FF FF FF 61", "CC 01",
        "CE 7F FF FF FF 00", "CE FF FF FF FF 00", "92 01", "D4 02 01",
        "D6 FF FF FF FF 01", "A1", "A1 81 61", "A1 01 01", "A1 C0 01",
        "DA FF FF FF FF 81 61", "E0 00 01", "B1", "B1 44", "B0 44",
        "B2 44 01 01", "B1 44 81 61", "B1 44 C1 00 00 00 00 00 00 00 00",
        "B9 44 01 01 01 01 01 01 01 01 01", "BF 44", "B1 99 01", "B1 00 01",
        "B2 54 00 81 61", "B2 54 00 CB 00 00 00 01 00 00 00 00",
        "B3 49 00 CB 00 00 00 01 00 00 00 00 00", "B3 69 00 00 01",
        "B4 45 00 00 00 CB 00 00 00 01 00 00 00 00",
        "B2 58 01 C1 00 00 00 00 00 00 00 00",
        "B3 58 01 01 01", "B2 56 CC 01 99 CC 01 00", "B2 56 CC 01 C9 CC 01 00",
        "B2 56 CC 02 C8 C8 CC 00", "B2 56 CC 00 CC 00", "B2 56 C8 01 CC 00",
        "B3 4E 01 90 A0", "B4 4E 01 91 01 A0 81 61", "B4 4E 01 90 90 81 61",
        "B4 3F 01 06 02 A0",
        "B8 52 05 01 02 81 54 A0 83 35 3A 35 83 34 3A 31 01",
        "B7 52 05 01 02 81 54 A0 83 35 3A 35 83 34 3A 31",
        "B3 50 91 B4 4E 01 90 A0 81 61 91 B3 72 07 81 52 A0 90",
        "B3 50 90 90 90", "B3 50 91 01 90 90",
        "B3 50 91 B4 4E 01 90 A0 81 61 91 01 90", "B2 50 90 90",
        "B3 58 CB FF FF FF FF 7F FF FF FF C1 00 00 00 00 00 00 00 00 C1 00 00 "
        "00 00 00 00 00 00",
        "B3 58 CB 00 00 00 00 80 00 00 00 C1 00 00 00 00 00 00 00 00 C1 00 00 "
        "00 00 00 00 00 00",
        "B4 4E 81 61 90 A0 81 61", "B4 4E 01 01 A0 81 61", "B4 4E 01 90 A0 01",
        "B8 52 81 61 01 02 81 54 A0 81 61 81 61 81 61",
        "B8 52 05 81 61 02 81 54 A0 81 61 81 61 81 61",
        "B8 52 05 01 81 61 81 54 A0 81 61 81 61 81 61",
        "B8 52 05 01 02 01 A0 81 61 81 61 81 61",
        "B8 52 05 01 02 81 54 90 81 61 81 61 81 61",
        "B8 52 05 01 02 81 54 A0 01 81 61 81 61",
        "B8 52 05 01 02 81 54 A0 81 61 01 81 61",
        "B3 50 91 B4 4E 01 90 A0 81 61 91 B4 72 81 61 81 52 A0 81 72 90",
        "B3 50 91 B4 4E 01 90 A0 81 61 91 B4 72 07 01 A0 81 72 90",
        "B3 50 91 B4 4E 01 90 A0 81 61 91 B4 72 07 81 52 90 81 72 90",
        "B3 50 91 B4 4E 01 90 A0 81 61 91 B4 72 07 81 52 A0 01 90"
    };
    static const char* const records[] =
    {
        "B1 71 01", "B1 71 90", "B1 71 92 01 01", "B1 71 91 01 00",
        "B2 71 91 01 91 01", "B0 71", "B1 72 91 01", "B1 10 91 01", "81 61",
        "B1", "B0 70", "B1 70 01"
    };
    struct dj_tests_neo4j_server server;  // filled before it is read
    char*                        json = NULL;

    for (size_t i = 0u; i < (sizeof(values) / sizeof(values[0])); ++i)
    {
        struct dj_neo4j* const db = d_tests_neo4j_open(&server,
                                                       601u,
                                                       NULL,
                                                       0u);

        D_TEST_REQUIRE(db != NULL);

        const int result = d_internal_tests_neo4j_receive(db,
                                                          &server,
                                                          values[i],
                                                          &json);

        if (!D_TEST_EXPECT( (result == D_NEO4J_LAYER_PROTOCOL)  &&
                            (json == NULL)                      &&
                            (!d_neo4j_is_open(db)) ))
        {
            D_TEST_NOTE("%s: %d, %s",
                        values[i],
                        result,
                        (json) ? json
                               : "nothing");
        }

        d_db_free(json);
        D_TEST_EXPECT(d_neo4j_exec(db,
                                   "RETURN 1") == D_NEO4J_LAYER_CLOSED);
        (void)d_neo4j_close(db);
        d_tests_neo4j_server_free(&server);
    }

    for (size_t i = 0u; i < (sizeof(records) / sizeof(records[0])); ++i)
    {
        struct dj_neo4j* const db = d_tests_neo4j_open(&server,
                                                       601u,
                                                       NULL,
                                                       0u);
        int64_t                number = 0;

        D_TEST_REQUIRE(db != NULL);
        d_tests_neo4j_say(&server,
                          "SUCCESS {fields: ['x']}");
        d_tests_neo4j_say_message(&server,
                                  records[i],
                                  65535u);

        if (!D_TEST_EXPECT(d_neo4j_query_int64(db,
                                               &number,
                                               "RETURN 1") ==
                           D_NEO4J_LAYER_PROTOCOL))
        {
            D_TEST_NOTE("for %s: %s",
                        records[i],
                        d_neo4j_error_message(db));
        }

        (void)d_neo4j_close(db);
        d_tests_neo4j_server_free(&server);
    }

    return true;
}

/*
d_tests_neo4j_codec_sends
  every type a parameter may have
  Tests the following:
  - each arrives as its own type, at the edges of its sizes, an integer in the
    fewest bytes
  - a vector's numbers in the wire's order, whatever this machine's
  - a value of one kind inside another
*/
bool
d_tests_neo4j_codec_sends(void)
{
    static const unsigned char uuid[16] = { 0u, 1u, 2u, 3u, 4u, 5u, 6u, 7u, 8u,
                                            9u, 10u, 11u, 12u, 13u, 14u, 15u };
    static const int64_t        edges[14] =
    {
        -16, 127, -17, -128, 128, -129, 32767, -32768, 32768, -32769,
        2147483647, -2147483647 - 1, 2147483648ll, -2147483649ll
    };
    const int8_t                i8[2]    = { 1, -2 };
    const int16_t               i16[2]   = { 1, -2 };
    const int32_t               i32[2]   = { 1, -2 };
    const int64_t               i64[2]   = { 1, -2 };
    const float                 f32[2]   = { 1.5f, -1.0f };
    const double                f64[2]   = { 1.5, -1.0 };
    const struct dj_neo4j_value items[2] = { d_neo4j_value_integer(1),
                                             d_neo4j_value_null() };
    const struct dj_neo4j_entry inner[1] = { { "in",
                                               d_neo4j_value_list(items,
                                                                  2u) } };
    const struct
    {
        struct dj_neo4j_value value;
        const char*           text;
    } rows[] =
    {
        { d_neo4j_value_null(), "null" },
        { d_neo4j_value_boolean(true), "true" },
        { d_neo4j_value_boolean(false), "false" },
        { d_neo4j_value_integer(-16), "-16" },
        { d_neo4j_value_integer(-17), "-17" },
        { d_neo4j_value_integer(127), "127" },
        { d_neo4j_value_integer(128), "128" },
        { d_neo4j_value_integer(-129), "-129" },
        { d_neo4j_value_integer(32768), "32768" },
        { d_neo4j_value_integer(-32769), "-32769" },
        { d_neo4j_value_integer(2147483648ll), "2147483648" },
        { d_neo4j_value_integer(INT64_MIN), "-9223372036854775808" },
        { d_neo4j_value_float(0.5), "0.5" },
        { d_neo4j_value_float(-1.0), "-1.0" },
        { d_neo4j_value_string("it's"), "'it\\'s'" },
        { d_neo4j_value_string_of("a\0b",
                                  3u), NULL },
        { d_neo4j_value_bytes("\0\xFF",
                              2u), "#00FF" },
        { d_neo4j_value_bytes(NULL,
                              0u), "#" },
        { d_neo4j_value_list(items,
                             2u), "[1, null]" },
        { d_neo4j_value_map(inner,
                            1u), "{in: [1, null]}" },
        { d_neo4j_value_date(-1), "D(-1)" },
        { d_neo4j_value_time(1,
                             -60), "T(1, -60)" },
        { d_neo4j_value_local_time(2), "t(2)" },
        { d_neo4j_value_date_time(3,
                                  4,
                                  60,
                                  NULL), "I(3, 4, 60)" },
        { d_neo4j_value_date_time(3,
                                  4,
                                  0,
                                  "UTC"), "i(3, 4, 'UTC')" },
        { d_neo4j_value_local_date_time(5,
                                        6), "d(5, 6)" },
        { d_neo4j_value_duration(1,
                                 -2,
                                 3,
                                 4), "E(1, -2, 3, 4)" },
        { d_neo4j_value_point(7203,
                              1.0,
                              2.0), "X(7203, 1.0, 2.0)" },
        { d_neo4j_value_point_3d(4979,
                                 1.0,
                                 2.0,
                                 3.0),
          "Y(4979, 1.0, 2.0, 3.0)" },
        { d_neo4j_value_vector(D_NEO4J_VECTOR_INT8,
                               i8,
                               2u), "V(#C8, #01FE)" },
        { d_neo4j_value_vector(D_NEO4J_VECTOR_INT16,
                               i16,
                               2u),
          "V(#C9, #0001FFFE)" },
        { d_neo4j_value_vector(D_NEO4J_VECTOR_INT32,
                               i32,
                               2u),
          "V(#CA, #00000001FFFFFFFE)" },
        { d_neo4j_value_vector(D_NEO4J_VECTOR_INT64,
                               i64,
                               2u),
          "V(#CB, #0000000000000001FFFFFFFFFFFFFFFE)" },
        { d_neo4j_value_vector(D_NEO4J_VECTOR_FLOAT64,
                               f64,
                               2u),
          "V(#C1, #3FF8000000000000BFF0000000000000)" },
        { d_neo4j_value_vector(D_NEO4J_VECTOR_FLOAT32,
                               f32,
                               2u),
          "V(#C6, #3FC00000BF800000)" },
        { d_neo4j_value_uuid(uuid), "uuid#000102030405060708090A0B0C0D0E0F" }
    };
    struct dj_tests_neo4j_server server;  // filled before it is read
    struct dj_neo4j* const       db = d_tests_neo4j_open(&server,
                                                         601u,
                                                         NULL,
                                                         0u);
    char                         want[128];  // filled before it is read

    D_TEST_REQUIRE(db != NULL);

    // each number in as few bytes as hold it
    struct dj_neo4j_value       numbers[14];  // filled before it is read
    const struct dj_neo4j_entry edge = { "p", d_neo4j_value_list(numbers,
                                                                 14u) };

    for (size_t i = 0u; i < 14u; ++i)
    {
        numbers[i] = d_neo4j_value_integer(edges[i]);
    }

    d_tests_neo4j_say(&server,
                      "SUCCESS {fields: []}\nSUCCESS {}");
    D_TEST_REQUIRE(d_neo4j_exec_params(db,
                                       "X",
                                       &edge,
                                       1u) == 0);
    D_TEST_EXPECT_TEXT(
        d_test_text_cstr(d_tests_neo4j_heard_bytes(&server,
                                                   57u)),
        d_test_text_cstr("00 41 B3 10 81 58 A1 81 70 9E F0 7F C8 "
                         "EF C8 80 C9 00 80 C9 FF 7F C9 7F FF "
                         "C9 80 00 CA 00 00 80 00 CA FF FF 7F "
                         "FF CA 7F FF FF FF CA 80 00 00 00 CB "
                         "00 00 00 00 80 00 00 00"));
    D_TEST_EXPECT_TEXT(d_test_text_cstr(d_tests_neo4j_heard_bytes(&server,
                                                                  12u)),
                       d_test_text_cstr("CB FF FF FF FF 7F FF FF FF A0 00 00"));
    (void)d_tests_neo4j_heard(&server);

    for (size_t i = 0u; i < (sizeof(rows) / sizeof(rows[0])); ++i)
    {
        const struct dj_neo4j_entry entry = { "p", rows[i].value };

        d_tests_neo4j_say(&server,
                          "SUCCESS {fields: []}\nSUCCESS {}");
        D_TEST_REQUIRE(d_neo4j_exec_params(db,
                                           "X",
                                           &entry,
                                           1u) == 0);

        const char* const heard = d_tests_neo4j_heard(&server);

        // a NUL inside a text ends C's view of it
        if (rows[i].text)
        {
            snprintf(want,
                     sizeof(want),
                     "RUN 'X' {p: %s} {}",
                     rows[i].text);
            D_TEST_EXPECT_TEXT(d_test_text_cstr(heard),
                               d_test_text_cstr(want));
        }
        else
        {
            D_TEST_EXPECT(strcmp(heard,
                                 "RUN 'X' {p: 'a") == 0);
        }

        D_TEST_EXPECT(strcmp(d_tests_neo4j_heard(&server),
                             "PULL {n: 1000}") == 0);
    }

    return d_tests_neo4j_done(db,
                              &server);
}

/*
d_tests_neo4j_codec_sizes
  texts, lists and maps at the sizes where their heads change, both ways
  Tests the following:
  - 0, 15, 16, 255, 256, 65535 and 65536 of each, sent and received
  - a message longer than a chunk may be
*/
bool
d_tests_neo4j_codec_sizes(void)
{
    static const size_t sizes[] = { 0u, 15u, 16u, 255u, 256u, 65535u, 65536u,
                                    200000u };
    struct dj_tests_neo4j_server server;  // filled before it is read
    struct dj_neo4j* const       db = d_tests_neo4j_open(&server,
                                                         508u,
                                                         NULL,
                                                         0u);

    D_TEST_REQUIRE(db != NULL);

    for (size_t i = 0u; i < (sizeof(sizes) / sizeof(sizes[0])); ++i)
    {
        const size_t                 size    = sizes[i];
        struct dj_tests_neo4j_bytes  letters = { NULL, 0u, 0u };
        struct dj_tests_neo4j_bytes  want    = { NULL, 0u, 0u };
        const char* const            text    = d_tests_neo4j_add(&letters,
                                                                 "x",
                                                                 size);
        struct dj_neo4j_value* const items   =
            (struct dj_neo4j_value*)malloc((size + 1u) * sizeof(*items));
        char*                        back    = NULL;
        char                         line[64];  // filled before it is read

        D_TEST_REQUIRE(items != NULL);

        for (size_t j = 0u; j < size; ++j)
        {
            items[j] = d_neo4j_value_integer(1);
        }

        const struct dj_neo4j_entry entries[2] =
        {
            { "t", d_neo4j_value_string_of(text,
                                           size) },
            { "l", d_neo4j_value_list(items,
                                      size)     }
        };

        // what is sent, as the harness writes it
        snprintf(line,
                 sizeof(line),
                 "x'*%lu",
                 (unsigned long)size);
        (void)d_tests_neo4j_add(&want,
                                "RUN 'X' {t: '",
                                1u);
        (void)d_tests_neo4j_add(&want,
                                (size > 40u) ? line
                                             : text,
                                1u);
        (void)d_tests_neo4j_add(&want,
                                (size > 40u) ? ", l: ["
                                             : "', l: [",
                                1u);
        (void)d_tests_neo4j_add(&want,
                                "1",
                                (size > 0u) ? 1u
                                            : 0u);
        (void)d_tests_neo4j_add(&want,
                                ", 1",
                                (size > 0u) ? (size - 1u)
                                            : 0u);
        d_tests_neo4j_say(&server,
                          "SUCCESS {fields: []}\nSUCCESS {}");
        D_TEST_EXPECT(d_neo4j_exec_params(db,
                                          "X",
                                          entries,
                                          2u) == 0);
        D_TEST_EXPECT(strcmp(d_tests_neo4j_heard(&server),
                             d_tests_neo4j_add(&want,
                                               "]} {}",
                                               1u)) == 0);
        (void)d_tests_neo4j_heard(&server);

        // the same text back
        snprintf(line,
                 sizeof(line),
                 "RECORD ['x'*%lu]",
                 (unsigned long)size);
        d_tests_neo4j_say(&server,
                          "SUCCESS {fields: ['x']}");
        d_tests_neo4j_say(&server,
                          line);
        d_tests_neo4j_say(&server,
                          "SUCCESS {}");
        D_TEST_EXPECT(d_neo4j_query_text(db,
                                         &back,
                                         "X") == 0);
        D_TEST_EXPECT( (back) &&
                       (strcmp(back,
                               text) == 0) );
        (void)d_tests_neo4j_heard(&server);
        (void)d_tests_neo4j_heard(&server);
        d_db_free(back);
        free(items);
        d_tests_neo4j_bytes_free(&want);
        d_tests_neo4j_bytes_free(&letters);
    }

    return d_tests_neo4j_done(db,
                              &server);
}

/*
d_tests_neo4j_codec_chunks
  messages however they are cut
  Tests the following:
  - a message in chunks of one byte, over a connection that gives one byte a
    time
  - empty chunks before a message, between two, and before a record: the server
    showing that it is there
*/
bool
d_tests_neo4j_codec_chunks(void)
{
    struct dj_tests_neo4j_server server;  // filled before it is read
    struct dj_neo4j* const       db = d_tests_neo4j_open(&server,
                                                         508u,
                                                         NULL,
                                                         0u);
    char*                        text = NULL;

    D_TEST_REQUIRE(db != NULL);
    server.chunk = 1u;
    d_tests_neo4j_say_bytes(&server,
                            "00 00 00 00");
    d_tests_neo4j_say(&server,
                      "SUCCESS {fields: ['x']}");
    d_tests_neo4j_say_bytes(&server,
                            "00 00");
    d_tests_neo4j_say_message(&server,
                              "B1 71 91 85 68 65 6C 6C 6F",
                              1u);
    d_tests_neo4j_say_bytes(&server,
                            "00 00 00 00 00 00");
    d_tests_neo4j_say(&server,
                      "SUCCESS {type: 'r'}");
    D_TEST_EXPECT(d_neo4j_query_text(db,
                                     &text,
                                     "X") == 0);
    D_TEST_EXPECT( (text) &&
                   (strcmp(text,
                           "hello") == 0) );
    d_db_free(text);
    (void)d_tests_neo4j_heard(&server);
    (void)d_tests_neo4j_heard(&server);

    return d_tests_neo4j_done(db,
                              &server);
}

/*
d_tests_neo4j_codec_depth
  nesting, at the layer's limit
  Tests the following:
  - a record's value as deep as the layer goes is read, copied, written and sent
    back; one deeper is D_NEO4J_LAYER_TOO_DEEP, the connection stands, and the
    next record is read
  - a parameter past the limit is refused, and nothing is sent
*/
bool
d_tests_neo4j_codec_depth(void)
{
    const size_t                 most = D_CFG_NEO4J_DEPTH_MAX;
    struct dj_tests_neo4j_server server;  // filled before it is read
    struct dj_neo4j* const       db = d_tests_neo4j_open(&server,
                                                         508u,
                                                         NULL,
                                                         0u);
    struct dj_neo4j_cursor*      cursor = NULL;
    const struct dj_neo4j_value* record = NULL;
    struct dj_neo4j_value*       copy   = NULL;
    char*                        json   = NULL;
    struct dj_tests_neo4j_bytes  digits = { NULL, 0u, 0u };
    static struct dj_neo4j_value nest[D_CFG_NEO4J_DEPTH_MAX + 2];
    static struct dj_neo4j_entry maps[D_CFG_NEO4J_DEPTH_MAX + 2];

    D_TEST_REQUIRE(db != NULL);
    d_tests_neo4j_say(&server,
                      "SUCCESS {fields: ['x']}");

    for (size_t extra = 0u; extra < 2u; ++extra)
    {
        (void)d_tests_neo4j_add(&digits,
                                "B1 71 91 ",
                                1u);
        (void)d_tests_neo4j_add(&digits,
                                "91 ",
                                most + extra);
        d_tests_neo4j_say_message(&server,
                                  d_tests_neo4j_add(&digits,
                                                    "01",
                                                    1u),
                                  65535u);
        d_tests_neo4j_bytes_free(&digits);
    }

    d_tests_neo4j_say(&server,
                      "RECORD [5]\nSUCCESS {}");
    D_TEST_REQUIRE(d_neo4j_query_cursor(db,
                                        &cursor,
                                        "X",
                                        NULL,
                                        0u) == 0);
    D_TEST_REQUIRE( (d_neo4j_cursor_next(cursor,
                                         &record) == 0) &&
                    (record != NULL) );
    // what can be read can be kept, written and sent back
    D_TEST_EXPECT(d_neo4j_value_copy(&record[0],
                                     &copy) == 0);
    D_TEST_EXPECT(d_neo4j_value_to_json(&record[0],
                                        &json) == 0);
    D_TEST_EXPECT(d_neo4j_cursor_next(cursor,
                                      &record) ==
                  D_NEO4J_LAYER_TOO_DEEP);
    D_TEST_EXPECT(record == NULL);
    D_TEST_EXPECT(strstr(d_neo4j_error_message(db),
                         "nested deeper") != NULL);
    D_TEST_EXPECT( (d_neo4j_cursor_next(cursor,
                                        &record) == 0)  &&
                   (record != NULL)                     &&
                   (record[0].as.integer == 5) );
    D_TEST_EXPECT( (d_neo4j_cursor_next(cursor,
                                        &record) == 0) &&
                   (record == NULL) );
    D_TEST_EXPECT(d_neo4j_cursor_close(cursor) == 0);
    (void)d_tests_neo4j_heard(&server);
    (void)d_tests_neo4j_heard(&server);

    if (D_TEST_EXPECT(copy != NULL))
    {
        const struct dj_neo4j_entry back = { "p", *copy };

        d_tests_neo4j_say(&server,
                          "SUCCESS {fields: []}\nSUCCESS {}");
        D_TEST_EXPECT(d_neo4j_exec_params(db,
                                          "X",
                                          &back,
                                          1u) == 0);
        D_TEST_EXPECT(strncmp(d_tests_neo4j_heard(&server),
                              "RUN 'X' {p: [[[",
                              15u) == 0);
        (void)d_tests_neo4j_heard(&server);
    }

    d_db_free(copy);
    d_db_free(json);
    nest[0]       = d_neo4j_value_integer(1);
    maps[0].key   = "p";
    maps[0].value = d_neo4j_value_integer(1);

    for (size_t i = 1u; i <= (D_CFG_NEO4J_DEPTH_MAX + 1); ++i)
    {
        nest[i]       = d_neo4j_value_list(&nest[i - 1u],
                                           1u);
        maps[i].key   = "p";
        maps[i].value = d_neo4j_value_map(&maps[i - 1u],
                                          1u);
    }

    const struct dj_neo4j_entry lists =
    {
        "p", nest[D_CFG_NEO4J_DEPTH_MAX + 1]
    };

    D_TEST_EXPECT(d_neo4j_exec_params(db,
                                      "X",
                                      &lists,
                                      1u) ==
                  D_NEO4J_LAYER_TOO_DEEP);
    D_TEST_EXPECT(strstr(d_neo4j_error_message(db),
                         "nests deeper") != NULL);
    D_TEST_EXPECT(d_neo4j_exec_params(db,
                                      "X",
                                      &maps[D_CFG_NEO4J_DEPTH_MAX + 1],
                                      1u) ==
                  D_NEO4J_LAYER_TOO_DEEP);
    D_TEST_EXPECT(d_tests_neo4j_heard(&server)[0] == '\0');
    D_TEST_EXPECT(d_neo4j_is_open(db));
    d_tests_neo4j_say(&server,
                      "SUCCESS {fields: []}\nSUCCESS {}");
    D_TEST_EXPECT(d_neo4j_exec_params(db,
                                      "X",
                                      &maps[D_CFG_NEO4J_DEPTH_MAX],
                                      1u) == 0);
    (void)d_tests_neo4j_heard(&server);
    (void)d_tests_neo4j_heard(&server);

    return d_tests_neo4j_done(db,
                              &server);
}

/*
d_tests_neo4j_codec_cut
  what a statement's end says, nested deeper than the layer goes
  Tests the following:
  - a plan of three hundred operators is cut at the limit, and the statement
    went well
  - a node, a relationship and a path on the limit are there whole or not at
    all, and what is no level is there on the last
  - each form a value may take is passed over where it is too deep, and what
    follows it is read; one that is cut short breaks the protocol
*/
bool
d_tests_neo4j_codec_cut(void)
{
    // a value of every size and type there is, for the innermost operator
    static const char        every[] =
        "{a: ['x'*20, 'x'*300, 'x'*70000, #00, 1, -200, 70000, 0.5, null, "
        "true, N(1, ['A'], {}, 'a'), X(1, 1.0, 1.0), {b: [1]}, 'b'], z: 1}";
    static const char* const forms[] =
    {
        "C0", "C2", "05", "FF", "C8 00", "C9 00 00", "CA 00 00 00 00",
        "CB 00 00 00 00 00 00 00 00", "C1 00 00 00 00 00 00 00 00", "CC 01 00",
        "CD 00 01 00", "CE 00 00 00 01 00", "81 61", "D0 01 61", "D1 00 01 61",
        "D2 00 00 00 01 61", "91 01", "D4 01 01", "D5 00 01 01",
        "D6 00 00 00 01 01", "A1 81 61 01", "D8 01 81 61 01",
        "D9 00 01 81 61 01", "DA 00 00 00 01 81 61 01", "B1 44 01",
        "E0 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00"
    };
    struct dj_tests_neo4j_server server;  // filled before it is read
    struct dj_neo4j* const       db = d_tests_neo4j_open(&server,
                                                         508u,
                                                         NULL,
                                                         0u);
    struct dj_neo4j_summary      summary;  // filled before it is read
    struct dj_tests_neo4j_bytes  said = { NULL, 0u, 0u };

    D_TEST_REQUIRE(db != NULL);
    (void)d_tests_neo4j_add(&said,
                            "SUCCESS {fields: []}\n"
                            "SUCCESS {type: 'r', plan: ",
                            1u);
    (void)d_tests_neo4j_add(&said,
                            "{o: 1, c: [",
                            300u);
    (void)d_tests_neo4j_add(&said,
                            every,
                            1u);
    (void)d_tests_neo4j_add(&said,
                            "]}",
                            300u);
    d_tests_neo4j_say(&server,
                      d_tests_neo4j_add(&said,
                                        ", t_last: 9}",
                                        1u));
    d_tests_neo4j_bytes_free(&said);
    D_TEST_EXPECT(d_neo4j_exec(db,
                               "EXPLAIN X") == 0);
    D_TEST_REQUIRE(d_neo4j_summary(db,
                                   &summary) == 0);
    D_TEST_EXPECT( (summary.type == D_NEO4J_QUERY_READ) &&
                   (summary.consumed_ms == 9) );

    const struct dj_neo4j_value* at = d_neo4j_value_find(summary.metadata,
                                                         "plan");
    int operators = 0;

    while ( (at) &&
            (at->type == D_NEO4J_TYPE_MAP) )
    {
        const struct dj_neo4j_value* const below = d_neo4j_value_find(at,
                                                                      "c");

        ++operators;
        at = ( (below)                             &&
               (below->type == D_NEO4J_TYPE_LIST)  &&
               (below->size == 1u) ) ? &below->as.items[0]
                                     : NULL;
    }

    D_TEST_EXPECT( (operators > 50) &&
                   (operators < 300) );
    (void)d_tests_neo4j_heard(&server);
    (void)d_tests_neo4j_heard(&server);

    // each form, and then t_last
    for (size_t i = 0u; i < (sizeof(forms) / sizeof(forms[0])); ++i)
    {
        (void)d_tests_neo4j_add(&said,
                                "B1 70 A2 81 61 ",
                                1u);
        (void)d_tests_neo4j_add(&said,
                                "91 ",
                                (size_t)D_CFG_NEO4J_DEPTH_MAX + 1u);
        (void)d_tests_neo4j_add(&said,
                                forms[i],
                                1u);
        d_tests_neo4j_say(&server,
                          "SUCCESS {fields: []}");
        d_tests_neo4j_say_message(&server,
                                  d_tests_neo4j_add(&said,
                                                    " 86 74 5F 6C 61 73 74 07",
                                                    1u),
                                  65535u);
        d_tests_neo4j_bytes_free(&said);

        if (!D_TEST_EXPECT( (d_neo4j_exec(db,
                                          "X") == 0)          &&
                            (d_neo4j_summary(db,
                                             &summary) == 0)  &&
                            (summary.consumed_ms == 7) ))
        {
            D_TEST_NOTE("for %s",
                        forms[i]);
        }

        (void)d_tests_neo4j_heard(&server);
        (void)d_tests_neo4j_heard(&server);
    }

    // what is of several levels, across the limit: there whole, or cut whole
    static const char* const graph[] =
    {
        "N(1, ['A'], {a: [1]}, 'a')",
        "R(1, 2, 3, 'T', {a: [1]}, 'a', 'b', 'c')",
        "P([N(1, [], {a: [1]}, 'a')], [], [])", "{a: 1, b: {c: [D(5)]}}"
    };

    for (size_t i = 0u; i < 32u; ++i)
    {
        const size_t levels = ((size_t)D_CFG_NEO4J_DEPTH_MAX + 1u) - (i % 8u);

        (void)d_tests_neo4j_add(&said,
                                "SUCCESS {fields: []}\nSUCCESS {a: ",
                                1u);
        (void)d_tests_neo4j_add(&said,
                                "[",
                                levels);
        (void)d_tests_neo4j_add(&said,
                                graph[i / 8u],
                                1u);
        (void)d_tests_neo4j_add(&said,
                                "]",
                                levels);
        d_tests_neo4j_say(&server,
                          d_tests_neo4j_add(&said,
                                            ", t_last: 7}",
                                            1u));
        d_tests_neo4j_bytes_free(&said);

        if (!D_TEST_EXPECT( (d_neo4j_exec(db,
                                          "X") == 0)          &&
                            (d_neo4j_summary(db,
                                             &summary) == 0)  &&
                            (summary.consumed_ms == 7) ))
        {
            D_TEST_NOTE("for %s in %lu lists",
                        graph[i / 8u],
                        (unsigned long)levels);
        }

        (void)d_tests_neo4j_heard(&server);
        (void)d_tests_neo4j_heard(&server);
    }

    D_TEST_EXPECT(d_tests_neo4j_done(db,
                                     &server));

    static const char* const ends[] =
    {
        "", "C8", "D0 05 61", "92 01", "D4", "A1 81 61", "CC 01", "B2 01", "B1",
        "C4"
    };

    for (size_t i = 0u; i < (sizeof(ends) / sizeof(ends[0])); ++i)
    {
        struct dj_neo4j* const other = d_tests_neo4j_open(&server,
                                                          508u,
                                                          NULL,
                                                          0u);

        D_TEST_REQUIRE(other != NULL);
        (void)d_tests_neo4j_add(&said,
                                "B1 70 A1 81 61 ",
                                1u);
        (void)d_tests_neo4j_add(&said,
                                "91 ",
                                (size_t)D_CFG_NEO4J_DEPTH_MAX + 1u);
        d_tests_neo4j_say(&server,
                          "SUCCESS {fields: []}");
        d_tests_neo4j_say_message(&server,
                                  d_tests_neo4j_add(&said,
                                                    ends[i],
                                                    1u),
                                  65535u);
        d_tests_neo4j_bytes_free(&said);

        if (!D_TEST_EXPECT(d_neo4j_exec(other,
                                        "X") == D_NEO4J_LAYER_PROTOCOL))
        {
            D_TEST_NOTE("for %s",
                        ends[i]);
        }

        (void)d_neo4j_close(other);
        d_tests_neo4j_server_free(&server);
    }

    return true;
}

/*
d_tests_neo4j_codec_nesting
  each kind of value that holds others, at the layer's limit
  Tests the following:
  - lists, maps, and lists in what a node, a relationship and a path hold: as
    deep as the layer goes they are read, copied and written, and one level
    deeper they are D_NEO4J_LAYER_TOO_DEEP
  - a date, a point and bytes are no level of their own
*/
bool
d_tests_neo4j_codec_nesting(void)
{
    static const struct
    {
        const char* before;  // what the levels stand in
        const char* open;    // one level
        const char* inner;   // what the last of them holds
        const char* close;
        const char* after;
        size_t      levels;  // how many what they stand in takes
    } rows[] =
    {
        { "", "[", "1", "]", "", 0u },
        { "", "[", "D(5), X(1, 1.0, 1.0), #00", "]", "", 0u },
        { "", "{a: ", "1", "}", "", 0u },
        { "N(1, [], {a: ", "[", "1", "]", "}, 'a')", 2u },
        { "R(1, 2, 3, 'T', {a: ", "[", "1", "]", "}, 'a', 'b', 'c')", 2u },
        { "P([N(1, [], {a: ", "[", "1", "]", "}, 'a')], [], [])", 4u }
    };
    struct dj_tests_neo4j_server server;  // filled before it is read
    struct dj_neo4j* const       db = d_tests_neo4j_open(&server,
                                                         508u,
                                                         NULL,
                                                         0u);
    struct dj_tests_neo4j_bytes  said = { NULL, 0u, 0u };

    D_TEST_REQUIRE(db != NULL);

    for (size_t i = 0u; i < (2u * (sizeof(rows) / sizeof(rows[0]))); ++i)
    {
        const size_t                 kind   = i / 2u;
        const size_t                 levels = ((size_t)D_CFG_NEO4J_DEPTH_MAX -
                                               rows[kind].levels) + (i % 2u);
        const int                    wanted = ((i % 2u) == 0u)
                                                  ? 0
                                                  : D_NEO4J_LAYER_TOO_DEEP;
        struct dj_neo4j_cursor*      cursor = NULL;
        const struct dj_neo4j_value* record = NULL;
        struct dj_neo4j_value*       copy   = NULL;
        char*                        json   = NULL;
        char*                        text   = NULL;

        (void)d_tests_neo4j_add(&said,
                                "SUCCESS {fields: ['x']}\nRECORD [",
                                1u);
        (void)d_tests_neo4j_add(&said,
                                rows[kind].before,
                                1u);
        (void)d_tests_neo4j_add(&said,
                                rows[kind].open,
                                levels);
        (void)d_tests_neo4j_add(&said,
                                rows[kind].inner,
                                1u);
        (void)d_tests_neo4j_add(&said,
                                rows[kind].close,
                                levels);
        (void)d_tests_neo4j_add(&said,
                                rows[kind].after,
                                1u);
        d_tests_neo4j_say(&server,
                          d_tests_neo4j_add(&said,
                                            "]\nSUCCESS {}",
                                            1u));
        d_tests_neo4j_bytes_free(&said);
        D_TEST_REQUIRE(d_neo4j_query_cursor(db,
                                            &cursor,
                                            "X",
                                            NULL,
                                            0u) == 0);

        if (!D_TEST_EXPECT(d_neo4j_cursor_next(cursor,
                                               &record) == wanted))
        {
            D_TEST_NOTE("kind %lu, %lu levels",
                        (unsigned long)kind,
                        (unsigned long)levels);
        }

        if (record)
        {
            D_TEST_EXPECT( (d_neo4j_value_copy(&record[0],
                                               &copy) == 0) &&
                           (d_neo4j_value_equal(&record[0],
                                                copy)) );
            D_TEST_EXPECT(d_neo4j_value_to_json(&record[0],
                                                &json) == 0);
            D_TEST_EXPECT(d_neo4j_value_format(&record[0],
                                               &text) == 0);
        }

        d_db_free(copy);
        d_db_free(json);
        d_db_free(text);
        D_TEST_EXPECT(d_neo4j_cursor_close(cursor) == 0);
        (void)d_tests_neo4j_heard(&server);
        (void)d_tests_neo4j_heard(&server);
    }

    return d_tests_neo4j_done(db,
                              &server);
}

/*
d_tests_neo4j_codec_too_large
  messages at D_CFG_NEO4J_MESSAGE_MAX, which the suite is built with small
  Tests the following:
  - a statement whose parameters fill it is sent; one byte more, and it is
    refused, and nothing is sent
  - a record that fills it is read; one byte more ends the connection
*/
bool
d_tests_neo4j_codec_too_large(void)
{
    if (D_CFG_NEO4J_MESSAGE_MAX > 16777216)
    {
        D_TEST_SKIP("built with a limit too large to reach");
    }

    // what a RUN of "X" and one parameter takes beside a long text, and what a
    // record does
    const size_t                 fits = (size_t)D_CFG_NEO4J_MESSAGE_MAX - 13u;
    const size_t                 held = (size_t)D_CFG_NEO4J_MESSAGE_MAX - 8u;
    struct dj_tests_neo4j_server server;  // filled before it is read
    struct dj_neo4j* const       db = d_tests_neo4j_open(&server,
                                                         508u,
                                                         NULL,
                                                         0u);
    struct dj_tests_neo4j_bytes  long_text = { NULL, 0u, 0u };
    const char* const            text = d_tests_neo4j_add(&long_text,
                                                          "x",
                                                          fits + 1u);
    char*                        back = NULL;
    char                         line[64];  // filled before it is read

    D_TEST_REQUIRE(db != NULL);

    for (size_t i = 0u; i < 2u; ++i)
    {
        const struct dj_neo4j_entry entry =
        {
            "p", d_neo4j_value_string_of(text,
                                         fits + i)
        };

        // the second is refused before anything is sent
        d_tests_neo4j_say(&server,
                          (i == 0u) ? "SUCCESS {fields: []}\nSUCCESS {}" : "");
        D_TEST_EXPECT(d_neo4j_exec_params(db,
                                          "X",
                                          &entry,
                                          1u) ==
                      ((i == 0u) ? 0
                                 : D_NEO4J_LAYER_TOO_LARGE));
        D_TEST_EXPECT((d_tests_neo4j_heard(&server)[0] != '\0') == (i == 0u));
        (void)d_tests_neo4j_heard(&server);
        D_TEST_EXPECT(d_neo4j_is_open(db));
    }

    d_tests_neo4j_bytes_free(&long_text);

    for (size_t i = 0u; i < 2u; ++i)
    {
        snprintf(line,
                 sizeof(line),
                 "RECORD ['x'*%lu]",
                 (unsigned long)(held + i));
        d_tests_neo4j_say(&server,
                          "SUCCESS {fields: ['x']}");
        d_tests_neo4j_say(&server,
                          line);
        d_tests_neo4j_say(&server,
                          "SUCCESS {}");
        D_TEST_EXPECT(d_neo4j_query_text(db,
                                         &back,
                                         "X") ==
                      ((i == 0u) ? 0
                                 : D_NEO4J_LAYER_TOO_LARGE));
        D_TEST_EXPECT((back != NULL) == (i == 0u));
        d_db_free(back);
        back = NULL;
    }

    D_TEST_EXPECT(!d_neo4j_is_open(db));
    (void)d_neo4j_close(db);
    d_tests_neo4j_server_free(&server);

    return true;
}

/*
d_tests_neo4j_codec_walks
  a path, small as it is sent, whose text is past D_CFG_NEO4J_MESSAGE_MAX: it
passes one long node again and again
  Tests the following:
  - the value is read, and its copy is as small
  - as a text or a row it is D_NEO4J_LAYER_TOO_LARGE, with words of its own;
    the connection stays, and so do the records after it
*/
bool
d_tests_neo4j_codec_walks(void)
{
    if (D_CFG_NEO4J_MESSAGE_MAX > 16777216)
    {
        D_TEST_SKIP("built with a limit too large to reach");
    }

    // a node of a sixteenth of the limit, and forty steps
    struct dj_tests_neo4j_server server;  // filled before it is read
    struct dj_neo4j* const       db = d_tests_neo4j_open(&server,
                                                         508u,
                                                         NULL,
                                                         0u);
    struct dj_tests_neo4j_bytes  said   = { NULL, 0u, 0u };
    struct dj_neo4j_cursor*      cursor = NULL;
    const struct dj_neo4j_value* record = NULL;
    struct dj_neo4j_value*       copy   = NULL;
    struct dj_db_rows            rows   = { 0u, 0u, NULL, NULL };
    char*                        text   = NULL;
    char                         node[96];  // filled before it is read

    D_TEST_REQUIRE(db != NULL);
    snprintf(node,
             sizeof(node),
             "RECORD [P([N(1, [], {a: 'x'*%lu}, 'a')], [r(7, 'R', {}, 'r')], [",
             (unsigned long)D_CFG_NEO4J_MESSAGE_MAX / 16ul);
    (void)d_tests_neo4j_add(&said,
                            "SUCCESS {fields: ['p']}\n",
                            1u);
    (void)d_tests_neo4j_add(&said,
                            node,
                            1u);
    (void)d_tests_neo4j_add(&said,
                            "1, 0, ",
                            40u);
    (void)d_tests_neo4j_add(&said,
                            "])]\nRECORD [2]\nSUCCESS {}",
                            1u);

    // by itself, as a text, as rows, and as pages of one
    for (int i = 0; i < 4; ++i)
    {
        d_tests_neo4j_say(&server,
                          (const char*)said.data);

        if (i == 1)
        {
            D_TEST_EXPECT(d_neo4j_query_text(db,
                                             &text,
                                             "X") == D_NEO4J_LAYER_TOO_LARGE);
            D_TEST_EXPECT(text == NULL);
        }
        else if (i == 2)
        {
            D_TEST_EXPECT(d_neo4j_query_rows(db,
                                             &rows,
                                             "X") == D_NEO4J_LAYER_TOO_LARGE);
            D_TEST_EXPECT(rows.row_count == 0u);
        }
        else
        {
            D_TEST_REQUIRE(d_neo4j_query_cursor(db,
                                                &cursor,
                                                "X",
                                                NULL,
                                                0u) == 0);
        }

        if (i == 0)
        {
            D_TEST_REQUIRE( (d_neo4j_cursor_next(cursor,
                                                 &record) == 0) &&
                            (record != NULL) );
            D_TEST_REQUIRE(d_neo4j_value_copy(&record[0],
                                              &copy) == 0);
            D_TEST_EXPECT(d_neo4j_value_equal(&record[0],
                                              copy));
            D_TEST_EXPECT(d_neo4j_value_to_json(copy,
                                                &text) ==
                          D_NEO4J_LAYER_TOO_LARGE);
            d_db_free(copy);
            D_TEST_EXPECT( (d_neo4j_cursor_next(cursor,
                                                &record) == 0)  &&
                           (record != NULL)                     &&
                           (record[0].as.integer == 2) );
        }
        else if (i == 3)
        {
            D_TEST_EXPECT(d_neo4j_cursor_fetch(cursor,
                                               1u,
                                               &rows) ==
                          D_NEO4J_LAYER_TOO_LARGE);
        }

        D_TEST_EXPECT( (i == 0) ||
                       (strstr(d_neo4j_error_message(db),
                               "a value whose text takes") != NULL) );

        if (i == 3)
        {
            D_TEST_EXPECT( (d_neo4j_cursor_fetch(cursor,
                                                 1u,
                                                 &rows) == 0) &&
                           (rows.row_count == 1u) );
            d_db_rows_free(&rows);
        }

        if ( (i == 0) ||
             (i == 3) )
        {
            D_TEST_EXPECT(d_neo4j_cursor_close(cursor) == 0);
        }

        D_TEST_EXPECT(d_neo4j_is_open(db));
        D_TEST_EXPECT(d_tests_neo4j_hears(&server,
                                          "RUN 'X' {} {}\nPULL {n: 1000}"));
    }

    d_tests_neo4j_bytes_free(&said);

    return d_tests_neo4j_done(db,
                              &server);
}

/*
d_tests_neo4j_codec_refuses_parameters
  parameters that cannot be sent
  Tests the following:
  - a type a server only returns, a type that is none, a vector's that is none
  - a size with a NULL beside it, and an entry without a name
  - a vector before Bolt 6.0 and a UUID before 6.1
  - each is refused with nothing sent, says why, and leaves the handle fit
*/
bool
d_tests_neo4j_codec_refuses_parameters(void)
{
    static const unsigned char uuid[16] = { 0u };
    struct dj_tests_neo4j_server server;  // filled before it is read
    struct dj_neo4j*       db     = d_tests_neo4j_open(&server,
                                                       600u,
                                                       NULL,
                                                       0u);
    const int8_t           one[1] = { 1 };
    struct dj_neo4j_value  bad[10];  // filled before it is read
    struct dj_neo4j_entry  entry  = { "p", { D_NEO4J_TYPE_NULL, 0u,
                                             { false } } };

    D_TEST_REQUIRE(db != NULL);
    memset(bad,
           0,
           sizeof(bad));
    bad[0].type = D_NEO4J_TYPE_NODE;
    bad[1].type = D_NEO4J_TYPE_PATH;
    bad[2].type = D_NEO4J_TYPE_UNSUPPORTED;
    bad[3].type = (enum dj_neo4j_type)77;
    bad[4]      = d_neo4j_value_string_of(NULL,
                                          1u);
    bad[5]      = d_neo4j_value_list(NULL,
                                     1u);
    bad[6]      = d_neo4j_value_vector((enum dj_neo4j_vector_type)9,
                                       one,
                                       1u);
    bad[7]      = d_neo4j_value_vector(D_NEO4J_VECTOR_INT8,
                                       NULL,
                                       1u);
    bad[8]      = d_neo4j_value_map(NULL,
                                    1u);
    bad[9]      = d_neo4j_value_bytes(NULL,
                                      1u);

    for (size_t i = 0u; i < (sizeof(bad) / sizeof(bad[0])); ++i)
    {
        entry.value = bad[i];

        if (!D_TEST_EXPECT(d_neo4j_exec_params(db,
                                               "X",
                                               &entry,
                                               1u) ==
                           D_DB_INVALID_ARGUMENT))
        {
            D_TEST_NOTE("for value %lu",
                        (unsigned long)i);
        }

        D_TEST_EXPECT(d_neo4j_error_message(db)[0] != '\0');
        D_TEST_EXPECT(d_tests_neo4j_heard(&server)[0] == '\0');
    }

    entry.key   = NULL;
    entry.value = d_neo4j_value_null();
    D_TEST_EXPECT(d_neo4j_exec_params(db,
                                      "X",
                                      &entry,
                                      1u) ==
                  D_DB_INVALID_ARGUMENT);
    D_TEST_EXPECT(d_neo4j_exec_params(db,
                                      "X",
                                      NULL,
                                      1u) ==
                  D_DB_INVALID_ARGUMENT);
    D_TEST_EXPECT(d_neo4j_exec(db,
                               NULL) == D_DB_INVALID_ARGUMENT);
    entry.key   = "p";
    entry.value = d_neo4j_value_uuid(uuid);
    D_TEST_EXPECT(d_neo4j_exec_params(db,
                                      "X",
                                      &entry,
                                      1u) == D_DB_UNSUPPORTED);
    D_TEST_EXPECT(strstr(d_neo4j_error_message(db),
                         "newer than Bolt 6.0") != NULL);

    // of two things wrong, the first is told
    const struct dj_neo4j_value both[2] = { d_neo4j_value_uuid(uuid),
                                            d_neo4j_value_list(NULL,
                                                               1u) };

    entry.value = d_neo4j_value_list(both,
                                     2u);
    D_TEST_EXPECT(d_neo4j_exec_params(db,
                                      "X",
                                      &entry,
                                      1u) == D_DB_UNSUPPORTED);
    entry.value = d_neo4j_value_vector(D_NEO4J_VECTOR_INT8,
                                       one,
                                       1u);
    d_tests_neo4j_say(&server,
                      "SUCCESS {fields: []}\nSUCCESS {}");
    D_TEST_EXPECT(d_neo4j_exec_params(db,
                                      "X",
                                      &entry,
                                      1u) == 0);
    D_TEST_EXPECT(d_tests_neo4j_hears(&server,
                                      "RUN 'X' {p: V(#C8, #01)} {}\n"
                                      "PULL {n: 1000}"));
    D_TEST_EXPECT(d_tests_neo4j_done(db,
                                     &server));
    db = d_tests_neo4j_open(&server,
                            508u,
                            NULL,
                            0u);
    D_TEST_REQUIRE(db != NULL);
    D_TEST_EXPECT(d_neo4j_exec_params(db,
                                      "X",
                                      &entry,
                                      1u) == D_DB_UNSUPPORTED);
    D_TEST_EXPECT(d_tests_neo4j_heard(&server)[0] == '\0');

    return d_tests_neo4j_done(db,
                              &server);
}
