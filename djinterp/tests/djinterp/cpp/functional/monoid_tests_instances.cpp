/*******************************************************************************
* djinterp [functional]                               monoid_tests_instances.cpp
*
*
* requires:  C++20
* path:      /tests/djinterp/cpp/functional/monoid_tests_instances.cpp
* link(s):   TBA
* author(s): TBA                                             created: 2026.07.11
*                                                            revised: 2026.12.29
*******************************************************************************/
// djinterp [test]  monoid_tests_instances.cpp
//   Section 3 - INSTANCES (each type's combine + identity + monoid laws).

// std
#include <limits>       // std::numeric_limits
#include <string>       // std::string
#include <type_traits>  // std::is_same, std::true_type
#include <vector>       // std::vector
// djinterp
#include "../../../../inc/djinterp/cpp/djinterp.hpp"  // framework root
#include "monoid_tests.hpp"  // the suite's declarations


NS_DJINTERP
NS_TESTING

/*
tests_string_instance
  Exercises the std::string instance (concatenation, identity "").
  Tests the following:
  - semigroup_traits<std::string>::combine is concatenation
  - monoid_traits<std::string>::empty is the empty string
  - left / right identity laws hold
  - associativity holds
  - the empty <> empty edge case
*/
bool
tests_string_instance()
{
    bool ok = true;

    const std::string a = "foo";
    const std::string b = "bar";
    const std::string c = "baz";
    const std::string e = monoid_traits<std::string>::empty();

    // combine is concatenation; empty is "".
    ok = ( (ok) &&
           (semigroup_traits<std::string>::combine(a,
                                                   b) == "foobar") );
    ok = ( (ok) &&
           (e.empty()) );
    ok = ( (ok) &&
           (mappend(a,
                    b) == "foobar") );

    // identity laws: e <> x == x == x <> e.
    ok = ( (ok) &&
           (mappend(e,
                    a) == a) );
    ok = ( (ok) &&
           (mappend(a,
                    e) == a) );

    // associativity: (a <> b) <> c == a <> (b <> c).
    ok = ( (ok) &&
           (mappend(mappend(a,
                            b),
                    c) == mappend(a,
                                  mappend(b,
                                          c))) );

    // edge: both empty combine to empty.
    ok = ( (ok) &&
           (mappend(std::string(),
                    std::string()).empty()) );

    return ok;
}

/*
tests_vector_instance
  Exercises the std::vector<T> instance (concatenation, identity {}).
  Tests the following:
  - combine concatenates in order and preserves size
  - empty is the empty vector
  - left / right identity laws hold
  - associativity holds
  - the empty <> empty edge case
  - a non-trivial element type (std::vector<std::string>)
*/
bool
tests_vector_instance()
{
    bool ok = true;

    typedef std::vector<int> vi;

    const vi a = { 1, 2 };
    const vi b = { 3 };
    const vi c = { 4, 5 };
    const vi e = monoid_traits<vi>::empty();

    // combine is concatenation; empty is {}.
    ok = ( (ok) &&
           (semigroup_traits<vi>::combine(a,
                                          b) == (vi{ 1, 2, 3 })) );
    ok = ( (ok) &&
           (e.empty()) );
    ok = ( (ok) &&
           (mappend(a,
                    c) == (vi{ 1, 2, 4, 5 })) );

    // identity laws.
    ok = ( (ok) &&
           (mappend(e,
                    a) == a) );
    ok = ( (ok) &&
           (mappend(a,
                    e) == a) );

    // associativity.
    ok = ( (ok) &&
           (mappend(mappend(a,
                            b),
                    c) == mappend(a,
                                  mappend(b,
                                          c))) );

    // concatenation preserves size and order.
    const vi ab = mappend(a,
                          b);
    ok = ( (ok) &&
           (ab.size() == a.size() + b.size()) );

    // edge: empty <> empty == empty.
    ok = ( (ok) &&
           (mappend(vi(),
                    vi()).empty()) );

    // non-trivial element type.
    typedef std::vector<std::string> vs;
    const vs sa = { "x" };
    const vs sb = { "y", "z" };
    ok = ( (ok) &&
           (mappend(sa,
                    sb) == (vs{ "x", "y", "z" })) );

    return ok;
}

/*
tests_sum_instance
  Exercises the sum<T> instance (addition, identity 0).
  Tests the following:
  - combine is +
  - empty is 0
  - left / right identity laws hold
  - associativity holds
  - negative summands
  - a floating element type
  - the algebra is a constant expression
*/
bool
tests_sum_instance()
{
    bool ok = true;

    const DSum<int> a(2);
    const DSum<int> b(3);
    const DSum<int> c(5);
    const DSum<int> e = monoid_traits<DSum<int> >::empty();

    // combine is +; empty is 0.
    ok = ( (ok) &&
           (semigroup_traits<DSum<int> >::combine(a,
                                                  b).m_value == 5) );
    ok = ( (ok) &&
           (e.m_value == 0) );
    ok = ( (ok) &&
           (mappend(a,
                    b).m_value == 5) );

    // identity laws: 0 + x == x == x + 0.
    ok = ( (ok) &&
           (mappend(e,
                    a).m_value == a.m_value) );
    ok = ( (ok) &&
           (mappend(a,
                    e).m_value == a.m_value) );

    // associativity.
    ok = ( (ok) &&
           (mappend(mappend(a,
                            b),
                    c).m_value ==
            mappend(a,
                    mappend(b,
                            c)).m_value) );

    // negative summands.
    ok = ( (ok) &&
           (mappend(DSum<int>(-4),
                    DSum<int>(10)).m_value == 6) );

    // floating element type.
    ok = ( (ok) &&
           (close_enough(mappend(DSum<double>(1.5),
                                 DSum<double>(2.25)).m_value,
                         3.75)) );
    ok = ( (ok) &&
           (close_enough(monoid_traits<DSum<double> >::empty().m_value,
                         0.0)) );

    // constexpr algebra.
    D_STATIC_ASSERT(mappend(DSum<int>(2),
                            DSum<int>(3)).m_value == 5,
                    "sum ce");
    D_STATIC_ASSERT(mempty<DSum<int> >().m_value == 0,
                    "sum empty ce");

    return ok;
}

/*
tests_product_instance
  Exercises the product<T> instance (multiplication, identity 1).
  Tests the following:
  - combine is *
  - empty is 1
  - left / right identity laws hold
  - associativity holds
  - the absorbing element 0
  - a floating element type
  - the algebra is a constant expression
*/
bool
tests_product_instance()
{
    bool ok = true;

    const DProduct<int> a(2);
    const DProduct<int> b(3);
    const DProduct<int> c(4);
    const DProduct<int> e = monoid_traits<DProduct<int> >::empty();

    // combine is *; empty is 1.
    ok = ( (ok) &&
           (semigroup_traits<DProduct<int> >::combine(a,
                                                      b).m_value == 6) );
    ok = ( (ok) &&
           (e.m_value == 1) );
    ok = ( (ok) &&
           (mappend(a,
                    b).m_value == 6) );

    // identity laws: 1 * x == x == x * 1.
    ok = ( (ok) &&
           (mappend(e,
                    a).m_value == a.m_value) );
    ok = ( (ok) &&
           (mappend(a,
                    e).m_value == a.m_value) );

    // associativity.
    ok = ( (ok) &&
           (mappend(mappend(a,
                            b),
                    c).m_value ==
            mappend(a,
                    mappend(b,
                            c)).m_value) );

    // absorbing element: anything times 0 is 0.
    ok = ( (ok) &&
           (mappend(a,
                    DProduct<int>(0)).m_value == 0) );

    // floating element type.
    ok = ( (ok) &&
           (close_enough(mappend(DProduct<double>(2.0),
                                 DProduct<double>(2.5)).m_value,
                         5.0)) );
    ok = ( (ok) &&
           (close_enough(monoid_traits<DProduct<double> >::empty().m_value,
                         1.0)) );

    // constexpr algebra.
    D_STATIC_ASSERT(mappend(DProduct<int>(3),
                            DProduct<int>(4)).m_value == 12,
                    "product ce");
    D_STATIC_ASSERT(mempty<DProduct<int> >().m_value == 1,
                    "product empty ce");

    return ok;
}

/*
tests_all_instance
  Exercises the all instance (logical AND, identity true).
  Tests the following:
  - combine is &&, verified over the full truth table
  - empty is true
  - identity law x && true == x (both directions)
  - associativity holds
  - the algebra is a constant expression
*/
bool
tests_all_instance()
{
    bool ok = true;

    const DAll e = monoid_traits<DAll>::empty();

    // empty is true.
    ok = ( (ok) &&
           (e.m_value == true) );

    // combine is &&: full truth table.
    ok = ( (ok) &&
           (mappend(DAll(true),
                    DAll(true)).m_value  == true) );
    ok = ( (ok) &&
           (mappend(DAll(true),
                    DAll(false)).m_value == false) );
    ok = ( (ok) &&
           (mappend(DAll(false),
                    DAll(true)).m_value  == false) );
    ok = ( (ok) &&
           (mappend(DAll(false),
                    DAll(false)).m_value == false) );

    // identity: x && true == x, both directions.
    ok = ( (ok) &&
           (mappend(DAll(true),
                    e).m_value == true) );
    ok = ( (ok) &&
           (mappend(DAll(false),
                    e).m_value == false) );
    ok = ( (ok) &&
           (mappend(e,
                    DAll(false)).m_value == false) );

    // associativity.
    ok = ( (ok) &&
           (mappend(mappend(DAll(true),
                            DAll(false)),
                    DAll(true)).m_value ==
            mappend(DAll(true),
                    mappend(DAll(false),
                            DAll(true))).m_value) );

    // constexpr.
    D_STATIC_ASSERT(mappend(DAll(true),
                            DAll(false)).m_value == false,
                    "all ce");
    D_STATIC_ASSERT(mempty<DAll>().m_value == true,
                    "all empty ce");

    return ok;
}

/*
tests_any_instance
  Exercises the any instance (logical OR, identity false).
  Tests the following:
  - combine is ||, verified over the full truth table
  - empty is false
  - identity law x || false == x (both directions)
  - associativity holds
  - the algebra is a constant expression
*/
bool
tests_any_instance()
{
    bool ok = true;

    const DAny e = monoid_traits<DAny>::empty();

    // empty is false.
    ok = ( (ok) &&
           (e.m_value == false) );

    // combine is ||: full truth table.
    ok = ( (ok) &&
           (mappend(DAny(true),
                    DAny(true)).m_value  == true) );
    ok = ( (ok) &&
           (mappend(DAny(true),
                    DAny(false)).m_value == true) );
    ok = ( (ok) &&
           (mappend(DAny(false),
                    DAny(true)).m_value  == true) );
    ok = ( (ok) &&
           (mappend(DAny(false),
                    DAny(false)).m_value == false) );

    // identity: x || false == x, both directions.
    ok = ( (ok) &&
           (mappend(DAny(true),
                    e).m_value == true) );
    ok = ( (ok) &&
           (mappend(DAny(false),
                    e).m_value == false) );
    ok = ( (ok) &&
           (mappend(e,
                    DAny(true)).m_value  == true) );

    // associativity.
    ok = ( (ok) &&
           (mappend(mappend(DAny(false),
                            DAny(true)),
                    DAny(false)).m_value ==
            mappend(DAny(false),
                    mappend(DAny(true),
                            DAny(false))).m_value) );

    // constexpr.
    D_STATIC_ASSERT(mappend(DAny(false),
                            DAny(true)).m_value == true,
                    "any ce");
    D_STATIC_ASSERT(mempty<DAny>().m_value == false,
                    "any empty ce");

    return ok;
}

/*
tests_min_instance
  Exercises the min<T> instance (minimum, identity numeric_limits::max()).
  Tests the following:
  - combine keeps the smaller operand
  - empty is the largest representable value
  - left / right identity laws hold, including the operand-equals-identity edge
  - a tie resolves to a stable value
  - associativity holds
  - negative operands and a floating element type
  - the algebra is a constant expression
*/
bool
tests_min_instance()
{
    bool ok = true;

    const DMin<int> e = monoid_traits<DMin<int> >::empty();

    // empty is the largest representable value (never wins a min).
    ok = ( (ok) &&
           (e.m_value == (std::numeric_limits<int>::max)()) );

    // combine keeps the smaller operand.
    ok = ( (ok) &&
           (mappend(DMin<int>(3),
                    DMin<int>(5)).m_value == 3) );
    ok = ( (ok) &&
           (mappend(DMin<int>(5),
                    DMin<int>(3)).m_value == 3) );
    ok = ( (ok) &&
           (mappend(DMin<int>(-2),
                    DMin<int>(4)).m_value == -2) );

    // a tie resolves to the (equal) value.
    ok = ( (ok) &&
           (mappend(DMin<int>(7),
                    DMin<int>(7)).m_value == 7) );

    // identity: min(x, +inf) == x == min(+inf, x).
    ok = ( (ok) &&
           (mappend(DMin<int>(9),
                    e).m_value == 9) );
    ok = ( (ok) &&
           (mappend(e,
                    DMin<int>(9)).m_value == 9) );
    ok = ( (ok) &&
           (mappend(DMin<int>(-100),
                    e).m_value == -100) );

    // identity edge: operand already equal to the identity.
    ok = ( (ok) &&
           (mappend(e,
                    e).m_value == (std::numeric_limits<int>::max)()) );

    // associativity.
    ok = ( (ok) &&
           (mappend(mappend(DMin<int>(4),
                            DMin<int>(1)),
                    DMin<int>(9)).m_value ==
            mappend(DMin<int>(4),
                    mappend(DMin<int>(1),
                            DMin<int>(9))).m_value) );

    // floating element type.
    ok = ( (ok) &&
           (close_enough(mappend(DMin<double>(1.5),
                                 DMin<double>(0.5)).m_value,
                         0.5)) );

    // constexpr.
    D_STATIC_ASSERT(mappend(DMin<int>(3),
                            DMin<int>(5)).m_value == 3,
                    "min ce");
    D_STATIC_ASSERT(mempty<DMin<int> >().m_value ==
                    (std::numeric_limits<int>::max)(),
                    "min empty ce");

    return ok;
}

/*
tests_max_instance
  Exercises the max<T> instance (maximum, identity numeric_limits::lowest()).
  Tests the following:
  - combine keeps the larger operand
  - empty is the smallest representable value
  - left / right identity laws hold, including the operand-equals-identity edge
  - a tie resolves to a stable value
  - associativity holds
  - negative operands and a floating element type
  - the algebra is a constant expression
*/
bool
tests_max_instance()
{
    bool ok = true;

    const DMax<int> e = monoid_traits<DMax<int> >::empty();

    // empty is the smallest representable value (never wins a max).
    ok = ( (ok) &&
           (e.m_value == (std::numeric_limits<int>::lowest)()) );

    // combine keeps the larger operand.
    ok = ( (ok) &&
           (mappend(DMax<int>(3),
                    DMax<int>(5)).m_value == 5) );
    ok = ( (ok) &&
           (mappend(DMax<int>(5),
                    DMax<int>(3)).m_value == 5) );
    ok = ( (ok) &&
           (mappend(DMax<int>(-2),
                    DMax<int>(-9)).m_value == -2) );

    // a tie.
    ok = ( (ok) &&
           (mappend(DMax<int>(7),
                    DMax<int>(7)).m_value == 7) );

    // identity: max(x, -inf) == x == max(-inf, x).
    ok = ( (ok) &&
           (mappend(DMax<int>(9),
                    e).m_value == 9) );
    ok = ( (ok) &&
           (mappend(e,
                    DMax<int>(9)).m_value == 9) );
    ok = ( (ok) &&
           (mappend(DMax<int>(-100),
                    e).m_value == -100) );

    // identity edge.
    ok = ( (ok) &&
           (mappend(e,
                    e).m_value == (std::numeric_limits<int>::lowest)()) );

    // associativity.
    ok = ( (ok) &&
           (mappend(mappend(DMax<int>(4),
                            DMax<int>(1)),
                    DMax<int>(9)).m_value ==
            mappend(DMax<int>(4),
                    mappend(DMax<int>(1),
                            DMax<int>(9))).m_value) );

    // floating element type.
    ok = ( (ok) &&
           (close_enough(mappend(DMax<double>(1.5),
                                 DMax<double>(0.5)).m_value,
                         1.5)) );

    // constexpr.
    D_STATIC_ASSERT(mappend(DMax<int>(3),
                            DMax<int>(5)).m_value == 5,
                    "max ce");
    D_STATIC_ASSERT(mempty<DMax<int> >().m_value ==
                    (std::numeric_limits<int>::lowest)(),
                    "max empty ce");

    return ok;
}

/*
tests_instance_is_specialized
  Confirms the is_specialized markers on both trait families for every instance,
  and that the marker is exactly std::true_type.
  Tests the following:
  - semigroup_traits<T>::is_specialized for all instances
  - monoid_traits<T>::is_specialized for all instances
  - the marker's exact type
*/
bool
tests_instance_is_specialized()
{
    // semigroup_traits<T>::is_specialized for every instance.
    D_STATIC_ASSERT(semigroup_traits<std::string>::is_specialized::value,
                    "string sg specialized");
    D_STATIC_ASSERT(semigroup_traits<std::vector<int> >::is_specialized::value,
                    "vector sg specialized");
    D_STATIC_ASSERT(semigroup_traits<DSum<int> >::is_specialized::value,
                    "sum sg specialized");
    D_STATIC_ASSERT(semigroup_traits<DProduct<int> >::is_specialized::value,
                    "product sg specialized");
    D_STATIC_ASSERT(semigroup_traits<DAll>::is_specialized::value,
                    "all sg specialized");
    D_STATIC_ASSERT(semigroup_traits<DAny>::is_specialized::value,
                    "any sg specialized");
    D_STATIC_ASSERT(semigroup_traits<DMin<int> >::is_specialized::value,
                    "min sg specialized");
    D_STATIC_ASSERT(semigroup_traits<DMax<int> >::is_specialized::value,
                    "max sg specialized");

    // monoid_traits<T>::is_specialized for every instance.
    D_STATIC_ASSERT(monoid_traits<std::string>::is_specialized::value,
                    "string mn specialized");
    D_STATIC_ASSERT(monoid_traits<std::vector<int> >::is_specialized::value,
                    "vector mn specialized");
    D_STATIC_ASSERT(monoid_traits<DSum<int> >::is_specialized::value,
                    "sum mn specialized");
    D_STATIC_ASSERT(monoid_traits<DProduct<int> >::is_specialized::value,
                    "product mn specialized");
    D_STATIC_ASSERT(monoid_traits<DAll>::is_specialized::value,
                    "all mn specialized");
    D_STATIC_ASSERT(monoid_traits<DAny>::is_specialized::value,
                    "any mn specialized");
    D_STATIC_ASSERT(monoid_traits<DMin<int> >::is_specialized::value,
                    "min mn specialized");
    D_STATIC_ASSERT(monoid_traits<DMax<int> >::is_specialized::value,
                    "max mn specialized");

    // the marker is exactly std::true_type.
    D_STATIC_ASSERT((std::is_same<monoid_traits<DSum<int> >::is_specialized,
                                  std::true_type>::value),
                    "marker is std::true_type");

    return true;
}

NS_END  // testing
NS_END  // djinterp
