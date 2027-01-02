/*******************************************************************************
* djinterp [math]                                                 substitute.hpp
*
* Substitution: a term with a variable put in place of by another term; the
* fifth layer's first rewrite.
*   SUBSTITUTION is one pass over the term: each leaf that is the variable
* becomes the term that replaces it, and every other node stays as it was.
* f.subs("x", t + 1) is roadmap Phase 2's example: x ^ 2 * sin(x) becomes
* (t + 1) ^ 2 * sin(t + 1). Only a variable is put in place of: a named
* constant, pi or true, and a function's name in a call are not variables,
* and stay. The replacement is put in whole, and not searched again, so that
* x by x + 1 is x + 1.
*   A CALL THAT BINDS A VARIABLE (binder.hpp) keeps it. In its body the name
* is the call's own, so x put in place of in sum(x ^ 2, x, 1, x) changes the
* bound alone; and where the replacement reads a variable of the name a call
* binds, the call's is renamed first, to that name and a number neither
* reads, so that k + 1 for x in sum(x * k, k, 1, n) is
* sum((k + 1) * k_1, k_1, 1, n), the k put in still the term's.
*   A TERM MADE BY DEFAULT has no node, and is no term of the language.
* Substitution in one gives it back; one put in place of a variable the term
* holds makes the result a term made by default, whose folds answer
* missing_operand, and where the term holds no such variable, the term comes
* back as it was.
*   STEPS. Step 18 (2f) filled expr_substitute, parse/expression's until step
* 27 (4c), its second part, whose calls bind variables; before step 18 it
* gave the term unchanged.
*
* HOW TO USE
* ----------
*   Reached through expr.hpp: expr::subs calls it. expr_substitute(term, name,
* replacement) puts a term in place of a variable, and only a variable.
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
* path:      /inc/djinterp/modules/math/cpp/expr/substitute.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.10.23
*                                                            revised: 2026.12.22
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  SUBSTITUTION
    ------------
    1.  Within a term
         1.  expr_substitute_in
    2.  The entry
         1.  expr_substitute
*/

#ifndef DJINTERP_MATH_EXPR_SUBSTITUTE_HPP
#define DJINTERP_MATH_EXPR_SUBSTITUTE_HPP 1

// djinterp
#include "../../../../cpp/djinterp.hpp" // framework root

#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// std
#include <cstddef>  // std::size_t
#include <string>   // std::string
#include <vector>   // std::vector
// djinterp
#include "../math_common.hpp"     // NS_MATH
#include "./binder.hpp"           // expr_fold, expr_holds_variable
#include "./term.hpp"             // expr_term


NS_DJINTERP
NS_MATH


//==============================================================================
// 1.  SUBSTITUTION
//==============================================================================

// 1.1    Within a term
//------------------------------------------------------------------------------
NS_INTERNAL

    // 1.1.1
    // expr_substitute_in
    //   function: _term with each leaf that is the variable _variable replaced
    // by _replacement, outside the bodies of the calls that bind it. Where
    // _replacement reads the variable a call binds, and the call's body reads
    // _variable, the call's own is first renamed to a name neither reads, so
    // that it does not take the replacement's for its own: k + 1 put for x
    // in sum(x * k, k, 1, n) gives sum((k + 1) * k_1, k_1, 1, n).
    inline expr_term
    expr_substitute_in(
        const expr_term&   _term,
        const std::string& _variable,
        const expr_term&   _replacement
    )
    {
        // a leaf: the replacement where it is the variable, else itself
        if (!expr_is_application(_term))
        {
            return ( ( (expr_is_variable(_term)) &&
                       (expr_atom_of(_term).text == _variable) )
                         ? _replacement
                         : _term );
        }

        // a call that binds: its body where it does not bind _variable, and
        // its bounds; one that binds badly, as any other
        if (expr_binding_of(expr_op_of(_term)) != expr_binding::none)
        {
            const expr_result<expr_bound> read = expr_bound_of(_term);

            if (read.is_ok())
            {
                expr_bound bound = read.value();

                if ( (bound.variable != _variable) &&
                     (expr_holds_variable(bound.body, _variable)) )
                {
                    // its own variable, where the replacement reads one of
                    // its name: renamed
                    if (expr_holds_variable(_replacement, bound.variable))
                    {
                        std::vector<std::string> taken(1, _variable);

                        expr_read_variables(bound.body, taken);
                        expr_read_variables(_replacement, taken);

                        const std::string fresh =
                            expr_fresh_name(bound.variable, taken);

                        bound.body     = expr_substitute_in(
                                             bound.body,
                                             bound.variable,
                                             expr_variable(fresh));
                        bound.variable = fresh;
                    }

                    bound.body = expr_substitute_in(bound.body,
                                                    _variable,
                                                    _replacement);
                }

                for (std::size_t i = 0; i < bound.bounds.size(); ++i)
                {
                    bound.bounds[i] = expr_substitute_in(bound.bounds[i],
                                                         _variable,
                                                         _replacement);
                }

                return expr_bound_term(bound);
            }
        }

        const std::vector<expr_term>& operands = expr_operands_of(_term);
        std::vector<expr_term>        replaced;

        replaced.reserve(operands.size());

        // any other application: of its operands as they are now
        for (std::size_t i = 0; i < operands.size(); ++i)
        {
            replaced.push_back(expr_substitute_in(operands[i],
                                                  _variable,
                                                  _replacement));
        }

        return expr_apply<expr_op, expr_atom>(expr_op_of(_term),
                                              replaced);
    }

NS_END  // internal

// 1.2    The entry
//------------------------------------------------------------------------------
// 1.2.1
// expr_substitute
/**
 * @brief A term with a variable replaced by a term.
 *
 * @param[in] _term         the term.
 * @param[in] _variable     the name of the variable replaced.
 * @param[in] _replacement  the term put in its place.
 * @return _term with each leaf that is the variable _variable replaced by
 *         _replacement, every other node as it was; within a call that
 *         binds _variable, as sum its index, its bounds alone, and where
 *         _replacement reads the variable another binds, that call's own
 *         renamed; _term itself where it is a term made by default, or
 *         where _replacement is one and _term holds no such variable; a
 *         term made by default where _replacement is one and _term holds
 *         the variable.
 */
D_NODISCARD inline expr_term
expr_substitute(
    const expr_term&   _term,
    const std::string& _variable,
    const expr_term&   _replacement
)
{
    // a term made by default: no node to replace
    if (_term.empty())
    {
        return _term;
    }

    // none put in: no term, where the variable stands
    if (_replacement.empty())
    {
        return ( (internal::expr_holds_variable(_term,
                                                _variable)) ? expr_term()
                                                            : _term );
    }

    return internal::expr_substitute_in(_term,
                                        _variable,
                                        _replacement);
}

NS_END  // math
NS_END  // djinterp

#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER


#endif  // DJINTERP_MATH_EXPR_SUBSTITUTE_HPP
