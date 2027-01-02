/*******************************************************************************
* djinterp [functional]                             interpolate_tests_replay.cpp
*
* Section 2.3 - DReplayScanner: replays a pre-scanned piece cache instead of
* re-deriving it from the text.  Verifies it reproduces a scan exactly, handles
* an empty cache, and exposes the scanner typedefs.
*
*
* requires:  C++20
* path:      /tests/djinterp/cpp/functional/interpolate_tests_replay.cpp
* link(s):   TBA
* author(s): TBA                                             created: 2026.07.08
*                                                            revised: 2026.12.29
*******************************************************************************/

// std
#include <type_traits>  // std::is_same
#include <vector>       // std::vector
// djinterp
#include "../../../../inc/djinterp/cpp/djinterp.hpp"  // framework root
#include "interpolate_tests.hpp"  // the suite's declarations


NS_DJINTERP
NS_TESTING

#if D_ENV_LANG_IS_CPP17_OR_HIGHER

using replay_t = ::djinterp::DReplayScanner<char>;

/*
test_replay_from_scan
  Replaying a cache reproduces the exact scanned sequence.
*/
bool
test_replay_from_scan()
{
    const auto _cache = scan_all(::djinterp::DBraceScanner<char>("a{b}c"));
    const auto _v = scan_all(replay_t(_cache));

    D_INTERP_CHECK(_v.size() == _cache.size());
    D_INTERP_CHECK(_v.size() == 3);
    D_INTERP_CHECK( (!_v[0].is_key()) &&
                    (_v[0].m_span == "a") );
    D_INTERP_CHECK( (_v[1].is_key()) &&
                    (_v[1].m_key == "b") );
    D_INTERP_CHECK( (!_v[2].is_key()) &&
                    (_v[2].m_span == "c") );

    return true;
}

/*
test_replay_key_fidelity
  A single-key cache round-trips name and raw.
*/
bool
test_replay_key_fidelity()
{
    const auto _cache = scan_all(::djinterp::DBraceScanner<char>("{ name }"));
    const auto _v = scan_all(replay_t(_cache));

    D_INTERP_CHECK(_v.size() == 1);
    D_INTERP_CHECK(_v[0].is_key());
    D_INTERP_CHECK(_v[0].m_key == "name");
    D_INTERP_CHECK(_v[0].m_raw == "{ name }");

    return true;
}

/*
test_replay_empty
  An empty cache yields no pieces.
*/
bool
test_replay_empty()
{
    const std::vector<::djinterp::DPiece<char>> _empty;
    const auto _v = scan_all(replay_t(_empty));

    D_INTERP_CHECK(_v.empty());

    return true;
}

/*
test_replay_typedefs
  The scanner exposes the framework scanner typedefs.
*/
bool
test_replay_typedefs()
{
    D_STATIC_ASSERT((std::is_same<replay_t::input_type, char>::value),
                    "input_type");
    D_STATIC_ASSERT((std::is_same<replay_t::result_type,
                                  ::djinterp::DPiece<char>>::value),
                    "result_type");

    return true;
}

#endif  // D_ENV_LANG_IS_CPP17_OR_HIGHER

/*
replay_block
  This file's block of the suite: its name, what it covers and its tests.
*/
dt::DBlockSpec
replay_block()
{
#if D_ENV_LANG_IS_CPP17_OR_HIGHER
    return dt::DBlockSpec{
        "replay_scanner",
        "replaying a pre-scanned piece cache",
        {
            { "from_scan",     "replaying a cache reproduces the scan exactly",  &test_replay_from_scan },
            { "key_fidelity",  "a cached key round-trips its name and raw slice", &test_replay_key_fidelity },
            { "empty",         "an empty cache yields no pieces",                &test_replay_empty },
            { "typedefs",      "the scanner exposes the scanner typedefs",       &test_replay_typedefs }
        }
    };
#else
    return dt::DBlockSpec{ "replay_scanner",
                           "replay scanner (requires C++17)",
                           {} };
#endif
}

NS_END  // testing
NS_END  // djinterp
