/*******************************************************************************
* djinterp [event]                              event_common_tests_detection.cpp
*
*   Section III - EVENT TAG DETECTION. Covers the internal detection traits that
* classify a candidate event tag: has_payload_type (the payload's spelling),
* has_event_payload, the event_payload picker, has_event_name (a static name()
* returning const char*), and is_tuple. A tag with only an args_type, the
* spelling the payload no longer takes, is not an event. Each trait is probed
* with a positive case, a negative case, and - where it matters - a
* cv/reference-qualified case to confirm clean_t strips qualifiers.
*
*
* requires:  C++20
* path:      /tests/djinterp/cpp/event/event_common_tests_detection.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.06.29
*                                                            revised: 2026.12.21
*******************************************************************************/

// djinterp
#include "event_common_tests.hpp"  // corresponding header


NS_DJINTERP
NS_TESTING

// tests_has_payload_type
bool tests_has_payload_type()
{
    bool ok = true;

    // positive: the canonical `payload_type` spelling is present.
    ok = D_EC_CHECK(internal::has_payload_type<DEvUnary>::value) && ok;
    ok = D_EC_CHECK(internal::has_payload_type<DEvEmpty>::value) && ok;
    ok = D_EC_CHECK(internal::has_payload_type<DEvBoth>::value) && ok;

    // negative: args_type-only and non-event tags have no `payload_type`.
    ok = D_EC_CHECK(!internal::has_payload_type<DEvLegacy>::value) && ok;
    ok = D_EC_CHECK(!internal::has_payload_type<DEvPlain>::value) && ok;

    // cv/reference qualifiers are stripped before detection.
    ok = D_EC_CHECK(internal::has_payload_type<const DEvUnary&>::value
                ) && ok;

    return ok;
}

// tests_has_event_payload
bool tests_has_event_payload()
{
    bool ok = true;

    // a payload_type satisfies has_event_payload.
    ok = D_EC_CHECK(internal::has_event_payload<DEvUnary>::value) && ok;
    ok = D_EC_CHECK(internal::has_event_payload<DEvBoth>::value) && ok;
    ok = D_EC_CHECK(internal::has_event_payload<DEvEmpty>::value) && ok;

    // a tag with only an args_type, or with neither, does not.
    ok = D_EC_CHECK(!internal::has_event_payload<DEvLegacy>::value) && ok;
    ok = D_EC_CHECK(!internal::has_event_payload<DEvPlain>::value) && ok;

    return ok;
}

// tests_event_payload_select
bool tests_event_payload_select()
{
    bool ok = true;

    // the payload_type is the payload.
    ok = D_EC_CHECK((std::is_same<
                        internal::event_payload<DEvUnary>::type,
                        std::tuple<int>
                    >::value)
                ) && ok;

    // an args_type beside the payload_type is not read.
    ok = D_EC_CHECK((std::is_same<
                        internal::event_payload<DEvBoth>::type,
                        std::tuple<int>
                    >::value)
                ) && ok;

    // qualifiers stripped before selection.
    ok = D_EC_CHECK((std::is_same<
                        internal::event_payload<const DEvUnary&>::type,
                        std::tuple<int>
                    >::value)
                ) && ok;

    return ok;
}

// tests_has_event_name
bool tests_has_event_name()
{
    bool ok = true;

    // positive: a static name() returning const char*.
    ok = D_EC_CHECK(internal::has_event_name<DEvUnary>::value) && ok;

    // negative: no name() member at all.
    ok = D_EC_CHECK(!internal::has_event_name<DEvUnnamed>::value) && ok;

    // negative: name() exists but returns the wrong type (not const char*).
    ok = D_EC_CHECK(!internal::has_event_name<DEvBadname>::value) && ok;

    // qualifiers stripped before detection.
    ok = D_EC_CHECK(internal::has_event_name<const DEvUnary&>::value) && ok;

    return ok;
}

// tests_is_tuple
bool tests_is_tuple()
{
    bool ok = true;

    // positive: any std::tuple specialization, including the empty tuple.
    ok = D_EC_CHECK(internal::is_tuple<std::tuple<> >::value) && ok;
    ok = D_EC_CHECK(internal::is_tuple<std::tuple<int, char> >::value) && ok;

    // negative: scalars and other tuple-like aggregates are not std::tuple.
    ok = D_EC_CHECK(!internal::is_tuple<int>::value) && ok;
    ok = D_EC_CHECK(!internal::is_tuple<std::pair<int, int> >::value) && ok;
    ok = D_EC_CHECK(!internal::is_tuple<std::array<int, 3> >::value) && ok;

    return ok;
}

NS_END  // testing
NS_END  // djinterp
