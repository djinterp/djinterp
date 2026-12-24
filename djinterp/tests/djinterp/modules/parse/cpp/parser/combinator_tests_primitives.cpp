/*******************************************************************************
* djinterp [parse]                               combinator_tests_primitives.cpp
*
*   The parsers of one element, and those that consume none.
*
*
* requires:  C++20
* path:      /tests/djinterp/modules/parse/cpp/parser/combinator_tests_primitives.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.22
*                                                            revised: 2026.12.22
*******************************************************************************/

// std
#include <cstddef>  // std::size_t
#include <string>   // std::string
// djinterp
#include "combinator_tests.hpp"  // the suite's declarations


NS_DJINTERP
NS_TESTING

namespace
{
    namespace dp = ::djinterp::parse;

    using state_type = dp::DParseState<char>;

    // DRun
    //   fixture: a parser run over a text: whether it succeeded, what it gave,
    // and where it left off.
    template<typename Result>
    struct DRun
    {
        bool             ok;
        Result           value;
        std::size_t      offset;
        dp::DParseStatus status;
        std::size_t      failed_at;
        std::string      message;
    };

    template<typename Parser>
    DRun<typename Parser::result_type>
    run(
        const Parser&      _parser,
        const std::string& _text
    )
    {
        state_type  state(_text.data(), _text.size());
        const auto  result = _parser.parse(state);

        DRun<typename Parser::result_type> out{};

        out.ok     = result.ok();
        out.offset = state.m_offset;

        if (result.ok())
        {
            out.value = result.value();
        }
        else
        {
            out.status    = result.error().status();
            out.failed_at = result.error().offset();
            out.message   = result.error().message();
        }

        return out;
    }

    // gave
    //   function: true when a parser gives a value and stops at an offset.
    template<typename Parser,
             typename Result>
    bool
    gave(
        const Parser&      _parser,
        const std::string& _text,
        const Result&      _value,
        std::size_t        _offset
    )
    {
        const auto out = run(_parser, _text);

        return ( (out.ok)               &&
                 (out.value == _value)  &&
                 (out.offset == _offset) );
    }

    // failed
    //   function: true when a parser fails at an offset with a status.
    template<typename Parser>
    bool
    failed(
        const Parser&      _parser,
        const std::string& _text,
        std::size_t        _offset,
        dp::DParseStatus   _status = dp::DParseStatusFailure
    )
    {
        const auto out = run(_parser, _text);

        return ( (!out.ok)                   &&
                 (out.failed_at == _offset)  &&
                 (out.status == _status) );
    }
}

/*
tests_combinator_elements
  Tests the following:
  - each takes one character it accepts, gives it and moves past it
  - one it does not accept, or the end, is a failure that moves nothing
*/
bool
tests_combinator_elements()
{
    const auto even = [](char _c)
    {
        return ((_c % 2) == 0);
    };

    return ( (gave(dp::literal('a'), "ab", 'a', 1u))                        &&
             (failed(dp::literal('a'), "b", 0u))                            &&
             (failed(dp::literal('a'), "", 0u,
                     dp::DParseStatusEndOfInput))                           &&
             (gave(dp::one_of<char>({ 'x', 'y' }), "yz", 'y', 1u))          &&
             (failed(dp::one_of<char>({ 'x', 'y' }), "z", 0u))              &&
             (gave(dp::none_of<char>({ 'x', 'y' }), "z", 'z', 1u))          &&
             (failed(dp::none_of<char>({ 'x', 'y' }), "x", 0u))             &&
             (gave(dp::satisfy<decltype(even), char>(even), "b", 'b', 1u))  &&
             (failed(dp::satisfy<decltype(even), char>(even), "a", 0u))     &&
             (gave(dp::any<char>(), "q", 'q', 1u))                          &&
             (failed(dp::any<char>(), "", 0u,
                     dp::DParseStatusEndOfInput))                           &&
             (gave(dp::digit(), "7", '7', 1u))                              &&
             (failed(dp::digit(), "a", 0u))                                 &&
             (gave(dp::alpha(), "Q", 'Q', 1u))                              &&
             (failed(dp::alpha(), "_", 0u))                                 &&
             (gave(dp::alnum(), "0", '0', 1u))                              &&
             (gave(dp::space(), "\n", '\n', 1u)) );
}

/*
tests_combinator_nothing
  Tests the following:
  - succeed and fail do so whatever comes next
  - eof succeeds at the end alone
  - position and remaining count from the start and to the end
*/
bool
tests_combinator_nothing()
{
    const auto third =
        dp::seq_r(dp::count(2u, dp::any<char>()), dp::position<char>());
    const auto left  =
        dp::seq_r(dp::count(2u, dp::any<char>()), dp::remaining<char>());

    return ( (gave(dp::succeed<int, char>(5), "abc", 5, 0u))       &&
             (failed(dp::fail<int, char>("no"), "abc", 0u))        &&
             (run(dp::fail<int, char>("no"), "").message == "no")  &&
             (run(dp::eof<char>(), "").ok)                         &&
             (failed(dp::eof<char>(), "a", 0u))                    &&
             (run(third, "abcde").value == 2u)                     &&
             (run(left, "abcde").value == 3u) );
}

NS_END  // testing
NS_END  // djinterp
