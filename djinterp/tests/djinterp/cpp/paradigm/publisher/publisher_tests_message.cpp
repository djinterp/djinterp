/*******************************************************************************
* djinterp [paradigm]                                publisher_tests_message.cpp
*
*   Tests of publisher.hpp's message envelope (section 4): DPubsubMessage's
* constructors and type aliases.
*
*
* requires:  C++20
* path:      /tests/djinterp/cpp/paradigm/publisher/publisher_tests_message.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.07.11
*                                                            revised: 2026.12.29
*******************************************************************************/
// djinterp [test] : publisher_tests_message.cpp
//   The message envelope (section 4): DPubsubMessage pairs a topic with its
// payload so a queued or asynchronous broker can store a message between
// publication and delivery. Covers the three constructors and the exported
// type aliases. The copy and move constructors are selected deliberately (const
// lvalues bind only the copy form; std::move'd lvalues select the move form),
// so each is genuinely exercised rather than left to overload resolution.

// FLOOR, FOR NOW: below C++11, publisher's floor, this unit is empty, as
// publisher.hpp is (README rule 5).
#include "../../../../../inc/djinterp/env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// std
#include <string>       // std::string
#include <type_traits>  // std::is_same
#include <utility>      // std::move
// djinterp
#include "../../../../../inc/djinterp/cpp/djinterp.hpp"  // framework root
#include "publisher_tests.hpp"  // the suite's declarations


NS_DJINTERP
NS_TESTING

namespace
{
    using message = DPubsubMessage<std::string, int>;
}

/*
tests_message_default
  Verifies the default-constructed message.
  Tests the following:
  - both the topic and the payload are value-initialized
*/
bool
tests_message_default()
{
    message m;

    bool ok = true;

    ok = ( (ok) &&
           (m.m_topic.empty()) );
    ok = ( (ok) &&
           (m.m_payload == 0) );

    return ok;
}

/*
tests_message_copy_ctor
  Verifies construction from const lvalues (the copying overload).
  Tests the following:
  - the topic and payload are copied into the message
  - the sources are left intact
*/
bool
tests_message_copy_ctor()
{
    const std::string topic   = "sensor";
    const int         payload = 21;

    message m(topic,
              payload);  // const lvalues -> copy overload

    bool ok = true;

    ok = ( (ok) &&
           (m.m_topic == "sensor") );
    ok = ( (ok) &&
           (m.m_payload == 21) );
    ok = ( (ok) &&
           (topic == "sensor") );  // source untouched

    return ok;
}

/*
tests_message_move_ctor
  Verifies construction by moving both fields.
  Tests the following:
  - the topic and payload land in the message
  - the moved-from topic really was moved (it is left empty by libstdc++'s
    small-string move; asserted only as "not the original value")
*/
bool
tests_message_move_ctor()
{
    std::string topic   = "a-long-topic-name-defeating-sso-optimisation";
    int         payload = 9;

    message m(std::move(topic),
              std::move(payload));  // rvalues -> move overload

    bool ok = true;

    ok = ( (ok) &&
           (m.m_topic == "a-long-topic-name-defeating-sso-optimisation") );
    ok = ( (ok) &&
           (m.m_payload == 9) );
    ok = ( (ok) &&
           (topic.empty()) );  // the source string was moved out of

    return ok;
}

/*
tests_message_typedefs
  Verifies the exported type aliases.
  Tests the following:
  - topic_type and payload_type name the template arguments
  - the members have those types
*/
bool
tests_message_typedefs()
{
    D_STATIC_ASSERT((std::is_same<message::topic_type, std::string>::value),
                    "topic_type");
    D_STATIC_ASSERT((std::is_same<message::payload_type, int>::value),
                    "payload_type");
    D_STATIC_ASSERT((std::is_same<decltype(message().m_topic),
                                  std::string>::value),
                    "topic member");
    D_STATIC_ASSERT((std::is_same<decltype(message().m_payload), int>::value),
                    "payload member");

    return ( std::is_same<message::topic_type, std::string>::value &&
             std::is_same<message::payload_type, int>::value );
}

NS_END  // testing
NS_END  // djinterp


#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER
