/*******************************************************************************
* djinterp [functional]                              semigroup_tests_mappend.cpp
*
*
* requires:  C++20
* path:      /tests/djinterp/cpp/functional/semigroup_tests_mappend.cpp
* link(s):   TBA
* author(s): TBA                                             created: 2026.07.11
*                                                            revised: 2026.12.29
*******************************************************************************/
// djinterp [test]  semigroup_tests_mappend.cpp
//   Section 2 - mappend, the associative combine.

// std
#include <string>       // std::string
#include <type_traits>  // std::is_same, std::declval
#include <utility>      // std::declval
// djinterp
#include "../../../../inc/djinterp/cpp/djinterp.hpp"  // framework root
#include "semigroup_tests.hpp"  // the suite's declarations


NS_DJINTERP
NS_TESTING

/*
tests_mappend_dispatch
  mappend routes to each instance's combine.
  Tests the following:
  - addition, concatenation, max, and left-projection each behave as defined
*/
bool
tests_mappend_dispatch()
{
    bool ok = true;

    ok = ( (ok) &&
           (mappend(DSgSum{2},
                    DSgSum{3}).m_v == 5) );
    ok = ( (ok) &&
           (mappend(DSgString{"a"},
                    DSgString{"b"}).m_s ==
            std::string("ab")) );
    ok = ( (ok) &&
           (mappend(DSgMax{3},
                    DSgMax{7}).m_v == 7) );
    ok = ( (ok) &&
           (mappend(DSgFirst{4},
                    DSgFirst{9}).m_v == 4) );

    return ok;
}

/*
tests_mappend_associativity
  The defining law: mappend(a, mappend(b, c)) == mappend(mappend(a, b), c),
  checked across instances - including the non-commutative ones, where the law
  is the substantive claim.
  Tests the following:
  - associativity holds for concatenation, addition, max, projection, modular
*/
bool
tests_mappend_associativity()
{
    bool ok = true;

    // concatenation.
    {
        DSgString a{"x"}, b{"y"}, c{"z"};
        ok = ( (ok) &&
               (mappend(mappend(a,
                                b),
                        c) == mappend(a,
                                      mappend(b,
                                              c))) );
    }
    // addition.
    {
        DSgSum a{2}, b{3}, c{4};
        ok = ( (ok) &&
               (mappend(mappend(a,
                                b),
                        c) == mappend(a,
                                      mappend(b,
                                              c))) );
    }
    // max.
    {
        DSgMax a{3}, b{7}, c{5};
        ok = ( (ok) &&
               (mappend(mappend(a,
                                b),
                        c) == mappend(a,
                                      mappend(b,
                                              c))) );
    }
    // left projection.
    {
        DSgFirst a{1}, b{2}, c{3};
        ok = ( (ok) &&
               (mappend(mappend(a,
                                b),
                        c) == mappend(a,
                                      mappend(b,
                                              c))) );
    }
    // modular family.
    {
        z3 a{2}, b{1}, c{2};
        ok = ( (ok) &&
               (mappend(mappend(a,
                                b),
                        c) == mappend(a,
                                      mappend(b,
                                              c))) );
    }

    return ok;
}

/*
tests_mappend_order_preserved
  mappend passes its operands to combine in order - so on a non-commutative
  instance the two orderings differ, and the left-to-right result is the one
  produced.
  Tests the following:
  - concatenation yields "ab", not "ba"
  - left projection returns the first operand, not the second
  - both are order-sensitive (a<>b != b<>a)
*/
bool
tests_mappend_order_preserved()
{
    bool ok = true;

    ok = ( (ok) &&
           (mappend(DSgString{"a"},
                    DSgString{"b"}).m_s ==
            std::string("ab")) );
    ok = ( (ok) &&
           (mappend(DSgString{"a"},
                    DSgString{"b"}).m_s !=
            mappend(DSgString{"b"},
                    DSgString{"a"}).m_s) );

    ok = ( (ok) &&
           (mappend(DSgFirst{4},
                    DSgFirst{9}).m_v == 4) );
    ok = ( (ok) &&
           (mappend(DSgFirst{4},
                    DSgFirst{9}).m_v !=
            mappend(DSgFirst{9},
                    DSgFirst{4}).m_v) );

    return ok;
}

/*
tests_mappend_idempotent_max
  The max instance is idempotent: combining a value with itself returns it.
  Tests the following:
  - mappend(a, a) == a for several values
*/
bool
tests_mappend_idempotent_max()
{
    bool ok = true;

    ok = ( (ok) &&
           (mappend(DSgMax{5},
                    DSgMax{5}).m_v == 5) );
    ok = ( (ok) &&
           (mappend(DSgMax{0},
                    DSgMax{0}).m_v == 0) );
    ok = ( (ok) &&
           (mappend(DSgMax{-3},
                    DSgMax{-3}).m_v == -3) );

    return ok;
}

/*
tests_mappend_constexpr
  mappend folds inside a constant expression whenever the instance's combine is
  constexpr over a literal type - the header's conditional-constexpr contract.
  Tests the following:
  - each constexpr instance combines within static_assert
*/
bool
tests_mappend_constexpr()
{
    D_STATIC_ASSERT(mappend(DSgSum{2},
                            DSgSum{3}) == DSgSum{5},
                    "sum");
    D_STATIC_ASSERT(mappend(DSgMax{3},
                            DSgMax{7}) == DSgMax{7},
                    "max");
    D_STATIC_ASSERT(mappend(DSgFirst{4},
                            DSgFirst{9}) == DSgFirst{4},
                    "first");
    D_STATIC_ASSERT(mappend(z3{2},
                            z3{2}) == z3{1},
                    "z3");
    D_STATIC_ASSERT(mappend(DZ5{4},
                            DZ5{3}) == DZ5{2},
                    "z5");

    // a nested fold is also a single constant expression.
    D_STATIC_ASSERT(mappend(DSgSum{1},
                            mappend(DSgSum{2},
                                    DSgSum{3})) == DSgSum{6},
                    "nested sum");

    return true;
}

/*
tests_mappend_family_modular
  The family instance computes modular addition, with the modulus taken from the
  operand type, wrapping correctly.
  Tests the following:
  - Z/3Z and Z/5Z each wrap at their own modulus
  - the same specialisation serves both types
*/
bool
tests_mappend_family_modular()
{
    bool ok = true;

    ok = ( (ok) &&
           (mappend(z3{2},
                    z3{2}).m_v == 1) );  // 4 mod 3
    ok = ( (ok) &&
           (mappend(z3{1},
                    z3{2}).m_v == 0) );  // 3 mod 3
    ok = ( (ok) &&
           (mappend(z3{0},
                    z3{1}).m_v == 1) );  // 1 mod 3

    ok = ( (ok) &&
           (mappend(DZ5{4},
                    DZ5{3}).m_v == 2) );  // 7 mod 5
    ok = ( (ok) &&
           (mappend(DZ5{2},
                    DZ5{2}).m_v == 4) );  // 4 mod 5
    ok = ( (ok) &&
           (mappend(DZ5{3},
                    DZ5{3}).m_v == 1) );  // 6 mod 5

    return ok;
}

/*
tests_mappend_generic_thrice
  A function generic over the Semigroup protocol works for every instance.
  Tests the following:
  - x <> (x <> x) yields 3x, threefold concatenation, and (idempotent) max
*/
bool
tests_mappend_generic_thrice()
{
    bool ok = true;

    ok = ( (ok) &&
           (thrice(DSgSum{4}).m_v == 12) );
    ok = ( (ok) &&
           (thrice(DSgString{"ab"}).m_s == std::string("ababab")) );
    ok = ( (ok) &&
           (thrice(DSgMax{5}).m_v == 5) );
    ok = ( (ok) &&
           (thrice(z3{1}).m_v == 0) );  // (1+1+1) mod 3

    return ok;
}

/*
tests_mappend_cvref_args
  mappend decays its operand type, so const and lvalue operands are accepted.
  Tests the following:
  - const lvalues combine
  - the same lvalue may be passed for both operands
  - const and non-const lvalues combine together
*/
bool
tests_mappend_cvref_args()
{
    bool ok = true;

    const DSgSum a{2};
    const DSgSum b{3};
    ok = ( (ok) &&
           (mappend(a,
                    b).m_v == 5) );

    DSgSum c{1};
    ok = ( (ok) &&
           (mappend(c,
                    c).m_v == 2) );
    ok = ( (ok) &&
           (mappend(a,
                    c).m_v == 3) );

    return ok;
}

/*
tests_mappend_return_type
  mappend returns the semigroup type (the decltype of combine).
  Tests the following:
  - the result type matches the operand type for several instances
*/
bool
tests_mappend_return_type()
{
    D_STATIC_ASSERT((std::is_same<decltype(mappend(std::declval<DSgSum>(),
                                                   std::declval<DSgSum>())),
                                  DSgSum>::value),
                    "sum result");
    D_STATIC_ASSERT((std::is_same<decltype(mappend(std::declval<DSgString>(),
                                                   std::declval<DSgString>())),
                                  DSgString>::value),
                    "string result");
    D_STATIC_ASSERT((std::is_same<decltype(mappend(std::declval<z3>(),
                                                   std::declval<z3>())),
                                  z3>::value),
                    "z3 result");

    return true;
}

/*
tests_mappend_requires_same_type
  mappend deduces one semigroup type from both operands, so mismatched operand
  types are not callable.
  Tests the following:
  - same-type calls are well-formed
  - mixed-type calls (even between two semigroups) are rejected
*/
bool
tests_mappend_requires_same_type()
{
    D_STATIC_ASSERT((can_mappend<DSgSum, DSgSum>::value),
                    "sum/sum ok");
    D_STATIC_ASSERT((can_mappend<DSgString, DSgString>::value),
                    "string/string ok");

    D_STATIC_ASSERT((!can_mappend<DSgSum, DSgMax>::value),
                    "sum/max rejected");
    D_STATIC_ASSERT((!can_mappend<z3, DZ5>::value),
                    "z3/z5 rejected");
    D_STATIC_ASSERT((!can_mappend<DSgSum, int>::value),
                    "sum/int rejected");

    return true;
}

/*
tests_mappend_runtime_domain
  mappend also runs at runtime - the other half of the dual domain - over
  operands whose values are not known at compile time.
  Tests the following:
  - a sum built from runtime ints combines correctly
  - string concatenation (inherently runtime) combines correctly
*/
bool
tests_mappend_runtime_domain()
{
    bool ok = true;

    int x = 2;
    int y = 3;
    DSgSum a{x};
    DSgSum b{y};
    ok = ( (ok) &&
           (mappend(a,
                    b).m_v == 5) );

    std::string p = "foo";
    std::string q = "bar";
    ok = ( (ok) &&
           (mappend(DSgString{p},
                    DSgString{q}).m_s ==
            std::string("foobar")) );

    return ok;
}

NS_END  // testing
NS_END  // djinterp
