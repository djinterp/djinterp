/*******************************************************************************
* djinterp [parse]                                                      free.hpp
*
* The three strata — Applicative, Selective, Monad — as free constructions.
*   Per ch-parsing.tex the expressive power of a parser can be dialled
* along three free constructions over the polynomial functor F:
*
*       FreeAp  F A     Applicative — pure and ap only.  No branching
*                       on parsed values; the whole computation is
*                       data and inspectable.
*       FreeSel F A     Selective — adds static branching via select
*                       on an Either-typed discriminant.
*       Free    F A     Monad — full bind; value-driven branching.
*
*   The monadic stratum is `functional::free<parser_layer<E>::at, R>`
* — the framework's canonical free-monad construction with F set to
* the parser-layer functor.  The applicative and selective strata are
* parser-flavoured wrappers because the functional companion does not
* (yet) carry free_applicative or free_selective; they will be
* re-pointed at functional types when those land.  All three wrappers
* are parser_exprs so they slot into CRTP composition in
* combinators.hpp.
*
*   PARSER LAYER.  parser_layer<E>::template at<X> = parser<X, E> —
* the single-template-arg functor for use as the F parameter to
* functional::free.  Each F-layer of a parsing_program holds a
* parser of the continuation, so a Roll node says "run this parser,
* take its result, and continue with the resulting sub-program".
* lift_free turns one atomic parser into a one-layer program;
* fold_free interprets a multi-layer program against an algebra,
* and to_parser specialises that algebra to "concatenate the
* parsers" — recovering a parser<R, E>.
*
*   INSPECTION.  parsing_program is a heap-allocated tree (the
* recursive subtrees live behind shared_ptr per functional::free).
* Its shape is amenable to any fold_free-shaped interpretation —
* parse, pretty-print, render-to-grammar-doc, static-analysis,
* trace.  free_parser caches one canonical interpretation (the
* parser) for the hot path; the program itself stays available via
* program() for the other faces.
*
* CONTENTS
*   I.    parser_layer<E>::template at        F as a template-template
*                                             parameter for functional::free
*   II.   parsing_program<R, E>               functional::free<...> alias
*   III.  lift_to_program  /  to_parser       construction / interpretation
*   IV.   free_parser<R, E>                   monadic stratum wrapper
*           free_pure(v) / free_lift(atom) / free_bind(p, f) / free_map(p, f)
*   V.    free_ap_parser<R, E>                applicative stratum wrapper
*           ap_pure(v) / ap_lift(atom)
*           ap_apply(pf, pa) / ap_map(pa, f)
*   VI.   free_sel_parser<R, E>               selective stratum wrapper
*           sel_pure(v) / sel_lift(atom)
*           sel_select(p_either, p_handler)
*           sel_branch(p_either, p_left, p_right)
*   VII.  Cross-stratum lifts
*           ap_to_sel / sel_to_monad / ap_to_monad
*
* HOW TO USE
* ----------
*   Build a parser in the stratum it needs - applicative, selective or monadic -
* as a free construction, inspect it as data where the stratum allows, and run
* it as any parser.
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
* requires:  C++17 <--> C++26
* path:      /inc/djinterp/modules/parse/cpp/parser/free.hpp
* link(s):   ch-parsing.tex
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.06.29
*                                                            revised: 2026.12.30
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  DParserLayer
    ------------
2.  DParsingProgram
    ---------------
3.  construction / interpretation
    -----------------------------
4.  free_parser  —  monadic stratum
    -------------------------------
5.  free_ap_parser  —  applicative stratum
    --------------------------------------
6.  free_sel_parser  —  selective stratum
    -------------------------------------
7.  Cross-stratum lifts
    -------------------
*/

#ifndef DJINTERP_PARSE_PARSER_FREE_HPP
#define DJINTERP_PARSE_PARSER_FREE_HPP 1

// djinterp
#include "../../../../env/env.h"  // D_ENV_LANG_IS_CPP17_OR_HIGHER: this header's floor


// the free-monad parser is built on core/functional/free.hpp, which is
// C++17; below C++17 this header is absent too (degrade, never error)
#if D_ENV_LANG_IS_CPP17_OR_HIGHER

// std
#include <functional>   // std::function
#include <memory>       // std::shared_ptr
#include <type_traits>  // std::is_same, std::decay, std::declval
#include <utility>      // std::declval
// djinterp
#include "../../../../cpp/djinterp.hpp"           // framework root
#include "../../../../cpp/meta/type_utility.hpp"  // clean_t
#include "../../../../cpp/functional/result.hpp"  // ok, element_t
#include "../../../../cpp/functional/monad.hpp"   // monad_bind, monad_map
#include "../../../../cpp/functional/free.hpp"    // free, free_bind
#include "../selective.hpp"                       // DEither
#include "../parse.hpp"                           // DParseResult, DParseState
#include "parser.hpp"                             // DParserExpr, is_parser

NS_DJINTERP
NS_PARSE


//==============================================================================
// 1.  parser_layer
//==============================================================================

// DParserLayer
//   meta: namespace holding the single-template-arg functor used
// as the F parameter to functional::free for parsing programs.
//   parser_layer<E>::template at<X> aliases to parser<X, E> — the
// type-erased parser handle, which is a registered Functor via
// the monad_traits / monad bridge in parser.hpp.  This is the
// canonical Σ-side polynomial functor for the parsing module: each
// F-layer is one atomic parser action.
//
//   The E template parameter is held in the enclosing struct so
// that `DParserLayer<E>::template at` is itself a single-argument
// template-template parameter — exactly what functional::free
// requires.
template<typename E>
struct DParserLayer
{
    template<typename X>
    using at = DParser<X, E>;
};


//==============================================================================
// 2.  parsing_program
//==============================================================================

// DParsingProgram
//   alias: the formal free monad over the parser_layer functor.
// A value of this type is a tree of atomic parser actions (Roll
// nodes) ending in Pure leaves of type R; it can be inspected,
// optimised, or interpreted with fold_free into any algebra.  The
// canonical interpretation — fold-into-parser — is the to_parser
// function below; free_parser wraps a parsing_program plus its
// cached interpretation behind the DParserExpr CRTP face.
//
//   This is `functional::free<F, R>` with F bound: same monadic
// surface, same lift_free / fold_free interface, same
// monad_traits / functor_traits registration — so monad_bind,
// monad_map, kleisli_compose, and the operator| pipeline all work
// on a parsing_program directly.
template<typename R,
         typename E = char>
using DParsingProgram =
    ::djinterp::DFree<DParserLayer<E>::template at, R>;


//==============================================================================
// 3.  construction / interpretation
//==============================================================================

// lift_to_program
//   function: lifts a single atomic parser into a parsing_program.
// One F-layer with Pure leaves at the result positions; the
// underlying construction is functional::lift_free specialised to
// the parser layer.
//
//   Any parser-flavoured value (a DParserExpr-derived class or the
// erased parser<R, E> handle) is accepted; the SFINAE guard
// ensures the result type is well-typed.
template<typename Parser>
D_NODISCARD
auto lift_to_program(
    Parser _p
) -> DParsingProgram<typename clean_t<Parser>::result_type,
                     typename clean_t<Parser>::input_type>
{
    D_STATIC_ASSERT(is_parser<Parser>::value,
                    "lift_to_program: argument must be a parser");

    using result_t  = typename clean_t<Parser>::result_type;
    using element_t = typename clean_t<Parser>::input_type;

    // Erase to the handle so the layer's F-type matches
    // parser_layer<element_t>::template at<result_t>.
    DParser<result_t, element_t> handle(
        static_cast<Parser&&>(_p));

    return ::djinterp::lift_free<
        DParserLayer<element_t>::template at,
        result_t>(handle);
}

// to_parser
//   function: interprets a parsing_program into a parser<R, E> by
// directly walking the tree at parse time — an iterative descent
// through Roll nodes, terminating at a Pure leaf.
//
//   The straightforward fold_free implementation builds nested
// closures (one per Roll layer), so a parse call walks through N
// layers of std::function indirection.  Since each F-layer for
// parser_layer is *linear* — a Roll's parser returns one shared_ptr
// to the next node — we can flatten the descent into a while loop:
// one closure for the whole program, N+1 parser invocations and
// N shared_ptr hops at parse time.  This is the operational form
// of the "free monad over a monad reduces to the monad" identity,
// recovered without going through the fold_free closure tower.
//
//   The parse_state is threaded through each layer's parser; offset
// is advanced as in any composed parser.  An error from any layer
// short-circuits the descent.  The shared_ptr is held in a local
// across iterations so each level survives long enough for the
// next one's parser to be reached.
template<typename R,
         typename E>
D_NODISCARD
DParser<R, E> to_parser(
    const DParsingProgram<R, E>& _program
)
{
    using state_type  = DParseState<E>;
    using output_type = DParseResult<R>;
    using node_type   = DParsingProgram<R, E>;
    using child_ptr   = std::shared_ptr<node_type>;
    using layer_t     = typename node_type::layer_type;

    return DParser<R, E>(
        [_program](state_type& _state) -> output_type
        {
            // First step: the program is held by the closure as a
            // value; descend from it.  After the first hop we hold
            // each level by shared_ptr to keep it alive across the
            // loop iteration.
            if (_program.is_pure())
            {
                return output_type(_program.pure_value());
            }

            const layer_t& root_layer = _program.layer();

            DParseResult<child_ptr> first = root_layer.parse(_state);

            if (!first.ok())
            {
                return output_type(first.error());
            }

            child_ptr current = first.value();

            while (true)
            {
                if (current->is_pure())
                {
                    return output_type(current->pure_value());
                }

                DParseResult<child_ptr> step = current->layer().parse(_state);

                if (!step.ok())
                {
                    return output_type(step.error());
                }

                // shared_ptr assignment keeps the new level alive;
                // the previous current is released, which is safe
                // because its only purpose was to produce the new
                // shared_ptr we now hold.
                current = step.value();
            }
        });
}

// to_parser (deduced)
//   function: as above, its element type E deduced from the program's
// functor, which the alias above cannot give: `DParserLayer<E>::at` is a
// non-deduced context, so `to_parser(program)` finds E as the input type
// of the layer's parser, `F<R>`.
template<template<typename> class F,
         typename R,
         typename E = typename F<R>::input_type>
D_NODISCARD
DParser<R, E> to_parser(
    const ::djinterp::DFree<F, R>& _program
)
{
    return to_parser<R, E>(_program);
}


//==============================================================================
// 4.  free_parser  —  monadic stratum
//==============================================================================

// DFreeParser
//   class: the monadic stratum's DParserExpr face.  Carries a
// parsing_program (the formal free-monad construction) for
// inspection and a cached parser<R, E> (its canonical
// interpretation) for the hot path.  Calling parse_impl uses the
// cached interpretation; program() exposes the underlying
// parsing_program for any non-parse fold.
//
//   The cache is built eagerly at construction so the hot-path
// cost is one std::function indirection — no per-call fold_free.
// If a different interpretation is wanted, fold_free or any other
// algebra can be run over program() directly.
template<typename R,
         typename E = char>
class DFreeParser
    : public DParserExpr<DFreeParser<R, E>>
{
public:
    using input_type   = E;
    using element_type = E;
    using result_type  = R;
    using value_type   = R;
    using state_type   = DParseState<E>;
    using output_type  = DParseResult<R>;
    using program_type = DParsingProgram<R, E>;

    // free_parser (default)
    //   constructor: an uninitialised free_parser whose program
    // always fails when interpreted.  Does not require R to be
    // default-constructible — the underlying fail parser never
    // produces an R value.
    DFreeParser()
        : m_program(m_make_fail_program()),
          m_parser ()
    {
        m_parser = to_parser(m_program);
    }

    explicit DFreeParser(
        program_type _program
    )
        : m_program(static_cast<program_type&&>(_program)),
          m_parser ()
    {
        m_parser = to_parser(m_program);
    }

    output_type
    parse_impl(
        state_type& _state
    ) const
    {
        return m_parser.parse(_state);
    }

    // program
    //   accessor: the underlying free-monad construction, for
    // inspection and alternative interpretations.
    D_NODISCARD
    const program_type&
    program() const D_NOEXCEPT
    {
        return m_program;
    }

    // inner
    //   accessor: the cached interpretation as a parser handle.
    // Provided for symmetry with the applicative / selective
    // wrappers' inner().
    D_NODISCARD
    const DParser<R, E>&
    inner() const D_NOEXCEPT
    {
        return m_parser;
    }

private:
    // m_make_fail_program
    //   helper: builds a one-layer parsing_program whose underlying
    // parser always fails.  Used by the default constructor so an
    // uninitialised free_parser never requires R to be default-
    // constructible.
    static program_type
    m_make_fail_program()
    {
        using state_type  = DParseState<E>;
        using output_type = DParseResult<R>;

        DParser<R, E> fail_p(
            [](state_type& _state) -> output_type
            {
                return output_type::make_error(
                    DParseStatusFailure,
                    _state.m_offset,
                    "free_parser: uninitialised");
            });

        return ::djinterp::lift_free<
            DParserLayer<E>::template at,
            R>(fail_p);
    }

    program_type   m_program;
    DParser<R, E> m_parser;
};

// free_pure
//   factory: monadic pure.  Lifts a value into a free_parser as a
// Pure leaf — the simplest parsing_program.
template<typename R,
         typename E = char>
D_NODISCARD
DFreeParser<R, E> free_pure(
    R _value
)
{
    return DFreeParser<R, E>(
        DParsingProgram<R, E>::pure(
            static_cast<R&&>(_value)));
}

// free_lift
//   factory: lifts an atomic parser into a free_parser as one
// F-layer over Pure leaves.  This is the parser-side counterpart
// of lift_to_program — same operation, returns the wrapper.
template<typename Parser>
D_NODISCARD
auto free_lift(
    Parser _p
) -> DFreeParser<typename clean_t<Parser>::result_type,
                 typename clean_t<Parser>::input_type>
{
    using result_t  = typename clean_t<Parser>::result_type;
    using element_t = typename clean_t<Parser>::input_type;

    return DFreeParser<result_t, element_t>(
        lift_to_program(static_cast<Parser&&>(_p)));
}

// free_bind
//   factory: monadic bind on the parsing_program — runs the
// program, feeds the resulting value into _f to obtain a new
// program, splices that in.  Delegates to monad_bind from the
// functional companion since parsing_program is a registered
// monad.
template<typename R,
         typename E,
         typename F>
D_NODISCARD
auto free_bind(
    const DFreeParser<R, E>& _p,
    F                        _f
) -> DFreeParser<
       typename std::decay<
           decltype(_f(std::declval<R>()))>::type::result_type,
       E>
{
    using next_parser_t =
        typename std::decay<decltype(
            _f(std::declval<R>()))>::type;
    using next_result_t =
        typename next_parser_t::result_type;

    // Build the continuation on the program side: A → program<U, E>.
    auto program_cont = [_f](const R& _v)
        -> DParsingProgram<next_result_t, E>
    {
        next_parser_t inner = _f(_v);
        return inner.program();
    };

    DParsingProgram<next_result_t, E> next_program =
        ::djinterp::monad_bind(_p.program(), program_cont);

    return DFreeParser<next_result_t, E>(
        static_cast<DParsingProgram<next_result_t, E>&&>(
            next_program));
}

// free_map
//   factory: Functor map at the monadic stratum.  Delegates to
// monad_map on the underlying parsing_program (functor via the
// monad bridge), so the resulting program's structure is
// preserved up to a re-mapped Pure leaf type.
template<typename R,
         typename E,
         typename F>
D_NODISCARD
auto free_map(
    const DFreeParser<R, E>& _p,
    F                        _f
) -> DFreeParser<typename std::decay<
                     decltype(_f(std::declval<R>()))>::type,
                 E>
{
    using out_t =
        typename std::decay<decltype(
            _f(std::declval<R>()))>::type;

    DParsingProgram<out_t, E> mapped =
        ::djinterp::monad_map(_p.program(), _f);

    return DFreeParser<out_t, E>(
        static_cast<DParsingProgram<out_t, E>&&>(mapped));
}


//==============================================================================
// 5.  free_ap_parser  —  applicative stratum
//==============================================================================
//   Parser-flavoured wrapper.  The functional companion does not
// (yet) carry a free_applicative<F, A>; when it does, this class
// will be re-pointed to wrap that and use its protocol surface,
// the same way free_parser wraps functional::free.  The combinator
// surface here matches what free_applicative would expose.

// DFreeApParser
//   class: the applicative-only stratum.  Holds an underlying
// parser<R, E>; the restriction is on the combinator surface.
template<typename R,
         typename E = char>
class DFreeApParser
    : public DParserExpr<DFreeApParser<R, E>>
{
public:
    using input_type   = E;
    using element_type = E;
    using result_type  = R;
    using value_type   = R;
    using state_type   = DParseState<E>;
    using output_type  = DParseResult<R>;

    DFreeApParser()
        : m_inner()
    {}

    explicit DFreeApParser(
        DParser<R, E> _inner
    )
        : m_inner(static_cast<DParser<R, E>&&>(_inner))
    {}

    output_type
    parse_impl(
        state_type& _state
    ) const
    {
        return m_inner.parse(_state);
    }

    D_NODISCARD
    const DParser<R, E>&
    inner() const D_NOEXCEPT
    {
        return m_inner;
    }

private:
    DParser<R, E> m_inner;
};

// ap_pure
//   factory: pure of the FreeAp applicative.
template<typename R,
         typename E = char>
D_NODISCARD
DFreeApParser<R, E> ap_pure(
    R _value
)
{
    using state_type  = DParseState<E>;
    using output_type = DParseResult<R>;

    DParser<R, E> inner(
        [_value](state_type& /*_state*/) -> output_type
        {
            return output_type(_value);
        });

    return DFreeApParser<R, E>(
        static_cast<DParser<R, E>&&>(inner));
}

// ap_lift
//   factory: lifts any atomic DParserExpr into the applicative
// stratum.
template<typename Atom>
D_NODISCARD
DFreeApParser<
    typename clean_t<Atom>::result_type,
    typename clean_t<Atom>::input_type>
ap_lift(
    Atom _atom
)
{
    D_STATIC_ASSERT(is_parser<Atom>::value,
                    "ap_lift: argument must be a parser expression");

    using result_t  = typename clean_t<Atom>::result_type;
    using element_t = typename clean_t<Atom>::input_type;

    return DFreeApParser<result_t, element_t>(
        DParser<result_t, element_t>(static_cast<Atom&&>(_atom)));
}

// ap_apply
//   factory: applicative apply.  Runs _pf, then _pa, then applies
// the former to the latter.  Both run in sequence, threading the
// residual.
template<typename Pf,
         typename Pa>
D_NODISCARD
auto ap_apply(
    Pf _pf,
    Pa _pa
) -> DFreeApParser<
       typename std::decay<
           decltype(std::declval<typename Pf::result_type>()(
                        std::declval<typename Pa::result_type>()))>::type,
       typename Pf::input_type>
{
    using fn_t      = typename Pf::result_type;
    using arg_t     = typename Pa::result_type;
    using out_t     =
        typename std::decay<decltype(
            std::declval<fn_t>()(
                std::declval<arg_t>()))>::type;
    using element_t = typename Pf::input_type;
    using state_type  = DParseState<element_t>;
    using output_type = DParseResult<out_t>;

    D_STATIC_ASSERT((std::is_same<typename Pf::input_type,
                        typename Pa::input_type>::value),
                    "ap_apply: branches must share input_type");

    DParser<out_t, element_t> inner(
        [_pf, _pa](state_type& _state) -> output_type
        {
            DParseResult<fn_t> rf = _pf.parse(_state);

            if (!rf.ok())
            {
                return output_type(rf.error());
            }

            DParseResult<arg_t> ra = _pa.parse(_state);

            if (!ra.ok())
            {
                return output_type(ra.error());
            }

            return output_type(rf.value()(ra.value()));
        });

    return DFreeApParser<out_t, element_t>(
        static_cast<DParser<out_t, element_t>&&>(inner));
}

// ap_map
//   factory: applicative map — equivalent to ap_apply(ap_pure(f), p)
// up to the constant-fn indirection.
template<typename Pa,
         typename F>
D_NODISCARD
auto ap_map(
    Pa _pa,
    F  _f
) -> DFreeApParser<
       typename std::decay<
           decltype(_f(std::declval<typename Pa::result_type>()))>::type,
       typename Pa::input_type>
{
    using arg_t     = typename Pa::result_type;
    using out_t     =
        typename std::decay<decltype(
            _f(std::declval<arg_t>()))>::type;
    using element_t = typename Pa::input_type;
    using state_type  = DParseState<element_t>;
    using output_type = DParseResult<out_t>;

    DParser<out_t, element_t> inner(
        [_pa, _f](state_type& _state) -> output_type
        {
            DParseResult<arg_t> r = _pa.parse(_state);

            if (!r.ok())
            {
                return output_type(r.error());
            }

            return output_type(_f(r.value()));
        });

    return DFreeApParser<out_t, element_t>(
        static_cast<DParser<out_t, element_t>&&>(inner));
}


//==============================================================================
// 6.  free_sel_parser  —  selective stratum
//==============================================================================
//   Parser-flavoured wrapper.  Built on top of the functional
// companion's Selective protocol (functional/selective.hpp) via
// the monad bridge: parser<R, E> is a Monad, every Monad is a
// Selective, so sel_select and sel_branch delegate to the
// protocol's selective_select and selective_branch directly.
//
//   The Either type is functional::either<L, R>; sel_either_t is
// retained as a back-compatible alias.  A formal
// free_selective<F, A> over a polynomial functor F is future
// work in the functional layer; when it lands free_sel_parser
// re-points to wrap it the same way free_parser wraps
// functional::free.

// sel_either_t
//   alias: convenience for the functional Either at this stratum.
// Sources from the framework's Selective protocol rather than a
// local definition so a select / branch built against the
// protocol vocabulary slots straight in.
template<typename L,
         typename R>
using sel_either_t = ::djinterp::DEither<L, R>;

// DFreeSelParser
//   class: the selective stratum.  Adds `select` to the
// applicative vocabulary; branches whose discriminant is a parsed
// value, but where the branches themselves are static.
template<typename R,
         typename E = char>
class DFreeSelParser
    : public DParserExpr<DFreeSelParser<R, E>>
{
public:
    using input_type   = E;
    using element_type = E;
    using result_type  = R;
    using value_type   = R;
    using state_type   = DParseState<E>;
    using output_type  = DParseResult<R>;

    DFreeSelParser()
        : m_inner()
    {}

    explicit DFreeSelParser(
        DParser<R, E> _inner
    )
        : m_inner(static_cast<DParser<R, E>&&>(_inner))
    {}

    output_type
    parse_impl(
        state_type& _state
    ) const
    {
        return m_inner.parse(_state);
    }

    D_NODISCARD
    const DParser<R, E>&
    inner() const D_NOEXCEPT
    {
        return m_inner;
    }

private:
    DParser<R, E> m_inner;
};

// sel_pure
//   factory: pure of the selective.
template<typename R,
         typename E = char>
D_NODISCARD
DFreeSelParser<R, E> sel_pure(
    R _value
)
{
    using state_type  = DParseState<E>;
    using output_type = DParseResult<R>;

    DParser<R, E> inner(
        [_value](state_type& /*_state*/) -> output_type
        {
            return output_type(_value);
        });

    return DFreeSelParser<R, E>(
        static_cast<DParser<R, E>&&>(inner));
}

// sel_lift
//   factory: lifts any DParserExpr into the selective stratum.
template<typename Atom>
D_NODISCARD
DFreeSelParser<
    typename clean_t<Atom>::result_type,
    typename clean_t<Atom>::input_type>
sel_lift(
    Atom _atom
)
{
    D_STATIC_ASSERT(is_parser<Atom>::value,
                    "sel_lift: argument must be a parser expression");

    using result_t  = typename clean_t<Atom>::result_type;
    using element_t = typename clean_t<Atom>::input_type;

    return DFreeSelParser<result_t, element_t>(
        DParser<result_t, element_t>(static_cast<Atom&&>(_atom)));
}

// sel_select
//   factory: selective `select`.  Delegates to the functional
// companion's selective_select via the monad bridge — parser<R, E>
// participates as a Selective automatically because it is a Monad.
// The handler-effect type is parser<std::function<R(L)>, E>; the
// discriminant-effect type is parser<either<L, R>, E>.
template<typename L,
         typename R,
         typename E,
         typename PEither,
         typename PHandler>
D_NODISCARD
DFreeSelParser<R, E> sel_select(
    PEither  _p_either,
    PHandler _p_handler
)
{
    D_STATIC_ASSERT(is_parser<PEither>::value &&
                    is_parser<PHandler>::value,
                    "sel_select: both arguments must be parsers");

    using either_t = sel_either_t<L, R>;

    // Erase the inputs to the handle types the selective protocol
    // expects.  parser<either_t, E> is the discriminant; parser<
    // std::function<R(L)>, E> is the handler.
    DParser<either_t, E>                       disc(_p_either);
    DParser<std::function<R(L)>, E>          handler(_p_handler);

    DParser<R, E> inner =
        ::djinterp::selective_select(disc, handler);

    return DFreeSelParser<R, E>(
        static_cast<DParser<R, E>&&>(inner));
}

// sel_branch
//   factory: selective `branch` — given Either<L, R> and two
// handlers, run the appropriate one.  Delegates to
// selective_branch via the monad bridge.
template<typename L,
         typename R,
         typename Out,
         typename E,
         typename PEither,
         typename PLeft,
         typename PRight>
D_NODISCARD
DFreeSelParser<Out, E> sel_branch(
    PEither _p_either,
    PLeft   _p_left,
    PRight  _p_right
)
{
    D_STATIC_ASSERT(is_parser<PEither>::value  &&
                    is_parser<PLeft>::value    &&
                    is_parser<PRight>::value,
                    "sel_branch: all three arguments must be parsers");

    using either_t = sel_either_t<L, R>;

    DParser<either_t, E>                        disc(_p_either);
    DParser<std::function<Out(L)>, E>         fl(_p_left);
    DParser<std::function<Out(R)>, E>         fr(_p_right);

    DParser<Out, E> inner =
        ::djinterp::selective_branch(disc, fl, fr);

    return DFreeSelParser<Out, E>(
        static_cast<DParser<Out, E>&&>(inner));
}


//==============================================================================
// 7.  Cross-stratum lifts
//==============================================================================
//   The strata form a chain
//
//       FreeAp F A  ⊂  FreeSel F A  ⊂  Free F A
//
// — every applicative computation is a selective one, every
// selective is monadic.  Descent is impossible by design: once a
// program has used a stratum-specific operator, it can no longer
// be analysed at a lower stratum.
//
//   For ap_to_monad and sel_to_monad, the underlying parser
// handle is lifted as a single F-layer into the canonical
// parsing_program — the resulting free_parser is a one-layer
// free-monad construction over the same atomic action.

// ap_to_sel
//   function: promotes a FreeAp parser to a FreeSel parser.
template<typename R,
         typename E>
D_NODISCARD
DFreeSelParser<R, E> ap_to_sel(
    const DFreeApParser<R, E>& _p
)
{
    return DFreeSelParser<R, E>(_p.inner());
}

// sel_to_monad
//   function: promotes a FreeSel parser to a Free (monadic)
// parser, lifting the underlying handle into one F-layer of the
// canonical free-monad construction.
template<typename R,
         typename E>
D_NODISCARD
DFreeParser<R, E> sel_to_monad(
    const DFreeSelParser<R, E>& _p
)
{
    return DFreeParser<R, E>(
        lift_to_program(_p.inner()));
}

// ap_to_monad
//   function: composition of the two lifts — promote a FreeAp
// directly to a Free.
template<typename R,
         typename E>
D_NODISCARD
DFreeParser<R, E> ap_to_monad(
    const DFreeApParser<R, E>& _p
)
{
    return DFreeParser<R, E>(
        lift_to_program(_p.inner()));
}

NS_END  // parse
NS_END  // djinterp

#endif  // D_ENV_LANG_IS_CPP17_OR_HIGHER


#endif  // DJINTERP_PARSE_PARSER_FREE_HPP
