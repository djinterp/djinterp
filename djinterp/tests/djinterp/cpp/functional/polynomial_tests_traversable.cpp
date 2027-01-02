/*******************************************************************************
* djinterp [functional]                         polynomial_tests_traversable.cpp
*
*
* requires:  C++20
* path:      /tests/djinterp/cpp/functional/polynomial_tests_traversable.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.07.11
*                                                            revised: 2026.12.29
*******************************************************************************/
// djinterp [test]  polynomial_tests_traversable.cpp
//   Section 4 - traversable_traits specialisations, traverse, and sequence.
//   The effect threaded is the header's DTestMaybe<T>.

// std
#include <type_traits>  // std::is_same
// djinterp
#include "../../../../inc/djinterp/cpp/djinterp.hpp"  // framework root
#include "polynomial_tests.hpp"  // the suite's declarations


NS_DJINTERP
NS_TESTING

/*
tests_is_traversable_poly
  Confirms the carriers that ARE Traversable.
  Tests the following:
  - is_traversable true for DPolyVar / DPolyUnit / DPolyConst
  - is_traversable_v agrees (where variable templates exist)
*/
bool
tests_is_traversable_poly()
{
    bool ok = true;

    ok = ( (ok) &&
           (is_traversable<DPolyVar<int> >::value) );
    ok = ( (ok) &&
           (is_traversable<DPolyUnit<int> >::value) );
    ok = ( (ok) &&
           (is_traversable<DPolyConst<char, int> >::value) );

#if D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES
    ok = ( (ok) &&
           (is_traversable_v<DPolyVar<int> > ==
            is_traversable<DPolyVar<int> >::value) );
#endif

    return ok;
}

/*
tests_is_traversable_negative
  Confirms the functor / traversable asymmetry: DPolySum and DPolyProduct are
  Functors (Section 3) but were deliberately NOT given traversable_traits, so
  they are not Traversable.  Also covers non-carriers.
  Tests the following:
  - is_traversable false for DPolySum and DPolyProduct
  - those same types are nonetheless Functors (contrast)
  - is_traversable false for an unrelated struct and a scalar
*/
bool
tests_is_traversable_negative()
{
    bool ok = true;

    typedef DPolySum<DPolyVar<int>, DPolyUnit<int> >         sum_t;
    typedef DPolyProduct<DPolyVar<int>, DPolyConst<char,int> > prod_t;

    // the asymmetry: Functor yes, Traversable no.
    ok = ( (ok) &&
           (!is_traversable<sum_t>::value) );
    ok = ( (ok) &&
           (!is_traversable<prod_t>::value) );
    ok = ( (ok) &&
           (is_functor<sum_t>::value) );
    ok = ( (ok) &&
           (is_functor<prod_t>::value) );

    // non-carriers.
    ok = ( (ok) &&
           (!is_traversable<DNotAFunctor>::value) );
    ok = ( (ok) &&
           (!is_traversable<int>::value) );

    return ok;
}

/*
tests_traversable_value_type
  Confirms traversable_value_type_t reports the inner X of each Traversable
  carrier.
  Tests the following:
  - the inner value type of DPolyVar / DPolyUnit / DPolyConst
*/
bool
tests_traversable_value_type()
{
    D_STATIC_ASSERT((std::is_same<traversable_value_type_t<DPolyVar<int> >,
                                  int>::value),
                    "var");
    D_STATIC_ASSERT((std::is_same<traversable_value_type_t<DPolyUnit<int> >,
                                  int>::value),
                    "unit");
    D_STATIC_ASSERT(
        (std::is_same<traversable_value_type_t<DPolyConst<char,int> >,
                      int>::value),
        "const");

    return true;
}

/*
tests_traverse_poly_var
  Exercises traverse over the recursive position, threading DTestMaybe.
  Tests the following:
  - a present effect lifts the mapped value into F<DPolyVar<B>>
  - an absent effect short-circuits (nothing propagates)
  - a type-changing effect rebinds the carrier under the effect
*/
bool
tests_traverse_poly_var()
{
    bool ok = true;

    // present effect -> just(DPolyVar{mapped}).
    auto r = traverse(DPolyVar<int>(5),
                      [](int _x)
                      {
                          return t_just(_x + 1);
                      });
    ok = ( (ok) &&
           (std::is_same<decltype(r),
                     DTestMaybe<DPolyVar<int> > >::value) );
    ok = ( (ok) &&
           (r.m_has == true) );
    ok = ( (ok) &&
           (r.m_val.m_content == 6) );

    // absent effect -> nothing.
    auto rn = traverse(DPolyVar<int>(5),
                       [](int _x)
                       {
                           (void)_x;

                           return t_nothing<int>();
                       });
    ok = ( (ok) &&
           (rn.m_has == false) );

    // type-changing effect.
    auto rd = traverse(DPolyVar<int>(5),
                       [](int _x)
                       {
                           return t_just(static_cast<double>(_x) + 0.5);
                       });
    ok = ( (ok) &&
           (std::is_same<decltype(rd),
                     DTestMaybe<DPolyVar<double> > >::value) );
    ok = ( (ok) &&
           (rd.m_has == true) );
    ok = ( (ok) &&
           (close_enough(rd.m_val.m_content,
                         5.5)) );

    return ok;
}

/*
tests_traverse_poly_unit
  Exercises traverse over the unit carrier.
  Tests the following:
  - the effect function is never invoked (no X inhabitants)
  - the result is the empty unit lifted via pure - present regardless of what
    the (uncalled) function would have produced
  - the result type is F<DPolyUnit<inner>> keyed on the function's return
*/
bool
tests_traverse_poly_unit()
{
    bool ok = true;

    bool called = false;
    auto r = traverse(DPolyUnit<int>(),
                      [&called](int _x)
                      {
                          called = true;
                          (void)_x;

                          return t_nothing<double>();   // would be 'absent'...
                      });
    ok = ( (ok) &&
           (called == false) );  // ...but never called
    ok = ( (ok) &&
           (std::is_same<decltype(r),
                     DTestMaybe<DPolyUnit<double> > >::value) );
    ok = ( (ok) &&
           (r.m_has == true) );  // pure => present

    return ok;
}

/*
tests_traverse_poly_const
  Exercises traverse over the constant carrier.
  Tests the following:
  - the effect function is never invoked (X is phantom)
  - the constant payload threads through unchanged
  - the result is present (pure) with type F<DPolyConst<C, inner>>
*/
bool
tests_traverse_poly_const()
{
    bool ok = true;

    bool called = false;
    auto r = traverse(DPolyConst<char, int>('z'),
                      [&called](int _x)
                      {
                          called = true;
                          (void)_x;

                          return t_nothing<double>();
                      });
    ok = ( (ok) &&
           (called == false) );
    ok = ( (ok) &&
           (std::is_same<decltype(r),
                     DTestMaybe<DPolyConst<char, double> > >::value) );
    ok = ( (ok) &&
           (r.m_has == true) );
    ok = ( (ok) &&
           (r.m_val.m_content == 'z') );

    return ok;
}

/*
tests_sequence_poly_var
  Exercises sequence = traverse(., id) over the recursive position, inverting
  DPolyVar<F<A>> into F<DPolyVar<A>>.
  Tests the following:
  - a present inner effect inverts to a present F holding DPolyVar<A>
  - an absent inner effect short-circuits
*/
bool
tests_sequence_poly_var()
{
    bool ok = true;

    // present -> just(DPolyVar{7}).
    auto r = traverse_sequence(DPolyVar<DTestMaybe<int> >(t_just(7)));
    ok = ( (ok) &&
           (std::is_same<decltype(r),
                     DTestMaybe<DPolyVar<int> > >::value) );
    ok = ( (ok) &&
           (r.m_has == true) );
    ok = ( (ok) &&
           (r.m_val.m_content == 7) );

    // absent -> nothing.
    auto rn = traverse_sequence(DPolyVar<DTestMaybe<int> >(t_nothing<int>()));
    ok = ( (ok) &&
           (rn.m_has == false) );

    return ok;
}

/*
tests_sequence_poly_unit_const
  Exercises sequence over the effect-free carriers.
  Tests the following:
  - sequence(DPolyUnit<F<A>>) is a present F holding DPolyUnit<A>
  - sequence(DPolyConst<C, F<A>>) is a present F, constant preserved
*/
bool
tests_sequence_poly_unit_const()
{
    bool ok = true;

    // unit: no effect to sequence -> present.
    auto ru = traverse_sequence(DPolyUnit<DTestMaybe<int> >());
    ok = ( (ok) &&
           (std::is_same<decltype(ru),
                     DTestMaybe<DPolyUnit<int> > >::value) );
    ok = ( (ok) &&
           (ru.m_has == true) );

    // const: constant threads through, present.
    auto rc = traverse_sequence(DPolyConst<char, DTestMaybe<int> >('k'));
    ok = ( (ok) &&
           (std::is_same<decltype(rc),
                     DTestMaybe<DPolyConst<char, int> > >::value) );
    ok = ( (ok) &&
           (rc.m_has == true) );
    ok = ( (ok) &&
           (rc.m_val.m_content == 'k') );

    return ok;
}

NS_END  // testing
NS_END  // djinterp
