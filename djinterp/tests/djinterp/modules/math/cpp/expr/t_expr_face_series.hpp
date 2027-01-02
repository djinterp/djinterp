/*******************************************************************************
* djinterp [math]                                         t_expr_face_series.hpp
*
* One part of t_expr_face.cpp, the expression language's face test (S438), its
* section 21: step 27 (4c), its third part, a series' accuracy, chunk 103. The
* test includes the parts in order, one program; each part includes the one
* before it.
*   Pairs of doubles, their arithmetic and comparisons, numerals and values
* read, a pair rounded, and each function within 2^-88 of mpmath's; the knobs
* and options; series in float, double and long double to the last places of
* the type, against mpmath's sums to 40 digits (refs_c103.py, chunk 103's
* record), and those that have none refused, by each working precision; each
* method by its name, and what a series tells of its sum; terms that grow
* before they shrink, or for ever; a series in a series and a sum in one;
* complex series; the sums known exactly, as values and simplified, and those
* that are not; a call with no value as an error, but in a branch not taken;
* and compensated sums of many terms.
*
*
* requires:  C++11 <--> C++26
* path:      /tests/djinterp/modules/math/cpp/expr/t_expr_face_series.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.22
*                                                            revised: 2026.12.23
*******************************************************************************/

#ifndef DJINTERP_TESTS_CPP_MATH_EXPR_T_EXPR_FACE_SERIES_HPP
#define DJINTERP_TESTS_CPP_MATH_EXPR_T_EXPR_FACE_SERIES_HPP 1

#include "./t_expr_face_calls.hpp"  // the part before

#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// std
#include <cmath>   // std::fabs, std::isnan, std::isinf, std::ldexp
#include <limits>  // std::numeric_limits


namespace
{

    //==========================================================================
    // 21. A SERIES' ACCURACY
    //==========================================================================

#if ( (D_INTERNAL_MATH_EXPR_PAIRS) && (D_INTERNAL_MATH_EXPR_DEFINED) )
    // d_tests_pair_near
    //   whether _x is within 2^-_bits of the pair _high + _low, relatively.
    bool
    d_tests_pair_near(
        const m::expr_pair& _x,
        double              _high,
        double              _low,
        int                 _bits
    )
    {
        const m::expr_pair apart =
            _x - m::internal::expr_pair_of(_high, _low);

        return (std::fabs(apart.z.high) <=
                    std::ldexp(std::fabs(_high), -_bits));
    }

    // d_tests_pairs_functions
    //   each function in pairs at x = 5/7, y = -13/11, or both, within 2^-88
    // of its value.
    bool
    d_tests_pairs_functions()
    {
        static const struct
        {
            m::internal::expr_fn fn;
            double               high;
            double               low;
        } wants[] =
            {
                { m::internal::expr_fn::sqrt,
                  0.8451542547285166, 3.4406988737997498e-18 },
                { m::internal::expr_fn::cbrt,
                  -1.0572642703464312, -3.9482493092859166e-17 },
                { m::internal::expr_fn::sin,
                  -0.9252970743422061, -8.408784944969369e-18 },
                { m::internal::expr_fn::cos,
                  0.37924309382473126, -4.297063744844991e-18 },
                { m::internal::expr_fn::tan,
                  -2.439852140774476, -3.3867311449656035e-17 },
                { m::internal::expr_fn::asin,
                  0.7956029534845354, -4.5881441103824147e-17 },
                { m::internal::expr_fn::acos,
                  0.7751933733103613, -3.908521401323845e-18 },
                { m::internal::expr_fn::atan,
                  -0.8685393952858895, -1.3404792541440718e-17 },
                { m::internal::expr_fn::sinh,
                  -1.4767880358554217, -8.987098759380688e-17 },
                { m::internal::expr_fn::cosh,
                  1.7835085934319785, 3.5400169800929225e-17 },
                { m::internal::expr_fn::tanh,
                  -0.8280240652015368, 1.4639027136557247e-17 },
                { m::internal::expr_fn::exp,
                  0.30672055757655675, 1.040333438380179e-18 },
                { m::internal::expr_fn::exp2,
                  0.4407956274980106, -4.550036103668356e-18 },
                { m::internal::expr_fn::log,
                  -0.33647223662121295, 1.9564954831809948e-17 },
                { m::internal::expr_fn::log2,
                  -0.48542682717024177, 1.0732310150548384e-17 },
                { m::internal::expr_fn::log10,
                  -0.14612803567823804, 1.2593483492972799e-17 },
                { m::internal::expr_fn::log1p,
                  0.538996500732687, -6.545595689622727e-18 },
                { m::internal::expr_fn::expm1,
                  -0.6932794424234432, -5.447081779287765e-17 },
                { m::internal::expr_fn::asinh,
                  -1.0042811749530058, 9.039060305532601e-17 },
                { m::internal::expr_fn::atanh,
                  0.8958797346140275, 2.1749899125481673e-17 },
                { m::internal::expr_fn::atan2,
                  2.597947358056588, -4.606894712518879e-17 },
                { m::internal::expr_fn::hypot,
                  1.3809048832228403, -6.060082740611819e-17 },
                { m::internal::expr_fn::pow,
                  1.4883215476487877, 3.636496557360352e-17 },
                { m::internal::expr_fn::fmod,
                  0.7142857142857143, -1.586032892321652e-17 },
                { m::internal::expr_fn::remainder,
                  -0.4675324675324675, -1.0813860629465811e-17 },
                { m::internal::expr_fn::mod,
                  -0.4675324675324675, -1.0813860629465811e-17 }
            };

        const m::expr_pair x = m::expr_pair(5.0) / m::expr_pair(7.0);
        const m::expr_pair y = m::expr_pair(-13.0) / m::expr_pair(11.0);
        bool               fine = true;

        for (std::size_t i = 0; i < sizeof(wants) / sizeof(wants[0]); ++i)
        {
            const m::internal::expr_fn fn    = wants[i].fn;
            const bool                 below =
                ( (fn == m::internal::expr_fn::sin)    ||
                  (fn == m::internal::expr_fn::cos)    ||
                  (fn == m::internal::expr_fn::tan)    ||
                  (fn == m::internal::expr_fn::atan)   ||
                  (fn == m::internal::expr_fn::sinh)   ||
                  (fn == m::internal::expr_fn::cosh)   ||
                  (fn == m::internal::expr_fn::tanh)   ||
                  (fn == m::internal::expr_fn::exp)    ||
                  (fn == m::internal::expr_fn::exp2)   ||
                  (fn == m::internal::expr_fn::expm1)  ||
                  (fn == m::internal::expr_fn::asinh)  ||
                  (fn == m::internal::expr_fn::cbrt) );
            const m::expr_pair         at[2] = { ( (below) ? y : x ), y };

            fine = ( (fine) &&
                     (d_tests_pair_near(m::internal::expr_pair_fn(fn, at),
                                        wants[i].high,
                                        wants[i].low,
                                        88)) );
        }

        return fine;
    }

    // d_tests_series_pairs
    //   pairs of doubles: the arithmetic, past double's splitting too, an
    // infinity and a NaN; two near each other equal; numerals and values
    // read; a pair rounded once to float; whole numbers, powers and
    // logarithms exact; and the functions.
    void
    d_tests_series_pairs()
    {
        typedef m::expr_pair pair;

        const pair   third = pair(1.0) / pair(3.0);
        const pair   root  = m::internal::expr_pair_pow(pair(8.0), third);
        const double inf   = std::numeric_limits<double>::infinity();
        const double half  = 1.0 + std::ldexp(1.0, -24);
        pair         read;

        D_TESTS_EXPECT( (d_tests_pair_near(third, 0.3333333333333333,
                                           1.850371707708594e-17, 100))  &&
                        (third * pair(3.0) == pair(1.0))                 &&
                        ((pair(std::ldexp(1.0, 1000)) *
                          pair(std::ldexp(1.0, -1000))) == pair(1.0))    &&
                        ((pair(1.0e300) / pair(1.0e300)) == pair(1.0))   &&
                        ((pair(1.0e300) * pair(1.0e300)).z.high == inf)  &&
                        ((pair(1.0) / pair(0.0)).z.high == inf)          &&
                        (m::internal::expr_is_nan_of(pair(inf) -
                                                     pair(inf)))         &&
                        (!(pair(inf) - pair(inf) == pair(0.0))),
                        "pairs of doubles: + - * /, past the splitting's "
                        "range, an infinity and a NaN");
        D_TESTS_EXPECT( (root == pair(2.0))                       &&
                        (!(root < pair(2.0)))                     &&
                        (m::internal::expr_pair_whole(
                             root, m::internal::expr_rounding::floor) ==
                             pair(2.0))                           &&
                        (pair(1.0) < pair(1.0) + pair(1.0e-20))   &&
                        (pair(1.0) + pair(1.0e-30) == pair(1.0))  &&
                        (pair(1.0e-300) > pair(0.0)),
                        "a pair compared, and rounded to a whole number, as "
                        "a double's rounding would have it");
        D_TESTS_EXPECT( (m::internal::expr_pair_of_text(read, "0.1"))     &&
                        (d_tests_pair_near(read, 0.1,
                                           -5.551115123125783e-18, 100))  &&
                        (m::internal::expr_pair_of_text(read,
                                                        "12.5e-3"))       &&
                        (d_tests_pair_near(read, 0.0125,
                                           -2.5e-19 + 7.6e-20, 50))       &&
                        (!m::internal::expr_pair_of_text(read, "0x10"))   &&
                        (d_tests_pair_near(
                             m::internal::expr_pair_of_value(
                                 m::value::ratio(1, 3)),
                             0.3333333333333333,
                             1.850371707708594e-17, 100))                 &&
                        (m::internal::expr_pair_to<float>(
                             m::internal::expr_pair_of(half, 1.0e-20)) >
                             1.0f)                                        &&
                        (m::internal::expr_pair_to<float>(
                             m::internal::expr_pair_of(half, -1.0e-20)) ==
                             1.0f),
                        "a numeral and a value read to a pair, and a pair "
                        "rounded once to float");
        D_TESTS_EXPECT( (m::internal::expr_pair_log_of(
                             pair(8.0), 2.0,
                             m::internal::expr_pair_log(pair(2.0))).z.high ==
                             3.0)                                          &&
                        (m::internal::expr_pair_pow(
                             pair(2.0), pair(100.0)).z.high ==
                             std::ldexp(1.0, 100))                         &&
                        (m::internal::expr_pair_pow(
                             pair(4.0), pair(0.5)).z.low == 0.0)           &&
                        (m::internal::expr_pair_factorial(
                             pair(20.0)).z.high == 2432902008176640000.0)  &&
                        (d_tests_pairs_functions()),
                        "whole powers, their roots and logarithms exact, and "
                        "each function within 2^-88 of its value");

        return;
    }
#endif  // pairs, whose functions are defined here

    // d_tests_series_knobs
    //   the options made by default are the knobs'; each enum's values
    // cfg_expr.h's.
    void
    d_tests_series_knobs()
    {
        typedef m::expr_series_method     method;
        typedef m::expr_working_precision precision;

        const m::expr_series_options options;
        const m::expr_context        context;

        D_TESTS_EXPECT( (options.method == method::automatic)         &&
                        (options.precision == precision::pairs)       &&
                        (options.relative_to ==
                             m::expr_series_scale::answer)            &&
                        (options.exact)                               &&
                        (context.failures == m::expr_failure::value)  &&
                        (static_cast<int>(options.method) ==
                             D_CFG_MATH_EXPR_SERIES)                  &&
                        (static_cast<int>(options.precision) ==
                             D_CFG_MATH_EXPR_SERIES_PRECISION)        &&
                        (static_cast<int>(options.relative_to) ==
                             D_CFG_MATH_EXPR_SERIES_SCALE)            &&
                        (options.tolerance ==
                             D_CFG_MATH_EXPR_SERIES_TOLERANCE)        &&
                        (options.epsilons ==
                             D_CFG_MATH_EXPR_SERIES_EPSILONS)         &&
                        (static_cast<int>(context.failures) ==
                             D_CFG_MATH_EXPR_FAILURE)                 &&
                        (D_CFG_MATH_EXPR_SERIES_EXACT == 1),
                        "a series' options and a call's failure made by "
                        "default, the knobs'");
        D_TESTS_EXPECT( (static_cast<int>(method::epsilon) ==
                             D_CFG_MATH_EXPR_SERIES_EPSILON)      &&
                        (static_cast<int>(method::alternating) ==
                             D_CFG_MATH_EXPR_SERIES_ALTERNATING)  &&
                        (static_cast<int>(method::condensed) ==
                             D_CFG_MATH_EXPR_SERIES_CONDENSED)    &&
                        (static_cast<int>(method::automatic) ==
                             D_CFG_MATH_EXPR_SERIES_AUTOMATIC)    &&
                        (static_cast<int>(precision::own) ==
                             D_CFG_MATH_EXPR_PRECISION_OWN)       &&
                        (static_cast<int>(precision::wide) ==
                             D_CFG_MATH_EXPR_PRECISION_WIDE)      &&
                        (static_cast<int>(precision::pairs) ==
                             D_CFG_MATH_EXPR_PRECISION_PAIRS)     &&
                        (static_cast<int>(m::expr_series_scale::terms) ==
                             D_CFG_MATH_EXPR_SCALE_TERMS)         &&
                        (static_cast<int>(m::expr_failure::error) ==
                             D_CFG_MATH_EXPR_FAILURE_ERROR),
                        "each enum's values cfg_expr.h's");

        return;
    }

    // d_tests_series_case
    //   struct: a series' term, its first index, and its sum.
    struct d_tests_series_case
    {
        const char* term;
        int         from;
        long double sum;
    };

    // d_tests_series_sums
    //   the series whose sums are known, and those that have none.
    const d_tests_series_case d_tests_series_sums[] =
        {
            { "1 / k ^ 2", 1,
              1.644934066848226436472415166646025189219L },
            { "k ^ (-3 / 2)", 1,
              2.612375348685488343348567567924071630571L },
            { "k ^ (-101 / 100)", 1,
              100.5779433384968724902821542857902441352L },
            { "1 / (k ^ 2 + 1)", 0,
              2.076674047468581174134050794750000490446L },
            { "1 / k - log(1 + 1 / k)", 1,
              0.5772156649015328606065120900824024310422L },
            { "log(k) / k ^ 2", 1,
              0.9375482543158437537025740945678649778979L },
            { "1 / (k * log(k) ^ 2)", 2,
              2.109742801236891974479257197616550000000L },
            { "(-1) ^ (k + 1) / k", 1,
              0.6931471805599453094172321214581765680755L },
            { "(-1) ^ k / sqrt(k + 1)", 0,
              0.6048986434216303702472659142359554997598L },
            { "1 / k!", 0,
              2.718281828459045235360287471352662497757L },
            { "0.9999 ^ k", 0,
              10000.00000000000000000000000000000000000L },
            { "(-0.99) ^ k", 0,
              0.5025125628140703517587939698492462311558L },
            { "0.95 ^ k / k", 1,
              2.995732273553990993435223576142540775677L },
            { "sin(k) / k", 1,
              1.070796326794896619231321691639751442099L },
            { "cos(k / 10) / k ^ 2", 1,
              1.490354434168736774549282997482050045009L },
            { "((k mod 3 = 1) - (k mod 3 = 2)) / k", 1,
              0.6045997880780726168646927525473852440947L },
            { "(2 + (-1) ^ k) / k ^ 2", 1,
              2.467401100272339654708622749969037783828L },
            { "(k mod 2) / k ^ 2", 1,
              1.233700550136169827354311374984518891914L },
            { "k ^ 3 / 2 ^ k", 0,
              26.00000000000000000000000000000000000000L },
            { "1 / (k - 10.5) ^ 2", 0,
              9.778757739814812384496759980358116829614L },
            { "atan(1 / k ^ 2)", 1,
              1.424741778429980889761547806889234152802L },
            { "1 / (exp(k) - 1)", 1,
              0.8202595115424168232603597641104693209493L },
            { "k ^ 2 * exp(-k / 5)", 0,
              249.9983386132467235288917470576726028572L }
        };

    const d_tests_series_case d_tests_series_none[] =
        {
            { "1 / k", 1, 0.0L },
            { "k ^ (-1 / 2)", 1, 0.0L },
            { "k ^ (-99 / 100)", 1, 0.0L },
            { "1 / (k * log(k))", 2, 0.0L },
            { "log(1 + 1 / k)", 1, 0.0L },
            { "1", 0, 0.0L },
            { "(-1) ^ k", 0, 0.0L },
            { "k * (-1) ^ k", 0, 0.0L },
            { "sin(k)", 0, 0.0L },
            { "sin(k) ^ 2 / k", 1, 0.0L },
            { "1 + 1 / k ^ 2", 1, 0.0L },
            { "k / (k ^ 2 + 1)", 1, 0.0L },
            { "1 / (k + 1000)", 0, 0.0L },
            { "abs(sin(k)) / k", 1, 0.0L },
            { "(k mod 2) / k", 1, 0.0L }
        };

    // d_tests_series_sums_in
    //   in Type: each sum within _places of the type's epsilons, and no
    // further than the report's error and one of them say, where _epsilons of
    // them are the tolerance.
    template<typename Type>
    bool
    d_tests_series_sums_in(
        long double _places,
        std::size_t _epsilons = D_CFG_MATH_EXPR_SERIES_EPSILONS
    )
    {
        const std::size_t count   = sizeof(d_tests_series_sums) /
                                    sizeof(d_tests_series_sums[0]);
        const long double epsilon = static_cast<long double>(
            std::numeric_limits<Type>::epsilon());
        m::expr_series_options options;
        bool              fine    = true;

        options.epsilons = _epsilons;

        for (std::size_t i = 0; i < count; ++i)
        {
            const d_tests_series_case&  one   = d_tests_series_sums[i];
            m::expr_series_report       report;
            const m::expr_result<Type>  found = m::parse(one.term)
                .series<Type>("k", one.from, m::expr_bindings(), options,
                              &report);
            const long double           bound = report.error +
                                                (2.0L * epsilon * one.sum);

            fine = ( (fine)                                             &&
                     (d_tests_near(found, one.sum, _places * epsilon))  &&
                     (std::fabs(static_cast<long double>(found.value()) -
                                one.sum) <= bound)                      &&
                     (report.terms > 0) );
        }

        return fine;
    }

    // d_tests_series_none_in
    //   in Type, in _precision: each series that has no sum refused.
    template<typename Type>
    bool
    d_tests_series_none_in(
        m::expr_working_precision _precision
    )
    {
        const std::size_t      count = sizeof(d_tests_series_none) /
                                       sizeof(d_tests_series_none[0]);
        m::expr_series_options options;
        bool                   fine  = true;

        options.precision = _precision;

        for (std::size_t i = 0; i < count; ++i)
        {
            const m::expr_result<Type> found =
                m::parse(d_tests_series_none[i].term)
                    .series<Type>("k", d_tests_series_none[i].from,
                                  m::expr_bindings(), options);

            fine = ( (fine)            &&
                     (found.is_err())  &&
                     (found.error().status ==
                          m::expr_status::no_convergence) );
        }

        return fine;
    }

    // d_tests_series_accuracy
    //   the sums in each type, to its last places where pairs hold; and the
    // series without one refused, by each working precision.
    void
    d_tests_series_accuracy()
    {
        typedef m::expr_working_precision precision;

#if D_INTERNAL_MATH_EXPR_PAIRS
        D_TESTS_EXPECT( d_tests_series_sums_in<float>(1.0L),
                        "series in float to its last place");
        D_TESTS_EXPECT( d_tests_series_sums_in<double>(1.0L),
                        "series in double to its last place");

        // a long double of 64 bits, or fewer
        if (std::numeric_limits<long double>::digits <= 64)
        {
            // 1 / (k log(k)^2)'s is known to some 20 epsilons of it
            D_TESTS_EXPECT( d_tests_series_sums_in<long double>(8.0L, 256),
                            "series in long double to its last places");
        }
#endif  // D_INTERNAL_MATH_EXPR_PAIRS

        D_TESTS_EXPECT( (d_tests_series_none_in<float>(precision::pairs))   &&
                        (d_tests_series_none_in<double>(precision::pairs))  &&
                        (d_tests_series_none_in<long double>(
                            precision::pairs))                              &&
                        (d_tests_series_none_in<double>(precision::wide))   &&
                        (d_tests_series_none_in<float>(precision::own))     &&
                        (d_tests_series_none_in<double>(precision::own))    &&
                        (d_tests_series_none_in<long double>(
                            precision::own)),
                        "a series with no sum refused, in each type and "
                        "working precision");

        return;
    }

    // d_tests_series_by
    //   whether the series of _term from _from, by _method, is _want within
    // 2^-40, and by that method.
    bool
    d_tests_series_by(
        const char*           _term,
        int                   _from,
        m::expr_series_method _method,
        long double           _want
    )
    {
        m::expr_series_options options(_method);
        m::expr_series_report  report;

        // half the digits: one method alone, without pairs, may have no more
        options.epsilons = 0;

        const m::expr_result<double> found = m::parse(_term)
            .series<double>("k", _from, m::expr_bindings(), options,
                            &report);

        return ( (d_tests_near(found, _want, std::ldexp(1.0L, -40))) &&
                 (report.method == _method) );
    }

    // d_tests_series_methods
    //   each method by its name; what the report tells; a term that has no
    // value in pairs in the next type down; and a sum of 0, refused relative
    // to itself and given relative to its terms.
    void
    d_tests_series_methods()
    {
        typedef m::expr_series_method     method;
        typedef m::expr_working_precision precision;

        m::expr_series_options own;
        m::expr_series_options wide;
        m::expr_series_options terms;
        m::expr_series_report  in_own;
        m::expr_series_report  in_wide;
        m::expr_series_report  in_pairs;
        const m::expr          square = m::parse("1 / k ^ 2");
        const m::expr          none   = m::parse("1 / (k * (k + 1)) - "
                                                 "1 / 2 ^ k");
        const long double      sum    = 1.644934066848226436472415166646L;

        own.precision     = precision::own;
        wide.precision    = precision::wide;
        terms.relative_to = m::expr_series_scale::terms;

        D_TESTS_EXPECT( (d_tests_series_by("0.99 ^ k", 0,
                                           method::direct, 100.0L))    &&
                        (d_tests_series_by("1 / k ^ 2", 1,
                                           method::levin, sum))        &&
                        (d_tests_series_by("k ^ (-11 / 10)", 1,
                                           method::levin,
                                           10.58444846495080982638L))  &&
                        (d_tests_series_by("sin(k) / k", 1,
                                           method::epsilon,
                                           1.070796326794896619231L))  &&
                        (d_tests_series_by("(-1) ^ (k + 1) / k", 1,
                                           method::alternating,
                                           0.693147180559945309417L))  &&
                        (d_tests_series_by("k ^ (-3 / 2)", 1,
                                           method::condensed,
                                           2.612375348685488343349L)),
                        "each method by its name");
        D_TESTS_EXPECT( (d_tests_near(square.series<double>(
                                          "k", 1, m::expr_bindings(), own,
                                          &in_own),
                                      sum, 1.0e-10L))           &&
                        (d_tests_near(square.series<float>(
                                          "k", 1, m::expr_bindings(), wide,
                                          &in_wide),
                                      sum, 1.0e-6L))            &&
                        (d_tests_near(square.series<double>(
                                          "k", 1, m::expr_bindings(),
                                          m::expr_series_options(),
                                          &in_pairs),
                                      sum, 1.0e-12L))           &&
                        (in_own.precision == precision::own)    &&
                        (in_wide.precision == precision::wide)  &&
                        ( (in_pairs.precision == precision::pairs) ||
                          (D_INTERNAL_MATH_EXPR_PAIRS == 0) )   &&
                        (in_pairs.error < 1.0e-9L)              &&
                        (in_pairs.terms >= 96),
                        "a series in each working precision, and its report");
        D_TESTS_EXPECT( (none.series<double>("k", 1).is_err())           &&
                        (std::fabs(none.series<double>(
                             "k", 1, m::expr_bindings(), terms).value()) <
                             1.0e-15),
                        "a sum of 0 refused relative to itself, and given "
                        "relative to its terms");

        return;
    }

    // d_tests_series_terms
    //   terms that grow before they shrink, summed; that grow for ever, an
    // infinity; a series and a sum inside a series; terms past double's
    // range in a long double's; and in a complex type.
    void
    d_tests_series_terms()
    {
        typedef m::complex<double> number;

        const m::expr_result<double> grows   =
            m::parse("300 ^ k / k!").series<double>("k", 0);
        m::expr_series_options       loose;

        // half the type's digits
        loose.epsilons = 0;

        const m::expr_result<double> falls   =
            m::parse("(-20) ^ k / k!")
                .series<double>("k", 0, m::expr_bindings(), loose);
        const m::expr_result<double> nested  =
            m::parse("series(1 / (k ^ 2 * j ^ 2), j, 1)")
                .series<double>("k", 1, m::expr_bindings(), loose);
        const m::expr_result<double> partial =
            m::parse("sum(1 / j, j, 1, k) / 2 ^ k").series<double>("k", 1);
        const m::expr_result<number> turned  =
            m::parse("series((1 + im) ^ k / k!, k, 0)").eval<number>();

        D_TESTS_EXPECT( ( (d_tests_near(grows,
                                        1.942426395241255936584209e130L,
                                        1.0e-14L)) ||
                          (std::numeric_limits<long double>::max_exponent ==
                               std::numeric_limits<double>::max_exponent) )  &&
                        (std::isinf(m::parse("1.5 ^ k")
                                        .series<double>("k", 0).value()))    &&
                        (std::isinf(m::parse("-(2 ^ k)")
                                        .series<float>("k", 0).value()))     &&
                        (std::isnan(m::parse("sqrt(2 - k)")
                                        .series<double>("k", 0).value())),
                        "terms that grow, then shrink; that grow for ever, "
                        "an infinity; a NaN");
#if D_INTERNAL_MATH_EXPR_PAIRS
        D_TESTS_EXPECT( (d_tests_near(falls,
                                      2.061153622438557827965940e-9L,
                                      1.0e-15L))  &&
                        (d_tests_near(nested,
                                      2.705808084277845478790009L,
                                      1.0e-15L))  &&
                        (d_tests_near(partial,
                                      1.386294361119890618834464L,
                                      1.0e-15L))  &&
                        (m::parse("(-20) ^ k / k!").series<double>("k", 0)
                             .is_err()),
                        "e^-20 by its series, a series of series and one of "
                        "sums, to a double's last places; the first refused "
                        "by the tolerance made by default");
#else
        D_TESTS_EXPECT( (falls.is_err())         &&
                        (d_tests_near(nested,
                                      2.705808084277845478790009L,
                                      1.0e-7L))  &&
                        (d_tests_near(partial,
                                      1.386294361119890618834464L,
                                      1.0e-14L)),
                        "e^-20 by its series refused without pairs; a series "
                        "of series and one of sums");
#endif  // D_INTERNAL_MATH_EXPR_PAIRS
        D_TESTS_EXPECT( (turned.is_ok())                              &&
                        (std::fabs(turned.value().real() -
                                   1.4686939399158851571) < 1.0e-14)  &&
                        (std::fabs(turned.value().imag() -
                                   2.2873552871788423912) < 1.0e-14),
                        "a series of complex terms, its parts'");

        return;
    }

    // d_tests_series_exact
    //   the sums known exactly: geometric, times a polynomial, telescoping,
    // sums of them, to infinity, with a variable bound, from another index;
    // simplified; those that are not known, or have a pole; and the option
    // off.
    void
    d_tests_series_exact()
    {
        m::expr_context inexact;

        inexact.series.exact = false;

        const m::expr_result<m::value> as_long =
            m::parse("series(1 / 2 ^ k, k, 0)").eval(m::expr_bindings(),
                                                     inexact);

        D_TESTS_EXPECT( (d_tests_call_value("series(1 / 2 ^ k, k, 0)", "2"))  &&
                        (d_tests_call_value("series(k ^ 3 / 2 ^ k, k, 0)",
                                            "26"))                            &&
                        (d_tests_call_value("series((-1 / 3) ^ k, k, 0)",
                                            "3 / 4"))                         &&
                        (d_tests_call_value("series(9 / 10 ^ k, k, 1)",
                                            "1"))                             &&
                        (d_tests_call_value("sum(2 ^ (3 - k), k, 2, inf)",
                                            "4"))                             &&
                        (d_tests_call_value("series(x ^ k, k, 0)", "3 / 2",
                                            m::at("x",
                                                  m::value::ratio(1, 3)))),
                        "geometric series exactly, by a polynomial, to "
                        "infinity, of a variable");
        D_TESTS_EXPECT( (d_tests_call_value("series(1 / (k * (k + 1)), k, 1)",
                                            "1"))                         &&
                        (d_tests_call_value("series(1 / (4 * k ^ 2 - 1), k, "
                                            "1)", "1 / 2"))               &&
                        (d_tests_call_value("series(1 / (k * (k - 3)), k, 4)",
                                            "11 / 18"))                   &&
                        (d_tests_call_value("series((2 * k + 1) / (k ^ 2 * "
                                            "(k + 1) ^ 2), k, 1)", "1"))  &&
                        (d_tests_call_value("series(1 / k - 1 / (k + 1) + "
                                            "1 / 2 ^ k, k, 1)", "2")),
                        "telescoping series exactly, and one with a "
                        "geometric one");
        D_TESTS_EXPECT( (m::parse("series(1 / 2 ^ k, k, 0) * x").simplify()
                             .str() == "2 * x")                    &&
                        (m::parse("sum(1 / 3 ^ k, k, 0, inf)").simplify()
                             .str() == "(3/2)")                    &&
                        (m::parse("series(1 / k ^ 2, k, 1)").simplify()
                             .str() == "series(1 / k ^ 2, k, 1)")  &&
                        (m::parse("series(x ^ k, k, 0)").simplify().str() ==
                             "series(x ^ k, k, 0)"),
                        "a constant series simplified to its sum, and no "
                        "other");
        D_TESTS_EXPECT( (!m::parse("series(1 / k ^ 2, k, 1)").eval().value()
                              .is_exact())              &&
                        (!m::parse("series(1 / (k * (k - 3)), k, 1)").eval()
                              .value().is_exact())      &&
                        (d_tests_call_nowhere("series(k / (k ^ 2 - 1), k, "
                                              "2)"))    &&
                        (as_long.value().kind() ==
                             D_MATH_VALUE_LONG_DOUBLE)  &&
                        (d_tests_near(as_long.value(), 2.0L, 1.0e-15L)),
                        "an irrational sum, a pole and none; the option off, "
                        "a long double");

        return;
    }

    // d_tests_series_failure
    //   whether _text's fold in double and as a value, and its program's run
    // at bindings, give the error of _status and _message where the context
    // asks for one.
    bool
    d_tests_series_failure(
        const char*    _text,
        m::expr_status _status,
        const char*    _message
    )
    {
        const m::expr   read = m::parse(_text);
        m::expr_context context;

        context.failures = m::expr_failure::error;

        const m::expr_result<double>   in_type  =
            read.eval<double>(m::expr_bindings(), context);
        const m::expr_result<m::value> as_value =
            read.eval(m::expr_bindings(), context);
        const m::expr_result<double>   compiled =
            read.compile<double>().value().run(m::expr_bindings(), context);

        return ( (d_tests_is_error(in_type, _status, m::expr_no_offset,
                                   _message))  &&
                 (as_value.is_err())           &&
                 (as_value.error().status ==
                      _status)                 &&
                 (compiled.is_err())           &&
                 (compiled.error() == in_type.error()) );
    }

    // d_tests_series_failures
    //   a call that has no value an error where the context asks for one,
    // each kind; but none in a branch not taken; and one that has a value.
    void
    d_tests_series_failures()
    {
        typedef m::expr_status status;

        m::expr_context context;

        context.failures = m::expr_failure::error;

        D_TESTS_EXPECT( (d_tests_series_failure(
                             "1 + series(1 / k, k, 1)",
                             status::no_convergence,
                             "series over k: no sum within the tolerance"))  &&
                        (d_tests_series_failure(
                             "limit(sin(1 / x), x, 0)",
                             status::no_convergence,
                             "limit over x: values that settle on none"))    &&
                        (d_tests_series_failure(
                             "sum(k, k, 1, 5 / 2)",
                             status::bad_bound,
                             "sum over k: a last index that is no whole "
                             "number"))                                      &&
                        (d_tests_series_failure(
                             "product(k, k, 1, 10 ^ 9)",
                             status::too_many_terms,
                             "product over k: more than 16777216 terms")),
                        "a call with no value an error, where it is asked "
                        "for");
        D_TESTS_EXPECT( (m::parse("piecewise(when(1 < 2, 3), "
                                  "otherwise(series(1, k, 0)))")
                             .eval<double>(m::expr_bindings(), context)
                             .value() == 3.0)   &&
                        (m::parse("sum(k, k, 1, 4)")
                             .eval<double>(m::expr_bindings(), context)
                             .value() == 10.0)  &&
                        (std::isnan(m::parse("sum(log(k), k, -1, 1)")
                                        .eval<double>(m::expr_bindings(),
                                                      context).value())),
                        "none in a branch not taken; a value, and a NaN of "
                        "the terms', no failure");

        return;
    }

    // d_tests_series_compensated
    //   a million tenths in float, compensated, in the type and as a value:
    // the nearest float to their sum.
    void
    d_tests_series_compensated()
    {
        const m::expr tenths = m::parse("sum(x, k, 1, 1000000)");
        const float   want   = static_cast<float>(
            static_cast<double>(0.1f) * 1000000.0);

        D_TESTS_EXPECT( (m::parse("1 / 10").sum<float>("k", 1, 1000000)
                             .value() == want)  &&
                        (tenths.eval<float>(m::at("x", 0.1f)).value() ==
                             want)              &&
                        (d_tests_near(tenths.eval(m::at("x", 0.1f)).value(),
                                      static_cast<long double>(want),
                                      0.001L)),
                        "a million tenths in float, compensated, to the "
                        "last place");

        return;
    }

}  // namespace

#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER


#endif  // DJINTERP_TESTS_CPP_MATH_EXPR_T_EXPR_FACE_SERIES_HPP
