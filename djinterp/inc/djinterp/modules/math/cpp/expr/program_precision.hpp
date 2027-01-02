/*******************************************************************************
* djinterp [math]                                          program_precision.hpp
*
* A compiled term in a finer precision than its own type's (program.hpp), where
* its context asks for one (expr_common_options.hpp, expr_context's precision).
*   WHY. Each operation of a term is rounded, and where two parts cancel the
* digits left are those errors: sin(x) / x - cos(x) at 0.001 has ten right
* digits in double, of sixteen, and the sixth derivative of sin(x) / x six at
* 0.1. No other way of writing a term saves every such digit; more bits do.
*   WIDE AND PAIRS. The whole term is computed in long double, or in pairs of
* doubles (pair.hpp), 106 bits, from the values given, and rounded once to its
* type. One that has no finite value in pairs, as where it calls a function of
* the caller's own that has none there, is computed in long double, and one
* that has none there either in its type. In a complex type a term is computed
* in pairs where every number given is real, and what it makes of them; and
* otherwise in the math::complex of long double, as is one that may leave the
* real numbers and then take what is no real number for one, as a relation or
* imag does (expr_real_traits).
*   THE RANGE of pairs is double's, in which exp(-800) is 0 and exp(800) an
* infinity. Where a step leaves it the value is computed in long double too,
* whose range is wider, with a bound on its error, and the pair's stands where
* it is within that; where it is not, long double's is the answer. The values
* that a series, a limit or an integral is made of are held to it so too, and
* what they lose is weighed against the greatest of them: an answer it could
* reach is computed in long double alone (expr_ranged_body).
*   WHERE NO RANGE IS WIDER, as with MSVC, or a value leaves long double's, a
* run's own steps say how much the range may have taken (expr_bounded_run): a
* series, a limit or an integral that it could reach has no value, and never a
* wrong one (expr_bounded_body, expr_held). A term itself has what its type
* gives.
*   WHERE THEY ARE NEEDED. The term is computed in its own type, and beside each
* number a bound on its error, to the first order: an operation's or a
* function's own, a unit in its last place, none where a sum or a product is
* exact; and what the errors of its operands make of it, for a function by
* taking it again with that operand moved by its error. An answer whose bound
* is no more than the units the context allows is given as it is, the same bits
* as in its type alone. Any other is computed again, in pairs, or where those
* have none in long double. A condition that the errors could turn, or a floor,
* counts as no bound at all.
*   AS A VALUE a term is exact where it can be. One that is a real number and
* rounded, in long double or in the type of a value given, is computed again in
* the math::complex of that type, as a value may be complex on the way.
*   WHAT IS NOT BOUNDED. A series', a limit's or an integral's own error, which
* its own options see to: it is taken for a few units. A finite sum or product
* has no bound but where they ask for pairs, and is computed again. A value
* given is the number it is: pairs take it whole, where the type rounds it.
*   STEPS. Chunk 114 made this header.
*
* HOW TO USE
* ----------
*   Reached through expr.hpp:
*     m::expr_context context;
*     context.precision = m::expr_working_precision::needed;
*     m::parse("sin(x) / x - cos(x)").eval<double>(m::at("x", 0.001), context);
* and a compiled term's run takes a context too.
*
* OPTIONS
* -------
*   expr_context's precision and precision_units.
*
* CONFIGURATION
* -------------
*   D_CFG_MATH_EXPR_PRECISION and D_CFG_MATH_EXPR_PRECISION_UNITS (cfg_expr.h)
* are their defaults. With D_CFG_MATH_EXPR_COMPILED 1 it is the language's own
* source's alone, and empty for a program. It compiles from C++11, as the
* language does, and is empty below it.
*
*
* requires:  C++11 <--> C++26
* path:      /inc/djinterp/modules/math/cpp/expr/program_precision.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.26
*                                                            revised: 2026.12.26
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  WITH A BOUND ON ITS ERROR
    -------------------------
    1.  A number's
         1.  expr_error_ops
         2.  expr_is_short
    2.  A run's
         1.  expr_bounded_run
2.  IN A FINER PRECISION
    --------------------
    1.  A program's
         1.  expr_real_traits
             expr_numbers_in_pairs
             expr_pairs_for
         2.  expr_finer
         3.  expr_ranged_body
         4.  expr_held
             expr_has_none
         5.  expr_bounded_body
         6.  expr_finer_run
    2.  Its entries
         1.  expr_program<Type>::precisely
         2.  expr_finer_in
         3.  expr_finer_value
*/

#ifndef DJINTERP_MATH_EXPR_PROGRAM_PRECISION_HPP
#define DJINTERP_MATH_EXPR_PROGRAM_PRECISION_HPP 1

// djinterp
#include "../../../../cpp/djinterp.hpp"      // framework root
#include "../../config/cpp/expr/cfg_expr.h"  // D_INTERNAL_MATH_EXPR_DEFINED

#if ( (D_ENV_LANG_IS_CPP11_OR_HIGHER) && (D_INTERNAL_MATH_EXPR_DEFINED) )

// std
#include <cmath>    // std::fabs, std::floor, std::fma, std::frexp, std::ldexp,
                    // std::log2
#include <cstddef>  // std::size_t
#include <limits>   // std::numeric_limits
#include <memory>   // std::make_shared, std::shared_ptr
#include <string>   // std::string
#include <vector>   // std::vector
// djinterp
#include "../complex.hpp"      // math::complex
#include "../math_common.hpp"  // NS_MATH
#include "../value.hpp"        // value
#include "./complex_kind.hpp"  // expr_complex_real_number
#include "./domain.hpp"        // expr_known_integer
#include "./evaluate.hpp"      // expr_bindings, expr_operands, expr_typed
#include "./expr_common.hpp"   // expr_result, expr_context
#include "./operator.hpp"      // expr_op_kind
#include "./pair.hpp"          // expr_pair
#include "./program.hpp"       // expr_program, expr_program_run
#include "./term.hpp"          // expr_term


NS_DJINTERP
NS_MATH


//==============================================================================
// 1.  WITH A BOUND ON ITS ERROR
//==============================================================================

// 1.1    A number's
//------------------------------------------------------------------------------
NS_INTERNAL

    // 1.1.1
    // expr_error_ops<Type>
    //   struct: what a bound asks of a number of Type's as a run carries it:
    // its magnitude; whether one within _by of it is on the other side of 0,
    // or where it is not real of an axis; it moved by a length, along the real
    // numbers, or where it is not real along the imaginary ones; whether it is
    // real; how far it is from another; the error of a sum and of a product of
    // two, known exactly in a floating-point type, and in a complex one a unit
    // in the last place; and of the type a unit in the last place of 1, the
    // least number above 0, and the least whose product's low bits it still
    // has. Of pairs only what their range takes is asked, and their unit is
    // none.
    template<typename Type>
    struct expr_error_ops
    {
        typedef Type carrier;
        typedef Type part;

        static long double
        size(
            const carrier& _x
        )
        {
            return std::fabs(static_cast<long double>(_x));
        }

        static bool
        crosses(
            const carrier& _x,
            long double    _by
        )
        {
            return (size(_x) <= _by);
        }

        static carrier
        moved(
            const carrier& _x,
            long double    _by,
            bool           _imaginary
        )
        {
            static_cast<void>(_imaginary);

            return static_cast<Type>(_x + static_cast<Type>(_by));
        }

        static bool
        is_real(
            const carrier& _x
        )
        {
            static_cast<void>(_x);

            return true;
        }

        static long double
        gap(
            const carrier& _a,
            const carrier& _b
        )
        {
            return std::fabs(static_cast<long double>(_a) -
                             static_cast<long double>(_b));
        }

        static long double
        unit()
        {
            return static_cast<long double>(
                std::numeric_limits<Type>::epsilon());
        }

        static long double
        lowest()
        {
            return static_cast<long double>(
                std::numeric_limits<Type>::denorm_min());
        }

        static long double
        least()
        {
            return (static_cast<long double>(
                        (std::numeric_limits<Type>::min)()) / unit());
        }

        // that of _a + _b, _sum its rounded value (Knuth's)
        static long double
        of_sum(
            const carrier& _a,
            const carrier& _b,
            const carrier& _sum
        )
        {
            const volatile Type back  = _sum - _a;
            const volatile Type first = _sum - back;

            return gap((_a - first) + (_b - back), Type(0));
        }

        static long double
        of_product(
            const carrier& _a,
            const carrier& _b,
            const carrier& _product
        )
        {
            return gap(std::fma(_a, _b, -_product), Type(0));
        }
    };

    template<typename Type>
    struct expr_error_ops<math::complex<Type> >
    {
        typedef expr_complex_carrier<Type> carrier;
        typedef Type                       part;

        static long double
        size(
            const carrier& _x
        )
        {
            const long double x = std::fabs(
                static_cast<long double>(_x.z.real()));
            const long double y = ( (_x.real)
                                        ? 0.0L
                                        : std::fabs(static_cast<long double>(
                                              _x.z.imag())) );

            return (x + y);
        }

        static bool
        crosses(
            const carrier& _x,
            long double    _by
        )
        {
            return ( (std::fabs(static_cast<long double>(_x.z.real())) <=
                          _by)  ||
                     ( (!_x.real) &&
                       (std::fabs(static_cast<long double>(_x.z.imag())) <=
                            _by) ) );
        }

        static carrier
        moved(
            const carrier& _x,
            long double    _by,
            bool           _imaginary
        )
        {
            const Type    by   = static_cast<Type>(_by);
            const carrier made = {
                math::complex<Type>(
                    static_cast<Type>(_x.z.real() +
                                      ( (_imaginary) ? Type(0) : by )),
                    static_cast<Type>(_x.z.imag() +
                                      ( (_imaginary) ? by : Type(0) ))),
                _x.real };

            return made;
        }

        static bool
        is_real(
            const carrier& _x
        )
        {
            return _x.real;
        }

        static long double
        gap(
            const carrier& _a,
            const carrier& _b
        )
        {
            const carrier off = {
                math::complex<Type>(
                    _a.z.real() - _b.z.real(),
                    ( (_a.real) ? Type(0) : _a.z.imag() ) -
                        ( (_b.real) ? Type(0) : _b.z.imag() )),
                false };

            return size(off);
        }

        static long double
        unit()
        {
            return expr_error_ops<Type>::unit();
        }

        static long double
        lowest()
        {
            return expr_error_ops<Type>::lowest();
        }

        static long double
        least()
        {
            return expr_error_ops<Type>::least();
        }

        static long double
        of_sum(
            const carrier& _a,
            const carrier& _b,
            const carrier& _sum
        )
        {
            static_cast<void>(_a);
            static_cast<void>(_b);

            return size(_sum) * unit();
        }

        static long double
        of_product(
            const carrier& _a,
            const carrier& _b,
            const carrier& _product
        )
        {
            return of_sum(_a, _b, _product);
        }
    };

#if D_INTERNAL_MATH_EXPR_PAIRS
    template<>
    struct expr_error_ops<expr_pair>
    {
        typedef expr_pair carrier;

        static long double
        size(
            const carrier& _x
        )
        {
            return static_cast<long double>(std::fabs(_x.z.high));
        }

        static bool
        crosses(
            const carrier& _x,
            long double    _by
        )
        {
            return (size(_x) <= _by);
        }

        static carrier
        moved(
            const carrier& _x,
            long double    _by,
            bool           _imaginary
        )
        {
            static_cast<void>(_imaginary);

            return (_x + expr_pair(static_cast<double>(_by)));
        }

        static bool
        is_real(
            const carrier& _x
        )
        {
            static_cast<void>(_x);

            return true;
        }

        static long double
        gap(
            const carrier& _a,
            const carrier& _b
        )
        {
            return size(_a - _b);
        }

        static long double
        unit()
        {
            return 0.0L;
        }

        static long double
        lowest()
        {
            return std::ldexp(1.0L, -1070);
        }

        static long double
        least()
        {
            return 1.0e-270L;
        }

        static long double
        of_sum(
            const carrier& _a,
            const carrier& _b,
            const carrier& _sum
        )
        {
            static_cast<void>(_a);
            static_cast<void>(_b);
            static_cast<void>(_sum);

            return 0.0L;
        }

        static long double
        of_product(
            const carrier& _a,
            const carrier& _b,
            const carrier& _product
        )
        {
            return of_sum(_a, _b, _product);
        }
    };
#endif  // D_INTERNAL_MATH_EXPR_PAIRS

    // 1.1.2
    // expr_is_short
    //   function: whether _x is a whole number of 2^-20ths, below 2^31, as
    // the numbers a term is written with that a type holds exactly are: 3, 0.5,
    // and not 0.1, nor pi.
    inline bool
    expr_is_short(
        long double _x
    )
    {
        const long double scaled = std::ldexp(_x, 20);

        return ( (std::fabs(_x) < 2147483648.0L) &&
                 (std::floor(scaled) == scaled) );
    }

NS_END  // internal

// 1.2    A run's
//------------------------------------------------------------------------------
NS_INTERNAL

    // 1.2.1
    // expr_bounded_run<Type>
    //   class: a run of a program, a step at a time as program.hpp's own, that
    // has beside each number on its stack a bound on its error (the banner's);
    // or where _rounds is not set on what the type's range takes of it alone;
    // where _both is, each operand moved by its error both ways, as beside a
    // pole, where one way does not tell.
    template<typename Type>
    class expr_bounded_run
        : public expr_program_run<Type>
    {
    public:
        typedef expr_program_run<Type> base;
        typedef typename base::ops     ops;
        typedef typename base::carrier carrier;
        typedef expr_error_ops<Type>   errors_of;

        explicit expr_bounded_run(
            const expr_program<Type>& _program,
            bool                      _rounds = true,
            bool                      _both   = false
        )
            : base(_program),
              m_rounds(_rounds),
              m_both(_both)
        {}

        // bounded
        //   the run's answer, the variables' carriers _x and the errors of
        // them _of, or null; what its calls say of themselves in _note; and in
        // _error the bound, an infinity where there is none, as where an error
        // could turn a condition; and past() of an infinity that is a number
        // past the greatest, rounded.
        carrier
        bounded(
            const carrier*      _x,
            const long double*  _of,
            const expr_context& _context,
            expr_program_note*  _note,
            long double&        _error
        ) const
        {
            typedef expr_program_code code;

            const std::vector<expr_program_step>& steps = this->steps();
            expr_operands<carrier, 32>            stack(this->depth());
            expr_operands<long double, 32>        errors(this->depth());
            std::size_t                           top  = 0;
            bool                                  sure = true;

            for (std::size_t i = 0; i < steps.size(); ++i)
            {
                const expr_program_step& step = steps[i];

                switch (step.code)
                {
                    case code::constant:
                        stack[top]  = this->constant(step.index);
                        errors[top] = rounded(error_of(stack[top]));
                        ++top;
                        break;
                    case code::variable:
                        stack[top]  = _x[step.index];
                        errors[top] = ( (_of != D_NULLPTR) ? _of[step.index]
                                                           : 0.0L );
                        ++top;
                        break;
                    case code::apply:
                    case code::call:
                    case code::bind:
                    {
                        top -= step.arity;

                        const carrier found = this->taken(
                            step, &stack[top], _x, _context, _note);

                        errors[top] = made(step, &stack[top], &errors[top],
                                           found, _x, _context);
                        stack[top]  = found;
                        ++top;
                        break;
                    }
                    case code::test:
                    {
                        const int truth = ops::truth(stack[top - 1]);

                        sure  = ( (sure) && (errors[top - 1] == 0.0L) );
                        top  -= ( (truth == 2) ? 0 : 1 );
                        i     = ( (truth == 1)
                                      ? i
                                      : ( (truth == 0) ? step.index
                                                       : step.arity ) - 1 );
                        break;
                    }
                    case code::jump:
                        i = step.index - 1;
                        break;
                    case code::nowhere:
                        stack[top]  = ops::nowhere(_context);
                        errors[top] = 0.0L;
                        ++top;
                        break;
                    case code::nan:
                    default:
                        top         -= step.arity;
                        stack[top]   = ops::typed::nan();
                        errors[top]  = 0.0L;
                        ++top;
                        break;
                }
            }

            _error = ( (sure) ? errors[0] : infinite() );

            return stack[0];
        }

        // error_of
        //   that of a number rounded to the type, of none known: a unit in its
        // last place, or none for one a type holds exactly (expr_is_short).
        static long double
        error_of(
            const carrier& _x
        )
        {
            const long double size = errors_of::size(_x);

            return ( (expr_is_short(size)) ? 0.0L : size * errors_of::unit() );
        }

        // unit_of
        //   a unit in the last place of a number of the type's of magnitude
        // _size: of 0 the least there is.
        static long double
        unit_of(
            long double _size
        )
        {
            int exponent = 0;

            static_cast<void>(std::frexp(_size, &exponent));

            const long double made = std::ldexp(errors_of::unit(),
                                                exponent - 1);

            return ( ( (_size > 0.0L) && (made > errors_of::lowest()) )
                         ? made
                         : errors_of::lowest() );
        }

        static long double
        infinite()
        {
            return std::numeric_limits<long double>::infinity();
        }

        static long double
        past()
        {
            return (std::numeric_limits<long double>::max)();
        }

    private:
        // made
        //   the bound on the error of what _step makes, _found, of its operands
        // _at, theirs _errors.
        long double
        made(
            const expr_program_step& _step,
            carrier*                 _at,
            const long double*       _errors,
            const carrier&           _found,
            const carrier*           _x,
            const expr_context&      _context
        ) const
        {
            const long double size  = errors_of::size(_found);
            const long double a     = ( (_step.arity > 0)
                                            ? errors_of::size(_at[0])
                                            : 1.0L );
            const long double b     = ( (_step.arity > 1)
                                            ? errors_of::size(_at[1])
                                            : 1.0L );
            const bool        left  = expr_left_range(_step.shrinks, size, a,
                                                      b, errors_of::least());
            bool              known = true;
            long double       error = 0.0L;

            // an operand's infinity that an earlier step left is not known
            for (std::size_t i = 0; i < _step.arity; ++i)
            {
                known = ( (known)                 &&
                          (_errors[i] <= past())  &&
                          ( (!(_errors[i] > 0.0L)) ||
                            (errors_of::size(_at[i]) <= past()) ) );
            }

            // of one such, or of terms computed in the type
            if ( (!known)  ||
                 ( (_step.code == expr_program_code::bind) &&
                   (is_own(_step, b, _context)) ) )
            {
                return infinite();
            }

            if ( (left) && (!(size <= past())) )
            {
                return past();
            }

            // no number: known to be none, but where a call has no value
            if (size != size)
            {
                return ( (_step.code == expr_program_code::bind)
                             ? infinite()
                             : ( (has_nan(_at, _step.arity))
                                     ? 0.0L
                                     : moved(_step, _at, _errors, _found, _x,
                                             _context) ) );
            }

            // the arithmetic's, by its rules
            switch ( (_step.code == expr_program_code::apply)
                         ? _step.op
                         : expr_op_kind::none )
            {
                case expr_op_kind::neg:
                case expr_op_kind::pos:
                case expr_op_kind::transpose:
                    error = _errors[0];
                    break;
                case expr_op_kind::add:
                    error = _errors[0] + _errors[1] +
                            rounded(errors_of::of_sum(_at[0], _at[1],
                                                      _found));
                    break;
                case expr_op_kind::sub:
                    error = _errors[0] + _errors[1] +
                            rounded(errors_of::of_sum(
                                _at[0], opposite(_at[1]), _found));
                    break;
                case expr_op_kind::mul:
                    error = scaled(a, _errors[1]) + scaled(b, _errors[0]) +
                            rounded(errors_of::of_product(_at[0], _at[1],
                                                          _found));
                    break;
                case expr_op_kind::div:
                    error = ( (_errors[1] < b)
                                  ? ( (_errors[0] + scaled(size, _errors[1])) /
                                      (b - _errors[1]) ) +
                                        rounded(size * errors_of::unit())
                                  : infinite() );
                    break;
                default:
                    error = moved(_step, _at, _errors, _found, _x, _context);
                    break;
            }

            error += ( (left) ? lost_by(_step, _at, a, b) : 0.0L );

            return ( (error >= 0.0L) ? error
                                     : infinite() );
        }

        // has_nan
        //   whether one of the _n numbers _at is no number.
        static bool
        has_nan(
            const carrier* _at,
            std::size_t    _n
        )
        {
            for (std::size_t i = 0; i < _n; ++i)
            {
                if (errors_of::size(_at[i]) != errors_of::size(_at[i]))
                {
                    return true;
                }
            }

            return false;
        }

        // scaled
        //   _error of a number, multiplied by another of magnitude _size, an
        // infinity it may be.
        static long double
        scaled(
            long double _size,
            long double _error
        )
        {
            return ( (_error > 0.0L) ? _size * _error : 0.0L );
        }

        // rounded
        //   _by, where what rounding takes is counted.
        long double
        rounded(
            long double _by
        ) const
        {
            return ( (m_rounds) ? _by : 0.0L );
        }

        // lost_by
        //   the most that the range took of what _step made of _at, of
        // magnitudes _a and _b: the least number there is; but nothing of a
        // power so far below it that no other number brings it back, but where
        // each operand is moved both ways, since it is not 0.
        long double
        lost_by(
            const expr_program_step& _step,
            const carrier*           _at,
            long double              _a,
            long double              _b
        ) const
        {
            const long double lowest = errors_of::lowest();
            const std::string name   = ( (_step.function != D_NULLPTR)
                                             ? _step.function->name
                                             : std::string() );
            // the power of 2 that it is, or one nearer to 1
            const long double power  =
                ( ( (_step.op == expr_op_kind::pow) || (name == "pow") )
                      ? _b * std::fabs(std::log2(_a))
                      : ( ( (name == "exp") || (name == "exp2") ) ? _a
                                                                  : 0.0L ) );
            const bool        real   =
                ( (errors_of::is_real(_at[0]))  &&
                  ( (_step.arity < 2) || (errors_of::is_real(_at[1])) ) );

            return ( ( (real) && (!m_both) &&
                       (power > -4.0L * std::log2(lowest)) )
                         ? 0.0L
                         : lowest );
        }

        // moved
        //   the bound on the error of what any other step makes, _found: its
        // own, a unit in the last place, or a few of a call that binds a
        // variable; and what taking it again makes of each operand in turn
        // moved by its error. A number that is not real is moved along both
        // axes; and where the step may jump, or a number within the error is on
        // the other side of 0, as of the cut of a square root, both ways. Of
        // no number the bound is 0 where each operand moved gives none either.
        long double
        moved(
            const expr_program_step& _step,
            carrier*                 _at,
            const long double*       _errors,
            const carrier&           _found,
            const carrier*           _x,
            const expr_context&      _context
        ) const
        {
            const bool  none = (has_nan(&_found, 1));
            long double sum  =
                ( ( (_step.exact) || (none) )
                      ? 0.0L
                      : rounded(errors_of::size(_found) * errors_of::unit()) *
                            ( (_step.code == expr_program_code::bind)
                                  ? 4.0L
                                  : 1.0L ) );

            for (std::size_t i = 0; i < _step.arity; ++i)
            {
                if (!(_errors[i] > 0.0L))
                {
                    continue;
                }

                const carrier     kept   = _at[i];
                const long double ulp    =
                    errors_of::size(kept) *
                        ( (errors_of::unit() > 0.0L) ? errors_of::unit()
                                                     : std::ldexp(1.0L, -100) );
                const long double by     = ( (_errors[i] > ulp) ? _errors[i]
                                                                : ulp );
                const bool        both   =
                    ( (m_both)       ||
                      (_step.jumps)  ||
                      (none)         ||
                      (errors_of::crosses(kept, _errors[i])) );
                long double       off[2] = { 0.0L, 0.0L };

                for (int way = 0;
                     way < ( (errors_of::is_real(kept)) ? 2 : 4 );
                     ++way)
                {
                    if ( (!both) && ((way % 2) != 0) )
                    {
                        continue;
                    }

                    _at[i] = errors_of::moved(
                        kept, ((way % 2) == 0) ? by : -by, (way >= 2));

                    // the length it moved by in fact, itself rounded
                    const long double length = errors_of::gap(_at[i], kept);
                    const carrier     there  =
                        this->taken(_step, _at, _x, _context, D_NULLPTR);
                    const long double gap    =
                        ( ( (none) && (has_nan(&there, 1)) )
                              ? 0.0L
                              : errors_of::gap(there, _found) );

                    // one with no value there bounds nothing
                    off[way / 2] +=
                        ( ( (gap >= 0.0L) && (length > 0.0L) )
                              ? ( (both) ? gap
                                         : gap * (_errors[i] / length) )
                              : infinite() );
                }

                sum    += std::hypot(off[0], off[1]);
                _at[i]  = kept;
            }

            return sum;
        }

        // is_own
        //   whether the call _step that binds a variable, _last the magnitude
        // of its last bound, computes in the type itself: a finite sum or
        // product does, but where the options ask for pairs; any other sees to
        // its own digits.
        bool
        is_own(
            const expr_program_step& _step,
            long double              _last,
            const expr_context&      _context
        ) const
        {
            const expr_binding binding = this->binding(_step.index);

            return ( ( (binding == expr_binding::sum) ||
                       (binding == expr_binding::product) )                &&
                     (_last <= (std::numeric_limits<long double>::max)())  &&
                     (_context.sums.summation != expr_summation::pairs) );
        }

        // opposite
        //   -_x.
        static carrier
        opposite(
            const carrier& _x
        )
        {
            return ops::apply(expr_op_kind::neg, &_x, 1, expr_context());
        }

        bool m_rounds;
        bool m_both;
    };

NS_END  // internal


//==============================================================================
// 2.  IN A FINER PRECISION
//==============================================================================

// 2.1    A program's
//------------------------------------------------------------------------------
NS_INTERNAL

    // 2.1.1
    // expr_real_traits
    //   function: what _term, of real numbers, may do that a real type does
    // not as a complex one does: 1, leave the real numbers, as im and sqrt(x)
    // do, which is a NaN in a real type; 2, take a NaN for a number, as a
    // relation, piecewise, min, max and imag do; and their sum for both.
    inline unsigned
    expr_real_traits(
        const expr_term& _term
    )
    {
        // functions that are real of every real number, and those that take
        // a NaN for one
        static const char* const real[] =
            { "sin", "cos", "tan", "sinh", "cosh", "tanh", "atan", "atan2",
              "asinh", "exp", "exp2", "expm1", "abs", "cbrt", "hypot",
              "floor", "ceil", "round", "trunc", "sign", "real", "conj",
              "sum", "product", "series", "limit", "integral" };
        static const char* const taking[] =
            { "piecewise", "min", "max", "imag", "all_of", "any_of" };

        if (!expr_is_application(_term))
        {
            const expr_atom& atom = expr_atom_of(_term);

            return ( ( ( (atom.kind == expr_atom_kind::constant) &&
                         ( (atom.text == "im")  ||
                           (atom.text == "jm")  ||
                           (atom.text == "km") ) )          ||
                       ( (atom.kind == expr_atom_kind::number)       &&
                         (atom.number.kind() == D_MATH_VALUE_BOXED)  &&
                         (!expr_complex_real_number(atom.number)) ) )
                         ? 1u
                         : 0u );
        }

        const expr_op&                op     = expr_op_of(_term);
        const std::vector<expr_term>& x      = expr_operands_of(_term);
        unsigned                      traits = 0u;

        for (std::size_t i = 0; i < x.size(); ++i)
        {
            traits |= expr_real_traits(x[i]);
        }

        // a power of a negative number, but to a whole one
        if (op.kind == expr_op_kind::pow)
        {
            return (traits | ( (expr_known_integer(x[1], expr_declarations()))
                                   ? 0u
                                   : 1u ));
        }

        if (op.kind != expr_op_kind::call)
        {
            return (traits | ( ( (op.kind >= expr_op_kind::eq) &&
                                 (op.kind <= expr_op_kind::logical_not) )
                                   ? 2u
                                   : 0u ));
        }

        for (std::size_t i = 0; i < sizeof(taking) / sizeof(taking[0]); ++i)
        {
            if (op.function == taking[i])
            {
                return (traits | 2u);
            }
        }

        for (std::size_t i = 0; i < sizeof(real) / sizeof(real[0]); ++i)
        {
            if (op.function == real[i])
            {
                return traits;
            }
        }

        return (traits | 1u);
    }

    // expr_numbers_in_pairs
    //   function: whether a pair has each number _term is written with, or
    // where there are none long double.
    inline bool
    expr_numbers_in_pairs(
        const expr_term& _term
    )
    {
        if (expr_is_application(_term))
        {
            const std::vector<expr_term>& x    = expr_operands_of(_term);
            bool                          held = true;

            for (std::size_t i = 0; ( (held) && (i < x.size()) ); ++i)
            {
                held = expr_numbers_in_pairs(x[i]);
            }

            return held;
        }

#if D_INTERNAL_MATH_EXPR_PAIRS
        return ( (expr_atom_of(_term).kind != expr_atom_kind::number)  ||
                 (expr_held_in_pair(
                     expr_pair_of_value(expr_atom_of(_term).number),
                     expr_value_in<long double>(
                         expr_atom_of(_term).number))) );
#else
        return true;
#endif  // D_INTERNAL_MATH_EXPR_PAIRS
    }

    // expr_pairs_for<Type>
    //   struct: whether a term of Type's, its variables real numbers, may be
    // computed in expr_fine, pairs or long double, which is real: where a pair
    // has its numbers, any in a real type; and in a complex one where what
    // leaves the real numbers on the way, a NaN here, is a NaN in the end.
    template<typename Type>
    struct expr_pairs_for
    {
        static bool
        fit(
            const expr_term& _term
        )
        {
            return expr_numbers_in_pairs(_term);
        }
    };

    template<typename Type>
    struct expr_pairs_for<math::complex<Type> >
    {
        static bool
        fit(
            const expr_term& _term
        )
        {
            return ( (expr_real_traits(_term) != 3u) &&
                     (expr_numbers_in_pairs(_term)) );
        }
    };

    // 2.1.2
    // expr_finer<Type>
    //   struct: a term's programs in the working precisions finer than Type's,
    // each compiled when a run first asks for it: in pairs of doubles, null
    // where there are none or they do not do (expr_pairs_for); and in the
    // widest type.
    template<typename Type>
    struct expr_finer
    {
        typedef typename expr_wide_of<Type>::type wide_type;

        std::shared_ptr<const expr_late_program<expr_pair> > pairs;
        std::shared_ptr<const expr_late_program<wide_type> > wide;

        expr_finer(
            const expr_term&                _term,
            const std::vector<std::string>& _names,
            expr_compiling                  _when
        )
            : pairs(),
              wide(std::make_shared<const expr_late_program<wide_type> >(
                  _term, _names, _when))
        {
#if D_INTERNAL_MATH_EXPR_PAIRS
            if (expr_pairs_for<Type>::fit(_term))
            {
                pairs = std::make_shared<const expr_late_program<expr_pair> >(
                    _term, _names, _when);
            }
#endif  // D_INTERNAL_MATH_EXPR_PAIRS
        }
    };

    // 2.1.3
    // expr_ranged_body<Type>
    //   class: the values of a program in pairs of doubles, _pairs, that a term
    // of Type's holds, its variables in _x. A pair's range is double's: a value
    // on the way to which a step left it is computed in long double too, or in
    // the math::complex of it, by the same program there, _late's or _own, with
    // a bound on its error. Where the pair is within that bound it stands. What
    // it is off by past it is kept, and stands says at the end whether that is
    // nothing beside the greatest of the values, for an answer made of them. A
    // value that is no number in pairs, and nothing beside the others in long
    // double, is long double's. Where long double's range is no wider, what a
    // value is off by is the bound that its run in pairs has on it. A value on
    // the way to which the widest range was passed too is not known: an answer
    // of nothing but zeros, one of them such, does not stand.
    template<typename Type>
    class expr_ranged_body
    {
    public:
        typedef typename expr_wide_of<Type>::type wide;
        typedef expr_program_ops<wide>            wide_ops;

        template<typename Own>
        expr_ranged_body(
            const expr_program<expr_pair>& _pairs,
            expr_pair*                     _x,
            const expr_late_program<wide>* _late,
            const expr_program<Own>*       _own,
            const expr_context&            _context,
            bool                           _weighs = false
        )
            : m_pairs(_pairs),
              m_x(_x),
              m_late(_late),
              m_kept(),
              m_wide(same(_own)),
              m_context(_context),
              m_weighs(_weighs),
              m_note(),
              m_most(0.0L),
              m_lost(0.0L),
              m_there(0.0L),
              m_bound(0.0L),
              m_unknown(false),
              m_none(false)
        {}

        // operator()
        //   the value where the first variable is _point.
        expr_pair
        operator()(
            expr_pair _point
        )
        {
            m_x[0] = _point;

            return value( (m_weighs) ? std::fabs(_point.z.high) : 1.0 );
        }

        // value
        //   the value of the variables as they are; _weight what an integral
        // may weigh it by, the distance of its point, where the body weighs.
        expr_pair
        value(
            double _weight = 1.0
        )
        {
            m_note.left = false;

            const expr_pair   found = expr_bound_function<expr_pair>::run(
                m_pairs, m_x, m_context, &m_note);
            const long double size  = std::fabs(
                static_cast<long double>(found.z.high));

            // the greatest finite one
            if ( (size > m_most) &&
                 (size <= (std::numeric_limits<long double>::max)()) )
            {
                m_most = size;
            }

            return ( (m_note.left) ? held(found, (_weight > 1.0) ? _weight
                                                                 : 1.0)
                                   : found );
        }

        // has_none
        //   whether the last value, no number, is none that the function has
        // there, as sqrt(1 - x) past 1, and neither what a range took nor what
        // rounding made: by long double's program and its bound, the point no
        // better known than to some 2^-100 of it, as the end that it is told
        // from is.
        bool
        has_none()
        {
            if (!has_wide())
            {
                return false;
            }

            expr_program_note note;
            long double       bound = 0.0L;
            const long double size  = expr_error_ops<wide>::size(
                in_wide(note, bound, std::ldexp(1.0L, -100)));

            return ( (size != size) &&
                     (bound <= (std::numeric_limits<long double>::max)()) );
        }

        // stands
        //   whether what the values are off by is nothing beside the greatest
        // of them, in an answer in pairs of as many as 2^64 of them; or where
        // no range is wider some thousands of the least number there is; the
        // answer a number where _finite, and else a value that is none, which
        // each such value has to be known to be.
        bool
        stands(
            bool _finite = true
        ) const
        {
            const long double half  = 0.5L * expr_error_ops<Type>::lowest();
            const long double few   = std::ldexp(1.0L, -1060);
            const long double least = ( (expr_has_wider_range())
                                            ? 0.0L
                                            : ( (half > few) ? half : few ) );

            return ( ( (m_lost <= std::ldexp(m_most, -174)) ||
                       (m_lost <= least) )                       &&
                     ( (_finite) ? ( (!m_unknown) || (m_most > 0.0L) )
                                 : (!m_none) ) );
        }

        // blur
        //   what long double's values are off by at most, relatively to the
        // greatest of them, of those there were; 0 where there was none.
        long double
        blur() const
        {
            return ( (m_there > 0.0L) ? m_bound / m_there
                                      : 0.0L );
        }

        // note, note_range
        //   what the last value's calls said of themselves; and in _note, a run
        // in pairs' own, that what is made of these values, a number where
        // _finite, left their range, where it did.
        const expr_program_note&
        note() const
        {
            return m_note;
        }

        void
        note_range(
            expr_program_note* _note,
            bool               _finite
        ) const
        {
            if ( (_note != D_NULLPTR) && (!stands(_finite)) )
            {
                _note->left = true;
            }

            return;
        }

    private:
        // same
        //   _own, where it is a program in long double itself.
        static const expr_program<wide>*
        same(
            const expr_program<wide>* _own
        )
        {
            return _own;
        }

        template<typename Own>
        static const expr_program<wide>*
        same(
            const expr_program<Own>* _own
        )
        {
            static_cast<void>(_own);

            return D_NULLPTR;
        }

        // has_wide
        //   whether there is a program in long double, compiled when first
        // asked for.
        bool
        has_wide()
        {
            if ( (m_wide == D_NULLPTR) && (m_late != D_NULLPTR) )
            {
                m_kept = m_late->get();
                m_wide = m_kept.get();
            }

            return (m_wide != D_NULLPTR);
        }

        // in_wide
        //   its value of the variables as they are, and the bound on its error,
        // that of each of them rounded to it among it, to _bound; the first
        // off by _off of itself besides.
        typename wide_ops::carrier
        in_wide(
            expr_program_note& _note,
            long double&       _bound,
            long double        _off
        ) const
        {
            const std::size_t                         n =
                m_pairs.variables().size();
            expr_operands<typename wide_ops::carrier> x(n);
            expr_operands<long double>                errors(n);

            for (std::size_t i = 0; i < n; ++i)
            {
                const long double high = m_x[i].z.high;
                const long double low  = m_x[i].z.low;
                const long double sum  = high + low;

                x[i]      = wide_ops::of_parts(sum, 0.0L, true);
                errors[i] = std::fabs((high - sum) + low) +
                            ( (i == 0) ? std::fabs(sum) * _off : 0.0L );
            }

            return expr_bounded_run<wide>(*m_wide, true, (_off > 0.0L))
                .bounded(x.data(), errors.data(), m_context, &_note, _bound);
        }

        // note_known
        //   that a value, a number where _finite, is not known, where it is
        // not.
        void
        note_known(
            bool _finite,
            bool _known
        )
        {
            m_unknown = ( (m_unknown) || ( (_finite) && (!_known) ) );
            m_none    = ( (m_none) || ( (!_finite) && (!_known) ) );

            return;
        }

        // held
        //   _found, or where it is no number and matters not what long double
        // has of it.
        expr_pair
        held(
            const expr_pair& _found,
            double           _weight
        )
        {
            typedef expr_work<expr_pair>       work;
            typedef typename wide_ops::carrier carrier;

            const long double most = (std::numeric_limits<long double>::max)();

            // no wider range: by the bound in pairs themselves
            if (!expr_has_wider_range())
            {
                expr_program_note own;
                long double       off = 0.0L;

                static_cast<void>(
                    expr_bounded_run<expr_pair>(m_pairs, false).bounded(
                        m_x, D_NULLPTR, m_context, &own, off));

                note_known(work::finite(_found), (off <= most));

                if ( (work::finite(_found))  &&
                     (off <= most)           &&
                     (off * _weight > m_lost) )
                {
                    m_lost = off * _weight;
                }

                return _found;
            }

            if (!has_wide())
            {
                m_lost = expr_bounded_run<wide>::infinite();

                return _found;
            }

            expr_program_note note;
            long double       bound  = 0.0L;
            const carrier     there  = in_wide(note, bound, 0.0L);
            const long double real   = wide_ops::real_of(there);
            const bool        number = work::finite(_found);

            // nothing to hold it to: what a step lost is not known
            if ( (!(std::fabs(real) <= most)) ||
                 (!wide_ops::is_real(there)) )
            {
                m_lost = ( (number) ? expr_bounded_run<wide>::infinite()
                                    : m_lost );

                return _found;
            }

            m_unknown = ( (m_unknown) || (!(bound <= most)) );

            m_there = ( (std::fabs(real) > m_there) ? std::fabs(real)
                                                    : m_there );
            m_bound = ( ( (bound > m_bound) && (bound <= most) ) ? bound
                                                                 : m_bound );

            // no number, of one that matters beside those there were
            if ( (!number) &&
                 (!(std::fabs(real) * _weight <= std::ldexp(m_most, -174))) )
            {
                return _found;
            }

            const expr_pair   made  = ( (number) ? _found
                                                 : expr_pair_of_long(real) );
            const long double off   = std::fabs((real - made.z.high) -
                                                made.z.low);
            const long double allow = ( (bound <= most)
                                            ? bound
                                            : std::ldexp(std::fabs(real),
                                                         -40) );
            const long double lost  = ( (number)
                                            ? ( (off > allow) ? off : 0.0L )
                                            : off + allow );

            m_lost = ( (lost * _weight > m_lost) ? lost * _weight : m_lost );

            return made;
        }

        const expr_program<expr_pair>&             m_pairs;
        expr_pair*                                 m_x;
        const expr_late_program<wide>*             m_late;
        std::shared_ptr<const expr_program<wide> > m_kept;
        const expr_program<wide>*                  m_wide;
        const expr_context&                        m_context;
        bool                                       m_weighs;
        expr_program_note                          m_note;
        long double                                m_most;
        long double                                m_lost;
        long double                                m_there;
        long double                                m_bound;
        bool                                       m_unknown;
        bool                                       m_none;
    };

    // 2.1.4
    // expr_held
    //   function: whether _program has a value at the variables' carriers _x,
    // to _found, of whose digits Type's range took none, in Type's own
    // arithmetic, or no more than some thousands of the least number there is.
    // A NaN is what it is, and an infinity where it is known to be one.
    template<typename Type>
    bool
    expr_held(
        const expr_program<Type>&                       _program,
        const typename expr_program_ops<Type>::carrier* _x,
        const expr_context&                             _context,
        expr_program_note*                              _note,
        typename expr_program_ops<Type>::carrier&       _found
    )
    {
        typedef expr_error_ops<Type> errors_of;

        long double off = 0.0L;

        _found = expr_bounded_run<Type>(_program, false)
                     .bounded(_x, D_NULLPTR, _context, _note, off);

        const long double size = errors_of::size(_found);

        const long double most = (std::numeric_limits<long double>::max)();

        return ( (size != size)  ||
                 ( (off <= most) &&
                   ( (off <= size * errors_of::unit()) ||
                     (off <= std::ldexp(errors_of::lowest(), 14)) ) ) );
    }

    // expr_has_none
    //   function: whether _program has no value at the variables' carriers _x:
    // a NaN, which neither Type's range nor its rounding made, the first, a
    // point, no better known than to four units in its last place.
    template<typename Type>
    bool
    expr_has_none(
        const expr_program<Type>&                       _program,
        const typename expr_program_ops<Type>::carrier* _x,
        const expr_context&                             _context
    )
    {
        typedef expr_error_ops<Type> errors_of;

        const std::size_t          n   = _program.variables().size();
        expr_operands<long double> errors(n);
        long double                off = 0.0L;

        for (std::size_t i = 0; i < n; ++i)
        {
            errors[i] = ( (i == 0)
                              ? 4.0L * errors_of::unit() *
                                    errors_of::size(_x[0])
                              : 0.0L );
        }

        const long double size = errors_of::size(
            expr_bounded_run<Type>(_program, true, true)
                .bounded(_x, errors.data(), _context, D_NULLPTR, off));

        return ( (size != size) &&
                 (off <= (std::numeric_limits<long double>::max)()) );
    }

    // 2.1.5
    // expr_bounded_body<Type>
    //   class: a body's values in Type's own arithmetic, each with a bound on
    // what the type's range took of it, weighed by its point's distance where
    // _weighs: for a task whose answer in pairs or in long double was lost, as
    // a type of no more range may have a 0 there for a number that is none.
    template<typename Type>
    class expr_bounded_body
    {
    public:
        typedef expr_program_ops<Type> ops;
        typedef expr_error_ops<Type>   errors_of;
        typedef typename ops::carrier  carrier;
        typedef typename ops::part     part;

        expr_bounded_body(
            expr_bound_function<Type>& _body,
            bool                       _weighs
        )
            : m_body(_body),
              m_weighs(_weighs),
              m_most(0.0L),
              m_lost(0.0L),
              m_unknown(false),
              m_none(false)
        {}

        // operator()
        //   the value where the variable is _point, the part of it asked for.
        part
        operator()(
            part _point
        )
        {
            const long double most     =
                (std::numeric_limits<long double>::max)();
            const long double distance = std::fabs(
                static_cast<long double>(_point));
            const long double weight   =
                ( ( (m_weighs) && (distance > 1.0L) ) ? distance : 1.0L );
            long double       off      = 0.0L;

            m_body.slots[0] = ops::of_parts(_point, part(0.0), true);

            const carrier     found = expr_bounded_run<Type>(m_body.body, false)
                                          .bounded(m_body.slots, D_NULLPTR,
                                                   m_body.context, m_body.note,
                                                   off);
            const long double size  = errors_of::size(found);

            m_body.real = ( (m_body.real) && (ops::is_real(found)) );

            // one that is no number, or not known, or neither
            if ( (!(size <= most)) || (!(off <= most)) )
            {
                m_none    = ( (m_none) || ( (!(size <= most)) &&
                                            (!(off <= most)) ) );
                m_unknown = ( (m_unknown) || (size <= most) );
            }
            else if (off * weight > m_lost)
            {
                m_lost = off * weight;
            }

            m_most = ( ( (size > m_most) && (size <= most) ) ? size
                                                             : m_most );

            return ( (m_body.imaginary) ? ops::imaginary_of(found)
                                        : ops::real_of(found) );
        }

        // has_none
        //   whether the function has no value at the last point.
        bool
        has_none()
        {
            return m_body.has_none();
        }

        // stands
        //   whether the range took of each value, but those that are not known,
        // nothing beside the greatest of them, or some thousands of the least
        // number there is; and they are not all zeros, one of them not known.
        // Of an answer that is no number, where _finite is not set, each value
        // that is none is to be known to be.
        bool
        stands(
            bool _finite
        ) const
        {
            return ( ( (m_lost <= m_most * errors_of::unit()) ||
                       (m_lost <= std::ldexp(errors_of::lowest(), 14)) ) &&
                     ( (_finite) ? ( (!m_unknown) || (m_most > 0.0L) )
                                 : (!m_none) ) );
        }

    private:
        expr_bound_function<Type>& m_body;
        bool                       m_weighs;
        long double                m_most;
        long double                m_lost;
        bool                       m_unknown;
        bool                       m_none;
    };

    // 2.1.6
    // expr_finer_run<Type>
    //   class: a run of a program in the precision its context asks for (the
    // banner's), its variables' values their carriers, and as they were given
    // where they were given as values, null where not.
    template<typename Type>
    class expr_finer_run
    {
    public:
        typedef expr_program_ops<Type>            ops;
        typedef typename ops::carrier             carrier;
        typedef typename ops::part                part;
        typedef typename expr_wide_of<Type>::type wide;
        typedef expr_error_ops<Type>              errors_of;

        expr_finer_run(
            const expr_program<Type>&        _program,
            const expr_finer<Type>&          _finer,
            const carrier*                   _x,
            const std::vector<const value*>& _values,
            const expr_context&              _context
        )
            : m_program(_program),
              m_finer(_finer),
              m_x(_x),
              m_values(_values),
              m_context(_context)
        {}

        // run
        //   the answer; and what its calls say of themselves in _note.
        carrier
        run(
            expr_program_note& _note
        ) const
        {
            const expr_working_precision with  = m_context.precision;
            carrier                      found = ops::typed::nan();
            carrier                      made;
            expr_program_note            own;

            // its own, where that is enough
            if (with == expr_working_precision::needed)
            {
                if (in_own(found, _note))
                {
                    return found;
                }

                own = _note;
            }

            if ( ( (with != expr_working_precision::wide) &&
                   (in_pairs(made, _note)) )  ||
                 (in_wide(made, _note)) )
            {
                return made;
            }

            // neither has a value: its own, and what that said
            _note = own;

            return ( (with == expr_working_precision::needed)
                         ? found
                         : expr_program_run<Type>(m_program)
                               .carried(m_x, m_context, &_note) );
        }

    private:
        // given_error
        //   how far _x is from _value, which it was rounded from: 0 for a
        // number of the type's own, a wider type's difference, and an exact
        // number's bound (error_of).
        static long double
        given_error(
            const carrier& _x,
            const value&   _value
        )
        {
            switch (_value.kind())
            {
                case D_MATH_VALUE_FLOAT:
                case D_MATH_VALUE_DOUBLE:
                case D_MATH_VALUE_LONG_DOUBLE:
                    return std::fabs(
                        expr_typed<long double>::bound(_value) -
                        static_cast<long double>(ops::real_of(_x)));
                default:
                    break;
            }

            return expr_bounded_run<Type>::error_of(_x);
        }

        // in_own
        //   whether the answer in Type, to _found, is within the units allowed.
        bool
        in_own(
            carrier&           _found,
            expr_program_note& _note
        ) const
        {
            const std::size_t          n     = m_program.variables().size();
            expr_operands<long double> errors(n);
            long double                error = 0.0L;

            for (std::size_t i = 0; i < n; ++i)
            {
                errors[i] = ( ( (m_values.empty()) ||
                                (m_values[i] == D_NULLPTR) )
                                  ? 0.0L
                                  : given_error(m_x[i], *m_values[i]) );
            }

            _found = expr_bounded_run<Type>(m_program).bounded(
                m_x, errors.data(), m_context, &_note, error);

            const long double size = errors_of::size(_found);

            return ( (size <= (std::numeric_limits<long double>::max)())  &&
                     (error <= expr_bounded_run<Type>::unit_of(size) *
                                   static_cast<long double>(
                                       m_context.precision_units)) );
        }

        // in_pairs
        //   whether the variables' values are real and a pair has each, and the
        // answer in pairs of doubles is a finite number, and stands; and it,
        // rounded, to _made.
        bool
        in_pairs(
            carrier&           _made,
            expr_program_note& _note
        ) const
        {
#if D_INTERNAL_MATH_EXPR_PAIRS
            const std::shared_ptr<const expr_program<expr_pair> > program =
                ( (m_finer.pairs)
                      ? m_finer.pairs->get()
                      : std::shared_ptr<const expr_program<expr_pair> >() );
            const std::size_t        n = m_program.variables().size();
            expr_operands<expr_pair> x(n);

            if (!program)
            {
                return false;
            }

            for (std::size_t i = 0; i < n; ++i)
            {
                if (!ops::is_real(m_x[i]))
                {
                    return false;
                }

                const bool given = ( (!m_values.empty()) &&
                                     (m_values[i] != D_NULLPTR) );

                x[i] = ( (given)
                             ? expr_typed<expr_pair>::bound(*m_values[i])
                             : expr_pair_of_long(static_cast<long double>(
                                   ops::real_of(m_x[i]))) );

                if (!expr_held_in_pair(
                        x[i],
                        (given)
                            ? expr_typed<long double>::bound(*m_values[i])
                            : static_cast<long double>(
                                  ops::real_of(m_x[i]))))
                {
                    return false;
                }
            }

            expr_ranged_body<Type> body(*program, x.data(),
                                        m_finer.wide.get(), &m_program,
                                        m_context);
            const expr_pair        found = body.value();

            _note = body.note();
            _made = ops::of_parts(
                expr_work<expr_pair>::template to<part>(found), part(0), true);

            return ( (expr_work<expr_pair>::finite(found)) &&
                     (body.stands()) );
#else
            static_cast<void>(_made);
            static_cast<void>(_note);

            return false;
#endif  // D_INTERNAL_MATH_EXPR_PAIRS
        }

        // in_wide
        //   the same in long double, or the math::complex of it, where that is
        // wider.
        bool
        in_wide(
            carrier&           _made,
            expr_program_note& _note
        ) const
        {
            typedef expr_program_ops<wide> wide_ops;

            const std::shared_ptr<const expr_program<wide> > program =
                ( (std::numeric_limits<part>::digits <
                       std::numeric_limits<long double>::digits)
                      ? m_finer.wide->get()
                      : std::shared_ptr<const expr_program<wide> >() );
            const std::size_t                         n =
                m_program.variables().size();
            expr_operands<typename wide_ops::carrier> x(n);

            if (!program)
            {
                return false;
            }

            for (std::size_t i = 0; i < n; ++i)
            {
                x[i] = ( ( (m_values.empty()) || (m_values[i] == D_NULLPTR) )
                             ? wide_ops::of_parts(
                                   static_cast<long double>(
                                       ops::real_of(m_x[i])),
                                   static_cast<long double>(
                                       ops::imaginary_of(m_x[i])),
                                   ops::is_real(m_x[i]))
                             : expr_typed<wide>::bound(*m_values[i]) );
            }

            _note = expr_program_note();

            const typename wide_ops::carrier found =
                expr_program_run<wide>(*program).carried(x.data(), m_context,
                                                         &_note);

            _made = ops::of_parts(
                static_cast<part>(wide_ops::real_of(found)),
                static_cast<part>(wide_ops::imaginary_of(found)),
                wide_ops::is_real(found));

            return (expr_error_ops<wide>::size(found) <=
                        (std::numeric_limits<long double>::max)());
        }

        const expr_program<Type>&        m_program;
        const expr_finer<Type>&          m_finer;
        const carrier*                   m_x;
        const std::vector<const value*>& m_values;
        const expr_context&              m_context;
    };

NS_END  // internal

// 2.2    Its entries
//------------------------------------------------------------------------------
// 2.2.1
// precisely
//   program.hpp's, defined.
template<typename Type>
typename expr_program<Type>::carrier
expr_program<Type>::precisely(
    const carrier*                   _x,
    const std::vector<const value*>& _values,
    const expr_context&              _context,
    internal::expr_program_note&     _note
) const
{
    // a program with no term of its own: a call's body, or one made by default
    if (!m_finer)
    {
        return run_carried(_x, _context, &_note);
    }

    const internal::expr_finer_run<Type> run(*this, *m_finer, _x, _values,
                                             _context);

    return run.run(_note);
}

NS_INTERNAL

    // 2.2.2
    // expr_finer_in
    //   function: evaluate.hpp's, defined: _term compiled, and run once.
    template<typename Type>
    expr_result<Type>
    expr_finer_in(
        const expr_term&     _term,
        const expr_bindings& _bindings,
        const expr_context&  _context
    )
    {
        std::vector<std::string> read;
        std::vector<std::string> names;

        expr_read_variables(_term, read);

        // those that have a value: any other is unbound
        for (std::size_t i = 0; i < read.size(); ++i)
        {
            if (_bindings.find(read[i]) != D_NULLPTR)
            {
                names.push_back(read[i]);
            }
        }

        const expr_result<expr_program<Type> > program =
            expr_compile_as<Type>(_term, names, expr_compiling::at_first_run);

        return ( (program.is_ok())
                     ? program.value().run(_bindings, _context)
                     : err<Type, expr_error>(program.error()) );
    }

    // 2.2.3
    // expr_finer_value
    //   function: evaluate.hpp's, defined.
    template<typename Type>
    expr_result<value>
    expr_finer_value(
        const expr_term&     _term,
        const expr_bindings& _bindings,
        const expr_context&  _context,
        const value&         _found
    )
    {
        const expr_result<math::complex<Type> > again =
            expr_finer_in<math::complex<Type> >(_term, _bindings, _context);

        // no real number there, or no finite one
        if ( (again.is_err())                   ||
             (again.value().imag() != Type(0))  ||
             (!(std::fabs(again.value().real()) <=
                    (std::numeric_limits<Type>::max)())) )
        {
            return ok<value, expr_error>(_found);
        }

        // it, with all else that the value is
        value         kept(_found);
        dj_math_value made = kept.detach();

        made.real = static_cast<long double>(again.value().real());

        return ok<value, expr_error>(value::adopt(made));
    }

NS_END  // internal
NS_END  // math
NS_END  // djinterp

#endif  // C++11, where the language is defined


#endif  // DJINTERP_MATH_EXPR_PROGRAM_PRECISION_HPP
