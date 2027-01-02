/*******************************************************************************
* djinterp [math]                                                     binder.hpp
*
* The calls that bind a variable of their own, sum, product, series, limit,
* taylor and integral: what each binds, a fold that keeps out of what they
* bind, and the variables a term reads outside them.
*   WHAT THEY ARE. sum(f, k, a, b) is the sum of f over k from a to b,
* product(f, k, a, b) the product, series(f, k, a) the infinite series from
* a on, limit(f, x, a) the limit of f as x nears a, taylor(f, x, a, n) the
* Taylor polynomial of f in x about a, of degree n, and integral(f, x, a, b)
* the integral of f over x from a to b, either of them an infinity. The first
* argument, the body, is a term in which the second, a variable's name, is the
* call's own: k in sum(k ^ 2, k, 1, n) + k is two variables, the call's inside
* it and the term's outside. The other arguments are read outside.
*   MORE ARGUMENTS. limit takes a fourth, the word left, right or both, the
* side it is taken from; without it the fold's options say
* (summation_options.hpp). taylor takes a fifth, where its polynomial is
* read, x itself without it: taylor(exp(x), x, 0, 2) reads x, and
* taylor(exp(x), x, 0, 2, 3 * y) is that polynomial at 3 * y.
*   HOW A PASS MEETS THEM. A pass that folds a term from its leaves up gives
* a body's variable what it gives the term's of that name, which is another
* variable. expr_fold folds as parse/expression's evaluate does, but hands
* each such call over whole, read by expr_bound_of, and to a pass that asks
* for it piecewise too, so that a branch not taken need not be computed; the
* folds (evaluate.hpp), the compiler (program.hpp), substitution
* (substitute.hpp), simplification (simplify.hpp) and the derivative
* (derivative.hpp) each answer it their own way.
*   ERRORS. A call of the wrong number of arguments is wrong_arity, as any
* call's is; one whose second argument is no variable, or whose side is no
* side, bad_binding.
*   STEPS. Step 27 (4c), its second part, made this header; its fourth handed
* piecewise over whole, by the owner's ruling of 2026.12.22 on S748; S708's
* chunk, 108, added integral.
*
* HOW TO USE
* ----------
*   Reached through expr.hpp. A caller who walks terms of its own folds them
* with expr_fold, and reads what a call binds with expr_bound_of.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. It compiles from C++11, as the run-time
* language does, and is empty below it.
*
*
* requires:  C++11 <--> C++26
* path:      /inc/djinterp/modules/math/cpp/expr/binder.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.22
*                                                            revised: 2026.12.23
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  WHAT A CALL BINDS
    -----------------
    1.  The calls
         1.  expr_binding
         2.  expr_binding_of
    2.  A call read
         1.  expr_bound
         2.  expr_bound_of
         3.  expr_bound_term
2.  THE FOLD
    --------
    1.  Over a term
         1.  expr_no_branches
             expr_branches_taken
         2.  expr_fold
3.  THE VARIABLES A TERM READS
    --------------------------
    1.  Outside what its calls bind
         1.  expr_read_variables
             expr_holds_binding
         2.  expr_holds_variable
         3.  expr_fresh_name
*/

#ifndef DJINTERP_MATH_EXPR_BINDER_HPP
#define DJINTERP_MATH_EXPR_BINDER_HPP 1

// djinterp
#include "../../../../cpp/djinterp.hpp" // framework root

#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// std
#include <cstddef>  // std::size_t
#include <string>   // std::string
#include <vector>   // std::vector
// djinterp
#include "../math_common.hpp"          // NS_MATH
#include "./expr_common.hpp"           // expr_result, expr_error
#include "./operator.hpp"              // expr_op, expr_op_kind
#include "./summation_options.hpp"     // expr_limit_side
#include "./term.hpp"                  // expr_term


NS_DJINTERP
NS_MATH


//==============================================================================
// 1.  WHAT A CALL BINDS
//==============================================================================

// 1.1    The calls
//------------------------------------------------------------------------------
// 1.1.1
// expr_binding
//   enum: which of the calls that bind a variable a call is, or none.
enum class expr_binding
{
    none     = 0,  // any other call, or no call
    sum      = 1,  // sum(f, k, a, b)
    product  = 2,  // product(f, k, a, b)
    series   = 3,  // series(f, k, a)
    limit    = 4,  // limit(f, x, a), limit(f, x, a, right)
    taylor   = 5,  // taylor(f, x, a, n), taylor(f, x, a, n, y)
    integral = 6   // integral(f, x, a, b)
};

// 1.1.2
// expr_binding_of
//   function: which binding call an operator is, by its function's name.
D_NODISCARD inline expr_binding
expr_binding_of(
    const expr_op& _op
)
{
    static const struct
    {
        const char*  name;
        expr_binding binding;
    } calls[] = { { "sum",      expr_binding::sum      },
                  { "product",  expr_binding::product  },
                  { "series",   expr_binding::series   },
                  { "limit",    expr_binding::limit    },
                  { "taylor",   expr_binding::taylor   },
                  { "integral", expr_binding::integral } };

    // a call, of one of the names
    for (std::size_t i = 0; ( (i < 6) &&
                              (_op.kind == expr_op_kind::call) ); ++i)
    {
        if (_op.function == calls[i].name)
        {
            return calls[i].binding;
        }
    }

    return expr_binding::none;
}

// 1.2    A call read
//------------------------------------------------------------------------------
// 1.2.1
// expr_bound
//   struct: a binding call read: which it is; its body; the variable it
// binds there; its bounds, the arguments read outside it: a sum's and a
// product's first and last index, a series' first, a limit's point, a Taylor
// polynomial's point, order and place, where its polynomial is read, and an
// integral's lower and upper bound; and a limit's side, where the call names
// one.
struct expr_bound
{
    expr_binding           binding;
    expr_term              body;
    std::string            variable;
    std::vector<expr_term> bounds;
    bool                   sided;
    expr_limit_side        side;

    // no call.
    expr_bound()
        : binding(expr_binding::none),
          body(),
          variable(),
          bounds(),
          sided(false),
          side(expr_limit_side::both)
    {}
};

NS_INTERNAL

    // expr_side_word
    //   function: a side's word in a text; expr_limit_side's values are 1 to
    // 3, in this order.
    inline const char*
    expr_side_word(
        expr_limit_side _side
    )
    {
        return ( (_side == expr_limit_side::left)
                     ? "left"
                     : ( (_side == expr_limit_side::right) ? "right"
                                                           : "both" ) );
    }

    // expr_side_named
    //   function: whether _term is the word of a side, written to _side.
    inline bool
    expr_side_named(
        const expr_term& _term,
        expr_limit_side& _side
    )
    {
        static const expr_limit_side sides[] = { expr_limit_side::both,
                                                 expr_limit_side::left,
                                                 expr_limit_side::right };

        // a name, of one of the words
        for (std::size_t i = 0; ( (i < 3) &&
                                  (expr_is_variable(_term)) ); ++i)
        {
            if (expr_atom_of(_term).text == expr_side_word(sides[i]))
            {
                _side = sides[i];

                return true;
            }
        }

        return false;
    }

    // expr_binding_arity
    //   function: the least and the greatest number of arguments a binding
    // call takes.
    inline void
    expr_binding_arity(
        expr_binding _binding,
        std::size_t& _least,
        std::size_t& _greatest
    )
    {
        // by call
        switch (_binding)
        {
            case expr_binding::series:
                _least    = 3;
                _greatest = 3;
                break;
            case expr_binding::limit:
                _least    = 3;
                _greatest = 4;
                break;
            case expr_binding::taylor:
                _least    = 4;
                _greatest = 5;
                break;
            case expr_binding::sum:
            case expr_binding::product:
            case expr_binding::integral:
            case expr_binding::none:
            default:
                _least    = 4;
                _greatest = 4;
                break;
        }

        return;
    }

NS_END  // internal

// 1.2.2
// expr_bound_of
/**
 * @brief A binding call read: its body, the variable it binds there, and
 *        its bounds.
 *
 * @param[in] _term  the call, one expr_binding_of gives a binding of.
 * @return what it binds, a Taylor polynomial's place its variable where the
 *         call names none; or wrong_arity for a number of arguments it does
 *         not take, or bad_binding where its second argument is no
 *         variable, or a limit's side is none of left, right and both.
 */
D_NODISCARD inline expr_result<expr_bound>
expr_bound_of(
    const expr_term& _term
)
{
    const std::string&            name     = expr_op_of(_term).function;
    const std::vector<expr_term>& operands = expr_operands_of(_term);
    expr_bound                    bound;
    std::size_t                   least    = 0;
    std::size_t                   greatest = 0;

    bound.binding = expr_binding_of(expr_op_of(_term));
    internal::expr_binding_arity(bound.binding, least, greatest);

    // a number of arguments it does not take
    if ( (operands.size() < least) ||
         (operands.size() > greatest) )
    {
        return err<expr_bound, expr_error>(
            expr_error(expr_status::wrong_arity,
                       expr_no_offset,
                       name + " takes " + std::to_string(least) +
                           ( (least == greatest)
                                 ? std::string()
                                 : " or " + std::to_string(greatest) ) +
                           " arguments, not " +
                           std::to_string(operands.size())));
    }

    // no variable to bind
    if (!expr_is_variable(operands[1]))
    {
        return err<expr_bound, expr_error>(
            expr_error(expr_status::bad_binding,
                       expr_no_offset,
                       name + " binds its second argument, which must be a "
                              "variable"));
    }

    bound.body     = operands[0];
    bound.variable = expr_atom_of(operands[1]).text;
    bound.bounds.assign(operands.begin() + 2, operands.end());

    // a limit's side: a word, no argument a fold reads
    if ( (bound.binding == expr_binding::limit) &&
         (operands.size() == 4) )
    {
        if (!internal::expr_side_named(operands[3], bound.side))
        {
            return err<expr_bound, expr_error>(
                expr_error(expr_status::bad_binding,
                           expr_no_offset,
                           "a limit's side is left, right or both"));
        }

        bound.sided = true;
        bound.bounds.pop_back();
    }

    // a Taylor polynomial read at its own variable
    if ( (bound.binding == expr_binding::taylor) &&
         (operands.size() == 4) )
    {
        bound.bounds.push_back(operands[1]);
    }

    return ok<expr_bound, expr_error>(bound);
}

// 1.2.3
// expr_bound_term
//   function: the call _bound was read from, or that its changed parts make:
// expr_bound_of's answer is _bound again. A limit's side is written where
// it is sided, and a Taylor polynomial's place where it is not the variable.
D_NODISCARD inline expr_term
expr_bound_term(
    const expr_bound& _bound
)
{
    static const char* const names[] = { "", "sum", "product", "series",
                                         "limit", "taylor", "integral" };

    std::vector<expr_term> operands;

    operands.push_back(_bound.body);
    operands.push_back(expr_variable(_bound.variable));
    operands.insert(operands.end(),
                    _bound.bounds.begin(),
                    _bound.bounds.end());

    // a side's word
    if (_bound.sided)
    {
        operands.push_back(expr_variable(
            internal::expr_side_word(_bound.side)));
    }

    // a place that is the variable itself: not written
    if ( (_bound.binding == expr_binding::taylor)  &&
         (operands.size() == 5)                    &&
         (expr_is_variable(operands[4]))           &&
         (expr_atom_of(operands[4]).text == _bound.variable) )
    {
        operands.pop_back();
    }

    return expr_call(names[static_cast<int>(_bound.binding)],
                     operands);
}


//==============================================================================
// 2.  THE FOLD
//==============================================================================

// 2.1    Over a term
//------------------------------------------------------------------------------
NS_INTERNAL

    // 2.1.1
    // expr_no_branches, expr_branches_taken
    //   structs: what a fold that has no answer of its own for piecewise gives
    // in its place; and whether one has, and so its answer.
    struct expr_no_branches
    {};

    template<typename Result, typename Branches>
    struct expr_branches_taken
    {
        static bool
        answer(
            const Branches&               _branches,
            const std::vector<expr_term>& _operands,
            std::vector<Result>&          _out
        )
        {
            _out.push_back(_branches(_operands));

            return true;
        }
    };

    template<typename Result>
    struct expr_branches_taken<Result, expr_no_branches>
    {
        static bool
        answer(
            const expr_no_branches&       _branches,
            const std::vector<expr_term>& _operands,
            std::vector<Result>&          _out
        )
        {
            static_cast<void>(_branches);
            static_cast<void>(_operands);
            static_cast<void>(_out);

            return false;
        }
    };

NS_END  // internal

// 2.1.2
// expr_fold
/**
 * @brief A term folded from its leaves up, each binding call handed over
 *        whole, and piecewise too.
 *
 * @param[in] _term         the term, not one made by default.
 * @param[in] _leaf         a leaf's answer, of its expr_atom.
 * @param[in] _application  an application's answer, of its expr_op and its
 *                          operands' answers, in their order.
 * @param[in] _bound        a binding call's answer, of the call and of the
 *                          expr_result expr_bound_of gives it: what it
 *                          binds, its parts unfolded, or its error.
 * @param[in] _branches     the answer of a call of piecewise with an
 *                          argument at least, of its arguments, unfolded.
 * @return the answer of _term's root.
 */
template<typename Result,
         typename Leaf,
         typename Application,
         typename Bound,
         typename Branches>
D_NODISCARD Result
expr_fold(
    const expr_term&   _term,
    const Leaf&        _leaf,
    const Application& _application,
    const Bound&       _bound,
    const Branches&    _branches
)
{
    // a leaf
    if (!expr_is_application(_term))
    {
        return _leaf(expr_atom_of(_term));
    }

    const expr_op&                op       = expr_op_of(_term);
    const std::vector<expr_term>& operands = expr_operands_of(_term);

    // a call that binds: its own answer
    if (expr_binding_of(op) != expr_binding::none)
    {
        return _bound(_term,
                      expr_bound_of(_term));
    }

    std::vector<Result> answers;

    // piecewise: its own answer, where the fold has one
    if ( (op.kind == expr_op_kind::call)  &&
         (!operands.empty())              &&
         (op.function == "piecewise")     &&
         (internal::expr_branches_taken<Result, Branches>::answer(
              _branches, operands, answers)) )
    {
        return answers[0];
    }

    answers.reserve(operands.size());

    // the operands, left to right
    for (std::size_t i = 0; i < operands.size(); ++i)
    {
        answers.push_back(expr_fold<Result>(operands[i],
                                            _leaf,
                                            _application,
                                            _bound,
                                            _branches));
    }

    return _application(op,
                        answers);
}

/**
 * @brief A term folded from its leaves up, each binding call handed over
 *        whole, and piecewise an application as any other.
 *
 * @param[in] _term         the term, not one made by default.
 * @param[in] _leaf         as the fold above takes it.
 * @param[in] _application  as the fold above takes it.
 * @param[in] _bound        as the fold above takes it.
 * @return the answer of _term's root.
 */
template<typename Result,
         typename Leaf,
         typename Application,
         typename Bound>
D_NODISCARD Result
expr_fold(
    const expr_term&   _term,
    const Leaf&        _leaf,
    const Application& _application,
    const Bound&       _bound
)
{
    return expr_fold<Result>(_term,
                             _leaf,
                             _application,
                             _bound,
                             internal::expr_no_branches());
}


//==============================================================================
// 3.  THE VARIABLES A TERM READS
//==============================================================================

// 3.1    Outside what its calls bind
//------------------------------------------------------------------------------
NS_INTERNAL

    // expr_add_name
    //   function: _name added to _names where it is not among them.
    inline void
    expr_add_name(
        const std::string&        _name,
        std::vector<std::string>& _names
    )
    {
        for (std::size_t i = 0; i < _names.size(); ++i)
        {
            if (_names[i] == _name)
            {
                return;
            }
        }

        _names.push_back(_name);

        return;
    }

    // 3.1.1
    // expr_read_variables
    //   function: the variables _term reads, each once, left to right, added
    // to _names: a binding call's body's but the one it binds, then its
    // bounds'. A call that binds badly reads every variable in it.
    inline void
    expr_read_variables(
        const expr_term&          _term,
        std::vector<std::string>& _names
    )
    {
        // a leaf: a variable's name
        if (!expr_is_application(_term))
        {
            if (expr_is_variable(_term))
            {
                expr_add_name(expr_atom_of(_term).text, _names);
            }

            return;
        }

        std::vector<expr_term> parts = expr_operands_of(_term);

        // a binding call: its body's others, then its bounds'
        if (expr_binding_of(expr_op_of(_term)) != expr_binding::none)
        {
            const expr_result<expr_bound> bound = expr_bound_of(_term);

            if (bound.is_ok())
            {
                std::vector<std::string> inside;

                expr_read_variables(bound.value().body, inside);

                for (std::size_t i = 0; i < inside.size(); ++i)
                {
                    if (inside[i] != bound.value().variable)
                    {
                        expr_add_name(inside[i], _names);
                    }
                }

                parts = bound.value().bounds;
            }
        }

        for (std::size_t i = 0; i < parts.size(); ++i)
        {
            expr_read_variables(parts[i], _names);
        }

        return;
    }

    // expr_holds_binding
    //   function: whether _term holds a call that binds a variable; or where
    // _finite, a sum or a product, whose terms its bounds may make many.
    inline bool
    expr_holds_binding(
        const expr_term& _term,
        bool             _finite
    )
    {
        // a leaf
        if (!expr_is_application(_term))
        {
            return false;
        }

        const std::vector<expr_term>& operands = expr_operands_of(_term);
        const expr_binding            binding  =
            expr_binding_of(expr_op_of(_term));
        bool                          holds    =
            ( (binding == expr_binding::sum)      ||
              (binding == expr_binding::product)  ||
              ( (!_finite) && (binding != expr_binding::none) ) );

        for (std::size_t i = 0; ( (!holds) && (i < operands.size()) ); ++i)
        {
            holds = expr_holds_binding(operands[i], _finite);
        }

        return holds;
    }

    // 3.1.2
    // expr_holds_variable
    //   function: whether _term reads the variable named _variable: one of
    // its leaves is it, outside the bodies of the calls that bind it.
    inline bool
    expr_holds_variable(
        const expr_term&   _term,
        const std::string& _variable
    )
    {
        return expr_fold<bool>(
            _term,
            // a leaf: the variable, or not
            [&_variable](const expr_atom& _atom) -> bool
            {
                return ( (_atom.kind == expr_atom_kind::variable) &&
                         (_atom.text == _variable) );
            },
            // an application: one of its operands holds it
            [](const expr_op&           _op,
               const std::vector<bool>& _operands) -> bool
            {
                static_cast<void>(_op);

                // an operand holding it
                for (std::size_t i = 0; i < _operands.size(); ++i)
                {
                    if (_operands[i])
                    {
                        return true;
                    }
                }

                return false;
            },
            // a binding call: its body, unless it binds it, or its bounds;
            // one that binds badly, any of its arguments
            [&_variable](const expr_term&               _call,
                         const expr_result<expr_bound>& _bound) -> bool
            {
                std::vector<expr_term> parts = expr_operands_of(_call);

                if (_bound.is_ok())
                {
                    parts = _bound.value().bounds;

                    if (_bound.value().variable != _variable)
                    {
                        parts.push_back(_bound.value().body);
                    }
                }

                for (std::size_t i = 0; i < parts.size(); ++i)
                {
                    if (expr_holds_variable(parts[i], _variable))
                    {
                        return true;
                    }
                }

                return false;
            });
    }

    // 3.1.3
    // expr_fresh_name
    //   function: a name made of _name, neither one of _taken nor _name
    // itself: _name and _1, _2 and so on, the first that is free.
    inline std::string
    expr_fresh_name(
        const std::string&              _name,
        const std::vector<std::string>& _taken
    )
    {
        for (std::size_t n = 1; ; ++n)
        {
            const std::string made = _name + "_" + std::to_string(n);
            bool              free = true;

            for (std::size_t i = 0; i < _taken.size(); ++i)
            {
                free = ( (free) && (_taken[i] != made) );
            }

            if (free)
            {
                return made;
            }
        }
    }

NS_END  // internal

NS_END  // math
NS_END  // djinterp

#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER


#endif  // DJINTERP_MATH_EXPR_BINDER_HPP
