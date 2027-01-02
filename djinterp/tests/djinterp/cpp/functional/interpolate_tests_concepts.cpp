/*******************************************************************************
* djinterp [functional]                           interpolate_tests_concepts.cpp
*
* Section 9 (C++20) - the concept parallels of the scanner / resolver / sink
* contracts: scanner_for, resolver_for, sink_for.  Verifies each accepts the
* shipped models and rejects an unrelated type (int).  Gated on C++20: below it
* the block is emitted empty.
*
*
* requires:  C++20
* path:      /tests/djinterp/cpp/functional/interpolate_tests_concepts.cpp
* link(s):   TBA
* author(s): TBA                                             created: 2026.07.08
*                                                            revised: 2026.12.29
*******************************************************************************/

// djinterp
#include "../../../../inc/djinterp/cpp/djinterp.hpp"  // framework root
#include "interpolate_tests.hpp"  // the suite's declarations


NS_DJINTERP
NS_TESTING

#if D_ENV_LANG_IS_CPP17_OR_HIGHER && D_ENV_CPP_FEATURE_LANG_CONCEPTS

/*
test_concepts_scanner_for
  scanner_for accepts every shipped scanner and rejects a non-scanner.
*/
bool
test_concepts_scanner_for()
{
    D_STATIC_ASSERT(::djinterp::scanner_for<::djinterp::DBraceScanner<char>>,
                    "brace_scanner models scanner_for");
    D_STATIC_ASSERT(::djinterp::scanner_for<::djinterp::DSigilScanner<char>>,
                    "sigil_scanner models scanner_for");
    D_STATIC_ASSERT(::djinterp::scanner_for<::djinterp::DReplayScanner<char>>,
                    "replay_scanner models scanner_for");
    D_STATIC_ASSERT(!::djinterp::scanner_for<int>,
                    "int is not a scanner");

    D_INTERP_CHECK(::djinterp::scanner_for<::djinterp::DBraceScanner<char>>);
    D_INTERP_CHECK(::djinterp::scanner_for<::djinterp::DSigilScanner<char>>);
    D_INTERP_CHECK(::djinterp::scanner_for<::djinterp::DReplayScanner<char>>);
    D_INTERP_CHECK(!::djinterp::scanner_for<int>);

    return true;
}

/*
test_concepts_resolver_for
  resolver_for accepts the resolvers and rejects a non-resolver.
*/
bool
test_concepts_resolver_for()
{
    D_STATIC_ASSERT(::djinterp::resolver_for<::djinterp::DMapResolver<char>>,
                    "map_resolver models resolver_for");
    D_STATIC_ASSERT(::djinterp::resolver_for<::djinterp::DEmptyResolver<char>>,
                    "empty_resolver models resolver_for");
    D_STATIC_ASSERT(
        (::djinterp::resolver_for<::djinterp::DLookupResolver<char, DWrapFn>>),
        "lookup_resolver models resolver_for");
    D_STATIC_ASSERT(!::djinterp::resolver_for<int>,
                    "int is not a resolver");

    D_INTERP_CHECK(::djinterp::resolver_for<::djinterp::DMapResolver<char>>);
    D_INTERP_CHECK(::djinterp::resolver_for<::djinterp::DEmptyResolver<char>>);
    D_INTERP_CHECK(!::djinterp::resolver_for<int>);

    return true;
}

/*
test_concepts_sink_for
  sink_for accepts the string sink and rejects a non-sink.
*/
bool
test_concepts_sink_for()
{
    D_STATIC_ASSERT(::djinterp::sink_for<::djinterp::DInterpStringSink<char>>,
                    "interp_string_sink models sink_for");
    D_STATIC_ASSERT(!::djinterp::sink_for<int>,
                    "int is not a sink");

    D_INTERP_CHECK(::djinterp::sink_for<::djinterp::DInterpStringSink<char>>);
    D_INTERP_CHECK(!::djinterp::sink_for<int>);

    return true;
}

#endif  // D_ENV_LANG_IS_CPP17_OR_HIGHER && D_ENV_CPP_FEATURE_LANG_CONCEPTS

/*
concepts_block
  This file's block of the suite: its name, what it covers and its tests.
*/
dt::DBlockSpec
concepts_block()
{
#if D_ENV_LANG_IS_CPP17_OR_HIGHER && D_ENV_CPP_FEATURE_LANG_CONCEPTS
    return dt::DBlockSpec{
        "concepts",
        "the scanner_for / resolver_for / sink_for contract concepts",
        {
            { "scanner_for",  "scanner_for accepts scanners, rejects int",   &test_concepts_scanner_for },
            { "resolver_for", "resolver_for accepts resolvers, rejects int",  &test_concepts_resolver_for },
            { "sink_for",     "sink_for accepts the sink, rejects int",      &test_concepts_sink_for }
        }
    };
#else
    return dt::DBlockSpec{ "concepts",
                           "contract concepts (requires C++20)",
                           {} };
#endif
}

NS_END  // testing
NS_END  // djinterp
