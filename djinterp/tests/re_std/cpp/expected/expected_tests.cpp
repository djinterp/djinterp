/*******************************************************************************
* djinterp [re_std]                                           expected_tests.cpp
*
*   re_std's expected, as std's is and with what C++26 added: what it is made
* of, what it is assigned and what stays where that throws, two that are
* exchanged, the four functions that go on with what there is, and that it is as
* trivial as the two types are. The first three cases run at C++98 as well, for
* whose expected they were written.
*   What it does step by step is held to std's by the vocabulary suite.
*
*
* requires:  C++98 <--> C++26
* path:      /tests/re_std/cpp/expected/expected_tests.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.26
*                                                            revised: 2026.12.26
*******************************************************************************/
// std
#include <string>  // std::string
#if __cplusplus >= 201103L
    #include <memory>       // std::unique_ptr
    #include <type_traits>  // std::is_trivially_copyable, std::is_same
    #include <utility>      // std::move
    #include <vector>       // std::vector
#endif
// djinterp
#include "../../../../inc/djinterp/cpp/djinterp.hpp"  // framework root
#include "../../../../inc/djinterp/modules/test/c/test_suite.h"  // D_TEST_*
// re_std
#include "../../../../inc/re_std/cpp/expected/expected_umbrella"  // tested here


NS_DJINTERP
NS_TESTING

namespace
{
    using re_std::expected;
    using re_std::unexpected;

    // fragile
    //   struct: a value whose copies throw where its number is 13.
    struct fragile
    {
        explicit
        fragile(
            int _number
        )
            : number(_number)
        {}

        fragile(
            const fragile& _other
        )
            : number(_other.number)
        {
            if (number == 13)
            {
                throw number;
            }
        }

        fragile&
        operator=(
            const fragile& _other
        )
        {
            number = _other.number;

            return *this;
        }

        int number;
    };

    typedef expected<int, std::string>     number_or_text;
    typedef expected<void, std::string>    done_or_text;
    typedef expected<fragile, std::string> fragile_or_text;

    // why
    //   function: an error.
    unexpected<std::string>
    why(
        const char* _text
    )
    {
        return unexpected<std::string>(_text);
    }

    /*
    tests_expected_holds
      A value, or an error in its place; value() throws the error.
    */
    bool
    tests_expected_holds()
    {
        const number_or_text four(4);
        const number_or_text none(why("none"));

        D_TEST_REQUIRE(four.has_value());
        D_TEST_REQUIRE(four.value() == 4);
        D_TEST_REQUIRE(*four == 4);
        D_TEST_REQUIRE(!none.has_value());
        D_TEST_REQUIRE(none.error() == "none");
        D_TEST_REQUIRE(none.value_or(5) == 5);
        D_TEST_REQUIRE(four.value_or(5) == 4);

        std::string caught;
        try
        {
            (void)none.value();
        }
        catch (const re_std::bad_expected_access<std::string>& _error)
        {
            caught = _error.error();
        }
        D_TEST_REQUIRE(caught == "none");

        done_or_text done;
        D_TEST_REQUIRE(done.has_value());
        done.value();
        done = why("not done");
        caught.clear();
        try
        {
            done.value();
        }
        catch (const re_std::bad_expected_access<void>& _error)
        {
            caught = _error.what();
        }
        D_TEST_REQUIRE(!caught.empty());
        done.emplace();
        D_TEST_REQUIRE(done.has_value());

        return true;
    }

    /*
    tests_expected_assigned
      From a value to an error and back; and where making the new one throws the
    old one is still there.
    */
    bool
    tests_expected_assigned()
    {
        number_or_text number(1);
        number = why("text");
        D_TEST_REQUIRE(number.error() == "text");
        number = 2;
        D_TEST_REQUIRE(*number == 2);
        number = number_or_text(why("other"));
        D_TEST_REQUIRE(number.error() == "other");

        const fragile   thirteen(13);
        fragile_or_text value(why("the old error"));
        bool            thrown = false;
        try
        {
            value = thirteen;
        }
        catch (int)
        {
            thrown = true;
        }
        D_TEST_REQUIRE(thrown);
        D_TEST_REQUIRE(!value.has_value());
        D_TEST_REQUIRE(value.error() == "the old error");
        value = fragile(3);
        D_TEST_REQUIRE((*value).number == 3);

        return true;
    }

    /*
    tests_expected_exchanged
      Two that hold the same of the two, and two that do not; and where moving a
    value throws both are as they were.
    */
    bool
    tests_expected_exchanged()
    {
        number_or_text one(1);
        number_or_text two(2);
        number_or_text text(why("text"));

        one.swap(two);
        D_TEST_REQUIRE( (*one == 2) && (*two == 1) );
        one.swap(text);
        D_TEST_REQUIRE(one.error() == "text");
        D_TEST_REQUIRE(*text == 2);
        one.swap(text);
        D_TEST_REQUIRE(*one == 2);
        D_TEST_REQUIRE(text.error() == "text");

        fragile_or_text value(fragile(1));
        fragile_or_text error(why("error"));
        value->number = 13;

        bool thrown = false;
        try
        {
            value.swap(error);
        }
        catch (int)
        {
            thrown = true;
        }
        D_TEST_REQUIRE(thrown);
        D_TEST_REQUIRE(value.has_value());
        D_TEST_REQUIRE(value->number == 13);
        D_TEST_REQUIRE(error.error() == "error");

        return true;
    }

    /*
    tests_expected_compared
      With another, with a value and with an error by its name.
    */
    bool
    tests_expected_compared()
    {
        const number_or_text              four(4);
        const expected<long, std::string> long_four(4L);
        const number_or_text              text(why("text"));

        D_TEST_REQUIRE(four == long_four);
        D_TEST_REQUIRE(four == 4L);
        D_TEST_REQUIRE(four != 5);
        D_TEST_REQUIRE(four != text);
        D_TEST_REQUIRE(text == why("text"));
        D_TEST_REQUIRE(text != why("other"));
        D_TEST_REQUIRE(why("text") == text);
        D_TEST_REQUIRE(done_or_text() == done_or_text());
        D_TEST_REQUIRE(done_or_text(why("text")) != done_or_text());

        return true;
    }

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

    using re_std::unexpect;

    // unmoved
    //   struct: a value that can be neither copied nor moved.
    struct unmoved
    {
        explicit
        unmoved(
            int _number
        )
            : number(_number)
        {}

        unmoved(const unmoved&)            = delete;
        unmoved& operator=(const unmoved&) = delete;

        int number;
    };

    // named
    //   struct: a value that an int makes by name alone.
    struct named
    {
        explicit
        named(
            int
        )
        {}
    };

    // halved
    //   function: half of a number that is even.
    number_or_text
    halved(
        int _number
    )
    {
        if ((_number % 2) != 0)
        {
            return why("odd");
        }

        return (_number / 2);
    }

    // length_of
    //   function: the length of a text.
    std::size_t
    length_of(
        const std::string& _text
    )
    {
        return _text.size();
    }

    // zero_for
    //   function: no error, whatever it was.
    expected<int, char>
    zero_for(
        const std::string&
    )
    {
        return 0;
    }

    // forget
    //   function: gives nothing.
    void
    forget(
        int
    )
    {
        return;
    }

    // five
    //   function: gives what nothing is needed for.
    int
    five()
    {
        return 5;
    }

    /*
    tests_expected_as_its_types
      Copying, moving, assigning and ending are trivial where both types' are,
    and not there where one has none of them, or where there is no way back.
    */
    bool
    tests_expected_as_its_types()
    {
        typedef std::unique_ptr<int> owner;

        D_TEST_REQUIRE((std::is_trivially_copyable<
                            expected<int, char> >::value));
        D_TEST_REQUIRE((std::is_trivially_copyable<
                            expected<void, char> >::value));
        D_TEST_REQUIRE((!std::is_trivially_destructible<
                            number_or_text>::value));
        D_TEST_REQUIRE((!std::is_copy_constructible<
                            expected<owner, int> >::value));
        D_TEST_REQUIRE((!std::is_copy_constructible<
                            expected<int, owner> >::value));
        D_TEST_REQUIRE((std::is_nothrow_move_constructible<
                            expected<owner, int> >::value));
        D_TEST_REQUIRE((!std::is_copy_assignable<
                            expected<fragile, fragile> >::value));
        D_TEST_REQUIRE((std::is_copy_assignable<fragile_or_text>::value));
        D_TEST_REQUIRE((!std::is_default_constructible<
                            fragile_or_text>::value));
        D_TEST_REQUIRE((sizeof(expected<char, char>) == 2u));

        // by name where the types are made by name
        D_TEST_REQUIRE((std::is_constructible<expected<named, int>,
                                              int>::value));
        D_TEST_REQUIRE((!std::is_convertible<int,
                                             expected<named, int> >::value));
        D_TEST_REQUIRE((!std::is_convertible<unexpected<int>,
                                             expected<int, named> >::value));
        D_TEST_REQUIRE((std::is_constructible<expected<int, named>,
                                              unexpected<int> >::value));

        expected<owner, int> first(owner(new int(3)));
        expected<owner, int> second(unexpect, 1);
        second = std::move(first);
        D_TEST_REQUIRE(**second == 3);
        const owner taken(std::move(second).value());
        D_TEST_REQUIRE(*taken == 3);

        return true;
    }

    /*
    tests_expected_emplaced
      In place: at the beginning, whatever it is made of; later, what is made
    without throwing alone.
    */
    bool
    tests_expected_emplaced()
    {
        const expected<std::vector<int>, int> numbers(re_std::in_place,
                                                      { 1, 2, 3 });
        const expected<int, std::string>      dashes(unexpect, 3u, '-');
        D_TEST_REQUIRE(numbers->size() == 3u);
        D_TEST_REQUIRE(dashes.error() == "---");
        D_TEST_REQUIRE((expected<unmoved, int>(re_std::in_place, 4)->number ==
                        4));

        number_or_text number(why("text"));
        D_TEST_REQUIRE(number.emplace(6) == 6);
        D_TEST_REQUIRE(number == 6);

        return true;
    }

    /*
    tests_expected_chained
      and_then and transform go on with the value, or_else and transform_error
    with the error; the other one goes through.
    */
    bool
    tests_expected_chained()
    {
        const number_or_text eight(8);
        const number_or_text text(why("text"));

        D_TEST_REQUIRE(*eight.and_then(halved).and_then(halved) == 2);
        D_TEST_REQUIRE(number_or_text(3).and_then(halved).error() == "odd");
        D_TEST_REQUIRE(text.and_then(halved).error() == "text");
        D_TEST_REQUIRE(*text.or_else(zero_for) == 0);
        D_TEST_REQUIRE(*eight.or_else(zero_for) == 8);
        D_TEST_REQUIRE(text.transform_error(length_of).error() == 4u);
        D_TEST_REQUIRE(*eight.transform_error(length_of) == 8);

        // to nothing and from nothing
        const done_or_text done = eight.transform(forget);
        D_TEST_REQUIRE(done.has_value());
        D_TEST_REQUIRE(*done.transform(five) == 5);
        D_TEST_REQUIRE(text.transform(forget).transform(five).error() ==
                       "text");

        // a member, and what is moved from where the expected is
        typedef std::unique_ptr<int>  owner;
        typedef expected<owner, char> owner_or_not;
        owner_or_not owns(owner(new int(9)));
        const owner_or_not moved = std::move(owns).transform([](owner _given)
        {
            return _given;
        });
        D_TEST_REQUIRE(**moved == 9);
        D_TEST_REQUIRE(*owns == nullptr);
        D_TEST_REQUIRE(*expected<std::string, int>("text").transform(
                           &std::string::size) == 4u);

    #if RE_STD_LANG_IS_CPP17_OR_HIGHER
        // what cannot be moved is made where it stays
        const expected<unmoved, std::string> stays =
            eight.transform([](int _number)
            {
                return unmoved(_number);
            });
        D_TEST_REQUIRE(stays->number == 8);
    #endif

        return true;
    }

    /*
    tests_expected_between
      Of an expected of other types: of what is in it, unless the value is made
    of the whole of it.
    */
    bool
    tests_expected_between()
    {
        const expected<int, const char*> from(3);
        const expected<int, const char*> failed(unexpect, "no");
        expected<long, std::string>      to(from);

        D_TEST_REQUIRE(*to == 3L);
        to = failed;
        D_TEST_REQUIRE(to.error() == "no");

        const expected<expected<int, const char*>, int> whole(failed);
        D_TEST_REQUIRE(whole.has_value());
        D_TEST_REQUIRE(whole->error() == std::string("no"));

        const expected<bool, std::string> truth(failed);
        D_TEST_REQUIRE(!truth.has_value());
        D_TEST_REQUIRE((!std::is_constructible<
                            expected<void, int>,
                            expected<int, int> >::value));

        return true;
    }

    /*
    tests_expected_constant
      What is there in a constant expression, by the level.
    */
    bool
    tests_expected_constant()
    {
        constexpr expected<int, char>  three(3);
        constexpr expected<int, char>  error(unexpect, 'e');
        constexpr expected<void, char> done;
        static_assert(three.has_value(), "it has one");
        static_assert(three.value() == 3, "and that is 3");
        static_assert(error.error() == 'e', "an error");
        static_assert(error.value_or(4) == 4, "or 4");
        static_assert(error.error_or('f') == 'e', "the error again");
        static_assert(done.has_value(), "nothing");
        static_assert(error == unexpected<char>('e'), "compared");
        constexpr expected<int, char> copied(three);
        static_assert(copied == 3, "copied");

    #if RE_STD_LANG_IS_CPP20_OR_HIGHER
        constexpr auto changes = []()
        {
            expected<int, unsigned> value(unexpect, 1u);
            value = 5;
            expected<int, unsigned> other(value);
            value = unexpected<unsigned>(2u);
            value.swap(other);
            other = value.transform([](int _number)
            {
                return (_number + 1);
            });

            return ( (*value == 5) &&
                     (*other == 6) );
        };
        static_assert(changes(), "changed there");
    #endif

        D_TEST_REQUIRE(copied == three);

        return true;
    }

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER

}  // namespace

NS_END  // testing
NS_END  // djinterp

int main(
    int   _argc,
    char* _argv[]
)
{
    using namespace ::djinterp::testing;

    static const struct dj_test_case_spec CASES[] =
    {
        D_TEST_CASE(tests_expected_holds,
                    "a value or an error, and nothing or an error"),
        D_TEST_CASE(tests_expected_assigned,
                    "what is there after an assignment that threw"),
        D_TEST_CASE(tests_expected_exchanged, "two that are exchanged"),
        D_TEST_CASE(tests_expected_compared, "compared with values and errors")
    #if RE_STD_LANG_IS_CPP11_OR_HIGHER
        ,
        D_TEST_CASE(tests_expected_as_its_types,
                    "trivial, movable and copyable as its types are"),
        D_TEST_CASE(tests_expected_emplaced, "made in place"),
        D_TEST_CASE(tests_expected_chained,
                    "and_then, or_else, transform, transform_error"),
        D_TEST_CASE(tests_expected_between,
                    "made of an expected of other types"),
        D_TEST_CASE(tests_expected_constant, "in a constant expression")
    #endif
    };
    static const struct dj_test_block_spec BLOCKS[] =
    {
        { "expected",
          "a value or the error in its place",
          CASES,
          sizeof(CASES) / sizeof(CASES[0]),
          D_NULLPTR,
          D_NULLPTR,
          D_NULLPTR,
          D_NULLPTR }
    };
    static const struct dj_test_module_spec MODULE =
    {
        "expected",
        "a value or the error in its place",
        BLOCKS,
        sizeof(BLOCKS) / sizeof(BLOCKS[0]),
        D_NULLPTR,
        D_NULLPTR
    };
    const struct dj_test_module_spec* modules[1] = { &MODULE };

    return d_test_run_modules(_argc,
                              _argv,
                              "re_std's expected",
                              modules,
                              1);
}
