/*******************************************************************************
* djinterp [math]                                                expr_common.hpp
*
* The common part of math/expr/, the run-time expression language: the error
* every fallible step reports, the switches of the syntax, and the context a
* fold computes under.
*   THE LANGUAGE stands on parse/expression/, the framework's shared
* expression core (roadmap gate G4), in six layers:
*     1. tokens         token.hpp
*     2. the grammar    operator.hpp, the operator table; parse.hpp, the
*                       parser layer
*     3. the term       term.hpp
*     4. the folds      evaluate.hpp, to numbers and values, with
*                       function_table.hpp's functions and constants,
*                       arithmetic.hpp's arithmetic and logic.hpp's
*                       relations and logic; program.hpp, a term compiled
*                       once for a type; render.hpp, to text;
*                       binder.hpp, the calls that bind a variable, and
*                       the fold that meets them whole
*     5. the rewrites   substitute.hpp, simplify.hpp, with domain.hpp's
*                       declared domains; Phase 4's derivative.hpp,
*                       with partial.hpp's partial derivatives
*     6. the handle     expr.hpp: math::expr, which includes every header
*                       but reify.hpp.
* Beside them stand Phase 3's kinds, complex_kind.hpp, quaternion_kind.hpp and
* matrix_kind.hpp, with matrix_function.hpp and rotation.hpp, and Phase 4's
* numeric.hpp, with quadrature_method.hpp's rules that adapt and
* quadrature_rule.hpp's four, summation.hpp, with summation_method.hpp's
* methods, and antiderivative.hpp. Step 13 (2a) made every header of the first
* steps, with its declarations; each step from 14 on fills one or two.
* reify.hpp, step 32's (5d), makes a compile-time expression (expression.hpp) a
* term; math.hpp includes it, and expr.hpp does not, so that the language needs
* no compile-time core.
*   ERRORS. A step that can fail returns expr_result<T>, which is DResult<T,
* expr_error> (core/functional/result.hpp): its answer, or an expr_error,
* which says what went wrong, where in the text when there is a place, and in
* words. Arithmetic gives no expr_error: its errors are values, as
* math::value's are (a pole, a domain error, a NaN).
*   NOT YET. Until the step that fills it, a step that can fail answers
* expr_status::not_yet, its message naming that step; one that cannot fail
* gives the placeholder its contract names.
*   SYNTAX. Gate G5's two options, implied multiplication (2x) and bars for
* the absolute value (|x|), are off unless an expr_syntax turns them on; its
* declarations choose where a text declares its variables' domains, after
* its term by default, and what a name declared twice does (parse.hpp).
*   THE CONTEXT, expr_context, is what a fold computes under, and what it
* gives each function's evaluator with the arguments (S340): whether the
* results stay real (S272), and how a text's own sums, series, limits and
* integrals are computed; Phase 8's kinds bring theirs.
*   OPTIONS FILE. expr_syntax and expr_context are expr_common_options.hpp's,
* a header of their own, as the guides' rule of 2026.12.20 has options
* another header reads; this header includes it.
*   WHERE IT IS DEFINED (S768, S769). By default each unit that includes the
* language compiles what it uses of it, which is nearly all: the function table
* names every function in every type. With D_CFG_MATH_EXPR_COMPILED 1
* (cfg_expr.h) one source, src/djinterp/modules/math/cpp/expr/expr.cpp, defines
* it, a program links that, and the headers declare what a program calls: a
* header's first section, which holds its entries and their contracts, and no
* more; those of the language's own work, arithmetic.hpp, logic.hpp,
* limit_exact.hpp and the like, are empty. Each public name is there in both
* forms, with the same defaults and the same answers; what is internal may be
* the source's alone.
*   FROM C (S777). math/c/expr/expr.h is the language's entry for a caller that
* is not C++, defined by src/djinterp/modules/math/cpp/expr/expr_entry.cpp, and
* the module's djin, `math`, stands on it (math/c/math_djin.h). Its statuses
* are expr_status's by number, and its options expr_syntax's and expr_context's
* member for member: what is added to these is added there.
*   LEVELS. C++11 and up, by the owner's ruling N1: below C++11 every header
* of math/expr/ is empty.
*
* HOW TO USE
* ----------
*   Included by every header of the language; a caller reaches it through
* expr.hpp. It holds expr_error and its statuses, the result type every
* fallible step returns, the floating-point types' trait and their NaNs, and
* includes expr_common_options.hpp, the syntax switches and the fold's
* context.
*
* OPTIONS
* -------
*   As expr_common_options.hpp's, which this header includes. expr_syntax:
* implied_multiplication (2x as 2 * x) and absolute_bars (|x| as abs(x)), each
* off unless set; declarations, declaration_word and redeclaration, the
* places a text may declare in, the word before the declarations after it
* and what a name declared twice does, cfg_expr.h's knobs' by default.
* expr_context: real_results, off by default, where a real function outside
* its real domain gives its principal complex value; on, a domain error
* (S272, S340); and sums, series, limits, integrals, most_terms and failures,
* for the calls that bind a variable.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. It compiles from C++11, as the run-time
* language does, and is empty below it.
*
*
* requires:  C++11 <--> C++26
* path:      /inc/djinterp/modules/math/cpp/expr/expr_common.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.10.23
*                                                            revised: 2026.12.26
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  ERRORS
    ------
    1.  The error
         1.  expr_status
         2.  expr_no_offset
         3.  expr_error
    2.  The answer of a step
         1.  expr_result
         2.  expr_not_yet
2.  TYPES
    -----
    1.  The floating-point types
         1.  expr_floating
         2.  expr_nan_of
             expr_is_nan_of
*/

#ifndef DJINTERP_MATH_EXPR_EXPR_COMMON_HPP
#define DJINTERP_MATH_EXPR_EXPR_COMMON_HPP 1

// djinterp
#include "../../../../cpp/djinterp.hpp" // framework root

#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// std
#include <cmath>        // std::isnan
#include <cstddef>      // std::size_t
#include <limits>       // std::numeric_limits
#include <string>       // std::string
#include <type_traits>  // std::is_same
// djinterp
#include "../../../../cpp/functional/result.hpp" // result, ok, err
#include "../math_common.hpp"                 // NS_MATH
#include "./expr_common_options.hpp"          // expr_syntax, expr_context


NS_DJINTERP
NS_MATH


//==============================================================================
// 1.  ERRORS
//==============================================================================
// A step that can fail returns its answer or an expr_error. The statuses are
// those the steps' contracts name; each is marked with the step that first
// gives it, and a later step may add its own.

// 1.1    The error
//------------------------------------------------------------------------------
// 1.1.1
// expr_status
//   enum: what went wrong in a step of the language.
enum class expr_status
{
    not_yet            = 1,   // the step that fills this one has not come
                              // yet (2a; gone once Phase 4 is done)
    bad_character      = 2,   // a character no token begins with (2b)
    unexpected_token   = 3,   // a token where none of its kind may stand
                              // (2b)
    missing_operand    = 4,   // the text ends, or a bracket closes, where
                              // an operand must stand; a term made by
                              // default, with none (2b)
    unbalanced         = 5,   // a bracket never closed, or closed but never
                              // opened (2b)
    unbound_variable   = 6,   // a variable the bindings give no value (2b)
    unknown_name       = 7,   // an operator of no kind the language has
                              // (2b); a function or a constant neither
                              // table has (2c)
    wrong_arity        = 8,   // an operator applied to a number of
                              // operands it does not take (2b); a call to
                              // a number of arguments its function does
                              // not take (2c); a branch of piecewise, in
                              // the text, to a number it does not take
                              // (2d)
    bad_shape          = 9,   // a matrix whose rows differ in length, or a
                              // shape an operation does not take (3a)
    not_differentiable = 10,  // a function with no rule for its derivative,
                              // or of the reals of a variable not known
                              // real (4a)
    no_convergence     = 11,  // a numeric method stopped at its limit
                              // without converging (4b, 4c)
    no_closed_form     = 12,  // an antiderivative the table of elementary
                              // forms does not give (4d); a limit the rules
                              // do not know (4c)
    bad_binding        = 13,  // a call that binds a variable, whose second
                              // argument is none, or a limit whose side is
                              // none (4c)
    not_expanded       = 14,  // a Taylor polynomial's call, which a fold
                              // meets only once expr_expand has written it
                              // out (4c)
    bad_bound          = 15,  // a bound of a sum, a product or a series that
                              // is no whole number, or a point of a limit
                              // that is not real, where a call's failure is
                              // asked for as an error (4c)
    too_many_terms     = 16,  // a sum or a product of more terms than the
                              // context allows, where it is asked for so
                              // (4c)
    no_memory          = 101  // memory ran out, where an expr_memory_reserve
                              // kept some back (memory_reserve.hpp); C's
                              // number for it
};

// 1.1.2
// expr_no_offset
//   constant: the offset of an error that has no place in a text.
D_CONSTEXPR_VAR std::size_t expr_no_offset = static_cast<std::size_t>(-1);

// 1.1.3
// expr_error
//   struct: what went wrong in a step: its status; the offset, in characters,
// of the place in the text where it went wrong, or expr_no_offset where it
// has none; and a message in words. Two errors are equal when all three are.
struct expr_error
{
    expr_status status;
    std::size_t offset;
    std::string message;

    // a not_yet error with no place and no message.
    expr_error()
        : status(expr_status::not_yet),
          offset(expr_no_offset),
          message()
    {}

    expr_error(
        expr_status        _status,
        std::size_t        _offset,
        const std::string& _message
    )
        : status(_status),
          offset(_offset),
          message(_message)
    {}
};

// operator==, operator!= (expr_error)
//   function: two errors are equal when their statuses, offsets and messages
// are.
inline bool
operator==(
    const expr_error& _a,
    const expr_error& _b
)
{
    return ( (_a.status == _b.status)  &&
             (_a.offset == _b.offset)  &&
             (_a.message == _b.message) );
}

inline bool
operator!=(
    const expr_error& _a,
    const expr_error& _b
)
{
    return !(_a == _b);
}

// 1.2    The answer of a step
//------------------------------------------------------------------------------
// 1.2.1
// expr_result
//   type: what a step that can fail returns: its answer, or an expr_error.
template<typename Type>
using expr_result = DResult<Type, expr_error>;

// 1.2.2
// expr_not_yet
//   function: the answer of a step not filled yet: the error not_yet, with
// no place, and a message naming the step, as "expr_parse: not yet (step 14,
// 2b)"; expr_not_yet_error is the error alone. Each stub of math/expr/ gives
// it, and each goes with its step.
NS_INTERNAL

    inline expr_error
    expr_not_yet_error(
        const char* _what
    )
    {
        return expr_error(expr_status::not_yet,
                          expr_no_offset,
                          _what);
    }

    template<typename Type>
    D_NODISCARD expr_result<Type>
    expr_not_yet(
        const char* _what
    )
    {
        return err<Type, expr_error>(expr_not_yet_error(_what));
    }

NS_END  // internal


//==============================================================================
// 2.  TYPES
//==============================================================================

// 2.1    The floating-point types
//------------------------------------------------------------------------------
// 2.1.1
// expr_floating
//   trait: whether Type is one a typed fold computes in: float, double or
// long double, the C core's three. Each typed entry asserts it.
NS_INTERNAL

    template<typename Type>
    struct expr_floating
    {
        static const bool value =
            ( (std::is_same<Type, float>::value)   ||
              (std::is_same<Type, double>::value)  ||
              (std::is_same<Type, long double>::value) );
    };

    // 2.1.2
    // expr_nan_of, expr_is_nan_of
    //   struct and function: a NaN of Type, and whether a number of Type is
    // one; a complex number's are arithmetic.hpp's, a pair's pair.hpp's.
    template<typename Type>
    struct expr_nan_of
    {
        static Type
        make() D_NOEXCEPT
        {
            return std::numeric_limits<Type>::quiet_NaN();
        }
    };

    template<typename Type>
    bool
    expr_is_nan_of(
        Type _x
    )
    {
        return std::isnan(_x);
    }

NS_END  // internal

NS_END  // math
NS_END  // djinterp

#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER


#endif  // DJINTERP_MATH_EXPR_EXPR_COMMON_HPP
