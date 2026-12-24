/*******************************************************************************
* djinterp [parse]                              combinator_tests_combinators.cpp
*
*   Each combinator over parsers of one character: what it gives, where it leaves
* the text, and where it says a failure was.
*
*
* requires:  C++20
* path:      /tests/djinterp/modules/parse/cpp/parser/combinator_tests_combinators.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.22
*                                                            revised: 2026.12.22
*******************************************************************************/

// std
#include <cstddef>  // std::size_t
#include <string>   // std::string
#include <utility>  // std::make_pair
#include <vector>   // std::vector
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

namespace
{
    using chars_type = std::vector<char>;

    // letters
    //   function: a string's characters, as many() gives them.
    chars_type
    letters(
        const std::string& _text
    )
    {
        return chars_type(_text.begin(), _text.end());
    }
}

/*
tests_combinator_sequence
  Tests the following:
  - seq gives both, seq_l the first and seq_r the second, and each stops after
    both; the second's failure is the whole's
  - ap applies a parsed function to a parsed value
  - between gives what is inside
  - bind parses by a parser made from the value before it
*/
bool
tests_combinator_sequence()
{
    const auto a     = dp::literal('a');
    const auto b     = dp::literal('b');
    const auto upper = dp::map(
        dp::literal('^'),
        [](char)
        {
            return std::function<char(char)>([](char _c)
            {
                return static_cast<char>(_c - 'a' + 'A');
            });
        });
    const auto twice = dp::bind(dp::any<char>(),
                                [](char _c)
                                {
                                    return dp::literal(_c);
                                });
    const auto group = dp::between(dp::literal('('),
                                   dp::many(dp::alpha()),
                                   dp::literal(')'));

    return ( (gave(dp::seq(a, b), "abc", std::make_pair('a', 'b'), 2u))  &&
             (gave(dp::seq_l(a, b), "abc", 'a', 2u))                     &&
             (gave(dp::seq_r(a, b), "abc", 'b', 2u))                     &&
             (failed(dp::seq(a, b), "ac", 1u))                           &&
             (failed(dp::seq_l(a, b), "bb", 0u))                         &&
             (failed(dp::seq_r(a, b), "a", 1u,
                     dp::DParseStatusEndOfInput))                        &&
             (gave(dp::ap(upper, dp::alpha()), "^q", 'Q', 2u))           &&
             (gave(twice, "zz", 'z', 2u))                                &&
             (failed(twice, "zy", 1u))                                   &&
             (gave(group, "(abc)d", letters("abc"), 5u))                 &&
             (failed(group, "(abc", 4u, dp::DParseStatusEndOfInput)) );
}

/*
tests_combinator_choice
  Tests the following:
  - or_ gives the first that succeeds, and tries the second from where the
    first began, though the first consumed something
  - optional gives nothing, and moves nothing, where its parser fails
  - try_ puts back what a failure consumed
*/
bool
tests_combinator_choice()
{
    const auto ab     = dp::seq_l(dp::literal('a'), dp::literal('b'));
    const auto ac     = dp::seq_l(dp::literal('a'), dp::literal('c'));
    const auto either = dp::or_(ab, ac);
    const auto maybe  = run(dp::optional(ab), "ac");
    const auto some   = run(dp::optional(ab), "abc");

    return ( (gave(either, "ab", 'a', 2u))           &&
             (gave(either, "acx", 'a', 2u))          &&
             (!run(either, "ad").ok)                 &&
             (maybe.ok)                              &&
             (!maybe.value.has_value())              &&
             (maybe.offset == 0u)                    &&
             (some.ok)                               &&
             (some.value.has_value())                &&
             (some.offset == 2u)                     &&
             (failed(dp::try_(ab), "ac", 1u))        &&
             (run(dp::try_(ab), "ac").offset == 0u)  &&
             (gave(dp::try_(ab), "ab", 'a', 2u)) );
}

/*
tests_combinator_repeat
  Tests the following:
  - many takes as many as there are, none among them, and leaves what a last
    failed try consumed
  - many1 and skip_many1 want one at least
  - count takes as many as it is told, or fails
*/
bool
tests_combinator_repeat()
{
    const auto ab = dp::seq_l(dp::literal('a'), dp::literal('b'));

    return ( (gave(dp::many(dp::alpha()), "abc1", letters("abc"), 3u))     &&
             (gave(dp::many(dp::alpha()), "1", letters(""), 0u))           &&
             (gave(dp::many(ab), "ababac", letters("aa"), 4u))             &&
             (gave(dp::many1(dp::alpha()), "ab", letters("ab"), 2u))       &&
             (failed(dp::many1(dp::alpha()), "1", 0u))                     &&
             (gave(dp::skip_many(dp::space()), "  x", true, 2u))           &&
             (gave(dp::skip_many(dp::space()), "x", true, 0u))             &&
             (gave(dp::skip_many1(dp::space()), " x", true, 1u))           &&
             (failed(dp::skip_many1(dp::space()), "x", 0u))                &&
             (gave(dp::count(2u, dp::alpha()), "abc", letters("ab"), 2u))  &&
             (gave(dp::count(0u, dp::alpha()), "abc", letters(""), 0u))    &&
             (failed(dp::count(4u, dp::alpha()), "abc", 3u,
                     dp::DParseStatusEndOfInput))                          &&
             (failed(dp::count(static_cast<std::size_t>(-1),
                               dp::alpha()),
                     "abc", 3u, dp::DParseStatusEndOfInput)) );
}

/*
tests_combinator_lists
  Tests the following:
  - sep_by of none, of one and of three, and a separator with nothing after it,
    which is left
  - sep_by1 wants one
  - end_by wants a separator after each
*/
bool
tests_combinator_lists()
{
    const auto comma = dp::literal(',');
    const auto list  = dp::sep_by(dp::digit(), comma);

    return ( (gave(list, "", letters(""), 0u))                   &&
             (gave(list, "1", letters("1"), 1u))                 &&
             (gave(list, "1,2,3;", letters("123"), 5u))          &&
             (gave(list, "1,2,", letters("12"), 3u))             &&
             (failed(dp::sep_by1(dp::digit(), comma), ",", 0u))  &&
             (gave(dp::sep_by1(dp::digit(), comma), "4,5",
                   letters("45"), 3u))                           &&
             (gave(dp::end_by(dp::digit(), comma), "1,2,3",
                   letters("12"), 4u)) );
}

/*
tests_combinator_ahead
  Tests the following:
  - look_ahead gives what comes next and moves nothing
  - not_followed_by succeeds where its parser fails, and moves nothing
  - label's text replaces the parser's own
*/
bool
tests_combinator_ahead()
{
    const auto word = dp::seq_l(dp::literal('i'),
                                dp::not_followed_by(dp::alnum()));
    const auto told = run(dp::label(dp::digit(), "a number"), "x");

    return ( (gave(dp::look_ahead(dp::alpha()), "ab", 'a', 0u))  &&
             (failed(dp::look_ahead(dp::alpha()), "1", 0u))      &&
             (gave(word, "i+", 'i', 1u))                         &&
             (gave(word, "i", 'i', 1u))                          &&
             (failed(word, "if", 1u))                            &&
             (!told.ok)                                          &&
             (told.message.find("a number") != std::string::npos) );
}

/*
tests_combinator_no_progress
  Tests the following:
  - many, skip_many and sep_by of parsers that succeed and consume nothing end,
    rather than go on for ever
*/
bool
tests_combinator_no_progress()
{
    const auto nothing = dp::succeed<int, char>(1);

    return ( (run(dp::many(nothing), "abc").value.size() == 1u)   &&
             (run(dp::many1(nothing), "abc").value.size() == 2u)  &&
             (run(dp::skip_many(nothing), "abc").ok)              &&
             (run(dp::sep_by(nothing, nothing), "abc").value.size() == 2u) );
}

NS_END  // testing
NS_END  // djinterp
