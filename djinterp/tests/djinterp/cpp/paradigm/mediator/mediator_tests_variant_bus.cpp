/*******************************************************************************
* djinterp [paradigm]                             mediator_tests_variant_bus.cpp
*
*
* requires:  C++20
* path:      /tests/djinterp/cpp/paradigm/mediator/mediator_tests_variant_bus.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.07.10
*                                                            revised: 2027.01.01
*******************************************************************************/
// djinterp [test] : mediator_tests_variant_bus.cpp
//   The closed-set DVariantEventBus (section 5, C++17+).  DVariantEventBus
// only exists when std::variant is available, so each predicate's body is
// guarded by D_MEDIATOR_HAS_VARIANT and reduces to a vacuous pass on older
// dialects; the declarations remain unconditional so the spec always links.

// std
#include <memory>  // std::make_unique
#include <vector>  // std::vector
// djinterp
#include "mediator_tests.hpp"  // the suite's declarations


NS_DJINTERP
NS_TESTING

#if D_MEDIATOR_HAS_VARIANT
namespace
{
    // dual_visitor : a visit target callable with each alternative, tallying
    // per-type into caller-owned counters.  Copyable (it holds references), so
    // it survives being captured by value inside subscribe_all.
    struct dual_visitor
    {
        int* m_pings;
        int* m_pongs;

        // operator()
        //   method: counts the ping.
        void operator()(
            const ping&
        ) const
        {
            ++(*m_pings);

            return;
        }

        // operator()
        //   method: counts the pong.
        void operator()(
            const pong&
        ) const
        {
            ++(*m_pongs);

            return;
        }
    };
}
#endif

/*
tests_variant_bus_subscribe_publish
  Verifies a single-type subscription fires only for its alternative.
  Tests the following:
  - a ping handler fires when a ping is published
  - the same handler stays silent when a pong is published
*/
bool
tests_variant_bus_subscribe_publish()
{
#if D_MEDIATOR_HAS_VARIANT
    DVariantEventBus<ping, pong> bus;
    int                           seen = 0;

    bus.subscribe<ping>([&](const ping& _e)
                        {
                            seen += _e.m_n;
                        });

    bus.publish(ping{ 4 });
    bool ok = (seen == 4);

    bus.publish(pong{ 9 });         // different alternative: no fire
    ok = ( (ok) &&
           (seen == 4) );

    return ok;
#else
    return true;
#endif
}

/*
tests_variant_bus_multiple_types
  Verifies independent per-type handlers each fire for their own alternative.
  Tests the following:
  - publishing ping fires only the ping handler
  - publishing pong fires only the pong handler
*/
bool
tests_variant_bus_multiple_types()
{
#if D_MEDIATOR_HAS_VARIANT
    DVariantEventBus<ping, pong> bus;
    int                           pings = 0;
    int                           pongs = 0;

    bus.subscribe<ping>([&](const ping&)
                        {
                            ++pings;
                        });
    bus.subscribe<pong>([&](const pong&)
                        {
                            ++pongs;
                        });

    bus.publish(ping{ 0 });
    bus.publish(pong{ 0 });
    bus.publish(pong{ 0 });

    bool ok = true;

    ok = ( (ok) &&
           (pings == 1) );
    ok = ( (ok) &&
           (pongs == 2) );

    return ok;
#else
    return true;
#endif
}

/*
tests_variant_bus_subscribe_all
  Verifies subscribe_all delivers every alternative to a visitor handler.
  Tests the following:
  - a visitor sees ping events on its ping overload
  - the same visitor sees pong events on its pong overload
*/
bool
tests_variant_bus_subscribe_all()
{
#if D_MEDIATOR_HAS_VARIANT
    DVariantEventBus<ping, pong> bus;
    int                           pings = 0;
    int                           pongs = 0;

    bus.subscribe_all(dual_visitor{ &pings, &pongs });

    bus.publish(ping{ 0 });
    bus.publish(pong{ 0 });
    bus.publish(ping{ 0 });

    bool ok = true;

    ok = ( (ok) &&
           (pings == 2) );
    ok = ( (ok) &&
           (pongs == 1) );

    return ok;
#else
    return true;
#endif
}

/*
tests_variant_bus_unsubscribe
  Verifies unsubscribe removes the handler for a token.
  Tests the following:
  - handler_count drops after unsubscribe
  - the removed handler no longer fires
*/
bool
tests_variant_bus_unsubscribe()
{
#if D_MEDIATOR_HAS_VARIANT
    DVariantEventBus<ping, pong> bus;
    int                           seen = 0;

    DSubscriptionId tok =
        bus.subscribe<ping>([&](const ping&)
                            {
                                ++seen;
                            });

    bus.unsubscribe(tok);

    bool ok = (bus.handler_count() == 0);

    bus.publish(ping{ 0 });
    ok = ( (ok) &&
           (seen == 0) );

    return ok;
#else
    return true;
#endif
}

/*
tests_variant_bus_handler_count
  Verifies handler_count reflects the number of subscriptions.
  Tests the following:
  - count rises with each subscribe (typed and visitor)
*/
bool
tests_variant_bus_handler_count()
{
#if D_MEDIATOR_HAS_VARIANT
    DVariantEventBus<ping, pong> bus;

    bool ok = (bus.handler_count() == 0);

    bus.subscribe<ping>([](const ping&)
                        {});
    ok = ( (ok) &&
           (bus.handler_count() == 1) );

    bus.subscribe<pong>([](const pong&)
                        {});
    ok = ( (ok) &&
           (bus.handler_count() == 2) );

    bus.subscribe_all([](const auto&)
                      {});
    ok = ( (ok) &&
           (bus.handler_count() == 3) );

    return ok;
#else
    return true;
#endif
}

/*
tests_variant_bus_clear
  Verifies clear removes every handler.
  Tests the following:
  - handler_count is zero after clear
  - publishing after clear invokes nothing
*/
bool
tests_variant_bus_clear()
{
#if D_MEDIATOR_HAS_VARIANT
    DVariantEventBus<ping, pong> bus;
    int                           seen = 0;

    bus.subscribe<ping>([&](const ping&)
                        {
                            ++seen;
                        });
    bus.subscribe<pong>([&](const pong&)
                        {
                            ++seen;
                        });

    bus.clear();

    bool ok = (bus.handler_count() == 0);

    bus.publish(ping{ 0 });
    ok = ( (ok) &&
           (seen == 0) );

    return ok;
#else
    return true;
#endif
}

/*
tests_variant_bus_own_state
  Verifies a handler keeps its own state from one publish to the next.
  Tests the following:
  - a mutable handler's count goes on, for one event type and for all
  - a handler that moves but does not copy may be subscribed
*/
bool
tests_variant_bus_own_state()
{
#if D_MEDIATOR_HAS_VARIANT
    DVariantEventBus<ping, pong> bus;
    std::vector<int>             one;
    std::vector<int>             all;
    int                          owned = 0;

    bus.subscribe<ping>([count = 0, &one](const ping&) mutable
                        {
                            one.push_back(++count);
                        });
    bus.subscribe_all([count = 0, &all](const auto&) mutable
                      {
                          all.push_back(++count);
                      });
    bus.subscribe<ping>([held = std::make_unique<int>(3),
                         &owned](const ping&)
                        {
                            owned += *held;
                        });

    bus.publish(ping{ 1 });
    bus.publish(pong{});
    bus.publish(ping{ 2 });

    bool ok = true;

    ok = ( (ok) &&
           (one == std::vector<int>{1, 2}) );
    ok = ( (ok) &&
           (all == std::vector<int>{1, 2, 3}) );
    ok = ( (ok) &&
           (owned == 6) );

    return ok;
#else
    return true;
#endif
}

NS_END  // testing
NS_END  // djinterp
