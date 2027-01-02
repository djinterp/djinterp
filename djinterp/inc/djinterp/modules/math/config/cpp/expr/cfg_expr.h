/*******************************************************************************
* djinterp [math]                                                     cfg_expr.h
*
*   Build-time configuration of the run-time expression language
* (modules/math/cpp/expr/): how many operands a compiled term keeps in the
* caller's frame before it asks the heap for them (expr/program.hpp, S395);
* and the defaults of a text's declarations, which an expr_syntax takes at
* run time (expr/expr_common_options.hpp, S691 to S694): the places a text
* may declare its variables' domains, the word before them in one place,
* and what a name declared twice does; and the defaults of the numeric
* calculus's options (expr/numeric_options.hpp, chunk 99): a definite
* integral's rule, its subintervals and Romberg's levels, and the
* derivative at a point's difference; and the defaults of the sums',
* series' and limits' options (expr/summation_options.hpp, chunk 100): a
* finite sum's summation, an infinite series' method and most terms, and a
* limit's side; and what a text's own calls of sum, product and taylor may
* ask for (expr/binder.hpp, S728).
*   The stack's, the subintervals', the levels' and the terms' knobs are of
* the value model, numbers validated as such; the places' are each 0 or 1;
* the word is a string literal; the redeclaration's, the rule's, the
* difference's, the summation's, the series' and the side's are enumerated,
* each naming one of its values, and are refused otherwise. Each is
* #ifndef-guarded, so a definition made before the language is first
* included - with -D, in cfg_custom.h, or in the including file - wins over
* the default here.
*
*   targets:  modules/math/cpp/expr/program.hpp -> D_CFG_MATH_EXPR_PROGRAM_STACK
*             modules/math/cpp/expr/expr_common_options.hpp ->
*             D_CFG_MATH_EXPR_DECLARE_*, D_CFG_MATH_EXPR_REDECLARE
*             modules/math/cpp/expr/numeric_options.hpp ->
*             D_CFG_MATH_EXPR_QUADRATURE*, D_CFG_MATH_EXPR_DIFFERENCE
*             modules/math/cpp/expr/summation_options.hpp ->
*             D_CFG_MATH_EXPR_SUMMATION, D_CFG_MATH_EXPR_SERIES*,
*             D_CFG_MATH_EXPR_LIMIT_SIDE
*             modules/math/cpp/expr/expr_common_options.hpp ->
*             D_CFG_MATH_EXPR_SUM_TERMS
*             modules/math/cpp/expr/simplify.hpp ->
*             D_CFG_MATH_EXPR_SUM_FOLD_TERMS
*             modules/math/cpp/expr/summation.hpp ->
*             D_CFG_MATH_EXPR_TAYLOR_ORDER
*   requires: cfg_common.h (user overrides, the testing preset,
*             D_CFG_IS_INT_LITERAL, D_CFG_IS_BOOL)
*
* HOW TO USE
* ----------
*   Not included by a caller: dconfig.h includes it, and so do
* expr/program.hpp, expr/expr_common_options.hpp, expr/numeric_options.hpp
* and expr/summation_options.hpp. Set a knob before the first of them, with
* -D, in cfg_custom.h or in the including file:
* -DD_CFG_MATH_EXPR_DECLARE_BEFORE=1 lets every text declare before its term
* too; -DD_CFG_MATH_EXPR_REDECLARE=D_CFG_MATH_EXPR_REDECLARE_KEEP_LAST keeps
* a name's last declaration, as declare does.
*
* OPTIONS
* -------
*   Every knob but the stack's is the default of an option taken at run time,
* its values the option's, each described in its options header: the
* declarations' places, word and redeclaration an expr_syntax's
* (expr/expr_common_options.hpp); the integral's rule, subintervals and
* levels, and the difference (expr/numeric_options.hpp); the summation, the
* series' method and terms, and the limit's side (expr/summation_options.hpp).
*
* CONFIGURATION
* -------------
*   The knobs, all by name, as the owner ruled (2026.12.22); each is
* described where it is defined below, its default here:
*     D_CFG_MATH_EXPR_PROGRAM_STACK            32 operands in the frame
*     D_CFG_MATH_EXPR_DECLARE_AFTER            1, after the term
*     D_CFG_MATH_EXPR_DECLARE_WHERE            0, after a word
*     D_CFG_MATH_EXPR_DECLARE_BEFORE           0, before the term
*     D_CFG_MATH_EXPR_DECLARE_INLINE           0, at a variable's place
*     D_CFG_MATH_EXPR_DECLARE_WORD             "where"
*     D_CFG_MATH_EXPR_REDECLARE                refused
*     D_CFG_MATH_EXPR_QUADRATURE               Romberg's
*     D_CFG_MATH_EXPR_QUADRATURE_SUBINTERVALS  128
*     D_CFG_MATH_EXPR_QUADRATURE_LEVELS        20
*     D_CFG_MATH_EXPR_DIFFERENCE               Ridders'
*     D_CFG_MATH_EXPR_SUMMATION                compensated
*     D_CFG_MATH_EXPR_SERIES                   Levin's
*     D_CFG_MATH_EXPR_SERIES_TERMS             2^20
*     D_CFG_MATH_EXPR_LIMIT_SIDE               both
*     D_CFG_MATH_EXPR_SUM_TERMS                2^24, 0 for no limit
*     D_CFG_MATH_EXPR_SUM_FOLD_TERMS           1024, 0 for no limit
*     D_CFG_MATH_EXPR_TAYLOR_ORDER             64, 0 for no limit
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/modules/math/config/cpp/expr/cfg_expr.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.13
*                                                            revised: 2026.12.22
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
    3.  A derivative at a point's difference
         1.  D_CFG_MATH_EXPR_DIFFERENCE_CENTRAL
         2.  D_CFG_MATH_EXPR_DIFFERENCE_FORWARD
         3.  D_CFG_MATH_EXPR_DIFFERENCE_BACKWARD
         4.  D_CFG_MATH_EXPR_DIFFERENCE_RIDDERS
    4.  A finite sum's summation
         1.  D_CFG_MATH_EXPR_SUMMATION_PLAIN
         2.  D_CFG_MATH_EXPR_SUMMATION_COMPENSATED
    5.  An infinite series' method
         1.  D_CFG_MATH_EXPR_SERIES_DIRECT
         2.  D_CFG_MATH_EXPR_SERIES_LEVIN
    6.  A limit's side
         1.  D_CFG_MATH_EXPR_LIMIT_BOTH
         2.  D_CFG_MATH_EXPR_LIMIT_LEFT
         3.  D_CFG_MATH_EXPR_LIMIT_RIGHT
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
         4.  D_CFG_MATH_EXPR_DIFFERENCE
    4.  Sums, series and limits
         1.  D_CFG_MATH_EXPR_SUMMATION
         2.  D_CFG_MATH_EXPR_SERIES
         3.  D_CFG_MATH_EXPR_SERIES_TERMS
         4.  D_CFG_MATH_EXPR_LIMIT_SIDE
    5.  The calls in a text
         1.  D_CFG_MATH_EXPR_SUM_TERMS
         2.  D_CFG_MATH_EXPR_SUM_FOLD_TERMS
         3.  D_CFG_MATH_EXPR_TAYLOR_ORDER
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
// The rules of calculus/integration.hpp, computed in the integral's type
// (expr/numeric.hpp, chunk 99).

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
//   constant: Neumaier's compensated summation: each addition's rounding
// error kept, and added back at the end.
#define D_CFG_MATH_EXPR_SUMMATION_COMPENSATED       2

// 1.5    An infinite series' method
//------------------------------------------------------------------------------

// 1.5.1
// D_CFG_MATH_EXPR_SERIES_DIRECT
//   constant: the terms added, compensated, until the tail their ratio
// bounds is within the tolerance, four terms in a row.
#define D_CFG_MATH_EXPR_SERIES_DIRECT               1

// 1.5.2
// D_CFG_MATH_EXPR_SERIES_LEVIN
//   constant: Levin's u-transformation of the partial sums, its estimate
// the one of least change, the direct test beside it.
#define D_CFG_MATH_EXPR_SERIES_LEVIN                2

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
// point are given (expr/numeric_options.hpp, chunk 99). A caller's options
// set each at run time, whatever these say; a rule's tolerance and a
// difference's step are run-time options alone, chosen for the type by
// default.

// 2.3.1
// D_CFG_MATH_EXPR_QUADRATURE
//   knob: a definite integral's rule, one of section 1.2's values;
// D_CFG_MATH_EXPR_QUADRATURE_ROMBERG by default.
#ifndef D_CFG_MATH_EXPR_QUADRATURE
    #define D_CFG_MATH_EXPR_QUADRATURE D_CFG_MATH_EXPR_QUADRATURE_ROMBERG
#endif  // D_CFG_MATH_EXPR_QUADRATURE

// validated: one of section 1.2's values, 1 to 4, named
#if ( (!D_CFG_IS_INT_LITERAL(D_CFG_MATH_EXPR_QUADRATURE))  ||                 \
      (D_CFG_MATH_EXPR_QUADRATURE < 1)                     ||                 \
      (D_CFG_MATH_EXPR_QUADRATURE > 4) )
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
// each at run time, whatever these say; a series' and a limit's tolerances
// and a limit's first step are run-time options alone, chosen for the
// type by default.

// 2.4.1
// D_CFG_MATH_EXPR_SUMMATION
//   knob: a finite sum's summation, one of section 1.4's values;
// D_CFG_MATH_EXPR_SUMMATION_COMPENSATED by default.
#ifndef D_CFG_MATH_EXPR_SUMMATION
    #define D_CFG_MATH_EXPR_SUMMATION D_CFG_MATH_EXPR_SUMMATION_COMPENSATED
#endif  // D_CFG_MATH_EXPR_SUMMATION

// validated: one of section 1.4's values, 1 or 2, named
#if ( (!D_CFG_IS_INT_LITERAL(D_CFG_MATH_EXPR_SUMMATION))  ||                  \
      (D_CFG_MATH_EXPR_SUMMATION < 1)                     ||                  \
      (D_CFG_MATH_EXPR_SUMMATION > 2) )
    #error "cfg_expr.h: D_CFG_MATH_EXPR_SUMMATION must name one of its values"
#endif

// 2.4.2
// D_CFG_MATH_EXPR_SERIES
//   knob: an infinite series' method, one of section 1.5's values;
// D_CFG_MATH_EXPR_SERIES_LEVIN by default.
#ifndef D_CFG_MATH_EXPR_SERIES
    #define D_CFG_MATH_EXPR_SERIES D_CFG_MATH_EXPR_SERIES_LEVIN
#endif  // D_CFG_MATH_EXPR_SERIES

// validated: one of section 1.5's values, 1 or 2, named
#if ( (!D_CFG_IS_INT_LITERAL(D_CFG_MATH_EXPR_SERIES))  ||                     \
      (D_CFG_MATH_EXPR_SERIES < 1)                     ||                     \
      (D_CFG_MATH_EXPR_SERIES > 2) )
    #error "cfg_expr.h: D_CFG_MATH_EXPR_SERIES must name one of its values"
#endif

// 2.4.3
// D_CFG_MATH_EXPR_SERIES_TERMS
//   knob: the most terms an infinite series reads, from 1, 1048576 (2^20)
// by default; Levin's transformation reads 31 at most of those not 0.
#ifndef D_CFG_MATH_EXPR_SERIES_TERMS
    #define D_CFG_MATH_EXPR_SERIES_TERMS 1048576
#endif  // D_CFG_MATH_EXPR_SERIES_TERMS

// validated: a number from 1
#if ( (D_CFG_MATH_EXPR_SERIES_TERMS) < 1 )
    #error "cfg_expr.h: D_CFG_MATH_EXPR_SERIES_TERMS must be from 1"
#endif

// 2.4.4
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

// 2.5    The calls in a text
//------------------------------------------------------------------------------
// What a text's own calls of sum, product and taylor may ask for
// (expr/binder.hpp, S728), so that a text from outside cannot ask for a
// computation without end. Each is a number, 0 for no limit.

// 2.5.1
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

// 2.5.2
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

// 2.5.3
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


#endif  // DJINTERP_CONFIG_CPP_MATH_EXPR_CFG_EXPR_H
