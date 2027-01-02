/*******************************************************************************
* djinterp [math]                                                    math_djin.h
*
* The math module as a djin (docs/djinterp/modules/interp/cpp/DESIGN.html,
* section 6): the record a program registers as `math`, whose settings are the
* module's (settings.h) and whose commands are the steps of its expression
* language (math/c/expr/expr.h):
*     math eval TERM [NAME=VALUE]...    its value, exact while it can be
*     math simplify TERM                a simpler term of the same value
*     math diff TERM [VARIABLE]         its derivative, simplified
*     math integrate TERM [VARIABLE]    an antiderivative; or with --from A
*                                       --to B its integral between them
*     math parse TERM                   the term as the language writes it
* A sum, a product, a series, a limit, a Taylor polynomial and an integral are
* calls of the term itself: `math eval "limit(sin(x) / x, x, 0)"` is 1, and
* `math eval "integral(1 / x ^ 2, x, 1, inf)"` too.
*   THE TERM is a raw block, `math eval { x ^ 2 + 1 } x=3`, which spares a term
* its quotes; or, with no block, the first operand; or, with neither, the value
* the command is given, a text or a number, so that `math diff "x ^ 3" x | math
* eval x=2` is 12; or, on the command line, standard input. A block ends at the
* brace that closes it, since the language has none of its own.
*   WHAT IS TAKEN FOR GRANTED. `math integrate "x ^ n" x` is x ^ (n + 1) / (n +
* 1), which is none where n is -1, and it says so on the call's error: "math
* integrate: taken not to be 0: n + 1". math.expr_antiderivative_generic=cases
* has a case for it in the answer, and =refused gives none.
*   WHAT A COMMAND COMES TO. It writes its answer and a newline, and leaves it
* as its value: an integer of 64 bits as one, a truth as one, a floating-point
* number as a real, and whatever else, 1/3, a complex number, a matrix or a
* term, as the text the language reads back. Its status is 0; 1 for an answer
* that is false; and 2 for a term that is none, or has no value, said with the
* place in the text marked beneath it.
*
* HOW TO USE
* ----------
*   Register the record in a program's set, which registers the module's
* settings too, and link with it expr.h's own source, what that asks for, and
* the option core and the argument parser every djin's program has:
*     d_djin_register(&djins, d_math_djin_record());
*
* OPTIONS
* -------
*   The settings (settings.h) say how a text is read and what a computation
* does. `eval` takes -t TYPE, in place of math.eval_type: value, float, double
* or long_double; and each NAME=VALUE gives a variable the value of a term,
* which may name the variables before it. `diff` takes -n N, how many times,
* and it and `integrate` -v NAME, the variable, where the term is not an
* operand; with neither it is the term's only one. `integrate` takes -a TERM and
* -b TERM, or --from and --to, its bounds: --from=-inf, with an =, where one
* begins with -. A term that begins with - is written in a block, or in
* brackets, (-x ^ 2), so that it is not read as an option; and an equation, x =
* 2, with a space or in brackets, so that it is not read as x's value.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. On the option core's 64-bit floor, as
* the settings are.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/modules/math/c/math_djin.h
* link(s):   /docs/djinterp/modules/interp/cpp/DESIGN.html
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.23
*                                                            revised: 2026.12.26
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  THE RECORD
    ----------
    1.  d_math_djin_record
    2.  d_math_djin_block_end
*/

#ifndef DJINTERP_C_MATH_DJIN_H
#define DJINTERP_C_MATH_DJIN_H 1

// std
#include <stdbool.h>  // bool
#include <stddef.h>   // size_t
// djinterp
#include "../../../c/djinterp.h"    // framework root
#include "../../interp/c/djin.h"    // struct dj_djin
// re_std
#include "../../../../re_std/c/cstdint/dstdint.h"  // RE_STD_HAS_INT64

#if RE_STD_HAS_INT64


D_EXTERN_C_BEGIN

// forward declarations
struct dj_parse_span;       // parse's span (parse/c/diagnostic.h)
struct dj_parse_diag_sink;  // parse's diagnostic sink (parse/c/diagnostic.h)


//==============================================================================
// 1.  THE RECORD
//==============================================================================

// 1.1    d_math_djin_record
//------------------------------------------------------------------------------
/**
 * @brief Gives math's djin record: `math`, its commands eval, simplify, diff,
 *        integrate and parse, and the module's settings.
 *
 * @return the record, static; never NULL.
 */
const struct dj_djin*
d_math_djin_record(void);

// 1.2    d_math_djin_block_end
//------------------------------------------------------------------------------
/**
 * @brief Finds the brace that closes a raw block of the language: each
 *        command's `block_end`. A brace opened in the block closes there.
 *
 * @param[in]     _text    the bytes after the opening brace; need not end in a
 *                         NUL; may be NULL where `_length` is 0.
 * @param[in]     _length  how many there are.
 * @param[in]     _at      where they start, for the sink's spans; or NULL.
 * @param[in,out] _diag    parse's diagnostic sink; or NULL.
 * @param[out]    _end     the closing brace's offset among the bytes.
 * @return `true` where the block closed; `false` where the text ran out first,
 *         reported as one of the expression domain's that never closed, with
 *         D_PARSE_DIAG_FLAG_INCOMPLETE.
 */
bool
d_math_djin_block_end(
    const char*                 _text,
    size_t                      _length,
    const struct dj_parse_span* _at,
    struct dj_parse_diag_sink*  _diag,
    size_t*                     _end
);

D_EXTERN_C_END

#endif  // RE_STD_HAS_INT64


#endif  // DJINTERP_C_MATH_DJIN_H
