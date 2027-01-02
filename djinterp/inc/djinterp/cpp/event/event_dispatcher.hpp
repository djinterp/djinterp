/*******************************************************************************
* djinterp [event]                                          event_dispatcher.hpp
*
*   The facade: the event system's one front end, and the type most callers
* name. DEventDispatcher composes a DEventRegistry - typed subscription and
* dispatch - with a DEventQueue - deferred delivery - and adds the bridge to
* the fused path: bind a handler, fire an event now or queue it for later,
* process the queue, merge subsystems, or compile a static word into a
* fused step. It succeeds the former event_handler.hpp, the facade renamed
* to free the word "handler" for the step; fire() returns the enriched
* DDispatchResult rather than a bare count. It absorbs the former
* event_handler_traits.hpp and event_handler_concepts.hpp.
*
*   In the companion note's terms: an immediate fire, delta_rho at once, is
* fire<Event>(...); the queue q in Sigma-hat* is DEventQueue; enqueueing,
* q . (e, a), a right concatenation, is queue<Event>(...); processing, the
* fold of delta_rho over q with rho read at processing time, is process and
* process_all, deferral coherent with firing (fire equals
* enqueue-then-process); the merge rho (+) rho' is merge(other); driving
* hat-h over a trace is drive(step, first, last), whose contract states the
* coherence of the fused path with the erased one for a static rho.
*
* HOW TO USE
* ----------
*   DEventDispatcher events; events.bind<DOnResize>(handler);
* events.fire<DOnResize>(640, 480) delivers now; events.queue<DOnResize>(...)
* and events.process_all() deliver later; drive(events.compile<DOnResize>(),
* first, last) runs a trace on the fused path.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. It compiles from C++11; below it, the
* header is empty.
*
*
* requires:  C++11 <--> C++26
* path:      /inc/djinterp/cpp/event/event_dispatcher.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.03.11
*                                                            revised: 2027.01.01
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  INTERNAL QUEUE SUPPORT
    ----------------------
    1.  Dispatching a tuple
         1.  dispatch_tuple_impl
         2.  dispatch_tuple
    2.  The queued occurrence
         1.  DErasedEvent
2.  EVENT QUEUE
    -----------
    1.  The queue
         1.  DEventQueue
3.  EVENT DISPATCHER
    ----------------
    1.  The facade
         1.  DEventDispatcher
4.  FUSED DRIVE
    -----------
    1.  Driving a trace
         1.  DDriveResult
         2.  drive
5.  STRUCTURAL DETECTION HELPERS
    ----------------------------
    1.  Management
         1.  has_dispatcher_unbind
         2.  has_dispatcher_unbind<...>
         3.  has_dispatcher_enable
         4.  has_dispatcher_enable<...>
         5.  has_dispatcher_disable
         6.  has_dispatcher_disable<...>
         7.  has_dispatcher_is_enabled
         8.  has_dispatcher_is_enabled<...>
         9.  has_dispatcher_contains
         10. has_dispatcher_contains<...>
    2.  Counts
         1.  has_dispatcher_handler_count
         2.  has_dispatcher_handler_count<...>
         3.  has_dispatcher_enabled_count
         4.  has_dispatcher_enabled_count<...>
         5.  has_dispatcher_pending_events
         6.  has_dispatcher_pending_events<...>
    3.  The queue
         1.  has_dispatcher_process
         2.  has_dispatcher_process<...>
         3.  has_dispatcher_process_all
         4.  has_dispatcher_process_all<...>
    4.  Typed operations
         1.  dispatcher_has_bind_impl
         2.  dispatcher_has_bind_impl<...>
         3.  dispatcher_has_fire_impl
         4.  dispatcher_has_fire_impl<...>
         5.  dispatcher_has_queue_impl
         6.  dispatcher_has_queue_impl<...>
6.  EVENT DISPATCHER TRAITS
    -----------------------
    1.  Detection
         1.  event_dispatcher_traits
    2.  Typed detection
         1.  event_dispatcher_has_bind
         2.  event_dispatcher_has_fire
         3.  event_dispatcher_has_queue
7.  CONCEPT CONSTRAINTS
    -------------------
    1.  The dispatcher
         1.  is_event_dispatcher_type
         2.  event_dispatcher_type
         3.  non_event_dispatcher_type
         4.  processing_event_dispatcher_type
         5.  draining_event_dispatcher_type
    2.  Typed capabilities
         1.  event_dispatcher_bindable_to
         2.  event_dispatcher_fireable_for
         3.  event_dispatcher_queueable_for
    3.  Composite capabilities
         1.  firing_event_dispatcher_for
         2.  queueing_event_dispatcher_for
         3.  full_event_dispatcher_for
*/

#ifndef DJINTERP_EVENT_DISPATCHER_HPP
#define DJINTERP_EVENT_DISPATCHER_HPP 1

// FLOOR, FOR NOW: below C++11 this file is empty, rather than an error (README
// rule 5). The owner's ruling: compile at every level first; port to C++98
// only where something needs it.
#include "../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// std
#include <cstddef>      // std::size_t, std::ptrdiff_t
#include <functional>   // std::function
#include <memory>       // std::make_shared
#include <tuple>        // std::get, std::tuple_size
#include <type_traits>  // std::enable_if
#include <utility>      // std::forward, std::move
#include <vector>       // std::vector
// djinterp
#include "../djinterp.hpp"           // framework root
#include "../meta/type_utility.hpp"  // clean_t
#include "./event_registry.hpp"      // DEventRegistry


NS_DJINTERP


//==============================================================================
// 1.  INTERNAL QUEUE SUPPORT
//==============================================================================

NS_INTERNAL

// 1.1    Dispatching a tuple
//------------------------------------------------------------------------------
    // 1.1.1
    /**
     * @brief Unpacks a payload tuple and forwards its elements to the
     *        registry's typed dispatch.
     *
     * @param[in,out] _reg      the registry, read at the call.
     * @param[in,out] _payload  the occurrence's payload tuple.
     * @return the registry's dispatch result.
     */
    template<typename       Event,
             typename       Tuple,
             std::size_t... I>
    DDispatchResult
    dispatch_tuple_impl(
        DEventRegistry& _reg,
        Tuple&          _payload,
        index_sequence<I...>
    )
    {
        return _reg.template dispatch<Event>(std::get<I>(_payload)...);
    }

    // 1.1.2
    /**
     * @brief Dispatches an occurrence held as a payload tuple through the
     *        registry (the registry being read at call time).
     *
     * @param[in,out] _reg      the registry, read at the call.
     * @param[in,out] _payload  the occurrence's payload tuple.
     * @return the registry's dispatch result.
     */
    template<typename Event,
             typename Tuple>
    DDispatchResult
    dispatch_tuple(
        DEventRegistry& _reg,
        Tuple&          _payload
    )
    {
        return dispatch_tuple_impl<Event>(
            _reg, _payload,
            make_index_sequence<std::tuple_size<Tuple>::value>{});
    }

// 1.2    The queued occurrence
//------------------------------------------------------------------------------
    // 1.2.1
    // DErasedEvent
    //   struct: a type-erased queued occurrence. `m_type_key` records the
    // originating event type (kappa) for inspection; `m_replay` re-dispatches
    // the captured payload against whatever registry is supplied at
    // processing time.
    struct DErasedEvent
    {
        std::size_t                          m_type_key;
        std::function<void(DEventRegistry&)> m_replay;
    };

NS_END  // internal


//==============================================================================
// 2.  EVENT QUEUE
//==============================================================================

// 2.1    The queue
//------------------------------------------------------------------------------
// 2.1.1
// DEventQueue
//   class: a word of deferred occurrences (q in Sigma-hat*). enqueue appends
// an occurrence with its payload captured by value; process folds dispatch
// over a prefix of the word, reading the supplied registry at processing
// time (delivery-time binding). Occurrences enqueued re-entrantly during
// processing land after the current prefix and are deferred to a later
// process() call.
class DEventQueue
{
private:
    using queue_type = std::vector<internal::DErasedEvent>;

public:
    /**
     * @brief Constructs an empty queue.
     */
    DEventQueue()
    {}

    // enqueue (right concatenation)

    /**
     * @brief Appends an occurrence of Event, capturing its payload by value.
     *        The registry is not consulted here; binding happens at processing
     *        time.
     *
     * @param[in] _args  the payload's values, forwarded.
     */
    template<typename    Event,
             typename... Args>
    void enqueue(
        Args&&... _args
    )
    {
        using payload_t = typename event_traits<clean_t<Event>>::payload_type;

        // capture the payload by value in a shared_ptr so the replay closure
        // remains copyable (a std::function requirement) regardless of the
        // payload's own copy semantics
        auto payload_ptr = std::make_shared<payload_t>(
            std::forward<Args>(_args)...);

        internal::DErasedEvent ev;
        ev.m_type_key = internal::type_key<clean_t<Event>>();
        ev.m_replay =
            [payload_ptr](DEventRegistry& _reg)
            {
                internal::dispatch_tuple<Event>(_reg, *payload_ptr);
            };

        m_queue.push_back(std::move(ev));

        return;
    }

    // process (the deferred fold)

    /**
     * @brief Dispatches up to _max queued occurrences (0 means all currently
     *        queued) against _registry, in order, then drops the processed
     *        prefix. The registry is read here, at processing time.  The prefix
     *        to process is moved into an isolated local batch and removed from
     *        the queue *before* any replay runs, so a handler that enqueues
     *        re-entrantly during processing cannot reallocate or invalidate the
     *        occurrences currently being replayed. Such re-entrant enqueues
     *        land in the queue and are deferred to a later call.
     *
     * @param[in,out] _registry  the registry the occurrences are dispatched
     *                           against, read now.
     * @param[in]     _max       the most occurrences to process; 0 for every
     *                           one queued.
     * @return the number of occurrences processed.
     */
    std::size_t process(
        DEventRegistry& _registry,
        std::size_t     _max = 0
    )
    {
        std::size_t available = m_queue.size();
        std::size_t limit     =
            ( (_max == 0) ||
              (_max > available) )
                ? available
                : _max;

        // nothing was queued
        if (limit == 0)
        {
            return 0;
        }

        // detach the prefix from the live queue into a stable local batch
        std::vector<internal::DErasedEvent> batch;
        batch.reserve(limit);

        // move the batch out, so handlers may queue more as it runs
        for (std::size_t i = 0; i < limit; ++i)
        {
            batch.push_back(std::move(m_queue[i]));
        }

        m_queue.erase(m_queue.begin(),
                      m_queue.begin() + static_cast<std::ptrdiff_t>(limit));

        // fold over the detached batch; re-entrant enqueues mutate m_queue,
        // never this batch
        for (std::size_t i = 0; i < batch.size(); ++i)
        {
            batch[i].m_replay(_registry);
        }

        return limit;
    }

    /**
     * @brief Dispatches all currently queued occurrences against _registry.
     *
     * @param[in,out] _registry  the registry the occurrences are dispatched
     *                           against, read now.
     * @return the number of occurrences processed.
     */
    std::size_t process_all(
        DEventRegistry& _registry
    )
    {
        return process(_registry,
                       0);
    }

    // queue state

    /**
     * @brief Returns the number of occurrences currently queued.
     *
     * @return the count.
     */
    std::size_t pending() const
    {
        return m_queue.size();
    }

    /**
     * @brief Returns true if no occurrences are queued.
     *
     * @return true if no occurrence is queued.
     */
    bool empty() const
    {
        return m_queue.empty();
    }

    /**
     * @brief Discards all queued occurrences without dispatching them.
     */
    void clear()
    {
        m_queue.clear();

        return;
    }

private:
    queue_type m_queue;
};


//==============================================================================
// 3.  EVENT DISPATCHER
//==============================================================================
// The facade.

// 3.1    The facade
//------------------------------------------------------------------------------
// 3.1.1
// DEventDispatcher
//   class: the unified event front end, composing a DEventRegistry and an
// DEventQueue. Binding, masking, and queries delegate to the registry;
// deferred delivery delegates to the queue; the queue is always processed
// against this dispatcher's own registry.
class DEventDispatcher
{
public:
    /**
     * @brief Constructs a dispatcher with an empty registry and an empty queue.
     */
    DEventDispatcher()
    {}

    // binding

    /**
     * @brief Registers a handler for Event (compatibility checked at compile
     *        time by the registry).
     *
     * @param[in] _fn  the callable, forwarded.
     * @return a DHandlerId handle for later management.
     */
    template<typename Event,
             typename Callable>
    DHandlerId bind(
        Callable&& _fn
    )
    {
        return m_registry.template bind<Event>(
            std::forward<Callable>(_fn));
    }

    /**
     * @brief Removes the handler identified by _id.
     *
     * @param[in] _id  the handler's id.
     * @return true if the handler was found and removed.
     */
    bool unbind(
        DHandlerId _id
    )
    {
        return m_registry.unbind(_id);
    }

    /**
     * @brief Enables the handler identified by _id.
     *
     * @param[in] _id  the handler's id.
     * @return true if the handler was found and enabled; false where it is
     *         not found, or was enabled already.
     */
    bool enable(
        DHandlerId _id
    )
    {
        return m_registry.enable(_id);
    }

    /**
     * @brief Disables the handler identified by _id.
     *
     * @param[in] _id  the handler's id.
     * @return true if the handler was found and disabled; false where it is
     *         not found, or was disabled already.
     */
    bool disable(
        DHandlerId _id
    )
    {
        return m_registry.disable(_id);
    }

    /**
     * @brief Queries whether the handler identified by _id is enabled.
     *
     * @param[in] _id  the handler's id.
     * @return true if the handler exists and is enabled.
     */
    bool is_enabled(
        DHandlerId _id
    ) const
    {
        return m_registry.is_enabled(_id);
    }

    /**
     * @brief Queries whether the handler identified by _id exists.
     *
     * @param[in] _id  the handler's id.
     * @return true if a handler with that id exists.
     */
    bool contains(
        DHandlerId _id
    ) const
    {
        return m_registry.contains(_id);
    }

    // immediate dispatch

    /**
     * @brief Dispatches an occurrence of Event immediately against the
     *        registry.
     *
     * @param[in] _args  the payload's values, forwarded.
     * @return the enriched (count, verdict) DDispatchResult.
     */
    template<typename    Event,
             typename... Args>
    DDispatchResult fire(
        Args&&... _args
    )
    {
        return m_registry.template dispatch<Event>(
            std::forward<Args>(_args)...);
    }

    // deferred dispatch

    /**
     * @brief Enqueues an occurrence of Event for later processing (its payload
     *        captured by value).
     *
     * @param[in] _args  the payload's values, forwarded.
     */
    template<typename    Event,
             typename... Args>
    void queue(
        Args&&... _args
    )
    {
        m_queue.template enqueue<Event>(
            std::forward<Args>(_args)...);

        return;
    }

    /**
     * @brief Processes up to _max queued occurrences (0 means all) against this
     *        dispatcher's registry.
     *
     * @param[in] _max  the most occurrences to process; 0 for every one queued.
     * @return the number of occurrences processed.
     */
    std::size_t process(
        std::size_t _max = 0
    )
    {
        return m_queue.process(m_registry,
                               _max);
    }

    /**
     * @brief Processes all queued occurrences against this dispatcher's
     *        registry.
     *
     * @return the number of occurrences processed.
     */
    std::size_t process_all()
    {
        return m_queue.process_all(m_registry);
    }

    // run and stage

    /**
     * @brief Runs a homogeneous trace of Event occurrences immediately (the
     *        outer fold). See DEventRegistry::run.
     *
     * @param[in] _first  the trace's first occurrence.
     * @param[in] _last   the trace's end.
     * @return the trace's occurrences, the handlers they invoked and how
     *         many a handler consumed, as a DRunResult.
     */
    template<typename Event,
             typename InputIt>
    DRunResult run(
        InputIt _first,
        InputIt _last
    )
    {
        return m_registry.template run<Event>(_first, _last);
    }

    /**
     * @brief Stages the static effective word for Event into a single closed
     *        DFusedStep (the staging operation). See DEventRegistry::compile.
     *
     * @return the fused step, independent of later edits to the registry.
     */
    template<typename Event>
    DFusedStep<Event> compile() const
    {
        return m_registry.template compile<Event>();
    }

    // merge

    /**
     * @brief Merges _other's registry into this one by pointwise concatenation.
     *
     * @param[in] _other  the other table, registry or dispatcher, unchanged.
     * @return the number of handlers merged in.
     */
    std::size_t merge(
        const DEventDispatcher& _other
    )
    {
        return m_registry.merge(_other.m_registry);
    }

    // typed queries

    /**
     * @brief Returns the number of handlers for a specific event type.
     *
     * @return the count.
     */
    template<typename Event>
    std::size_t handler_count_for() const
    {
        return m_registry.template handler_count_for<Event>();
    }

    /**
     * @brief Returns true if any handler is registered for the given event
     *        type.
     *
     * @return true if a handler is registered for Event.
     */
    template<typename Event>
    bool has_handlers_for() const
    {
        return m_registry.template has_handlers_for<Event>();
    }

    // aggregate queries

    /**
     * @brief Returns the total number of registered handlers.
     *
     * @return the count.
     */
    std::size_t handler_count() const
    {
        return m_registry.handler_count();
    }

    /**
     * @brief Returns the number of enabled handlers.
     *
     * @return the count.
     */
    std::size_t enabled_count() const
    {
        return m_registry.enabled_count();
    }

    /**
     * @brief Returns the number of occurrences currently queued.
     *
     * @return the count.
     */
    std::size_t pending_events() const
    {
        return m_queue.pending();
    }

    // component access

    /**
     * @brief Returns a reference to the underlying DEventRegistry.
     *
     * @return the registry.
     */
    DEventRegistry& registry()
    {
        return m_registry;
    }

    /**
     * @brief Returns a const reference to the underlying DEventRegistry.
     *
     * @return the registry.
     */
    const DEventRegistry& registry() const
    {
        return m_registry;
    }

    /**
     * @brief Returns a reference to the underlying DEventQueue.
     *
     * @return the queue.
     */
    DEventQueue& events()
    {
        return m_queue;
    }

    /**
     * @brief Returns a const reference to the underlying DEventQueue.
     *
     * @return the queue.
     */
    const DEventQueue& events() const
    {
        return m_queue;
    }

    /**
     * @brief Returns a reference to the underlying DEventTable.
     *
     * @return the table.
     */
    DEventTable& table()
    {
        return m_registry.table();
    }

    /**
     * @brief Returns a const reference to the underlying DEventTable.
     *
     * @return the table.
     */
    const DEventTable& table() const
    {
        return m_registry.table();
    }

private:
    DEventRegistry m_registry;
    DEventQueue    m_queue;
};


//==============================================================================
// 4.  FUSED DRIVE
//==============================================================================
// The fused path's outer fold.

// 4.1    Driving a trace
//------------------------------------------------------------------------------
// 4.1.1
// DDriveResult
//   struct: aggregate result of driving a trace through a fused step. The
// fused path is deliberately not instrumented per handler (that is the
// erased dispatch's role); only occurrence and consume counts are reported.
struct DDriveResult
{
    std::size_t m_occurrences;
    std::size_t m_consumed_count;
};

// 4.1.2
/**
 * @brief Runs a homogeneous trace through a precompiled DFusedStep as one
 *        loop, the fused path's outer fold. Each element of [_first, _last)
 *        must be the event's payload tuple, or convertible to it; it is
 *        copied per occurrence.
 *
 *        The coherence law: for a registry rho held fixed - no bind,
 *        unbind, enable or disable between the snapshot and the runs - the
 *        fused and erased paths agree. With step = dispatcher.compile<E>(),
 *        drive(step, first, last) and run<E>(first, last) report the same
 *        m_occurrences and the same m_consumed_count, with identical handler
 *        side effects in identical order: the operational form of the
 *        fused/erased coherence proposition, and the contract any fused
 *        build must keep.
 *
 * @param[in] _step   the fused step.
 * @param[in] _first  the trace's first occurrence.
 * @param[in] _last   the trace's end.
 * @return the occurrences driven and how many a handler consumed.
 */
template<typename Event,
         typename InputIt>
DDriveResult
drive(
    const DFusedStep<Event>& _step,
    InputIt                  _first,
    InputIt                  _last
)
{
    using payload_t = typename DFusedStep<Event>::payload_type;

    DDriveResult agg;
    agg.m_occurrences    = 0;
    agg.m_consumed_count = 0;

    for (; _first != _last; ++_first)
    {
        payload_t payload(*_first);
        DVerdict  outcome = _step.run_one(payload);

        ++agg.m_occurrences;

        // count the occurrences a handler consumed
        if (consumed(outcome))
        {
            ++agg.m_consumed_count;
        }
    }

    return agg;
}


//==============================================================================
// 5.  STRUCTURAL DETECTION HELPERS
//==============================================================================
// This section and the next: with D_CFG_EVENT_TRAIT_DETECTORS 1.

#if (D_INTERNAL_EVENT_TRAIT_DETECTORS == 1)

NS_INTERNAL

// 5.1    Management
//------------------------------------------------------------------------------
    // 5.1.1
    // has_dispatcher_unbind
    //   trait: detects unbind(DHandlerId) returning bool.
    template<typename Dispatcher,
             typename = void>
    struct has_dispatcher_unbind
    {
        static constexpr bool value = false;
    };

    // 5.1.2
    // has_dispatcher_unbind<...>
    //   trait: the case where the dispatcher has the operation.
    template<typename Dispatcher>
    struct has_dispatcher_unbind<Dispatcher,
        typename std::enable_if<
            std::is_same<
                decltype(std::declval<Dispatcher&>().unbind(
                    std::declval<DHandlerId>())),
                bool
            >::value
        >::type>
    {
        static constexpr bool value = true;
    };

    // 5.1.3
    // has_dispatcher_enable
    //   trait: detects enable(DHandlerId) returning bool.
    template<typename Dispatcher,
             typename = void>
    struct has_dispatcher_enable
    {
        static constexpr bool value = false;
    };

    // 5.1.4
    // has_dispatcher_enable<...>
    //   trait: the case where the dispatcher has the operation.
    template<typename Dispatcher>
    struct has_dispatcher_enable<Dispatcher,
        typename std::enable_if<
            std::is_same<
                decltype(std::declval<Dispatcher&>().enable(
                    std::declval<DHandlerId>())),
                bool
            >::value
        >::type>
    {
        static constexpr bool value = true;
    };

    // 5.1.5
    // has_dispatcher_disable
    //   trait: detects disable(DHandlerId) returning bool.
    template<typename Dispatcher,
             typename = void>
    struct has_dispatcher_disable
    {
        static constexpr bool value = false;
    };

    // 5.1.6
    // has_dispatcher_disable<...>
    //   trait: the case where the dispatcher has the operation.
    template<typename Dispatcher>
    struct has_dispatcher_disable<Dispatcher,
        typename std::enable_if<
            std::is_same<
                decltype(std::declval<Dispatcher&>().disable(
                    std::declval<DHandlerId>())),
                bool
            >::value
        >::type>
    {
        static constexpr bool value = true;
    };

    // 5.1.7
    // has_dispatcher_is_enabled
    //   trait: detects is_enabled(DHandlerId) const returning bool.
    template<typename Dispatcher,
             typename = void>
    struct has_dispatcher_is_enabled
    {
        static constexpr bool value = false;
    };

    // 5.1.8
    // has_dispatcher_is_enabled<...>
    //   trait: the case where the dispatcher has the operation.
    template<typename Dispatcher>
    struct has_dispatcher_is_enabled<Dispatcher,
        typename std::enable_if<
            std::is_same<
                decltype(std::declval<const Dispatcher&>().is_enabled(
                    std::declval<DHandlerId>())),
                bool
            >::value
        >::type>
    {
        static constexpr bool value = true;
    };

    // 5.1.9
    // has_dispatcher_contains
    //   trait: detects contains(DHandlerId) const returning bool.
    template<typename Dispatcher,
             typename = void>
    struct has_dispatcher_contains
    {
        static constexpr bool value = false;
    };

    // 5.1.10
    // has_dispatcher_contains<...>
    //   trait: the case where the dispatcher has the operation.
    template<typename Dispatcher>
    struct has_dispatcher_contains<Dispatcher,
        typename std::enable_if<
            std::is_same<
                decltype(std::declval<const Dispatcher&>().contains(
                    std::declval<DHandlerId>())),
                bool
            >::value
        >::type>
    {
        static constexpr bool value = true;
    };

// 5.2    Counts
//------------------------------------------------------------------------------
    // 5.2.1
    // has_dispatcher_handler_count
    //   trait: detects handler_count() const returning size_t.
    template<typename Dispatcher,
             typename = void>
    struct has_dispatcher_handler_count
    {
        static constexpr bool value = false;
    };

    // 5.2.2
    // has_dispatcher_handler_count<...>
    //   trait: the case where the dispatcher has the operation.
    template<typename Dispatcher>
    struct has_dispatcher_handler_count<Dispatcher,
        typename std::enable_if<
            std::is_same<
                decltype(std::declval<const Dispatcher&>().handler_count()),
                std::size_t
            >::value
        >::type>
    {
        static constexpr bool value = true;
    };

    // 5.2.3
    // has_dispatcher_enabled_count
    //   trait: detects enabled_count() const returning size_t.
    template<typename Dispatcher,
             typename = void>
    struct has_dispatcher_enabled_count
    {
        static constexpr bool value = false;
    };

    // 5.2.4
    // has_dispatcher_enabled_count<...>
    //   trait: the case where the dispatcher has the operation.
    template<typename Dispatcher>
    struct has_dispatcher_enabled_count<Dispatcher,
        typename std::enable_if<
            std::is_same<
                decltype(std::declval<const Dispatcher&>().enabled_count()),
                std::size_t
            >::value
        >::type>
    {
        static constexpr bool value = true;
    };

    // 5.2.5
    // has_dispatcher_pending_events
    //   trait: detects pending_events() const returning size_t.
    template<typename Dispatcher,
             typename = void>
    struct has_dispatcher_pending_events
    {
        static constexpr bool value = false;
    };

    // 5.2.6
    // has_dispatcher_pending_events<...>
    //   trait: the case where the dispatcher has the operation.
    template<typename Dispatcher>
    struct has_dispatcher_pending_events<Dispatcher,
        typename std::enable_if<
            std::is_same<
                decltype(std::declval<const Dispatcher&>().pending_events()),
                std::size_t
            >::value
        >::type>
    {
        static constexpr bool value = true;
    };

// 5.3    The queue
//------------------------------------------------------------------------------
    // 5.3.1
    // has_dispatcher_process
    //   trait: detects process(size_t) returning size_t.
    template<typename Dispatcher,
             typename = void>
    struct has_dispatcher_process
    {
        static constexpr bool value = false;
    };

    // 5.3.2
    // has_dispatcher_process<...>
    //   trait: the case where the dispatcher has the operation.
    template<typename Dispatcher>
    struct has_dispatcher_process<Dispatcher,
        typename std::enable_if<
            std::is_same<
                decltype(std::declval<Dispatcher&>().process(
                    std::declval<std::size_t>())),
                std::size_t
            >::value
        >::type>
    {
        static constexpr bool value = true;
    };

    // 5.3.3
    // has_dispatcher_process_all
    //   trait: detects process_all() returning size_t.
    template<typename Dispatcher,
             typename = void>
    struct has_dispatcher_process_all
    {
        static constexpr bool value = false;
    };

    // 5.3.4
    // has_dispatcher_process_all<...>
    //   trait: the case where the dispatcher has the operation.
    template<typename Dispatcher>
    struct has_dispatcher_process_all<Dispatcher,
        typename std::enable_if<
            std::is_same<
                decltype(std::declval<Dispatcher&>().process_all()),
                std::size_t
            >::value
        >::type>
    {
        static constexpr bool value = true;
    };

// 5.4    Typed operations
//------------------------------------------------------------------------------
    // 5.4.1
    // dispatcher_has_bind_impl
    //   trait: detects bind<Event>(callable) returning DHandlerId.
    template<typename Dispatcher,
             typename Event,
             typename Callable,
             typename = void>
    struct dispatcher_has_bind_impl
    {
        static constexpr bool value = false;
    };

    // 5.4.2
    // dispatcher_has_bind_impl<...>
    //   trait: the case where the dispatcher has the operation.
    template<typename Dispatcher,
             typename Event,
             typename Callable>
    struct dispatcher_has_bind_impl<Dispatcher, Event, Callable,
        typename std::enable_if<
            std::is_same<
                decltype(std::declval<Dispatcher&>().template bind<Event>(
                    std::declval<Callable>())),
                DHandlerId
            >::value
        >::type>
    {
        static constexpr bool value = true;
    };

    // 5.4.3
    // dispatcher_has_fire_impl
    //   trait: detects fire<Event>(args...) returning DDispatchResult.
    template<typename    Dispatcher,
             typename    Event,
             typename    Void,
             typename... Args>
    struct dispatcher_has_fire_impl
    {
        static constexpr bool value = false;
    };

    // 5.4.4
    // dispatcher_has_fire_impl<...>
    //   trait: the case where the dispatcher has the operation.
    template<typename    Dispatcher,
             typename    Event,
             typename... Args>
    struct dispatcher_has_fire_impl<Dispatcher, Event,
        typename std::enable_if<
            std::is_same<
                decltype(std::declval<Dispatcher&>().template fire<Event>(
                    std::declval<Args>()...)),
                DDispatchResult
            >::value
        >::type,
        Args...>
    {
        static constexpr bool value = true;
    };

    // 5.4.5
    // dispatcher_has_queue_impl
    //   trait: detects queue<Event>(args...) as a well-formed expression.
    template<typename    Dispatcher,
             typename    Event,
             typename    Void,
             typename... Args>
    struct dispatcher_has_queue_impl
    {
        static constexpr bool value = false;
    };

    // 5.4.6
    // dispatcher_has_queue_impl<...>
    //   trait: the case where the dispatcher has the operation.
    template<typename    Dispatcher,
             typename    Event,
             typename... Args>
    struct dispatcher_has_queue_impl<Dispatcher, Event,
        decltype(static_cast<void>(
            std::declval<Dispatcher&>().template queue<Event>(
                std::declval<Args>()...)
        )),
        Args...>
    {
        static constexpr bool value = true;
    };

NS_END  // internal


//==============================================================================
// 6.  EVENT DISPATCHER TRAITS
//==============================================================================

// 6.1    Detection
//------------------------------------------------------------------------------
// 6.1.1
// event_dispatcher_traits
//   trait: compile-time structural detection for types that satisfy the
// event dispatcher facade interface. Validates the management, count, and
// queue operations expected of a dispatcher.
//
// note: structural check only; semantic contracts are not verified.
template<typename Dispatcher>
struct event_dispatcher_traits
{
    // management detection

    // has_unbind
    //   constant: true if unbind(DHandlerId) -> bool.
    static constexpr bool has_unbind =
        internal::has_dispatcher_unbind<clean_t<Dispatcher>>::value;

    // has_enable
    //   constant: true if enable(DHandlerId) -> bool.
    static constexpr bool has_enable =
        internal::has_dispatcher_enable<clean_t<Dispatcher>>::value;

    // has_disable
    //   constant: true if disable(DHandlerId) -> bool.
    static constexpr bool has_disable =
        internal::has_dispatcher_disable<clean_t<Dispatcher>>::value;

    // has_is_enabled
    //   constant: true if is_enabled(DHandlerId) const -> bool.
    static constexpr bool has_is_enabled =
        internal::has_dispatcher_is_enabled<clean_t<Dispatcher>>::value;

    // has_contains
    //   constant: true if contains(DHandlerId) const -> bool.
    static constexpr bool has_contains =
        internal::has_dispatcher_contains<clean_t<Dispatcher>>::value;

    // count detection

    // has_handler_count
    //   constant: true if handler_count() const -> size_t.
    static constexpr bool has_handler_count =
        internal::has_dispatcher_handler_count<clean_t<Dispatcher>>::value;

    // has_enabled_count
    //   constant: true if enabled_count() const -> size_t.
    static constexpr bool has_enabled_count =
        internal::has_dispatcher_enabled_count<clean_t<Dispatcher>>::value;

    // has_pending_events
    //   constant: true if pending_events() const -> size_t.
    static constexpr bool has_pending_events =
        internal::has_dispatcher_pending_events<clean_t<Dispatcher>>::value;

    // queue detection

    // has_process
    //   constant: true if process(size_t) -> size_t.
    static constexpr bool has_process =
        internal::has_dispatcher_process<clean_t<Dispatcher>>::value;

    // has_process_all
    //   constant: true if process_all() -> size_t.
    static constexpr bool has_process_all =
        internal::has_dispatcher_process_all<clean_t<Dispatcher>>::value;

    // composite detection

    // is_event_dispatcher
    //   constant: true if Dispatcher provides the full facade interface.
    static constexpr bool is_event_dispatcher =
        ( (has_unbind)          &&
          (has_enable)          &&
          (has_disable)         &&
          (has_is_enabled)      &&
          (has_contains)        &&
          (has_handler_count)   &&
          (has_enabled_count)   &&
          (has_pending_events)  &&
          (has_process)         &&
          (has_process_all) );
};

// typed dispatcher detection (exposed for use in concepts and static_assert)

// 6.2    Typed detection
//------------------------------------------------------------------------------
// 6.2.1
// event_dispatcher_has_bind
//   trait: true if Dispatcher exposes bind<Event>(Callable) -> DHandlerId.
template<typename Dispatcher,
         typename Event,
         typename Callable>
struct event_dispatcher_has_bind
{
    static constexpr bool value =
        internal::dispatcher_has_bind_impl<
            clean_t<Dispatcher>, Event, Callable>::value;
};

// 6.2.2
// event_dispatcher_has_fire
//   trait: true if Dispatcher exposes fire<Event>(Args...) ->
// DDispatchResult.
template<typename    Dispatcher,
         typename    Event,
         typename... Args>
struct event_dispatcher_has_fire
{
    static constexpr bool value =
        internal::dispatcher_has_fire_impl<
            clean_t<Dispatcher>, Event, void, Args...>::value;
};

// 6.2.3
// event_dispatcher_has_queue
//   trait: true if Dispatcher exposes queue<Event>(Args...) as a
// well-formed expression.
template<typename    Dispatcher,
         typename    Event,
         typename... Args>
struct event_dispatcher_has_queue
{
    static constexpr bool value =
        internal::dispatcher_has_queue_impl<
            clean_t<Dispatcher>, Event, void, Args...>::value;
};

#endif  // D_INTERNAL_EVENT_TRAIT_DETECTORS == 1


//==============================================================================
// 7.  CONCEPT CONSTRAINTS
//==============================================================================
// From C++20, where concepts compile, with D_CFG_EVENT_USE_CONCEPTS 1 and the
// traits of section 6.

#if ( (D_INTERNAL_EVENT_USE_CONCEPTS == 1) &&                                 \
      (D_INTERNAL_EVENT_TRAIT_DETECTORS == 1) )

// 7.1    The dispatcher
//------------------------------------------------------------------------------
// 7.1.1
// is_event_dispatcher_type
//   concept: constrains types satisfying the event dispatcher facade
// structural requirements.
template<typename Dispatcher>
concept is_event_dispatcher_type =
    event_dispatcher_traits<clean_t<Dispatcher>>::is_event_dispatcher;

// 7.1.2
// event_dispatcher_type
//   concept: readable spelling of is_event_dispatcher_type.
template<typename Type>
concept event_dispatcher_type =
    is_event_dispatcher_type<clean_t<Type>>;

// 7.1.3
// non_event_dispatcher_type
//   concept: constrains types that are not event dispatchers.
template<typename Type>
concept non_event_dispatcher_type =
    !event_dispatcher_type<Type>;

// 7.1.4
// processing_event_dispatcher_type
//   concept: constrains dispatchers exposing process(size_t).
template<typename Type>
concept processing_event_dispatcher_type =
    ( (event_dispatcher_type<Type>) &&
      (event_dispatcher_traits<clean_t<Type>>::has_process) );

// 7.1.5
// draining_event_dispatcher_type
//   concept: constrains dispatchers exposing process_all().
template<typename Type>
concept draining_event_dispatcher_type =
    ( (event_dispatcher_type<Type>) &&
      (event_dispatcher_traits<clean_t<Type>>::has_process_all) );

// 7.2    Typed capabilities
//------------------------------------------------------------------------------
// 7.2.1
// event_dispatcher_bindable_to
//   concept: constrains (dispatcher, callable, event) triples where the
// callable is a valid handler for the event and the dispatcher can bind it.
template<typename Dispatcher,
         typename Callable,
         typename Event>
concept event_dispatcher_bindable_to =
    event_dispatcher_type<Dispatcher> &&
    handler_for<Callable, Event> &&
    event_dispatcher_has_bind<clean_t<Dispatcher>, Event, Callable>::value;

// 7.2.2
// event_dispatcher_fireable_for
//   concept: constrains (dispatcher, event, args...) where the dispatcher
// can fire the event with those arguments.
template<typename    Dispatcher,
         typename    Event,
         typename... Args>
concept event_dispatcher_fireable_for =
    ( (event_dispatcher_type<Dispatcher>)  &&
      (is_event<clean_t<Event>>)           &&
      (event_dispatcher_has_fire<clean_t<Dispatcher>, Event, Args...>::value) );

// 7.2.3
// event_dispatcher_queueable_for
//   concept: constrains (dispatcher, event, args...) where the dispatcher
// can queue the event with those arguments.
template<typename    Dispatcher,
         typename    Event,
         typename... Args>
concept event_dispatcher_queueable_for =
    event_dispatcher_type<Dispatcher> &&
    is_event<clean_t<Event>> &&
    event_dispatcher_has_queue<clean_t<Dispatcher>, Event, Args...>::value;

// 7.3    Composite capabilities
//------------------------------------------------------------------------------
// 7.3.1
// firing_event_dispatcher_for
//   concept: a dispatcher that can both bind a handler for Event and fire
// that event with Args.
template<typename    Dispatcher,
         typename    Callable,
         typename    Event,
         typename... Args>
concept firing_event_dispatcher_for =
    ( (event_dispatcher_bindable_to<Dispatcher, Callable, Event>) &&
      (event_dispatcher_fireable_for<Dispatcher, Event, Args...>) );

// 7.3.2
// queueing_event_dispatcher_for
//   concept: a dispatcher that can both bind a handler for Event and queue
// that event with Args.
template<typename    Dispatcher,
         typename    Callable,
         typename    Event,
         typename... Args>
concept queueing_event_dispatcher_for =
    ( (event_dispatcher_bindable_to<Dispatcher, Callable, Event>) &&
      (event_dispatcher_queueable_for<Dispatcher, Event, Args...>) );

// 7.3.3
// full_event_dispatcher_for
//   concept: a dispatcher that can bind a handler for Event and both fire
// and queue that event with Args.
template<typename    Dispatcher,
         typename    Callable,
         typename    Event,
         typename... Args>
concept full_event_dispatcher_for =
    ( (event_dispatcher_bindable_to<Dispatcher, Callable, Event>)  &&
      (event_dispatcher_fireable_for<Dispatcher, Event, Args...>)  &&
      (event_dispatcher_queueable_for<Dispatcher, Event, Args...>) );

#endif  // D_INTERNAL_EVENT_USE_CONCEPTS && D_INTERNAL_EVENT_TRAIT_DETECTORS

NS_END  // djinterp

#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER


#endif  // DJINTERP_EVENT_DISPATCHER_HPP
