/*******************************************************************************
* djinterp [math]                                                     cfg_expr.h
*
*   Build-time configuration of the run-time expression language
* (modules/math/cpp/expr/): how many operands a compiled term keeps in the
* caller's frame before it asks the heap for them (expr/program.hpp, S395);
* and the defaults of a text's declarations, which an expr_syntax takes at
* run time (expr/expr_common_options.hpp, S691 to S694): the places a text
* may declare its variables' domains, the word before them in one place,
* and what a name declared twice does.
*   The stack's knob is of the value model, a number validated as one; the
* places' are each 0 or 1; the word is a string literal; the redeclaration's
* is enumerated, naming one of its values, and is refused otherwise. Each is
* #ifndef-guarded, so a definition made before the language is first
* included - with -D, in cfg_custom.h, or in the including file - wins over
* the default here.
*
*   targets:  modules/math/cpp/expr/program.hpp -> D_CFG_MATH_EXPR_PROGRAM_STACK
*             modules/math/cpp/expr/expr_common_options.hpp ->
*             D_CFG_MATH_EXPR_DECLARE_*, D_CFG_MATH_EXPR_REDECLARE
*   requires: cfg_common.h (user overrides, the testing preset,
*             D_CFG_IS_INT_LITERAL, D_CFG_IS_BOOL)
*
* HOW TO USE
* ----------
*   Not included by a caller: dconfig.h includes it, and so do
* expr/program.hpp and expr/expr_common_options.hpp. Set a knob before the
* first of them, with -D, in cfg_custom.h or in the including file:
* -DD_CFG_MATH_EXPR_DECLARE_BEFORE=1 lets every text declare before its term
* too; -DD_CFG_MATH_EXPR_REDECLARE=D_CFG_MATH_EXPR_REDECLARE_KEEP_LAST keeps
* a name's last declaration, as declare does.
*
* OPTIONS
* -------
*   The redeclaration's values, D_CFG_MATH_EXPR_REDECLARE_REFUSE, _KEEP_LAST,
* _KEEP_FIRST and _REFUSE_DIFFERENT, are expr_redeclaration's, which an
* expr_syntax takes at run time; so are the places, as its declarations'
* flags, and the word, as its declaration_word.
*
* CONFIGURATION
* -------------
*   D_CFG_MATH_EXPR_PROGRAM_STACK: how many operands a compiled term keeps in
* the caller's frame before it asks the heap, from 1, 32 by default (S395).
* D_CFG_MATH_EXPR_DECLARE_*: the places a text may declare in, by default -
* _AFTER, after the term, 1; _WHERE, after a word, _BEFORE, before the term,
* and _INLINE, at a variable's place, 0 - and _WORD, "where" by default.
* D_CFG_MATH_EXPR_REDECLARE: what a name declared twice in a text does,
* D_CFG_MATH_EXPR_REDECLARE_REFUSE by default.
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


#endif  // DJINTERP_CONFIG_CPP_MATH_EXPR_CFG_EXPR_H
