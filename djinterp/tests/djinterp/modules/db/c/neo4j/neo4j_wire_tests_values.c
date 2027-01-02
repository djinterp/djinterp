/*******************************************************************************
* djinterp [db]                                        neo4j_wire_tests_values.c
*
* neo4j_value.h without a server: making values, finding, converting and
* comparing them, the calendar, copies, and their text.
*
*
* requires:  C17
* path:      /tests/djinterp/modules/db/c/neo4j/neo4j_wire_tests_values.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.24
*                                                            revised: 2026.12.30
*******************************************************************************/
#include "./neo4j_wire_tests.h"  // the suite
// std
#include <stdio.h>   // snprintf
#include <string.h>  // memcmp, memcpy, memset, strcmp, strlen
// djinterp
#include "../../../../../../inc/djinterp/modules/db/config/c/neo4j/cfg_neo4j_common.h"  // D_INTERNAL_NEO4J_DEPTH_MAX
// re_std
#include "../../../../../../inc/re_std/c/cstdint/dstdint.h"  // int64_t, INT64_MAX


/**
 * @brief Whether a value's JSON, or its plain text, is what it should be, noted
 *        where it is not.
 *
 * @param[in] _value  the value.
 * @param[in] _json   its JSON.
 * @param[in] _text   its plain text; `NULL` where that is the JSON.
 * @return `true` where both are.
 */
static
bool
d_internal_tests_neo4j_reads(
    struct dj_neo4j_value _value,
    const char*           _json,
    const char*           _text
)
{
    char*      json = NULL;
    char*      text = NULL;
    const bool made = ( (d_neo4j_value_to_json(&_value,
                                               &json) == 0) &&
                        (d_neo4j_value_format(&_value,
                                              &text) == 0) );
    const bool good = ( (made)                &&
                        (strcmp(json,
                                _json) == 0)  &&
                        (strcmp(text,
                                (_text) ? _text
                                        : _json) == 0) );

    if (!good)
    {
        D_TEST_NOTE("got %s and %s, want %s",
                    (json) ? json
                           : "nothing",
                    (text) ? text
                           : "nothing",
                    _json);
    }

    d_db_free(json);
    d_db_free(text);

    return good;
}

/*
d_tests_neo4j_value_making
  each constructor
  Tests the following:
  - the type, the size and the fields of what it makes
  - NULL is null for a text, and a zone puts the offset aside
  - all zero is null
*/
bool
d_tests_neo4j_value_making(void)
{
    static const unsigned char uuid[16] = { 0x55u, 0x0Eu, 0x84u, 0x00u, 0xE2u,
                                            0x9Bu, 0x41u, 0xD4u, 0xA7u, 0x16u,
                                            0x44u, 0x66u, 0x55u, 0x44u, 0x00u,
                                            0x00u };
    const struct dj_neo4j_value items[2]   = { d_neo4j_value_integer(1),
                                               d_neo4j_value_null() };
    const struct dj_neo4j_entry entries[1] = { { "a",
                                                 d_neo4j_value_integer(1) } };
    const float                 three[3]   = { 1.0f, 2.0f, 3.0f };
    struct dj_neo4j_value       value;  // filled before it is read

    memset(&value,
           0,
           sizeof(value));
    D_TEST_EXPECT(value.type == D_NEO4J_TYPE_NULL);
    value = d_neo4j_value_null();
    D_TEST_EXPECT( (value.type == D_NEO4J_TYPE_NULL) &&
                   (value.size == 0u) );
    value = d_neo4j_value_boolean(true);
    D_TEST_EXPECT( (value.type == D_NEO4J_TYPE_BOOLEAN) &&
                   (value.as.boolean) );
    value = d_neo4j_value_integer(INT64_MIN);
    D_TEST_EXPECT( (value.type == D_NEO4J_TYPE_INTEGER) &&
                   (value.as.integer == INT64_MIN) );
    value = d_neo4j_value_float(-0.5);
    D_TEST_EXPECT( (value.type == D_NEO4J_TYPE_FLOAT) &&
                   (value.as.real == -0.5) );
    value = d_neo4j_value_string("abc");
    D_TEST_EXPECT( (value.type == D_NEO4J_TYPE_STRING)  &&
                   (value.size == 3u)                   &&
                   (strcmp(value.as.text,
                           "abc") == 0) );
    value = d_neo4j_value_string(NULL);
    D_TEST_EXPECT(value.type == D_NEO4J_TYPE_NULL);
    value = d_neo4j_value_string_of("abc",
                                    2u);
    D_TEST_EXPECT( (value.type == D_NEO4J_TYPE_STRING) &&
                   (value.size == 2u) );
    value = d_neo4j_value_bytes("\0\1",
                                2u);
    D_TEST_EXPECT( (value.type == D_NEO4J_TYPE_BYTES) &&
                   (value.size == 2u) );
    value = d_neo4j_value_list(items,
                               2u);
    D_TEST_EXPECT( (value.type == D_NEO4J_TYPE_LIST)  &&
                   (value.size == 2u)                 &&
                   (value.as.items == items) );
    value = d_neo4j_value_map(entries,
                              1u);
    D_TEST_EXPECT( (value.type == D_NEO4J_TYPE_MAP)  &&
                   (value.size == 1u)                &&
                   (value.as.entries == entries) );
    value = d_neo4j_value_date(-1);
    D_TEST_EXPECT( (value.type == D_NEO4J_TYPE_DATE) &&
                   (value.as.days == -1) );
    value = d_neo4j_value_time(5,
                               -3600);
    D_TEST_EXPECT( (value.type == D_NEO4J_TYPE_TIME)  &&
                   (value.as.time.nanoseconds == 5)   &&
                   (value.as.time.offset == -3600) );
    value = d_neo4j_value_local_time(6);
    D_TEST_EXPECT( (value.type == D_NEO4J_TYPE_LOCAL_TIME)  &&
                   (value.as.time.nanoseconds == 6)         &&
                   (value.as.time.offset == 0) );
    value = d_neo4j_value_date_time(7,
                                    8,
                                    3600,
                                    NULL);
    D_TEST_EXPECT( (value.type == D_NEO4J_TYPE_DATE_TIME)  &&
                   (value.as.date_time.seconds == 7)       &&
                   (value.as.date_time.nanoseconds == 8)   &&
                   (value.as.date_time.offset == 3600)     &&
                   (value.as.date_time.zone == NULL) );
    value = d_neo4j_value_date_time(7,
                                    8,
                                    3600,
                                    "Europe/Paris");
    D_TEST_EXPECT( (value.as.date_time.offset == 0) &&
                   (strcmp(value.as.date_time.zone,
                           "Europe/Paris") == 0) );
    value = d_neo4j_value_local_date_time(9,
                                          10);
    D_TEST_EXPECT( (value.type == D_NEO4J_TYPE_LOCAL_DATE_TIME)  &&
                   (value.as.date_time.seconds == 9)             &&
                   (value.as.date_time.nanoseconds == 10) );
    value = d_neo4j_value_duration(1,
                                   2,
                                   3,
                                   4);
    D_TEST_EXPECT( (value.type == D_NEO4J_TYPE_DURATION)  &&
                   (value.as.duration.months == 1)        &&
                   (value.as.duration.days == 2)          &&
                   (value.as.duration.seconds == 3)       &&
                   (value.as.duration.nanoseconds == 4) );
    value = d_neo4j_value_point(D_NEO4J_SRID_CARTESIAN,
                                1.0,
                                2.0);
    D_TEST_EXPECT( (value.type == D_NEO4J_TYPE_POINT)  &&
                   (value.as.point.srid == 7203)       &&
                   (value.as.point.dimensions == 2u)   &&
                   (value.as.point.x == 1.0)           &&
                   (value.as.point.y == 2.0) );
    value = d_neo4j_value_point_3d(D_NEO4J_SRID_WGS_84_3D,
                                   1.0,
                                   2.0,
                                   3.0);
    D_TEST_EXPECT( (value.as.point.srid == 4979)      &&
                   (value.as.point.dimensions == 3u)  &&
                   (value.as.point.z == 3.0) );
    value = d_neo4j_value_vector(D_NEO4J_VECTOR_FLOAT32,
                                 three,
                                 3u);
    D_TEST_EXPECT( (value.type == D_NEO4J_TYPE_VECTOR)               &&
                   (value.size == 3u)                                &&
                   (value.as.vector.type == D_NEO4J_VECTOR_FLOAT32)  &&
                   (value.as.vector.data == three) );
    value = d_neo4j_value_uuid(uuid);
    D_TEST_EXPECT( (value.type == D_NEO4J_TYPE_UUID) &&
                   (memcmp(value.as.uuid,
                           uuid,
                           16u) == 0) );

    return true;
}

/*
d_tests_neo4j_value_names
  the types' names, and a vector's numbers' sizes
  Tests the following:
  - each name as Neo4j has it, and "" past the last
  - each size, and 0 past the last
*/
bool
d_tests_neo4j_value_names(void)
{
    static const char* const names[] =
    {
        "Null", "Boolean", "Integer", "Float", "Bytes", "String", "List", "Map",
        "Node", "Relationship", "Path", "Date", "ZonedTime", "LocalTime",
        "ZonedDateTime", "LocalDateTime", "Duration", "Point", "Vector", "UUID",
        "Unsupported"
    };
    static const size_t sizes[] = { 1u, 2u, 4u, 8u, 4u, 8u, 0u };

    for (size_t i = 0u; i < (sizeof(names) / sizeof(names[0])); ++i)
    {
        D_TEST_EXPECT(strcmp(d_neo4j_type_name((enum dj_neo4j_type)i),
                             names[i]) == 0);
    }

    D_TEST_EXPECT(d_neo4j_type_name((enum dj_neo4j_type)21)[0] == '\0');

    for (size_t i = 0u; i < (sizeof(sizes) / sizeof(sizes[0])); ++i)
    {
        D_TEST_EXPECT(d_neo4j_vector_type_size((enum dj_neo4j_vector_type)i) ==
                      sizes[i]);
    }

    return true;
}

/*
d_tests_neo4j_value_finding
  values by name
  Tests the following:
  - in a map, and among a node's and a relationship's properties
  - the last of a name given twice, exactly the name asked for
  - NULL where there is none, in any other type, and for NULL arguments
*/
bool
d_tests_neo4j_value_finding(void)
{
    const struct dj_neo4j_entry entries[] =
    {
        { "a",  d_neo4j_value_integer(1) },
        { "ab", d_neo4j_value_integer(2) },
        { "a",  d_neo4j_value_integer(3) }
    };
    const struct dj_neo4j_value map = d_neo4j_value_map(entries,
                                                        3u);
    struct dj_neo4j_node         node;  // filled before it is read
    struct dj_neo4j_relationship link;  // filled before it is read
    struct dj_neo4j_value        value = d_neo4j_value_null();

    memset(&node,
           0,
           sizeof(node));
    memset(&link,
           0,
           sizeof(link));
    node.properties = map;
    link.properties = map;
    D_TEST_EXPECT(d_neo4j_value_find(&map,
                                     "a") == &entries[2].value);
    D_TEST_EXPECT(d_neo4j_value_find(&map,
                                     "ab") == &entries[1].value);
    D_TEST_EXPECT(d_neo4j_value_find(&map,
                                     "A") == NULL);
    D_TEST_EXPECT(d_neo4j_value_find(&map,
                                     "") == NULL);
    value.type    = D_NEO4J_TYPE_NODE;
    value.as.node = &node;
    D_TEST_EXPECT(d_neo4j_value_find(&value,
                                     "ab") == &entries[1].value);
    value.type            = D_NEO4J_TYPE_RELATIONSHIP;
    value.as.relationship = &link;
    D_TEST_EXPECT(d_neo4j_value_find(&value,
                                     "ab") == &entries[1].value);
    value = d_neo4j_value_integer(1);
    D_TEST_EXPECT(d_neo4j_value_find(&value,
                                     "a") == NULL);
    D_TEST_EXPECT(d_neo4j_value_find(NULL,
                                     "a") == NULL);
    D_TEST_EXPECT(d_neo4j_value_find(&map,
                                     NULL) == NULL);

    return true;
}

/*
d_tests_neo4j_value_conversions
  values as C's types
  Tests the following:
  - what converts exactly, at the edges: 2^53 and 2^53 + 1 as a double, the
    smallest integer, 2^63, a NaN and an infinity as an integer
  - what does not leaves the place it would go as it was
  - a NULL argument
*/
bool
d_tests_neo4j_value_conversions(void)
{
    static const struct
    {
        double  real;
        bool    converts;
        int64_t integer;
    } reals[] =
    {
        { 0.0,                    true,  0                 },
        { -0.0,                   true,  0                 },
        { 1.0,                    true,  1                 },
        { 1.5,                    false, 0                 },
        { 9007199254740992.0,     true,  9007199254740992  },
        { -9223372036854775808.0, true,  INT64_MIN         },
        { 9223372036854775807.0,  false, 0                 },
        { 1e300,                  false, 0                 }
    };
    struct dj_neo4j_value value  = d_neo4j_value_boolean(true);
    bool                  truth  = false;
    int64_t               number = 42;
    double                real   = 42.0;
    const char*           text   = "kept";

    D_TEST_EXPECT( (d_neo4j_value_to_bool(&value,
                                          &truth) == 0) &&
                   (truth) );
    D_TEST_EXPECT(d_neo4j_value_to_int64(&value,
                                         &number) == D_DB_MISMATCH);

    for (size_t i = 0u; i < (sizeof(reals) / sizeof(reals[0])); ++i)
    {
        value  = d_neo4j_value_float(reals[i].real);
        number = 42;

        const int result = d_neo4j_value_to_int64(&value,
                                                  &number);

        D_TEST_EXPECT(result == ((reals[i].converts) ? 0
                                                     : D_DB_MISMATCH));
        D_TEST_EXPECT(number == ((reals[i].converts) ? reals[i].integer
                                                     : 42));
    }

    // a NaN and an infinity, which no literal of C's names portably
    real   = 0.0;
    value  = d_neo4j_value_float(real / real);
    number = 42;
    D_TEST_EXPECT(d_neo4j_value_to_int64(&value,
                                         &number) == D_DB_MISMATCH);
    value = d_neo4j_value_float(1.0 / real);
    D_TEST_EXPECT(d_neo4j_value_to_int64(&value,
                                         &number) == D_DB_MISMATCH);
    D_TEST_EXPECT(number == 42);

    value = d_neo4j_value_integer(9007199254740992);
    D_TEST_EXPECT( (d_neo4j_value_to_double(&value,
                                            &real) == 0) &&
                   (real == 9007199254740992.0) );
    value = d_neo4j_value_integer(9007199254740993);
    D_TEST_EXPECT(d_neo4j_value_to_double(&value,
                                          &real) == D_DB_MISMATCH);
    value = d_neo4j_value_integer(INT64_MAX);
    D_TEST_EXPECT(d_neo4j_value_to_double(&value,
                                          &real) == D_DB_MISMATCH);
    value = d_neo4j_value_integer(INT64_MIN);
    D_TEST_EXPECT( (d_neo4j_value_to_double(&value,
                                            &real) == 0) &&
                   (real == -9223372036854775808.0) );
    value = d_neo4j_value_string("abc");
    D_TEST_EXPECT(d_neo4j_value_to_double(&value,
                                          &real) == D_DB_MISMATCH);
    D_TEST_EXPECT( (d_neo4j_value_to_text(&value,
                                          &text) == 0) &&
                   (strcmp(text,
                           "abc") == 0) );
    value = d_neo4j_value_null();
    text  = "kept";
    D_TEST_EXPECT(d_neo4j_value_to_text(&value,
                                        &text) == D_DB_MISMATCH);
    D_TEST_EXPECT(strcmp(text,
                         "kept") == 0);
    D_TEST_EXPECT(d_neo4j_value_to_bool(&value,
                                        &truth) == D_DB_MISMATCH);
    D_TEST_EXPECT(d_neo4j_value_to_bool(NULL,
                                        &truth) == D_DB_INVALID_ARGUMENT);
    D_TEST_EXPECT(d_neo4j_value_to_int64(&value,
                                         NULL) ==
                  D_DB_INVALID_ARGUMENT);
    D_TEST_EXPECT(d_neo4j_value_to_double(NULL,
                                          &real) ==
                  D_DB_INVALID_ARGUMENT);
    D_TEST_EXPECT(d_neo4j_value_to_text(NULL,
                                        &text) == D_DB_INVALID_ARGUMENT);

    return true;
}

/*
d_tests_neo4j_value_equality
  values that are the same, and that are not
  Tests the following:
  - a value of every type equals a copy of itself, and no value of another
  - 1 and 1.0 differ; a NaN equals a NaN
  - maps compare whatever their order, and by every entry; two entries under
    one name, by their places
  - lists compare by every item, and paths by every node and relationship
  - nodes compare by their element ids alone
  - NULL equals only NULL
*/
bool
d_tests_neo4j_value_equality(void)
{
    static const unsigned char uuid[16] = { 1u, 2u, 3u, 4u, 5u, 6u, 7u, 8u, 9u,
                                            10u, 11u, 12u, 13u, 14u, 15u, 16u };
    const double                zero      = 0.0;
    const int16_t               shorts[3] = { 1, -1, 1 };
    const struct dj_neo4j_value items[2]  = { d_neo4j_value_integer(1),
                                              d_neo4j_value_string("x") };
    const struct dj_neo4j_entry one[2]    =
    {
        { "a", d_neo4j_value_integer(1) },
        { "b", d_neo4j_value_null()     }
    };
    const struct dj_neo4j_entry two[2]    =
    {
        { "b", d_neo4j_value_null()     },
        { "a", d_neo4j_value_integer(1) }
    };
    const struct dj_neo4j_entry other[2]  =
    {
        { "a", d_neo4j_value_integer(1) },
        { "c", d_neo4j_value_null()     }
    };
    const struct dj_neo4j_entry twice[2]  =
    {
        { "a", d_neo4j_value_integer(1) },
        { "a", d_neo4j_value_null()     }
    };
    const struct dj_neo4j_entry turned[2] =
    {
        { "a", d_neo4j_value_null()     },
        { "a", d_neo4j_value_integer(1) }
    };
    struct dj_neo4j_node  node = { 1, "4:a:1", 0u, NULL, { D_NEO4J_TYPE_MAP, 0u,
                                                           { false } } };
    struct dj_neo4j_node  same = { 2, "4:a:1", 0u, NULL, { D_NEO4J_TYPE_MAP, 0u,
                                                           { false } } };
    struct dj_neo4j_value nodes[2];  // filled before it is read

    nodes[0]         = d_neo4j_value_null();
    nodes[0].type    = D_NEO4J_TYPE_NODE;
    nodes[0].as.node = &node;
    nodes[1]         = nodes[0];
    nodes[1].as.node = &same;

    const struct dj_neo4j_value all[] =
    {
        d_neo4j_value_null(),
        d_neo4j_value_boolean(true),
        d_neo4j_value_boolean(false),
        d_neo4j_value_integer(1),
        d_neo4j_value_float(1.0),
        d_neo4j_value_float(zero / zero),
        d_neo4j_value_string("x"),
        d_neo4j_value_string("y"),
        d_neo4j_value_string(""),
        d_neo4j_value_bytes("x",
                            1u),
        d_neo4j_value_list(items,
                           2u),
        d_neo4j_value_list(items,
                           1u),
        d_neo4j_value_list(NULL,
                           0u),
        d_neo4j_value_map(one,
                          2u),
        d_neo4j_value_map(one,
                          1u),
        nodes[0],
        d_neo4j_value_date(1),
        d_neo4j_value_time(1,
                           0),
        d_neo4j_value_time(1,
                           60),
        d_neo4j_value_local_time(1),
        d_neo4j_value_date_time(1,
                                0,
                                0,
                                NULL),
        d_neo4j_value_date_time(1,
                                0,
                                0,
                                "UTC"),
        d_neo4j_value_local_date_time(1,
                                      0),
        d_neo4j_value_duration(1,
                               0,
                               0,
                               0),
        d_neo4j_value_duration(0,
                               1,
                               0,
                               0),
        d_neo4j_value_point(7203,
                            1.0,
                            2.0),
        d_neo4j_value_point_3d(7203,
                               1.0,
                               2.0,
                               0.0),
        d_neo4j_value_vector(D_NEO4J_VECTOR_INT16,
                             shorts,
                             2u),
        d_neo4j_value_vector(D_NEO4J_VECTOR_INT16,
                             &shorts[1],
                             2u),
        d_neo4j_value_vector(D_NEO4J_VECTOR_INT32,
                             shorts,
                             1u),
        d_neo4j_value_uuid(uuid)
    };
    const size_t count = sizeof(all) / sizeof(all[0]);

    for (size_t i = 0u; i < count; ++i)
    {
        for (size_t j = 0u; j < count; ++j)
        {
            if (!D_TEST_EXPECT(d_neo4j_value_equal(&all[i],
                                                   &all[j]) ==
                               (i == j)))
            {
                D_TEST_NOTE("values %lu and %lu",
                            (unsigned long)i,
                            (unsigned long)j);
            }
        }
    }

    const struct dj_neo4j_value left  = d_neo4j_value_map(one,
                                                          2u);
    const struct dj_neo4j_value right = d_neo4j_value_map(two,
                                                          2u);
    const struct dj_neo4j_value third = d_neo4j_value_map(other,
                                                          2u);
    const struct dj_neo4j_value twins = d_neo4j_value_map(twice,
                                                          2u);
    const struct dj_neo4j_value apart = d_neo4j_value_map(turned,
                                                          2u);

    D_TEST_EXPECT(d_neo4j_value_equal(&twins,
                                      &twins));
    D_TEST_EXPECT(!d_neo4j_value_equal(&twins,
                                       &apart));
    D_TEST_EXPECT(d_neo4j_value_equal(&left,
                                      &right));
    D_TEST_EXPECT(!d_neo4j_value_equal(&left,
                                       &third));
    D_TEST_EXPECT(d_neo4j_value_equal(&nodes[0],
                                      &nodes[1]));
    same.element_id = "4:a:2";
    D_TEST_EXPECT(!d_neo4j_value_equal(&nodes[0],
                                       &nodes[1]));
    D_TEST_EXPECT(d_neo4j_value_equal(NULL,
                                      NULL));

    // the first item, the last, or none another
    const struct dj_neo4j_value pairs[3][2] =
    {
        { d_neo4j_value_integer(1), d_neo4j_value_string("x") },
        { d_neo4j_value_integer(2), d_neo4j_value_string("x") },
        { d_neo4j_value_integer(1), d_neo4j_value_string("y") }
    };
    const struct dj_neo4j_value listed = d_neo4j_value_list(items,
                                                            2u);

    for (size_t i = 0u; i < 3u; ++i)
    {
        const struct dj_neo4j_value pair = d_neo4j_value_list(pairs[i],
                                                              2u);

        D_TEST_EXPECT(d_neo4j_value_equal(&listed,
                                          &pair) == (i == 0u));
    }

    // node and same, whose ids differ now, joined by one tie or another
    const struct dj_neo4j_relationship  ties[2] =
    {
        { 1, 1, 2, "r", "a", "b", "T", d_neo4j_value_map(NULL,
                                                         0u) },
        { 1, 1, 2, "s", "a", "b", "T", d_neo4j_value_map(NULL,
                                                         0u) }
    };
    const struct dj_neo4j_node* const   ends[4][2] =
    {
        { &node, &same }, { &node, &same }, { &same, &same }, { &node, &node }
    };
    const struct dj_neo4j_relationship* links[2] = { &ties[0], &ties[1] };
    const struct dj_neo4j_path          walk     = { 1u, ends[0], &links[0] };
    const struct dj_neo4j_path          walks[5] =
    {
        { 1u, ends[1], &links[0] }, { 1u, ends[1], &links[1] },
        { 1u, ends[2], &links[0] }, { 1u, ends[3], &links[0] },
        { 0u, ends[0], NULL }
    };
    struct dj_neo4j_value               paths[2];  // filled before it is read

    paths[0]         = d_neo4j_value_null();
    paths[0].type    = D_NEO4J_TYPE_PATH;
    paths[0].as.path = &walk;
    paths[1]         = paths[0];

    for (size_t i = 0u; i < 5u; ++i)
    {
        paths[1].as.path = &walks[i];

        if (!D_TEST_EXPECT(d_neo4j_value_equal(&paths[0],
                                               &paths[1]) ==
                           (i == 0u)))
        {
            D_TEST_NOTE("path %lu",
                        (unsigned long)i);
        }
    }

    D_TEST_EXPECT(!d_neo4j_value_equal(&left,
                                       NULL));

    return true;
}

/*
d_tests_neo4j_value_calendar
  days and dates
  Tests the following:
  - dates whose days are known, leap days and the years around them, before 1970
    and before year 1
  - Neo4j's first and last dates
  - every day of 8 years, forward and back, one after another
  - a month or a day outside its range counts on
  - numbers far past any date overflow nothing
*/
bool
d_tests_neo4j_value_calendar(void)
{
    static const struct
    {
        int64_t days;
        int64_t year;
        int     month;
        int     day;
    } dates[] =
    {
        { 0,              1970,       1,  1  },
        { -1,             1969,       12, 31 },
        { 11016,          2000,       2,  29 },
        { 11017,          2000,       3,  1  },
        { -25509,         1900,       2,  28 },
        { -25508,         1900,       3,  1  },
        { 20811,          2026,       12, 24 },
        { -719468,        0,          3,  1  },
        { -719469,        0,          2,  29 },
        { -719528,        0,          1,  1  },
        { -719529,        -1,         12, 31 },
        { 365241780471,   999999999,  12, 31 },
        { -365243219162,  -999999999, 1,  1  }
    };
    int64_t year  = 0;
    int     month = 0;
    int     day   = 0;

    for (size_t i = 0u; i < (sizeof(dates) / sizeof(dates[0])); ++i)
    {
        d_neo4j_date_from_days(dates[i].days,
                               &year,
                               &month,
                               &day);

        const bool there = (d_neo4j_days_from_date(dates[i].year,
                                                   dates[i].month,
                                                   dates[i].day) ==
                            dates[i].days);
        const bool back  = ( (year == dates[i].year)    &&
                             (month == dates[i].month)  &&
                             (day == dates[i].day) );

        if (!D_TEST_EXPECT( (there) &&
                            (back) ))
        {
            D_TEST_NOTE("day %lld is %lld-%d-%d",
                        (long long)dates[i].days,
                        (long long)year,
                        month,
                        day);
        }
    }

    // eight years, one with a leap day at its start
    int64_t before = 0;

    for (int64_t at = 10957 - 1461; at < (10957 + 1461); ++at)
    {
        d_neo4j_date_from_days(at,
                               &year,
                               &month,
                               &day);

        const int64_t order = (((year * 100) + month) * 100) + day;

        D_TEST_REQUIRE(order > before);
        D_TEST_REQUIRE(d_neo4j_days_from_date(year,
                                              month,
                                              day) == at);
        before = order;
    }

    D_TEST_EXPECT(d_neo4j_days_from_date(2026,
                                         1,
                                         32) ==
                  d_neo4j_days_from_date(2026,
                                         2,
                                         1));
    D_TEST_EXPECT(d_neo4j_days_from_date(2026,
                                         13,
                                         1) ==
                  d_neo4j_days_from_date(2027,
                                         1,
                                         1));
    D_TEST_EXPECT(d_neo4j_days_from_date(2026,
                                         0,
                                         1) ==
                  d_neo4j_days_from_date(2025,
                                         12,
                                         1));
    D_TEST_EXPECT(d_neo4j_days_from_date(2026,
                                         3,
                                         0) ==
                  d_neo4j_days_from_date(2026,
                                         2,
                                         28));
    d_neo4j_date_from_days(INT64_MAX,
                           &year,
                           &month,
                           &day);
    d_neo4j_date_from_days(INT64_MIN,
                           &year,
                           NULL,
                           NULL);
    (void)d_neo4j_days_from_date(INT64_MAX,
                                 2147483647,
                                 2147483647);
    (void)d_neo4j_days_from_date(INT64_MIN,
                                 -2147483647,
                                 -2147483647);
    d_neo4j_date_from_days(0,
                           NULL,
                           NULL,
                           NULL);

    return true;
}

/*
d_tests_neo4j_value_copies
  values kept past what they were read from
  Tests the following:
  - a copy equals what it was made of, and stays so once that is changed
  - a text's NUL is copied, and an empty text and empty bytes are there
  - nesting past the layer's limit is D_NEO4J_LAYER_TOO_DEEP, and just within
    it is copied
  - a type that is none, and NULL, are refused, and nothing is written
*/
bool
d_tests_neo4j_value_copies(void)
{
    char                  text[8]  = "before";
    struct dj_neo4j_value items[3] = { d_neo4j_value_string(text),
                                       d_neo4j_value_string(""),
                                       d_neo4j_value_bytes("\0\1\2",
                                                           3u) };
    struct dj_neo4j_entry entry    = { text, d_neo4j_value_list(items,
                                                                3u) };
    struct dj_neo4j_value value    = d_neo4j_value_map(&entry,
                                                       1u);
    struct dj_neo4j_value* copy    = NULL;
    static struct dj_neo4j_value nest[D_CFG_NEO4J_DEPTH_MAX + 2];

    D_TEST_REQUIRE(d_neo4j_value_copy(&value,
                                      &copy) == 0);
    D_TEST_EXPECT(d_neo4j_value_equal(&value,
                                      copy));
    memcpy(text,
           "after!",
           7u);

    const struct dj_neo4j_value* const list = d_neo4j_value_find(copy,
                                                                 "before");

    D_TEST_REQUIRE( (list != NULL) &&
                    (list->size == 3u) );
    D_TEST_EXPECT(strcmp(list->as.items[0].as.text,
                         "before") == 0);
    D_TEST_EXPECT(list->as.items[1].as.text[0] == '\0');
    D_TEST_EXPECT(memcmp(list->as.items[2].as.bytes,
                         "\0\1\2",
                         3u) == 0);
    d_db_free(copy);
    copy = NULL;

    // a relationship, each part of which is its own
    struct dj_neo4j_relationship tie = { 7, 8, 9, "r", "a", "b", "T", value };
    struct dj_neo4j_value        tied = d_neo4j_value_null();

    tied.type            = D_NEO4J_TYPE_RELATIONSHIP;
    tied.as.relationship = &tie;
    D_TEST_REQUIRE(d_neo4j_value_copy(&tied,
                                      &copy) == 0);

    const struct dj_neo4j_relationship* const kept = copy->as.relationship;

    D_TEST_EXPECT( (kept->id == 7)        &&
                   (kept->start_id == 8)  &&
                   (kept->end_id == 9) );
    D_TEST_EXPECT( (kept->element_id != tie.element_id)  &&
                   (strcmp(kept->element_id,
                           "r") == 0)                    &&
                   (strcmp(kept->start_element_id,
                           "a") == 0)                    &&
                   (strcmp(kept->end_element_id,
                           "b") == 0)                    &&
                   (strcmp(kept->type,
                           "T") == 0) );
    D_TEST_EXPECT(d_neo4j_value_equal(&kept->properties,
                                      &value));
    d_db_free(copy);
    copy = NULL;

    // one list in another, as deep as the layer goes and one deeper
    nest[0] = d_neo4j_value_integer(1);

    for (size_t i = 1u; i <= (D_CFG_NEO4J_DEPTH_MAX + 1); ++i)
    {
        nest[i] = d_neo4j_value_list(&nest[i - 1u],
                                     1u);
    }

    D_TEST_EXPECT(d_neo4j_value_copy(&nest[D_CFG_NEO4J_DEPTH_MAX],
                                     &copy) == 0);
    d_db_free(copy);
    copy = NULL;
    D_TEST_EXPECT(d_neo4j_value_copy(&nest[D_CFG_NEO4J_DEPTH_MAX + 1],
                                     &copy) ==
                  D_NEO4J_LAYER_TOO_DEEP);
    D_TEST_EXPECT(copy == NULL);
    value      = d_neo4j_value_null();
    value.type = (enum dj_neo4j_type)99;
    D_TEST_EXPECT(d_neo4j_value_copy(&value,
                                     &copy) == D_DB_INVALID_ARGUMENT);
    D_TEST_EXPECT(d_neo4j_value_copy(NULL,
                                     &copy) == D_DB_INVALID_ARGUMENT);
    D_TEST_EXPECT(d_neo4j_value_copy(&nest[0],
                                     NULL) == D_DB_INVALID_ARGUMENT);
    D_TEST_EXPECT(copy == NULL);

    return true;
}

// dj_internal_tests_neo4j_nest
//   struct: room for a value that holds a value, and so on, each level's parts
// in the place of its number.
struct dj_internal_tests_neo4j_nest
{
    struct dj_neo4j_value               values[D_CFG_NEO4J_DEPTH_MAX + 2];
    struct dj_neo4j_entry               entries[D_CFG_NEO4J_DEPTH_MAX + 2];
    struct dj_neo4j_node                nodes[D_CFG_NEO4J_DEPTH_MAX + 2];
    struct dj_neo4j_relationship        ties[D_CFG_NEO4J_DEPTH_MAX + 2];
    struct dj_neo4j_path                paths[D_CFG_NEO4J_DEPTH_MAX + 2];
    // what the paths are of: a node, a relationship, and one more node, plain
    const struct dj_neo4j_node*         walks[D_CFG_NEO4J_DEPTH_MAX + 2][2];
    const struct dj_neo4j_relationship* links[D_CFG_NEO4J_DEPTH_MAX + 2][1];
    struct dj_neo4j_node                plain;
};

/**
 * @brief Makes a value of a kind that holds one of the kind, and so on, to an
 *        exact depth.
 *
 * @param[out] _room    holds every level.
 * @param[in]  _type    the kind.
 * @param[in]  _levels  the depth, of which a node and a relationship take two,
 *                      a map being in them, and a path three; lists take what
 *                      is left.
 * @return the outermost.
 *
 * A path holds the next one in its first node and in its relationship, by
 * turns.
 */
static
struct dj_neo4j_value
d_internal_tests_neo4j_make_nest(
    struct dj_internal_tests_neo4j_nest* _room,
    enum dj_neo4j_type                   _type,
    size_t                               _levels
)
{
    const size_t each = ( (_type == D_NEO4J_TYPE_LIST) ||
                          (_type == D_NEO4J_TYPE_MAP) ) ? 1u
                        : (_type == D_NEO4J_TYPE_PATH)  ? 3u
                                                        : 2u;
    const struct dj_neo4j_value none  = d_neo4j_value_map(NULL,
                                                          0u);
    struct dj_neo4j_value       value = d_neo4j_value_integer(1);
    size_t                      left  = _levels;

    memset(_room,
           0,
           sizeof(*_room));
    _room->plain.element_id = "b";
    _room->plain.properties = none;

    for (size_t i = 0u; left > 0u; ++i)
    {
        struct dj_neo4j_node* const         node  = &_room->nodes[i];
        struct dj_neo4j_relationship* const tie   = &_room->ties[i];
        struct dj_neo4j_path* const         path  = &_room->paths[i];
        const bool                          paths = (_type ==
                                                     D_NEO4J_TYPE_PATH);

        _room->values[i]        = value;
        _room->entries[i].key   = "a";
        _room->entries[i].value = value;

        const struct dj_neo4j_value map = d_neo4j_value_map(&_room->entries[i],
                                                            1u);

        // what does not take one of the kind takes lists
        if ( (left < each) ||
             (_type == D_NEO4J_TYPE_LIST) )
        {
            value = d_neo4j_value_list(&_room->values[i],
                                       1u);
            --left;

            continue;
        }

        left                  -= each;
        node->element_id       = "a";
        node->properties       = ( (paths) &&
                                   ((i % 2u) == 1u) ) ? none : map;
        tie->element_id        = "r";
        tie->start_element_id  = "a";
        tie->end_element_id    = "b";
        tie->type              = "T";
        tie->properties        = ( (paths) &&
                                   ((i % 2u) == 0u) ) ? none : map;
        _room->walks[i][0]     = node;
        _room->walks[i][1]     = &_room->plain;
        _room->links[i][0]     = tie;
        path->length           = 1u;
        path->nodes            = _room->walks[i];
        path->relationships    = _room->links[i];
        value                  = map;

        if (_type != D_NEO4J_TYPE_MAP)
        {
            value      = d_neo4j_value_null();
            value.type = _type;
        }

        if (_type == D_NEO4J_TYPE_NODE)
        {
            value.as.node = node;
        }

        if (_type == D_NEO4J_TYPE_RELATIONSHIP)
        {
            value.as.relationship = tie;
        }

        if (paths)
        {
            value.as.path = path;
        }
    }

    return value;
}

/*
d_tests_neo4j_value_nesting
  values in values, at the layer's limit
  Tests the following:
  - lists, maps, nodes, relationships and paths, each in one of its own kind, as
    deep as the layer goes, are copied and written as JSON and as text; one
    level deeper each is D_NEO4J_LAYER_TOO_DEEP
*/
bool
d_tests_neo4j_value_nesting(void)
{
    static const enum dj_neo4j_type types[5] =
    {
        D_NEO4J_TYPE_LIST, D_NEO4J_TYPE_MAP, D_NEO4J_TYPE_NODE,
        D_NEO4J_TYPE_RELATIONSHIP, D_NEO4J_TYPE_PATH
    };
    static struct dj_internal_tests_neo4j_nest room;

    for (size_t i = 0u; i < 10u; ++i)
    {
        const enum dj_neo4j_type    type   = types[i / 2u];
        const int                   wanted = ((i % 2u) == 0u)
                                                 ? 0
                                                 : D_NEO4J_LAYER_TOO_DEEP;
        const struct dj_neo4j_value value  = d_internal_tests_neo4j_make_nest(
            &room,
            type,
            (size_t)D_CFG_NEO4J_DEPTH_MAX + (i % 2u));
        struct dj_neo4j_value* copy = NULL;
        char*                  json = NULL;
        char*                  text = NULL;

        if (!D_TEST_EXPECT( (d_neo4j_value_copy(&value,
                                                &copy) == wanted)     &&
                            (d_neo4j_value_to_json(&value,
                                                   &json) == wanted)  &&
                            (d_neo4j_value_format(&value,
                                                  &text) == wanted) ))
        {
            D_TEST_NOTE("for a %s, %lu",
                        d_neo4j_type_name(type),
                        (unsigned long)(i % 2u));
        }

        D_TEST_EXPECT( ((copy != NULL) == (wanted == 0))  &&
                       ((json != NULL) == (wanted == 0))  &&
                       ((text != NULL) == (wanted == 0)) );
        d_db_free(copy);
        d_db_free(json);
        d_db_free(text);
    }

    return true;
}

// D_TESTS_NEO4J_STEPS
//   constant: how many steps a test's longest path takes.
#define D_TESTS_NEO4J_STEPS 400u

// D_TESTS_NEO4J_FLOORS
//   constant: how many paths a test puts one in another.
#define D_TESTS_NEO4J_FLOORS 40u

/*
d_tests_neo4j_value_walks
  paths that pass the same places again and again
  Tests the following:
  - a copy has each node and relationship once, joined as they were
  - a text has each as often as it is passed, up to D_CFG_NEO4J_MESSAGE_MAX
    bytes, a NUL among them; past it, it is D_NEO4J_LAYER_TOO_LARGE
  - paths in the nodes of paths, each of which would treble what is in it
  - a path of hundreds of places, no two alike; one of a step, and of none
  - a list whose parts, by what they say of their size, no memory could hold
*/
bool
d_tests_neo4j_value_walks(void)
{
    static struct dj_neo4j_node                nodes[D_TESTS_NEO4J_STEPS + 1];
    static struct dj_neo4j_relationship        ties[D_TESTS_NEO4J_STEPS + 1];
    static const struct dj_neo4j_node*         stops[D_TESTS_NEO4J_STEPS + 1];
    static const struct dj_neo4j_relationship* links[D_TESTS_NEO4J_STEPS];
    static struct dj_neo4j_path                floors[D_TESTS_NEO4J_FLOORS];
    static struct dj_neo4j_entry               rooms[D_TESTS_NEO4J_FLOORS];
    struct dj_tests_neo4j_bytes long_text = { NULL, 0u, 0u };
    struct dj_neo4j_entry       words     = { "t", d_neo4j_value_null() };
    struct dj_neo4j_path        walk      = { D_TESTS_NEO4J_STEPS, stops,
                                              links };
    struct dj_neo4j_value       value     = d_neo4j_value_null();
    struct dj_neo4j_value*      copy      = NULL;
    char*                       json      = NULL;
    char*                       again     = NULL;

    if (D_CFG_NEO4J_MESSAGE_MAX > 16777216)
    {
        D_TEST_SKIP("built with a limit too large to reach");
    }

    // to and fro between two nodes, one of a text of 10,000 letters
    words.value = d_neo4j_value_string(d_tests_neo4j_add(&long_text,
                                                         "x",
                                                         10000u));

    for (size_t i = 0u; i <= D_TESTS_NEO4J_STEPS; ++i)
    {
        nodes[i].element_id       = (i == 0u) ? "a" : "b";
        nodes[i].properties       = d_neo4j_value_map(&words,
                                                      (i == 0u) ? 1u : 0u);
        ties[i].element_id        = "r";
        ties[i].start_element_id  = "a";
        ties[i].end_element_id    = "b";
        ties[i].type              = "T";
        ties[i].properties        = d_neo4j_value_map(NULL,
                                                      0u);
        stops[i]                  = &nodes[i % 2u];
    }

    for (size_t i = 0u; i < D_TESTS_NEO4J_STEPS; ++i)
    {
        links[i] = &ties[0];
    }

    value.type    = D_NEO4J_TYPE_PATH;
    value.as.path = &walk;
    D_TEST_REQUIRE(d_neo4j_value_copy(&value,
                                      &copy) == 0);
    D_TEST_EXPECT(d_neo4j_value_equal(&value,
                                      copy));
    D_TEST_EXPECT( (copy->as.path->nodes[0] != &nodes[0])                &&
                   (copy->as.path->nodes[0] == copy->as.path->nodes[2])  &&
                   (copy->as.path->nodes[1] == copy->as.path->nodes[3])  &&
                   (copy->as.path->nodes[0] != copy->as.path->nodes[1])  &&
                   (copy->as.path->relationships[0] ==
                    copy->as.path->relationships[1]) );
    D_TEST_EXPECT(d_neo4j_value_to_json(&value,
                                        &json) ==
                  D_NEO4J_LAYER_TOO_LARGE);
    D_TEST_EXPECT(d_neo4j_value_format(copy,
                                       &json) == D_NEO4J_LAYER_TOO_LARGE);
    D_TEST_EXPECT(json == NULL);
    d_db_free(copy);

    // a fifth as long, it is written
    walk.length = D_TESTS_NEO4J_STEPS / 5;
    D_TEST_REQUIRE(d_neo4j_value_copy(&value,
                                      &copy) == 0);
    D_TEST_EXPECT( (d_neo4j_value_to_json(&value,
                                          &json) == 0)   &&
                   (d_neo4j_value_to_json(copy,
                                          &again) == 0)  &&
                   (strlen(json) > 400000u)              &&
                   (strcmp(json,
                           again) == 0) );
    d_db_free(copy);
    d_db_free(json);
    d_db_free(again);
    json = NULL;
    d_tests_neo4j_bytes_free(&long_text);

    // no two places alike
    walk.length = D_TESTS_NEO4J_STEPS;

    for (size_t i = 0u; i <= D_TESTS_NEO4J_STEPS; ++i)
    {
        nodes[i].properties = d_neo4j_value_map(NULL,
                                                0u);
        stops[i]            = &nodes[i];
    }

    for (size_t i = 0u; i < D_TESTS_NEO4J_STEPS; ++i)
    {
        links[i] = &ties[i];
    }

    D_TEST_REQUIRE(d_neo4j_value_copy(&value,
                                      &copy) == 0);
    D_TEST_EXPECT(d_neo4j_value_equal(&value,
                                      copy));
    D_TEST_EXPECT( (copy->as.path->nodes[0] != copy->as.path->nodes[2]) &&
                   (copy->as.path->relationships[0] !=
                    copy->as.path->relationships[1]) );
    d_db_free(copy);
    copy = NULL;

    // one step, and none
    for (size_t i = 0u; i < 2u; ++i)
    {
        walk.length = 1u - i;
        D_TEST_REQUIRE(d_neo4j_value_copy(&value,
                                          &copy) == 0);
        D_TEST_EXPECT(d_neo4j_value_equal(&value,
                                          copy));
        D_TEST_EXPECT((copy->as.path->relationships != NULL) == (i == 0u));
        d_db_free(copy);
        copy = NULL;
    }

    // each floor is a path that passes, three times, the node the one below
    // it is in
    for (size_t i = 0u; i < D_TESTS_NEO4J_FLOORS; ++i)
    {
        struct dj_neo4j_value below = d_neo4j_value_integer(1);

        if (i > 0u)
        {
            below         = d_neo4j_value_null();
            below.type    = D_NEO4J_TYPE_PATH;
            below.as.path = &floors[i - 1u];
        }

        rooms[i].key            = "below";
        rooms[i].value          = below;
        nodes[i].properties     = d_neo4j_value_map(&rooms[i],
                                                    1u);
        floors[i].length        = 2u;
        floors[i].nodes         = &stops[i * 3u];
        floors[i].relationships = links;
        stops[i * 3u]           = &nodes[i];
        stops[(i * 3u) + 1u]    = &nodes[i];
        stops[(i * 3u) + 2u]    = &nodes[i];
    }

    value.as.path = &floors[D_TESTS_NEO4J_FLOORS - 1];
    D_TEST_REQUIRE(d_neo4j_value_copy(&value,
                                      &copy) == 0);
    D_TEST_EXPECT(copy->as.path->nodes[0] == copy->as.path->nodes[1]);
    D_TEST_EXPECT(d_neo4j_value_to_json(copy,
                                        &json) ==
                  D_NEO4J_LAYER_TOO_LARGE);
    D_TEST_EXPECT(json == NULL);
    d_db_free(copy);
    copy = NULL;

    // the longest text there is, and one a letter longer
    words.value = d_neo4j_value_string(
                      d_tests_neo4j_add(&long_text,
                                        "x",
                                        (size_t)D_CFG_NEO4J_MESSAGE_MAX - 1u));
    D_TEST_EXPECT(d_neo4j_value_format(&words.value,
                                       &json) == 0);
    D_TEST_EXPECT( (json) &&
                   (strlen(json) == ((size_t)D_CFG_NEO4J_MESSAGE_MAX - 1u)) );
    d_db_free(json);
    json        = NULL;
    words.value = d_neo4j_value_string(d_tests_neo4j_add(&long_text,
                                                         "x",
                                                         1u));
    D_TEST_EXPECT(d_neo4j_value_format(&words.value,
                                       &json) == D_NEO4J_LAYER_TOO_LARGE);
    D_TEST_EXPECT(json == NULL);
    d_tests_neo4j_bytes_free(&long_text);

    // two halves of what a size can count, and a little more
    const size_t                half     = ((size_t)-1) / 2u;
    const struct dj_neo4j_value parts[3] = { d_neo4j_value_bytes("x",
                                                                 half),
                                             d_neo4j_value_bytes("x",
                                                                 half),
                                             d_neo4j_value_string("x") };

    value = d_neo4j_value_list(parts,
                               3u);
    D_TEST_EXPECT(d_neo4j_value_copy(&value,
                                     &copy) == D_NEO4J_LAYER_NO_MEMORY);
    D_TEST_EXPECT(copy == NULL);

    return true;
}

/*
d_tests_neo4j_value_text_plain
  plain values as text
  Tests the following:
  - null, booleans, integers at their edges
  - floats: the fewest digits, a point where there would be none, a NaN and the
    infinities as Neo4j writes them
  - texts: what JSON escapes, and nothing else; bytes in base64, padded
  - lists and maps, empty and nested
*/
bool
d_tests_neo4j_value_text_plain(void)
{
    const double                zero     = 0.0;
    const struct dj_neo4j_value items[3] = { d_neo4j_value_integer(1),
                                             d_neo4j_value_string("a"),
                                             d_neo4j_value_null() };
    const struct dj_neo4j_entry entries[2] =
    {
        { "k\"",  d_neo4j_value_list(items,
                                     3u)  },
        { "none", d_neo4j_value_map(NULL,
                                    0u)    }
    };

    D_TEST_EXPECT(d_internal_tests_neo4j_reads(d_neo4j_value_null(),
                                               "null",
                                               NULL));
    D_TEST_EXPECT(d_internal_tests_neo4j_reads(d_neo4j_value_boolean(true),
                                               "true",
                                               NULL));
    D_TEST_EXPECT(d_internal_tests_neo4j_reads(d_neo4j_value_boolean(false),
                                               "false",
                                               NULL));
    D_TEST_EXPECT(d_internal_tests_neo4j_reads(d_neo4j_value_integer(0),
                                               "0",
                                               NULL));
    D_TEST_EXPECT(d_internal_tests_neo4j_reads(d_neo4j_value_integer(INT64_MIN),
                                               "-9223372036854775808",
                                               NULL));
    D_TEST_EXPECT(d_internal_tests_neo4j_reads(d_neo4j_value_integer(INT64_MAX),
                                               "9223372036854775807",
                                               NULL));
    D_TEST_EXPECT(d_internal_tests_neo4j_reads(d_neo4j_value_float(0.1),
                                               "0.1",
                                               NULL));
    D_TEST_EXPECT(d_internal_tests_neo4j_reads(d_neo4j_value_float(3.0),
                                               "3.0",
                                               NULL));
    D_TEST_EXPECT(d_internal_tests_neo4j_reads(d_neo4j_value_float(-0.0),
                                               "-0.0",
                                               NULL));
    D_TEST_EXPECT(d_internal_tests_neo4j_reads(d_neo4j_value_float(zero / zero),
                                               "\"NaN\"",
                                               "NaN"));
    D_TEST_EXPECT(d_internal_tests_neo4j_reads(d_neo4j_value_float(1.0 / zero),
                                               "\"Infinity\"",
                                               "Infinity"));
    D_TEST_EXPECT(d_internal_tests_neo4j_reads(d_neo4j_value_float(-1.0 / zero),
                                               "\"-Infinity\"",
                                               "-Infinity"));
    D_TEST_EXPECT(d_internal_tests_neo4j_reads(
                      d_neo4j_value_string("a\"b\\c/\n\t\x01\xC3\xA9"),
                      "\"a\\\"b\\\\c/\\u000a\\u0009\\u0001\xC3\xA9\"",
                      "a\"b\\c/\n\t\x01\xC3\xA9"));
    D_TEST_EXPECT(d_internal_tests_neo4j_reads(d_neo4j_value_string("\"\""),
                                               "\"\\\"\\\"\"",
                                               "\"\""));
    D_TEST_EXPECT(d_internal_tests_neo4j_reads(d_neo4j_value_string(""),
                                               "\"\"",
                                               ""));
    D_TEST_EXPECT(d_internal_tests_neo4j_reads(d_neo4j_value_bytes("",
                                                                   0u),
                                               "\"\"",
                                               ""));
    // what follows the bytes is none of them
    D_TEST_EXPECT(d_internal_tests_neo4j_reads(d_neo4j_value_bytes("f\xFF\xFF",
                                                                   1u),
                                               "\"Zg==\"",
                                               "Zg=="));
    D_TEST_EXPECT(d_internal_tests_neo4j_reads(d_neo4j_value_bytes("fo\xFF",
                                                                   2u),
                                               "\"Zm8=\"",
                                               "Zm8="));
    D_TEST_EXPECT(d_internal_tests_neo4j_reads(d_neo4j_value_bytes("foo",
                                                                   3u),
                                               "\"Zm9v\"",
                                               "Zm9v"));
    D_TEST_EXPECT(
        d_internal_tests_neo4j_reads(d_neo4j_value_bytes("\xFB\xEF\xFF\xFF",
                                                         4u),
                                     "\"++///w==\"",
                                     "++///w=="));
    D_TEST_EXPECT(d_internal_tests_neo4j_reads(d_neo4j_value_list(NULL,
                                                                  0u),
                                               "[]",
                                               NULL));
    D_TEST_EXPECT(
        d_internal_tests_neo4j_reads(d_neo4j_value_map(entries,
                                                       2u),
                                     "{\"k\\\"\":[1,\"a\",null],\"none\":{}}",
                                     NULL));

    // a node without an element id, as a program may make one; and nothing
    const char* const    label    = "A";
    struct dj_neo4j_node node     = { 0, NULL, 1u, &label,
                                      { D_NEO4J_TYPE_MAP, 0u, { false } } };
    struct dj_neo4j_value value   = d_neo4j_value_null();
    char*                 written = NULL;

    value.type    = D_NEO4J_TYPE_NODE;
    value.as.node = &node;
    D_TEST_EXPECT(d_internal_tests_neo4j_reads(value,
                                               "{\"elementId\":null,"
                                               "\"labels\":[\"A\"],"
                                               "\"properties\":{}}",
                                               NULL));
    D_TEST_EXPECT(d_neo4j_value_format(NULL,
                                       &written) ==
                  D_DB_INVALID_ARGUMENT);
    D_TEST_EXPECT(d_neo4j_value_format(&value,
                                       NULL) == D_DB_INVALID_ARGUMENT);
    D_TEST_EXPECT(d_neo4j_value_to_json(NULL,
                                        &written) ==
                  D_DB_INVALID_ARGUMENT);
    D_TEST_EXPECT(d_neo4j_value_to_json(&value,
                                        NULL) ==
                  D_DB_INVALID_ARGUMENT);
    D_TEST_EXPECT(written == NULL);

    return true;
}

/*
d_tests_neo4j_value_text_times
  dates, times and durations as text
  Tests the following:
  - ISO 8601's forms; a year past 9999, and one before 1, with its sign
  - a fraction without the zeros at its end; an offset with seconds in it
  - a point in time at its offset, and in a zone in UTC with the zone's name
  - a duration's parts each with its sign, an empty one, and nanoseconds that
    count forward from a negative second
*/
bool
d_tests_neo4j_value_text_times(void)
{
    static const struct
    {
        int64_t     months;
        int64_t     days;
        int64_t     seconds;
        int32_t     nanoseconds;
        const char* text;
    } durations[] =
    {
        { 0,   0,  0,       0,         "PT0S"               },
        { 14,  3,  14706,   700000000, "P1Y2M3DT4H5M6.7S"   },
        { 12,  0,  0,       0,         "P1Y"                },
        { 0,   -1, 0,       0,         "P-1D"               },
        { -13, 0,  -3600,   0,         "P-1Y-1MT-1H"        },
        { 0,   0,  -1,      500000000, "PT-0.5S"            },
        { 0,   0,  -1,      0,         "PT-1S"              },
        { 0,   0,  -2,      1,         "PT-1.999999999S"    },
        { 0,   0,  -60,     999999999, "PT-59.000000001S"   },
        { 0,   0,  60,      0,         "PT1M"               },
        { 0,   0,  1,       1,         "PT1.000000001S"     },
        { 0,   1,  0,       1,         "P1DT0.000000001S"   }
    };
    char json[64];  // filled before it is read

    for (size_t i = 0u; i < (sizeof(durations) / sizeof(durations[0])); ++i)
    {
        snprintf(json,
                 sizeof(json),
                 "\"%s\"",
                 durations[i].text);
        D_TEST_EXPECT(d_internal_tests_neo4j_reads(
                          d_neo4j_value_duration(durations[i].months,
                                                 durations[i].days,
                                                 durations[i].seconds,
                                                 durations[i].nanoseconds),
                          json,
                          durations[i].text));
    }

    D_TEST_EXPECT(d_internal_tests_neo4j_reads(d_neo4j_value_date(20811),
                                               "\"2026-12-24\"",
                                               "2026-12-24"));
    D_TEST_EXPECT(d_internal_tests_neo4j_reads(d_neo4j_value_date(2932897),
                                               "\"+10000-01-01\"",
                                               "+10000-01-01"));
    D_TEST_EXPECT(d_internal_tests_neo4j_reads(d_neo4j_value_date(-719529),
                                               "\"-0001-12-31\"",
                                               "-0001-12-31"));
    D_TEST_EXPECT(
        d_internal_tests_neo4j_reads(d_neo4j_value_local_time(86399999999999),
                                     "\"23:59:59.999999999\"",
                                     "23:59:59.999999999"));
    D_TEST_EXPECT(
        d_internal_tests_neo4j_reads(d_neo4j_value_local_time(3600500000000),
                                     "\"01:00:00.5\"",
                                     "01:00:00.5"));
    D_TEST_EXPECT(d_internal_tests_neo4j_reads(d_neo4j_value_time(0,
                                                                  0),
                                               "\"00:00:00Z\"",
                                               "00:00:00Z"));
    D_TEST_EXPECT(d_internal_tests_neo4j_reads(d_neo4j_value_time(0,
                                                                  -12600),
                                               "\"00:00:00-03:30\"",
                                               "00:00:00-03:30"));
    D_TEST_EXPECT(d_internal_tests_neo4j_reads(d_neo4j_value_time(0,
                                                                  4521),
                                               "\"00:00:00+01:15:21\"",
                                               "00:00:00+01:15:21"));
    D_TEST_EXPECT(d_internal_tests_neo4j_reads(d_neo4j_value_local_date_time(-1,
                                                                             0),
                                               "\"1969-12-31T23:59:59\"",
                                               "1969-12-31T23:59:59"));
    D_TEST_EXPECT(
        d_internal_tests_neo4j_reads(d_neo4j_value_date_time(0,
                                                             1000000,
                                                             3600,
                                                             NULL),
                                     "\"1970-01-01T01:00:00.001+01:00\"",
                                     "1970-01-01T01:00:00.001+01:00"));
    D_TEST_EXPECT(d_internal_tests_neo4j_reads(d_neo4j_value_date_time(0,
                                                                       0,
                                                                       -3600,
                                                                       NULL),
                                               "\"1969-12-31T23:00:00-01:00\"",
                                               "1969-12-31T23:00:00-01:00"));
    D_TEST_EXPECT(
        d_internal_tests_neo4j_reads(d_neo4j_value_date_time(0,
                                                             0,
                                                             0,
                                                             "Europe/Paris"),
                                     "\"1970-01-01T00:00:00Z[Europe/Paris]\"",
                                     "1970-01-01T00:00:00Z[Europe/Paris]"));
    D_TEST_EXPECT(
        d_internal_tests_neo4j_reads(d_neo4j_value_date_time(0,
                                                             0,
                                                             0,
                                                             "a\"b"),
                                     "\"1970-01-01T00:00:00Z[a\\\"b]\"",
                                     "1970-01-01T00:00:00Z[a\"b]"));

    return true;
}

/*
d_tests_neo4j_value_text_others
  points, vectors, UUIDs, and what makes no text
  Tests the following:
  - a point of two dimensions and of three, as WKT with its SRID
  - a vector of each type of number
  - a UUID's written form
  - a type that is none, NULL, and nesting past the limit are refused
*/
bool
d_tests_neo4j_value_text_others(void)
{
    static const unsigned char uuid[16] = { 0x55u, 0x0Eu, 0x84u, 0x00u, 0xE2u,
                                            0x9Bu, 0x41u, 0xD4u, 0xA7u, 0x16u,
                                            0x44u, 0x66u, 0x55u, 0x44u, 0x00u,
                                            0x0Fu };
    const int8_t          i8[2]  = { -128, 127 };
    const int16_t         i16[2] = { -32768, 32767 };
    const int32_t         i32[2] = { -2147483647 - 1, 2147483647 };
    const int64_t         i64[2] = { INT64_MIN, INT64_MAX };
    const float           f32[2] = { 0.1f, -2.0f };
    const double          f64[2] = { 0.1, 1e100 };
    struct dj_neo4j_value value  = d_neo4j_value_null();
    char*                 text   = NULL;
    static struct dj_neo4j_value nest[D_CFG_NEO4J_DEPTH_MAX + 2];

    D_TEST_EXPECT(
        d_internal_tests_neo4j_reads(d_neo4j_value_point(4326,
                                                         12.99,
                                                         55.61),
                                     "\"SRID=4326;POINT (12.99 55.61)\"",
                                     "SRID=4326;POINT (12.99 55.61)"));
    D_TEST_EXPECT(
        d_internal_tests_neo4j_reads(d_neo4j_value_point_3d(9157,
                                                            1.0,
                                                            2.0,
                                                            -3.5),
                                     "\"SRID=9157;POINT Z (1.0 2.0 -3.5)\"",
                                     "SRID=9157;POINT Z (1.0 2.0 -3.5)"));
    D_TEST_EXPECT(
        d_internal_tests_neo4j_reads(d_neo4j_value_vector(D_NEO4J_VECTOR_INT8,
                                                          i8,
                                                          2u),
                                     "[-128,127]",
                                     NULL));
    D_TEST_EXPECT(
        d_internal_tests_neo4j_reads(d_neo4j_value_vector(D_NEO4J_VECTOR_INT16,
                                                          i16,
                                                          2u),
                                     "[-32768,32767]",
                                     NULL));
    D_TEST_EXPECT(
        d_internal_tests_neo4j_reads(d_neo4j_value_vector(D_NEO4J_VECTOR_INT32,
                                                          i32,
                                                          2u),
                                     "[-2147483648,2147483647]",
                                     NULL));
    D_TEST_EXPECT(d_internal_tests_neo4j_reads(
                      d_neo4j_value_vector(D_NEO4J_VECTOR_INT64,
                                           i64,
                                           2u),
                      "[-9223372036854775808,9223372036854775807]",
                      NULL));
    D_TEST_EXPECT(d_internal_tests_neo4j_reads(
                      d_neo4j_value_vector(D_NEO4J_VECTOR_FLOAT32,
                                           f32,
                                           2u),
                      "[0.1,-2.0]",
                      NULL));
    D_TEST_EXPECT(d_internal_tests_neo4j_reads(
                      d_neo4j_value_vector(D_NEO4J_VECTOR_FLOAT64,
                                           f64,
                                           2u),
                      "[0.1,1e+100]",
                      NULL));
    D_TEST_EXPECT(
        d_internal_tests_neo4j_reads(d_neo4j_value_uuid(uuid),
                                     "\"550e8400-e29b-41d4-a716-44665544000f\"",
                                     "550e8400-e29b-41d4-a716-44665544000f"));

    value.type = (enum dj_neo4j_type)99;
    D_TEST_EXPECT(d_neo4j_value_to_json(&value,
                                        &text) ==
                  D_DB_INVALID_ARGUMENT);
    D_TEST_EXPECT(d_neo4j_value_format(&value,
                                       &text) == D_DB_INVALID_ARGUMENT);
    D_TEST_EXPECT(d_neo4j_value_to_json(NULL,
                                        &text) == D_DB_INVALID_ARGUMENT);
    D_TEST_EXPECT(d_neo4j_value_format(&value,
                                       NULL) == D_DB_INVALID_ARGUMENT);
    nest[0] = d_neo4j_value_null();

    for (size_t i = 1u; i <= (D_CFG_NEO4J_DEPTH_MAX + 1); ++i)
    {
        nest[i] = d_neo4j_value_list(&nest[i - 1u],
                                     1u);
    }

    D_TEST_EXPECT(d_neo4j_value_to_json(&nest[D_CFG_NEO4J_DEPTH_MAX + 1],
                                        &text) ==
                  D_NEO4J_LAYER_TOO_DEEP);
    D_TEST_EXPECT(text == NULL);
    D_TEST_EXPECT(d_neo4j_value_to_json(&nest[D_CFG_NEO4J_DEPTH_MAX],
                                        &text) == 0);
    d_db_free(text);

    return true;
}

/*
d_tests_neo4j_quoting
  names and texts written into Cypher
  Tests the following:
  - what would end the quotes is doubled in a name and escaped in a text
  - a backslash can begin no escape: neither an unicode one nor its own
  - every other byte stays as it is
  - NULL is NULL
*/
bool
d_tests_neo4j_quoting(void)
{
    static const struct
    {
        const char* from;
        const char* name;
        const char* text;
    } rows[] =
    {
        { "",         "``",                  "''"            },
        { "a b",      "`a b`",               "'a b'"         },
        { "it's",     "`it's`",              "'it\\'s'"      },
        { "`",        "````",                "'`'"           },
        { "\\",       "`\\u005C`",           "'\\\\'"        },
        { "\\u0060",  "`\\u005Cu0060`",      "'\\\\u0060'"   },
        { "\\'",      "`\\u005C'`",          "'\\\\\\''"     },
        { "\n\"\xC3\xA9", "`\n\"\xC3\xA9`",  "'\n\"\xC3\xA9'" }
    };

    for (size_t i = 0u; i < (sizeof(rows) / sizeof(rows[0])); ++i)
    {
        char* const name = d_neo4j_quote_identifier(rows[i].from);
        char* const text = d_neo4j_quote_literal(rows[i].from);

        D_TEST_EXPECT_TEXT(d_test_text_cstr(name),
                           d_test_text_cstr(rows[i].name));
        D_TEST_EXPECT_TEXT(d_test_text_cstr(text),
                           d_test_text_cstr(rows[i].text));
        d_db_free(name);
        d_db_free(text);
    }

    D_TEST_EXPECT(d_neo4j_quote_identifier(NULL) == NULL);
    D_TEST_EXPECT(d_neo4j_quote_literal(NULL) == NULL);

    return true;
}
