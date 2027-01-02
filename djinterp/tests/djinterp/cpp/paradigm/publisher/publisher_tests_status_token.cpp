/*******************************************************************************
* djinterp [paradigm]                           publisher_tests_status_token.cpp
*
*   Tests of publisher.hpp's status codes (section 1) and subscription token
* (section 2).
*
*
* requires:  C++20
* path:      /tests/djinterp/cpp/paradigm/publisher/publisher_tests_status_token.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.07.11
*                                                            revised: 2026.12.30
*******************************************************************************/
// djinterp [test] : publisher_tests_status_token.cpp
//   Status codes (section 1) and the subscription token (section 2): the
// standard publish status constants and the opaque, copyable registration id
// whose zero value is reserved to mean "no subscription".

// FLOOR, FOR NOW: below C++11, publisher's floor, this unit is empty, as
// publisher.hpp is (README rule 5).
#include "../../../../../inc/djinterp/env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// std
#include <type_traits>  // std::is_same
#include <vector>       // std::vector
// djinterp
#include "../../../../../inc/djinterp/cpp/djinterp.hpp"  // framework root
#include "publisher_tests.hpp"  // the suite's declarations
// re_std
#include "../../../../../inc/re_std/cpp/cstdint/cstdint.hpp"  // uint64_t


NS_DJINTERP
NS_TESTING

/*
tests_status_codes
  Verifies the standard publish status constants.
  Tests the following:
  - Ok / NoSubscribers / TopicNotFound / TokenNotFound / Rejected take their
    documented values
  - the user base sits above every reserved code
*/
bool
tests_status_codes()
{
    bool ok = true;

    ok = ( (ok) &&
           (DPubSubStatusOk == 0) );
    ok = ( (ok) &&
           (DPubSubStatusNoSubscribers == 1) );
    ok = ( (ok) &&
           (DPubSubStatusTopicNotFound == 2) );
    ok = ( (ok) &&
           (DPubSubStatusTokenNotFound == 3) );
    ok = ( (ok) &&
           (DPubSubStatusRejected == 4) );
    ok = ( (ok) &&
           (DPubSubStatusUserBase == 64) );
    ok = ( (ok) &&
           (DPubSubStatusUserBase > DPubSubStatusRejected) );

    return ok;
}

/*
tests_status_default_publish_codes
  Verifies which status codes the default routing actually emits. TopicNotFound
  and TokenNotFound are standard codes reserved for derived brokers; the default
  do_publish never produces them - an unknown topic is reported as
  NoSubscribers, not TopicNotFound.
  Tests the following:
  - a delivered publish reports Ok
  - a publish to an unknown topic reports NoSubscribers (not TopicNotFound)
*/
bool
tests_status_default_publish_codes()
{
    string_bus            b;
    std::vector<delivery> log;

    DSubscription s = b.subscribe("known",
                                  recorder(&log));

    bool ok = true;

    ok = ( (ok) &&
           (b.publish("known",
                      1) == DPubSubStatusOk) );
    ok = ( (ok) &&
           (b.publish("unknown",
                      1) == DPubSubStatusNoSubscribers) );
    ok = ( (ok) &&
           (b.publish("unknown",
                      1) != DPubSubStatusTopicNotFound) );

    return ok;
}

/*
tests_token_default
  Verifies the default-constructed token.
  Tests the following:
  - the default token carries id zero (the reserved "no subscription" value)
*/
bool
tests_token_default()
{
    DSubscriptionToken t;

    return (t.m_id == 0);
}

/*
tests_token_explicit
  Verifies the explicit-id constructor.
  Tests the following:
  - the supplied id is stored verbatim
*/
bool
tests_token_explicit()
{
    DSubscriptionToken t(42);

    return (t.m_id == 42);
}

/*
tests_token_valid
  Verifies the validity predicate.
  Tests the following:
  - a default (zero-id) token is invalid
  - a non-zero token is valid
*/
bool
tests_token_valid()
{
    DSubscriptionToken null_tok;
    DSubscriptionToken real_tok(1);

    return ( (!null_tok.valid()) &&
             (real_tok.valid()) );
}

/*
tests_token_equality
  Verifies the friend comparison operators.
  Tests the following:
  - tokens with the same id compare equal and not unequal
  - tokens with different ids compare unequal and not equal
*/
bool
tests_token_equality()
{
    DSubscriptionToken a(5);
    DSubscriptionToken b(5);
    DSubscriptionToken c(6);

    bool ok = true;

    ok = ( (ok) &&
           (a == b) );
    ok = ( (ok) &&
           (!(a != b)) );
    ok = ( (ok) &&
           (a != c) );
    ok = ( (ok) &&
           (!(a == c)) );

    return ok;
}

/*
tests_token_id_type
  Verifies the token's id type.
  Tests the following:
  - id_type is a 64-bit unsigned integer
  - the id member has that type
*/
bool
tests_token_id_type()
{
    D_STATIC_ASSERT(
        (std::is_same<DSubscriptionToken::id_type, re_std::uint64_t>::value),
        "id_type is uint64_t");
    D_STATIC_ASSERT((std::is_same<decltype(DSubscriptionToken().m_id),
                                  DSubscriptionToken::id_type>::value),
                    "the id member uses id_type");

    return std::is_same<DSubscriptionToken::id_type, re_std::uint64_t>::value;
}

NS_END  // testing
NS_END  // djinterp


#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER
