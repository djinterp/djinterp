/*******************************************************************************
* djinterp [functional]                              polynomial_tests_values.cpp
*
*
* requires:  C++20
* path:      /tests/djinterp/cpp/functional/polynomial_tests_values.cpp
* link(s):   TBA
* author(s): TBA                                             created: 2026.07.11
*                                                            revised: 2026.12.29
*******************************************************************************/
// djinterp [test]  polynomial_tests_values.cpp
//   Section 1 - value-level poly_* vocabulary (var/unit/const/sum/product).

// std
#include <type_traits>  // std::is_same, std::is_constructible
// djinterp
#include "../../../../inc/djinterp/cpp/djinterp.hpp"  // framework root
#include "polynomial_tests.hpp"  // the suite's declarations


NS_DJINTERP
NS_TESTING

/*
tests_poly_var
  Exercises the recursive-position carrier DPolyVar<X> (F(X) = X).
  Tests the following:
  - the value_type alias is X
  - default construction value-initialises content
  - the explicit ctor stores its argument
  - content is a public, mutable member
  - the value ctor is explicit (no implicit X -> DPolyVar<X>)
*/
bool
tests_poly_var()
{
    bool ok = true;

    // value_type alias.
    ok = ( (ok) &&
           (std::is_same<DPolyVar<int>::value_type, int>::value) );

    // default construction value-initialises content (int() == 0).
    DPolyVar<int> a;
    ok = ( (ok) &&
           (a.m_content == 0) );

    // explicit ctor stores the value.
    DPolyVar<int> b(7);
    ok = ( (ok) &&
           (b.m_content == 7) );

    // content is public and mutable.
    b.m_content = -3;
    ok = ( (ok) &&
           (b.m_content == -3) );

    // the value ctor is explicit.
    ok = ( (ok) &&
           (std::is_constructible<DPolyVar<int>, int>::value) );
    ok = ( (ok) &&
           (!std::is_convertible<int, DPolyVar<int> >::value) );

    return ok;
}

/*
tests_poly_unit
  Exercises the unit carrier DPolyUnit<X> (F(X) = 1, X phantom).
  Tests the following:
  - the value_type alias is X
  - it is default-constructible and carries no payload
  - the phantom X distinguishes DPolyUnit<int> from DPolyUnit<double>
*/
bool
tests_poly_unit()
{
    bool ok = true;

    // value_type alias.
    ok = ( (ok) &&
           (std::is_same<DPolyUnit<int>::value_type, int>::value) );

    // default-constructible; the type exists purely as a marker.
    ok = ( (ok) &&
           (std::is_default_constructible<DPolyUnit<int> >::value) );
    DPolyUnit<int> u;
    (void)u;

    // the phantom parameter still distinguishes instantiations.
    ok = ( (ok) &&
           (!std::is_same<DPolyUnit<int>, DPolyUnit<double> >::value) );

    return ok;
}

/*
tests_poly_const
  Exercises the constant carrier DPolyConst<C, X> (F(X) = K_C, X phantom).
  Tests the following:
  - the constant_type and value_type aliases
  - default construction value-initialises the payload
  - the explicit ctor stores the constant payload
  - content is public and mutable
  - the value ctor (from C) is explicit
*/
bool
tests_poly_const()
{
    bool ok = true;

    // aliases.
    ok = ( (ok) &&
           (std::is_same<DPolyConst<char, int>::constant_type,
                     char>::value) );
    ok = ( (ok) &&
           (std::is_same<DPolyConst<char, int>::value_type,
                     int>::value) );

    // default construction value-initialises content.
    DPolyConst<int, double> a;
    ok = ( (ok) &&
           (a.m_content == 0) );

    // explicit ctor stores the constant.
    DPolyConst<char, int> b('a');
    ok = ( (ok) &&
           (b.m_content == 'a') );

    // public, mutable payload.
    b.m_content = 'z';
    ok = ( (ok) &&
           (b.m_content == 'z') );

    // the ctor from C is explicit.
    ok = ( (ok) &&
           (std::is_constructible<DPolyConst<char, int>, char>::value) );
    ok = ( (ok) &&
           (!std::is_convertible<char, DPolyConst<char, int> >::value) );

    return ok;
}

/*
tests_poly_sum
  Exercises the binary-sum carrier DPolySum<L, R> (F = L + R).
  Tests the following:
  - value_type is the arms' shared X
  - default construction selects the left arm
  - inj_left builds a left-tagged value holding the left arm
  - inj_right builds a right-tagged value holding the right arm
*/
bool
tests_poly_sum()
{
    bool ok = true;

    typedef DPolyVar<int>       arm_l;
    typedef DPolyConst<char,int> arm_r;
    typedef DPolySum<arm_l, arm_r> sum_t;

    // value_type is the shared X of the two arms.
    ok = ( (ok) &&
           (std::is_same<sum_t::value_type, int>::value) );

    // default construction is left-tagged.
    sum_t d;
    ok = ( (ok) &&
           (d.m_is_left == true) );

    // inj_left: left-tagged, holds the given left arm.
    sum_t l = sum_t::inj_left(arm_l(5));
    ok = ( (ok) &&
           (l.m_is_left == true) );
    ok = ( (ok) &&
           (l.m_left.m_content == 5) );

    // inj_right: right-tagged, holds the given right arm.
    sum_t r = sum_t::inj_right(arm_r('q'));
    ok = ( (ok) &&
           (r.m_is_left == false) );
    ok = ( (ok) &&
           (r.m_right.m_content == 'q') );

    return ok;
}

/*
tests_poly_product
  Exercises the binary-product carrier DPolyProduct<F, G> (F = First x Second).
  Tests the following:
  - value_type is the components' shared X
  - default construction value-initialises both components
  - the two-argument ctor stores both components
  - first / second are public and mutable
*/
bool
tests_poly_product()
{
    bool ok = true;

    typedef DPolyVar<int>        comp_a;
    typedef DPolyConst<char, int> comp_b;
    typedef DPolyProduct<comp_a, comp_b> prod_t;

    // value_type is the shared X of the components.
    ok = ( (ok) &&
           (std::is_same<prod_t::value_type, int>::value) );

    // default construction value-initialises both components.
    prod_t d;
    ok = ( (ok) &&
           (d.m_first.m_content == 0) );

    // the two-argument ctor stores both components.
    prod_t p(comp_a(4),
             comp_b('m'));
    ok = ( (ok) &&
           (p.m_first.m_content  == 4) );
    ok = ( (ok) &&
           (p.m_second.m_content == 'm') );

    // components are public and mutable.
    p.m_first.m_content = 9;
    ok = ( (ok) &&
           (p.m_first.m_content == 9) );

    return ok;
}

/*
tests_value_level_value_types
  Confirms the value_type / constant_type contracts across the vocabulary,
  including propagation of the shared X through the composite carriers.
  Tests the following:
  - the inner value_type of each leaf carrier
  - DPolySum / DPolyProduct inherit value_type from their arms/components
  - nesting composites still propagates the shared X
*/
bool
tests_value_level_value_types()
{
    // leaf carriers.
    D_STATIC_ASSERT((std::is_same<DPolyVar<int>::value_type, int>::value),
                    "poly_var value_type");
    D_STATIC_ASSERT((std::is_same<DPolyUnit<int>::value_type, int>::value),
                    "poly_unit value_type");
    D_STATIC_ASSERT((std::is_same<DPolyConst<char, int>::value_type,
                                  int>::value),
                    "poly_const value_type");
    D_STATIC_ASSERT((std::is_same<DPolyConst<char, int>::constant_type,
                                  char>::value),
                    "poly_const constant_type");

    // composites inherit the shared X from their arms / components.
    D_STATIC_ASSERT(
        (std::is_same<DPolySum<DPolyVar<int>, DPolyUnit<int> >::value_type,
                      int>::value),
        "poly_sum value_type");
    D_STATIC_ASSERT(
        (std::is_same<DPolyProduct<DPolyVar<int>, DPolyConst<char, int> >
                          ::value_type,
                      int>::value),
        "poly_product value_type");

    // nested composite still propagates X.
    D_STATIC_ASSERT((std::is_same<DPolySum<DPolyProduct<DPolyVar<int>,
                                                        DPolyUnit<int> >,
                                           DPolyConst<char, int> >::value_type,
                                  int>::value),
                    "nested composite value_type");

    return true;
}

NS_END  // testing
NS_END  // djinterp
