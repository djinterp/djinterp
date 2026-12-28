/*******************************************************************************
* djinterp [utility]                                 quick_sort_tests_runner.cpp
*
*   main() for the quick_sort_tests executable.  Defines DTEST_SPEC_MODE so
* the suite header presents its spec-provider face (no fixtures compiled
* here), builds the option set, and hands the spec to run_module.
*
*
* requires:  C++20
* path:      /build/cmake/config/testing/djinterp/cpp/util/sort/quick_sort/quick_sort_tests_runner.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.07.22
*                                                            revised: 2026.12.23
*******************************************************************************/

#define DTEST_SPEC_MODE   // suite exposes its spec provider, not its fixtures

// std
#include <string>  // std::string
// djinterp
#include "quick_sort_tests.hpp"  // the suite's spec


/*
main
  The runner: the suite's spec, run with its report's options.
*/
int
main()
{
    namespace dt = ::djinterp::test;
    namespace tt = ::djinterp::testing;

    dt::DTestOptionSet opts = dt::default_test_options();

    opts.set<dt::DTestOption::document>(dt::test_doc_type::pdf);
    opts.set<dt::DTestOption::output_file>(
        std::string("quick_sort_tests.pdf"));

    return dt::run_module(
        tt::quick_sort_spec(),
        "quick_sort.hpp unit tests",
        "quicksort: traits and threshold, median-of-three, the Hoare "
        "partition, the hybrid driver and the entry points",
        opts);
}
