/*******************************************************************************
* djinterp [parse]                                  protocol_tests_selective.cpp
*
*   The selective protocol over the core's maybe and result: the either it
* turns on, select, and what is derived from it. Each handler counts its
* calls, since a handler that is not run is what the protocol is for.
*
*
* requires:  C++11 <--> C++26
* path:      /tests/djinterp/modules/parse/cpp/protocol/protocol_tests_selective.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.30
*                                                            revised: 2027.01.01
*******************************************************************************/
#include "./protocol_tests.hpp"  // corresponding header

// std
#include <functional>   // std::function
#include <string>       // std::string
#include <type_traits>  // std::is_same


namespace
{
    // the two arms of most cases
    using DArms = ::djinterp::DEither<int, int>;

    // DHundred
    //   functor: adds a hundred to a Left's value, and counts its calls.
    struct DHundred
    {
        int* m_calls;

        int operator()(
            int _left
        ) const
        {
            ++(*m_calls);

            return (_left + 100);
        }
    };

    // DLength
    //   functor: a text's length, for arms of two types.
    struct DLength
    {
        std::size_t operator()(
            const std::string& _text
        ) const
        {
            return _text.size();
        }
    };

    // DHalf
    //   functor: half a number, for a second arm of another type.
    struct DHalf
    {
        std::size_t operator()(
            unsigned _number
        ) const
        {
            return (_number / 2u);
        }
    };

    // d_tests_twice
    //   function: twice a number, for a handler that is a pointer.
    int d_tests_twice(
        int _left
    )
    {
        return (2 * _left);
    }
}

/*
d_tests_protocol_either
  Tests the following:
  - one made with nothing is a Left of its type's default
  - left and right keep their arm and their value
  - two are equal when their arms and their values are; a Left and a Right of
    one value are not
*/
bool d_tests_protocol_either()
{
    using either_t = ::djinterp::DEither<int, std::string>;

    const either_t nothing;
    const either_t seven = either_t::left(7);
    const either_t text  = either_t::right("seven");

    D_TEST_REQUIRE( (nothing.is_left())    &&
                    (!nothing.is_right())  &&
                    (nothing.left_value() == 0) );
    D_TEST_REQUIRE( (seven.is_left()) &&
                    (seven.left_value() == 7) );
    D_TEST_REQUIRE( (text.is_right()) &&
                    (text.right_value() == "seven") );
    D_TEST_REQUIRE( (seven == either_t::left(7))        &&
                    (seven != either_t::left(8))        &&
                    (text == either_t::right("seven"))  &&
                    (text != either_t::right("")) );
    D_TEST_REQUIRE(DArms::left(1) != DArms::right(1));

    return true;
}

/*
d_tests_protocol_select
  Tests the following:
  - a Right is the answer, and the handler is not run; a Left goes through it
  - a discriminant that is nothing, or an error, is the answer, and the handler
    is not run; the error is the discriminant's own
  - a handler that is nothing is nothing for a Left, and is not asked for by a
    Right
*/
bool d_tests_protocol_select()
{
    int            calls = 0;
    const DHundred hundred{ &calls };

    const ::djinterp::DMaybe<DHundred> handler = ::djinterp::just(hundred);
    const ::djinterp::DMaybe<DHundred> none;
    const ::djinterp::DMaybe<DArms>    left    =
        ::djinterp::just(DArms::left(3));
    const ::djinterp::DMaybe<DArms>    right   =
        ::djinterp::just(DArms::right(5));
    const ::djinterp::DMaybe<DArms>    nothing;

    // over maybe
    D_TEST_REQUIRE( (::djinterp::selective_select(right,
                                                  handler).value() ==
                         5) &&
                    (calls == 0) );
    D_TEST_REQUIRE( (::djinterp::selective_select(left,
                                                  handler).value() ==
                         103) &&
                    (calls == 1) );
    D_TEST_REQUIRE( (!::djinterp::selective_select(nothing,
                                                   handler).has_value()) &&
                    (calls == 1) );
    D_TEST_REQUIRE(!::djinterp::selective_select(left,
                                                 none).has_value());
    D_TEST_REQUIRE(::djinterp::selective_select(right,
                                                none).value() == 5);

    // over result
    using arms_t    = ::djinterp::DResult<DArms, std::string>;
    using handler_t = ::djinterp::DResult<DHundred, std::string>;

    const arms_t    good   = ::djinterp::ok<DArms, std::string>(DArms::left(4));
    const arms_t    bad    =
        ::djinterp::err<DArms, std::string>(std::string("no arms"));
    const handler_t runs   =
        ::djinterp::ok<DHundred, std::string>(hundred);
    const handler_t broken =
        ::djinterp::err<DHundred, std::string>(std::string("no handler"));

    calls = 0;
    D_TEST_REQUIRE( (::djinterp::selective_select(good,
                                                  runs).value() == 104) &&
                    (calls == 1) );
    D_TEST_REQUIRE( (::djinterp::selective_select(bad,
                                                  runs).error() ==
                         "no arms") &&
                    (calls == 1) );
    D_TEST_REQUIRE(::djinterp::selective_select(good,
                                                broken).error() ==
                       "no handler");
    D_TEST_REQUIRE(::djinterp::selective_select(bad,
                                                broken).error() ==
                       "no arms");

    return true;
}

/*
d_tests_protocol_select_types
  Tests the following:
  - arms of two types, the answer the Right's
  - a handler that is a functor, a std::function or a pointer to a function
  - what is a selective, and what is not
*/
bool d_tests_protocol_select_types()
{
    using mixed_t  = ::djinterp::DEither<std::string, std::size_t>;
    using number_t = std::function<int(int)>;

    const ::djinterp::DMaybe<mixed_t> text   =
        ::djinterp::just(mixed_t::left(std::string("seven")));
    const ::djinterp::DMaybe<mixed_t> count  =
        ::djinterp::just(mixed_t::right(9u));
    const ::djinterp::DMaybe<DLength> length = ::djinterp::just(DLength());
    const ::djinterp::DMaybe<DArms>   left   = ::djinterp::just(DArms::left(6));

    static_assert(std::is_same<
                      decltype(::djinterp::selective_select(text,
                                                            length)),
                      ::djinterp::DMaybe<std::size_t> >::value,
                  "select gives the Right's type");
    D_TEST_REQUIRE(::djinterp::selective_select(text,
                                                length).value() == 5u);
    D_TEST_REQUIRE(::djinterp::selective_select(count,
                                                length).value() == 9u);

    D_TEST_REQUIRE(::djinterp::selective_select(
                       left,
                       ::djinterp::just(number_t(d_tests_twice))).value() ==
                   12);
    D_TEST_REQUIRE(::djinterp::selective_select(
                       left,
                       ::djinterp::just(&d_tests_twice)).value() == 12);

    static_assert(
        ::djinterp::is_selective< ::djinterp::DMaybe<int> >::value,
        "every monad is a selective");
    static_assert(
        ::djinterp::is_selective<
            ::djinterp::DResult<int, std::string> >::value,
        "every monad is a selective");
    static_assert(!::djinterp::is_selective<int>::value,
                  "a number is none");

    return true;
}

/*
d_tests_protocol_branch
  Tests the following:
  - a Left by the first handler, a Right by the second, the other not run
  - arms of two types, whose handlers give a third
  - nothing for a discriminant that is nothing
*/
bool d_tests_protocol_branch()
{
    int            lefts  = 0;
    int            rights = 0;
    const DHundred for_left{ &lefts };
    const DHundred for_right{ &rights };

    const ::djinterp::DMaybe<DHundred> first  = ::djinterp::just(for_left);
    const ::djinterp::DMaybe<DHundred> second = ::djinterp::just(for_right);
    const ::djinterp::DMaybe<DArms>    left   =
        ::djinterp::just(DArms::left(3));
    const ::djinterp::DMaybe<DArms>    right  =
        ::djinterp::just(DArms::right(5));

    D_TEST_REQUIRE(::djinterp::selective_branch(left,
                                                first,
                                                second).value() ==
                   103);
    D_TEST_REQUIRE( (lefts == 1) &&
                    (rights == 0) );
    D_TEST_REQUIRE(::djinterp::selective_branch(right,
                                                first,
                                                second).value() ==
                   105);
    D_TEST_REQUIRE( (lefts == 1) &&
                    (rights == 1) );
    D_TEST_REQUIRE(!::djinterp::selective_branch(::djinterp::nothing<DArms>(),
                                                 first,
                                                 second).has_value());

    // a text's length, or half a number
    using mixed_t = ::djinterp::DEither<std::string, unsigned>;

    const ::djinterp::DMaybe<DLength> length = ::djinterp::just(DLength());
    const ::djinterp::DMaybe<DHalf>   half   = ::djinterp::just(DHalf());

    D_TEST_REQUIRE(::djinterp::selective_branch(
                       ::djinterp::just(mixed_t::left(std::string("four"))),
                       length,
                       half).value() == 4u);
    D_TEST_REQUIRE(::djinterp::selective_branch(
                       ::djinterp::just(mixed_t::right(12u)),
                       length,
                       half).value() == 6u);

    return true;
}

/*
d_tests_protocol_conditions
  Tests the following:
  - selective_if_s gives the branch its condition picks, a nothing among them,
    and nothing for a condition that is nothing
  - selective_when_s says whether its effect ran; one that is nothing makes
    the whole nothing, but only where it runs
*/
bool d_tests_protocol_conditions()
{
    const ::djinterp::DMaybe<bool> yes  = ::djinterp::just(true);
    const ::djinterp::DMaybe<bool> no   = ::djinterp::just(false);
    const ::djinterp::DMaybe<bool> none;
    const ::djinterp::DMaybe<int>  one  = ::djinterp::just(1);
    const ::djinterp::DMaybe<int>  nothing;

    D_TEST_REQUIRE(::djinterp::selective_if_s(yes,
                                              one,
                                              nothing).value() == 1);
    D_TEST_REQUIRE(!::djinterp::selective_if_s(no,
                                               one,
                                               nothing).has_value());
    D_TEST_REQUIRE(!::djinterp::selective_if_s(none,
                                               one,
                                               one).has_value());

    D_TEST_REQUIRE(::djinterp::selective_when_s(yes,
                                                one).value());
    D_TEST_REQUIRE(!::djinterp::selective_when_s(no,
                                                 one).value());
    D_TEST_REQUIRE(!::djinterp::selective_when_s(yes,
                                                 nothing).has_value());
    D_TEST_REQUIRE(!::djinterp::selective_when_s(no,
                                                 nothing).value());

    return true;
}
