/*******************************************************************************
* djinterp [math]                                              taylor_method.hpp
*
* A Taylor polynomial's coefficients as numbers of a type, with no derivative
* taken: the term computed once, at a point, in truncated power series.
*   HOW. Each part of the term is its series about the point, c0 + c1 h + ... +
* cn h^n, in a working type: a sum's the sum; a product's Cauchy's; a
* quotient's, an exponential's, a logarithm's, a power's, the circular and the
* hyperbolic functions' by the recurrences their differential equations give;
* and the inverse functions' by their derivatives', integrated. So n
* coefficients cost some n^2 operations a part, where n derivatives of a term
* may grow without end, and each is as near as the working type has it: pairs
* of doubles by default (pair.hpp), rounded once; long double where a part has
* no value in pairs.
*   WHERE THERE ARE NONE. not_differentiable, as expr_derivative's are: a pole
* or a branch point at the point, abs and sign of 0, a rounding at one of its
* steps, min and max of two equal arguments, a condition of piecewise that
* changes there, or a function with no derivative there. A term's first error
* is a fold's.
*   STEPS. Step 27 (4c), its fourth part, by the owner's note of 2026.12.22 on
* S715, made this header.
*
* HOW TO USE
* ----------
*   Reached through expr.hpp: math::parse("exp(x)").taylor_coefficients
* <double>("x", 0, 10) is the first eleven, a std::vector<double>.
*
* OPTIONS
* -------
*   expr_taylor_options (summation_options.hpp): precision, what they are
* computed in.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. With D_CFG_MATH_EXPR_COMPILED 1
* (cfg_expr.h) it is the language's own source's alone, and empty for a program.
* It compiles from C++11, as the run-time language does, and is empty below it.
*
*
* requires:  C++11 <--> C++26
* path:      /inc/djinterp/modules/math/cpp/expr/taylor_method.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.22
*                                                            revised: 2026.12.23
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  TRUNCATED POWER SERIES
    ----------------------
    1.  expr_jet
    2.  expr_jet_arithmetic
2.  A TERM'S SERIES
    ---------------
    1.  expr_jet_solver
    2.  expr_jet_coefficients
*/

#ifndef DJINTERP_MATH_EXPR_TAYLOR_METHOD_HPP
#define DJINTERP_MATH_EXPR_TAYLOR_METHOD_HPP 1

// djinterp
#include "../../../../cpp/djinterp.hpp"      // framework root
#include "../../config/cpp/expr/cfg_expr.h"  // D_INTERNAL_MATH_EXPR_DEFINED

#if ( (D_ENV_LANG_IS_CPP11_OR_HIGHER) && (D_INTERNAL_MATH_EXPR_DEFINED) )

// std
#include <cstddef>  // std::size_t
#include <memory>   // std::shared_ptr
#include <string>   // std::string
#include <vector>   // std::vector
// djinterp
#include "../../c/core/math_common.h"  // dj_math_imax, dj_math_umax
#include "../math_common.hpp"          // NS_MATH
#include "../value.hpp"                // value
#include "./binder.hpp"                // expr_bound_of, expr_holds_variable
#include "./evaluate.hpp"              // expr_bindings, expr_unfolded_error
#include "./expr_common.hpp"           // expr_result, expr_error
#include "./function_table.hpp"        // expr_standard_functions
#include "./operator.hpp"              // expr_op, expr_op_kind
#include "./pair.hpp"                  // expr_pair, expr_work
#include "./program.hpp"               // expr_program_of
#include "./summation_method.hpp"      // expr_index_in
#include "./summation_options.hpp"     // expr_taylor_options
#include "./term.hpp"                  // expr_term


NS_DJINTERP
NS_MATH
NS_INTERNAL


//==============================================================================
// 1.  TRUNCATED POWER SERIES
//==============================================================================

    // 1.1
    // expr_jet<Work>
    //   type: a series about a point, its coefficients from that of h^0 up, all
    // of one length.
    template<typename Work>
    struct expr_jet
    {
        typedef std::vector<Work> type;
    };

    // 1.2
    // expr_jet_arithmetic<Work>
    //   struct: the arithmetic of such series, each of _a's length; what a
    // divisor or a base begins with is not 0, which the caller sees to.
    template<typename Work>
    struct expr_jet_arithmetic
    {
        typedef typename expr_jet<Work>::type jet;

        static Work
        whole(
            std::size_t _k
        )
        {
            return expr_work<Work>::of_index(static_cast<dj_math_imax>(_k));
        }

        // constant
        //   _x, of _n coefficients.
        static jet
        constant(
            const Work& _x,
            std::size_t _n
        )
        {
            jet made(_n, Work(0.0));

            made[0] = _x;

            return made;
        }

        static bool
        is_constant(
            const jet& _a
        )
        {
            for (std::size_t k = 1; k < _a.size(); ++k)
            {
                if (_a[k] != Work(0.0))
                {
                    return false;
                }
            }

            return true;
        }

        // plus, scaled, times, over
        //   _a + _by _b; _by _a; _a _b; and _a / _b.
        static jet
        plus(
            jet         _a,
            const jet&  _b,
            const Work& _by
        )
        {
            for (std::size_t k = 0; k < _a.size(); ++k)
            {
                _a[k] = _a[k] + (_by * _b[k]);
            }

            return _a;
        }

        static jet
        scaled(
            jet         _a,
            const Work& _by
        )
        {
            for (std::size_t k = 0; k < _a.size(); ++k)
            {
                _a[k] = _a[k] * _by;
            }

            return _a;
        }

        static jet
        times(
            const jet& _a,
            const jet& _b
        )
        {
            jet product(_a.size(), Work(0.0));

            for (std::size_t k = 0; k < _a.size(); ++k)
            {
                for (std::size_t j = 0; j <= k; ++j)
                {
                    product[k] = product[k] + (_a[j] * _b[k - j]);
                }
            }

            return product;
        }

        static jet
        over(
            const jet& _a,
            const jet& _b
        )
        {
            jet quotient(_a.size(), Work(0.0));

            for (std::size_t k = 0; k < _a.size(); ++k)
            {
                Work rest = _a[k];

                for (std::size_t j = 1; j <= k; ++j)
                {
                    rest = rest - (_b[j] * quotient[k - j]);
                }

                quotient[k] = rest / _b[0];
            }

            return quotient;
        }

        // integral
        //   the series whose derivative is _a' _by, _first its first.
        static jet
        integral(
            const jet&  _a,
            const jet&  _by,
            const Work& _first
        )
        {
            jet made(_a.size(), Work(0.0));

            made[0] = _first;

            for (std::size_t k = 1; k < _a.size(); ++k)
            {
                Work sum(0.0);

                for (std::size_t j = 1; j <= k; ++j)
                {
                    sum = sum + (whole(j) * _a[j] * _by[k - j]);
                }

                made[k] = sum / whole(k);
            }

            return made;
        }

        // exponential
        //   e to _a, _first its first.
        static jet
        exponential(
            const jet&  _a,
            const Work& _first
        )
        {
            jet made(_a.size(), Work(0.0));

            made[0] = _first;

            for (std::size_t k = 1; k < _a.size(); ++k)
            {
                Work sum(0.0);

                for (std::size_t j = 1; j <= k; ++j)
                {
                    sum = sum + (whole(j) * _a[j] * made[k - j]);
                }

                made[k] = sum / whole(k);
            }

            return made;
        }

        // power
        //   _a to the constant power _r, _first its first; _a's first not 0.
        static jet
        power(
            const jet&  _a,
            const Work& _r,
            const Work& _first
        )
        {
            jet made(_a.size(), Work(0.0));

            made[0] = _first;

            for (std::size_t k = 1; k < _a.size(); ++k)
            {
                Work sum(0.0);

                for (std::size_t j = 1; j <= k; ++j)
                {
                    sum = sum + ( ((_r * whole(j)) - whole(k - j)) *
                                  _a[j] * made[k - j] );
                }

                made[k] = sum / (whole(k) * _a[0]);
            }

            return made;
        }

        // circular
        //   the sine and the cosine of _a, or with _way 1 the hyperbolic ones,
        // of the firsts _sine and _cosine hold; the cosine's derivative _way
        // times the sine.
        static void
        circular(
            const jet& _a,
            double     _way,
            jet&       _sine,
            jet&       _cosine
        )
        {
            for (std::size_t k = 1; k < _a.size(); ++k)
            {
                Work up(0.0);
                Work down(0.0);

                for (std::size_t j = 1; j <= k; ++j)
                {
                    const Work slope = whole(j) * _a[j];

                    up   = up + (slope * _cosine[k - j]);
                    down = down + (slope * _sine[k - j]);
                }

                _sine[k]   = up / whole(k);
                _cosine[k] = (Work(_way) * down) / whole(k);
            }

            return;
        }

        // tangent
        //   the tangent of _a, whose derivative is a' (1 + t^2), or with _way
        // -1 the hyperbolic one's, a' (1 - t^2); _first its first.
        static jet
        tangent(
            const jet&  _a,
            double      _way,
            const Work& _first
        )
        {
            const std::size_t n = _a.size();
            jet               made(n, Work(0.0));
            jet               slope(n, Work(0.0));

            made[0]  = _first;
            slope[0] = Work(1.0) + (Work(_way) * _first * _first);

            for (std::size_t k = 1; k < n; ++k)
            {
                Work sum(0.0);
                Work square(0.0);

                for (std::size_t j = 1; j <= k; ++j)
                {
                    sum = sum + (whole(j) * _a[j] * slope[k - j]);
                }

                made[k] = sum / whole(k);

                for (std::size_t j = 0; j <= k; ++j)
                {
                    square = square + (made[j] * made[k - j]);
                }

                slope[k] = Work(_way) * square;
            }

            return made;
        }
    };


//==============================================================================
// 2.  A TERM'S SERIES
//==============================================================================

    // 2.1
    // expr_jet_solver<Work>
    //   class: a term's series about a point, computed in Work: _variable's is
    // the point and h, every other variable's the constant _bindings give it.
    // failed says it has none, and error why.
    template<typename Work>
    class expr_jet_solver
    {
    public:
        typedef expr_work<Work>               work;
        typedef expr_jet_arithmetic<Work>     arithmetic;
        typedef typename arithmetic::jet      jet;

        bool       failed;
        expr_error error;

        expr_jet_solver(
            const std::string&   _variable,
            const Work&          _point,
            std::size_t          _length,
            const expr_bindings& _bindings
        )
            : failed(false),
              error(),
              m_variable(_variable),
              m_point(_point),
              m_length(_length),
              m_bindings(_bindings)
        {}

        // of
        //   _term's series.
        jet
        of(
            const expr_term& _term
        )
        {
            // no part of it: its value
            if (!expr_holds_variable(_term, m_variable))
            {
                return constant_of(_term);
            }

            if (!expr_is_application(_term))
            {
                jet made = arithmetic::constant(m_point, m_length);

                if (m_length > 1)
                {
                    made[1] = Work(1.0);
                }

                return made;
            }

            const expr_op&                op       = expr_op_of(_term);
            const std::vector<expr_term>& operands = expr_operands_of(_term);

            if (expr_binding_of(op) != expr_binding::none)
            {
                return folded(_term);
            }

            if ( (op.kind == expr_op_kind::call) &&
                 (op.function == "piecewise") )
            {
                return branch(operands);
            }

            std::vector<jet> x;

            for (std::size_t i = 0; ( (!failed) &&
                                      (i < operands.size()) ); ++i)
            {
                x.push_back(of(operands[i]));
            }

            return ( (failed) ? none() : applied(op, x) );
        }

    private:
        jet
        none() const
        {
            return arithmetic::constant(Work(0.0), m_length);
        }

        // fail
        //   no series: _what has none at the point.
        jet
        fail(
            const std::string& _what
        )
        {
            if (!failed)
            {
                failed = true;
                error  = expr_error(expr_status::not_differentiable,
                                    expr_no_offset,
                                    _what + " has no Taylor polynomial at "
                                            "the point");
            }

            return none();
        }

        // constant_of
        //   the value of _term, which does not read the variable.
        jet
        constant_of(
            const expr_term& _term
        )
        {
            typedef expr_program_ops<Work> ops;

            std::vector<std::string> names;

            expr_read_variables(_term, names);

            const std::shared_ptr<const expr_program<Work> > program =
                expr_program_of<Work>(_term, names);
            expr_operands<Work>                              slots(
                names.size() + 1);

            if (!program)
            {
                return fail("a part of the term");
            }

            for (std::size_t i = 0; i < names.size(); ++i)
            {
                const value* given = m_bindings.find(names[i]);

                slots[i] = ( (given == D_NULLPTR) ? ops::typed::nan()
                                                  : ops::typed::bound(
                                                        *given) );
            }

            return arithmetic::constant(
                expr_bound_function<Work>::run(*program, slots.data(),
                                               expr_context(), D_NULLPTR),
                m_length);
        }

        // first
        //   the table's function _name at _x, and at _y where it takes two.
        static Work
        first(
            const char* _name,
            const Work& _x,
            const Work& _y = Work(0.0)
        )
        {
            const expr_function* of   = expr_standard_functions().find(_name);
            const Work           x[2] = { _x, _y };

            return expr_evaluator_in<Work>(*of)(x, of->min_arity,
                                                expr_context());
        }

        // applied
        //   an operator, or a function, of the series _x.
        jet
        applied(
            const expr_op&          _op,
            const std::vector<jet>& _x
        )
        {
            // by kind
            switch (_op.kind)
            {
                case expr_op_kind::add:
                    return arithmetic::plus(_x[0], _x[1], Work(1.0));
                case expr_op_kind::sub:
                    return arithmetic::plus(_x[0], _x[1], Work(-1.0));
                case expr_op_kind::mul:
                    return arithmetic::times(_x[0], _x[1]);
                case expr_op_kind::div:
                    return over(_x[0], _x[1]);
                case expr_op_kind::pow:
                    return raised(_x[0], _x[1]);
                case expr_op_kind::mod:
                    return rest_of("floor", _x[0], _x[1]);
                case expr_op_kind::neg:
                    return arithmetic::scaled(_x[0], Work(-1.0));
                case expr_op_kind::pos:
                case expr_op_kind::transpose:
                    return _x[0];
                case expr_op_kind::call:
                    return ( (_x.size() == 1)
                                 ? of_one(_op.function, _x[0])
                                 : of_more(_op.function, _x) );
                default:
                    break;
            }

            return fail("an operator of the term");
        }

        jet
        over(
            const jet& _a,
            const jet& _b
        )
        {
            return ( (_b[0] == Work(0.0)) ? fail("a quotient, by 0,")
                                          : arithmetic::over(_a, _b) );
        }

        // raised
        //   _a ^ _b: a whole power from 0 of any _a; a constant one of one not
        // 0; and any other as e to _b log(_a), of an _a above 0.
        jet
        raised(
            const jet& _a,
            const jet& _b
        )
        {
            dj_math_imax n = 0;

            if (arithmetic::is_constant(_b))
            {
                if ( (expr_index_in(_b[0], n)) && (n >= 0) && (n <= 64) )
                {
                    jet made = arithmetic::constant(Work(1.0), m_length);

                    for (dj_math_imax i = 0; i < n; ++i)
                    {
                        made = arithmetic::times(made, _a);
                    }

                    return made;
                }

                // of a number below 0 a whole one alone is real
                return ( ( (_a[0] == Work(0.0)) ||
                           ( (_a[0] < Work(0.0)) &&
                             (!expr_index_in(_b[0], n)) ) )
                             ? fail("a power of 0, or below it,")
                             : arithmetic::power(_a, _b[0],
                                                 first("pow", _a[0],
                                                       _b[0])) );
            }

            if (!(_a[0] > Work(0.0)))
            {
                return fail("a power of 0, or below it,");
            }

            return arithmetic::exponential(
                arithmetic::times(_b, of_one("log", _a)),
                first("pow", _a[0], _b[0]));
        }

        // rest_of
        //   _a less _b times their quotient's rounding, _name's, between two of
        // its steps.
        jet
        rest_of(
            const char* _name,
            const jet&  _a,
            const jet&  _b
        )
        {
            const Work of    = ( (_b[0] == Work(0.0)) ? Work(0.0)
                                                      : _a[0] / _b[0] );
            const Work moved = ( (std::string(_name) == "nearest")
                                     ? of + Work(0.5)
                                     : of );
            const Work at    = first( (std::string(_name) == "nearest")
                                          ? "floor"
                                          : _name,
                                      moved);

            return ( ( (_b[0] == Work(0.0)) || (at == moved) )
                         ? fail("a remainder")
                         : arithmetic::plus(_a, _b, Work(0.0) - at) );
        }

        // root
        //   _by + _way _a^2, to the power _r.
        jet
        root(
            const jet& _a,
            double     _by,
            double     _way,
            double     _r
        )
        {
            jet square = arithmetic::scaled(arithmetic::times(_a, _a),
                                            Work(_way));

            square[0] = square[0] + Work(_by);

            return ( (square[0] > Work(0.0))
                         ? arithmetic::power(square, Work(_r),
                                             first("pow", square[0],
                                                   Work(_r)))
                         : fail("an inverse function") );
        }

        // of_one
        //   a function of one argument.
        jet
        of_one(
            const std::string& _name,
            const jet&         _a
        )
        {
            const char* const name = _name.c_str();
            const Work&       x    = _a[0];
            const jet         one  = arithmetic::constant(Work(1.0),
                                                          m_length);

            // the exponentials
            if ( (_name == "exp")   ||
                 (_name == "exp2")  ||
                 (_name == "expm1") )
            {
                jet made = arithmetic::exponential(
                    ( (_name == "exp2")
                          ? arithmetic::scaled(_a, first("log", Work(2.0)))
                          : _a ),
                    first( (_name == "exp2") ? "exp2" : "exp", x));

                made[0] = first(name, x);

                return made;
            }

            // the logarithms: a' / a
            if ( (_name == "log")    ||
                 (_name == "log2")   ||
                 (_name == "log10")  ||
                 (_name == "log1p") )
            {
                jet inside = _a;

                inside[0] = ( (_name == "log1p") ? x + Work(1.0) : x );

                if (!(inside[0] > Work(0.0)))
                {
                    return fail(_name + " of 0, or below it,");
                }

                jet by = arithmetic::over(one, inside);

                if ( (_name == "log2") || (_name == "log10") )
                {
                    by = arithmetic::scaled(
                        by,
                        Work(1.0) / first("log",
                                          Work( (_name == "log2") ? 2.0
                                                                  : 10.0 )));
                }

                return arithmetic::integral(_a, by, first(name, x));
            }

            // the roots
            if ( (_name == "sqrt") || (_name == "cbrt") )
            {
                const bool below = ( (x < Work(0.0)) &&
                                     (_name == "cbrt") );

                if ( (x == Work(0.0)) ||
                     ( (x < Work(0.0)) && (!below) ) )
                {
                    return fail(_name + " of 0, or below it,");
                }

                return arithmetic::power(
                    _a,
                    ( (_name == "sqrt") ? Work(0.5) : Work(1.0) / Work(3.0) ),
                    first(name, x));
            }

            return circular_of(_name, _a);
        }

        // circular_of
        //   a circular or a hyperbolic function, or an inverse of one.
        jet
        circular_of(
            const std::string& _name,
            const jet&         _a
        )
        {
            const char* const name   = _name.c_str();
            const Work&       x      = _a[0];
            const bool        rounds = ( (_name == "sin") ||
                                         (_name == "cos") );

            if ( (rounds) || (_name == "sinh") || (_name == "cosh") )
            {
                jet sine   = arithmetic::constant(
                    first( (rounds) ? "sin" : "sinh", x), m_length);
                jet cosine = arithmetic::constant(
                    first( (rounds) ? "cos" : "cosh", x), m_length);

                arithmetic::circular(_a, (rounds) ? -1.0 : 1.0, sine, cosine);

                return ( ( (_name == "sin") || (_name == "sinh") ) ? sine
                                                                   : cosine );
            }

            if ( (_name == "tan") || (_name == "tanh") )
            {
                return arithmetic::tangent(_a,
                                           (_name == "tan") ? 1.0 : -1.0,
                                           first(name, x));
            }

            // the inverses, by their derivatives
            if ( (_name == "atan") || (_name == "asinh") )
            {
                return arithmetic::integral(
                    _a,
                    root(_a, 1.0, 1.0, (_name == "atan") ? -1.0 : -0.5),
                    first(name, x));
            }

            if ( (_name == "asin")  ||
                 (_name == "acos")  ||
                 (_name == "atanh") )
            {
                const jet by = root(_a, 1.0, -1.0,
                                    (_name == "atanh") ? -1.0 : -0.5);

                return arithmetic::integral(
                    _a,
                    ( (_name == "acos") ? arithmetic::scaled(by, Work(-1.0))
                                        : by ),
                    ( (failed) ? Work(0.0) : first(name, x) ));
            }

            if (_name == "acosh")
            {
                const jet by = root(_a, -1.0, 1.0, -0.5);

                return ( (x > Work(0.0))
                             ? arithmetic::integral(
                                   _a, by,
                                   (failed) ? Work(0.0) : first(name, x))
                             : fail(_name) );
            }

            return part_of(_name, _a);
        }

        // part_of
        //   a function whose steps are between the point, or a number's own
        // part.
        jet
        part_of(
            const std::string& _name,
            const jet&         _a
        )
        {
            const Work& x = _a[0];

            if ( (_name == "abs")   || (_name == "norm")  ||
                 (_name == "sign")  || (_name == "arg") )
            {
                const Work way( (x < Work(0.0)) ? -1.0 : 1.0 );

                if (x == Work(0.0))
                {
                    return fail(_name + " of 0");
                }

                return ( ( (_name == "abs") || (_name == "norm") )
                             ? arithmetic::scaled(_a, way)
                             : arithmetic::constant(
                                   first(_name.c_str(), x), m_length) );
            }

            // a rounding
            if ( (_name == "floor")  || (_name == "ceil")  ||
                 (_name == "trunc")  || (_name == "round") )
            {
                const Work at    = ( (_name == "round") ? x + Work(0.5) : x );
                const Work whole = first("floor", at);

                return ( ( (whole == at) &&
                           ( (_name != "trunc") || (x != Work(0.0)) ) )
                             ? fail(_name + " at one of its steps")
                             : arithmetic::constant(
                                   first(_name.c_str(), x), m_length) );
            }

            if (_name == "inv")
            {
                return over(arithmetic::constant(Work(1.0), m_length), _a);
            }

            // a number's own
            if ( (_name == "real")       || (_name == "conj")  ||
                 (_name == "transpose")  || (_name == "det")   ||
                 (_name == "trace")      || (_name == "eig") )
            {
                return _a;
            }

            return ( (_name == "imag") ? none() : fail(_name) );
        }

        // of_more
        //   a function of two arguments, or of more.
        jet
        of_more(
            const std::string&      _name,
            const std::vector<jet>& _x
        )
        {
            // the greatest or the least
            if ( (_name == "min") || (_name == "max") )
            {
                jet best = _x[0];

                for (std::size_t i = 1; i < _x.size(); ++i)
                {
                    if ( (_x[i][0] == best[0]) && (_x[i] != best) )
                    {
                        return fail(_name + " of two equal arguments");
                    }

                    best = ( ( (_x[i][0] > best[0]) == (_name == "max") )
                                 ? _x[i]
                                 : best );
                }

                return best;
            }

            if (_x.size() != 2)
            {
                return fail(_name);
            }

            if (_name == "pow")
            {
                return raised(_x[0], _x[1]);
            }

            if ( (_name == "fmod") || (_name == "remainder") )
            {
                return rest_of( (_name == "fmod") ? "trunc" : "nearest",
                                _x[0], _x[1]);
            }

            if (_name == "dot")
            {
                return arithmetic::times(_x[0], _x[1]);
            }

            if (_name == "solve")
            {
                return over(_x[1], _x[0]);
            }

            if ( (_name != "hypot") && (_name != "atan2") )
            {
                return fail(_name);
            }

            const jet square = arithmetic::plus(
                arithmetic::times(_x[0], _x[0]),
                arithmetic::times(_x[1], _x[1]), Work(1.0));

            if (square[0] == Work(0.0))
            {
                return fail(_name + " of 0 and 0");
            }

            if (_name == "hypot")
            {
                return arithmetic::power(square, Work(0.5),
                                         first("hypot", _x[0][0],
                                               _x[1][0]));
            }

            // atan2(y, x)' = (x y' - y x') / (x^2 + y^2)
            const jet up   = arithmetic::integral(
                _x[0], arithmetic::over(_x[1], square),
                first("atan2", _x[0][0], _x[1][0]));
            const jet down = arithmetic::integral(
                _x[1], arithmetic::over(_x[0], square), Work(0.0));

            return ( ( (_x[0][0] == Work(0.0)) && (_x[1][0] < Work(0.0)) )
                         ? fail("atan2 on its cut")
                         : arithmetic::plus(up, down, Work(-1.0)) );
        }

        // branch
        //   piecewise's branch that holds at the point, where no condition
        // before it changes there.
        jet
        branch(
            const std::vector<expr_term>& _x
        )
        {
            std::size_t i = 0;

            for (; ( (!failed) && (i + 1 < _x.size()) ); i += 2)
            {
                const int holds = truth(_x[i]);

                if (holds == 1)
                {
                    return of(_x[i + 1]);
                }

                if (holds == 2)
                {
                    return fail("a condition that changes, or is unknown,");
                }
            }

            return ( ( (!failed) && (i < _x.size()) )
                         ? of(_x[i])
                         : fail("piecewise, no branch of which holds,") );
        }

        // truth
        //   whether a condition holds about the point, 1 or 0; or 2 where it
        // changes there or is unknown.
        int
        truth(
            const expr_term& _term
        )
        {
            // of no variable: its value
            if (!expr_holds_variable(_term, m_variable))
            {
                const Work x = constant_of(_term)[0];

                return ( (x != x) ? 2 : ( (x != Work(0.0)) ? 1 : 0 ) );
            }

            if (!expr_is_application(_term))
            {
                return 2;
            }

            const expr_op&                op  = expr_op_of(_term);
            const std::vector<expr_term>& x   = expr_operands_of(_term);
            const bool                    all =
                ( (op.kind == expr_op_kind::logical_and)  ||
                  (op.function == "all_of") );
            const bool                    any =
                ( (op.kind == expr_op_kind::logical_or)  ||
                  (op.function == "any_of") );

            if (op.kind == expr_op_kind::logical_not)
            {
                const int of_ = truth(x[0]);

                return ( (of_ == 2) ? 2 : 1 - of_ );
            }

            if ( (all) || (any) )
            {
                int whole = ( (all) ? 1 : 0 );

                for (std::size_t i = 0; i < x.size(); ++i)
                {
                    const int of_ = truth(x[i]);

                    if (of_ == ( (all) ? 0 : 1 ))
                    {
                        return of_;
                    }

                    whole = ( (of_ == 2) ? 2 : whole );
                }

                return whole;
            }

            if (x.size() != 2)
            {
                return 2;
            }

            const jet gap = arithmetic::plus(of(x[0]), of(x[1]), Work(-1.0));

            // equal at the point, and not about it
            if ( (failed)            ||
                 (gap[0] != gap[0])  ||
                 ( (gap[0] == Work(0.0)) &&
                   (!arithmetic::is_constant(gap)) ) )
            {
                return 2;
            }

            const Work held = expr_relation_in(op.kind, gap[0], Work(0.0));

            return ( (held != Work(0.0)) ? 1 : 0 );
        }

        // folded
        //   a sum or a product of the text's own, whose bounds do not read the
        // variable, written out.
        jet
        folded(
            const expr_term& _term
        )
        {
            const expr_result<expr_bound> read  = expr_bound_of(_term);
            dj_math_imax                  first_ = 0;
            dj_math_imax                  last  = 0;

            if ( (read.is_err())                                      ||
                 ( (read.value().binding != expr_binding::sum) &&
                   (read.value().binding != expr_binding::product) )  ||
                 (expr_holds_variable(read.value().bounds[0],
                                      m_variable))                    ||
                 (expr_holds_variable(read.value().bounds[1],
                                      m_variable))                    ||
                 (!expr_index_in(constant_of(read.value().bounds[0])[0],
                                 first_))                             ||
                 (!expr_index_in(constant_of(read.value().bounds[1])[0],
                                 last)) )
            {
                return fail("a series, a limit, or a sum of such bounds");
            }

            const expr_bound& bound = read.value();
            const bool        sums  = (bound.binding == expr_binding::sum);
            jet               whole = arithmetic::constant(
                Work( (sums) ? 0.0 : 1.0 ), m_length);

            if ( (last >= first_) &&
                 (static_cast<dj_math_umax>(last) -
                      static_cast<dj_math_umax>(first_) >=
                      expr_context().most_terms) )
            {
                return fail("a sum of so many terms");
            }

            const expr_bindings kept = m_bindings;

            for (dj_math_imax k = first_; ( (!failed) && (k <= last) ); ++k)
            {
                m_bindings.at(bound.variable, value(k));

                const jet term = of(bound.body);

                whole = ( (sums) ? arithmetic::plus(whole, term, Work(1.0))
                                 : arithmetic::times(whole, term) );

                if (k == last)
                {
                    break;
                }
            }

            m_bindings = kept;

            return whole;
        }

        std::string   m_variable;
        Work          m_point;
        std::size_t   m_length;
        expr_bindings m_bindings;
    };

    // 2.2
    // expr_jet_coefficients
    //   function: whether _term's coefficients of (_variable - _point)^k, k to
    // _order, were found in Work, each rounded once to _out; else its error.
    template<typename Work, typename Type>
    bool
    expr_jet_coefficients(
        const expr_term&     _term,
        const std::string&   _variable,
        long double          _point,
        unsigned             _order,
        const expr_bindings& _bindings,
        std::vector<Type>&   _out,
        expr_error&          _error
    )
    {
        typedef expr_work<Work> work;

        expr_jet_solver<Work>              solver(
            _variable, work::of_long(_point),
            static_cast<std::size_t>(_order) + 1, _bindings);
        const typename expr_jet<Work>::type made = solver.of(_term);

        _out.clear();

        for (std::size_t k = 0; ( (!solver.failed) &&
                                  (k < made.size()) ); ++k)
        {
            // one that is no finite number
            if (!work::finite(made[k]))
            {
                solver.failed = true;
                solver.error  = expr_error(
                    expr_status::not_differentiable, expr_no_offset,
                    "a coefficient of the term that is no finite number");
            }

            _out.push_back(work::template to<Type>(made[k]));
        }

        _error = solver.error;

        return !solver.failed;
    }

NS_END  // internal
NS_END  // math
NS_END  // djinterp

#endif  // C++11, where the language is defined


#endif  // DJINTERP_MATH_EXPR_TAYLOR_METHOD_HPP
