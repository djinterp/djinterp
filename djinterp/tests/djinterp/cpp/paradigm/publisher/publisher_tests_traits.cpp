/*******************************************************************************
* djinterp [paradigm]                                 publisher_tests_traits.cpp
*
*   Tests of publisher.hpp's conformance traits (section 8) and its C++20
* concepts (section 9).
*
*
* requires:  C++20
* path:      /tests/djinterp/cpp/paradigm/publisher/publisher_tests_traits.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.07.11
*                                                            revised: 2026.12.29
*******************************************************************************/
// djinterp [test] : publisher_tests_traits.cpp
//   The conformance traits (section 8) and the C++20 concepts (section 9).
// These live at djinterp:: top level rather than in a traits sub-namespace,
// matching the flat convention the paradigm headers use.
//
//   Each SFINAE detector is exercised against a conforming broker (the bus) and
// against a type that cannot possibly satisfy it (int). is_subscription draws a
// finer distinction worth pinning: subscription and DScopedSubscription both
// expose active() + unsubscribe(), so both satisfy it, but DScopedSubscriptions
// - which offers only unsubscribe_all() and no active() - does NOT, even though
// it is very much part of the handle family.

// FLOOR, FOR NOW: below C++11, publisher's floor, this unit is empty, as
// publisher.hpp is (README rule 5).
#include "../../../../../inc/djinterp/env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// std
#include <string>  // std::string
// djinterp
#include "../../../../../inc/djinterp/cpp/djinterp.hpp"  // framework root
#include "publisher_tests.hpp"  // the suite's declarations


NS_DJINTERP
NS_TESTING

/*
tests_trait_has_subscribe
  Verifies pubsub_has_subscribe detects subscribe(topic, handler).
  Tests the following:
  - true for a bus, false for a non-broker type
*/
bool
tests_trait_has_subscribe()
{
    D_STATIC_ASSERT(pubsub_has_subscribe<string_bus>::value,
                    "bus subscribes");
    D_STATIC_ASSERT(!pubsub_has_subscribe<int>::value,
                    "int does not");

    return ( (pubsub_has_subscribe<string_bus>::value) &&
             (!pubsub_has_subscribe<int>::value) );
}

/*
tests_trait_has_publish
  Verifies pubsub_has_publish detects publish(topic, payload).
  Tests the following:
  - true for a bus, false for a non-broker type
*/
bool
tests_trait_has_publish()
{
    D_STATIC_ASSERT(pubsub_has_publish<string_bus>::value,
                    "bus publishes");
    D_STATIC_ASSERT(!pubsub_has_publish<int>::value,
                    "int does not");

    return ( (pubsub_has_publish<string_bus>::value) &&
             (!pubsub_has_publish<int>::value) );
}

/*
tests_trait_has_unsubscribe
  Verifies pubsub_has_unsubscribe detects unsubscribe(token).
  Tests the following:
  - true for a bus, false for a non-broker type
*/
bool
tests_trait_has_unsubscribe()
{
    D_STATIC_ASSERT(pubsub_has_unsubscribe<string_bus>::value,
                    "bus unsubscribes");
    D_STATIC_ASSERT(!pubsub_has_unsubscribe<int>::value,
                    "int does not");

    return ( (pubsub_has_unsubscribe<string_bus>::value) &&
             (!pubsub_has_unsubscribe<int>::value) );
}

/*
tests_trait_is_broker
  Verifies the composite broker protocol trait.
  Tests the following:
  - a bus satisfies all three requirements and so is a broker
  - a non-broker type is not
  - a subscription handle - which has unsubscribe() but neither subscribe nor
    publish - is not mistaken for a broker
*/
bool
tests_trait_is_broker()
{
    D_STATIC_ASSERT(is_broker<string_bus>::value,
                    "bus is a broker");
    D_STATIC_ASSERT(!is_broker<int>::value,
                    "int is not");

    bool ok = true;

    ok = ( (ok) &&
           ( is_broker<string_bus>::value) );
    ok = ( (ok) &&
           (!is_broker<int>::value) );
    ok = ( (ok) &&
           (!is_broker<DSubscription>::value) );  // a handle is not a broker

    return ok;
}

/*
tests_trait_is_broker_v
  Verifies the is_broker_v alias.
  Tests the following:
  - the _v alias mirrors is_broker<>::value for conforming and non-conforming
*/
bool
tests_trait_is_broker_v()
{
    bool ok = true;

    // the alias exists where publisher.hpp defines it: with variable
    // templates, C++14 and up
#if D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES
    ok = ( (ok) &&
           (is_broker_v<string_bus> == is_broker<string_bus>::value) );
    ok = ( (ok) &&
           (is_broker_v<int> == is_broker<int>::value) );
    ok = ( (ok) &&
           ( is_broker_v<string_bus>) );
    ok = ( (ok) &&
           (!is_broker_v<int>) );
#endif  // D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES

    return ok;
}

/*
tests_trait_is_subscription
  Verifies the subscription-handle protocol trait (active + unsubscribe).
  Tests the following:
  - a subscription satisfies it
  - a DScopedSubscription satisfies it too (it forwards both members)
  - DScopedSubscriptions does NOT: it exposes unsubscribe_all(), not
    unsubscribe(), and has no active()
  - an unrelated type does not
*/
bool
tests_trait_is_subscription()
{
    D_STATIC_ASSERT(is_subscription<DSubscription>::value,
                    "handle");
    D_STATIC_ASSERT(is_subscription<DScopedSubscription>::value,
                    "RAII guard");
    D_STATIC_ASSERT(!is_subscription<DScopedSubscriptions>::value,
                    "the group is not");
    D_STATIC_ASSERT(!is_subscription<int>::value,
                    "int is not");

    bool ok = true;

    ok = ( (ok) &&
           ( is_subscription<DSubscription>::value) );
    ok = ( (ok) &&
           ( is_subscription<DScopedSubscription>::value) );
    ok = ( (ok) &&
           (!is_subscription<DScopedSubscriptions>::value) );
    ok = ( (ok) &&
           (!is_subscription<int>::value) );
    ok =
        ( (ok) &&
          (!is_subscription<string_bus>::value) );  // a broker is not a handle

    return ok;
}

/*
tests_trait_is_subscription_v
  Verifies the is_subscription_v alias.
  Tests the following:
  - the _v alias mirrors is_subscription<>::value across the handle family
*/
bool
tests_trait_is_subscription_v()
{
    bool ok = true;

    // as is_broker_v: C++14 and up
#if D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES
    ok = ( (ok) &&
           (is_subscription_v<DSubscription> ==
            is_subscription<DSubscription>::value) );
    ok = ( (ok) &&
           (is_subscription_v<DScopedSubscriptions> ==
            is_subscription<DScopedSubscriptions>::value) );
    ok = ( (ok) &&
           ( is_subscription_v<DSubscription>) );
    ok = ( (ok) &&
           (!is_subscription_v<int>) );
#endif  // D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES

    return ok;
}

/*
tests_concept_broker_type
  Verifies the C++20 broker_type concept.
  Tests the following:
  - satisfied by a bus and not by a non-broker type (C++20+)
*/
bool
tests_concept_broker_type()
{
#if ( defined(D_ENV_CPP_FEATURE_LANG_CONCEPTS) &&                             \
      (D_ENV_CPP_FEATURE_LANG_CONCEPTS == 1) )
    D_STATIC_ASSERT(broker_type<string_bus>,
                    "bus conforms");
    D_STATIC_ASSERT(!broker_type<int>,
                    "int does not");

    return ( (broker_type<string_bus>) &&
             (!broker_type<int>) );
#else
    return true;
#endif
}

/*
tests_concept_handler_for
  Verifies the C++20 publisher_handler_for concept.
  Tests the following:
  - satisfied by a callable invocable as void(topic, payload) - both the shared
    recorder functor and a lambda
  - not satisfied by a non-invocable type (C++20+)
*/
bool
tests_concept_handler_for()
{
#if ( defined(D_ENV_CPP_FEATURE_LANG_CONCEPTS) &&                             \
      (D_ENV_CPP_FEATURE_LANG_CONCEPTS == 1) )
    auto lam = [](const std::string&, const int&)
    {};

    D_STATIC_ASSERT((publisher_handler_for<recorder, std::string, int>),
                    "functor");
    D_STATIC_ASSERT((publisher_handler_for<decltype(lam), std::string, int>),
                    "lambda");
    D_STATIC_ASSERT((!publisher_handler_for<int, std::string, int>),
                    "int is not");

    return ( (publisher_handler_for<recorder, std::string, int>)       &&
             (publisher_handler_for<decltype(lam), std::string, int>)  &&
             (!publisher_handler_for<int, std::string, int>) );
#else
    return true;
#endif
}

NS_END  // testing
NS_END  // djinterp


#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER
