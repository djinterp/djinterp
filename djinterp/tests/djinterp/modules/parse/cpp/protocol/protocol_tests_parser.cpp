/*******************************************************************************
* djinterp [parse]                                     protocol_tests_parser.cpp
*
*   The type-erased parser by the core's protocols. A parser is a monad and an
* alternative by parse's own registrations, and a functor, an applicative and
* a selective by the core's bridges for every monad.
*
*
* requires:  C++11 <--> C++26
* path:      /tests/djinterp/modules/parse/cpp/protocol/protocol_tests_parser.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.30
*                                                            revised: 2026.12.30
*******************************************************************************/
#include "./protocol_tests.hpp"  // corresponding header

// std
#include <cstddef>      // std::size_t
#include <type_traits>  // std::is_same


namespace
{
    namespace dp = ::djinterp::parse;

    using DDigit = dp::DParser<int, char>;
    using DArms  = ::djinterp::DEither<int, int>;

    // DReadDigit
    //   functor: reads one digit, as its value; fails where there is none, and
    // reads nothing.
    struct DReadDigit
    {
        dp::DParseResult<int> operator()(
            dp::DParseState<char>& _state
        ) const
        {
            // a digit to read
            if ( (!_state.at_end())          &&
                 (*_state.current() >= '0')  &&
                 (*_state.current() <= '9') )
            {
                const int value = *_state.current() - '0';

                _state.advance();

                return dp::DParseResult<int>(value);
            }

            return dp::DParseResult<int>::make_error(dp::DParseStatusFailure,
                                                     _state.m_offset,
                                                     "a digit");
        }
    };

    // DArmOf
    //   functor: a digit under 5 as a Left, any other as a Right.
    struct DArmOf
    {
        DArms operator()(
            int _digit
        ) const
        {
            return (_digit < 5) ? DArms::left(_digit)
                                : DArms::right(_digit);
        }
    };

    // DAdd
    //   functor: adds the number it was made with.
    struct DAdd
    {
        int m_number;

        int operator()(
            int _value
        ) const
        {
            return (_value + m_number);
        }
    };

    // DToAdd
    //   functor: makes a DAdd of a number.
    struct DToAdd
    {
        DAdd operator()(
            int _number
        ) const
        {
            return DAdd{ _number };
        }
    };

    // DTens
    //   functor: two digits as one number, the first the tens.
    struct DTens
    {
        int operator()(
            int _tens,
            int _ones
        ) const
        {
            return ((10 * _tens) + _ones);
        }
    };

    // DRan
    //   struct: what a parser gave a text: its value, or -1 for a failure, and
    // where it left off.
    struct DRan
    {
        int         m_value;
        std::size_t m_offset;
    };

    // d_tests_run
    //   function: a parser over a text of three elements.
    template<typename Parser>
    DRan d_tests_run(
        const Parser& _parser,
        const char    (&_text)[4]
    )
    {
        dp::DParseState<char> state(_text,
                                    3u);
        const auto            result = _parser.parse(state);

        return DRan{ (result.ok()) ? static_cast<int>(result.value()) : -1,
                     state.m_offset };
    }

    // d_tests_gave
    //   function: true when a run gave a value and left off at an offset.
    bool d_tests_gave(
        const DRan& _ran,
        int         _value,
        std::size_t _offset
    )
    {
        return ( (_ran.m_value == _value) &&
                 (_ran.m_offset == _offset) );
    }
}

/*
d_tests_protocol_parser_traits
  Tests the following:
  - a parser is a monad, a functor, an applicative, an alternative and a
    selective: a type registered twice with one of them is none of it
  - its inner type, and the parser of another type over the same elements
*/
bool d_tests_protocol_parser_traits()
{
    D_TEST_REQUIRE(::djinterp::is_monad<DDigit>::value);
    D_TEST_REQUIRE(::djinterp::is_functor<DDigit>::value);
    D_TEST_REQUIRE(::djinterp::is_applicative<DDigit>::value);
    D_TEST_REQUIRE(::djinterp::is_alternative<DDigit>::value);
    D_TEST_REQUIRE(::djinterp::is_selective<DDigit>::value);

    static_assert(std::is_same<
                      ::djinterp::applicative_value_type<DDigit>::type,
                      int>::value,
                  "a parser's inner type is its result's");
    static_assert(std::is_same<
                      ::djinterp::monad_rebind<DDigit, char>::type,
                      dp::DParser<char, char> >::value,
                  "a parser of another type reads the same elements");

    return true;
}

/*
d_tests_protocol_parser_applicative
  Tests the following:
  - pure gives its value and reads nothing; functor_map changes the value alone
  - ap runs the function's parser, then the value's, and lift_a2 the first,
    then the second
  - each fails where the first of the two to fail does, and reads no further
*/
bool d_tests_protocol_parser_applicative()
{
    const DDigit                  digit((DReadDigit()));
    const DDigit                  four  = ::djinterp::pure<DDigit>(4);
    const dp::DParser<DAdd, char> adder =
        ::djinterp::functor_map(digit,
                                DToAdd());

    D_TEST_REQUIRE(d_tests_gave(d_tests_run(four,
                                            "123"),
                                4,
                                0u));
    D_TEST_REQUIRE(d_tests_gave(
                       d_tests_run(::djinterp::functor_map(digit,
                                                           DAdd{ 5 }),
                                   "123"),
                       6,
                       1u));

    // the digit read first is the function's
    D_TEST_REQUIRE(d_tests_gave(d_tests_run(::djinterp::ap(adder,
                                                           digit),
                                            "123"),
                                3,
                                2u));
    D_TEST_REQUIRE(d_tests_gave(d_tests_run(::djinterp::ap(adder,
                                                           digit),
                                            "1x3"),
                                -1,
                                1u));
    D_TEST_REQUIRE(d_tests_gave(d_tests_run(::djinterp::ap(adder,
                                                           digit),
                                            "x23"),
                                -1,
                                0u));
    D_TEST_REQUIRE(d_tests_gave(
                       d_tests_run(::djinterp::lift_a2(digit,
                                                       digit,
                                                       DTens()),
                                   "472"),
                       47,
                       2u));

    return true;
}

/*
d_tests_protocol_parser_alternative
  Tests the following:
  - aempty fails and reads nothing, and is alt's identity on either side
  - alt takes the first that succeeds, and reads the second from where the
    first began, whatever the first had read
*/
bool d_tests_protocol_parser_alternative()
{
    const DDigit digit((DReadDigit()));
    const DDigit empty = ::djinterp::aempty<DDigit>();
    const DDigit pair  = ::djinterp::lift_a2(digit,
                                             digit,
                                             DTens());

    D_TEST_REQUIRE(d_tests_gave(d_tests_run(empty,
                                            "123"),
                                -1,
                                0u));
    D_TEST_REQUIRE(d_tests_gave(d_tests_run(::djinterp::alt(empty,
                                                            digit),
                                            "123"),
                                1,
                                1u));
    D_TEST_REQUIRE(d_tests_gave(d_tests_run(::djinterp::alt(digit,
                                                            empty),
                                            "123"),
                                1,
                                1u));
    D_TEST_REQUIRE(d_tests_gave(d_tests_run(::djinterp::alt(pair,
                                                            digit),
                                            "123"),
                                12,
                                2u));
    D_TEST_REQUIRE(d_tests_gave(d_tests_run(::djinterp::alt(pair,
                                                            digit),
                                            "1x3"),
                                1,
                                1u));

    return true;
}

/*
d_tests_protocol_parser_selective
  Tests the following:
  - select's handler reads for a Left; for a Right it is not run, and reads
    nothing
  - branch runs the one handler its discriminant picks, from where the
    discriminant left off
  - a discriminant that fails, or a handler that is run and fails, fails the
    whole
*/
bool d_tests_protocol_parser_selective()
{
    const DDigit                   digit((DReadDigit()));
    const dp::DParser<DArms, char> arms  =
        ::djinterp::functor_map(digit,
                                DArmOf());
    const dp::DParser<DAdd, char>  adder =
        ::djinterp::functor_map(digit,
                                DToAdd());
    const dp::DParser<DAdd, char>  fifty =
        ::djinterp::pure<dp::DParser<DAdd, char> >(DAdd{ 50 });

    // a Left reads a second digit, to add; a Right does not
    const DDigit chosen = ::djinterp::selective_select(arms,
                                                       adder);

    D_TEST_REQUIRE(d_tests_gave(d_tests_run(chosen,
                                            "123"),
                                3,
                                2u));
    D_TEST_REQUIRE(d_tests_gave(d_tests_run(chosen,
                                            "723"),
                                7,
                                1u));
    D_TEST_REQUIRE(d_tests_gave(d_tests_run(chosen,
                                            "7x3"),
                                7,
                                1u));
    D_TEST_REQUIRE(d_tests_gave(d_tests_run(chosen,
                                            "1x3"),
                                -1,
                                1u));
    D_TEST_REQUIRE(d_tests_gave(d_tests_run(chosen,
                                            "x23"),
                                -1,
                                0u));

    // a Left adds the digit after it, a Right fifty
    const DDigit branched = ::djinterp::selective_branch(arms,
                                                         adder,
                                                         fifty);

    D_TEST_REQUIRE(d_tests_gave(d_tests_run(branched,
                                            "293"),
                                11,
                                2u));
    D_TEST_REQUIRE(d_tests_gave(d_tests_run(branched,
                                            "893"),
                                58,
                                1u));
    D_TEST_REQUIRE(d_tests_gave(d_tests_run(branched,
                                            "x93"),
                                -1,
                                0u));

    return true;
}
