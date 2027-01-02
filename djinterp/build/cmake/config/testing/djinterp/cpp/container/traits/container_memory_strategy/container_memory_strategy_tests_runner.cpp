/*******************************************************************************
* djinterp [container]                container_memory_strategy_tests_runner.cpp
*
* Thin runner for the DContainerMemoryStrategy suite.  Defines DTEST_SPEC_MODE
* so the suite header presents its spec-provider face, seeds a DTestOptionSet
* for a PDF report, and hands the module spec to run_module.  All per-test logic
* and formatting live in test_defaults.hpp.
*
*
* requires:  C++20
* path:      /build/cmake/config/testing/djinterp/cpp/container/traits/container_memory_strategy/container_memory_strategy_tests_runner.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.07.22
*                                                            revised: 2026.12.28
*******************************************************************************/
#define DTEST_SPEC_MODE  // the suite header shows its spec provider

// std
#include <string>  // std::string
// djinterp
#include "container_memory_strategy_tests.hpp"  // the suite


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
        std::string("container_memory_strategy_tests.pdf"));

    return dt::run_module(tt::container_memory_strategy_spec(),
                          "container_memory_strategy.hpp unit tests",
                          "the container-shape to memory-strategy binding",
                          opts);
}
