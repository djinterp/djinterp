/*******************************************************************************
* djinterp [event]                                             event_handler.hpp
*
*   The handler, a step with a verdict, the event layer's one primitive:
* given the ambient state and an occurrence's payload, it yields a verdict
* in P = {pass, consume}. This header gives the opaque DHandlerId handle,
* the compile-time test of a callable's fitness as a handler
* (handler_traits), the sequencing monoid - seq, its unit skip, consume its
* left zero - and the helpers that normalize an invocation's result, which
* the registry uses to drive its type-erased handlers. It absorbs the former
* event_listener_traits.hpp and event_listener_concepts.hpp.
*
*   A handler returns its verdict rather than writing it into a context: its
* signature is verdict(payload...). A callable returning void is a handler
* that always passes, since the monoid's unit, skip, yields pass. In the
* companion note's terms, a handler h : S x A_e -> S x P keeps its state S
* ambient, captured, and returns its verdict; h1 ; h2 is seq(h1, h2); the
* unit skip(s, a) = (s, pass) is skip(); and a handler returning
* DVerdict::consume cuts the remainder off.
*
*   Internally, invoke_normalized calls a handler, a void result read as
* pass; apply_handler unpacks a payload tuple into it; handler_invoke_result
* and handler_nothrow_helper detect what the traits report; and DSeqHandler
* is the sequenced pair. It needs variadic templates and alias templates,
* and C++20 concepts for its last section.
*
* HOW TO USE
* ----------
*   A handler is any callable taking an event's payload and returning void
* or a verdict; handler_traits<Callable, Event>::is_compatible says whether
* one fits. seq(h1, h2) runs h1 and, unless it consumes, h2.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   D_CFG_EVENT_HANDLER_GUARD_EXCEPTIONS, through
* D_INTERNAL_EVENT_HANDLER_GUARD, turns an exception escaping a handler
* into a verdict (cfg_event_handler.h). From C++11; below it, the header is
* empty.
*
*
* requires:  C++11 <--> C++26
* path:      /inc/djinterp/cpp/event/event_handler.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.03.11
*                                                            revised: 2027.01.01
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  HANDLER IDENTIFICATION
    ----------------------
    1.  The handle
         1.  DHandlerId
2.  HANDLER INVOCATION
    ------------------
    1.  Invocation
         1.  invoke_normalized
         2.  invoke_normalized
    2.  Application
         1.  apply_handler
3.  HANDLER COMPATIBILITY DETECTION
    -------------------------------
    1.  Invocability
         1.  handler_invoke_result
         2.  handler_invoke_result<..., Callable, std::tuple<Args...>>
    2.  Exceptions
         1.  handler_nothrow_helper
         2.  handler_nothrow_helper<..., Callable, std::tuple<Args...>>
4.  HANDLER TRAITS
    --------------
    1.  Compatibility
         1.  handler_traits
5.  THE HANDLER MONOID
    ------------------
    1.  The unit
         1.  DSkip
         2.  skip
    2.  Sequencing
         1.  DSeqHandler
         2.  seq
6.  CONCEPT CONSTRAINTS
    -------------------
    1.  Handlers
         1.  is_handler
         2.  is_nothrow_handler
         3.  handler_for
         4.  nothrow_handler_for
         5.  throwing_handler_for
    2.  Return types
         1.  void_handler_for
         2.  verdict_handler_for
    3.  Arity
         1.  handler_for_event_of_arity
         2.  nullary_handler_for
         3.  unary_handler_for
         4.  binary_handler_for
         5.  ternary_handler_for
         6.  variadic_handler_for
*/

#ifndef DJINTERP_EVENT_HANDLER_HPP
#define DJINTERP_EVENT_HANDLER_HPP 1

// FLOOR, FOR NOW: below C++11 this file is empty, rather than an error (README
// rule 5). The owner's ruling: compile at every level first; port to C++98
// only where something needs it.
#include "../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// std
#include <cstddef>      // std::size_t
#include <tuple>        // std::tuple, std::get
#include <type_traits>  // std::enable_if, std::is_void, std::is_same
#include <utility>      // std::declval, std::forward
// djinterp
#include "../djinterp.hpp"                           // framework root
#include "../meta/type_utility.hpp"                  // clean_t
#include "./event_common.hpp"                        // verdict, traits
#include "../../config/c/event/cfg_event_handler.h"  // the guard's knobs
// re_std
#include "../../../re_std/cpp/cstdint/cstdint.hpp"  // re_std::uint64_t


NS_DJINTERP


//==============================================================================
// 1.  HANDLER IDENTIFICATION
//==============================================================================

// 1.1    The handle
//------------------------------------------------------------------------------
// 1.1.1
// DHandlerId
//   struct: opaque handle returned from registry bind(), used for unbind(),
// enable(), and disable() operations (the named letter ell of the registry
// word). The value 0 is reserved as an invalid/null sentinel.
struct DHandlerId
{
    re_std::uint64_t m_value;

    /**
     * @brief Whether two ids are equal: their values are.
     *
     * @param[in] _other  the id to compare with.
     * @return true when the values are equal.
     */
    bool operator==(
        const DHandlerId& _other
    ) const
    {
        return (m_value == _other.m_value);
    }

    /**
     * @brief Whether two ids differ.
     *
     * @param[in] _other  the id to compare with.
     * @return true when the values differ.
     */
    bool operator!=(
        const DHandlerId& _other
    ) const
    {
        return (m_value != _other.m_value);
    }

    /**
     * @brief Whether this id refers to a real handler: its value is non-zero.
     *
     * @return true when the value is non-zero.
     */
    bool is_valid() const
    {
        return (m_value != 0);
    }

    /**
     * @brief The invalid id, the sentinel: its value is 0.
     *
     * @return the null id.
     */
    static
    DHandlerId null()
    {
        DHandlerId id = {};

        id.m_value = 0;

        return id;
    }
};


//==============================================================================
// 2.  HANDLER INVOCATION
//==============================================================================
// A handler's result normalized to a verdict.

NS_INTERNAL

// 2.1    Invocation
//------------------------------------------------------------------------------
    // 2.1.1
    /**
     * @brief Invokes a void-returning handler and reports the unit verdict,
     *        pass: the adapter that lets a plain void(payload...) callable
     *        serve as an always-pass handler. With
     *        D_CFG_EVENT_HANDLER_ALLOW_VOID 0 it does not compile.
     *
     * @param[in,out] _h  the handler.
     * @param[in]     _a  the payload's values, forwarded.
     * @return DVerdict::pass, always.
     */
    template<typename    H,
             typename... A>
    typename std::enable_if<
        std::is_void<decltype(std::declval<H&>()(std::declval<A>()...))>::value,
        DVerdict>::type
    invoke_normalized(
        H&     _h,
        A&&... _a
    )
    {
        // H is named so that only a use of this with a handler is judged
        D_STATIC_ASSERT(( (D_INTERNAL_EVENT_HANDLER_ALLOW_VOID == 1) ||
                          (!std::is_same<H, H>::value) ),
                        "D_CFG_EVENT_HANDLER_ALLOW_VOID is 0: a handler "
                        "states its verdict, and this one returns void.");

        _h(std::forward<A>(_a)...);

        return DVerdict::pass;
    }

    // 2.1.2
    /**
     * @brief Invokes a verdict-returning handler and forwards its verdict
     *        unchanged.
     *
     * @param[in,out] _h  the handler.
     * @param[in]     _a  the payload's values, forwarded.
     * @return the handler's verdict.
     */
    template<typename    H,
             typename... A>
    typename std::enable_if<
        !std::is_void<
            decltype(std::declval<H&>()(std::declval<A>()...))
        >::value,
        DVerdict>::type
    invoke_normalized(
        H&     _h,
        A&&... _a
    )
    {
        return _h(std::forward<A>(_a)...);
    }

// 2.2    Application
//------------------------------------------------------------------------------
    // 2.2.1
    /**
     * @brief Unpacks a payload tuple and invokes the handler with its
     *        elements, the result normalized to a verdict: the registry's
     *        type-erased dispatch closure's call. The third argument, an
     *        index_sequence, gives the indices. Where
     *        D_CFG_EVENT_HANDLER_GUARD_EXCEPTIONS guards, an exception
     *        escaping the handler becomes the pinned verdict.
     *
     * @param[in,out] _h        the handler.
     * @param[in,out] _payload  the payload, its elements passed as lvalues.
     * @return the handler's verdict, pass for a void handler.
     */
    template<typename       H,
             typename       Tuple,
             std::size_t... I>
    DVerdict
    apply_handler(
        H&     _h,
        Tuple& _payload,
        index_sequence<I...>
    )
    {
#if (D_INTERNAL_EVENT_HANDLER_GUARD == 1)
        // D_CFG_EVENT_HANDLER_GUARD_EXCEPTIONS: an exception escaping the
        // handler becomes the pinned verdict instead of unwinding through the
        // C fold that called this closure
        try
        {
            return invoke_normalized(_h,
                                     std::get<I>(_payload)...);
        }
        catch (...)
        {
            return (D_INTERNAL_EVENT_HANDLER_GUARD_CODE == 1)
                       ? DVerdict::consume
                       : DVerdict::pass;
        }
#else
        return invoke_normalized(_h,
                                 std::get<I>(_payload)...);
#endif  // D_INTERNAL_EVENT_HANDLER_GUARD == 1
    }

NS_END  // internal


//==============================================================================
// 3.  HANDLER COMPATIBILITY DETECTION
//==============================================================================

NS_INTERNAL

// 3.1    Invocability
//------------------------------------------------------------------------------
    // 3.1.1
    // handler_invoke_result
    //   trait: detects whether Callable is invocable with the payload's
    // elements as dispatch passes them, lvalues, and, if so, extracts the
    // result type; the primary template is the case where it is not.
    template<typename Void,
             typename Callable,
             typename Payload>
    struct handler_invoke_result
    {
        using type = void;

        static constexpr bool value = false;
    };

    // 3.1.2
    // handler_invoke_result<..., Callable, std::tuple<Args...>>
    //   trait: the case where the callable accepts the payload's elements.
    template<typename    Callable,
             typename... Args>
    struct handler_invoke_result<
        decltype(static_cast<void>(
            std::declval<Callable&>()(std::declval<Args&>()...)
        )),
        Callable,
        std::tuple<Args...>>
    {
        using type =
            decltype(std::declval<Callable&>()(std::declval<Args&>()...));

        static constexpr bool value = true;
    };

// 3.2    Exceptions
//------------------------------------------------------------------------------
    // 3.2.1
    // handler_nothrow_helper
    //   trait: detects whether invoking Callable with the payload's
    // elements, lvalues, is noexcept; the primary template is the case where
    // it is not, or cannot be invoked.
    template<typename Void,
             typename Callable,
             typename Payload>
    struct handler_nothrow_helper
    {
        static constexpr bool value = false;
    };

    // 3.2.2
    // handler_nothrow_helper<..., Callable, std::tuple<Args...>>
    //   trait: the case where the payload's invocation is noexcept.
    template<typename    Callable,
             typename... Args>
    struct handler_nothrow_helper<
        typename std::enable_if<
            noexcept(std::declval<Callable&>()(std::declval<Args&>()...))
        >::type,
        Callable,
        std::tuple<Args...>>
    {
        static constexpr bool value = true;
    };

NS_END  // internal


//==============================================================================
// 4.  HANDLER TRAITS
//==============================================================================

// 4.1    Compatibility
//------------------------------------------------------------------------------
// 4.1.1
// handler_traits
//   trait: compile-time introspection for a callable's suitability as a
// handler of a given event type, which must meet event_traits'
// requirements. A compatible handler is invocable with the elements of the
// event's payload and returns either void (always-pass), where
// D_CFG_EVENT_HANDLER_ALLOW_VOID lets it, or a verdict. The elements are
// passed as lvalues: a handler may take one by value, by reference to const,
// or by reference, whose change the handlers after it see; not by rvalue
// reference, nor by value where the type cannot be copied.
template<typename Callable,
         typename Event>
struct handler_traits
{
private:
    using event_t    = event_traits<clean_t<Event>>;
    using payload_t  = typename event_t::payload_type;
    using callable_t = clean_t<Callable>;
    using invoke_t   =
        internal::handler_invoke_result<void, callable_t, payload_t>;

public:
    // expected_arity
    //   constant: number of payload value domains the handler must accept.
    static constexpr std::size_t expected_arity = event_t::arity;

    // is_invocable
    //   constant: true if Callable can be invoked with the payload's
    // elements, as lvalues.
    static constexpr bool is_invocable = invoke_t::value;

    // return_type
    //   type: the return type of the payload invocation (void if the
    // callable is not invocable with the payload).
    using return_type = typename invoke_t::type;

    // returns_void
    //   constant: true if the callable returns void. Only meaningful when
    // is_compatible is true; a void return denotes an always-pass handler.
    static constexpr bool returns_void =
        std::is_void<return_type>::value;

    // returns_verdict
    //   constant: true if the callable returns a verdict.
    static constexpr bool returns_verdict =
        std::is_same<return_type, DVerdict>::value;

    // is_compatible
    //   constant: true if Callable is invocable with the payload and its
    // result is interpretable as a verdict: a verdict, or void with
    // D_CFG_EVENT_HANDLER_ALLOW_VOID 1.
    static constexpr bool is_compatible =
        ( (is_invocable) &&
          ( ( (D_INTERNAL_EVENT_HANDLER_ALLOW_VOID == 1) &&
              (returns_void) ) ||
            (returns_verdict) ) );

    // is_nothrow
    //   constant: true if the handler invocation is noexcept. Only
    // meaningful when is_compatible is true.
    static constexpr bool is_nothrow =
        internal::handler_nothrow_helper<void, callable_t, payload_t>::value;
};


//==============================================================================
// 5.  THE HANDLER MONOID
//==============================================================================
// (H_e, seq, skip) is a monoid: seq is associative, skip is a two-sided
// unit, and any unconditionally consuming handler is a left zero. The
// registry's dispatch (event_registry.hpp) is the fold of seq over the
// effective word; these combinators make the monoid first-class for
// composition and for testing its laws.

// 5.1    The unit
//------------------------------------------------------------------------------
// 5.1.1
// DSkip
//   struct: the unit handler. Ignores the payload and always yields
// DVerdict::pass. Folding a handler word is invariant under inserting or
// removing skip - the algebraic reason masking a handler is well-defined.
struct DSkip
{
    /**
     * @brief The call: passes, whatever the payload.
     *
     * @return DVerdict::pass.
     */
    template<typename... Args>
    DVerdict operator()(
        Args&&...
    ) const
    {
        return DVerdict::pass;
    }
};

// 5.1.2
/**
 * @brief The monoid's unit.
 *
 * @return a DSkip.
 */
inline
DSkip
skip()
{
    return DSkip{};
}

NS_INTERNAL

// 5.2    Sequencing
//------------------------------------------------------------------------------
    // 5.2.1
    // DSeqHandler
    //   struct: the sequenced composition of two handlers. Runs the first;
    // if it consumes, the second is skipped and consume is returned;
    // otherwise the second runs and its verdict is returned. Arguments are
    // passed as lvalues to both stages (never moved) so the shared payload
    // survives the first invocation.
    template<typename H1,
             typename H2>
    struct DSeqHandler
    {
        H1 m_first;
        H2 m_second;

        /**
         * @brief The call: runs first, then second unless first consumed.
         *
         * @param[in] _args  the payload's values, passed as lvalues to both
         *                   stages.
         * @return consume where first consumed; otherwise second's verdict.
         */
        template<typename... Args>
        DVerdict operator()(
            Args&&... _args
        )
        {
            DVerdict v = invoke_normalized(m_first,
                                           _args...);

            // left zero: consume cuts off the remainder of the word
            if (consumed(v))
            {
                return v;
            }

            return invoke_normalized(m_second,
                                     _args...);
        }
    };

NS_END  // internal

// 5.2.2
/**
 * @brief Sequences two handlers into one, h1 ; h2: the monoid's operation.
 *        With skip as unit and consume as left zero, repeated seq folds a
 *        whole handler word into one handler.
 *
 * @param[in] _h1  the first handler, forwarded into the pair.
 * @param[in] _h2  the second handler, forwarded into the pair.
 * @return the pair, a handler that runs _h1 and, unless it consumes, _h2.
 */
template<typename H1,
         typename H2>
internal::DSeqHandler<clean_t<H1>, clean_t<H2>>
seq(
    H1&& _h1,
    H2&& _h2
)
{
    return internal::DSeqHandler<clean_t<H1>, clean_t<H2>>{
        clean_t<H1>(std::forward<H1>(_h1)),
        clean_t<H2>(std::forward<H2>(_h2))};
}


//==============================================================================
// 6.  CONCEPT CONSTRAINTS
//==============================================================================
// From C++20, where concepts compile.

#if (D_INTERNAL_EVENT_USE_CONCEPTS == 1)

// 6.1    Handlers
//------------------------------------------------------------------------------
// 6.1.1
// is_handler
//   concept: constrains callables that can serve as a handler for a given
// event type (invocable with the payload, returning void or verdict).
template<typename Callable,
         typename Event>
concept is_handler =
    ( (is_event<clean_t<Event>>) &&
      (handler_traits<clean_t<Callable>, clean_t<Event>>::is_compatible) );

// 6.1.2
// is_nothrow_handler
//   concept: constrains noexcept-compatible handlers for an event type.
template<typename Callable,
         typename Event>
concept is_nothrow_handler =
    ( (is_handler<Callable, Event>) &&
      (handler_traits<clean_t<Callable>, clean_t<Event>>::is_nothrow) );

// 6.1.3
// handler_for
//   concept: readable spelling of is_handler.
template<typename Callable,
         typename Event>
concept handler_for =
    is_handler<Callable, Event>;

// 6.1.4
// nothrow_handler_for
//   concept: readable spelling of is_nothrow_handler.
template<typename Callable,
         typename Event>
concept nothrow_handler_for =
    is_nothrow_handler<Callable, Event>;

// 6.1.5
// throwing_handler_for
//   concept: constrains compatible handlers whose invocation is not
// statically known to be noexcept.
template<typename Callable,
         typename Event>
concept throwing_handler_for =
    ( (handler_for<Callable, Event>) &&
      (!handler_traits<clean_t<Callable>, clean_t<Event>>::is_nothrow) );

// 6.2    Return types
//------------------------------------------------------------------------------
// 6.2.1
// void_handler_for
//   concept: constrains handlers returning void (always-pass handlers).
template<typename Callable,
         typename Event>
concept void_handler_for =
    ( (handler_for<Callable, Event>) &&
      (handler_traits<clean_t<Callable>, clean_t<Event>>::returns_void) );

// 6.2.2
// verdict_handler_for
//   concept: constrains handlers returning an explicit verdict.
template<typename Callable,
         typename Event>
concept verdict_handler_for =
    ( (handler_for<Callable, Event>) &&
      (handler_traits<clean_t<Callable>, clean_t<Event>>::returns_verdict) );

// 6.3    Arity
//------------------------------------------------------------------------------
// 6.3.1
// handler_for_event_of_arity
//   concept: constrains handlers for an event carrying exactly Arity
// payload value domains.
template<typename    Callable,
         typename    Event,
         std::size_t Arity>
concept handler_for_event_of_arity =
    ( (handler_for<Callable, Event>) &&
      (handler_traits<clean_t<Callable>, clean_t<Event>>::expected_arity ==
           Arity) );

// 6.3.2
// nullary_handler_for
//   concept: constrains handlers for empty events.
template<typename Callable,
         typename Event>
concept nullary_handler_for =
    handler_for_event_of_arity<Callable, Event, 0>;

// 6.3.3
// unary_handler_for
//   concept: constrains handlers for unary events.
template<typename Callable,
         typename Event>
concept unary_handler_for =
    handler_for_event_of_arity<Callable, Event, 1>;

// 6.3.4
// binary_handler_for
//   concept: constrains handlers for binary events.
template<typename Callable,
         typename Event>
concept binary_handler_for =
    handler_for_event_of_arity<Callable, Event, 2>;

// 6.3.5
// ternary_handler_for
//   concept: constrains handlers for ternary events.
template<typename Callable,
         typename Event>
concept ternary_handler_for =
    handler_for_event_of_arity<Callable, Event, 3>;

// 6.3.6
// variadic_handler_for
//   concept: constrains handlers for events carrying four or more payload
// value domains.
template<typename Callable,
         typename Event>
concept variadic_handler_for =
    ( (handler_for<Callable, Event>) &&
      (handler_traits<clean_t<Callable>,
                      clean_t<Event>>::expected_arity > 3) );

#endif  // D_INTERNAL_EVENT_USE_CONCEPTS == 1

NS_END  // djinterp

#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER


#endif  // DJINTERP_EVENT_HANDLER_HPP
