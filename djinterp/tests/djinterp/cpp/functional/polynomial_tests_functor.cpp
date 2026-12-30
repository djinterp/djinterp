/*******************************************************************************
* djinterp [functional]                             polynomial_tests_functor.cpp
*
*
* requires:  C++20
* path:      /tests/djinterp/cpp/functional/polynomial_tests_functor.cpp
* link(s):   TBA
* author(s): TBA                                             created: 2026.07.11
*                                                            revised: 2026.12.29
*******************************************************************************/
// djinterp [test]  polynomial_tests_functor.cpp
//   Section 3 - functor_traits specialisations, functor_map, the functor
//   laws, and the cata / ana integration those instances exist to serve.

// std
#include <type_traits>  // std::is_same
// djinterp
#include "../../../../inc/djinterp/cpp/djinterp.hpp"  // framework root
#include "polynomial_tests.hpp"  // the suite's declarations


NS_DJINTERP
NS_TESTING

/*
tests_is_functor_poly
  Confirms every poly_* carrier is a Functor.
  Tests the following:
  - is_functor true for var / unit / const / sum / product
  - is_functor strips cv / ref before testing
  - is_functor_v agrees with the trait (where variable templates exist)
*/
bool
tests_is_functor_poly()
{
    bool ok = true;

    ok = ( (ok) &&
           (is_functor<DPolyVar<int> >::value) );
    ok = ( (ok) &&
           (is_functor<DPolyUnit<int> >::value) );
    ok = ( (ok) &&
           (is_functor<DPolyConst<char, int> >::value) );
    ok = ( (ok) &&
           (is_functor<DPolySum<DPolyVar<int>, DPolyUnit<int> > >::value) );
    ok = ( (ok) &&
           (is_functor<
                    DPolyProduct<DPolyVar<int>,
                                 DPolyConst<char, int> > >::value) );

    // cv / ref decay.
    ok = ( (ok) &&
           (is_functor<const DPolyVar<int>& >::value) );

#if D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES
    ok = ( (ok) &&
           (is_functor_v<DPolyVar<int> > ==
            is_functor<DPolyVar<int> >::value) );
    ok = ( (ok) &&
           (is_functor_v<DPolyUnit<int> > == true) );
#endif

    return ok;
}

/*
tests_is_functor_negative
  Confirms is_functor is false for non-functors, and resolves cleanly (no hard
  error) on the undefined primary.
  Tests the following:
  - an unrelated user struct
  - scalars
*/
bool
tests_is_functor_negative()
{
    bool ok = true;

    ok = ( (ok) &&
           (!is_functor<DNotAFunctor>::value) );
    ok = ( (ok) &&
           (!is_functor<int>::value) );
    ok = ( (ok) &&
           (!is_functor<double>::value) );

    return ok;
}

/*
tests_functor_value_type
  Confirms functor_value_type_t reports each carrier's inner X.
  Tests the following:
  - the inner value type of every poly_* carrier
*/
bool
tests_functor_value_type()
{
    D_STATIC_ASSERT((std::is_same<functor_value_type_t<DPolyVar<int> >,
                                  int>::value),
                    "var");
    D_STATIC_ASSERT((std::is_same<functor_value_type_t<DPolyUnit<int> >,
                                  int>::value),
                    "unit");
    D_STATIC_ASSERT((std::is_same<functor_value_type_t<DPolyConst<char, int> >,
                                  int>::value),
                    "const");
    D_STATIC_ASSERT(
        (std::is_same<functor_value_type_t<DPolySum<DPolyVar<int>,
                                                    DPolyUnit<int> > >,
                      int>::value),
        "sum");
    D_STATIC_ASSERT(
        (std::is_same<functor_value_type_t<DPolyProduct<DPolyVar<int>,
                                                        DPolyConst<char,
                                                                   int> > >,
                      int>::value),
        "product");

    return true;
}

/*
tests_functor_rebind
  Confirms functor_traits<F>::rebind<U> re-parameterises each carrier over U,
  recursing structurally through the composites.
  Tests the following:
  - leaf rebinds (const keeps its constant type; unit/var swap X)
  - composite rebinds map U through both arms / components
*/
bool
tests_functor_rebind()
{
    D_STATIC_ASSERT(
        (std::is_same<functor_traits<DPolyVar<int> >::rebind<double>,
                      DPolyVar<double> >::value),
        "var rebind");
    D_STATIC_ASSERT(
        (std::is_same<functor_traits<DPolyUnit<int> >::rebind<double>,
                      DPolyUnit<double> >::value),
        "unit rebind");
    D_STATIC_ASSERT(
        (std::is_same<functor_traits<DPolyConst<char, int> >::rebind<double>,
                      DPolyConst<char, double> >::value),
        "const rebind");
    D_STATIC_ASSERT(
        (std::is_same<functor_traits<
                          DPolySum<DPolyVar<int>,
                                   DPolyUnit<int> > >::rebind<double>,
                      DPolySum<DPolyVar<double>, DPolyUnit<double> > >::value),
        "sum rebind");
    D_STATIC_ASSERT(
        (std::is_same<functor_traits<
                          DPolyProduct<DPolyVar<int>,
                                       DPolyConst<char,
                                                  int> > >::rebind<double>,
                      DPolyProduct<
                          DPolyVar<double>,
                          DPolyConst<char, double> > >::value),
        "product rebind");

    return true;
}

/*
tests_functor_map_poly_var
  Exercises functor_map over the recursive-position carrier.
  Tests the following:
  - a same-type map transforms the stored value
  - a type-changing map yields DPolyVar over the new type
  - the trait's map matches the free function
*/
bool
tests_functor_map_poly_var()
{
    bool ok = true;

    // same-type map.
    DPolyVar<int> v(5);
    auto r = functor_map(v,
                         [](int _x)
                         {
                             return _x * 2;
                         });
    ok = ( (ok) &&
           (std::is_same<decltype(r), DPolyVar<int> >::value) );
    ok = ( (ok) &&
           (r.m_content == 10) );

    // type-changing map.
    auto r2 = functor_map(DPolyVar<int>(3),
                          [](int _x)
                          {
                              return static_cast<double>(_x) + 0.5;
                          });
    ok = ( (ok) &&
           (std::is_same<decltype(r2), DPolyVar<double> >::value) );
    ok = ( (ok) &&
           (close_enough(r2.m_content,
                         3.5)) );

    // trait map == free function.
    auto r3 = functor_traits<DPolyVar<int> >::map(DPolyVar<int>(4),
                                                  [](int _x)
                                                  {
                                                      return _x + 1;
                                                  });
    ok = ( (ok) &&
           (r3.m_content == 5) );

    return ok;
}

/*
tests_functor_map_poly_unit
  Exercises functor_map over the unit carrier.
  Tests the following:
  - the output is DPolyUnit over the function's (decayed) return type
  - the mapping function is never invoked (X is phantom)
*/
bool
tests_functor_map_poly_unit()
{
    bool ok = true;

    bool called = false;
    auto r = functor_map(DPolyUnit<int>(),
                         [&called](int _x)
                         {
                             called = true;

                             return static_cast<double>(_x);
                         });
    ok = ( (ok) &&
           (std::is_same<decltype(r), DPolyUnit<double> >::value) );
    ok = ( (ok) &&
           (called == false) );
    (void)r;

    // same-type map keeps DPolyUnit<int>.
    auto r2 = functor_map(DPolyUnit<int>(),
                          [](int _x)
                          {
                              return _x;
                          });
    ok = ( (ok) &&
           (std::is_same<decltype(r2), DPolyUnit<int> >::value) );

    return ok;
}

/*
tests_functor_map_poly_const
  Exercises functor_map over the constant carrier.
  Tests the following:
  - the output is DPolyConst<C, U> (constant kept, X swapped)
  - the constant payload threads through unchanged
  - the mapping function is never invoked (X is phantom)
*/
bool
tests_functor_map_poly_const()
{
    bool ok = true;

    bool called = false;
    auto r = functor_map(DPolyConst<char, int>('a'),
                         [&called](int _x)
                         {
                             called = true;

                             return static_cast<double>(_x);
                         });
    ok = ( (ok) &&
           (std::is_same<decltype(r), DPolyConst<char, double> >::value) );
    ok = ( (ok) &&
           (r.m_content == 'a') );
    ok = ( (ok) &&
           (called == false) );

    return ok;
}

/*
tests_functor_map_poly_sum
  Exercises functor_map over the binary sum.
  Tests the following:
  - a left-tagged value maps through the left arm, tag preserved
  - a right-tagged value maps through the right arm, tag preserved
  - the result type rebinds both arms
*/
bool
tests_functor_map_poly_sum()
{
    bool ok = true;

    typedef DPolyVar<int>        arm_l;
    typedef DPolyConst<char, int> arm_r;
    typedef DPolySum<arm_l, arm_r> sum_t;
    typedef DPolySum<DPolyVar<double>, DPolyConst<char, double> > out_t;

    // left-active.
    sum_t sl = sum_t::inj_left(arm_l(5));
    auto rl = functor_map(sl,
                          [](int _x)
                          {
                              return static_cast<double>(_x);
                          });
    ok = ( (ok) &&
           (std::is_same<decltype(rl), out_t>::value) );
    ok = ( (ok) &&
           (rl.m_is_left == true) );
    ok = ( (ok) &&
           (close_enough(rl.m_left.m_content,
                         5.0)) );

    // right-active (constant arm's payload preserved).
    sum_t sr = sum_t::inj_right(arm_r('q'));
    auto rr = functor_map(sr,
                          [](int _x)
                          {
                              return static_cast<double>(_x);
                          });
    ok = ( (ok) &&
           (rr.m_is_left == false) );
    ok = ( (ok) &&
           (rr.m_right.m_content == 'q') );

    return ok;
}

/*
tests_functor_map_poly_product
  Exercises functor_map over the binary product.
  Tests the following:
  - both components are mapped
  - the constant component's payload is preserved
  - the result type rebinds both components
*/
bool
tests_functor_map_poly_product()
{
    bool ok = true;

    typedef DPolyVar<int>        comp_a;
    typedef DPolyConst<char, int> comp_b;
    typedef DPolyProduct<comp_a, comp_b> prod_t;
    typedef DPolyProduct<DPolyVar<double>, DPolyConst<char, double> > out_t;

    prod_t p(comp_a(4),
             comp_b('m'));
    auto r = functor_map(p,
                         [](int _x)
                         {
                             return static_cast<double>(_x);
                         });
    ok = ( (ok) &&
           (std::is_same<decltype(r), out_t>::value) );
    ok = ( (ok) &&
           (close_enough(r.m_first.m_content,
                         4.0)) );
    ok = ( (ok) &&
           (r.m_second.m_content == 'm') );

    return ok;
}

/*
tests_functor_law_identity
  Confirms the first functor law: map(id) is structurally the identity.
  Tests the following:
  - mapping the identity over each carrier preserves shape and payload
*/
bool
tests_functor_law_identity()
{
    bool ok = true;

    // DPolyVar.
    auto rv = functor_map(DPolyVar<int>(7),
                          [](int _x)
                          {
                              return _x;
                          });
    ok = ( (ok) &&
           (std::is_same<decltype(rv), DPolyVar<int> >::value) );
    ok = ( (ok) &&
           (rv.m_content == 7) );

    // DPolyConst (payload preserved, X unchanged).
    auto rc = functor_map(DPolyConst<char, int>('a'),
                          [](int _x)
                          {
                              return _x;
                          });
    ok = ( (ok) &&
           (rc.m_content == 'a') );

    // DPolySum.
    typedef DPolySum<DPolyVar<int>, DPolyUnit<int> > sum_t;
    sum_t s = sum_t::inj_left(DPolyVar<int>(3));
    auto rs = functor_map(s,
                          [](int _x)
                          {
                              return _x;
                          });
    ok = ( (ok) &&
           ( (rs.m_is_left) &&
             (rs.m_left.m_content == 3) ) );

    // DPolyProduct.
    DPolyProduct<DPolyVar<int>, DPolyVar<int> > p(DPolyVar<int>(1),
                                                  DPolyVar<int>(2));
    auto rp = functor_map(p,
                          [](int _x)
                          {
                              return _x;
                          });
    ok = ( (ok) &&
           ( (rp.m_first.m_content == 1) &&
             (rp.m_second.m_content == 2) ) );

    return ok;
}

/*
tests_functor_law_composition
  Confirms the second functor law: map(g . f) == map(g) . map(f).
  Tests the following:
  - the two routes agree on DPolyVar and DPolyProduct
*/
bool
tests_functor_law_composition()
{
    bool ok = true;

    auto f = [](int _x)
    {
        return _x + 1;
    };
    auto g = [](int _x)
    {
        return _x * 2;
    };

    // DPolyVar: (5+1)*2 == 12 both ways.
    DPolyVar<int> v(5);
    auto lhs = functor_map(v,
                           [f, g](int _x)
                           {
                               return g(f(_x));
                           });
    auto rhs = functor_map(functor_map(v,
                                       f),
                           g);
    ok = ( (ok) &&
           (lhs.m_content == rhs.m_content) );
    ok = ( (ok) &&
           (lhs.m_content == 12) );

    // DPolyProduct.
    DPolyProduct<DPolyVar<int>, DPolyVar<int> > p(DPolyVar<int>(3),
                                                  DPolyVar<int>(4));
    auto plhs = functor_map(p,
                            [f, g](int _x)
                            {
                                return g(f(_x));
                            });
    auto prhs = functor_map(functor_map(p,
                                        f),
                            g);
    ok = ( (ok) &&
           (plhs.m_first.m_content  == prhs.m_first.m_content) );
    ok = ( (ok) &&
           (plhs.m_second.m_content == prhs.m_second.m_content) );
    ok = ( (ok) &&
           (plhs.m_first.m_content  == (3 + 1) * 2) );

    return ok;
}

/*
tests_functor_cata_integration
  The payoff test: the poly functor instances are what recursion.hpp's cata /
  ana / hylo call to rebuild a layer, so folding a poly-built fixed point
  validates those instances end-to-end.  nat_f = 1 + X is the Peano functor.
  Tests the following:
  - cata[depth] over hand-built Nats (Zero, Succ Zero, Succ^3 Zero)
  - an ana-built Nat folded back by cata (roundtrip)
  - hylo refolding seed -> depth directly, no fixed point materialised
*/
bool
tests_functor_cata_integration()
{
    bool ok = true;

    typedef DMu<nat_f> Nat;

    // hand-build 0, 1, 3.
    Nat zero  = Nat::In(nat_f<Nat>::inj_left(DPolyUnit<Nat>()));
    Nat one   = Nat::In(nat_f<Nat>::inj_right(DPolyVar<Nat>(zero)));
    Nat three = Nat::In(nat_f<Nat>::inj_right(
        DPolyVar<Nat>(Nat::In(nat_f<Nat>::inj_right(DPolyVar<Nat>(one))))));

    // the depth algebra phi : nat_f<int> -> int.
    auto depth = [](const nat_f<int>& _layer) -> int
    {
        return _layer.m_is_left ? 0 : (1 + _layer.m_right.m_content);
    };

    ok = ( (ok) &&
           (cata<int, Nat>(depth,
                           zero)  == 0) );
    ok = ( (ok) &&
           (cata<int, Nat>(depth,
                           one)   == 1) );
    ok = ( (ok) &&
           (cata<int, Nat>(depth,
                           three) == 3) );

    // the build coalgebra psi : int -> nat_f<int>.
    auto build = [](int _n) -> nat_f<int>
    {
        return (_n == 0)
                   ? nat_f<int>::inj_left(DPolyUnit<int>())
                   : nat_f<int>::inj_right(DPolyVar<int>(_n - 1));
    };

    // ana then cata roundtrips the count.
    ok = ( (ok) &&
           (cata<int, Nat>(depth,
                           ana<Nat, int>(build,
                                         5)) == 5) );
    ok = ( (ok) &&
           (cata<int, Nat>(depth,
                           ana<Nat, int>(build,
                                         0)) == 0) );

    // hylo fuses the two with no Nat built in between.
    ok = ( (ok) &&
           ((hylo<int, int, nat_f>(depth,
                                   build,
                                   5)) == 5) );
    ok = ( (ok) &&
           ((hylo<int, int, nat_f>(depth,
                                   build,
                                   0)) == 0) );

    return ok;
}

NS_END  // testing
NS_END  // djinterp
