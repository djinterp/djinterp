/*******************************************************************************
* djinterp [math]                                       t_expr_face_integral.hpp
*
* One part of t_expr_face.cpp, the expression language's face test (S438), its
* section 23: integrals by rules that adapt, and a text's own, chunk 108 (S708).
* The test includes the parts in order, one program; each part includes the one
* before it.
*   The options and the knobs; 53 integrals whose values are known, smooth
* ones, ones whose integrand has a pole or a corner at an end or within, over
* infinite ranges, and of integrands that swing without end, and 48 of the
* derivatives of terms drawn at random, each to the last place of float, double
* and long double; each rule by its name; those that have no value, refused;
* what an integral tells of itself; its tolerance, points, pieces and precision;
* its range; and an integral in a text: as a value, in each type, compiled, in
* and around the other calls, its errors, substituted in, simplified and
* differentiated.
*
*
* requires:  C++11 <--> C++26
* path:      /tests/djinterp/modules/math/cpp/expr/t_expr_face_integral.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.23
*                                                            revised: 2026.12.26
*******************************************************************************/

#ifndef DJINTERP_TESTS_CPP_MATH_EXPR_T_EXPR_FACE_INTEGRAL_HPP
#define DJINTERP_TESTS_CPP_MATH_EXPR_T_EXPR_FACE_INTEGRAL_HPP 1

#include "./t_expr_face_limits.hpp"  // the part before

#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// std
#include <cmath>        // std::fabs, std::isnan, std::isinf
#include <cstddef>      // std::size_t
#include <limits>       // std::numeric_limits
#include <string>       // std::string
#include <type_traits>  // std::is_same


namespace
{
    //==========================================================================
    // 23. INTEGRALS BY RULES THAT ADAPT, AND A TEXT'S OWN
    //==========================================================================

    // d_tests_integral_options
    //   an integral's options made by default are the knobs', in a context
    // too; each enum's values cfg_expr.h's; and a report made by default tells
    // nothing.
    void
    d_tests_integral_options()
    {
        typedef m::expr_quadrature rule;

        const m::expr_quadrature_options options;
        const m::expr_quadrature_options by_name(rule::oscillating);
        const m::expr_quadrature_report  report;
        const m::expr_context            context;
        const m::expr_context            complex(false);

        D_TESTS_EXPECT( (options.rule == rule::automatic)             &&
                        (options.pieces == 8)                         &&
                        (options.points == 131072)                    &&
                        (options.tolerance == 0.0L)                   &&
                        (options.epsilons == 16)                      &&
                        (options.relative_to ==
                             m::expr_series_scale::terms)             &&
                        (options.precision ==
                             m::expr_working_precision::pairs)        &&
                        (options.pieces ==
                             D_CFG_MATH_EXPR_QUADRATURE_PIECES)       &&
                        (options.points ==
                             D_CFG_MATH_EXPR_QUADRATURE_POINTS)       &&
                        (options.epsilons ==
                             D_CFG_MATH_EXPR_QUADRATURE_EPSILONS)     &&
                        (static_cast<int>(options.relative_to) ==
                             D_CFG_MATH_EXPR_QUADRATURE_SCALE)        &&
                        (static_cast<int>(options.precision) ==
                             D_CFG_MATH_EXPR_QUADRATURE_PRECISION)    &&
                        (by_name.rule == rule::oscillating)           &&
                        (by_name.points == options.points)            &&
                        (by_name.epsilons == options.epsilons)        &&
                        (context.integrals.rule == options.rule)      &&
                        (context.integrals.points == options.points)  &&
                        (complex.integrals.pieces == options.pieces),
                        "an integral's options made by default, the knobs'");
        D_TESTS_EXPECT( (static_cast<int>(rule::gauss_kronrod) ==
                             D_CFG_MATH_EXPR_QUADRATURE_GAUSS_KRONROD)       &&
                        (static_cast<int>(rule::double_exponential) ==
                             D_CFG_MATH_EXPR_QUADRATURE_DOUBLE_EXPONENTIAL)  &&
                        (static_cast<int>(rule::oscillating) ==
                             D_CFG_MATH_EXPR_QUADRATURE_OSCILLATING)         &&
                        (static_cast<int>(rule::automatic) ==
                             D_CFG_MATH_EXPR_QUADRATURE_AUTOMATIC),
                        "each rule's value cfg_expr.h's");
        D_TESTS_EXPECT( (report.error == 0.0L)  &&
                        (report.points == 0)    &&
                        (report.pieces == 0)    &&
                        (report.precision == m::expr_working_precision::own),
                        "a report made by default tells nothing");

        return;
    }

    // d_tests_integral_case
    //   struct: an integrand in x, or a term whose derivative by x is one; the
    // range, as a text's bounds; the integral, by mpmath, 34 digits of it; and
    // that of the integrand's magnitude, or more.
    struct d_tests_integral_case
    {
        const char* term;
        const char* from;
        const char* to;
        long double want;
        long double size;
    };

    // d_tests_integral_known
    //   table: integrals whose values are known.
    static const d_tests_integral_case d_tests_integral_known[] =
        {
            { "exp(x)",
              "0", "1", 1.718281828459045235360287471352662L, 1.7183L },
            { "1 / (1 + x ^ 2)",
              "0", "1", 0.7853981633974483096156608458198757L, 0.7854L },
            { "x ^ 20",
              "-1", "1", 0.09523809523809523809523809523809524L, 0.095238L },
            { "cos(50 * x)",
              "0", "1", -0.005247497074078575718287872938252451L, 0.64L },
            { "sin(x) ^ 2",
              "0", "pi", 1.570796326794896619231321691639751L, 1.5708L },
            { "log(1 + x) / (1 + x ^ 2)",
              "0", "1", 0.2721982612879502663125861122797017L, 0.2722L },
            { "atan(sqrt(x ^ 2 + 2)) / ((x ^ 2 + 1) * sqrt(x ^ 2 + 2))",
              "0", "1", 0.5140418958900707613976297395768829L, 0.51404L },
            { "exp(x) * sin(x)",
              "0", "pi", 12.07034631638963450286454318397427L, 12.07L },
            { "sqrt(sin(x))",
              "0", "pi", 2.396280469471184414879844984560648L, 2.3963L },
            { "log(tan(x))",
              "0", "pi / 2", 0.0L, 1.8319L },
            { "sqrt(x)",
              "0", "1", 0.6666666666666666666666666666666667L, 0.66667L },
            { "1 / sqrt(x)",
              "0", "1", 2.0L, 2.0L },
            { "log(x)",
              "0", "1", -1.0L, 1.0L },
            { "log(x) ^ 2",
              "0", "1", 2.0L, 2.0L },
            { "x ^ (-9/10)",
              "0", "1", 10.0L, 10.0L },
            { "x ^ x",
              "0", "1", 0.7834305107121344070592643865269755L, 0.78343L },
            { "1 / sqrt(1 - x)",
              "0", "1", 2.0L, 2.0L },
            { "1 / sqrt(1 - x ^ 2)",
              "-1", "1", 3.141592653589793238462643383279503L, 3.1416L },
            { "sqrt(1 - x ^ 2)",
              "0", "1", 0.7853981633974483096156608458198757L, 0.7854L },
            { "log(x) / (1 - x)",
              "0", "1", -1.644934066848226436472415166646025L, 1.6449L },
            { "sin(1 / x)",
              "0", "1", 0.5040670619069283719898561177411482L, 0.8L },
            { "abs(x - 1/3)",
              "0", "1", 0.2777777777777777777777777777777778L, 0.27778L },
            { "floor(5 * x)",
              "0", "1", 2.0L, 2.0L },
            { "sign(x - 0.3)",
              "-1", "1", -0.6L, 2.0L },
            { "log(abs(x - 1/3))",
              "0", "1", -1.636514168294812818450423822617075L, 1.6365L },
            { "1 / sqrt(abs(x))",
              "-1", "1", 4.0L, 4.0L },
            { "1 / sqrt(abs(x - 0.25))",
              "0", "1", 2.732050807568877293527446341505872L, 2.7321L },
            { "1 / ((x - 0.3) ^ 2 + 0.000001)",
              "0", "1", 3136.830762145301293399296335784189L, 3136.8L },
            { "exp(-x ^ 2)",
              "-inf", "inf", 1.772453850905516027298167483341145L, 1.7725L },
            { "1 / (1 + x ^ 2)",
              "-inf", "inf", 3.141592653589793238462643383279503L, 3.1416L },
            { "exp(-x)",
              "0", "inf", 1.0L, 1.0L },
            { "exp(x)",
              "-inf", "0", 1.0L, 1.0L },
            { "x ^ 2 * exp(-x)",
              "0", "inf", 2.0L, 2.0L },
            { "exp(-x) / sqrt(x)",
              "0", "inf", 1.772453850905516027298167483341145L, 1.7725L },
            { "log(x) * exp(-x)",
              "0", "inf", -0.5772156649015328606065120900824024L, 1.0L },
            { "x / (exp(x) - 1)",
              "0", "inf", 1.644934066848226436472415166646025L, 1.6449L },
            { "x ^ 3 / (exp(x) - 1)",
              "0", "inf", 6.493939402266829149096022179247007L, 6.4939L },
            { "1 / x ^ 2",
              "1", "inf", 1.0L, 1.0L },
            { "1 / x ^ (3/2)",
              "1", "inf", 2.0L, 2.0L },
            { "1 / (exp(x) + exp(-x))",
              "-inf", "inf", 1.570796326794896619231321691639751L, 1.5708L },
            { "log(x) / (1 + x ^ 2)",
              "0", "inf", 0.0L, 1.8319L },
            { "1 / (1 + x ^ 4)",
              "0", "inf", 1.110720734539591561753970247515173L, 1.1107L },
            { "exp(-(x - 30) ^ 2)",
              "0", "inf", 1.772453850905516027298167483341145L, 1.7725L },
            { "sin(x) / x",
              "0", "inf", 1.570796326794896619231321691639751L, 4.0L },
            { "cos(x) / (1 + x ^ 2)",
              "0", "inf", 0.5778636748954608589550465916563481L, 1.1L },
            { "sin(x ^ 2)",
              "0", "inf", 0.6266570686577501256039413212027613L, 5.0L },
            { "sin(x) / sqrt(x)",
              "0", "inf", 1.253314137315500251207882642405523L, 9.0L },
            { "x * sin(x) / (1 + x ^ 2)",
              "0", "inf", 0.5778636748954608589550465916563481L, 2.7L },
            { "cos(x) / x",
              "1", "inf", -0.3374039229009681346626462038891508L, 2.5L },
            { "(sin(x) / x) ^ 2",
              "0", "inf", 1.570796326794896619231321691639751L, 1.5708L },
            { "(1 + cos(x)) / (1 + x ^ 2)",
              "0", "inf", 2.1486600016903574781863682832961L, 2.1487L },
            { "(cos(x) - cos(2 * x)) / x",
              "0", "inf", 0.6931471805599453094172321214581766L, 5.0L },
            { "sin(x) ^ 3 / x ^ 2",
              "0", "inf", 0.8239592165010822685464339276918943L, 0.82396L },
            { "exp(-x / 50) * sin(x)",
              "0", "inf", 0.999600159936025589764094362255098L, 18.0L },
            { "cos(10 * x) * exp(-x / 1000)",
              "0", "inf", 9.999999900000000999999990000000100e-6L, 3.0L }
        };

    // d_tests_integral_drawn
    //   table: terms drawn at random, and by how much each changes over the
    // range, which is the integral of its derivative.
    static const d_tests_integral_case d_tests_integral_drawn[] =
        {
            { "atan(sqrt(1 + (((x ^ 2)) - (x)) ^ 2))",
              "2.73", "2.91", 0.0289955726103901007791780672824L, 0.028996L },
            { "(1 / (1 + (exp(-(x) ^ 2)) ^ 2)) + ((atan(x)) + (1 / (1 + ((x "
              "+ 2.78)) ^ 2)))",
              "1.36", "1.65", 0.102362468640027769622907198995L, 0.10236L },
            { "sin(sin(11 * (atan(x))))",
              "0.31", "2.01", -0.186554419594974583589181935085L, 4.5349L },
            { "tanh(log(1 + ((0.382 * x)) ^ 2))",
              "2.39", "3.13", 0.168791583969588622784052620111L, 0.16879L },
            { "(tanh(sqrt(1 + ((x - 0.511)) ^ 2))) - ((1 / (1 + (x) ^ 2)) * "
              "(sqrt(1 + ((0.94 * x)) ^ 2)))",
              "0.91", "1.54", 0.298709895615325370281742553309L, 0.29871L },
            { "atan(125 * (tanh((0.8 * x))))",
              "0.09", "0.87", 0.0975546410720987684144158238942L, 0.097555L },
            { "log(1 + (sqrt(1 + (sin(x)) ^ 2)) ^ 2)",
              "-2.35", "-1.12", 0.114483425002100526040372315467L, 0.24521L },
            { "exp(-(cos((x + 3))) ^ 2)",
              "0.09", "1.47", 0.575158211235434935701561488982L, 0.57712L },
            { "sqrt(1 + (tanh(exp(-((x + 0.816)) ^ 2))) ^ 2)",
              "-1.15", "-0.72", 0.0261500346004646263623276636319L, 0.030844L },
            { "sin(9 * (tanh(((2.07 * x)) + (x))))",
              "0.19", "0.6", 1.7615904407720473528270844668L, 2.2382L },
            { "exp(-(tanh(cos(x))) ^ 2)",
              "-0.95", "-0.64", -0.117555413167871141941699966724L, 0.11755L },
            { "tanh(sin(27 * (log(1 + ((x ^ 2)) ^ 2))))",
              "3.29", "6.85", 0.475847185778466253584448874851L, 38.422L },
            { "((exp(-((x + 0.56)) ^ 2)) * (tanh(x))) * (1 / (0.1 + (1 / (1 "
              "+ ((x - 5)) ^ 2)) ^ 2))",
              "0.83", "1.16", -0.547702898760525288763901873722L, 0.5477L },
            { "log(1 + (cos(sqrt(1 + (x) ^ 2))) ^ 2)",
              "-2.24", "-0.24", -0.231454457992686423734168521153L, 0.70389L },
            { "sin(29 * (atan(94 * (tanh(x)))))",
              "1.74", "2.34", 0.0043668391056480423014544315949L, 0.0043668L },
            { "(tanh((x + 0.244))) * (cos(x))",
              "0.07", "0.88", 0.212100098785769862432087481963L, 0.318L },
            { "(sin(atan(x))) - (1 / (0.001 + (exp(-(x) ^ 2)) ^ 2))",
              "1.79", "2.16", -540.918050659233274119366307185L, 540.92L },
            { "(exp(-(sqrt(1 + ((x ^ 2)) ^ 2)) ^ 2)) * ((log(1 + (x) ^ 2)) + "
              "(sin(8 * ((x - 0.685)))))",
              "-2.4", "-0.86", 0.161486108651771741425165518145L, 0.25981L },
            { "(exp(-(log(1 + (x) ^ 2)) ^ 2)) * ((cos(x)) - (((x - 0.967)) * "
              "(x)))",
              "-1.76", "2.31", 0.557377071217059048094897107755L, 3.9484L },
            { "(tanh(exp(-((x - 9)) ^ 2))) - ((log(1 + (x) ^ 2)) + (atan(81 "
              "* (x))))",
              "3.18", "11.27", -2.44107371550540388816793696222L, 3.0968L },
            { "(cos(sqrt(1 + (x) ^ 2))) + (sin(29 * (exp(-((x - 0.67)) ^ "
              "2))))",
              "2.72", "2.96", -0.297201570130265004494771561981L, 0.2972L },
            { "((sqrt(1 + ((x ^ 2)) ^ 2)) * ((x) * ((x ^ 2)))) + (log(1 + "
              "(tanh((x + 2.27))) ^ 2))",
              "-2.76", "-1.87", 137.694626440689138015101616376L, 137.69L },
            { "(sin(17 * (exp(-((x ^ 2)) ^ 2)))) * (tanh(log(1 + ((x - 5)) ^ "
              "2)))",
              "-3.66", "-0.72", 0.413833332321320646327911621811L, 8.3898L },
            { "(cos(sin((0.613 * x)))) * (atan(174 * (sqrt(1 + (x) ^ 2))))",
              "3.63", "4.26", 0.272319092962146903292055164971L, 0.27232L },
            { "(sin(x) / (1 + ((x - 1)) ^ 2)) * (atan((30 * x + 7)))",
              "-inf", "1.81", 0.911915737218484601298971534482L, 2.7634L },
            { "exp(sqrt(1 + (1 / (1 + ((5 * x + 0.5)) ^ 2)) ^ 2))",
              "-inf", "2.56", 0.0000429498267203490386418026996442L, 2.7893L },
            { "(sqrt(1 + (atan((1 * x - 2)) ^ 2) ^ 2)) * (sin(1 / sqrt(1 + "
              "((2 * x + 7)) ^ 2)))",
              "-0.06", "inf", -0.229667668201937331927274708251L, 0.27753L },
            { "sqrt(1 + ((atan((0.1 * x + 0.5)) ^ 2) + (atan((1 * x - 2)) ^ "
              "2)) ^ 2)",
              "0", "inf", 3.28132155197846223539642921723L, 4.6554L },
            { "(exp(atan((1 * x - 20)) ^ 2)) + ((tanh((0.1 * x))) * (atan((1 "
              "* x - 20))))",
              "-inf", "1.53", -3.61463720327369359242235694988L, 3.6146L },
            { "(((0.1 * x - 2)) * exp(-((2 * x + 0.5)) ^ 2)) + (sin(x) / (1 "
              "+ (x) ^ 2))",
              "-0.68", "inf", 1.41703967280652413695852298018L, 4.1814L },
            { "exp((atan((0.1 * x))) + (atan((1000 * x - 20))))",
              "0", "inf", 22.9221639345526746690395099734L, 22.922L },
            { "((tanh((1000 * x))) * (exp(-((1 * x)) ^ 2))) + (exp(1 / (1 + "
              "((2 * x + 7)) ^ 2)))",
              "1.55", "inf", -0.10024651051871540475448936418L, 0.10025L },
            { "sqrt(1 + (tanh((0.01 * x + 1))) ^ 2)",
              "-1.59", "inf", 0.161306418160178560932380773792L, 0.16131L },
            { "(exp(tanh((1000 * x - 20)))) + (sqrt(1 + (tanh((1 * x - 2))) "
              "^ 2))",
              "-inf", "1.73", 1.97035421491639062013316646091L, 2.7274L },
            { "(tanh((1 * x))) + (atan((1 * x)))",
              "-inf", "-0.7", 1.35570258528852450637887563205L, 1.3557L },
            { "(tanh((1 * x - 2))) * (sin((10 * x)) / (1 + (x) ^ 2))",
              "1.12", "inf", -0.306826679371531926304497161095L, 2.8947L },
            { "sin(1 / sqrt(1 + ((5 * x - 20)) ^ 2))",
              "0", "inf", -0.0499168640799362657130724765932L, 1.6227L },
            { "(exp(atan((2 * x + 1)))) + (sin(atan((5 * x))))",
              "-inf", "2.12", 5.77145184108844168780975490709L, 5.7714L },
            { "((tanh((0.01 * x + 1))) * (atan((2 * x - 2)))) * (sqrt(1 + (1 "
              "/ (1 + ((5 * x)) ^ 2)) ^ 2))",
              "-1.04", "inf", 2.57883230563267462509451210736L, 3.0663L },
            { "(sqrt(1 + (tanh((5 * x))) ^ 2)) + ((atan((1 * x)) ^ 2) * "
              "(sin((2 * x)) / (1 + (x) ^ 2)))",
              "-inf", "2.12", -0.206965329801764553693230553477L, 3.1658L },
            { "sqrt(1 + (exp(atan((1000 * x + 7)) ^ 2)) ^ 2)",
              "0", "inf", 4.06535485744034305542921599417L, 4.0653L },
            { "(sin(exp(-((0.1 * x + 1)) ^ 2))) * (sqrt(1 + (sin(x) / (1 + "
              "((x - 1)) ^ 2)) ^ 2))",
              "0.13", "inf", -0.351708586922325384863464653268L, 0.4294L },
            { "sin(sqrt(1 + (tanh((1000 * x + 1))) ^ 2))",
              "0", "inf", 0.0366002041161854116923572740403L, 0.0366L },
            { "sin(exp(tanh((0.01 * x))))",
              "0", "inf", -0.430689694304987811176492829612L, 0.74774L },
            { "(sqrt(1 + (tanh((5 * x))) ^ 2)) + (exp(atan((30 * x))))",
              "-0.87", "inf", 4.59471809630221617105629090223L, 5.099L },
            { "((atan((30 * x + 0.5)) ^ 2) * (exp(-((200 * x - 2)) ^ 2))) + "
              "(sin(tanh((1 * x))))",
              "-inf", "inf", 1.68294196961579301330500464326L, 1.6829L },
            { "(sin(tanh((200 * x)))) + ((atan((2 * x + 7))) + (atan((2 * x "
              "+ 0.5)) ^ 2))",
              "-inf", "inf", 4.82453462320558625176764802654L, 8.0618L },
            { "(sin(tanh((1 * x)))) * (exp(1 / sqrt(1 + ((1000 * x - 2)) ^ "
              "2)))",
              "-inf", "inf", 1.68294196961579301330500464326L, 1.6835L }
        };

    // d_tests_integral_text
    //   _term's integral over _case's range, as a text.
    std::string
    d_tests_integral_text(
        const std::string&           _term,
        const d_tests_integral_case& _case
    )
    {
        return "integral(" + _term + ", x, " + _case.from + ", " + _case.to +
               ")";
    }

    // d_tests_integral_right
    //   whether _text is _case's integral in Type, within an epsilon of the
    // integral of the integrand's magnitude. Where there are no pairs of
    // doubles (pair.hpp), a 32-bit x87, it is computed in long double, with the
    // digits that has: it is then within the tolerance, or refused, one more
    // of _refused.
    template<typename Type>
    bool
    d_tests_integral_right(
        const std::string&           _text,
        const d_tests_integral_case& _case,
        int&                         _refused
    )
    {
        const m::expr_result<Type> found = m::parse(_text).eval<Type>();

        if (found.is_err())
        {
            return false;
        }

        const long double off  = std::fabs(
            static_cast<long double>(found.value()) - _case.want);
        const long double unit =
            std::numeric_limits<Type>::epsilon() * _case.size;

#if D_INTERNAL_MATH_EXPR_PAIRS
        static_cast<void>(_refused);

        return (off <= unit);
#else
        const bool refused = (std::isnan(found.value()));

        _refused += ( (refused) ? 1 : 0 );

        return ( (refused) || (off <= 16.0L * unit) );
#endif  // D_INTERNAL_MATH_EXPR_PAIRS
    }

    // d_tests_integral_values
    //   each known integral, and each drawn term's change, to the last place
    // of each type.
    void
    d_tests_integral_values()
    {
        int refused = 0;

        for (std::size_t i = 0; i < sizeof(d_tests_integral_known) /
                                    sizeof(d_tests_integral_known[0]); ++i)
        {
            const d_tests_integral_case& one  = d_tests_integral_known[i];
            const std::string            text =
                d_tests_integral_text(one.term, one);

            D_TESTS_EXPECT( (d_tests_integral_right<float>(text, one,
                                                           refused))   &&
                            (d_tests_integral_right<double>(text, one,
                                                            refused))  &&
                            (d_tests_integral_right<long double>(text, one,
                                                                 refused)),
                            text.c_str());
        }

        for (std::size_t i = 0; i < sizeof(d_tests_integral_drawn) /
                                    sizeof(d_tests_integral_drawn[0]); ++i)
        {
            const d_tests_integral_case& one  = d_tests_integral_drawn[i];
            const std::string            text = d_tests_integral_text(
                m::parse(one.term).diff("x").str(), one);

            D_TESTS_EXPECT( (d_tests_integral_right<float>(text, one,
                                                           refused))   &&
                            (d_tests_integral_right<double>(text, one,
                                                            refused))  &&
                            (d_tests_integral_right<long double>(text, one,
                                                                 refused)),
                            one.term);
        }

        D_TESTS_EXPECT( (refused <= 18),
                        "few refused where there are no pairs of doubles");

        return;
    }

    // d_tests_integral_by
    //   the integral of _term, over x from _from to _to in double, by _options;
    // a NaN where it is an error.
    double
    d_tests_integral_by(
        const char*                       _term,
        double                            _from,
        double                            _to,
        const m::expr_quadrature_options& _options,
        m::expr_quadrature_report*        _report = D_NULLPTR
    )
    {
        const m::expr_result<double> found =
            m::parse(_term).integrate<double>("x", _from, _to,
                                              m::expr_bindings(), _options,
                                              _report);

        return ( (found.is_ok()) ? found.value()
                                 : std::numeric_limits<double>::quiet_NaN() );
    }

    // d_tests_integral_rules
    //   each rule that adapts by its name, over a finite range and an infinite
    // one, where its points or its series suit the integrand; and the four that
    // do not a NaN where a bound is an infinity, and the same rule in a text's
    // context.
    void
    d_tests_integral_rules()
    {
        typedef m::expr_quadrature rule;

        const double                     inf     =
            std::numeric_limits<double>::infinity();
        const double                     unit    =
            std::numeric_limits<double>::epsilon();
        const m::expr_quadrature_options kronrod(rule::gauss_kronrod);
        const m::expr_quadrature_options crowded(rule::double_exponential);
        const m::expr_quadrature_options swung(rule::oscillating);
        const double                     half_pi = 1.5707963267948966;
        const rule                       four[4] = {
            rule::trapezoid, rule::simpson, rule::gauss_legendre5,
            rule::romberg };
        m::expr_context                  context;
        bool                             none    = true;

        D_TESTS_EXPECT( (std::fabs(d_tests_integral_by("exp(x)", 0, 1,
                                                       kronrod) -
                                   1.7182818284590452) <= 2 * unit)  &&
                        (std::fabs(d_tests_integral_by("1 / (1 + x ^ 2)", 0,
                                                       inf, kronrod) -
                                   half_pi) <= 2 * unit)             &&
                        (std::fabs(d_tests_integral_by("1 / sqrt(x)", 0, 1,
                                                       crowded) -
                                   2.0) <= 2 * unit)                 &&
                        (std::fabs(d_tests_integral_by("exp(-x)", 0, inf,
                                                       crowded) -
                                   1.0) <= 2 * unit)                 &&
                        (std::fabs(d_tests_integral_by("sin(x) / x", 0, inf,
                                                       swung) -
                                   half_pi) <= 2 * unit),
                        "each rule that adapts, by its name");

        for (std::size_t i = 0; i < 4; ++i)
        {
            const m::expr_quadrature_options one(four[i]);
            const m::expr_result<double>     past =
                m::parse("exp(-x)").integrate<double>("x", 0, inf,
                                                      m::expr_bindings(),
                                                      one);

            none = ( (none)          &&
                     (past.is_ok())  &&
                     (std::isnan(past.value())) );
        }

        context.integrals.rule         = rule::simpson;
        context.integrals.subintervals = 2;

        D_TESTS_EXPECT( none,
                        "a rule that does not adapt a NaN over an infinite "
                        "range");
        D_TESTS_EXPECT( (std::fabs(m::parse("integral(x ^ 4, x, 0, 1)")
                                       .eval<double>(m::expr_bindings(),
                                                     context).value() -
                                   5.0 / 24.0) <= unit),
                        "a text's integral by its context's rule: Simpson's of "
                        "two subintervals");

        return;
    }

    // d_tests_integral_refused
    //   integrals that have no value, of a pole, a height that does not fall,
    // swings that do not, or a weight past the numbers' range: no convergence,
    // and in a text a NaN, a domain error as a value, or an error where the
    // context asks for one; an infinity, where the integrand is one all over a
    // piece of the range; and a NaN, where it has no value past a place, though
    // it be 0 there.
    void
    d_tests_integral_refused()
    {
        static const d_tests_integral_case none[] =
            {
                { "1 / x", "0", "1", 0.0L, 0.0L },
                { "1 / x ^ 2", "-1", "1", 0.0L, 0.0L },
                { "tan(x)", "0", "2", 0.0L, 0.0L },
                { "1 / x", "1", "inf", 0.0L, 0.0L },
                { "1", "0", "inf", 0.0L, 0.0L },
                { "sin(x)", "0", "inf", 0.0L, 0.0L },
                { "x * sin(x)", "0", "inf", 0.0L, 0.0L },
                { "(1 + sin(x)) / x", "1", "inf", 0.0L, 0.0L },
                { "x ^ (-1001/1000)", "0", "1", 0.0L, 0.0L }
            };
        const m::expr_result<double>       found  =
            m::parse("1 / x").integrate<double>("x", 0, 1);

        for (std::size_t i = 0; i < sizeof(none) / sizeof(none[0]); ++i)
        {
            const std::string text = d_tests_integral_text(none[i].term,
                                                           none[i]);

            D_TESTS_EXPECT(d_tests_call_nowhere(text.c_str()),
                           text.c_str());
        }

        D_TESTS_EXPECT( (std::isinf(m::parse("integral(exp(x), x, 0, inf)")
                                        .eval<double>().value())),
                        "one that is an infinity all over its far part, that");
        D_TESTS_EXPECT( (std::isnan(m::parse("integral(sqrt(1 - x ^ 2), x, 0, "
                                             "inf)")
                                        .eval<double>().value()))  &&
                        (std::isnan(m::parse("integral(exp(log(x + 1)), x, "
                                             "-inf, 1/2)")
                                        .eval<double>().value()))  &&
                        (std::isnan(m::parse("integral(sqrt(4 - x), x, 0, inf)")
                                        .eval<float>().value()))   &&
                        (std::isnan(m::parse("integral(sqrt(4 - x), x, 0, inf)")
                                        .eval<long double>().value())),
                        "one with no value past a place, none");
        D_TESTS_EXPECT( (found.is_err())                      &&
                        (found.error().status ==
                             m::expr_status::no_convergence)  &&
                        (found.error().message.find(
                             "expr_integrate<Type>: no integral within the "
                             "tolerance, of ") == 0),
                        "an entry's integral with no value, no convergence");
        D_TESTS_EXPECT( (d_tests_series_failure(
                             "1 + integral(1 / x, x, 0, 1)",
                             m::expr_status::no_convergence,
                             "integral over x: no integral within the "
                             "tolerance")),
                        "a text's, an error where it is asked for");

        return;
    }

    // d_tests_integral_reports
    //   what an integral tells of itself: its error's estimate, no more than
    // the tolerance; its points and pieces, some, and more of an integrand that
    // asks for them; its precision, as asked for; those of one refused; and
    // nothing of a rule that does not adapt.
    void
    d_tests_integral_reports()
    {
        const m::expr_quadrature_options by_default;
        const m::expr_quadrature_options simpson(m::expr_quadrature::simpson);
        m::expr_quadrature_options       own;
        m::expr_quadrature_report        smooth;
        m::expr_quadrature_report        corner;
        m::expr_quadrature_report        plain;
        m::expr_quadrature_report        none;
        m::expr_quadrature_report        four;
        const double                     unit =
            std::numeric_limits<double>::epsilon();
        // long double where there are no pairs of doubles
        const m::expr_working_precision  finest =
            ( (D_INTERNAL_MATH_EXPR_PAIRS)
                  ? m::expr_working_precision::pairs
                  : m::expr_working_precision::wide );

        own.precision = m::expr_working_precision::own;
        four.points   = 7;

        const double first  = d_tests_integral_by("exp(x)", 0, 1, by_default,
                                                  &smooth);
        const double second = d_tests_integral_by("abs(x - 1/3)", 0, 1,
                                                  by_default, &corner);
        const double third  = d_tests_integral_by("exp(x)", 0, 1, own, &plain);

        D_TESTS_EXPECT( (std::fabs(first - 1.7182818284590452) <= 2 * unit)   &&
                        (std::fabs(third - 1.7182818284590452) <= 16 * unit)  &&
                        (std::fabs(second - 5.0 / 18.0) <= unit)              &&
                        (smooth.error > 0.0L)                                 &&
                        (smooth.error <= 16.0L * 2.0L * unit)                 &&
                        (smooth.points >= 31 * 8)                             &&
                        (smooth.points <= 400)                                &&
                        (smooth.pieces == 8)                                  &&
                        (smooth.precision == finest)                          &&
                        (corner.points > smooth.points)                       &&
                        (corner.pieces > smooth.pieces)                       &&
                        (plain.precision == m::expr_working_precision::own),
                        "what an integral tells: its error, points, pieces and "
                        "precision");
        D_TESTS_EXPECT( (std::isnan(d_tests_integral_by("1 / x", 0, 1,
                                                        by_default,
                                                        &none)))            &&
                        (std::isinf(none.error))                            &&
                        (none.points > 0)                                   &&
                        (!std::isnan(d_tests_integral_by("exp(x)", 0, 1,
                                                         simpson, &four)))  &&
                        (four.error == 0.0L)                                &&
                        (four.points == 0),
                        "one refused tells of what it read; one by a rule that "
                        "does not adapt, nothing");

        return;
    }

    // d_tests_integral_tolerances
    //   a tolerance given is reached by fewer points; one below 0 takes the
    // last answer, whatever its error, and none of an integral that has no
    // estimate; relative to the answer, an integral that is 0 has none, and to
    // the integrand's magnitude is 0; half the type's digits for no epsilon;
    // too few points refuse it; more pieces find a peak between the points of
    // the first; and each working precision.
    void
    d_tests_integral_tolerances()
    {
        typedef m::expr_working_precision precision;

        const m::expr_quadrature_options by_default;
        m::expr_quadrature_options       loose;
        m::expr_quadrature_options       any;
        m::expr_quadrature_options       answer;
        m::expr_quadrature_options       half;
        m::expr_quadrature_options       few;
        m::expr_quadrature_options       many;
        m::expr_quadrature_options       wide;
        m::expr_quadrature_options       own;
        m::expr_quadrature_report        all;
        m::expr_quadrature_report        less;

        loose.tolerance    = 1.0e-3L;
        any.tolerance      = -1.0L;
        answer.relative_to = m::expr_series_scale::answer;
        half.epsilons      = 0;
        few.points         = 400;
        many.pieces        = 4096;
        wide.precision     = precision::wide;
        own.precision      = precision::own;

        const char* const corner  = "sqrt(abs(x - 1/3))";
        const char* const spike   = "exp(-(100000 * (x - 0.31234)) ^ 2)";
        const double      unit    = std::numeric_limits<double>::epsilon();
        const double      want    = 0.49118742912112841;
        const double      exact   = d_tests_integral_by(corner, 0, 1,
                                                        by_default, &all);
        const double      nearly  = d_tests_integral_by(corner, 0, 1, loose,
                                                        &less);
        const double      weight  = d_tests_integral_by(spike, 0, 1, many);
        // whose weight next to 0 lies past a double's range, and not past a
        // wider type's
        const double      heavy   = d_tests_integral_by("x ^ (-99/100)", 0, 1,
                                                        by_default);

        D_TESTS_EXPECT( (std::fabs(exact - want) <= 1.0e-13)  &&
                        (std::fabs(nearly - want) <= 1.0e-3)  &&
                        (less.points < all.points)            &&
                        (less.error <= 1.0e-3L)               &&
                        (std::fabs(d_tests_integral_by(corner, 0, 1, half) -
                                   want) <= 1.5e-8),
                        "a tolerance given, reached by fewer points; and half "
                        "the digits");
        D_TESTS_EXPECT( (std::fabs(d_tests_integral_by("x ^ (-99/100)", 0, 1,
                                                       any) -
                                   100.0) <= 1.0)                      &&
                        ( (std::isnan(heavy)) ||
                          ( (!D_INTERNAL_MATH_EXPR_PAIRS) &&
                            (std::fabs(heavy - 100.0) <= 1.0e-12) ) )  &&
                        (std::isnan(d_tests_integral_by("1 / x", 0, 1,
                                                        any))),
                        "the last answer, whatever its error, where there is "
                        "an estimate of it");
        D_TESTS_EXPECT( (std::fabs(d_tests_integral_by("sin(x)", -1, 1,
                                                       by_default)) <=
                             1.0e-18)                           &&
                        (std::isnan(d_tests_integral_by(corner, 0, 1,
                                                        few)))  &&
                        (std::isnan(d_tests_integral_by(
                             "sin(x)", -1, 1, answer)))         &&
                        (std::fabs(d_tests_integral_by("exp(x)", 0, 1,
                                                       answer) -
                                   1.7182818284590452) <= 2 * unit),
                        "relative to the magnitude, or to the answer; and too "
                        "few points");
        D_TESTS_EXPECT( (std::fabs(weight - 1.7724538509055160e-5) <=
                             1.0e-19)                                &&
                        (std::fabs(d_tests_integral_by("exp(x)", 0, 1, wide) -
                                   1.7182818284590452) <= 2 * unit)  &&
                        (std::fabs(d_tests_integral_by("exp(x)", 0, 1, own) -
                                   1.7182818284590452) <= 16 * unit),
                        "a narrow peak by more pieces; and each working "
                        "precision");

        return;
    }

    // d_tests_integral_ranges
    //   a range from the greater to the less, the negative; one of no length,
    // 0; from an infinity, to one, and both ways round; a bound that is a NaN,
    // a NaN; one next to the numbers' end; and bounds given in float.
    void
    d_tests_integral_ranges()
    {
        const m::expr_quadrature_options by_default;
        const double                     inf  =
            std::numeric_limits<double>::infinity();
        const double                     nan  =
            std::numeric_limits<double>::quiet_NaN();
        const double                     unit =
            std::numeric_limits<double>::epsilon();
        const m::expr_result<float>      small =
            m::parse("x ^ 2").integrate<float>("x", 0.0f, 0.1f);
        const long double                tenth =
            static_cast<long double>(0.1f);

        D_TESTS_EXPECT( (std::fabs(d_tests_integral_by("exp(x)", 1, 0,
                                                       by_default) +
                                   1.7182818284590452) <= 2 * unit)    &&
                        (d_tests_integral_by("exp(x)", 3, 3,
                                             by_default) == 0.0)       &&
                        (std::fabs(d_tests_integral_by("exp(-x ^ 2)", inf,
                                                       -inf, by_default) +
                                   1.7724538509055161) <= 2 * unit)    &&
                        (std::fabs(d_tests_integral_by("exp(x)", -inf, 1,
                                                       by_default) -
                                   2.7182818284590451) <= 4 * unit)    &&
                        (d_tests_integral_by("exp(-x)", inf, inf,
                                             by_default) == 0.0)       &&
                        (std::isnan(d_tests_integral_by("exp(x)", nan, 1,
                                                        by_default)))  &&
                        (std::fabs(d_tests_integral_by("1 / x ^ 2", 1.0e30,
                                                       inf, by_default) *
                                   1.0e30 - 1.0) <= 4 * unit),
                        "ranges reversed, of no length, from and to "
                        "infinities, a NaN's, and far out");
        D_TESTS_EXPECT( (small.is_ok()) &&
                        (std::fabs(static_cast<long double>(small.value()) -
                                   (tenth * tenth * tenth / 3.0L)) <=
                             std::numeric_limits<float>::epsilon() * 0.0004L),
                        "bounds in float, the numbers they are");

        return;
    }

    // d_tests_integral_near
    //   whether _text's value in double is within two last places of _want.
    bool
    d_tests_integral_near(
        const char* _text,
        double      _want
    )
    {
        const m::expr_result<double> found = m::parse(_text).eval<double>();

        return ( (found.is_ok()) &&
                 (std::fabs(found.value() - _want) <=
                      2.0 * std::numeric_limits<double>::epsilon() *
                          std::fabs(_want)) );
    }

    // d_tests_integral_scales
    //   an integrand whose weight lies at any power of ten from 10^-24 to 10^24
    // of the range's unit: alone, beside another at 1, and swinging, with no
    // hint of where.
    void
    d_tests_integral_scales()
    {
        const double                     inf  =
            std::numeric_limits<double>::infinity();
        const double                     unit =
            std::numeric_limits<double>::epsilon();
        const m::expr_quadrature_options by_default;

        for (int i = -24; i <= 24; i += 6)
        {
            const std::string at    = "10 ^ (" + std::to_string(i) + ")";
            const double      scale = std::pow(10.0, i);
            const std::string alone = "exp(-x / " + at + ")";
            const std::string two   = "exp(-x) + " + alone;
            const std::string wide  = "1 / (1 + (x / " + at + ") ^ 2)";

            D_TESTS_EXPECT( (std::fabs(d_tests_integral_by(alone.c_str(), 0,
                                                           inf, by_default) -
                                       scale) <= 4 * unit * scale)  &&
                            (std::fabs(d_tests_integral_by(two.c_str(), 0,
                                                           inf, by_default) -
                                       (1.0 + scale)) <=
                                 4 * unit * (1.0 + scale))          &&
                            (std::fabs(d_tests_integral_by(wide.c_str(), 0,
                                                           inf, by_default) -
                                       1.5707963267948966 * scale) <=
                                 8 * unit * scale),
                            alone.c_str());
        }

        D_TESTS_EXPECT( (std::fabs(d_tests_integral_by(
                             "1 + exp(-x * 10 ^ 9)", 0, 1, by_default) -
                                   1.000000001) <= 4 * unit)         &&
                        (std::fabs(d_tests_integral_by(
                             "sin(x * 10 ^ 12) / x", 0, inf, by_default) -
                                   1.5707963267948966) <= 4 * unit)  &&
                        (std::fabs(d_tests_integral_by(
                             "sin(x / 10 ^ 12) / x", 0, inf, by_default) -
                                   1.5707963267948966) <= 4 * unit),
                        "a spike at an end, and swings far faster or slower "
                        "than 1");

        return;
    }

    // d_tests_integral_texts
    //   a text's integral: as a value a long double, complex where its
    // integrand is; its bounds terms, in pairs of doubles; nested, in the other
    // calls and around them; its variable its own; compiled, and run at many
    // values; and its errors.
    void
    d_tests_integral_texts()
    {
        const long double                              unit     =
            std::numeric_limits<long double>::epsilon();
        const m::expr_result<m::value>                 third    =
            m::parse("integral(x ^ 2, x, 0, 1/3)").eval();
        const m::expr_result<m::complex<double> >      turned   =
            m::parse("integral(exp(im * t * x), x, 0, 1)")
                .eval<m::complex<double> >(m::at("t", 1.0));
        const m::expr_result<m::complex<long double> > sloped   =
            m::parse("integral(abs(x + im), x, 0, 1)")
                .eval<m::complex<long double> >();
        const m::expr                                  read     =
            m::parse("integral(exp(-a * x), x, 0, inf) + b * x");
        const m::expr_result<m::expr_program<double> > made     =
            read.compile<double>();
        long double                                    as_long  = 0.0L;
        bool                                           fine     = made.is_ok();

        D_TESTS_EXPECT( (third.is_ok())                              &&
                        (third.value().to(as_long))                  &&
                        (std::fabs(as_long - (1.0L / 81.0L)) <=
                             unit / 81.0L)                           &&
                        (d_tests_integral_near(
                             "integral(x ^ 2, x, 0, 1/3)",
                             1.0 / 81.0))                            &&
                        (turned.is_ok())                             &&
                        (std::fabs(turned.value().real() -
                                   0.84147098480789651) <= 4.0e-16)  &&
                        (std::fabs(turned.value().imag() -
                                   0.45969769413186028) <= 4.0e-16)  &&
                        (sloped.is_ok())                             &&
                        (std::fabs(sloped.value().real() -
                                   1.14779357469631903701713L) <=
                             4.0L * unit)                            &&
                        (sloped.value().imag() == 0.0L),
                        "a text's integral as a value, and of complex values");
        D_TESTS_EXPECT( (d_tests_integral_near(
                             "integral(integral(x * y, y, 0, x), x, 0, 1)",
                             0.125))        &&
                        (d_tests_integral_near(
                             "sum(integral(x ^ k, x, 0, 1), k, 0, 3)",
                             25.0 / 12.0))  &&
                        (d_tests_integral_near(
                             "integral(sum(x ^ k, k, 0, 3), x, 0, 1)",
                             25.0 / 12.0))  &&
                        (d_tests_integral_near(
                             "integral(limit(sin(t * x) / t, t, 0), x, 0, 1)",
                             0.5))          &&
                        (d_tests_integral_near(
                             "integral(piecewise(when(x < 1, x), "
                             "otherwise(0)), x, 0, 5)",
                             0.5))          &&
                        (d_tests_integral_near(
                             "integral(x > 1, x, 0, 3)", 2.0)),
                        "nested, and in and around the other calls");

        for (int i = 1; ( (fine) && (i < 9) ); ++i)
        {
            const m::expr_bindings at =
                m::at("a", 0.5 * i).at("b", 3).at("x", i);

            fine = ( (made.value().run(at).is_ok())       &&
                     (made.value().run(at).value() ==
                          read.eval<double>(at).value())  &&
                     (std::fabs(made.value().run(at).value() -
                                (2.0 / i + 3.0 * i)) <= 1.0e-14) );
        }

        D_TESTS_EXPECT( (fine) &&
                        (m::expr_variables(read.term()) ==
                             std::vector<std::string>{ "a", "b", "x" }),
                        "compiled, its variable its own: each run the fold's "
                        "answer");
        D_TESTS_EXPECT( (d_tests_call_error(
                             "integral(x, x, 0)",
                             m::expr_status::wrong_arity))       &&
                        (d_tests_call_error(
                             "integral(x, x, 0, 1, 2)",
                             m::expr_status::wrong_arity))       &&
                        (d_tests_call_error(
                             "integral(x, 3, 0, 1)",
                             m::expr_status::bad_binding))       &&
                        (d_tests_call_error(
                             "integral(frob(x), x, 0, 1)",
                             m::expr_status::unknown_name))      &&
                        (d_tests_call_error(
                             "integral(z * x, x, 0, 1)",
                             m::expr_status::unbound_variable))  &&
                        (d_tests_call_error(
                             "integral(x, x, 0, z)",
                             m::expr_status::unbound_variable))  &&
                        (d_tests_call_nowhere("integral(x, x, 0, im)")),
                        "its errors, and a bound that is no real number");

        return;
    }

    // d_tests_integral_rewrites
    //   an integral written and read back; substituted in, its own variable
    // renamed where the replacement has one of that name; simplified within;
    // known real where its body is; and differentiated by Leibniz's rule, as
    // its difference quotient says.
    void
    d_tests_integral_rewrites()
    {
        const m::expr moved  = m::parse("integral(cos(t * x), x, t, t ^ 2)");
        const m::expr slope  = moved.diff("t");
        const double  at     = slope.eval<double>(m::at("t", 1.5)).value();
        const double  across =
            moved.derivative_at<double>("t", 1.5).value();

        D_TESTS_EXPECT( (m::parse("integral(x ^ 2, x, 0, 1)").str() ==
                             "integral(x ^ 2, x, 0, 1)")                &&
                        (m::parse("integral(1 / (1 + x ^ 2), x, -inf, t)")
                             .str() ==
                             "integral(1 / (1 + x ^ 2), x, -inf, t)")   &&
                        (m::parse("integral(x * y, x, 0, y)")
                             .subs("y", m::parse("x + 1")).str() ==
                             "integral(x_1 * (x + 1), x_1, 0, x + 1)")  &&
                        (m::parse("integral(x * y, x, 0, x)")
                             .subs("x", m::parse("7")).str() ==
                             "integral(x * y, x, 0, 7)")                &&
                        (m::parse("integral(exp(-x ^ 2) + 0 * x, x, 0, "
                                  "1 + 1)").simplify().str() ==
                             "integral(exp(-x ^ 2), x, 0, 2)")          &&
                        (m::parse("sqrt(integral(cos(t * x), x, 0, 1) ^ 2); "
                                  "t: real").simplify().str() ==
                             "abs(integral(cos(t * x), x, 0, 1)); t: real"),
                        "written and read back, substituted in, simplified, "
                        "and known real");
        D_TESTS_EXPECT( (m::parse("integral(x - x, x, 0, n)").simplify()
                             .str() == "0")                           &&
                        (m::parse("y + integral(sin(x) / x, x, 2 * n, n + n)")
                             .simplify().str() == "y")                &&
                        (m::parse("integral(frob(x), x, 1, 1)").simplify()
                             .str() == "integral(frob(x), x, 1, 1)")  &&
                        (m::parse("integral([x, 1], x, 1, 1)").simplify()
                             .str() == "integral([x, 1], x, 1, 1)")   &&
                        (m::parse("taylor(integral(exp(-t ^ 2), t, 0, x), x, "
                                  "0, 5)").simplify().str() ==
                             "x - (1/3) * x ^ 3 + (1/10) * x ^ 5"),
                        "of nothing, or over no range, 0 where it is well "
                        "formed; and a Taylor polynomial of one");
        D_TESTS_EXPECT( (m::parse("integral(cos(t * x), x, 0, t)").diff("t")
                             .str() ==
                             "integral(-(x * sin(t * x)), x, 0, t) + "
                             "cos(t ^ 2)")                           &&
                        (m::parse("integral(1 / (1 + x ^ 2), x, -inf, t)")
                             .diff("t").str() == "1 / (1 + t ^ 2)")  &&
                        (m::parse("integral(t, t, 0, x)").diff("x").str() ==
                             "x")                                    &&
                        (m::parse("integral(t, t, 0, x)").diff("t").str() ==
                             "0")                                    &&
                        (std::fabs(at - across) <= 1.0e-9 * std::fabs(at)),
                        "differentiated, by its bounds and in its body");

        return;
    }

    // d_tests_integral_types
    //   the member's and the entry's types with a report, asserted.
    void
    d_tests_integral_types()
    {
        m::expr_quadrature_report        report;
        const m::expr                    h = m::parse("x");
        const m::expr_term               t = h.term();
        const m::expr_bindings           b;
        const m::expr_quadrature_options q;

        D_STATIC_ASSERT( (std::is_same<decltype(h.integrate<double>(
                                           "x", 0.0, 1.0, b, q, &report)),
                                       m::expr_result<double> >::value)  &&
                         (std::is_same<decltype(m::expr_integrate<float>(
                                           t, "x", 0.0f, 1.0f, b, q,
                                           &report)),
                                       m::expr_result<float> >::value)   &&
                         (std::is_same<decltype(m::expr_context().integrals),
                                       m::expr_quadrature_options>::value),
                         "an integral with its report, and a context's "
                         "options");
        static_cast<void>(report);
        static_cast<void>(h);
        static_cast<void>(t);
        static_cast<void>(b);
        static_cast<void>(q);

        D_TESTS_EXPECT( true,
                        "the types asserted");

        return;
    }

}  // namespace

#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER


#endif  // DJINTERP_TESTS_CPP_MATH_EXPR_T_EXPR_FACE_INTEGRAL_HPP
