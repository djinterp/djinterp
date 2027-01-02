/*******************************************************************************
* djinterp [re_std]                                            compare_tests.cpp
*
*   re_std's <compare>: the total order of the floating-point numbers, zeros,
* infinities and NaNs included, and the weak one; which way strong_order,
* weak_order and partial_order take for a type of one's own, with <=> and
* without; their fallbacks to == and <; is_eq and its kin; and
* compare_three_way, for pointers too.
*
*
* requires:  C++11 <--> C++26
* path:      /tests/re_std/cpp/compare/compare_tests.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.26
*                                                            revised: 2026.12.26
*******************************************************************************/
// std
#include <limits>       // std::numeric_limits
#include <type_traits>  // std::is_same
// djinterp
#include "../../../../inc/djinterp/cpp/djinterp.hpp"  // framework root
#include "../../../../inc/djinterp/modules/test/c/test_suite.h"  // D_TEST_*
// re_std
#include "../../../../inc/re_std/cpp/compare/compare"            // the module
#include "../../../../inc/re_std/cpp/functional/functional.hpp"  // ranges::less


NS_DJINTERP
NS_TESTING

namespace
{
    /*
    order_of
      The number an ordering stands for: -1, 0 or 1, and 2 for unordered.
    */
    template<typename Ordering>
    int
    order_of(
        Ordering _order
    )
    {
        return ( (_order < 0)
                 ? -1
                 : ( (_order == 0)
                     ? 0
                     : ( (_order > 0) ? 1 : 2 ) ) );
    }

    /*
    is_in_order
      Whether strong_order tells _values, in ascending order, apart as they
    stand, and weak_order never says the opposite.
    */
    template<typename Number,
             int      Count>
    bool
    is_in_order(
        const Number (&_values)[Count]
    )
    {
        for (int i = 0; i < Count; ++i)
        {
            for (int j = 0; j < Count; ++j)
            {
                const int wanted = ( (i > j) - (i < j) );
                const int strong =
                    order_of(re_std::strong_order(_values[i],
                                                  _values[j]));
                const int weak   =
                    order_of(re_std::weak_order(_values[i],
                                                _values[j]));

                if ( (strong != wanted) ||
                     ( (weak != wanted) && (weak != 0) ) )
                {
                    return false;
                }
            }
        }

        return true;
    }

    /*
    is_float_ordered
      The numbers of one type in the total order of IEEE 754: a NaN with its
    sign first, minus infinity, the finite numbers, with the two zeros apart,
    infinity, and a NaN again.
    */
    template<typename Number>
    bool
    is_float_ordered()
    {
        typedef std::numeric_limits<Number> limits;

        const Number values[] =
        {
            -limits::quiet_NaN(), -limits::infinity(), -(limits::max)(),
            Number(-1), -(limits::min)(), -limits::denorm_min(), -Number(0),
            Number(0), limits::denorm_min(), (limits::min)(), Number(1),
            (limits::max)(), limits::infinity(), limits::quiet_NaN()
        };

        return is_in_order(values);
    }

    /*
    tests_compare_floats
      strong_order gives float, double and long double their total order;
    weak_order takes the zeros for one, and the NaNs of one sign; partial_order
    knows no order with a NaN.
    */
    bool
    tests_compare_floats()
    {
        const double nan  = std::numeric_limits<double>::quiet_NaN();
        const double zero = 0.0;

        D_TEST_REQUIRE(is_float_ordered<float>());
        D_TEST_REQUIRE(is_float_ordered<double>());
        D_TEST_REQUIRE(is_float_ordered<long double>());

        D_TEST_REQUIRE( (re_std::strong_order(-zero, zero) < 0)  &&
                        (re_std::weak_order(-zero, zero) == 0)   &&
                        (re_std::partial_order(-zero, zero) == 0) );
        D_TEST_REQUIRE( (re_std::weak_order(nan, nan) == 0)  &&
                        (re_std::weak_order(-nan, nan) < 0)  &&
                        (re_std::weak_order(1.0, nan) < 0)   &&
                        (re_std::weak_order(-nan, -1.0) < 0) );
        D_TEST_REQUIRE( (order_of(re_std::partial_order(nan, nan)) == 2) &&
                        (order_of(re_std::partial_order(1.0, nan)) == 2) );

        return true;
    }

    // by_its_own
    //   struct: a number whose strong_order is its own: the larger comes first.
    struct by_its_own
    {
        int value;

        friend
        re_std::strong_ordering
        strong_order(
            const by_its_own& _left,
            const by_its_own& _right
        )
        {
            return re_std::strong_order(_right.value,
                                        _left.value);
        }
    };

    // old_number
    //   struct: a number that has == and <, and no <=>.
    struct old_number
    {
        int value;

        friend
        bool
        operator==(
            const old_number& _left,
            const old_number& _right
        )
        {
            return (_left.value == _right.value);
        }

        friend
        bool
        operator<(
            const old_number& _left,
            const old_number& _right
        )
        {
            return (_left.value < _right.value);
        }
    };

    // takes_strong_order
    //   trait: whether strong_order takes two of Type.
    template<typename Type,
             typename = void>
    struct takes_strong_order
        : std::false_type
    {};

    template<typename Type>
    struct takes_strong_order<
        Type,
        decltype(static_cast<void>(
            re_std::strong_order(*static_cast<Type*>(nullptr),
                                 *static_cast<Type*>(nullptr))))>
        : std::true_type
    {};

    /*
    tests_compare_ways
      The function a type has is asked first, and by weak_order and
    partial_order too, which are weaker; a type without <=> has no strong_order,
    and the fallback goes by its == and <.
    */
    bool
    tests_compare_ways()
    {
        const by_its_own one = { 1 };
        const by_its_own two = { 2 };
        const old_number old_one = { 1 };
        const old_number old_two = { 2 };

        D_TEST_REQUIRE( (re_std::strong_order(one, two) > 0)  &&
                        (re_std::weak_order(one, two) > 0)    &&
                        (re_std::partial_order(two, one) < 0) );
        D_TEST_REQUIRE( (std::is_same<
            decltype(re_std::weak_order(one, two)),
            re_std::weak_ordering>::value) );

        D_TEST_REQUIRE( (takes_strong_order<by_its_own>::value)  &&
                        (takes_strong_order<int>::value)         &&
                        (!takes_strong_order<old_number>::value) );

        D_TEST_REQUIRE(
            (re_std::compare_strong_order_fallback(old_one, old_two) < 0)   &&
            (re_std::compare_strong_order_fallback(old_two, old_two) == 0)  &&
            (re_std::compare_weak_order_fallback(old_two, old_one) > 0)     &&
            (re_std::compare_partial_order_fallback(old_one, old_two) < 0) );
        D_TEST_REQUIRE(
            (re_std::compare_strong_order_fallback(one, two) > 0));

        return true;
    }

    /*
    tests_compare_built_in
      Integers and pointers, of the same type and of one that converts.
    */
    bool
    tests_compare_built_in()
    {
        const int  numbers[2] = { 3, 3 };
        const int* first      = numbers;

        D_TEST_REQUIRE( (re_std::strong_order(1, 2) < 0)      &&
                        (re_std::strong_order(2, 2) == 0)     &&
                        (re_std::strong_order('b', 'a') > 0)  &&
                        (re_std::strong_order(first, first + 1) < 0) );
        D_TEST_REQUIRE( (std::is_same<
            decltype(re_std::strong_order(1, 2)),
            re_std::strong_ordering>::value) );

        return true;
    }

    /*
    tests_compare_named
      is_eq and its kin say in words what a comparison with 0 does, unordered
    included.
    */
    bool
    tests_compare_named()
    {
        using namespace re_std;

        const partial_ordering none = partial_ordering::unordered;

        D_TEST_REQUIRE( (is_eq(strong_ordering::equal))       &&
                        (is_neq(weak_ordering::less))         &&
                        (is_lt(strong_ordering::less))        &&
                        (is_lteq(weak_ordering::equivalent))  &&
                        (is_gt(partial_ordering::greater))    &&
                        (is_gteq(strong_ordering::equal)) );
        D_TEST_REQUIRE( (!is_eq(none))    &&
                        (is_neq(none))    &&
                        (!is_lt(none))    &&
                        (!is_lteq(none))  &&
                        (!is_gt(none))    &&
                        (!is_gteq(none)) );

        return true;
    }

#if RE_STD_LANG_IS_CPP20_OR_HIGHER

    // version
    //   struct: two numbers with the <=> that the compiler writes.
    struct version
    {
        int major_number;
        int minor_number;

        friend auto
        operator<=>(
            const version&,
            const version&
        ) = default;
    };

    // temperature
    //   struct: a double with the partial <=> that the compiler writes.
    struct temperature
    {
        double value;

        friend auto
        operator<=>(
            const temperature&,
            const temperature&
        ) = default;
    };

    // only_moved
    //   struct: what compares with an int, and cannot be copied.
    struct only_moved
    {
        int value;

        only_moved(
            int _value
        )
            : value(_value)
        {}

        only_moved(
            only_moved&&
        ) = default;

        friend auto
        operator<=>(
            const only_moved&,
            const only_moved&
        ) = default;
    };

    // constant expressions: the orders of floating-point numbers too
    static_assert(re_std::strong_order(-0.0, 0.0) < 0);
    static_assert(re_std::weak_order(-0.0f, 0.0f) == 0);
    static_assert(re_std::strong_order(1.0L, 2.0L) < 0);
    static_assert(re_std::is_lt(1 <=> 2));

    // what each of them takes
    static_assert(takes_strong_order<version>::value);
    static_assert(!takes_strong_order<temperature>::value);

    // two types that have a common one, though one of them cannot be copied
    static_assert(re_std::three_way_comparable_with<only_moved, int>);
    static_assert(re_std::equality_comparable_with<only_moved, int>);
    static_assert(re_std::totally_ordered_with<only_moved, int>);

    /*
    tests_compare_spaceship
      A type with <=> goes by it; compare_three_way takes any two that have it,
    and pointers by their address.
    */
    bool
    tests_compare_spaceship()
    {
        const version     old_one = { 1, 9 };
        const version     new_one = { 2, 0 };
        const temperature cold    = { -1.5 };
        const temperature warm    = { 21.0 };
        int               numbers[2];

        D_TEST_REQUIRE( (re_std::strong_order(old_one, new_one) < 0)  &&
                        (re_std::weak_order(old_one, old_one) == 0)   &&
                        (re_std::partial_order(cold, warm) < 0)       &&
                        (re_std::compare_partial_order_fallback(warm,
                                                                cold) > 0) );
        D_TEST_REQUIRE( (re_std::compare_three_way()(1, 2L) < 0)        &&
                        (re_std::compare_three_way()(cold, cold) == 0)  &&
                        (re_std::compare_three_way()(&numbers[1],
                                                     &numbers[0]) > 0) );
        D_TEST_REQUIRE( (re_std::ranges::less()(old_one, new_one)) &&
                        (!re_std::ranges::equal_to()(cold, warm)) );

        D_TEST_REQUIRE(only_moved(1) < only_moved(2));

        // std's concept says yes to what re_std's object is
        D_TEST_REQUIRE( (std::is_invocable<re_std::compare_three_way,
                                           int, long>::value) &&
                        (!std::is_invocable<re_std::compare_three_way,
                                            old_number, old_number>::value) );

        return true;
    }

#endif  // RE_STD_LANG_IS_CPP20_OR_HIGHER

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
        D_TEST_CASE(tests_compare_floats, "floating-point numbers"),
        D_TEST_CASE(tests_compare_ways, "which function is asked"),
        D_TEST_CASE(tests_compare_built_in, "integers and pointers"),
        D_TEST_CASE(tests_compare_named, "is_eq and its kin")
    #if RE_STD_LANG_IS_CPP20_OR_HIGHER
        ,
        D_TEST_CASE(tests_compare_spaceship, "types with <=>")
    #endif
    };
    static const struct dj_test_block_spec BLOCKS[] =
    {
        { "compare",
          "the orders of two values",
          CASES,
          sizeof(CASES) / sizeof(CASES[0]),
          D_NULLPTR,
          D_NULLPTR,
          D_NULLPTR,
          D_NULLPTR }
    };
    static const struct dj_test_module_spec MODULE =
    {
        "compare",
        "the orders of two values",
        BLOCKS,
        sizeof(BLOCKS) / sizeof(BLOCKS[0]),
        D_NULLPTR,
        D_NULLPTR
    };
    const struct dj_test_module_spec* modules[1] = { &MODULE };

    return d_test_run_modules(_argc,
                              _argv,
                              "re_std's compare",
                              modules,
                              1);
}
