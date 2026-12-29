/*******************************************************************************
* djinterp [parse]                                     clang_tests_front_end.cpp
*
*   The front_end block: clang_read (parsers/cpp/clang_util.hpp) under a front
* end that is none of the framework's, and into a context whose string table is
* none of its either. Where the build has no libclang there is no clang_read,
* and each test is skipped.
*
*
* requires:  C++17 <--> C++26
* path:      /tests/djinterp/modules/parse/cpp/clang/clang_tests_front_end.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.28
*                                                            revised: 2026.12.28
*******************************************************************************/

// djinterp
#include "./clang_tests.hpp"  // the front ends, cl_read

#if ( D_ENV_LANG_IS_CPP17_OR_HIGHER &&                                        \
      D_CFG_IS_ON(D_CFG_PARSE_LIBCLANG) )

// std
#include <cstddef>    // std::size_t
#include <stdexcept>  // std::runtime_error
#include <string>     // std::string
#include <vector>     // std::vector
// djinterp
#include "../../../../../../inc/djinterp/modules/parse/cpp/parsers/cpp/clang_util.hpp"  // clang_read, cx_*
#include "../../../../../../inc/djinterp/modules/parse/cpp/symbol_sink.hpp"  // DSymbolSink


NS_DJINTERP
NS_TESTING

// DClTable
//   class: a string table of the suite's own, which numbers its texts down from
// the largest id.
class DClTable
{
public:
    DClTable()
        : m_texts()
    {
    }

    re_std::uint32_t intern(
        const std::string& _text
    )
    {
        m_texts.push_back(_text);

        return ~static_cast<re_std::uint32_t>(m_texts.size() - 1u);
    }

    const std::string& lookup(
        re_std::uint32_t _id
    ) const
    {
        return m_texts[~_id];
    }

private:
    std::vector<std::string> m_texts;
};

/*
tests_clang_front_end_table
  Verifies a front end over a context whose string table is not the default one.
  Tests the following:
  - every text goes to that table, and comes back from it,
  - a text that a symbol has none of is id 0, which the table never gave.
*/
bool
tests_clang_front_end_table()
{
    const std::string              text = "int x;\n";
    parse::DParseContext<DClTable> context;
    parse::DParseState<char>       state(text.data(),
                                         text.size());

    D_CL_NEEDS_LIBCLANG();
    D_TEST_REQUIRE(parse::DCppParser(context).parse(state).ok());
    D_TEST_REQUIRE(context.symbols().size() == 2u);

    const parse::DSymbolData& data = context.symbols()[1u].data();

    D_TEST_REQUIRE(context.strings().lookup(data.m_name_id) == "x");
    D_TEST_REQUIRE(context.strings().lookup(data.m_type_id) == "int");
    D_TEST_REQUIRE(context.strings().lookup(data.m_signature_id) == "int x");
    D_TEST_REQUIRE(data.m_comment_id == 0u);

    return true;
}

#if (D_INTERNAL_PARSE_LIBCLANG == 1)

// DClSeen
//   struct: what the suite's front end counts, and when it throws.
struct DClSeen
{
    int m_count;     // the symbols it has had a last look at
    int m_throw_at;  // the one it throws at, counted from 1; 0 for none
};

// cl_function_kind
//   function: a kind for functions, whatever they stand in, and for nothing
// else.
static
re_std::uint16_t
cl_function_kind(
    CXCursor _cursor
)
{
    const re_std::uint16_t kind = parse::cx_symbol_kind_cpp(_cursor);

    return (is_callable_kind(kind)) ? kind
                                    : symbol_kind::unknown;
}

// cl_last_look
//   function: counts a symbol, puts a mark on its name, and throws at the one
// it is told to.
static
void
cl_last_look(
    CXCursor                  _cursor,
    parse::DSymbolData&       _data,
    const parse::DSymbolSink& _sink,
    void*                     _user
)
{
    DClSeen* const seen = static_cast<DClSeen*>(_user);

    ++seen->m_count;

    // the one it is told to
    if (seen->m_count == seen->m_throw_at)
    {
        throw std::runtime_error("told to");
    }

    _data.m_name_id = _sink.intern("*" + parse::cx_cursor_spelling(_cursor));

    return;
}

/*
tests_clang_front_end_own
  Verifies a front end of one's own.
  Tests the following:
  - it records what it has a kind for, whatever that stands in, one list where
    it records nothing around them,
  - its last look is given its own data, and may change a symbol,
  - its level and its buffer's name serve where the options give none.
*/
bool
tests_clang_front_end_own()
{
    const std::string           text =
        "namespace n { void a(int); struct S { void b(); int no; }; }\n"
        "int none;\n"
        "extern \"C\" void c() { struct L { void d(); }; }\n"
        "static_assert(__cplusplus == 202002L, \"\");\n";
    DClSeen                     seen      = { 0, 0 };
    const parse::DClangFrontEnd front_end = { "c++",
                                              "c++20",
                                              "own.cpp",
                                              &cl_function_kind,
                                              &cl_last_look,
                                              &seen,
                                              false };
    DClReading                  reading;
    parse::DParseState<char>    state(text.data(),
                                      text.size());
    const parse::DParseResult<DNodeId> result =
        parse::clang_read(state,
                          reading.m_context,
                          parse::DClangOptions(),
                          front_end);

    D_TEST_REQUIRE(result.ok());
    D_TEST_REQUIRE(!reading.m_context.has_errors());

    reading.m_root = result.value();

    D_TEST_REQUIRE(cl_outline(reading) ==
                   "function *a\n"
                   "method *b\n"
                   "function *c\n"
                   "  method *d\n");
    D_TEST_REQUIRE(seen.m_count == 4);
    D_TEST_REQUIRE(reading.name(reading.m_root) == "own.cpp");

    return true;
}

/*
tests_clang_front_end_throws
  Verifies that what a front end throws comes out of the parse.
  Tests the following:
  - the exception itself, past the compiler's own frames,
  - the buffer is where it was, and the symbols recorded before are kept,
  - the next parse is none the worse.
*/
bool
tests_clang_front_end_throws()
{
    const std::string           text      = "void a(); void b(); void c();\n";
    DClSeen                     seen      = { 0, 2 };
    const parse::DClangFrontEnd front_end = { "c++",
                                              "c++17",
                                              "own.cpp",
                                              &cl_function_kind,
                                              &cl_last_look,
                                              &seen,
                                              false };
    DClReading                  reading;
    parse::DParseState<char>    state(text.data(),
                                      text.size());
    std::string                 caught;

    // at the second function
    try
    {
        parse::clang_read(state,
                          reading.m_context,
                          parse::DClangOptions(),
                          front_end);
    }
    catch (const std::runtime_error& error)
    {
        caught = error.what();
    }

    D_TEST_REQUIRE(caught == "told to");
    D_TEST_REQUIRE(state.m_offset == 0u);
    D_TEST_REQUIRE(reading.m_context.symbols().size() == 2u);
    D_TEST_REQUIRE(reading.name(1u) == "*a");
    D_TEST_REQUIRE(reading.m_context.stats().m_files_consumed == 0u);

    seen.m_throw_at = 0;

    D_TEST_REQUIRE(parse::clang_read(state,
                                     reading.m_context,
                                     parse::DClangOptions(),
                                     front_end).ok());
    D_TEST_REQUIRE(state.m_offset == text.size());
    D_TEST_REQUIRE(reading.m_context.symbols().size() == 6u);

    return true;
}

#else

/*
tests_clang_front_end_own
  There is no clang_read to make a front end with.
*/
bool
tests_clang_front_end_own()
{
    D_CL_NEEDS_LIBCLANG();
}

/*
tests_clang_front_end_throws
  There is no clang_read to make a front end with.
*/
bool
tests_clang_front_end_throws()
{
    D_CL_NEEDS_LIBCLANG();
}

#endif  // D_INTERNAL_PARSE_LIBCLANG

NS_END  // testing
NS_END  // djinterp


#endif  // the floor, and D_CFG_PARSE_LIBCLANG
