/*******************************************************************************
* djinterp [paradigm]                              publisher_tests_factories.cpp
*
*   Tests of publisher.hpp's factories (section 10): make_bus and make_message.
*
*
* requires:  C++20
* path:      /tests/djinterp/cpp/paradigm/publisher/publisher_tests_factories.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.07.11
*                                                            revised: 2026.12.29
*******************************************************************************/
// djinterp [test] : publisher_tests_factories.cpp
//   The factories (section 10): make_bus builds a default synchronous bus for a
// given topic/payload pair (optionally with an explicit handler type), and
// make_message builds a topic/payload envelope with the argument types deduced.

// FLOOR, FOR NOW: below C++11, publisher's floor, this unit is empty, as
// publisher.hpp is (README rule 5).
#include "../../../../../inc/djinterp/env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// std
#include <string>       // std::string
#include <type_traits>  // std::is_same
#include <vector>       // std::vector
// djinterp
#include "../../../../../inc/djinterp/cpp/djinterp.hpp"  // framework root
#include "publisher_tests.hpp"  // the suite's declarations


NS_DJINTERP
NS_TESTING

namespace
{
    // tally: a plain functor handler, used to prove make_bus honours an
    // explicit handler type rather than always defaulting to std::function.
    struct tally
    {
        int* m_total;

        // tally
        //   method: keeps the total it adds to, or none.
        explicit
        tally(
            int* _total = nullptr
        )
            : m_total(_total)
        {}

        // operator()
        //   method: adds the payload to the total, where there is one.
        void operator()(
            const std::string& /*_topic*/,
            const int&         _payload
        ) const
        {
            if (m_total != nullptr)
            {
                *m_total += _payload;
            }

            return;
        }
    };
}

/*
tests_make_bus
  Verifies make_bus yields a usable synchronous bus.
  Tests the following:
  - the returned object is exactly bus<Topic, Payload> with the default handler
  - it starts empty and then subscribes, publishes, and delivers normally
*/
bool
tests_make_bus()
{
    auto b = make_bus<std::string, int>();

    D_STATIC_ASSERT((std::is_same<decltype(b), string_bus>::value),
                    "make_bus yields the default bus type");

    std::vector<delivery> log;

    bool ok = (b.empty());

    DSubscription s = b.subscribe("t",
                                  recorder(&log));

    DPubSubStatus st = b.publish("t",
                                 6);

    ok = ( (ok) &&
           (st == DPubSubStatusOk) );
    ok = ( (ok) &&
           (b.subscriber_count("t") == 1) );
    ok = ( (ok) &&
           ( (log.size() == 1)        &&
             (log[0].m_topic == "t")  &&
             (log[0].m_payload == 6) ) );

    return ok;
}

/*
tests_make_bus_custom_handler
  Verifies make_bus honours an explicit handler type.
  Tests the following:
  - the returned bus carries the requested handler type, not the std::function
    default
  - the custom handler is invoked on publish
*/
bool
tests_make_bus_custom_handler()
{
    auto b = make_bus<std::string, int, tally>();

    D_STATIC_ASSERT((std::is_same<decltype(b)::handler_type, tally>::value),
                    "the explicit handler type is honoured");

    int total = 0;

    DSubscription s = b.subscribe("t",
                                  tally(&total));

    b.publish("t",
              4);
    b.publish("t",
              3);

    return (total == 7);
}

/*
tests_make_message
  Verifies make_message builds an envelope with deduced argument types.
  Tests the following:
  - the topic and payload land in the message
  - the deduced type is DPubsubMessage<Topic, Payload>
  - the resulting message can be published through the matching overload
*/
bool
tests_make_message()
{
    auto m = make_message(std::string("t"),
                          3);

    D_STATIC_ASSERT((std::is_same<decltype(m),
                                  DPubsubMessage<std::string, int> >::value),
                    "make_message deduces its topic and payload types");

    bool ok = true;

    ok = ( (ok) &&
           (m.m_topic == "t") );
    ok = ( (ok) &&
           (m.m_payload == 3) );

    // the envelope routes through the message publish overload
    string_bus            b;
    std::vector<delivery> log;

    DSubscription s = b.subscribe("t",
                                  recorder(&log));

    DPubSubStatus st = b.publish(m);

    ok = ( (ok) &&
           (st == DPubSubStatusOk) );
    ok = ( (ok) &&
           ( (log.size() == 1) &&
             (log[0].m_payload == 3) ) );

    return ok;
}

NS_END  // testing
NS_END  // djinterp


#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER
