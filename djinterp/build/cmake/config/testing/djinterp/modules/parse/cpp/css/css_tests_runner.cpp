/*******************************************************************************
* djinterp [parse]                                          css_tests_runner.cpp
*
*   The runner for parse's CSS suite: it selects the spec face of the suite
* header and hands css_spec() to DTest's run_module, whose exit code is
* main's. The section units, which define the tests, include the same header
* without DTEST_SPEC_MODE. Below C++11, where the suite is empty, it runs
* nothing and succeeds.
*
*
* requires:  C++11 <--> C++26
* path:      /build/cmake/config/testing/djinterp/modules/parse/cpp/css/css_tests_runner.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.24
*                                                            revised: 2026.12.24
*******************************************************************************/

// DTEST_SPEC_MODE
//   macro: selects the suite header's spec face.
#define DTEST_SPEC_MODE

// std
#include <string>  // std::string
// djinterp
#include "../../../../../../../../../tests/djinterp/modules/parse/cpp/css/css_tests.hpp"  // css_spec


/**
 * @brief Runs parse's CSS suite.
 *
 * @return 0 when every test passes, as run_module reports.
 */
int
main()
{
#if D_ENV_LANG_IS_CPP11_OR_HIGHER
    namespace dt = ::djinterp::test;
    namespace tt = ::djinterp::testing;

    dt::DTestOptionSet options = dt::default_test_options();

    return dt::run_module(tt::css_spec(),
                          "parse.css unit tests",
                          "Parse's CSS: the selector, declaration and "
                          "stylesheet parsers, the matcher over a host's "
                          "target views, and the engine's cascade.",
                          options);
#else
    return 0;
#endif
}
