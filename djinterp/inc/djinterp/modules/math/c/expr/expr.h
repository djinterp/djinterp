/*******************************************************************************
* djinterp [math]                                                         expr.h
*
* The run-time expression language for C: a text read as an expression, written
* back as text, simplified, differentiated, integrated, and evaluated with its
* variables' values, exactly or in a floating-point type.
*   The language is C++ (math/cpp/expr/expr.hpp), and this is its entry for a
* caller that is not: a C program, or the module's djin (math_djin.h), whose
* commands are these calls. An expression is a handle, dj_math_expr, which one
* call makes and d_math_expr_free frees; a number is the C core's value
* (number/value.h), so that 1/3 is a third, and a complex number, a quaternion
* or a matrix is one value too.
*   What each call does is C++'s own, the handle's member of that name
* (expr.hpp): parse, str, simplify, diff, antiderivative, integral, eval,
* integrate and derivative_at. A sum, a product, a series, a limit, a Taylor
* polynomial and an integral are calls of the text itself too, as
* sum(k ^ 2, k, 1, 10) and integral(exp(-x ^ 2), x, -inf, inf) are.
*   No call throws, or ends the program: each says what it came to by its
* status, OK or why not, and where it is given a dj_math_expr_error fills it
* with the status, the place in the text and a message in words.
*
* HOW TO USE
* ----------
*   Give every file -DD_CFG_MATH_EXPR_COMPILED=1 (cfg_expr.h); compile the two
* sources in src/djinterp/modules/math/cpp/expr/ as C++11 or above, expr.cpp,
* which is the language, and expr_entry.cpp, which defines the calls; and link
* them with the program and the parser's C units, as C++ is linked, for its
* library. With CMake, configure with -DDJINTERP_MATH_LIBRARY=ON and link
* djinterp_cpp_math, which is all of that (build/cmake/djinterp/math.cmake).
*     struct dj_math_expr*        area   = NULL;
*     struct dj_math_expr_binding r      = { "r", d_math_value_from_d(2.0) };
*     struct dj_math_value        value  = d_math_value_none();
*     double                      result = 0.0;
*     struct dj_math_expr_error   why;
*
*     if ( (d_math_expr_parse("pi * r ^ 2", 10u, NULL, &area, &why) ==
*               D_MATH_EXPR_STATUS_OK)                              &&
*          (d_math_expr_evaluate(area, &r, 1u, D_MATH_EXPR_TYPE_DOUBLE, NULL,
*                                &value, &why) == D_MATH_EXPR_STATUS_OK) )
*     {
*         (void)d_math_value_to_d(&result, value);
*         printf("%g\n", result);                       // 12.5664
*     }
*     else
*     {
*         puts(why.message);
*     }
*
*     d_math_value_release(&value);
*     d_math_expr_free(area);
*
* OPTIONS
* -------
*   A text is read and written by a dj_math_expr_syntax, a value computed under
* a dj_math_expr_context, an integral by a dj_math_expr_quadrature_options, a
* derivative at a point by a dj_math_expr_difference_options, a derivative by a
* dj_math_expr_derivative_options and an antiderivative by a
* dj_math_expr_antiderivative_options (expr_options.h); each call takes NULL for
* the one made by default.
*
* CONFIGURATION
* -------------
*   D_CFG_MATH_EXPR_ENTRY (cfg_expr.h): whether expr_entry.cpp defines the
* calls; by default, where D_CFG_MATH_EXPR_COMPILED is 1. A program that keeps
* the language in its headers sets it to 1, and that source, which compiles the
* language itself then, takes minutes at -O2.
*   cfg_expr.h's other knobs give the options made by default. A program's every
* unit takes the same values of them all, its C units too.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/modules/math/c/expr/expr.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.23
*                                                            revised: 2026.12.26
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  TYPES
    -----
    1.  What went wrong
         1.  dj_math_expr_status
         2.  D_MATH_EXPR_NO_OFFSET
         3.  D_MATH_EXPR_MESSAGE_SIZE
         4.  dj_math_expr_error
    2.  The expression
         1.  dj_math_expr
    3.  Its values
         1.  dj_math_expr_type
         2.  dj_math_expr_binding
         3.  dj_math_expr_range
         4.  dj_math_expr_quadrature_report
2.  AN EXPRESSION
    -------------
    1.  Making and freeing one
         1.  d_math_expr_parse
         2.  d_math_expr_from_value
         3.  d_math_expr_free
    2.  What it holds
         1.  d_math_expr_variable
         2.  d_math_expr_write
3.  COMPUTING
    ---------
    1.  Another expression
         1.  d_math_expr_simplify
         2.  d_math_expr_derivative
         3.  d_math_expr_antiderivative
         4.  d_math_expr_integral
    2.  A value
         1.  d_math_expr_evaluate
         2.  d_math_expr_integrate
         3.  d_math_expr_derivative_at
         4.  d_math_expr_write_value
*/

#ifndef DJINTERP_C_MATH_EXPR_H
#define DJINTERP_C_MATH_EXPR_H 1

// std
#include <stdbool.h>  // bool
#include <stddef.h>   // size_t
// djinterp
#include "../../../../c/djinterp.h"          // framework root
#include "../../../../c/util/sink_common.h"  // struct dj_pack_sink
#include "../number/value.h"                 // struct dj_math_value
#include "./expr_options.h"                  // struct dj_math_expr_syntax,
                                             // struct dj_math_expr_context, ...


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  TYPES
//==============================================================================

// 1.1    What went wrong
//------------------------------------------------------------------------------
// 1.1.1
// dj_math_expr_status
//   enum: what a call came to: OK; the language's own errors, C++'s expr_status
// by name and by number (math/cpp/expr/expr_common.hpp); and the entry's own,
// from 100.
enum dj_math_expr_status
{
    D_MATH_EXPR_STATUS_OK                 = 0,    // done
    D_MATH_EXPR_STATUS_NOT_YET            = 1,    // a step not written yet
    D_MATH_EXPR_STATUS_BAD_CHARACTER      = 2,    // no token begins with it
    D_MATH_EXPR_STATUS_UNEXPECTED_TOKEN   = 3,    // a token out of place
    D_MATH_EXPR_STATUS_MISSING_OPERAND    = 4,    // where one must stand
    D_MATH_EXPR_STATUS_UNBALANCED         = 5,    // a bracket never closed, or
                                                  // never opened
    D_MATH_EXPR_STATUS_UNBOUND_VARIABLE   = 6,    // a variable of no value
    D_MATH_EXPR_STATUS_UNKNOWN_NAME       = 7,    // no function or constant
    D_MATH_EXPR_STATUS_WRONG_ARITY        = 8,    // too few or too many
                                                  // operands
    D_MATH_EXPR_STATUS_BAD_SHAPE          = 9,    // a matrix's shape
    D_MATH_EXPR_STATUS_NOT_DIFFERENTIABLE = 10,   // no rule for a derivative
    D_MATH_EXPR_STATUS_NO_CONVERGENCE     = 11,   // a numeric method stopped
    D_MATH_EXPR_STATUS_NO_CLOSED_FORM     = 12,   // the rules do not know it
    D_MATH_EXPR_STATUS_BAD_BINDING        = 13,   // a call that binds none
    D_MATH_EXPR_STATUS_NOT_EXPANDED       = 14,   // taylor not written out
    D_MATH_EXPR_STATUS_BAD_BOUND          = 15,   // a bound not a whole number
    D_MATH_EXPR_STATUS_TOO_MANY_TERMS     = 16,   // more than the context's
    D_MATH_EXPR_STATUS_INVALID_ARGUMENT   = 100,  // a null, or a value the
                                                  // call does not take
    D_MATH_EXPR_STATUS_NO_MEMORY          = 101   // memory ran out
};

// 1.1.2
// D_MATH_EXPR_NO_OFFSET
//   constant: the offset of an error that has no place in a text.
#define D_MATH_EXPR_NO_OFFSET  ((size_t)-1)

// 1.1.3
// D_MATH_EXPR_MESSAGE_SIZE
//   constant: the room an error keeps its message in, with its NUL; a longer
// one is cut there.
#define D_MATH_EXPR_MESSAGE_SIZE  256u

// 1.1.4
// dj_math_expr_error
//   struct: what went wrong in a call: its status; the offset, in bytes, of the
// place in the text, or D_MATH_EXPR_NO_OFFSET where it has none; and a message
// in words, empty where the call was done.
struct dj_math_expr_error
{
    enum dj_math_expr_status status;
    size_t                   offset;
    char                     message[D_MATH_EXPR_MESSAGE_SIZE];
};

// 1.2    The expression
//------------------------------------------------------------------------------
// 1.2.1
// dj_math_expr
//   struct: an expression, and the domains declared of its variables, C++'s
// math::expr; its layout is the source's own. Nothing changes one once it is
// made, so that any number of calls, in any threads, may read it.
struct dj_math_expr;

// 1.3    Its values
//------------------------------------------------------------------------------
// 1.3.1
// dj_math_expr_type
//   enum: what d_math_expr_evaluate computes in: values, exact while they can
// be, of any kind the language has; or float, double or long double, real and
// rounded at each step.
enum dj_math_expr_type
{
    D_MATH_EXPR_TYPE_VALUE       = 1,
    D_MATH_EXPR_TYPE_FLOAT       = 2,
    D_MATH_EXPR_TYPE_DOUBLE      = 3,
    D_MATH_EXPR_TYPE_LONG_DOUBLE = 4
};

// 1.3.2
// dj_math_expr_binding
//   struct: a variable's value: its name, borrowed, and the value, the caller's
// still.
struct dj_math_expr_binding
{
    const char*          name;
    struct dj_math_value value;
};

// 1.3.3
// dj_math_expr_range
//   struct: a variable and the range it is integrated over: its name, borrowed,
// and the two bounds, real numbers or infinities, the caller's still. From the
// greater to the less, the integral is the negative of the other way's.
struct dj_math_expr_range
{
    const char*          name;
    struct dj_math_value from;
    struct dj_math_value to;
};

// 1.3.4
// dj_math_expr_quadrature_report
//   struct: what an integral by a rule that adapts tells of itself, C++'s
// expr_quadrature_report: the estimate of its error, an infinity where it has
// none; the points the integrand was read at; the pieces the range was measured
// in; and the precision it worked in, a D_CFG_MATH_EXPR_PRECISION_ value. An
// integral by another rule tells an error of 0 and no point.
struct dj_math_expr_quadrature_report
{
    long double error;
    size_t      points;
    size_t      pieces;
    int         precision;
};


//==============================================================================
// 2.  AN EXPRESSION
//==============================================================================

// 2.1    Making and freeing one
//------------------------------------------------------------------------------
// 2.1.1
/**
 * @brief Reads a text as an expression: C++'s parse.
 *
 * @param[in]  _text    the text's bytes, which need not end in a NUL; may be
 *                      NULL where `_length` is 0.
 * @param[in]  _length  how many there are.
 * @param[in]  _syntax  what the text may write; NULL for the syntax made by
 *                      default.
 * @param[out] _expr    receives the expression, for the caller to free with
 *                      d_math_expr_free; NULL where there is none.
 * @param[out] _error   receives what went wrong, and where in the text; may be
 *                      NULL.
 * @return D_MATH_EXPR_STATUS_OK; the error of a text that is no expression; or
 *         INVALID_ARGUMENT or NO_MEMORY.
 */
D_NODISCARD
enum dj_math_expr_status
d_math_expr_parse(
    const char*                       _text,
    size_t                            _length,
    const struct dj_math_expr_syntax* _syntax,
    struct dj_math_expr**             _expr,
    struct dj_math_expr_error*        _error
);

// 2.1.2
/**
 * @brief Makes the expression that is one value.
 *
 * @param[in]  _value  the value, the caller's still.
 * @param[out] _expr   receives the expression, for the caller to free; NULL
 *                     where there is none.
 * @param[out] _error  receives what went wrong; may be NULL.
 * @return D_MATH_EXPR_STATUS_OK; or INVALID_ARGUMENT or NO_MEMORY.
 */
D_NODISCARD
enum dj_math_expr_status
d_math_expr_from_value(
    const struct dj_math_value* _value,
    struct dj_math_expr**       _expr,
    struct dj_math_expr_error*  _error
);

// 2.1.3
/**
 * @brief Frees an expression.
 *
 * @param[in] _expr  the expression; may be NULL.
 * @post Every name d_math_expr_variable gave of it is invalid.
 */
void
d_math_expr_free(
    struct dj_math_expr* _expr
);

// 2.2    What it holds
//------------------------------------------------------------------------------
// 2.2.1
/**
 * @brief Names one of an expression's variables, in the order they are first
 *        read, left to right, each once. A variable a call binds, as sum's
 *        index, is the call's, and not one of them.
 *
 * @param[in] _expr   the expression; or NULL.
 * @param[in] _index  which, from 0.
 * @return the name, the expression's while it lives; NULL past the last, or
 *         for a null expression.
 */
const char*
d_math_expr_variable(
    const struct dj_math_expr* _expr,
    size_t                     _index
);

// 2.2.2
/**
 * @brief Writes an expression as text, which d_math_expr_parse reads back by
 *        the same syntax: its term, bracketed only where its operands would
 *        otherwise regroup, and its variables' domains where the syntax has a
 *        text declare them.
 *
 * @param[in] _expr    the expression.
 * @param[in] _syntax  the syntax; NULL for the one made by default.
 * @param[in] _sink    where the text goes, in one write.
 * @return `true` where the sink took it all; `false` where it did not, for a
 *         null expression or sink, or where memory ran out.
 */
D_NODISCARD
bool
d_math_expr_write(
    const struct dj_math_expr*        _expr,
    const struct dj_math_expr_syntax* _syntax,
    struct dj_pack_sink               _sink
);


//==============================================================================
// 3.  COMPUTING
//==============================================================================

// 3.1    Another expression
//------------------------------------------------------------------------------
// 3.1.1
/**
 * @brief Simplifies an expression, its variables of the domains it declares,
 *        each other one a complex number: C++'s simplify.
 *
 * @param[in]  _expr    the expression.
 * @param[out] _simple  receives the simplified one, for the caller to free;
 *                      NULL where there is none.
 * @param[out] _error   receives what went wrong; may be NULL.
 * @return D_MATH_EXPR_STATUS_OK; the language's error, as a call of taylor
 *         that cannot be written out gives; or INVALID_ARGUMENT or NO_MEMORY.
 */
D_NODISCARD
enum dj_math_expr_status
d_math_expr_simplify(
    const struct dj_math_expr* _expr,
    struct dj_math_expr**      _simple,
    struct dj_math_expr_error* _error
);

// 3.1.2
/**
 * @brief Differentiates an expression by a variable, `_order` times, each
 *        derivative simplified: C++'s diff.
 *
 * @param[in]  _expr        the expression.
 * @param[in]  _variable    the variable's name; one the expression does not
 *                          hold gives 0.
 * @param[in]  _order       how many times; 0 gives the expression itself.
 * @param[in]  _options     how it is written; NULL for the options made by
 *                          default.
 * @param[out] _derivative  receives the derivative, for the caller to free;
 *                          NULL where there is none.
 * @param[out] _error       receives what went wrong; may be NULL.
 * @return D_MATH_EXPR_STATUS_OK; NOT_DIFFERENTIABLE, or another of the
 *         language's errors; or INVALID_ARGUMENT or NO_MEMORY.
 */
D_NODISCARD
enum dj_math_expr_status
d_math_expr_derivative(
    const struct dj_math_expr*                    _expr,
    const char*                                   _variable,
    unsigned                                      _order,
    const struct dj_math_expr_derivative_options* _options,
    struct dj_math_expr**                         _derivative,
    struct dj_math_expr_error*                    _error
);

// 3.1.3
/**
 * @brief Finds an antiderivative of an expression in a variable, an expression
 *        whose derivative by it is that one: C++'s antiderivative.
 *
 * @param[in]  _expr            the integrand, its variables of the domains it
 *                              declares, each other one a complex number.
 * @param[in]  _variable        the variable's name.
 * @param[in]  _options         how it is found; NULL for the options made by
 *                              default.
 * @param[out] _antiderivative  receives the antiderivative, with no constant of
 *                              integration, for the caller to free; NULL where
 *                              there is none.
 * @param[out] _assumed         receives what it took not to be 0, a vector of
 *                              the parts, as [n + 1] for x ^ n, or what it is
 *                              refused for, for the caller to free whatever is
 *                              returned; NULL where there is no such part; may
 *                              be NULL.
 * @param[out] _error           receives what went wrong; may be NULL.
 * @return D_MATH_EXPR_STATUS_OK; NO_CLOSED_FORM where the rules find none, or
 *         another of the language's errors; or INVALID_ARGUMENT or NO_MEMORY.
 */
D_NODISCARD
enum dj_math_expr_status
d_math_expr_antiderivative(
    const struct dj_math_expr*                        _expr,
    const char*                                       _variable,
    const struct dj_math_expr_antiderivative_options* _options,
    struct dj_math_expr**                             _antiderivative,
    struct dj_math_expr**                             _assumed,
    struct dj_math_expr_error*                        _error
);

// 3.1.4
/**
 * @brief Integrates an expression over a range of a variable, a real number,
 *        by an antiderivative, as an expression: C++'s integral.
 *        d_math_expr_integrate gives a number, from the integrand's values.
 *
 * @param[in]  _expr      the integrand.
 * @param[in]  _variable  the variable's name.
 * @param[in]  _from      the lower bound, an expression that does not hold the
 *                        variable, inf among them.
 * @param[in]  _to        the upper bound, likewise.
 * @param[in]  _options   how it is found, as d_math_expr_antiderivative takes
 *                        them.
 * @param[out] _integral  receives the integral, for the caller to free; NULL
 *                        where there is none.
 * @param[out] _assumed   receives what it took not to be 0, as
 *                        d_math_expr_antiderivative gives it; may be NULL.
 * @param[out] _error     receives what went wrong; may be NULL.
 * @return D_MATH_EXPR_STATUS_OK; NO_CLOSED_FORM where the rules find none, or
 *         none known to be continuous over the range; NO_CONVERGENCE where it
 *         has no finite limit at a bound; or another of the language's errors;
 *         or INVALID_ARGUMENT or NO_MEMORY.
 */
D_NODISCARD
enum dj_math_expr_status
d_math_expr_integral(
    const struct dj_math_expr*                        _expr,
    const char*                                       _variable,
    const struct dj_math_expr*                        _from,
    const struct dj_math_expr*                        _to,
    const struct dj_math_expr_antiderivative_options* _options,
    struct dj_math_expr**                             _integral,
    struct dj_math_expr**                             _assumed,
    struct dj_math_expr_error*                        _error
);

// 3.2    A value
//------------------------------------------------------------------------------
// 3.2.1
/**
 * @brief Evaluates an expression with its variables' values: C++'s eval.
 *
 * @param[in]  _expr      the expression.
 * @param[in]  _bindings  the variables' values, a later one of a name's in
 *                        place of an earlier; may be NULL where `_count` is
 *                        0.
 * @param[in]  _count     how many there are.
 * @param[in]  _type      what it is computed in.
 * @param[in]  _context   what it is computed under; NULL for the context made
 *                        by default.
 * @param[out] _value     receives the value, for the caller to release with
 *                        d_math_value_release; none where there is none. In
 *                        D_MATH_EXPR_TYPE_VALUE it may be an error, as 1 / 0
 *                        is; in a type, that type's, as a NaN.
 * @param[out] _error     receives what went wrong; may be NULL.
 * @return D_MATH_EXPR_STATUS_OK; UNBOUND_VARIABLE, or another of the
 *         language's errors; or INVALID_ARGUMENT or NO_MEMORY.
 */
D_NODISCARD
enum dj_math_expr_status
d_math_expr_evaluate(
    const struct dj_math_expr*         _expr,
    const struct dj_math_expr_binding* _bindings,
    size_t                             _count,
    enum dj_math_expr_type             _type,
    const struct dj_math_expr_context* _context,
    struct dj_math_value*              _value,
    struct dj_math_expr_error*         _error
);

// 3.2.2
/**
 * @brief Integrates an expression over a range of one of its variables, in
 *        a floating-point type: C++'s integrate.
 *
 * @param[in]  _expr      the integrand.
 * @param[in]  _range     the variable, and the range; a binding of the variable
 *                        is passed over.
 * @param[in]  _bindings  the other variables' values, as d_math_expr_evaluate
 *                        takes them; may be NULL where `_count` is 0.
 * @param[in]  _count     how many there are.
 * @param[in]  _type      what the answer is; D_MATH_EXPR_TYPE_VALUE as
 *                        D_MATH_EXPR_TYPE_LONG_DOUBLE, which a text's own
 *                        integral is as a value.
 * @param[in]  _options   how it is computed; NULL for the options made by
 *                        default.
 * @param[out] _value     receives the integral, for the caller to release with
 *                        d_math_value_release; none where there is none. A NaN
 *                        where the integrand is one all over a piece of the
 *                        range.
 * @param[out] _report    receives what the integral tells of itself, whether
 *                        there is one or not; may be NULL.
 * @param[out] _error     receives what went wrong; may be NULL.
 * @return D_MATH_EXPR_STATUS_OK; NO_CONVERGENCE where there is no integral
 *         within the tolerance; UNBOUND_VARIABLE, or another of the language's
 *         errors; or INVALID_ARGUMENT or NO_MEMORY.
 */
D_NODISCARD
enum dj_math_expr_status
d_math_expr_integrate(
    const struct dj_math_expr*                    _expr,
    const struct dj_math_expr_range*              _range,
    const struct dj_math_expr_binding*            _bindings,
    size_t                                        _count,
    enum dj_math_expr_type                        _type,
    const struct dj_math_expr_quadrature_options* _options,
    struct dj_math_value*                         _value,
    struct dj_math_expr_quadrature_report*        _report,
    struct dj_math_expr_error*                    _error
);

// 3.2.3
/**
 * @brief The derivative of an expression by one of its variables at a point,
 *        from its values about it, in a floating-point type: C++'s
 *        derivative_at. d_math_expr_derivative's, evaluated there, is exact;
 *        this is for a term that has none.
 *
 * @param[in]  _expr      the expression.
 * @param[in]  _point     the variable, and the point, a real number; a binding
 *                        of the variable is passed over.
 * @param[in]  _bindings  the other variables' values, as d_math_expr_evaluate
 *                        takes them; may be NULL where `_count` is 0.
 * @param[in]  _count     how many there are.
 * @param[in]  _type      what the answer is; D_MATH_EXPR_TYPE_VALUE as
 *                        D_MATH_EXPR_TYPE_LONG_DOUBLE.
 * @param[in]  _options   the difference and its step; NULL for the options made
 *                        by default.
 * @param[out] _value     receives the derivative, for the caller to release
 *                        with d_math_value_release; none where there is none.
 *                        A NaN where the expression is one at a point the
 *                        difference takes.
 * @param[out] _error     receives what went wrong; may be NULL.
 * @return D_MATH_EXPR_STATUS_OK; UNBOUND_VARIABLE, or another of the language's
 *         errors; or INVALID_ARGUMENT or NO_MEMORY.
 */
D_NODISCARD
enum dj_math_expr_status
d_math_expr_derivative_at(
    const struct dj_math_expr*                    _expr,
    const struct dj_math_expr_binding*            _point,
    const struct dj_math_expr_binding*            _bindings,
    size_t                                        _count,
    enum dj_math_expr_type                        _type,
    const struct dj_math_expr_difference_options* _options,
    struct dj_math_value*                         _value,
    struct dj_math_expr_error*                    _error
);

// 3.2.4
/**
 * @brief Writes a value as the language writes it: 3, 1/3, 0.1, 3 + 4 * im,
 *        [1, 2; 3, 4], true, inf; which d_math_expr_parse reads back as an
 *        expression of that value. A float, a double or a long double is the
 *        shortest decimal that is it in its type.
 *
 * @param[in] _value  the value.
 * @param[in] _sink   where the text goes, in one write.
 * @return `true` where the sink took it all; `false` where it did not, for a
 *         null value or sink, or where memory ran out.
 */
D_NODISCARD
bool
d_math_expr_write_value(
    const struct dj_math_value* _value,
    struct dj_pack_sink         _sink
);

D_EXTERN_C_END


#endif  // DJINTERP_C_MATH_EXPR_H
