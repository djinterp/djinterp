/*******************************************************************************
* djinterp [parse]                                       clang_tests_options.cpp
*
*   The options block: what a front end is asked for, the statuses it fails
* with, and what each front end is to the parser kit. These run whether or not
* the build has libclang.
*
*
* requires:  C++17 <--> C++26
* path:      /tests/djinterp/modules/parse/cpp/clang/clang_tests_options.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.28
*                                                            revised: 2026.12.28
*******************************************************************************/

// djinterp
#include "./clang_tests.hpp"  // the front ends, cl_read

#if ( D_ENV_LANG_IS_CPP17_OR_HIGHER &&                                        \
      D_CFG_IS_ON(D_CFG_PARSE_LIBCLANG) )

// std
#include <cstddef>      // std::size_t
#include <string>       // std::string
#include <type_traits>  // std::is_same


NS_DJINTERP
NS_TESTING

/*
tests_clang_options_made
  Verifies the options as they are made.
  Tests the following:
  - the buffer's name, its level, its arguments and its files are left to the
    front end,
  - errors are recorded, and a fatal one refuses the parse,
  - everything is recorded but system headers' symbols, with documentation
    comments alone, and no body is skipped.
*/
bool
tests_clang_options_made()
{
    const parse::DClangOptions options;

    D_TEST_REQUIRE( (options.m_filename.empty())   &&
                    (options.m_standard.empty())   &&
                    (options.m_arguments.empty())  &&
                    (options.m_files.empty()) );
    D_TEST_REQUIRE(options.m_span == parse::DClangSpan::whole);
    D_TEST_REQUIRE(options.m_report == parse::DClangSeverity::error);
    D_TEST_REQUIRE(options.m_refuse == parse::DClangSeverity::fatal);
    D_TEST_REQUIRE( (options.m_included_headers)  &&
                    (options.m_macros)            &&
                    (options.m_includes)          &&
                    (options.m_bodies)            &&
                    (options.m_signatures)        &&
                    (options.m_initializers) );
    D_TEST_REQUIRE( (!options.m_system_headers)  &&
                    (!options.m_skip_bodies)     &&
                    (!options.m_all_comments) );

    return true;
}

/*
tests_clang_options_statuses
  Verifies the statuses.
  Tests the following:
  - each is above parse.hpp's own, and no two are one,
  - a diagnostic's four stand in the order of its severity,
  - the error of a build without libclang has its status, the place it is
    given, and a message.
*/
bool
tests_clang_options_statuses()
{
    const parse::DParseStatus statuses[] =
    {
        parse::clang_status::note,
        parse::clang_status::warning,
        parse::clang_status::error,
        parse::clang_status::fatal,
        parse::clang_status::unread,
        parse::clang_status::unavailable
    };
    parse::DParseStatus       last = parse::DParseStatusUserBase;

    // each past the one before, so that no two are one
    for (const parse::DParseStatus status : statuses)
    {
        D_TEST_REQUIRE(status > last);

        last = status;
    }

    const parse::DParseError error = parse::clang_unavailable(5u);

    D_TEST_REQUIRE(error.status() == parse::clang_status::unavailable);
    D_TEST_REQUIRE(error.offset() == 5u);
    D_TEST_REQUIRE(!error.message().empty());

    return true;
}

/*
tests_clang_options_parsers
  Verifies what each front end is.
  Tests the following:
  - a parser of characters, by the parser kit's traits, whose result is a node,
  - it keeps the options it was made with, whatever becomes of the ones it was
    given,
  - it is called as a function as well as by its name, with one result.
*/
bool
tests_clang_options_parsers()
{
    D_STATIC_ASSERT( ( (parse::is_text_parser<parse::DCParser>::value)    &&
                       (parse::is_text_parser<parse::DCppParser>::value)  &&
                       (parse::is_text_parser<parse::DCppDefParser>::value) ),
                     "each is a parser of characters");
    D_STATIC_ASSERT( ( (std::is_same<parse::DCParser::result_type,
                                     DNodeId>::value)  &&
                       (std::is_same<parse::DCppParser::result_type,
                                     DNodeId>::value)  &&
                       (std::is_same<parse::DCppDefParser::result_type,
                                     DNodeId>::value) ),
                     "whose result is a node");

    parse::DParseContext<> context;
    parse::DClangOptions   options;

    options.m_filename = "given.cpp";

    const parse::DCppParser parser(context,
                                   options);

    options.m_filename = "changed.cpp";

    D_TEST_REQUIRE(parser.options().m_filename == "given.cpp");

    const std::string        text = "int x;\n";
    parse::DParseState<char> named(text.data(),
                                   text.size());
    parse::DParseState<char> called(text.data(),
                                    text.size());

    D_TEST_REQUIRE(parser.parse(named).ok() == parser(called).ok());
    D_TEST_REQUIRE(named.m_offset == called.m_offset);

    return true;
}

/*
tests_clang_options_unavailable
  Verifies that a build without libclang refuses every parse, and that one with
  it refuses none for that.
  Tests the following:
  - each of the three front ends fails with the status, where the buffer
    stands, and leaves it there,
  - nothing is recorded.
*/
bool
tests_clang_options_unavailable()
{
    const bool  available = (D_INTERNAL_PARSE_LIBCLANG == 1);
    DClReading  readings[3];
    const bool  read[3]   =
    {
        cl_read<parse::DCParser>(readings[0], "  int x;\n",
                                 parse::DClangOptions(), 2u),
        cl_read<parse::DCppParser>(readings[1], "  int x;\n",
                                   parse::DClangOptions(), 2u),
        cl_read<parse::DCppDefParser>(readings[2], "  int x;\n",
                                      parse::DClangOptions(), 2u)
    };

    // the C front end, the C++ one and the definitions'
    for (std::size_t at = 0u; at < 3u; ++at)
    {
        D_TEST_REQUIRE(read[at] == available);

        // one that could not
        if (!available)
        {
            D_TEST_REQUIRE(readings[at].m_error.status() ==
                           parse::clang_status::unavailable);
            D_TEST_REQUIRE(readings[at].m_error.offset() == 2u);
            D_TEST_REQUIRE(readings[at].m_end == 2u);
            D_TEST_REQUIRE(readings[at].m_context.symbols().empty());
        }
    }

    return true;
}

NS_END  // testing
NS_END  // djinterp


#endif  // the floor, and D_CFG_PARSE_LIBCLANG
