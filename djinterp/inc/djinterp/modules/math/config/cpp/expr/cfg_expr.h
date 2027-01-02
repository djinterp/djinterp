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
* derivative at a point's difference.
*   The stack's, the subintervals' and the levels' knobs are of the value
* model, numbers validated as such; the places' are each 0 or 1; the word is
* a string literal; the redeclaration's, the rule's and the difference's are
* enumerated, each naming one of its values, and are refused otherwise. Each is
* #ifndef-guarded, so a definition made before the language is first
* included - with -D, in cfg_custom.h, or in the including file - wins over
* the default here.
*
*   targets:  modules/math/cpp/expr/program.hpp -> D_CFG_MATH_EXPR_PROGRAM_STACK
*             modules/math/cpp/expr/expr_common_options.hpp ->
*             D_CFG_MATH_EXPR_DECLARE_*, D_CFG_MATH_EXPR_REDECLARE
*             modules/math/cpp/expr/numeric_options.hpp ->
*             D_CFG_MATH_EXPR_QUADRATURE*, D_CFG_MATH_EXPR_DIFFERENCE
*   requires: cfg_common.h (user overrides, the testing preset,
*             D_CFG_IS_INT_LITERAL, D_CFG_IS_BOOL)
*
* HOW TO USE
* ----------
*   Not included by a caller: dconfig.h includes it, and so do
* expr/program.hpp, expr/expr_common_options.hpp and
* expr/numeric_options.hpp. Set a knob before the first of them, with -D, in
* cfg_custom.h or in the including file:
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
* levels, and the difference (expr/numeric_options.hpp).
*
* CONFIGURATION
* -------------
*   The D_CFG_MATH_EXPR_* knobs, each described where it is defined below: the
* operands a compiled term keeps in the caller's frame before it asks the
* heap, 32 by default (S395); the places a text may declare in, after the term
* by default, the word before them in one place, "where", and what a name
* declared twice does, refused by default; a definite integral's rule,
* Romberg's by default, its subintervals, 128, and Romberg's most levels, 20;
* and the derivative at a point's difference, Ridders' by default.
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


#endif  // DJINTERP_CONFIG_CPP_MATH_EXPR_CFG_EXPR_H
