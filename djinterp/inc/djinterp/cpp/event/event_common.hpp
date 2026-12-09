/*******************************************************************************
* djinterp [cpp][event]                                         event_common.hpp
*
*   The event system's foundations, its alphabet, formalized after the
* companion note "Definition of an Event": event-type introspection
* (event_traits), the verdict set P = {pass, consume} that every handler
* returns, the macros that declare an event, and the C++20 concepts that
* classify event tags. Every other event header builds on it. It absorbs the
* former event_traits.hpp and event_concepts.hpp; the concepts compile only
* where C++20's do, and the traits serve every level from C++11.
*
*   In the note's terms: an event type e with payload A_e is a tag with a
* nested payload_type, a std::tuple of its value domains (args_type, the
* legacy spelling, is still read); the alphabet Sigma is the open set of
* declared tags; the verdict set P is enum class verdict, consume the left
* zero of handler sequencing (event_handler.hpp); and D_EVENT and
* D_EVENT_EMPTY each declare one summand of the alphabet.
*
*   Internally it gives a C++11 index_sequence where the standard's is
* C++14, the detection of a tag's payload and name, and a tuple's
* application to a callable. It needs variadic templates and alias
* templates, and C++20 concepts for its last section.
*
* HOW TO USE
* ----------
*   D_EVENT(DOnResize, "ui.resize", int, int) declares an event and its
* payload; event_traits<DOnResize> gives its payload_type, arity and name;
* a handler returns verdict::pass to let dispatch go on, or
* verdict::consume to stop it.
*
* OPTIONS
* -------
*   None: nothing here is chosen at run time.
*
* CONFIGURATION
* -------------
*   D_CFG_EVENT_NAME_FROM_TYPE adds D_EVENT_BY_TYPE and
* D_EVENT_EMPTY_BY_TYPE; D_EVENT_NAMESPACE prefixes every event's name
* (cfg_event_common.h). From C++11; below it, the header is empty.
*
*
* path:      /inc/djinterp/cpp/event/event_common.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.03.11
*                                                            revised: 2026.12.07
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  INDEX SEQUENCE POLYFILL
    -----------------------
    1.  Built here, below C++14
         1.  index_sequence
         2.  make_index_sequence_helper
         3.  make_index_sequence_helper<0, ...>
         4.  make_index_sequence
    2.  re_std's, from C++14
         1.  index_sequence
         2.  make_index_sequence
2.  VERDICT
    -------
    1.  The verdict set
         1.  verdict
         2.  consumed
3.  EVENT TAG DETECTION
    -------------------
    1.  The payload
         1.  has_payload_type
         2.  has_payload_type<Event, ...>
         3.  has_args_type
         4.  has_args_type<Event, ...>
         5.  has_event_payload
         6.  event_payload
         7.  event_payload<Event, false>
    2.  The name and the tuple
         1.  has_event_name
         2.  has_event_name<Event, ...>
         3.  is_tuple
         4.  is_tuple<std::tuple<Types...>>
    3.  Applying a tuple
         1.  apply_impl
         2.  apply_tuple
4.  EVENT TRAITS
    ------------
    1.  Introspection
         1.  event_traits
5.  MACROS FOR DECLARING EVENTS
    ---------------------------
    1.  Named events
         1.  D_EVENT
         2.  D_EVENT_EMPTY
    2.  Events named by their types
         1.  D_EVENT_BY_TYPE
         2.  D_EVENT_EMPTY_BY_TYPE
6.  CONCEPT CONSTRAINTS
    -------------------
    1.  Event identity
         1.  is_event
         2.  event_type
         3.  non_event_type
         4.  empty_event_type
         5.  argument_event_type
    2.  The name
         1.  named_event_type
         2.  unnamed_event_type
    3.  Arity
         1.  event_of_arity
         2.  nullary_event_type
         3.  unary_event_type
         4.  binary_event_type
         5.  ternary_event_type
         6.  variadic_event_type
*/

#ifndef DJINTERP_EVENT_COMMON_HPP
#define DJINTERP_EVENT_COMMON_HPP 1

// FLOOR, FOR NOW: below C++11 this file is empty, rather than an error (README
// rule 5). The owner's ruling: compile at every level first; port to C++98
// only where something needs it.
#include "../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// std
#include <cstddef>      // std::size_t
#include <tuple>        // std::tuple, std::tuple_size, std::get
#include <type_traits>  // std::enable_if, std::is_same
#include <utility>      // std::declval, std::forward
// djinterp
#include "../djinterp.hpp"                          // framework root
#include "../../config/c/event/cfg_event_common.h"  // the names' knobs
#include "../meta/type_utility.hpp"                 // clean_t
// re_std
#include "../../../re_std/cpp/utility/make_integer_sequence.hpp"  // sequences


NS_DJINTERP


//==============================================================================
// 1.  INDEX SEQUENCE POLYFILL
//==============================================================================
// re_std::index_sequence and re_std::make_index_sequence are C++14's; below
// it, the event system builds its own.


NS_INTERNAL

#if ( !D_ENV_LANG_IS_CPP14_OR_HIGHER )

// 1.1    Built here, below C++14
//------------------------------------------------------------------------------
    // 1.1.1
    // index_sequence
    //   type: compile-time integer sequence (C++11 polyfill).
    template<std::size_t... I>
    struct index_sequence
    {};

    // 1.1.2
    // make_index_sequence_helper
    //   trait: recursive builder for index_sequence.
    template<std::size_t    N,
             std::size_t... I>
    struct make_index_sequence_helper :
        make_index_sequence_helper<N - 1, N - 1, I...>
    {};

    // 1.1.3
    // make_index_sequence_helper<0, ...>
    //   trait: base case; produces the final index_sequence.
    template<std::size_t... I>
    struct make_index_sequence_helper<0, I...>
    {
        using type = index_sequence<I...>;
    };

    // 1.1.4
    // make_index_sequence
    //   type: alias for the constructed index_sequence.
    template<std::size_t N>
    using make_index_sequence =
        typename make_index_sequence_helper<N>::type;

#else

// 1.2    re_std's, from C++14
//------------------------------------------------------------------------------
    // 1.2.1
    // index_sequence
    //   type: alias for the standard library sequence (C++14+).
    template<std::size_t... I>
    using index_sequence = re_std::index_sequence<I...>;

    // 1.2.2
    // make_index_sequence
    //   type: alias for the standard library builder (C++14+).
    template<std::size_t N>
    using make_index_sequence = re_std::make_index_sequence<N>;

#endif  // !D_ENV_LANG_IS_CPP14_OR_HIGHER

NS_END  // internal


//==============================================================================
// 2.  VERDICT
//==============================================================================
// The set P that every handler returns.


// 2.1    The verdict set
//------------------------------------------------------------------------------
// 2.1.1
// verdict
//   enum: the two-point verdict set P = {pass, consume} returned by every
// handler step. `pass` lets dispatch continue to the next handler in the
// effective word; `consume` cuts off the remainder for the current
// occurrence. In the handler monoid (handler.hpp) `consume` is the left
// zero and the unit `skip` always yields `pass`.
enum class verdict
{
    pass,
    consume
};

// 2.1.2
/**
 * @brief Whether a verdict halts propagation: whether it is
 *        verdict::consume. For readable dispatch loops.
 *
 * @param[in] _v  the verdict.
 * @return true for verdict::consume, false for verdict::pass.
 */
inline
bool
consumed(
    verdict _v
)
{
    return (_v == verdict::consume);
}


//==============================================================================
// 3.  EVENT TAG DETECTION
//==============================================================================


NS_INTERNAL

// 3.1    The payload
//------------------------------------------------------------------------------
    // 3.1.1
    // has_payload_type
    //   trait: detects if Event has a nested `payload_type` typedef
    // (the canonical spelling of the event payload A_e).
    template<typename Event,
             typename = void>
    struct has_payload_type
    {
        static constexpr bool value = false;
    };

    // 3.1.2
    // has_payload_type<Event, ...>
    //   trait: the case where Event has a nested `payload_type`.
    template<typename Event>
    struct has_payload_type<Event,
        decltype(static_cast<void>(
            std::declval<typename clean_t<Event>::payload_type>()
        ))>
    {
        static constexpr bool value = true;
    };

    // 3.1.3
    // has_args_type
    //   trait: detects if Event has a nested `args_type` typedef (the
    // legacy spelling of the payload, retained for backward compatibility).
    template<typename Event,
             typename = void>
    struct has_args_type
    {
        static constexpr bool value = false;
    };

    // 3.1.4
    // has_args_type<Event, ...>
    //   trait: the case where Event has a nested `args_type`.
    template<typename Event>
    struct has_args_type<Event,
        decltype(static_cast<void>(
            std::declval<typename clean_t<Event>::args_type>()
        ))>
    {
        static constexpr bool value = true;
    };

    // 3.1.5
    // has_event_payload
    //   trait: true if Event declares a payload under either the canonical
    // `payload_type` spelling or the legacy `args_type` spelling.
    template<typename Event>
    struct has_event_payload
    {
        static constexpr bool value =
            ( (has_payload_type<Event>::value) ||
              (has_args_type<Event>::value) );
    };

    // 3.1.6
    // event_payload
    //   trait: selects the event's payload tuple, preferring the canonical
    // `payload_type` and falling back to the legacy `args_type`; the primary
    // template is the canonical spelling's.
    template<typename Event,
             bool     HasPayload = has_payload_type<Event>::value>
    struct event_payload
    {
        using type = typename clean_t<Event>::payload_type;
    };

    // 3.1.7
    // event_payload<Event, false>
    //   trait: used when only the legacy `args_type` spelling is present.
    template<typename Event>
    struct event_payload<Event, false>
    {
        using type = typename clean_t<Event>::args_type;
    };


// 3.2    The name and the tuple
//------------------------------------------------------------------------------
    // 3.2.1
    // has_event_name
    //   trait: detects if Event has a static `name()` member returning
    // const char*.
    template<typename Event,
             typename = void>
    struct has_event_name
    {
        static constexpr bool value = false;
    };

    // 3.2.2
    // has_event_name<Event, ...>
    //   trait: the case where Event's static name() returns const char*.
    template<typename Event>
    struct has_event_name<Event,
        typename std::enable_if<
            std::is_same<
                decltype(clean_t<Event>::name()),
                const char*
            >::value
        >::type>
    {
        static constexpr bool value = true;
    };

    // 3.2.3
    // is_tuple
    //   trait: detects if T is a std::tuple specialization.
    template<typename T>
    struct is_tuple
    {
        static constexpr bool value = false;
    };

    // 3.2.4
    // is_tuple<std::tuple<Types...>>
    //   trait: the case of a std::tuple.
    template<typename... Types>
    struct is_tuple<std::tuple<Types...>>
    {
        static constexpr bool value = true;
    };


// 3.3    Applying a tuple
//------------------------------------------------------------------------------
    // 3.3.1
    /**
     * @brief Applies a callable to a tuple's elements, as std::apply does
     *        from C++17: the fallback below it. The third argument, an
     *        index_sequence, gives the indices.
     *
     * @param[in]     _f  the callable.
     * @param[in,out] _t  the tuple, its elements passed as lvalues.
     * @return what the callable returns.
     */
    template<typename       F,
             typename       Tuple,
             std::size_t... I>
    auto
    apply_impl(
        F&&    _f,
        Tuple& _t,
        index_sequence<I...>
    ) -> decltype(_f(std::get<I>(_t)...))
    {
        return _f(std::get<I>(_t)...);
    }

    // 3.3.2
    /**
     * @brief Applies a callable to a tuple's elements, the indices deduced
     *        from the tuple's size.
     *
     * @param[in]     _f  the callable, forwarded.
     * @param[in,out] _t  the tuple.
     * @return what the callable returns.
     */
    template<typename F,
             typename Tuple>
    auto
    apply_tuple(
        F&&    _f,
        Tuple& _t
    )
        -> decltype(apply_impl(
                        std::forward<F>(_f),
                        _t,
                        make_index_sequence<
                            std::tuple_size<
                                typename std::remove_reference<Tuple>::type
                            >::value>{}))
    {
        return apply_impl(
                   std::forward<F>(_f),
                   _t,
                   make_index_sequence<
                       std::tuple_size<
                           typename std::remove_reference<Tuple>::type
                       >::value>{});
    }

NS_END  // internal


//==============================================================================
// 4.  EVENT TRAITS
//==============================================================================


// 4.1    Introspection
//------------------------------------------------------------------------------
// 4.1.1
// event_traits
//   trait: compile-time introspection for event tag types: the event's
// payload tuple A_e, its arity, and its name. Event must define a nested
// `payload_type` (or legacy `args_type`) that is a std::tuple
// specialization.
template<typename Event>
struct event_traits
{
    D_STATIC_ASSERT(internal::has_event_payload<Event>::value,
                    "Event type must define a nested `payload_type` (a "
                    "std::tuple of its payload value types). The legacy "
                    "spelling `args_type` is also accepted.");

    // payload_type
    //   type: the tuple of payload value domains for this event (A_e).
    using payload_type =
        typename internal::event_payload<Event>::type;

    D_STATIC_ASSERT(internal::is_tuple<payload_type>::value,
                    "Event `payload_type` must be a std::tuple "
                    "specialization.");

    // args_type
    //   type: legacy alias for payload_type, retained for backward
    // compatibility with code written against the pre-refactor vocabulary.
    using args_type = payload_type;

    // arity
    //   constant: number of value domains the payload carries.
    static constexpr std::size_t arity =
        std::tuple_size<payload_type>::value;

    // has_name
    //   constant: true if the event provides a static name() member.
    static constexpr bool has_name =
        internal::has_event_name<Event>::value;

    // has_args
    //   constant: true if the event carries a non-empty payload.
    static constexpr bool has_args = (arity > 0);
};


//==============================================================================
// 5.  MACROS FOR DECLARING EVENTS
//==============================================================================


// 5.1    Named events
//------------------------------------------------------------------------------
// 5.1.1
// D_EVENT
//   macro: declares an event tag type, its name and its payload's value
// domains. The name is the event's identity (the event core's decision 15):
// a string literal, the same one the C declaration gives, hashed into the
// event's key by d_event_key_of_name, so C and C++ agree. The tag's spelling
// plays no part, so a renamed type keeps its event. Names are dotted
// lower-case words by convention ("ui.resize"), one key space with message
// codes (log.h). A name that is not a string literal fails to compile.
// Usage:
//   D_EVENT(DOnResize, "ui.resize", int, int)
// expands to:
//   struct DOnResize {
//       using payload_type = std::tuple<int, int>;
//       static const char* name() { return "ui.resize"; }
//   };
D_ENV_PP_VARIADIC_QUIET_BEGIN
#define D_EVENT(_type, _name, ...)                                             \
    struct _type                                                               \
    {                                                                          \
        using payload_type = std::tuple<__VA_ARGS__>;                          \
                                                                               \
        static                                                                 \
        const char* name()                                                     \
        {                                                                      \
            return "" D_EVENT_NAMESPACE _name "";                              \
        }                                                                      \
    }
D_ENV_PP_VARIADIC_QUIET_END

// 5.1.2
// D_EVENT_EMPTY
//   macro: declares an event tag type carrying an empty payload, and its
// name, as D_EVENT. Usage:
//   D_EVENT_EMPTY(DOnClose, "ui.close")
#define D_EVENT_EMPTY(_type, _name)                                            \
    struct _type                                                               \
    {                                                                          \
        using payload_type = std::tuple<>;                                     \
                                                                               \
        static                                                                 \
        const char* name()                                                     \
        {                                                                      \
            return "" D_EVENT_NAMESPACE _name "";                              \
        }                                                                      \
    }


// 5.2    Events named by their types
//------------------------------------------------------------------------------
//   With D_CFG_EVENT_NAME_FROM_TYPE 1 only, under D_EVENT_NAMESPACE. The forms
// that take a name stay in every build, so a header written with them
// compiles whatever the knob says. A renamed type renames its event.

#if D_CFG_EVENT_NAME_FROM_TYPE
    // 5.2.1
    // D_EVENT_BY_TYPE
    //   macro: D_EVENT, the event named by its type's spelling:
    //   D_EVENT_BY_TYPE(DOnResize, int, int)  names it "DOnResize".
    D_ENV_PP_VARIADIC_QUIET_BEGIN
    #define D_EVENT_BY_TYPE(_type, ...)                                        \
        D_EVENT(_type,                                                         \
                #_type,                                                        \
                __VA_ARGS__)
    D_ENV_PP_VARIADIC_QUIET_END

    // 5.2.2
    // D_EVENT_EMPTY_BY_TYPE
    //   macro: D_EVENT_EMPTY, the event named by its type's spelling:
    //   D_EVENT_EMPTY_BY_TYPE(DOnClose)  names it "DOnClose".
    #define D_EVENT_EMPTY_BY_TYPE(_type)                                       \
        D_EVENT_EMPTY(_type,                                                   \
                      #_type)
#endif  // D_CFG_EVENT_NAME_FROM_TYPE


//==============================================================================
// 6.  CONCEPT CONSTRAINTS
//==============================================================================
// The concept layer, formerly event_concepts.hpp, compiles only where C++20's
// concepts do; below it the traits above are the portable interface.


#if D_ENV_CPP_FEATURE_LANG_CONCEPTS

// 6.1    Event identity
//------------------------------------------------------------------------------
// 6.1.1
// is_event
//   concept: constrains types that satisfy the event tag requirements:
// a nested payload (payload_type or legacy args_type) that is a std::tuple
// specialization.
template<typename Event>
concept is_event =
    ( (internal::has_event_payload<Event>::value) &&
      (internal::is_tuple<
           typename internal::event_payload<Event>::type>::value) );

// 6.1.2
// event_type
//   concept: constrains types satisfying the event tag protocol.
template<typename Type>
concept event_type =
    is_event<clean_t<Type>>;

// 6.1.3
// non_event_type
//   concept: constrains types that do not satisfy the event tag protocol.
template<typename Type>
concept non_event_type =
    !event_type<Type>;

// 6.1.4
// empty_event_type
//   concept: constrains event types carrying no payload arguments.
template<typename Type>
concept empty_event_type =
    ( (event_type<Type>) &&
      (!event_traits<clean_t<Type>>::has_args) );

// 6.1.5
// argument_event_type
//   concept: constrains event types carrying one or more payload arguments.
template<typename Type>
concept argument_event_type =
    ( (event_type<Type>) &&
      (event_traits<clean_t<Type>>::has_args) );

// 6.2    The name
//------------------------------------------------------------------------------
// 6.2.1
// named_event_type
//   concept: constrains event types exposing a static name() member.
template<typename Type>
concept named_event_type =
    ( (event_type<Type>) &&
      (event_traits<clean_t<Type>>::has_name) );

// 6.2.2
// unnamed_event_type
//   concept: constrains event types without a static name() member.
template<typename Type>
concept unnamed_event_type =
    ( (event_type<Type>) &&
      (!event_traits<clean_t<Type>>::has_name) );

// 6.3    Arity
//------------------------------------------------------------------------------
// 6.3.1
// event_of_arity
//   concept: constrains event types with exactly Arity payload arguments.
template<typename    Type,
         std::size_t Arity>
concept event_of_arity =
    ( (event_type<Type>) &&
      (event_traits<clean_t<Type>>::arity == Arity) );

// 6.3.2
// nullary_event_type
//   concept: constrains event types with zero payload arguments.
template<typename Type>
concept nullary_event_type =
    event_of_arity<Type, 0>;

// 6.3.3
// unary_event_type
//   concept: constrains event types with one payload argument.
template<typename Type>
concept unary_event_type =
    event_of_arity<Type, 1>;

// 6.3.4
// binary_event_type
//   concept: constrains event types with two payload arguments.
template<typename Type>
concept binary_event_type =
    event_of_arity<Type, 2>;

// 6.3.5
// ternary_event_type
//   concept: constrains event types with three payload arguments.
template<typename Type>
concept ternary_event_type =
    event_of_arity<Type, 3>;

// 6.3.6
// variadic_event_type
//   concept: constrains event types with four or more payload arguments.
template<typename Type>
concept variadic_event_type =
    ( (event_type<Type>) &&
      (event_traits<clean_t<Type>>::arity > 3) );

#endif  // D_ENV_CPP_FEATURE_LANG_CONCEPTS


NS_END  // djinterp

#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER


#endif  // DJINTERP_EVENT_COMMON_HPP
