/*******************************************************************************
* djinterp [re_std]                                            utility_tests.cpp
*
*   re_std's <utility>, with nothing of re_std included but its umbrella: each
* thing that std's header has is used here once, so that one the umbrella does
* not bring in is missed. Until 2026-12-25 it left out move_if_noexcept, the
* making of an index_sequence, a pair's get and <=>, and the tags.
*
*
* requires:  C++98 <--> C++26
* path:      /tests/re_std/cpp/utility/utility_tests.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.26
*******************************************************************************/
// std
#include <cstddef>  // std::size_t
// djinterp
#include "../../../../inc/djinterp/cpp/djinterp.hpp"  // framework root
#include "../../../../inc/djinterp/modules/test/c/test_suite.h"  // D_TEST_*
// re_std
#include "../../../../inc/re_std/cpp/utility/utility.hpp"  // the module


NS_DJINTERP
NS_TESTING

namespace
{
    using re_std::pair;

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

    // is_type
    //   trait: true if the two are one type.
    template<typename First,
             typename Second>
    struct is_type
    {
        static const bool value = false;
    };

    // is_type<Type, Type>
    //   struct: they are.
    template<typename Type>
    struct is_type<Type, Type>
    {
        static const bool value = true;
    };

    // copied
    //   struct: an object whose move may throw, and that can be copied.
    struct copied
    {
        copied()
        {
        }

        copied(const copied&)
        {
        }

        copied(copied&&) noexcept(false)
        {
        }
    };

    // moved
    //   struct: an object that can only be moved, though that may throw.
    struct moved
    {
        moved()
        {
        }

        moved(moved&&) noexcept(false)
        {
        }
    };

    // letter
    //   enum: a type with an underlying one.
    enum class letter : unsigned char
    {
        a = 1,
        z = 26
    };

    // sum_of
    //   function: the sum of the numbers in a sequence.
    template<std::size_t... Indices>
    std::size_t sum_of(
        re_std::index_sequence<Indices...>
    )
    {
        const std::size_t numbers[] = { Indices..., 0 };
        std::size_t       sum       = 0;

        for (const std::size_t number : numbers)
        {
            sum += number;
        }

        return sum;
    }

    // passed_on
    //   function: 1 for what may be moved from, and 0 for what may not.
    int passed_on(int&)
    {
        return 0;
    }

    int passed_on(int&&)
    {
        return 1;
    }

    // pass_on
    //   function: gives passed_on what it was given, as it was given.
    template<typename Type>
    int pass_on(
        Type&& _value
    )
    {
        return passed_on(re_std::forward<Type>(_value));
    }

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER

    /*
    tests_utility_pairs
      Two values and two arrays change places; a pair is made, compared and
    swapped.
    */
    bool
    tests_utility_pairs()
    {
        int a         = 1;
        int b         = 2;
        int numbers[] = { 1, 2, 3 };
        int others[]  = { 4, 5, 6 };

        re_std::swap(a, b);
        re_std::swap(numbers, others);
        D_TEST_REQUIRE( (a == 2) && (b == 1) );
        D_TEST_REQUIRE( (numbers[2] == 6) && (others[0] == 1) );

        const pair<int, char> made(1, 'a');
        const pair<int, char> same(made);
        pair<int, char>       later(re_std::make_pair(1, 'b'));
        pair<int, char>       other;

        D_TEST_REQUIRE( (made == same) && (made != later) );
        D_TEST_REQUIRE( (made < later) && (made <= later) );
        D_TEST_REQUIRE( (later > made) && (later >= made) );
        re_std::swap(later, other);
        D_TEST_REQUIRE( (later.first == 0) && (other.second == 'b') );

        return true;
    }

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

    /*
    tests_utility_moving
      Values are passed on, taken and seen as const, each as it should be.
    */
    bool
    tests_utility_moving()
    {
        int    value = 1;
        copied can_be_copied;
        moved  can_be_moved;

        D_TEST_REQUIRE( (pass_on(value) == 0) && (pass_on(7) == 1) );
        D_TEST_REQUIRE(pass_on(re_std::move(value)) == 1);
        D_TEST_REQUIRE(re_std::exchange(value, 5) == 1);
        D_TEST_REQUIRE(re_std::as_const(value) == 5);
        D_TEST_REQUIRE(re_std::move_if_noexcept(value) == 5);
        D_TEST_REQUIRE(
            (is_type<decltype(re_std::as_const(value)), const int&>::value));
        D_TEST_REQUIRE(
            (is_type<decltype(re_std::declval<int>()), int&&>::value));

        // what may throw while it moves is copied, if it can be
        D_TEST_REQUIRE(
            (is_type<decltype(re_std::move_if_noexcept(value)), int&&>::value));
        D_TEST_REQUIRE(
            (is_type<decltype(re_std::move_if_noexcept(can_be_copied)),
                     const copied&>::value));
        D_TEST_REQUIRE(
            (is_type<decltype(re_std::move_if_noexcept(can_be_moved)),
                     moved&&>::value));

        // exchange takes braces for a value, and says when it throws nothing
        int* place = &value;

        D_TEST_REQUIRE( (re_std::exchange(place, {}) == &value) && (!place) );
        D_TEST_REQUIRE( (noexcept(re_std::exchange(value, 1))) &&
                        (!noexcept(re_std::exchange(can_be_copied,
                                                    can_be_copied))) );

        // a value as const and as movable as another type is
        D_TEST_REQUIRE(
            (is_type<decltype(re_std::forward_like<const char&>(value)),
                     const int&>::value));
        D_TEST_REQUIRE(
            (is_type<decltype(re_std::forward_like<char>(value)),
                     int&&>::value));

        return true;
    }

    /*
    tests_utility_numbers
      Integers are compared by what they are worth, whatever their sign.
    */
    bool
    tests_utility_numbers()
    {
        D_TEST_REQUIRE( (re_std::cmp_less(-1, 0u)) &&
                        (!re_std::cmp_greater(-1, 0u)) );
        D_TEST_REQUIRE( (re_std::cmp_less_equal(-1, 0u)) &&
                        (!re_std::cmp_greater_equal(-1, 0u)) );
        D_TEST_REQUIRE( (!re_std::cmp_equal(-1, ~0u)) &&
                        (re_std::cmp_not_equal(-1, ~0u)) );
        D_TEST_REQUIRE( (!re_std::in_range<unsigned char>(256)) &&
                        (re_std::in_range<unsigned char>(255)) );
        D_TEST_REQUIRE( (!re_std::in_range<unsigned long>(-1L))  &&
                        (re_std::in_range<long>(0ul))            &&
                        (!re_std::in_range<long>(~0ul)) );
        D_TEST_REQUIRE(re_std::to_underlying(letter::z) == 26);
        D_TEST_REQUIRE(
            (is_type<decltype(re_std::to_underlying(letter::a)),
                     unsigned char>::value));

        return true;
    }

    /*
    tests_utility_sequences
      Numbers in a type, given and made.
    */
    bool
    tests_utility_sequences()
    {
        typedef re_std::integer_sequence<int, 7, 8>        Numbers;
        typedef re_std::index_sequence_for<int, char, int> Three;

        D_TEST_REQUIRE(Numbers::size() == 2);
        D_TEST_REQUIRE(sum_of(re_std::index_sequence<2, 5>()) == 7);
        D_TEST_REQUIRE(sum_of(re_std::make_index_sequence<10>()) == 45);
        D_TEST_REQUIRE(sum_of(Three()) == 3);
        D_TEST_REQUIRE(
            (is_type<re_std::make_integer_sequence<int, 3>,
                     re_std::integer_sequence<int, 0, 1, 2> >::value));

        return true;
    }

    /*
    tests_utility_pair_as_tuple
      A pair is asked for its elements by number and by type, and compared.
    */
    bool
    tests_utility_pair_as_tuple()
    {
        typedef pair<int, char> Pair;

        Pair        made(1, 'a');
        const Pair& seen = made;

        re_std::get<0>(made) = 3;
        D_TEST_REQUIRE( (re_std::get<0>(seen) == 3) &&
                        (re_std::get<1>(seen) == 'a') );
        D_TEST_REQUIRE(re_std::get<1>(re_std::move(made)) == 'a');
        D_TEST_REQUIRE(re_std::tuple_size<Pair>::value == 2);
        D_TEST_REQUIRE(
            (is_type<re_std::tuple_element<0, Pair>::type, int>::value));
        D_TEST_REQUIRE(
            (is_type<re_std::tuple_element<1, Pair>::type, char>::value));

        #if RE_STD_LANG_IS_CPP14_OR_HIGHER
            D_TEST_REQUIRE( (re_std::get<int>(seen) == 3) &&
                            (re_std::get<char>(seen) == 'a') );
        #endif

        #if RE_STD_LANG_IS_CPP20_OR_HIGHER
            D_TEST_REQUIRE( ((made <=> Pair(3, 'b')) < 0) &&
                            ((made <=> Pair(2, 'b')) > 0) );
            D_TEST_REQUIRE((made <=> seen) == 0);
        #endif

        return true;
    }

    /*
    tests_utility_tags
      The types that say how a value is to be made, the one with a single value,
    and the object that takes any.
    */
    bool
    tests_utility_tags()
    {
        const re_std::piecewise_construct_t pieces(re_std::piecewise_construct);
        const re_std::in_place_t            whole(re_std::in_place);
        const re_std::in_place_type_t<int>  of_type{};
        const re_std::in_place_index_t<3>   by_index{};
        const re_std::monostate             only{};

        (void)pieces;
        (void)whole;
        (void)of_type;
        (void)by_index;

        D_TEST_REQUIRE( (only == re_std::monostate()) &&
                        (!(only < re_std::monostate())) );

        // it takes whatever it is given
        re_std::ignore = 3;
        re_std::ignore = "nothing";

        #if RE_STD_LANG_IS_CPP14_OR_HIGHER
            D_TEST_REQUIRE(
                (is_type<decltype(re_std::in_place_type<int>),
                         const re_std::in_place_type_t<int> >::value));
            D_TEST_REQUIRE(
                (is_type<decltype(re_std::in_place_index<3>),
                         const re_std::in_place_index_t<3> >::value));
        #endif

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

    static const struct dj_test_case_spec EVERY[] =
    {
        D_TEST_CASE(tests_utility_pairs, "swap, pair and make_pair")
    };
    #if RE_STD_LANG_IS_CPP11_OR_HIGHER
        static const struct dj_test_case_spec LATER[] =
        {
            D_TEST_CASE(tests_utility_moving, "values passed on"),
            D_TEST_CASE(tests_utility_numbers, "integers of either sign"),
            D_TEST_CASE(tests_utility_sequences, "numbers in a type"),
            D_TEST_CASE(tests_utility_pair_as_tuple, "a pair as a tuple"),
            D_TEST_CASE(tests_utility_tags, "tags, monostate, ignore")
        };
    #endif
    static const struct dj_test_block_spec BLOCKS[] =
    {
        { "every",
          "what is there at every level",
          EVERY,
          sizeof(EVERY) / sizeof(EVERY[0]),
          D_NULLPTR,
          D_NULLPTR,
          D_NULLPTR,
          D_NULLPTR }
    #if RE_STD_LANG_IS_CPP11_OR_HIGHER
        ,
        { "later",
          "what C++11 adds",
          LATER,
          sizeof(LATER) / sizeof(LATER[0]),
          D_NULLPTR,
          D_NULLPTR,
          D_NULLPTR,
          D_NULLPTR }
    #endif
    };
    static const struct dj_test_module_spec MODULE =
    {
        "utility",
        "the umbrella by itself",
        BLOCKS,
        sizeof(BLOCKS) / sizeof(BLOCKS[0]),
        D_NULLPTR,
        D_NULLPTR
    };
    const struct dj_test_module_spec* modules[1] = { &MODULE };

    return d_test_run_modules(_argc,
                              _argv,
                              "re_std's <utility>",
                              modules,
                              1);
}
