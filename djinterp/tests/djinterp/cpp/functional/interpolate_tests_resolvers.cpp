/*******************************************************************************
* djinterp [functional]                          interpolate_tests_resolvers.cpp
*
* Section 3 (leaf resolvers) - DEmptyResolver (identity: everything misses),
* DMapResolver (linear {key,value} lookup; a miss is a real miss), and
* DLookupResolver (adapt an always-hit callable, owning its produced value),
* plus the bindings / lookup factories and the resolvers' value types.
*
*
* requires:  C++20
* path:      /tests/djinterp/cpp/functional/interpolate_tests_resolvers.cpp
* link(s):   TBA
* author(s): TBA                                             created: 2026.07.08
*                                                            revised: 2026.12.29
*******************************************************************************/

// std
#include <string>       // std::string
#include <type_traits>  // std::is_same
// djinterp
#include "../../../../inc/djinterp/cpp/djinterp.hpp"  // framework root
#include "interpolate_tests.hpp"  // the suite's declarations


NS_DJINTERP
NS_TESTING

#if D_ENV_LANG_IS_CPP17_OR_HIGHER

/*
test_empty_resolver
  The empty resolver misses on every key (the identity source).
*/
bool
test_empty_resolver()
{
    ::djinterp::DEmptyResolver<char> _e;

    D_INTERP_CHECK(!_e(sv("anything")).found());
    D_INTERP_CHECK(!_e(sv("")).found());

    return true;
}

/*
test_map_hit
  DMapResolver hits a bound key with its value.
*/
bool
test_map_hit()
{
    ::djinterp::DMapResolver<char> _m{ {"a", "1"}, {"b", "2"} };

    D_INTERP_CHECK( (_m(sv("a")).found()) &&
                    (_m(sv("a")).value() == "1") );
    D_INTERP_CHECK( (_m(sv("b")).found()) &&
                    (_m(sv("b")).value() == "2") );

    return true;
}

/*
test_map_miss
  An unbound key is a MISS (not an empty hit).
*/
bool
test_map_miss()
{
    ::djinterp::DMapResolver<char> _m{ {"a", "1"} };

    D_INTERP_CHECK(!_m(sv("c")).found());

    return true;
}

/*
test_map_first_wins
  On duplicate keys, the first binding wins (linear scan order).
*/
bool
test_map_first_wins()
{
    ::djinterp::DMapResolver<char> _m{ {"a", "1"}, {"a", "2"} };

    D_INTERP_CHECK(_m(sv("a")).value() == "1");

    return true;
}

/*
test_map_empty
  An empty binding list misses on everything.
*/
bool
test_map_empty()
{
    ::djinterp::DMapResolver<char> _m({});

    D_INTERP_CHECK(!_m(sv("a")).found());

    return true;
}

/*
test_bindings_factory
  The bindings() factory builds an equivalent DMapResolver.
*/
bool
test_bindings_factory()
{
    const auto _m = ::djinterp::bindings<char>({ {"k", "v"} });

    D_INTERP_CHECK( (_m(sv("k")).found()) &&
                    (_m(sv("k")).value() == "v") );
    D_INTERP_CHECK(!_m(sv("nope")).found());

    return true;
}

/*
test_lookup_always_hit
  DLookupResolver ALWAYS hits (a missing key still resolves), via its
callable.
*/
bool
test_lookup_always_hit()
{
    ::djinterp::DLookupResolver<char, DWrapFn> _lr{ DWrapFn{} };

    D_INTERP_CHECK(_lr(sv("x")).found());
    D_INTERP_CHECK(_lr(sv("x")).value() == "[x]");
    // even a "missing" key hits - the always-hit contract
    D_INTERP_CHECK(_lr(sv("missing")).found());
    D_INTERP_CHECK(_lr(sv("missing")).value() == "[missing]");

    return true;
}

/*
test_lookup_factory
  The lookup() factory builds an equivalent DLookupResolver.
*/
bool
test_lookup_factory()
{
    const auto _lr = ::djinterp::lookup<char>(DWrapFn{});

    D_INTERP_CHECK( (_lr(sv("y")).found()) &&
                    (_lr(sv("y")).value() == "[y]") );

    return true;
}

/*
test_resolver_value_types
  The resolvers advertise their value types (view for map/empty, owning string
for lookup).
*/
bool
test_resolver_value_types()
{
    D_STATIC_ASSERT((std::is_same<::djinterp::DMapResolver<char>::value_type,
                                  sv>::value),
                    "map_resolver yields views");
    D_STATIC_ASSERT(
        (std::is_same<::djinterp::DLookupResolver<char, DWrapFn>::value_type,
                      std::string>::value),
        "lookup_resolver owns a string value");
    D_STATIC_ASSERT((std::is_same<::djinterp::DEmptyResolver<char>::view_type,
                                  sv>::value),
                    "empty_resolver view_type is the view");

    return true;
}

#endif  // D_ENV_LANG_IS_CPP17_OR_HIGHER

/*
resolvers_block
  This file's block of the suite: its name, what it covers and its tests.
*/
dt::DBlockSpec
resolvers_block()
{
#if D_ENV_LANG_IS_CPP17_OR_HIGHER
    return dt::DBlockSpec{
        "resolvers",
        "empty / map / lookup leaf resolvers and their factories",
        {
            { "empty",         "empty_resolver misses on every key",              &test_empty_resolver },
            { "map_hit",       "map_resolver hits a bound key with its value",     &test_map_hit },
            { "map_miss",      "an unbound key is a real miss",                    &test_map_miss },
            { "map_first_wins", "on duplicate keys the first binding wins",         &test_map_first_wins },
            { "map_empty",     "an empty binding list misses on everything",       &test_map_empty },
            { "bindings",      "the bindings() factory builds a map_resolver",     &test_bindings_factory },
            { "lookup_hit",    "lookup_resolver always hits via its callable",     &test_lookup_always_hit },
            { "lookup",        "the lookup() factory builds a lookup_resolver",    &test_lookup_factory },
            { "value_types",   "map/empty yield views, lookup owns a string",      &test_resolver_value_types }
        }
    };
#else
    return dt::DBlockSpec{ "resolvers", "leaf resolvers (requires C++17)", {} };
#endif
}

NS_END  // testing
NS_END  // djinterp
