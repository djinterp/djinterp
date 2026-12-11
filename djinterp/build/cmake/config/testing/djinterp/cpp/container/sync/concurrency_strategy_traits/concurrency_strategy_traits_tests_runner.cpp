/******************************************************************************
* djinterp [test]         concurrency_strategy_traits_tests_runner.cpp
*
*   Entry point for the concurrency_strategy_traits suite.  Defines
* DTEST_SPEC_MODE (selecting the suite header's provider face), configures a
* DTestOptionSet, and hands the spec to run_module.  run_module returns 0 iff
* the module passes clean, so `return run_module(...)` is the whole of main.
******************************************************************************/

#define DTEST_SPEC_MODE            // suite exposes its spec provider

// std
#include <string>
// djinterp
#include "concurrency_strategy_traits_tests.hpp"   // via INCLUDES (tests dir)


int main()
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
