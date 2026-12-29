/*******************************************************************************
* djinterp [parse]                                     symbols_tests_context.cpp
*
*   The context block: the parse context a session's front ends share, and the
* string table it has unless it is given another.
*
*
* requires:  C++17 <--> C++26
* path:      /tests/djinterp/modules/parse/cpp/symbols/symbols_tests_context.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.28
*                                                            revised: 2026.12.28
*******************************************************************************/

// djinterp
#include "./symbols_tests.hpp"  // the headers under test, D_TEST_REQUIRE

#if D_ENV_LANG_IS_CPP17_OR_HIGHER


NS_DJINTERP
NS_TESTING

/*
tests_symbols_context_strings
  Verifies the default string table, by itself and through a context.
  Tests the following:
  - id 0 is the empty text's from the start,
  - a text interned twice has one id, and two texts have two,
  - each id gives its text back,
  - a context's intern is its table's.
*/
bool
tests_symbols_context_strings()
{
    parse::DIdentityStringTable table;

    D_TEST_REQUIRE(table.size() == 1u);
    D_TEST_REQUIRE(table.lookup(0u).empty());
    D_TEST_REQUIRE(table.intern("") == 0u);

    const re_std::uint32_t first  = table.intern("first");
    const re_std::uint32_t second = table.intern("second");

    D_TEST_REQUIRE( (first != 0u)   &&
                    (second != 0u)  &&
                    (first != second) );
    D_TEST_REQUIRE(table.intern("first") == first);
    D_TEST_REQUIRE(table.lookup(first) == "first");
    D_TEST_REQUIRE(table.lookup(second) == "second");
    D_TEST_REQUIRE(table.size() == 3u);

    parse::DParseContext<> context;
    const re_std::uint32_t id = context.intern("name");

    D_TEST_REQUIRE(context.strings().lookup(id) == "name");
    D_TEST_REQUIRE(context.strings().intern("name") == id);

    return true;
}

/*
tests_symbols_context_diagnostics
  Verifies the diagnostics a context keeps.
  Tests the following:
  - a new context has none,
  - one recorded whole and one recorded in parts are both kept, in order,
  - each is counted,
  - clearing them leaves the count, which is the session's.
*/
bool
tests_symbols_context_diagnostics()
{
    parse::DParseContext<> context;

    D_TEST_REQUIRE(!context.has_errors());

    context.record_error(parse::DParseError(parse::DParseStatusMalformed,
                                            7u,
                                            "whole"));
    context.record_error(parse::DParseStatusOverflow,
                         9u,
                         "in parts");

    D_TEST_REQUIRE(context.has_errors());
    D_TEST_REQUIRE(context.diagnostics().size() == 2u);
    D_TEST_REQUIRE(context.diagnostics()[0].message() == "whole");
    D_TEST_REQUIRE(context.diagnostics()[0].offset() == 7u);
    D_TEST_REQUIRE(context.diagnostics()[1].message() == "in parts");
    D_TEST_REQUIRE(context.diagnostics()[1].status() ==
                   parse::DParseStatusOverflow);
    D_TEST_REQUIRE(context.stats().m_diagnostics_raised == 2u);

    context.clear_diagnostics();

    D_TEST_REQUIRE(!context.has_errors());
    D_TEST_REQUIRE(context.stats().m_diagnostics_raised == 2u);

    return true;
}

/*
tests_symbols_context_reset
  Verifies that reset leaves nothing of a session.
  Tests the following:
  - the tree, the diagnostics and the counts are empty,
  - the table is back to the empty text alone, and gives ids from the start.
*/
bool
tests_symbols_context_reset()
{
    parse::DParseContext<>   context;
    const parse::DSymbolSink sink(context);
    const re_std::uint32_t   id = sink.intern("name");

    sink.emit(1u,
              parse::DSymbolData(),
              null_node);
    sink.record_error(parse::DParseError());

    context.reset();

    D_TEST_REQUIRE(context.symbols().empty());
    D_TEST_REQUIRE(!context.has_errors());
    D_TEST_REQUIRE(context.strings().size() == 1u);
    D_TEST_REQUIRE(context.stats().m_symbols_emitted == 0u);
    D_TEST_REQUIRE(context.stats().m_diagnostics_raised == 0u);
    D_TEST_REQUIRE(context.intern("other") == id);

    return true;
}

NS_END  // testing
NS_END  // djinterp


#endif  // the floor
