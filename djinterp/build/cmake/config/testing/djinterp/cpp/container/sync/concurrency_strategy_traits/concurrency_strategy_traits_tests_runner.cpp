/*******************************************************************************
* djinterp [container]              concurrency_strategy_traits_tests_runner.cpp
*
*   Entry point for the concurrency_strategy_traits suite.  Defines
* DTEST_SPEC_MODE (selecting the suite header's provider face), configures a
* DTestOptionSet, and hands the spec to run_module.  run_module returns 0 iff
* the module passes clean, so `return run_module(...)` is the whole of main.
*
*
* requires:  C++20
* path:      /build/cmake/config/testing/djinterp/cpp/container/sync/concurrency_strategy_traits/concurrency_strategy_traits_tests_runner.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.10.15
*                                                            revised: 2026.12.29
*******************************************************************************/
#define DTEST_SPEC_MODE  // the suite header shows its spec provider

// std
#include <string>  // std::string
// djinterp
#include "concurrency_strategy_traits_tests.hpp"  // the suite


/*
main
  The runner: the default options and the suite's spec, to run_module.
*/
int
main()
{
    namespace dt = ::djinterp::test;
    namespace tt = ::djinterp::testing;

    dt::DTestOptionSet opts = dt::default_test_options();
    opts.set<dt::DTestOption::document>(dt::test_doc_type::pdf);
    opts.set<dt::DTestOption::output_file>(
        std::string("concurrency_strategy_traits_tests.pdf"));

    return dt::run_module(
        tt::concurrency_strategy_traits_spec(),
        "concurrency_strategy_traits.hpp unit tests",
        "compile-time concurrency classification (strategy, signature, "
        "aggregate)",
        opts);
}
