/*******************************************************************************
* djinterp [paradigm]                                               mediator.hpp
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
*   Edits during a dispatch: a colleague, handler or slot may add, remove,
* subscribe, unsubscribe, connect and disconnect while it runs, on its own
* mediator or another. Each broadcast, publish and emit walks a copy of the
* list in force when it began, so one added meanwhile waits for the next
* dispatch, and one removed before its turn is skipped: a colleague is held
* by a raw pointer, and its removal may mean it is being destroyed. A
* handler or slot runs from the copy, so it lives until it returns though
* it unsubscribes itself.
*   Portability:
*   - C++11  : classic mediator/colleague, DEventBus (via re_std::any),
*              DSignalHub, DColleagueBase, SFINAE traits
*   - C++14  : generic lambda handlers, make_* factories
*   - C++17  : if constexpr dispatch, std::string_view channel names,
*              DVariantEventBus for closed event sets
*   - C++20  : concept-constrained mediator_for, colleague_of,
*              mediator_handler_for
*
* HOW TO USE
* ----------
*   Include it and pick the layer that fits: derive from the classic mediator
* and colleague bases for virtual dispatch; register handlers on a DEventBus
* by event type, or on a DSignalHub by channel name; or fix the colleague set
* at compile time with the static mediator.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. Below C++11 it is empty.
*
*
* requires:  C++11 <--> C++26
* path:      /inc/djinterp/cpp/paradigm/mediator/mediator.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.04.12
*                                                            revised: 2026.12.29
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
    1.  DColleagueId
    2.  DMediatorBase
    3.  DColleagueBase
    4.  DConcreteMediator
4.  EVENT BUS (C++11+, via re_std::any)
    -----------------------------------
    1.  event_handler_base (internal)
    2.  typed_event_handler (internal)
    3.  DEventBus
5.  VARIANT EVENT BUS (C++17+)
    --------------------------
    1.  DVariantEventBus
6.  SIGNAL HUB (C++11+)
    -------------------
    1.  DSignalId
    2.  DSignalHub
7.  STATIC MEDIATOR - CRTP (C++11+)
    -------------------------------
    1.  DStaticColleague
    2.  DStaticMediator
8.  DISPATCH POLICIES
    -----------------
    1.  DBroadcastPolicy
    2.  DTargetedPolicy
    3.  DFilteredPolicy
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
    #include <algorithm>  // std::lower_bound, std::remove_if
    #include <memory>     // std::shared_ptr
    #include <string>     // std::string
    #include <utility>    // std::move, std::forward, std::pair
#endif

#if D_ENV_LANG_IS_CPP17_OR_HIGHER
    // std
    #include <string_view>  // std::string_view
    #include <variant>      // std::variant, std::visit, std::get_if
#endif


//==============================================================================
// 1.  CONFIGURATION & FEATURE GATES
//==============================================================================

// 1.1    D_MEDIATOR_HAS_IF_CONSTEXPR
//------------------------------------------------------------------------------
// D_MEDIATOR_HAS_IF_CONSTEXPR
//   macro: 1 if if-constexpr is available (C++17+).
#if D_ENV_LANG_IS_CPP17_OR_HIGHER
    #define D_MEDIATOR_HAS_IF_CONSTEXPR 1
#else
    #define D_MEDIATOR_HAS_IF_CONSTEXPR 0
#endif

// 1.2    D_MEDIATOR_HAS_CONCEPTS
//------------------------------------------------------------------------------
// D_MEDIATOR_HAS_CONCEPTS
//   macro: 1 if concepts are available (C++20+).
#if D_ENV_LANG_IS_CPP20_OR_HIGHER
    #define D_MEDIATOR_HAS_CONCEPTS 1
#else
    #define D_MEDIATOR_HAS_CONCEPTS 0
#endif

// 1.3    D_MEDIATOR_HAS_STRING_VIEW
//------------------------------------------------------------------------------
// D_MEDIATOR_HAS_STRING_VIEW
//   macro: 1 if std::string_view is available (C++17+).
#if D_ENV_LANG_IS_CPP17_OR_HIGHER
    #define D_MEDIATOR_HAS_STRING_VIEW 1
#else
    #define D_MEDIATOR_HAS_STRING_VIEW 0
#endif

// 1.4    D_MEDIATOR_HAS_VARIANT
//------------------------------------------------------------------------------
// D_MEDIATOR_HAS_VARIANT
//   macro: 1 if std::variant is available (C++17+).
#if D_ENV_LANG_IS_CPP17_OR_HIGHER
    #define D_MEDIATOR_HAS_VARIANT 1
#else
    #define D_MEDIATOR_HAS_VARIANT 0
#endif

// 1.5    D_MEDIATOR_DEFAULT_MAX_COLLEAGUES
//------------------------------------------------------------------------------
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

    // 2.1    has_notify_method
    //--------------------------------------------------------------------------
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

    // 2.2    has_subscribe_method
    //--------------------------------------------------------------------------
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

    // 2.3    has_set_mediator_method
    //--------------------------------------------------------------------------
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

    // 2.4    has_on_event_method
    //--------------------------------------------------------------------------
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

// 2.5    is_mediator_like
//------------------------------------------------------------------------------
// is_mediator_like
//   trait: true if T exposes a notify-capable interface.
template<typename T>
struct is_mediator_like
{
    static constexpr bool value =
        internal::has_notify_method<T>::value;
};

// 2.6    is_colleague_like
//------------------------------------------------------------------------------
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

// 2.7    mediator_capability (aggregate)
//------------------------------------------------------------------------------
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
// to DMediatorBase and call send(); the mediator's receive() routes
// events to the appropriate colleagues.

// 3.1    DColleagueId
//------------------------------------------------------------------------------
// DColleagueId
//   type: opaque identifier for a registered colleague.
using DColleagueId = std::size_t;

// 3.2    DMediatorBase
//------------------------------------------------------------------------------
// DMediatorBase
//   class: abstract base for classic mediators. Concrete mediators
// override receive() to implement routing logic.
class DMediatorBase
{
public:
    // ~DMediatorBase
    /**
     * @brief Destroys the object; virtual, so a derived one is destroyed
     *        through this base.
     */
    virtual ~DMediatorBase()
    {}

    // receive
    /**
     * @brief Called by a colleague to route an event through the mediator.
     *
     * @param[in] _sender  the originator's id.
     * @param[in] _event   the type-erased payload.
     *
     * _sender identifies the originator; _event is the type-erased payload.
     */
    virtual
    void receive(
        DColleagueId       _sender,
        const re_std::any& _event
    ) = 0;
};

// 3.3    DColleagueBase
//------------------------------------------------------------------------------
// DColleagueBase
//   class: abstract base for participants in classic mediation.
// Each colleague holds a mediator pointer and a unique id.
class DColleagueBase
{
public:
    // DColleagueBase
    /**
     * @brief Constructs a colleague bound to no mediator.
     */
    DColleagueBase()
        : m_mediator(nullptr),
          m_id(0)
    {}

    // ~DColleagueBase
    /**
     * @brief Destroys the object; virtual, so a derived one is destroyed
     *        through this base.
     */
    virtual ~DColleagueBase()
    {}

    // set_mediator
    /**
     * @brief Binds this colleague to a mediator.
     *
     * @param[in] _mediator  the mediator; it must outlive the colleague.
     * @param[in] _id        the colleague's id.
     */
    void set_mediator(
        DMediatorBase* _mediator,
        DColleagueId   _id
    ) noexcept
    {
        m_mediator = _mediator;
        m_id       = _id;

        return;
    }

    // id
    /**
     * @brief This colleague's identifier.
     *
     * @return this colleague's identifier.
     */
    DColleagueId id() const noexcept
    {
        return m_id;
    }

    // on_event
    /**
     * @brief Called by the mediator to deliver an event.
     *
     * @param[in] _sender  the originator's id.
     * @param[in] _event   the event.
     *
     * Override in concrete colleagues.
     */
    virtual
    void on_event(
        DColleagueId       _sender,
        const re_std::any& _event
    ) = 0;

protected:
    // send
    /**
     * @brief Sends an event through the mediator.
     *
     * @param[in] _event  the event.
     *
     * Only callable by derived colleagues.
     */
    void send(
        const re_std::any& _event
    )
    {
        if (m_mediator)
        {
            m_mediator->receive(m_id,
                                _event);
        }

        return;
    }

    // mediator
    /**
     * @brief The mediator this colleague is bound to.
     *
     * @return it, or `nullptr` when unbound.
     */
    DMediatorBase* mediator() const noexcept
    {
        return m_mediator;
    }

private:
    DMediatorBase* m_mediator;
    DColleagueId   m_id;
};

// 3.4    DConcreteMediator
//------------------------------------------------------------------------------
// DConcreteMediator
//   class: a generic concrete mediator that manages a dynamic set
// of colleagues. receive() broadcasts the event to all registered
// colleagues except the sender. A colleague may add and remove colleagues
// while it handles a broadcast: one added waits for the next broadcast, and
// one removed before its turn is skipped.
class DConcreteMediator : public DMediatorBase
{
public:
    // add_colleague
    /**
     * @brief Registers a colleague, assigns it an id, and binds it to this
     *        mediator.
     *
     * @param[in] _colleague  the colleague; it must outlive its registration.
     * @return the colleague's new id.
     */
    DColleagueId add_colleague(
        DColleagueBase* _colleague
    )
    {
        DColleagueId cid = m_next_id++;
        _colleague->set_mediator(this,
                                 cid);
        m_colleagues.push_back({ cid,
                                 _colleague });

        return cid;
    }

    // remove_colleague
    /**
     * @brief Unregisters a colleague by id.
     *
     * @param[in] _id  the colleague's id.
     */
    void remove_colleague(
        DColleagueId _id
    )
    {
        m_colleagues.erase(
            std::remove_if(m_colleagues.begin(),
                           m_colleagues.end(),
                           [_id](const colleague_entry& _entry)
                           {
                               return (_entry.m_id == _id);
                           }),
            m_colleagues.end());

        return;
    }

    // receive
    /**
     * @brief Broadcasts an event to all colleagues except the sender.
     *
     * @param[in] _sender  the originator's id.
     * @param[in] _event   the type-erased payload.
     *
     * It walks the colleagues registered when it began: one added while it
     * runs waits for the next broadcast, and one removed before its turn is
     * skipped and never touched.
     */
    void receive(
        DColleagueId       _sender,
        const re_std::any& _event
    ) override
    {
        // the colleagues in force, copied: edits reach the next broadcast
        const std::vector<colleague_entry> word(m_colleagues);

        for (const auto& entry : word)
        {
            // the sender is skipped, and so is one removed before its turn
            if ( (entry.m_id != _sender) &&
                 (m_registered(entry.m_id)) )
            {
                entry.m_colleague->on_event(_sender,
                                            _event);
            }
        }

        return;
    }

    // colleague_count
    /**
     * @brief The number of registered colleagues.
     *
     * @return the number of registered colleagues.
     */
    std::size_t colleague_count() const noexcept
    {
        return m_colleagues.size();
    }

private:
    // colleague_entry
    //   struct: a registered colleague and the id this mediator gave it,
    // kept here so a lookup never reads a colleague that may be gone.
    struct colleague_entry
    {
        DColleagueId    m_id;
        DColleagueBase* m_colleague;
    };

    // m_registered
    /**
     * @brief Whether a colleague is still registered; ids rise in the order
     *        colleagues are added, so a binary search finds it.
     *
     * @param[in] _id  the colleague's id.
     * @return `true` if it is still registered.
     */
    bool m_registered(
        DColleagueId _id
    ) const
    {
        const auto it = std::lower_bound(
            m_colleagues.begin(),
            m_colleagues.end(),
            _id,
            [](const colleague_entry& _entry,
               DColleagueId           _key)
            {
                return (_entry.m_id < _key);
            });

        return ( (it != m_colleagues.end()) &&
                 (it->m_id == _id) );
    }

    std::vector<colleague_entry> m_colleagues;
    DColleagueId                 m_next_id = 0;
};


//==============================================================================
// 4.  EVENT BUS (C++11+, via re_std::any)
//==============================================================================

// The event bus is a type-indexed publish/subscribe mediator. Handlers
// register for a specific event type Event; when publish<Event>(e)
// is called, all handlers for that type are invoked. Uses re_std::any
// for type erasure and re_std::any_type_id for the type index -
// available from C++11 with no RTTI.

NS_INTERNAL

    // 4.1    event_handler_base (internal)
    //--------------------------------------------------------------------------
    // event_handler_base
    //   class: type-erased handler interface.
    struct event_handler_base
    {
        // ~event_handler_base
        /**
         * @brief Destroys the object; virtual, so a derived one is destroyed
         *        through this base.
         */
        virtual ~event_handler_base()
        {}

        // invoke
        /**
         * @brief Calls the handler with the event.
         *
         * @param[in] _event  the type-erased event, of the handler's event
         *                    type.
         */
        virtual
        void invoke(
            const re_std::any& _event
        ) = 0;
        // event_type
        /**
         * @brief The type id of the handler's event type.
         *
         * @return the type id.
         */
        virtual
        re_std::any_type_id event_type() const noexcept = 0;
    };

    // 4.2    typed_event_handler (internal)
    //--------------------------------------------------------------------------
    // typed_event_handler
    //   class: concrete handler wrapping a callable for event type Event.
    template<typename Event,
             typename Fn>
    class typed_event_handler : public event_handler_base
    {
    public:
        // typed_event_handler
        /**
         * @brief Constructs a handler wrapping a callable.
         *
         * @param[in] _fn  the callable, called with an Event.
         */
        explicit typed_event_handler(
            Fn _fn
        )
            : m_fn(std::move(_fn))
        {}

        // invoke
        /**
         * @brief Calls the callable with the event, as Event.
         *
         * @param[in] _event  the type-erased event; it must hold an Event.
         */
        void invoke(
            const re_std::any& _event
        ) override
        {
            // safe to cast: dispatch is gated on type id
            m_fn(_event.template get<Event>());

            return;
        }

        // event_type
        /**
         * @brief The type id of Event.
         *
         * @return the type id.
         */
        re_std::any_type_id event_type() const noexcept override
        {
            return re_std::any_type_id_of<Event>::value;
        }

    private:
        Fn m_fn;
    };

NS_END  // internal

// DSubscriptionId
//   type: opaque handle returned by DEventBus::subscribe, used
// to unsubscribe a specific handler.
using DSubscriptionId = std::size_t;

// 4.3    DEventBus
//------------------------------------------------------------------------------
// DEventBus
//   class: type-indexed publish/subscribe mediator. Handlers
// subscribe to specific event types and are invoked when an event
// of that type is published. A handler may subscribe and unsubscribe while
// it runs: one subscribed waits for the next publish, and one unsubscribed
// before its turn is skipped.
//
// Usage:
//   DEventBus bus;
//   auto tok = bus.subscribe<mouse_click>(
//       [](const mouse_click& e) { handle(e); });
//   bus.publish(mouse_click{42, 100});
//   bus.unsubscribe(tok);
class DEventBus
{
public:
    // subscribe
    /**
     * @brief Registers a handler for events of type Event.
     *
     * @param[in] _fn  the handler.
     * @return a token that can be used to unsubscribe.
     */
    template<typename Event,
             typename Fn>
    DSubscriptionId subscribe(
        Fn _fn
    )
    {
        DSubscriptionId tok = m_next_token++;

        m_handlers.push_back(
            { tok,
              std::shared_ptr<internal::event_handler_base>(
                  new internal::typed_event_handler<Event, Fn>(
                      std::move(_fn))) });

        return tok;
    }

    // unsubscribe
    /**
     * @brief Removes a handler by its token.
     *
     * @param[in] _token  the subscription token.
     */
    void unsubscribe(
        DSubscriptionId _token
    )
    {
        m_handlers.erase(
            std::remove_if(m_handlers.begin(),
                           m_handlers.end(),
                           [_token](const DHandlerEntry& e)
                           {
                               return (e.m_token == _token);
                           }),
            m_handlers.end());

        return;
    }

    // publish
    /**
     * @brief Dispatches an event to all handlers registered for type Event.
     *
     * @param[in] _event  the event.
     *
     * It walks the handlers subscribed when it began: one subscribed while it
     * runs waits for the next publish, and one unsubscribed before its turn
     * is skipped.
     */
    template<typename Event>
    void publish(
        const Event& _event
    )
    {
        re_std::any wrapped(_event);
        re_std::any_type_id target_id =
            re_std::any_type_id_of<Event>::value;

        m_deliver(target_id,
                  wrapped);

        return;
    }

    // publish (move)
    /**
     * @brief Dispatches a moved event.
     *
     * @param[in] _event  the event, forwarded.
     */
    template<typename Event>
    void publish(
        Event&& _event
    )
    {
        re_std::any wrapped(std::forward<Event>(_event));
        re_std::any_type_id target_id =
            re_std::any_type_id_of<
                typename std::remove_reference<Event>::type>::value;

        m_deliver(target_id,
                  wrapped);

        return;
    }

    // notify
    /**
     * @brief Type-erased publish accepting a pre-wrapped re_std::any.
     *
     * @param[in] _event  the event, wrapped.
     *
     * Dispatches to all handlers whose event_type() matches the any's stored
     * type id.
     */
    void notify(
        const re_std::any& _event
    )
    {
        re_std::any_type_id source_id = _event.type();

        m_deliver(source_id,
                  _event);

        return;
    }

    // handler_count
    /**
     * @brief Total number of active subscriptions.
     *
     * @return their number.
     */
    std::size_t handler_count() const noexcept
    {
        return m_handlers.size();
    }

    // handler_count_for
    /**
     * @brief Number of handlers registered for event type Event.
     *
     * @return their number.
     */
    template<typename Event>
    std::size_t handler_count_for() const noexcept
    {
        re_std::any_type_id target_id =
            re_std::any_type_id_of<Event>::value;
        std::size_t count = 0;

        for (const auto& entry : m_handlers)
        {
            if (entry.m_handler->event_type() == target_id)
            {
                ++count;
            }
        }

        return count;
    }

    // clear
    /**
     * @brief Removes every handler.
     */
    void clear()
    {
        m_handlers.clear();

        return;
    }

private:
    // DHandlerEntry
    //   struct: a subscription; the handler is shared, so a publish's copy
    // keeps it alive while it runs.
    struct DHandlerEntry
    {
        DSubscriptionId                               m_token;
        std::shared_ptr<internal::event_handler_base> m_handler;
    };

    // m_subscribed
    /**
     * @brief Whether a subscription is still live; tokens rise in the order
     *        handlers subscribe, so a binary search finds it.
     *
     * @param[in] _token  the subscription's token.
     * @return `true` if it is still live.
     */
    bool m_subscribed(
        DSubscriptionId _token
    ) const
    {
        const auto it = std::lower_bound(
            m_handlers.begin(),
            m_handlers.end(),
            _token,
            [](const DHandlerEntry& _entry,
               DSubscriptionId      _key)
            {
                return (_entry.m_token < _key);
            });

        return ( (it != m_handlers.end()) &&
                 (it->m_token == _token) );
    }

    // m_deliver
    /**
     * @brief Invokes the handlers for an event type, as they stood when the
     *        delivery began.
     *
     * @param[in] _type   the event's type id.
     * @param[in] _event  the event, wrapped.
     */
    void m_deliver(
        re_std::any_type_id _type,
        const re_std::any&  _event
    )
    {
        std::vector<DHandlerEntry> word;

        // the handlers in force, copied: edits reach the next publish
        for (const auto& entry : m_handlers)
        {
            if (entry.m_handler->event_type() == _type)
            {
                word.push_back(entry);
            }
        }

        for (const auto& entry : word)
        {
            // unsubscribed before its turn: skipped
            if (m_subscribed(entry.m_token))
            {
                entry.m_handler->invoke(_event);
            }
        }

        return;
    }

    std::vector<DHandlerEntry> m_handlers;
    DSubscriptionId            m_next_token = 0;
};


//==============================================================================
// 5.  VARIANT EVENT BUS (C++17+)
//==============================================================================

#if D_MEDIATOR_HAS_VARIANT

// 5.1    DVariantEventBus
//------------------------------------------------------------------------------
// DVariantEventBus
//   class: closed-set event bus parameterised on a fixed list of event
// types. Uses std::variant internally, enabling exhaustive handling and
// compile-time verification that all events are covered. A handler may
// subscribe and unsubscribe while it runs, with the event bus's rule.
//
// Usage:
//   using bus = DVariantEventBus<click, keypress, resize>;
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
    /**
     * @brief Registers a handler for a single event type Event.
     *
     * @param[in] _fn  the handler.
     * @return a token that can be used to unsubscribe.
     */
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
    /**
     * @brief Registers a visitor-style handler that is invoked for every event
     *        type.
     *
     * @param[in] _fn  the handler.
     * @return a token that can be used to unsubscribe.
     *
     * Fn must be callable with each Events&.
     */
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
                  std::visit(fn,
                             _v);
              } });

        return tok;
    }

    // unsubscribe
    /**
     * @brief Removes a handler by its token.
     *
     * @param[in] _token  the subscription token.
     */
    void unsubscribe(
        DSubscriptionId _token
    )
    {
        m_handlers.erase(
            std::remove_if(m_handlers.begin(),
                           m_handlers.end(),
                           [_token](const DHandlerEntry& e)
                           {
                               return (e.m_token == _token);
                           }),
            m_handlers.end());

        return;
    }

    // publish
    /**
     * @brief Wraps the event in a variant and dispatches to all handlers.
     *
     * @param[in] _event  the event.
     *
     * It walks the handlers subscribed when it began: one subscribed while it
     * runs waits for the next publish, and one unsubscribed before its turn
     * is skipped.
     */
    template<typename Event>
    void publish(
        const Event& _event
    )
    {
        static_assert(
            (std::is_same<Event, Events>::value || ...),
            "Event type is not in this variant_event_bus's type list.");

        event_variant v(_event);

        // the handlers in force, copied: edits reach the next publish
        const std::vector<DHandlerEntry> word(m_handlers);

        for (const auto& entry : word)
        {
            // unsubscribed before its turn: skipped
            if (m_subscribed(entry.m_token))
            {
                entry.m_handler(v);
            }
        }

        return;
    }

    // handler_count
    /**
     * @brief The number of active subscriptions.
     *
     * @return their number.
     */
    std::size_t handler_count() const noexcept
    {
        return m_handlers.size();
    }

    // clear
    /**
     * @brief Removes every handler.
     */
    void clear()
    {
        m_handlers.clear();

        return;
    }

private:
    struct DHandlerEntry
    {
        DSubscriptionId                           m_token;
        std::function<void(const event_variant&)> m_handler;
    };

    // m_subscribed
    /**
     * @brief Whether a subscription is still live; tokens rise in the order
     *        handlers subscribe, so a binary search finds it.
     *
     * @param[in] _token  the subscription's token.
     * @return `true` if it is still live.
     */
    bool m_subscribed(
        DSubscriptionId _token
    ) const
    {
        const auto it = std::lower_bound(
            m_handlers.begin(),
            m_handlers.end(),
            _token,
            [](const DHandlerEntry& _entry,
               DSubscriptionId      _key)
            {
                return (_entry.m_token < _key);
            });

        return ( (it != m_handlers.end()) &&
                 (it->m_token == _token) );
    }

    std::vector<DHandlerEntry> m_handlers;
    DSubscriptionId            m_next_token = 0;
};

#endif  // D_MEDIATOR_HAS_VARIANT


//==============================================================================
// 6.  SIGNAL HUB (C++11+)
//==============================================================================

// The signal hub is a named-channel multicast mediator. Participants
// connect callables to named signals; emitting a signal invokes all
// connected callbacks. Channel names are std::string (C++11) or
// std::string_view (C++17).

// 6.1    DSignalId
//------------------------------------------------------------------------------
// DSignalId
//   type: channel identifier.
using DSignalId = std::string;

// 6.2    DSignalHub
//------------------------------------------------------------------------------
// DSignalHub
//   class: named-signal multicast mediator. Callbacks are registered
// under string keys and invoked when that signal is emitted. A slot may
// connect and disconnect while it runs: one connected waits for the next
// emit, and one disconnected before its turn is skipped.
//
// Usage:
//   DSignalHub hub;
//   auto tok = hub.connect("button_clicked",
//       [](const re_std::any& e) { handle(e); });
//   hub.emit("button_clicked", re_std::any(42));
//   hub.disconnect(tok);
class DSignalHub
{
public:
    using handler_fn = std::function<void(const re_std::any&)>;

    // connect
    /**
     * @brief Registers a handler on the named channel.
     *
     * @param[in] _channel  the channel's name.
     * @param[in] _fn       the handler.
     * @return a token for disconnection.
     */
    DSubscriptionId connect(
        const DSignalId& _channel,
        handler_fn       _fn
    )
    {
        DSubscriptionId tok = m_next_token++;
        m_slots.push_back({ tok, _channel, std::move(_fn) });

        return tok;
    }

    // connect (C string)
    /**
     * @brief Registers a handler on the named channel, named by a string
     *        literal.
     *
     * @param[in] _channel  the channel's name.
     * @param[in] _fn       the handler.
     * @return a token for disconnection.
     *
     * A const char* parameter binds the literal by array-to-pointer (a standard
     * conversion), which is a better match than either user-defined conversion.
     */
    DSubscriptionId connect(
        const char* _channel,
        handler_fn  _fn
    )
    {
        return connect(DSignalId(_channel),
                       std::move(_fn));
    }

#if D_MEDIATOR_HAS_STRING_VIEW
    // connect (string_view)
    /**
     * @brief Registers a handler on the named channel.
     *
     * @param[in] _channel  the channel's name.
     * @param[in] _fn       the handler.
     * @return a token for disconnection.
     */
    DSubscriptionId connect(
        std::string_view _channel,
        handler_fn       _fn
    )
    {
        return connect(DSignalId(_channel),
                       std::move(_fn));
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
        Fn m_fn;

        // operator()
        /**
         * @brief Calls the handler where the payload is of its event type.
         *
         * @param[in] _e  the payload.
         */
        void operator()(
            const re_std::any& _e
        ) const
        {
            // only a payload of the handler's own event type reaches it
            if (_e.template holds<Event>())
            {
                m_fn(_e.template get<Event>());
            }

            return;
        }
    };

    // connect_typed
    /**
     * @brief Registers a handler that automatically extracts the event type
     *        from the re_std::any wrapper.
     *
     * @param[in] _channel  the channel's name.
     * @param[in] _fn       the handler.
     * @return a token for disconnection.
     */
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
    /**
     * @brief Removes a handler by its token.
     *
     * @param[in] _token  the subscription token.
     */
    void disconnect(
        DSubscriptionId _token
    )
    {
        m_slots.erase(
            std::remove_if(m_slots.begin(),
                           m_slots.end(),
                           [_token](const slot_entry& s)
                           {
                               return (s.m_token == _token);
                           }),
            m_slots.end());

        return;
    }

    // disconnect_all
    /**
     * @brief Removes all handlers on a named channel.
     *
     * @param[in] _channel  the channel's name.
     */
    void disconnect_all(
        const DSignalId& _channel
    )
    {
        m_slots.erase(
            std::remove_if(m_slots.begin(),
                           m_slots.end(),
                           [&_channel](const slot_entry& s)
                           {
                               return (s.m_channel == _channel);
                           }),
            m_slots.end());

        return;
    }

    // emit
    /**
     * @brief Invokes all handlers connected to the named channel, passing the
     *        type-erased event payload.
     *
     * @param[in] _channel  the channel's name.
     * @param[in] _event    the type-erased payload.
     *
     * It walks the slots connected when it began: one connected while it runs
     * waits for the next emit, and one disconnected before its turn is
     * skipped.
     */
    void emit(
        const DSignalId&   _channel,
        const re_std::any& _event
    )
    {
        std::vector<std::pair<DSubscriptionId, handler_fn>> word;

        // the channel's slots in force, copied: edits reach the next emit
        for (const auto& slot : m_slots)
        {
            if (slot.m_channel == _channel)
            {
                word.emplace_back(slot.m_token,
                                  slot.m_handler);
            }
        }

        for (const auto& slot : word)
        {
            // disconnected before its turn: skipped
            if (m_connected(slot.first))
            {
                slot.second(_event);
            }
        }

        return;
    }

    // emit_typed
    /**
     * @brief Wraps a typed event in re_std::any and emits on the channel.
     *
     * @param[in] _channel  the channel's name.
     * @param[in] _event    the event.
     */
    template<typename Event>
    void emit_typed(
        const DSignalId& _channel,
        const Event&     _event
    )
    {
        emit(_channel,
             re_std::any(_event));

        return;
    }

    // slot_count
    /**
     * @brief Total number of connected slots.
     *
     * @return their number.
     */
    std::size_t slot_count() const noexcept
    {
        return m_slots.size();
    }

    // slot_count_for
    /**
     * @brief Number of slots on a specific channel.
     *
     * @param[in] _channel  the channel's name.
     * @return their number.
     */
    std::size_t slot_count_for(
        const DSignalId& _channel
    ) const noexcept
    {
        std::size_t count = 0;

        for (const auto& slot : m_slots)
        {
            if (slot.m_channel == _channel)
            {
                ++count;
            }
        }

        return count;
    }

    // has_channel
    /**
     * @brief Whether at least one handler is connected to the named channel.
     *
     * @param[in] _channel  the channel's name.
     * @return `true` if one is.
     */
    bool has_channel(
        const DSignalId& _channel
    ) const noexcept
    {
        for (const auto& slot : m_slots)
        {
            if (slot.m_channel == _channel)
            {
                return true;
            }
        }

        return false;
    }

    // clear
    /**
     * @brief Removes every handler.
     */
    void clear()
    {
        m_slots.clear();

        return;
    }

private:
    struct slot_entry
    {
        DSubscriptionId m_token;
        DSignalId       m_channel;
        handler_fn      m_handler;
    };

    // m_connected
    /**
     * @brief Whether a slot is still connected; tokens rise in the order
     *        slots connect, so a binary search finds it.
     *
     * @param[in] _token  the slot's token.
     * @return `true` if it is still connected.
     */
    bool m_connected(
        DSubscriptionId _token
    ) const
    {
        const auto it = std::lower_bound(
            m_slots.begin(),
            m_slots.end(),
            _token,
            [](const slot_entry& _entry,
               DSubscriptionId   _key)
            {
                return (_entry.m_token < _key);
            });

        return ( (it != m_slots.end()) &&
                 (it->m_token == _token) );
    }

    std::vector<slot_entry> m_slots;
    DSubscriptionId         m_next_token = 0;
};


//==============================================================================
// 7.  STATIC MEDIATOR - CRTP (C++11+)
//==============================================================================

// The static mediator uses CRTP and variadic templates to build a
// mediator whose colleague set is fixed at compile time. Zero virtual
// dispatch; all routing resolved statically.

// 7.1    DStaticColleague
//------------------------------------------------------------------------------
// DStaticColleague
//   class: CRTP base for colleagues in a static mediator. Derived is
// the concrete colleague; Mediator is the static mediator type.
template<typename Derived,
         typename Mediator>
class DStaticColleague
{
public:
    // DStaticColleague
    /**
     * @brief Constructs a colleague bound to no mediator.
     */
    DStaticColleague()
        : m_mediator(nullptr)
    {}

    // set_mediator
    /**
     * @brief Binds this colleague to a mediator.
     *
     * @param[in] _med  the mediator; it must outlive the colleague.
     */
    void set_mediator(
        Mediator* _med
    ) noexcept
    {
        m_mediator = _med;

        return;
    }

    // mediator
    /**
     * @brief The mediator this colleague is bound to.
     *
     * @return it, or `nullptr` when unbound.
     */
    Mediator* mediator() const noexcept
    {
        return m_mediator;
    }

protected:
    // send
    /**
     * @brief Sends an event through the static mediator.
     *
     * @param[in] _event  the event.
     */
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

// 7.2    DStaticMediator
//------------------------------------------------------------------------------
// DStaticMediator
//   class: CRTP-based compile-time mediator. Derived implements
// the routing logic; Colleagues is the fixed set of colleague types.
// Each colleague is stored by pointer.
//
// Usage:
//   class my_mediator
//       : public DStaticMediator<my_mediator, button, textbox, label>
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
    // DStaticMediator
    /**
     * @brief Constructs a mediator with no colleague registered.
     */
    DStaticMediator()
        : m_colleagues{}
    {}

    // register_colleague
    /**
     * @brief Registers a colleague pointer at a specific tuple index.
     *
     * @param[in] _c  the colleague; it must outlive its registration.
     *
     * Binds the colleague to this mediator.
     */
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
    /**
     * @brief Retrieves a colleague pointer by index.
     *
     * @return the pointer, or `nullptr` where none is registered.
     */
    template<std::size_t Index>
    auto get_colleague() const
        -> typename std::tuple_element<Index,
                                       std::tuple<Colleagues*...>>::type
    {
        return std::get<Index>(m_colleagues);
    }

protected:
    // broadcast_except
    /**
     * @brief Sends an event to all colleagues except the sender.
     *
     * @param[in,out] _sender  the originator's id.
     * @param[in]     _event   the event.
     *
     * Uses compile-time iteration over the tuple.
     */
    template<typename Sender,
             typename Event>
    void broadcast_except(
        Sender&      _sender,
        const Event& _event
    )
    {
        m_broadcast_impl<0>(
            static_cast<void*>(&_sender),
            _event);

        return;
    }

private:
    // broadcast_impl (terminal case)
    /**
     * @brief Ends the broadcast past the last colleague.
     */
    template<std::size_t I,
             typename    Event>
    typename std::enable_if<(I >= sizeof...(Colleagues))>::type
    m_broadcast_impl(
        void*         /* _sender_addr */,
        const Event& /* _event */
    )
    {
        return;
    }

    // broadcast_impl (active case)
    /**
     * @brief Delivers the event to colleague I unless it is the sender, then
     *        goes on to the next.
     *
     * @param[in] _sender_addr  the sender's address, to skip it.
     * @param[in] _event        the event.
     */
    template<std::size_t I,
             typename    Event>
    typename std::enable_if<(I < sizeof...(Colleagues))>::type
    m_broadcast_impl(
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

        m_broadcast_impl<I + 1>(_sender_addr, _event);

        return;
    }

    std::tuple<Colleagues*...> m_colleagues;
};


//==============================================================================
// 8.  DISPATCH POLICIES
//==============================================================================

// Dispatch policies control how a mediator routes events. They are
// stateless structs with a single static dispatch() method that
// receives the handler list and the event.

// 8.1    DBroadcastPolicy
//------------------------------------------------------------------------------
// DBroadcastPolicy
//   policy: delivers the event to every handler unconditionally.
struct DBroadcastPolicy
{
    // dispatch
    /**
     * @brief Delivers the event to every handler.
     *
     * @param[in,out] _handlers  the handlers.
     * @param[in]     _event     the event.
     */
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

// 8.2    DTargetedPolicy
//------------------------------------------------------------------------------
// DTargetedPolicy
//   policy: delivers the event only to a handler matching a target
// predicate. The predicate is passed alongside the event.
struct DTargetedPolicy
{
    // dispatch
    /**
     * @brief Delivers the event to each handler the predicate chooses.
     *
     * @param[in,out] _handlers  the handlers.
     * @param[in]     _event     the event.
     * @param[in,out] _pred      chooses the handlers that receive the event.
     */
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

// 8.3    DFilteredPolicy
//------------------------------------------------------------------------------
// DFilteredPolicy
//   policy: delivers the event only if a filter predicate applied
// to the event itself returns true.
struct DFilteredPolicy
{
    // dispatch
    /**
     * @brief Delivers the event to every handler, where the filter lets it
     *        through.
     *
     * @param[in,out] _handlers  the handlers.
     * @param[in]     _event     the event.
     * @param[in,out] _filter    decides whether the event is delivered at all.
     */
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


//==============================================================================
// 9.  CONVENIENCE FACTORIES (C++14+)
//==============================================================================

#if D_ENV_LANG_IS_CPP14_OR_HIGHER

// 9.1    make_event_bus
//------------------------------------------------------------------------------
// make_event_bus
/**
 * @brief Creates a DEventBus.
 *
 * @return the empty bus.
 */
inline
DEventBus
make_event_bus()
{
    return DEventBus{};
}

// 9.2    make_signal_hub
//------------------------------------------------------------------------------
// make_signal_hub
/**
 * @brief Creates a DSignalHub.
 *
 * @return the empty hub.
 */
inline
DSignalHub
make_signal_hub()
{
    return DSignalHub{};
}

// subscribe_many
/**
 * @brief Subscribes multiple handlers at once, returning all tokens in a
 *        vector.
 *
 * @param[in,out] _bus  the event bus.
 * @param[in]     _fns  the handlers.
 * @return the tokens, in the order of the handlers.
 */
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
/**
 * @brief Unsubscribes a batch of tokens from an event bus.
 *
 * @param[in,out] _bus     the event bus.
 * @param[in]     _tokens  the tokens.
 */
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

// 10.1   mediator_for (concept)
//------------------------------------------------------------------------------
// mediator_for
//   concept: constrains a type that can mediate events for a set
// of colleague types. Must accept re_std::any via receive() or notify().
template<typename Mediator>
concept mediator_for = requires(Mediator& _m,
                                const re_std::any& _e)
{
    { _m.notify(_e) };
};

// 10.2   colleague_of (concept)
//------------------------------------------------------------------------------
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

// 10.3   mediator_handler_for (concept)
//------------------------------------------------------------------------------
// mediator_handler_for
//   concept: constrains a callable that can handle a specific event.
template<typename Fn,
         typename Event>
concept mediator_handler_for = std::invocable<Fn, const Event&>;

// constrained_subscribe
/**
 * @brief Concept-constrained subscription to an event bus.
 *
 * @param[in,out] _bus  the event bus.
 * @param[in]     _fn   the handler.
 * @return a token that can be used to unsubscribe.
 */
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
/**
 * @brief Concept-constrained connection to a signal hub.
 *
 * @param[in,out] _hub      the signal hub.
 * @param[in]     _channel  the channel's name.
 * @param[in]     _fn       the handler.
 * @return a token for disconnection.
 */
template<typename Fn>
    requires std::invocable<Fn, const re_std::any&>
inline DSubscriptionId
constrained_connect(
    DSignalHub&      _hub,
    const DSignalId& _channel,
    Fn               _fn
)
{
    return _hub.connect(_channel,
                        std::move(_fn));
}

#endif  // D_MEDIATOR_HAS_CONCEPTS

#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER

NS_END  // djinterp

#endif  // floor, for now


#endif  // DJINTERP_PARADIGM_MEDIATOR_HPP
