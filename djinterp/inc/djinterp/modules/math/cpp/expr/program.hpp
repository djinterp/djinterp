/*******************************************************************************
* djinterp [math]                                                    program.hpp
*
* A term compiled once, to be run many times: expr_evaluate<T>'s fold made a
* flat program, its names resolved, its variables in slots (S395).
*   WHY. The typed fold is one fold of parse/expression's over the term: at
* each node it builds a vector of its operands' answers, each answer a result
* that can hold an error's text, and it finds each function, each constant
* and each variable by its name. A term evaluated many times at other
* values - plotted, integrated, solved for, fitted - pays all of that each
* time: some 130 times the cost of the same arithmetic written in C++
* (2026.11.12). A program pays it once.
*   WHAT IT IS. expr_compile<T>(term) walks the term once, as the fold does,
* and writes its steps in the order the fold computes them, each operand
* before its operation, left to right: a literal rounded once to T, a
* constant's value in T, a variable's slot, an operator of the table's, a
* function's evaluator, indexing's NaN. A run takes the variables' values in
* their slots' order and does the steps on a stack whose greatest depth the
* compiler counted, in the caller's frame where it is within
* D_CFG_MATH_EXPR_PROGRAM_STACK (cfg_expr.h), so that a run of a program in
* float, double or long double allocates nothing, nor one of math::values
* or of bindings of up to eight variables. Each step is the fold's
* own operation on the same operands in the same order, so a run's answer
* is the fold's, bit for bit, in every type the fold takes.
*   ERRORS. Every error the fold can give in a type is known before it
* runs, but for an unbound variable: a literal (bad_shape), a name of no
* function or constant (unknown_name), a number of operands an operator or
* a function does not take (wrong_arity), a node of no kind the fold
* computes. expr_compile gives the error the fold would, the first in the
* fold's order; a program, once made, runs to a number. A variable the
* compiler is not given a slot for is unbound_variable, as the fold's is
* where no binding names it.
*   VARIABLES. expr_compile<T>(term) gives a slot to each of the term's
* variables, in the order they are first read, left to right
* (expr_variables); expr_compile<T>(term, names) to each of names, in its
* order, whether the term reads it or not. run(values) takes the values in
* that order, T's own in a real type, or math::values, each taken as the
* fold takes a bound value; run(bindings) finds them by name, as the fold
* does, and is unbound_variable for the first variable read, in the fold's
* order, that no binding names.
*   CALLS THAT BIND A VARIABLE (binder.hpp): the body of a sum, a product, a
* series or a limit is a program of its own, whose first slot is the variable
* the call binds, compiled once with the term; a run of the term runs it at
* each index or point, with the values of the term's variables it reads. A
* finite sum or product allocates nothing in its loop where its body's run
* does not. A call that has no value is a NaN, as the fold's is
* (evaluate.hpp), or where the context's failures asks for one an error of
* run(bindings); one of taylor is not_expanded, as the fold's.
*   A SERIES' BODY is compiled in pairs of doubles too (pair.hpp), where each
* function and constant it holds has a value there, and is run in them, so
* that its terms have the digits its method spends. A series in it is summed
* in pairs to 84 bits, or, where it cannot be, as where the body holds a
* limit, the terms are computed in long double, as are those of a complex
* type whose values are not real, and any that are no finite number in
* pairs.
*   THE CONTEXT is given to each run, and from it to each function's
* evaluator, as the fold gives it (S340).
*   IN A COMPLEX TYPE a program computes as the fold does there (S339): a
* real number stays real, a real value bound real and a complex one
* complex, so a run takes math::values, or bindings, and no math::complex
* of its own, which could not say which of its numbers are real. Each
* operation takes its operands where they lie on the stack, as the fold's
* takes them from its vector (evaluate.hpp, expr_operands), so that a run in
* a complex type allocates nothing either, but for a call of more than eight
* arguments.
*   As a value, expr_evaluate with a context, a term is not compiled: a
* value's arithmetic allocates as it goes, matrices among its results, and
* its errors are values.
*
*   STEPS. 2026.11.13 S395: new. Step 27 (4c), its second part: the calls
* that bind a variable, a program in a program; its third, a series' body in
* a working precision, and a failing call's error.
*
*   Build: included, as the language is, through expr/expr.hpp, from C++11.
*
* HOW TO USE
* ----------
*   Reached through expr.hpp. expr_compile<T>(term) or expr_compile<T>(term,
* names) compiles a term once; run the program at many values, each run the
* typed fold's answer bit for bit (S395).
*
* OPTIONS
* -------
*   The variables' order and values are the caller's, per run, and so is the
* expr_context (evaluate.hpp's OPTIONS).
*
* CONFIGURATION
* -------------
*   D_CFG_MATH_EXPR_PROGRAM_STACK (modules/math/config/cpp/expr/cfg_expr.h):
* operands kept in the caller's frame before the heap, 32 by default. It
* compiles from C++11, as the language does.
*
*
* requires:  C++11 <--> C++26
* path:      /inc/djinterp/modules/math/cpp/expr/program.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.13
*                                                            revised: 2026.12.22
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  THE PROGRAM
    -----------
    1.  Its steps
         1.  expr_program_code
         2.  expr_program_step
         3.  expr_program_binding
    2.  How it computes in each type
         1.  expr_program_ops
         2.  expr_program_ops<math::complex<Type> >
         3.  expr_program_note
         4.  expr_bound_function
         5.  expr_wide_of
         6.  expr_series_run
    3.  expr_program
2.  COMPILING
    ---------
    1.  A term's variables
         1.  expr_variables
    2.  The compiler
         1.  expr_program_builder
         2.  expr_program_of
    3.  expr_compile
    4.  For the folds
         1.  expr_bound_in
*/

#ifndef DJINTERP_MATH_EXPR_PROGRAM_HPP
#define DJINTERP_MATH_EXPR_PROGRAM_HPP 1

// djinterp
#include "../../../../cpp/djinterp.hpp" // framework root

#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// std
#include <cmath>        // std::ldexp
#include <cstddef>      // std::size_t
#include <limits>       // std::numeric_limits
#include <memory>       // std::shared_ptr, std::make_shared
#include <string>       // std::string
#include <type_traits>  // std::integral_constant
#include <vector>       // std::vector
// djinterp
// D_CFG_MATH_EXPR_PROGRAM_STACK
#include "../../config/cpp/expr/cfg_expr.h"
#include "../../c/core/math_common.h"  // dj_math_imax, dj_math_umax
#include "../math_common.hpp"          // NS_MATH
#include "../value.hpp"                // value
#include "./binder.hpp"                // expr_fold, expr_bound
#include "./evaluate.hpp"              // the fold's steps
#include "./expr_common.hpp"           // expr_result
#include "./function_table.hpp"        // expr_function
#include "./pair.hpp"                  // expr_pair, expr_work
#include "./pair_function.hpp"         // expr_pair as an operand
#include "./series_method.hpp"         // expr_series_solver
#include "./summation_method.hpp"      // expr_compensated, ...
#include "./term.hpp"                  // expr_term

NS_DJINTERP
NS_MATH


//==============================================================================
// 1.  THE PROGRAM
//==============================================================================

// 1.1    Its steps
//------------------------------------------------------------------------------
NS_INTERNAL

    // 1.1.1
    // expr_program_code
    //   enum: what a step does: push a constant, push a variable's value, or
    // take its operands from the stack and push what an operator, a
    // function's evaluator, a call that binds a variable, or indexing gives
    // of them.
    enum class expr_program_code
    {
        constant,
        variable,
        apply,
        call,
        bind,
        nan
    };

    // 1.1.2
    // expr_program_step
    //   struct: one step: its code; an operator's kind; the constant's, the
    // variable's or the binding's index; the operands it takes from the
    // stack, a binding call's its bounds; and a
    // call's function, the standard table's, which lives as long as the
    // program.
    struct expr_program_step
    {
        expr_program_code    code;
        expr_op_kind         op;
        std::size_t          index;
        std::size_t          arity;
        const expr_function* function;
    };

NS_END  // internal

template<typename Type>
class expr_program;

NS_INTERNAL

    // 1.1.3
    // expr_program_binding
    //   struct: a call that binds a variable, compiled: which it is; its body,
    // a program whose first variable is the one it binds; the slots of the
    // caller's variables the body reads, in the order of the body's from the
    // second; the variable's name; and a limit's side, where the call names
    // one; and for a series the body's term and its variables' names, whether
    // it holds a binding call of its own, and one that is a finite sum or
    // product, whether it is arithmetic alone, and the body in pairs of
    // doubles, null where it has no value there. The copies of a program share
    // its bodies, which no run changes.
    template<typename Type>
    struct expr_program_binding
    {
        expr_binding                               binding;
        std::shared_ptr<const expr_program<Type> > body;
        std::vector<std::size_t>                   slots;
        std::string                                variable;
        bool                                       sided;
        expr_limit_side                            side;
        expr_term                                  term;
        std::vector<std::string>                   names;
        bool                                       nested;
        bool                                       finite;
        bool                                       plain;
        std::shared_ptr<const expr_program<expr_pair> > pairs;
    };

NS_END  // internal

// 1.2    How it computes in each type
//------------------------------------------------------------------------------
NS_INTERNAL

    // 1.2.1
    // expr_program_ops
    //   struct: how a program computes in Type, a floating-point type, the
    // fold's operations on operands where they lie on the stack, with no
    // vector: an operator of the table's (expr_apply_in), a function's
    // evaluator, given the context (S340); the run's answer, the number
    // carried; and for a call that binds a variable, a number's real and
    // imaginary parts, whether it is real, and the number of two parts.
    template<typename Type>
    struct expr_program_ops
    {
        typedef expr_typed<Type> typed;
        typedef Type             carrier;
        typedef Type             answer;
        typedef Type             part;

        static part
        real_of(
            const carrier& _x
        )
        {
            return _x;
        }

        static part
        imaginary_of(
            const carrier& _x
        )
        {
            static_cast<void>(_x);

            return part(0.0);
        }

        static bool
        is_real(
            const carrier& _x
        )
        {
            static_cast<void>(_x);

            return true;
        }

        static carrier
        of_parts(
            part _real,
            part _imaginary,
            bool _is_real
        )
        {
            static_cast<void>(_imaginary);
            static_cast<void>(_is_real);

            return _real;
        }

        static carrier
        apply(
            expr_op_kind        _kind,
            const carrier*      _x,
            std::size_t         _n,
            const expr_context& _context
        )
        {
            static_cast<void>(_n);
            static_cast<void>(_context);

            return expr_apply_in<Type>(_kind, _x);
        }

        static carrier
        call(
            const expr_function& _function,
            const carrier*       _x,
            std::size_t          _n,
            const expr_context&  _context
        )
        {
            return expr_evaluator_in<Type>(_function)(_x, _n, _context);
        }

        static answer
        answer_of(
            const carrier& _x
        )
        {
            return _x;
        }
    };

    // 1.2.2
    // expr_program_ops<math::complex<Type> >
    //   struct: the same in math::complex<Type>, the fold's carrier, a
    // complex number and whether it is real (S339): each operation the
    // fold's, on its operands where they lie; and the answer as the fold
    // gives it, a real number's imaginary part +0.
    template<typename Type>
    struct expr_program_ops<math::complex<Type> >
    {
        typedef expr_typed<math::complex<Type> > typed;
        typedef expr_complex_carrier<Type>       carrier;
        typedef math::complex<Type>              answer;
        typedef Type                             part;

        static part
        real_of(
            const carrier& _x
        )
        {
            return _x.z.real();
        }

        static part
        imaginary_of(
            const carrier& _x
        )
        {
            return ( (_x.real) ? part(0.0) : _x.z.imag() );
        }

        static bool
        is_real(
            const carrier& _x
        )
        {
            return _x.real;
        }

        static carrier
        of_parts(
            part _real,
            part _imaginary,
            bool _is_real
        )
        {
            return ( (_is_real)
                         ? typed::of_real(_real)
                         : typed::of_complex(answer(_real, _imaginary)) );
        }

        static carrier
        apply(
            expr_op_kind        _kind,
            const carrier*      _x,
            std::size_t         _n,
            const expr_context& _context
        )
        {
            return typed::apply(_kind, _x, _n, _context);
        }

        static carrier
        call(
            const expr_function& _function,
            const carrier*       _x,
            std::size_t          _n,
            const expr_context&  _context
        )
        {
            return typed::call(_function, _x, _n, _context);
        }

        static answer
        answer_of(
            const carrier& _x
        )
        {
            return ( (_x.real) ? answer(_x.z.real())
                               : _x.z );
        }
    };

    template<typename Type>
    class expr_program_builder;

    template<typename Type>
    std::shared_ptr<const expr_program<Type> >
    expr_program_of(
        const expr_term&                _term,
        const std::vector<std::string>& _names
    );

    // 1.2.3
    // expr_program_note
    //   struct: what a run's binding calls say of themselves: whether one had
    // no value, and the first's error; and of the last series to end, a
    // call's own after any in its body, whether it had a sum, and its report.
    struct expr_program_note
    {
        bool               failed;
        expr_error         error;
        bool               settled;
        expr_series_report report;

        expr_program_note()
            : failed(false),
              error(),
              settled(true),
              report()
        {}

        // fail
        //   the call _binding of the variable _variable has no value, the
        // first to have none: an error of _status, _what said of it.
        void
        fail(
            expr_binding       _binding,
            const std::string& _variable,
            expr_status        _status,
            const std::string& _what
        )
        {
            if (!failed)
            {
                failed = true;
                error  = expr_call_error(_binding, _variable, _status, _what);
            }

            return;
        }
    };

    // 1.2.4
    // expr_bound_function
    //   struct: a binding call's body as a function of the variable it
    // binds, for summation_method.hpp's methods: its program, its slots, the
    // variable's first, and the run's context; whether every value it gave
    // is real; and which part of a value a call gives, the real one unless
    // imaginary is set, as a series and a limit of complex numbers are those
    // of their parts.
    template<typename Type>
    struct expr_bound_function
    {
        typedef expr_program_ops<Type> ops;
        typedef typename ops::carrier  carrier;
        typedef typename ops::part     part;

        const expr_program<Type>& body;
        carrier*                  slots;
        const expr_context&       context;
        expr_program_note*        note;
        bool                      real;
        bool                      imaginary;

        // run
        //   the answer of _program at the carriers _x, as the fold carries
        // it; what its calls say of themselves in _note, where it is not
        // null.
        static carrier
        run(
            const expr_program<Type>& _program,
            const carrier*            _x,
            const expr_context&       _context,
            expr_program_note*        _note
        )
        {
            return _program.run_carried(_x, _context, _note);
        }

        // at
        //   the body's value where its variable is _point.
        carrier
        at(
            part _point
        );

        part
        operator()(
            part _point
        )
        {
            const carrier found = at(_point);

            return ( (imaginary) ? ops::imaginary_of(found)
                                 : ops::real_of(found) );
        }
    };

NS_END  // internal

NS_INTERNAL

    // 1.2.5
    // expr_wide_of<Type>
    //   trait: the widest type a series of Type's is computed in, long double
    // or the math::complex of it.
    template<typename Type>
    struct expr_wide_of
    {
        typedef long double type;
    };

    template<typename Type>
    struct expr_wide_of<math::complex<Type> >
    {
        typedef math::complex<long double> type;
    };

    // 1.2.6
    // expr_series_run<Type>
    //   class: a call's series, summed for each part of its values: in the
    // working precision the context asks for, or the next one down where a
    // term is no finite number there: pairs of doubles, for a type of fewer
    // bits and a body and values that are real; long double, for a type of
    // fewer; and the type's own. report, the last sum's.
    template<typename Type>
    class expr_series_run
    {
    public:
        typedef expr_program_ops<Type>            ops;
        typedef typename ops::carrier             carrier;
        typedef typename ops::part                part;
        typedef typename expr_wide_of<Type>::type wide;

        expr_series_report report;

        expr_series_run(
            const expr_program_binding<Type>& _binding,
            dj_math_imax                      _first,
            const expr_context&               _context
        )
            : report(),
              m_binding(_binding),
              m_first(_first),
              m_context(_context),
              m_wide()
        {}

        // sum
        //   whether the series of _body's values, of the part it gives, has a
        // sum, written to _answer; _body.real set as its values are.
        bool
        sum(
            expr_bound_function<Type>& _body,
            part&                      _answer
        );

    private:
        // sum_of
        //   the series of _f, in Work, by the methods.
        template<typename Work, typename Function>
        expr_series_state
        sum_of(
            Function&              _f,
            expr_working_precision _precision,
            part&                  _answer
        )
        {
            const bool                         pairs  =
                (_precision == expr_working_precision::pairs);
            // series in pairs are to 84 bits, arithmetic to 100 or more
            const long double                  noise  =
                ( ( (m_binding.nested) && (!m_binding.finite) )
                      ? ( (pairs) ? std::ldexp(1.0L, -84)
                                  : 2.0L * expr_work<Work>::noise() )
                      : ( ( (pairs) && (m_binding.plain) )
                              ? std::ldexp(1.0L, -100)
                              : 0.0L ) );
            expr_series_solver<Work, Function> solver(
                _f,
                m_first,
                m_context.series,
                static_cast<long double>(
                    std::numeric_limits<part>::epsilon()),
                !m_binding.finite,
                noise);
            const expr_series_state            state = solver.solve();

            _answer          = expr_work<Work>::template to<part>(
                solver.best.value);
            report.error     = solver.best.error;
            report.terms     = solver.read;
            report.method    = solver.best.method;
            report.precision = _precision;

            return state;
        }

        // in_pairs, in_wide
        //   the series in pairs of doubles, and in long double.
        expr_series_state
        in_pairs(
            const expr_bound_function<Type>& _body,
            part&                            _answer
        );

        expr_series_state
        in_wide(
            expr_bound_function<Type>& _body,
            part&                      _answer
        );

        const expr_program_binding<Type>&         m_binding;
        dj_math_imax                              m_first;
        const expr_context&                       m_context;
        std::shared_ptr<const expr_program<wide> > m_wide;
    };

NS_END  // internal

// 1.3    expr_program
//------------------------------------------------------------------------------
// expr_program
//   class: a term compiled for Type, float, double or long double or the
// math::complex of one: its steps in the fold's order, its constants in
// Type, its variables' names in their slots' order, and the stack's
// greatest depth. A run is const and keeps nothing between runs, so one
// program may be run on many threads at once. A program made by default
// has no variable and runs to a NaN. Made by expr_compile.
template<typename Type>
class expr_program
{
public:
    typedef internal::expr_program_ops<Type> ops;
    typedef typename ops::carrier            carrier;
    typedef typename ops::answer             answer_type;

    // a NaN, of no variable.
    expr_program()
        : m_steps(),
          m_constants(),
          m_variables(),
          m_first(),
          m_bindings(),
          m_depth(1)
    {
        const internal::expr_program_step nan = {
            internal::expr_program_code::nan, expr_op_kind::pos, 0, 0,
            D_NULLPTR };

        m_steps.push_back(nan);
    }

    // variables
    //   the variables' names, in the order run takes their values.
    D_NODISCARD const std::vector<std::string>&
    variables() const D_NOEXCEPT
    {
        return m_variables;
    }

    // size, depth
    //   the program's steps, and the greatest depth its stack reaches.
    D_NODISCARD std::size_t
    size() const D_NOEXCEPT
    {
        return m_steps.size();
    }

    D_NODISCARD std::size_t
    depth() const D_NOEXCEPT
    {
        return m_depth;
    }

    // run
    //   the term's value at _values, one for each of variables(), in its
    // order, under _context: Type's own numbers, which only a program of a
    // floating-point type takes; or math::values, each taken as the fold
    // takes a bound value.
    D_NODISCARD answer_type
    run(
        const Type*         _values,
        const expr_context& _context = expr_context()
    ) const
    {
        D_STATIC_ASSERT(internal::expr_floating<Type>::value,
                        "expr_program<Type>::run: Type's own numbers are a "
                        "program's values in float, double or long double; "
                        "in a complex type, run takes math::values, which "
                        "say which numbers are real.");

        return ops::answer_of(run_carried(_values, _context));
    }

    D_NODISCARD answer_type
    run(
        const value*        _values,
        const expr_context& _context = expr_context()
    ) const
    {
        internal::expr_operands<carrier> carried(m_variables.size());

        // each value as the fold takes it
        for (std::size_t i = 0; i < m_variables.size(); ++i)
        {
            carried[i] = ops::typed::bound(_values[i]);
        }

        return ops::answer_of(run_carried(carried.data(), _context));
    }

    D_NODISCARD answer_type
    run(
        const std::vector<value>& _values,
        const expr_context&       _context = expr_context()
    ) const
    {
        return run(_values.data(), _context);
    }

    // run
    //   the term's value at _bindings, which give the variables theirs by
    // name, as the fold reads them; or unbound_variable for the first variable
    // the term reads, in the fold's order, that they do not name; or, where
    // _context asks for it, the error of the first call that has no value,
    // which the runs at values, with no error to give, make a NaN.
    D_NODISCARD expr_result<answer_type>
    run(
        const expr_bindings& _bindings,
        const expr_context&  _context = expr_context()
    ) const
    {
        internal::expr_operands<carrier> carried(m_variables.size());
        std::size_t                      missing = m_variables.size();

        // each variable's binding as the fold takes it, a NaN in a slot the
        // term does not read; the first read of those unbound
        for (std::size_t i = 0; i < m_variables.size(); ++i)
        {
            const value* bound = _bindings.find(m_variables[i]);

            if (bound != D_NULLPTR)
            {
                carried[i] = ops::typed::bound(*bound);
            }
            else
            {
                carried[i] = ops::typed::nan();

                if ( (m_first[i] != never()) &&
                     ( (missing == m_variables.size()) ||
                       (m_first[i] < m_first[missing]) ) )
                {
                    missing = i;
                }
            }
        }

        // a variable read and not bound: the fold's error
        if (missing < m_variables.size())
        {
            return err<answer_type, expr_error>(
                internal::expr_unbound(m_variables[missing]));
        }

        internal::expr_program_note note;
        const answer_type           found = ops::answer_of(
            run_carried(carried.data(), _context, &note));

        // a call of no value, asked for as an error
        if ( (note.failed) &&
             (_context.failures == expr_failure::error) )
        {
            return err<answer_type, expr_error>(note.error);
        }

        return ok<answer_type, expr_error>(found);
    }

private:
    typedef typename ops::part part;

    friend class internal::expr_program_builder<Type>;
    friend struct internal::expr_bound_function<Type>;

    // never
    //   the place in the order of reads of a variable no step reads.
    static std::size_t
    never()
    {
        return static_cast<std::size_t>(-1);
    }

    // run_carried
    //   the steps, on the variables' carriers _x: the stack in the frame
    // where the depth allows, else in a vector; and what the binding calls
    // say of themselves in _note, where it is not null.
    carrier
    run_carried(
        const carrier*               _x,
        const expr_context&          _context,
        internal::expr_program_note* _note = D_NULLPTR
    ) const
    {
        // the stack: in the frame, or on the heap past the knob
        if (m_depth <= D_CFG_MATH_EXPR_PROGRAM_STACK)
        {
            carrier frame[D_CFG_MATH_EXPR_PROGRAM_STACK];

            return steps_on(frame, _x, _context, _note);
        }

        std::vector<carrier> heap(m_depth);

        return steps_on(heap.data(), _x, _context, _note);
    }

    // steps_on
    //   each step in turn on _stack, from empty; the answer, its one entry.
    carrier
    steps_on(
        carrier*                     _stack,
        const carrier*               _x,
        const expr_context&          _context,
        internal::expr_program_note* _note
    ) const
    {
        typedef internal::expr_program_code code;

        std::size_t top = 0;

        // each step: push, or take its operands and push what they give
        for (std::size_t i = 0; i < m_steps.size(); ++i)
        {
            const internal::expr_program_step& step = m_steps[i];

            switch (step.code)
            {
                case code::constant:
                    _stack[top++] = m_constants[step.index];
                    break;
                case code::variable:
                    _stack[top++] = _x[step.index];
                    break;
                case code::apply:
                    top           -= step.arity;
                    _stack[top]    = ops::apply(step.op, &_stack[top],
                                                step.arity, _context);
                    ++top;
                    break;
                case code::call:
                    top           -= step.arity;
                    _stack[top]    = ops::call(*step.function, &_stack[top],
                                               step.arity, _context);
                    ++top;
                    break;
                case code::bind:
                    top           -= step.arity;
                    _stack[top]    = bound(m_bindings[step.index],
                                           &_stack[top], step.arity, _x,
                                           _context, _note);
                    ++top;
                    break;
                case code::nan:
                default:
                    top           -= step.arity;
                    _stack[top++]  = ops::typed::nan();
                    break;
            }
        }

        return _stack[0];
    }

    // bound
    //   the call _binding at its _n bounds _at, the variables' carriers _x:
    // its body's slots filled from them, then its sum, product, series or
    // limit. A NaN, the type's domain error, and its error in _note, where a
    // bound is not real, a sum's or a series' is not whole, a sum has more
    // terms than _context allows, or a series or a limit does not converge.
    carrier
    bound(
        const internal::expr_program_binding<Type>& _binding,
        const carrier*                              _at,
        std::size_t                                 _n,
        const carrier*                              _x,
        const expr_context&                         _context,
        internal::expr_program_note*                _note
    ) const
    {
        typedef internal::expr_work<part> work;

        internal::expr_operands<carrier> slots(_binding.slots.size() + 1);

        // the caller's variables the body reads
        for (std::size_t i = 0; i < _binding.slots.size(); ++i)
        {
            slots[i + 1] = _x[_binding.slots[i]];
        }

        // a bound off the real line
        for (std::size_t i = 0; i < _n; ++i)
        {
            if (!ops::is_real(_at[i]))
            {
                return failed(_binding, _note, expr_status::bad_bound,
                              "a bound that is no real number");
            }
        }

        internal::expr_bound_function<Type> body = { *_binding.body,
                                                     slots.data(), _context,
                                                     _note, true, false };
        const part                          from = ops::real_of(_at[0]);
        const part                          to   = ops::real_of(_at[_n - 1]);
        const bool                          ends =
            ( (work::finite(to)) || (!(to > part(0.0))) );
        dj_math_imax                        first = 0;
        dj_math_imax                        last  = 0;

        // a limit, or a series, or a sum to infinity
        if (_binding.binding == expr_binding::limit)
        {
            return bound_limit(_binding, body, from, _context, _note,
                               typed_tag());
        }

        // a first index that is none
        if (!internal::expr_index_in(from, first))
        {
            return failed(_binding, _note, expr_status::bad_bound,
                          "a first index that is no whole number");
        }

        if ( (_binding.binding == expr_binding::series)  ||
             ( (_binding.binding == expr_binding::sum) && (!ends) ) )
        {
            return bound_series(_binding, body, first, _context, _note,
                                typed_tag());
        }

        // a last index that is none, or too many terms
        if (!internal::expr_index_in(to, last))
        {
            return failed(_binding, _note, expr_status::bad_bound,
                          "a last index that is no whole number");
        }

        if ( (_context.most_terms != 0)  &&
             (last >= first)             &&
             (static_cast<dj_math_umax>(last) -
                  static_cast<dj_math_umax>(first) >=
                  _context.most_terms) )
        {
            return failed(_binding, _note, expr_status::too_many_terms,
                          "more than " +
                              std::to_string(_context.most_terms) +
                              " terms");
        }

        return ( (_binding.binding == expr_binding::sum)
                     ? bound_sum(body, first, last, _context)
                     : bound_product(body, first, last, _context) );
    }

    // failed
    //   a call that has no value: a NaN, and its error in _note.
    static carrier
    failed(
        const internal::expr_program_binding<Type>& _binding,
        internal::expr_program_note*                _note,
        expr_status                                 _status,
        const std::string&                          _what
    )
    {
        if (_note != D_NULLPTR)
        {
            _note->fail(_binding.binding, _binding.variable, _status, _what);
        }

        return ops::typed::nan();
    }

    // bound_sum, bound_product
    //   the sum and the product of _body's values from _first to _last, the
    // sum of each part as summation.hpp's entry adds, plainly or
    // compensated.
    static carrier
    bound_sum(
        internal::expr_bound_function<Type>& _body,
        dj_math_imax                         _first,
        dj_math_imax                         _last,
        const expr_context&                  _context
    )
    {
        typedef internal::expr_compensated<part> running;

        const bool compensated = ( _context.sums.summation ==
                                       expr_summation::compensated );
        running    real(compensated);
        running    imaginary(compensated);

        // each index, the last checked before it is passed
        for (dj_math_imax k = _first; _first <= _last; ++k)
        {
            const carrier term = _body.at(
                internal::expr_work<part>::of_index(k));

            real.add(ops::real_of(term));
            imaginary.add(ops::imaginary_of(term));

            if (k == _last)
            {
                break;
            }
        }

        return ops::of_parts(real.total(), imaginary.total(), _body.real);
    }

    static carrier
    bound_product(
        internal::expr_bound_function<Type>& _body,
        dj_math_imax                         _first,
        dj_math_imax                         _last,
        const expr_context&                  _context
    )
    {
        carrier factors[2] = { ops::of_parts(part(1.0), part(0.0), true),
                               ops::of_parts(part(1.0), part(0.0), true) };

        // each index, the last checked before it is passed
        for (dj_math_imax k = _first; _first <= _last; ++k)
        {
            factors[1] = _body.at(internal::expr_work<part>::of_index(k));
            factors[0] = ops::apply(expr_op_kind::mul, factors, 2, _context);

            if (k == _last)
            {
                break;
            }
        }

        return factors[0];
    }

    // bound_series, bound_limit
    //   the series of _body from _first on, and its limit at _point, of its
    // real parts, and of its imaginary ones where a value was not real; a
    // NaN, and its error in _note, where either does not converge. A program
    // in pairs has no limit, and its series are summed to 84 bits or are a
    // NaN, for the series it is the body of to compute in another type.
    typedef std::integral_constant<bool, ops::typed::is_type> typed_tag;

    static carrier
    bound_series(
        const internal::expr_program_binding<Type>& _binding,
        internal::expr_bound_function<Type>&        _body,
        dj_math_imax                                _first,
        const expr_context&                         _context,
        internal::expr_program_note*                _note,
        std::true_type                              _typed
    )
    {
        static_cast<void>(_typed);

        part                           parts[2] = { part(0.0), part(0.0) };
        internal::expr_series_run<Type> run(_binding, _first, _context);

        for (int i = 0; i < 2; ++i)
        {
            _body.imaginary = (i == 1);

            const bool found = run.sum(_body, parts[i]);

            if (_note != D_NULLPTR)
            {
                _note->settled = found;
                _note->report  = run.report;
            }

            if (!found)
            {
                return failed(_binding, _note, expr_status::no_convergence,
                              "no sum within the tolerance");
            }

            // every value real: no imaginary part to sum
            if (_body.real)
            {
                break;
            }
        }

        return ops::of_parts(parts[0], parts[1], _body.real);
    }

    static carrier
    bound_series(
        const internal::expr_program_binding<Type>& _binding,
        internal::expr_bound_function<Type>&        _body,
        dj_math_imax                                _first,
        const expr_context&                         _context,
        internal::expr_program_note*                _note,
        std::false_type                             _typed
    )
    {
        typedef internal::expr_bound_function<Type> function;

        static_cast<void>(_note);
        static_cast<void>(_typed);

        const long double   unit    = std::ldexp(1.0L, -84);
        expr_series_options options = _context.series;

        options.tolerance = unit;

        internal::expr_series_solver<Type, function> solver(
            _body, _first, options, unit, !_binding.finite,
            ( (_binding.nested) ? unit
                                : ( (_binding.plain)
                                        ? std::ldexp(1.0L, -100)
                                        : 0.0L ) ));

        return ( (solver.solve() == internal::expr_series_state::found)
                     ? ops::of_parts(solver.best.value, part(0.0), true)
                     : ops::typed::nan() );
    }

    static carrier
    bound_limit(
        const internal::expr_program_binding<Type>& _binding,
        internal::expr_bound_function<Type>&        _body,
        typename ops::part                          _point,
        const expr_context&                         _context,
        internal::expr_program_note*                _note,
        std::true_type                              _typed
    )
    {
        static_cast<void>(_typed);

        part               parts[2] = { part(0.0), part(0.0) };
        expr_limit_options options  = _context.limits;

        options.side = ( (_binding.sided) ? _binding.side
                                          : options.side );

        for (int i = 0; i < 2; ++i)
        {
            _body.imaginary = (i == 1);

            const expr_result<part> found =
                internal::expr_limit_with(_body, _point, options,
                                          _binding.variable);

            if (found.is_err())
            {
                return failed(_binding, _note, found.error().status,
                              "no value settled on");
            }

            parts[i] = found.value();

            // every value real: no imaginary part to find
            if (_body.real)
            {
                break;
            }
        }

        return ops::of_parts(parts[0], parts[1], _body.real);
    }

    static carrier
    bound_limit(
        const internal::expr_program_binding<Type>& _binding,
        internal::expr_bound_function<Type>&        _body,
        typename ops::part                          _point,
        const expr_context&                         _context,
        internal::expr_program_note*                _note,
        std::false_type                             _typed
    )
    {
        static_cast<void>(_binding);
        static_cast<void>(_body);
        static_cast<void>(_point);
        static_cast<void>(_context);
        static_cast<void>(_note);
        static_cast<void>(_typed);

        return ops::typed::nan();
    }

    std::vector<internal::expr_program_step>           m_steps;
    std::vector<carrier>                               m_constants;
    std::vector<std::string>                           m_variables;
    std::vector<std::size_t>                           m_first;
    std::vector<internal::expr_program_binding<Type> > m_bindings;
    std::size_t                                        m_depth;
};

NS_INTERNAL

    // at
    //   the body's value where its variable is _point.
    template<typename Type>
    typename expr_bound_function<Type>::carrier
    expr_bound_function<Type>::at(
        part _point
    )
    {
        slots[0] = ops::of_parts(_point, part(0.0), true);

        const carrier found = body.run_carried(slots, context, note);

        real = ( (real) && (ops::is_real(found)) );

        return found;
    }

    // expr_series_run<Type>'s in_pairs, in_wide and sum
    //   its body's variables taken into the working type, their values
    // exactly.
    template<typename Type>
    expr_series_state
    expr_series_run<Type>::in_pairs(
        const expr_bound_function<Type>& _body,
        part&                            _answer
    )
    {
#if D_INTERNAL_MATH_EXPR_PAIRS
        const std::size_t        n = m_binding.names.size();
        expr_operands<expr_pair> slots(n);

        // each a real number
        for (std::size_t i = 1; i < n; ++i)
        {
            if (!ops::is_real(_body.slots[i]))
            {
                return expr_series_state::not_finite;
            }

            slots[i] = expr_pair_of_long(static_cast<long double>(
                ops::real_of(_body.slots[i])));
        }

        expr_bound_function<expr_pair> f = { *m_binding.pairs, slots.data(),
                                             m_context, D_NULLPTR, true,
                                             false };

        return sum_of<expr_pair>(f, expr_working_precision::pairs, _answer);
#else
        static_cast<void>(_body);
        static_cast<void>(_answer);

        return expr_series_state::not_finite;
#endif  // D_INTERNAL_MATH_EXPR_PAIRS
    }

    template<typename Type>
    expr_series_state
    expr_series_run<Type>::in_wide(
        expr_bound_function<Type>& _body,
        part&                      _answer
    )
    {
        typedef expr_program_ops<wide> wide_ops;

        const std::size_t                      n = m_binding.names.size();
        expr_operands<typename wide_ops::carrier> slots(n);

        if (!m_wide)
        {
            m_wide = expr_program_of<wide>(m_binding.term, m_binding.names);
        }

        if (!m_wide)
        {
            return expr_series_state::not_finite;
        }

        for (std::size_t i = 1; i < n; ++i)
        {
            slots[i] = wide_ops::of_parts(
                static_cast<long double>(ops::real_of(_body.slots[i])),
                static_cast<long double>(ops::imaginary_of(_body.slots[i])),
                ops::is_real(_body.slots[i]));
        }

        expr_bound_function<wide> f = { *m_wide, slots.data(), m_context,
                                        D_NULLPTR, true, _body.imaginary };
        const expr_series_state   state =
            sum_of<long double>(f, expr_working_precision::wide, _answer);

        // found here, its values real or not are what the call's are
        if (state != expr_series_state::not_finite)
        {
            _body.real = ( (_body.real) && (f.real) );
        }

        return state;
    }

    template<typename Type>
    bool
    expr_series_run<Type>::sum(
        expr_bound_function<Type>& _body,
        part&                      _answer
    )
    {
        const int              digits    = std::numeric_limits<part>::digits;
        expr_working_precision precision = m_context.series.precision;
        expr_series_state      state     = expr_series_state::not_finite;

        // in pairs, real terms of a type of fewer bits
        if ( (precision == expr_working_precision::pairs)  &&
             (m_binding.pairs)                             &&
             (!_body.imaginary)                            &&
             (digits < 100) )
        {
            state = in_pairs(_body, _answer);
        }

        // in long double, where it is wider
        if ( (state == expr_series_state::not_finite)    &&
             (precision != expr_working_precision::own)  &&
             (digits < std::numeric_limits<long double>::digits) )
        {
            state = in_wide(_body, _answer);
        }

        // in its own, whose answer a term that is no number is
        if (state == expr_series_state::not_finite)
        {
            state = sum_of<part>(_body, expr_working_precision::own, _answer);
        }

        return (state != expr_series_state::unsettled);
    }

NS_END  // internal


//==============================================================================
// 2.  COMPILING
//==============================================================================

// 2.1    A term's variables
//------------------------------------------------------------------------------
// 2.1.1
// expr_variables
/**
 * @brief A term's variables, each once, in the order the fold first reads
 *        them, left to right: the slots expr_compile gives them. A variable
 *        a call binds, as sum's index, is the call's, not the term's.
 *
 * @param[in] _term  the term.
 * @return the names, none for a term made by default.
 */
D_NODISCARD inline std::vector<std::string>
expr_variables(
    const expr_term& _term
)
{
    std::vector<std::string> names;

    // no term: no variable
    if (!_term.empty())
    {
        internal::expr_read_variables(_term, names);
    }

    return names;
}

// 2.2    The compiler
//------------------------------------------------------------------------------
NS_INTERNAL

    // 2.2.1
    // expr_program_builder
    //   class: a program being written, one step at a time, in the fold's
    // order, and the first error the fold would give, after which nothing is
    // written: leaf writes a leaf's step, application an operation's; each
    // returns the stack's depth its subterm reaches.
    template<typename Type>
    class expr_program_builder
    {
    public:
        typedef expr_program_ops<Type>     ops;
        typedef typename ops::typed        typed;
        typedef typename ops::carrier      carrier;

        explicit expr_program_builder(
            const std::vector<std::string>& _variables
        )
            : m_program(),
              m_reads(0),
              m_failed(false),
              m_error()
        {
            m_program.m_steps.clear();
            m_program.m_variables = _variables;
            m_program.m_first.assign(_variables.size(),
                                     expr_program<Type>::never());
        }

        // term
        //   the steps of _term, each operand's before its operation's, or
        // its first error; the stack's depth they reach.
        std::size_t
        term(
            const expr_term& _term
        )
        {
            return expr_fold<std::size_t>(
                _term,
                // a leaf: its value, or its slot
                [this](const expr_atom& _atom) -> std::size_t
                {
                    return leaf(_atom);
                },
                // an application: its step, after its operands'
                [this](const expr_op&                  _op,
                       const std::vector<std::size_t>& _depths)
                    -> std::size_t
                {
                    return application(_op, _depths);
                },
                // a binding call: its body's program, then its step
                [this](const expr_term&               _call,
                       const expr_result<expr_bound>& _bound) -> std::size_t
                {
                    static_cast<void>(_call);

                    return binding(_bound);
                });
        }

        // binding
        //   a binding call: its body compiled, a program of its own whose
        // first variable is the one it binds, then its bounds' steps and
        // its own; or the first error, its body's before its bounds'. A
        // Taylor polynomial is a term's work, not a program's (S734).
        std::size_t
        binding(
            const expr_result<expr_bound>& _bound
        )
        {
            // a call that binds badly
            if (_bound.is_err())
            {
                fail(_bound.error());

                return 1;
            }

            const expr_bound& bound = _bound.value();

            if (bound.binding == expr_binding::taylor)
            {
                fail(expr_error(expr_status::not_expanded,
                                expr_no_offset,
                                "taylor is written out by expr_expand "
                                "before a fold"));

                return 1;
            }

            const std::size_t          n     = bound.bounds.size();
            std::size_t                depth = 1;
            std::vector<std::string>   read;
            std::vector<std::string>   names(1, bound.variable);
            expr_program_binding<Type> made  = {
                bound.binding, std::shared_ptr<const expr_program<Type> >(),
                std::vector<std::size_t>(), bound.variable, bound.sided,
                bound.side, bound.body, std::vector<std::string>(), false,
                false, false,
                std::shared_ptr<const expr_program<expr_pair> >() };

            // in pairs, no limit
            if ( (!typed::is_type) &&
                 (bound.binding == expr_binding::limit) )
            {
                fail(expr_not_yet_error("a limit in pairs"));

                return 1;
            }

            expr_read_variables(bound.body, read);

            // the variables of this program's the body reads; one of no slot
            // is left out, for the body's compiler to find unbound
            for (std::size_t i = 0; i < read.size(); ++i)
            {
                const std::size_t slot = slot_of(read[i]);

                if ( (read[i] != bound.variable) &&
                     (slot != expr_program<Type>::never()) )
                {
                    names.push_back(read[i]);
                    made.slots.push_back(slot);
                    note_read(slot);
                }
            }

            expr_program_builder<Type>              inner(names);
            const std::size_t                       reached =
                inner.term(bound.body);
            const expr_result<expr_program<Type> >  body    =
                inner.made(reached);

            if (body.is_err())
            {
                fail(body.error());

                return 1;
            }

            made.body  = std::make_shared<const expr_program<Type> >(
                body.value());
            made.names = names;

            note_series(bound, made);

            // the bounds, each above those before it
            for (std::size_t i = 0; i < n; ++i)
            {
                const std::size_t of = i + term(bound.bounds[i]);

                depth = ( (of > depth) ? of : depth );
            }

            push(expr_program_code::bind, expr_op_kind::call,
                 m_program.m_bindings.size(), n, D_NULLPTR);

            if (!m_failed)
            {
                m_program.m_bindings.push_back(made);
            }

            return depth;
        }

        // leaf
        //   a number's or a constant's value in Type, or a variable's slot;
        // a name of no constant, or a variable without a slot, the error.
        std::size_t
        leaf(
            const expr_atom& _atom
        )
        {
            // a number: its literal rounded once, as the fold rounds it
            if (_atom.kind == expr_atom_kind::number)
            {
                push_constant(typed::number(_atom));

                return 1;
            }

            // a constant: its value in Type
            if (_atom.kind == expr_atom_kind::constant)
            {
                const expr_result<const expr_named_constant*> constant =
                    expr_constant_of(_atom.text);

                if (constant.is_err())
                {
                    fail(constant.error());

                    return 1;
                }

                // no value in pairs of doubles, as im has none
                if ( (!typed::is_type) &&
                     (constant.value()->as_double !=
                          constant.value()->as_double) )
                {
                    fail(expr_not_yet_error("a constant in pairs"));

                    return 1;
                }

                push_constant(typed::constant(*constant.value()));

                return 1;
            }

            push_variable(_atom.text);

            return 1;
        }

        // application
        //   _op of operands whose subterms reach the depths _depths: the
        // fold's step, or its error.
        std::size_t
        application(
            const expr_op&                  _op,
            const std::vector<std::size_t>& _depths
        )
        {
            const std::size_t n     = _depths.size();
            std::size_t       depth = 1;

            // the deepest of the operands, each above those before it
            for (std::size_t i = 0; i < n; ++i)
            {
                depth = ( ((i + _depths[i]) > depth) ? (i + _depths[i])
                                                     : depth );
            }

            write_operation(_op, n);

            return depth;
        }

        // made
        //   the program, of the depth _depth; or the first error.
        expr_result<expr_program<Type> >
        made(
            std::size_t _depth
        )
        {
            if (m_failed)
            {
                return err<expr_program<Type>, expr_error>(m_error);
            }

            m_program.m_depth = _depth;

            return ok<expr_program<Type>, expr_error>(m_program);
        }

    private:
        // note_series
        //   what a series' run asks of its body, in _made: for a series, or a
        // sum whose last index may be an infinity.
        static void
        note_series(
            const expr_bound&           _bound,
            expr_program_binding<Type>& _made
        )
        {
            if ( (_bound.binding == expr_binding::series) ||
                 ( (_bound.binding == expr_binding::sum) &&
                   (!expr_is_number(_bound.bounds.back())) ) )
            {
                _made.nested = expr_holds_binding(_bound.body, false);
                _made.finite = expr_holds_binding(_bound.body, true);
                _made.plain  = is_plain(_bound.body);
                _made.pairs  = in_pairs(_bound.body, _made.names);
            }

            return;
        }

        // is_plain
        //   whether _term is arithmetic alone: + - * /, and whole powers to
        // the 16th.
        static bool
        is_plain(
            const expr_term& _term
        )
        {
            // a leaf
            if (!expr_is_application(_term))
            {
                return true;
            }

            const expr_op_kind            kind     = expr_op_of(_term).kind;
            const std::vector<expr_term>& operands = expr_operands_of(_term);
            bool                          plain    =
                ( (kind == expr_op_kind::add)  ||
                  (kind == expr_op_kind::sub)  ||
                  (kind == expr_op_kind::mul)  ||
                  (kind == expr_op_kind::div)  ||
                  (kind == expr_op_kind::neg)  ||
                  (kind == expr_op_kind::pos) );

            // a power
            if ( (kind == expr_op_kind::pow) && (operands.size() == 2) )
            {
                dj_math_imax n = 0;

                plain = ( (expr_is_number(operands[1]))             &&
                          (expr_atom_of(operands[1]).number.to(n))  &&
                          (n <= 16)                                 &&
                          (n >= -16) );
            }

            for (std::size_t i = 0; ( (plain) &&
                                      (i < operands.size()) ); ++i)
            {
                plain = is_plain(operands[i]);
            }

            return plain;
        }

        // in_pairs
        //   _body, whose variables are _names, compiled in pairs of doubles;
        // null where it has no value there, or a pair does not hold.
        static std::shared_ptr<const expr_program<expr_pair> >
        in_pairs(
            const expr_term&                _body,
            const std::vector<std::string>& _names
        )
        {
#if D_INTERNAL_MATH_EXPR_PAIRS
            // a pair's own: its series have none
            if (typed::is_type)
            {
                return expr_program_of<expr_pair>(_body, _names);
            }
#endif  // D_INTERNAL_MATH_EXPR_PAIRS

            static_cast<void>(_body);
            static_cast<void>(_names);

            return std::shared_ptr<const expr_program<expr_pair> >();
        }

        // slot_of
        //   the slot of the variable _name, or never() where it has none.
        std::size_t
        slot_of(
            const std::string& _name
        ) const
        {
            const std::vector<std::string>& names = m_program.m_variables;

            for (std::size_t i = 0; i < names.size(); ++i)
            {
                if (names[i] == _name)
                {
                    return i;
                }
            }

            return expr_program<Type>::never();
        }

        // note_read
        //   the variable in _slot read, its place in the order of reads
        // noted where it is its first.
        void
        note_read(
            std::size_t _slot
        )
        {
            if (m_program.m_first[_slot] == expr_program<Type>::never())
            {
                m_program.m_first[_slot] = m_reads;
            }

            ++m_reads;

            return;
        }

        // fail
        //   the first error the fold would give; nothing written after it.
        void
        fail(
            const expr_error& _error
        )
        {
            if (!m_failed)
            {
                m_failed = true;
                m_error  = _error;
            }

            return;
        }

        void
        push(
            expr_program_code    _code,
            expr_op_kind         _op,
            std::size_t          _index,
            std::size_t          _arity,
            const expr_function* _function
        )
        {
            const expr_program_step step = { _code, _op, _index, _arity,
                                             _function };

            if (!m_failed)
            {
                m_program.m_steps.push_back(step);
            }

            return;
        }

        void
        push_constant(
            const carrier& _value
        )
        {
            push(expr_program_code::constant, expr_op_kind::pos,
                 m_program.m_constants.size(), 0, D_NULLPTR);

            if (!m_failed)
            {
                m_program.m_constants.push_back(_value);
            }

            return;
        }

        // push_variable
        //   a variable's slot, its read noted; a name without a slot
        // unbound, as the fold's is without a binding.
        void
        push_variable(
            const std::string& _name
        )
        {
            const std::size_t slot = slot_of(_name);

            if (slot == expr_program<Type>::never())
            {
                fail(expr_unbound(_name));

                return;
            }

            note_read(slot);
            push(expr_program_code::variable, expr_op_kind::pos, slot, 0,
                 D_NULLPTR);

            return;
        }

        // write_operation
        //   the fold's step of _op of _n operands, as
        // expr_typed_application decides it: a literal bad_shape; indexing
        // a NaN; a call its function's evaluator; an operator of the
        // table's; any other the fold's error.
        void
        write_operation(
            const expr_op& _op,
            std::size_t    _n
        )
        {
            // a literal: no value in a type
            if (expr_is_literal(_op.kind))
            {
                fail(expr_error(expr_status::bad_shape,
                                expr_no_offset,
                                "expr_evaluate<Type>: a vector or a matrix "
                                "has no value in a type"));

                return;
            }

            // indexing: in a type no operand is a matrix, so a NaN
            if (_op.kind == expr_op_kind::index)
            {
                if (!expr_index_takes(_n))
                {
                    fail(expr_index_error(_n));

                    return;
                }

                push(expr_program_code::nan, _op.kind, 0, _n, D_NULLPTR);

                return;
            }

            // a call: its function's evaluator
            if (_op.kind == expr_op_kind::call)
            {
                const expr_result<const expr_function*> function =
                    expr_function_of(_op, _n);

                if (function.is_err())
                {
                    fail(function.error());

                    return;
                }

                // no evaluator in pairs of doubles
                if ( (!typed::is_type) &&
                     (function.value()->evaluate_pair == D_NULLPTR) )
                {
                    fail(expr_not_yet_error("a function in pairs"));

                    return;
                }

                push(expr_program_code::call, _op.kind, 0, _n,
                     function.value());

                return;
            }

            // an operator of the table's, on the operands it takes
            if (expr_takes(_op.kind, _n))
            {
                push(expr_program_code::apply, _op.kind, 0, _n, D_NULLPTR);

                return;
            }

            fail(expr_fold_error(_op, _n));

            return;
        }

        expr_program<Type> m_program;
        std::size_t        m_reads;
        bool               m_failed;
        expr_error         m_error;
    };

    // 2.2.2
    // expr_program_of
    //   function: _term compiled for Type, its variables _names, for a run's
    // own use: null where it does not compile.
    template<typename Type>
    std::shared_ptr<const expr_program<Type> >
    expr_program_of(
        const expr_term&                _term,
        const std::vector<std::string>& _names
    )
    {
        expr_program_builder<Type>              builder(_names);
        const std::size_t                       depth = builder.term(_term);
        const expr_result<expr_program<Type> >  made  = builder.made(depth);

        return ( (made.is_ok())
                     ? std::make_shared<const expr_program<Type> >(
                           made.value())
                     : std::shared_ptr<const expr_program<Type> >() );
    }

NS_END  // internal

// 2.3    expr_compile
//------------------------------------------------------------------------------
// expr_compile
/**
 * @brief A term compiled for Type, float, double or long double or the
 *        math::complex of one, to be run many times (S395).
 *
 * @param[in] _term       the term.
 * @param[in] _variables  the variables' names, in the order a run takes
 *                        their values; by default the term's own, in the
 *                        order the fold first reads them (expr_variables).
 * @return the program, whose runs give what expr_evaluate<Type> gives, bit
 *         for bit; or the error expr_evaluate<Type> would give with a
 *         binding for each name of _variables: the first, in the fold's
 *         order, of unbound_variable for a variable not among them,
 *         unknown_name, wrong_arity and bad_shape; or missing_operand for a
 *         term made by default.
 */
template<typename Type>
D_NODISCARD expr_result<expr_program<Type> >
expr_compile(
    const expr_term&                _term,
    const std::vector<std::string>& _variables
)
{
    D_STATIC_ASSERT(internal::expr_typed<Type>::is_type,
                    "expr_compile<Type>: Type is float, double or long "
                    "double, or the math::complex of one.");

    // no term: a term made by default
    if (_term.empty())
    {
        return err<expr_program<Type>, expr_error>(internal::expr_no_term());
    }

    internal::expr_program_builder<Type> builder(_variables);

    const std::size_t depth = builder.term(_term);

    return builder.made(depth);
}

template<typename Type>
D_NODISCARD expr_result<expr_program<Type> >
expr_compile(
    const expr_term& _term
)
{
    return expr_compile<Type>(_term, expr_variables(_term));
}

// 2.4    For the folds
//------------------------------------------------------------------------------
NS_INTERNAL

    // 2.4.1
    // expr_bound_in
    //   function: the value in Type of a binding call the fold meets, _bound,
    // its other variables _bindings': the call compiled and run once, so that
    // its body is folded once and run at each index or point. The first error
    // of the call, a variable no binding gives among them, or where _context
    // asks for it one that it has no value. What it says of itself in _note,
    // where that is not null.
    template<typename Type>
    typename expr_typed<Type>::carried
    expr_bound_in(
        const expr_result<expr_bound>& _bound,
        const expr_bindings&           _bindings,
        const expr_context&            _context,
        expr_program_note*             _note
    )
    {
        typedef expr_typed<Type>        typed;
        typedef typename typed::carrier carrier;

        std::vector<std::string> read;
        std::vector<std::string> names;

        // the variables it reads that have a value: any other is unbound
        if (_bound.is_ok())
        {
            expr_read_variables(expr_bound_term(_bound.value()), read);
        }

        for (std::size_t i = 0; i < read.size(); ++i)
        {
            if (_bindings.find(read[i]) != D_NULLPTR)
            {
                names.push_back(read[i]);
            }
        }

        expr_program_builder<Type>             builder(names);
        const std::size_t                      depth   =
            builder.binding(_bound);
        const expr_result<expr_program<Type> > program = builder.made(depth);

        if (program.is_err())
        {
            return err<carrier, expr_error>(program.error());
        }

        expr_operands<carrier> slots(names.size() + 1);

        for (std::size_t i = 0; i < names.size(); ++i)
        {
            slots[i] = typed::bound(*_bindings.find(names[i]));
        }

        expr_program_note  own;
        expr_program_note& note  = ( (_note != D_NULLPTR) ? *_note
                                                          : own );
        const carrier      found =
            expr_bound_function<Type>::run(program.value(),
                                           slots.data(),
                                           _context,
                                           &note);

        // no value, asked for as an error
        if ( (note.failed) &&
             (_context.failures == expr_failure::error) )
        {
            return err<carrier, expr_error>(note.error);
        }

        return ok<carrier, expr_error>(found);
    }

NS_END  // internal

NS_END  // math
NS_END  // djinterp

#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER


#endif  // DJINTERP_MATH_EXPR_PROGRAM_HPP
