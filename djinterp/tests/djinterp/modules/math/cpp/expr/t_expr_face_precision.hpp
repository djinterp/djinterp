/*******************************************************************************
* djinterp [math]                                      t_expr_face_precision.hpp
*
* One part of t_expr_face.cpp, the expression language's face test (S438), its
* section 26: what a term itself is computed in (S825). The test includes the
* parts in order, one program; each part includes the one before it.
*   The options and the knobs; fourteen terms whose parts cancel, at one point
* each, in float, double and long double: in pairs of doubles the nearest value,
* where they are needed within the units allowed, and in the type itself as many
* digits as are left; the second derivatives of 100 random functions, where they
* are needed against always; complex numbers, a value, a compiled term's runs, a
* floor and a condition; terms and calls some of whose numbers lie past double's
* range, which is that of pairs; and some that are complex on the way; the edges
* of a remainder and of 0; and errors.
*
*
* requires:  C++11 <--> C++26
* path:      /tests/djinterp/modules/math/cpp/expr/t_expr_face_precision.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.26
*                                                            revised: 2026.12.26
*******************************************************************************/

#ifndef DJINTERP_TESTS_CPP_MATH_EXPR_T_EXPR_FACE_PRECISION_HPP
#define DJINTERP_TESTS_CPP_MATH_EXPR_T_EXPR_FACE_PRECISION_HPP 1

#include "./t_expr_face_case.hpp"  // the part before

#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// std
#include <cmath>    // std::fabs, std::isfinite
#include <cstddef>  // std::size_t
#include <limits>   // std::numeric_limits
#include <string>   // std::string
#include <vector>   // std::vector
// djinterp
#include "../../../../../../inc/djinterp/modules/math/cpp/complex.hpp"


namespace
{
    //==========================================================================
    // 26. WHAT A TERM IS COMPUTED IN
    //==========================================================================

    // d_tests_precision_of
    //   the context made by default, but for a term's precision.
    m::expr_context
    d_tests_precision_of(
        m::expr_working_precision _precision
    )
    {
        m::expr_context context;

        context.precision = _precision;

        return context;
    }

    // d_tests_precision_knobs
    //   a context's precision made by default, the knobs'; and the enum's
    // values cfg_expr.h's.
    void
    d_tests_precision_knobs()
    {
        const m::expr_context context;

        D_TESTS_EXPECT( (static_cast<int>(context.precision) ==
                             D_CFG_MATH_EXPR_PRECISION)  &&
                        (context.precision_units ==
                             D_CFG_MATH_EXPR_PRECISION_UNITS),
                        "a term's precision made by default, the knobs'");
        D_TESTS_EXPECT( (static_cast<int>(m::expr_working_precision::own) ==
                             D_CFG_MATH_EXPR_PRECISION_OWN)    &&
                        (static_cast<int>(m::expr_working_precision::wide) ==
                             D_CFG_MATH_EXPR_PRECISION_WIDE)   &&
                        (static_cast<int>(m::expr_working_precision::pairs) ==
                             D_CFG_MATH_EXPR_PRECISION_PAIRS)  &&
                        (static_cast<int>(
                             m::expr_working_precision::needed) ==
                             D_CFG_MATH_EXPR_PRECISION_NEEDED),
                        "each precision, cfg_expr.h's");

        return;
    }

    // d_tests_cancelled
    //   struct: a term in x, a number for it, and its value there, to 25
    // digits, by mpmath.
    struct d_tests_cancelled
    {
        const char* term;
        double      x;
        long double want;
    };

    // d_tests_cancelled_terms
    //   table: terms whose parts cancel; the last does not.
    const d_tests_cancelled d_tests_cancelled_terms[] =
        {
            { "sin(x) / x - cos(x)", 0.001,
              3.333333000000012043539535e-7L },
            { "(1 - cos(x)) / x ^ 2", 1e-05,
              0.4999999999958333333333472L },
            { "exp(x) - 1 - x", 1e-06,
              5.000001666667082880897559e-13L },
            { "x - sin(x)", 0.0001,
              1.666666665833333573140426e-13L },
            { "sqrt(x + 1) - sqrt(x)", 1e12,
              4.999999999998750000000001e-7L },
            { "atan(x + 1) - atan(x)", 1e6,
              9.999990000000000009999987e-13L },
            { "(x + 1) ^ 20 - (1 + 20 * x)", 1e-06,
              1.900011400048449983081665e-10L },
            { "log(x + 1) / x - 1", 1e-10,
              -4.999999999666666848852653e-11L },
            { "1 / (x - 1) - 2 / (x ^ 2 - 1)", 1.0000001,
              0.4999999750000012354032595L },
            { "tan(x) - sin(x)", 0.001,
              5.00000125000054197913569e-10L },
            { "sinh(x) - x", 0.001,
              1.666666750000002088210429e-10L },
            { "exp(-x) * cos(3 * x)", 7.7,
              -2.018205473420230404282307e-4L },
            { "sum(1 / k ^ 2, k, 1, 100) - x", 1.6349839,
              1.848929305835253933754801e-10L },
            { "x ^ 2 + 3 * x + 1", 0.7,
              3.589999999999999804600748L } };

    // d_tests_units_off
    //   how far _x is from _want, in units in the last place of a number of
    // Type's of its magnitude.
    template<typename Type>
    long double
    d_tests_units_off(
        Type        _x,
        long double _want
    )
    {
        int exponent = 0;

        static_cast<void>(std::frexp(_want, &exponent));

        return (std::fabs(static_cast<long double>(_x) - _want) /
                std::ldexp(static_cast<long double>(
                               std::numeric_limits<Type>::epsilon()),
                           exponent - 1));
    }

    // d_tests_precision_in
    //   the table's terms in Type: in pairs within half a unit of the value and
    // what its literal is off by; where they are needed, within the units the
    // context allows; and in how many places the type's own arithmetic is not,
    // to _worse.
    template<typename Type>
    std::string
    d_tests_precision_in(
        std::size_t& _worse
    )
    {
        const std::size_t     count  = sizeof(d_tests_cancelled_terms) /
                                       sizeof(d_tests_cancelled_terms[0]);
        const m::expr_context own    =
            d_tests_precision_of(m::expr_working_precision::own);
        const m::expr_context pairs  =
            d_tests_precision_of(m::expr_working_precision::pairs);
        const m::expr_context needed =
            d_tests_precision_of(m::expr_working_precision::needed);
        const long double     units  =
            static_cast<long double>(needed.precision_units) + 0.51L;
        std::string           wrong;

        _worse = 0;

        for (std::size_t i = 0; i < count; ++i)
        {
            const d_tests_cancelled& one  = d_tests_cancelled_terms[i];
            const m::expr            read = m::parse(one.term);
            const m::expr_bindings   at   = m::at("x", one.x);
            const Type               a    = read.eval<Type>(at, own).value();
            const Type               b    = read.eval<Type>(at, pairs).value();
            const Type               c    =
                read.eval<Type>(at, needed).value();

            _worse += ( (d_tests_units_off(a, one.want) > units) ? 1u : 0u );
            wrong  += ( ( (d_tests_units_off(b, one.want) <= 0.55L) &&
                          (d_tests_units_off(c, one.want) <= units) )
                            ? ""
                            : std::string(one.term) + "; " );
        }

        return wrong;
    }

    // d_tests_precision_table
    //   the table in each type, where there are pairs of doubles; and without
    // them, in long double, each no further off than in the type itself.
    void
    d_tests_precision_table()
    {
        std::size_t       worse   = 0;
        const std::string dbl     = d_tests_precision_in<double>(worse);
#if D_INTERNAL_MATH_EXPR_PAIRS
        const std::size_t worse_d = worse;
        const std::string flt     = d_tests_precision_in<float>(worse);
        const std::size_t worse_f = worse;

        D_TESTS_EXPECT( (dbl.empty()) &&
                        (worse_d >= 10u),
                        ("terms whose parts cancel, in double " + dbl)
                            .c_str());
        D_TESTS_EXPECT( (flt.empty()) &&
                        (worse_f >= 10u),
                        ("terms whose parts cancel, in float " + flt).c_str());

        // a type of more bits than a pair has left is no better for them
        if (std::numeric_limits<long double>::digits <= 64)
        {
            const std::string wide = d_tests_precision_in<long double>(worse);

            D_TESTS_EXPECT( (wide.empty()),
                            ("terms whose parts cancel, in long double " +
                                 wide).c_str());
        }
#else
        static_cast<void>(dbl);

        const std::size_t count = sizeof(d_tests_cancelled_terms) /
                                  sizeof(d_tests_cancelled_terms[0]);
        std::string       wrong;

        for (std::size_t i = 0; i < count; ++i)
        {
            const d_tests_cancelled& one  = d_tests_cancelled_terms[i];
            const m::expr            read = m::parse(one.term);
            const m::expr_bindings   at   = m::at("x", one.x);

            wrong += ( (d_tests_units_off(
                            read.eval<double>(
                                at, d_tests_precision_of(
                                        m::expr_working_precision::pairs))
                                .value(),
                            one.want) <=
                        d_tests_units_off(
                            read.eval<double>(
                                at, d_tests_precision_of(
                                        m::expr_working_precision::own))
                                .value(),
                            one.want) + 0.6L)
                           ? ""
                           : std::string(one.term) + "; " );
        }

        D_TESTS_EXPECT( (wrong.empty()),
                        ("terms whose parts cancel, with no pairs " + wrong)
                            .c_str());
#endif  // D_INTERNAL_MATH_EXPR_PAIRS

        return;
    }

    // d_tests_precision_random
    //   the second derivatives of 100 random functions, each at six numbers:
    // where pairs are needed no further from what they always give than the
    // units allowed; and some places where the type's own answer is.
    void
    d_tests_precision_random()
    {
        static const double   points[] = { 1e-05, 0.013, 0.31, 0.97, 2.3,
                                           6.1 };
        const m::expr_context own      =
            d_tests_precision_of(m::expr_working_precision::own);
        const m::expr_context pairs    =
            d_tests_precision_of(m::expr_working_precision::pairs);
        const m::expr_context needed   =
            d_tests_precision_of(m::expr_working_precision::needed);
        const long double     units    =
            static_cast<long double>(needed.precision_units) + 0.51L;
        d_tests_rng           rng(20261226u);
        std::string           wrong;
        std::size_t           compared = 0;
        std::size_t           worse    = 0;

        for (unsigned i = 0; i < 100; ++i)
        {
            const m::expr drawn =
                m::parse("(" + d_tests_function_text(rng, i % 5) + ")")
                    .diff("x", 2u);
            const m::expr_result<m::expr_program<double> > run =
                drawn.compile<double>();

            if (run.is_err())
            {
                wrong += drawn.str() + "; ";

                continue;
            }

            for (std::size_t p = 0; p < sizeof(points) / sizeof(points[0]); ++p)
            {
                const double x = points[p];
                const double a = run.value().run(&x, own);
                const double b = run.value().run(&x, pairs);
                const double c = run.value().run(&x, needed);

                // no value, or none but for the range's end
                if ( (!std::isfinite(b)) || (!std::isfinite(c))  ||
                     (std::fabs(b) < 1e-280) )
                {
                    continue;
                }

                ++compared;
                worse += ( (d_tests_units_off(a, b) > units) ? 1u : 0u );
#if D_INTERNAL_MATH_EXPR_PAIRS
                wrong += ( (d_tests_units_off(c, b) <= units)
                               ? ""
                               : drawn.str() + " at " + std::to_string(x) +
                                     "; " );
#endif  // D_INTERNAL_MATH_EXPR_PAIRS
            }
        }

        D_TESTS_EXPECT( (wrong.empty())    &&
                        (compared > 300u)  &&
                        (worse > 5u),
                        ("where pairs are needed, and always " + wrong)
                            .c_str());

        return;
    }

    // d_tests_precision_ways
    //   the same term in complex numbers, as a value, and as a compiled term is
    // run: by an array, by values and by bindings; and an exact value given
    // taken for what it is.
    void
    d_tests_precision_ways()
    {
#if D_INTERNAL_MATH_EXPR_PAIRS
        typedef m::complex<double> complex;

        const char* const     text    = "sin(x) / x - cos(x)";
        const double          want    = 3.333333000000012043539535e-7;
        const long double     thousandth =
            3.333333000000011904761684e-7L;
        const m::expr         read    = m::parse(text);
        const m::expr_context pairs   =
            d_tests_precision_of(m::expr_working_precision::pairs);
        const m::expr_context needed  =
            d_tests_precision_of(m::expr_working_precision::needed);
        const double          x       = 0.001;
        const std::vector<m::value>      given(1, m::value(x));
        const m::expr_program<double>    run     =
            read.compile<double>().value();
        const complex                    flat    =
            read.eval<complex>(m::at("x", x), needed).value();
        const complex                    turned  =
            read.eval<complex>(m::at("x", m::parse("0.001 * im").eval()
                                              .value()),
                               pairs).value();
        const m::value                   valued  =
            read.eval(m::at("x", x), needed).value();
        const m::value                   exact   =
            read.eval(m::at("x", m::value::ratio(1, 1000)), pairs).value();
        double                           stored  = 0.0;
        long double                      wide    = 0.0L;

        D_TESTS_EXPECT( (flat.real() == want) &&
                        (flat.imag() == 0.0),
                        "in complex numbers, of a real number");

        // of others in long double's complex numbers, where that is wider
        D_TESTS_EXPECT( ( (std::numeric_limits<long double>::digits < 64) ||
                          (std::fabs(turned.real() +
                                     3.333333666666667871020670e-7) <
                               1e-17) )  &&
                        (std::fabs(turned.imag()) < 1e-17),
                        "in complex numbers, of a complex one");
        D_TESTS_EXPECT( (valued.to(stored))  &&
                        (stored == want)     &&
                        (exact.to(wide))     &&
                        (d_tests_units_off(wide, thousandth) <=
                             ( (std::numeric_limits<long double>::digits <= 64)
                                   ? 0.55L
                                   : 1.0e14L )),
                        "as a value, of one of a type, and of an exact one");
        D_TESTS_EXPECT( (run.run(&x, needed) == want)     &&
                        (run.run(given, needed) == want)  &&
                        (run.run(m::at("x", x), pairs).value() == want),
                        "a compiled term, run each way");
#endif  // D_INTERNAL_MATH_EXPR_PAIRS

        return;
    }

    // d_tests_precision_needs
    //   when pairs are needed: never, with units without end; for whatever is
    // rounded, with none; and where an error could turn a floor or a condition.
    void
    d_tests_precision_needs()
    {
        const m::expr   near_  = m::parse("log(x + 1)");
        const m::expr   floors = m::parse("floor(10 * x)");
        const m::expr   turns  =
            m::parse("piecewise(when(10 * x = 3, 1), otherwise(2))");
        const m::expr_context own    =
            d_tests_precision_of(m::expr_working_precision::own);
        const m::expr_context pairs  =
            d_tests_precision_of(m::expr_working_precision::pairs);
        m::expr_context       needed =
            d_tests_precision_of(m::expr_working_precision::needed);

        needed.precision_units = 1000000u;
        D_TESTS_EXPECT( (d_tests_same_real(
                             near_.eval<double>(m::at("x", 0.1), needed)
                                 .value(),
                             near_.eval<double>(m::at("x", 0.1), own)
                                 .value())),
                        "a million units allowed: the type's own bits");
        needed.precision_units = 0u;
        D_TESTS_EXPECT( (d_tests_same_real(
                             near_.eval<double>(m::at("x", 0.1), needed)
                                 .value(),
                             near_.eval<double>(m::at("x", 0.1), pairs)
                                 .value())),
                        "none allowed: what pairs always give");
        needed.precision_units = 8u;

#if D_INTERNAL_MATH_EXPR_PAIRS
        D_TESTS_EXPECT( (floors.eval<double>(m::at("x", 0.3), own).value() ==
                             3.0)              &&
                        (floors.eval<double>(m::at("x", 0.3), needed)
                             .value() == 2.0)  &&
                        (turns.eval<double>(m::at("x", 0.3), own).value() ==
                             1.0)              &&
                        (turns.eval<double>(m::at("x", 0.3), needed)
                             .value() == 2.0),
                        "a floor and a condition that an error turned");
#else
        static_cast<void>(floors);
        static_cast<void>(turns);
#endif  // D_INTERNAL_MATH_EXPR_PAIRS

        return;
    }

    // d_tests_ranged
    //   struct: a term in x, whether it is computed in long double, else in
    // double, whether the calls it is made of see to their digits themselves,
    // and its value where x is 1; some number on the way to which lies past
    // double's range, where a finite answer could be a wrong one.
    struct d_tests_ranged
    {
        const char* term;
        bool        wide;
        bool        calls;
        long double want;
    };

    const d_tests_ranged d_tests_ranged_terms[] =
        {
            { "exp(-800 * x) * 1e300 * 1e300", false, false,
              3.667874584177687213455496e252L },
            { "exp(-800 * x) / exp(-799 * x)", false, false,
              0.3678794411714423215955238L },
            { "piecewise(when(exp(800 * x) > exp(799 * x), 1), otherwise(2))",
              false, false, 1.0L },
            { "log(exp(-800 * x))", false, false, -800.0L },
            { "log(exp(800 * x))", false, false, 800.0L },
            { "x * 1e200 * 1e200 / 1e300", false, false, 1.0e100L },
            { "(x * 1e-200) ^ 2 * 1e300", false, false, 1.0e-100L },
            { "1 / (1 + exp(800 * x)) + x / 3", false, false,
              0.3333333333333333333333333L },
            { "product(k, k, 1, 200 * x) / product(k, k, 1, 199 * x)", false,
              false, 200.0L },
            { "sum(exp(-800 * k * x) * 1e300 * 1e300, k, 1, 3)", false, false,
              3.667874584177687213455496e252L },
            { "exp(-800 * x) * 1e300 * 1e40", true, false,
              3.667874584177687213455496e-8L },
            { "x * 1e-400 * 1e300 * 1e100", true, false, 1.0L },
            { "series(1000 ^ k / k! / exp(1000 * x), k, 0)", false, true,
              1.0L },
            { "integral(exp(-800 * t) * 1e300 * 1e300, t, x, 2)", false, true,
              4.584843230222109016819371e249L },
            { "integral(1e-200 * 1e-200 * exp(-t) * 1e200 * 1e200, t, 0, inf)",
              false, true, 1.0L },
            { "limit(exp(-800 * t) * 1e300 * 1e300, t, x)", false, true,
              3.667874584177687213455496e252L },
            { "limit(exp(780 * t) * 1e-300 * 1e-51, t, x)", false, true,
              5.619476825434189682607279641e-13L },
            { "integral(exp(1000 * t) * 1e-150 * 1e-150 * 1e-150, t, 0, x)",
              false, true, 1.970071114017046993888879352e-19L },
            { "integral(t ^ 300 * exp(-t) / 1e300 / 1e300, t, 0, inf)", false,
              true, 306057512216440.6360353704613L },
            { "integral(t ^ 390 * exp(-t) * 1e-300 * 1e-300 * 1e-273, t, 0, "
              "inf)",
              false, true, 6.840121777382206623906189649e-31L },
            { "integral(exp(-t ^ 2), t, 0, inf)", false, true,
              0.8862269254527580136490837L },
            { "series(exp(-800 * k * x), k, 1) * 1e300 * 1e40", true, true,
              3.667874584177687213455496e-8L },
            { "limit(exp(-800 * t), t, x) * 1e300 * 1e40", true, true,
              3.667874584177687213455496e-8L },
            { "integral(1e-400 * t, t, x, 2) * 1e300 * 1e100", true, true,
              1.5L } };

    // d_tests_precision_ranges
    //   calls whose own value is past the greatest number or below the least;
    // the table, each in the precisions finer than the type's own, and a
    // call's in the term's own too, or none where no type has a wider range
    // than double; a finite sum asked for in pairs; a series whose terms pass
    // long double's range too, which has no value; an integral in long double
    // whose values are off by more than its last places; the numbers of two
    // Taylor polynomials; and a term one part of which is past the range, and
    // nothing beside the rest, whose digits are pairs' still.
    void
    d_tests_precision_ranges()
    {
        const m::expr   rest  = m::parse("sin(x) / x - cos(x) + exp(-800)");
        const m::expr   sum   =
            m::parse("sum(exp(-800 * k) * 1e300 * 1e300, k, 1, 3)");
        const m::expr   past  =
            m::parse("series(1400 ^ k / k! / exp(1400), k, 0)");
        const m::expr   far_  =
            m::parse("integral(exp(-800 * t), t, 1, 2) * 1e300 * 1e40");
        m::expr_context pairs;
        std::string     wrong;

        D_TESTS_EXPECT( (m::parse("integral(exp(1212 * t), t, 1.5, 2.5)")
                             .eval<double>().value() ==
                             std::numeric_limits<double>::infinity())  &&
                        (m::parse("limit(t * 1e300, t, 1e300)")
                             .eval<double>().value() ==
                             std::numeric_limits<double>::infinity())  &&
                        (m::parse("integral(exp(-800 * t), t, 1, 2)")
                             .eval<double>().value() == 0.0)           &&
                        (m::parse("limit(exp(-800 * t), t, 1)")
                             .eval<double>().value() == 0.0)           &&
                        (m::parse("series(exp(-800 * k), k, 1)")
                             .eval<double>().value() == 0.0),
                        "past the greatest number, and below the least");

        // where no type has a wider range a call's answer is right, or none
        if (std::numeric_limits<long double>::max_exponent <=
                std::numeric_limits<double>::max_exponent)
        {
            for (std::size_t i = 0;
                 i < sizeof(d_tests_ranged_terms) /
                         sizeof(d_tests_ranged_terms[0]);
                 ++i)
            {
                const d_tests_ranged& one   = d_tests_ranged_terms[i];
                const double          found =
                    m::parse(one.term).eval<double>(m::at("x", 1)).value();

                wrong += ( ( (one.wide)        ||
                             (!one.calls)      ||
                             (found != found)  ||
                             (d_tests_units_off(found, one.want) <= 8.51L) )
                               ? ""
                               : std::string(one.term) + "; " );
            }

            D_TESTS_EXPECT( (wrong.empty()),
                            ("no wrong number past the only range " + wrong)
                                .c_str());

            return;
        }

        for (std::size_t i = 0;
             i < sizeof(d_tests_ranged_terms) / sizeof(d_tests_ranged_terms[0]);
             ++i)
        {
            const d_tests_ranged& one  = d_tests_ranged_terms[i];
            const m::expr         read = m::parse(one.term);

            for (int p = ( (one.calls) ? 1 : 2 ); p <= 4; ++p)
            {
                const m::expr_context context = d_tests_precision_of(
                    static_cast<m::expr_working_precision>(p));
                const long double     off     =
                    ( (one.wide)
                          ? d_tests_units_off(
                                read.eval<long double>(m::at("x", 1), context)
                                    .value(),
                                one.want)
                          : d_tests_units_off(
                                read.eval<double>(m::at("x", 1), context)
                                    .value(),
                                one.want) );

                wrong += ( (off <= 8.51L) ? ""
                                          : std::string(one.term) + " in " +
                                                std::to_string(p) + "; " );
            }
        }

        pairs.sums.summation = m::expr_summation::pairs;

        const double      value    = past.eval<double>().value();
        const long double integral = far_.eval<long double>().value();

        D_TESTS_EXPECT( (wrong.empty()),
                        ("numbers past double's range on the way " + wrong)
                            .c_str());
        // without pairs no bound of its values has said how good they are
        D_TESTS_EXPECT( (d_tests_units_off(
                             sum.eval<double>(m::expr_bindings(), pairs)
                                 .value(),
                             3.667874584177687213455496e252L) <= 1.01L)  &&
                        (value != value)                                 &&
                        ( (std::fabs(integral /
                                         4.584843230222109016819e-11L -
                                     1.0L) < 1.0e-14L)  ||
                          ( (!D_INTERNAL_MATH_EXPR_PAIRS) &&
                            (integral != integral) ) ),
                        "a sum in pairs, a series with no value, and an "
                        "integral in long double alone");

        const std::vector<double>      scaled =
            m::expr_taylor_coefficients<double>(
                m::parse("exp(x - 800) * 1e300 * 1e48").term(), "x", 0.0, 5u)
                .value();
        const std::vector<long double> long_  =
            m::expr_taylor_coefficients<long double>(
                m::parse("exp(x)").term(), "x", 0.0L, 200u).value();

        D_TESTS_EXPECT( (d_tests_units_off(scaled[0],
                                           3.667874584177687213455496L) <=
                             1.01L)  &&
                        (d_tests_units_off(scaled[5],
                                           0.03056562153481406011212913L) <=
                             1.01L)  &&
                        (std::fabs(long_[200] * 1.0e300L * 1.0e75L -
                                   1.267976953480962421753016L) < 1.0e-15L),
                        "a Taylor polynomial's numbers past double's range");
#if D_INTERNAL_MATH_EXPR_PAIRS
        D_TESTS_EXPECT( (rest.eval<double>(
                             m::at("x", 0.001),
                             d_tests_precision_of(
                                 m::expr_working_precision::pairs)).value() ==
                             3.333333000000012043539535e-7)  &&
                        (d_tests_units_off(
                             rest.eval<double>(
                                 m::at("x", 0.001),
                                 d_tests_precision_of(
                                     m::expr_working_precision::needed))
                                 .value(),
                             3.333333000000012043539535e-7L) <= 8.51L),
                        "and one that is nothing beside the rest");
#else
        static_cast<void>(rest);
#endif  // D_INTERNAL_MATH_EXPR_PAIRS

        return;
    }

    // d_tests_complex_way
    //   struct: a term in x, a number for it, and its value in complex numbers,
    // a real one of complex ones that a real type takes for NaNs.
    struct d_tests_complex_way
    {
        const char* term;
        double      x;
        double      want;
    };

    const d_tests_complex_way d_tests_complex_ways[] =
        {
            { "imag(im * x)", 2.5, 2.5 },
            { "piecewise(when(sqrt(-x) = sqrt(-x), 1), otherwise(2))", 2.5,
              1.0 },
            { "min(imag(sqrt(-x)), 5)", 4.0, 2.0 },
            { "piecewise(when(abs(im * x) > 1, 1), otherwise(2))", 4.0, 1.0 },
            { "imag(sqrt(-abs(im * x)))", 4.0, 2.0 },
            { "norm(im * x) mod 3 + real(im * x)", 4.0, 1.0 },
            { "sum(imag(sqrt(-k * x)), k, 1, 1)", 4.0, 2.0 },
            { "series(imag(sqrt(-x / k ^ 4)), k, 1)", 1.0,
              1.644934066848226436472415 },
            { "integral(imag(sqrt(-t)), t, 0, x)", 1.0,
              0.6666666666666666666666667 },
            { "integral(imag(log(-t)), t, 1, x)", 2.0,
              3.141592653589793238462643 },
            { "integral(piecewise(when(sqrt(-t) = sqrt(-t), 1), otherwise(2)), "
              "t, 1, x)", 2.0, 1.0 },
            { "integral(t, t, 0, imag(sqrt(-x)))", 4.0, 2.0 },
            { "limit(imag(sqrt(-t)), t, x)", 4.0, 2.0 } };

    // d_tests_precision_complex_ways
    //   the table in each precision, in complex numbers and as a value.
    void
    d_tests_precision_complex_ways()
    {
        typedef m::complex<double> complex;

        std::string wrong;

        for (std::size_t i = 0;
             i < sizeof(d_tests_complex_ways) / sizeof(d_tests_complex_ways[0]);
             ++i)
        {
            const d_tests_complex_way& one  = d_tests_complex_ways[i];
            const m::expr              read = m::parse(one.term);
            const m::expr_bindings     at   = m::at("x", one.x);

            for (int p = 1; p <= 4; ++p)
            {
                const m::expr_context context = d_tests_precision_of(
                    static_cast<m::expr_working_precision>(p));
                const complex         a       =
                    read.eval<complex>(at, context).value();
                const m::value        b       =
                    read.eval(at, context).value();
                double                stored  = 0.0;

                wrong += ( ( (std::fabs(a.real() - one.want) < 1e-14)  &&
                             (std::fabs(a.imag()) < 1e-14)             &&
                             (b.to(stored))                            &&
                             (std::fabs(stored - one.want) < 1e-14) )
                               ? ""
                               : std::string(one.term) + " in " +
                                     std::to_string(p) + "; " );
            }
        }

        D_TESTS_EXPECT( (wrong.empty()),
                        ("a real number of complex ones on the way " + wrong)
                            .c_str());

        return;
    }

    // d_tests_precision_edges
    //   remainders and magnitudes at infinities and at zeros of either sign, in
    // each precision the same bits; and what a value says of itself besides.
    void
    d_tests_precision_edges()
    {
        static const char* const terms[] =
            { "x mod inf", "x mod (-inf)", "x mod 3", "x mod (-3)",
              "fmod(x, 3)", "remainder(x, 3)", "abs(x)", "x * 0", "0 * (-x)",
              "x / inf", "floor(x)", "round(x)", "sign(x)", "x mod 0" };
        static const double      points[] = { 1.0, -1.0, 0.0, -0.0, 6.0, -6.0,
                                              4.5, 0.25, -0.25 };
        const m::expr_context    own      =
            d_tests_precision_of(m::expr_working_precision::own);
        const m::expr            rounded  = m::parse("sqrt(x) + 1 / 3");
        const m::value           plain    =
            rounded.eval(m::at("x", 2), own).value();
        std::string              wrong;
        bool                     kept     = true;

        for (int p = 2; p <= 4; ++p)
        {
            const m::expr_context context = d_tests_precision_of(
                static_cast<m::expr_working_precision>(p));

            for (std::size_t i = 0; i < sizeof(terms) / sizeof(terms[0]); ++i)
            {
                const m::expr read = m::parse(terms[i]);

                for (std::size_t k = 0; k < sizeof(points) / sizeof(points[0]);
                     ++k)
                {
                    const m::expr_bindings at = m::at("x", points[k]);

                    wrong += ( (d_tests_same_real(
                                   read.eval<double>(at, own).value(),
                                   read.eval<double>(at, context).value()))
                                   ? ""
                                   : std::string(terms[i]) + " at " +
                                         std::to_string(points[k]) + " in " +
                                         std::to_string(p) + "; " );
                }
            }

            const m::value finer =
                rounded.eval(m::at("x", 2), context).value();

            kept = ( (kept)                          &&
                     (finer.kind() == plain.kind())  &&
                     (finer.flags() == plain.flags()) );
        }

        D_TESTS_EXPECT( (wrong.empty()),
                        ("infinities and zeros in each precision the same " +
                             wrong).c_str());
        D_TESTS_EXPECT( (kept),
                        "a value's kind and flags, in each precision the same");

        return;
    }

    // d_tests_precision_errors
    //   an error, the same in each precision: a variable with no value, and a
    // call that fails where a failure is an error; and a term with none, a NaN
    // in each.
    void
    d_tests_precision_errors()
    {
        std::string wrong;

        for (int i = 1; i <= 4; ++i)
        {
            m::expr_context context = d_tests_precision_of(
                static_cast<m::expr_working_precision>(i));
            const double    none    =
                m::parse("(x - x) / (x - x)")
                    .eval<double>(m::at("x", 2.5), context).value();

            context.failures   = m::expr_failure::error;
            context.most_terms = 10u;

            const m::expr_result<double> unbound =
                m::parse("x + y").eval<double>(m::at("x", 1), context);
            const m::expr_result<double> failed  =
                m::parse("sum(1 / k, k, 1, 11) + x")
                    .eval<double>(m::at("x", 1), context);

            wrong += ( ( (none != none)                          &&
                         (unbound.is_err())                      &&
                         (unbound.error().status ==
                              m::expr_status::unbound_variable)  &&
                         (failed.is_err())                       &&
                         (failed.error().status ==
                              m::expr_status::too_many_terms) )
                           ? ""
                           : std::to_string(i) + " " );
        }

        D_TESTS_EXPECT( (wrong.empty()),
                        ("an error in each precision the same " + wrong)
                            .c_str());

        return;
    }

}  // namespace

#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER


#endif  // DJINTERP_TESTS_CPP_MATH_EXPR_T_EXPR_FACE_PRECISION_HPP
