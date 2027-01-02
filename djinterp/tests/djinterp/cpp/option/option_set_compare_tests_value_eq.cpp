/*******************************************************************************
* djinterp [option]                        option_set_compare_tests_value_eq.cpp
*
*   Section V of the option_set_compare.hpp suite: option_set_value_eq, the
* parameterized value-equality trait.
*
*     option_set_value_eq<_A, _B, _Extract> / _v
*         - true iff _A and _B are key-congruent AND, at every key, the carriers
*           the extractor pulls compare equal (via carrier_eq).
*
*   _Extract has no default in the corrected header (the retired actual<> /
* default_ extractors are gone), so these tests supply the self-contained
* extract_cmp_val from the fixtures - an extractor over the local DCmpVal<>
* carrier.  That keeps the coverage honest: it exercises the trait's own logic
* (key-congruence gate + per-key carrier comparison, including the DValueAbsent
* path for keys with no carried value) rather than any retired vocabulary.
*
*   Cases: identical sets are equal; a reordering is still equal (congruence is
* order-insensitive and comparison is by key, not position); a single differing
* value breaks it; a differing key set breaks it before any value is compared;
* absent==absent at a key holds while present-vs-absent does not; two empty sets
* are (vacuously) equal; and an entry that expands to several options is compared
* by them, whichever set holds it.
*
*
* requires:  C++20
* path:      /tests/djinterp/cpp/option/option_set_compare_tests_value_eq.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.07.07
*                                                            revised: 2027.01.01
*******************************************************************************/

// djinterp
#include "option_set_compare_tests.hpp"  // corresponding header


NS_DJINTERP
NS_TESTING

namespace  // section-local set aliases (built on the fixtures)
{
    using DSetAb   = DOptionSet<DOption<cmp_key::a, DCmpVal<5>>,
                                DOption<cmp_key::b, DCmpVal<10>>>;
    using DSetAbR = DOptionSet<DOption<cmp_key::b, DCmpVal<10>>,   // reordered
                                DOption<cmp_key::a, DCmpVal<5>>>;
    using DSetAbX = DOptionSet<DOption<cmp_key::a, DCmpVal<5>>,    // b differs
                                DOption<cmp_key::b, DCmpVal<99>>>;
    // key c, not b
    using DSetAc   = DOptionSet<DOption<cmp_key::a, DCmpVal<5>>,
                                DOption<cmp_key::c, DCmpVal<10>>>;
    // no carriers
    using DSetBare = DOptionSet<DOption<cmp_key::a>,
                                DOption<cmp_key::b>>;
}

// value_eq_equal
//   identical sets are value-equal, and so is a reordering: congruence is
// order-insensitive and the per-key comparison matches by key, not position.
bool value_eq_equal()
{
    constexpr bool ok =
        option_set_value_eq_v<DSetAb, DSetAb,   extract_cmp_val>  &&
        option_set_value_eq_v<DSetAb, DSetAbR, extract_cmp_val>   &&
        // struct form
        option_set_value_eq<DSetAb, DSetAbR, extract_cmp_val>::value;

    static_assert(ok,
                  "value_eq: identical and reordered sets are equal (matched by key)");
    return ok;
}

// value_eq_value_differs
//   a single differing carried value at a shared key breaks equality.
bool value_eq_value_differs()
{
    constexpr bool ok = !option_set_value_eq_v<DSetAb, DSetAbX,
                                               extract_cmp_val>;

    static_assert(ok, "value_eq: one differing value at a key -> not equal");
    return ok;
}

// value_eq_keys_differ
//   a differing key set fails the congruence gate, so the sets are unequal
// regardless of the values present.
bool value_eq_keys_differ()
{
    constexpr bool ok = !option_set_value_eq_v<DSetAb, DSetAc, extract_cmp_val>;

    static_assert(ok,
                  "value_eq: differing key set -> not equal (congruence gate)");
    return ok;
}

// value_eq_absent_carrier
//   the DValueAbsent path: two sets whose keys carry no value are equal
// (absent==absent at each key), but a set with carriers is not equal to the
// bare set even though they are key-congruent (present vs absent).
bool value_eq_absent_carrier()
{
    constexpr bool ok =
        option_set_value_eq_v<DSetBare,
                              DOptionSet<DOption<cmp_key::a>,
                                         DOption<cmp_key::b>>,
                              extract_cmp_val> &&
        !option_set_value_eq_v<DSetAb, DSetBare, extract_cmp_val>;

    static_assert(ok,
                  "value_eq: absent==absent at a key; present vs absent -> not equal");
    return ok;
}

// value_eq_empty
//   two empty sets are key-congruent with nothing to compare, so they are
// (vacuously) value-equal.
bool value_eq_empty()
{
    constexpr bool ok =
        option_set_value_eq_v<DOptionSet<>, DOptionSet<>, extract_cmp_val>;

    static_assert(ok, "value_eq: two empty sets are (vacuously) equal");
    return ok;
}

// value_eq_expander
//   the values of an expander's options are compared, whichever of the two sets
// holds it, and a marker that adds nothing changes nothing.
bool value_eq_expander()
{
    using expanded = DOptionSet<DCmpMarker, DCmpExpanderValues>;

    constexpr bool ok =
        option_set_value_eq_v<expanded, DSetAb, extract_cmp_val>   &&
        option_set_value_eq_v<DSetAb, expanded, extract_cmp_val>   &&
        option_set_value_eq_v<expanded, expanded, extract_cmp_val> &&
        !option_set_value_eq_v<expanded, DSetAbX, extract_cmp_val> &&
        !option_set_value_eq_v<expanded, DSetAc, extract_cmp_val>  &&
        !option_set_value_eq_v<expanded, DSetBare, extract_cmp_val>;

    static_assert(ok,
                  "value_eq: an expander's values compared, on either side");
    return ok;
}

// ---------------------------------------------------------------------------
// block provider
// ---------------------------------------------------------------------------
::djinterp::test::DBlockSpec option_set_compare_value_eq_block()
{
    ::djinterp::test::DBlockSpec b;
    b.name       = "V. option_set_value_eq";
    b.descriptor =
        "parameterized value equality via a self-contained custom extractor";
    b.tests = {
        { "value_eq_equal",
          "identical and reordered sets are equal (matched by key)",
          &value_eq_equal },
        { "value_eq_value_differs",
          "one differing value at a key -> not equal",
          &value_eq_value_differs },
        { "value_eq_keys_differ",
          "differing key set -> not equal (congruence gate)",
          &value_eq_keys_differ },
        { "value_eq_absent_carrier",
          "absent==absent at a key; present vs absent -> not equal",
          &value_eq_absent_carrier },
        { "value_eq_empty",
          "two empty sets are (vacuously) equal",
          &value_eq_empty },
        { "value_eq_expander",
          "an expander's values are compared, on either side",
          &value_eq_expander },
    };
    return b;
}

NS_END  // testing
NS_END  // djinterp
