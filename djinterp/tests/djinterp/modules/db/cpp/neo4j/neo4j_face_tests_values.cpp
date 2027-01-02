/*******************************************************************************
* djinterp [db]                                      neo4j_face_tests_values.cpp
*
* The face's values: what C++ types a parameter takes and what each becomes, and
* how a value is read, written as text and kept.
*
*
* requires:  C++98 <--> C++26
* path:      /tests/djinterp/modules/db/cpp/neo4j/neo4j_face_tests_values.cpp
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
#include "../../../../../../inc/re_std/cpp/cstdint/cstdint.hpp"  // re_std::int64_t,
                                                                 // INT64_C,
                                                                 // re_std::int8_t,
                                                                 // re_std::int16_t,
                                                                 // re_std::int32_t


namespace face = djinterp::db::face;


//==============================================================================
// VALUES GIVEN
//==============================================================================

/*
d_tests_neo4j_value_given
  each C++ type is one of Neo4j's
  Tests the following:
  - a bool, every integer type, both floating types and both kinds of text
  - a text whole, its NUL and all, from a std::string
  - null, by default and from a NULL text; the layer's own, as it is
*/
bool
d_tests_neo4j_value_given(void)
{
    char                       spelled[] = "Ada";
    const std::string          whole("a\0b",
                                     3u);
    const face::DNeo4jValueArg none;
    const face::DNeo4jValueArg no_text(static_cast<const char*>(0));
    const face::DNeo4jValueArg yes(true);
    const face::DNeo4jValueArg integers[] =
    {
        face::DNeo4jValueArg(static_cast<signed char>(-1)),
        face::DNeo4jValueArg(static_cast<short>(-1)),
        face::DNeo4jValueArg(-1),
        face::DNeo4jValueArg(-1l),
        face::DNeo4jValueArg(static_cast<re_std::int64_t>(-1))
    };
    const face::DNeo4jValueArg counts[] =
    {
        face::DNeo4jValueArg(static_cast<unsigned char>(255u)),
        face::DNeo4jValueArg(static_cast<unsigned short>(65535u)),
        face::DNeo4jValueArg(4294967295u)
    };

    D_TEST_EXPECT(none.type == D_NEO4J_TYPE_NULL);
    D_TEST_EXPECT(no_text.type == D_NEO4J_TYPE_NULL);
    D_TEST_EXPECT( (yes.type == D_NEO4J_TYPE_BOOLEAN) &&
                   (yes.as.boolean) );

    for (std::size_t i = 0u; i < (sizeof(integers) / sizeof(integers[0])); ++i)
    {
        D_TEST_EXPECT( (integers[i].type == D_NEO4J_TYPE_INTEGER) &&
                       (integers[i].as.integer == -1) );
    }

    D_TEST_EXPECT(counts[0].as.integer == 255);
    D_TEST_EXPECT(counts[1].as.integer == 65535);
    D_TEST_EXPECT( (counts[2].type == D_NEO4J_TYPE_INTEGER) &&
                   (counts[2].as.integer == INT64_C(4294967295)) );

    const face::DNeo4jValueArg half(0.5f);
    const face::DNeo4jValueArg quarter(0.25);

    D_TEST_EXPECT( (half.type == D_NEO4J_TYPE_FLOAT) &&
                   (half.as.real == 0.5) );
    D_TEST_EXPECT( (quarter.type == D_NEO4J_TYPE_FLOAT) &&
                   (quarter.as.real == 0.25) );

    const face::DNeo4jValueArg literal("Ada");
    const face::DNeo4jValueArg buffer(spelled);
    const face::DNeo4jValueArg text(whole);

    D_TEST_EXPECT( (literal.type == D_NEO4J_TYPE_STRING) &&
                   (literal.size == 3u) );
    D_TEST_EXPECT( (buffer.size == 3u) &&
                   (buffer.as.text == spelled) );
    D_TEST_EXPECT( (text.type == D_NEO4J_TYPE_STRING)  &&
                   (text.size == 3u)                   &&
                   (text.as.text == whole.data()) );

    const face::DNeo4jValueArg date(d_neo4j_value_date(-56270));

    D_TEST_EXPECT( (date.type == D_NEO4J_TYPE_DATE) &&
                   (date.as.days == -56270) );

    return true;
}

/*
d_tests_neo4j_value_collections
  lists, maps and vectors
  Tests the following:
  - a list of several types from an array; a map from parameters
  - a vector's number type read from the numbers', for each it can be
*/
bool
d_tests_neo4j_value_collections(void)
{
    const face::DNeo4jValueArg  items[]   =
    {
        face::DNeo4jValueArg(1),
        face::DNeo4jValueArg("two"),
        face::DNeo4jValueArg()
    };
    const face::DNeo4jParameter entries[] =
    {
        face::DNeo4jParameter("city",
                              "Rome"),
        face::DNeo4jParameter("list",
                              face::DNeo4jValueArg::list_of(items))
    };
    const re_std::int8_t        bytes[]   = { 1, 2 };
    const re_std::int16_t       shorts[]  = { 1, 2, 3 };
    const re_std::int32_t       ints[]    = { 1 };
    const re_std::int64_t       longs[]   = { 1, 2 };
    const float                 floats[]  = { 0.5f, 1.5f };
    const double                doubles[] = { 0.5 };
    const face::DNeo4jValueArg  map(face::DNeo4jValueArg::map_of(entries));

    D_TEST_REQUIRE( (map.type == D_NEO4J_TYPE_MAP) &&
                    (map.size == 2u) );
    D_TEST_EXPECT(std::strcmp(map.as.entries[0].key,
                              "city") == 0);
    D_TEST_EXPECT( (map.as.entries[1].value.type == D_NEO4J_TYPE_LIST) &&
                   (map.as.entries[1].value.size == 3u) );
    D_TEST_EXPECT(map.as.entries[1].value.as.items[1].size == 3u);

    const face::DNeo4jValueArg vectors[] =
    {
        face::DNeo4jValueArg::vector_of(bytes),
        face::DNeo4jValueArg::vector_of(shorts),
        face::DNeo4jValueArg::vector_of(ints),
        face::DNeo4jValueArg::vector_of(longs),
        face::DNeo4jValueArg::vector_of(doubles)
    };

    D_TEST_EXPECT(vectors[0].as.vector.type == D_NEO4J_VECTOR_INT8);
    D_TEST_EXPECT(vectors[1].as.vector.type == D_NEO4J_VECTOR_INT16);
    D_TEST_EXPECT(vectors[2].as.vector.type == D_NEO4J_VECTOR_INT32);
    D_TEST_EXPECT(vectors[3].as.vector.type == D_NEO4J_VECTOR_INT64);
    D_TEST_EXPECT(vectors[4].as.vector.type == D_NEO4J_VECTOR_FLOAT64);
    D_TEST_EXPECT( (vectors[1].size == 3u) &&
                   (vectors[1].as.vector.data == shorts) );

    const face::DNeo4jValueArg vector(
                                   face::DNeo4jValueArg::vector_of(&floats[0],
                                                                   2u));

    D_TEST_EXPECT( (vector.type == D_NEO4J_TYPE_VECTOR)               &&
                   (vector.size == 2u)                                &&
                   (vector.as.vector.type == D_NEO4J_VECTOR_FLOAT32)  &&
                   (vector.as.vector.data == floats) );

    return true;
}

/*
d_tests_neo4j_parameters_given
  a statement's parameters, however they come
  Tests the following:
  - none, an address and a count, an array of either type, a std::vector
  - each sent as the layer sends its own
*/
bool
d_tests_neo4j_parameters_given(void)
{
    static const char* const           sent =
        "RUN 'RETURN $a, $b' {a: 1, b: 'x'} {}\nPULL {n: 1000}\n";
    static const char* const           says =
        "SUCCESS {fields: ['a', 'b']}\nSUCCESS {}";
    const struct dj_neo4j_entry        entries[] =
    {
        { "a", d_neo4j_value_integer(1) },
        { "b", d_neo4j_value_string("x") }
    };
    const face::DNeo4jParameter        typed[]   =
    {
        face::DNeo4jParameter("a",
                              1),
        face::DNeo4jParameter(std::string("b"),
                              std::string("x"))
    };
    std::vector<face::DNeo4jParameter> grown;
    struct dj_tests_neo4j_server       server;  // filled before it is read
    face::DNeo4j                       db(d_tests_neo4j_open(&server,
                                                             508u,
                                                             NULL,
                                                             0u));

    D_TEST_REQUIRE(db.is_open());
    D_TEST_EXPECT(face::DNeo4jParametersArg().count() == 0u);
    D_TEST_EXPECT(face::DNeo4jParametersArg(grown).entries() == 0);

    // names that outlive the call, unlike the one above
    grown.push_back(face::DNeo4jParameter("a",
                                          1));
    grown.push_back(face::DNeo4jParameter("b",
                                          "x"));

    const face::DNeo4jParameter        named[]   =
    {
        face::DNeo4jParameter("a",
                              1),
        face::DNeo4jParameter("b",
                              "x")
    };

    D_TEST_EXPECT(face::DNeo4jParametersArg(typed).count() == 2u);

    for (int way = 0; way < 4; ++way)
    {
        const char* const cypher = "RETURN $a, $b";

        d_tests_neo4j_say(&server,
                          says);

        const int result = (way == 0) ? db.exec_params(cypher,
                                                       entries,
                                                       2u)
                         : (way == 1) ? db.exec_params(cypher,
                                                       entries)
                         : (way == 2) ? db.exec_params(cypher,
                                                       named)
                                      : db.exec_params(cypher,
                                                       grown);

        D_TEST_EXPECT(result == 0);
        D_TEST_EXPECT(d_tests_neo4j_face_sent(server) == sent);
    }

    return d_tests_neo4j_done(db.release(),
                              &server);
}


//==============================================================================
// VALUES READ
//==============================================================================

/*
d_tests_neo4j_value_view
  a value read
  Tests the following:
  - by name in a map and a node, by place in a list, and one inside another
  - a view of nothing for what is not there, and what it answers
  - conversions, and what they refuse
  - equality, and a value given back
*/
bool
d_tests_neo4j_value_view(void)
{
    const face::DNeo4jValueArg   items[]   =
    {
        face::DNeo4jValueArg(7),
        face::DNeo4jValueArg("seven")
    };
    const face::DNeo4jParameter  entries[] =
    {
        face::DNeo4jParameter("list",
                              face::DNeo4jValueArg::list_of(items)),
        face::DNeo4jParameter("yes",
                              true),
        face::DNeo4jParameter("half",
                              0.5)
    };
    const face::DNeo4jValueArg   map(face::DNeo4jValueArg::map_of(entries));
    const face::DNeo4jValueView  view(map);
    const face::DNeo4jValueView  nothing;
    bool                         yes    = false;
    double                       half   = 0.0;
    re_std::int64_t              number = 0;
    std::string                  text("kept?");
    const char*                  spelled = 0;

    D_TEST_EXPECT( (view.type() == D_NEO4J_TYPE_MAP)  &&
                   (view.size() == 3u)                &&
                   (view.core() == &map)              &&
                   (!view.is_null()) );
    D_TEST_EXPECT( (view.find("yes").to_bool(yes) == 0) &&
                   (yes) );
    D_TEST_EXPECT( (view.find("half").to_double(half) == 0) &&
                   (half == 0.5) );
    D_TEST_EXPECT( (view.find("list")[0u].to_int64(number) == 0) &&
                   (number == 7) );
    D_TEST_EXPECT( (view.find("list")[1u].to_text(text) == 0) &&
                   (text == "seven") );
    D_TEST_EXPECT( (view.find("list")[1u].to_text(spelled) == 0) &&
                   (std::strcmp(spelled,
                                "seven") == 0) );
    D_TEST_EXPECT(view.find("half").to_int64(number) == D_DB_MISMATCH);
    D_TEST_EXPECT( (view.find("yes").to_text(text) == D_DB_MISMATCH) &&
                   (text == "seven") );

    // nothing
    D_TEST_EXPECT(view.find("none").core() == 0);
    D_TEST_EXPECT(view.find("list")[2u].core() == 0);
    D_TEST_EXPECT(view[0u].core() == 0);
    D_TEST_EXPECT(view.find("none").find("more")[3u].to_int64(number) ==
                  D_DB_INVALID_ARGUMENT);
    D_TEST_EXPECT( (nothing.is_null())     &&
                   (nothing.size() == 0u)  &&
                   (nothing.type() == D_NEO4J_TYPE_NULL) );

    // equality, and back
    D_TEST_EXPECT(view.find("list")[0u].equal(face::DNeo4jValueArg(7)));
    D_TEST_EXPECT(!view.find("list")[0u].equal(face::DNeo4jValueArg(7.0)));
    D_TEST_EXPECT(!view.equal(nothing));

    const face::DNeo4jValueArg again(view.find("list"));
    const face::DNeo4jValueArg null(nothing);

    D_TEST_EXPECT( (again.type == D_NEO4J_TYPE_LIST) &&
                   (again.size == 2u) );
    D_TEST_EXPECT(null.type == D_NEO4J_TYPE_NULL);

    // a text of no bytes, which may have no address
    const struct dj_neo4j_value empty = d_neo4j_value_string_of(NULL,
                                                                0u);

    text = "kept?";
    D_TEST_EXPECT( (face::DNeo4jValueView(empty).to_text(text) == 0) &&
                   (text.empty()) );

    return true;
}

/*
d_tests_neo4j_value_text
  a value as text
  Tests the following:
  - JSON and a column's text, each into a face::DText and a std::string
  - a failure, which leaves neither the text that was there
*/
bool
d_tests_neo4j_value_text(void)
{
    const face::DNeo4jValueArg  items[] =
    {
        face::DNeo4jValueArg(1),
        face::DNeo4jValueArg("two")
    };
    const face::DNeo4jValueArg  list(face::DNeo4jValueArg::list_of(items));
    const face::DNeo4jValueView view(list);
    face::DText                 text;
    std::string                 copied;

    D_TEST_EXPECT( (view.to_json(text) == 0) &&
                   (std::strcmp(text.c_str(),
                                "[1,\"two\"]") == 0) );
    D_TEST_EXPECT( (view.to_json(copied) == 0) &&
                   (copied == "[1,\"two\"]") );
    D_TEST_EXPECT( (view[1u].format(text) == 0) &&
                   (std::strcmp(text.c_str(),
                                "two") == 0) );
    D_TEST_EXPECT( (view[1u].format(copied) == 0) &&
                   (copied == "two") );
    D_TEST_EXPECT( (view[2u].format(copied) == D_DB_INVALID_ARGUMENT) &&
                   (copied.empty()) );
    D_TEST_EXPECT( (view[2u].to_json(text) == D_DB_INVALID_ARGUMENT) &&
                   (text.is_null()) );

    return true;
}

/*
d_tests_neo4j_value_owned
  a value kept
  Tests the following:
  - a copy outlives what it was made from, and is copied from itself
  - a failed copy leaves the one held; given up, taken, traded
*/
bool
d_tests_neo4j_value_owned(void)
{
    face::DNeo4jValue kept;
    face::DNeo4jValue other;
    std::string       text;

    D_TEST_EXPECT( (!kept.is_held())   &&
                   (kept.core() == 0)  &&
                   (kept.view().is_null()) );

    {
        std::string                 gone("Ada");
        const face::DNeo4jParameter entries[] =
        {
            face::DNeo4jParameter("name",
                                  gone)
        };

        D_TEST_EXPECT(kept.copy(face::DNeo4jValueArg::map_of(entries)) == 0);
        gone = "xxx";
    }

    D_TEST_EXPECT( (kept.view().find("name").to_text(text) == 0) &&
                   (text == "Ada") );
    D_TEST_EXPECT(kept.copy(kept.view().find("none")) == D_DB_INVALID_ARGUMENT);
    D_TEST_EXPECT(kept.is_held());
    D_TEST_EXPECT(kept.copy(kept.view().find("name")) == 0);
    D_TEST_EXPECT( (kept.view().to_text(text) == 0) &&
                   (text == "Ada") );
    swap(kept,
         other);
    D_TEST_EXPECT( (!kept.is_held()) &&
                   (other.is_held()) );

    struct dj_neo4j_value* const raw = other.release();

    D_TEST_EXPECT( (raw != 0) &&
                   (!other.is_held()) );

    face::DNeo4jValue taken(raw);

    taken.reset(raw);
    D_TEST_EXPECT(taken.core() == raw);
    D_TEST_EXPECT(face::DNeo4jValueArg(taken).size == 3u);
    D_TEST_EXPECT(d_neo4j_value_copy(taken.core(),
                                     other.out()) == 0);
    D_TEST_EXPECT(other.view().equal(taken.view()));
    taken.reset();
    D_TEST_EXPECT(!taken.is_held());

    return true;
}
