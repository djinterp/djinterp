/*******************************************************************************
* djinterp [paradigm]                              publisher_tests_reentrant.cpp
*
*   Edits during a publish, through the concrete bus: a handler that
* subscribes, unsubscribes, revokes or drops a topic while it runs. Each
* publish walks the topic's live subscribers as they stood when it began, so
* a subscription made meanwhile waits for the next publish, and one revoked
* before its turn is skipped, so a scoped subscription still guards an
* object destroyed during a publish; each handler lives until it returns
* though it unsubscribes itself. A handler that moves but does not copy
* works too. Each editing handler reads its own captured state after its
* edit, so a build with AddressSanitizer reports any handler freed while it
* runs.
*
*
* requires:  C++20
* path:      /tests/djinterp/cpp/paradigm/publisher/publisher_tests_reentrant.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.22
*                                                            revised: 2026.12.29
*******************************************************************************/

// FLOOR, FOR NOW: below C++11, publisher's floor, this unit is empty, as
// publisher.hpp is (README rule 5).
#include "../../../../../inc/djinterp/env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// std
#include <functional>  // std::function
#include <memory>      // std::unique_ptr
#include <string>      // std::string
#include <utility>     // std::move
#include <vector>      // std::vector
// djinterp
#include "publisher_tests.hpp"  // the suite's declarations


NS_DJINTERP
NS_TESTING

namespace
{
    // the state every editing handler captures, long enough for the heap
    const std::string g_publish_tag = "a handler's own state, on the heap";

    using bus_t = DBus<std::string, int>;

    // DGuarded
    //   fixture: an object whose subscription is guarded by a scoped
    // subscription, and which a handler destroys during a publish.
    struct DGuarded
    {
        std::vector<int*>    m_seen;
        DScopedSubscription  m_guard;
    };

    // DMoveOnlyHandler
    //   fixture: a handler that moves but does not copy.
    struct DMoveOnlyHandler
    {
        std::unique_ptr<std::function<void(const std::string&,
                                           const int&)>> m_fn;

        DMoveOnlyHandler() = default;

        // DMoveOnlyHandler
        //   method: takes the function into memory of its own.
        template<typename Fn>
        DMoveOnlyHandler(
            Fn _fn
        )
            : m_fn(new std::function<void(const std::string&,
                                          const int&)>(std::move(_fn)))
        {}

        DMoveOnlyHandler(
            DMoveOnlyHandler&& _other
        ) = default;

        DMoveOnlyHandler& operator=(
            DMoveOnlyHandler&& _other
        ) = default;

        // operator()
        //   method: calls the function.
        void operator()(
            const std::string& _topic,
            const int&         _value
        ) const
        {
            (*m_fn)(_topic,
                    _value);

            return;
        }
    };
}

/*
tests_reentrant_publish_subscribe_waits
  Verifies a subscription made during a publish waits for the next one.
  Tests the following:
  - the publish runs the two handlers subscribed before it
  - the next publish runs the new handler too
*/
bool
tests_reentrant_publish_subscribe_waits()
{
    bus_t                      b;
    std::vector<int>           log;
    const std::string          tag  = g_publish_tag;
    int                        left = 1;
    std::vector<DSubscription> kept;

    kept.push_back(b.subscribe("t",
                               [&b, &log, &left, &kept, tag](
                                   const std::string&,
                                   const int&)
                               {
                                   log.push_back(1);

                                   // one subscription, which grows the topic
                                   if (left-- > 0)
                                   {
                                       kept.push_back(b.subscribe(
                                           "t",
                                           [&log](const std::string&,
                                                  const int&)
                                           {
                                               log.push_back(9);
                                           }));
                                   }

                                   // its own state, read after it
                                   if (tag != g_publish_tag)
                                   {
                                       log.push_back(-1);
                                   }
                               }));
    kept.push_back(b.subscribe("t",
                               [&log](const std::string&,
                                      const int&)
                               {
                                   log.push_back(2);
                               }));

    bool ok = true;

    ok = ( (ok) &&
           (b.publish("t",
                      1) == DPubSubStatusOk) );
    ok = ( (ok) &&
           (log == std::vector<int>{1, 2}) );

    log.clear();
    b.publish("t",
              2);
    ok = ( (ok) &&
           (log == std::vector<int>{1, 2, 9}) );

    return ok;
}

/*
tests_reentrant_publish_unsubscribe_self
  Verifies a handler may unsubscribe itself, eagerly, while it runs.
  Tests the following:
  - its state is still alive after the unsubscribe
  - the handler after it still runs, and it is gone at once
*/
bool
tests_reentrant_publish_unsubscribe_self()
{
    bus_t              b;
    std::vector<int>   log;
    const std::string  tag = g_publish_tag;
    DSubscriptionToken self;

    DSubscription first = b.subscribe("t",
                                      [&b, &log, &self, tag](
                                          const std::string&,
                                          const int&)
                                      {
                                          log.push_back(1);
                                          (void)b.unsubscribe(self);

                                          // its own state, read after it
                                          if (tag != g_publish_tag)
                                          {
                                              log.push_back(-1);
                                          }
                                      });
    DSubscription second = b.subscribe("t",
                                       [&log](const std::string&,
                                              const int&)
                                       {
                                           log.push_back(2);
                                       });

    self = first.token();
    b.publish("t",
              1);

    bool ok = true;

    ok = ( (ok) &&
           (log == std::vector<int>{1, 2}) );
    ok = ( (ok) &&
           (b.subscriber_count("t") == 1) );
    ok = ( (ok) &&
           (second.active()) );

    return ok;
}

/*
tests_reentrant_publish_unsubscribe_later_skipped
  Verifies a handler unsubscribed, eagerly, before its turn is skipped.
  Tests the following:
  - the publish runs the handlers before and after it, each once
*/
bool
tests_reentrant_publish_unsubscribe_later_skipped()
{
    bus_t              b;
    std::vector<int>   log;
    DSubscriptionToken second;

    DSubscription s1 = b.subscribe("t",
                                   [&b, &log, &second](const std::string&,
                                                       const int&)
                                   {
                                       log.push_back(1);
                                       (void)b.unsubscribe(second);
                                   });
    DSubscription s2 = b.subscribe("t",
                                   [&log](const std::string&,
                                          const int&)
                                   {
                                       log.push_back(2);
                                   });
    DSubscription s3 = b.subscribe("t",
                                   [&log](const std::string&,
                                          const int&)
                                   {
                                       log.push_back(3);
                                   });

    second = s2.token();
    b.publish("t",
              1);

    return (log == std::vector<int>{1, 3});
}

/*
tests_reentrant_publish_unsubscribe_topic
  Verifies a handler may drop its whole topic while it runs.
  Tests the following:
  - its state is still alive after the topic goes
  - the handlers after it are skipped, and the topic is gone at once
*/
bool
tests_reentrant_publish_unsubscribe_topic()
{
    bus_t             b;
    std::vector<int>  log;
    const std::string tag = g_publish_tag;

    DSubscription s1 = b.subscribe("t",
                                   [&b, &log, tag](const std::string&,
                                                   const int&)
                                   {
                                       log.push_back(1);
                                       (void)b.unsubscribe_topic("t");

                                       // its own state, read after it
                                       if (tag != g_publish_tag)
                                       {
                                           log.push_back(-1);
                                       }
                                   });
    DSubscription s2 = b.subscribe("t",
                                   [&log](const std::string&,
                                          const int&)
                                   {
                                       log.push_back(2);
                                   });

    b.publish("t",
              1);

    bool ok = true;

    ok = ( (ok) &&
           (log == std::vector<int>{1}) );
    ok = ( (ok) &&
           (!b.has_subscribers("t")) );

    return ok;
}

/*
tests_reentrant_publish_scoped_guard
  Verifies a scoped subscription guards an object destroyed during a
  publish.
  Tests the following:
  - a handler destroys the object before its handler's turn
  - the object's handler is skipped, so nothing reads the destroyed object
*/
bool
tests_reentrant_publish_scoped_guard()
{
    bus_t                     b;
    std::vector<int>          log;
    std::unique_ptr<DGuarded> guarded(new DGuarded);
    DGuarded*                 raw = guarded.get();
    int                       value = 0;

    DSubscription s1 = b.subscribe("t",
                                   [&guarded, &log](const std::string&,
                                                    const int&)
                                   {
                                       log.push_back(1);
                                       guarded.reset();
                                   });
    guarded->m_guard = b.subscribe("t",
                                   [raw, &value](const std::string&,
                                                 const int&)
                                   {
                                       raw->m_seen.push_back(&value);
                                   });
    DSubscription s3 = b.subscribe("t",
                                   [&log](const std::string&,
                                          const int&)
                                   {
                                       log.push_back(3);
                                   });

    b.publish("t",
              1);

    bool ok = true;

    ok = ( (ok) &&
           (log == std::vector<int>{1, 3}) );
    ok = ( (ok) &&
           (!guarded) );

    return ok;
}

/*
tests_reentrant_publish_move_only_handler
  Verifies a bus whose handler moves but does not copy.
  Tests the following:
  - its handlers run, in order
  - one may unsubscribe itself while it runs
*/
bool
tests_reentrant_publish_move_only_handler()
{
    DBus<std::string, int, DMoveOnlyHandler> b;
    std::vector<int>                         log;
    DSubscriptionToken                       self;

    DSubscription s1 =
        b.subscribe("t",
                    DMoveOnlyHandler([&b, &log, &self](const std::string&,
                                                       const int&)
                                     {
                                         log.push_back(1);
                                         (void)b.unsubscribe(self);
                                     }));
    DSubscription s2 = b.subscribe("t",
                                   DMoveOnlyHandler([&log](const std::string&,
                                                           const int&)
                                                    {
                                                        log.push_back(2);
                                                    }));

    self = s1.token();
    b.publish("t",
              1);

    bool ok = true;

    ok = ( (ok) &&
           (log == std::vector<int>{1, 2}) );

    log.clear();
    b.publish("t",
              2);
    ok = ( (ok) &&
           (log == std::vector<int>{2}) );

    return ok;
}

NS_END  // testing
NS_END  // djinterp


#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER
