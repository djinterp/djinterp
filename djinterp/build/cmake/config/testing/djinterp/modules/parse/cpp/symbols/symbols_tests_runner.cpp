/*******************************************************************************
* djinterp [parse]                                      symbols_tests_runner.cpp
*
*   The runner for parse's symbols suite: it selects the spec face of the suite
* header and hands symbols_spec() to DTest's run_module, whose exit code is
* main's. The section units, which define the tests, include the same header
* without DTEST_SPEC_MODE. Below C++17, where the suite is empty, it runs
* nothing and succeeds.
*
*
* requires:  C++17 <--> C++26
* path:      /build/cmake/config/testing/djinterp/modules/parse/cpp/symbols/symbols_tests_runner.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.28
*                                                            revised: 2026.12.28
*******************************************************************************/

#define DTEST_SPEC_MODE

// std
#include <string>  // std::string
// djinterp
#include "../../../../../../../../../tests/djinterp/modules/parse/cpp/symbols/symbols_tests.hpp"  // symbols_spec


/**
 * @brief Runs parse's symbols suite.
 *
 * @return 0 when every test passes, as run_module reports.
 */
int
main()
{
#if D_ENV_LANG_IS_CPP17_OR_HIGHER
    namespace dt = ::djinterp::test;
    namespace tt = ::djinterp::testing;

    dt::DTestOptionSet options = dt::default_test_options();

    return dt::run_module(tt::symbols_spec(),
                          "parse.symbols unit tests",
                          "What a front end writes into: the symbol, the parse "
                          "context, the sink it writes through, and the index "
                          "of the nodes it makes.",
                          options);
#else
    return 0;
#endif
}
