/*******************************************************************************
* djinterp [paradigm]                                mediator_tests_dispatch.cpp
*
*   The stateless dispatch policies (section 8).  Each is a struct with a
* single static dispatch() over a handler range and an event.  The three
* differ in their gating: DBroadcastPolicy delivers to all; DTargetedPolicy
* applies a predicate to each HANDLER; DFilteredPolicy applies a predicate to
* the EVENT and then delivers to all or none.
*
*
* requires:  C++20
* path:      /tests/djinterp/cpp/paradigm/mediator/mediator_tests_dispatch.cpp
* link(s):   TBA
* author(s): TBA                                             created: 2026.07.10
*                                                            revised: 2026.12.29
*******************************************************************************/

// std
#include <functional>  // std::function
#include <vector>      // std::vector
// djinterp
#include "mediator_tests.hpp"  // the suite's declarations


NS_DJINTERP
NS_TESTING

namespace
{
    // id_handler : a handler that carries an identity so a targeting predicate
    // can select it, and increments a caller-owned counter when invoked.
    struct id_handler
    {
        int  m_id;
        int* m_counter;

        // operator()
        //   method: counts the call.
        void operator()(
            const ping&
        ) const
        {
            ++(*m_counter);

            return;
        }
    };
}

/*
tests_broadcast_policy
  Verifies DBroadcastPolicy delivers the event to every handler.
  Tests the following:
  - all handlers in the range are invoked exactly once
*/
bool
tests_broadcast_policy()
{
    int count = 0;

    std::vector<std::function<void(const ping&)>> handlers;
    handlers.push_back([&](const ping&)
                       {
                           ++count;
                       });
    handlers.push_back([&](const ping&)
                       {
                           ++count;
                       });
    handlers.push_back([&](const ping&)
                       {
                           ++count;
                       });

    DBroadcastPolicy::dispatch(handlers,
                               ping{ 1 });

    return (count == 3);
}

/*
tests_targeted_policy
  Verifies DTargetedPolicy delivers only to handlers matching the predicate.
  Tests the following:
  - handlers for which the predicate is true are invoked
  - handlers for which the predicate is false are skipped
*/
bool
tests_targeted_policy()
{
    int hit_0 = 0;
    int hit_1 = 0;

    std::vector<id_handler> handlers =
    {
        id_handler{ 0, &hit_0 },
        id_handler{ 1, &hit_1 },
        id_handler{ 1, &hit_1 }
    };

    auto pred = [](const id_handler& _h)
    {
        return (_h.m_id == 1);
    };

    DTargetedPolicy::dispatch(handlers,
                              ping{ 1 },
                              pred);

    bool ok = true;

    ok = ( (ok) &&
           (hit_0 == 0) );
    ok = ( (ok) &&
           (hit_1 == 2) );

    return ok;
}

/*
tests_filtered_policy
  Verifies DFilteredPolicy delivers to all handlers iff the event passes.
  Tests the following:
  - a passing event reaches every handler
  - a failing event reaches no handler
*/
bool
tests_filtered_policy()
{
    int count = 0;

    std::vector<std::function<void(const ping&)>> handlers;
    handlers.push_back([&](const ping&)
                       {
                           ++count;
                       });
    handlers.push_back([&](const ping&)
                       {
                           ++count;
                       });

    auto passes = [](const ping& _p)
    {
        return (_p.m_n > 0);
    };

    DFilteredPolicy::dispatch(handlers,
                              ping{ 5 },
                              passes);  // passes -> all
    bool ok = (count == 2);

    count = 0;
    DFilteredPolicy::dispatch(handlers,
                              ping{ -1 },
                              passes);  // fails -> none
    ok = ( (ok) &&
           (count == 0) );

    return ok;
}

NS_END  // testing
NS_END  // djinterp
