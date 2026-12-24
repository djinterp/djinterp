/*******************************************************************************
* djinterp [paradigm]                                               template.hpp
*
* The template-source-sink algebra, rendered in C++.
*   A programming-agnostic formalization. A *system* is a carrier type tau, a
* sink type sigma, and a transformation F : tau x tau -> sigma whose first
* argument is a *template* t and whose second is a *source* alpha;
* F(t, alpha) = beta is the *sink*. The defining identity is the curry /
* evaluate factorization
*
*       F  =  ev . (F_hat x id) ,        F(t, alpha) = ev(F_hat(t), alpha) ,
*
* where F_hat(t) = F_t : tau -> sigma is the *source-transformer* that a
* template names, and ev is the universal evaluation map. `instantiate` is F_hat
* at a point, `evaluate` is ev, and `DTemplateSystem` packages F so the identity
* holds by construction.
*   The pipeline section composes a transformation from stages
* F = f_n . ... . f_1 in which only the first stage is binary (it alone consumes
* the template-source product); every later stage is unary. `reader_stages` is
* the ambient-template variant, threading t to every stage.
*   The parser section is the special case sigma = (rho x tau) + E:
* `DParseOutcome` is that sink (a result rho paired with the remaining source
* tau, summed with an error E), and `kleisli_then` / `kleisli_bind` sequence
* parsers by threading the remaining source forward and short-circuiting on
* failure - the note's `Q <> P` and `P >>= k`.
*   Stands on the core / meta headers only (djinterp.hpp, trait_detect.hpp,
* type_traits.hpp; concepts.hpp under C++20). Requires C++14+ (higher-order
* return-type deduction); self-suppresses on C++11, mirroring transducer.hpp.
*   Trait-triple convention: each `is_X` carries an `is_X_v` (C++14+) and a
* parallel concept (C++20). Implementation classes are `internal::*_helper` and
* model a role; the public factories return them.
*
* HOW TO USE
* ----------
*   Include it, package a transformation as a DTemplateSystem, then instantiate
* a template for its source-transformer and evaluate that on a source; the
* pipeline section builds a transformation from stages, and the parser section
* sequences parsers with kleisli_then and kleisli_bind.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. Below C++14 it is empty.
*
*
* requires:  C++11 <--> C++26
* path:      /inc/djinterp/cpp/paradigm/template/template.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.06.13
*                                                            revised: 2026.12.29
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  TRANSFORMATION TRAITS
    ---------------------
    1.  detection probes (internal)
    2.  transformation_sink
    3.  is_transformation
    4.  source_transformer_sink
    5.  is_source_transformer
2.  THE ALGEBRA
    -----------
    1.  evaluate
    2.  DTransformerHelper (internal)
    3.  instantiate
    4.  DTemplateSystem
    5.  make_template_system
3.  STAGE PIPELINES
    ---------------
    1.  unary_chain_helper (internal)
    2.  DStageChainHelper (internal)
    3.  stages
    4.  reader_chain_helper (internal)
    5.  reader_stages
4.  PARSERS (sigma = (rho x tau) + E)
    ---------------------------------
    1.  DParseSuccessTag, DParseFailureTag (internal)
    2.  DParseOutcome
    3.  parse_success
        parse_failure
    4.  is_parse_outcome
    5.  DParserSystem
    6.  DKleisliThenHelper, DKleisliBindHelper (internal)
    7.  kleisli_then
        kleisli_bind
5.  CONCEPTS (C++20)
    ----------------
*/

#ifndef DJINTERP_PARADIGM_TEMPLATE_HPP
#define DJINTERP_PARADIGM_TEMPLATE_HPP 1

// FLOOR, FOR NOW: below C++11 this file is empty, rather than an error (README
// rule 5). The owner's ruling: compile at every level first; port to C++98
// only where something needs it.
#include "../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// std
#include <type_traits>  // std::is_same, std::integral_constant
#include <utility>      // std::declval
// djinterp
#include "../../djinterp.hpp"           // framework root
#include "../../meta/type_utility.hpp"  // clean_t
#include "../../meta/trait_detect.hpp"  // D_TYPE_TRAIT_VALUE_BOOL,
                                        // _IS_SPECIALIZATION_OF
#include "../../meta/type_traits.hpp"   // nonesuch, invoke_result_t

#if D_ENV_CPP_FEATURE_LANG_CONCEPTS
    #include "../../meta/concepts.hpp"  // the framework's concepts
#endif


// This module is higher-order: it leans on C++14 return-type deduction.  On a
// strict C++11 toolchain it contributes nothing rather than failing to compile
// (the same self-suppression transducer.hpp uses).
#if D_ENV_LANG_IS_CPP14_OR_HIGHER

NS_DJINTERP


//==============================================================================
// 1.  TRANSFORMATION TRAITS
//==============================================================================
//   A *source* and a *template* are both inhabitants of the carrier type tau;
// they are roles, not distinct types, so there is nothing type-level to detect
// for them (this is the homogeneity the formalization rests on).  What is
// detectable is the shape of a transformation and of the transformers it
// curries to.

//   The detectors below are *tagless*: each forms its detection expression in
// the return type of an overloaded probe and reads it back with `decltype`.
// The `(int)` overload is preferred when the expression type-checks; on
// substitution failure the `(...)` fallback supplies `nonesuch`.  No
// `typename = void` slot and no void_t-keyed partial specialization - the same
// structural style the core `is_invocable` uses.  Each `is_X` is then just the
// statement that the corresponding sink is detectable, so the detection
// expression lives in exactly one place.

// 1.1    detection probes (internal)
//------------------------------------------------------------------------------
NS_INTERNAL

    // transformation_sink_probe
    /**
     * @brief Tagless detector for `F(const Tau&, const Tau&)`.
     *
     * @return the sink type, `F(const Tau&, const Tau&)`; declared only, for
     *         unevaluated contexts.
     *
     * The leading overload's return type is the deduced sink; on substitution
     * failure the variadic overload yields `nonesuch`. Declared, never
     * defined - used only in unevaluated context.
     *
     * Fn is probed as `const Fn&`, NOT as an rvalue. This is what the algebra
     * actually does: `DTransformerHelper` and `DTemplateSystem` store F by
     * value and invoke it from const member functions, so a transformation must
     * be const-callable. Probing the rvalue instead would admit a functor whose
     * operator() is non-const - `is_transformation` (and the
     * `transformation_for` concept built on it) would report true, and the
     * failure would then surface deep inside the algebra rather than at the
     * constraint. F is a mathematical map; const-callability is the contract.
     */
    template<typename Fn,
             typename Tau>
    auto
    transformation_sink_probe(
        int
    ) -> invoke_result_t<const Fn&, const Tau&, const Tau&>;

    // transformation_sink_probe (fallback)
    /**
     * @brief transformation_sink_probe's fallback, chosen on substitution
     *        failure.
     *
     * @return `nonesuch`; declared only, for unevaluated contexts.
     */
    template<typename,
             typename>
    auto
    transformation_sink_probe(
        ...
    ) -> nonesuch;

    // source_transformer_probe
    /**
     * @brief Tagless detector for `g(const Tau&)` - the shape of a
     *        source-transformer F_t.
     *
     * @return the sink type, `g(const Tau&)`; declared only, for unevaluated
     *         contexts.
     *
     * Same overload structure, and the same const-callability contract: the
     * kleisli helpers store parsers by value and invoke them from const member
     * functions, and the canonical F_t (`DTransformerHelper`) is itself
     * const-callable.
     */
    template<typename Fn,
             typename Tau>
    auto
    source_transformer_probe(
        int
    ) -> invoke_result_t<const Fn&, const Tau&>;

    // source_transformer_probe (fallback)
    /**
     * @brief source_transformer_probe's fallback, chosen on substitution
     *        failure.
     *
     * @return `nonesuch`; declared only, for unevaluated contexts.
     */
    template<typename,
             typename>
    auto
    source_transformer_probe(
        ...
    ) -> nonesuch;

NS_END  // internal

// 1.2    transformation_sink
//------------------------------------------------------------------------------
// transformation_sink
//   trait: the sink type sigma produced by a transformation Fn applied to a
// template and a source, both of carrier type Tau (i.e. the result of
// `F(const Tau&, const Tau&)`), or `nonesuch` when Fn is not so callable.
template<typename Fn,
         typename Tau>
struct transformation_sink
{
    using type = decltype(internal::transformation_sink_probe<Fn, Tau>(0));
};

// transformation_sink_t
//   type: convenience alias for transformation_sink<Fn, Tau>::type.
template<typename Fn,
         typename Tau>
using transformation_sink_t = typename transformation_sink<Fn, Tau>::type;

// 1.3    is_transformation
//------------------------------------------------------------------------------
// is_transformation
//   trait: true iff Fn is a transformation over carrier Tau - callable as
// `F(const Tau&, const Tau&)`, i.e. its sink is detectable.  Parallel
// concept: `transformation_for`.
template<typename Fn,
         typename Tau>
struct is_transformation
    : std::integral_constant<bool,
          !std::is_same<transformation_sink_t<Fn, Tau>, nonesuch>::value>
{};

// is_transformation_v
//   value: variable-template shorthand for is_transformation<Fn, Tau>::value.
// (Two-parameter trait, so the unary D_TYPE_TRAIT_VALUE_BOOL sugar does not
// apply; the standard gating is reproduced here by hand.)
#if D_ENV_LANG_IS_CPP17_OR_HIGHER
    template<typename Fn,
             typename Tau>
    D_CONSTEXPR_INLINE_VAR bool is_transformation_v =
        is_transformation<Fn, Tau>::value;
#elif D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES
    template<typename Fn,
             typename Tau>
    constexpr bool is_transformation_v = is_transformation<Fn, Tau>::value;
#endif

// 1.4    source_transformer_sink
//------------------------------------------------------------------------------
// source_transformer_sink
//   trait: the sink sigma produced by a source-transformer F_t applied to a
// single source of carrier Tau (i.e. the result of `g(const Tau&)`), or
// `nonesuch` when Fn is not so callable.
template<typename Fn,
         typename Tau>
struct source_transformer_sink
{
    using type = decltype(internal::source_transformer_probe<Fn, Tau>(0));
};

// source_transformer_sink_t
//   type: convenience alias for source_transformer_sink<Fn, Tau>::type.
template<typename Fn,
         typename Tau>
using source_transformer_sink_t =
    typename source_transformer_sink<Fn, Tau>::type;

// 1.5    is_source_transformer
//------------------------------------------------------------------------------
// is_source_transformer
//   trait: true iff Fn is a source-transformer F_t : tau -> sigma over carrier
// Tau - callable as `g(const Tau&)`, i.e. its sink is detectable.  Parallel
// concept: `source_transformer_for`.
template<typename Fn,
         typename Tau>
struct is_source_transformer
    : std::integral_constant<bool,
          !std::is_same<source_transformer_sink_t<Fn, Tau>, nonesuch>::value>
{};

// is_source_transformer_v
//   value: variable-template shorthand for the trait above.
#if D_ENV_LANG_IS_CPP17_OR_HIGHER
    template<typename Fn,
             typename Tau>
    D_CONSTEXPR_INLINE_VAR bool is_source_transformer_v =
        is_source_transformer<Fn, Tau>::value;
#elif D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES
    template<typename Fn,
             typename Tau>
    constexpr bool is_source_transformer_v =
        is_source_transformer<Fn, Tau>::value;
#endif


//==============================================================================
// 2.  THE ALGEBRA
//==============================================================================

// 2.1    evaluate
//------------------------------------------------------------------------------
// evaluate
/**
 * @brief The universal evaluation map ev : (tau -> sigma) x tau -> sigma.
 *
 * @param[in] _g      the source-transformer, F_t.
 * @param[in] _alpha  the source.
 * @return the sink, `_g(_alpha)`.
 *
 * Applies a source-transformer _g (an F_t) to a source _alpha and returns the
 * sink. The whole module exists to make `evaluate(instantiate(fn, t), alpha)`
 * equal `fn(t, alpha)` - the factorization F = ev . (F_hat x id).
 */
template<typename Transformer,
         typename Source>
D_NODISCARD D_CONSTEXPR
auto
evaluate(
    Transformer&& _g,
    Source&&      _alpha
) D_NOEXCEPT_IF(noexcept(static_cast<Transformer&&>(_g)(
                     static_cast<Source&&>(_alpha))))
{
    return static_cast<Transformer&&>(_g)(static_cast<Source&&>(_alpha));
}

// 2.2    DTransformerHelper (internal)
//------------------------------------------------------------------------------
NS_INTERNAL

    // DTransformerHelper
    //   class: the curried transformer F_t = F(t, .) : tau -> sigma - the image
    // of a template t under F_hat. Holds the transformation F (decayed) and the
    // bound template; calling it with a source applies F. Returned by
    // `instantiate` and by `DTemplateSystem::instantiate`.
    template<typename Fn,
             typename Tau>
    class DTransformerHelper
    {
    public:
        using carrier_type = Tau;
        using sink_type    = transformation_sink_t<Fn, Tau>;

        // DTransformerHelper
        /**
         * @brief Binds a template to a transformation.
         *
         * @param[in] _fn              the transformation, F.
         * @param[in] _bound_template  the template, t.
         */
        D_CONSTEXPR DTransformerHelper(
            const Fn&  _fn,
            const Tau& _bound_template
        )
            : m_fn(_fn),
              m_template(_bound_template)
        {}

        // operator() (t, alpha)
        /**
         * @brief Applies F_t to a source: F(t, alpha).
         *
         * @param[in] _source  the source, alpha.
         * @return the sink.
         */
        D_NODISCARD D_CONSTEXPR sink_type operator()(
            const Tau& _source
        ) const
        {
            return m_fn(m_template,
                        _source);
        }

    private:
        Fn   m_fn;
        Tau m_template;
    };

NS_END  // internal

// 2.3    instantiate
//------------------------------------------------------------------------------
// instantiate
/**
 * @brief F_hat at a point.
 *
 * @param[in] _fn  the transformation, F.
 * @param[in] _t   the template, t.
 * @return the source-transformer F_t.
 *
 * Decodes a template _t under a bare transformation _fn into its
 * source-transformer F_t : tau -> sigma, so that `evaluate(instantiate(fn, t),
 * alpha) == fn(t, alpha)`. The carrier tau is deduced from the template
 * argument.
 */
template<typename Fn,
         typename Tau>
D_NODISCARD D_CONSTEXPR
internal::DTransformerHelper<clean_t<Fn>, clean_t<Tau>>
instantiate(
    Fn&&  _fn,
    Tau&& _t
)
{
    return internal::DTransformerHelper<clean_t<Fn>, clean_t<Tau>>(
        static_cast<Fn&&>(_fn),
        static_cast<Tau&&>(_t));
}

// 2.4    DTemplateSystem
//------------------------------------------------------------------------------
// DTemplateSystem
//   class: a template-source-sink system (tau, sigma, F) realized as a value.
// Holds the transformation F : tau x tau -> sigma.  `apply` (and operator()) is
// the uncurried F; `instantiate` is F_hat (it returns the transformer F_t); and
// the identity
//       apply(t, alpha) == evaluate(instantiate(t), alpha) is the factorization
// F = ev . (F_hat x id), true here by construction. The sink type defaults to
// the deduced sigma but may be pinned (see DParserSystem).
template<typename Fn,
         typename Tau,
         typename Sigma = transformation_sink_t<Fn, Tau>>
class DTemplateSystem
{
public:
    using carrier_type        = Tau;
    using sink_type           = Sigma;
    using transformation_type = Fn;
    using transformer_type    = internal::DTransformerHelper<Fn, Tau>;

    // DTemplateSystem
    /**
     * @brief Wraps a transformation.
     *
     * @param[in] _fn  the transformation, F.
     */
    D_CONSTEXPR
    explicit DTemplateSystem(
        const Fn& _fn
    )
        : m_fn(_fn)
    {}

    // apply
    /**
     * @brief The uncurried F(t, alpha) = beta.
     *
     * @param[in] _bound_template  the template, t.
     * @param[in] _source          the source, alpha.
     * @return the sink, beta.
     */
    D_NODISCARD D_CONSTEXPR sink_type
    apply(
        const Tau& _bound_template,
        const Tau& _source
    ) const
    {
        return m_fn(_bound_template,
                    _source);
    }

    // operator()
    /**
     * @brief The uncurried F(t, alpha) = beta; apply()'s alias.
     *
     * @param[in] _bound_template  the template, t.
     * @param[in] _source          the source, alpha.
     * @return the sink, beta.
     */
    D_NODISCARD D_CONSTEXPR sink_type
    operator()(
        const Tau& _bound_template,
        const Tau& _source
    ) const
    {
        return m_fn(_bound_template,
                    _source);
    }

    // instantiate
    /**
     * @brief F_hat: decodes a template into its transformer F_t.
     *
     * @param[in] _bound_template  the template, t.
     * @return the source-transformer F_t.
     */
    D_NODISCARD D_CONSTEXPR transformer_type
    instantiate(
        const Tau& _bound_template
    ) const
    {
        return transformer_type(m_fn,
                                _bound_template);
    }

    // transformation
    /**
     * @brief The underlying transformation, F.
     *
     * @return a const reference to it.
     */
    D_NODISCARD D_CONSTEXPR const Fn&
    transformation() const
    {
        return m_fn;
    }

private:
    Fn m_fn;
};

// 2.5    make_template_system
//------------------------------------------------------------------------------
// make_template_system
/**
 * @brief Build a DTemplateSystem over carrier Tau (explicit, since it is not
 *        deducible from a generic binary F) from a transformation _fn; the sink
 *        type sigma is deduced from `F(tau, tau)`.
 *
 * @param[in] _fn  the transformation, F.
 * @return the system.
 */
template<typename Tau,
         typename Fn>
D_NODISCARD D_CONSTEXPR
DTemplateSystem<clean_t<Fn>, Tau>
make_template_system(
    Fn&& _fn
)
{
    return DTemplateSystem<clean_t<Fn>, Tau>(static_cast<Fn&&>(_fn));
}


//==============================================================================
// 3.  STAGE PIPELINES
//==============================================================================
//   A transformation may be assembled from stages F = f_n . ... . f_1.  Only
// f_1 is binary - it alone consumes the (template, source) product; every
// later stage is unary.  The result is itself a transformation, pluggable as
// the F of a DTemplateSystem.

// 3.1    unary_chain_helper (internal)
//------------------------------------------------------------------------------
NS_INTERNAL

    // unary_chain_helper
    //   class: left-to-right composition of unary stages, g_n . ... . g_1.  The
    // empty chain is the identity.  Stages held by value (decayed).
    // forward declarations
    template<typename... Gs>
    class unary_chain_helper;

    // unary_chain_helper<> (identity)
    //   class: the empty chain - returns its argument unchanged.
    template<>
    class unary_chain_helper<>
    {
    public:
        // unary_chain_helper (empty chain)
        /**
         * @brief Constructs the empty chain, the identity.
         */
        D_CONSTEXPR unary_chain_helper()
        {}

        // operator()
        /**
         * @brief Applies the empty chain: the identity.
         *
         * @param[in] _x  the value.
         * @return `_x`.
         */
        template<typename X>
        D_NODISCARD D_CONSTEXPR X operator()(
            X _x
        ) const
        {
            return _x;
        }
    };

    // unary_chain_helper<G, Gs...>
    //   class: peel the head stage G, then run the remaining chain on its
    // output.
    template<typename    G,
             typename... Gs>
    class unary_chain_helper<G, Gs...>
    {
    public:
        // unary_chain_helper
        /**
         * @brief Constructs a chain of unary stages.
         *
         * @param[in] _g   the first stage.
         * @param[in] _gs  the stages after it, applied in order.
         */
        D_CONSTEXPR
        explicit unary_chain_helper(
            const G&     _g,
            const Gs&... _gs
        )
            : m_g(_g),
              m_rest(_gs...)
        {}

        // operator()
        /**
         * @brief Applies the stages in order.
         *
         * @param[in] _x  the value.
         * @return the last stage's result.
         */
        template<typename X>
        D_NODISCARD D_CONSTEXPR auto operator()(
            X _x
        ) const
        {
            return m_rest(m_g(static_cast<X&&>(_x)));
        }

    private:
        G                          m_g;
        unary_chain_helper<Gs...> m_rest;
    };

    // 3.2    DStageChainHelper (internal)
    //--------------------------------------------------------------------------
    // DStageChainHelper
    //   class: a binary first stage f_1 : tau x tau -> tau_1 followed by the
    // unary chain f_2 .. f_n.  Calling with (t, alpha) runs f_1 on the product
    // and threads its result through the tail; the whole is a transformation.
    template<typename    First,
             typename... Rest>
    class DStageChainHelper
    {
    public:
        // DStageChainHelper
        /**
         * @brief Constructs the chain of a binary first stage and unary stages
         *        after it.
         *
         * @param[in] _first  the first stage, binary: (template, source).
         * @param[in] _rest   the stages after it, applied in order.
         */
        D_CONSTEXPR
        explicit DStageChainHelper(
            const First&   _first,
            const Rest&... _rest
        )
            : m_first(_first),
              m_tail(_rest...)
        {}

        // operator()
        /**
         * @brief Applies the first stage to the template and the source, then
         *        the others in order.
         *
         * @param[in] _bound_template  the template, t.
         * @param[in] _source          the source, alpha.
         * @return the last stage's result.
         */
        template<typename Tau>
        D_NODISCARD D_CONSTEXPR auto operator()(
            const Tau& _bound_template,
            const Tau& _source
        ) const
        {
            return m_tail(m_first(_bound_template,
                                  _source));
        }

    private:
        First                        m_first;
        unary_chain_helper<Rest...> m_tail;
    };

NS_END  // internal

// 3.3    stages
//------------------------------------------------------------------------------
// stages
/**
 * @brief Assemble a transformation F = f_n . ... . f_1 from a binary first
 *        stage f_1 : tau x tau -> tau_1 and zero or more unary stages f_2 ..
 *        f_n.
 *
 * @param[in] _first  the first stage, binary: (template, source).
 * @param[in] _rest   the stages after it, applied in order.
 * @return the assembled transformation.
 *
 * The template is consumed at stage 1 and is invisible thereafter; see
 * `reader_stages` for the ambient-template variant.
 */
template<typename    First,
         typename... Rest>
D_NODISCARD D_CONSTEXPR
internal::DStageChainHelper<clean_t<First>, clean_t<Rest>...>
stages(
    First&&   _first,
    Rest&&... _rest
)
{
    return internal::DStageChainHelper<clean_t<First>, clean_t<Rest>...>(
        static_cast<First&&>(_first),
        static_cast<Rest&&>(_rest)...);
}

// 3.4    reader_chain_helper (internal)
//------------------------------------------------------------------------------
NS_INTERNAL

    // reader_chain_helper
    //   class: the ambient-template ("Reader") stage chain.  Every stage is
    // binary (template, x) -> y; the template is threaded into all of them, so
    // F_t = (f_n)_t . ... . (f_1)_t.  The first stage's x is the source.
    // forward declarations
    template<typename... Fs>
    class reader_chain_helper;

    // reader_chain_helper<F> (last stage)
    //   class: a single ambient stage - apply f(template, x).
    template<typename F>
    class reader_chain_helper<F>
    {
    public:
        // reader_chain_helper
        /**
         * @brief Constructs the chain of one binary stage.
         *
         * @param[in] _f  the stage.
         */
        D_CONSTEXPR
        explicit reader_chain_helper(
            const F& _f
        )
            : m_f(_f)
        {}

        // operator()
        /**
         * @brief Applies the stage to the template and a value.
         *
         * @param[in] _bound_template  the template, t.
         * @param[in] _x               the value.
         * @return the stage's result.
         */
        template<typename Tau,
                 typename X>
        D_NODISCARD D_CONSTEXPR auto operator()(
            const Tau& _bound_template,
            const X&   _x
        ) const
        {
            return m_f(_bound_template,
                       _x);
        }

    private:
        F m_f;
    };

    // reader_chain_helper<F, Next, Rest...>
    //   class: run the head ambient stage, then the rest - both fed the same
    // template.
    template<typename    F,
             typename    Next,
             typename... Rest>
    class reader_chain_helper<F, Next, Rest...>
    {
    public:
        // reader_chain_helper
        /**
         * @brief Constructs the chain of binary stages, each given the
         *        template.
         *
         * @param[in] _f     the stage.
         * @param[in] _next  the stage after it.
         * @param[in] _rest  the stages after it, applied in order.
         */
        D_CONSTEXPR reader_chain_helper(
            const F&     _f,
            const Next&  _next,
            const Rest&... _rest
        )
            : m_f(_f),
              m_rest(_next,
                     _rest...)
        {}

        // operator()
        /**
         * @brief Applies the stages in order, each to the template and the
         *        result before it.
         *
         * @param[in] _bound_template  the template, t.
         * @param[in] _x               the value.
         * @return the last stage's result.
         */
        template<typename Tau,
                 typename X>
        D_NODISCARD D_CONSTEXPR auto operator()(
            const Tau& _bound_template,
            const X&   _x
        ) const
        {
            return m_rest(_bound_template,
                          m_f(_bound_template,
                              _x));
        }

    private:
        F                                    m_f;
        reader_chain_helper<Next, Rest...> m_rest;
    };

NS_END  // internal

// 3.5    reader_stages
//------------------------------------------------------------------------------
// reader_stages
/**
 * @brief Assemble a transformation in the Reader / environment convention, F_t
 *        = (f_n)_t . ... .
 *
 * @param[in] _first  the first stage, binary: (template, source).
 * @param[in] _rest   the stages after it, applied in order.
 * @return the assembled transformation.
 *
 * (f_1)_t, where the template is ambient to every stage. Each stage is binary
 * (template, x) -> y; the first stage's second argument is the source. Like
 * `stages`, the result is a transformation usable as F.
 */
template<typename    First,
         typename... Rest>
D_NODISCARD D_CONSTEXPR
internal::reader_chain_helper<clean_t<First>, clean_t<Rest>...>
reader_stages(
    First&&   _first,
    Rest&&... _rest
)
{
    return internal::reader_chain_helper<clean_t<First>, clean_t<Rest>...>(
        static_cast<First&&>(_first),
        static_cast<Rest&&>(_rest)...);
}


//==============================================================================
// 4.  PARSERS (sigma = (rho x tau) + E)
//==============================================================================
//   A parser is just a transformation whose sink has the shape (rho x tau) + E:
// a result rho paired with the remaining source tau on success, or an error E.
// Nothing in the schema changes - only the choice of sigma.  An instantiated
// parser is the source-transformer P_t : tau -> DParseOutcome.

// 4.1    DParseSuccessTag, DParseFailureTag (internal)
//------------------------------------------------------------------------------
NS_INTERNAL

    // DParseSuccessTag
    //   tag: selects DParseOutcome's success constructor.
    struct DParseSuccessTag
    {};

    // DParseFailureTag
    //   tag: selects DParseOutcome's failure constructor.
    struct DParseFailureTag
    {};

NS_END  // internal

// 4.2    DParseOutcome
//------------------------------------------------------------------------------
// DParseOutcome
//   class: a concrete (rho x tau) + E.  On success it carries a result of type
// Result and the remaining source of type Source; on failure it carries an
// Error.  Build it with `parse_success` / `parse_failure`.
//   Didactic storage: the three components share the object and the inactive
// ones are value-initialized, so Result, Source and Error must be
// default-constructible. A production parser would instead pin sigma to a true
// sum such as `DResult<pair<rho, tau>, E>` (union storage, no such
// requirement).
template<typename Result,
         typename Source,
         typename Error>
class DParseOutcome
{
public:
    using result_type = Result;
    using source_type = Source;
    using error_type  = Error;

    // DParseOutcome (success)
    /**
     * @brief Constructs a success: ((value, remaining), ok).
     *
     * @param[in] _value      the result, rho.
     * @param[in] _remaining  the leftover source, tau.
     */
    D_CONSTEXPR DParseOutcome(
        internal::DParseSuccessTag,
        const Result& _value,
        const Source& _remaining
    )
        : m_value(_value),
          m_remaining(_remaining),
          m_error(),
          m_ok(true)
    {}

    // DParseOutcome (failure)
    /**
     * @brief Constructs a failure: (error, !ok).
     *
     * @param[in] _error  the failure, E.
     */
    D_CONSTEXPR DParseOutcome(
        internal::DParseFailureTag,
        const Error& _error
    )
        : m_value(),
          m_remaining(),
          m_error(_error),
          m_ok(false)
    {}

    // is_ok
    /**
     * @brief Whether the parse succeeded.
     *
     * @return `true` if it did.
     */
    D_NODISCARD D_CONSTEXPR
    bool is_ok() const
    {
        return m_ok;
    }

    // is_err
    /**
     * @brief Whether the parse failed.
     *
     * @return `true` if it did.
     */
    D_NODISCARD D_CONSTEXPR
    bool is_err() const
    {
        return !m_ok;
    }

    // operator bool
    /**
     * @brief Whether the parse succeeded; is_ok().
     *
     * @return `true` if it did.
     */
    D_NODISCARD explicit D_CONSTEXPR
    operator bool() const
    {
        return m_ok;
    }

    // value
    /**
     * @brief The produced result, rho.
     *
     * @return a const reference to it.
     *
     * Defined only when is_ok().
     */
    D_NODISCARD D_CONSTEXPR
    const Result& value() const
    {
        return m_value;
    }

    // remaining
    /**
     * @brief The leftover source tau, threaded to the next stage.
     *
     * @return a const reference to it.
     */
    D_NODISCARD D_CONSTEXPR
    const Source& remaining() const
    {
        return m_remaining;
    }

    // error
    /**
     * @brief The failure, E.
     *
     * @return a const reference to it.
     *
     * Defined only when is_err().
     */
    D_NODISCARD D_CONSTEXPR
    const Error& error() const
    {
        return m_error;
    }

private:
    Result m_value;
    Source m_remaining;
    Error   m_error;
    bool    m_ok;
};

// 4.3    parse_success, parse_failure
//------------------------------------------------------------------------------
// parse_success
/**
 * @brief Build a successful DParseOutcome carrying a result _value and the
 *        remaining source _rem.
 *
 * @param[in] _value  the result, rho.
 * @param[in] _rem    the leftover source, tau.
 * @return the successful outcome.
 *
 * The error type Error is explicit - on success no E is otherwise present to
 * deduce it from.
 */
template<typename Error,
         typename Result,
         typename Source>
D_NODISCARD D_CONSTEXPR
DParseOutcome<clean_t<Result>, clean_t<Source>, Error>
parse_success(
    Result&& _value,
    Source&& _rem
)
{
    return DParseOutcome<clean_t<Result>, clean_t<Source>, Error>(
        internal::DParseSuccessTag{},
        static_cast<Result&&>(_value),
        static_cast<Source&&>(_rem));
}

// parse_failure
/**
 * @brief Build a failed DParseOutcome carrying an _error.
 *
 * @param[in] _error  the failure, E.
 * @return the failed outcome.
 *
 * The result and source types are explicit - on failure no rho / tau value is
 * present.
 */
template<typename Result,
         typename Source,
         typename Error>
D_NODISCARD D_CONSTEXPR
DParseOutcome<Result, Source, clean_t<Error>>
parse_failure(
    Error&& _error
)
{
    return DParseOutcome<Result, Source, clean_t<Error>>(
        internal::DParseFailureTag{},
        static_cast<Error&&>(_error));
}

// 4.4    is_parse_outcome
//------------------------------------------------------------------------------
// is_parse_outcome
//   trait: true iff Type is a DParseOutcome<...> (+ is_parse_outcome_v).
D_TYPE_TRAIT_IS_SPECIALIZATION_OF(is_parse_outcome, DParseOutcome)

// 4.5    DParserSystem
//------------------------------------------------------------------------------
// DParserSystem
//   type: a DTemplateSystem whose sink is pinned to the parser shape
// (rho x tau) + E.  The transformation Fn is the grammar-and-input map
// P : tau x tau -> DParseOutcome<rho, tau, E>; `instantiate` yields P_t.
template<typename Fn,
         typename Tau,
         typename Result,
         typename Error>
using DParserSystem =
    DTemplateSystem<Fn, Tau, DParseOutcome<Result, Tau, Error>>;

// 4.6    DKleisliThenHelper, DKleisliBindHelper (internal)
//------------------------------------------------------------------------------
NS_INTERNAL

    // DKleisliThenHelper
    //   class: sequences two instantiated parsers P_t, Q_t : tau ->
    // DParseOutcome sharing a source type and error type. Runs P; on success it
    // threads P's leftover source into Q and keeps Q's result; on failure it
    // short-circuits, re-tagging P's error as Q's outcome type. This is the
    // note's `Q <> P`.
    template<typename P,
             typename Q>
    class DKleisliThenHelper
    {
    public:
        // DKleisliThenHelper
        /**
         * @brief Constructs the sequence of two parsers.
         *
         * @param[in] _p  the first parser.
         * @param[in] _q  the second parser.
         */
        D_CONSTEXPR DKleisliThenHelper(
            const P& _p,
            const Q& _q
        )
            : m_p(_p),
              m_q(_q)
        {}

        // operator()
        /**
         * @brief Runs the first parser, then the second on its leftover source.
         *
         * @param[in] _source  the source, alpha.
         * @return the second parser's outcome, or the first's failure.
         */
        template<typename Source>
        D_NODISCARD D_CONSTEXPR_CPP14 auto operator()(
            const Source& _source
        ) const
        {
            using out_t = decltype(m_q(_source));

            auto first = m_p(_source);

            // success: feed P's leftover into Q
            if (first.is_ok())
            {
                return m_q(first.remaining());
            }

            return parse_failure<typename out_t::result_type,
                                 typename out_t::source_type>(first.error());
        }

    private:
        P m_p;
        Q m_q;
    };

    // DKleisliBindHelper
    //   class: monadic bind for parsers.  K is a continuation
    // (const result& -> parser): runs P, and on success applies K to the result
    // and runs the resulting parser on P's leftover source; failure
    // short-circuits.  This is the general `P >>= k`.
    template<typename P,
             typename K>
    class DKleisliBindHelper
    {
    public:
        // DKleisliBindHelper
        /**
         * @brief Constructs the bind of a parser and a continuation.
         *
         * @param[in] _p  the first parser.
         * @param[in] _k  the continuation: maps `_p`'s result to the next
         *                parser.
         */
        D_CONSTEXPR DKleisliBindHelper(
            const P& _p,
            const K& _k
        )
            : m_p(_p),
              m_k(_k)
        {}

        // operator()
        /**
         * @brief Runs the parser, then the parser its result maps to, on its
         *        leftover source.
         *
         * @param[in] _source  the source, alpha.
         * @return the second parser's outcome, or the first's failure.
         */
        template<typename Source>
        D_NODISCARD D_CONSTEXPR_CPP14 auto operator()(
            const Source& _source
        ) const
        {
            auto first = m_p(_source);

            using cont_t = decltype(m_k(first.value()));
            using out_t  = decltype(std::declval<cont_t>()(_source));

            // success: run the continuation parser on P's leftover
            if (first.is_ok())
            {
                return m_k(first.value())(first.remaining());
            }

            return parse_failure<typename out_t::result_type,
                                 typename out_t::source_type>(first.error());
        }

    private:
        P m_p;
        K m_k;
    };

NS_END  // internal

// 4.7    kleisli_then, kleisli_bind
//------------------------------------------------------------------------------
// kleisli_then
/**
 * @brief Sequence two parsers, threading the remaining source and keeping the
 *        second parser's result (the note's `Q <> P`).
 *
 * @param[in] _p  the first parser.
 * @param[in] _q  the second parser.
 * @return the sequenced parser.
 *
 * Both must share the source and error types; the result type may differ.
 */
template<typename P,
         typename Q>
D_NODISCARD D_CONSTEXPR
internal::DKleisliThenHelper<clean_t<P>, clean_t<Q>>
kleisli_then(
    P&& _p,
    Q&& _q
)
{
    return internal::DKleisliThenHelper<clean_t<P>, clean_t<Q>>(
        static_cast<P&&>(_p),
        static_cast<Q&&>(_q));
}

// kleisli_bind
/**
 * @brief Monadic bind `P >>= k`, where _k maps the result of _p to the next
 *        parser; the leftover source is threaded and failure short-circuits.
 *
 * @param[in] _p  the first parser.
 * @param[in] _k  the continuation: maps `_p`'s result to the next parser.
 * @return the bound parser.
 */
template<typename P,
         typename K>
D_NODISCARD D_CONSTEXPR
internal::DKleisliBindHelper<clean_t<P>, clean_t<K>>
kleisli_bind(
    P&& _p,
    K&& _k
)
{
    return internal::DKleisliBindHelper<clean_t<P>, clean_t<K>>(
        static_cast<P&&>(_p),
        static_cast<K&&>(_k));
}

NS_END  // djinterp


//==============================================================================
// 5.  CONCEPTS (C++20)
//==============================================================================
//   Concept parallels of the section-I / section-IV traits, following the
// trait-triple convention: where an `is_X` trait exists, a concept named `X`,
// `X_for`, or `X_c` lives alongside it.

#if D_ENV_CPP_FEATURE_LANG_CONCEPTS

NS_DJINTERP

// transformation_for
//   concept: Fn is a transformation F : tau x tau -> sigma over carrier Tau.
template<typename Fn,
         typename Tau>
concept transformation_for = is_transformation<Fn, Tau>::value;

// source_transformer_for
//   concept: Fn is a source-transformer F_t : tau -> sigma over carrier Tau.
template<typename Fn,
         typename Tau>
concept source_transformer_for = is_source_transformer<Fn, Tau>::value;

// parse_outcome_c
//   concept: Type is a DParseOutcome<...> - a (rho x tau) + E parser sink.
template<typename Type>
concept parse_outcome_c = is_parse_outcome<Type>::value;

NS_END  // djinterp

#endif  // D_ENV_CPP_FEATURE_LANG_CONCEPTS

#endif  // D_ENV_LANG_IS_CPP14_OR_HIGHER

#endif  // floor, for now


#endif  // DJINTERP_PARADIGM_TEMPLATE_HPP
