/*******************************************************************************
* djinterp [re_std]                                           optional_tests.cpp
*
*   re_std's optional, as std's is and with what C++26 added: what it takes from
* the type that it holds, an optional of a reference, the range that it is of
* one element or of none, and what can be made of it without asking first.
*   What it does step by step is held to std's by the vocabulary suite.
*
*
* requires:  C++11 <--> C++26
* path:      /tests/re_std/cpp/optional/optional_tests.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.26
*                                                            revised: 2026.12.26
*******************************************************************************/
// std
#include <functional>   // std::hash
#include <memory>       // std::unique_ptr
#include <string>       // std::string
#include <type_traits>  // std::is_trivially_copyable, std::is_constructible
#include <utility>      // std::move
#include <vector>       // std::vector
// djinterp
#include "../../../../inc/djinterp/cpp/djinterp.hpp"  // framework root
#include "../../../../inc/djinterp/modules/test/c/test_suite.h"  // D_TEST_*
// re_std
#include "../../../../inc/re_std/cpp/functional/hash.hpp"  // hash
#include "../../../../inc/re_std/cpp/optional/optional"    // tested here


NS_DJINTERP
NS_TESTING

namespace
{
    using re_std::optional;

    // point
    //   struct: a value with a member to point to.
    struct point
    {
        explicit
        point(
            int _x
        )
            : x(_x)
        {}

        int
        twice() const
        {
            return (2 * x);
        }

        int x;
    };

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

    // only_equal
    //   struct: a value that has == and nothing else.
    struct only_equal
    {
        int number;

        friend bool
        operator==(
            const only_equal& _a,
            const only_equal& _b
        )
        {
            return (_a.number == _b.number);
        }
    };

#if RE_STD_LANG_IS_CPP20_OR_HIGHER
    // is_ordered
    //   concept: whether a type has <.
    template<typename Type>
    concept is_ordered = requires(const Type& _a) { _a < _a; };
#endif

    // halved
    //   function: half of a number that is even.
    optional<int>
    halved(
        int _number
    )
    {
        return ( ((_number % 2) == 0)
                 ? optional<int>(_number / 2)
                 : optional<int>() );
    }

    // moved_out
    //   function: what is given, taken by value.
    std::unique_ptr<int>
    moved_out(
        std::unique_ptr<int> _given
    )
    {
        return _given;
    }

    // number_of
    //   function: a reference to a point's number.
    int&
    number_of(
        point& _point
    )
    {
        return _point.x;
    }

    // seven
    //   function: another optional.
    optional<int>
    seven()
    {
        return optional<int>(7);
    }

    /*
    tests_optional_as_its_value
      Copying, moving, assigning and ending are trivial where the value's are,
    and are not there where the value has none.
    */
    bool
    tests_optional_as_its_value()
    {
        typedef std::unique_ptr<int> owner;

        D_TEST_REQUIRE((std::is_trivially_copyable<optional<int> >::value));
        D_TEST_REQUIRE((std::is_trivially_destructible<optional<int> >::value));
        D_TEST_REQUIRE((!std::is_trivially_destructible<
                            optional<std::string> >::value));
        D_TEST_REQUIRE((!std::is_copy_constructible<optional<owner> >::value));
        D_TEST_REQUIRE((!std::is_copy_assignable<optional<owner> >::value));
        D_TEST_REQUIRE((std::is_nothrow_move_constructible<
                            optional<owner> >::value));
        D_TEST_REQUIRE((!std::is_move_constructible<
                            optional<unmoved> >::value));
        D_TEST_REQUIRE((!std::is_copy_assignable<
                            optional<const int> >::value));
        D_TEST_REQUIRE((std::is_copy_constructible<
                            optional<const int> >::value));
        D_TEST_REQUIRE(sizeof(optional<char>) == 2u);

        optional<owner> first(owner(new int(3)));
        optional<owner> second(std::move(first));
        D_TEST_REQUIRE(first.has_value());
        D_TEST_REQUIRE(*first == nullptr);
        D_TEST_REQUIRE(**second == 3);
        first = std::move(second);
        D_TEST_REQUIRE(**first == 3);

        optional<unmoved> kept(re_std::in_place, 5);
        D_TEST_REQUIRE(kept->number == 5);
        D_TEST_REQUIRE(kept.emplace(6).number == 6);

        return true;
    }

    /*
    tests_optional_reference
      An optional<T&> refers: it is assigned another thing to refer to, and
    never the thing's value.
    */
    bool
    tests_optional_reference()
    {
        int one = 1;
        int two = 2;

        optional<int&> refers(one);
        *refers = 10;
        D_TEST_REQUIRE(one == 10);
        refers = two;
        D_TEST_REQUIRE(one == 10);
        D_TEST_REQUIRE(&*refers == &two);
        refers.emplace(one);
        D_TEST_REQUIRE(&refers.value() == &one);

        optional<int&> none;
        refers.swap(none);
        D_TEST_REQUIRE(!refers.has_value());
        D_TEST_REQUIRE(&*none == &one);
        D_TEST_REQUIRE(refers.value_or(3) == 3);
        none = re_std::nullopt;
        D_TEST_REQUIRE(none == refers);

        // const is of the thing, not of the optional
        const optional<int&>  fixed(two);
        optional<const int&>  looks(fixed);
        *fixed = 20;
        D_TEST_REQUIRE(*looks == 20);
        D_TEST_REQUIRE((!std::is_constructible<optional<int&>,
                                               const int&>::value));

        // a copy of the thing, and what is made of it
        optional<int>  copies(fixed);
        optional<long> longs(fixed);
        D_TEST_REQUIRE(*copies == 20);
        D_TEST_REQUIRE(*longs == 20L);

        // no reference to what is gone at the end of the line
        D_TEST_REQUIRE((!std::is_constructible<optional<const int&>,
                                               int>::value));
        D_TEST_REQUIRE((!std::is_constructible<optional<const std::string&>,
                                               const char*>::value));
        D_TEST_REQUIRE((std::is_constructible<optional<const int&>,
                                              int&>::value));
        D_TEST_REQUIRE((std::is_trivially_copyable<optional<int&> >::value));
        D_TEST_REQUIRE(sizeof(optional<int&>) == sizeof(int*));

        return true;
    }

    /*
    tests_optional_range
      Its elements are the value, or none; an optional<T&>'s is what it refers
    to.
    */
    bool
    tests_optional_range()
    {
        optional<int> three(3);
        int           times = 0;

        for (int& element : three)
        {
            element = 4;
            ++times;
        }
        D_TEST_REQUIRE(times == 1);
        D_TEST_REQUIRE(*three == 4);

        const optional<int> none;
        for (int element : none)
        {
            times += element;
        }
        D_TEST_REQUIRE(times == 1);
        D_TEST_REQUIRE(none.begin() == none.end());

        std::vector<int> made(three.begin(), three.end());
        D_TEST_REQUIRE(made.size() == 1u);

        int            number = 5;
        optional<int&> refers(number);
        for (int& element : refers)
        {
            element = 6;
        }
        D_TEST_REQUIRE(number == 6);

        return true;
    }

    /*
    tests_optional_chained
      and_then, transform and or_else take what std's invoke does, and give what
    is moved from where the optional is.
    */
    bool
    tests_optional_chained()
    {
        const optional<point> at_four(point(4));
        D_TEST_REQUIRE(*at_four.transform(&point::x) == 4);
        D_TEST_REQUIRE(*at_four.transform(&point::twice) == 8);
        const optional<point> nowhere;
        D_TEST_REQUIRE(!nowhere.transform(&point::x).has_value());

        D_TEST_REQUIRE(*optional<int>(8).and_then(halved).and_then(halved) ==
                       2);
        D_TEST_REQUIRE(!optional<int>(6).and_then(halved)
                                        .and_then(halved).has_value());
        D_TEST_REQUIRE(*optional<int>().or_else(seven) == 7);

        typedef std::unique_ptr<int> owner;
        optional<owner> owns(owner(new int(9)));
        D_TEST_REQUIRE(**std::move(owns).transform(moved_out) == 9);
        D_TEST_REQUIRE(*owns == nullptr);

        // what gives a reference makes an optional of one
        point           place(5);
        optional<point&> refers(place);
        optional<int&>   number = refers.transform(number_of);
        *number = 50;
        D_TEST_REQUIRE(place.x == 50);

    #if RE_STD_LANG_IS_CPP17_OR_HIGHER
        // what cannot be moved is made where it stays
        const optional<unmoved> stays =
            optional<int>(3).transform([](int _number)
            {
                return unmoved(_number);
            });
        D_TEST_REQUIRE(stays->number == 3);
    #endif

        return true;
    }

    /*
    tests_optional_compared
      Compared where its value is, with an optional of another type, with a
    value and with nullopt, which comes before any.
    */
    bool
    tests_optional_compared()
    {
        const optional<int>  two(2);
        const optional<long> long_two(2L);
        const optional<int>  none;

        D_TEST_REQUIRE(two == long_two);
        D_TEST_REQUIRE(two == 2L);
        D_TEST_REQUIRE(3 > two);
        D_TEST_REQUIRE(none < two);
        D_TEST_REQUIRE(none == re_std::nullopt);
        D_TEST_REQUIRE(re_std::nullopt < two);
        D_TEST_REQUIRE(!(none != optional<int>()));

        const only_equal four = { 4 };
        D_TEST_REQUIRE(optional<only_equal>(four) == four);

    #if ( RE_STD_LANG_IS_CPP20_OR_HIGHER )
        D_TEST_REQUIRE((two <=> long_two) == 0);
        D_TEST_REQUIRE((none <=> two) < 0);
        D_TEST_REQUIRE((two <=> re_std::nullopt) > 0);
        D_TEST_REQUIRE((two <=> 3) < 0);
        D_TEST_REQUIRE(is_ordered<optional<int> >);
        D_TEST_REQUIRE(!is_ordered<optional<only_equal> >);
    #endif

        return true;
    }

    /*
    tests_optional_hashed
      The value's hash, where it has one.
    */
    bool
    tests_optional_hashed()
    {
        typedef re_std::hash<optional<int> > hash_type;

        D_TEST_REQUIRE(hash_type()(optional<int>(7)) == re_std::hash<int>()(7));
        D_TEST_REQUIRE(hash_type()(optional<int>()) ==
                       hash_type()(optional<int>()));
        D_TEST_REQUIRE((!std::is_default_constructible<
                            re_std::hash<optional<point> > >::value));

        // and what std was told how to hash
        const std::string text = "text";
        D_TEST_REQUIRE(re_std::hash<optional<std::string> >()(text) ==
                       std::hash<std::string>()(text));

        return true;
    }

    /*
    tests_optional_constant
      What is there in a constant expression, by the level.
    */
    bool
    tests_optional_constant()
    {
        constexpr optional<int> three(3);
        constexpr optional<int> none;
        static_assert(three.has_value(), "it has one");
        static_assert(*three == 3, "and that is 3");
        static_assert(none.value_or(4) == 4, "or 4");
        static_assert(three == 3, "compared");
        constexpr optional<int> copied(three);
        static_assert(copied.value() == 3, "copied");

    #if RE_STD_LANG_IS_CPP20_OR_HIGHER
        constexpr auto changes = []()
        {
            optional<unsigned> value;
            value = 5u;
            value.emplace(6u);
            optional<unsigned> other(value);
            other.reset();
            value.swap(other);
            for (unsigned& element : other)
            {
                ++element;
            }

            return ( (!value.has_value()) &&
                     (*other == 7u) );
        };
        static_assert(changes(), "changed there");
    #endif

        D_TEST_REQUIRE(copied == three);

        return true;
    }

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
        D_TEST_CASE(tests_optional_as_its_value,
                    "trivial, movable and copyable as its value is"),
        D_TEST_CASE(tests_optional_reference, "an optional of a reference"),
        D_TEST_CASE(tests_optional_range, "a range of one element or none"),
        D_TEST_CASE(tests_optional_chained, "and_then, transform and or_else"),
        D_TEST_CASE(tests_optional_compared, "compared where its value is"),
        D_TEST_CASE(tests_optional_hashed, "hashed where its value is"),
        D_TEST_CASE(tests_optional_constant, "in a constant expression")
    };
    static const struct dj_test_block_spec BLOCKS[] =
    {
        { "optional",
          "a value or none",
          CASES,
          sizeof(CASES) / sizeof(CASES[0]),
          D_NULLPTR,
          D_NULLPTR,
          D_NULLPTR,
          D_NULLPTR }
    };
    static const struct dj_test_module_spec MODULE =
    {
        "optional",
        "a value or none",
        BLOCKS,
        sizeof(BLOCKS) / sizeof(BLOCKS[0]),
        D_NULLPTR,
        D_NULLPTR
    };
    const struct dj_test_module_spec* modules[1] = { &MODULE };

    return d_test_run_modules(_argc,
                              _argv,
                              "re_std's optional",
                              modules,
                              1);
}
