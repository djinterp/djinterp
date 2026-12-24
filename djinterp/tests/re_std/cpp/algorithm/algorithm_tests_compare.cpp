/*******************************************************************************
* djinterp [re_std]                                  algorithm_tests_compare.cpp
*
* re_std's tuples by the type of an element, and what its types' order is: from
* C++11 by == and <, and from C++20 by <=>, whose result is one of std's
* categories, since the built-in <=> gives those.
*
*
* requires:  C++98 <--> C++23
* path:      /tests/re_std/cpp/algorithm/algorithm_tests_compare.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.22
*                                                            revised: 2026.12.22
*******************************************************************************/

#include "./algorithm_tests.hpp"  // corresponding header
#if D_ENV_LANG_IS_CPP11_OR_HIGHER
    // std
    #include <limits>       // std::numeric_limits, for a NaN
    #include <string>       // std::string
    #include <type_traits>  // std::is_same
    #include <typeinfo>     // typeid
    // re_std
    #include "../../../../inc/re_std/cpp/array/array.hpp"
    #include "../../../../inc/re_std/cpp/array/array_compare.hpp"
    #include "../../../../inc/re_std/cpp/array/array_compare_three_way.hpp"
    #include "../../../../inc/re_std/cpp/chrono/duration_compare_three_way.hpp"
    #include "../../../../inc/re_std/cpp/chrono/duration_typedefs.hpp"
    #include "../../../../inc/re_std/cpp/compare/partial_order.hpp"
    #include "../../../../inc/re_std/cpp/compare/strong_order.hpp"
    #include "../../../../inc/re_std/cpp/compare/three_way_comparable.hpp"
    #include "../../../../inc/re_std/cpp/compare/weak_order.hpp"
    #include "../../../../inc/re_std/cpp/optional/optional.hpp"
    #include "../../../../inc/re_std/cpp/optional/optional_three_way.hpp"
    #include "../../../../inc/re_std/cpp/string_view/string_view_compare.hpp"
    #include "../../../../inc/re_std/cpp/string_view/string_view_typedefs.hpp"
    #include "../../../../inc/re_std/cpp/tuple/tuple.hpp"
    #include "../../../../inc/re_std/cpp/tuple/tuple_compare.hpp"
    #include "../../../../inc/re_std/cpp/tuple/tuple_compare_three_way.hpp"
    #include "../../../../inc/re_std/cpp/tuple/tuple_get.hpp"
    #include "../../../../inc/re_std/cpp/typeindex/type_index.hpp"
    #include "../../../../inc/re_std/cpp/utility/pair.hpp"
    #include "../../../../inc/re_std/cpp/utility/pair_compare_three_way.hpp"
    #include "../../../../inc/re_std/cpp/variant/variant.hpp"
    #include "../../../../inc/re_std/cpp/variant/variant_three_way.hpp"
#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER


NS_DJINTERP
NS_TESTING

#if D_ENV_LANG_IS_CPP14_OR_HIGHER
/*
tests_tuple_get_by_type
  get<T> of a tuple, from C++14.
  Tests the following:
  - the element of the type asked, wherever it is, to read and to write
  - of a const tuple, and of an rvalue, which moves
*/
bool
tests_tuple_get_by_type()
{
    re_std::tuple<int, std::string, double> all(1, "two", 3.0);
    const re_std::tuple<int, long>          fixed(4, 5L);

    re_std::get<int>(all) = 7;
    D_TEST_REQUIRE( (re_std::get<0>(all) == 7)                &&
                    (re_std::get<std::string>(all) == "two")  &&
                    (re_std::get<double>(all) == 3.0)         &&
                    (re_std::get<long>(fixed) == 5L) );

    const std::string taken =
        re_std::get<std::string>(static_cast<re_std::tuple<
                                     int, std::string, double>&&>(all));

    D_TEST_REQUIRE(taken == "two");

    return true;
}
#else
/*
tests_tuple_get_by_type
  Skipped below C++14, where neither std nor re_std has it.
*/
bool
tests_tuple_get_by_type()
{
    D_TEST_SKIP("get<T> is from C++14");
}
#endif  // D_ENV_LANG_IS_CPP14_OR_HIGHER

#if D_ENV_LANG_IS_CPP11_OR_HIGHER
/*
tests_tuple_order
  The order of pairs, tuples and arrays, from C++11.
  Tests the following:
  - the first elements that differ decide, by < and by each of the others
  - an element with a < and no <=> orders too, at C++20 as below it
  - from C++20, a NaN is unordered, and the category is the weakest of the
    elements'
*/
bool
tests_tuple_order()
{
    typedef re_std::tuple<int, std::string> words_type;

    const words_type a(1, "x");
    const words_type b(1, "y");

    D_TEST_REQUIRE( (a < b)     &&
                    (!(b < a))  &&
                    (b > a)     &&
                    (a <= b)    &&
                    (b >= a)    &&
                    (a != b)    &&
                    (a == words_type(1, "x")) );

    // DElement was written with < and == alone
    const re_std::tuple<DElement, int> older_a(DElement(1, 0), 2);
    const re_std::tuple<DElement, int> older_b(DElement(1, 9), 3);

    D_TEST_REQUIRE( (older_a < older_b) &&
                    (!(older_b < older_a)) );

    const re_std::pair<DElement, int> pair_a(DElement(2, 0), 1);
    const re_std::pair<DElement, int> pair_b(DElement(1, 0), 5);

    D_TEST_REQUIRE( (pair_b < pair_a) &&
                    (!(pair_a < pair_b)) );

    const re_std::array<int, 3> array_a = { { 1, 2, 3 } };
    const re_std::array<int, 3> array_b = { { 1, 2, 4 } };

    D_TEST_REQUIRE( (array_a < array_b) &&
                    (array_a != array_b) );

#if D_ENV_LANG_IS_CPP20_OR_HIGHER
    const double                     nan =
        std::numeric_limits<double>::quiet_NaN();
    const re_std::tuple<int, double> real(1, 1.0);
    const re_std::tuple<int, double> unreal(1, nan);

    D_TEST_REQUIRE( ((a <=> b) < 0)              &&
                    ((older_a <=> older_b) < 0)  &&
                    ((pair_a <=> pair_b) > 0)    &&
                    ((array_a <=> array_b) < 0)  &&
                    ((real <=> unreal) == std::partial_ordering::unordered) );
    D_TEST_REQUIRE((std::is_same<decltype(a <=> b),
                                 std::strong_ordering>::value));
    D_TEST_REQUIRE((std::is_same<decltype(older_a <=> older_b),
                                 std::weak_ordering>::value));
    D_TEST_REQUIRE((std::is_same<decltype(real <=> unreal),
                                 std::partial_ordering>::value));
#endif

    return true;
}
#else
/*
tests_tuple_order
  Skipped below C++11, where re_std has no tuple.
*/
bool
tests_tuple_order()
{
    D_TEST_SKIP("the types are from C++11");
}
#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER

#if D_ENV_LANG_IS_CPP20_OR_HIGHER
/*
tests_order_categories
  What <=> gives for the rest of re_std's types, from C++20.
  Tests the following:
  - re_std's three categories are std's
  - optionals, variants, durations, type indices and string views, each way
  - strong_order, weak_order and partial_order of built-in values
*/
bool
tests_order_categories()
{
    D_TEST_REQUIRE((std::is_same<re_std::strong_ordering,
                                 std::strong_ordering>::value));
    D_TEST_REQUIRE((std::is_same<re_std::weak_ordering,
                                 std::weak_ordering>::value));
    D_TEST_REQUIRE((std::is_same<re_std::partial_ordering,
                                 std::partial_ordering>::value));
    D_TEST_REQUIRE((re_std::three_way_comparable<int>));

    const re_std::optional<int> one(1);
    const re_std::optional<int> two(2);
    const re_std::optional<int> none;

    D_TEST_REQUIRE( ((one <=> two) < 0)   &&
                    ((none <=> one) < 0)  &&
                    ((two <=> 1) > 0)     &&
                    (none < one) );

    const re_std::variant<int, std::string> number(5);
    const re_std::variant<int, std::string> larger(6);
    const re_std::variant<int, std::string> word(std::string("a"));

    D_TEST_REQUIRE( ((number <=> larger) < 0)  &&
                    ((word <=> larger) > 0)    &&
                    ((word <=> word) == 0) );

    const re_std::chrono::seconds soon(1);
    const re_std::chrono::seconds later(2);

    D_TEST_REQUIRE( ((soon <=> later) < 0) &&
                    (soon < later) );

    const re_std::type_index int_a(typeid(int));
    const re_std::type_index int_b(typeid(int));

    D_TEST_REQUIRE((int_a <=> int_b) == 0);
    D_TEST_REQUIRE((re_std::string_view("ab") <=>
                    re_std::string_view("b")) < 0);
    D_TEST_REQUIRE( (re_std::strong_order(1, 2) < 0)  &&
                    (re_std::weak_order(2, 1) > 0)    &&
                    (re_std::partial_order(1.0, 1.0) == 0) );

    return true;
}
#else
/*
tests_order_categories
  Skipped below C++20, where the language has no <=>.
*/
bool
tests_order_categories()
{
    D_TEST_SKIP("<=> is from C++20");
}
#endif  // D_ENV_LANG_IS_CPP20_OR_HIGHER

NS_END  // testing
NS_END  // djinterp
