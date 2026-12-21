/*******************************************************************************
* djinterp [event]                                event_common_tests_verdict.cpp
*
*   Section II - VERDICT (the set P).  Covers the `verdict` enum class and the
* `consumed` query: the enumerator values, the scoped-enum type properties,
* and the agreement between `consumed` and a direct comparison against
* DVerdict::consume.
*
*
* requires:  C++20
* path:      /tests/djinterp/cpp/event/event_common_tests_verdict.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.06.29
*                                                            revised: 2026.12.21
*******************************************************************************/

// djinterp
#include "event_common_tests.hpp"  // corresponding header


NS_DJINTERP
NS_TESTING

// tests_verdict_enumerators
bool tests_verdict_enumerators()
{
    bool ok = true;

    // the verdict set P is a two-point set ordered {pass, consume}; the
    // underlying values are the default 0 and 1 respectively.
    ok = D_EC_CHECK(static_cast<int>(DVerdict::pass) == 0) && ok;
    ok = D_EC_CHECK(static_cast<int>(DVerdict::consume) == 1) && ok;
    ok = D_EC_CHECK(DVerdict::pass != DVerdict::consume) && ok;

    return ok;
}

// tests_verdict_type_properties
bool tests_verdict_type_properties()
{
    bool ok = true;

    // verdict is a scoped enumeration: an enum that does NOT implicitly
    // convert to its underlying integer type.
    ok = D_EC_CHECK(std::is_enum<DVerdict>::value) && ok;
    ok = D_EC_CHECK(!std::is_convertible<DVerdict, int>::value) && ok;

    // an unspecified fixed underlying type defaults to int.
    ok = D_EC_CHECK(
        (std::is_same<std::underlying_type<DVerdict>::type, int>::value)
    ) && ok;

    return ok;
}

// tests_consumed_values
bool tests_consumed_values()
{
    bool ok = true;

    // consumed is true exactly when the verdict halts propagation.
    ok = D_EC_CHECK(consumed(DVerdict::consume)) && ok;
    ok = D_EC_CHECK(!consumed(DVerdict::pass)) && ok;

    return ok;
}

// tests_consumed_consistency
bool tests_consumed_consistency()
{
    bool ok = true;

    // consumed(_v) must agree with the direct comparison (_v == consume)
    // for every point of the verdict set.
    const DVerdict pass_v    = DVerdict::pass;
    const DVerdict consume_v = DVerdict::consume;

    ok = D_EC_CHECK(consumed(pass_v) == (pass_v == DVerdict::consume)) && ok;
    ok = D_EC_CHECK(consumed(consume_v) == (consume_v == DVerdict::consume)
                ) && ok;

    return ok;
}

NS_END  // testing
NS_END  // djinterp
