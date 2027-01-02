/*******************************************************************************
* djinterp [math]                                        t_expr_face_numeric.hpp
*
* One part of t_expr_face.cpp, the expression language's face test (S438), its
* section 18: step 26 (4b), the numeric calculus, chunk 99 (S700 to S709).
* The test includes the parts in order, one program; each part includes the
* one before it.
*   The options' defaults, cfg_expr.h's knobs; the bits in double of each of
* calculus/integration.hpp's four rules, its own over the same compiled term,
* within 4 ulps where double is evaluated wider (the x87,
* D_MATH_DBL_EVAL_WIDE); definite integrals by Romberg's in float, double and
* long double against mpmath's values, each within its type's tolerance; their
* errors and NaNs; each difference at a point, within its bound in each type;
* and the handle's members and the entries' types. The rules that adapt, the
* default since chunk 108, are t_expr_face_integral.hpp's.
*
*
* requires:  C++11 <--> C++26
* path:      /tests/djinterp/modules/math/cpp/expr/t_expr_face_numeric.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.21
*                                                            revised: 2026.12.23
*******************************************************************************/

#ifndef DJINTERP_TESTS_CPP_MATH_EXPR_T_EXPR_FACE_NUMERIC_HPP
#define DJINTERP_TESTS_CPP_MATH_EXPR_T_EXPR_FACE_NUMERIC_HPP 1

#include "./t_expr_face_places.hpp"  // the part before

#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// std
#include <cmath>   // std::fabs, std::pow
#include <limits>  // std::numeric_limits
// trapezoid, simpson, gauss_legendre5, romberg
#include "../../../../../../inc/djinterp/modules/math/cpp/calculus/integration.hpp"


namespace
{

    //==========================================================================
    // 18. THE NUMERIC CALCULUS
    //==========================================================================

    // d_tests_numeric_program
    //   a term compiled for double as a function of x: integration.hpp's
    // rules call it, as numeric.hpp's run the same program.
    struct d_tests_numeric_program
    {
        m::expr_program<double> program;

        double
        operator()(
            double _x
        ) const
        {
            return program.run(&_x);
        }
    };

    // d_tests_near
    //   whether _got is within _bound of _want, relatively.
    template<typename Type>
    bool
    d_tests_near(
        const m::expr_result<Type>& _got,
        long double                 _want,
        long double                 _bound
    )
    {
        return ( (_got.is_ok()) &&
                 (std::fabs(static_cast<long double>(_got.value()) - _want) <=
                  _bound * std::fabs(_want)) );
    }

    // d_tests_same_rule
    //   whether two rules' answers in double are the same: their bits where
    // double is evaluated as double; within 4 ulps where it is evaluated
    // wider, the x87, which keeps a sum wider than double where the
    // compiler chooses (D_MATH_DBL_EVAL_WIDE).
    bool
    d_tests_same_rule(
        double _got,
        double _want
    )
    {
    #if D_MATH_DBL_EVAL_WIDE
        return ( std::fabs(_got - _want) <=
                 4.0 * std::numeric_limits<double>::epsilon() *
                 std::fabs(_want) );
    #else
        return (_got == _want);
    #endif
    }

    // d_tests_tolerance
    //   Romberg's tolerance chosen for Type, 2^(-3 digits / 4).
    template<typename Type>
    long double
    d_tests_tolerance()
    {
        return std::pow(2.0L,
                        -3.0L * std::numeric_limits<Type>::digits / 4.0L);
    }

    // d_tests_romberg
    //   _text's integral over x from _from to _to, y 2, by Romberg's rule.
    template<typename Type>
    m::expr_result<Type>
    d_tests_romberg(
        const char* _text,
        Type        _from,
        Type        _to
    )
    {
        return m::parse(_text).integrate<Type>(
            "x",
            _from,
            _to,
            m::at("y", 2),
            m::expr_quadrature_options(m::expr_quadrature::romberg));
    }

    // d_tests_integrals_in
    //   definite integrals in Type by Romberg's rule, each within Type's
    // tolerance of mpmath's value: exp, sin over a half turn, 1 / (1 + x ^ 2),
    // log, a bound variable; bounds reversed, the negative; bounds equal, 0.
    template<typename Type>
    bool
    d_tests_integrals_in()
    {
        const long double bound = d_tests_tolerance<Type>();
        const long double pi    = 3.14159265358979323846264338328L;

        return ( (d_tests_near(d_tests_romberg<Type>("exp(x)", 0, 1),
                               1.71828182845904523536028747135L,
                               bound))                            &&
                 (d_tests_near(d_tests_romberg<Type>(
                                   "sin(x)", 0, static_cast<Type>(pi)),
                               2.0L,
                               4 * bound))                        &&
                 (d_tests_near(d_tests_romberg<Type>("1 / (1 + x ^ 2)", 0, 1),
                               0.78539816339744830961566084582L,
                               bound))                            &&
                 (d_tests_near(d_tests_romberg<Type>("log(x)", 1, 2),
                               0.386294361119890618834464242916L,
                               bound))                            &&
                 (d_tests_near(d_tests_romberg<Type>("x * y", 0, 1),
                               1.0L,
                               bound))                            &&
                 (d_tests_near(d_tests_romberg<Type>("exp(x)", 1, 0),
                               -1.71828182845904523536028747135L,
                               bound))                            &&
                 (d_tests_romberg<Type>("exp(x)", 2, 2).is_ok())  &&
                 (d_tests_romberg<Type>("exp(x)", 2, 2).value() ==
                      Type(0)) );
    }

    // d_tests_derivatives_in
    //   sin(x) * exp(x) at 1 in Type by each difference, within its bound:
    // the central difference 16 epsilon^(2/3), the forward and backward 16
    // epsilon^(1/2), Ridders' 128 epsilon; x ^ 3 at 2 by Ridders', 12.
    template<typename Type>
    bool
    d_tests_derivatives_in()
    {
        const long double     epsilon = std::numeric_limits<Type>::epsilon();
        const long double     want    = 3.75604922709472754834713950403L;
        const m::expr         h       = m::parse("sin(x) * exp(x)");
        const m::expr_bindings none;

        return ( (d_tests_near(h.derivative_at<Type>(
                                   "x",
                                   1,
                                   none,
                                   m::expr_difference_options(
                                       m::expr_difference::central)),
                               want,
                               16 * std::pow(epsilon, 2.0L / 3.0L)))  &&
                 (d_tests_near(h.derivative_at<Type>(
                                   "x",
                                   1,
                                   none,
                                   m::expr_difference_options(
                                       m::expr_difference::forward)),
                               want,
                               16 * std::sqrt(epsilon)))              &&
                 (d_tests_near(h.derivative_at<Type>(
                                   "x",
                                   1,
                                   none,
                                   m::expr_difference_options(
                                       m::expr_difference::backward)),
                               want,
                               16 * std::sqrt(epsilon)))              &&
                 (d_tests_near(h.derivative_at<Type>("x", 1),
                               want,
                               128 * epsilon))                        &&
                 (d_tests_near(m::parse("x ^ 3").derivative_at<Type>("x", 2),
                               12.0L,
                               128 * epsilon)) );
    }

    // d_tests_numeric_options
    //   the options made by default, cfg_expr.h's knobs': the automatic rule,
    // 128 subintervals, 20 levels, the tolerance the type's, Ridders'
    // difference, the step the type's; the values cfg_expr.h's; a rule or a
    // difference given, the rest as made by default.
    void
    d_tests_numeric_options()
    {
        const m::expr_quadrature_options rule;
        const m::expr_difference_options difference;
        const m::expr_quadrature_options simpson(m::expr_quadrature::simpson);
        const m::expr_difference_options central(m::expr_difference::central);

        D_TESTS_EXPECT( (static_cast<int>(rule.rule) ==
                             D_CFG_MATH_EXPR_QUADRATURE)                    &&
                        (rule.subintervals ==
                             D_CFG_MATH_EXPR_QUADRATURE_SUBINTERVALS)       &&
                        (rule.levels == D_CFG_MATH_EXPR_QUADRATURE_LEVELS)  &&
                        (rule.tolerance == 0.0L)                            &&
                        (static_cast<int>(difference.method) ==
                             D_CFG_MATH_EXPR_DIFFERENCE)                    &&
                        (difference.step == 0.0L),
                        "the options made by default: the knobs' rule, "
                        "subintervals, levels and difference, the "
                        "tolerance and the step the type's");
        D_TESTS_EXPECT( (rule.rule == m::expr_quadrature::automatic)        &&
                        (rule.subintervals == 128)                          &&
                        (rule.levels == 20)                                 &&
                        (difference.method == m::expr_difference::ridders)  &&
                        (simpson.rule == m::expr_quadrature::simpson)       &&
                        (simpson.levels == rule.levels)                     &&
                        (central.method == m::expr_difference::central)     &&
                        (central.step == 0.0L)                              &&
                        (static_cast<int>(m::expr_quadrature::trapezoid) ==
                             D_CFG_MATH_EXPR_QUADRATURE_TRAPEZOID)          &&
                        (static_cast<int>(m::expr_quadrature::simpson) ==
                             D_CFG_MATH_EXPR_QUADRATURE_SIMPSON)            &&
                        (static_cast<int>(
                             m::expr_quadrature::gauss_legendre5) ==
                             D_CFG_MATH_EXPR_QUADRATURE_GAUSS_LEGENDRE5)    &&
                        (static_cast<int>(m::expr_difference::forward) ==
                             D_CFG_MATH_EXPR_DIFFERENCE_FORWARD)            &&
                        (static_cast<int>(m::expr_difference::backward) ==
                             D_CFG_MATH_EXPR_DIFFERENCE_BACKWARD),
                        "the knobs' defaults; the values cfg_expr.h's; a "
                        "rule or a difference given");

        return;
    }

    // d_tests_numeric_rules
    //   in double, each rule's bits integration.hpp's over the same compiled
    // term (d_tests_same_rule: within 4 ulps on the x87): the trapezoidal
    // at 128 subintervals and at none, made 1; Simpson's at 37, made 38, and
    // at 1, made 2; Gauss and Legendre's; Romberg's at 6 levels every one
    // taken, romberg<6>'s; and Gauss and Legendre's exact for x ^ 9.
    void
    d_tests_numeric_rules()
    {
        const m::expr                  h = m::parse("exp(x) * sin(x)");
        const d_tests_numeric_program  f = {
            m::expr_compile<double>(h.term()).value() };
        const m::expr_bindings         none;
        m::expr_quadrature_options     o(m::expr_quadrature::trapezoid);
        double                         ninth = 0.0;

        D_TESTS_EXPECT( d_tests_same_rule(
                            h.integrate<double>("x", 0, 2, none, o).value(),
                            m::trapezoid(f, 0.0, 2.0, 128))       &&
                        ( (o.subintervals = 0),
                          d_tests_same_rule(
                              h.integrate<double>("x", 0, 2, none, o)
                                  .value(),
                              m::trapezoid(f, 0.0, 2.0, 1)) )     &&
                        ( (o.rule = m::expr_quadrature::simpson),
                          (o.subintervals = 37),
                          d_tests_same_rule(
                              h.integrate<double>("x", 0, 2, none, o)
                                  .value(),
                              m::simpson(f, 0.0, 2.0, 37)) )      &&
                        ( (o.subintervals = 1),
                          d_tests_same_rule(
                              h.integrate<double>("x", 0, 2, none, o)
                                  .value(),
                              m::simpson(f, 0.0, 2.0, 2)) )       &&
                        ( (o.rule = m::expr_quadrature::gauss_legendre5),
                          d_tests_same_rule(
                              h.integrate<double>("x", 0, 2, none, o)
                                  .value(),
                              m::gauss_legendre5(f, 0.0, 2.0)) )  &&
                        ( (o.rule = m::expr_quadrature::romberg),
                          (o.levels = 6),
                          (o.tolerance = -1.0L),
                          d_tests_same_rule(
                              h.integrate<double>("x", 0, 2, none, o)
                                  .value(),
                              m::romberg<6>(f, 0.0, 2.0)) ),
                        "in double, each rule's bits integration.hpp's over "
                        "the same compiled term (within 4 ulps on the x87)");

        o.rule = m::expr_quadrature::gauss_legendre5;
        ninth  = m::parse("x ^ 9").integrate<double>("x", 0, 1, none, o)
                     .value();

        D_TESTS_EXPECT( (std::fabs(ninth - 0.1) <=
                             8 * std::numeric_limits<double>::epsilon())  &&
                        (d_tests_near(d_tests_romberg<long double>(
                                          "exp(x) * sin(x)", 0, 2),
                                      5.39689100903380441919039091308L,
                                      d_tests_tolerance<long double>())),
                        "Gauss and Legendre's exact for x ^ 9; Romberg's "
                        "in long double within its tolerance");

        return;
    }

    // d_tests_numeric_integrals
    //   Romberg's integrals in float, double and long double, each within
    // its type's tolerance; a binding of the variable passed over.
    void
    d_tests_numeric_integrals()
    {
        D_TESTS_EXPECT( d_tests_integrals_in<float>(),
                        "integrals in float within its tolerance");
        D_TESTS_EXPECT( d_tests_integrals_in<double>(),
                        "integrals in double within its tolerance");
        D_TESTS_EXPECT( d_tests_integrals_in<long double>(),
                        "integrals in long double within its tolerance");
        D_TESTS_EXPECT( d_tests_near(m::parse("x").integrate<double>(
                                         "x",
                                         0,
                                         1,
                                         m::at("x", 5)),
                                     0.5L,
                                     0.0L),
                        "a binding of the variable passed over");

        return;
    }

    // d_tests_numeric_errors
    //   an unbound variable, a name of no function, a term made by default,
    // the compiler's and the fold's errors; Romberg's levels spent,
    // no_convergence; a bound not finite, to Romberg's rule, and an
    // integrand's NaN, to it and to one that adapts, a NaN; a handle of an
    // error, its error.
    void
    d_tests_numeric_errors()
    {
        const m::expr_quadrature_options few = []() {
            m::expr_quadrature_options o(m::expr_quadrature::romberg);

            o.levels    = 8;
            o.tolerance = 1e-15L;

            return o;
        }();
        const m::expr_result<double> spent =
            m::parse("sqrt(x)").integrate<double>("x",
                                                  0,
                                                  1,
                                                  m::expr_bindings(),
                                                  few);
        const double inf = std::numeric_limits<double>::infinity();

        D_TESTS_EXPECT( (d_tests_is_error(m::parse("x * z")
                                              .integrate<double>("x", 0, 1),
                                          m::expr_status::unbound_variable,
                                          m::expr_no_offset,
                                          "the variable z is bound to no "
                                          "value"))            &&
                        (m::parse("frob(x)").integrate<double>("x", 0, 1)
                             .is_err())                        &&
                        (m::parse("frob(x)").integrate<double>("x", 0, 1)
                             .error().status ==
                             m::expr_status::unknown_name)     &&
                        (m::expr_integrate<double>(m::expr_term(), "x", 0, 1)
                             .is_err())                        &&
                        (m::expr_derivative_at<double>(m::expr_term(), "x", 0)
                             .error().status ==
                             m::expr_status::missing_operand)  &&
                        (d_tests_is_error(m::parse("x * z")
                                              .derivative_at<double>("x", 1),
                                          m::expr_status::unbound_variable,
                                          m::expr_no_offset,
                                          "the variable z is bound to no "
                                          "value")),
                        "the compiler's errors and an unbound variable's");
        D_TESTS_EXPECT( (d_tests_is_error(spent,
                                          m::expr_status::no_convergence,
                                          m::expr_no_offset,
                                          "expr_integrate<Type>: Romberg's "
                                          "extrapolation did not converge in "
                                          "8 levels"))  &&
                        (d_tests_romberg<double>("exp(-x)", 0, inf)
                             .is_ok())                  &&
                        (std::isnan(d_tests_romberg<double>("exp(-x)", 0, inf)
                                        .value()))      &&
                        (std::isnan(d_tests_romberg<double>("log(x)", -1, 1)
                                        .value()))      &&
                        (std::isnan(m::parse("log(x)")
                                        .integrate<double>("x", -1, 1)
                                        .value()))      &&
                        (std::isnan(m::parse("sqrt(x)")
                                        .derivative_at<double>("x", 0)
                                        .value()))      &&
                        (m::parse("x +").integrate<double>("x", 0, 1)
                             .is_err())                 &&
                        (m::parse("x +").derivative_at<double>("x", 0)
                             .is_err()),
                        "Romberg's levels spent, no_convergence; a bound "
                        "not finite and an integrand's NaN, a NaN; a "
                        "handle's error passed on");

        return;
    }

    // d_tests_numeric_derivatives
    //   each difference at a point in float, double and long double, within
    // its bound; a step given.
    void
    d_tests_numeric_derivatives()
    {
        m::expr_difference_options step(m::expr_difference::central);

        step.step = 0.5L;

        D_TESTS_EXPECT( d_tests_derivatives_in<float>(),
                        "the differences in float within their bounds");
        D_TESTS_EXPECT( d_tests_derivatives_in<double>(),
                        "the differences in double within their bounds");
        D_TESTS_EXPECT( d_tests_derivatives_in<long double>(),
                        "the differences in long double within their "
                        "bounds");
        D_TESTS_EXPECT( (m::parse("x ^ 2").derivative_at<double>(
                             "x",
                             3,
                             m::expr_bindings(),
                             step).value() == 6.0)  &&
                        (m::parse("atan(x)").derivative_at<double>(
                             "x",
                             0.5).is_ok())          &&
                        (d_tests_near(m::parse("atan(x)")
                                          .derivative_at<double>("x", 0.5),
                                      0.8L,
                                      1e-13L)),
                        "a step given, the central difference of x ^ 2 "
                        "exact; atan at 1/2");

        return;
    }

    // d_tests_numeric_types
    //   the entries' and members' types, asserted.
    void
    d_tests_numeric_types()
    {
        const m::expr              h = m::parse("x");
        const m::expr_term         t = h.term();
        const m::expr_bindings     b;
        const m::expr_quadrature_options q;
        const m::expr_difference_options d;

        D_STATIC_ASSERT( (std::is_same<decltype(h.integrate<float>(
                                           "x", 0.0f, 1.0f, b, q)),
                                       m::expr_result<float> >::value)        &&
                         (std::is_same<decltype(h.derivative_at<long double>(
                                           "x", 0.0L, b, d)),
                                       m::expr_result<long double> >::value)  &&
                         (std::is_same<decltype(m::expr_integrate<double>(
                                           t, "x", 0.0, 1.0, b, q)),
                                       m::expr_result<double> >::value)       &&
                         (std::is_same<decltype(m::expr_integrate<double>(
                                           t, "x", 0.0, 1.0, b,
                                           m::expr_quadrature::simpson)),
                                       m::expr_result<double> >::value)       &&
                         (std::is_same<decltype(m::expr_derivative_at<float>(
                                           t, "x", 0.0f, b, d)),
                                       m::expr_result<float> >::value)        &&
                         (!std::is_convertible<m::expr_quadrature,
                                               m::expr_quadrature_options
                                              >::value)                       &&
                         (!std::is_convertible<m::expr_difference,
                                               m::expr_difference_options
                                              >::value),
                         "the members, the entries and their options' "
                         "types; a rule or a difference no options "
                         "unasked");
        static_cast<void>(h);
        static_cast<void>(t);
        static_cast<void>(b);
        static_cast<void>(q);
        static_cast<void>(d);

        D_TESTS_EXPECT( true,
                        "the types asserted");

        return;
    }

}  // namespace

#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER


#endif  // DJINTERP_TESTS_CPP_MATH_EXPR_T_EXPR_FACE_NUMERIC_HPP
