/*******************************************************************************
* djinterp [option]                                               optionator.hpp
*
*   The bridge between the option subframework and the functional dataflow
* subframework: a pipeline configured by options and joined by operator|.
* A DOptionator<...> carries a DOptionSet as a compile-time environment;
* the stages piped into it take their configuration from it and contribute
* a source (a DProducer<>) or a transform (a transducer); a terminal drives
* the assembled pipeline into a sink. It is the Reader idiom in djinterp's
* vocabulary: the DOptionSet is the environment, each stage a Reader action
* over it, and into() runs the Reader against the concrete options for a
* driver from producer to consumer.
*
*   The functor module stays untouched: optionator imposes no meaning on an
* option's args and knows no particular functor. A stage becomes
* configurable by options purely through a DConfigures<Tag> adapter
* (pattern C), which may live in an adapter header of its own, so the functor
* module a stage wraps never imports the option machinery and is never
* edited: binding options to parameters is the adapter's alone.
*
*   It keeps its dependencies few: option_set.hpp, for find and contains and,
* through option_compose.hpp, normalization; and the dataflow trio's
* detection surface (producer.hpp, transducer.hpp). It does not depend on
* any vocabulary of tags, nor on the extractors (option_set_compare.hpp):
* reading values out of the environment is the adapter's job, so the bridge
* holds no opinion of how an option carries its value.
*
* HOW TO USE
* ----------
*     DOptionator<opts...>{}            // unsourced: the environment
*         | source_stage(...)           // a DOptionChain, sourced
*         | DTransformStage(...)        // extended, composed
*         | into(sink);                 // driven; void
*
*   A pipeline may close instead with a configured terminal that reads the
* same environment, | terminal_stage(...), its sink built by DConfigures<>.
* The first stage must be a source, its DConfigures<>::apply returning a
* DProducer<>; every later stage a transform, a transducer; and a configured
* terminal's DConfigures<>::apply returns a consumer, void(const A&).
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. It compiles from C++17; below it, the
* header is empty.
*
*
* requires:  C++17 <--> C++26
* path:      /inc/djinterp/cpp/option/optionator.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.06.18
*                                                            revised: 2026.12.30
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  CONFIGURATION DETECTION
    -----------------------
    1.  Configuration detection
         1.  DConfigures
         2.  is_complete_helper
         3.  is_complete_helper<...>
         4.  always_false
         5.  is_configurable_stage
2.  STAGES
    ------
    1.  Stages
         1.  DPendingStage
         2.  stage
3.  TERMINALS
    ---------
    1.  Terminals
         1.  DIntoTerminal
         2.  collect_terminal
         3.  DPendingTerminal
         4.  into
         5.  collect
         6.  terminal
4.  PIPELINE INTERNALS
    ------------------
    1.  Pipeline internals
         1.  DIdentityXform
         2.  drive_into_consumer
         3.  normalize_options
         4.  normalize_options<...>
5.  THE OPTIONATOR
    --------------
    1.  The optionator
         1.  DOptionator
         2.  DOptionChain
6.  PIPING
    ------
    1.  Piping
         1.  operator|
         2.  operator|
7.  TRAITS AND CONCEPTS
    -------------------
    1.  Traits and concepts
         1.  is_optionator
         2.  is_optionator<...>
              1.  is_optionator_v
         3.  is_option_chain
         4.  is_option_chain<...>
              1.  is_option_chain_v
         5.  optionator_type
         6.  option_chain_type
         7.  configurable_stage_type
*/

#ifndef DJINTERP_OPTION_OPTIONATOR_HPP
#define DJINTERP_OPTION_OPTIONATOR_HPP 1

// djinterp
#include "../../env/env.h"  // D_ENV_LANG_IS_CPP17_OR_HIGHER, the floor

#if D_ENV_LANG_IS_CPP17_OR_HIGHER

// std
#include <cstddef>      // std::size_t
#include <tuple>        // std::tuple, std::get
#include <type_traits>  // std::is_same, std::decay, std::true_type
#include <utility>      // std::index_sequence_for, std::index_sequence,
                        // std::forward
#include <vector>       // std::vector
// djinterp
#include "../djinterp.hpp"               // framework root
#include "../meta/type_utility.hpp"      // clean_t
#include "./option_set.hpp"              // DOptionSet<> + queries
#include "./option_compose.hpp"          // compose_options_t
#include "../functional/producer.hpp"    // DProducer<>, is_producer
#include "../functional/transducer.hpp"  // DTransducerBase, is_transducer,
                                         // DReducingState, transducer operator|


//   optionator leans on the transducer layer (C++14+) and the DOption<>
// pack form (auto NTTP, C++17), so the bridge as a whole requires C++17.
// Below that it is suppressed; the options and functional subframeworks
// remain independently usable.
#if D_ENV_LANG_IS_CPP17_OR_HIGHER

NS_DJINTERP


//==============================================================================
// 1.  CONFIGURATION DETECTION
//==============================================================================

// 1.1    Configuration detection
//------------------------------------------------------------------------------
// 1.1.1
// DConfigures
//   trait: the option-configuration adapter for a stage tag.  Pattern-C
// opt-in - a stage becomes option-configurable by specializing this for
// its tag.  The primary is left UNDEFINED so an unconfigured tag is a
// hard, named error (see is_configurable_stage and the operator| asserts).
//
//   A specialization must provide a single member template:
//
//       template<typename Options, typename... Args>
//       static D_CONSTEXPR auto apply(Args&&... _args);
//
// reading whatever it needs from the carried DOptionSet Options at COMPILE
// TIME (e.g. via option_set_find_t + the extractors in
// option_set_compare.hpp) and returning either a DProducer<> (a SOURCE
// stage) or a transducer (a TRANSFORM stage).  _args are the runtime
// values captured at the pipe call site.
//
//   The specialization may live in a dedicated adapter header so the
// functor module the stage wraps is never touched.
template<typename Tag>
struct DConfigures;

NS_INTERNAL

    // 1.1.2
    // is_complete_helper
    //   trait: detects whether Type is a complete type.  Used only to
    // turn "no DConfigures<> adapter for this tag" into a friendly
    // diagnostic; not a load-bearing trait.
    template<typename Type,
             typename = void>
    struct is_complete_helper : std::false_type
    {};

    // 1.1.3
    // is_complete_helper<...>
    //   trait: a complete type: true.
    template<typename Type>
    struct is_complete_helper<Type, decltype(void(sizeof(Type)))> :
        std::true_type
    {};

    // 1.1.4
    // always_false
    //   trait: type-dependent false, so a static_assert inside a
    // discarded `if constexpr` branch fires only when that branch is
    // actually selected.
    template<typename...>
    struct always_false : std::false_type
    {};

NS_END  // internal

// 1.1.5
// is_configurable_stage
//   trait: true iff a DConfigures<Tag> adapter has been defined.
template<typename Tag>
struct is_configurable_stage : internal::is_complete_helper<DConfigures<Tag>>
{};


//==============================================================================
// 2.  STAGES
//==============================================================================

NS_INTERNAL

// 2.1    Stages
//------------------------------------------------------------------------------
    // 2.1.1
    // DPendingStage
    //   class: an UNCONFIGURED stage descriptor.  Carries the stage tag
    // and the call-site arguments by value; it acquires its configuration
    // only when piped into an optionator, at which point operator| reads
    // the optionator's DOptionSet and calls DConfigures<Tag>::apply.
    template<typename    Tag,
             typename... Args>
    class DPendingStage
    {
    public:
        using tag_type = Tag;

        /**
         * @brief Holds a stage's arguments until the DOptionSet it is
         *        configured against is known.
         *
         * @param[in] _args  the stage's arguments, moved in.
         */
        explicit D_CONSTEXPR
        DPendingStage(
            Args... _args
        )
            : m_args(std::move(_args)...)
        {}

        /**
         * @brief Configure this stage against the DOptionSet Options and
         *        materialize it (a DProducer<> or a transducer).
         *
         * @return the materialized stage: a DProducer<> or a transducer.
         */
        template<typename Options>
        D_CONSTEXPR
        auto build() const
        {
            return m_build_impl<Options>(std::index_sequence_for<Args...>{});
        }

    private:
        /**
         * @brief Configures the stage against Options from the held arguments,
         *        unpacked by I.
         *
         * @return the materialized stage: a DProducer<> or a transducer.
         */
        template<typename       Options,
                 std::size_t... I>
        D_CONSTEXPR
        auto m_build_impl(
            std::index_sequence<I...>
        ) const
        {
            return DConfigures<Tag>::template apply<Options>(
                std::get<I>(m_args)...);
        }

        std::tuple<Args...> m_args;
    };

NS_END  // internal

// 2.1.2
/**
 * @brief Build an unconfigured stage descriptor for Tag, capturing _args by
 *        value.  The generic, zero-boilerplate surface; a per-functor surface
 *        function (e.g. `render::source(...)`) is just a thin wrapper over this
 *        living in the adapter header.
 *
 * @param[in] _args  the arguments, captured by value.
 * @return the stage descriptor, unconfigured.
 */
template<typename    Tag,
         typename... Args>
D_NODISCARD D_CONSTEXPR
internal::DPendingStage<Tag, typename std::decay<Args>::type...>
stage(
    Args&&... _args
)
{
    return internal::DPendingStage<Tag, typename std::decay<Args>::type...>(
        std::forward<Args>(_args)...);
}


//==============================================================================
// 3.  TERMINALS
//==============================================================================

NS_INTERNAL

// 3.1    Terminals
//------------------------------------------------------------------------------
    // 3.1.1
    // DIntoTerminal
    //   class: terminal descriptor carrying a sink, produced by into().
    // Applied by operator|(DOptionChain, DIntoTerminal).
    template<typename Sink>
    class DIntoTerminal
    {
    public:
        /**
         * @brief Holds the sink a drain writes into.
         *
         * @param[in] _sink  the sink, moved in.
         */
        explicit
        DIntoTerminal(
            Sink _sink
        )
            : m_sink(std::move(_sink))
        {}

        /**
         * @brief The sink, read-only.
         *
         * @return the sink.
         */
        const Sink& sink() const D_NOEXCEPT
        {
            return m_sink;
        }

        /**
         * @brief The sink.
         *
         * @return the sink.
         */
        Sink& sink() D_NOEXCEPT
        {
            return m_sink;
        }

    private:
        Sink m_sink;
    };

    // 3.1.2
    // collect_terminal
    //   trait: terminal descriptor requesting a drain to
    // std::vector<Out>, produced by collect<Out>().
    template<typename Out>
    struct collect_terminal
    {
        using value_type = Out;
    };

    // 3.1.3
    // DPendingTerminal
    //   class: an UNCONFIGURED, OPTION-CONFIGURED terminal descriptor - the
    // sink counterpart of DPendingStage.  Carries a terminal tag and the
    // call-site arguments by value; it acquires its consumer only when piped
    // onto an DOptionChain, at which point operator| reads the carried
    // DOptionSet and calls DConfigures<Tag>::apply.  For a terminal that
    // adapter returns a CONSUMER (a callable of shape void(const A&)), not a
    // producer or a transducer, and the assembled pipeline is then driven into
    // it.  This is what lets a sink derive itself from the environment - the
    // report's destinations, document type, and per-node routing all read from
    // the same DOptionSet the rest of the pipeline draws on.
    template<typename    Tag,
             typename... Args>
    class DPendingTerminal
    {
    public:
        using tag_type = Tag;

        /**
         * @brief Holds a terminal's arguments until the DOptionSet it is
         *        configured against is known.
         *
         * @param[in] _args  the terminal's arguments, moved in.
         */
        explicit D_CONSTEXPR
        DPendingTerminal(
            Args... _args
        )
            : m_args(std::move(_args)...)
        {}

        /**
         * @brief Configure this terminal against the DOptionSet Options and
         *        materialize its consumer.
         *
         * @return the materialized stage: a DProducer<> or a transducer.
         */
        template<typename Options>
        D_CONSTEXPR
        auto build() const
        {
            return m_build_impl<Options>(std::index_sequence_for<Args...>{});
        }

    private:
        /**
         * @brief Configures the terminal against Options from the held
         *        arguments, unpacked by I.
         *
         * @return the materialized terminal's consumer.
         */
        template<typename       Options,
                 std::size_t... I>
        D_CONSTEXPR
        auto m_build_impl(
            std::index_sequence<I...>
        ) const
        {
            return DConfigures<Tag>::template apply<Options>(
                std::get<I>(m_args)...);
        }

        std::tuple<Args...> m_args;
    };

NS_END  // internal

// 3.1.4
/**
 * @brief Terminal that drives the configured pipeline into a consumer sink -
 *        any callable of shape void(const A&), including the factories in
 *        namespace consumers.
 *
 * @param[in] _sink  the sink, any callable of shape void(const A&), forwarded.
 * @return the terminal descriptor.
 */
template<typename Sink>
D_NODISCARD
internal::DIntoTerminal<typename std::decay<Sink>::type>
into(
    Sink&& _sink
)
{
    return internal::DIntoTerminal<typename std::decay<Sink>::type>(
        std::forward<Sink>(_sink));
}

// 3.1.5
/**
 * @brief Terminal that drains the configured pipeline into a std::vector<Out>,
 *        where Out is the element type the final stage emits.
 * @return the terminal descriptor.
 */
template<typename Out>
D_NODISCARD D_CONSTEXPR
internal::collect_terminal<Out>
collect()
{
    return internal::collect_terminal<Out>{};
}

// 3.1.6
/**
 * @brief Build an unconfigured, option-configured terminal descriptor for Tag,
 *        capturing _args by value.  The sink counterpart of stage(): where
 *        into()/collect() name a concrete sink, terminal() names a tag whose
 *        DConfigures<> adapter READS the optionator's DOptionSet to construct
 *        the consumer.  A per-functor surface (e.g. a report emitter) is a thin
 *        wrapper over this living in the adapter header, exactly as a source
 *        surface wraps stage().
 *
 * @param[in] _args  the arguments, captured by value.
 * @return the terminal descriptor, unconfigured.
 */
template<typename    Tag,
         typename... Args>
D_NODISCARD D_CONSTEXPR
internal::DPendingTerminal<Tag, typename std::decay<Args>::type...>
terminal(
    Args&&... _args
)
{
    return internal::DPendingTerminal<Tag, typename std::decay<Args>::type...>(
        std::forward<Args>(_args)...);
}


//==============================================================================
// 4.  PIPELINE INTERNALS
//==============================================================================

NS_INTERNAL

// 4.1    Pipeline internals
//------------------------------------------------------------------------------
    // 4.1.1
    // DIdentityXform
    //   trait: the seed transducer of an optionator chain - returns the
    // downstream reducer unchanged.  Lets the first transform stage be
    // handled uniformly; it is special-cased away in DOptionChain::through so
    // no trivial pass survives into the composed chain.
    struct DIdentityXform : DTransducerBase<DIdentityXform>
    {
        /**
         * @brief The identity transform: the downstream reducer, unchanged.
         *
         * @param[in] _downstream  the reducer.
         * @return _downstream.
         */
        template<typename Reducer>
        D_CONSTEXPR
        Reducer operator()(
            Reducer _downstream
        ) const
        {
            return _downstream;
        }
    };

    // 4.1.2
    /**
     * @brief Pull _producer to exhaustion through _xform, forwarding each
     *        survivor to _consumer.  Mirrors transduce_producer_to_consumer
     *        (transducer.hpp) but types the downstream reducer with a GENERIC
     *        value parameter, so a type-changing chain (e.g. a map stage)
     *        drives correctly into a sink typed to the FINAL element type
     *        rather than to the producer's value_type.  _producer is taken by
     *        value, so the chain's stored source is left intact (the pipeline
     *        is re-runnable).
     *
     * @param[in]     _producer  the producer, taken by value, so the chain's
     *                           stored source is left intact.
     * @param[in]     _xform     the chain's transducer.
     * @param[in,out] _consumer  the consumer each survivor is forwarded to.
     */
    template<typename Producer,
             typename Xform,
             typename Consumer>
    void
    drive_into_consumer(
        Producer     _producer,
        const Xform& _xform,
        Consumer&    _consumer
    )
    {
        auto downstream = [&_consumer](auto&       _state,
                                       const auto& _value)
        {
            _consumer(_value);
            (void)_state;

            return;
        };

        DReducingState<int> state(0);
        auto                wrapped = _xform(downstream);

        // pull the source until it signals exhaustion or a bounded stage
        // (take / take_while) marks the fold done
        while (true)
        {
            // a consumer that is done takes no more
            if (state.is_done())
            {
                break;
            }

            auto step = _producer();

            // a producer with nothing left ends the drive
            if (!step.has_value)
            {
                break;
            }

            wrapped(state,
                    step.value);
        }

        return;
    }

    // 4.1.3
    // normalize_options
    //   trait: canonicalize an optionator's option arguments.  A single
    // DOptionSet passes through unchanged; any other pack of surfaces
    // (DOption<>/DDefopt<>, sub-sets, or none) is folded into one set via
    // the compose layer, so DOptionator<my_set> and
    // DOptionator<DDefopt<...>, ...> share one canonical environment type.
    template<typename... Options>
    struct normalize_options
    {
        using type = compose_options_t<Options...>;
    };

    // 4.1.4
    // normalize_options<...>
    //   trait: a DOptionSet: as it is.
    template<typename... Os>
    struct normalize_options<DOptionSet<Os...>>
    {
        using type = DOptionSet<Os...>;
    };

NS_END  // internal


//==============================================================================
// 5.  THE OPTIONATOR
//==============================================================================

// 5.1    The optionator
//------------------------------------------------------------------------------
// 5.1.1
// DOptionator
//   class: the UNSOURCED head of an option-configured pipeline.  It is the
// compile-time environment a stage reads from and carries no runtime
// state.  Pipe a SOURCE stage into it (operator|) to obtain a sourced
// pipeline (DOptionChain); pipe further TRANSFORM stages to extend it; finish
// with into() / collect().
//
//   Options may be a single DOptionSet or a pack of surfaces (DOption<> /
// DDefopt<>); either way it is normalized to one canonical set, exposed as
// ::options_t.
//
// Usage:
//   DOptionator<my_options>{}
//       | render::source(text)
//       | render::clean()
//       | into(sink);
template<typename... Options>
struct DOptionator
{
    // options_t
    //   type: the canonical DOptionSet this optionator carries (its
    // compile-time environment).
    using options_t = typename internal::normalize_options<Options...>::type;
};

NS_INTERNAL

    // 5.1.2
    // DOptionChain
    //   class: a SOURCED option-configured pipeline.  Holds the source
    // producer and the accumulated transducer by value (fully inlinable);
    // Set is the carried DOptionSet, threaded unchanged across every
    // extension.  Built by operator|(optionator, source-stage), extended
    // by operator|(DOptionChain, transform-stage), run by into() / collect().
    template<typename Set,
             typename Producer,
             typename Xform>
    class DOptionChain
    {
    public:
        using options_t  = Set;
        using producer_t = Producer;
        using xform_t    = Xform;

        /**
         * @brief Constructs a chain from a producer and the transform composed
         *        so far.
         *
         * @param[in] _producer  the producer, moved in.
         * @param[in] _xform     the transform, moved in.
         */
        DOptionChain(
            Producer _producer,
            Xform    _xform
        )
            : m_producer(std::move(_producer)),
              m_xform(std::move(_xform))
        {}

        /**
         * @brief Extend the chain with an already-configured transducer _stage,
         *        returning the new DOptionChain type.  The DIdentityXform seed
         *        is special-cased away so the first real transform composes
         *        alone.
         *
         * @param[in] _stage  the configured transducer.
         * @return the extended chain, a new DOptionChain type.
         */
        template<typename Stage>
        D_NODISCARD D_CONSTEXPR
        auto through(
            Stage _stage
        ) const
        {
            // the identity seed is replaced, any other chain composed
            if constexpr (std::is_same<Xform,
                          DIdentityXform>::value)
            {
                // first transform: replace the identity seed outright
                return DOptionChain<Set, Producer, Stage>(
                    m_producer,
                    std::move(_stage));
            }
            else
            {
                // subsequent transform: compose after the existing chain
                // via the transducer pipeline operator (reading order:
                // existing stages see values first).  operator| is
                // SFINAE-locked to DTransducerBase operands, so it never
                // collides with compose() over plain callables, and
                // is_transducer decays cv-ref so the const member binds.
                auto composed = (m_xform | std::move(_stage));

                return DOptionChain<Set, Producer, decltype(composed)>(
                    m_producer,
                    std::move(composed));
            }
        }

        /**
         * @brief Drive the pipeline into a consumer sink (void(const A&)).
         *
         * @param[in] _sink  the sink, any callable of shape void(const A&),
         *                   forwarded.
         */
        template<typename Sink>
        void into(
            Sink _sink
        ) const
        {
            drive_into_consumer(m_producer,
                                m_xform,
                                _sink);

            return;
        }

        /**
         * @brief Drain the pipeline into a std::vector<Out>, where Out is the
         *        element type the final stage emits.
         *
         * @return the terminal descriptor.
         */
        template<typename Out>
        D_NODISCARD
        std::vector<Out> collect() const
        {
            std::vector<Out> result;

            auto sink = [&result](const Out& _value)
            {
                result.push_back(_value);

                return;
            };

            drive_into_consumer(m_producer,
                                m_xform,
                                sink);

            return result;
        }

        /**
         * @brief The chain's producer.
         *
         * @return the producer.
         */
        const Producer& source() const D_NOEXCEPT
        {
            return m_producer;
        }

        /**
         * @brief The chain's composed transform.
         *
         * @return the transform.
         */
        const Xform& transducer() const D_NOEXCEPT
        {
            return m_xform;
        }

    private:
        Producer m_producer;
        Xform    m_xform;
    };

NS_END  // internal


//==============================================================================
// 6.  PIPING
//==============================================================================
// operator| wiring.
//
//   Both overloads are tightly typed to optionator's own LHS and RHS
// templates, so they never collide with the operator| pipelines in
// view.hpp / monad.hpp / comparator.hpp / transducer.hpp.

// 6.1    Piping
//------------------------------------------------------------------------------
// 6.1.1
/**
 * @brief An optionator piped into a stage: configures the stage against the
 *        optionator's DOptionSet and requires it to be a source, a
 *        DProducer<>.
 *
 * @param[in] _stage  the stage, unconfigured.
 * @return a sourced DOptionChain whose transducer is the identity seed.
 */
template<typename    Tag,
         typename... Args,
         typename... Options>
D_NODISCARD
auto
operator|(
    const DOptionator<Options...>&,
    const internal::DPendingStage<Tag, Args...>& _stage
)
{
    using set_t = typename DOptionator<Options...>::options_t;

    D_STATIC_ASSERT(
        is_configurable_stage<Tag>::value,
        "optionator: no DConfigures<> adapter for this stage tag.  Define "
        "a DConfigures<> specialization (typically in an adapter header) "
        "describing how the stage reads its option_set.");

    auto first = _stage.template build<set_t>();

    D_STATIC_ASSERT(
        is_producer<decltype(first)>::value,
        "optionator: the FIRST stage piped into an optionator must be a "
        "SOURCE - its DConfigures<>::apply must return a DProducer<>.  "
        "Transform stages may only follow a seeded source.");

    return internal::DOptionChain<set_t,
                               decltype(first),
                               internal::DIdentityXform>(
        std::move(first),
        internal::DIdentityXform{});
}

// 6.1.2
/**
 * @brief A chain piped into a stage: configures the stage against the
 *        carried DOptionSet and composes it. It must be a transform, a
 *        transducer; a second source, or anything else, is a named hard
 *        error.
 *
 * @param[in] _chain  the chain.
 * @param[in] _stage  the stage, unconfigured.
 * @return the extended chain.
 */
template<typename    Tag,
         typename... Args,
         typename    Set,
         typename    Producer,
         typename    Xform>
D_NODISCARD
auto
operator|(
    const internal::DOptionChain<Set, Producer, Xform>& _chain,
    const internal::DPendingStage<Tag, Args...>&        _stage
)
{
    D_STATIC_ASSERT(is_configurable_stage<Tag>::value,
                    "optionator: no DConfigures<> adapter for this stage tag.");

    auto produced = _stage.template build<Set>();

    // a transducer extends the chain
    if constexpr (is_transducer<decltype(produced)>::value)
    {
        return _chain.through(std::move(produced));
    }
    else if constexpr (is_producer<decltype(produced)>::value)
    {
        D_STATIC_ASSERT(
            internal::always_false<Tag>::value,
            "optionator: a source has already been seeded; only transform "
            "stages (transducers) may follow it.");
    }
    else
    {
        D_STATIC_ASSERT(
            internal::always_false<Tag>::value,
            "optionator: a DConfigures<>::apply must return either a "
            "DProducer<> (a source) or a transducer (a transform).");
    }
}

/**
 * @brief A chain piped into an into() terminal: runs the assembled pipeline,
 *        forwarding every survivor to the sink.
 *
 * @param[in] _chain     the chain.
 * @param[in] _terminal  the terminal, its sink given.
 */
template<typename Set,
         typename Producer,
         typename Xform,
         typename Sink>
void
operator|(
    const internal::DOptionChain<Set, Producer, Xform>& _chain,
    const internal::DIntoTerminal<Sink>&                _terminal
)
{
    _chain.into(_terminal.sink());

    return;
}

/**
 * @brief A chain piped into a configured terminal: configures the terminal
 *        against the carried DOptionSet to obtain a consumer,
 *        void(const A&), then drives the assembled pipeline into it. Where
 *        the into() form is given its sink, this one builds it from the
 *        environment, so the whole pipeline - source, transforms and sink -
 *        is driven by the one DOptionSet the optionator carries.
 *
 * @param[in] _chain     the chain.
 * @param[in] _terminal  the terminal, unconfigured.
 */
template<typename    Tag,
         typename... Args,
         typename    Set,
         typename    Producer,
         typename    Xform>
void
operator|(
    const internal::DOptionChain<Set, Producer, Xform>& _chain,
    const internal::DPendingTerminal<Tag, Args...>&     _terminal
)
{
    D_STATIC_ASSERT(
        is_configurable_stage<Tag>::value,
        "optionator: no DConfigures<> adapter for this terminal tag.  Define a "
        "DConfigures<> specialization whose apply() returns a consumer "
        "(void(const A&)) built from the option_set.");

    auto sink = _terminal.template build<Set>();

    _chain.into(sink);

    return;
}

/**
 * @brief Run the assembled pipeline, draining survivors into a std::vector.
 *
 * @param[in] _chain  the chain.
 * @return the survivors, in order.
 */
template<typename Set,
         typename Producer,
         typename Xform,
         typename Out>
D_NODISCARD
std::vector<Out>
operator|(
    const internal::DOptionChain<Set, Producer, Xform>& _chain,
    const internal::collect_terminal<Out>&
)
{
    return _chain.template collect<Out>();
}


//==============================================================================
// 7.  TRAITS AND CONCEPTS
//==============================================================================

// 7.1    Traits and concepts
//------------------------------------------------------------------------------
// 7.1.1
// is_optionator
//   trait: true iff Type is an (unsourced) DOptionator<...> head.
template<typename Type>
struct is_optionator : std::false_type
{};

// 7.1.2
// is_optionator<...>
//   trait: a DOptionator: true.
template<typename... Options>
struct is_optionator<DOptionator<Options...>> : std::true_type
{};

// 7.1.2.1
// is_optionator_v
//   constant: is_optionator's value.
template<typename Type>
D_CONSTEXPR bool is_optionator_v =
    is_optionator<clean_t<Type>>::value;

// 7.1.3
// is_option_chain
//   trait: true iff Type is a sourced DOptionChain pipeline.
template<typename Type>
struct is_option_chain : std::false_type
{};

// 7.1.4
// is_option_chain<...>
//   trait: a DOptionChain: true.
template<typename Set,
         typename Producer,
         typename Xform>
struct is_option_chain<internal::DOptionChain<Set, Producer, Xform>> :
    std::true_type
{};

// 7.1.4.1
// is_option_chain_v
//   constant: is_option_chain's value.
template<typename Type>
D_CONSTEXPR bool is_option_chain_v = is_option_chain<clean_t<Type>>::value;

#if D_ENV_LANG_IS_CPP20_OR_HIGHER && D_ENV_CPP_FEATURE_LANG_CONCEPTS
    // 7.1.5
    // optionator_type
    //   concept: satisfied by an unsourced DOptionator<...> head.
    template<typename Type>
    concept optionator_type = is_optionator_v<Type>;

    // 7.1.6
    // option_chain_type
    //   concept: satisfied by a sourced DOptionChain pipeline.
    template<typename Type>
    concept option_chain_type = is_option_chain_v<Type>;

    // 7.1.7
    // configurable_stage_type
    //   concept: satisfied iff a DConfigures<Tag> adapter exists for Tag.
    template<typename Tag>
    concept configurable_stage_type = is_configurable_stage<Tag>::value;

#endif  // C++20 concepts available

NS_END  // djinterp

#endif  // D_ENV_LANG_IS_CPP17_OR_HIGHER

#endif  // D_ENV_LANG_IS_CPP17_OR_HIGHER


#endif  // DJINTERP_OPTION_OPTIONATOR_HPP
