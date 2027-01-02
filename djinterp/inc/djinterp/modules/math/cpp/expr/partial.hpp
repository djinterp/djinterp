/*******************************************************************************
* djinterp [math]                                                    partial.hpp
*
* The partial derivatives of the standard functions: for each function of the
* table whose derivative is a sum of partial derivatives times its arguments'
* (the chain rule), the derivative of f(a1, ..., an) by its argument ai, a
* term in the argument terms. The function table puts each in its entry's
* slot (function_table.hpp), and the derivative asks it (derivative.hpp).
*   THE RULES are SymPy's forms, in the language's terms: of sqrt(t)
* 1 / (2 * sqrt(t)); of cbrt(t) 1 / (3 * cbrt(t) ^ 2); of sin, cos and tan
* cos(t), -sin(t) and 1 + tan(t) ^ 2; of asin, acos and atan
* 1 / sqrt(1 - t ^ 2), -(1 / sqrt(1 - t ^ 2)) and 1 / (1 + t ^ 2); of sinh,
* cosh and tanh cosh(t), sinh(t) and 1 - tanh(t) ^ 2; of asinh, acosh and
* atanh 1 / sqrt(t ^ 2 + 1), 1 / (sqrt(t - 1) * sqrt(t + 1)) and
* 1 / (1 - t ^ 2); of exp, exp2 and expm1 exp(t), exp2(t) * log(2) and
* exp(t); of log, log2, log10 and log1p 1 / t, 1 / (t * log(2)),
* 1 / (t * log(10)) and 1 / (1 + t); of pow(a, b) b * pow(a, b - 1) and
* pow(a, b) * log(a); of complex(x, y) 1 and im. Each holds of complex
* arguments, off a branch cut.
*   THE RULES OF THE REALS hold where each argument is real, which the
* derivative asks of its terms first (S274): of abs(t) sign(t); of floor,
* ceil, round, trunc, sign, imag and arg 0, as each is constant between its
* jumps; of real and conj 1; of atan2(y, x) x / (x ^ 2 + y ^ 2) and
* -(y / (x ^ 2 + y ^ 2)); of hypot(x, y) x / hypot(x, y) and
* y / hypot(x, y); of fmod(a, b), remainder(a, b) and the operator's
* a mod b 1 and (f - a) / b, f the function's own value, as f = a - n * b
* with n constant between its jumps.
*   NONE. factorial has no rule, as the language has no gamma; min, max,
* piecewise, linear algebra's functions and the quaternions' have none here,
* and the derivative gives them rules of their own, or not_differentiable
* (derivative.hpp).
*   STEPS. Step 25 (4a), its third part, made this header.
*
* HOW TO USE
* ----------
*   Reached through function_table.hpp: each standard entry's partial slot
* holds expr_partial_rule<Fn>, or null where expr_has_partial(Fn) is false.
* A rule is given the call's arguments and the index of one; it answers the
* term, or not_differentiable where the index is past the arguments.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. With D_CFG_MATH_EXPR_COMPILED 1
* (cfg_expr.h) it is the language's own source's alone, and empty for a program.
* It compiles from C++11, as the run-time language does, and is empty below it.
*
*
* requires:  C++11 <--> C++26
* path:      /inc/djinterp/modules/math/cpp/expr/partial.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.20
*                                                            revised: 2026.12.23
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  THE PARTIAL DERIVATIVES
    -----------------------
    1.  Their terms
         1.  expr_partial_number
             expr_partial_call
         2.  expr_partial_apply
    2.  The rules
         1.  expr_has_partial
         2.  expr_partial_of_one
         3.  expr_partial_of_two
         4.  expr_partial_rule
*/

#ifndef DJINTERP_MATH_EXPR_PARTIAL_HPP
#define DJINTERP_MATH_EXPR_PARTIAL_HPP 1

// djinterp
#include "../../../../cpp/djinterp.hpp"      // framework root
#include "../../config/cpp/expr/cfg_expr.h"  // D_INTERNAL_MATH_EXPR_DEFINED

#if ( (D_ENV_LANG_IS_CPP11_OR_HIGHER) && (D_INTERNAL_MATH_EXPR_DEFINED) )

// std
#include <cstddef>  // std::size_t
#include <string>   // std::string
#include <vector>   // std::vector
// djinterp
#include "../math_common.hpp"  // NS_MATH
#include "../value.hpp"        // value
#include "./arithmetic.hpp"    // expr_fn
#include "./expr_common.hpp"   // expr_result
#include "./operator.hpp"      // expr_op_kind
#include "./term.hpp"          // expr_term


NS_DJINTERP
NS_MATH


//==============================================================================
// 1.  THE PARTIAL DERIVATIVES
//==============================================================================

// 1.1    Their terms
//------------------------------------------------------------------------------
NS_INTERNAL

    // 1.1.1
    // expr_partial_number, expr_partial_call
    //   functions: the exact number _n; a call of _name on _argument, or on
    // _first and _second.
    inline expr_term
    expr_partial_number(
        long _n
    )
    {
        return expr_number(value(_n));
    }

    inline expr_term
    expr_partial_call(
        const char*      _name,
        const expr_term& _argument
    )
    {
        return expr_call(_name,
                         std::vector<expr_term>(1, _argument));
    }

    inline expr_term
    expr_partial_call(
        const char*      _name,
        const expr_term& _first,
        const expr_term& _second
    )
    {
        std::vector<expr_term> arguments;

        arguments.push_back(_first);
        arguments.push_back(_second);

        return expr_call(_name,
                         arguments);
    }

    // 1.1.2
    // expr_partial_apply
    //   functions: the operator _kind applied to _operand, or to _left and
    // _right.
    inline expr_term
    expr_partial_apply(
        expr_op_kind     _kind,
        const expr_term& _operand
    )
    {
        return expr_application(expr_op(_kind),
                                _operand);
    }

    inline expr_term
    expr_partial_apply(
        expr_op_kind     _kind,
        const expr_term& _left,
        const expr_term& _right
    )
    {
        return expr_application(expr_op(_kind),
                                _left,
                                _right);
    }

NS_END  // internal

// 1.2    The rules
//------------------------------------------------------------------------------
NS_INTERNAL

    // 1.2.1
    // expr_has_partial
    //   function: whether the standard function _fn has a rule here: every
    // one but factorial, min and max.
    D_CONSTEXPR inline bool
    expr_has_partial(
        expr_fn _fn
    ) D_NOEXCEPT
    {
        return ( (_fn != expr_fn::factorial)  &&
                 (_fn != expr_fn::min)        &&
                 (_fn != expr_fn::max) );
    }

    // 1.2.2
    // expr_partial_of_one
    //   function: the derivative of _fn(t), a function of one argument, by
    // t: the banner's rules.
    inline expr_term
    expr_partial_of_one(
        expr_fn          _fn,
        const expr_term& _t
    )
    {
        const expr_op_kind add = expr_op_kind::add;
        const expr_op_kind sub = expr_op_kind::sub;
        const expr_op_kind mul = expr_op_kind::mul;
        const expr_op_kind div = expr_op_kind::div;
        const expr_op_kind pow = expr_op_kind::pow;
        const expr_op_kind neg = expr_op_kind::neg;
        const expr_term    one = expr_partial_number(1);
        const expr_term    two = expr_partial_number(2);
        const expr_term    t_2 = expr_partial_apply(pow, _t, two);

        switch (_fn)
        {
            case expr_fn::sqrt:
                return expr_partial_apply(
                    div,
                    one,
                    expr_partial_apply(mul,
                                       two,
                                       expr_partial_call("sqrt", _t)));
            case expr_fn::cbrt:
                return expr_partial_apply(
                    div,
                    one,
                    expr_partial_apply(
                        mul,
                        expr_partial_number(3),
                        expr_partial_apply(pow,
                                           expr_partial_call("cbrt", _t),
                                           two)));
            case expr_fn::sin:
                return expr_partial_call("cos", _t);
            case expr_fn::cos:
                return expr_partial_apply(neg,
                                          expr_partial_call("sin", _t));
            case expr_fn::tan:
                return expr_partial_apply(
                    add,
                    one,
                    expr_partial_apply(pow,
                                       expr_partial_call("tan", _t),
                                       two));
            case expr_fn::asin:
                return expr_partial_apply(
                    div,
                    one,
                    expr_partial_call("sqrt",
                                      expr_partial_apply(sub, one, t_2)));
            case expr_fn::acos:
                return expr_partial_apply(
                    neg,
                    expr_partial_apply(
                        div,
                        one,
                        expr_partial_call("sqrt",
                                          expr_partial_apply(sub,
                                                             one,
                                                             t_2))));
            case expr_fn::atan:
                return expr_partial_apply(div,
                                          one,
                                          expr_partial_apply(add, one, t_2));
            case expr_fn::sinh:
                return expr_partial_call("cosh", _t);
            case expr_fn::cosh:
                return expr_partial_call("sinh", _t);
            case expr_fn::tanh:
                return expr_partial_apply(
                    sub,
                    one,
                    expr_partial_apply(pow,
                                       expr_partial_call("tanh", _t),
                                       two));
            case expr_fn::asinh:
                return expr_partial_apply(
                    div,
                    one,
                    expr_partial_call("sqrt",
                                      expr_partial_apply(add, t_2, one)));
            case expr_fn::acosh:
                return expr_partial_apply(
                    div,
                    one,
                    expr_partial_apply(
                        mul,
                        expr_partial_call("sqrt",
                                          expr_partial_apply(sub, _t, one)),
                        expr_partial_call("sqrt",
                                          expr_partial_apply(add,
                                                             _t,
                                                             one))));
            case expr_fn::atanh:
                return expr_partial_apply(div,
                                          one,
                                          expr_partial_apply(sub, one, t_2));
            case expr_fn::exp:
            case expr_fn::expm1:
                return expr_partial_call("exp", _t);
            case expr_fn::exp2:
                return expr_partial_apply(
                    mul,
                    expr_partial_call("exp2", _t),
                    expr_partial_call("log", two));
            case expr_fn::log:
                return expr_partial_apply(div,
                                          one,
                                          _t);
            case expr_fn::log2:
                return expr_partial_apply(
                    div,
                    one,
                    expr_partial_apply(mul,
                                       _t,
                                       expr_partial_call("log", two)));
            case expr_fn::log10:
                return expr_partial_apply(
                    div,
                    one,
                    expr_partial_apply(
                        mul,
                        _t,
                        expr_partial_call("log",
                                          expr_partial_number(10))));
            case expr_fn::log1p:
                return expr_partial_apply(div,
                                          one,
                                          expr_partial_apply(add, one, _t));
            case expr_fn::abs:
                return expr_partial_call("sign", _t);
            case expr_fn::real:
            case expr_fn::conj:
                return one;
            default:
                // floor, ceil, round, trunc, sign, imag, arg: constant
                // between their jumps
                return expr_partial_number(0);
        }
    }

    // 1.2.3
    // expr_partial_of_two
    //   function: the derivative of _fn(a, b), a function of two arguments,
    // by a where _index is 0 and by b where it is 1: the banner's rules.
    inline expr_term
    expr_partial_of_two(
        expr_fn          _fn,
        const expr_term& _a,
        const expr_term& _b,
        std::size_t      _index
    )
    {
        const expr_op_kind add = expr_op_kind::add;
        const expr_op_kind sub = expr_op_kind::sub;
        const expr_op_kind mul = expr_op_kind::mul;
        const expr_op_kind div = expr_op_kind::div;
        const expr_op_kind pow = expr_op_kind::pow;
        const expr_op_kind neg = expr_op_kind::neg;
        const expr_term    one = expr_partial_number(1);
        const expr_term    two = expr_partial_number(2);

        switch (_fn)
        {
            case expr_fn::atan2:
            {
                // atan2(y, x): y is _a, x is _b
                const expr_term squares =
                    expr_partial_apply(add,
                                       expr_partial_apply(pow, _b, two),
                                       expr_partial_apply(pow, _a, two));

                return ( (_index == 0)
                             ? expr_partial_apply(div, _b, squares)
                             : expr_partial_apply(
                                   neg,
                                   expr_partial_apply(div, _a, squares)) );
            }
            case expr_fn::hypot:
                return expr_partial_apply(
                    div,
                    ( (_index == 0) ? _a
                                    : _b ),
                    expr_partial_call("hypot", _a, _b));
            case expr_fn::pow:
                return ( (_index == 0)
                             ? expr_partial_apply(
                                   mul,
                                   _b,
                                   expr_partial_call(
                                       "pow",
                                       _a,
                                       expr_partial_apply(sub, _b, one)))
                             : expr_partial_apply(
                                   mul,
                                   expr_partial_call("pow", _a, _b),
                                   expr_partial_call("log", _a)) );
            case expr_fn::fmod:
            case expr_fn::remainder:
            case expr_fn::mod:
            {
                // f(a, b) = a - n * b, n constant between its jumps
                const expr_term value_of =
                    ( (_fn == expr_fn::mod)
                          ? expr_partial_apply(expr_op_kind::mod, _a, _b)
                          : expr_partial_call( (_fn == expr_fn::fmod)
                                                   ? "fmod"
                                                   : "remainder",
                                               _a,
                                               _b) );

                return ( (_index == 0)
                             ? one
                             : expr_partial_apply(
                                   div,
                                   expr_partial_apply(sub, value_of, _a),
                                   _b) );
            }
            default:
                // complex(x, y) = x + y im
                return ( (_index == 0) ? one
                                       : expr_constant("im") );
        }
    }

    // 1.2.4
    // expr_partial_rule
    //   function: the partial derivative of the standard function Fn by its
    // argument _index, a term in _arguments; not_differentiable where
    // _index is past them, or Fn takes another number of arguments than
    // _arguments holds. The function table's slot holds its address.
    template<expr_fn Fn>
    expr_result<expr_term>
    expr_partial_rule(
        const std::vector<expr_term>& _arguments,
        std::size_t                   _index
    )
    {
        const bool two = ( (Fn == expr_fn::atan2)      ||
                           (Fn == expr_fn::hypot)      ||
                           (Fn == expr_fn::pow)        ||
                           (Fn == expr_fn::fmod)       ||
                           (Fn == expr_fn::remainder)  ||
                           (Fn == expr_fn::mod)        ||
                           (Fn == expr_fn::complex) );

        // an argument it has
        if ( (!expr_has_partial(Fn))                     ||
             (_arguments.size() != ( (two) ? 2u : 1u ))  ||
             (_index >= _arguments.size()) )
        {
            return err<expr_term, expr_error>(
                expr_error(expr_status::not_differentiable,
                           expr_no_offset,
                           "no partial derivative by argument " +
                               std::to_string(_index + 1) + " of " +
                               std::to_string(_arguments.size())));
        }

        return ok<expr_term, expr_error>(
            (two) ? expr_partial_of_two(Fn,
                                        _arguments[0],
                                        _arguments[1],
                                        _index)
                  : expr_partial_of_one(Fn,
                                        _arguments[0]));
    }

NS_END  // internal

NS_END  // math
NS_END  // djinterp

#endif  // C++11, where the language is defined


#endif  // DJINTERP_MATH_EXPR_PARTIAL_HPP
