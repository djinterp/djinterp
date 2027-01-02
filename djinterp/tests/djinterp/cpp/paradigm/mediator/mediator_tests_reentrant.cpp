/*******************************************************************************
* djinterp [paradigm]                               mediator_tests_reentrant.cpp
*
*   Edits during a dispatch, across the dynamic mediators: a colleague,
* handler or slot that adds, removes, subscribes, unsubscribes, connects or
* disconnects while it runs. Each broadcast, publish and emit walks the list
* in force when it began, so one added meanwhile waits for the next
* dispatch, and one removed before its turn is skipped and never touched;
* a handler or slot runs from the copy, so it lives until it returns though
* it unsubscribes itself. Each editing handler reads its own captured state
* after its edit, so a build with AddressSanitizer reports any handler freed
* while it runs. The lists start full, so an addition makes them grow.
*
*
* requires:  C++20
* path:      /tests/djinterp/cpp/paradigm/mediator/mediator_tests_reentrant.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.22
*                                                            revised: 2026.12.30
*******************************************************************************/

// std
#include <functional>  // std::function
#include <string>      // std::string
#include <utility>     // std::move
#include <vector>      // std::vector
// djinterp
#include "mediator_tests.hpp"  // the suite's declarations
// re_std
#include "../../../../../inc/re_std/cpp/any/any.hpp"  // re_std::any


NS_DJINTERP
NS_TESTING

namespace
{
    // the state every editing handler captures, long enough for the heap
    const std::string g_mediator_tag = "a handler's own state, on the heap";

    // DActor
    //   fixture: a colleague that logs its number on each event and, the
    // first time, runs its edit; then it reads its own state.
    struct DActor : DColleagueBase
    {
        std::vector<int>*     m_log = nullptr;
        int                   m_number = 0;
        std::function<void()> m_edit;
        std::string           m_tag = g_mediator_tag;

        // on_event
        //   method: logs its number and makes the edit it was given, once; then
        // logs -1 where its own state did not last.
        void on_event(
            DColleagueId,
            const re_std::any&
        ) override
        {
            m_log->push_back(m_number);

            // the edit runs once
            if (m_edit)
            {
                std::function<void()> edit = std::move(m_edit);

                m_edit = nullptr;
                edit();
            }

            // its own state, read after the edit
            if (m_tag != g_mediator_tag)
            {
                m_log->push_back(-1);
            }

            return;
        }

        // say
        //   method: sends an int through the mediator.
        void say(
            int _value
        )
        {
            this->send(re_std::any(_value));

            return;
        }
    };

    // d_actor_init
    //   function: gives an actor its log and number.
    void
    d_actor_init(
        DActor&           _actor,
        std::vector<int>* _log,
        int               _number
    )
    {
        _actor.m_log    = _log;
        _actor.m_number = _number;

        return;
    }
}

/*
tests_reentrant_mediator_remove_later_skipped
  Verifies a colleague removed during a broadcast, before its turn, is
  skipped.
  Tests the following:
  - the broadcast reaches the colleagues before and after it, each once
*/
bool
tests_reentrant_mediator_remove_later_skipped()
{
    DConcreteMediator m;
    std::vector<int>  log;
    DActor            sender;
    DActor            a;
    DActor            b;
    DActor            c;

    d_actor_init(sender,
                 &log,
                 0);
    d_actor_init(a,
                 &log,
                 1);
    d_actor_init(b,
                 &log,
                 2);
    d_actor_init(c,
                 &log,
                 3);

    (void)m.add_colleague(&sender);
    (void)m.add_colleague(&a);
    const DColleagueId bid = m.add_colleague(&b);
    (void)m.add_colleague(&c);

    a.m_edit = [&m, bid]()
               {
                   m.remove_colleague(bid);
               };

    sender.say(7);

    bool ok = true;

    ok = ( (ok) &&
           (log == std::vector<int>{1, 3}) );
    ok = ( (ok) &&
           (m.colleague_count() == 3) );

    return ok;
}

/*
tests_reentrant_mediator_destroy_later_not_touched
  Verifies a colleague removed and destroyed during a broadcast, before its
  turn, is never touched.
  Tests the following:
  - the broadcast reaches the colleagues before and after it, each once
*/
bool
tests_reentrant_mediator_destroy_later_not_touched()
{
    DConcreteMediator m;
    std::vector<int>  log;
    DActor            sender;
    DActor            a;
    DActor*           b = new DActor;
    DActor            c;

    d_actor_init(sender,
                 &log,
                 0);
    d_actor_init(a,
                 &log,
                 1);
    d_actor_init(*b,
                 &log,
                 2);
    d_actor_init(c,
                 &log,
                 3);

    (void)m.add_colleague(&sender);
    (void)m.add_colleague(&a);
    const DColleagueId bid = m.add_colleague(b);
    (void)m.add_colleague(&c);

    a.m_edit = [&m, &b, bid]()
               {
                   m.remove_colleague(bid);
                   delete b;
                   b = nullptr;
               };

    sender.say(7);

    bool ok = true;

    ok = ( (ok) &&
           (log == std::vector<int>{1, 3}) );
    ok = ( (ok) &&
           (b == nullptr) );

    return ok;
}

/*
tests_reentrant_mediator_add_waits
  Verifies a colleague added during a broadcast waits for the next one.
  Tests the following:
  - the broadcast reaches only the colleagues registered when it began
  - the next broadcast reaches the new colleague too
*/
bool
tests_reentrant_mediator_add_waits()
{
    DConcreteMediator m;
    std::vector<int>  log;
    DActor            sender;
    DActor            a;
    DActor            b;
    DActor            c;
    DActor            d;

    d_actor_init(sender,
                 &log,
                 0);
    d_actor_init(a,
                 &log,
                 1);
    d_actor_init(b,
                 &log,
                 2);
    d_actor_init(c,
                 &log,
                 3);
    d_actor_init(d,
                 &log,
                 4);

    (void)m.add_colleague(&sender);
    (void)m.add_colleague(&a);
    (void)m.add_colleague(&b);
    (void)m.add_colleague(&c);

    a.m_edit = [&m, &d]()
               {
                   (void)m.add_colleague(&d);
               };

    bool ok = true;

    sender.say(7);
    ok = ( (ok) &&
           (log == std::vector<int>{1, 2, 3}) );
    ok = ( (ok) &&
           (m.colleague_count() == 5) );

    log.clear();
    sender.say(8);
    ok = ( (ok) &&
           (log == std::vector<int>{1, 2, 3, 4}) );

    return ok;
}

/*
tests_reentrant_event_bus_unsubscribe_self
  Verifies an event bus handler may unsubscribe itself while it runs.
  Tests the following:
  - its state is still alive after the unsubscribe
  - the handler after it still runs, and it is gone at once
*/
bool
tests_reentrant_event_bus_unsubscribe_self()
{
    DEventBus         bus;
    std::vector<int>  log;
    const std::string tag  = g_mediator_tag;
    DSubscriptionId   self = 0;

    self = bus.subscribe<ping>([&bus, &log, &self, tag](const ping&)
                               {
                                   log.push_back(1);
                                   bus.unsubscribe(self);

                                   // its own state, read after it
                                   if (tag != g_mediator_tag)
                                   {
                                       log.push_back(-1);
                                   }
                               });
    (void)bus.subscribe<ping>([&log](const ping&)
                              {
                                  log.push_back(2);
                              });

    bus.publish(ping{ 1 });

    bool ok = true;

    ok = ( (ok) &&
           (log == std::vector<int>{1, 2}) );
    ok = ( (ok) &&
           (bus.handler_count() == 1) );

    return ok;
}

/*
tests_reentrant_event_bus_subscribe_waits
  Verifies an event bus handler subscribed during a publish waits for the
  next one.
  Tests the following:
  - the publish runs the two handlers subscribed before it
  - the next publish runs the new handler too
*/
bool
tests_reentrant_event_bus_subscribe_waits()
{
    DEventBus         bus;
    std::vector<int>  log;
    const std::string tag  = g_mediator_tag;
    int               left = 1;

    (void)bus.subscribe<ping>([&bus, &log, &left, tag](const ping&)
                              {
                                  log.push_back(1);

                                  // one subscription, which grows the list
                                  if (left-- > 0)
                                  {
                                      (void)bus.subscribe<ping>(
                                                [&log](const ping&)
                                                {
                                                    log.push_back(9);
                                                });
                                  }

                                  // its own state, read after it
                                  if (tag != g_mediator_tag)
                                  {
                                      log.push_back(-1);
                                  }
                              });
    (void)bus.subscribe<ping>([&log](const ping&)
                              {
                                  log.push_back(2);
                              });

    bool ok = true;

    bus.publish(ping{ 1 });
    ok = ( (ok) &&
           (log == std::vector<int>{1, 2}) );

    log.clear();
    bus.publish(ping{ 2 });
    ok = ( (ok) &&
           (log == std::vector<int>{1, 2, 9}) );

    return ok;
}

/*
tests_reentrant_event_bus_unsubscribe_later_skipped
  Verifies an event bus handler unsubscribed during a publish, before its
  turn, is skipped.
  Tests the following:
  - the publish runs the handlers before and after it, each once
*/
bool
tests_reentrant_event_bus_unsubscribe_later_skipped()
{
    DEventBus        bus;
    std::vector<int> log;
    DSubscriptionId  second = 0;

    (void)bus.subscribe<ping>([&bus, &log, &second](const ping&)
                              {
                                  log.push_back(1);
                                  bus.unsubscribe(second);
                              });
    second = bus.subscribe<ping>([&log](const ping&)
                                 {
                                     log.push_back(2);
                                 });
    (void)bus.subscribe<ping>([&log](const ping&)
                              {
                                  log.push_back(3);
                              });

    bus.publish(ping{ 1 });

    return (log == std::vector<int>{1, 3});
}

/*
tests_reentrant_variant_bus_unsubscribe_self
  Verifies a variant bus handler may unsubscribe itself while it runs.
  Tests the following:
  - its state is still alive after the unsubscribe
  - the handler after it still runs, and it is gone at once
*/
bool
tests_reentrant_variant_bus_unsubscribe_self()
{
#if D_MEDIATOR_HAS_VARIANT
    DVariantEventBus<ping, pong> bus;
    std::vector<int>             log;
    const std::string            tag  = g_mediator_tag;
    DSubscriptionId              self = 0;

    self = bus.subscribe<ping>([&bus, &log, &self, tag](const ping&)
                               {
                                   log.push_back(1);
                                   bus.unsubscribe(self);

                                   // its own state, read after it
                                   if (tag != g_mediator_tag)
                                   {
                                       log.push_back(-1);
                                   }
                               });
    (void)bus.subscribe<ping>([&log](const ping&)
                              {
                                  log.push_back(2);
                              });

    bus.publish(ping{ 1 });

    bool ok = true;

    ok = ( (ok) &&
           (log == std::vector<int>{1, 2}) );
    ok = ( (ok) &&
           (bus.handler_count() == 1) );

    return ok;
#else
    return true;
#endif
}

/*
tests_reentrant_variant_bus_subscribe_waits
  Verifies a variant bus handler subscribed during a publish waits for the
  next one.
  Tests the following:
  - the publish runs the two handlers subscribed before it
  - the next publish runs the new handler too
*/
bool
tests_reentrant_variant_bus_subscribe_waits()
{
#if D_MEDIATOR_HAS_VARIANT
    DVariantEventBus<ping, pong> bus;
    std::vector<int>             log;
    int                          left = 1;

    (void)bus.subscribe<ping>([&bus, &log, &left](const ping&)
                              {
                                  log.push_back(1);

                                  // one subscription, which grows the list
                                  if (left-- > 0)
                                  {
                                      (void)bus.subscribe<ping>(
                                                [&log](const ping&)
                                                {
                                                    log.push_back(9);
                                                });
                                  }
                              });
    (void)bus.subscribe<ping>([&log](const ping&)
                              {
                                  log.push_back(2);
                              });

    bool ok = true;

    bus.publish(ping{ 1 });
    ok = ( (ok) &&
           (log == std::vector<int>{1, 2}) );

    log.clear();
    bus.publish(ping{ 2 });
    ok = ( (ok) &&
           (log == std::vector<int>{1, 2, 9}) );

    return ok;
#else
    return true;
#endif
}

/*
tests_reentrant_signal_hub_disconnect_self
  Verifies a signal hub slot may disconnect itself while it runs.
  Tests the following:
  - its state is still alive after the disconnect
  - the slot after it still runs, and it is gone at once
*/
bool
tests_reentrant_signal_hub_disconnect_self()
{
    DSignalHub        hub;
    std::vector<int>  log;
    const std::string tag  = g_mediator_tag;
    DSubscriptionId   self = 0;

    self = hub.connect("c",
                       [&hub, &log, &self, tag](const re_std::any&)
                       {
                           log.push_back(1);
                           hub.disconnect(self);

                           // its own state, read after it
                           if (tag != g_mediator_tag)
                           {
                               log.push_back(-1);
                           }
                       });
    (void)hub.connect("c",
                      [&log](const re_std::any&)
                      {
                          log.push_back(2);
                      });

    hub.emit("c",
             re_std::any(1));

    bool ok = true;

    ok = ( (ok) &&
           (log == std::vector<int>{1, 2}) );
    ok = ( (ok) &&
           (hub.slot_count_for("c") == 1) );

    return ok;
}

/*
tests_reentrant_signal_hub_connect_waits
  Verifies a signal hub slot connected during an emit waits for the next.
  Tests the following:
  - the emit runs the two slots connected before it
  - the next emit runs the new slot too
*/
bool
tests_reentrant_signal_hub_connect_waits()
{
    DSignalHub       hub;
    std::vector<int> log;
    int              left = 1;

    (void)hub.connect("c",
                      [&hub, &log, &left](const re_std::any&)
                      {
                          log.push_back(1);

                          // one connection, which grows the list
                          if (left-- > 0)
                          {
                              (void)hub.connect("c",
                                                [&log](const re_std::any&)
                                                {
                                                    log.push_back(9);
                                                });
                          }
                      });
    (void)hub.connect("c",
                      [&log](const re_std::any&)
                      {
                          log.push_back(2);
                      });

    bool ok = true;

    hub.emit("c",
             re_std::any(1));
    ok = ( (ok) &&
           (log == std::vector<int>{1, 2}) );

    log.clear();
    hub.emit("c",
             re_std::any(2));
    ok = ( (ok) &&
           (log == std::vector<int>{1, 2, 9}) );

    return ok;
}

NS_END  // testing
NS_END  // djinterp
