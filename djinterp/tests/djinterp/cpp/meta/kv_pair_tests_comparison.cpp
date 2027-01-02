/*******************************************************************************
* djinterp [meta]                                   kv_pair_tests_comparison.cpp
*
*   Comparison tests: DKvPair's equality and inequality read the key and the
* value, key_eq and the ordering the key alone; all are constexpr, and they
* hold for string keys.
*
*
* requires:  C++20
* path:      /tests/djinterp/cpp/meta/kv_pair_tests_comparison.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.07.25
*                                                            revised: 2026.12.29
*******************************************************************************/

// std
#include <string>  // std::string
// djinterp
#include "../../../../inc/djinterp/cpp/djinterp.hpp"  // framework root
#include "kv_pair_tests.hpp"  // the suite's declarations


NS_DJINTERP
NS_TESTING

/*
tests_comparison_equality_is_key_and_value
  operator== consults the key and the value.
  Tests the following:
  - two pairs with the same key and the same value are equal
  - two pairs with the same key but different values are not equal
  - two pairs with different keys are not equal, even with one value
  - equality is reflexive
*/
bool
tests_comparison_equality_is_key_and_value()
{
    D_KV_CHECK((ii(1,
                   100) == ii(1,
                              100)));         // same key, same value
    D_KV_CHECK(!(ii(1,
                    100) == ii(1,
                               999)));        // same key, other value
    D_KV_CHECK(!(ii(1,
                    100) == ii(2,
                               100)));        // other key, same value

    // reflexive
    ii p(5,
         5);
    D_KV_CHECK((p == p));

    return true;
}

/*
tests_comparison_inequality_is_its_negation
  operator!= is the negation of operator==.
  Tests the following:
  - pairs with different keys are unequal
  - pairs with the same key but different values are unequal
  - pairs with the same key and value are not unequal
  - != always disagrees with == on the same operands
*/
bool
tests_comparison_inequality_is_its_negation()
{
    D_KV_CHECK((ii(1,
                   0) != ii(2,
                            0)));             // other key
    D_KV_CHECK((ii(1,
                   100) != ii(1,
                              999)));         // same key, other value
    D_KV_CHECK(!(ii(1,
                    1) != ii(1,
                             1)));            // identical

    // != is the negation of ==
    D_KV_CHECK((ii(1,
                   100) != ii(2,
                              100)) == !(ii(1,
                                            100) == ii(2,
                                                       100)));
    D_KV_CHECK((ii(1,
                   100) != ii(1,
                              999)) == !(ii(1,
                                            100) == ii(1,
                                                       999)));

    return true;
}

/*
tests_comparison_key_eq_is_key_only
  key_eq consults the key alone, as C's d_option_key_eq does.
  Tests the following:
  - two pairs with the same key are key-equal whatever their values
  - two pairs with different keys are not key-equal, even with one value
  - key_eq holds where == does, and also where only the values differ
*/
bool
tests_comparison_key_eq_is_key_only()
{
    D_KV_CHECK((ii(1,
                   100).key_eq(ii(1,
                                  100))));
    D_KV_CHECK((ii(1,
                   100).key_eq(ii(1,
                                  999))));
    D_KV_CHECK(!(ii(1,
                    100).key_eq(ii(2,
                                   100))));

    // where == holds, key_eq holds; the converse fails on the values
    D_KV_CHECK( (ii(3,
                    3) == ii(3,
                             3)) &&
                (ii(3,
                    3).key_eq(ii(3,
                                 3))) );
    D_KV_CHECK( (ii(3,
                    3).key_eq(ii(3,
                                 4))) &&
                (!(ii(3,
                      3) == ii(3,
                               4))) );

    return true;
}

/*
tests_comparison_ordering_is_by_key
  operator< orders by key.
  Tests the following:
  - a smaller key is less than a larger key
  - the larger key is not less than the smaller
  - equal keys are not less than one another (irreflexive on equal keys)
  - the ordering ignores the values
*/
bool
tests_comparison_ordering_is_by_key()
{
    D_KV_CHECK((ii(1,
                   0) < ii(2,
                           0)));              // smaller key is less
    D_KV_CHECK(!(ii(2,
                    0) < ii(1,
                            0)));             // larger key is not less

    // equal keys: neither is less than the other
    D_KV_CHECK(!(ii(3,
                    0) < ii(3,
                            9)));
    D_KV_CHECK(!(ii(3,
                    9) < ii(3,
                            0)));

    // ordering ignores values: a smaller key with a huge value is still less
    D_KV_CHECK((ii(1,
                   9999) < ii(2,
                              -9999)));

    return true;
}

/*
tests_comparison_value_moves_equality_not_order
  Varying only the value changes equality and leaves the order alone.
  Tests the following:
  - with the key held, == holds for the one equal value and no other
  - != is its negation throughout
  - key_eq holds for every value
  - < is invariant in the value, against an equal key and a smaller one
*/
bool
tests_comparison_value_moves_equality_not_order()
{
    ii ref(5,
           0);

    for (int v = -3; v <= 3; ++v)
    {
        D_KV_CHECK(((ii(5,
                        v) == ref) == (v == 0)));
        D_KV_CHECK(((ii(5,
                        v) != ref) == (v != 0)));
        D_KV_CHECK((ii(5,
                       v).key_eq(ref)));
        D_KV_CHECK(!(ii(5,
                        v) < ref));  // equal keys: not less
        D_KV_CHECK(!(ref < ii(5,
                              v)));
    }

    // against a smaller key, the value does not matter
    ii low(4,
           0);
    for (int v = -3; v <= 3; ++v)
    {
        D_KV_CHECK((low < ii(5,
                             v)));
        D_KV_CHECK(!(ii(5,
                        v) < low));
    }

    return true;
}

/*
tests_comparison_operators_are_constexpr
  ==, !=, key_eq and < are usable in constant expressions.
  Tests the following:
  - a constexpr equality result is available, and false on another value
  - a constexpr inequality result is available
  - a constexpr key_eq result is available
  - a constexpr ordering result is available
*/
bool
tests_comparison_operators_are_constexpr()
{
    constexpr ii a(1,
                   100);
    constexpr ii b(1,
                   999);
    constexpr ii c(2,
                   0);

    constexpr bool eq = (a == a);      // the same pair: true
    constexpr bool ne = (a != b);      // another value: true
    constexpr bool ke = a.key_eq(b);   // one key: true
    constexpr bool lt = (a < c);       // 1 < 2: true

    D_STATIC_ASSERT(eq,
                    "equality is constexpr and true");
    D_STATIC_ASSERT(ne,
                    "inequality on the value is constexpr and true");
    D_STATIC_ASSERT(ke,
                    "key equality is constexpr and true");
    D_STATIC_ASSERT(lt,
                    "key ordering is constexpr and true");

    D_KV_CHECK(eq);
    D_KV_CHECK(ne);
    D_KV_CHECK(ke);
    D_KV_CHECK(lt);

    return true;
}

/*
tests_comparison_with_string_keys
  The comparisons work for a non-trivial key type.
  Tests the following:
  - equal string keys with different values are key-equal and not equal
  - different string keys are unequal
  - ordering follows the string key
  - the value type is free to differ (int values here)
*/
bool
tests_comparison_with_string_keys()
{
    using si = DKvPair<std::string, int>;

    D_KV_CHECK(!(si("k",
                    1) == si("k",
                             2)));  // same key, other value
    D_KV_CHECK((si("k",
                   1).key_eq(si("k",
                                2))));
    D_KV_CHECK((si("k",
                   1) == si("k",
                            1)));
    D_KV_CHECK((si("a",
                   0) != si("b",
                            0)));               // other key
    D_KV_CHECK((si("a",
                   0) < si("b",
                           0)));                // "a" < "b"
    D_KV_CHECK(!(si("b",
                    0) < si("a",
                            0)));

    // equal keys are not less than one another regardless of value
    D_KV_CHECK(!(si("k",
                    1) < si("k",
                            2)));

    return true;
}

NS_END  // testing
NS_END  // djinterp
