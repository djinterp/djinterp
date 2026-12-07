/*******************************************************************************
* djinterp [cpp][paradigm]                                          mediator.hpp
*
* The mediator pattern: colleagues that talk through one coordinator.
*   A comprehensive, abstract, version-portable foundation for the mediator
* pattern. It centralises colleague-to-colleague communication so that
* participants interact through a single coordinating object rather than
* holding direct references to one another.
*   Design. The module is organised in five layers:
*     1. traits - SFINAE-based detection of mediator protocol conformance
*        (notify, subscribe, set_mediator) on arbitrary types.
*     2. classic - abstract virtual mediator/colleague base classes for
*        runtime polymorphic dispatch.
*     3. event - type-indexed event bus where handlers register for
*        specific event types; dispatch uses re_std::any for type erasure,
*        making it available from C++11 without RTTI.
*     4. signal - lightweight signal/slot callback registry providing
*        named channels with multi-cast notification.
*     5. static - CRTP-based compile-time mediator with zero virtual
*        overhead; the colleague set is fixed at compile time.
*   Portability:
*   - C++11  : classic mediator/colleague, event_bus (via re_std::any),
*              signal_hub, colleague_base, SFINAE traits
*   - C++14  : generic lambda handlers, make_* factories
*   - C++17  : if constexpr dispatch, std::string_view channel names,
*              variant_event_bus for closed event sets
*   - C++20  : concept-constrained mediator_for, colleague_of,
*              mediator_handler_for
*
* HOW TO USE
* ----------
*   Include it and pick the layer that fits: derive from the classic mediator
* and colleague bases for virtual dispatch; register handlers on an event_bus
* by event type, or on a signal_hub by channel name; or fix the colleague set
* at compile time with the static mediator.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   None: no D_CFG_ knob changes it; below C++11 it is empty.
*
*
* path:      /inc/djinterp/cpp/paradigm/mediator/mediator.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.04.12
*                                                            revised: 2026.12.06
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  CONFIGURATION & FEATURE GATES
    -----------------------------
    1.  D_MEDIATOR_HAS_IF_CONSTEXPR
    2.  D_MEDIATOR_HAS_CONCEPTS
    3.  D_MEDIATOR_HAS_STRING_VIEW
    4.  D_MEDIATOR_HAS_VARIANT
    5.  D_MEDIATOR_DEFAULT_MAX_COLLEAGUES

2.  MEDIATOR TRAITS
    ---------------
    1.  has_notify_method
    2.  has_subscribe_method
    3.  has_set_mediator_method
    4.  has_on_event_method
    5.  is_mediator_like
    6.  is_colleague_like
    7.  mediator_capability (aggregate)

3.  CLASSIC MEDIATOR (C++11+)
    -------------------------
    1.  colleague_id
    2.  mediator_base
    3.  colleague_base
    4.  concrete_mediator

4.  EVENT BUS (C++11+, via re_std::any)
    -----------------------------------
    1.  event_handler_base (internal)
    2.  typed_event_handler (internal)
    3.  event_bus

5.  VARIANT EVENT BUS (C++17+)
    --------------------------
    1.  variant_event_bus

6.  SIGNAL HUB (C++11+)
    -------------------
    1.  signal_id
    2.  connection (internal)
    3.  signal_hub

7.  STATIC MEDIATOR - CRTP (C++11+)
    -------------------------------
    1.  static_colleague
    2.  static_mediator

8.  DISPATCH POLICIES
    -----------------
    1.  broadcast_policy
    2.  targeted_policy
    3.  filtered_policy

9.  CONVENIENCE FACTORIES (C++14+)
    ------------------------------
    1.  make_event_bus
    2.  make_signal_hub

10. CONCEPT-CONSTRAINED INTERFACES (C++20+)
    ---------------------------------------
    1.  mediator_for (concept)
    2.  colleague_of (concept)
    3.  mediator_handler_for (concept)
*/

#ifndef DJINTERP_PARADIGM_MEDIATOR_HPP
#define DJINTERP_PARADIGM_MEDIATOR_HPP 1

// FLOOR, FOR NOW: below C++11 this file is empty, rather than an error (README
// rule 5). The owner's ruling: compile at every level first; port to C++98
// only where something needs it.
#include "../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// std
#include <cstddef>      // std::size_t, std::nullptr_t
#include <functional>   // std::function
#include <type_traits>  // std::enable_if, std::true_type
#include <vector>       // std::vector
// djinterp
#include "../../djinterp.hpp"          // framework root
#include "../../meta/type_traits.hpp"  // D_VOID_T, through trait_detect.hpp
// re_std
#include "../../../../re_std/cpp/any/any.hpp"  // re_std::any, the event bus
                                               // payload

#if D_ENV_LANG_IS_CPP11_OR_HIGHER
    // std
    #include <algorithm>  // std::remove_if
    #include <memory>     // std::unique_ptr
    #include <string>     // std::string
    #include <utility>    // std::move, std::forward
#endif

#if D_ENV_LANG_IS_CPP17_OR_HIGHER
    // std
    #include <string_view>  // std::string_view
    #include <variant>      // std::variant, std::visit, std::get_if
#endif


//==============================================================================
// 1.  CONFIGURATION & FEATURE GATES
//==============================================================================

// D_MEDIATOR_HAS_IF_CONSTEXPR
//   macro: 1 if if-constexpr is available (C++17+).
#if D_ENV_LANG_IS_CPP17_OR_HIGHER
    #define D_MEDIATOR_HAS_IF_CONSTEXPR 1
#else
    #define D_MEDIATOR_HAS_IF_CONSTEXPR 0
#endif

// D_MEDIATOR_HAS_CONCEPTS
//   macro: 1 if concepts are available (C++20+).
#if D_ENV_LANG_IS_CPP20_OR_HIGHER
    #define D_MEDIATOR_HAS_CONCEPTS 1
#else
    #define D_MEDIATOR_HAS_CONCEPTS 0
#endif

// D_MEDIATOR_HAS_STRING_VIEW
//   macro: 1 if std::string_view is available (C++17+).
#if D_ENV_LANG_IS_CPP17_OR_HIGHER
    #define D_MEDIATOR_HAS_STRING_VIEW 1
#else
    #define D_MEDIATOR_HAS_STRING_VIEW 0
#endif

// D_MEDIATOR_HAS_VARIANT
//   macro: 1 if std::variant is available (C++17+).
#if D_ENV_LANG_IS_CPP17_OR_HIGHER
    #define D_MEDIATOR_HAS_VARIANT 1
#else
    #define D_MEDIATOR_HAS_VARIANT 0
#endif

// D_MEDIATOR_DEFAULT_MAX_COLLEAGUES
//   macro: default maximum colleague count for fixed-size arrays.
// Users may define this before including mediator.hpp.
#ifndef D_MEDIATOR_DEFAULT_MAX_COLLEAGUES
    #define D_MEDIATOR_DEFAULT_MAX_COLLEAGUES 64
#endif


NS_DJINTERP

#if D_ENV_LANG_IS_CPP11_OR_HIGHER


//==============================================================================
// 2.  MEDIATOR TRAITS
//==============================================================================

NS_INTERNAL

    // has_notify_method
    //   trait: detects T::notify(args...) accepting a type-erased event.
    template<typename T,
             typename = void>
    struct has_notify_method : std::false_type
    {};

    template<typename T>
    struct has_notify_method<T, D_VOID_T<decltype(
        std::declval<T>().notify(
            std::declval<const re_std::any&>()))
    >> : std::true_type
    {};

    // has_subscribe_method
    //   trait: detects T::subscribe(...) accepting a callback or handler.
    template<typename T,
             typename = void>
    struct has_subscribe_method : std::false_type
    {};

    template<typename T>
    struct has_subscribe_method<T, D_VOID_T<decltype(
        std::declval<T>().subscribe(
            std::declval<std::function<void(const re_std::any&)>>()))
    >> : std::true_type
    {};

    // has_set_mediator_method
    //   trait: detects T::set_mediator(mediator*).
    template<typename T,
             typename = void>
    struct has_set_mediator_method : std::false_type
    {};

    template<typename T>
    struct has_set_mediator_method<T, D_VOID_T<decltype(
        std::declval<T>().set_mediator(
            std::declval<std::nullptr_t>()))
    >> : std::true_type
    {};

    // has_on_event_method
    //   trait: detects T::on_event(any) handler.
    template<typename T,
             typename = void>
    struct has_on_event_method : std::false_type
    {};

    template<typename T>
    struct has_on_event_method<T, D_VOID_T<decltype(
        std::declval<T>().on_event(
            std::declval<const re_std::any&>()))
    >> : std::true_type
    {};

NS_END  // internal

// is_mediator_like
//   trait: true if T exposes a notify-capable interface.
template<typename T>
struct is_mediator_like
{
    static constexpr bool value =
        internal::has_notify_method<T>::value;
};

// is_colleague_like
//   trait: true if T can participate in mediation (has set_mediator
// or on_event).
template<typename T>
struct is_colleague_like
{
    static constexpr bool value =
        ( internal::has_set_mediator_method<T>::value ||
          internal::has_on_event_method<T>::value );
};

#if D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES

    template<typename T>
    constexpr bool is_mediator_like_v =
        is_mediator_like<T>::value;

    template<typename T>
    constexpr bool is_colleague_like_v =
        is_colleague_like<T>::value;

#endif

// mediator_capability
//   struct: aggregate classification of a type's mediator conformance.
template<typename T>
struct mediator_capability
{
    static constexpr bool has_notify =
        internal::has_notify_method<T>::value;

    static constexpr bool has_subscribe =
        internal::has_subscribe_method<T>::value;

    static constexpr bool has_set_mediator =
        internal::has_set_mediator_method<T>::value;

    static constexpr bool has_on_event =
        internal::has_on_event_method<T>::value;

    static constexpr bool is_mediator =
        is_mediator_like<T>::value;

    static constexpr bool is_colleague =
        is_colleague_like<T>::value;
};


//==============================================================================
// 3.  CLASSIC MEDIATOR (C++11+)
//==============================================================================

// The classic mediator uses virtual dispatch. Colleagues hold a pointer
// to mediator_base and call send(); the mediator's receive() routes
// events to the appropriate colleagues.

// DColleagueId
//   type: opaque identifier for a registered colleague.
using DColleagueId = std::size_t;

// old name, until 0.9.0-rc.1
using colleague_id = DColleagueId;

// mediator_base
//   class: abstract base for classic mediators. Concrete mediators
// override receive() to implement routing logic.
class mediator_base
{
public:
    virtual ~mediator_base()
    {}

    // receive
    //   function: called by a colleague to route an event through
    // the mediator. _sender identifies the originator; _event is
    // the type-erased payload.
    virtual
    void receive(
        DColleagueId       _sender,
        const re_std::any& _event
    ) = 0;
};

// DColleagueBase
//   class: abstract base for participants in classic mediation.
// Each colleague holds a mediator pointer and a unique id.
class DColleagueBase
{
public:
    DColleagueBase()
        : m_mediator(nullptr),
          m_id(0)
    {}

    virtual ~DColleagueBase()
    {}

    // set_mediator
    //   function: binds this colleague to a mediator.
    void set_mediator(
        mediator_base* _mediator,
        DColleagueId   _id
    ) noexcept
    {
        m_mediator = _mediator;
        m_id       = _id;

        return;
    }

    // id
    //   function: returns this colleague's identifier.
    DColleagueId id() const noexcept
    {
        return m_id;
    }

    // on_event
    //   function: called by the mediator to deliver an event.
    // Override in concrete colleagues.
    virtual
    void on_event(
        DColleagueId       _sender,
        const re_std::any& _event
    ) = 0;

protected:
    // send
    //   function: sends an event through the mediator. Only
    // callable by derived colleagues.
    void send(
        const re_std::any& _event
    )
    {
        if (m_mediator)
        {
            m_mediator->receive(m_id, _event);
        }

        return;
    }

    mediator_base* mediator() const noexcept
    {
        return m_mediator;
    }

private:
    mediator_base* m_mediator;
    DColleagueId   m_id;
};

// old name, until 0.9.0-rc.1
using colleague_base = DColleagueBase;

// DConcreteMediator
//   class: a generic concrete mediator that manages a dynamic set
// of colleagues. receive() broadcasts the event to all registered
// colleagues except the sender.
class DConcreteMediator : public mediator_base
{
public:
    // add_colleague
    //   function: registers a colleague, assigns it an id, and
    // binds it to this mediator.
    DColleagueId add_colleague(
        DColleagueBase* _colleague
    )
    {
        DColleagueId cid = m_next_id++;
        _colleague->set_mediator(this, cid);
        m_colleagues.push_back(_colleague);

        return cid;
    }

    // remove_colleague
    //   function: unregisters a colleague by id.
    void remove_colleague(
        DColleagueId _id
    )
    {
        m_colleagues.erase(
            std::remove_if(m_colleagues.begin(),
                           m_colleagues.end(),
                           [_id](DColleagueBase* c)
                           {
                               return (c->id() == _id);
                           }),
            m_colleagues.end());

        return;
    }

    // receive
    //   function: broadcasts an event to all colleagues except the
    // sender.
    void receive(
        DColleagueId       _sender,
        const re_std::any& _event
    ) override
    {
        for (auto* colleague : m_colleagues)
        {
            if (colleague->id() != _sender)
            {
                colleague->on_event(_sender, _event);
            }
        }

        return;
    }

    // colleague_count
    //   function: returns the number of registered colleagues.
    std::size_t colleague_count() const noexcept
    {
        return m_colleagues.size();
    }

private:
    std::vector<DColleagueBase*> m_colleagues;
    DColleagueId                 m_next_id = 0;
};

// old name, until 0.9.0-rc.1
using concrete_mediator = DConcreteMediator;


//==============================================================================
// 4.  EVENT BUS (C++11+, via re_std::any)
//==============================================================================

// The event bus is a type-indexed publish/subscribe mediator. Handlers
// register for a specific event type Event; when publish<Event>(e)
// is called, all handlers for that type are invoked. Uses re_std::any
// for type erasure and re_std::any_type_id for the type index —
// available from C++11 with no RTTI.

NS_INTERNAL

    // event_handler_base
    //   class: type-erased handler interface.
    struct event_handler_base
    {
        virtual ~event_handler_base()
        {}

        virtual
        void invoke(
            const re_std::any& _event
        ) = 0;
        virtual
        re_std::any_type_id event_type() const noexcept = 0;
    };

    // typed_event_handler
    //   class: concrete handler wrapping a callable for event type Event.
    template<typename Event,
             typename Fn>
    class typed_event_handler : public event_handler_base
    {
    public:
        explicit typed_event_handler(
                Fn _fn
            )
                : m_fn(std::move(_fn))
            {}

        void invoke(
            const re_std::any& _event
        ) override
        {
            // safe to cast: dispatch is gated on type id
            m_fn(_event.template get<Event>());

            return;
        }

        re_std::any_type_id event_type() const noexcept override
        {
            return re_std::any_type_id_of<Event>::value;
        }

    private:
        Fn m_fn;
    };

NS_END  // internal

// DSubscriptionId
//   type: opaque handle returned by event_bus::subscribe, used
// to unsubscribe a specific handler.
using DSubscriptionId = std::size_t;

// old name, until 0.9.0-rc.1
using subscription_id = DSubscriptionId;

// DEventBus
//   class: type-indexed publish/subscribe mediator. Handlers
// subscribe to specific event types and are invoked when an event
// of that type is published.
//
// Usage:
//   event_bus bus;
//   auto tok = bus.subscribe<mouse_click>(
//       [](const mouse_click& e) { handle(e); });
//   bus.publish(mouse_click{42, 100});
//   bus.unsubscribe(tok);
class DEventBus
{
public:
    // subscribe
    //   function: registers a handler for events of type Event.
    // Returns a token that can be used to unsubscribe.
    template<typename Event,
             typename Fn>
    DSubscriptionId subscribe(
        Fn _fn
    )
    {
        DSubscriptionId tok = m_next_token++;

        m_handlers.push_back(
            { tok,
              std::unique_ptr<internal::event_handler_base>(
                  new internal::typed_event_handler<Event, Fn>(
                      std::move(_fn))) });

        return tok;
    }

    // unsubscribe
    //   function: removes a handler by its token.
    void unsubscribe(
        DSubscriptionId _token
    )
    {
        m_handlers.erase(
            std::remove_if(m_handlers.begin(),
                           m_handlers.end(),
                           [_token](const DHandlerEntry& e)
                           {
                               return (e.token == _token);
                           }),
            m_handlers.end());

        return;
    }

    // publish
    //   function: dispatches an event to all handlers registered
    // for type Event.
    template<typename Event>
    void publish(
        const Event& _event
    )
    {
        re_std::any wrapped(_event);
        re_std::any_type_id target_id =
            re_std::any_type_id_of<Event>::value;

        for (auto& entry : m_handlers)
        {
            if (entry.handler->event_type() == target_id)
            {
                entry.handler->invoke(wrapped);
            }
        }

        return;
    }

    // publish (move)
    //   function: dispatches a moved event.
    template<typename Event>
    void publish(
        Event&& _event
    )
    {
        re_std::any wrapped(std::forward<Event>(_event));
        re_std::any_type_id target_id =
            re_std::any_type_id_of<
                typename std::remove_reference<Event>::type>::value;

        for (auto& entry : m_handlers)
        {
            if (entry.handler->event_type() == target_id)
            {
                entry.handler->invoke(wrapped);
            }
        }

        return;
    }

    // notify
    //   function: type-erased publish accepting a pre-wrapped
    // re_std::any. Dispatches to all handlers whose event_type()
    // matches the any's stored type id.
    void notify(
        const re_std::any& _event
    )
    {
        re_std::any_type_id source_id = _event.type();

        for (auto& entry : m_handlers)
        {
            if (entry.handler->event_type() == source_id)
            {
                entry.handler->invoke(_event);
            }
        }

        return;
    }

    // handler_count
    //   function: total number of active subscriptions.
    std::size_t handler_count() const noexcept
    {
        return m_handlers.size();
    }

    // handler_count_for
    //   function: number of handlers registered for event type Event.
    template<typename Event>
    std::size_t handler_count_for() const noexcept
    {
        re_std::any_type_id target_id =
            re_std::any_type_id_of<Event>::value;
        std::size_t count = 0;

        for (const auto& entry : m_handlers)
        {
            if (entry.handler->event_type() == target_id)
            {
                ++count;
            }
        }

        return count;
    }

    // clear
    //   function: removes all handlers.
    void clear()
    {
        m_handlers.clear();

        return;
    }

private:
    struct DHandlerEntry
    {
        DSubscriptionId                               token;
        std::unique_ptr<internal::event_handler_base> handler;
    };

    std::vector<DHandlerEntry> m_handlers;
    DSubscriptionId            m_next_token = 0;
};

// old name, until 0.9.0-rc.1
using event_bus = DEventBus;


//==============================================================================
// 5.  VARIANT EVENT BUS (C++17+)
//==============================================================================

#if D_MEDIATOR_HAS_VARIANT

// DVariantEventBus
//   class: closed-set event bus parameterised on a fixed list of event
// types. Uses std::variant internally, enabling exhaustive handling and
// compile-time verification that all events are covered.
//
// Usage:
//   using bus = variant_event_bus<click, keypress, resize>;
//   bus b;
//   b.subscribe([](const click& c) { ... });
//   b.subscribe([](const keypress& k) { ... });
//   b.subscribe([](const resize& r) { ... });
//   b.publish(click{10, 20});
template<typename... Events>
class DVariantEventBus
{
public:
    using event_variant = std::variant<Events...>;

    // subscribe
    //   function: registers a handler for a single event type Event.
    template<typename Event,
             typename Fn>
    DSubscriptionId subscribe(
        Fn _fn
    )
    {
        static_assert(
            (std::is_same<Event, Events>::value || ...),
            "Event type is not in this variant_event_bus's type list.");

        DSubscriptionId tok = m_next_token++;

        m_handlers.push_back(
            { tok,
              [fn = std::move(_fn)](const event_variant& _v)
              {
                  if (auto* p = std::get_if<Event>(&_v))
                  {
                      fn(*p);
                  }
              } });

        return tok;
    }

    // subscribe_all
    //   function: registers a visitor-style handler that is invoked
    // for every event type. Fn must be callable with each Events&.
    template<typename Fn>
    DSubscriptionId subscribe_all(
        Fn _fn
    )
    {
        DSubscriptionId tok = m_next_token++;

        m_handlers.push_back(
            { tok,
              [fn = std::move(_fn)](const event_variant& _v)
              {
                  std::visit(fn, _v);
              } });

        return tok;
    }

    // unsubscribe
    //   function: removes a handler by its token.
    void unsubscribe(
        DSubscriptionId _token
    )
    {
        m_handlers.erase(
            std::remove_if(m_handlers.begin(),
                           m_handlers.end(),
                           [_token](const DHandlerEntry& e)
                           {
                               return (e.token == _token);
                           }),
            m_handlers.end());

        return;
    }

    // publish
    //   function: wraps the event in a variant and dispatches to all
    // handlers.
    template<typename Event>
    void publish(
        const Event& _event
    )
    {
        static_assert(
            (std::is_same<Event, Events>::value || ...),
            "Event type is not in this variant_event_bus's type list.");

        event_variant v(_event);

        for (auto& entry : m_handlers)
        {
            entry.handler(v);
        }

        return;
    }

    // handler_count
    std::size_t handler_count() const noexcept
    {
        return m_handlers.size();
    }

    // clear
    void clear()
    {
        m_handlers.clear();

        return;
    }

private:
    struct DHandlerEntry
    {
        DSubscriptionId                           token;
        std::function<void(const event_variant&)> handler;
    };

    std::vector<DHandlerEntry> m_handlers;
    DSubscriptionId            m_next_token = 0;
};

// old name, until 0.9.0-rc.1
template<typename... Events>
using variant_event_bus = DVariantEventBus<Events...>;

#endif  // D_MEDIATOR_HAS_VARIANT


//==============================================================================
// 6.  SIGNAL HUB (C++11+)
//==============================================================================

// The signal hub is a named-channel multicast mediator. Participants
// connect callables to named signals; emitting a signal invokes all
// connected callbacks. Channel names are std::string (C++11) or
// std::string_view (C++17).

// DSignalId
//   type: channel identifier.
using DSignalId = std::string;

// old name, until 0.9.0-rc.1
using signal_id = DSignalId;

// DSignalHub
//   class: named-signal multicast mediator. Callbacks are registered
// under string keys and invoked when that signal is emitted.
//
// Usage:
//   signal_hub hub;
//   auto tok = hub.connect("button_clicked",
//       [](const re_std::any& e) { handle(e); });
//   hub.emit("button_clicked", re_std::any(42));
//   hub.disconnect(tok);
class DSignalHub
{
public:
    using handler_fn = std::function<void(const re_std::any&)>;

    // connect
    //   function: registers a handler on the named channel. Returns
    // a token for disconnection.
    DSubscriptionId connect(
        const DSignalId& _channel,
        handler_fn       _fn
    )
    {
        DSubscriptionId tok = m_next_token++;
        m_slots.push_back({ tok, _channel, std::move(_fn) });

        return tok;
    }

    // connect (const char* overload)
    //   Disambiguates a string-literal channel: without this, a literal
    // converts equally well to const signal_id& and to std::string_view under
    // C++17, so connect("chan", fn) is ambiguous. A const char* parameter binds
    // the literal by array-to-pointer (a standard conversion), which is a
    // better match than either user-defined conversion.
    DSubscriptionId connect(
        const char* _channel,
        handler_fn  _fn
    )
    {
        return connect(DSignalId(_channel), std::move(_fn));
    }

#if D_MEDIATOR_HAS_STRING_VIEW
    // connect (string_view overload)
    DSubscriptionId connect(
        std::string_view _channel,
        handler_fn       _fn
    )
    {
        return connect(DSignalId(_channel), std::move(_fn));
    }
#endif

    // typed_handler
    //   functor: forwards an event-bus payload to a handler for one event
    // type and ignores payloads of any other type. The handler is moved
    // in, as the C++14 init-capture this replaces did, so a move-only
    // handler still works, at C++11 too.
    template<typename Event,
             typename Fn>
    struct typed_handler
    {
        Fn fn;

        void operator()(
            const re_std::any& _e
        ) const
        {
            // only a payload of the handler's own event type reaches it
            if (_e.template holds<Event>())
            {
                fn(_e.template get<Event>());
            }

            return;
        }
    };

    // connect_typed
    //   function: convenience — registers a handler that automatically
    // extracts the event type from the re_std::any wrapper.
    template<typename Event,
             typename Fn>
    DSubscriptionId connect_typed(
        const DSignalId& _channel,
        Fn               _fn
    )
    {
        return connect(
            _channel,
            typed_handler<Event, Fn>{std::move(_fn)});
    }

    // disconnect
    //   function: removes a handler by its token.
    void disconnect(
        DSubscriptionId _token
    )
    {
        m_slots.erase(
            std::remove_if(m_slots.begin(),
                           m_slots.end(),
                           [_token](const slot_entry& s)
                           {
                               return (s.token == _token);
                           }),
            m_slots.end());

        return;
    }

    // disconnect_all
    //   function: removes all handlers on a named channel.
    void disconnect_all(
        const DSignalId& _channel
    )
    {
        m_slots.erase(
            std::remove_if(m_slots.begin(),
                           m_slots.end(),
                           [&_channel](const slot_entry& s)
                           {
                               return (s.channel == _channel);
                           }),
            m_slots.end());

        return;
    }

    // emit
    //   function: invokes all handlers connected to the named channel,
    // passing the type-erased event payload.
    void emit(
        const DSignalId&   _channel,
        const re_std::any& _event
    )
    {
        for (auto& slot : m_slots)
        {
            if (slot.channel == _channel)
            {
                slot.handler(_event);
            }
        }

        return;
    }

    // emit_typed
    //   function: convenience — wraps a typed event in re_std::any
    // and emits on the channel.
    template<typename Event>
    void emit_typed(
        const DSignalId& _channel,
        const Event&     _event
    )
    {
        emit(_channel, re_std::any(_event));

        return;
    }

    // slot_count
    //   function: total number of connected slots.
    std::size_t slot_count() const noexcept
    {
        return m_slots.size();
    }

    // slot_count_for
    //   function: number of slots on a specific channel.
    std::size_t slot_count_for(
        const DSignalId& _channel
    ) const noexcept
    {
        std::size_t count = 0;

        for (const auto& slot : m_slots)
        {
            if (slot.channel == _channel)
            {
                ++count;
            }
        }

        return count;
    }

    // has_channel
    //   function: true if at least one handler is connected to the
    // named channel.
    bool has_channel(
        const DSignalId& _channel
    ) const noexcept
    {
        for (const auto& slot : m_slots)
        {
            if (slot.channel == _channel)
            {
                return true;
            }
        }

        return false;
    }

    // clear
    //   function: removes all slots on all channels.
    void clear()
    {
        m_slots.clear();

        return;
    }

private:
    struct slot_entry
    {
        DSubscriptionId token;
        DSignalId          channel;
        handler_fn         handler;
    };

    std::vector<slot_entry> m_slots;
    DSubscriptionId         m_next_token = 0;
};

// old name, until 0.9.0-rc.1
using signal_hub = DSignalHub;


//==============================================================================
// 7.  STATIC MEDIATOR - CRTP (C++11+)
//==============================================================================

// The static mediator uses CRTP and variadic templates to build a
// mediator whose colleague set is fixed at compile time. Zero virtual
// dispatch; all routing resolved statically.

// DStaticColleague
//   class: CRTP base for colleagues in a static mediator. Derived is
// the concrete colleague; Mediator is the static mediator type.
template<typename Derived,
         typename Mediator>
class DStaticColleague
{
public:
    DStaticColleague()
        : m_mediator(nullptr)
    {}

    void set_mediator(
        Mediator* _med
    ) noexcept
    {
        m_mediator = _med;

        return;
    }

    Mediator* mediator() const noexcept
    {
        return m_mediator;
    }

protected:
    // send
    //   function: sends an event through the static mediator.
    template<typename Event>
    void send(
        const Event& _event
    )
    {
        if (m_mediator)
        {
            m_mediator->template route<Derived>(
                static_cast<Derived&>(*this),
                _event);
        }

        return;
    }

private:
    Mediator* m_mediator;
};

// old name, until 0.9.0-rc.1
template<typename Derived,
         typename Mediator>
using static_colleague = DStaticColleague<Derived, Mediator>;

// DStaticMediator
//   class: CRTP-based compile-time mediator. Derived implements
// the routing logic; Colleagues is the fixed set of colleague types.
// Each colleague is stored by pointer.
//
// Usage:
//   class my_mediator
//       : public static_mediator<my_mediator, button, textbox, label>
//   {
//   public:
//       template<typename Sender, typename Event>
//       void route(Sender& s, const Event& e)
//       {
//           // custom routing logic
//           broadcast_except(s, e);
//       }
//   };
template<typename Derived,
         typename... Colleagues>
class DStaticMediator
{
public:
    DStaticMediator()
        : m_colleagues{}
    {}

    // register_colleague
    //   function: registers a colleague pointer at a specific
    // tuple index. Binds the colleague to this mediator.
    template<std::size_t Index,
             typename    Colleague>
    void register_colleague(
        Colleague* _c
    )
    {
        static_assert(Index < sizeof...(Colleagues),
                      "Colleague index out of range.");
        std::get<Index>(m_colleagues) = _c;
        _c->set_mediator(static_cast<Derived*>(this));

        return;
    }

    // get_colleague
    //   function: retrieves a colleague pointer by index.
    template<std::size_t Index>
    auto get_colleague() const
        -> typename std::tuple_element<Index,
                                       std::tuple<Colleagues*...>>::type
    {
        return std::get<Index>(m_colleagues);
    }

protected:
    // broadcast_except
    //   function: sends an event to all colleagues except the sender.
    // Uses compile-time iteration over the tuple.
    template<typename Sender,
             typename Event>
    void broadcast_except(
        Sender&      _sender,
        const Event& _event
    )
    {
        broadcast_impl<0>(
            static_cast<void*>(&_sender),
            _event);

        return;
    }

private:
    // broadcast_impl — recursive (terminal case)
    template<std::size_t I,
             typename    Event>
    typename std::enable_if<(I >= sizeof...(Colleagues))>::type
    broadcast_impl(
        void*         /* _sender_addr */,
        const Event& /* _event */
    )
    {
        return;
    }

    // broadcast_impl — recursive (active case)
    template<std::size_t I,
             typename    Event>
    typename std::enable_if<(I < sizeof...(Colleagues))>::type
    broadcast_impl(
        void*         _sender_addr,
        const Event& _event
    )
    {
        auto* colleague = std::get<I>(m_colleagues);

        if ( (colleague != nullptr) &&
             (static_cast<void*>(colleague) != _sender_addr) )
        {
            colleague->on_event(_event);
        }

        broadcast_impl<I + 1>(_sender_addr, _event);

        return;
    }

    std::tuple<Colleagues*...> m_colleagues;
};

// old name, until 0.9.0-rc.1
template<typename Derived,
         typename... Colleagues>
using static_mediator = DStaticMediator<Derived, Colleagues...>;


//==============================================================================
// 8.  DISPATCH POLICIES
//==============================================================================

// Dispatch policies control how a mediator routes events. They are
// stateless structs with a single static dispatch() method that
// receives the handler list and the event.

// DBroadcastPolicy
//   policy: delivers the event to every handler unconditionally.
struct DBroadcastPolicy
{
    template<typename HandlerRange,
             typename Event>
    static
    void dispatch(
        HandlerRange& _handlers,
        const Event&  _event
    )
    {
        for (auto& h : _handlers)
        {
            h(_event);
        }

        return;
    }
};

// old name, until 0.9.0-rc.1
using broadcast_policy = DBroadcastPolicy;

// DTargetedPolicy
//   policy: delivers the event only to a handler matching a target
// predicate. The predicate is passed alongside the event.
struct DTargetedPolicy
{
    template<typename HandlerRange,
             typename Event,
             typename Predicate>
    static
    void dispatch(
        HandlerRange& _handlers,
        const Event&  _event,
        Predicate&    _pred
    )
    {
        for (auto& h : _handlers)
        {
            if (_pred(h))
            {
                h(_event);
            }
        }

        return;
    }
};

// old name, until 0.9.0-rc.1
using targeted_policy = DTargetedPolicy;

// DFilteredPolicy
//   policy: delivers the event only if a filter predicate applied
// to the event itself returns true.
struct DFilteredPolicy
{
    template<typename HandlerRange,
             typename Event,
             typename Filter>
    static
    void dispatch(
        HandlerRange& _handlers,
        const Event&  _event,
        Filter&       _filter
    )
    {
        if (_filter(_event))
        {
            for (auto& h : _handlers)
            {
                h(_event);
            }
        }

        return;
    }
};

// old name, until 0.9.0-rc.1
using filtered_policy = DFilteredPolicy;


//==============================================================================
// 9.  CONVENIENCE FACTORIES (C++14+)
//==============================================================================

#if D_ENV_LANG_IS_CPP14_OR_HIGHER

// make_event_bus
//   function: creates an event_bus.
inline
DEventBus
make_event_bus()
{
    return DEventBus{};
}

// make_signal_hub
//   function: creates a signal_hub.
inline
DSignalHub
make_signal_hub()
{
    return DSignalHub{};
}

// subscribe_many
//   function: subscribes multiple handlers at once, returning all
// tokens in a vector.
template<typename Event,
         typename... Fns>
inline
std::vector<DSubscriptionId>
subscribe_many(
    DEventBus& _bus,
    Fns&&...   _fns
)
{
    std::vector<DSubscriptionId> tokens;
    tokens.reserve(sizeof...(Fns));

    // fold via initialiser list
    using expand = int[];
    (void)expand{
        (tokens.push_back(
            _bus.template subscribe<Event>(
                std::forward<Fns>(_fns))), 0)...
    };

    return tokens;
}

// unsubscribe_all
//   function: unsubscribes a batch of tokens from an event bus.
inline
void
unsubscribe_all(
    DEventBus&                          _bus,
    const std::vector<DSubscriptionId>& _tokens
)
{
    for (auto tok : _tokens)
    {
        _bus.unsubscribe(tok);
    }

    return;
}

#endif  // D_ENV_LANG_IS_CPP14_OR_HIGHER


//==============================================================================
// 10.  CONCEPT-CONSTRAINED INTERFACES (C++20+)
//==============================================================================

#if D_MEDIATOR_HAS_CONCEPTS

// mediator_for
//   concept: constrains a type that can mediate events for a set
// of colleague types. Must accept re_std::any via receive() or
// notify().
template<typename Mediator>
concept mediator_for = requires(Mediator& _m,
                                const re_std::any& _e)
{
    { _m.notify(_e) };
};

// colleague_of
//   concept: constrains a type that participates in mediation.
// Must accept events and be bindable to a mediator.
template<typename Colleague,
         typename Mediator>
concept colleague_of = requires(Colleague& _c,
                                Mediator*  _m)
{
    _c.set_mediator(_m);
    _c.on_event(std::declval<const re_std::any&>());
};

// mediator_handler_for
//   concept: constrains a callable that can handle a specific event.
template<typename Fn,
         typename Event>
concept mediator_handler_for = std::invocable<Fn, const Event&>;

// constrained_subscribe
//   function: concept-constrained subscription to an event bus.
template<typename Event,
         mediator_handler_for<Event> Fn>
inline
DSubscriptionId
constrained_subscribe(
    DEventBus& _bus,
    Fn         _fn
)
{
    return _bus.template subscribe<Event>(std::move(_fn));
}

// constrained_connect
//   function: concept-constrained connection to a signal hub.
template<typename Fn>
    requires std::invocable<Fn, const re_std::any&>
inline DSubscriptionId
constrained_connect(
    DSignalHub&      _hub,
    const DSignalId& _channel,
    Fn               _fn
)
{
    return _hub.connect(_channel, std::move(_fn));
}

#endif  // D_MEDIATOR_HAS_CONCEPTS


#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER


NS_END  // djinterp

#endif  // floor, for now


#endif  // DJINTERP_PARADIGM_MEDIATOR_HPP
