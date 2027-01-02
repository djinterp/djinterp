/*******************************************************************************
* djinterp [math]                                          t_expr_face_calls.hpp
*
* One part of t_expr_face.cpp, the expression language's face test (S438), its
* section 20: step 27 (4c), its second part, the calls of a text that bind a
* variable of their own, sum, product, series, limit and taylor. The test
* includes the parts in order, one program; each part includes the one before
* it.
*   The calls in the table, each of its arity and no evaluator, and inf; sums
* and products as values, exact, of vectors and quaternions too, and in each
* type, the entries' own answers; series and limits in each type, in a
* complex one, as values, to infinity and from one side, and those with no
* value; the bounds a call does not take, and the context's options; a call
* compiled, its variables' order and its runs; the errors, each at its place
* in a text; Taylor polynomials written out; substitution that keeps a
* call's variable from the replacement's, simplification, what a call is
* known to be, and the derivative; and on 2,000 random terms of nested
* calls, the text read back, substitution against evaluation, and
* simplification and the compiled term against the fold.
*
*
* requires:  C++11 <--> C++26
* path:      /tests/djinterp/modules/math/cpp/expr/t_expr_face_calls.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.22
*                                                            revised: 2026.12.23
*******************************************************************************/

#ifndef DJINTERP_TESTS_CPP_MATH_EXPR_T_EXPR_FACE_CALLS_HPP
#define DJINTERP_TESTS_CPP_MATH_EXPR_T_EXPR_FACE_CALLS_HPP 1

#include "./t_expr_face_summation.hpp"  // the part before

#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// std
#include <cmath>   // std::fabs, std::isnan, std::isinf
#include <limits>  // std::numeric_limits
#include <string>  // std::string, std::to_string


namespace
{

    //==========================================================================
    // 20. THE CALLS THAT BIND A VARIABLE
    //==========================================================================

    // d_tests_call_value
    //   whether _text's value, its variables _bindings', is _want's, both
    // exact.
    bool
    d_tests_call_value(
        const char*             _text,
        const char*             _want,
        const m::expr_bindings& _bindings = m::expr_bindings()
    )
    {
        const m::expr_result<m::value> found =
            m::parse(_text).eval(_bindings);
        const m::expr_result<m::value> want  = m::parse(_want).eval();

        return ( (found.is_ok())  &&
                 (want.is_ok())   &&
                 (m::internal::expr_same_number(found.value(),
                                                want.value())) );
    }

    // d_tests_call_error
    //   whether _text's fold, as a value and in double, and its compiler,
    // or its program's run, give the same error, of _status.
    bool
    d_tests_call_error(
        const char*    _text,
        m::expr_status _status
    )
    {
        const m::expr                                  read     =
            m::parse(_text);
        const m::expr_result<m::value>                 as_value =
            read.eval();
        const m::expr_result<double>                   in_type  =
            read.eval<double>();
        const m::expr_result<m::expr_program<double> > made     =
            read.compile<double>();
        const m::expr_error                            compiled =
            ( (made.is_err())
                  ? made.error()
                  : made.value().run(m::expr_bindings()).error() );

        return ( (as_value.is_err())                    &&
                 (in_type.is_err())                     &&
                 (as_value.error().status == _status)   &&
                 (in_type.error() == as_value.error())  &&
                 (compiled == in_type.error()) );
    }

    // d_tests_call_nowhere
    //   whether _text has no value: a NaN in double, a domain error as a
    // value.
    bool
    d_tests_call_nowhere(
        const char* _text
    )
    {
        const m::expr                  read     = m::parse(_text);
        const m::expr_result<m::value> as_value = read.eval();
        const m::expr_result<double>   in_type  = read.eval<double>();
        dj_math_value_error            code     = D_MATH_VALUE_ERROR_POLE;

        return ( (as_value.is_ok())                   &&
                 (as_value.value().to(code))          &&
                 (code == D_MATH_VALUE_ERROR_DOMAIN)  &&
                 (in_type.is_ok())                    &&
                 (std::isnan(in_type.value())) );
    }

    // d_tests_calls_table
    //   the six calls in the standard table, each of its arity and no
    // evaluator; and inf, infinity in each type.
    void
    d_tests_calls_table()
    {
        static const struct
        {
            const char*  name;
            std::size_t  least;
            std::size_t  greatest;
        } calls[] = { { "sum", 4, 4 }, { "product", 4, 4 },
                      { "series", 3, 3 }, { "limit", 3, 4 },
                      { "taylor", 4, 5 }, { "integral", 4, 4 } };

        bool fine = true;

        for (std::size_t i = 0; i < 6; ++i)
        {
            const m::expr_function* const entry =
                m::expr_standard_functions().find(calls[i].name);

            fine = ( (fine)                                   &&
                     (entry != D_NULLPTR)                     &&
                     (entry->min_arity == calls[i].least)     &&
                     (entry->max_arity == calls[i].greatest)  &&
                     (entry->evaluate_double == D_NULLPTR)    &&
                     (entry->evaluate_value == D_NULLPTR)     &&
                     (entry->partial == D_NULLPTR) );
        }

        const m::expr_named_constant* const inf =
            m::expr_standard_constants().find("inf");
        double                              as_value = 0.0;

        D_TESTS_EXPECT( fine,
                        "sum, product, series, limit, taylor and integral in "
                        "the table, each of its arity, and no evaluator");
        D_TESTS_EXPECT( (inf != D_NULLPTR)                 &&
                        (std::isinf(inf->as_float))        &&
                        (std::isinf(inf->as_double))       &&
                        (std::isinf(inf->as_long_double))  &&
                        (inf->as_double > 0.0)             &&
                        (inf->as_value.to(as_value))       &&
                        (std::isinf(as_value))             &&
                        (m::parse("-inf").eval<double>().value() < 0.0),
                        "inf, infinity, in each type and as a value");

        return;
    }

    // d_tests_calls_sums_in
    //   in Type: a call of sum and of product give the entries' answers, of
    // the same body and bounds, bit for bit where Type is evaluated as
    // itself; a call in a call; no term; and a call's variable its own.
    template<typename Type>
    bool
    d_tests_calls_sums_in()
    {
        const Type        tenth   =
            m::parse("sum(0.1, k, 1, 1000)").eval<Type>().value();
        const Type        entry   =
            m::parse("0.1").sum<Type>("k", 1, 1000).value();
        const long double epsilon = static_cast<long double>(
            std::numeric_limits<Type>::epsilon());

        return ( (std::fabs(static_cast<long double>(tenth) -
                            static_cast<long double>(entry)) <=
                      ( (D_MATH_DBL_EVAL_WIDE != 0) ? 400.0L * epsilon
                                                    : 0.0L ))  &&
                 (m::parse("sum(k, k, 1, 100)").eval<Type>().value() ==
                      Type(5050))                              &&
                 (m::parse("product(k, k, 1, 10)").eval<Type>().value() ==
                      Type(3628800))                           &&
                 (m::parse("sum(k, k, 5, 1)").eval<Type>().value() ==
                      Type(0))                                 &&
                 (m::parse("product(k, k, 5, 1)").eval<Type>().value() ==
                      Type(1))                                 &&
                 (m::parse("sum(sum(j * k, j, 1, k), k, 1, 10)")
                      .eval<Type>().value() == Type(1705))     &&
                 (m::parse("sum(k, k, 1, 3) + k")
                      .eval<Type>(m::at("k", 100)).value() == Type(106)) );
    }

    // d_tests_calls_sums
    //   sums and products: exact as values, of vectors and of quaternions
    // too, their options read; and in each type.
    void
    d_tests_calls_sums()
    {
        m::expr_context plain;

        plain.sums = m::expr_sum_options(m::expr_summation::plain);

        const m::expr tenth  = m::parse("0.1");
        const m::expr tenths = m::parse("sum(0.1, k, 1, 100000)");

        D_TESTS_EXPECT( (d_tests_call_value("sum(1 / k, k, 1, 10)",
                                            "7381 / 2520"))            &&
                        (d_tests_call_value("sum(k ^ 2, k, 1, n)",
                                            "385",
                                            m::at("n", 10)))           &&
                        (d_tests_call_value("product(k, k, 1, 20)",
                                            "20!"))                    &&
                        (d_tests_call_value("sum(k, k, -3, 3)", "0"))  &&
                        (d_tests_call_value("sum(k, k, 5, 1)", "0"))   &&
                        (d_tests_call_value("product(k, k, 5, 1)",
                                            "1"))                      &&
                        (d_tests_call_value("sum(k, k, 1, n)",
                                            "6",
                                            m::at("n", 3.0))),
                        "sums and products as values, exact; of no term 0 "
                        "and 1; a bound a whole number of any kind");
        D_TESTS_EXPECT( (m::parse("sum([k, k ^ 2], k, 1, 3) = [6, 14]")
                             .eval().value() == m::value(true))  &&
                        (m::parse("product([1, k; 0, 1], k, 1, 3) = "
                                  "[1, 6; 0, 1]")
                             .eval().value() == m::value(true))  &&
                        (m::parse("sum(jm * k, k, 1, 3) = 6 * jm")
                             .eval().value() == m::value(true))  &&
                        (d_tests_call_value("sum(im ^ k, k, 0, 2)",
                                            "im")),
                        "sums of vectors, products of matrices in their "
                        "order, sums of quaternions and complex numbers");
        D_TESTS_EXPECT( (d_tests_calls_sums_in<float>())   &&
                        (d_tests_calls_sums_in<double>())  &&
                        (d_tests_calls_sums_in<long double>()),
                        "in each type the entries' answers; nested, of no "
                        "term, and a call's variable apart from the term's");
        D_TESTS_EXPECT( (tenths.eval<float>().value() ==
                             tenth.sum<float>("k", 1, 100000).value())  &&
                        (tenths.eval<float>(m::expr_bindings(),
                                            plain).value() ==
                             tenth.sum<float>("k",
                                              1,
                                              100000,
                                              m::expr_bindings(),
                                              plain.sums).value())      &&
                        (std::fabs(tenths.eval<float>().value() -
                                   10000.0f) < 0.01f),
                        "a sum compensated by default, plain where the "
                        "context says, each the entry's");

        return;
    }

    // d_tests_calls_limits_in
    //   in Type: a call of series and of limit give the entries' answers; a
    // sum to infinity a series; a limit from each side, and at each
    // infinity.
    template<typename Type>
    bool
    d_tests_calls_limits_in()
    {
        const long double half = d_tests_half_digits<Type>();
        const Type        inf  = std::numeric_limits<Type>::infinity();

        return ( (d_tests_near(m::parse("series(1 / k ^ 2, k, 1)")
                                   .eval<Type>(),
                               1.644934066848226436472415166646L,
                               2.0L * half))  &&
                 (d_tests_near(m::parse("sum(x ^ k / k!, k, 0, inf)")
                                   .eval<Type>(m::at("x", 1)),
                               2.718281828459045235360287471353L,
                               4.0L * half))  &&
                 (d_tests_near(m::parse("limit(sin(x) / x, x, 0)")
                                   .eval<Type>(),
                               1.0L,
                               2.0L * half))  &&
                 (d_tests_near(m::parse("limit((1 + a / x) ^ x, x, inf)")
                                   .eval<Type>(m::at("a", 1)),
                               2.718281828459045235360287471353L,
                               8.0L * half))  &&
                 (d_tests_near(m::parse("limit(atan(x), x, -inf)")
                                   .eval<Type>(),
                               -1.570796326794896619231321691640L,
                               4.0L * half))  &&
                 (m::parse("limit(1 / x, x, 0, right)").eval<Type>()
                      .value() == inf)        &&
                 (m::parse("limit(1 / x, x, 0, left)").eval<Type>()
                      .value() == -inf)       &&
                 (m::parse("limit(1 / x ^ 2, x, 0, both)").eval<Type>()
                      .value() == inf) );
    }

    // d_tests_calls_limits
    //   series and limits, in each type and as values; in a complex type of
    // their parts; those with no value; and the context's options.
    void
    d_tests_calls_limits()
    {
        typedef m::complex<double> number;

        m::expr_context right;
        m::expr_context few;

        right.limits = m::expr_limit_options(m::expr_limit_side::right);
        few.series.terms = 3;

        const m::expr_result<number> geometric =
            m::parse("series((im / 2) ^ k, k, 0)").eval<number>();
        const m::expr_result<number> turned    =
            m::parse("limit(sin(x) * im / x, x, 0)").eval<number>();
        const m::expr_result<number> real      =
            m::parse("sum(k, k, 1, 4)").eval<number>();

        D_TESTS_EXPECT( (d_tests_calls_limits_in<float>())   &&
                        (d_tests_calls_limits_in<double>())  &&
                        (d_tests_calls_limits_in<long double>()),
                        "series, sums to infinity and limits, from each "
                        "side and at each infinity, in each type");
        D_TESTS_EXPECT( (geometric.is_ok())                                 &&
                        (std::fabs(geometric.value().real() - 0.8) < 1e-7)  &&
                        (std::fabs(geometric.value().imag() - 0.4) < 1e-7)  &&
                        (turned.is_ok())                                    &&
                        (std::fabs(turned.value().real()) < 1e-7)           &&
                        (std::fabs(turned.value().imag() - 1.0) < 1e-7)     &&
                        (real.is_ok())                                      &&
                        (real.value() == number(10.0, 0.0)),
                        "in a complex type, of a value's parts, and a sum "
                        "of real numbers real");
        D_TESTS_EXPECT( (d_tests_near(m::parse("series(1 / 2 ^ k, k, 0)")
                                          .eval().value(),
                                      2.0L,
                                      1e-9L))  &&
                        (d_tests_near(m::parse("limit(sin(x) / x, x, a)")
                                          .eval(m::at("a", 0)).value(),
                                      1.0L,
                                      1e-9L))  &&
                        (d_tests_near(m::parse("imag(series((im / 2) ^ k,"
                                               " k, 0))")
                                          .eval().value(),
                                      0.4L,
                                      1e-9L)),
                        "series and limits as values, a long double's or "
                        "its complex number");
        D_TESTS_EXPECT( (d_tests_call_nowhere("series(1 / k, k, 1)"))      &&
                        (d_tests_call_nowhere("series((-1) ^ k, k, 0)"))   &&
                        (d_tests_call_nowhere("limit(1 / x, x, 0)"))       &&
                        (d_tests_call_nowhere("limit(sin(1 / x), x, 0)"))  &&
                        (m::parse("limit(1 / x, x, 0)")
                             .eval<double>(m::expr_bindings(), right)
                             .value() > 0.0)                               &&
                        (std::isnan(m::parse("series(1 / k ^ 2, k, 1)")
                                        .eval<double>(m::expr_bindings(),
                                                      few).value())),
                        "one that does not converge a NaN, and a domain "
                        "error as a value; the context's side and terms");
        D_TESTS_EXPECT( (std::isinf(m::parse(
                             "piecewise(when(r < 1, series(r ^ k, k, 0)), "
                             "otherwise(inf))")
                                 .eval<double>(m::at("r", 2)).value()))   &&
                        (d_tests_near(m::parse(
                             "piecewise(when(r < 1, series(r ^ k, k, 0)), "
                             "otherwise(inf))")
                                 .eval<double>(m::at("r", 0.5)),
                                      2.0L,
                                      1e-7L)),
                        "a series with no value in a branch not taken");

        return;
    }

    // d_tests_calls_bounds
    //   the bounds a call does not take, and the most terms.
    void
    d_tests_calls_bounds()
    {
        m::expr_context few;
        m::expr_context any;

        few.most_terms = 10;
        any.most_terms = 0;

        D_TESTS_EXPECT( (d_tests_call_nowhere("sum(k, k, 1, 5 / 2)"))    &&
                        (d_tests_call_nowhere("sum(k, k, 1 / 2, 3)"))    &&
                        (d_tests_call_nowhere("product(k, k, 1, inf)"))  &&
                        (d_tests_call_nowhere("sum(k, k, -inf, 1)"))     &&
                        (d_tests_call_nowhere("series(1 / k ^ 2, k, "
                                              "3 / 2)"))                 &&
                        (d_tests_call_nowhere("sum(k, k, 1, 10 ^ 9)")),
                        "a bound that is not whole, an infinity where none "
                        "is taken, and past the most terms: no value");
        D_TESTS_EXPECT( (std::isnan(m::parse("sum(k, k, 1, 11)")
                                        .eval<double>(m::expr_bindings(),
                                                      few).value()))  &&
                        (m::parse("sum(k, k, 1, 10)")
                             .eval<double>(m::expr_bindings(), few)
                             .value() == 55.0)                        &&
                        (m::parse("sum(1, k, 1, 17000000)")
                             .eval<double>(m::expr_bindings(), any)
                             .value() == 17000000.0)                  &&
                        (m::expr_context().most_terms ==
                             D_CFG_MATH_EXPR_SUM_TERMS)               &&
                        (D_CFG_MATH_EXPR_SUM_TERMS == 16777216),
                        "the context's most terms, 2^24 by default, 0 for "
                        "any number");

        return;
    }

    // d_tests_calls_compiled
    //   a call compiled: the term's variables, left to right, the call's own
    // not among them; run at many values, the fold's bits; the first
    // variable no binding gives, in the fold's order; and a copy's runs.
    void
    d_tests_calls_compiled()
    {
        const m::expr read =
            m::parse("sum(y * x ^ k, k, a, n) + limit(z * t, t, a) - k");
        const std::vector<std::string> names = m::expr_variables(read.term());
        const m::expr_result<m::expr_program<double> > made =
            read.compile<double>();
        bool                           fine  = made.is_ok();

        for (int i = 0; ( (fine) && (i < 20) ); ++i)
        {
            const m::expr_program<double> copy = made.value();
            const m::expr_bindings        at   =
                m::at("x", 0.25 * i - 2.0).at("y", 1.5).at("a", i % 3)
                    .at("n", i % 7).at("z", 0.5 * i).at("k", 0.125 * i);
            const double                  want =
                read.eval<double>(at).value();

            fine = ( (copy.run(at).is_ok())          &&
                     (copy.run(at).value() == want)  &&
                     (copy.run(std::vector<m::value>{
                          m::value(1.5), m::value(0.25 * i - 2.0),
                          m::value(i % 3), m::value(i % 7),
                          m::value(0.5 * i), m::value(0.125 * i) }) ==
                          want) );
        }

        const m::expr_result<double> first =
            made.value().run(m::at("y", 1).at("a", 1).at("n", 2));

        D_TESTS_EXPECT( (names == std::vector<std::string>{
                             "y", "x", "a", "n", "z", "k" }),
                        "a term's variables, a call's own not among them");
        D_TESTS_EXPECT( fine,
                        "a call compiled: each run the fold's answer, by "
                        "values and by bindings, a copy's too");
        D_TESTS_EXPECT( (first.is_err())                        &&
                        (first.error().status ==
                             m::expr_status::unbound_variable)  &&
                        (first.error() ==
                             read.eval<double>(
                                 m::at("y", 1).at("a", 1).at("n", 2))
                                 .error())                      &&
                        (first.error().message.find(" x ") !=
                             std::string::npos),
                        "the first variable no binding gives, in a call's "
                        "body, as the fold finds it");

        return;
    }

    // d_tests_calls_errors
    //   the errors: of arguments, of what a call binds, at its place in a
    // text; of a body no index reaches; and Taylor's in a fold.
    void
    d_tests_calls_errors()
    {
        typedef m::expr_status status;

        const m::expr      number = m::parse("1 + sum(k, 3, 1, 2)");
        const m::expr      named  = m::parse("sum(k, pi, 1, 2)");
        const m::expr      sum    = m::parse("sum(k, (k + 1), 1, 2)");
        const m::expr      side   = m::parse("limit(1 / x, x, 0, up)");
        const m::expr_term made   =
            m::expr_call("sum",
                         std::vector<m::expr_term>(4, d_tests_point(1)));
        const m::expr_term taylor = m::parse("taylor(x, x, 0, 1)").term();

        D_TESTS_EXPECT( (d_tests_call_error("sum(k, k, 1)",
                                            status::wrong_arity))       &&
                        (d_tests_call_error("series(k, k, 1, 2)",
                                            status::wrong_arity))       &&
                        (d_tests_call_error("sum(foo(k), k, 5, 1)",
                                            status::unknown_name))      &&
                        (d_tests_call_error("sum(y, k, 5, 1)",
                                            status::unbound_variable))  &&
                        (d_tests_call_error("sum(k, k, 1, n)",
                                            status::unbound_variable))  &&
                        (d_tests_call_error("sum(sqrt(k, k), k, 1, bar)",
                                            status::wrong_arity)),
                        "a call's errors, its body's before its bounds', a "
                        "body's of no term too, alike in both folds and the "
                        "compiler");
        D_TESTS_EXPECT( (number.error().status == status::bad_binding)  &&
                        (number.error().offset == 11)                   &&
                        (named.error().status == status::bad_binding)   &&
                        (named.error().offset == 7)                     &&
                        (sum.error().status == status::bad_binding)     &&
                        (side.error().status == status::bad_binding)    &&
                        (side.error().offset == 19),
                        "a second argument that is no variable, and a side "
                        "that is none, at their places in the text");
        D_TESTS_EXPECT( (m::expr_evaluate<double>(made).error().status ==
                             status::bad_binding)   &&
                        (m::expr_derivative(made, "x").error().status ==
                             status::bad_binding)   &&
                        (m::expr_evaluate<double>(taylor).error().status ==
                             status::not_expanded)  &&
                        (m::expr_compile<double>(taylor).error().status ==
                             status::not_expanded)  &&
                        (m::expr_derivative(taylor, "x").error().status ==
                             status::not_expanded),
                        "a term made by hand that binds badly; a call of "
                        "taylor a fold meets before it is written out");

        return;
    }

    // d_tests_calls_taylor
    //   a call of taylor: kept by a text, written out by expand and every
    // member that computes; read at another place; its point the term's
    // variable; in a sum; and its order's errors.
    void
    d_tests_calls_taylor()
    {
        const m::expr exponential = m::parse("taylor(exp(x), x, 0, 3)");

        D_TESTS_EXPECT( (exponential.str() == "taylor(exp(x), x, 0, 3)")   &&
                        (exponential.expand().str() ==
                             "1 + x + (1/2) * x ^ 2 + (1/6) * x ^ 3")      &&
                        (exponential.simplify().str() ==
                             exponential.expand().str())                   &&
                        (d_tests_call_value("taylor(exp(x), x, 0, 3)",
                                            "8 / 3",
                                            m::at("x", 1)))                &&
                        (exponential.diff("x").str() ==
                             "1 + x + (1/2) * x ^ 2")                      &&
                        (exponential.eval<double>(m::at("x", 1)).is_ok())  &&
                        (exponential.compile<double>().is_ok()),
                        "taylor written as the text has it, and written out "
                        "by expand, and by each member that computes");
        D_TESTS_EXPECT( (d_tests_call_value("taylor(exp(x), x, 0, 2, 2)",
                                            "5"))            &&
                        (exponential.subs("x", m::parse("y")).str() ==
                             "taylor(exp(x), x, 0, 3, y)")   &&
                        (d_tests_call_value("taylor(x ^ 2, x, x + 1, 1)",
                                            "3",
                                            m::at("x", 2)))  &&
                        (d_tests_call_value("sum(taylor(x ^ 3, x, k, 3), "
                                            "k, 1, 3)",
                                            "24",
                                            m::at("x", 2))),
                        "read at another place; about a point that reads "
                        "the term's variable of its name; and in a sum");
        D_TESTS_EXPECT( (m::parse("taylor(exp(x), x, 0, n)").expand()
                             .error().status ==
                             m::expr_status::not_expanded)        &&
                        (m::parse("taylor(exp(x), x, 0, -1)").eval()
                             .error().status ==
                             m::expr_status::not_expanded)        &&
                        (m::parse("taylor(exp(x), x, 0, 65)").simplify()
                             .error().status ==
                             m::expr_status::not_expanded)        &&
                        (m::parse("taylor(1 / x, x, 0, 1)").expand()
                             .error().status ==
                             m::expr_status::not_differentiable)  &&
                        (D_CFG_MATH_EXPR_TAYLOR_ORDER == 64),
                        "an order that is no whole number from 0, or above "
                        "the knob's; and expr_taylor's own error");

        return;
    }

    // d_tests_calls_rewrites
    //   substitution, a call's variable never taking the replacement's;
    // simplification, its index an integer in its body; what a call is
    // known to be; and the derivative.
    void
    d_tests_calls_rewrites()
    {
        const m::expr sum = m::parse("sum(x * k, k, 1, n)");

        D_TESTS_EXPECT( (sum.subs("x", m::parse("k + 1")).str() ==
                             "sum((k + 1) * k_1, k_1, 1, n)")  &&
                        (sum.subs("k", m::parse("7")).str() ==
                             sum.str())                        &&
                        (sum.subs("n", m::parse("k")).str() ==
                             "sum(x * k, k, 1, k)")            &&
                        (m::parse("sum(x * k * k_1, k, 1, 2)")
                             .subs("x", m::parse("k")).str() ==
                             "sum(k * k_2 * k_1, k_2, 1, 2)")  &&
                        (m::parse("limit(1 / x, x, a, right)")
                             .subs("right", m::parse("3"))
                             .subs("a", m::parse("x")).str() ==
                             "limit(1 / x, x, x, right)"),
                        "substitution: the bounds always, a body where the "
                        "call does not bind the name, its own renamed where "
                        "the replacement reads it");
        D_TESTS_EXPECT( (m::parse("sum(k ^ 2, k, 1, 10)").simplify().str() ==
                             "385")                                 &&
                        (m::parse("sum(x * k + x * k, k, 1, n)").simplify()
                             .str() == "sum(2 * x * k, k, 1, n)")   &&
                        (m::parse("sum(sqrt(k ^ 2), k, 1, n)").simplify()
                             .str() == "sum(abs(k), k, 1, n)")      &&
                        (m::parse("sum(sqrt(k ^ 2), k, 1, n) + sqrt(k ^ 2)")
                             .simplify().str() ==
                             "sum(abs(k), k, 1, n) + sqrt(k ^ 2)")  &&
                        (m::parse("sum(1 / k, k, 1, 1025)").simplify()
                             .str() == "sum(1 / k, k, 1, 1025)")    &&
                        (m::parse("0 * sum(k, k, 1, n)").simplify().str() ==
                             "0"),
                        "simplification: exact sums folded, to the knob's "
                        "terms; an index an integer in its body alone");
        D_TESTS_EXPECT( (m::expr_known_integer(
                             m::parse("sum(k ^ 2, k, 1, n)").term(),
                             m::expr_declarations()))                     &&
                        (m::expr_known_real(
                             m::parse("series(1 / k ^ 2, k, 1)").term(),
                             m::expr_declarations()))                     &&
                        (!m::expr_known_real(
                             m::parse("sum(x * k, k, 1, n)").term(),
                             m::expr_declarations()))                     &&
                        (m::expr_known_positive(
                             m::parse("product(p, k, 1, n)").term(),
                             m::declare("p", m::expr_domain::positive)))  &&
                        (!m::expr_known_positive(
                             m::parse("sum(p, k, 1, n)").term(),
                             m::declare("p", m::expr_domain::positive))),
                        "what a call is known to be, by its body");
        D_TESTS_EXPECT( (m::parse("sum(x ^ k, k, 0, n)").diff("x").str() ==
                             "sum(k * x ^ (k - 1), k, 0, n)")     &&
                        (m::parse("sum(x, x, 1, 3)").diff("x").str() ==
                             "0")                                 &&
                        (m::parse("product(x ^ k, k, 1, n); x: positive")
                             .diff("x")
                             .eval<double>(m::at("x", 2).at("n", 3))
                             .value() == 192.0)                   &&
                        (m::parse("series(x ^ k, k, 0)").diff("x")
                             .error().status ==
                             m::expr_status::not_differentiable)  &&
                        (m::parse("sum(x ^ k / k!, k, 0, inf)").diff("x")
                             .error().status ==
                             m::expr_status::not_differentiable)  &&
                        (m::parse("sum(k, k, 1, x)").diff("x")
                             .error().status ==
                             m::expr_status::not_differentiable),
                        "a finite sum's derivative term by term, a product's "
                        "of positive factors by its logarithm, and none of a "
                        "series, a limit or a bound");

        const m::expr product = m::parse("product(x + k, k, 1, n)").diff("x");

        D_TESTS_EXPECT( (product.str() ==
                             "sum(product(x + k, k, 1, k_1 - 1) * "
                             "product(x + k, k, k_1 + 1, n), k_1, 1, n)")  &&
                        (d_tests_call_value(product.str().c_str(),
                                            "47",
                                            m::at("x", 2).at("n", 3)))     &&
                        (d_tests_call_value(product.str().c_str(),
                                            "2",
                                            m::at("x", -1).at("n", 3)))    &&
                        (d_tests_call_value(product.str().c_str(),
                                            "0",
                                            m::at("x", 2).at("n", 0)))     &&
                        (d_tests_call_value(
                             m::parse("product(k * x + k_1, k, k, k + 1)")
                                 .diff("x").str().c_str(),
                             "23",
                             m::at("x", 2).at("k", 1).at("k_1", 5)))       &&
                        (m::parse(m::parse("product([x, k; 0, 1], k, 1, 2)")
                                      .diff("x").str() +
                                  " = [10, 2; 0, 0]")
                             .eval(m::at("x", 5)).value() == m::value(true)),
                        "any other product's by the product rule, a factor of "
                        "0 or of matrices among them, its index apart");

        return;
    }

    // d_tests_call_text
    //   a random term of whole numbers, x, y, j and k, + - * and calls of sum
    // and product that bind j or k, _depth deep at most: a text in brackets.
    std::string
    d_tests_call_text(
        d_tests_rng& _rng,
        int          _depth
    )
    {
        static const char* const names[] = { "x", "y", "j", "k" };
        static const char* const signs[] = { " + ", " - ", " * " };

        // a leaf
        if ( (_depth == 0) || (_rng.below(6) == 0) )
        {
            return ( (_rng.below(3) == 0)
                         ? std::to_string(_rng.below(4))
                         : std::string(names[_rng.below(4)]) );
        }

        // a call: its bounds leaves
        if (_rng.below(5) < 2)
        {
            const std::string of    = names[2 + _rng.below(2)];
            const std::string from  = d_tests_call_text(_rng, 0);
            const std::string to    = d_tests_call_text(_rng, 0);
            const bool        times = (_rng.below(3) == 0);

            return ( (times) ? "product(" : "sum(" ) +
                   d_tests_call_text(_rng, _depth - 1) + ", " + of + ", " +
                   from + ", " + to + ")";
        }

        const std::string left  = d_tests_call_text(_rng, _depth - 1);
        const std::string right = d_tests_call_text(_rng, _depth - 1);

        return "(" + left + signs[_rng.below(3)] + right + ")";
    }

    // d_tests_calls_random
    //   2,000 random terms: read back from its text the same term; a
    // variable put in place of by a term of the calls' names, the value of
    // the term at that term's value; simplified, the same value; and in
    // double, the compiled term's runs the fold's. Exact values alone are
    // compared.
    void
    d_tests_calls_random()
    {
        d_tests_rng            rng(20261222u);
        const m::expr_bindings at       =
            m::at("x", 2).at("y", -1).at("j", 1).at("k", 3);
        long                   read     = 0;
        long                   put      = 0;
        long                   simpler  = 0;
        long                   compiled = 0;
        long                   compared = 0;

        for (int i = 0; i < 2000; ++i)
        {
            const std::string text = d_tests_call_text(rng, 4);
            const m::expr     term = m::parse(text);
            const m::expr     by   = m::parse(d_tests_call_text(rng, 1));
            const m::value    of   = by.eval(at).value();
            const std::string name = ( (rng.below(2) == 0) ? "x" : "y" );
            m::expr_bindings  there = at;

            there.at(name, of);

            const m::value    here  = term.eval(at).value();
            const m::value    want  = term.eval(there).value();

            read += ( (d_tests_same(m::parse(term.str()).term(),
                                    term.term())) ? 1 : 0 );
            compiled += ( (term.compile<double>().value().run(at).value() ==
                               term.eval<double>(at).value()) ? 1 : 0 );

            // past the exact kinds: no equality to ask
            if ( (!here.is_exact()) || (!want.is_exact()) )
            {
                continue;
            }

            ++compared;
            put     += ( (term.subs(name, by).eval(at).value() == want)
                             ? 1 : 0 );
            simpler += ( (term.simplify().eval(at).value() == here)
                             ? 1 : 0 );
        }

        D_TESTS_EXPECT( (read == 2000) && (compiled == 2000),
                        "2,000 random terms of nested calls, each read back "
                        "from its text, and compiled to the fold's answer");
        D_TESTS_EXPECT( (compared > 1800)  &&
                        (put == compared)  &&
                        (simpler == compared),
                        "of those of exact values, each with a variable put "
                        "in place of, and simplified, its value kept");

        return;
    }

    // d_tests_calls_types
    //   the entries' types.
    void
    d_tests_calls_types()
    {
        D_STATIC_ASSERT( (std::is_same<
                              decltype(m::expr_bound_of(
                                  std::declval<const m::expr_term&>())),
                              m::expr_result<m::expr_bound> >::value),
                         "expr_bound_of gives a result");
        D_STATIC_ASSERT( (std::is_same<
                              decltype(m::expr_expand(
                                  std::declval<const m::expr_term&>())),
                              m::expr_result<m::expr_term> >::value),
                         "expr_expand gives a result");
        D_STATIC_ASSERT( (std::is_same<
                              decltype(std::declval<const m::expr&>()
                                           .expand()),
                              m::expr>::value),
                         "expand makes a handle");

        const m::expr_term            call  =
            m::parse("limit(x, x, 0, left)").term();
        const m::expr_bound           bound =
            m::expr_bound_of(call).value();

        D_TESTS_EXPECT( (bound.binding == m::expr_binding::limit)        &&
                        (bound.variable == "x")                          &&
                        (bound.bounds.size() == 1)                       &&
                        (bound.sided)                                    &&
                        (bound.side == m::expr_limit_side::left)         &&
                        (d_tests_same(m::expr_bound_term(bound), call))  &&
                        (m::expr_binding_of(m::expr_op::call("sin")) ==
                             m::expr_binding::none),
                        "what a call binds read, and written back");

        return;
    }

}  // namespace

#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER


#endif  // DJINTERP_TESTS_CPP_MATH_EXPR_T_EXPR_FACE_CALLS_HPP
