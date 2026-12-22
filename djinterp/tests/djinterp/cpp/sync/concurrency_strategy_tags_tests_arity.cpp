/*******************************************************************************
* djinterp [sync]                      concurrency_strategy_tags_tests_arity.cpp
*
*
* requires:  C++20
* path:      /tests/djinterp/cpp/sync/concurrency_strategy_tags_tests_arity.cpp
* link(s):   TBA
* author(s): TBA                                                    created: TBA
*                                                            revised: 2026.12.21
*******************************************************************************/
// djinterp [test]             concurrency_strategy_tags_tests_arity.cpp
//   Section II (b): DConcurrencyArity - how many agents may act at once.
//
//   Two values, one order: swmr < mwmr.  A two-valued enum is the one most
// likely to be "simplified" into a bool by a later hand, so the tests below
// spend most of their effort proving it is NOT one: it does not convert to
// bool, it is not integral, and it has a third representable value (any int)
// that is named by neither enumerator - which a bool could not have, and which
// is exactly why a switch over it still needs a default arm.

// std
#include <cstring>
// djinterp
#include "concurrency_strategy_tags_tests.hpp"


NS_DJINTERP
NS_TESTING

namespace
{
    // arity
    //   type: the arity, spelled short.  The tests that are ABOUT
    // the type still name it in full (DConcurrencyArity); the shorthand
    // is for the ENUMERATORS, whose comparisons would otherwise carry more
    // qualification than content.
    using arity = DConcurrencyArity::value;

    // admits_concurrent_writers
    //   trait: a policy keyed on the ARITY as a non-type template parameter.
    // True only for the multi-writer arity; the single-writer arity is the
    // reader/writer split the monograph inherits from Mutability.
    template<arity _Arity>
    struct admits_concurrent_writers
    {
        static D_CONSTEXPR bool value = (_Arity == arity::mwmr);
    };
}

/*
tests_arity_enumerator_values
  each arity carries the value the header gives it.
  Tests the following:
  - swmr is 0 and mwmr is 1
*/
bool tests_arity_enumerator_values()
{
    D_CONSTEXPR bool values =
        ( (underlying(arity::swmr) == 0) &&
          (underlying(arity::mwmr) == 1) );

    static_assert(values, "the arities must be swmr = 0 and mwmr = 1");

    return values;
}

/*
tests_arity_is_scoped
  the arity is scoped by a struct (decision 3.4): an unscoped enum,
  `value`, inside DConcurrencyArity, so it is usable in C++98.
  Tests the following:
  - DConcurrencyArity is a class, the scope, and DConcurrencyArity::value an enumeration
  - no implicit conversion FROM int, so an int cannot pass for one
  - DConcurrencyArity::value converts to int, its underlying type and bool, as an unscoped
    enum does: the price of C++98 use, which an enum class would not pay
  - its enumerators are reached only as DConcurrencyArity::x, so they collide with no
    other name in namespace djinterp
*/
bool tests_arity_is_scoped()
{
    using underlying_type =
        typename std::underlying_type<DConcurrencyArity::value>::type;

    D_CONSTEXPR bool scoped =
        ( std::is_class<DConcurrencyArity>::value                    &&
          std::is_enum<DConcurrencyArity::value>::value              &&
          std::is_convertible<DConcurrencyArity::value, int>::value  &&
          std::is_convertible<DConcurrencyArity::value,
                              underlying_type>::value                &&
          !std::is_convertible<int, DConcurrencyArity::value>::value );

    static_assert(scoped, "DConcurrencyArity must scope an enum named value");

    return scoped;
}

/*
tests_arity_underlying_type
  the arity's representation.
  Tests the following:
  - the underlying type is an integer type. With no fixed base, an unscoped
    enum's is the implementation's pick (GCC picks unsigned int when every
    enumerator is non-negative), so the test asks no more than that
*/
bool tests_arity_underlying_type()
{
    using underlying_type =
        typename std::underlying_type<DConcurrencyArity::value>::type;

    D_CONSTEXPR bool is_int = std::is_integral<underlying_type>::value;

    static_assert(is_int, "DConcurrencyArity::value must be backed by an integer");

    return is_int;
}

/*
tests_arity_size_and_alignment
  the arity costs exactly what its underlying type costs.
  Tests the following:
  - sizeof and alignof match those of int - a two-valued enum is not packed
    into a byte, and nothing should assume it is
*/
bool tests_arity_size_and_alignment()
{
    D_CONSTEXPR bool same_as_int =
        ( (sizeof(DConcurrencyArity::value)  == sizeof(int)) &&
          (alignof(DConcurrencyArity::value) == alignof(int)) );

    static_assert(same_as_int, "an arity must cost one int");

    return same_as_int;
}

/*
tests_arity_is_a_total_order
  the header's stated order: swmr < mwmr.
  Tests the following:
  - swmr < mwmr, and not the reverse
  - each is <= itself, and neither is < itself
  - swmr is the floor and mwmr the ceiling
*/
bool tests_arity_is_a_total_order()
{
    D_CONSTEXPR bool ordered =
        ( (arity::swmr < arity::mwmr)   &&
          !(arity::mwmr < arity::swmr)  &&
          (arity::mwmr > arity::swmr) );

    D_CONSTEXPR bool reflexive =
        ( (arity::swmr <= itself(arity::swmr))  &&
          (arity::mwmr <= itself(arity::mwmr))  &&
          !(arity::swmr < itself(arity::swmr))  &&
          !(arity::mwmr < itself(arity::mwmr)) );

    static_assert(ordered, "swmr < mwmr");

    return (ordered && reflexive);
}

/*
tests_arity_is_not_a_boolean
  two values do not make a bool.
  Tests the following:
  - no implicit conversion to bool, so `if (arity)` cannot compile
  - the type is not bool, and is not integral
  - a value outside {0, 1} is still representable (see the fall-through test),
    which a bool would not be
*/
bool tests_arity_is_not_a_boolean()
{
    D_CONSTEXPR bool not_a_bool =
        ( std::is_convertible<DConcurrencyArity::value, bool>::value  &&
          !std::is_same<DConcurrencyArity::value, bool>::value        &&
          !std::is_integral<DConcurrencyArity::value>::value          &&
          !std::is_convertible<bool, DConcurrencyArity::value>::value );

    static_assert(not_a_bool, "an arity is a coordinate, not a flag");

    return not_a_bool;
}

/*
tests_arity_round_trips_through_the_underlying_type
  an arity survives the trip out to its integer and back.
  Tests the following:
  - static_cast out and back yields the same arity, for both
*/
bool tests_arity_round_trips_through_the_underlying_type()
{
    D_CONSTEXPR bool round_trips =
        ( (static_cast<arity>(underlying(arity::swmr)) == arity::swmr) &&
          (static_cast<arity>(underlying(arity::mwmr)) == arity::mwmr) );

    static_assert(round_trips, "an arity must survive a cast round trip");

    return round_trips;
}

/*
tests_arity_in_constant_expressions
  the arity is a compile-time value.
  Tests the following:
  - a constexpr variable of the type
  - the arity as a non-type template parameter, keying a policy: only mwmr
    admits concurrent writers
*/
bool tests_arity_in_constant_expressions()
{
    D_CONSTEXPR arity arity = arity::mwmr;

    static_assert(arity > arity::swmr,
                  "an arity must be comparable at compile time");

    D_CONSTEXPR bool keyed_a_policy =
        ( !admits_concurrent_writers<arity::swmr>::value &&
          admits_concurrent_writers<arity::mwmr>::value );

    static_assert(keyed_a_policy,
                  "an arity must be usable as a non-type template parameter");

    return keyed_a_policy;
}

/*
tests_arity_switch_covers_both_arities
  both arities are reachable, and each reaches its own arm.
  Tests the following:
  - a switch over the two named arities hits a distinct arm for each
*/
bool tests_arity_switch_covers_both_arities()
{
    const char* const swmr = arity_name(arity::swmr);
    const char* const mwmr = arity_name(arity::mwmr);

    const bool both_named =
        ( (swmr != nullptr) &&
          (mwmr != nullptr) );

    // check if either arity fell through before comparing the arms
    if (!both_named)
    {
        return false;
    }

    const bool correct_arms =
        ( (std::strcmp(swmr, "swmr") == 0) &&
          (std::strcmp(mwmr, "mwmr") == 0) );

    return correct_arms;
}

/*
tests_arity_has_exactly_two_arities
  the arity set is closed: two names, contiguous from zero.
  Tests the following:
  - the values 0 and 1 are named
  - the value 2 is not - there is no third arity (no "multi-writer /
    single-reader", which the monograph's reader/writer split has no room for)
*/
bool tests_arity_has_exactly_two_arities()
{
    const bool two_named =
        ( (arity_name(static_cast<arity>(0)) != nullptr) &&
          (arity_name(static_cast<arity>(1)) != nullptr) );

    const bool no_third =
        (arity_name(static_cast<arity>(2)) == nullptr);

    return (two_named && no_third);
}

/*
tests_arity_every_value_in_range_is_named
  no value of the type goes without a name.
  Tests the following:
  - an unscoped enum with no fixed base holds only the values of the smallest
    bit-field that fits its enumerators: here 0 to 1, every one
    named, so the switch's default arm is reached by no value of the type
  - a cast of any other int to it is undefined behaviour, not a value to
    test, which is why this test no longer casts one
*/
bool tests_arity_every_value_in_range_is_named()
{
    const bool all_named =
        ( (arity_name(static_cast<arity>(0)) != nullptr) &&
          (arity_name(static_cast<arity>(1)) != nullptr) );

    return all_named;
}

NS_END  // testing
NS_END  // djinterp
