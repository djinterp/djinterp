/*******************************************************************************
* djinterp [math]                                                     cfg_expr.h
*
*   Build-time configuration of the run-time expression language
* (modules/math/cpp/expr/): how many operands a compiled term keeps in the
* caller's frame before it asks the heap for them (expr/program.hpp, S395); and
* the defaults of a text's declarations, which an expr_syntax takes at run time
* (expr/expr_common_options.hpp, S691 to S694): the places a text may declare
* its variables' domains, the word before them in one place, and what a name
* declared twice does; and the defaults of the numeric calculus's options
* (expr/numeric_options.hpp, chunks 99 and 108): a definite integral's rule, its
* subintervals and Romberg's levels, the first pieces and the most points of a
* rule that adapts, its working precision, tolerance and its scale, and the
* derivative at a point's difference; and the defaults of the sums', series' and
* limits' options (expr/summation_options.hpp, chunk 100): a finite sum's
* summation, an infinite series' method, most terms, working precision,
* tolerance and its scale, and a limit's method, side, working precision and
* tolerance; a Taylor polynomial's coefficients; what a term itself is computed
* in, and how far off it may be (expr/expr_common_options.hpp, S825); how a
* derivative is written (expr/derivative_options.hpp, S824), and how an
* antiderivative is, what it takes for granted and how long it is sought
* (expr/antiderivative_options.hpp, chunks 109 and 114); which sines
* simplification writes out, and whether a sign may be computed (S801, S805);
* and what a text's own calls of sum, product and taylor may ask for, and give
* where they have no value (expr/binder.hpp, S728); whether each unit that
* includes the language compiles it, or one source of its own does (S768);
* whether the source of its calls for C defines them (S778); and how much memory
* those keep back (S794).
*   The stack's, the subintervals', the levels', the pieces', the points', the
* terms', the epsilons', the units', the steps' and the memory's knobs are of
* the value model, numbers validated as such; the tolerances are floating-point
* literals, which numeric_options.hpp and summation_options.hpp validate; the
* places', the exact series' and integral's, the limits' generic, the proof's,
* the computed signs', the compiled form's and the entry's are each 0 or 1; the
* word is a string literal; the redeclaration's, the rule's, the difference's,
* the summation's, the methods', the precisions', the scales', the side's, the
* coefficients', the compiling's, the derivative's form, the antiderivative's
* logarithm and generic, the angles' and the failure's are enumerated, each
* naming one of its values, and are refused otherwise. Each is #ifndef-guarded,
* so a definition made before the language is first included - with -D, in
* cfg_custom.h, or in the including file - wins over the default here.
*
*   targets:  modules/math/cpp/expr/program.hpp -> D_CFG_MATH_EXPR_PROGRAM_STACK
*             modules/math/cpp/expr/expr_common_options.hpp ->
*             D_CFG_MATH_EXPR_DECLARE_*, D_CFG_MATH_EXPR_REDECLARE
*             modules/math/cpp/expr/numeric_options.hpp ->
*             D_CFG_MATH_EXPR_QUADRATURE*, D_CFG_MATH_EXPR_DIFFERENCE
*             modules/math/cpp/expr/summation_options.hpp ->
*             D_CFG_MATH_EXPR_SUMMATION, D_CFG_MATH_EXPR_SERIES*,
*             D_CFG_MATH_EXPR_LIMIT*, D_CFG_MATH_EXPR_TAYLOR_COEFFICIENTS,
*             D_CFG_MATH_EXPR_BODIES
*             modules/math/cpp/expr/expr_common_options.hpp ->
*             D_CFG_MATH_EXPR_PRECISION, D_CFG_MATH_EXPR_PRECISION_UNITS,
*             D_CFG_MATH_EXPR_SUM_TERMS, D_CFG_MATH_EXPR_FAILURE
*             modules/math/cpp/expr/derivative_options.hpp ->
*             D_CFG_MATH_EXPR_DERIVATIVE_FORM
*             modules/math/cpp/expr/antiderivative_options.hpp ->
*             D_CFG_MATH_EXPR_ANTIDERIVATIVE_*
*             modules/math/cpp/expr/simplify.hpp ->
*             D_CFG_MATH_EXPR_SUM_FOLD_TERMS, D_CFG_MATH_EXPR_ANGLES
*             modules/math/cpp/expr/domain.hpp ->
*             D_CFG_MATH_EXPR_COMPUTED_SIGNS
*             modules/math/cpp/expr/summation.hpp ->
*             D_CFG_MATH_EXPR_TAYLOR_ORDER
*             each of modules/math/cpp/expr/'s headers that defines what a
*             program calls -> D_CFG_MATH_EXPR_COMPILED
*             src/djinterp/modules/math/cpp/expr/expr_entry.cpp ->
*             D_CFG_MATH_EXPR_ENTRY, D_CFG_MATH_EXPR_MEMORY_RESERVE
*             modules/math/c/expr/expr_options.h, for C -> each that is an
*             option's default
*   requires: cfg_common.h (user overrides, the testing preset,
*             D_CFG_IS_INT_LITERAL, D_CFG_IS_BOOL)
*
* HOW TO USE
* ----------
*   Not included by a caller: dconfig.h includes it, and so do expr/program.hpp,
* expr/expr_common_options.hpp, expr/numeric_options.hpp,
* expr/summation_options.hpp, expr/derivative_options.hpp,
* expr/antiderivative_options.hpp and math/c/expr/expr_options.h. Set a knob
* before the first of them, with -D, in cfg_custom.h or in the including file:
* -DD_CFG_MATH_EXPR_DECLARE_BEFORE=1 lets every text declare before its term
* too; -DD_CFG_MATH_EXPR_REDECLARE=D_CFG_MATH_EXPR_REDECLARE_KEEP_LAST keeps a
* name's last declaration, as declare does. -DD_CFG_MATH_EXPR_COMPILED=1, for
* every unit, builds a program that uses the language in seconds: compile
* src/djinterp/modules/math/cpp/expr/expr.cpp once, with the same compiler and
* knobs, and link it. CMake's library djinterp_cpp_math is that, its knobs those
* DJINTERP_MATH_DEFINITIONS names (build/cmake/djinterp/math.cmake).
*
* OPTIONS
* -------
*   Every knob but the stack's, the two of what is written out, the angles', the
* computed signs', the compiled form's, the entry's and the memory's is the
* default of an option taken at run time, its values the option's, each
* described in its options header: the declarations' places, word and
* redeclaration an expr_syntax's (expr/expr_common_options.hpp); the integral's
* rule, subintervals, levels, pieces, points, precision, tolerance, scale and
* exactness, and the difference (expr/numeric_options.hpp); the summation, the
* series' method, terms, precision, tolerance, scale and exactness, the limit's
* method, side, precision, tolerance, steps and generic, the Taylor polynomial's
* coefficients, and what a compiled term compiles with it
* (expr/summation_options.hpp); the derivative's form
* (expr/derivative_options.hpp); the antiderivative's logarithm, generic, proof
* and steps (expr/antiderivative_options.hpp); and a term's precision and its
* units, and a call's failure, an expr_context's (expr/expr_common_options.hpp).
*
* CONFIGURATION
* -------------
*   The knobs, all by name, as the owner ruled (2026.12.22); each is
* described where it is defined below, its default here:
*     D_CFG_MATH_EXPR_PROGRAM_STACK            32 operands in the frame
*     D_CFG_MATH_EXPR_PRECISION                a term in its own type
*     D_CFG_MATH_EXPR_PRECISION_UNITS          8, where pairs are needed
*     D_CFG_MATH_EXPR_DECLARE_AFTER            1, after the term
*     D_CFG_MATH_EXPR_DECLARE_WHERE            0, after a word
*     D_CFG_MATH_EXPR_DECLARE_BEFORE           0, before the term
*     D_CFG_MATH_EXPR_DECLARE_INLINE           0, at a variable's place
*     D_CFG_MATH_EXPR_DECLARE_WORD             "where"
*     D_CFG_MATH_EXPR_REDECLARE                refused
*     D_CFG_MATH_EXPR_QUADRATURE               automatic
*     D_CFG_MATH_EXPR_QUADRATURE_SUBINTERVALS  128
*     D_CFG_MATH_EXPR_QUADRATURE_LEVELS        20
*     D_CFG_MATH_EXPR_QUADRATURE_PIECES        8
*     D_CFG_MATH_EXPR_QUADRATURE_POINTS        2^17
*     D_CFG_MATH_EXPR_QUADRATURE_PRECISION     pairs of doubles
*     D_CFG_MATH_EXPR_QUADRATURE_TOLERANCE     0.0L, by the type's epsilon
*     D_CFG_MATH_EXPR_QUADRATURE_EPSILONS      16 of them
*     D_CFG_MATH_EXPR_QUADRATURE_SCALE         the integrand's magnitude
*     D_CFG_MATH_EXPR_QUADRATURE_EXACT         1, by an antiderivative
*     D_CFG_MATH_EXPR_QUADRATURE_EXACT_STEPS   20000, 0 for no limit
*     D_CFG_MATH_EXPR_DIFFERENCE               Ridders'
*     D_CFG_MATH_EXPR_SUMMATION                compensated
*     D_CFG_MATH_EXPR_SERIES                   automatic
*     D_CFG_MATH_EXPR_SERIES_TERMS             2^20
*     D_CFG_MATH_EXPR_SERIES_PRECISION         pairs of doubles
*     D_CFG_MATH_EXPR_SERIES_TOLERANCE         0.0L, by the type's epsilon
*     D_CFG_MATH_EXPR_SERIES_EPSILONS          16 of them
*     D_CFG_MATH_EXPR_SERIES_SCALE             the answer
*     D_CFG_MATH_EXPR_SERIES_EXACT             1, a rational sum exact
*     D_CFG_MATH_EXPR_LIMIT                    by rules, then numerically
*     D_CFG_MATH_EXPR_LIMIT_SIDE               both
*     D_CFG_MATH_EXPR_LIMIT_PRECISION          pairs of doubles
*     D_CFG_MATH_EXPR_LIMIT_TOLERANCE          0.0L, by the type's epsilon
*     D_CFG_MATH_EXPR_LIMIT_EPSILONS           16 of them
*     D_CFG_MATH_EXPR_LIMIT_STEPS              100000, 0 for no limit
*     D_CFG_MATH_EXPR_LIMIT_GENERIC            0, no variable taken not 0
*     D_CFG_MATH_EXPR_BODIES                   compiled with the term
*     D_CFG_MATH_EXPR_DERIVATIVE_FORM          one more power beneath
*     D_CFG_MATH_EXPR_ANTIDERIVATIVE_LOGARITHM  by the variables' domains
*     D_CFG_MATH_EXPR_ANTIDERIVATIVE_GENERIC   what may be 0 taken not to be
*     D_CFG_MATH_EXPR_ANTIDERIVATIVE_PROVED    1, checked before it is given
*     D_CFG_MATH_EXPR_ANTIDERIVATIVE_STEPS     1000000, 0 for no limit
*     D_CFG_MATH_EXPR_ANGLES                   the common angles' sines
*     D_CFG_MATH_EXPR_COMPUTED_SIGNS           1, a sign may be computed
*     D_CFG_MATH_EXPR_SUM_TERMS                2^24, 0 for no limit
*     D_CFG_MATH_EXPR_SUM_FOLD_TERMS           1024, 0 for no limit
*     D_CFG_MATH_EXPR_TAYLOR_ORDER             64, 0 for no limit
*     D_CFG_MATH_EXPR_TAYLOR_COEFFICIENTS      symbolic
*     D_CFG_MATH_EXPR_FAILURE                  a value, a NaN or an error's
*     D_CFG_MATH_EXPR_COMPILED                 0, each unit compiles it
*     D_CFG_MATH_EXPR_ENTRY                    as D_CFG_MATH_EXPR_COMPILED
*     D_CFG_MATH_EXPR_MEMORY_RESERVE           0, no memory kept back
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/modules/math/config/cpp/expr/cfg_expr.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.13
*                                                            revised: 2026.12.26
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  VALUES
    ------
    1.  A name declared twice
         1.  D_CFG_MATH_EXPR_REDECLARE_REFUSE
         2.  D_CFG_MATH_EXPR_REDECLARE_KEEP_LAST
         3.  D_CFG_MATH_EXPR_REDECLARE_KEEP_FIRST
         4.  D_CFG_MATH_EXPR_REDECLARE_REFUSE_DIFFERENT
    2.  A definite integral's rule
         1.  D_CFG_MATH_EXPR_QUADRATURE_TRAPEZOID
         2.  D_CFG_MATH_EXPR_QUADRATURE_SIMPSON
         3.  D_CFG_MATH_EXPR_QUADRATURE_GAUSS_LEGENDRE5
         4.  D_CFG_MATH_EXPR_QUADRATURE_ROMBERG
         5.  D_CFG_MATH_EXPR_QUADRATURE_GAUSS_KRONROD
         6.  D_CFG_MATH_EXPR_QUADRATURE_DOUBLE_EXPONENTIAL
         7.  D_CFG_MATH_EXPR_QUADRATURE_OSCILLATING
         8.  D_CFG_MATH_EXPR_QUADRATURE_AUTOMATIC
    3.  A derivative at a point's difference
         1.  D_CFG_MATH_EXPR_DIFFERENCE_CENTRAL
         2.  D_CFG_MATH_EXPR_DIFFERENCE_FORWARD
         3.  D_CFG_MATH_EXPR_DIFFERENCE_BACKWARD
         4.  D_CFG_MATH_EXPR_DIFFERENCE_RIDDERS
    4.  A finite sum's summation
         1.  D_CFG_MATH_EXPR_SUMMATION_PLAIN
         2.  D_CFG_MATH_EXPR_SUMMATION_COMPENSATED
         3.  D_CFG_MATH_EXPR_SUMMATION_PAIRS
    5.  An infinite series' method
         1.  D_CFG_MATH_EXPR_SERIES_DIRECT
         2.  D_CFG_MATH_EXPR_SERIES_LEVIN
         3.  D_CFG_MATH_EXPR_SERIES_EPSILON
         4.  D_CFG_MATH_EXPR_SERIES_ALTERNATING
         5.  D_CFG_MATH_EXPR_SERIES_CONDENSED
         6.  D_CFG_MATH_EXPR_SERIES_AUTOMATIC
    6.  A limit's side
         1.  D_CFG_MATH_EXPR_LIMIT_BOTH
         2.  D_CFG_MATH_EXPR_LIMIT_LEFT
         3.  D_CFG_MATH_EXPR_LIMIT_RIGHT
    7.  A series', a limit's and an integral's working precision
         1.  D_CFG_MATH_EXPR_PRECISION_OWN
         2.  D_CFG_MATH_EXPR_PRECISION_WIDE
         3.  D_CFG_MATH_EXPR_PRECISION_PAIRS
         4.  D_CFG_MATH_EXPR_PRECISION_NEEDED
    8.  What a series' and an integral's tolerance is relative to
         1.  D_CFG_MATH_EXPR_SCALE_ANSWER
         2.  D_CFG_MATH_EXPR_SCALE_TERMS
    9.  What a call with no value gives
         1.  D_CFG_MATH_EXPR_FAILURE_VALUE
         2.  D_CFG_MATH_EXPR_FAILURE_ERROR
    10. A limit's method
         1.  D_CFG_MATH_EXPR_LIMIT_NUMERIC
         2.  D_CFG_MATH_EXPR_LIMIT_SYMBOLIC
         3.  D_CFG_MATH_EXPR_LIMIT_AUTOMATIC
    11. A Taylor polynomial's coefficients
         1.  D_CFG_MATH_EXPR_TAYLOR_SYMBOLIC
         2.  D_CFG_MATH_EXPR_TAYLOR_NUMBERS
    12. When a body is compiled in its working precision
         1.  D_CFG_MATH_EXPR_BODIES_WITH_TERM
         2.  D_CFG_MATH_EXPR_BODIES_AT_FIRST_RUN
         3.  D_CFG_MATH_EXPR_BODIES_AT_EACH_RUN
    13. How a logarithm an antiderivative makes is written
         1.  D_CFG_MATH_EXPR_LOGARITHM_DECLARED
         2.  D_CFG_MATH_EXPR_LOGARITHM_PLAIN
         3.  D_CFG_MATH_EXPR_LOGARITHM_MAGNITUDE
    14. What an antiderivative does with what may be 0
         1.  D_CFG_MATH_EXPR_GENERIC_REFUSED
         2.  D_CFG_MATH_EXPR_GENERIC_ASSUMED
         3.  D_CFG_MATH_EXPR_GENERIC_CASES
    15. How a quotient's derivative is written
         1.  D_CFG_MATH_EXPR_DERIVATIVE_POWERS
         2.  D_CFG_MATH_EXPR_DERIVATIVE_SQUARE
         3.  D_CFG_MATH_EXPR_DERIVATIVE_FRACTION
    16. Which angles' sines simplification writes out
         1.  D_CFG_MATH_EXPR_ANGLES_RATIONAL
         2.  D_CFG_MATH_EXPR_ANGLES_COMMON
         3.  D_CFG_MATH_EXPR_ANGLES_ALL
2.  KNOBS
    -----
    1.  A compiled term
         1.  D_CFG_MATH_EXPR_PROGRAM_STACK
    2.  A text's declarations
         1.  D_CFG_MATH_EXPR_DECLARE_AFTER
         2.  D_CFG_MATH_EXPR_DECLARE_WHERE
         3.  D_CFG_MATH_EXPR_DECLARE_BEFORE
         4.  D_CFG_MATH_EXPR_DECLARE_INLINE
         5.  D_CFG_MATH_EXPR_DECLARE_WORD
         6.  D_CFG_MATH_EXPR_REDECLARE
    3.  The numeric calculus
         1.  D_CFG_MATH_EXPR_QUADRATURE
         2.  D_CFG_MATH_EXPR_QUADRATURE_SUBINTERVALS
         3.  D_CFG_MATH_EXPR_QUADRATURE_LEVELS
         4.  D_CFG_MATH_EXPR_QUADRATURE_PIECES
         5.  D_CFG_MATH_EXPR_QUADRATURE_POINTS
         6.  D_CFG_MATH_EXPR_QUADRATURE_PRECISION
         7.  D_CFG_MATH_EXPR_QUADRATURE_TOLERANCE
         8.  D_CFG_MATH_EXPR_QUADRATURE_EPSILONS
         9.  D_CFG_MATH_EXPR_QUADRATURE_SCALE
         10. D_CFG_MATH_EXPR_QUADRATURE_EXACT
         11. D_CFG_MATH_EXPR_QUADRATURE_EXACT_STEPS
         12. D_CFG_MATH_EXPR_DIFFERENCE
    4.  Sums, series and limits
         1.  D_CFG_MATH_EXPR_SUMMATION
         2.  D_CFG_MATH_EXPR_SERIES
         3.  D_CFG_MATH_EXPR_SERIES_TERMS
         4.  D_CFG_MATH_EXPR_SERIES_PRECISION
         5.  D_CFG_MATH_EXPR_SERIES_TOLERANCE
         6.  D_CFG_MATH_EXPR_SERIES_EPSILONS
         7.  D_CFG_MATH_EXPR_SERIES_SCALE
         8.  D_CFG_MATH_EXPR_SERIES_EXACT
         9.  D_CFG_MATH_EXPR_LIMIT
         10. D_CFG_MATH_EXPR_LIMIT_SIDE
         11. D_CFG_MATH_EXPR_LIMIT_PRECISION
         12. D_CFG_MATH_EXPR_LIMIT_TOLERANCE
         13. D_CFG_MATH_EXPR_LIMIT_EPSILONS
         14. D_CFG_MATH_EXPR_LIMIT_STEPS
         15. D_CFG_MATH_EXPR_LIMIT_GENERIC
         16. D_CFG_MATH_EXPR_BODIES
    5.  A derivative
         1.  D_CFG_MATH_EXPR_DERIVATIVE_FORM
    6.  An antiderivative
         1.  D_CFG_MATH_EXPR_ANTIDERIVATIVE_LOGARITHM
         2.  D_CFG_MATH_EXPR_ANTIDERIVATIVE_GENERIC
         3.  D_CFG_MATH_EXPR_ANTIDERIVATIVE_PROVED
         4.  D_CFG_MATH_EXPR_ANTIDERIVATIVE_STEPS
    7.  Simplification
         1.  D_CFG_MATH_EXPR_ANGLES
         2.  D_CFG_MATH_EXPR_COMPUTED_SIGNS
    8.  The calls in a text
         1.  D_CFG_MATH_EXPR_SUM_TERMS
         2.  D_CFG_MATH_EXPR_SUM_FOLD_TERMS
         3.  D_CFG_MATH_EXPR_TAYLOR_ORDER
         4.  D_CFG_MATH_EXPR_TAYLOR_COEFFICIENTS
         5.  D_CFG_MATH_EXPR_FAILURE
    9.  The language itself
         1.  D_CFG_MATH_EXPR_COMPILED
         2.  D_CFG_MATH_EXPR_ENTRY
         3.  D_CFG_MATH_EXPR_MEMORY_RESERVE
3.  DERIVED
    -------
    1.  Where the language is defined
         1.  D_INTERNAL_MATH_EXPR_DEFINED
         2.  D_MATH_EXPR_FN
*/

#ifndef DJINTERP_CONFIG_CPP_MATH_EXPR_CFG_EXPR_H
#define DJINTERP_CONFIG_CPP_MATH_EXPR_CFG_EXPR_H 1

// djinterp
#include "../../../../../config/cfg_common.h" // D_CFG_* helpers, user overrides


//==============================================================================
// 1.  VALUES
//==============================================================================

// None is 0, which a misspelled or empty value reads as.

// 1.1    A name declared twice
//------------------------------------------------------------------------------
// What a text that declares one name twice does, across every place it
// declares in, in the text's order (S693). declare's at keeps the last,
// whatever this says: it is code, not a text.

// 1.1.1
// D_CFG_MATH_EXPR_REDECLARE_REFUSE
//   constant: the text refused at the second, "'x' is declared twice".
#define D_CFG_MATH_EXPR_REDECLARE_REFUSE            1

// 1.1.2
// D_CFG_MATH_EXPR_REDECLARE_KEEP_LAST
//   constant: the last declaration kept, as declare keeps it.
#define D_CFG_MATH_EXPR_REDECLARE_KEEP_LAST         2

// 1.1.3
// D_CFG_MATH_EXPR_REDECLARE_KEEP_FIRST
//   constant: the first declaration kept, each later one read and dropped.
#define D_CFG_MATH_EXPR_REDECLARE_KEEP_FIRST        3

// 1.1.4
// D_CFG_MATH_EXPR_REDECLARE_REFUSE_DIFFERENT
//   constant: a name declared twice alike kept; declared to two domains, or
// to two shapes, refused at the second.
#define D_CFG_MATH_EXPR_REDECLARE_REFUSE_DIFFERENT  4

// 1.2    A definite integral's rule
//------------------------------------------------------------------------------
// The first four are the rules of calculus/integration.hpp, computed in the
// integral's type (chunk 99); the others put their points where the integrand
// needs them, in the working precision, and take an infinite range too
// (expr/quadrature_method.hpp, chunk 108).

// 1.2.1
// D_CFG_MATH_EXPR_QUADRATURE_TRAPEZOID
//   constant: the composite trapezoidal rule, over the subintervals.
#define D_CFG_MATH_EXPR_QUADRATURE_TRAPEZOID        1

// 1.2.2
// D_CFG_MATH_EXPR_QUADRATURE_SIMPSON
//   constant: the composite Simpson's rule, over the subintervals, made
// even.
#define D_CFG_MATH_EXPR_QUADRATURE_SIMPSON          2

// 1.2.3
// D_CFG_MATH_EXPR_QUADRATURE_GAUSS_LEGENDRE5
//   constant: Gauss and Legendre's rule at five points, exact to degree 9.
#define D_CFG_MATH_EXPR_QUADRATURE_GAUSS_LEGENDRE5  3

// 1.2.4
// D_CFG_MATH_EXPR_QUADRATURE_ROMBERG
//   constant: Romberg's extrapolation, level by level, until two agree
// within the tolerance, or the levels are spent.
#define D_CFG_MATH_EXPR_QUADRATURE_ROMBERG          4

// 1.2.5
// D_CFG_MATH_EXPR_QUADRATURE_GAUSS_KRONROD
//   constant: Gauss and Kronrod's rule of 15 and 31 points on pieces of the
// range, the one of the greatest error halved until their sum is small enough.
#define D_CFG_MATH_EXPR_QUADRATURE_GAUSS_KRONROD    5

// 1.2.6
// D_CFG_MATH_EXPR_QUADRATURE_DOUBLE_EXPONENTIAL
//   constant: the double exponential rule of each half of the range, whose
// points crowd to its ends.
#define D_CFG_MATH_EXPR_QUADRATURE_DOUBLE_EXPONENTIAL 6

// 1.2.7
// D_CFG_MATH_EXPR_QUADRATURE_OSCILLATING
//   constant: Gauss and Kronrod's, and an infinite range's far part as the
// series of the integrals between the integrand's changes of sign.
#define D_CFG_MATH_EXPR_QUADRATURE_OSCILLATING      7

// 1.2.8
// D_CFG_MATH_EXPR_QUADRATURE_AUTOMATIC
//   constant: Gauss and Kronrod's, and the double exponential rule at an end,
// the series, or a place within found and made an end, where the integrand asks
// for them.
#define D_CFG_MATH_EXPR_QUADRATURE_AUTOMATIC        8

// 1.3    A derivative at a point's difference
//------------------------------------------------------------------------------

// 1.3.1
// D_CFG_MATH_EXPR_DIFFERENCE_CENTRAL
//   constant: the central difference, its step the type's epsilon's cube
// root, scaled to the point.
#define D_CFG_MATH_EXPR_DIFFERENCE_CENTRAL          1

// 1.3.2
// D_CFG_MATH_EXPR_DIFFERENCE_FORWARD
//   constant: the forward difference, its step the type's epsilon's square
// root, scaled to the point.
#define D_CFG_MATH_EXPR_DIFFERENCE_FORWARD          2

// 1.3.3
// D_CFG_MATH_EXPR_DIFFERENCE_BACKWARD
//   constant: the backward difference, its step as the forward one's.
#define D_CFG_MATH_EXPR_DIFFERENCE_BACKWARD         3

// 1.3.4
// D_CFG_MATH_EXPR_DIFFERENCE_RIDDERS
//   constant: Ridders' extrapolation of central differences, its steps
// shrinking from an eighth of the point's scale, the best of its table.
#define D_CFG_MATH_EXPR_DIFFERENCE_RIDDERS          4

// 1.4    A finite sum's summation
//------------------------------------------------------------------------------
// How a finite sum adds its terms, in the sum's type (expr/summation.hpp,
// chunk 100).

// 1.4.1
// D_CFG_MATH_EXPR_SUMMATION_PLAIN
//   constant: each term added to the sum in turn.
#define D_CFG_MATH_EXPR_SUMMATION_PLAIN             1

// 1.4.2
// D_CFG_MATH_EXPR_SUMMATION_COMPENSATED
//   constant: a compensated sum: each addition's rounding error kept, the
// sum and its error two numbers of the type, normalized at each term; of long
// double, and rounded once, for a float or a double on an x87.
#define D_CFG_MATH_EXPR_SUMMATION_COMPENSATED       2

// 1.4.3
// D_CFG_MATH_EXPR_SUMMATION_PAIRS
//   constant: each term, and their sum or their product, in pairs of doubles
// (expr/pair.hpp), rounded once: right where large terms cancel too, at
// several times the work; compensated where a term has no value in pairs.
#define D_CFG_MATH_EXPR_SUMMATION_PAIRS             3

// 1.5    An infinite series' method
//------------------------------------------------------------------------------
// How an infinite series is summed (expr/series_method.hpp, chunks 100 and
// 103). Each first adds the terms, and ends where that is enough.

// 1.5.1
// D_CFG_MATH_EXPR_SERIES_DIRECT
//   constant: the terms added until the tail their ratio bounds is below
// the answer's last place, or to the most terms.
#define D_CFG_MATH_EXPR_SERIES_DIRECT               1

// 1.5.2
// D_CFG_MATH_EXPR_SERIES_LEVIN
//   constant: Levin's u-transformation of the partial sums, of single terms
// and of blocks.
#define D_CFG_MATH_EXPR_SERIES_LEVIN                2

// 1.5.3
// D_CFG_MATH_EXPR_SERIES_EPSILON
//   constant: Wynn's epsilon algorithm of the partial sums, for terms that
// swing or shrink as a power of a number does.
#define D_CFG_MATH_EXPR_SERIES_EPSILON              3

// 1.5.4
// D_CFG_MATH_EXPR_SERIES_ALTERNATING
//   constant: Cohen, Villegas and Zagier's rule, for terms whose signs
// alternate.
#define D_CFG_MATH_EXPR_SERIES_ALTERNATING          4

// 1.5.5
// D_CFG_MATH_EXPR_SERIES_CONDENSED
//   constant: van Wijngaarden's condensation, for terms of one sign, however
// slowly they shrink.
#define D_CFG_MATH_EXPR_SERIES_CONDENSED            5

// 1.5.6
// D_CFG_MATH_EXPR_SERIES_AUTOMATIC
//   constant: each of the five the terms' signs allow, until one is good to
// the answer's last place, and otherwise the best.
#define D_CFG_MATH_EXPR_SERIES_AUTOMATIC            6

// 1.6    A limit's side
//------------------------------------------------------------------------------

// 1.6.1
// D_CFG_MATH_EXPR_LIMIT_BOTH
//   constant: from both sides, which must agree.
#define D_CFG_MATH_EXPR_LIMIT_BOTH                  1

// 1.6.2
// D_CFG_MATH_EXPR_LIMIT_LEFT
//   constant: from below the point.
#define D_CFG_MATH_EXPR_LIMIT_LEFT                  2

// 1.6.3
// D_CFG_MATH_EXPR_LIMIT_RIGHT
//   constant: from above the point.
#define D_CFG_MATH_EXPR_LIMIT_RIGHT                 3

// 1.7    A working precision
//------------------------------------------------------------------------------
// What an infinite series, a limit found numerically, or an integral by a rule
// that adapts, in float, double or long double computes its body and its
// methods in, and a limit found by the rules its value (chunks 103, 104 and
// 108); and what a term itself is computed in, in a type (chunk 114). A body,
// or a term, that has no value there, or loses it past its range, is computed
// in the next one down; and a call that loses it past every range has none.

// 1.7.1
// D_CFG_MATH_EXPR_PRECISION_OWN
//   constant: the answer's own type.
#define D_CFG_MATH_EXPR_PRECISION_OWN               1

// 1.7.2
// D_CFG_MATH_EXPR_PRECISION_WIDE
//   constant: long double.
#define D_CFG_MATH_EXPR_PRECISION_WIDE              2

// 1.7.3
// D_CFG_MATH_EXPR_PRECISION_PAIRS
//   constant: pairs of doubles, 106 bits and double's range, where double is
// evaluated in double (expr/pair.hpp).
#define D_CFG_MATH_EXPR_PRECISION_PAIRS             3

// 1.7.4
// D_CFG_MATH_EXPR_PRECISION_NEEDED
//   constant: of a term alone, D_CFG_MATH_EXPR_PRECISION's: the type it is
// asked for in, with a bound on its rounding errors beside it; and pairs of
// doubles where that is more than D_CFG_MATH_EXPR_PRECISION_UNITS units in the
// answer's last place, as where its parts cancel.
#define D_CFG_MATH_EXPR_PRECISION_NEEDED            4

// 1.8    What a series' and an integral's tolerance is relative to
//------------------------------------------------------------------------------

// 1.8.1
// D_CFG_MATH_EXPR_SCALE_ANSWER
//   constant: the answer, so that a series whose sum is 0 is refused, and an
// integral that is 0.
#define D_CFG_MATH_EXPR_SCALE_ANSWER                1

// 1.8.2
// D_CFG_MATH_EXPR_SCALE_TERMS
//   constant: the sum of the terms' magnitudes, of those read, or the
// integral of the integrand's magnitude, so that a sum or an integral of 0 is
// given, with an error of so many of its terms' places.
#define D_CFG_MATH_EXPR_SCALE_TERMS                 2

// 1.9    What a call with no value gives
//------------------------------------------------------------------------------
// What a text's sum, product, series, limit or integral gives a fold where it
// has no value: a bound that is no whole number, more terms than a sum may
// have, or a series, a limit or an integral that does not converge (chunks
// 103 and 108).

// 1.9.1
// D_CFG_MATH_EXPR_FAILURE_VALUE
//   constant: a value, a NaN in a type and a domain error as a value, as
// log(-1) is one, which the rest of the term takes on.
#define D_CFG_MATH_EXPR_FAILURE_VALUE               1

// 1.9.2
// D_CFG_MATH_EXPR_FAILURE_ERROR
//   constant: the fold's own error, which says which call failed and why.
#define D_CFG_MATH_EXPR_FAILURE_ERROR               2

// 1.10   A limit's method
//------------------------------------------------------------------------------
// How a limit is found (chunk 104): numerically, from values at steps that
// halve (expr/summation_method.hpp), or by rules, exactly
// (expr/limit_exact.hpp).

// 1.10.1
// D_CFG_MATH_EXPR_LIMIT_NUMERIC
//   constant: numerically alone.
#define D_CFG_MATH_EXPR_LIMIT_NUMERIC               1

// 1.10.2
// D_CFG_MATH_EXPR_LIMIT_SYMBOLIC
//   constant: by the rules alone; a limit they do not know has no value.
#define D_CFG_MATH_EXPR_LIMIT_SYMBOLIC              2

// 1.10.3
// D_CFG_MATH_EXPR_LIMIT_AUTOMATIC
//   constant: by the rules, and numerically where they do not know.
#define D_CFG_MATH_EXPR_LIMIT_AUTOMATIC             3

// 1.11   A Taylor polynomial's coefficients
//------------------------------------------------------------------------------

// 1.11.1
// D_CFG_MATH_EXPR_TAYLOR_SYMBOLIC
//   constant: terms, exact where the term's derivatives are.
#define D_CFG_MATH_EXPR_TAYLOR_SYMBOLIC             1

// 1.11.2
// D_CFG_MATH_EXPR_TAYLOR_NUMBERS
//   constant: numbers, long doubles computed without a derivative
// (expr/taylor_method.hpp), where the term reads no variable but the
// polynomial's own; terms where it does.
#define D_CFG_MATH_EXPR_TAYLOR_NUMBERS              2

// 1.12   When a body is compiled in its working precision
//------------------------------------------------------------------------------
// A compiled term compiles the body of a series, a limit, an integral or a sum
// in its own type; and in its working precision, and a limit by the rules, at
// one of these times (chunk 104).

// 1.12.1
// D_CFG_MATH_EXPR_BODIES_WITH_TERM
//   constant: with the term, so that a run compiles nothing.
#define D_CFG_MATH_EXPR_BODIES_WITH_TERM            1

// 1.12.2
// D_CFG_MATH_EXPR_BODIES_AT_FIRST_RUN
//   constant: at the first run that asks for it, and kept for the others.
#define D_CFG_MATH_EXPR_BODIES_AT_FIRST_RUN         2

// 1.12.3
// D_CFG_MATH_EXPR_BODIES_AT_EACH_RUN
//   constant: at each run that asks for it, and not kept.
#define D_CFG_MATH_EXPR_BODIES_AT_EACH_RUN          3

// 1.13   How a logarithm an antiderivative makes is written
//------------------------------------------------------------------------------
// expr_logarithm's values (expr/antiderivative_options.hpp).

// 1.13.1
// D_CFG_MATH_EXPR_LOGARITHM_DECLARED
//   constant: by the variables' domains: log(abs(u)) of a u known real but not
// known above 0, log(u) otherwise.
#define D_CFG_MATH_EXPR_LOGARITHM_DECLARED          1

// 1.13.2
// D_CFG_MATH_EXPR_LOGARITHM_PLAIN
//   constant: log(u).
#define D_CFG_MATH_EXPR_LOGARITHM_PLAIN             2

// 1.13.3
// D_CFG_MATH_EXPR_LOGARITHM_MAGNITUDE
//   constant: log(abs(u)).
#define D_CFG_MATH_EXPR_LOGARITHM_MAGNITUDE         3

// 1.14   What an antiderivative does with what may be 0
//------------------------------------------------------------------------------
// expr_generic's values (expr/antiderivative_options.hpp, S797): of a part
// that does not read the variable, would divide, and is not known not to be 0,
// as n + 1 of x ^ n.

// 1.14.1
// D_CFG_MATH_EXPR_GENERIC_REFUSED
//   constant: refused: nothing is taken for granted.
#define D_CFG_MATH_EXPR_GENERIC_REFUSED             1

// 1.14.2
// D_CFG_MATH_EXPR_GENERIC_ASSUMED
//   constant: taken not to be 0: x ^ (n + 1) / (n + 1), as tables of integrals
// have it; the call that asks is told what was.
#define D_CFG_MATH_EXPR_GENERIC_ASSUMED             2

// 1.14.3
// D_CFG_MATH_EXPR_GENERIC_CASES
//   constant: a case for where it is 0: piecewise(when(n == -1, log(x)),
// otherwise(x ^ (n + 1) / (n + 1))).
#define D_CFG_MATH_EXPR_GENERIC_CASES               3

// 1.15   How a quotient's derivative is written
//------------------------------------------------------------------------------
// expr_derivative_form's values (expr/derivative_options.hpp, S806).

// 1.15.1
// D_CFG_MATH_EXPR_DERIVATIVE_POWERS
//   constant: what is beneath goes up by one power, and the parts stay apart
// where that is shorter: a high derivative grows by a part or two.
#define D_CFG_MATH_EXPR_DERIVATIVE_POWERS           1

// 1.15.2
// D_CFG_MATH_EXPR_DERIVATIVE_SQUARE
//   constant: (b * a' - a * b') / b ^ 2, as a textbook has it: each derivative
// several times as long as the one before.
#define D_CFG_MATH_EXPR_DERIVATIVE_SQUARE           2

// 1.15.3
// D_CFG_MATH_EXPR_DERIVATIVE_FRACTION
//   constant: one fraction over the least power, what is above it multiplied
// out: the shortest at a high derivative, with the fewest parts to cancel; and
// fewer digits where the function is 0 / 0 close by.
#define D_CFG_MATH_EXPR_DERIVATIVE_FRACTION         3

// 1.16   Which angles' sines simplification writes out
//------------------------------------------------------------------------------
// Of the sine, the cosine and the tangent of a rational part of pi
// (expr/simplify.hpp, S801).

// 1.16.1
// D_CFG_MATH_EXPR_ANGLES_RATIONAL
//   constant: those that are rational numbers alone, as sin(pi / 6) = 1/2.
#define D_CFG_MATH_EXPR_ANGLES_RATIONAL             1

// 1.16.2
// D_CFG_MATH_EXPR_ANGLES_COMMON
//   constant: those of a quarter, a third and a sixth of pi too, one square
// root each: sin(pi / 4) = sqrt(2) / 2.
#define D_CFG_MATH_EXPR_ANGLES_COMMON               2

// 1.16.3
// D_CFG_MATH_EXPR_ANGLES_ALL
//   constant: every one that square roots alone write, of a part of pi whose
// denominator is a power of 2 times 1, 3, 5 or 15, to 240: sin(pi / 5) =
// sqrt(10 - 2 * sqrt(5)) / 4.
#define D_CFG_MATH_EXPR_ANGLES_ALL                  3


//==============================================================================
// 2.  KNOBS
//==============================================================================

// 2.1    A compiled term
//------------------------------------------------------------------------------
// A compiled term runs on a stack of operands whose greatest depth is known
// when it is compiled. A depth within the knob runs in an array of the
// caller's frame, with no allocation; a deeper one in a vector, one
// allocation a run.

// 2.1.1
// D_CFG_MATH_EXPR_PROGRAM_STACK
//   knob: the operands a run keeps in the caller's frame, from 1; each is one
// number of the program's type, or in a complex type a complex number and a
// flag. At the default that is 512 bytes of long doubles on x86-64, and
// 1,536 of complex long doubles (384 and 896 on 32-bit x86). A term of n
// nested operations of two operands is n + 1 deep at most; 32 holds every
// term a person writes.
#ifndef D_CFG_MATH_EXPR_PROGRAM_STACK
    #define D_CFG_MATH_EXPR_PROGRAM_STACK 32
#endif  // D_CFG_MATH_EXPR_PROGRAM_STACK

// validated: a number from 1
#if ( (D_CFG_MATH_EXPR_PROGRAM_STACK) < 1 )
    #error "D_CFG_MATH_EXPR_PROGRAM_STACK must be a number from 1"
#endif

// 2.1.2
// D_CFG_MATH_EXPR_PRECISION
//   knob: what a term is computed in, in a type, one of 1.7's values, all four:
// in its own type by default, each operation the type's, so that a compiled
// term's bits are those of the same arithmetic in C++. Of complex numbers pairs
// are the math::complex of long double.
#ifndef D_CFG_MATH_EXPR_PRECISION
    #define D_CFG_MATH_EXPR_PRECISION D_CFG_MATH_EXPR_PRECISION_OWN
#endif  // D_CFG_MATH_EXPR_PRECISION

// a value it does not name
#if ( (!D_CFG_IS_INT_LITERAL(D_CFG_MATH_EXPR_PRECISION))  ||                  \
      (D_CFG_MATH_EXPR_PRECISION < 1)                     ||                  \
      (D_CFG_MATH_EXPR_PRECISION > 4) )
    #error "cfg_expr.h: D_CFG_MATH_EXPR_PRECISION must name a value"
#endif

// 2.1.3
// D_CFG_MATH_EXPR_PRECISION_UNITS
//   knob: the most that the bound on a term's rounding errors may be, in units
// in the answer's last place, for D_CFG_MATH_EXPR_PRECISION_NEEDED to give the
// answer computed in its own type; 8 by default. 0 has every term that is
// rounded at all computed again.
#ifndef D_CFG_MATH_EXPR_PRECISION_UNITS
    #define D_CFG_MATH_EXPR_PRECISION_UNITS 8
#endif  // D_CFG_MATH_EXPR_PRECISION_UNITS

// validated: a number from 0
#if ( (D_CFG_MATH_EXPR_PRECISION_UNITS) < 0 )
    #error "cfg_expr.h: D_CFG_MATH_EXPR_PRECISION_UNITS must be from 0"
#endif

// 2.2    A text's declarations
//------------------------------------------------------------------------------
// The defaults of an expr_syntax made by default: the places a text may
// declare its variables' domains in, each 0 or 1, several at once; the word
// before the declarations at the place after a word; and what a name
// declared twice does (S691 to S694). A caller's expr_syntax sets each at
// run time, whatever these say.

// 2.2.1
// D_CFG_MATH_EXPR_DECLARE_AFTER
//   knob: 1, the default, a text may declare after its term, each
// declaration after a semicolon in no bracket: sqrt(x ^ 2); x: real.
#ifndef D_CFG_MATH_EXPR_DECLARE_AFTER
    #define D_CFG_MATH_EXPR_DECLARE_AFTER 1
#endif  // D_CFG_MATH_EXPR_DECLARE_AFTER

#if (!D_CFG_IS_BOOL(D_CFG_MATH_EXPR_DECLARE_AFTER))
    #error "cfg_expr.h: D_CFG_MATH_EXPR_DECLARE_AFTER must be 0 or 1"
#endif

// 2.2.2
// D_CFG_MATH_EXPR_DECLARE_WHERE
//   knob: 1, a text may declare after its term and a word in no bracket,
// D_CFG_MATH_EXPR_DECLARE_WORD: sqrt(x ^ 2) where x: real; the word then
// names no variable. 0 by default.
#ifndef D_CFG_MATH_EXPR_DECLARE_WHERE
    #define D_CFG_MATH_EXPR_DECLARE_WHERE 0
#endif  // D_CFG_MATH_EXPR_DECLARE_WHERE

#if (!D_CFG_IS_BOOL(D_CFG_MATH_EXPR_DECLARE_WHERE))
    #error "cfg_expr.h: D_CFG_MATH_EXPR_DECLARE_WHERE must be 0 or 1"
#endif

// 2.2.3
// D_CFG_MATH_EXPR_DECLARE_BEFORE
//   knob: 1, a text may declare before its term, each declaration before a
// semicolon in no bracket: x: real; sqrt(x ^ 2). 0 by default.
#ifndef D_CFG_MATH_EXPR_DECLARE_BEFORE
    #define D_CFG_MATH_EXPR_DECLARE_BEFORE 0
#endif  // D_CFG_MATH_EXPR_DECLARE_BEFORE

#if (!D_CFG_IS_BOOL(D_CFG_MATH_EXPR_DECLARE_BEFORE))
    #error "cfg_expr.h: D_CFG_MATH_EXPR_DECLARE_BEFORE must be 0 or 1"
#endif

// 2.2.4
// D_CFG_MATH_EXPR_DECLARE_INLINE
//   knob: 1, a text may declare a variable at its place, the declaration a
// bracket's whole item: sqrt((x: real) ^ 2), sin(x: real). 0 by default.
#ifndef D_CFG_MATH_EXPR_DECLARE_INLINE
    #define D_CFG_MATH_EXPR_DECLARE_INLINE 0
#endif  // D_CFG_MATH_EXPR_DECLARE_INLINE

#if (!D_CFG_IS_BOOL(D_CFG_MATH_EXPR_DECLARE_INLINE))
    #error "cfg_expr.h: D_CFG_MATH_EXPR_DECLARE_INLINE must be 0 or 1"
#endif

// 2.2.5
// D_CFG_MATH_EXPR_DECLARE_WORD
//   knob: the word before the declarations where a text declares after a
// word, a string literal of one name: "where" by default; "assuming", as
// Maple writes it, or any other. A word that is no name never matches.
#ifndef D_CFG_MATH_EXPR_DECLARE_WORD
    #define D_CFG_MATH_EXPR_DECLARE_WORD "where"
#endif  // D_CFG_MATH_EXPR_DECLARE_WORD

// 2.2.6
// D_CFG_MATH_EXPR_REDECLARE
//   knob: what a name declared twice in a text does, one of section 1.1's
// values; D_CFG_MATH_EXPR_REDECLARE_REFUSE by default.
#ifndef D_CFG_MATH_EXPR_REDECLARE
    #define D_CFG_MATH_EXPR_REDECLARE D_CFG_MATH_EXPR_REDECLARE_REFUSE
#endif  // D_CFG_MATH_EXPR_REDECLARE

// validated: one of section 1.1's values, 1 to 4, named
#if ( (!D_CFG_IS_INT_LITERAL(D_CFG_MATH_EXPR_REDECLARE))  ||                  \
      (D_CFG_MATH_EXPR_REDECLARE < 1)                     ||                  \
      (D_CFG_MATH_EXPR_REDECLARE > 4) )
    #error "cfg_expr.h: D_CFG_MATH_EXPR_REDECLARE must name one of its values"
#endif

// 2.3    The numeric calculus
//------------------------------------------------------------------------------
// The defaults of the options a definite integral and a derivative at a
// point are given (expr/numeric_options.hpp, chunks 99 and 108). A caller's
// options set each at run time, whatever these say; a difference's step is a
// run-time option alone, chosen for the type by default.

// 2.3.1
// D_CFG_MATH_EXPR_QUADRATURE
//   knob: a definite integral's rule, one of section 1.2's values;
// D_CFG_MATH_EXPR_QUADRATURE_AUTOMATIC by default, _ROMBERG until chunk 108.
#ifndef D_CFG_MATH_EXPR_QUADRATURE
    #define D_CFG_MATH_EXPR_QUADRATURE D_CFG_MATH_EXPR_QUADRATURE_AUTOMATIC
#endif  // D_CFG_MATH_EXPR_QUADRATURE

// validated: one of section 1.2's values, 1 to 8, named
#if ( (!D_CFG_IS_INT_LITERAL(D_CFG_MATH_EXPR_QUADRATURE))  ||                 \
      (D_CFG_MATH_EXPR_QUADRATURE < 1)                     ||                 \
      (D_CFG_MATH_EXPR_QUADRATURE > 8) )
    #error "cfg_expr.h: D_CFG_MATH_EXPR_QUADRATURE must name one of its values"
#endif

// 2.3.2
// D_CFG_MATH_EXPR_QUADRATURE_SUBINTERVALS
//   knob: the subintervals of the trapezoidal and Simpson's rules, from 1,
// 128 by default, as calculus/integration.hpp's.
#ifndef D_CFG_MATH_EXPR_QUADRATURE_SUBINTERVALS
    #define D_CFG_MATH_EXPR_QUADRATURE_SUBINTERVALS 128
#endif  // D_CFG_MATH_EXPR_QUADRATURE_SUBINTERVALS

// validated: a number from 1
#if ( (D_CFG_MATH_EXPR_QUADRATURE_SUBINTERVALS) < 1 )
    #error "cfg_expr.h: D_CFG_MATH_EXPR_QUADRATURE_SUBINTERVALS must be from 1"
#endif

// 2.3.3
// D_CFG_MATH_EXPR_QUADRATURE_LEVELS
//   knob: the most levels Romberg's extrapolation takes, from 2 to 30, 20
// by default: its last level evaluates the integrand at 2^(levels - 1) + 1
// points in all.
#ifndef D_CFG_MATH_EXPR_QUADRATURE_LEVELS
    #define D_CFG_MATH_EXPR_QUADRATURE_LEVELS 20
#endif  // D_CFG_MATH_EXPR_QUADRATURE_LEVELS

// validated: a number from 2 to 30
#if ( ( (D_CFG_MATH_EXPR_QUADRATURE_LEVELS) < 2 ) ||                          \
      ( (D_CFG_MATH_EXPR_QUADRATURE_LEVELS) > 30 ) )
    #error "cfg_expr.h: D_CFG_MATH_EXPR_QUADRATURE_LEVELS must be 2 to 30"
#endif

// 2.3.4
// D_CFG_MATH_EXPR_QUADRATURE_PIECES
//   knob: the pieces of 31 points a rule that adapts begins with, from 1 to
// 65536, 8 by default. A peak narrower than the points of a piece lie apart, a
// twentieth of it in its middle, may be passed over: more pieces find it.
#ifndef D_CFG_MATH_EXPR_QUADRATURE_PIECES
    #define D_CFG_MATH_EXPR_QUADRATURE_PIECES 8
#endif  // D_CFG_MATH_EXPR_QUADRATURE_PIECES

// validated: a number from 1 to 65536
#if ( ( (D_CFG_MATH_EXPR_QUADRATURE_PIECES) < 1 ) ||                          \
      ( (D_CFG_MATH_EXPR_QUADRATURE_PIECES) > 65536 ) )
    #error "cfg_expr.h: D_CFG_MATH_EXPR_QUADRATURE_PIECES must be 1 to 65536"
#endif

// 2.3.5
// D_CFG_MATH_EXPR_QUADRATURE_POINTS
//   knob: the points a rule that adapts may read the integrand at before it
// gives an integral up, from 1, 131072 (2^17) by default; a smooth one takes
// some 300.
#ifndef D_CFG_MATH_EXPR_QUADRATURE_POINTS
    #define D_CFG_MATH_EXPR_QUADRATURE_POINTS 131072
#endif  // D_CFG_MATH_EXPR_QUADRATURE_POINTS

// validated: a number from 1
#if ( (D_CFG_MATH_EXPR_QUADRATURE_POINTS) < 1 )
    #error "cfg_expr.h: D_CFG_MATH_EXPR_QUADRATURE_POINTS must be from 1"
#endif

// 2.3.6
// D_CFG_MATH_EXPR_QUADRATURE_PRECISION
//   knob: the working precision of a rule that adapts, one of section 1.7's
// values; D_CFG_MATH_EXPR_PRECISION_PAIRS by default.
#ifndef D_CFG_MATH_EXPR_QUADRATURE_PRECISION
    #define D_CFG_MATH_EXPR_QUADRATURE_PRECISION                              \
        D_CFG_MATH_EXPR_PRECISION_PAIRS
#endif  // D_CFG_MATH_EXPR_QUADRATURE_PRECISION

// validated: one of section 1.7's values, 1 to 3, named
#if ( (!D_CFG_IS_INT_LITERAL(D_CFG_MATH_EXPR_QUADRATURE_PRECISION))  ||       \
      (D_CFG_MATH_EXPR_QUADRATURE_PRECISION < 1)                     ||       \
      (D_CFG_MATH_EXPR_QUADRATURE_PRECISION > 3) )
    #error "cfg_expr.h: D_CFG_MATH_EXPR_QUADRATURE_PRECISION must name a value"
#endif

// 2.3.7
// D_CFG_MATH_EXPR_QUADRATURE_TOLERANCE
//   knob: the most an integral may be off by, relatively, by its error's
// estimate, a floating-point literal from 0 to below 1; past it the integral
// has no value. At 0.0L, the default, it is
// D_CFG_MATH_EXPR_QUADRATURE_EPSILONS' for the answer's type, and Romberg's
// 2^(-3 digits / 4) of it.
#ifndef D_CFG_MATH_EXPR_QUADRATURE_TOLERANCE
    #define D_CFG_MATH_EXPR_QUADRATURE_TOLERANCE 0.0L
#endif  // D_CFG_MATH_EXPR_QUADRATURE_TOLERANCE

// 2.3.8
// D_CFG_MATH_EXPR_QUADRATURE_EPSILONS
//   knob: that tolerance as a number of the answer's type's epsilon, from 1,
// 16 by default; or 0, 2^(-digits / 2) of the type, half its digits.
#ifndef D_CFG_MATH_EXPR_QUADRATURE_EPSILONS
    #define D_CFG_MATH_EXPR_QUADRATURE_EPSILONS 16
#endif  // D_CFG_MATH_EXPR_QUADRATURE_EPSILONS

// validated: a number from 0
#if ( (D_CFG_MATH_EXPR_QUADRATURE_EPSILONS) < 0 )
    #error "cfg_expr.h: D_CFG_MATH_EXPR_QUADRATURE_EPSILONS must be from 0"
#endif

// 2.3.9
// D_CFG_MATH_EXPR_QUADRATURE_SCALE
//   knob: what an integral's tolerance is relative to, one of section 1.8's
// values; D_CFG_MATH_EXPR_SCALE_TERMS, the integral of the integrand's
// magnitude, by default, as many an integral is 0.
#ifndef D_CFG_MATH_EXPR_QUADRATURE_SCALE
    #define D_CFG_MATH_EXPR_QUADRATURE_SCALE D_CFG_MATH_EXPR_SCALE_TERMS
#endif  // D_CFG_MATH_EXPR_QUADRATURE_SCALE

// validated: one of section 1.8's values, 1 or 2, named
#if ( (!D_CFG_IS_INT_LITERAL(D_CFG_MATH_EXPR_QUADRATURE_SCALE))  ||           \
      (D_CFG_MATH_EXPR_QUADRATURE_SCALE < 1)                     ||           \
      (D_CFG_MATH_EXPR_QUADRATURE_SCALE > 2) )
    #error "cfg_expr.h: D_CFG_MATH_EXPR_QUADRATURE_SCALE must name a value"
#endif

// 2.3.10
// D_CFG_MATH_EXPR_QUADRATURE_EXACT
//   knob: 1, the default, an integral is found by an antiderivative
// (expr/antiderivative.hpp) where that is a rational number, as a value, and
// where it is no longer than the call, simplified: integral(x ^ 2, x, 0, 1) is
// 1/3 exactly, and integral(1 / x, x, 1, 2) simplifies to log(2). 0, a value is
// computed, whatever its options say, and simplification leaves the call; and a
// program that keeps the language in its headers, and asks for no
// antiderivative, compiles in a seventh less time at -O2, though in no less
// without optimization.
#ifndef D_CFG_MATH_EXPR_QUADRATURE_EXACT
    #define D_CFG_MATH_EXPR_QUADRATURE_EXACT 1
#endif  // D_CFG_MATH_EXPR_QUADRATURE_EXACT

#if (!D_CFG_IS_BOOL(D_CFG_MATH_EXPR_QUADRATURE_EXACT))
    #error "cfg_expr.h: D_CFG_MATH_EXPR_QUADRATURE_EXACT must be 0 or 1"
#endif

// 2.3.11
// D_CFG_MATH_EXPR_QUADRATURE_EXACT_STEPS
//   knob: the most products an antiderivative sought so makes before it is
// given up, 20000 by default, some 10 ms of them; 0 for no limit.
#ifndef D_CFG_MATH_EXPR_QUADRATURE_EXACT_STEPS
    #define D_CFG_MATH_EXPR_QUADRATURE_EXACT_STEPS 20000
#endif  // D_CFG_MATH_EXPR_QUADRATURE_EXACT_STEPS

// validated: a number from 0
#if ( (D_CFG_MATH_EXPR_QUADRATURE_EXACT_STEPS) < 0 )
    #error "cfg_expr.h: D_CFG_MATH_EXPR_QUADRATURE_EXACT_STEPS must be from 0"
#endif

// 2.3.12
// D_CFG_MATH_EXPR_DIFFERENCE
//   knob: a derivative at a point's difference, one of section 1.3's
// values; D_CFG_MATH_EXPR_DIFFERENCE_RIDDERS by default.
#ifndef D_CFG_MATH_EXPR_DIFFERENCE
    #define D_CFG_MATH_EXPR_DIFFERENCE D_CFG_MATH_EXPR_DIFFERENCE_RIDDERS
#endif  // D_CFG_MATH_EXPR_DIFFERENCE

// validated: one of section 1.3's values, 1 to 4, named
#if ( (!D_CFG_IS_INT_LITERAL(D_CFG_MATH_EXPR_DIFFERENCE))  ||                 \
      (D_CFG_MATH_EXPR_DIFFERENCE < 1)                     ||                 \
      (D_CFG_MATH_EXPR_DIFFERENCE > 4) )
    #error "cfg_expr.h: D_CFG_MATH_EXPR_DIFFERENCE must name one of its values"
#endif

// 2.4    Sums, series and limits
//------------------------------------------------------------------------------
// The defaults of the options a finite sum, an infinite series and a limit
// are given (expr/summation_options.hpp, chunk 100). A caller's options set
// each at run time, whatever these say; a limit's first step is a run-time
// option alone, chosen for the point by default.

// 2.4.1
// D_CFG_MATH_EXPR_SUMMATION
//   knob: a finite sum's summation, one of section 1.4's values;
// D_CFG_MATH_EXPR_SUMMATION_COMPENSATED by default.
#ifndef D_CFG_MATH_EXPR_SUMMATION
    #define D_CFG_MATH_EXPR_SUMMATION D_CFG_MATH_EXPR_SUMMATION_COMPENSATED
#endif  // D_CFG_MATH_EXPR_SUMMATION

// validated: one of section 1.4's values, 1 to 3, named
#if ( (!D_CFG_IS_INT_LITERAL(D_CFG_MATH_EXPR_SUMMATION))  ||                  \
      (D_CFG_MATH_EXPR_SUMMATION < 1)                     ||                  \
      (D_CFG_MATH_EXPR_SUMMATION > 3) )
    #error "cfg_expr.h: D_CFG_MATH_EXPR_SUMMATION must name one of its values"
#endif

// 2.4.2
// D_CFG_MATH_EXPR_SERIES
//   knob: an infinite series' method, one of section 1.5's values;
// D_CFG_MATH_EXPR_SERIES_AUTOMATIC by default.
#ifndef D_CFG_MATH_EXPR_SERIES
    #define D_CFG_MATH_EXPR_SERIES D_CFG_MATH_EXPR_SERIES_AUTOMATIC
#endif  // D_CFG_MATH_EXPR_SERIES

// validated: one of section 1.5's values, 1 to 6, named
#if ( (!D_CFG_IS_INT_LITERAL(D_CFG_MATH_EXPR_SERIES))  ||                     \
      (D_CFG_MATH_EXPR_SERIES < 1)                     ||                     \
      (D_CFG_MATH_EXPR_SERIES > 6) )
    #error "cfg_expr.h: D_CFG_MATH_EXPR_SERIES must name one of its values"
#endif

// 2.4.3
// D_CFG_MATH_EXPR_SERIES_TERMS
//   knob: the most terms an infinite series adds, from 1, 1048576 (2^20)
// by default; a method reads 512 of them at most, and 4,000 far out.
#ifndef D_CFG_MATH_EXPR_SERIES_TERMS
    #define D_CFG_MATH_EXPR_SERIES_TERMS 1048576
#endif  // D_CFG_MATH_EXPR_SERIES_TERMS

// validated: a number from 1
#if ( (D_CFG_MATH_EXPR_SERIES_TERMS) < 1 )
    #error "cfg_expr.h: D_CFG_MATH_EXPR_SERIES_TERMS must be from 1"
#endif

// 2.4.4
// D_CFG_MATH_EXPR_SERIES_PRECISION
//   knob: an infinite series' working precision, one of section 1.7's
// values; D_CFG_MATH_EXPR_PRECISION_PAIRS by default.
#ifndef D_CFG_MATH_EXPR_SERIES_PRECISION
    #define D_CFG_MATH_EXPR_SERIES_PRECISION D_CFG_MATH_EXPR_PRECISION_PAIRS
#endif  // D_CFG_MATH_EXPR_SERIES_PRECISION

// validated: one of section 1.7's values, 1 to 3, named
#if ( (!D_CFG_IS_INT_LITERAL(D_CFG_MATH_EXPR_SERIES_PRECISION))  ||           \
      (D_CFG_MATH_EXPR_SERIES_PRECISION < 1)                     ||           \
      (D_CFG_MATH_EXPR_SERIES_PRECISION > 3) )
    #error "cfg_expr.h: D_CFG_MATH_EXPR_SERIES_PRECISION must name a value"
#endif

// 2.4.5
// D_CFG_MATH_EXPR_SERIES_TOLERANCE
//   knob: the most an infinite series' answer may be off by, relatively, by
// its error's estimate, a floating-point literal from 0 to below 1; past it
// the series has no value. At 0.0L, the default, it is
// D_CFG_MATH_EXPR_SERIES_EPSILONS' for the answer's type.
#ifndef D_CFG_MATH_EXPR_SERIES_TOLERANCE
    #define D_CFG_MATH_EXPR_SERIES_TOLERANCE 0.0L
#endif  // D_CFG_MATH_EXPR_SERIES_TOLERANCE

// 2.4.6
// D_CFG_MATH_EXPR_SERIES_EPSILONS
//   knob: that tolerance as a number of the answer's type's epsilon, from 1,
// 16 by default; or 0, 2^(-digits / 2) of the type, half its digits, as until
// chunk 104: fewer series refused, and answers of fewer digits given.
#ifndef D_CFG_MATH_EXPR_SERIES_EPSILONS
    #define D_CFG_MATH_EXPR_SERIES_EPSILONS 16
#endif  // D_CFG_MATH_EXPR_SERIES_EPSILONS

// validated: a number from 0
#if ( (D_CFG_MATH_EXPR_SERIES_EPSILONS) < 0 )
    #error "cfg_expr.h: D_CFG_MATH_EXPR_SERIES_EPSILONS must be from 0"
#endif

// 2.4.7
// D_CFG_MATH_EXPR_SERIES_SCALE
//   knob: what an infinite series' tolerance is relative to, one of section
// 1.8's values; D_CFG_MATH_EXPR_SCALE_ANSWER by default.
#ifndef D_CFG_MATH_EXPR_SERIES_SCALE
    #define D_CFG_MATH_EXPR_SERIES_SCALE D_CFG_MATH_EXPR_SCALE_ANSWER
#endif  // D_CFG_MATH_EXPR_SERIES_SCALE

// validated: one of section 1.8's values, 1 or 2, named
#if ( (!D_CFG_IS_INT_LITERAL(D_CFG_MATH_EXPR_SERIES_SCALE))  ||               \
      (D_CFG_MATH_EXPR_SERIES_SCALE < 1)                     ||               \
      (D_CFG_MATH_EXPR_SERIES_SCALE > 2) )
    #error "cfg_expr.h: D_CFG_MATH_EXPR_SERIES_SCALE must name a value"
#endif

// 2.4.8
// D_CFG_MATH_EXPR_SERIES_EXACT
//   knob: 1, the default, an infinite series whose sum is a rational number
// the language knows, as 1 / 2^k's from 0 is 2, is that number as a value; 0,
// it is a long double, as any other's is.
#ifndef D_CFG_MATH_EXPR_SERIES_EXACT
    #define D_CFG_MATH_EXPR_SERIES_EXACT 1
#endif  // D_CFG_MATH_EXPR_SERIES_EXACT

#if (!D_CFG_IS_BOOL(D_CFG_MATH_EXPR_SERIES_EXACT))
    #error "cfg_expr.h: D_CFG_MATH_EXPR_SERIES_EXACT must be 0 or 1"
#endif

// 2.4.9
// D_CFG_MATH_EXPR_LIMIT
//   knob: a limit's method, one of section 1.10's values;
// D_CFG_MATH_EXPR_LIMIT_AUTOMATIC by default. Where it is
// D_CFG_MATH_EXPR_LIMIT_NUMERIC, simplification leaves a limit as it is.
#ifndef D_CFG_MATH_EXPR_LIMIT
    #define D_CFG_MATH_EXPR_LIMIT D_CFG_MATH_EXPR_LIMIT_AUTOMATIC
#endif  // D_CFG_MATH_EXPR_LIMIT

// validated: one of section 1.10's values, 1 to 3, named
#if ( (!D_CFG_IS_INT_LITERAL(D_CFG_MATH_EXPR_LIMIT))  ||                      \
      (D_CFG_MATH_EXPR_LIMIT < 1)                     ||                      \
      (D_CFG_MATH_EXPR_LIMIT > 3) )
    #error "cfg_expr.h: D_CFG_MATH_EXPR_LIMIT must name one of its values"
#endif

// 2.4.10
// D_CFG_MATH_EXPR_LIMIT_SIDE
//   knob: a limit's side, one of section 1.6's values;
// D_CFG_MATH_EXPR_LIMIT_BOTH by default.
#ifndef D_CFG_MATH_EXPR_LIMIT_SIDE
    #define D_CFG_MATH_EXPR_LIMIT_SIDE D_CFG_MATH_EXPR_LIMIT_BOTH
#endif  // D_CFG_MATH_EXPR_LIMIT_SIDE

// validated: one of section 1.6's values, 1 to 3, named
#if ( (!D_CFG_IS_INT_LITERAL(D_CFG_MATH_EXPR_LIMIT_SIDE))  ||                 \
      (D_CFG_MATH_EXPR_LIMIT_SIDE < 1)                     ||                 \
      (D_CFG_MATH_EXPR_LIMIT_SIDE > 3) )
    #error "cfg_expr.h: D_CFG_MATH_EXPR_LIMIT_SIDE must name one of its values"
#endif

// 2.4.11
// D_CFG_MATH_EXPR_LIMIT_PRECISION
//   knob: the working precision of a limit found numerically, and of the value
// of one the rules give, one of section 1.7's values;
// D_CFG_MATH_EXPR_PRECISION_PAIRS by default.
#ifndef D_CFG_MATH_EXPR_LIMIT_PRECISION
    #define D_CFG_MATH_EXPR_LIMIT_PRECISION D_CFG_MATH_EXPR_PRECISION_PAIRS
#endif  // D_CFG_MATH_EXPR_LIMIT_PRECISION

// validated: one of section 1.7's values, 1 to 3, named
#if ( (!D_CFG_IS_INT_LITERAL(D_CFG_MATH_EXPR_LIMIT_PRECISION))  ||            \
      (D_CFG_MATH_EXPR_LIMIT_PRECISION < 1)                     ||            \
      (D_CFG_MATH_EXPR_LIMIT_PRECISION > 3) )
    #error "cfg_expr.h: D_CFG_MATH_EXPR_LIMIT_PRECISION must name a value"
#endif

// 2.4.12
// D_CFG_MATH_EXPR_LIMIT_TOLERANCE
//   knob: the most a limit found numerically may be off by, relatively, by its
// error's estimate, and its two sides may differ by, a floating-point literal
// from 0 to below 1; past it the limit has no value. At 0.0L, the default, it
// is D_CFG_MATH_EXPR_LIMIT_EPSILONS' for the answer's type.
#ifndef D_CFG_MATH_EXPR_LIMIT_TOLERANCE
    #define D_CFG_MATH_EXPR_LIMIT_TOLERANCE 0.0L
#endif  // D_CFG_MATH_EXPR_LIMIT_TOLERANCE

// 2.4.13
// D_CFG_MATH_EXPR_LIMIT_EPSILONS
//   knob: that tolerance as a number of the answer's type's epsilon, from 1,
// 16 by default; or 0, 2^(-digits / 2) of the type, as until chunk 104.
#ifndef D_CFG_MATH_EXPR_LIMIT_EPSILONS
    #define D_CFG_MATH_EXPR_LIMIT_EPSILONS 16
#endif  // D_CFG_MATH_EXPR_LIMIT_EPSILONS

// validated: a number from 0
#if ( (D_CFG_MATH_EXPR_LIMIT_EPSILONS) < 0 )
    #error "cfg_expr.h: D_CFG_MATH_EXPR_LIMIT_EPSILONS must be from 0"
#endif

// 2.4.14
// D_CFG_MATH_EXPR_LIMIT_STEPS
//   knob: the most products of its forms the rules make for one limit before
// they give it up as not known, 100000 by default, some 25 ms of them; 0 for
// no limit.
#ifndef D_CFG_MATH_EXPR_LIMIT_STEPS
    #define D_CFG_MATH_EXPR_LIMIT_STEPS 100000
#endif  // D_CFG_MATH_EXPR_LIMIT_STEPS

// validated: a number from 0
#if ( (D_CFG_MATH_EXPR_LIMIT_STEPS) < 0 )
    #error "cfg_expr.h: D_CFG_MATH_EXPR_LIMIT_STEPS must be a number from 0"
#endif

// 2.4.15
// D_CFG_MATH_EXPR_LIMIT_GENERIC
//   knob: 1, the rules take a part that reads another variable, and is not
// known to be 0, for a number that is not: limit(x / (a * x + x ^ 2), x, 0) is
// 1 / a, wrong where a is 0. 0, the default, they do not know that limit
// unless a is declared positive.
#ifndef D_CFG_MATH_EXPR_LIMIT_GENERIC
    #define D_CFG_MATH_EXPR_LIMIT_GENERIC 0
#endif  // D_CFG_MATH_EXPR_LIMIT_GENERIC

#if (!D_CFG_IS_BOOL(D_CFG_MATH_EXPR_LIMIT_GENERIC))
    #error "cfg_expr.h: D_CFG_MATH_EXPR_LIMIT_GENERIC must be 0 or 1"
#endif

// 2.4.16
// D_CFG_MATH_EXPR_BODIES
//   knob: when a compiled term compiles the body of a series, a limit or an
// integral in its working precision, and finds a limit by the rules, one of
// section 1.12's values; D_CFG_MATH_EXPR_BODIES_WITH_TERM by default. A finite
// sum's body, which pairs are asked for at run time alone, is compiled in them
// at the first run that asks, unless D_CFG_MATH_EXPR_SUMMATION asks for all.
// this knob's first name, a letter from the compiled form's (2.9.1): refused,
// not taken for either (S773)
#ifdef D_CFG_MATH_EXPR_COMPILE
    #error "cfg_expr.h: D_CFG_MATH_EXPR_COMPILE is no knob: "                 \
           "D_CFG_MATH_EXPR_COMPILED asks for the compiled form, "            \
           "D_CFG_MATH_EXPR_BODIES says when bodies are compiled"
#endif  // D_CFG_MATH_EXPR_COMPILE

#ifndef D_CFG_MATH_EXPR_BODIES
    #define D_CFG_MATH_EXPR_BODIES D_CFG_MATH_EXPR_BODIES_WITH_TERM
#endif  // D_CFG_MATH_EXPR_BODIES

// validated: one of section 1.12's values, 1 to 3, named
#if ( (!D_CFG_IS_INT_LITERAL(D_CFG_MATH_EXPR_BODIES))  ||                     \
      (D_CFG_MATH_EXPR_BODIES < 1)                     ||                     \
      (D_CFG_MATH_EXPR_BODIES > 3) )
    #error "cfg_expr.h: D_CFG_MATH_EXPR_BODIES must name one of its values"
#endif

// 2.5    A derivative
//------------------------------------------------------------------------------
// expr_derivative_options' default (expr/derivative_options.hpp).

// 2.5.1
// D_CFG_MATH_EXPR_DERIVATIVE_FORM
//   knob: how a quotient's derivative is written, one of 1.15's values: with
// one more power beneath by default.
#ifndef D_CFG_MATH_EXPR_DERIVATIVE_FORM
    #define D_CFG_MATH_EXPR_DERIVATIVE_FORM D_CFG_MATH_EXPR_DERIVATIVE_POWERS
#endif  // D_CFG_MATH_EXPR_DERIVATIVE_FORM

// a value it does not name
#if ( (!D_CFG_IS_INT_LITERAL(D_CFG_MATH_EXPR_DERIVATIVE_FORM))  ||            \
      (D_CFG_MATH_EXPR_DERIVATIVE_FORM < 1)                     ||            \
      (D_CFG_MATH_EXPR_DERIVATIVE_FORM > 3) )
    #error "cfg_expr.h: D_CFG_MATH_EXPR_DERIVATIVE_FORM must name its value"
#endif

// 2.6    An antiderivative
//------------------------------------------------------------------------------
// expr_antiderivative_options' defaults (expr/antiderivative_options.hpp).

// 2.6.1
// D_CFG_MATH_EXPR_ANTIDERIVATIVE_LOGARITHM
//   knob: how a logarithm an antiderivative makes is written, one of
// 1.13's values: by the variables' domains by default.
#ifndef D_CFG_MATH_EXPR_ANTIDERIVATIVE_LOGARITHM
    #define D_CFG_MATH_EXPR_ANTIDERIVATIVE_LOGARITHM                          \
        D_CFG_MATH_EXPR_LOGARITHM_DECLARED
#endif  // D_CFG_MATH_EXPR_ANTIDERIVATIVE_LOGARITHM

// a value it does not name
#if ( (!D_CFG_IS_INT_LITERAL(D_CFG_MATH_EXPR_ANTIDERIVATIVE_LOGARITHM))  ||   \
      (D_CFG_MATH_EXPR_ANTIDERIVATIVE_LOGARITHM < 1)                     ||   \
      (D_CFG_MATH_EXPR_ANTIDERIVATIVE_LOGARITHM > 3) )
    #error "cfg_expr.h: D_CFG_MATH_EXPR_ANTIDERIVATIVE_LOGARITHM must name one"
#endif

// 2.6.2
// D_CFG_MATH_EXPR_ANTIDERIVATIVE_GENERIC
//   knob: what becomes of what does not read the variable, and may be 0, where
// it would divide, one of 1.14's values: taken not to be by default, as tables
// of integrals have it.
#ifndef D_CFG_MATH_EXPR_ANTIDERIVATIVE_GENERIC
    #define D_CFG_MATH_EXPR_ANTIDERIVATIVE_GENERIC                            \
        D_CFG_MATH_EXPR_GENERIC_ASSUMED
#endif  // D_CFG_MATH_EXPR_ANTIDERIVATIVE_GENERIC

// a value it does not name
#if ( (!D_CFG_IS_INT_LITERAL(D_CFG_MATH_EXPR_ANTIDERIVATIVE_GENERIC))  ||     \
      (D_CFG_MATH_EXPR_ANTIDERIVATIVE_GENERIC < 1)                     ||     \
      (D_CFG_MATH_EXPR_ANTIDERIVATIVE_GENERIC > 3) )
    #error "cfg_expr.h: D_CFG_MATH_EXPR_ANTIDERIVATIVE_GENERIC must name one"
#endif

// 2.6.3
// D_CFG_MATH_EXPR_ANTIDERIVATIVE_PROVED
//   knob: 1, the default, an antiderivative is given once its derivative is
// known to be the term, by the rules or at numbers for each variable, and an
// integral across a jump of one once the integral computed agrees; 0, as the
// rules make it, in some three fifths of the time.
#ifndef D_CFG_MATH_EXPR_ANTIDERIVATIVE_PROVED
    #define D_CFG_MATH_EXPR_ANTIDERIVATIVE_PROVED 1
#endif  // D_CFG_MATH_EXPR_ANTIDERIVATIVE_PROVED

#if (!D_CFG_IS_BOOL(D_CFG_MATH_EXPR_ANTIDERIVATIVE_PROVED))
    #error "cfg_expr.h: D_CFG_MATH_EXPR_ANTIDERIVATIVE_PROVED must be 0 or 1"
#endif

// 2.6.4
// D_CFG_MATH_EXPR_ANTIDERIVATIVE_STEPS
//   knob: the most products of exact numbers and kernels an antiderivative
// makes as it is looked for, past which it is refused; 0 for any number.
// 1,000,000 by default: half a second of them or less, but for functions some
// hundreds deep in one another, whose products are longer: a few seconds.
#ifndef D_CFG_MATH_EXPR_ANTIDERIVATIVE_STEPS
    #define D_CFG_MATH_EXPR_ANTIDERIVATIVE_STEPS 1000000
#endif  // D_CFG_MATH_EXPR_ANTIDERIVATIVE_STEPS

// a number below 0
#if ( (D_CFG_MATH_EXPR_ANTIDERIVATIVE_STEPS) < 0 )
    #error "cfg_expr.h: D_CFG_MATH_EXPR_ANTIDERIVATIVE_STEPS must be from 0"
#endif

// 2.7    Simplification
//------------------------------------------------------------------------------
// What simplify writes, and what it takes for known (expr/simplify.hpp,
// expr/domain.hpp).

// 2.7.1
// D_CFG_MATH_EXPR_ANGLES
//   knob: which angles' sines, cosines and tangents are written out, one of
// 1.16's values: the common angles' by default, as each system tried writes
// them.
#ifndef D_CFG_MATH_EXPR_ANGLES
    #define D_CFG_MATH_EXPR_ANGLES D_CFG_MATH_EXPR_ANGLES_COMMON
#endif  // D_CFG_MATH_EXPR_ANGLES

// a value it does not name
#if ( (!D_CFG_IS_INT_LITERAL(D_CFG_MATH_EXPR_ANGLES))  ||                     \
      (D_CFG_MATH_EXPR_ANGLES < 1)                     ||                     \
      (D_CFG_MATH_EXPR_ANGLES > 3) )
    #error "cfg_expr.h: D_CFG_MATH_EXPR_ANGLES must name one of its values"
#endif

// 2.7.2
// D_CFG_MATH_EXPR_COMPUTED_SIGNS
//   knob: 1, the default, a term of numbers alone is known positive or
// negative where its value, computed in long double with a bound on its error,
// is: sqrt(2) - 1 is above 0; 0, by the rules alone, which do not know it
// (S805).
#ifndef D_CFG_MATH_EXPR_COMPUTED_SIGNS
    #define D_CFG_MATH_EXPR_COMPUTED_SIGNS 1
#endif  // D_CFG_MATH_EXPR_COMPUTED_SIGNS

#if (!D_CFG_IS_BOOL(D_CFG_MATH_EXPR_COMPUTED_SIGNS))
    #error "cfg_expr.h: D_CFG_MATH_EXPR_COMPUTED_SIGNS must be 0 or 1"
#endif

// 2.8    The calls in a text
//------------------------------------------------------------------------------
// What a text's own calls of sum, product and taylor may ask for
// (expr/binder.hpp, S728), so that a text from outside cannot ask for a
// computation without end. Each is a number, 0 for no limit.

// 2.8.1
// D_CFG_MATH_EXPR_SUM_TERMS
//   knob: the most terms a call of sum or product takes in a fold or a run,
// 2^24 by default; one of more is a domain error, a NaN in a type. An
// expr_context's most_terms sets it at run time. summation.hpp's entries,
// whose bounds the caller's code gives, take any number.
#ifndef D_CFG_MATH_EXPR_SUM_TERMS
    #define D_CFG_MATH_EXPR_SUM_TERMS 16777216
#endif  // D_CFG_MATH_EXPR_SUM_TERMS

// validated: a number from 0
#if ( (D_CFG_MATH_EXPR_SUM_TERMS) < 0 )
    #error "cfg_expr.h: D_CFG_MATH_EXPR_SUM_TERMS must be a number from 0"
#endif

// 2.8.2
// D_CFG_MATH_EXPR_SUM_FOLD_TERMS
//   knob: the most terms of a sum or a product of no variable that
// simplification writes as its exact number, 1024 by default:
// sum(k ^ 2, k, 1, 10) simplifies to 385.
#ifndef D_CFG_MATH_EXPR_SUM_FOLD_TERMS
    #define D_CFG_MATH_EXPR_SUM_FOLD_TERMS 1024
#endif  // D_CFG_MATH_EXPR_SUM_FOLD_TERMS

// validated: a number from 0
#if ( (D_CFG_MATH_EXPR_SUM_FOLD_TERMS) < 0 )
    #error "cfg_expr.h: D_CFG_MATH_EXPR_SUM_FOLD_TERMS must be a number from 0"
#endif

// 2.8.3
// D_CFG_MATH_EXPR_TAYLOR_ORDER
//   knob: the greatest order a call of taylor is written out to, 64 by
// default: each order takes one derivative more.
#ifndef D_CFG_MATH_EXPR_TAYLOR_ORDER
    #define D_CFG_MATH_EXPR_TAYLOR_ORDER 64
#endif  // D_CFG_MATH_EXPR_TAYLOR_ORDER

// validated: a number from 0
#if ( (D_CFG_MATH_EXPR_TAYLOR_ORDER) < 0 )
    #error "cfg_expr.h: D_CFG_MATH_EXPR_TAYLOR_ORDER must be a number from 0"
#endif

// 2.8.4
// D_CFG_MATH_EXPR_TAYLOR_COEFFICIENTS
//   knob: a Taylor polynomial's coefficients, one of section 1.11's values;
// D_CFG_MATH_EXPR_TAYLOR_SYMBOLIC by default.
#ifndef D_CFG_MATH_EXPR_TAYLOR_COEFFICIENTS
    #define D_CFG_MATH_EXPR_TAYLOR_COEFFICIENTS D_CFG_MATH_EXPR_TAYLOR_SYMBOLIC
#endif  // D_CFG_MATH_EXPR_TAYLOR_COEFFICIENTS

// validated: one of section 1.11's values, 1 or 2, named
#if ( (!D_CFG_IS_INT_LITERAL(D_CFG_MATH_EXPR_TAYLOR_COEFFICIENTS))  ||        \
      (D_CFG_MATH_EXPR_TAYLOR_COEFFICIENTS < 1)                     ||        \
      (D_CFG_MATH_EXPR_TAYLOR_COEFFICIENTS > 2) )
    #error "cfg_expr.h: D_CFG_MATH_EXPR_TAYLOR_COEFFICIENTS must name a value"
#endif

// 2.8.5
// D_CFG_MATH_EXPR_FAILURE
//   knob: what a call of sum, product, series, limit or integral with no value
// gives, one of section 1.9's values; D_CFG_MATH_EXPR_FAILURE_VALUE by default.
#ifndef D_CFG_MATH_EXPR_FAILURE
    #define D_CFG_MATH_EXPR_FAILURE D_CFG_MATH_EXPR_FAILURE_VALUE
#endif  // D_CFG_MATH_EXPR_FAILURE

// validated: one of section 1.9's values, 1 or 2, named
#if ( (!D_CFG_IS_INT_LITERAL(D_CFG_MATH_EXPR_FAILURE))  ||                    \
      (D_CFG_MATH_EXPR_FAILURE < 1)                     ||                    \
      (D_CFG_MATH_EXPR_FAILURE > 2) )
    #error "cfg_expr.h: D_CFG_MATH_EXPR_FAILURE must name one of its values"
#endif

// 2.9    The language itself
//------------------------------------------------------------------------------
// Where the language is compiled: in each unit that includes it, or once, in a
// source of its own (S768). Its table names every function in every type, so
// that a unit which evaluates one text compiles nearly all of it, a minute or
// more at -O2; one that reads its declarations alone takes a second or two.

// 2.9.1
// D_CFG_MATH_EXPR_COMPILED
//   knob: 0, the default, the headers define the language, and a program links
// nothing for it but the parser's C units. 1, they declare it, and
// src/djinterp/modules/math/cpp/expr/expr.cpp defines it, in float, double and
// long double and the math::complex of each: compile that source once, with
// the program's compiler and knobs, and link it. Each unit of a program takes
// the same value, from -D or cfg_custom.h.
#ifndef D_CFG_MATH_EXPR_COMPILED
    #define D_CFG_MATH_EXPR_COMPILED 0
#endif  // D_CFG_MATH_EXPR_COMPILED

#if (!D_CFG_IS_BOOL(D_CFG_MATH_EXPR_COMPILED))
    #error "cfg_expr.h: D_CFG_MATH_EXPR_COMPILED must be 0 or 1"
#endif

// 2.9.2
// D_CFG_MATH_EXPR_ENTRY
//   knob: whether src/djinterp/modules/math/cpp/expr/expr_entry.cpp defines the
// language's calls for C (math/c/expr/expr.h), or is empty: 1 defines them in
// either form, and 0 in neither. By default it is as D_CFG_MATH_EXPR_COMPILED
// is, since with that knob 0 the file compiles the language itself, minutes of
// it at -O2, which a build of every source here would do for calls none makes.
#ifndef D_CFG_MATH_EXPR_ENTRY
    #define D_CFG_MATH_EXPR_ENTRY D_CFG_MATH_EXPR_COMPILED
#endif  // D_CFG_MATH_EXPR_ENTRY

#if (!D_CFG_IS_BOOL(D_CFG_MATH_EXPR_ENTRY))
    #error "cfg_expr.h: D_CFG_MATH_EXPR_ENTRY must be 0 or 1"
#endif

// 2.9.3
// D_CFG_MATH_EXPR_MEMORY_RESERVE
//   knob: the bytes each of the language's calls for C keeps back in a build
// without exceptions, so that one which runs out of memory gives NO_MEMORY, as
// it does with them (expr/memory_reserve.hpp, S794); and for a text 128 more
// for each of its characters. 0, the default: none, and a call that runs out
// ends the program, as a std container does there. 65536 does for what a text
// of a few hundred characters asks for. A C++ program keeps its own, an
// expr_memory_reserve.
#ifndef D_CFG_MATH_EXPR_MEMORY_RESERVE
    #define D_CFG_MATH_EXPR_MEMORY_RESERVE 0
#endif  // D_CFG_MATH_EXPR_MEMORY_RESERVE

// validated: a number from 0
#if ( (D_CFG_MATH_EXPR_MEMORY_RESERVE) < 0 )
    #error "cfg_expr.h: D_CFG_MATH_EXPR_MEMORY_RESERVE must be a number from 0"
#endif


//==============================================================================
// 3.  DERIVED
//==============================================================================
// What the language's headers make of the knobs; a caller sets none of it.

// 3.1    Where the language is defined
//------------------------------------------------------------------------------
// 3.1.1
// D_INTERNAL_MATH_EXPR_DEFINED
//   constant (internal): 1 where this unit holds the language's definitions: a
// program's every unit, or with D_CFG_MATH_EXPR_COMPILED the language's own
// source alone, which defines D_INTERNAL_MATH_EXPR_SOURCE before it includes
// the language; 0 where the headers declare it and no more.
#ifdef D_INTERNAL_MATH_EXPR_SOURCE
    #define D_INTERNAL_MATH_EXPR_DEFINED (D_CFG_MATH_EXPR_COMPILED)
#else
    #define D_INTERNAL_MATH_EXPR_DEFINED (!(D_CFG_MATH_EXPR_COMPILED))
#endif

// 3.1.2
// D_MATH_EXPR_FN
//   macro: the qualifier of a function of the language's a program may call:
// `inline` where each unit of a program defines it, nothing where the
// language's own source does.
#if ( (D_INTERNAL_MATH_EXPR_DEFINED) && !(D_CFG_MATH_EXPR_COMPILED) )
    #define D_MATH_EXPR_FN inline
#else
    #define D_MATH_EXPR_FN
#endif


#endif  // DJINTERP_CONFIG_CPP_MATH_EXPR_CFG_EXPR_H
