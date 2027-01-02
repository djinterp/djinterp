/*******************************************************************************
* djinterp [paradigm]                               observer_tests_reentrant.cpp
*
*   Edits during a notify, across the three tiers: a callable that connects,
* disconnects or compacts the observable it runs from. Each notify walks the
* slots in force when it began, so a callable connected meanwhile waits for
* the next notify, even in a slot freed meanwhile; one disconnected before
* its turn is skipped, so a scoped connection still guards an object
* destroyed during a notify; and the callable running is a copy, which lives
* until it returns though its own slot is cleared. Each tier also takes a
* callable that moves but does not copy. Each editing callable reads its own
* captured state after its edit, so a build with AddressSanitizer reports
* any callable freed while it runs.
*
*
* requires:  C++20
* path:      /tests/djinterp/cpp/paradigm/observer/observer_tests_reentrant.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.22
*                                                            revised: 2027.01.01
*******************************************************************************/

// std
#include <functional>  // std::function
#include <memory>      // std::unique_ptr
#include <string>      // std::string
#include <utility>     // std::move
#include <vector>      // std::vector
// djinterp
#include "observer_tests.hpp"  // the suite's declarations


NS_DJINTERP
NS_TESTING

namespace
{
    // the state every editing callable captures, long enough for the heap
    const std::string g_reentrant_tag = "a callable's own state, on the heap";

    using fn_t = std::function<void(int)>;

    // DWatcher
    //   fixture: an object whose slot is guarded by a scoped connection, and
    // which a callable destroys during a notify.
    struct DWatcher
    {
        std::vector<int>* log;
        DScopedConnection guard;
    };

    // DMoveOnly
    //   fixture: a callable that moves but does not copy, as a
    // move_only_function is; empty when default-constructed.
    struct DMoveOnly
    {
        std::unique_ptr<fn_t> m_fn;

        DMoveOnly() = default;

        // DMoveOnly
        //   method: takes the function into memory of its own.
        DMoveOnly(
            fn_t _fn
        )
            : m_fn(new fn_t(std::move(_fn)))
        {}

        DMoveOnly(
            DMoveOnly&& _other
        ) = default;

        DMoveOnly& operator=(
            DMoveOnly&& _other
        ) = default;

        // operator bool
        //   method: whether the function is still here, not moved away.
        explicit operator bool() const
        {
            return static_cast<bool>(m_fn);
        }

        // operator()
        //   method: calls the function.
        void operator()(
            int _x
        ) const
        {
            (*m_fn)(_x);

            return;
        }
    };
}

/*
tests_reentrant_delegate_replace_self
  Verifies a delegate's callable may replace itself while it runs.
  Tests the following:
  - the running callable's state is still alive after the replace
  - the replacement runs from the next notify
*/
bool
tests_reentrant_delegate_replace_self()
{
    DDelegate<void(int), fn_t> d;
    std::vector<int>           log;
    const std::string          tag = g_reentrant_tag;

    d.connect([&d, &log, tag](int)
              {
                  log.push_back(1);
                  d.connect([&log](int)
                            {
                                log.push_back(2);
                            });

                  // its own state, read after the replace
                  if (tag != g_reentrant_tag)
                  {
                      log.push_back(-1);
                  }
              });

    bool ok = true;

    d.notify(0);
    ok = ( (ok) &&
           (log == std::vector<int>{1}) );

    d.notify(0);
    ok = ( (ok) &&
           (log == std::vector<int>{1, 2}) );

    return ok;
}

/*
tests_reentrant_delegate_clear_self
  Verifies a delegate's callable may disconnect itself while it runs.
  Tests the following:
  - the running callable's state is still alive after the disconnect
  - the delegate is empty at once
*/
bool
tests_reentrant_delegate_clear_self()
{
    DDelegate<void(int), fn_t> d;
    std::vector<int>           log;
    const std::string          tag = g_reentrant_tag;

    d.connect([&d, &log, tag](int)
              {
                  log.push_back(1);
                  d.disconnect();

                  // its own state, read after the disconnect
                  if (tag != g_reentrant_tag)
                  {
                      log.push_back(-1);
                  }
              });

    d.notify(0);

    bool ok = true;

    ok = ( (ok) &&
           (log == std::vector<int>{1}) );
    ok = ( (ok) &&
           (!d.connected()) );

    return ok;
}

/*
tests_reentrant_event_connect_waits
  Verifies a slot connected during an event's notify waits for the next.
  Tests the following:
  - the first notify runs only the slot filled before it
  - the slot connected during it runs from the second notify on
*/
bool
tests_reentrant_event_connect_waits()
{
    event<void(int), 4, fn_t> e;
    std::vector<int>          log;
    int                       left = 1;

    (void)e.connect([&e, &log, &left](int)
                    {
                        log.push_back(1);

                        // one connect, into the free slot after this one
                        if (left-- > 0)
                        {
                            (void)e.connect([&log](int)
                                            {
                                                log.push_back(2);
                                            });
                        }
                    });

    bool ok = true;

    e.notify(0);
    ok = ( (ok) &&
           (log == std::vector<int>{1}) );
    ok = ( (ok) &&
           (e.count() == 2) );

    log.clear();
    e.notify(0);
    ok = ( (ok) &&
           (log == std::vector<int>{1, 2}) );

    return ok;
}

/*
tests_reentrant_event_disconnect_self
  Verifies an event's slot may disconnect itself while it runs.
  Tests the following:
  - the running callable's state is still alive after the disconnect
  - the slot after it still runs, and the slot is free at once
*/
bool
tests_reentrant_event_disconnect_self()
{
    event<void(int), 4, fn_t> e;
    std::vector<int>          log;
    const std::string         tag  = g_reentrant_tag;
    DSlotId                   self = no_slot;

    self = e.connect([&e, &log, &self, tag](int)
                     {
                         log.push_back(1);
                         e.disconnect(self);

                         // its own state, read after the disconnect
                         if (tag != g_reentrant_tag)
                         {
                             log.push_back(-1);
                         }
                     });
    (void)e.connect([&log](int)
                    {
                        log.push_back(2);
                    });

    e.notify(0);

    bool ok = true;

    ok = ( (ok) &&
           (log == std::vector<int>{1, 2}) );
    ok = ( (ok) &&
           (!e.slot_connected(self)) );
    ok = ( (ok) &&
           (e.count() == 1) );

    return ok;
}

/*
tests_reentrant_event_disconnect_later_skipped
  Verifies an event's slot disconnected before its turn is skipped.
  Tests the following:
  - the notify runs the slots before and after it, not it
*/
bool
tests_reentrant_event_disconnect_later_skipped()
{
    event<void(int), 4, fn_t> e;
    std::vector<int>          log;
    DSlotId                   second = no_slot;

    (void)e.connect([&e, &log, &second](int)
                    {
                        log.push_back(1);
                        e.disconnect(second);
                    });
    second = e.connect([&log](int)
                       {
                           log.push_back(2);
                       });
    (void)e.connect([&log](int)
                    {
                        log.push_back(3);
                    });

    e.notify(0);

    return (log == std::vector<int>{1, 3});
}

/*
tests_reentrant_event_reused_slot_waits
  Verifies a callable connected during a notify into a slot freed during it
  waits for the next notify.
  Tests the following:
  - the first notify runs neither the freed slot's callable nor its new one
  - the new one runs from the second notify, in the reused slot's place
*/
bool
tests_reentrant_event_reused_slot_waits()
{
    event<void(int), 4, fn_t> e;
    std::vector<int>          log;
    DSlotId                   second = no_slot;
    int                       left   = 1;

    (void)e.connect([&e, &log, &second, &left](int)
                    {
                        log.push_back(1);

                        // free the next slot, and refill it at once
                        if (left-- > 0)
                        {
                            e.disconnect(second);
                            (void)e.connect([&log](int)
                                            {
                                                log.push_back(4);
                                            });
                        }
                    });
    second = e.connect([&log](int)
                       {
                           log.push_back(2);
                       });
    (void)e.connect([&log](int)
                    {
                        log.push_back(3);
                    });

    bool ok = true;

    e.notify(0);
    ok = ( (ok) &&
           (log == std::vector<int>{1, 3}) );

    log.clear();
    e.notify(0);
    ok = ( (ok) &&
           (log == std::vector<int>{1, 4, 3}) );

    return ok;
}

/*
tests_reentrant_event_compact_during
  Verifies a compact during an event's notify moves no slot out of its turn.
  Tests the following:
  - the slot that compacts, and the slot moved down past it, both run
  - the next notify runs both from their new places
*/
bool
tests_reentrant_event_compact_during()
{
    event<void(int), 4, fn_t> e;
    std::vector<int>          log;
    const std::string         tag   = g_reentrant_tag;
    int                       left  = 1;
    const DSlotId             first = e.connect([](int)
                                                {});

    (void)e.connect([&e, &log, &left, tag](int)
                    {
                        log.push_back(1);

                        // one compact: this slot and the next move down
                        if (left-- > 0)
                        {
                            e.compact();
                        }

                        // its own state, read after the compact
                        if (tag != g_reentrant_tag)
                        {
                            log.push_back(-1);
                        }
                    });
    (void)e.connect([&log](int)
                    {
                        log.push_back(2);
                    });
    e.disconnect(first);

    bool ok = true;

    e.notify(0);
    ok = ( (ok) &&
           (log == std::vector<int>{1, 2}) );

    log.clear();
    e.notify(0);
    ok = ( (ok) &&
           (log == std::vector<int>{1, 2}) );
    ok = ( (ok) &&
           (e.count() == 2) );

    return ok;
}

/*
tests_reentrant_event_filled_by_at
  Verifies callables put in through at() are told apart as connected ones are.
  Tests the following:
  - the first clears the second's slot: the first runs once, the second not
  - the same in slots that a compact emptied
*/
bool
tests_reentrant_event_filled_by_at()
{
    event<void(int), 3, fn_t> e;
    std::vector<int>          log;

    e.at(0) = [&e, &log](int)
              {
                  log.push_back(0);
                  e.disconnect(1);
              };
    e.at(1) = [&log](int)
              {
                  log.push_back(1);
              };

    bool ok = true;

    e.notify(0);
    ok = ( (ok) &&
           (log == std::vector<int>{0}) );

    // a compact that moves one slot down leaves two empty
    event<void(int), 3, fn_t> moved;
    const DSlotId             first = moved.connect([](int)
                                                    {});

    (void)moved.connect([&log](int)
                        {
                            log.push_back(2);
                        });
    moved.disconnect(first);
    moved.compact();
    log.clear();

    moved.at(1) = [&moved, &log](int)
                  {
                      log.push_back(3);
                      moved.disconnect(2);
                  };
    moved.at(2) = [&log](int)
                  {
                      log.push_back(4);
                  };
    moved.notify(0);
    ok = ( (ok) &&
           (log == std::vector<int>{2, 3}) );

    return ok;
}

/*
tests_reentrant_observer_connect_waits
  Verifies a slot connected during an observer's notify waits for the next.
  Tests the following:
  - the first notify runs the two slots connected before it
  - the slot connected during it runs from the second notify on
*/
bool
tests_reentrant_observer_connect_waits()
{
    observer<void(int)> o;
    std::vector<int>    log;
    const std::string   tag  = g_reentrant_tag;
    int                 left = 1;

    (void)o.connect([&o, &log, &left, tag](int)
                    {
                        log.push_back(1);

                        // one connect, which grows the slot list
                        if (left-- > 0)
                        {
                            (void)o.connect([&log](int)
                                            {
                                                log.push_back(9);
                                            });
                        }

                        // its own state, read after the connect
                        if (tag != g_reentrant_tag)
                        {
                            log.push_back(-1);
                        }
                    });
    (void)o.connect([&log](int)
                    {
                        log.push_back(2);
                    });

    bool ok = true;

    o.notify(0);
    ok = ( (ok) &&
           (log == std::vector<int>{1, 2}) );
    ok = ( (ok) &&
           (o.count() == 3) );

    log.clear();
    o.notify(0);
    ok = ( (ok) &&
           (log == std::vector<int>{1, 2, 9}) );

    return ok;
}

/*
tests_reentrant_observer_disconnect_all_during
  Verifies a disconnect_all during an observer's notify.
  Tests the following:
  - the running callable's state is still alive after it
  - the slots after it are skipped, and the observer is empty at once
*/
bool
tests_reentrant_observer_disconnect_all_during()
{
    observer<void(int)> o;
    std::vector<int>    log;
    const std::string   tag = g_reentrant_tag;

    (void)o.connect([&o, &log, tag](int)
                    {
                        log.push_back(1);
                        o.disconnect_all();

                        // its own state, read after the disconnect_all
                        if (tag != g_reentrant_tag)
                        {
                            log.push_back(-1);
                        }
                    });
    (void)o.connect([&log](int)
                    {
                        log.push_back(2);
                    });

    o.notify(0);

    bool ok = true;

    ok = ( (ok) &&
           (log == std::vector<int>{1}) );
    ok = ( (ok) &&
           (o.empty()) );
    ok = ( (ok) &&
           (o.size_including_dead() == 0) );

    return ok;
}

/*
tests_reentrant_observer_scoped_guard_mid_notify
  Verifies a scoped connection guards an object destroyed during a notify.
  Tests the following:
  - a callable destroys the object before its slot's turn
  - the object's slot is skipped, so nothing reads the destroyed object
*/
bool
tests_reentrant_observer_scoped_guard_mid_notify()
{
    observer<void(int)>       o;
    std::vector<int>          log;
    std::unique_ptr<DWatcher> watcher(new DWatcher);
    DWatcher*                 raw = watcher.get();

    watcher->log = &log;

    (void)o.connect([&watcher, &log](int)
                    {
                        log.push_back(1);
                        watcher.reset();
                    });
    watcher->guard = o.connect([raw](int)
                               {
                                   raw->log->push_back(2);
                               });
    (void)o.connect([&log](int)
                    {
                        log.push_back(3);
                    });

    o.notify(0);

    bool ok = true;

    ok = ( (ok) &&
           (log == std::vector<int>{1, 3}) );
    ok = ( (ok) &&
           (!watcher) );
    ok = ( (ok) &&
           (o.count() == 2) );

    return ok;
}

/*
tests_reentrant_observer_compact_during
  Verifies a compact during an observer's notify moves no slot out of its
  turn.
  Tests the following:
  - the running callable's state is still alive after the compact
  - the slot after it still runs, and the dead slot is gone at once
*/
bool
tests_reentrant_observer_compact_during()
{
    observer<void(int)> o;
    std::vector<int>    log;
    const std::string   tag  = g_reentrant_tag;
    DConnection         dead = o.connect([](int)
                                         {});

    (void)o.connect([&o, &log, tag](int)
                    {
                        log.push_back(1);
                        o.compact();

                        // its own state, read after the compact
                        if (tag != g_reentrant_tag)
                        {
                            log.push_back(-1);
                        }
                    });
    (void)o.connect([&log](int)
                    {
                        log.push_back(2);
                    });
    dead.disconnect();

    o.notify(0);

    bool ok = true;

    ok = ( (ok) &&
           (log == std::vector<int>{1, 2}) );
    ok = ( (ok) &&
           (o.size_including_dead() == 2) );

    return ok;
}

/*
tests_reentrant_move_only_tiers
  Verifies each tier takes a callable that moves but does not copy.
  Tests the following:
  - the delegate, the event and the observer each run one
  - an observer's move-only callable may connect and disconnect itself
    while it runs, its state alive after both
*/
bool
tests_reentrant_move_only_tiers()
{
    DDelegate<void(int), DMoveOnly>     d;
    event<void(int), 2, DMoveOnly>      e;
    observer<void(int), DMoveOnly>      o;
    std::vector<int>                    log;
    const std::string                   tag  = g_reentrant_tag;
    int                                 left = 1;
    DConnection                         self;

    d.connect(DMoveOnly([&log](int)
                        {
                            log.push_back(1);
                        }));
    (void)e.connect(DMoveOnly([&log](int)
                              {
                                  log.push_back(2);
                              }));
    self = o.connect(DMoveOnly([&o, &log, &left, &self, tag](int)
                               {
                                   log.push_back(3);

                                   // a connect, then its own disconnect
                                   if (left-- > 0)
                                   {
                                       (void)o.connect(
                                                 DMoveOnly([&log](int)
                                                           {
                                                               log.push_back(4);
                                                           }));
                                       self.disconnect();
                                   }

                                   // its own state, read after both
                                   if (tag != g_reentrant_tag)
                                   {
                                       log.push_back(-1);
                                   }
                               }));

    d.notify(0);
    e.notify(0);
    o.notify(0);

    bool ok = true;

    ok = ( (ok) &&
           (log == std::vector<int>{1, 2, 3}) );

    log.clear();
    o.notify(0);
    ok = ( (ok) &&
           (log == std::vector<int>{4}) );

    return ok;
}

NS_END  // testing
NS_END  // djinterp
