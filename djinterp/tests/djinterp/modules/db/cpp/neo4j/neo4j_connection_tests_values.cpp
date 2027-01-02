/*******************************************************************************
* djinterp [db]                                neo4j_connection_tests_values.cpp
*
* Core/db's values as Neo4j's, and Neo4j's as core/db's.
*
*
* requires:  C++17 <--> C++26
* path:      /tests/djinterp/modules/db/cpp/neo4j/neo4j_connection_tests_values.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.30
*******************************************************************************/
#include "./neo4j_connection_tests.hpp"  // corresponding header
// std
#include <chrono>  // std::chrono::system_clock
#include <string>  // std::string
#include <vector>  // std::vector
// djinterp
#include "../../../../../../inc/djinterp/modules/test/c/test_suite.h"  // D_TEST_EXPECT
#include "./neo4j_core_tests_support.hpp"  // DNeo4jScript
// re_std
#include "../../../../../../inc/re_std/cpp/cstdint/cstdint.hpp"  // re_std::uint8_t,
                                                                 // re_std::int32_t,
                                                                 // re_std::int64_t


NS_DJINTERP
NS_TESTING

using db::DValue;
namespace face  = db::face;
namespace neo4j = db::neo4j;


//==============================================================================
// VALUES
//==============================================================================

/*
tests_neo4j_connection_types
  each of Neo4j's types has the DFieldType it reads as
  Tests the following:
  - every type of enum dj_neo4j_type
*/
bool
tests_neo4j_connection_types()
{
    using field_type = db::DFieldType;

    const struct
    {
        enum dj_neo4j_type m_type;
        field_type         m_field;
    } rows[] =
    {
        { D_NEO4J_TYPE_NULL,            field_type::null },
        { D_NEO4J_TYPE_BOOLEAN,         field_type::boolean },
        { D_NEO4J_TYPE_INTEGER,         field_type::big_integer },
        { D_NEO4J_TYPE_FLOAT,           field_type::floating_point },
        { D_NEO4J_TYPE_BYTES,           field_type::binary },
        { D_NEO4J_TYPE_STRING,          field_type::string },
        { D_NEO4J_TYPE_LIST,            field_type::array },
        { D_NEO4J_TYPE_VECTOR,          field_type::array },
        { D_NEO4J_TYPE_MAP,             field_type::json },
        { D_NEO4J_TYPE_NODE,            field_type::json },
        { D_NEO4J_TYPE_RELATIONSHIP,    field_type::json },
        { D_NEO4J_TYPE_PATH,            field_type::json },
        { D_NEO4J_TYPE_DATE,            field_type::date },
        { D_NEO4J_TYPE_TIME,            field_type::time },
        { D_NEO4J_TYPE_LOCAL_TIME,      field_type::time },
        { D_NEO4J_TYPE_DATE_TIME,       field_type::timestamp },
        { D_NEO4J_TYPE_LOCAL_DATE_TIME, field_type::datetime },
        { D_NEO4J_TYPE_UUID,            field_type::uuid },
        { D_NEO4J_TYPE_DURATION,        field_type::custom },
        { D_NEO4J_TYPE_POINT,           field_type::custom },
        { D_NEO4J_TYPE_UNSUPPORTED,     field_type::custom }
    };

    for (const auto& row : rows)
    {
        D_TEST_EXPECT(neo4j::neo4j_type_to_field_type(row.m_type) ==
                      row.m_field);
    }

    return true;
}

/*
tests_neo4j_connection_values_given
  each type of a DValue as a parameter
  Tests the following:
  - nothing, a boolean, both integers, a double, a text with a NUL in it
  - bytes, some and none
  - a point in time, with a part of a second, after 1970 and before it, where
    the seconds are rounded down and the nanoseconds go forward from there
*/
bool
tests_neo4j_connection_values_given()
{
    using clock_type = std::chrono::system_clock;

    const DValue text(std::string("a\0b",
                                  3u));
    const DValue bytes(std::vector<re_std::uint8_t>{ 1u, 0u, 255u });
    const DValue none{ std::vector<re_std::uint8_t>() };
    const DValue after(clock_type::time_point(std::chrono::milliseconds(1500)));
    const DValue before(
                     clock_type::time_point(std::chrono::milliseconds(-1500)));

    D_TEST_EXPECT(neo4j::value_arg(DValue()).type == D_NEO4J_TYPE_NULL);

    const struct ::dj_neo4j_value yes = neo4j::value_arg(DValue(true));

    D_TEST_EXPECT( (yes.type == D_NEO4J_TYPE_BOOLEAN) &&
                   (yes.as.boolean) );

    const struct ::dj_neo4j_value small =
        neo4j::value_arg(DValue(static_cast<re_std::int32_t>(-7)));
    const struct ::dj_neo4j_value large =
        neo4j::value_arg(DValue(static_cast<re_std::int64_t>(1) << 40));

    D_TEST_EXPECT( (small.type == D_NEO4J_TYPE_INTEGER) &&
                   (small.as.integer == -7) );
    D_TEST_EXPECT( (large.type == D_NEO4J_TYPE_INTEGER) &&
                   (large.as.integer == (static_cast<re_std::int64_t>(1) <<
                                         40)) );

    const struct ::dj_neo4j_value half = neo4j::value_arg(DValue(0.5));
    const struct ::dj_neo4j_value said = neo4j::value_arg(text);

    D_TEST_EXPECT( (half.type == D_NEO4J_TYPE_FLOAT) &&
                   (half.as.real == 0.5) );
    D_TEST_EXPECT( (said.type == D_NEO4J_TYPE_STRING) &&
                   (said.size == 3u) );

    const struct ::dj_neo4j_value some  = neo4j::value_arg(bytes);
    const struct ::dj_neo4j_value empty = neo4j::value_arg(none);

    D_TEST_EXPECT( (some.type == D_NEO4J_TYPE_BYTES) &&
                   (some.size == 3u) );
    D_TEST_EXPECT( (empty.type == D_NEO4J_TYPE_BYTES) &&
                   (empty.size == 0u) );

    const struct ::dj_neo4j_value late  = neo4j::value_arg(after);
    const struct ::dj_neo4j_value early = neo4j::value_arg(before);

    D_TEST_EXPECT( (late.type == D_NEO4J_TYPE_DATE_TIME)  &&
                   (late.as.date_time.seconds == 1)       &&
                   (late.as.date_time.nanoseconds == 500000000) );
    D_TEST_EXPECT( (early.type == D_NEO4J_TYPE_DATE_TIME)  &&
                   (early.as.date_time.seconds == -2)      &&
                   (early.as.date_time.nanoseconds == 500000000) );
    D_TEST_EXPECT( (early.as.date_time.offset == 0) &&
                   (!early.as.date_time.zone) );

    return true;
}

/*
tests_neo4j_connection_values_read
  each of Neo4j's types as a DValue
  Tests the following:
  - nothing, a null, a boolean, an integer, a float, a text with a NUL in it,
    bytes, some and none
  - a ZONED DATETIME as a point in time, whatever its zone, and as text where it
    is past what the clock reaches, on either side
  - a date, a list and a map as text
*/
bool
tests_neo4j_connection_values_read()
{
    using clock_type = std::chrono::system_clock;

    const struct ::dj_neo4j_value items[] = { d_neo4j_value_integer(1),
                                              d_neo4j_value_string("two") };
    const struct ::dj_neo4j_entry entries[] =
        { { "a", d_neo4j_value_boolean(true) } };
    const DValue text(std::string("a\0b",
                                  3u));

    D_TEST_EXPECT(is_none(neo4j::value_of(face::DNeo4jValueView())));
    D_TEST_EXPECT(is_none(neo4j::value_of(d_neo4j_value_null())));
    D_TEST_EXPECT(is_held(neo4j::value_of(d_neo4j_value_boolean(true)),
                          true));
    D_TEST_EXPECT(is_held(neo4j::value_of(d_neo4j_value_integer(-5)),
                          static_cast<re_std::int64_t>(-5)));
    D_TEST_EXPECT(is_held(neo4j::value_of(d_neo4j_value_float(2.5)),
                          2.5));
    D_TEST_EXPECT(neo4j::value_of(neo4j::value_arg(text)) == text);
    D_TEST_EXPECT(is_held(neo4j::value_of(d_neo4j_value_bytes("\1\2",
                                                              2u)),
                          std::vector<re_std::uint8_t>{ 1u, 2u }));
    D_TEST_EXPECT(is_held(neo4j::value_of(d_neo4j_value_bytes(nullptr,
                                                              0u)),
                          std::vector<re_std::uint8_t>()));

    // a second and a half past 1970, as Paris has it
    D_TEST_EXPECT(
        is_held(neo4j::value_of(d_neo4j_value_date_time(1,
                                                        500000000,
                                                        3600,
                                                        "Europe/Paris")),
                clock_type::time_point(std::chrono::milliseconds(1500))));
    D_TEST_EXPECT(
        is_held(neo4j::value_of(d_neo4j_value_date_time(-2,
                                                        500000000,
                                                        0,
                                                        nullptr)),
                clock_type::time_point(std::chrono::milliseconds(-1500))));

    // the year 9999, and one long before
    D_TEST_EXPECT(is_held(neo4j::value_of(d_neo4j_value_date_time(253402300799,
                                                                  0,
                                                                  0,
                                                                  nullptr)),
                          std::string("9999-12-31T23:59:59Z")));
    D_TEST_EXPECT(is_held(neo4j::value_of(d_neo4j_value_date_time(-62135596800,
                                                                  0,
                                                                  0,
                                                                  nullptr)),
                          std::string("0001-01-01T00:00:00Z")));

    D_TEST_EXPECT(is_held(neo4j::value_of(d_neo4j_value_date(-56270)),
                          std::string("1815-12-10")));
    D_TEST_EXPECT(is_held(neo4j::value_of(d_neo4j_value_list(items,
                                                             2u)),
                          std::string("[1,\"two\"]")));
    D_TEST_EXPECT(is_held(neo4j::value_of(d_neo4j_value_map(entries,
                                                            1u)),
                          std::string("{\"a\":true}")));

    return true;
}

/*
tests_neo4j_connection_values_kept
  what a DValue holds is what comes back
  Tests the following:
  - a value of each type given and read, an int32 as the int64 it is to Neo4j
*/
bool
tests_neo4j_connection_values_kept()
{
    const DValue values[] = { DValue(),
                              DValue(false),
                              DValue(static_cast<re_std::int64_t>(-1)),
                              DValue(1.25),
                              DValue(std::string("text")),
                              DValue(std::string()),
                              DValue(std::vector<re_std::uint8_t>{ 7u }),
                              DValue(std::chrono::system_clock::time_point(
                                  std::chrono::microseconds(-1234567))) };

    for (const DValue& value : values)
    {
        D_TEST_EXPECT(neo4j::value_of(neo4j::value_arg(value)) == value);
    }

    D_TEST_EXPECT(is_held(neo4j::value_of(
        neo4j::value_arg(DValue(static_cast<re_std::int32_t>(3)))),
                          static_cast<re_std::int64_t>(3)));

    return true;
}

NS_END  // testing
NS_END  // djinterp
