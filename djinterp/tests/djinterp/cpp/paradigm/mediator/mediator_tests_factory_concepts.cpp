/*******************************************************************************
* djinterp [paradigm]                        mediator_tests_factory_concepts.cpp
*
*
* requires:  C++20
* path:      /tests/djinterp/cpp/paradigm/mediator/mediator_tests_factory_concepts.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.07.10
*                                                            revised: 2026.12.30
*******************************************************************************/
// djinterp [test] : mediator_tests_factory_concepts.cpp
//   Two dialect-gated layers.  The convenience factories (section 9, C++14+):
// make_event_bus, make_signal_hub, subscribe_many, unsubscribe_all - bodies
// guarded by D_ENV_LANG_IS_CPP14_OR_HIGHER.  The concept-constrained interfaces
// (section 10, C++20+): mediator_for, colleague_of, mediator_handler_for,
// constrained_subscribe, constrained_connect - bodies guarded by
// D_MEDIATOR_HAS_CONCEPTS.  Each guarded body reduces to a vacuous pass on a
// dialect that lacks the feature, so every predicate is declared and defined at
// all supported language levels and the spec always links.

// std
#include <type_traits>  // std::is_same
#include <vector>       // std::vector
// djinterp
#include "../../../../../inc/djinterp/cpp/djinterp.hpp"  // framework root
#include "mediator_tests.hpp"  // the suite's declarations
// re_std
#include "../../../../../inc/re_std/cpp/any/any.hpp"  // re_std::any


NS_DJINTERP
NS_TESTING

#if D_MEDIATOR_HAS_CONCEPTS
namespace
{
    // probe_med / probe_colleague : a minimal mediator/colleague pair that
    // satisfies colleague_of - set_mediator(probe_med*) plus a single-argument
    // on_event(const any&).
    struct probe_med
    {
    };

    struct probe_colleague
    {
        // set_mediator
        //   method: there to be found by the concept.
        void set_mediator(
            probe_med*
        )
        {
            return;
        }

        // on_event
        //   method: there to be found by the concept.
        void on_event(
            const re_std::any&
        )
        {
            return;
        }
    };

    // ping_handler / int_handler : callables used to drive
    // mediator_handler_for both true and false.
    struct ping_handler
    {
        // operator()
        //   method: takes a ping, and does nothing.
        void operator()(
            const ping&
        ) const
        {
            return;
        }
    };

    struct int_handler
    {
        // operator()
        //   method: takes an int, and does nothing.
        void operator()(
            int
        ) const
        {
            return;
        }
    };
}
#endif

/*
tests_make_event_bus
  Verifies make_event_bus yields a working DEventBus.
  Tests the following:
  - the factory's result type is DEventBus
  - the returned bus subscribes and publishes normally
*/
bool
tests_make_event_bus()
{
#if D_ENV_LANG_IS_CPP14_OR_HIGHER
    auto bus = make_event_bus();

    D_STATIC_ASSERT((std::is_same<decltype(bus), DEventBus>::value),
                    "make_event_bus returns event_bus");

    int seen = 0;
    bus.subscribe<ping>([&](const ping& _e)
                        {
                            seen = _e.m_n;
                        });
    bus.publish(ping{ 21 });

    return (seen == 21);
#else
    return true;
#endif
}

/*
tests_make_signal_hub
  Verifies make_signal_hub yields a working DSignalHub.
  Tests the following:
  - the factory's result type is DSignalHub
  - the returned hub connects and emits normally
*/
bool
tests_make_signal_hub()
{
#if D_ENV_LANG_IS_CPP14_OR_HIGHER
    auto hub = make_signal_hub();

    D_STATIC_ASSERT((std::is_same<decltype(hub), DSignalHub>::value),
                    "make_signal_hub returns signal_hub");

    int seen = 0;
    hub.connect(DSignalId("chan"),
                [&](const re_std::any& _e)
                {
                    seen = _e.get<int>();
                });
    hub.emit("chan",
             re_std::any(21));

    return (seen == 21);
#else
    return true;
#endif
}

/*
tests_subscribe_many
  Verifies subscribe_many registers a batch of handlers and returns a token
  per handler.
  Tests the following:
  - the returned vector has one token per supplied handler
  - handler_count_for reflects the batch size
  - a single publish fires every handler in the batch
*/
bool
tests_subscribe_many()
{
#if D_ENV_LANG_IS_CPP14_OR_HIGHER
    DEventBus bus;
    int       total = 0;

    std::vector<DSubscriptionId> tokens =
        subscribe_many<ping>(bus,
                             [&](const ping& _e)
                             {
                                 total += _e.m_n;
                             },
                             [&](const ping& _e)
                             {
                                 total += _e.m_n;
                             },
                             [&](const ping& _e)
                             {
                                 total += _e.m_n;
                             });

    bool ok = true;

    ok = ( (ok) &&
           (tokens.size() == 3) );
    ok = ( (ok) &&
           (bus.handler_count_for<ping>() == 3) );

    bus.publish(ping{ 10 });
    ok = ( (ok) &&
           (total == 30) );

    return ok;
#else
    return true;
#endif
}

/*
tests_unsubscribe_all
  Verifies unsubscribe_all removes a whole batch of tokens.
  Tests the following:
  - handler_count is zero after unsubscribing the returned batch
  - a subsequent publish fires nothing
*/
bool
tests_unsubscribe_all()
{
#if D_ENV_LANG_IS_CPP14_OR_HIGHER
    DEventBus bus;
    int       total = 0;

    std::vector<DSubscriptionId> tokens = subscribe_many<ping>(bus,
                                                               [&](const ping&)
                                                               {
                                                                   ++total;
                                                               },
                                                               [&](const ping&)
                                                               {
                                                                   ++total;
                                                               });

    unsubscribe_all(bus,
                    tokens);

    bool ok = (bus.handler_count() == 0);

    bus.publish(ping{ 1 });
    ok = ( (ok) &&
           (total == 0) );

    return ok;
#else
    return true;
#endif
}

/*
tests_mediator_for
  Verifies the mediator_for concept (a notify(const any&) surface).
  Tests the following:
  - satisfied by DEventBus (has notify)
  - not satisfied by int
  - not satisfied by DConcreteMediator, which exposes receive() rather than
    notify() (edge case)
*/
bool
tests_mediator_for()
{
#if D_MEDIATOR_HAS_CONCEPTS
    D_STATIC_ASSERT(mediator_for<DEventBus>,
                    "event_bus mediates");
    D_STATIC_ASSERT(!mediator_for<int>,
                    "int does not");
    D_STATIC_ASSERT(!mediator_for<DConcreteMediator>,
                    "receive() != notify()");

    bool ok = true;

    ok = ( (ok) &&
           ( mediator_for<DEventBus>) );
    ok = ( (ok) &&
           (!mediator_for<int>) );
    ok = ( (ok) &&
           (!mediator_for<DConcreteMediator>) );

    return ok;
#else
    return true;
#endif
}

/*
tests_colleague_of
  Verifies the colleague_of concept (set_mediator + single-arg on_event).
  Tests the following:
  - satisfied by a matching mediator/colleague pair
  - not satisfied by an unrelated type (int)
*/
bool
tests_colleague_of()
{
#if D_MEDIATOR_HAS_CONCEPTS
    D_STATIC_ASSERT((colleague_of<probe_colleague, probe_med>),
                    "matching pair");
    D_STATIC_ASSERT((!colleague_of<int, probe_med>),
                    "int is not one");

    bool ok = true;

    ok = ( (ok) &&
           ( colleague_of<probe_colleague, probe_med>) );
    ok = ( (ok) &&
           (!colleague_of<int, probe_med>) );

    return ok;
#else
    return true;
#endif
}

/*
tests_handler_for
  Verifies the mediator_handler_for concept (invocability with const _Event&).
  Tests the following:
  - satisfied when the callable accepts the event type
  - not satisfied when the callable's parameter is incompatible
  - not satisfied when invoked against an unrelated event type
*/
bool
tests_handler_for()
{
#if D_MEDIATOR_HAS_CONCEPTS
    D_STATIC_ASSERT((mediator_handler_for<ping_handler, ping>),
                    "ping handler for ping");
    D_STATIC_ASSERT((!mediator_handler_for<int_handler, ping>),
                    "int handler not for ping");
    D_STATIC_ASSERT((!mediator_handler_for<ping_handler, pong>),
                    "ping handler not for pong");

    bool ok = true;

    ok = ( (ok) &&
           ( mediator_handler_for<ping_handler, ping>) );
    ok = ( (ok) &&
           (!mediator_handler_for<int_handler, ping>) );
    ok = ( (ok) &&
           (!mediator_handler_for<ping_handler, pong>) );

    return ok;
#else
    return true;
#endif
}

/*
tests_constrained_subscribe
  Verifies constrained_subscribe subscribes a concept-satisfying handler.
  Tests the following:
  - the returned handler fires on publish of the constrained event type
*/
bool
tests_constrained_subscribe()
{
#if D_MEDIATOR_HAS_CONCEPTS
    DEventBus bus;
    int       seen = 0;

    constrained_subscribe<ping>(bus,
                                [&](const ping& _e)
                                {
                                    seen = _e.m_n;
                                });

    bus.publish(ping{ 44 });

    return (seen == 44);
#else
    return true;
#endif
}

/*
tests_constrained_connect
  Verifies constrained_connect connects a concept-satisfying handler.
  Tests the following:
  - the returned handler fires on emit of the connected channel
*/
bool
tests_constrained_connect()
{
#if D_MEDIATOR_HAS_CONCEPTS
    DSignalHub hub;
    int        seen = 0;

    constrained_connect(hub,
                        "chan",
                        [&](const re_std::any& _e)
                        {
                            seen = _e.get<int>();
                        });

    hub.emit("chan",
             re_std::any(44));

    return (seen == 44);
#else
    return true;
#endif
}

NS_END  // testing
NS_END  // djinterp
