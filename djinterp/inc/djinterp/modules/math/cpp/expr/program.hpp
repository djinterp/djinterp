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
* series, a limit or an integral is a program of its own, whose first slot is
* the variable the call binds, compiled once with the term; a run of the term
* runs it at each index or point, with the values of the term's variables it
* reads. A finite sum or product allocates nothing in its loop where its body's
* run does not. A call that has no value is a NaN, as the fold's is
* (evaluate.hpp), or where the context's failures asks for one an error of
* run(bindings); one of taylor is not_expanded, as the fold's.
*   IN A WORKING PRECISION. The body of a series, of a limit taken numerically,
* or of an integral, is compiled in pairs of doubles too (pair.hpp), where each
* function and constant it holds has a value there, and is run in them, so that
* its values have the digits the method spends; and a finite sum's or product's,
* where its options ask for pairs. A series in it is summed in pairs to 84 bits,
* and an integral computed to them. Where the body has no value in pairs, or not
* a finite one, or one of its values lost what it was past double's range
* (program_precision.hpp), or its values are not real, it is run in long double,
* compiled when a run first asks for it; and where a value is lost past every
* range there is, the call has none. These are compiled with the term by
* default, so that no run compiles; or at the first run that asks, or at each
* that does, which keeps nothing (expr_compiling, expr_compile's _when). What a
* first run makes it keeps once, whatever threads ask.
*   A LIMIT is taken by the rules where they know it (limit_exact.hpp), found
* when the bodies are compiled, for the side the call names, and is itself a
* program, run in the working precision too, so that what cancels in it costs
* no digits. The rules take the term's variables for any numbers, real ones
* where the type is; a limit they cannot tell for all of those is taken
* numerically, at the run's.
*   PIECEWISE computes its conditions in turn, and the branch of the first
* that holds; a run passes over every other's steps, as the fold does
* (evaluate.hpp).
*   THE CONTEXT is given to each run, and from it to each function's
* evaluator, as the fold gives it (S340).
*   IN A FINER PRECISION than its type's a term is run where its context asks
* for one (program_precision.hpp): in long double, in pairs of doubles, or in
* pairs where the errors of its own run may be too large.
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
* a working precision, and a failing call's error; its fourth, limits by the
* rules, limits and finite sums in a working precision, when each is made,
* and piecewise's branch taken alone. S708's chunk, 108: integrals.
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
* expr_context (evaluate.hpp's OPTIONS). expr_compile takes when a term's
* bodies are compiled in their working precision, an expr_compiling: with the
* term, by default, at a first run, or at each.
*
* CONFIGURATION
* -------------
*   D_CFG_MATH_EXPR_PROGRAM_STACK (modules/math/config/cpp/expr/cfg_expr.h):
* operands kept in the caller's frame before the heap, 32 by default.
* D_CFG_MATH_EXPR_BODIES: when bodies are compiled, where no caller says. With
* D_CFG_MATH_EXPR_COMPILED 1 sections 2 and 3 are the language's own source's
* alone. It compiles from C++11, as the language does.
*
*
* requires:  C++11 <--> C++26
* path:      /inc/djinterp/modules/math/cpp/expr/program.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.13
*                                                            revised: 2026.12.26
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  THE PROGRAM
    -----------
    1.  Its parts
         1.  expr_program_code
         2.  expr_program_step
         3.  expr_wide_of
         4.  expr_fine
         5.  expr_program_binding
         6.  expr_carrier_of
    2.  expr_program
    3.  The entries
         1.  expr_variables
         2.  expr_compile_as
         3.  expr_compile
2.  RUNNING IT
    ----------
    1.  What a run makes
         1.  expr_late
         2.  expr_late_program
         3.  expr_limit_answer
             expr_late_limit
    2.  How it computes in each type
         1.  expr_program_ops
         2.  expr_program_ops<math::complex<Type> >
         3.  expr_program_note
             expr_has_wider_range
             expr_left_range
             expr_note_range
         4.  expr_bound_function
         5.  expr_working_run
    3.  The run
         1.  expr_program_run
         2.  expr_bound_function<Type>::at
         3.  expr_working_run<Type>::in_pairs
             expr_working_run<Type>::in_wide
    4.  expr_program's members (precisely's in program_precision.hpp)
         1.  run
         2.  answered
             run_carried
3.  COMPILING
    ---------
    1.  The compiler
         1.  expr_program_builder
         2.  expr_program_of
    2.  expr_compile
         1.  expr_compile_as
    3.  For the folds
         1.  expr_bound_in
*/

#ifndef DJINTERP_MATH_EXPR_PROGRAM_HPP
#define DJINTERP_MATH_EXPR_PROGRAM_HPP 1

// djinterp
#include "../../../../cpp/djinterp.hpp" // framework root

#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// std
#include <cstddef>  // std::size_t
#include <memory>   // std::shared_ptr
#include <string>   // std::string
#include <vector>   // std::vector
// djinterp
#include "../../config/cpp/expr/cfg_expr.h"  // D_CFG_MATH_EXPR_BODIES,
                                             // D_INTERNAL_MATH_EXPR_DEFINED
#include "../complex.hpp"                    // math::complex<T>
#include "../math_common.hpp"                // NS_MATH
#include "../value.hpp"                      // value
#include "./binder.hpp"                      // expr_binding
#include "./evaluate.hpp"                    // expr_bindings, expr_computed,
                                             // expr_complex_carrier
#include "./expr_common.hpp"                 // expr_result
#include "./function_table.hpp"              // expr_function
#include "./operator.hpp"                    // expr_op_kind
#include "./pair.hpp"                        // expr_pair
#include "./summation_options.hpp"           // expr_compiling, expr_limit_side
#include "./term.hpp"                        // expr_term


NS_DJINTERP
NS_MATH


//==============================================================================
// 1.  THE PROGRAM
//==============================================================================

// forward declarations
template<typename Type>
class expr_program;

// 1.1    Its parts
//------------------------------------------------------------------------------
NS_INTERNAL

    // forward declarations
    struct expr_program_note;
    template<typename Work>
    class expr_late_program;
    template<typename Type>
    class expr_late_limit;
    template<typename Type>
    struct expr_bound_function;
    template<typename Type>
    class expr_program_builder;
    template<typename Type>
    class expr_program_run;
    template<typename Type>
    struct expr_finer;
    template<typename Type>
    class expr_ranged_body;
    template<typename Type>
    class expr_bounded_body;
    template<typename Type>
    struct expr_program_ops;
    template<typename Type>
    bool
    expr_held(
        const expr_program<Type>&                       _program,
        const typename expr_program_ops<Type>::carrier* _x,
        const expr_context&                             _context,
        expr_program_note*                              _note,
        typename expr_program_ops<Type>::carrier&       _found
    );
    template<typename Type>
    bool
    expr_has_none(
        const expr_program<Type>&                       _program,
        const typename expr_program_ops<Type>::carrier* _x,
        const expr_context&                             _context
    );
    template<typename Type>
    struct expr_pairs_for;
    inline bool
    expr_numbers_in_pairs(
        const expr_term& _term
    );

    // 1.1.1
    // expr_program_code
    //   enum: what a step does: push a constant, push a variable's value, or
    // take its operands from the stack and push what an operator, a
    // function's evaluator, a call that binds a variable, or indexing gives
    // of them; and for piecewise, take a condition and go on, or to another
    // step, by its truth; go to a step; or push the value of one whose
    // conditions all fail.
    enum class expr_program_code
    {
        constant,
        variable,
        apply,
        call,
        bind,
        nan,
        test,
        jump,
        nowhere
    };

    // 1.1.2
    // expr_program_step
    //   struct: one step: its code; an operator's kind; the constant's, the
    // variable's or the binding's index, or the step gone to, a test's where
    // its condition is false; the operands it takes from the stack, a binding
    // call's its bounds, or the step a test goes to where its condition is
    // unknown; a call's function, the standard table's, which lives as long as
    // the program; and what a bound on its error asks (program_precision.hpp):
    // whether its answer is exact, may jump where an operand moves, and may be
    // too small for a type, of operands that are not.
    struct expr_program_step
    {
        expr_program_code    code;
        expr_op_kind         op;
        std::size_t          index;
        std::size_t          arity;
        const expr_function* function;
        bool                 exact;
        bool                 jumps;
        bool                 shrinks;
    };

    // 1.1.3
    // expr_wide_of<Type>
    //   trait: the widest type a series, a limit or an integral of Type's is
    // computed in, long double or the math::complex of it.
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

    // 1.1.4
    // expr_fine
    //   type: what an integral's bounds are computed in, for the digits the
    // type has no place for: pairs of doubles, or long double where there are
    // none.
#if D_INTERNAL_MATH_EXPR_PAIRS
    typedef expr_pair   expr_fine;
#else
    typedef long double expr_fine;
#endif  // D_INTERNAL_MATH_EXPR_PAIRS

    // 1.1.5
    // expr_program_binding
    //   struct: a call that binds a variable, compiled: which it is; its body,
    // a program whose first variable is the one it binds; the slots of the
    // caller's variables the body reads, in the order of the body's from the
    // second; the variable's name; and a limit's side, where the call names
    // one. For a series whether its body holds a binding call of its own, and
    // one that is a finite sum or product, whether it is arithmetic alone, and
    // whether a number that it is written with strays past the range of pairs;
    // the body in pairs of doubles and in long double; an integral's bounds in
    // expr_fine, null for one that is a number the type holds as it is written,
    // or a variable; and a limit by the rules. The copies of a program share
    // its bodies, which no run changes.
    template<typename Type>
    struct expr_program_binding
    {
        typedef typename expr_wide_of<Type>::type wide_type;

        expr_binding                               binding;
        std::shared_ptr<const expr_program<Type> > body;
        std::vector<std::size_t>                   slots;
        std::string                                variable;
        bool                                       sided;
        expr_limit_side                            side;
        bool                                       nested;
        bool                                       finite;
        bool                                       plain;
        bool                                       strays;
        std::shared_ptr<const expr_late_program<expr_pair> > pairs;
        std::shared_ptr<const expr_late_program<expr_fine> > ends[2];
        std::shared_ptr<const expr_late_program<wide_type> > wide;
        std::shared_ptr<const expr_late_limit<Type> >        limit;
    };

    // 1.1.6
    // expr_carrier_of<Type>
    //   trait: what a run carries of a number of Type: the number, or in a
    // complex type the number and whether it is real.
    template<typename Type>
    struct expr_carrier_of
    {
        typedef Type type;
    };

    template<typename Type>
    struct expr_carrier_of<math::complex<Type> >
    {
        typedef expr_complex_carrier<Type> type;
    };

NS_END  // internal

// 1.2    expr_program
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
    typedef typename internal::expr_carrier_of<Type>::type carrier;
    typedef Type                                           answer_type;

    // a NaN, of no variable.
    expr_program()
        : m_steps(),
          m_constants(),
          m_variables(),
          m_first(),
          m_bindings(),
          m_finer(),
          m_depth(1)
    {
        const internal::expr_program_step nan = {
            internal::expr_program_code::nan, expr_op_kind::pos, 0, 0,
            D_NULLPTR, false, false, false };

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

        return answered(_values, _context);
    }

    D_NODISCARD answer_type
    run(
        const value*        _values,
        const expr_context& _context = expr_context()
    ) const;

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
    ) const;

private:
    template<typename Other>
    friend class internal::expr_program_run;
    friend class internal::expr_program_builder<Type>;
    friend struct internal::expr_bound_function<Type>;

    // never
    //   the place in the order of reads of a variable no step reads.
    static std::size_t
    never()
    {
        return static_cast<std::size_t>(-1);
    }

    // answered
    //   the answer of a run on the variables' carriers _x.
    answer_type
    answered(
        const carrier*      _x,
        const expr_context& _context
    ) const;

    // precisely
    //   run_carried in the precision _context asks for (program_precision.hpp),
    // the variables' values as they were given in _values, where it has any.
    carrier
    precisely(
        const carrier*                   _x,
        const std::vector<const value*>& _values,
        const expr_context&              _context,
        internal::expr_program_note&     _note
    ) const;

    // run_carried
    //   the same, the number as the fold carries it; and what the calls that
    // bind a variable say of themselves in _note, where it is not null.
    carrier
    run_carried(
        const carrier*               _x,
        const expr_context&          _context,
        internal::expr_program_note* _note = D_NULLPTR
    ) const;

    std::vector<internal::expr_program_step>           m_steps;
    std::vector<carrier>                               m_constants;
    std::vector<std::string>                           m_variables;
    std::vector<std::size_t>                           m_first;
    std::vector<internal::expr_program_binding<Type> > m_bindings;
    std::shared_ptr<const internal::expr_finer<Type> > m_finer;
    std::size_t                                        m_depth;
};

// 1.3    The entries
//------------------------------------------------------------------------------
// 1.3.1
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

NS_INTERNAL

    // 1.3.2
    // expr_compile_as
    //   function: 1.3.3's work, for a Type a fold computes in, which section 3
    // defines.
    template<typename Type>
    expr_result<expr_program<Type> >
    expr_compile_as(
        const expr_term&                _term,
        const std::vector<std::string>& _variables,
        expr_compiling                  _when
    );

NS_END  // internal

// 1.3.3
// expr_compile
/**
 * @brief A term compiled for Type, float, double or long double or the
 *        math::complex of one, to be run many times (S395).
 *
 * @param[in] _term       the term.
 * @param[in] _variables  the variables' names, in the order a run takes
 *                        their values; by default the term's own, in the
 *                        order the fold first reads them (expr_variables).
 * @param[in] _when       when the body of a series, a limit, an integral or a
 *                        sum is compiled in its working precision, and a
 *                        limit found by the rules: with the term by default,
 *                        so that a run compiles nothing; at the first run
 *                        that asks for it; or at each that does.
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
    const std::vector<std::string>& _variables,
    expr_compiling                  _when =
        static_cast<expr_compiling>(D_CFG_MATH_EXPR_BODIES)
)
{
    D_STATIC_ASSERT(internal::expr_computed<Type>::value,
                    "expr_compile<Type>: Type is float, double or long "
                    "double, or the math::complex of one.");

    return internal::expr_compile_as<Type>(_term, _variables, _when);
}

template<typename Type>
D_NODISCARD expr_result<expr_program<Type> >
expr_compile(
    const expr_term& _term,
    expr_compiling   _when =
        static_cast<expr_compiling>(D_CFG_MATH_EXPR_BODIES)
)
{
    return expr_compile<Type>(_term, expr_variables(_term), _when);
}

NS_END  // math
NS_END  // djinterp

#if D_INTERNAL_MATH_EXPR_DEFINED

// std
#include <atomic>       // std::atomic
#include <cmath>        // std::ldexp
#include <limits>       // std::numeric_limits
#include <type_traits>  // std::integral_constant
// djinterp
#include "../../c/core/math_common.h"  // dj_math_imax, dj_math_umax
#include "./limit_exact.hpp"           // expr_limit_exact
#include "./pair_function.hpp"         // expr_pair as an operand
#include "./program_task.hpp"          // expr_series_task, ...
#include "./quadrature_method.hpp"     // expr_quadrature_solver
#include "./quadrature_rule.hpp"       // expr_integrand_of, expr_rule_in
#include "./series_method.hpp"         // expr_series_solver
#include "./summation_method.hpp"      // expr_compensated, ...

NS_DJINTERP
NS_MATH


//==============================================================================
// 2.  RUNNING IT
//==============================================================================

// 2.1    What a run makes
//------------------------------------------------------------------------------
NS_INTERNAL

    // forward declarations
    template<typename Type>
    std::shared_ptr<const expr_program<Type> >
    expr_program_of(
        const expr_term&                _term,
        const std::vector<std::string>& _names
    );

    // 2.1.1
    // expr_late<Made>
    //   class: a thing made when it is first asked for, and kept for whoever
    // asks after; one asked for by many threads at once is made by some of
    // them, and one of those is kept.
    template<typename Made>
    class expr_late
    {
    public:
        typedef std::shared_ptr<const Made> pointer;

        expr_late()
            : m_kept(D_NULLPTR)
        {}

        ~expr_late()
        {
            delete m_kept.load();
        }

        // get
        //   what is kept, or where nothing is what _make gives, kept then.
        template<typename Make>
        const pointer&
        get(
            const Make& _make
        ) const
        {
            const pointer* kept = m_kept.load();

            if (kept == D_NULLPTR)
            {
                const pointer* made = new pointer(_make());

                // another thread's, where one was first
                if (m_kept.compare_exchange_strong(kept, made))
                {
                    return *made;
                }

                delete made;
            }

            return *kept;
        }

    private:
        expr_late(const expr_late&);
        expr_late& operator=(const expr_late&);

        mutable std::atomic<const pointer*> m_kept;
    };

    // 2.1.2
    // expr_late_program<Work>
    //   class: a call's body compiled in Work, a working precision of its
    // term's type, when a run first asks for it, or at each that does; null
    // where it has no value there.
    template<typename Work>
    class expr_late_program
    {
    public:
        typedef std::shared_ptr<const expr_program<Work> > pointer;

        expr_late_program(
            const expr_term&                _term,
            const std::vector<std::string>& _names,
            expr_compiling                  _when
        )
            : m_term(_term),
              m_names(_names),
              m_when(_when),
              m_made()
        {}

        pointer
        get() const
        {
            const auto make = [this]() -> pointer
                              {
                                  return expr_program_of<Work>(m_term,
                                                               m_names);
                              };

            return ( (m_when == expr_compiling::at_each_run)
                         ? make()
                         : m_made.get(make) );
        }

    private:
        expr_term                      m_term;
        std::vector<std::string>       m_names;
        expr_compiling                 m_when;
        expr_late<expr_program<Work> > m_made;
    };

    // 2.1.3
    // expr_limit_answer<Type>, expr_late_limit<Type>
    //   struct and class: a call's limit by the rules, compiled: what it comes
    // to, and where that is finite its program, of the caller's variables, in
    // Type, and in each working precision, compiled where a run asks for it;
    // and the same for each side, found when a run first asks for it, or at
    // each that does, or that asks with options of its own. Type's variables
    // real numbers, where Type is not a complex one.
    template<typename Type>
    struct expr_limit_answer
    {
        typedef typename expr_wide_of<Type>::type wide_type;

        expr_limit_reached                                   reached;
        std::shared_ptr<const expr_program<Type> >           program;
        std::shared_ptr<const expr_late_program<expr_pair> > pairs;
        std::shared_ptr<const expr_late_program<wide_type> > wide;
    };

    template<typename Type>
    class expr_late_limit
    {
    public:
        typedef std::shared_ptr<const expr_limit_answer<Type> > pointer;

        expr_late_limit(
            const expr_bound&               _bound,
            const std::vector<std::string>& _names,
            bool                            _real,
            expr_compiling                  _when
        )
            : m_bound(_bound),
              m_names(_names),
              m_declared(),
              m_when(_when),
              m_made()
        {
            for (std::size_t i = 0; ( (_real) && (i < _names.size()) ); ++i)
            {
                m_declared.at(_names[i], expr_domain::real);
            }
        }

        // point
        //   the point's term.
        const expr_term&
        point() const
        {
            return m_bound.bounds[0];
        }

        pointer
        get(
            const expr_limit_options& _options
        ) const
        {
            const expr_limit_options plain;
            const auto               make = [this, &_options]() -> pointer
                                            {
                                                return find(_options);
                                            };

            return ( ( (m_when == expr_compiling::at_each_run)  ||
                       (_options.steps != plain.steps)          ||
                       (_options.generic != plain.generic) )
                         ? make()
                         : m_made[static_cast<int>(_options.side) - 1].get(
                               make) );
        }

    private:
        pointer
        find(
            const expr_limit_options& _options
        ) const
        {
            const expr_limit_found   found  =
                expr_limit_exact(m_bound.body, m_bound.variable, point(),
                                 _options, m_declared);
            expr_limit_answer<Type>  answer;

            answer.reached = found.reached;

            // a term with no value in Type: not known
            if (found.reached == expr_limit_reached::finite)
            {
                answer.program = expr_program_of<Type>(found.term, m_names);
                answer.reached = ( (answer.program)
                                       ? answer.reached
                                       : expr_limit_reached::unknown );
            }

            // a constant or a variable alone: as it is in any of them
            if ( (answer.program)                   &&
                 (expr_is_application(found.term))  &&
                 (expr_typed<Type>::is_type) )
            {
                const expr_compiling when = expr_compiling::at_first_run;

#if D_INTERNAL_MATH_EXPR_PAIRS
                if (expr_pairs_for<Type>::fit(found.term))
                {
                    answer.pairs = std::make_shared<const expr_late_program<
                        expr_pair> >(found.term, m_names, when);
                }
#endif  // D_INTERNAL_MATH_EXPR_PAIRS
                answer.wide  = std::make_shared<const expr_late_program<
                    typename expr_limit_answer<Type>::wide_type> >(
                        found.term, m_names, when);
            }

            return std::make_shared<const expr_limit_answer<Type> >(answer);
        }

        expr_bound                         m_bound;
        std::vector<std::string>           m_names;
        expr_declarations                  m_declared;
        expr_compiling                     m_when;
        expr_late<expr_limit_answer<Type> > m_made[3];
    };

NS_END  // internal

// 2.2    How it computes in each type
//------------------------------------------------------------------------------
NS_INTERNAL

    // 2.2.1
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

        // truth, nowhere
        //   whether a condition is 1, true, 0, false, or 2, a NaN, unknown;
        // and what piecewise gives where every one of its is false.
        static int
        truth(
            const carrier& _x
        )
        {
            return typed::truth(_x);
        }

        static carrier
        nowhere(
            const expr_context& _context
        )
        {
            return typed::nowhere(_context);
        }

        static answer
        answer_of(
            const carrier& _x
        )
        {
            return _x;
        }
    };

    // 2.2.2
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

        static int
        truth(
            const carrier& _x
        )
        {
            return typed::truth(_x);
        }

        static carrier
        nowhere(
            const expr_context& _context
        )
        {
            return typed::nowhere(_context);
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

    // 2.2.3
    // expr_program_note
    //   struct: what a run's binding calls say of themselves: whether one had
    // no value, and the first's error; of the last series, limit or integral
    // to end, a call's own after any in its body, whether it had one, and its
    // report; and of a run in pairs whether a step left their range.
    struct expr_program_note
    {
        bool                   failed;
        expr_error             error;
        bool                   settled;
        expr_series_report     report;
        expr_limit_report      limit;
        expr_quadrature_report integral;
        bool                   left;

        expr_program_note()
            : failed(false),
              error(),
              settled(true),
              report(),
              limit(),
              integral(),
              left(false)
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

    // expr_has_wider_range, expr_left_range, expr_note_range
    //   functions: whether long double's range is wider than double's, which
    // is that of pairs; whether a step whose answer's magnitude is _made, its
    // operands' _a and _b, 1 for one it does not take, left a type's range: it
    // is no finite number, or where the step _shrinks below _least, under
    // which the type has not all its bits; but not where an operand is 0, of
    // which a 0 is right and an infinity a pole, or no finite number itself;
    // and that of _step, its answer _found of the operands _at, noted where
    // the type is pairs.
    inline bool
    expr_has_wider_range()
    {
        return (std::numeric_limits<long double>::max_exponent >
                    std::numeric_limits<double>::max_exponent);
    }

    inline bool
    expr_left_range(
        bool        _shrinks,
        long double _made,
        long double _a,
        long double _b,
        long double _least
    )
    {
        const long double most = (std::numeric_limits<long double>::max)();
        const bool        past = (_made > most);

        if ( (!(_a <= most)) ||
             (!(_b <= most)) )
        {
            return false;
        }

        return ( ( (past) || ( (_shrinks) && (_made < _least) ) ) &&
                 ( ( (_a > 0.0L) && (_b > 0.0L) )  ||
                   ( (!past) && (_made > 0.0L) ) ) );
    }

    template<typename Carrier>
    void
    expr_note_range(
        const expr_program_step& _step,
        const Carrier*           _at,
        const Carrier&           _found,
        expr_program_note*       _note
    )
    {
        static_cast<void>(_step);
        static_cast<void>(_at);
        static_cast<void>(_found);
        static_cast<void>(_note);

        return;
    }

#if D_INTERNAL_MATH_EXPR_PAIRS
    inline void
    expr_note_range(
        const expr_program_step& _step,
        const expr_pair*         _at,
        const expr_pair&         _found,
        expr_program_note*       _note
    )
    {
        const double size = std::fabs(_found.z.high);

        // nearly every one is an ordinary number
        if ( (_note == D_NULLPTR)  ||
             (_note->left)         ||
             ( (size >= 1.0e-270) &&
               (size <= (std::numeric_limits<double>::max)()) ) )
        {
            return;
        }

        _note->left = expr_left_range(
            _step.shrinks, size,
            (_step.arity > 0) ? std::fabs(_at[0].z.high) : 1.0,
            (_step.arity > 1) ? std::fabs(_at[1].z.high) : 1.0, 1.0e-270L);

        return;
    }
#endif  // D_INTERNAL_MATH_EXPR_PAIRS

    // 2.2.4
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

        // has_none
        //   whether the body has no value at the last point (expr_has_none).
        bool
        has_none() const
        {
            return expr_has_none(body, slots, context);
        }
    };

    // 2.2.5
    // expr_working_run<Type>
    //   class: a call's body's values given to a task, for each part of them:
    // in the working precision asked for, or the next one down where one is no
    // finite number there, or lost past its range: pairs of doubles, for a type
    // of fewer bits and a body and values that are real; long double, for a
    // type of fewer; and the type's own, where its range has what pairs lost.
    template<typename Type>
    class expr_working_run
    {
    public:
        typedef expr_program_ops<Type>            ops;
        typedef typename ops::carrier             carrier;
        typedef typename ops::part                part;
        typedef typename expr_wide_of<Type>::type wide;

        expr_working_run(
            const expr_program_binding<Type>& _binding,
            expr_working_precision            _precision,
            const expr_context&               _context
        )
            : m_binding(_binding),
              m_precision( (_precision == expr_working_precision::needed)
                               ? expr_working_precision::pairs
                               : _precision ),
              m_context(_context),
              m_lost(false),
              m_past(false),
              m_blur(0.0L)
        {}

        // run
        //   whether _task has a value of _body's, of the part it gives, written
        // to _answer; _body.real set as its values are.
        template<typename Task>
        bool
        run(
            Task&                      _task,
            expr_bound_function<Type>& _body,
            part&                      _answer
        )
        {
            const int         digits = std::numeric_limits<part>::digits;
            expr_series_state state  = expr_series_state::not_finite;

            // in pairs, real values of a type of fewer bits
            if ( (m_precision == expr_working_precision::pairs)  &&
                 (m_binding.pairs)                               &&
                 (!_body.imaginary)                              &&
                 (digits < 100) )
            {
                state = in_pairs(_task, _body, _answer);
            }

            // in long double, where it is wider
            if ( (state == expr_series_state::not_finite)      &&
                 (m_precision != expr_working_precision::own)  &&
                 (m_binding.wide)                              &&
                 (digits < std::numeric_limits<long double>::digits) )
            {
                state = in_wide(_task, _body, _answer);
            }

            // in its own, whose answer a value that is no number is; none of
            // the range of pairs has a value that they lost
            if (state == expr_series_state::not_finite)
            {
                if ( (m_lost) &&
                     (std::numeric_limits<part>::max_exponent <=
                          std::numeric_limits<double>::max_exponent) )
                {
                    return false;
                }

                state = task_in<Type>(_task, _body,
                                      expr_working_precision::own,
                                      (m_lost) || (m_past) || (strays()),
                                      _answer);

                // none within the tolerance: one as good as its values are, if
                // those have 12 digits or more
                if ( (state == expr_series_state::unsettled)  &&
                     (m_blur > 0.0L)                          &&
                     (m_blur <= std::ldexp(1.0L, -40))        &&
                     (set_blur(_task, m_blur)) )
                {
                    state = task_in<Type>(_task, _body,
                                          expr_working_precision::own, true,
                                          _answer);
                }
            }

            return (state == expr_series_state::found) ||
                   ( (state == expr_series_state::not_finite) &&
                     (keeps_not_finite(_task)) );
        }

        // has_lost
        //   whether in_pairs has no answer for what a value lost past the range
        // of pairs.
        bool
        has_lost() const
        {
            return m_lost;
        }

        // in_pairs, in_wide
        //   the same in pairs of doubles alone, not_finite where it has none,
        // or where a value left double's range and its answer with it; and in
        // long double, or the math::complex of it.
        template<typename Task>
        expr_series_state
        in_pairs(
            Task&                            _task,
            const expr_bound_function<Type>& _body,
            part&                            _answer
        );

        template<typename Task>
        expr_series_state
        in_wide(
            Task&                      _task,
            expr_bound_function<Type>& _body,
            part&                      _answer
        );

    private:
        // strays
        //   whether the body has no program in pairs, where they are asked for,
        // as a number that it is written with is past their range.
        bool
        strays() const
        {
            return ( (m_precision == expr_working_precision::pairs) &&
                     (m_binding.strays) );
        }

        // task_in
        //   _task of the values of _body, a program's in Of, in Of's working
        // type; each held to the bound on its error (expr_bounded_body) where
        // _held, or where the answer is 0, as values lost past a range give:
        // unsettled where they may be wrong altogether.
        template<typename Of,
                 typename Task>
        static expr_series_state
        task_in(
            Task&                    _task,
            expr_bound_function<Of>& _body,
            expr_working_precision   _precision,
            bool                     _held,
            part&                    _answer
        )
        {
            typedef typename expr_program_ops<Of>::part work;

            if (!_held)
            {
                expr_integrand<work>    f     = expr_integrand_of<work>(_body);
                const expr_series_state state =
                    _task.template in<work>(f, _precision, _answer);

                if ( (state != expr_series_state::found) ||
                     (_answer != part(0.0)) )
                {
                    return state;
                }
            }

            expr_bounded_body<Of>   values(_body, Task::weighs);
            expr_integrand<work>    f     = expr_integrand_of<work>(values);
            const expr_series_state state =
                _task.template in<work>(f, _precision, _answer);

            return ( (values.stands(state != expr_series_state::not_finite))
                         ? state
                         : expr_series_state::unsettled );
        }

        // set_blur
        //   whether _task takes what its values are off by, _blur.
        template<typename Task>
        static bool
        set_blur(
            Task&       _task,
            long double _blur
        )
        {
            static_cast<void>(_task);
            static_cast<void>(_blur);

            return false;
        }

        static bool
        set_blur(
            expr_series_task& _task,
            long double       _blur
        )
        {
            _task.blur = _blur;

            return true;
        }

        static bool
        set_blur(
            expr_integral_task& _task,
            long double         _blur
        )
        {
            _task.blur = _blur;

            return true;
        }

        // keeps_not_finite
        //   whether a value that is no finite number is the task's answer, as a
        // series' term is, and an integrand's, a NaN or an infinity.
        static bool
        keeps_not_finite(
            const expr_series_task& _task
        )
        {
            static_cast<void>(_task);

            return true;
        }

        static bool
        keeps_not_finite(
            const expr_limit_task& _task
        )
        {
            static_cast<void>(_task);

            return false;
        }

        static bool
        keeps_not_finite(
            const expr_integral_task& _task
        )
        {
            static_cast<void>(_task);

            return true;
        }

        const expr_program_binding<Type>& m_binding;
        expr_working_precision            m_precision;
        const expr_context&               m_context;
        bool                              m_lost;
        bool                              m_past;
        long double                       m_blur;
    };

NS_END  // internal

// 2.3    The run
//------------------------------------------------------------------------------
NS_INTERNAL

    // 2.3.1
    // expr_program_run<Type>
    //   class: a run of a program: its steps on the variables' carriers, and
    // the calls that bind a variable, each its body's program run at every
    // index or point it asks for.
    template<typename Type>
    class expr_program_run
    {
    public:
        typedef expr_program_ops<Type> ops;
        typedef typename ops::carrier  carrier;

        explicit expr_program_run(
            const expr_program<Type>& _program
        )
            : m_program(_program)
        {}

        // carried
        //   the steps, on the variables' carriers _x: the stack in the frame
        // where the depth allows, else in a vector; and what the binding calls
        // say of themselves in _note, where it is not null.
        carrier
        carried(
            const carrier*      _x,
            const expr_context& _context,
            expr_program_note*  _note
        ) const
        {
            // the stack: in the frame, or on the heap past the knob
            if (m_program.m_depth <= D_CFG_MATH_EXPR_PROGRAM_STACK)
            {
                carrier frame[D_CFG_MATH_EXPR_PROGRAM_STACK];

                return steps_on(frame, _x, _context, _note);
            }

            std::vector<carrier> heap(m_program.m_depth);

            return steps_on(heap.data(), _x, _context, _note);
        }

    protected:
        // steps, depth, constant, binding, taken
        //   the program's steps, and its stack's depth; its _i-th constant;
        // which call the _i-th that binds a variable is; and what the step
        // _step makes of its operands _at, an operator's, a function's, or a
        // call's that binds a variable.
        const std::vector<expr_program_step>&
        steps() const
        {
            return m_program.m_steps;
        }

        std::size_t
        depth() const
        {
            return m_program.m_depth;
        }

        const carrier&
        constant(
            std::size_t _i
        ) const
        {
            return m_program.m_constants[_i];
        }

        expr_binding
        binding(
            std::size_t _i
        ) const
        {
            return m_program.m_bindings[_i].binding;
        }

        carrier
        taken(
            const expr_program_step& _step,
            const carrier*           _at,
            const carrier*           _x,
            const expr_context&      _context,
            expr_program_note*       _note
        ) const
        {
            return ( (_step.code == expr_program_code::apply)
                         ? ops::apply(_step.op, _at, _step.arity, _context)
                         : ( (_step.code == expr_program_code::call)
                                 ? ops::call(*_step.function, _at, _step.arity,
                                             _context)
                                 : bound(m_program.m_bindings[_step.index],
                                         _at, _step.arity, _x, _context,
                                         _note) ) );
        }

    private:
        typedef typename ops::part part;

        // steps_on
        //   each step in turn on _stack, from empty; the answer, its one entry.
        carrier
        steps_on(
            carrier*            _stack,
            const carrier*      _x,
            const expr_context& _context,
            expr_program_note*  _note
        ) const
        {
            typedef expr_program_code code;

            std::size_t top = 0;

            // each step: push, or take its operands and push what they give
            for (std::size_t i = 0; i < m_program.m_steps.size(); ++i)
            {
                const expr_program_step& step = m_program.m_steps[i];

                switch (step.code)
                {
                    case code::constant:
                        _stack[top++] = m_program.m_constants[step.index];
                        break;
                    case code::variable:
                        _stack[top++] = _x[step.index];
                        break;
                    case code::apply:
                    case code::call:
                    case code::bind:
                    {
                        top -= step.arity;

                        const carrier found = taken(step, &_stack[top], _x,
                                                    _context, _note);

                        expr_note_range(step, &_stack[top], found, _note);
                        _stack[top++] = found;
                        break;
                    }
                    case code::test:
                    {
                        // a condition: true, on; false, to the next; a NaN, the
                        // answer, to the end
                        const int truth = ops::truth(_stack[top - 1]);

                        top -= ( (truth == 2) ? 0 : 1 );
                        i    = ( (truth == 1)
                                     ? i
                                     : ( (truth == 0) ? step.index
                                                      : step.arity ) - 1 );
                        break;
                    }
                    case code::jump:
                        i = step.index - 1;
                        break;
                    case code::nowhere:
                        _stack[top++] = ops::nowhere(_context);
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
        // its body's slots filled from them, then its sum, product, series,
        // limit or integral. A NaN, the type's domain error, and its error in
        // _note, where a bound is not real, a sum's or a series' is not whole,
        // a sum has more terms than _context allows, or a series, a limit or
        // an integral does not converge.
        carrier
        bound(
            const expr_program_binding<Type>& _binding,
            const carrier*                    _at,
            std::size_t                       _n,
            const carrier*                    _x,
            const expr_context&               _context,
            expr_program_note*                _note
        ) const
        {
            typedef expr_work<part> work;

            expr_operands<carrier> slots(_binding.slots.size() + 1);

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

            expr_bound_function<Type> body  = { *_binding.body, slots.data(),
                                                _context, _note, true, false };
            const part                from  = ops::real_of(_at[0]);
            const part                to    = ops::real_of(_at[_n - 1]);
            const bool                ends  =
                ( (work::finite(to)) || (!(to > part(0.0))) );
            dj_math_imax              first = 0;
            dj_math_imax              last  = 0;

            // a limit, an integral, or a series, or a sum to infinity
            if (_binding.binding == expr_binding::limit)
            {
                return bound_limit(_binding, body, from, _x, _context, _note);
            }

            if (_binding.binding == expr_binding::integral)
            {
                return bound_integral(_binding, body, from, to, _x, _context,
                                      _note, typed_tag());
            }

            // a first index that is none
            if (!expr_index_in(from, first))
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
            if (!expr_index_in(to, last))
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

            carrier answer = ops::typed::nan();

            if ( (_context.sums.summation == expr_summation::pairs) &&
                 (bound_in_pairs(_binding, body, first, last, _context, answer,
                                 typed_tag())) )
            {
                return answer;
            }

            return ( (_binding.binding == expr_binding::sum)
                         ? bound_sum(body, first, last, _context)
                         : bound_product(body, first, last, _context) );
        }

        // bound_in_pairs
        //   whether _body's values from _first to _last have a sum, or a
        // product, in pairs of doubles, or in long double where there are none
        // or a value was lost past their range, rounded once to _answer.
        static bool
        bound_in_pairs(
            const expr_program_binding<Type>& _binding,
            expr_bound_function<Type>&        _body,
            dj_math_imax                      _first,
            dj_math_imax                      _last,
            const expr_context&               _context,
            carrier&                          _answer,
            std::true_type                    _typed
        )
        {
            expr_sum_task          task   = {
                _first, _last, (_binding.binding == expr_binding::product) };
            expr_working_run<Type> run(
                _binding, expr_working_precision::pairs, _context);
            part                   answer = part(0.0);

            expr_series_state      state  = expr_series_state::not_finite;

            static_cast<void>(_typed);

            if (_binding.pairs)
            {
                state = run.in_pairs(task, _body, answer);
            }

            if ( ( (!_binding.pairs) || (run.has_lost()) )  &&
                 (_binding.wide)                            &&
                 (std::numeric_limits<part>::digits <
                      std::numeric_limits<long double>::digits) )
            {
                state = run.in_wide(task, _body, answer);
            }

            if ( (state != expr_series_state::found) ||
                 (!_body.real) )
            {
                return false;
            }

            _answer = ops::of_parts(answer, part(0.0), true);

            return true;
        }

        static bool
        bound_in_pairs(
            const expr_program_binding<Type>& _binding,
            expr_bound_function<Type>&        _body,
            dj_math_imax                      _first,
            dj_math_imax                      _last,
            const expr_context&               _context,
            carrier&                          _answer,
            std::false_type                   _typed
        )
        {
            static_cast<void>(_binding);
            static_cast<void>(_body);
            static_cast<void>(_first);
            static_cast<void>(_last);
            static_cast<void>(_context);
            static_cast<void>(_answer);
            static_cast<void>(_typed);

            return false;
        }

        // failed
        //   a call that has no value: a NaN, and its error in _note.
        static carrier
        failed(
            const expr_program_binding<Type>& _binding,
            expr_program_note*                _note,
            expr_status                       _status,
            const std::string&                _what
        )
        {
            if (_note != D_NULLPTR)
            {
                _note->fail(_binding.binding, _binding.variable, _status,
                            _what);
            }

            return ops::typed::nan();
        }

        // bound_sum, bound_product
        //   the sum and the product of _body's values from _first to _last, the
        // sum of each part as summation.hpp's entry adds, plainly or
        // compensated.
        static carrier
        bound_sum(
            expr_bound_function<Type>& _body,
            dj_math_imax               _first,
            dj_math_imax               _last,
            const expr_context&        _context
        )
        {
            typedef expr_compensated<part> running;

            const bool compensated = ( _context.sums.summation !=
                                           expr_summation::plain );
            running    real(compensated);
            running    imaginary(compensated);

            // each index, the last checked before it is passed
            for (dj_math_imax k = _first; _first <= _last; ++k)
            {
                const carrier term = _body.at(expr_work<part>::of_index(k));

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
            expr_bound_function<Type>& _body,
            dj_math_imax               _first,
            dj_math_imax               _last,
            const expr_context&        _context
        )
        {
            carrier factors[2] = { ops::of_parts(part(1.0), part(0.0), true),
                                   ops::of_parts(part(1.0), part(0.0), true) };

            // each index, the last checked before it is passed
            for (dj_math_imax k = _first; _first <= _last; ++k)
            {
                factors[1] = _body.at(expr_work<part>::of_index(k));
                factors[0] = ops::apply(expr_op_kind::mul, factors, 2,
                                        _context);

                if (k == _last)
                {
                    break;
                }
            }

            return factors[0];
        }

        // bound_series
        //   the series of _body from _first on, of its real parts, and of its
        // imaginary ones where a value was not real; a NaN, and its error in
        // _note, where it does not converge. A program in pairs' are summed to
        // 84 bits or are a NaN, for the series it is the body of to compute in
        // another type.
        typedef std::integral_constant<bool, ops::typed::is_type> typed_tag;

        static carrier
        bound_series(
            const expr_program_binding<Type>& _binding,
            expr_bound_function<Type>&        _body,
            dj_math_imax                      _first,
            const expr_context&               _context,
            expr_program_note*                _note,
            std::true_type                    _typed
        )
        {
            static_cast<void>(_typed);

            part                   parts[2] = { part(0.0), part(0.0) };
            expr_series_task       task     = {
                _first, _context.series, _binding.nested, _binding.finite,
                _binding.plain, expr_series_report(), 0.0L };
            expr_working_run<Type> run(
                _binding, _context.series.precision, _context);

            for (int i = 0; i < 2; ++i)
            {
                _body.imaginary = (i == 1);

                const bool found = run.run(task, _body, parts[i]);

                if (_note != D_NULLPTR)
                {
                    _note->settled = found;
                    _note->report  = task.report;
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
            const expr_program_binding<Type>& _binding,
            expr_bound_function<Type>&        _body,
            dj_math_imax                      _first,
            const expr_context&               _context,
            expr_program_note*                _note,
            std::false_type                   _typed
        )
        {
            static_cast<void>(_typed);

            expr_ranged_body<Type> values(_body.body, _body.slots,
                                          _binding.wide.get(), &_body.body,
                                          _context);
            expr_integrand<Type>   body    = expr_integrand_of<Type>(values);
            const long double      unit    = std::ldexp(1.0L, -84);
            expr_series_options    options = _context.series;

            options.tolerance = unit;

            expr_series_solver<Type, expr_integrand<Type> > solver(
                body, _first, options, unit, !_binding.finite,
                ( (_binding.nested) ? unit
                                    : ( (_binding.plain)
                                            ? std::ldexp(1.0L, -100)
                                            : 0.0L ) ));

            const carrier found =
                ( (solver.solve() == expr_series_state::found)
                      ? ops::of_parts(solver.best.value, part(0.0), true)
                      : ops::typed::nan() );

            values.note_range(_note, expr_work<Type>::finite(found));

            return found;
        }

        // bound_integral
        //   the integral of _body from _from to _to, of its real parts, and of
        // its imaginary ones where a value was not real; a NaN, and its error
        // in _note, where it does not converge. A rule that adapts takes the
        // bounds in pairs, with the digits the type has no place for, of the
        // variables' carriers _x. A program in pairs' are computed to 84 bits
        // by a rule that adapts, or are a NaN, for the call it is the body of
        // to compute in another type.
        carrier
        bound_integral(
            const expr_program_binding<Type>& _binding,
            expr_bound_function<Type>&        _body,
            part                              _from,
            part                              _to,
            const carrier*                    _x,
            const expr_context&               _context,
            expr_program_note*                _note,
            std::true_type                    _typed
        ) const
        {
            static_cast<void>(_typed);

            const expr_quadrature_options& options  = _context.integrals;
            const bool                     adapts   =
                expr_integral_task::adapts(options);
            part                           parts[2] = { part(0.0), part(0.0) };
            expr_integral_task             task     = {
                end_pair(_binding, 0, _from, adapts, _x, _context),
                end_pair(_binding, 1, _to, adapts, _x, _context),
                options, _binding.nested, _binding.plain,
                expr_quadrature_report(), 0.0L };
            expr_working_run<Type>         run(
                _binding,
                ( (adapts) ? options.precision
                           : expr_working_precision::own ),
                _context);

            for (int i = 0; i < 2; ++i)
            {
                _body.imaginary = (i == 1);

                const bool found = run.run(task, _body, parts[i]);

                if (_note != D_NULLPTR)
                {
                    _note->settled  = found;
                    _note->integral = task.report;
                }

                if (!found)
                {
                    return failed(_binding, _note, expr_status::no_convergence,
                                  "no integral within the tolerance");
                }

                // every value real: no imaginary part to integrate
                if (_body.real)
                {
                    break;
                }
            }

            return ops::of_parts(parts[0], parts[1], _body.real);
        }

        carrier
        bound_integral(
            const expr_program_binding<Type>& _binding,
            expr_bound_function<Type>&        _body,
            part                              _from,
            part                              _to,
            const carrier*                    _x,
            const expr_context&               _context,
            expr_program_note*                _note,
            std::false_type                   _typed
        ) const
        {
            static_cast<void>(_x);
            static_cast<void>(_typed);

            expr_ranged_body<Type>  values(_body.body, _body.slots,
                                           _binding.wide.get(), &_body.body,
                                           _context, true);
            const long double       unit    = std::ldexp(1.0L, -84);
            expr_quadrature_options options = _context.integrals;

            // one of the four rules is of the type's own
            if (!expr_integral_task::adapts(options))
            {
                return ops::typed::nan();
            }

            options.tolerance = 0.0L;
            options.epsilons  = 16;

            expr_quadrature_solver<Type> solver(
                expr_integrand_of<Type>(values),
                options,
                unit,
                ( (_binding.nested) ? unit
                                    : ( (_binding.plain)
                                            ? std::ldexp(1.0L, -100)
                                            : 0.0L ) ));

            const carrier found =
                ( (solver.solve(_from, _to) == expr_series_state::found)
                      ? ops::of_parts(solver.value, part(0.0), true)
                      : ops::typed::nan() );

            values.note_range(_note, expr_work<Type>::finite(found));

            return found;
        }

        // end_pair
        //   the _i'th bound of an integral in pairs: _end, the type's, or where
        // _asked and the bound is more than the type holds its own value in
        // expr_fine, if it is a finite number no step to which left double's
        // range, of the variables' carriers _x.
        expr_pair
        end_pair(
            const expr_program_binding<Type>& _binding,
            std::size_t                       _i,
            part                              _end,
            bool                              _asked,
            const carrier*                    _x,
            const expr_context&               _context
        ) const
        {
            typedef expr_work<expr_fine> work;

            const long double own = static_cast<long double>(_end);

            if ( (!_asked)             ||
                 (!_binding.ends[_i])  ||
                 (!expr_pair_finite(static_cast<double>(own))) )
            {
                return pair_of(own);
            }

            const std::shared_ptr<const expr_program<expr_fine> > program =
                _binding.ends[_i]->get();
            const std::size_t        n = m_program.m_variables.size();
            expr_operands<expr_fine> slots(n + 1);

            if (!program)
            {
                return pair_of(own);
            }

            for (std::size_t i = 0; i < n; ++i)
            {
                const long double given =
                    static_cast<long double>(ops::real_of(_x[i]));

                slots[i] = ( (ops::is_real(_x[i]))
                                 ? work::of_long(given)
                                 : expr_nan_of<expr_fine>::make() );

                // a number past the range of a pair
                if ( (ops::is_real(_x[i])) &&
                     (!expr_held_in_pair(pair_of(slots[i]), given)) )
                {
                    return pair_of(own);
                }
            }

            expr_program_note note;
            const expr_fine   found = expr_bound_function<expr_fine>::run(
                *program, slots.data(), _context, &note);

            return ( ( (work::finite(found)) && (!note.left) )
                         ? pair_of(found)
                         : pair_of(own) );
        }

        // pair_of
        //   a number in a pair, with the digits a long double has past a
        // double's; where there are no pairs, the two numbers it is the sum of.
        static expr_pair
        pair_of(
            const expr_pair& _x
        )
        {
            return _x;
        }

        static expr_pair
        pair_of(
            long double _x
        )
        {
            const double high = static_cast<double>(_x);
            expr_pair    made(high);

            if (expr_pair_finite(high))
            {
                made.z.low = static_cast<double>(
                    _x - static_cast<long double>(high));
            }

            return made;
        }

        // bound_limit
        //   the limit of _body at _point, the variables' carriers _x: by the
        // rules, where the options ask them and the point is a number, or an
        // infinity as it is written; else numerically, of its real parts and
        // of its imaginary ones where a value was not real; a NaN, and its
        // error in _note, where it has none. A program in pairs has the rules'
        // alone.
        carrier
        bound_limit(
            const expr_program_binding<Type>& _binding,
            expr_bound_function<Type>&        _body,
            part                              _point,
            const carrier*                    _x,
            const expr_context&               _context,
            expr_program_note*                _note
        ) const
        {
            typedef expr_limit_method  method;
            typedef expr_limit_reached reached;

            expr_limit_options options = _context.limits;

            options.side = ( (_binding.sided) ? _binding.side
                                              : options.side );

            if ( (options.method != method::numeric)  &&
                 (_binding.limit)                     &&
                 ( (expr_work<part>::finite(_point))  ||
                   (expr_infinite_point(_binding.limit->point()) != 0) ) )
            {
                const std::shared_ptr<const expr_limit_answer<Type> > answer =
                    _binding.limit->get(options);

                if (_note != D_NULLPTR)
                {
                    _note->settled = (answer->reached != reached::nowhere);
                    _note->limit   = expr_limit_report();
                }

                // by what the rules say
                switch (answer->reached)
                {
                    case reached::finite:
                        return ruled_limit(_binding, *answer, _x, _context,
                                           _note, typed_tag());
                    case reached::above:
                    case reached::below:
                        return ops::of_parts(
                            part( (answer->reached == reached::above)
                                      ? std::numeric_limits<double>::infinity()
                                      : -std::numeric_limits<
                                            double>::infinity() ),
                            part(0.0), true);
                    case reached::nowhere:
                        return failed(_binding, _note,
                                      expr_status::no_convergence,
                                      "the limits from below and above differ");
                    case reached::unknown:
                    default:
                        break;
                }
            }

            if (options.method == method::symbolic)
            {
                if (_note != D_NULLPTR)
                {
                    _note->settled = false;
                }

                return failed(_binding, _note, expr_status::no_closed_form,
                              "a limit the rules do not know");
            }

            return numeric_limit(_binding, _body, _point, options, _context,
                                 _note, typed_tag());
        }

        // ruled_limit
        //   the value of a finite limit by the rules, _answer, the variables'
        // carriers _x: in the working precision the options ask for, where it
        // is a finite number there, so that what cancels in it costs none of
        // the type's digits; else in the type; and none where the range of
        // each took it.
        carrier
        ruled_limit(
            const expr_program_binding<Type>& _binding,
            const expr_limit_answer<Type>&    _answer,
            const carrier*                    _x,
            const expr_context&               _context,
            expr_program_note*                _note,
            std::true_type                    _typed
        ) const
        {
            typedef typename expr_limit_answer<Type>::wide_type wide;
            typedef expr_program_ops<wide>                      ops_of;
            typedef expr_work<long double>                      work;

            const expr_working_precision precision =
                ( (_context.limits.precision == expr_working_precision::needed)
                      ? expr_working_precision::pairs
                      : _context.limits.precision );
            const std::size_t            n         =
                m_program.m_variables.size();
            bool                         real      = true;

            static_cast<void>(_typed);

            for (std::size_t i = 0; i < n; ++i)
            {
                real = ( (real) && (ops::is_real(_x[i])) );
            }

#if D_INTERNAL_MATH_EXPR_PAIRS
            // in pairs, of real variables
            if ( (precision == expr_working_precision::pairs)  &&
                 (real)                                        &&
                 (_answer.pairs)                               &&
                 (std::numeric_limits<part>::digits < 100) )
            {
                typedef expr_work<expr_pair> pair_work;

                const std::shared_ptr<const expr_program<expr_pair> > program =
                    _answer.pairs->get();
                expr_operands<expr_pair>                              x(n + 1);
                bool                                                  held =
                    (program != D_NULLPTR);

                for (std::size_t i = 0; i < n; ++i)
                {
                    const long double given =
                        static_cast<long double>(ops::real_of(_x[i]));

                    x[i] = expr_pair_of_long(given);
                    held = ( (held) && (expr_held_in_pair(x[i], given)) );
                }

                if (held)
                {
                    expr_ranged_body<Type> body(
                        *program, x.data(), _answer.wide.get(),
                        _answer.program.get(), _context);
                    const expr_pair        found = body.value();

                    if ( (pair_work::finite(found)) &&
                         (body.stands()) )
                    {
                        note_precision(_note, expr_working_precision::pairs);

                        return ops::of_parts(
                            pair_work::template to<part>(found), part(0.0),
                            true);
                    }
                }
            }
#endif  // D_INTERNAL_MATH_EXPR_PAIRS

            // in long double, where it is wider
            if ( (precision != expr_working_precision::own)  &&
                 (_answer.wide)                              &&
                 (std::numeric_limits<part>::digits <
                      std::numeric_limits<long double>::digits) )
            {
                const std::shared_ptr<const expr_program<wide> > program =
                    _answer.wide->get();
                expr_operands<typename ops_of::carrier>          x(n + 1);

                for (std::size_t i = 0; i < n; ++i)
                {
                    x[i] = ops_of::of_parts(
                        static_cast<long double>(ops::real_of(_x[i])),
                        static_cast<long double>(ops::imaginary_of(_x[i])),
                        ops::is_real(_x[i]));
                }

                if (program)
                {
                    typename ops_of::carrier found;
                    const bool               held  =
                        expr_held(*program, x.data(), _context,
                                  static_cast<expr_program_note*>(D_NULLPTR),
                                  found);

                    if ( (held)                                  &&
                         (work::finite(ops_of::real_of(found)))  &&
                         (work::finite(ops_of::imaginary_of(found))) )
                    {
                        note_precision(_note, expr_working_precision::wide);

                        return ops::of_parts(
                            static_cast<part>(ops_of::real_of(found)),
                            static_cast<part>(ops_of::imaginary_of(found)),
                            ops_of::is_real(found));
                    }
                }
            }

            carrier found;

            return ( (expr_held(*_answer.program, _x, _context, _note, found))
                         ? found
                         : failed(_binding, _note, expr_status::no_convergence,
                                  "a value past the range of the numbers") );
        }

        carrier
        ruled_limit(
            const expr_program_binding<Type>& _binding,
            const expr_limit_answer<Type>&    _answer,
            const carrier*                    _x,
            const expr_context&               _context,
            expr_program_note*                _note,
            std::false_type                   _typed
        ) const
        {
            static_cast<void>(_binding);
            static_cast<void>(_typed);

            return _answer.program->run_carried(_x, _context, _note);
        }

        // note_precision
        //   the precision a limit's value by the rules was computed in.
        static void
        note_precision(
            expr_program_note*     _note,
            expr_working_precision _precision
        )
        {
            if (_note != D_NULLPTR)
            {
                _note->limit.precision = _precision;
            }

            return;
        }

        static carrier
        numeric_limit(
            const expr_program_binding<Type>& _binding,
            expr_bound_function<Type>&        _body,
            part                              _point,
            const expr_limit_options&         _options,
            const expr_context&               _context,
            expr_program_note*                _note,
            std::true_type                    _typed
        )
        {
            part                   parts[2] = { part(0.0), part(0.0) };
            expr_limit_task        task     = {
                static_cast<long double>(_point), _options,
                "a value past the range of the numbers",
                expr_limit_report() };
            expr_working_run<Type> run(_binding, _options.precision, _context);

            static_cast<void>(_typed);

            for (int i = 0; i < 2; ++i)
            {
                _body.imaginary = (i == 1);

                const bool found = run.run(task, _body, parts[i]);

                if (_note != D_NULLPTR)
                {
                    _note->settled = found;
                    _note->limit   = task.report;
                }

                if (!found)
                {
                    return failed(_binding, _note, expr_status::no_convergence,
                                  task.why);
                }

                // every value real: no imaginary part to find
                if (_body.real)
                {
                    break;
                }
            }

            return ops::of_parts(parts[0], parts[1], _body.real);
        }

        static carrier
        numeric_limit(
            const expr_program_binding<Type>& _binding,
            expr_bound_function<Type>&        _body,
            part                              _point,
            const expr_limit_options&         _options,
            const expr_context&               _context,
            expr_program_note*                _note,
            std::false_type                   _typed
        )
        {
            static_cast<void>(_binding);
            static_cast<void>(_body);
            static_cast<void>(_point);
            static_cast<void>(_options);
            static_cast<void>(_context);
            static_cast<void>(_note);
            static_cast<void>(_typed);

            return ops::typed::nan();
        }

        const expr_program<Type>& m_program;
    };

    // 2.3.2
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

    // 2.3.3
    // expr_working_run<Type>'s in_pairs and in_wide
    //   the body's variables taken into the working type, their values
    // exactly.
    template<typename Type>
    template<typename Task>
    expr_series_state
    expr_working_run<Type>::in_pairs(
        Task&                            _task,
        const expr_bound_function<Type>& _body,
        part&                            _answer
    )
    {
#if D_INTERNAL_MATH_EXPR_PAIRS
        const std::shared_ptr<const expr_program<expr_pair> > program =
            m_binding.pairs->get();
        const std::size_t        n = m_binding.slots.size() + 1;
        expr_operands<expr_pair> slots(n);

        if (!program)
        {
            return expr_series_state::not_finite;
        }

        // each a real number
        for (std::size_t i = 1; i < n; ++i)
        {
            if (!ops::is_real(_body.slots[i]))
            {
                return expr_series_state::not_finite;
            }

            const long double given = static_cast<long double>(
                ops::real_of(_body.slots[i]));

            slots[i] = expr_pair_of_long(given);

            // a number past the range of a pair
            if (!expr_held_in_pair(slots[i], given))
            {
                return expr_series_state::not_finite;
            }
        }

        expr_ranged_body<Type>    values(*program, slots.data(),
                                         m_binding.wide.get(), &_body.body,
                                         m_context, Task::weighs);
        expr_integrand<expr_pair> f     = expr_integrand_of<expr_pair>(values);
        const expr_series_state   state =
            _task.template in<expr_pair>(f, expr_working_precision::pairs,
                                         _answer);

        m_lost = !values.stands(state != expr_series_state::not_finite);
        m_blur = values.blur();

        // an answer of values that were not what they are is none
        return ( (m_lost) ? expr_series_state::not_finite
                          : state );
#else
        static_cast<void>(_task);
        static_cast<void>(_body);
        static_cast<void>(_answer);

        return expr_series_state::not_finite;
#endif  // D_INTERNAL_MATH_EXPR_PAIRS
    }

    template<typename Type>
    template<typename Task>
    expr_series_state
    expr_working_run<Type>::in_wide(
        Task&                      _task,
        expr_bound_function<Type>& _body,
        part&                      _answer
    )
    {
        typedef expr_program_ops<wide> wide_ops;

        const std::shared_ptr<const expr_program<wide> > program =
            m_binding.wide->get();
        const std::size_t                         n =
            m_binding.slots.size() + 1;
        expr_operands<typename wide_ops::carrier> slots(n);

        if (!program)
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

        expr_bound_function<wide> f     = { *program, slots.data(), m_context,
                                            D_NULLPTR, true,
                                            _body.imaginary };
        const expr_series_state   state =
            task_in<wide>(_task, f, expr_working_precision::wide,
                          (m_lost) || (strays()), _answer);

        m_past = (state == expr_series_state::not_finite);

        // found here, its values real or not are what the call's are
        if (state != expr_series_state::not_finite)
        {
            _body.real = ( (_body.real) && (f.real) );
        }

        return state;
    }

NS_END  // internal

// 2.4    expr_program's members
//------------------------------------------------------------------------------
// 2.4.1
// run
//   1.2's, defined: of math::values, and of bindings.
template<typename Type>
typename expr_program<Type>::answer_type
expr_program<Type>::run(
    const value*        _values,
    const expr_context& _context
) const
{
    internal::expr_operands<carrier> carried(m_variables.size());

    // each value as the fold takes it
    for (std::size_t i = 0; i < m_variables.size(); ++i)
    {
        carried[i] = internal::expr_typed<Type>::bound(_values[i]);
    }

    if (_context.precision == expr_working_precision::own)
    {
        return answered(carried.data(), _context);
    }

    internal::expr_program_note note;
    std::vector<const value*>   given;

    for (std::size_t i = 0; i < m_variables.size(); ++i)
    {
        given.push_back(&_values[i]);
    }

    return internal::expr_program_ops<Type>::answer_of(
        precisely(carried.data(), given, _context, note));
}

template<typename Type>
expr_result<typename expr_program<Type>::answer_type>
expr_program<Type>::run(
    const expr_bindings& _bindings,
    const expr_context&  _context
) const
{
    internal::expr_operands<carrier> carried(m_variables.size());
    std::vector<const value*>        given;
    std::size_t                      missing = m_variables.size();
    const bool                       own     =
        (_context.precision == expr_working_precision::own);

    // each variable's binding as the fold takes it, a NaN in a slot the
    // term does not read; the first read of those unbound
    for (std::size_t i = 0; i < m_variables.size(); ++i)
    {
        const value* bound = _bindings.find(m_variables[i]);

        if (!own)
        {
            given.push_back(bound);
        }

        if (bound != D_NULLPTR)
        {
            carried[i] = internal::expr_typed<Type>::bound(*bound);
        }
        else
        {
            carried[i] = internal::expr_typed<Type>::nan();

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
    const answer_type           found =
        internal::expr_program_ops<Type>::answer_of(
            (own) ? run_carried(carried.data(), _context, &note)
                  : precisely(carried.data(), given, _context, note));

    // a call of no value, asked for as an error
    if ( (note.failed) &&
         (_context.failures == expr_failure::error) )
    {
        return err<answer_type, expr_error>(note.error);
    }

    return ok<answer_type, expr_error>(found);
}

// 2.4.2
// answered, run_carried
//   1.2's, defined.
template<typename Type>
typename expr_program<Type>::answer_type
expr_program<Type>::answered(
    const carrier*      _x,
    const expr_context& _context
) const
{
    if (_context.precision == expr_working_precision::own)
    {
        return internal::expr_program_ops<Type>::answer_of(
            run_carried(_x, _context));
    }

    internal::expr_program_note note;

    return internal::expr_program_ops<Type>::answer_of(
        precisely(_x, std::vector<const value*>(), _context, note));
}

template<typename Type>
typename expr_program<Type>::carrier
expr_program<Type>::run_carried(
    const carrier*               _x,
    const expr_context&          _context,
    internal::expr_program_note* _note
) const
{
    return internal::expr_program_run<Type>(*this).carried(_x, _context,
                                                           _note);
}


//==============================================================================
// 3.  COMPILING
//==============================================================================

// 3.1    The compiler
//------------------------------------------------------------------------------
NS_INTERNAL

    // 3.1.1
    // expr_program_builder
    //   class: a program being written, one step at a time, in the fold's
    // order, and the first error the fold would give, after which nothing is
    // written: leaf writes a leaf's step, application an operation's, branches
    // piecewise's; each returns the stack's depth its subterm reaches. What
    // its calls compute in another precision is compiled when it is told.
    template<typename Type>
    class expr_program_builder
    {
    public:
        typedef expr_program_ops<Type>     ops;
        typedef typename ops::typed        typed;
        typedef typename ops::carrier      carrier;

        expr_program_builder(
            const std::vector<std::string>& _variables,
            expr_compiling                  _when
        )
            : m_program(),
              m_when(_when),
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
                },
                // piecewise: each branch's steps, and how they are gone to
                [this](const std::vector<expr_term>& _x) -> std::size_t
                {
                    return branches(_x);
                });
        }

        // branches
        //   piecewise's steps: each condition, then a test of it, its value,
        // and a jump past the rest; the otherwise's, or where there is none
        // the value of no branch.
        std::size_t
        branches(
            const std::vector<expr_term>& _x
        )
        {
            std::vector<std::size_t> tests;
            std::vector<std::size_t> jumps;
            std::size_t              depth = 1;
            std::size_t              i     = 0;

            for (; i + 1 < _x.size(); i += 2)
            {
                const std::size_t condition = term(_x[i]);

                tests.push_back(m_program.m_steps.size());
                push(expr_program_code::test, expr_op_kind::call, 0, 0,
                     D_NULLPTR);

                const std::size_t reached = term(_x[i + 1]);

                jumps.push_back(m_program.m_steps.size());
                push(expr_program_code::jump, expr_op_kind::call, 0, 0,
                     D_NULLPTR);

                depth = ( (condition > depth) ? condition : depth );
                depth = ( (reached > depth) ? reached : depth );

                // where a false condition goes: here
                if (!m_failed)
                {
                    m_program.m_steps[tests.back()].index =
                        m_program.m_steps.size();
                }
            }

            if (i < _x.size())
            {
                const std::size_t reached = term(_x[i]);

                depth = ( (reached > depth) ? reached : depth );
            }
            else
            {
                push(expr_program_code::nowhere, expr_op_kind::call, 0, 0,
                     D_NULLPTR);
            }

            // the end, which a value taken and an unknown condition go to
            for (std::size_t j = 0; ( (!m_failed) && (j < tests.size()) ); ++j)
            {
                m_program.m_steps[tests[j]].arity = m_program.m_steps.size();
                m_program.m_steps[jumps[j]].index = m_program.m_steps.size();
            }

            return depth;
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
            expr_program_binding<Type> made;

            made.binding  = bound.binding;
            made.variable = bound.variable;
            made.sided    = bound.sided;
            made.side     = bound.side;
            made.nested   = false;
            made.finite   = false;
            made.plain    = false;
            made.strays   = false;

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

            expr_program_builder<Type>              inner(names, m_when);
            const std::size_t                       reached =
                inner.term(bound.body);
            const expr_result<expr_program<Type> >  body    =
                inner.made(reached);

            if (body.is_err())
            {
                fail(body.error());

                return 1;
            }

            made.body = std::make_shared<const expr_program<Type> >(
                body.value());

            note_working(bound, names, made);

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
                m_program.m_steps.back().shrinks =
                    (made.binding == expr_binding::product);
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

        // finer
        //   that the program is _term's, for a run in a finer precision, which
        // compiles it when it is first asked for.
        void
        finer(
            const expr_term& _term
        )
        {
            m_program.m_finer = std::make_shared<const expr_finer<Type> >(
                _term, m_program.m_variables,
                ( (m_when == expr_compiling::at_each_run)
                      ? m_when
                      : expr_compiling::at_first_run ));

            return;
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
        // note_working
        //   what a run of the call _bound, its body's variables _names, asks
        // of it past its body in its own type, in _made: what a series' method
        // asks of its body; the body in each working precision; and a limit by
        // the rules; compiled now where a run is to compile nothing.
        void
        note_working(
            const expr_bound&               _bound,
            const std::vector<std::string>& _names,
            expr_program_binding<Type>&     _made
        ) const
        {
            typedef typename expr_program_binding<Type>::wide_type wide;

            const bool with_term = (m_when == expr_compiling::with_term);
            const bool limit     = (_bound.binding == expr_binding::limit);
            // a series, or a sum whose last index may be an infinity; or an
            // integral
            const bool series    =
                ( (_bound.binding == expr_binding::series)    ||
                  (_bound.binding == expr_binding::integral)  ||
                  ( (_bound.binding == expr_binding::sum) &&
                    (!expr_is_number(_bound.bounds.back())) ) );

            _made.nested = expr_holds_binding(_bound.body, false);
            _made.finite = expr_holds_binding(_bound.body, true);
            _made.plain  = is_plain(_bound.body);
            _made.strays = !expr_numbers_in_pairs(_bound.body);

            if (limit)
            {
                const expr_limit_options options;

                _made.limit = std::make_shared<const expr_late_limit<Type> >(
                    _bound, m_program.m_variables, is_real(), m_when);

                // a side the call gives, or the options'
                if ( (with_term) &&
                     (options.method != expr_limit_method::numeric) )
                {
                    expr_limit_options own = options;

                    own.side = ( (_made.sided) ? _made.side : own.side );
                    static_cast<void>(_made.limit->get(own));
                }
            }

            // rarely asked for: at a run that does
            if ( (series) || (limit) || (expr_has_wider_range()) )
            {
                _made.wide = std::make_shared<const expr_late_program<wide> >(
                    _bound.body, _names,
                    (with_term) ? expr_compiling::at_first_run : m_when);
            }

            // a pair's own: its series have no other precision
            if (!typed::is_type)
            {
                return;
            }

#if D_INTERNAL_MATH_EXPR_PAIRS
            // where the body has a value in pairs, and it is the type's
            if (expr_pairs_for<Type>::fit(_bound.body))
            {
                _made.pairs = std::make_shared<const expr_late_program<
                    expr_pair> >(_bound.body, _names, m_when);
            }

            if ( (with_term) && (_made.pairs) &&
                 ( (series) || (limit) ||
                   (expr_sum_options().summation ==
                        expr_summation::pairs) ) )
            {
                static_cast<void>(_made.pairs->get());
            }
#endif  // D_INTERNAL_MATH_EXPR_PAIRS

            // an integral's bounds that have more digits than the type
            for (std::size_t i = 0;
                 ( (i < 2) && (_bound.binding == expr_binding::integral) );
                 ++i)
            {
                if ( (is_held(_bound.bounds[i])) ||
                     (!expr_pairs_for<Type>::fit(_bound.bounds[i])) )
                {
                    continue;
                }

                _made.ends[i] = std::make_shared<const expr_late_program<
                    expr_fine> >(_bound.bounds[i], m_program.m_variables,
                                 m_when);

                if (with_term)
                {
                    static_cast<void>(_made.ends[i]->get());
                }
            }

            return;
        }

        // is_real
        //   whether every number of a program in Type is real.
        static bool
        is_real()
        {
            return std::is_same<carrier, typename ops::part>::value;
        }

        // is_held
        //   whether _term is a number the type holds as it is written, an
        // infinity, or a variable, whose value is the type's.
        static bool
        is_held(
            const expr_term& _term
        )
        {
            if ( (expr_is_application(_term)) ||
                 (expr_is_variable(_term)) )
            {
                return (!expr_is_application(_term));
            }

            const expr_atom& atom = expr_atom_of(_term);

            if (expr_is_constant(_term))
            {
                return (atom.text == "inf");
            }

            return is_float(expr_typed<expr_fine>::number(atom));
        }

        // is_float
        //   whether _x is a number a float holds, as each type then does.
        static bool
        is_float(
            const expr_pair& _x
        )
        {
            return ( (_x.z.low == 0.0) &&
                     (static_cast<double>(static_cast<float>(_x.z.high)) ==
                          _x.z.high) );
        }

        static bool
        is_float(
            long double _x
        )
        {
            return (static_cast<long double>(static_cast<float>(_x)) == _x);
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

        // is_one_of
        //   whether _function is one of the _n of the names _names.
        static bool
        is_one_of(
            const expr_function* _function,
            const char* const*   _names,
            std::size_t          _n
        )
        {
            for (std::size_t i = 0; ( (_function != D_NULLPTR) &&
                                      (i < _n) ); ++i)
            {
                if (_function->name == _names[i])
                {
                    return true;
                }
            }

            return false;
        }

        // marked
        //   _step, with what is known of it by its operator or its function's
        // name.
        static expr_program_step
        marked(
            expr_program_step _step
        )
        {
            static const char* const steps[]    =
                { "floor", "ceil", "round", "trunc", "sign", "fmod",
                  "remainder", "all_of", "any_of" };
            static const char* const picks[]    =
                { "min", "max", "real", "imag", "conj" };
            static const char* const shrinking[] =
                { "exp", "exp2", "pow", "inv", "dot", "solve" };

            const expr_op_kind op = ( (_step.code == expr_program_code::apply)
                                          ? _step.op
                                          : expr_op_kind::none );
            const bool         by = ( (op >= expr_op_kind::eq) &&
                                      (op <= expr_op_kind::logical_not) );
            const bool         on = is_one_of(_step.function, steps, 9);

            _step.exact   = ( (by) || (on) ||
                              (is_one_of(_step.function, picks, 5)) );
            _step.jumps   = ( (by) || (on) || (op == expr_op_kind::mod) );
            _step.shrinks =
                ( (op == expr_op_kind::mul)  ||
                  (op == expr_op_kind::div)  ||
                  (op == expr_op_kind::pow)  ||
                  (is_one_of(_step.function, shrinking, 6)) );

            return _step;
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
                                             _function, false, false, false };

            if (!m_failed)
            {
                m_program.m_steps.push_back(marked(step));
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
        expr_compiling     m_when;
        std::size_t        m_reads;
        bool               m_failed;
        expr_error         m_error;
    };

    // 3.1.2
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
        // for one run, or a few: what it does not ask for is not compiled
        expr_program_builder<Type>              builder(
            _names, expr_compiling::at_first_run);
        const std::size_t                       depth = builder.term(_term);
        const expr_result<expr_program<Type> >  made  = builder.made(depth);

        return ( (made.is_ok())
                     ? std::make_shared<const expr_program<Type> >(
                           made.value())
                     : std::shared_ptr<const expr_program<Type> >() );
    }

NS_END  // internal

// 3.2    expr_compile
//------------------------------------------------------------------------------
NS_INTERNAL

    // 3.2.1
    // expr_compile_as
    //   function: 1.3.2's, defined.
    template<typename Type>
    expr_result<expr_program<Type> >
    expr_compile_as(
        const expr_term&                _term,
        const std::vector<std::string>& _variables,
        expr_compiling                  _when
    )
    {
        // no term: a term made by default
        if (_term.empty())
        {
            return err<expr_program<Type>, expr_error>(expr_no_term());
        }

        expr_program_builder<Type> builder(_variables, _when);

        const std::size_t depth = builder.term(_term);

        builder.finer(_term);

        return builder.made(depth);
    }

NS_END  // internal

// 3.3    For the folds
//------------------------------------------------------------------------------
NS_INTERNAL

    // 3.3.1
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

        expr_program_builder<Type>             builder(
            names, expr_compiling::at_first_run);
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

// djinterp
#include "./program_precision.hpp"  // expr_program<Type>::precisely

// read whole: integral_exact.hpp may be, once what else it needs is
#define D_INTERNAL_MATH_EXPR_READ_PROGRAM 1

// djinterp
#include "./integral_exact.hpp"  // expr_integral_exact, which reads this whole

#endif  // D_INTERNAL_MATH_EXPR_DEFINED

#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER


#endif  // DJINTERP_MATH_EXPR_PROGRAM_HPP
