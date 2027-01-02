/*******************************************************************************
* djinterp [math]                                      t_expr_face_summation.hpp
*
* One part of t_expr_face.cpp, the expression language's face test (S438), its
* section 19: step 27 (4c), its first part, sums, products, infinite series,
* limits and Taylor polynomials, chunk 100. The test includes the parts in
* order, one program; each part includes the one before it.
*   The options' defaults, cfg_expr.h's knobs; finite sums and products in
* float, double and long double, exact where their terms and sums are, the
* compensated summation against the plain one; infinite series by the method
* made by default and the direct one against their values, within the type's
* tolerance, and the series that do not converge; limits from both sides, from
* one, at an infinity, and an infinite limit, against their values, and the
* limits there are none of; Taylor polynomials, their exact coefficients and
* their values, about a number and about a variable, with declarations, and
* their errors; and the handle's members and the entries' types.
*
*
* requires:  C++11 <--> C++26
* path:      /tests/djinterp/modules/math/cpp/expr/t_expr_face_summation.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.21
*                                                            revised: 2026.12.22
*******************************************************************************/

#ifndef DJINTERP_TESTS_CPP_MATH_EXPR_T_EXPR_FACE_SUMMATION_HPP
#define DJINTERP_TESTS_CPP_MATH_EXPR_T_EXPR_FACE_SUMMATION_HPP 1

#include "./t_expr_face_numeric.hpp"  // the part before

#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// std
#include <cmath>   // std::fabs, std::pow, std::isnan, std::isinf
#include <limits>  // std::numeric_limits


namespace
{

    //==========================================================================
    // 19. SUMS, SERIES, LIMITS AND TAYLOR POLYNOMIALS
    //==========================================================================

    // d_tests_half_digits
    //   2^(-digits / 2) of Type, a series' and a limit's tolerance made by
    // default.
    template<typename Type>
    long double
    d_tests_half_digits()
    {
        return std::pow(2.0L,
                        -static_cast<long double>(
                            std::numeric_limits<Type>::digits) / 2.0L);
    }

    // d_tests_point
    //   a number as a term, a Taylor polynomial's point.
    m::expr_term
    d_tests_point(
        int _n
    )
    {
        return m::expr_number(m::value(_n));
    }

    // d_tests_summation_options
    //   the options made by default are the knobs'; each enum's values
    // cfg_expr.h's; a summation, a method or a side given.
    void
    d_tests_summation_options()
    {
        const m::expr_sum_options    sum;
        const m::expr_series_options series;
        const m::expr_limit_options  limit;
        const m::expr_sum_options    plain(m::expr_summation::plain);
        const m::expr_series_options direct(m::expr_series_method::direct);
        const m::expr_limit_options  right(m::expr_limit_side::right);

        D_TESTS_EXPECT( (static_cast<int>(sum.summation) ==
                             D_CFG_MATH_EXPR_SUMMATION)                      &&
                        (sum.summation == m::expr_summation::compensated)    &&
                        (static_cast<int>(series.method) ==
                             D_CFG_MATH_EXPR_SERIES)                         &&
                        (series.method == m::expr_series_method::automatic)  &&
                        (series.terms == D_CFG_MATH_EXPR_SERIES_TERMS)       &&
                        (series.terms == 1048576)                            &&
                        (series.tolerance == 0.0L)                           &&
                        (static_cast<int>(limit.side) ==
                             D_CFG_MATH_EXPR_LIMIT_SIDE)                     &&
                        (limit.side == m::expr_limit_side::both)             &&
                        (limit.step == 0.0L)                                 &&
                        (limit.tolerance == 0.0L)                            &&
                        (plain.summation == m::expr_summation::plain)        &&
                        (direct.method == m::expr_series_method::direct)     &&
                        (direct.terms == series.terms)                       &&
                        (right.side == m::expr_limit_side::right)            &&
                        (static_cast<int>(m::expr_summation::plain) ==
                             D_CFG_MATH_EXPR_SUMMATION_PLAIN)                &&
                        (static_cast<int>(m::expr_series_method::direct) ==
                             D_CFG_MATH_EXPR_SERIES_DIRECT)                  &&
                        (static_cast<int>(m::expr_limit_side::left) ==
                             D_CFG_MATH_EXPR_LIMIT_LEFT)                     &&
                        (static_cast<int>(m::expr_limit_side::right) ==
                             D_CFG_MATH_EXPR_LIMIT_RIGHT),
                        "the knobs' defaults; the values cfg_expr.h's; a "
                        "summation, a method or a side given");

        return;
    }

    // d_tests_sums_in
    //   in Type: the sum of k from 1 to 100, 5050; of 1 / k^2 to 1000,
    // within a few of Type's epsilons of its exact value; no term, 0; the
    // product of k to 10, 10!; none, 1; a variable bound, a binding of the
    // index passed over.
    template<typename Type>
    bool
    d_tests_sums_in()
    {
        const long double epsilon = static_cast<long double>(
            std::numeric_limits<Type>::epsilon());

        return ( (m::parse("k").sum<Type>("k", 1, 100).value() ==
                      Type(5050))                                         &&
                 (d_tests_near(m::parse("1 / k ^ 2").sum<Type>("k",
                                                               1,
                                                               1000),
                               1.643934566681559803139058023822L,
                               4.0L * epsilon))                           &&
                 (m::parse("k").sum<Type>("k", 5, 1).value() == Type(0))  &&
                 (m::parse("k").product<Type>("k", 1, 10).value() ==
                      Type(3628800))                                      &&
                 (m::parse("k").product<Type>("k", 2, 1).value() ==
                      Type(1))                                            &&
                 (m::parse("a * k").sum<Type>("k",
                                              1,
                                              4,
                                              m::at("a", 3).at("k", 99))
                      .value() == Type(30)) );
    }

    // d_tests_summation_sums
    //   finite sums and products in each type; the compensated summation of
    // a million tenths in float a hundred times nearer than the plain one;
    // a NaN term, a NaN; the errors.
    void
    d_tests_summation_sums()
    {
        const m::expr                tenth = m::parse("1 / 10");
        const m::expr_sum_options    plain(m::expr_summation::plain);
        const long double            exact = static_cast<long double>(0.1f) *
                                             1000000.0L;
        const m::expr_result<float>  kept  = tenth.sum<float>("k",
                                                              1,
                                                              1000000);
        const m::expr_result<float>  lost  = tenth.sum<float>(
                                                 "k",
                                                 1,
                                                 1000000,
                                                 m::expr_bindings(),
                                                 plain);

        D_TESTS_EXPECT( d_tests_sums_in<float>(),
                        "sums and products in float");
        D_TESTS_EXPECT( d_tests_sums_in<double>(),
                        "sums and products in double");
        D_TESTS_EXPECT( d_tests_sums_in<long double>(),
                        "sums and products in long double");
        D_TESTS_EXPECT( (kept.is_ok())  &&
                        (lost.is_ok())  &&
                        (100.0L * std::fabs(kept.value() - exact) <
                             std::fabs(lost.value() - exact)),
                        "a million tenths in float: the compensated sum a "
                        "hundred times nearer than the plain one");
        D_TESTS_EXPECT( (std::isnan(m::parse("sqrt(k - 3)")
                                        .sum<double>("k", 1, 5)
                                        .value()))             &&
                        (d_tests_is_error(m::parse("k * z")
                                              .sum<double>("k", 1, 2),
                                          m::expr_status::unbound_variable,
                                          m::expr_no_offset,
                                          "the variable z is bound to no "
                                          "value"))            &&
                        (m::expr_product<double>(m::expr_term(), "k", 1, 2)
                             .error().status ==
                             m::expr_status::missing_operand)  &&
                        (m::parse("k +").sum<double>("k", 1, 2).is_err()),
                        "a NaN term, a NaN; an unbound variable, a term "
                        "made by default and a handle's error");

        return;
    }

    // d_tests_series_in
    //   in Type, by the method made by default: the sum of 1 / k^2 from
    // 1, pi^2 / 6; of (-1)^(k + 1) / k, log 2; of x^k / k! at x = 1 from 0,
    // e; and of 1 / 2^k from 0, 2, each within Type's tolerance; and, by
    // the direct method, 1 / 2^k's and e's.
    template<typename Type>
    bool
    d_tests_series_in()
    {
        const long double           bound  = d_tests_half_digits<Type>();
        const m::expr_series_options direct(m::expr_series_method::direct);

        return ( (d_tests_near(m::parse("1 / k ^ 2").series<Type>("k", 1),
                               1.644934066848226436472415166646L,
                               bound))  &&
                 (d_tests_near(m::parse("(-1) ^ (k + 1) / k")
                                   .series<Type>("k", 1),
                               0.693147180559945309417232121458L,
                               bound))  &&
                 (d_tests_near(m::parse("x ^ k / k!")
                                   .series<Type>("k", 0, m::at("x", 1)),
                               2.718281828459045235360287471353L,
                               bound))  &&
                 (d_tests_near(m::parse("1 / 2 ^ k").series<Type>("k", 0),
                               2.0L,
                               bound))  &&
                 (d_tests_near(m::parse("1 / 2 ^ k")
                                   .series<Type>("k",
                                                 0,
                                                 m::expr_bindings(),
                                                 direct),
                               2.0L,
                               bound))  &&
                 (d_tests_near(m::parse("1 / k!")
                                   .series<Type>("k",
                                                 0,
                                                 m::expr_bindings(),
                                                 direct),
                               2.718281828459045235360287471353L,
                               bound)) );
    }

    // d_tests_summation_series
    //   series in each type; those that do not converge: the harmonic
    // series, and 1 / k^2 by the direct method, in 4096 terms; terms that
    // grow past the type, an infinity; a NaN term, a NaN; 64 terms of 0 in
    // a row, the sum so far; the errors.
    void
    d_tests_summation_series()
    {
        m::expr_series_options few;
        m::expr_series_options few_direct(m::expr_series_method::direct);

        few.terms        = 4096;
        few_direct.terms = 4096;

        D_TESTS_EXPECT( d_tests_series_in<float>(),
                        "series in float within its tolerance");
        D_TESTS_EXPECT( d_tests_series_in<double>(),
                        "series in double within its tolerance");
        D_TESTS_EXPECT( d_tests_series_in<long double>(),
                        "series in long double within its tolerance");
        D_TESTS_EXPECT( (d_tests_is_error(m::parse("1 / k")
                                              .series<double>(
                                                  "k",
                                                  1,
                                                  m::expr_bindings(),
                                                  few),
                                          m::expr_status::no_convergence,
                                          m::expr_no_offset,
                                          "expr_series<Type>: the series has "
                                          "no sum within the tolerance"))     &&
                        (d_tests_is_error(m::parse("1 / k ^ 2")
                                              .series<double>(
                                                  "k",
                                                  1,
                                                  m::expr_bindings(),
                                                  few_direct),
                                          m::expr_status::no_convergence,
                                          m::expr_no_offset,
                                          "expr_series<Type>: the series has "
                                          "no sum within the tolerance")),
                        "the harmonic series, and 1 / k^2 directly, "
                        "no_convergence");
        D_TESTS_EXPECT( (std::isinf(m::parse("2 ^ k").series<float>("k", 0)
                                        .value()))   &&
                        (std::isinf(m::parse("2 ^ k").series<double>("k", 0)
                                        .value()))   &&
                        (std::isnan(m::parse("sqrt(-1 - k)")
                                        .series<double>("k", 0)
                                        .value()))   &&
                        (m::parse("0 * k").series<double>("k", 0).value() ==
                             0.0)                    &&
                        (d_tests_is_error(m::parse("k * z")
                                              .series<double>("k", 1),
                                          m::expr_status::unbound_variable,
                                          m::expr_no_offset,
                                          "the variable z is bound to no "
                                          "value"))  &&
                        (m::parse("k +").series<double>("k", 1).is_err()),
                        "terms past the type, an infinity; a NaN term, a "
                        "NaN; terms of 0, their sum; the errors");

        return;
    }

    // d_tests_limits_in
    //   in Type, from both sides: sin(x) / x and (1 - cos(x)) / x^2 at 0,
    // 1 and 1/2; (x^2 - 9) / (x - 3) at 3, 6; (1 + 1/x)^x at infinity, e;
    // atan(x) at minus infinity, -pi/2; each within Type's tolerance; 1 /
    // x^2 at 0, infinity, and -1 / x^2, minus infinity; x / abs(x) at 0 from
    // the right, 1, and from the left, -1.
    template<typename Type>
    bool
    d_tests_limits_in()
    {
        const long double          bound = d_tests_half_digits<Type>();
        const Type                 inf   =
            std::numeric_limits<Type>::infinity();
        const m::expr_limit_options right(m::expr_limit_side::right);
        const m::expr_limit_options left(m::expr_limit_side::left);
        const m::expr              sign  = m::parse("x / abs(x)");

        return ( (d_tests_near(m::parse("sin(x) / x").limit<Type>("x",
                                                                  Type(0)),
                               1.0L,
                               bound))      &&
                 (d_tests_near(m::parse("(1 - cos(x)) / x ^ 2")
                                   .limit<Type>("x", Type(0)),
                               0.5L,
                               bound))      &&
                 (d_tests_near(m::parse("(x ^ 2 - 9) / (x - 3)")
                                   .limit<Type>("x", Type(3)),
                               6.0L,
                               bound))      &&
                 (d_tests_near(m::parse("(1 + 1 / x) ^ x")
                                   .limit<Type>("x", inf),
                               2.718281828459045235360287471353L,
                               bound))      &&
                 (d_tests_near(m::parse("atan(x)").limit<Type>("x", -inf),
                               -1.570796326794896619231321691640L,
                               bound))      &&
                 (m::parse("1 / x ^ 2").limit<Type>("x", Type(0))
                      .value() == inf)      &&
                 (m::parse("-1 / x ^ 2").limit<Type>("x", Type(0))
                      .value() == -inf)     &&
                 (sign.limit<Type>("x", Type(0), m::expr_bindings(), right)
                      .value() == Type(1))  &&
                 (sign.limit<Type>("x", Type(0), m::expr_bindings(), left)
                      .value() == Type(-1)) );
    }

    // d_tests_summation_limits
    //   limits in each type; those there are none of: 1 / x and x / abs(x)
    // at 0, their sides differing; sin(1 / x) at 0, settling on none;
    // log(x) at 0 from below, not finite; a NaN point, a NaN; a step given;
    // a binding of the variable passed over; the errors.
    void
    d_tests_summation_limits()
    {
        m::expr_limit_options step;

        step.step = 0.5L;

        D_TESTS_EXPECT( d_tests_limits_in<float>(),
                        "limits in float within its tolerance");
        D_TESTS_EXPECT( d_tests_limits_in<double>(),
                        "limits in double within its tolerance");
        D_TESTS_EXPECT( d_tests_limits_in<long double>(),
                        "limits in long double within its tolerance");
        D_TESTS_EXPECT( (d_tests_is_error(m::parse("1 / x")
                                              .limit<double>("x", 0.0),
                                          m::expr_status::no_convergence,
                                          m::expr_no_offset,
                                          "expr_limit<Type>: the limits from "
                                          "below and above differ"))  &&
                        (d_tests_is_error(m::parse("x / abs(x)")
                                              .limit<double>("x", 0.0),
                                          m::expr_status::no_convergence,
                                          m::expr_no_offset,
                                          "expr_limit<Type>: the limits from "
                                          "below and above differ"))  &&
                        (d_tests_is_error(m::parse("sin(1 / x)")
                                              .limit<double>("x", 0.0),
                                          m::expr_status::no_convergence,
                                          m::expr_no_offset,
                                          "expr_limit<Type>: the values "
                                          "settle on none as x nears the "
                                          "point from above"))        &&
                        (d_tests_is_error(m::parse("log(x)")
                                              .limit<double>(
                                                  "x",
                                                  0.0,
                                                  m::expr_bindings(),
                                                  m::expr_limit_options(
                                                      m::expr_limit_side::
                                                          left)),
                                          m::expr_status::no_convergence,
                                          m::expr_no_offset,
                                          "expr_limit<Type>: the term is not "
                                          "finite below the point, as x "
                                          "nears it")),
                        "sides that differ, values that settle on none, a "
                        "value not finite: no_convergence");
        D_TESTS_EXPECT( (std::isnan(m::parse("x").limit<double>(
                                        "x",
                                        std::numeric_limits<double>::
                                            quiet_NaN()).value()))     &&
                        (d_tests_near(m::parse("sin(x) / x")
                                          .limit<double>("x",
                                                         0.0,
                                                         m::expr_bindings(),
                                                         step),
                                      1.0L,
                                      d_tests_half_digits<double>()))  &&
                        (d_tests_near(m::parse("x + 1")
                                          .limit<double>("x",
                                                         2.0,
                                                         m::at("x", 7)),
                                      3.0L,
                                      d_tests_half_digits<double>()))  &&
                        (d_tests_is_error(m::parse("x * z")
                                              .limit<double>("x", 1.0),
                                          m::expr_status::unbound_variable,
                                          m::expr_no_offset,
                                          "the variable z is bound to no "
                                          "value"))                    &&
                        (m::parse("x +").limit<double>("x", 0.0).is_err()),
                        "a NaN point, a NaN; a step given; a binding of the "
                        "variable passed over; the errors");

        return;
    }

    // d_tests_summation_taylor
    //   Taylor polynomials: exp, sin and 1 / (1 - x) about 0, x^3 about 2,
    // and cos to order 0, written as simplification writes them, their
    // coefficients exact rationals, exp's to order 20 among them; sqrt(x)
    // about a variable, its value near the point; abs(x) about 1 with x
    // declared real, x, and with none declared, the derivative's error;
    // a pole at the point, not_differentiable; a term or a point made by
    // default, missing_operand; the handle's, its declarations kept.
    void
    d_tests_summation_taylor()
    {
        const m::expr_result<m::expr_term> pole =
            m::expr_taylor(m::parse("1 / x").term(),
                           "x",
                           d_tests_point(0),
                           2);
        const m::expr                      root =
            m::parse("sqrt(x)").taylor("x", m::parse("a").term(), 2);
        const double                       near =
            std::sqrt(2.0) + 0.1 / (2.0 * std::sqrt(2.0)) -
            0.01 / (16.0 * std::sqrt(2.0));
        const m::expr                      exp20 =
            m::parse("exp(x)").taylor("x", d_tests_point(0), 20);

        D_TESTS_EXPECT( (m::parse("exp(x)").taylor("x", d_tests_point(0), 4)
                             .str() ==
                             "1 + x + (1/2) * x ^ 2 + (1/6) * x ^ 3 + "
                             "(1/24) * x ^ 4")         &&
                        (m::parse("sin(x)").taylor("x", d_tests_point(0), 7)
                             .str() ==
                             "x - (1/6) * x ^ 3 + (1/120) * x ^ 5 - "
                             "(1/5040) * x ^ 7")       &&
                        (m::parse("1 / (1 - x)")
                             .taylor("x", d_tests_point(0), 3).str() ==
                             "1 + x + x ^ 2 + x ^ 3")  &&
                        (m::parse("x ^ 3").taylor("x", d_tests_point(2), 5)
                             .str() ==
                             "8 + 12 * (x - 2) + 6 * (x - 2) ^ 2 + "
                             "(x - 2) ^ 3")            &&
                        (m::parse("cos(x)").taylor("x", d_tests_point(0), 0)
                             .str() == "1")            &&
                        (exp20.str().find("(1/2432902008176640000) * "
                                          "x ^ 20") != std::string::npos),
                        "polynomials as simplification writes them, their "
                        "coefficients exact, to 20!");
        D_TESTS_EXPECT( (root.ok())                                &&
                        (std::fabs(root.eval<double>(m::at("x", 2.1)
                                                         .at("a", 2.0))
                                       .value() - near) <= 1e-15)  &&
                        (m::parse("abs(x); x: real")
                             .taylor("x", d_tests_point(1), 2).str() ==
                             "x; x: real")                         &&
                        (m::parse("abs(x)")
                             .taylor("x",
                                     d_tests_point(1),
                                     2,
                                     m::declare("x", m::expr_domain::real))
                             .str() == "x; x: real")               &&
                        (!m::parse("abs(x)").taylor("x", d_tests_point(1), 2)
                              .ok())                               &&
                        (m::parse("abs(x)").taylor("x", d_tests_point(1), 2)
                             .error().status ==
                             m::expr_status::not_differentiable),
                        "about a variable; with x declared real, and "
                        "with none");
        D_TESTS_EXPECT( (d_tests_is_error(pole,
                                          m::expr_status::not_differentiable,
                                          m::expr_no_offset,
                                          "expr_taylor: the term's "
                                          "derivative of order 0 in x has no "
                                          "value at the point"))  &&
                        (m::expr_taylor(m::expr_term(),
                                        "x",
                                        d_tests_point(0),
                                        2).error().status ==
                             m::expr_status::missing_operand)     &&
                        (m::expr_taylor(m::parse("x").term(),
                                        "x",
                                        m::expr_term(),
                                        2).error().status ==
                             m::expr_status::missing_operand)     &&
                        (!m::parse("x +").taylor("x", d_tests_point(0), 2)
                              .ok()),
                        "a pole, not_differentiable; a term or a point made "
                        "by default, missing_operand; a handle's error");

        return;
    }

    // d_tests_summation_types
    //   the entries' and members' types, asserted.
    void
    d_tests_summation_types()
    {
        const m::expr                h = m::parse("k");
        const m::expr_term           t = h.term();
        const m::expr_bindings       b;
        const m::expr_sum_options    s;
        const m::expr_series_options r;
        const m::expr_limit_options  l;

        D_STATIC_ASSERT( (std::is_same<decltype(h.sum<float>(
                                           "k", 1, 2, b, s)),
                                       m::expr_result<float> >::value)        &&
                         (std::is_same<decltype(h.product<double>(
                                           "k", 1, 2, b)),
                                       m::expr_result<double> >::value)       &&
                         (std::is_same<decltype(h.series<long double>(
                                           "k", 1, b, r)),
                                       m::expr_result<long double> >::value)  &&
                         (std::is_same<decltype(h.limit<double>(
                                           "k", 0.0, b, l)),
                                       m::expr_result<double> >::value)       &&
                         (std::is_same<decltype(h.taylor("k", t, 2)),
                                       m::expr>::value)                       &&
                         (std::is_same<decltype(m::expr_sum<double>(
                                           t, "k", 1, 2, b, s)),
                                       m::expr_result<double> >::value)       &&
                         (std::is_same<decltype(m::expr_series<float>(
                                           t, "k", 1, b, r)),
                                       m::expr_result<float> >::value)        &&
                         (std::is_same<decltype(m::expr_taylor(
                                           t, "k", t, 2,
                                           m::expr_declarations())),
                                       m::expr_result<
                                           m::expr_term> >::value)            &&
                         (!std::is_convertible<m::expr_summation,
                                               m::expr_sum_options>::value)   &&
                         (!std::is_convertible<m::expr_series_method,
                                               m::expr_series_options
                                              >::value)                       &&
                         (!std::is_convertible<m::expr_limit_side,
                                               m::expr_limit_options>::value),
                         "the members, the entries and their options' "
                         "types; a summation, method or side no options "
                         "unasked");
        static_cast<void>(h);
        static_cast<void>(t);
        static_cast<void>(b);
        static_cast<void>(s);
        static_cast<void>(r);
        static_cast<void>(l);

        D_TESTS_EXPECT( true,
                        "the types asserted");

        return;
    }

}  // namespace

#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER


#endif  // DJINTERP_TESTS_CPP_MATH_EXPR_T_EXPR_FACE_SUMMATION_HPP
