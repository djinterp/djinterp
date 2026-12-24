/*******************************************************************************
* djinterp [parse]                                               combinators.hpp
*
* Higher-level combinators — each a concrete CRTP class.
*   The named combinators here are the workhorses of a typical
* grammar: choice (`or_`), sequencing (`seq`, `seq_l`, `seq_r`,
* `ap`), repetition (`many`, `many1`, `skip_many`, `count`),
* grouping (`optional`, `sep_by`, `end_by`, `between`),
* post-processing (`map`, `bind`), look-ahead (`look_ahead`,
* `not_followed_by`), and diagnostic shaping (`label`, `try_`).
*
*   Each combinator is a class inheriting from DParserExpr; the
* corresponding factory function returns that class by value with
* its template parameters deduced from the call site.  Composition
* through these is fully visible to the compiler — there is no type
* erasure on the static path, and the compiler can inline a deeply
* nested combinator tree end to end.
*
*   The same operations live on the type-erased parser<R, E> handle
* via the functional protocols (monad_traits, alternative_traits,
* applicative_traits in parser.hpp).  Use those when erasure is
* needed (storage, recursion, return values, pipeline operators);
* use the factories below when zero overhead matters.
*
* CONTENTS
*   I.    Functor / post-processing
*           map_parser            / map(p, f)
*   II.   Monad
*           bind_parser           / bind(p, f)
*   III.  Sequencing
*           seq_parser            / seq(p, q)        -> pair
*           seq_l_parser          / seq_l(p, q)      -> left
*           seq_r_parser          / seq_r(p, q)      -> right
*           ap_parser             / ap(pf, pa)       -> applicative
*   IV.   Choice
*           alt_parser            / or_(p, q)        -> PEG ordered
*           one_of_parser         / one_of_parser({...})  n-ary
*   V.    Repetition
*           many_parser           / many(p)          -> vector
*           many1_parser          / many1(p)
*           skip_many_parser      / skip_many(p)
*           skip_many1_parser     / skip_many1(p)
*           count_parser          / count(n, p)
*   VI.   Grouping
*           optional_parser       / optional(p)      -> maybe
*           sep_by_parser         / sep_by(p, sep)
*           sep_by1_parser        / sep_by1(p, sep)
*           end_by_parser         / end_by(p, sep)
*           between_parser        / between(o, p, c)
*   VII.  Look-ahead and commit
*           look_ahead_parser     / look_ahead(p)
*           not_followed_by_parser/ not_followed_by(p)
*           try_parser            / try_(p)
*   VIII. Diagnostic
*           label_parser          / label(p, msg)
*
* HOW TO USE
* ----------
*   Compose parsers with the factory functions - or_, seq, many, sep_by,
* between, map, label and the rest - each returning its combinator by value.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C++11 <--> C++26
* path:      /inc/djinterp/modules/parse/cpp/parser/combinators.hpp
* link(s):   ch-parsing.tex
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.06.29
*                                                            revised: 2026.12.22
*******************************************************************************/

#ifndef DJINTERP_PARSE_PARSER_COMBINATORS_HPP
#define DJINTERP_PARSE_PARSER_COMBINATORS_HPP 1

// FLOOR, FOR NOW: below C++11 this file is empty, rather than an error (README
// rule 5). The owner's ruling: compile at every level first; port to C++98
// only where something needs it.
#include "../../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// std
#include <cstddef>      // std::size_t
#include <string>       // std::string
#include <type_traits>  // std::is_same, std::decay, std::declval
#include <utility>      // std::pair, std::declval
#include <vector>       // std::vector
// djinterp
#include "../../../../cpp/djinterp.hpp"           // framework root
#include "../../../../cpp/meta/type_utility.hpp"  // clean_t
#include "../../../../cpp/functional/maybe.hpp"   // maybe
#include "../parse.hpp"                           // DParseResult, DParseState
#include "./parser.hpp"                           // DParserExpr, is_parser
#include "../primitives.hpp"                      // output_type


NS_DJINTERP
NS_PARSE

// ================================================================
//  internal — shape helpers
// ================================================================
//   Compile-time inferences of result/input/element types from one
// or two child parsers.  Kept here so each combinator class can
// declare its nested types in one line.

NS_INTERNAL

    // child_input
    //   trait: input_type of a child parser.
    template<typename P>
    using child_input =
        typename clean_t<P>::input_type;

    // child_result
    //   trait: result_type of a child parser.
    template<typename P>
    using child_result =
        typename clean_t<P>::result_type;

    // call_result_of
    //   trait: the decayed return type of f(arg).
    template<typename F,
             typename Arg>
    using call_result_of =
        typename std::decay<decltype(
            std::declval<F>()(std::declval<Arg>()))>::type;

NS_END  // internal


//==============================================================================
// 1.  Functor / post-processing
//==============================================================================

// DMapParser
//   class: applies a pure function to the result of an inner parser.
// Equivalent to the Functor map; named locally so it composes
// statically.
template<typename P,
         typename F>
class DMapParser
    : public DParserExpr<DMapParser<P, F>>
{
public:
    using input_type   = internal::child_input<P>;
    using element_type = input_type;
    using result_type  =
        internal::call_result_of<F, internal::child_result<P>>;
    using value_type   = result_type;
    using state_type   = DParseState<input_type>;
    using output_type  = DParseResult<result_type>;

    DMapParser(
        P _p,
        F _f
    )
        : m_p(static_cast<P&&>(_p)),
          m_f(static_cast<F&&>(_f))
    {}

    output_type parse_impl(
        state_type& _state
    ) const
    {
        DParseResult<internal::child_result<P>> r = m_p.parse(_state);

        if (!r.ok())
        {
            return output_type(r.error());
        }

        return output_type(m_f(r.value()));
    }

private:
    P m_p;
    F m_f;
};

// map
//   factory: applies _f to whatever _p produces.
template<typename P,
         typename F>
D_NODISCARD
DMapParser<P, F> map(
    P _p,
    F _f
)
{
    static_assert(is_parser<P>::value,
                  "map: P must be a parser expression");

    return DMapParser<P, F>(
        static_cast<P&&>(_p),
        static_cast<F&&>(_f));
}


//==============================================================================
// 2.  Monad
//==============================================================================

// DBindParser
//   class: monadic bind.  Runs _p; on success applies _f to its
// value to obtain a second parser; runs that parser at the state
// _p left behind.  The result_type is whatever _f's returned
// parser produces.
template<typename P,
         typename F>
class DBindParser
    : public DParserExpr<DBindParser<P, F>>
{
public:
    using input_type   = internal::child_input<P>;
    using element_type = input_type;
    using next_parser_type =
        internal::call_result_of<F, internal::child_result<P>>;
    using result_type  =
        typename next_parser_type::result_type;
    using value_type   = result_type;
    using state_type   = DParseState<input_type>;
    using output_type  = DParseResult<result_type>;

    DBindParser(
        P _p,
        F _f
    )
        : m_p(static_cast<P&&>(_p)),
          m_f(static_cast<F&&>(_f))
    {}

    output_type parse_impl(
        state_type& _state
    ) const
    {
        DParseResult<internal::child_result<P>> r = m_p.parse(_state);

        if (!r.ok())
        {
            return output_type(r.error());
        }

        next_parser_type next = m_f(r.value());

        return next.parse(_state);
    }

private:
    P m_p;
    F m_f;
};

// bind
//   factory: monadic bind on parser expressions.
template<typename P,
         typename F>
D_NODISCARD
DBindParser<P, F> bind(
    P _p,
    F _f
)
{
    static_assert(is_parser<P>::value,
                  "bind: P must be a parser expression");

    return DBindParser<P, F>(
        static_cast<P&&>(_p),
        static_cast<F&&>(_f));
}


//==============================================================================
// 3.  Sequencing
//==============================================================================

// DSeqParser
//   class: run _p then _q; both must succeed; return the pair.  The
// basic concatenation at the parser layer — the operational dual of
// the grammar's × product.
template<typename P,
         typename Q>
class DSeqParser
    : public DParserExpr<DSeqParser<P, Q>>
{
public:
    using input_type   = internal::child_input<P>;
    using element_type = input_type;
    using result_type  = std::pair<
        internal::child_result<P>,
        internal::child_result<Q>>;
    using value_type   = result_type;
    using state_type   = DParseState<input_type>;
    using output_type  = DParseResult<result_type>;

    static_assert(
        std::is_same<internal::child_input<P>,
                     internal::child_input<Q>>::value,
        "seq_parser: branches must share input_type");

    DSeqParser(
        P _p,
        Q _q
    )
        : m_p(static_cast<P&&>(_p)),
          m_q(static_cast<Q&&>(_q))
    {}

    output_type parse_impl(
        state_type& _state
    ) const
    {
        DParseResult<internal::child_result<P>> r1 = m_p.parse(_state);

        if (!r1.ok())
        {
            return output_type(r1.error());
        }

        DParseResult<internal::child_result<Q>> r2 = m_q.parse(_state);

        if (!r2.ok())
        {
            return output_type(r2.error());
        }

        return output_type(
            result_type(r1.value(), r2.value()));
    }

private:
    P m_p;
    Q m_q;
};

// seq
//   factory: pair-returning sequencing of two parsers.
template<typename P,
         typename Q>
D_NODISCARD
DSeqParser<P, Q> seq(
    P _p,
    Q _q
)
{
    static_assert(is_parser<P>::value && is_parser<Q>::value,
                  "seq: both arguments must be parser expressions");

    return DSeqParser<P, Q>(
        static_cast<P&&>(_p),
        static_cast<Q&&>(_q));
}

// DSeqLParser
//   class: run _p then _q; both must succeed; return _p's result
// (keep left).
template<typename P,
         typename Q>
class DSeqLParser
    : public DParserExpr<DSeqLParser<P, Q>>
{
public:
    using input_type   = internal::child_input<P>;
    using element_type = input_type;
    using result_type  = internal::child_result<P>;
    using value_type   = result_type;
    using state_type   = DParseState<input_type>;
    using output_type  = DParseResult<result_type>;

    static_assert(
        std::is_same<internal::child_input<P>,
                     internal::child_input<Q>>::value,
        "seq_l_parser: branches must share input_type");

    DSeqLParser(
        P _p,
        Q _q
    )
        : m_p(static_cast<P&&>(_p)),
          m_q(static_cast<Q&&>(_q))
    {}

    output_type parse_impl(
        state_type& _state
    ) const
    {
        output_type r1 = m_p.parse(_state);

        if (!r1.ok())
        {
            return r1;
        }

        DParseResult<internal::child_result<Q>> r2 = m_q.parse(_state);

        if (!r2.ok())
        {
            return output_type(r2.error());
        }

        return r1;
    }

private:
    P m_p;
    Q m_q;
};

// seq_l
//   factory: keep-left sequencing.
template<typename P,
         typename Q>
D_NODISCARD
DSeqLParser<P, Q> seq_l(
    P _p,
    Q _q
)
{
    static_assert(is_parser<P>::value && is_parser<Q>::value,
                  "seq_l: both arguments must be parser expressions");

    return DSeqLParser<P, Q>(
        static_cast<P&&>(_p),
        static_cast<Q&&>(_q));
}

// DSeqRParser
//   class: run _p then _q; both must succeed; return _q's result
// (keep right).
template<typename P,
         typename Q>
class DSeqRParser
    : public DParserExpr<DSeqRParser<P, Q>>
{
public:
    using input_type   = internal::child_input<P>;
    using element_type = input_type;
    using result_type  = internal::child_result<Q>;
    using value_type   = result_type;
    using state_type   = DParseState<input_type>;
    using output_type  = DParseResult<result_type>;

    static_assert(
        std::is_same<internal::child_input<P>,
                     internal::child_input<Q>>::value,
        "seq_r_parser: branches must share input_type");

    DSeqRParser(
        P _p,
        Q _q
    )
        : m_p(static_cast<P&&>(_p)),
          m_q(static_cast<Q&&>(_q))
    {}

    output_type parse_impl(
        state_type& _state
    ) const
    {
        DParseResult<internal::child_result<P>> r1 = m_p.parse(_state);

        if (!r1.ok())
        {
            return output_type(r1.error());
        }

        return m_q.parse(_state);
    }

private:
    P m_p;
    Q m_q;
};

// seq_r
//   factory: keep-right sequencing.
template<typename P,
         typename Q>
D_NODISCARD
DSeqRParser<P, Q> seq_r(
    P _p,
    Q _q
)
{
    static_assert(is_parser<P>::value && is_parser<Q>::value,
                  "seq_r: both arguments must be parser expressions");

    return DSeqRParser<P, Q>(
        static_cast<P&&>(_p),
        static_cast<Q&&>(_q));
}

// DApParser
//   class: applicative apply.  Pf is a parser producing a callable;
// Pa is a parser producing that callable's argument.  Runs in
// sequence, applies, threads the residual.
template<typename Pf,
         typename Pa>
class DApParser
    : public DParserExpr<DApParser<Pf, Pa>>
{
public:
    using input_type   = internal::child_input<Pf>;
    using element_type = input_type;
    using fn_type      = internal::child_result<Pf>;
    using arg_type     = internal::child_result<Pa>;
    using result_type  =
        internal::call_result_of<fn_type, arg_type>;
    using value_type   = result_type;
    using state_type   = DParseState<input_type>;
    using output_type  = DParseResult<result_type>;

    static_assert(
        std::is_same<internal::child_input<Pf>,
                     internal::child_input<Pa>>::value,
        "ap_parser: branches must share input_type");

    DApParser(
        Pf _pf,
        Pa _pa
    )
        : m_pf(static_cast<Pf&&>(_pf)),
          m_pa(static_cast<Pa&&>(_pa))
    {}

    output_type parse_impl(
        state_type& _state
    ) const
    {
        DParseResult<fn_type> rf = m_pf.parse(_state);

        if (!rf.ok())
        {
            return output_type(rf.error());
        }

        DParseResult<arg_type> ra = m_pa.parse(_state);

        if (!ra.ok())
        {
            return output_type(ra.error());
        }

        return output_type(rf.value()(ra.value()));
    }

private:
    Pf m_pf;
    Pa m_pa;
};

// ap
//   factory: applicative apply.
template<typename Pf,
         typename Pa>
D_NODISCARD
DApParser<Pf, Pa> ap(
    Pf _pf,
    Pa _pa
)
{
    static_assert(is_parser<Pf>::value && is_parser<Pa>::value,
                  "ap: both arguments must be parser expressions");

    return DApParser<Pf, Pa>(
        static_cast<Pf&&>(_pf),
        static_cast<Pa&&>(_pa));
}


//==============================================================================
// 4.  Choice
//==============================================================================

// DAltParser
//   class: PEG ordered choice.  Run _p; on success commit; on
// failure restore the input offset and run _q.  Left-biased and
// leftmost-wins, exactly as ch-parsing prescribes.
template<typename P,
         typename Q>
class DAltParser
    : public DParserExpr<DAltParser<P, Q>>
{
public:
    using input_type   = internal::child_input<P>;
    using element_type = input_type;
    using result_type  = internal::child_result<P>;
    using value_type   = result_type;
    using state_type   = DParseState<input_type>;
    using output_type  = DParseResult<result_type>;

    static_assert(
        std::is_same<internal::child_input<P>,
                     internal::child_input<Q>>::value,
        "alt_parser: branches must share input_type");
    static_assert(
        std::is_same<internal::child_result<P>,
                     internal::child_result<Q>>::value,
        "alt_parser: branches must share result_type");

    DAltParser(
        P _p,
        Q _q
    )
        : m_p(static_cast<P&&>(_p)),
          m_q(static_cast<Q&&>(_q))
    {}

    output_type parse_impl(
        state_type& _state
    ) const
    {
        std::size_t saved = _state.m_offset;

        output_type r = m_p.parse(_state);

        if (r.ok())
        {
            return r;
        }

        _state.m_offset = saved;

        return m_q.parse(_state);
    }

private:
    P m_p;
    Q m_q;
};

// or_
//   factory: PEG ordered choice between two parsers.  Trailing
// underscore avoids the C++ alternative-token keyword `or`.
template<typename P,
         typename Q>
D_NODISCARD
DAltParser<P, Q> or_(
    P _p,
    Q _q
)
{
    static_assert(is_parser<P>::value && is_parser<Q>::value,
                  "or_: both arguments must be parser expressions");

    return DAltParser<P, Q>(
        static_cast<P&&>(_p),
        static_cast<Q&&>(_q));
}


//==============================================================================
// 5.  Repetition
//==============================================================================

// DManyParser
//   class: zero or more applications of an inner parser, collected
// into a vector.  Never fails.  Stops on the first failing iteration
// (offset restored before stopping) or on a zero-width match.
template<typename P>
class DManyParser
    : public DParserExpr<DManyParser<P>>
{
public:
    using input_type   = internal::child_input<P>;
    using element_type = input_type;
    using inner_result = internal::child_result<P>;
    using result_type  = std::vector<inner_result>;
    using value_type   = result_type;
    using state_type   = DParseState<input_type>;
    using output_type  = DParseResult<result_type>;

    explicit DManyParser(
        P _p
    )
        : m_p(static_cast<P&&>(_p))
    {}

    output_type parse_impl(
        state_type& _state
    ) const
    {
        result_type acc;
        std::size_t saved;

        while (true)
        {
            saved = _state.m_offset;

            DParseResult<inner_result> r = m_p.parse(_state);

            if (!r.ok())
            {
                _state.m_offset = saved;
                break;
            }

            // guard against zero-width matches to avoid infinite
            // looping when the inner parser succeeds without
            // consuming input.
            if (_state.m_offset == saved)
            {
                acc.push_back(r.value());
                break;
            }

            acc.push_back(r.value());
        }

        return output_type(static_cast<result_type&&>(acc));
    }

private:
    P m_p;
};

// many
//   factory: zero or more applications, collected into a vector.
template<typename P>
D_NODISCARD
DManyParser<P> many(
    P _p
)
{
    static_assert(is_parser<P>::value,
                  "many: argument must be a parser expression");

    return DManyParser<P>(static_cast<P&&>(_p));
}

// DMany1Parser
//   class: one or more applications.  Fails iff the first iteration
// fails.
template<typename P>
class DMany1Parser
    : public DParserExpr<DMany1Parser<P>>
{
public:
    using input_type   = internal::child_input<P>;
    using element_type = input_type;
    using inner_result = internal::child_result<P>;
    using result_type  = std::vector<inner_result>;
    using value_type   = result_type;
    using state_type   = DParseState<input_type>;
    using output_type  = DParseResult<result_type>;

    explicit DMany1Parser(
        P _p
    )
        : m_p(static_cast<P&&>(_p))
    {}

    output_type parse_impl(
        state_type& _state
    ) const
    {
        result_type acc;
        std::size_t saved;

        DParseResult<inner_result> first = m_p.parse(_state);

        if (!first.ok())
        {
            return output_type(first.error());
        }

        acc.push_back(first.value());

        while (true)
        {
            saved = _state.m_offset;

            DParseResult<inner_result> r = m_p.parse(_state);

            if (!r.ok())
            {
                _state.m_offset = saved;
                break;
            }

            if (_state.m_offset == saved)
            {
                acc.push_back(r.value());
                break;
            }

            acc.push_back(r.value());
        }

        return output_type(static_cast<result_type&&>(acc));
    }

private:
    P m_p;
};

// many1
//   factory: one or more applications.
template<typename P>
D_NODISCARD
DMany1Parser<P> many1(
    P _p
)
{
    static_assert(is_parser<P>::value,
                  "many1: argument must be a parser expression");

    return DMany1Parser<P>(static_cast<P&&>(_p));
}

// DSkipManyParser
//   class: zero or more applications, results discarded.
template<typename P>
class DSkipManyParser
    : public DParserExpr<DSkipManyParser<P>>
{
public:
    using input_type   = internal::child_input<P>;
    using element_type = input_type;
    using inner_result = internal::child_result<P>;
    using result_type  = bool;
    using value_type   = bool;
    using state_type   = DParseState<input_type>;
    using output_type  = DParseResult<bool>;

    explicit DSkipManyParser(
        P _p
    )
        : m_p(static_cast<P&&>(_p))
    {}

    output_type parse_impl(
        state_type& _state
    ) const
    {
        std::size_t saved;

        while (true)
        {
            saved = _state.m_offset;

            DParseResult<inner_result> r = m_p.parse(_state);

            if (!r.ok())
            {
                _state.m_offset = saved;
                break;
            }

            if (_state.m_offset == saved)
            {
                break;
            }
        }

        return output_type(true);
    }

private:
    P m_p;
};

// skip_many
//   factory: zero or more, results discarded.
template<typename P>
D_NODISCARD
DSkipManyParser<P> skip_many(
    P _p
)
{
    static_assert(is_parser<P>::value,
                  "skip_many: argument must be a parser expression");

    return DSkipManyParser<P>(static_cast<P&&>(_p));
}

// DSkipMany1Parser
//   class: one or more applications, results discarded.
template<typename P>
class DSkipMany1Parser
    : public DParserExpr<DSkipMany1Parser<P>>
{
public:
    using input_type   = internal::child_input<P>;
    using element_type = input_type;
    using inner_result = internal::child_result<P>;
    using result_type  = bool;
    using value_type   = bool;
    using state_type   = DParseState<input_type>;
    using output_type  = DParseResult<bool>;

    explicit DSkipMany1Parser(
        P _p
    )
        : m_p(static_cast<P&&>(_p))
    {}

    output_type parse_impl(
        state_type& _state
    ) const
    {
        std::size_t saved;

        DParseResult<inner_result> first = m_p.parse(_state);

        if (!first.ok())
        {
            return output_type(first.error());
        }

        while (true)
        {
            saved = _state.m_offset;

            DParseResult<inner_result> r = m_p.parse(_state);

            if (!r.ok())
            {
                _state.m_offset = saved;
                break;
            }

            if (_state.m_offset == saved)
            {
                break;
            }
        }

        return output_type(true);
    }

private:
    P m_p;
};

// skip_many1
//   factory: one or more, results discarded.
template<typename P>
D_NODISCARD
DSkipMany1Parser<P> skip_many1(
    P _p
)
{
    static_assert(is_parser<P>::value,
                  "skip_many1: argument must be a parser expression");

    return DSkipMany1Parser<P>(static_cast<P&&>(_p));
}

// DCountParser
//   class: exactly _n applications; fails on any iteration failure.
template<typename P>
class DCountParser
    : public DParserExpr<DCountParser<P>>
{
public:
    using input_type   = internal::child_input<P>;
    using element_type = input_type;
    using inner_result = internal::child_result<P>;
    using result_type  = std::vector<inner_result>;
    using value_type   = result_type;
    using state_type   = DParseState<input_type>;
    using output_type  = DParseResult<result_type>;

    DCountParser(
        std::size_t _n,
        P           _p
    )
        : m_n(_n),
          m_p(static_cast<P&&>(_p))
    {}

    output_type parse_impl(
        state_type& _state
    ) const
    {
        result_type acc;
        std::size_t i;

        // no more than there is input for: _n may be read from the input
        acc.reserve((m_n < _state.remaining()) ? m_n : _state.remaining());

        for (i = 0; i < m_n; ++i)
        {
            DParseResult<inner_result> r = m_p.parse(_state);

            if (!r.ok())
            {
                return output_type(r.error());
            }

            acc.push_back(r.value());
        }

        return output_type(static_cast<result_type&&>(acc));
    }

private:
    std::size_t m_n;
    P           m_p;
};

// count
//   factory: exactly _n applications.
template<typename P>
D_NODISCARD
DCountParser<P> count(
    std::size_t _n,
    P           _p
)
{
    static_assert(is_parser<P>::value,
                  "count: argument must be a parser expression");

    return DCountParser<P>(_n, static_cast<P&&>(_p));
}


//==============================================================================
// 6.  Grouping
//==============================================================================

// DOptionalParser
//   class: zero or one application of an inner parser; result is a
// maybe.  Never fails.
template<typename P>
class DOptionalParser
    : public DParserExpr<DOptionalParser<P>>
{
public:
    using input_type   = internal::child_input<P>;
    using element_type = input_type;
    using inner_result = internal::child_result<P>;
    using result_type  = functional::DMaybe<inner_result>;
    using value_type   = result_type;
    using state_type   = DParseState<input_type>;
    using output_type  = DParseResult<result_type>;

    explicit DOptionalParser(
        P _p
    )
        : m_p(static_cast<P&&>(_p))
    {}

    output_type parse_impl(
        state_type& _state
    ) const
    {
        std::size_t saved = _state.m_offset;

        DParseResult<inner_result> r = m_p.parse(_state);

        if (r.ok())
        {
            return output_type(result_type(r.value()));
        }

        _state.m_offset = saved;

        return output_type(result_type());
    }

private:
    P m_p;
};

// optional
//   factory: zero or one application; returns a maybe.
template<typename P>
D_NODISCARD
DOptionalParser<P> optional(
    P _p
)
{
    static_assert(is_parser<P>::value,
                  "optional: argument must be a parser expression");

    return DOptionalParser<P>(static_cast<P&&>(_p));
}

// DSepBy1Parser
//   class: one or more applications of _p separated by _sep, i.e.
// p (sep p)*.  Returns the collected values.
template<typename P,
         typename Sep>
class DSepBy1Parser
    : public DParserExpr<DSepBy1Parser<P, Sep>>
{
public:
    using input_type   = internal::child_input<P>;
    using element_type = input_type;
    using inner_result = internal::child_result<P>;
    using sep_result   = internal::child_result<Sep>;
    using result_type  = std::vector<inner_result>;
    using value_type   = result_type;
    using state_type   = DParseState<input_type>;
    using output_type  = DParseResult<result_type>;

    static_assert(
        std::is_same<internal::child_input<P>,
                     internal::child_input<Sep>>::value,
        "sep_by1_parser: branches must share input_type");

    DSepBy1Parser(
        P    _p,
        Sep _sep
    )
        : m_p  (static_cast<P&&>(_p)),
          m_sep(static_cast<Sep&&>(_sep))
    {}

    output_type parse_impl(
        state_type& _state
    ) const
    {
        result_type acc;
        std::size_t saved;

        DParseResult<inner_result> first = m_p.parse(_state);

        if (!first.ok())
        {
            return output_type(first.error());
        }

        acc.push_back(first.value());

        while (true)
        {
            saved = _state.m_offset;

            DParseResult<sep_result> sr = m_sep.parse(_state);

            if (!sr.ok())
            {
                _state.m_offset = saved;
                break;
            }

            DParseResult<inner_result> r = m_p.parse(_state);

            if (!r.ok())
            {
                // sep matched but no element followed: restore to
                // before the sep so the consumed sep doesn't leak.
                _state.m_offset = saved;
                break;
            }

            acc.push_back(r.value());

            // neither consumed anything, and nor would they again
            if (_state.m_offset == saved)
            {
                break;
            }
        }

        return output_type(static_cast<result_type&&>(acc));
    }

private:
    P    m_p;
    Sep m_sep;
};

// sep_by1
//   factory: one or more _p separated by _sep.
template<typename P,
         typename Sep>
D_NODISCARD
DSepBy1Parser<P, Sep> sep_by1(
    P   _p,
    Sep _sep
)
{
    static_assert(is_parser<P>::value && is_parser<Sep>::value,
                  "sep_by1: both arguments must be parser expressions");

    return DSepBy1Parser<P, Sep>(
        static_cast<P&&>(_p),
        static_cast<Sep&&>(_sep));
}

// DSepByParser
//   class: zero or more _p separated by _sep.  Always succeeds;
// empty input yields an empty vector.
template<typename P,
         typename Sep>
class DSepByParser
    : public DParserExpr<DSepByParser<P, Sep>>
{
public:
    using input_type   = internal::child_input<P>;
    using element_type = input_type;
    using inner_result = internal::child_result<P>;
    using sep_result   = internal::child_result<Sep>;
    using result_type  = std::vector<inner_result>;
    using value_type   = result_type;
    using state_type   = DParseState<input_type>;
    using output_type  = DParseResult<result_type>;

    static_assert(
        std::is_same<internal::child_input<P>,
                     internal::child_input<Sep>>::value,
        "sep_by_parser: branches must share input_type");

    DSepByParser(
        P    _p,
        Sep _sep
    )
        : m_inner(static_cast<P&&>(_p),
                  static_cast<Sep&&>(_sep))
    {}

    output_type parse_impl(
        state_type& _state
    ) const
    {
        std::size_t saved = _state.m_offset;

        output_type r = m_inner.parse_impl(_state);

        if (r.ok())
        {
            return r;
        }

        _state.m_offset = saved;

        return output_type(result_type());
    }

private:
    DSepBy1Parser<P, Sep> m_inner;
};

// sep_by
//   factory: zero or more _p separated by _sep.
template<typename P,
         typename Sep>
D_NODISCARD
DSepByParser<P, Sep> sep_by(
    P   _p,
    Sep _sep
)
{
    static_assert(is_parser<P>::value && is_parser<Sep>::value,
                  "sep_by: both arguments must be parser expressions");

    return DSepByParser<P, Sep>(
        static_cast<P&&>(_p),
        static_cast<Sep&&>(_sep));
}

// DEndByParser
//   class: zero or more applications of _p followed by _sep:
// (p sep)*.  Each element is required to have a trailing sep.
template<typename P,
         typename Sep>
class DEndByParser
    : public DParserExpr<DEndByParser<P, Sep>>
{
public:
    using input_type   = internal::child_input<P>;
    using element_type = input_type;
    using inner_result = internal::child_result<P>;
    using result_type  = std::vector<inner_result>;
    using value_type   = result_type;
    using state_type   = DParseState<input_type>;
    using output_type  = DParseResult<result_type>;

    static_assert(
        std::is_same<internal::child_input<P>,
                     internal::child_input<Sep>>::value,
        "end_by_parser: branches must share input_type");

    DEndByParser(
        P    _p,
        Sep _sep
    )
        : m_inner(DSeqLParser<P, Sep>(
              static_cast<P&&>(_p),
              static_cast<Sep&&>(_sep)))
    {}

    output_type parse_impl(
        state_type& _state
    ) const
    {
        return m_inner.parse_impl(_state);
    }

private:
    DManyParser<DSeqLParser<P, Sep>> m_inner;
};

// end_by
//   factory: (p sep)*.
template<typename P,
         typename Sep>
D_NODISCARD
DEndByParser<P, Sep> end_by(
    P   _p,
    Sep _sep
)
{
    static_assert(is_parser<P>::value && is_parser<Sep>::value,
                  "end_by: both arguments must be parser expressions");

    return DEndByParser<P, Sep>(
        static_cast<P&&>(_p),
        static_cast<Sep&&>(_sep));
}

// DBetweenParser
//   class: open _p close — succeeds iff all three succeed; returns
// _p's result.  The bracketing combinator.
template<typename Open,
         typename P,
         typename Close>
class DBetweenParser
    : public DParserExpr<DBetweenParser<Open, P, Close>>
{
public:
    using input_type   = internal::child_input<P>;
    using element_type = input_type;
    using result_type  = internal::child_result<P>;
    using value_type   = result_type;
    using state_type   = DParseState<input_type>;
    using output_type  = DParseResult<result_type>;

    static_assert(
        std::is_same<internal::child_input<Open>,
                     internal::child_input<P>>::value     &&
        std::is_same<internal::child_input<P>,
                     internal::child_input<Close>>::value,
        "between_parser: branches must share input_type");

    DBetweenParser(
        Open   _open,
        P      _p,
        Close _close
    )
        : m_open (static_cast<Open&&>(_open)),
          m_p    (static_cast<P&&>(_p)),
          m_close(static_cast<Close&&>(_close))
    {}

    output_type parse_impl(
        state_type& _state
    ) const
    {
        DParseResult<internal::child_result<Open>>
            ro = m_open.parse(_state);

        if (!ro.ok())
        {
            return output_type(ro.error());
        }

        output_type r = m_p.parse(_state);

        if (!r.ok())
        {
            return r;
        }

        DParseResult<internal::child_result<Close>>
            rc = m_close.parse(_state);

        if (!rc.ok())
        {
            return output_type(rc.error());
        }

        return r;
    }

private:
    Open   m_open;
    P      m_p;
    Close m_close;
};

// between
//   factory: open _p close, keeping _p's result.
template<typename Open,
         typename P,
         typename Close>
D_NODISCARD
DBetweenParser<Open, P, Close> between(
    Open  _open,
    P     _p,
    Close _close
)
{
    static_assert(
        ( is_parser<Open>::value  &&
          is_parser<P>::value     &&
          is_parser<Close>::value ),
        "between: all three arguments must be parser expressions");

    return DBetweenParser<Open, P, Close>(
        static_cast<Open&&>(_open),
        static_cast<P&&>(_p),
        static_cast<Close&&>(_close));
}


//==============================================================================
// 7.  Look-ahead and commit
//==============================================================================

// DLookAheadParser
//   class: runs _p, restores the input offset (success or failure),
// returns _p's result.  The peek combinator.
template<typename P>
class DLookAheadParser
    : public DParserExpr<DLookAheadParser<P>>
{
public:
    using input_type   = internal::child_input<P>;
    using element_type = input_type;
    using result_type  = internal::child_result<P>;
    using value_type   = result_type;
    using state_type   = DParseState<input_type>;
    using output_type  = DParseResult<result_type>;

    explicit DLookAheadParser(
        P _p
    )
        : m_p(static_cast<P&&>(_p))
    {}

    output_type parse_impl(
        state_type& _state
    ) const
    {
        std::size_t saved = _state.m_offset;

        output_type r = m_p.parse(_state);

        _state.m_offset = saved;

        return r;
    }

private:
    P m_p;
};

// look_ahead
//   factory: peek — run, then restore.
template<typename P>
D_NODISCARD
DLookAheadParser<P> look_ahead(
    P _p
)
{
    static_assert(is_parser<P>::value,
                  "look_ahead: argument must be a parser expression");

    return DLookAheadParser<P>(static_cast<P&&>(_p));
}

// DNotFollowedByParser
//   class: succeeds with `true` iff _p would fail at the current
// offset; never consumes input.  PEG's negative look-ahead.
template<typename P>
class DNotFollowedByParser
    : public DParserExpr<DNotFollowedByParser<P>>
{
public:
    using input_type   = internal::child_input<P>;
    using element_type = input_type;
    using inner_result = internal::child_result<P>;
    using result_type  = bool;
    using value_type   = bool;
    using state_type   = DParseState<input_type>;
    using output_type  = DParseResult<bool>;

    explicit DNotFollowedByParser(
        P _p
    )
        : m_p(static_cast<P&&>(_p))
    {}

    output_type parse_impl(
        state_type& _state
    ) const
    {
        std::size_t saved = _state.m_offset;

        DParseResult<inner_result> r = m_p.parse(_state);

        _state.m_offset = saved;

        if (r.ok())
        {
            return output_type::make_error(
                DParseStatusFailure,
                saved,
                "not_followed_by: inner parser succeeded");
        }

        return output_type(true);
    }

private:
    P m_p;
};

// not_followed_by
//   factory: PEG negative look-ahead.
template<typename P>
D_NODISCARD
DNotFollowedByParser<P> not_followed_by(
    P _p
)
{
    static_assert(is_parser<P>::value,
                  "not_followed_by: argument must be a parser expression");

    return DNotFollowedByParser<P>(static_cast<P&&>(_p));
}

// DTryParser
//   class: runs _p; on failure restores the input offset.  Ordered
// choice already does this between branches; try_parser is the named
// no-op for documenting intent where backtracking is structural.
template<typename P>
class DTryParser
    : public DParserExpr<DTryParser<P>>
{
public:
    using input_type   = internal::child_input<P>;
    using element_type = input_type;
    using result_type  = internal::child_result<P>;
    using value_type   = result_type;
    using state_type   = DParseState<input_type>;
    using output_type  = DParseResult<result_type>;

    explicit DTryParser(
        P _p
    )
        : m_p(static_cast<P&&>(_p))
    {}

    output_type parse_impl(
        state_type& _state
    ) const
    {
        std::size_t saved = _state.m_offset;

        output_type r = m_p.parse(_state);

        if (!r.ok())
        {
            _state.m_offset = saved;
        }

        return r;
    }

private:
    P m_p;
};

// try_
//   factory: backtracking wrap.  Trailing underscore avoids the
// C++ `try` keyword.
template<typename P>
D_NODISCARD
DTryParser<P> try_(
    P _p
)
{
    static_assert(is_parser<P>::value,
                  "try_: argument must be a parser expression");

    return DTryParser<P>(static_cast<P&&>(_p));
}


//==============================================================================
// 8.  Diagnostic
//==============================================================================

// DLabelParser
//   class: replaces the error message on failure; passes through on
// success.  Used at grammar rule boundaries so diagnostics reflect
// the rule that failed rather than its deepest atomic mismatch.
template<typename P>
class DLabelParser
    : public DParserExpr<DLabelParser<P>>
{
public:
    using input_type   = internal::child_input<P>;
    using element_type = input_type;
    using result_type  = internal::child_result<P>;
    using value_type   = result_type;
    using state_type   = DParseState<input_type>;
    using output_type  = DParseResult<result_type>;

    DLabelParser(
        P                  _p,
        const std::string& _message
    )
        : m_p      (static_cast<P&&>(_p)),
          m_message(_message)
    {}

    output_type parse_impl(
        state_type& _state
    ) const
    {
        std::size_t saved = _state.m_offset;

        output_type r = m_p.parse(_state);

        if (r.ok())
        {
            return r;
        }

        return output_type::make_error(
            r.error().status(),
            saved,
            m_message);
    }

private:
    P           m_p;
    std::string m_message;
};

// label
//   factory: relabels the failure message of an inner parser.
template<typename P>
D_NODISCARD
DLabelParser<P> label(
    P                  _p,
    const std::string& _message
)
{
    static_assert(is_parser<P>::value,
                  "label: argument must be a parser expression");

    return DLabelParser<P>(static_cast<P&&>(_p), _message);
}

NS_END  // parse
NS_END  // djinterp

#endif  // floor, for now


#endif  // DJINTERP_PARSE_PARSER_COMBINATORS_HPP
